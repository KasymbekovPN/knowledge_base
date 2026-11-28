#include <iostream>
#include <chrono>
#include <random>
#include <algorithm>
#include <random>
#include <cstddef>
#include <string>
#include <vector>

namespace {

// pop, top, get_min and get_max are called only on a non-empty stack.
class MinMaxStack {
	struct Node {
		int value;
		int min;
		int max;
	};
	
	std::vector<Node> storage_{};

public:
    void push(const int value) {
	    if (storage_.empty()) {
		    storage_.push_back({value, value, value});
		    return;
		}

		const auto& back{storage_.back()};
		storage_.push_back({
			value,
			std::min(back.min, value),
			std::max(back.max, value)
		});
    }

    void pop() {
	    if (storage_.empty()) { return; }
	    storage_.pop_back();
    }

    int top() const {
	    return storage_.empty() ? -1 : storage_.back().value;
    }
    
    int get_min() const {
	    return storage_.empty() ? -1 : storage_.back().min;
	}

    int get_max() const {
	    return storage_.empty() ? -1 : storage_.back().max;
	}
};

struct Op {
    char kind;  // 'P' push, 'O' pop, 'T' top, 'N' get_min, 'X' get_max
    int value;
};

Op P(int v) { return {'P', v}; }
Op O() { return {'O', 0}; }
Op T() { return {'T', 0}; }
Op N() { return {'N', 0}; }
Op X() { return {'X', 0}; }

void report(const std::string& label, bool ok) {
    std::cout << label << ": " << (ok ? "OK" : "FAIL") << '\n';
}

// Applies the operation; results of pop/push are 0.
int apply(MinMaxStack& s, const Op& op) {
    switch (op.kind) {
        case 'P': s.push(op.value); return 0;
        case 'O': s.pop(); return 0;
        case 'T': return s.top();
        case 'N': return s.get_min();
        default: return s.get_max();
    }
}

// Reference answers: a plain vector, minimum and maximum found by a linear scan.
std::vector<int> expected_answers(const std::vector<Op>& ops) {
    std::vector<int> data;
    std::vector<int> answers(ops.size(), 0);
    for (std::size_t i = 0; i < ops.size(); ++i) {
        switch (ops[i].kind) {
            case 'P': data.push_back(ops[i].value); break;
            case 'O': data.pop_back(); break;
            case 'T': answers[i] = data.back(); break;
            case 'N': answers[i] = *std::min_element(data.begin(), data.end()); break;
            default: answers[i] = *std::max_element(data.begin(), data.end()); break;
        }
    }
    return answers;
}

void test_script(const std::string& label, const std::vector<Op>& ops) {
    const std::vector<int> expected = expected_answers(ops);
    MinMaxStack s;
    bool ok = true;
    for (std::size_t i = 0; i < ops.size(); ++i) {
        const int got = apply(s, ops[i]);
        if (ops[i].kind != 'P' && ops[i].kind != 'O' && got != expected[i]) ok = false;
    }
    report(label, ok);
}

// For big tests the expected answers come from prefix minima/maxima kept next to the data.
void test_big(const std::string& label, const std::vector<Op>& ops) {
    std::vector<int> answers(ops.size(), 0);
    const auto start = std::chrono::steady_clock::now();
    {
        MinMaxStack s;
        for (std::size_t i = 0; i < ops.size(); ++i) answers[i] = apply(s, ops[i]);
    }
    const auto elapsed = std::chrono::steady_clock::now() - start;

    std::vector<int> data, mins, maxs;
    bool correct = true;
    for (std::size_t i = 0; i < ops.size() && correct; ++i) {
        switch (ops[i].kind) {
            case 'P':
                data.push_back(ops[i].value);
                mins.push_back(mins.empty() ? ops[i].value : std::min(mins.back(), ops[i].value));
                maxs.push_back(maxs.empty() ? ops[i].value : std::max(maxs.back(), ops[i].value));
                break;
            case 'O': data.pop_back(); mins.pop_back(); maxs.pop_back(); break;
            case 'T': correct = answers[i] == data.back(); break;
            case 'N': correct = answers[i] == mins.back(); break;
            default: correct = answers[i] == maxs.back(); break;
        }
    }
    const bool fast = elapsed < std::chrono::seconds(1);
    report(label + (fast ? "" : " (too slow)"), correct && fast);
}

void test_all() {
	test_script("description example",
		{P(-2), P(0), P(-3), N(), X(), O(), T(), N(), X()});
	test_script("one element",
		{P(5), T(), N(), X(), O()});
	test_script("min changes on push",
		{P(5), N(), P(3), N(), P(4), N(), P(1), N(), P(2), N()});
	test_script("max changes on push",
		{P(1), X(), P(3), X(), P(2), X(), P(7), X(), P(5), X()});
	test_script("pop restores the previous minimum",
		{P(5), P(3), P(1), N(), O(), N(), O(), N(), O()});
	test_script("pop restores the previous maximum",
		{P(1), P(3), P(7), X(), O(), X(), O(), X(), O()});
	test_script("duplicate minimum: popping one copy keeps the other",
		{P(2), P(1), P(1), N(), O(), N(), O(), N()});
	test_script("duplicate maximum: popping one copy keeps the other",
		{P(2), P(9), P(9), X(), O(), X(), O(), X()});
	test_script("equal elements only",
		{P(4), P(4), P(4), N(), X(), O(), N(), X(), O(), N(), X()});
	test_script("increasing sequence",
		{P(1), P(2), P(3), P(4), P(5), P(6), P(7), P(8), P(9), P(10), N(), X(), O(), O(), N(), X()});
	test_script("decreasing sequence",
		{P(10), P(9), P(8), P(7), P(6), P(5), P(4), P(3), P(2), P(1), N(), X(), O(), O(), N(), X()});
	test_script("zigzag",
		{P(1), P(10), P(2), P(9), P(3), N(), X(), O(), N(), X(), O(), N(), X(), O(), N(), X()});
	test_script("negative values",
		{P(-1), P(-5), P(-3), N(), X(), O(), O(), N(), X()});
	test_script("zero",
		{P(0), P(-1), P(1), N(), X(), O(), O(), N(), X()});
	test_script("the lowest and the highest int",
		{P(-2147483648), P(2147483647), N(), X(), T(), O(), N(), X(), T()});
	test_script("min and max span the full int range",
		{P(2147483647), P(-2147483648), P(0), N(), X(), O(), N(), X(), O(), N(), X()});
	test_script("the extremes are pushed repeatedly",
		{P(-2147483648), P(-2147483648), P(2147483647), P(2147483647), N(), X(), O(), O(), N(), X(), O(), N(), X()});
	test_script("push after pop",
		{P(3), P(1), O(), P(2), N(), X(), T(), O(), N(), X()});
	test_script("top does not change the stack",
		{P(2), P(1), T(), T(), N(), X(), T()});
	test_script("the stack becomes empty and is used again",
		{P(1), O(), P(7), N(), X(), T(), O(), P(-7), N(), X()});
	test_script("random 1, 20 operations, values from -3 to 3",
		{P(1), N(), N(), O(), P(1), T(), O(), P(1), P(1), P(-2), P(2), P(-3), O(), X(), P(-3), T(), P(1), O(), P(0), N()});
	test_script("random 2, 40 operations, values from -5 to 5",
		{P(3), P(5), O(), T(), O(), P(-5), P(3), O(), P(5), P(2), N(), N(), O(), P(-2), P(-1), P(5), O(), P(4), P(-2), T(), P(-1), P(4), O(), N(), O(), P(0), N(), P(2), O(), P(3), P(5), P(2), N(), T(), O(), X(), N(), X(), P(4), P(3)});
	test_script("random 3, 100 operations, values from -10 to 10",
		{P(-10), O(), P(4), P(-2), P(3), P(3), O(), N(), P(-3), X(), X(), P(-1), P(-4), X(), T(), P(-1), X(), N(), P(3), N(), P(4), T(), O(), P(-7), O(), N(), P(9), X(), P(-1), T(), P(-10), P(-10), P(8), T(), N(), X(), P(3), P(2), X(), P(-2), O(), T(), P(2), P(5), X(), O(), O(), P(-7), P(-5), X(), X(), P(1), T(), X(), O(), P(-1), O(), P(5), T(), P(8), O(), P(3), O(), P(2), T(), O(), P(9), P(6), P(0), P(8), P(-3), O(), O(), P(3), N(), O(), P(10), O(), X(), P(-6), T(), P(10), P(5), P(3), P(7), P(-1), P(1), P(-9), O(), P(-3), P(-5), P(7), P(3), X(), O(), O(), N(), P(9), P(-4), O()});
	test_script("random 4, 300 operations, values from -1000 to 1000",
		{P(-369), O(), P(-136), O(), P(-839), X(), P(654), T(), P(-502), T(), P(971), P(366), O(), P(-953), N(), O(), N(), P(943), T(), O(), P(680), T(), O(), O(), X(), O(), O(), P(66), P(661), O(), P(-36), T(), N(), P(109), P(-835), P(-873), P(-341), O(), O(), P(937), P(786), T(), P(-520), O(), X(), X(), T(), O(), O(), P(272), N(), P(-761), P(-624), P(110), P(-616), P(286), O(), O(), P(-505), T(), X(), P(-357), N(), O(), O(), P(581), P(-248), X(), N(), P(215), P(-915), T(), O(), P(-276), X(), O(), O(), P(562), O(), O(), N(), P(459), O(), O(), P(-387), P(150), P(104), P(-951), T(), N(), P(-763), O(), P(342), P(-680), O(), T(), P(146), P(730), P(271), N(), O(), O(), O(), X(), O(), O(), P(168), X(), O(), P(-682), P(-134), O(), O(), P(-509), N(), T(), T(), P(393), T(), T(), P(-31), N(), P(-989), X(), O(), P(7), P(401), O(), P(-627), O(), T(), X(), O(), N(), O(), X(), P(963), T(), O(), N(), P(154), P(-399), N(), P(844), N(), T(), P(-243), O(), O(), P(689), P(506), O(), T(), X(), P(498), O(), O(), T(), P(537), O(), O(), P(-638), P(852), X(), O(), O(), O(), X(), T(), P(-474), P(667), P(-88), O(), P(-418), P(208), O(), X(), O(), O(), O(), P(802), P(-518), N(), P(-917), O(), P(-181), P(-666), O(), P(-351), P(-503), O(), N(), P(-364), P(576), O(), N(), P(255), P(687), N(), N(), P(-23), P(-146), P(238), P(705), P(-291), O(), P(709), X(), X(), O(), T(), T(), P(-366), P(139), O(), P(-947), T(), X(), P(281), X(), O(), O(), P(-408), X(), O(), P(-790), P(884), P(520), P(431), P(-333), N(), P(-624), P(-645), P(86), N(), T(), T(), O(), O(), P(901), P(60), P(-609), P(897), N(), P(940), N(), N(), P(139), T(), O(), P(-908), P(-167), N(), O(), X(), O(), X(), P(-575), O(), P(978), X(), P(-743), O(), P(392), P(195), T(), O(), P(64), P(-470), P(342), N(), O(), O(), P(-119), P(709), P(655), P(618), T(), T(), O(), T(), O(), O(), P(986), N(), P(-137), T(), P(291), P(-615), X(), X(), O(), P(-840), P(290), P(-525), P(-573), P(-829), P(920), X(), O()});
	test_script("random 5, 300 operations, values from -2 to 2",
		{P(2), P(-2), P(-2), O(), P(-2), P(0), P(-1), O(), P(0), T(), P(-1), N(), T(), P(2), O(), P(0), N(), X(), P(1), P(-2), P(-1), P(0), X(), T(), P(1), P(1), O(), P(1), T(), T(), T(), N(), X(), P(0), T(), P(0), T(), O(), P(-1), P(-1), P(1), P(-1), N(), P(1), O(), P(1), T(), O(), P(0), P(0), X(), N(), T(), P(1), O(), O(), P(2), O(), T(), P(2), P(1), T(), O(), P(0), P(1), X(), P(-1), N(), O(), O(), O(), P(1), P(2), T(), P(2), X(), P(-2), N(), X(), N(), T(), N(), P(-1), P(0), X(), P(1), T(), T(), N(), P(-2), N(), X(), P(1), N(), P(1), O(), X(), P(-2), P(1), P(-2), P(0), T(), P(-1), X(), O(), O(), O(), N(), N(), P(2), N(), T(), O(), P(1), O(), P(2), O(), P(2), P(1), P(-2), T(), P(-1), X(), P(-2), O(), O(), N(), P(0), P(-2), O(), P(-2), N(), P(1), T(), P(-2), O(), N(), T(), P(-2), X(), X(), T(), O(), O(), P(1), O(), P(-1), O(), P(0), N(), O(), P(-2), P(-1), T(), O(), X(), P(0), P(1), P(-1), P(-2), T(), O(), O(), P(-1), O(), P(1), O(), N(), P(-1), T(), T(), T(), X(), P(0), P(-2), N(), O(), O(), N(), P(1), P(-1), P(-1), P(0), P(-2), T(), O(), P(-1), X(), T(), O(), P(-2), P(1), O(), N(), P(-1), P(0), P(-2), P(1), O(), P(0), P(1), N(), P(-2), X(), O(), O(), P(0), O(), P(-2), X(), P(0), O(), O(), P(-2), P(2), P(-1), N(), N(), T(), X(), O(), O(), O(), P(-1), T(), O(), P(1), P(-2), T(), P(1), O(), P(0), P(0), P(1), T(), P(0), T(), O(), P(-1), X(), T(), P(2), P(-2), P(-2), P(-1), T(), T(), O(), X(), P(-2), T(), P(1), O(), X(), O(), N(), P(2), O(), X(), T(), P(2), P(0), P(1), P(-2), O(), O(), P(2), N(), O(), O(), P(-1), O(), P(-2), P(0), X(), P(-1), X(), O(), N(), X(), T(), X(), O(), O(), N(), P(-2), P(0), P(1), X(), P(2), O(), T(), T(), P(-1), X(), P(0), P(0), O(), P(-2), O()});

	// ---- big tests ----
	{
		std::vector<Op> ops;
		for (int i = 0; i < 50000; ++i) ops.push_back(P(i));
		for (int i = 0; i < 50000; ++i) { ops.push_back(N()); ops.push_back(X()); ops.push_back(O()); }
		test_big("big: 50000 pushes, then get_min, get_max and pop on every step", ops);
	}
	{
		std::vector<Op> ops;
		for (int i = 0; i < 50000; ++i) ops.push_back(P(50000 - i));
		for (int i = 0; i < 50000; ++i) { ops.push_back(X()); ops.push_back(N()); ops.push_back(O()); }
		test_big("big: 50000 decreasing pushes, queries while popping", ops);
	}
	{
		std::mt19937 gen(1);
		std::vector<Op> ops;
		std::size_t size = 0;
		for (int i = 0; i < 1000000; ++i) {
			const auto r = gen() % 100;
			if (size == 0 || r < 40) {
				ops.push_back(P(static_cast<int>(gen())));
				++size;
			} else if (r < 65) {
				ops.push_back(O());
				--size;
			} else {
				ops.push_back(r < 80 ? T() : r < 90 ? N() : X());
			}
		}
		test_big("big: 1000000 random operations over the full int range", ops);
	}
	{
		std::mt19937 gen(2);
		std::vector<Op> ops;
		std::size_t size = 0;
		for (int i = 0; i < 1000000; ++i) {
			const auto r = gen() % 100;
			if (size == 0 || r < 50) {
				ops.push_back(P(static_cast<int>(gen() % 5)));  // many duplicates
				++size;
			} else if (r < 75) {
				ops.push_back(O());
				--size;
			} else {
				ops.push_back(r < 88 ? N() : X());
			}
		}
		test_big("big: 1000000 random operations, only 5 distinct values", ops);
	}
}

}  // namespace

int main() {
	test_all();
	return 0;
}