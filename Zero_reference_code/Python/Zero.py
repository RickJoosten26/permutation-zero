from bitarray import bitarray
from bitarray.util import int2ba, ba2int

def ShiftLeft(bits, amt):
	return (bitarray('0', endian="little") * amt) + bits[:-amt]

def ShiftRight(bits, amt):
	return bits[amt:] + (bitarray('0', endian="little") * amt)

def Rotate(bits, amt):
	amt %= len(bits)

	if amt == 0:
		return bits
	else:
		return ShiftLeft(bits, amt) ^ ShiftRight(bits, len(bits) - amt)

class State:
	def __init__(self, w):
		self.w = w
		self.A = []
		for y in range(3):
			self.A.append(bitarray(w, endian="little"))
			self.A[y].setall(0)

	def __getitem__(self, y):
		return self.A[y]

	def __setitem__(self, y, bits):
		self.A[y] = bits

	def from_bitstring(self, b):
		assert(len(b) == self.w * 3)
		s = self.w // 64 if (self.w > 64) else 1
		m = self.w // s
		for x in range(self.w):
			for y in range(3):
				i = self.w*y + m*(x % s) + (x // s)
				self.A[y][x] = b[i]

	def to_bitstring(self):
		b = bitarray(self.w * 3, endian="little")
		s = self.w // 64 if (self.w > 64) else 1
		m = self.w // s
		for x in range(self.w):
			for y in range(3):
				i = self.w*y + m*(x % s) + (x // s)
				b[i] = self.A[y][x]
		return b

	def __repr__(self):
		b = self.to_bitstring()
		return " ".join("{:02x}".format(x) for x in b.tobytes())

# Generic permutation
class Zero:
	def __init__(self, w, e1, e2, w1, w2, s, t0, t1, t2):
		self.q  = [ 0x01, 0x02, 0x04, 0x08, 0x10, 0x05, 0x0A, 0x14, 0x0D, 0x1A, 0x11, 0x07, 0x0E, 0x1C, 0x1D, 0x1F, 0x1B, 0x13, 0x03, 0x06, 0x0C, 0x18, 0x15, 0x0F, 0x1E, 0x19, 0x17, 0x0B, 0x16, 0x09, 0x12 ]
		self.w  = w
		self.e1 = e1
		self.e2 = e2
		self.w1 = w1
		self.w2 = w2
		self.s  = s
		self.t0 = t0
		self.t1 = t1
		self.t2 = t2

	def get_q(self, i):
		return self.q[i % len(self.q)]

	def compact_to_row(self, q):
		C = bitarray(self.w, endian="little")
		C.setall(0)
		Q = int2ba(q, length=8, endian="little")
		s = self.w // 64 if (self.w > 64) else 1
		for i in range(8):
			C[i*s] = Q[i]
		return C

	def Permute(self, A, n_r):
		if A.w != self.w:
			raise ValueError("Width mismatch")

		for i in range(1 - n_r, 0 + 1):
			self.Round(A, i)

	def Round(self, A, i):
		if A.w != self.w:
			raise ValueError("Width mismatch")

		# ρ_east
		A[1] = Rotate(A[1], self.e1)
		A[2] = Rotate(A[2], self.e2)

		# θ
		p = A[0] ^ A[1] ^ A[2]
		e = Rotate(p, 1) ^ Rotate(p, self.s + 1)
		A[0] ^= Rotate(e, self.s * self.t0)
		A[1] ^= Rotate(e, self.s * self.t1)
		A[2] ^= Rotate(e, self.s * self.t2)

		# ρ_west
		A[1] = Rotate(A[1], self.w1)
		A[2] = Rotate(A[2], self.w2)

		# ι
		A[0] ^= self.compact_to_row(self.get_q(i))

		# χ
		A[0] ^= ~A[1] & A[2]
		A[1] ^= ~A[2] & A[0]
		A[2] ^= ~A[0] & A[1]

	def GetRoundConstant(self, i):
		RC = self.compact_to_row(self.get_q(i))
		return RC

# Specific instantiations
class Zero384(Zero):
	def __init__(self):
		Zero.__init__(self, 128,  69,  38, 1, 50, 4, 3, 20,  0)

# Zero384
print("Testing Zero384:")
A = State(128)
print("Initial state:")
print(A)
print()
z = Zero384()
z.Permute(A, 12)
print("State after 12 rounds:")
print(A)
print()
# Show round constants
for i in range(1 - 12, 0 + 1):
	RC = z.GetRoundConstant(i)
	print("RC[{0}]: ".format(i), " ".join("{:02x}".format(x) for x in RC.tobytes()))
print()
