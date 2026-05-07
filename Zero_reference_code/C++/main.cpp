#include <iostream>
#include <vector>

#include "bits.hpp"
#include "Zero.hpp"

using namespace Zero_impl::concrete;

template<typename P>
void show_round_constants(int n_r)
{
	for (auto i = 1 - n_r; i <= 0; i++)
	{
		bitstring RC = P::get_round_constant(i);
		std::cout << "RC[" << std::dec << i << "] = " << print_hex{RC} << std::endl;
	}
}

template<typename P>
void test_permutation(int n_r)
{
	bitstring state(P::total_width);

	// Print initial state
	std::cout << "Initial state:" << std::endl;
	std::cout << print_hex{state} << std::endl;
	std::cout << std::endl;

	// Permute state and print final state
	state = P::eval(state, n_r);
	std::cout << "State after " << n_r << " rounds:" << std::endl;
	std::cout << print_hex{state} << std::endl;
	std::cout << std::endl;
}

int main()
{
	try
	{
		
		{
			// std::cout << "Zero192" << std::endl;
			// show_round_constants<Zero192>(12);
			// test_permutation<Zero192>(12);

			std::cout << "Zero384" << std::endl;
			show_round_constants<Zero384>(12);
			test_permutation<Zero384>(12);

			// std::cout << "Zero768" << std::endl;
			// show_round_constants<Zero768>(12);
			// test_permutation<Zero768>(12);

		}

		std::cout << std::endl;
	}
	catch (const std::exception &ex)
	{
		std::cout << ex.what() << std::endl;
	}

	return 0;
}
