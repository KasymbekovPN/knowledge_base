#include <iostream>
#include <string>
#include <cstddef>
#include <vector>
#include <set>
#include <map>
#include <unordered_map>
#include <tuple>
#include <list>
#include <iterator>
#include <optional>
#include <random>
#include <chrono>

namespace {

// Least Frequently Used cache. Every get and every put of a key counts as one use.
// When the cache is full, put of a NEW key first evicts the key with the lowest
// number of uses; among such keys the least recently used one goes first.
// A new key starts with one use. Capacity 0 means the cache stores nothing.
// get returns the value or std::nullopt if the key is absent (an absent key is not counted).
// put of an existing key replaces its value and counts as one use.
class LfuCache {
	using key_t = int;
	using value_t = int;
	using usage_count_t = std::size_t;

	struct Item {
		key_t key;
		value_t value;
		usage_count_t usage_count;
	};
	
	using list_t = std::list<Item>;
	using list_it_t = list_t::iterator;
	
	std::unordered_map<usage_count_t, list_t> by_usages_{};
	std::unordered_map<key_t, list_it_t> indexes_{};
	usage_count_t capacity_;
	usage_count_t min_usage_count_{0};
	
	void touch_(list_it_t it) {
		const auto old_usage_count{it->usage_count};
		const auto new_usage_count{old_usage_count + 1};
		
		list_t& old_lst{by_usages_[old_usage_count]};
		list_t& new_lst{by_usages_[new_usage_count]};
		
		new_lst.splice(new_lst.end(), old_lst, it);
		++it->usage_count;
		
		if (!old_lst.empty()) { return; }
		
		by_usages_.erase(old_usage_count);
		if (min_usage_count_ == old_usage_count) { min_usage_count_ = new_usage_count; }
	}

public:
    explicit LfuCache(const usage_count_t capacity): capacity_(capacity) {}
    
    std::optional<value_t> get(const key_t key) {
	    const auto it{indexes_.find(key)};
	    if (it == indexes_.end()) { return std::nullopt; }
	    
	    const auto& list_it{it->second};
	    touch_(list_it);
		return list_it->value;
	}

    void put(const key_t key, const value_t value) {
	    if (capacity_ == 0) { return; }
	    
	    if (const auto it{indexes_.find(key)};
		    it != indexes_.end()) {
		    auto& lst_it{it->second};
		    touch_(lst_it);
		    lst_it->value = value;
		    return;
		}
		
		if (indexes_.size() == capacity_) {
			auto& lst{by_usages_[min_usage_count_]};
			indexes_.erase(lst.front().key);
			lst.pop_front();
			if (lst.empty()) { by_usages_.erase(min_usage_count_); }
		}
		
		list_t& lst{by_usages_[1]};
		lst.push_back({key, value, 1});
		indexes_[key] = std::prev(lst.end());
		min_usage_count_ = 1;
    }
};

struct Op {
    bool is_put;
    int key;
    int value;
};

Op P(int key, int value) { return {true, key, value}; }
Op G(int key) { return {false, key, 0}; }

void report(const std::string& label, bool ok) {
    std::cout << label << ": " << (ok ? "OK" : "FAIL") << '\n';
}

// Independent reference: entries are ordered by (uses, time of last use).
class Model {
public:
    explicit Model(std::size_t capacity) : capacity_(capacity) {}

    std::optional<int> get(int key) {
        const auto it = entries_.find(key);
        if (it == entries_.end()) return std::nullopt;
        touch(it);
        return it->second.value;
    }

    void put(int key, int value) {
        if (capacity_ == 0) return;
        const auto it = entries_.find(key);
        if (it != entries_.end()) {
            it->second.value = value;
            touch(it);
            return;
        }
        if (entries_.size() == capacity_) {
            const auto victim = order_.begin();
            entries_.erase(std::get<2>(*victim));
            order_.erase(victim);
        }
        entries_[key] = {value, 1, ++clock_};
        order_.insert({1, clock_, key});
    }

private:
    struct Entry {
        int value;
        int uses;
        std::int64_t stamp;
    };

    void touch(std::map<int, Entry>::iterator it) {
        order_.erase({it->second.uses, it->second.stamp, it->first});
        ++it->second.uses;
        it->second.stamp = ++clock_;
        order_.insert({it->second.uses, it->second.stamp, it->first});
    }

    std::size_t capacity_;
    std::int64_t clock_ = 0;
    std::map<int, Entry> entries_;
    std::set<std::tuple<int, std::int64_t, int>> order_;
};

void test_script(const std::string& label, std::size_t capacity, const std::vector<Op>& ops) {
    LfuCache cache(capacity);
    Model model(capacity);
    bool ok = true;
    for (const Op& op : ops) {
        if (op.is_put) {
            cache.put(op.key, op.value);
            model.put(op.key, op.value);
        } else {
            ok = (cache.get(op.key) == model.get(op.key)) && ok;
        }
    }
    report(label, ok);
}

void test_big(const std::string& label, std::size_t capacity, const std::vector<Op>& ops) {
    std::vector<std::optional<int>> answers(ops.size());
    const auto start = std::chrono::steady_clock::now();
    {
        LfuCache cache(capacity);
        for (std::size_t i = 0; i < ops.size(); ++i) {
            if (ops[i].is_put) cache.put(ops[i].key, ops[i].value);
            else answers[i] = cache.get(ops[i].key);
        }
    }
    const auto elapsed = std::chrono::steady_clock::now() - start;
    Model model(capacity);
    bool correct = true;
    for (std::size_t i = 0; i < ops.size() && correct; ++i) {
        if (ops[i].is_put) model.put(ops[i].key, ops[i].value);
        else correct = answers[i] == model.get(ops[i].key);
    }
    const bool fast = elapsed < std::chrono::seconds(1);
    report(label + (fast ? "" : " (too slow)"), correct && fast);
}

std::vector<Op> random_ops(std::uint32_t seed, int count, int keys, int get_percent) {
    std::mt19937 gen(seed);
    std::vector<Op> ops;
    for (int i = 0; i < count; ++i) {
        const int key = static_cast<int>(gen() % static_cast<unsigned>(keys));
        if (static_cast<int>(gen() % 100) < get_percent) ops.push_back(G(key));
        else ops.push_back(P(key, static_cast<int>(gen() % 1000)));
    }
    return ops;
}

void test_all() {
	test_script("description example", 2,
		{P(1, 1), P(2, 2), G(1), P(3, 3), G(2), G(3), P(4, 4), G(1), G(3), G(4)});
	test_script("capacity 1", 1,
		{P(1, 10), G(1), P(2, 20), G(1), G(2), P(2, 21), G(2), P(3, 30), G(2), G(3)});
	test_script("capacity 0 stores nothing", 0,
		{P(1, 1), G(1), P(2, 2), G(2), P(1, 3), G(1)});
	test_script("get of a missing key changes nothing", 2,
		{G(5), P(1, 1), G(9), P(2, 2), G(7), P(3, 3), G(1), G(2), G(3)});
	test_script("put of an existing key updates the value and counts as a use", 2,
		{P(1, 1), P(2, 2), P(1, 100), P(3, 3), G(1), G(2), G(3)});
	test_script("equal frequency: the least recently used goes first", 3,
		{P(1, 1), P(2, 2), P(3, 3), P(4, 4), G(1), G(2), G(3), G(4)});
	test_script("equal frequency after gets: the least recently used goes first", 3,
		{P(1, 1), P(2, 2), P(3, 3), G(1), G(2), G(3), P(4, 4), G(1), G(2), G(3), G(4)});
	test_script("a frequent key survives a recent one", 2,
		{P(1, 1), G(1), G(1), P(2, 2), P(3, 3), G(1), G(2), G(3)});
	test_script("a new key does not inherit the frequency of an evicted one", 2,
		{P(1, 1), G(1), G(1), G(1), P(2, 2), P(3, 3), G(2), G(3), P(1, 5), P(4, 4), G(1), G(3), G(4)});
	test_script("the minimum frequency drops back to 1 on insertion", 2,
		{P(1, 1), P(2, 2), G(1), G(1), G(2), G(2), P(3, 3), P(4, 4), G(1), G(2), G(3), G(4)});
	test_script("an evicted key comes back with frequency 1", 2,
		{P(1, 1), P(2, 2), G(2), P(3, 3), G(1), P(1, 11), G(1), P(4, 4), G(1), G(3), G(4)});
	test_script("the only key with the lowest frequency is evicted", 3,
		{P(1, 1), P(2, 2), P(3, 3), G(2), G(3), G(2), G(3), P(4, 4), G(1), G(2), G(3), G(4)});
	test_script("values may be zero and negative", 2,
		{P(1, 0), P(2, -5), G(1), G(2), P(3, -7), G(1), G(2), G(3)});
	test_script("keys may be zero and negative", 2,
		{P(0, 1), P(-1, 2), G(0), G(-1), P(-2, 3), G(0), G(-1), G(-2)});
	test_script("the lowest and the highest int as keys and values", 2,
		{P(-2147483648, 2147483647), P(2147483647, -2147483648), G(-2147483648), G(2147483647), P(0, 0), G(-2147483648), G(2147483647), G(0)});
	test_script("cycling through more keys than the capacity", 3,
		{P(1, 10), P(2, 20), P(3, 30), P(4, 40), P(5, 50), P(6, 60), P(7, 70), P(8, 80), G(1), G(2), G(3), G(4), G(5), G(6), G(7), G(8)});
	test_script("repeated gets raise the frequency of one key only", 3,
		{P(1, 1), P(2, 2), P(3, 3), G(1), G(1), G(1), G(1), G(1), P(4, 4), P(5, 5), G(1), G(2), G(3), G(4), G(5)});
	test_script("repeated puts of the same key", 2,
		{P(1, 1), P(1, 2), P(1, 3), P(2, 4), P(3, 5), G(1), G(2), G(3)});
	test_script("random 1: capacity 2, 4 keys, 40 operations", 2,
		{P(2, 11), G(0), G(2), P(3, 27), P(3, -10), P(0, -43), G(0), P(1, 5), G(2), P(1, -2), G(1), G(2), P(1, 13), G(3), G(3), P(1, 29), G(2), G(0), P(2, -48), G(3), G(0), P(3, -25), G(2), G(3), G(2), P(1, -41), G(1), P(1, -38), P(0, 15), G(3), G(1), P(1, 40), G(3), G(2), G(2), G(3), P(0, 33), G(3), P(1, -36), G(1)});
	test_script("random 2: capacity 3, 5 keys, 80 operations", 3,
		{G(2), G(0), P(2, -35), P(4, -25), G(0), G(3), P(0, 21), P(1, 17), G(1), G(4), P(2, 19), P(2, 8), P(3, -23), G(1), G(3), P(2, 9), P(0, 32), P(4, 10), G(4), P(1, 41), P(0, -38), G(3), P(1, -12), P(0, -2), P(2, -49), G(2), G(1), P(3, 24), G(4), P(0, -17), P(1, 48), G(0), G(4), P(2, 16), G(1), P(2, 24), P(2, -41), G(1), G(2), G(3), G(3), G(4), G(0), P(3, -16), P(4, -17), G(3), G(4), G(2), P(0, 41), G(2), P(2, 29), P(1, -22), P(1, 15), P(2, -1), P(0, 16), P(2, -29), G(0), P(3, 33), G(4), P(4, -3), G(4), P(2, 35), P(4, -45), P(1, 22), P(1, -42), P(0, 15), G(3), G(0), P(0, 35), P(3, 22), G(4), P(1, 31), G(4), G(4), G(4), P(2, 6), G(1), P(0, -8), G(3), G(4)});
	test_script("random 3: capacity 3, 8 keys, 120 operations", 3,
		{G(2), P(2, -1), P(2, -21), P(5, 25), P(0, 1), P(1, -49), G(3), G(2), P(6, -44), G(1), G(0), P(6, 5), G(0), P(5, -26), G(3), P(4, 36), G(1), G(2), G(2), P(7, 29), G(7), G(1), G(7), P(6, 15), P(7, -39), G(3), P(6, -45), P(0, 36), P(7, 22), G(4), G(7), G(2), P(0, 40), P(3, 17), G(0), P(6, 8), G(5), G(1), P(3, 4), P(7, -35), G(6), P(3, -46), G(6), G(3), P(1, 38), G(5), P(5, -47), G(6), G(4), G(5), P(5, -9), P(7, 8), G(7), G(7), G(4), P(5, -32), G(0), G(2), P(2, -16), P(2, -17), P(5, -7), G(2), P(5, -19), P(5, -21), P(4, -41), G(3), P(2, -39), G(6), G(6), P(7, 22), G(7), G(6), G(0), G(0), P(2, 16), P(7, -1), G(4), G(1), G(7), P(4, 7), G(2), G(2), G(3), G(5), G(6), G(2), P(0, -26), G(2), P(0, 41), G(7), P(7, -16), G(0), P(1, -50), G(2), P(5, 49), G(0), G(6), G(3), P(6, 31), P(6, -8), P(7, 29), P(6, -2), G(5), P(3, -4), G(2), G(1), P(7, 11), P(1, -26), G(0), P(5, 0), G(5), G(4), G(4), G(0), P(4, -32), P(3, 20), G(7), G(6), G(2), P(2, -32)});
	test_script("random 4: capacity 4, 6 keys, 200 operations", 4,
		{P(0, -49), G(5), G(1), G(0), G(5), G(4), P(3, -3), P(2, -25), G(3), G(2), G(1), P(3, 13), P(5, -4), G(3), P(3, 26), P(3, -9), P(5, 13), G(5), P(2, 29), G(2), P(5, -6), G(5), P(1, -49), G(3), G(4), P(0, -39), G(5), G(3), G(0), G(4), P(4, 22), P(0, 11), P(5, -3), G(5), P(3, -17), G(3), P(4, 7), G(0), G(0), P(5, -23), P(1, 10), P(4, -45), G(4), G(3), G(0), P(2, -49), P(1, 34), G(4), P(4, 46), P(2, 34), G(3), G(0), G(1), P(3, 2), P(1, -24), G(0), G(1), G(2), G(3), P(5, 21), P(3, 18), P(4, -39), G(4), G(1), G(0), G(2), P(1, -47), P(5, 7), P(4, 31), G(2), P(0, 35), P(5, 7), P(2, -29), P(1, -50), G(1), G(0), G(4), P(3, -46), P(5, -10), G(0), P(4, -19), G(4), G(4), P(3, -8), P(4, -15), G(5), G(0), G(5), G(0), P(0, 26), G(1), G(0), P(3, -46), P(1, -38), G(4), G(1), G(0), P(4, -45), P(2, -27), P(3, -18), G(3), G(0), P(4, -38), P(3, 22), G(2), P(0, 20), P(4, 32), P(5, 46), G(5), P(0, -17), P(0, 1), P(4, -26), G(1), P(0, -37), G(0), G(1), P(0, 44), G(4), P(2, -12), P(1, -23), P(2, 1), G(3), G(4), P(4, 8), P(2, 42), G(5), G(1), G(0), P(1, -29), G(5), P(3, -43), P(2, 9), P(5, -21), G(1), G(2), P(0, -47), P(3, 31), G(4), G(5), G(2), P(1, 24), P(0, 17), G(3), P(0, 17), P(4, 2), G(0), G(0), G(4), G(3), G(0), G(3), G(1), P(0, 15), G(3), P(4, 46), G(2), G(3), P(2, -11), G(3), G(5), G(2), P(3, -36), P(0, -25), P(3, -28), G(0), G(3), P(3, 48), G(3), G(2), G(2), G(5), P(0, 5), G(0), G(5), G(1), G(2), P(2, 6), G(2), G(2), P(0, -24), P(1, -42), P(4, 1), G(3), P(4, 40), P(5, 40), P(0, 10), P(3, 18), P(3, -44), G(3), G(5), G(1), G(1), G(2), P(5, -43), P(5, 5), G(0), P(5, 36), P(4, 35), G(1), G(2)});
	test_script("random 5: capacity 5, 12 keys, 300 operations", 5,
		{G(8), G(5), P(0, -35), P(9, -16), P(4, 10), G(2), G(10), P(4, -20), P(7, -36), P(11, -11), P(9, 39), G(5), P(10, 34), P(4, 11), G(11), G(0), P(8, -9), G(9), P(6, 13), P(7, 40), G(0), P(4, 20), P(4, 27), P(10, -39), P(9, -30), G(1), G(2), G(6), G(3), P(0, 41), P(1, 43), G(9), G(10), G(10), G(9), P(9, -32), G(9), G(2), P(11, -32), G(11), G(10), P(2, -1), P(8, 41), P(1, -48), G(11), G(5), G(3), P(11, -48), G(4), G(4), P(5, -31), P(10, 47), G(9), P(8, -35), P(3, -49), G(6), P(10, 3), G(10), G(6), G(4), P(7, 1), G(1), P(9, 6), P(5, 34), P(7, -15), G(10), G(11), P(3, 6), P(10, -18), P(1, -1), P(7, -27), P(9, 28), P(5, -35), G(7), P(1, -23), G(7), P(10, 8), G(9), G(1), P(3, 37), P(0, -45), P(11, 39), P(0, -33), G(8), G(10), P(4, -32), G(0), P(0, -26), G(2), G(1), G(9), G(5), P(0, -40), P(9, -42), G(4), G(11), P(10, -23), G(0), P(2, 21), G(7), P(6, 32), P(2, -31), G(11), G(9), P(3, 46), P(7, 18), P(8, 39), G(5), P(3, -27), G(0), G(3), P(4, 2), G(4), P(4, -48), P(10, -26), P(3, -9), P(3, 41), P(0, -19), P(11, 33), P(11, -49), G(0), P(6, 22), G(10), G(9), G(2), P(0, -26), P(3, 48), G(7), P(1, 31), P(11, -14), P(9, 17), P(5, 7), G(7), P(4, 23), G(11), G(0), G(4), P(6, 27), P(11, -19), P(0, 0), P(4, 5), G(1), G(8), G(3), P(1, -8), P(2, -10), G(2), P(3, -20), P(8, 35), G(5), P(8, -23), G(0), G(5), P(5, 32), P(11, 21), G(5), G(0), P(6, -12), P(9, 34), P(11, -41), G(2), P(4, 20), G(9), G(7), P(4, -1), P(3, -12), P(1, -11), G(5), P(9, -3), G(10), P(2, -38), P(9, 36), P(6, 19), G(4), G(5), G(7), G(2), G(0), P(3, 38), P(11, 1), G(9), P(6, 8), P(2, 13), G(8), G(8), G(3), G(1), P(5, -21), P(5, 8), P(1, -18), P(1, 9), P(2, 31), G(6), G(3), G(3), P(1, -5), P(9, -46), P(6, 31), G(5), P(7, -41), P(3, -18), G(11), G(10), P(2, 48), G(10), P(11, 1), G(2), P(5, -36), P(10, -41), P(11, -21), G(3), P(2, -45), P(1, 20), G(9), G(11), G(10), P(4, -21), P(1, -4), P(5, 1), G(6), G(10), P(9, -26), G(2), G(10), G(1), P(3, 12), P(0, 37), P(4, 28), P(10, 5), P(11, 49), P(1, -1), G(8), G(5), P(3, -12), P(8, 6), P(3, -27), P(6, -1), G(3), G(7), P(3, -14), G(11), P(9, 8), G(2), G(7), P(11, -14), P(0, 14), G(5), P(6, -14), P(5, -46), P(4, 30), P(0, -15), G(6), P(5, -48), G(2), G(4), P(0, 24), G(9), P(4, 12), P(8, -15), G(6), G(11), P(6, -24), P(10, 20), G(6), P(4, 9), P(3, 0), P(8, -3), G(1), P(9, 22), P(8, -44), P(6, 6), P(3, 42), P(3, -28), P(3, 27), P(9, -50), G(4), P(1, -12), G(6), G(5), G(1), P(4, 7), P(6, 19), P(11, 2), P(6, 29), P(5, 29), G(10), P(8, 32), G(7), G(7), G(9), G(2), G(1), P(8, -43), G(7), P(11, 0), P(10, -47), P(4, -23), P(9, -38), G(8), G(6)});
	test_script("random 6: capacity 1, 3 keys, 60 operations", 1,
		{P(1, -11), P(2, -41), P(2, 12), G(0), P(1, 16), P(1, -39), G(0), G(0), P(1, 4), G(0), G(2), P(0, -39), P(0, -20), P(1, 3), G(2), G(0), G(1), P(1, -38), P(1, -5), G(2), G(2), P(2, 30), P(2, 43), G(0), G(0), P(2, -34), G(1), G(2), P(0, -8), P(0, -36), G(2), P(2, 37), P(2, 15), P(1, -30), G(0), P(0, 32), P(0, 23), G(2), G(0), P(2, -38), P(0, -12), P(2, 13), G(0), P(2, -33), P(0, -44), G(0), P(1, 22), P(0, 5), P(1, 23), G(2), P(2, 11), G(0), G(0), G(1), G(1), G(1), P(0, 27), P(0, -42), G(2), P(1, -15)});
	test_script("random 7: capacity 6, 7 keys, 300 operations", 6,
		{G(1), P(5, 21), G(4), G(0), P(4, 17), P(5, 2), G(3), G(4), G(1), G(3), G(5), G(2), G(4), G(0), G(5), G(5), G(3), G(5), G(6), G(0), P(4, 27), G(3), P(1, -16), P(6, 6), P(5, 4), P(5, -21), P(2, -30), P(3, -27), P(3, 19), P(6, -47), P(0, 0), G(5), G(3), G(4), P(5, 14), G(0), G(6), P(1, -29), G(4), P(3, 0), P(6, -17), G(6), P(6, -15), G(0), P(3, 17), G(2), G(2), G(5), P(0, 24), G(5), G(4), P(4, -45), G(2), G(6), G(5), P(5, -1), G(2), P(0, 6), G(1), P(6, 43), G(4), P(2, -28), G(5), P(2, 28), P(1, 11), P(0, 1), P(1, -42), G(6), G(5), P(5, 46), P(6, -5), G(5), G(2), G(0), P(1, 6), G(6), P(0, 25), P(0, -25), G(1), G(2), G(6), G(2), G(1), P(3, 39), G(2), P(1, 48), G(2), G(6), P(0, -29), P(4, -29), G(2), P(1, -9), G(6), G(4), P(3, -45), G(6), P(1, -34), P(0, 32), G(1), P(5, -48), P(6, 23), P(3, -7), G(2), P(4, -50), P(2, -17), P(6, 48), P(1, -14), G(3), P(2, 6), P(6, 28), G(0), G(2), G(6), P(5, 5), G(2), G(3), P(3, -45), P(3, -37), G(6), G(6), P(3, -8), P(6, -40), G(2), P(1, -11), P(1, 2), P(2, 13), G(3), P(5, -11), G(0), G(1), G(6), P(6, 35), G(0), P(4, -35), G(0), G(3), P(5, -16), G(0), G(2), P(2, -9), P(4, -21), P(6, 42), G(5), G(4), P(5, 25), P(0, 47), G(1), G(2), P(4, -38), P(6, 29), G(0), G(3), G(1), P(4, 49), G(2), P(2, 12), P(4, 7), P(1, 3), P(5, 1), G(6), G(4), G(2), P(6, -5), P(6, -15), G(5), G(5), G(2), G(4), G(6), P(5, 20), G(2), P(5, 18), P(1, -10), G(4), G(5), P(4, 44), P(5, -11), P(6, -11), P(6, -30), G(5), G(1), P(3, -31), G(6), G(2), P(1, -4), P(5, -8), G(4), G(3), P(4, 45), P(4, -8), P(2, -21), P(1, -7), G(1), G(0), G(1), P(3, 29), P(3, 10), P(2, -2), P(1, 14), P(2, -48), G(5), P(6, 7), P(5, 10), G(5), P(5, 8), G(1), P(3, -8), G(2), G(3), P(5, 26), P(0, -15), G(5), G(6), P(0, -22), P(2, -16), P(3, -45), P(0, 23), G(6), G(2), G(4), P(0, -18), G(2), G(4), P(1, 15), G(1), G(5), G(6), G(2), G(3), P(0, 30), P(3, 4), G(3), G(3), G(6), P(1, -46), G(0), G(6), G(1), G(4), P(6, -30), P(1, 44), P(0, 49), P(0, -6), P(3, -26), G(0), P(6, -2), G(0), G(3), P(4, 18), P(1, -27), P(4, 43), G(6), G(5), P(5, 36), P(3, -43), G(4), G(5), P(0, 29), P(3, -2), G(2), P(4, -47), P(3, -42), G(5), P(2, 37), G(0), P(5, 35), P(0, 47), P(3, -2), P(0, 34), P(4, -17), P(4, 37), G(0), G(3), G(6), P(2, -36), G(4), P(5, 11), G(5), G(0), P(2, 28), G(0), G(4), G(3), G(2), P(6, -17), P(5, -5), P(3, 25), G(0), G(4), G(3), P(2, -6), P(0, 20), P(5, 35), P(1, -7), G(2), G(4), P(2, 21), P(1, -25), G(0), P(2, 6)});

	// ---- big tests ----
	test_big("big: capacity 1000, 1000000 operations over 3000 keys", 1000,
		random_ops(1, 1000000, 3000, 60));
	test_big("big: capacity 50000, 1000000 operations over 80000 keys", 50000,
		random_ops(2, 1000000, 80000, 50));
	test_big("big: capacity 1, 1000000 operations", 1,
		random_ops(3, 1000000, 5, 50));
	{
		// every key is used many times, then new keys keep arriving
		std::vector<Op> ops;
		for (int k = 0; k < 20000; ++k) ops.push_back(P(k, k));
		for (int round = 0; round < 20; ++round)
			for (int k = 0; k < 20000; ++k) ops.push_back(G(k));
		for (int k = 20000; k < 300000; ++k) { ops.push_back(P(k, k)); ops.push_back(G(k)); }
		test_big("big: 20000 frequent keys, then 280000 new keys pass through", 20000, ops);
	}
}

}  // namespace

int main() {
	test_all();
	return 0;
}