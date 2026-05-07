#pragma once

#include <array>
#include <bitset>
#include <iostream>

#include "bits.hpp"

namespace Zero_impl
{
	template<size_t w>
	using row = std::bitset<w>;

	template<size_t w>
	using state = std::array<row<w>, 3>;

	template<size_t w>
	static state<w> bitstring_to_state(const bitstring &b)
	{
		if (size(b) != 3 * w) throw std::runtime_error{"Length mismatch"};

		state<w> A;
		int s = (w > 64) ? (w / 64) : 1;
		int m = w / s;

		for (auto x = 0; x < w; x++)
			for (auto y = 0; y< 3; y++)
			{
				auto i = w*y + m*(x % s) + (x / s);
				A[y][x] = b[i];
			}

		return A;
	}

	template<size_t w>
	static bitstring state_to_bitstring(const state<w> &A)
	{
		bitstring b(3 * w);
		int s = (w > 64) ? (w / 64) : 1;
		int m = w / s;

		for (auto x = 0; x < w; x++)
			for (auto y = 0; y< 3; y++)
			{
				auto i = w*y + m*(x % s) + (x / s);
				b[i] = A[y][x];
			}

		return b;
	}

	template<size_t w>
	static row<w> rotate(const row<w> &r, uint32_t amt)
	{
		amt %= w;
		if (amt == 0) return r;
		return (r << amt) ^ (r >> (w - amt));
	}

	template<size_t w>
	static row<w> compact_to_row(const bitstring &rc)
	{
		static_assert(w % 8 == 0);
		int s = (w > 64) ? (w / 64) : 1;
		row<w> RC;
		for(auto i = 0; i < size(rc); i++)
			RC[i*s] = rc[i];
		return RC;
	}

	template<size_t w>
	static row<w> compact_to_row(const unsigned int& c)
	{
		bitstring rc = bits::from_byte(c);
		return compact_to_row<w>(rc);
	}

	static unsigned int get_q(int i)
	{
		unsigned int ii = ((i % 31) + 31) % 31;
		unsigned int q = 1;
		for(unsigned int j = 0; j < ii; j++) {
			q = q << 1;
			if (q & 0x20) q = q ^ 0x25;
		}
		return q;
	}

	template<size_t w, int e1, int e2, int w1, int w2, int s, int t0, int t1, int t2>
	class Zero_generic
	{
		static_assert(w > 0);

		private:
			static void round(state<w> &A, int i)
			{
				// ρ_east
				A[1] = rotate(A[1], e1);
				A[2] = rotate(A[2], e2);

				// θ
				auto p = A[0] ^ A[1] ^ A[2];
				auto e = rotate(p, 1) ^ rotate(p, s + 1);
				A[0] ^= rotate(e, s * t0);
				A[1] ^= rotate(e, s * t1);
				A[2] ^= rotate(e, s * t2);

				// // ρ_west
				A[1] = rotate(A[1], w1);
				A[2] = rotate(A[2], w2);

				// // ι
				A[0] ^= compact_to_row<w>(get_q(i));

				// // χ
				A[0] ^= ~A[1] & A[2];
				A[1] ^= ~A[2] & A[0];
				A[2] ^= ~A[0] & A[1];
			}

		public:
			static constexpr auto total_width = 3 * w;

			static state<w> eval(state<w> A, int n_r)
			{
				if (!(n_r >= 0 && n_r <= 15)) throw std::runtime_error{"Round count must be in [0,15]"};

				for (auto i = 1 - n_r; i <= 0; i++)
				{
					round(A, i);
				}

				return A;
			}

			static bitstring eval(const bitstring &b, int n_r)
			{
				return state_to_bitstring(eval(bitstring_to_state<w>(b), n_r));
			}

			static bitstring get_round_constant(int i)
			{
				auto row = compact_to_row<w>(get_q(i));
				bitstring b(w);
				for(auto j = 0; j < w; j++)
					b[j] = row[j];
				return b;
			}
	};

	namespace concrete
	{
		using Zero192 = Zero_generic< 64,   5,  38, 1, 50, 4, 3,  4,  0>;
		using Zero384 = Zero_generic<128,  69,  38, 1, 50, 4, 3, 20,  0>;
		using Zero768 = Zero_generic<256, 197, 166, 1, 50, 4, 3, 52, 32>;
	}
}
