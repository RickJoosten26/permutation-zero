#pragma once

#include <algorithm>
#include <cstdint>
#include <initializer_list>
#include <iomanip>
#include <iostream>
#include <string_view>
#include <vector>

using bitstring = std::vector<bool>;

template<typename p, int n_r>
struct iterated_permutation
{
	static_assert(n_r >= 0);

	using p_type = p;

	static bitstring eval(const bitstring &b)
	{
		return p::eval(b, n_r);
	}
};

static bitstring operator^(const bitstring &lhs, const bitstring &rhs)
{
	if (size(lhs) != size(rhs)) throw std::runtime_error{"Length mismatch"};

	bitstring b(size(lhs));

	for (auto i = 0; i < size(lhs); i++)
	{
		b[i] = lhs[i] ^ rhs[i];
	}

	return b;
}

struct print_hex
{
	const bitstring &b;

	friend std::ostream &operator<<(std::ostream &os, const print_hex &ph)
	{
		auto &b = ph.b;

		auto flags = os.flags();
		os << std::hex << std::noshowbase << std::setfill('0');

		size_t i{};

		for (; i + 7 < size(b); i += 8)
		{
			if (i != 0) os << " ";

			auto byte = ((b[i] << 0) ^ (b[i + 1] << 1) ^ (b[i + 2] << 2) ^ (b[i + 3] << 3) ^ (b[i + 4] << 4) ^ (b[i + 5] << 5) ^ (b[i + 6] << 6) ^ (b[i + 7] << 7));
			os << std::setw(2) << byte;
		}

		if (i < size(b))
		{
			if (i != 0) os << " ";

			uint32_t rem{};

			for (; i < size(b); i++)
			{
				rem ^= (b[i] << (i & 7));
			}

			os << std::setw(2) << rem;
		}

		if (!empty(b) && (size(b) & 7) == 0)
		{
			os << "(" << 8 << ")";
		}
		else
		{
			os << "(" << (size(b) & 7) << ")";
		}

		os.flags(flags);
		return os;
	}
};

namespace bits
{
	template<typename T>
	static bitstring from_byte(const T& byte)
	{
		bitstring b;
		b.push_back((byte     ) & 1);
		b.push_back((byte >> 1) & 1);
		b.push_back((byte >> 2) & 1);
		b.push_back((byte >> 3) & 1);
		b.push_back((byte >> 4) & 1);
		b.push_back((byte >> 5) & 1);
		b.push_back((byte >> 6) & 1);
		b.push_back((byte >> 7) & 1);
		return b;
	}

	template<typename Iter>
	static bitstring from_bytes(Iter begin, Iter end)
	{
		bitstring b;

		while (begin != end)
		{
			auto byte = *begin++;
			b.push_back((byte     ) & 1);
			b.push_back((byte >> 1) & 1);
			b.push_back((byte >> 2) & 1);
			b.push_back((byte >> 3) & 1);
			b.push_back((byte >> 4) & 1);
			b.push_back((byte >> 5) & 1);
			b.push_back((byte >> 6) & 1);
			b.push_back((byte >> 7) & 1);
		}

		return b;
	}

	template<typename T>
	static bitstring from_bytes(const std::initializer_list<T> l)
	{
		return from_bytes(begin(l), end(l));
	}

	static bitstring from_string(const std::string_view s)
	{
		return from_bytes(begin(s), end(s));
	}

	static std::vector<bitstring> split(const bitstring &b, const size_t length)
	{
		std::vector<bitstring> states((size(b) + length - 1) / length);

		for (auto i = 0; i < size(states); i++)
		{
			states[i] = bitstring(begin(b) + i * length, begin(b) + std::min(size(b), (i + 1) * length));
		}

		return states;
	}

	static bitstring concat(bitstring lhs, const bitstring &rhs)
	{
		lhs.insert(end(lhs), begin(rhs), end(rhs));
		return lhs;
	}

	static std::vector<bitstring> concat(std::vector<bitstring> lhs, const bitstring &rhs)
	{
		lhs.push_back(rhs);
		return lhs;
	}

	static bitstring substring(const bitstring &b, const size_t offset, const size_t length)
	{
		return bitstring(begin(b) + offset, begin(b) + offset + length);
	}

	static bitstring pad10(bitstring b, const size_t total_length)
	{
		b = bits::concat(b, { 1 });
		b.resize(std::max(size(b), total_length));
		return b;
	}
}
