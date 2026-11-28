#include <iostream>
#include <cstddef>
#include <string>
#include <vector>
#include <random>
#include <chrono>
#include <algorithm>

namespace {

// Sorts an array that contains only 0, 1 and 2 in ascending order, in place.
// Extra memory O(1); do not use a library sort.
void sort_colors(std::vector<int>& nums) {
	std::size_t lo{0};
	std::size_t mi{0};
	std::size_t hi{nums.size()};
	
    while (mi < hi) {
	    if (nums[mi] == 0) {
		    std::swap(nums[lo], nums[mi]);
		    ++lo;
		    ++mi;
	    } else if (nums[mi] == 1) {
		    ++mi;
	    } else {
		    --hi;
		    std::swap(nums[mi], nums[hi]);
	    }
    }
}

void report(const std::string& label, bool ok) {
    std::cout << label << ": " << (ok ? "OK" : "FAIL") << '\n';
}

void test_sort(const std::string& label, std::vector<int> nums) {
    std::vector<int> expected = nums;
    std::sort(expected.begin(), expected.end());
    sort_colors(nums);
    report(label, nums == expected);
}

void test_big(const std::string& label, std::vector<int> nums) {
    std::vector<int> expected = nums;
    std::sort(expected.begin(), expected.end());
    const auto start = std::chrono::steady_clock::now();
    sort_colors(nums);
    const auto elapsed = std::chrono::steady_clock::now() - start;
    const bool fast = elapsed < std::chrono::seconds(1);
    report(label + (fast ? "" : " (too slow)"), nums == expected && fast);
}

void test_all() {
	test_sort("description example 1",
		{2, 0, 2, 1, 1, 0});
	test_sort("description example 2",
		{2, 0, 1});
	test_sort("one element 0",
		{0});
	test_sort("one element 1",
		{1});
	test_sort("one element 2",
		{2});
	test_sort("two elements, 2 and 0",
		{2, 0});
	test_sort("two elements, 0 and 2",
		{0, 2});
	test_sort("two elements, 1 and 0",
		{1, 0});
	test_sort("two elements, 2 and 1",
		{2, 1});
	test_sort("already sorted",
		{0, 0, 1, 1, 2, 2});
	test_sort("reverse sorted",
		{2, 2, 1, 1, 0, 0});
	test_sort("all zeros",
		{0, 0, 0, 0, 0});
	test_sort("all ones",
		{1, 1, 1, 1});
	test_sort("all twos",
		{2, 2, 2});
	test_sort("only 0 and 1",
		{1, 0, 1, 0, 0, 1});
	test_sort("only 1 and 2",
		{2, 1, 2, 1, 1, 2});
	test_sort("only 0 and 2",
		{2, 0, 2, 0, 0, 2});
	test_sort("a 2 at the very start and a 0 at the very end",
		{2, 1, 1, 1, 0});
	test_sort("a swapped-in 2 lands on a 0 and a 1",
		{0, 2, 1, 0, 2, 1, 0});
	test_sort("a 0 appears right after the 2 region starts",
		{1, 2, 0, 1, 2, 0});
	test_sort("random 1: 10 elements",
		{1, 0, 1, 2, 0, 0, 2, 0, 1, 2});
	test_sort("random 2: 20 elements",
		{0, 2, 0, 0, 0, 1, 1, 0, 0, 0, 2, 1, 0, 2, 0, 0, 2, 2, 2, 0});
	test_sort("random 3: 40 elements",
		{2, 2, 1, 0, 0, 0, 2, 0, 1, 1, 0, 2, 0, 2, 1, 2, 2, 0, 0, 2, 2, 2, 0, 1, 0, 2, 2, 0, 2, 0, 2, 0, 1, 2, 2, 1, 1, 1, 2, 1});
	test_sort("random 4: 80 elements",
		{1, 1, 0, 0, 2, 0, 0, 2, 1, 2, 1, 1, 2, 1, 1, 2, 0, 0, 2, 1, 0, 1, 0, 1, 1, 0, 2, 0, 2, 2, 1, 1, 2, 1, 2, 1, 2, 1, 0, 0, 1, 1, 2, 2, 0, 0, 2, 2, 1, 2, 2, 2, 1, 1, 2, 1, 2, 1, 0, 1, 1, 0, 2, 0, 1, 0, 0, 1, 0, 2, 0, 1, 1, 1, 0, 0, 1, 1, 2, 1});
	test_sort("random 5: 200 elements",
		{0, 1, 2, 1, 2, 1, 1, 2, 1, 0, 0, 0, 0, 0, 0, 2, 0, 0, 1, 2, 0, 1, 1, 0, 0, 1, 2, 1, 2, 2, 1, 0, 2, 2, 2, 2, 2, 2, 0, 1, 2, 2, 1, 1, 1, 1, 0, 1, 2, 1, 0, 0, 0, 0, 1, 0, 0, 1, 2, 0, 0, 0, 2, 0, 2, 0, 1, 2, 0, 0, 0, 2, 1, 0, 2, 1, 1, 2, 1, 1, 0, 0, 1, 1, 1, 1, 1, 0, 0, 0, 2, 1, 2, 1, 1, 2, 0, 2, 0, 0, 2, 1, 0, 2, 2, 0, 2, 1, 2, 0, 2, 1, 2, 1, 0, 1, 0, 2, 2, 2, 1, 2, 0, 2, 0, 0, 1, 2, 0, 0, 2, 1, 1, 2, 0, 0, 1, 1, 1, 0, 2, 2, 1, 1, 2, 1, 1, 0, 0, 0, 0, 1, 0, 1, 0, 1, 2, 2, 0, 1, 2, 1, 2, 0, 2, 0, 1, 2, 0, 1, 0, 1, 2, 1, 0, 2, 1, 1, 1, 2, 0, 2, 0, 0, 0, 0, 0, 2, 1, 2, 0, 2, 2, 1, 2, 1, 0, 2, 2, 0});

	// ---- big tests ----
	{
		std::mt19937 gen(1);
		std::vector<int> nums(1000000);
		for (int& x : nums) x = static_cast<int>(gen() % 3);
		test_big("big: 1000000 random colors", nums);
	}
	{
		std::vector<int> nums(1000000);
		for (std::size_t i = 0; i < nums.size(); ++i) nums[i] = static_cast<int>(i % 3);
		test_big("big: 1000000, 0 1 2 repeated", nums);
	}
	{
		std::vector<int> nums(1000000);
		for (std::size_t i = 0; i < nums.size(); ++i) nums[i] = static_cast<int>(2 - i % 3);
		test_big("big: 1000000, 2 1 0 repeated", nums);
	}
	{
		test_big("big: 1000000 ones", std::vector<int>(1000000, 1));
	}
	{
		std::vector<int> nums(1000000);
		for (std::size_t i = 0; i < nums.size(); ++i) nums[i] = (i % 2 == 0) ? 0 : 2;
		test_big("big: 1000000, only 0 and 2, alternating", nums);
	}
	{
		std::vector<int> nums(1000000, 2);
		nums.back() = 0;
		test_big("big: 1000000 twos with one zero at the end", nums);
	}
	{
		std::vector<int> nums(1000000, 0);
		nums.front() = 2;
		test_big("big: 1000000 zeros with one two at the start", nums);
	}
}

}  // namespace

int main() {
	test_all();
	return 0;
}