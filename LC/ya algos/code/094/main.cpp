#include <iostream>
#include <cstddef>
#include <string>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <algorithm>
#include <random>
#include <chrono>

namespace {

// A set of ints with O(1) average insert, remove and uniformly random access.
// insert returns true if the value was added (false if it was already present).
// remove returns true if the value was removed (false if it was absent).
// get_random returns a uniformly random element of the set; it is only called on a non-empty set.
class RandomizedSet {
	using val_t = int;
	using index_t = std::size_t;

	std::vector<val_t> storage_{};
	std::unordered_map<val_t, index_t> indexes_{};

public:
    bool insert(const val_t val) {
	    if (indexes_.find(val) != indexes_.end()) { return false; }

	    indexes_.emplace(val, storage_.size());
	    storage_.push_back(val);
	    
	    return true;
	}

    bool remove(const val_t val) {
	    const auto it{indexes_.find(val)};
	    if (it == indexes_.end()) { return false; }
	    
	    const index_t rm_idx{it->second};
	    const val_t back_value{storage_.back()};
	    
	    storage_[rm_idx] = back_value;
	    indexes_[back_value] = rm_idx;
	    
	    storage_.pop_back();
	    indexes_.erase(val);

    	return true;
	}
    
    int get_random(std::mt19937& gen) {
    	std::uniform_int_distribution<std::size_t> dist(0, storage_.size() - 1);
    	auto idx = dist(gen);
    	return storage_[idx];
    }
};

struct Op {
    char kind;  // 'I' insert, 'R' remove, 'Q' get_random
    int value;
};

Op I(int v) { return {'I', v}; }
Op R(int v) { return {'R', v}; }
Op Q() { return {'Q', 0}; }

void report(const std::string& label, bool ok) {
    std::cout << label << ": " << (ok ? "OK" : "FAIL") << '\n';
}

// results: insert/remove -> 0 or 1, get_random -> returned value
void run_ops(const std::vector<Op>& ops, std::vector<int>& results, std::mt19937& rng) {
    RandomizedSet set;
    results.assign(ops.size(), 0);
    for (std::size_t i = 0; i < ops.size(); ++i) {
        switch (ops[i].kind) {
            case 'I': results[i] = set.insert(ops[i].value) ? 1 : 0; break;
            case 'R': results[i] = set.remove(ops[i].value) ? 1 : 0; break;
            default: results[i] = set.get_random(rng); break;
        }
    }
}

// Checks results against a model; returns the final model through `model`.
bool check_results(const std::vector<Op>& ops, const std::vector<int>& results,
                   std::unordered_set<int>& model) {
    model.clear();
    for (std::size_t i = 0; i < ops.size(); ++i) {
        switch (ops[i].kind) {
            case 'I':
                if (results[i] != (model.insert(ops[i].value).second ? 1 : 0)) return false;
                break;
            case 'R':
                if (results[i] != (model.erase(ops[i].value) > 0 ? 1 : 0)) return false;
                break;
            default:
                if (model.count(results[i]) == 0) return false;
                break;
        }
    }
    return true;
}

void test_script(const std::string& label, const std::vector<Op>& ops) {
    std::mt19937 rng(12345);
    std::vector<int> results;
    run_ops(ops, results, rng);
    std::unordered_set<int> model;
    report(label, check_results(ops, results, model));
}

// Same, and afterwards get_random must be roughly uniform over the final set.
void test_script_uniform(const std::string& label, const std::vector<Op>& ops) {
    std::mt19937 rng(12345);
    RandomizedSet set;
    std::unordered_set<int> model;
    bool ok = true;
    for (const Op& op : ops) {
        if (op.kind == 'I') {
            ok = ok && (set.insert(op.value) == model.insert(op.value).second);
        } else if (op.kind == 'R') {
            ok = ok && (set.remove(op.value) == (model.erase(op.value) > 0));
        } else {
            ok = ok && model.count(set.get_random(rng)) > 0;
        }
    }
    if (ok) {
        const int draws_per_element = 5000;
        const int total = draws_per_element * static_cast<int>(model.size());
        std::unordered_map<int, int> counts;
        for (int i = 0; i < total; ++i) {
            const int x = set.get_random(rng);
            if (model.count(x) == 0) { ok = false; break; }
            ++counts[x];
        }
        for (int v : model) {
            const int c = counts[v];
            if (c < draws_per_element * 8 / 10 || c > draws_per_element * 12 / 10) ok = false;
        }
    }
    report(label + " (uniform)", ok);
}

void test_big(const std::string& label, const std::vector<Op>& ops) {
    std::mt19937 rng(777);
    std::vector<int> results;
    const auto start = std::chrono::steady_clock::now();
    run_ops(ops, results, rng);
    const auto elapsed = std::chrono::steady_clock::now() - start;
    std::unordered_set<int> model;
    const bool correct = check_results(ops, results, model);
    const bool fast = elapsed < std::chrono::seconds(1);
    report(label + (fast ? "" : " (too slow)"), correct && fast);
}

void test_all() {
	test_script("description example",
		{I(1), R(2), I(2), Q(), R(1), I(2), Q()});
	test_script("inserting an existing value fails",
		{I(5), I(5), I(5), R(5), I(5)});
	test_script("removing from an empty set fails",
		{R(1), I(1), R(1), R(1)});
	test_script("a single element is always returned",
		{I(7), Q(), Q(), Q(), Q(), Q()});
	test_script("the only element is removed and inserted again",
		{I(3), R(3), I(3), Q(), R(3), I(4), Q()});
	test_script("the last inserted element is removed",
		{I(1), I(2), I(3), R(3), Q(), Q(), Q(), Q(), Q(), Q()});
	test_script_uniform("the first inserted element is removed",
		{I(1), I(2), I(3), I(4), R(1)});
	test_script_uniform("a removed element is replaced by the last one, then the last one is removed",
		{I(1), I(2), I(3), I(4), I(5), R(2), R(5)});
	test_script_uniform("an element is removed and inserted again",
		{I(1), I(2), I(3), R(2), I(2), R(1), I(1)});
	test_script_uniform("removed values are never returned",
		{I(1), I(2), I(3), I(4), I(5), I(6), I(7), I(8), I(9), I(10), I(11), I(12), I(13), I(14), I(15), I(16), I(17), I(18), I(19), I(20), R(1), R(3), R(5), R(7), R(9), R(11), R(13), R(15), R(17), R(19)});
	test_script_uniform("every element but one is removed",
		{I(1), I(2), I(3), I(4), I(5), I(6), I(7), I(8), I(9), I(10), R(1), R(2), R(3), R(4), R(5), R(6), R(7), R(8), R(10)});
	test_script_uniform("elements are removed in the order of insertion",
		{I(1), I(2), I(3), I(4), I(5), I(6), I(7), I(8), R(1), R(2), R(3)});
	test_script_uniform("elements are removed in the reverse order",
		{I(1), I(2), I(3), I(4), I(5), I(6), I(7), I(8), R(8), R(7), R(6)});
	test_script_uniform("the middle element is removed twice",
		{I(1), I(2), I(3), I(4), I(5), R(3), R(3), I(3), R(3)});
	test_script_uniform("zero is a normal value",
		{I(0), I(1), I(-1), R(1), Q(), Q()});
	test_script_uniform("negative values",
		{I(-5), I(-10), I(-7), R(-10), I(-1)});
	test_script_uniform("the lowest and the highest int",
		{I(-2147483648), I(2147483647), I(0), R(0)});
	test_script("removing an absent value after other removals",
		{I(1), I(2), R(1), R(1), R(3), Q(), I(1), R(2), Q()});
	test_script_uniform("alternating insert and remove",
		{I(1), I(2), R(1), I(3), R(2), I(4), R(3), I(5), I(6), R(4)});
	test_script_uniform("a large number of values, half of them removed",
		{I(1), I(2), I(3), I(4), I(5), I(6), I(7), I(8), I(9), I(10), I(11), I(12), I(13), I(14), I(15), I(16), I(17), I(18), I(19), I(20), I(21), I(22), I(23), I(24), I(25), I(26), I(27), I(28), I(29), I(30), I(31), I(32), I(33), I(34), I(35), I(36), I(37), I(38), I(39), I(40), I(41), I(42), I(43), I(44), I(45), I(46), I(47), I(48), I(49), I(50), I(51), I(52), I(53), I(54), I(55), I(56), I(57), I(58), I(59), I(60), I(61), I(62), I(63), I(64), I(65), I(66), I(67), I(68), I(69), I(70), I(71), I(72), I(73), I(74), I(75), I(76), I(77), I(78), I(79), I(80), I(81), I(82), I(83), I(84), I(85), I(86), I(87), I(88), I(89), I(90), I(91), I(92), I(93), I(94), I(95), I(96), I(97), I(98), I(99), I(100), R(2), R(4), R(6), R(8), R(10), R(12), R(14), R(16), R(18), R(20), R(22), R(24), R(26), R(28), R(30), R(32), R(34), R(36), R(38), R(40), R(42), R(44), R(46), R(48), R(50), R(52), R(54), R(56), R(58), R(60), R(62), R(64), R(66), R(68), R(70), R(72), R(74), R(76), R(78), R(80), R(82), R(84), R(86), R(88), R(90), R(92), R(94), R(96), R(98), R(100)});
	test_script("random 1, 12 operations over 6 values",
		{I(-1), Q(), R(0), I(1), Q(), R(-1), Q(), R(1), I(-1), R(1), Q(), Q()});
	test_script("random 2, 20 operations over 8 values",
		{I(-2), R(2), I(-2), I(3), R(-3), I(1), I(-4), I(0), R(3), I(1), R(-3), I(-1), Q(), Q(), Q(), Q(), Q(), I(-1), Q(), Q()});
	test_script("random 3, 30 operations over 12 values",
		{R(-3), I(-4), R(4), R(1), Q(), I(4), Q(), R(1), I(3), R(-5), I(0), R(3), I(-1), I(-6), I(0), I(-2), I(-6), Q(), Q(), R(1), R(-1), I(3), Q(), Q(), I(-3), R(-6), I(3), R(-2), I(-3), I(3)});
	test_script("random 4, 50 operations over 16 values",
		{R(1), I(3), I(-4), I(-8), Q(), I(-1), I(-4), I(-1), Q(), Q(), R(-7), I(-7), R(-7), Q(), R(7), I(-3), R(-2), R(5), R(-6), R(1), Q(), R(-2), I(2), Q(), I(-6), I(-2), I(-8), I(6), Q(), R(-5), R(2), I(-3), Q(), Q(), Q(), I(-3), Q(), I(4), I(-6), I(-6), R(1), R(4), I(7), I(-8), I(-6), I(-2), R(0), R(3), Q(), R(-5)});
	test_script("random 5, 80 operations over 20 values",
		{I(-2), Q(), R(-4), Q(), I(-1), Q(), I(4), R(-1), Q(), R(9), I(-5), Q(), I(-1), Q(), I(-7), R(3), R(4), Q(), R(5), R(-2), I(5), I(-7), Q(), R(-6), I(-4), I(-9), I(-1), Q(), Q(), R(-5), Q(), R(3), R(8), I(4), I(4), R(-10), I(4), R(-5), R(-4), R(-9), R(7), I(0), Q(), Q(), R(-9), Q(), Q(), R(9), I(-5), Q(), R(6), I(-4), Q(), Q(), Q(), I(-9), R(-9), Q(), I(1), Q(), R(3), Q(), I(1), R(2), Q(), I(0), I(4), I(0), I(-7), I(-4), R(-2), I(7), Q(), Q(), Q(), R(2), Q(), R(-4), Q(), R(-7)});
	test_script("random 6, 120 operations over 30 values",
		{I(7), R(5), R(6), I(5), I(-5), I(-14), I(-9), R(1), I(12), Q(), I(8), R(1), R(7), I(3), I(-15), I(-10), I(8), I(14), I(-4), I(2), Q(), I(3), R(-3), R(-11), I(-8), I(14), Q(), R(3), I(-10), I(-9), Q(), I(1), I(-6), R(10), Q(), R(-10), I(-2), Q(), R(-3), R(14), I(7), I(5), Q(), I(11), I(-7), R(6), R(-4), Q(), Q(), I(4), R(-7), R(-2), R(-5), R(-12), I(-5), R(-10), R(-8), Q(), Q(), Q(), I(-3), Q(), Q(), R(-13), R(6), Q(), I(8), R(-7), I(10), R(-2), Q(), I(-6), I(-9), Q(), I(10), I(-9), R(5), Q(), Q(), Q(), I(-2), I(-10), R(-5), R(0), Q(), Q(), I(6), R(-2), Q(), Q(), R(1), R(10), R(-4), I(7), R(9), I(6), I(-12), R(-10), Q(), Q(), Q(), R(-6), R(-7), Q(), R(-8), Q(), I(0), I(-12), I(14), I(-13), R(-11), I(4), R(13), I(-1), Q(), Q(), I(2), R(0), I(-6), I(3)});

	// ---- big tests ----
	{
		const int n = 300000;
		std::mt19937 gen(1);
		std::vector<int> values(static_cast<std::size_t>(n));
		for (int i = 0; i < n; ++i) values[static_cast<std::size_t>(i)] = i * 7 - 1000000;
		std::vector<Op> ops;
		for (int v : values) ops.push_back(I(v));
		ops.push_back(Q());
		std::shuffle(values.begin(), values.end(), gen);
		for (int v : values) { ops.push_back(R(v)); ops.push_back(Q()); }
		ops.pop_back();  // the set is empty before the last Q
		test_big("big: 300000 inserts then removals in random order with get_random", ops);
	}
	{
		const int n = 300000;
		std::vector<Op> ops;
		for (int i = 0; i < n; ++i) ops.push_back(I(i));
		ops.push_back(Q());
		for (int i = 0; i < n - 1; ++i) ops.push_back(R(i));  // remove in insertion order
		ops.push_back(Q());
		test_big("big: removal in insertion order, one element left", ops);
	}
	{
		const int n = 300000;
		std::vector<Op> ops;
		for (int i = 0; i < n; ++i) ops.push_back(I(i));
		ops.push_back(Q());
		for (int i = n - 1; i >= 1; --i) ops.push_back(R(i));  // remove from the end
		ops.push_back(Q());
		test_big("big: removal in reverse order, one element left", ops);
	}
	{
		std::mt19937 gen(5);
		std::vector<Op> ops;
		std::unordered_set<int> model;
		const int total = 1000000;
		for (int i = 0; i < total; ++i) {
			const int r = static_cast<int>(gen() % 100);
			const int v = static_cast<int>(gen() % 20000) - 10000;
			if (r < 40) { ops.push_back(I(v)); model.insert(v); }
			else if (r < 75) { ops.push_back(R(v)); model.erase(v); }
			else if (!model.empty()) ops.push_back(Q());
			else { ops.push_back(I(v)); model.insert(v); }
		}
		test_big("big: 1000000 random operations over 20000 values", ops);
	}
	{
		std::mt19937 gen(6);
		std::vector<Op> ops;
		std::unordered_set<int> model;
		const int total = 1000000;
		for (int i = 0; i < total; ++i) {
			const int r = static_cast<int>(gen() % 100);
			const int v = static_cast<int>(gen());
			if (r < 50 || model.empty()) { ops.push_back(I(v)); model.insert(v); }
			else if (r < 80) { ops.push_back(Q()); }
			else {
				ops.push_back(R(v));  // usually absent
				model.erase(v);
			}
		}
		test_big("big: 1000000 operations over the full int range", ops);
	}
}

}  // namespace

int main() {
	test_all();
	return 0;
}