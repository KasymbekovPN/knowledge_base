#include <iostream>
#include <random>
#include <chrono>
#include <algorithm>
#include <cstddef>
#include <string>
#include <vector>
#include <queue>
#include <climits>

namespace {

// Median of a stream of integers. find_median is called only after at least one add_num.
// For an odd count it is the middle element, for an even count the average of the two middle ones.
class MedianFinder {
	std::priority_queue<int, std::vector<int>, std::greater<>> min_heap{};
	std::priority_queue<int, std::vector<int>> max_heap{};

public:
    void add_num(const int value) {
	    max_heap.push(value);

	    if (!min_heap.empty() && max_heap.top() > min_heap.top()) {
		    const int min_top{min_heap.top()};
		    min_heap.pop();
		    const int max_top{max_heap.top()};
		    max_heap.pop();

		    max_heap.push(min_top);
		    min_heap.push(max_top);
	    }

	    if (min_heap.size() > max_heap.size() + 1) {
			const int min_top{min_heap.top()};
		    min_heap.pop();
		    max_heap.push(min_top);
	    } else if (max_heap.size() > min_heap.size() + 1) {
			const int max_top{max_heap.top()};
		    max_heap.pop();
		    min_heap.push(max_top);
	    }
    }

    double find_median() const {
	    const auto min_s{min_heap.size()};
	    const auto max_s{max_heap.size()};

		if (max_s == 0) {
			return 0.0;
		} else if (max_s == min_s) {
			return (
				static_cast<double>(min_heap.top()) +
				static_cast<double>(max_heap.top())
			) / 2.0;
		} else if (max_s > min_s) {
			return static_cast<double>(max_heap.top());
		}

		return static_cast<double>(min_heap.top());
	}
};

struct Op {
    bool is_add;
    int value;
};

Op A(int v) { return {true, v}; }
Op M() { return {false, 0}; }

void report(const std::string& label, bool ok) {
    std::cout << label << ": " << (ok ? "OK" : "FAIL") << '\n';
}

// Independent reference: a Fenwick tree over the compressed values of the whole script,
// the k-th smallest element is found by descending the tree.
class Model {
public:
    explicit Model(const std::vector<Op>& ops) {
        for (const Op& op : ops) if (op.is_add) values_.push_back(op.value);
        std::sort(values_.begin(), values_.end());
        values_.erase(std::unique(values_.begin(), values_.end()), values_.end());
        tree_.assign(values_.size() + 1, 0);
        top_bit_ = 1;
        while (top_bit_ * 2 <= values_.size()) top_bit_ *= 2;
    }

    void add(int value) {
        const std::size_t pos = static_cast<std::size_t>(
            std::lower_bound(values_.begin(), values_.end(), value) - values_.begin()) + 1;
        for (std::size_t i = pos; i < tree_.size(); i += i & (~i + 1)) ++tree_[i];
        ++count_;
    }

    double median() const {
        if (count_ % 2 == 1) return static_cast<double>(kth((count_ + 1) / 2));
        const long long sum = static_cast<long long>(kth(count_ / 2)) + kth(count_ / 2 + 1);
        return static_cast<double>(sum) / 2.0;
    }

private:
    int kth(std::size_t k) const {
        std::size_t pos = 0;
        for (std::size_t bit = top_bit_; bit > 0; bit /= 2) {
            const std::size_t next = pos + bit;
            if (next < tree_.size() && tree_[next] < k) {
                pos = next;
                k -= tree_[next];
            }
        }
        return values_[pos];
    }

    std::vector<int> values_;
    std::vector<std::size_t> tree_;
    std::size_t top_bit_ = 1;
    std::size_t count_ = 0;
};

void test_script(const std::string& label, const std::vector<Op>& ops) {
    MedianFinder finder;
    Model model(ops);
    bool ok = true;
    for (const Op& op : ops) {
        if (op.is_add) {
            finder.add_num(op.value);
            model.add(op.value);
        } else {
            ok = (finder.find_median() == model.median()) && ok;
        }
    }
    report(label, ok);
}

void test_big(const std::string& label, const std::vector<Op>& ops) {
    std::vector<double> answers(ops.size(), 0.0);
    const auto start = std::chrono::steady_clock::now();
    {
        MedianFinder finder;
        for (std::size_t i = 0; i < ops.size(); ++i) {
            if (ops[i].is_add) finder.add_num(ops[i].value);
            else answers[i] = finder.find_median();
        }
    }
    const auto elapsed = std::chrono::steady_clock::now() - start;
    Model model(ops);
    bool correct = true;
    for (std::size_t i = 0; i < ops.size() && correct; ++i) {
        if (ops[i].is_add) model.add(ops[i].value);
        else correct = answers[i] == model.median();
    }
    const bool fast = elapsed < std::chrono::seconds(1);
    report(label + (fast ? "" : " (too slow)"), correct && fast);
}

// `queries_every`: one find_median after every that many insertions.
std::vector<Op> stream(std::uint32_t seed, int count, int queries_every, int mode) {
    std::mt19937 gen(seed);
    std::vector<Op> ops;
    for (int i = 0; i < count; ++i) {
        int value = 0;
        switch (mode) {
            case 0: value = static_cast<int>(gen()); break;                       // the whole int range
            case 1: value = i; break;                                             // ascending
            case 2: value = count - i; break;                                     // descending
            case 3: value = static_cast<int>(gen() % 5); break;                   // few distinct values
            default: value = (i % 2 == 0) ? INT_MAX - i / 2 : INT_MIN + i / 2; break;  // extremes
        }
        ops.push_back(A(value));
        if ((i + 1) % queries_every == 0) ops.push_back(M());
    }
    return ops;
}

void test_all() {
	test_script("description example",
		{A(1), A(2), M(), A(3), M()});
	test_script("one element",
		{A(5), M()});
	test_script("two elements: the median is the average",
		{A(1), A(2), M()});
	test_script("two equal elements",
		{A(7), A(7), M()});
	test_script("odd count, ascending input",
		{A(1), A(2), A(3), A(4), A(5), M()});
	test_script("even count, ascending input",
		{A(1), A(2), A(3), A(4), M()});
	test_script("descending input",
		{A(5), A(4), A(3), A(2), A(1), M(), A(0), M()});
	test_script("the median after every insertion, ascending",
		{A(1), M(), A(2), M(), A(3), M(), A(4), M(), A(5), M(), A(6), M(), A(7), M(), A(8), M(), A(9), M(), A(10), M()});
	test_script("the median after every insertion, descending",
		{A(10), M(), A(9), M(), A(8), M(), A(7), M(), A(6), M(), A(5), M(), A(4), M(), A(3), M(), A(2), M(), A(1), M()});
	test_script("the median after every insertion, zigzag",
		{A(5), M(), A(-5), M(), A(4), M(), A(-4), M(), A(3), M(), A(-3), M(), A(2), M(), A(-2), M(), A(1), M(), A(-1), M(), A(0), M()});
	test_script("all elements equal",
		{A(3), M(), A(3), M(), A(3), M(), A(3), M(), A(3), M(), A(3), M(), A(3), M(), A(3), M()});
	test_script("many duplicates around the middle",
		{A(1), A(5), A(5), A(5), A(9), M(), A(5), M(), A(1), A(1), A(1), M()});
	test_script("negative values",
		{A(-1), M(), A(-2), M(), A(-3), M(), A(-4), M()});
	test_script("zero in the middle",
		{A(-3), A(3), M(), A(0), M(), A(0), M()});
	test_script("a new element becomes the new middle",
		{A(10), A(20), A(30), M(), A(5), M(), A(40), M(), A(25), M()});
	test_script("the average of two halves is not an integer",
		{A(1), A(2), M(), A(4), M(), A(8), M()});
	test_script("the average of the lowest and the highest int",
		{A(-2147483648), A(2147483647), M()});
	test_script("two highest ints: the sum does not fit into int",
		{A(2147483647), A(2147483647), M(), A(2147483646), M(), A(2147483647), M()});
	test_script("two lowest ints: the sum does not fit into int",
		{A(-2147483648), A(-2147483648), M(), A(-2147483647), M()});
	test_script("extremes on both sides",
		{A(2147483647), A(-2147483648), A(0), M(), A(2147483647), A(-2147483648), M(), A(1), M()});
	test_script("random 1: 30 operations, values from -5 to 5",
		{A(-1), M(), A(4), M(), A(-1), A(-5), A(-2), M(), A(-4), M(), A(2), M(), A(-5), A(5), A(-1), A(-4), M(), M(), M(), M(), A(2), A(-2), A(2), A(-2), M(), A(2), M(), M(), M(), A(-1)});
	test_script("random 2: 60 operations, values from -20 to 20",
		{A(-9), M(), A(17), M(), M(), A(-16), A(9), M(), A(-1), M(), M(), A(-17), A(14), A(16), A(19), M(), M(), A(-19), A(-6), M(), A(11), A(13), M(), A(-3), A(7), M(), A(19), A(-12), M(), A(12), A(-4), A(-5), M(), A(-14), A(-16), A(13), M(), A(-9), A(16), A(6), A(-13), A(-18), A(-1), A(-3), A(-16), M(), M(), A(6), A(-20), M(), M(), A(-13), M(), A(-19), M(), M(), A(6), A(-18), M(), M()});
	test_script("random 3: 120 operations, values from -100 to 100",
		{A(60), M(), A(46), A(9), A(59), M(), A(-97), M(), A(66), A(-23), A(19), M(), A(-84), A(63), M(), A(-66), A(16), A(-74), M(), A(81), A(37), A(-51), A(-7), M(), A(78), A(-83), M(), M(), A(16), A(-97), A(-6), A(-8), M(), M(), A(-98), A(81), A(-5), A(10), M(), M(), A(42), M(), A(79), M(), A(82), A(34), M(), A(87), M(), M(), M(), A(-58), A(-17), M(), A(75), M(), A(22), A(97), A(-63), A(32), M(), A(76), A(88), A(91), A(-53), A(1), A(-51), M(), M(), M(), M(), A(-89), M(), M(), A(71), M(), A(-83), A(25), M(), A(-57), M(), A(-33), M(), A(-12), A(-32), M(), A(-71), M(), A(71), A(-70), A(-74), A(34), M(), A(-42), A(99), M(), A(27), M(), A(-83), M(), M(), A(-25), A(-76), A(-25), A(-57), A(-82), A(16), A(20), M(), A(51), M(), M(), A(74), M(), M(), M(), A(-72), A(-11), A(38), A(77)});
	test_script("random 4: 300 operations, values from -1000 to 1000",
		{A(-153), A(343), A(110), A(-470), A(175), A(176), M(), A(-633), A(13), M(), M(), A(-724), A(649), A(26), M(), A(-379), M(), A(152), M(), A(-72), A(-719), A(1), M(), A(-562), A(477), A(590), M(), A(919), M(), A(885), M(), A(-948), M(), M(), A(483), M(), M(), A(197), A(249), M(), A(-506), A(-553), M(), A(642), A(451), A(657), A(-657), M(), A(-135), A(-65), A(-613), M(), M(), A(108), A(982), M(), M(), M(), A(-234), A(-948), M(), M(), M(), A(267), A(-920), M(), A(323), M(), A(-888), A(-560), A(65), M(), A(158), A(-641), M(), M(), M(), M(), A(248), A(979), M(), M(), A(641), A(-566), A(409), A(305), A(118), A(-170), M(), A(712), M(), A(-920), M(), A(-218), A(-7), A(-996), M(), M(), A(846), M(), M(), A(62), M(), A(-399), A(-833), M(), A(-265), M(), A(-951), A(-401), M(), M(), M(), A(-869), A(71), M(), M(), A(-258), A(-552), M(), M(), A(-801), A(71), A(-594), A(849), A(96), A(451), A(502), A(-698), A(-402), A(-600), A(-263), A(644), A(-796), A(-643), M(), A(277), A(-712), M(), M(), M(), A(-152), M(), A(-611), A(135), A(-199), A(470), A(346), A(339), M(), A(-83), A(-445), A(150), A(417), A(818), A(-649), M(), A(-340), A(902), M(), A(-815), M(), A(-352), A(-99), A(-906), M(), A(-98), A(-680), A(-434), A(99), M(), M(), A(-809), A(-762), A(-442), A(-889), M(), M(), M(), A(-556), A(514), A(179), M(), A(367), M(), A(-980), A(374), M(), A(-764), A(-790), M(), M(), A(-18), M(), A(248), M(), A(-997), A(-344), A(-924), A(-393), M(), A(827), A(876), A(3), M(), M(), M(), A(910), A(718), A(213), A(-125), A(-485), A(435), A(-279), A(-759), A(545), A(398), A(-451), A(-913), A(66), M(), A(-524), A(-121), M(), A(-480), A(406), A(351), A(894), A(726), A(525), M(), A(285), A(972), M(), A(-240), A(-620), A(133), A(329), A(-696), M(), A(-950), A(-76), M(), A(-179), A(76), M(), A(891), A(-30), M(), A(-585), M(), M(), A(101), A(72), A(494), A(-915), M(), M(), M(), A(-979), A(-648), M(), A(-196), A(-791), A(-317), A(751), M(), A(-152), A(834), M(), A(75), A(38), M(), A(-281), M(), A(-105), M(), M(), A(-187), A(280), A(244), M(), A(-88), A(832), M(), A(798), A(906), A(880), M(), M(), A(-440), M(), A(445), A(-203), M(), M(), M(), M(), A(256), A(-491)});
	test_script("random 5: 300 operations, values from -3 to 3",
		{A(-2), M(), A(-1), M(), A(2), A(-3), A(2), M(), M(), A(0), M(), A(2), A(2), M(), M(), A(1), A(1), A(-2), A(0), M(), A(-3), M(), A(-3), M(), A(-3), A(-3), A(1), A(0), A(-1), M(), M(), A(1), M(), A(-3), A(-3), M(), M(), A(-3), A(0), A(-2), A(3), A(0), A(2), A(1), A(0), A(0), A(3), A(0), A(-1), A(-2), M(), A(-3), M(), A(-3), M(), A(-1), A(1), A(1), M(), A(-1), A(-1), M(), A(0), M(), M(), M(), M(), A(0), A(1), A(2), A(1), M(), A(-3), A(-2), M(), A(-1), A(0), A(-3), A(2), A(1), A(1), A(-3), M(), M(), M(), A(3), A(-3), A(2), M(), A(1), M(), A(0), A(3), M(), A(3), M(), A(0), A(2), A(1), M(), M(), A(-2), A(0), A(-3), M(), M(), M(), A(1), M(), M(), M(), A(-2), M(), A(1), A(2), M(), M(), A(-1), A(0), M(), A(2), A(-3), A(-1), A(-1), A(-2), A(2), A(0), M(), A(0), A(2), A(2), A(2), A(-1), A(-1), A(-1), A(-1), M(), M(), M(), M(), A(1), M(), A(2), M(), A(0), M(), A(2), A(2), A(-2), A(-1), A(-1), A(3), M(), M(), M(), A(1), M(), A(-3), A(-1), M(), M(), M(), A(-1), M(), A(-2), A(-1), A(0), M(), A(-2), M(), M(), M(), A(-1), A(0), M(), A(-1), M(), M(), M(), A(2), A(-1), M(), A(1), A(-2), A(0), M(), A(0), M(), A(0), A(3), A(1), M(), M(), A(1), M(), M(), A(-3), M(), M(), A(-3), M(), A(-2), M(), A(3), A(-2), A(-2), A(-2), M(), A(0), A(3), A(3), M(), M(), M(), A(2), A(0), A(-2), A(0), A(-2), M(), M(), A(-3), M(), M(), A(0), M(), A(-1), M(), A(1), M(), M(), A(3), A(-2), M(), A(3), M(), A(-2), M(), M(), A(3), A(1), A(3), M(), A(1), M(), A(-1), M(), M(), A(1), M(), M(), A(-3), A(2), M(), M(), M(), M(), A(1), A(2), A(1), A(-2), A(0), A(3), M(), M(), A(-2), A(-1), A(3), A(-1), A(1), M(), A(-1), A(-1), A(-3), M(), M(), M(), M(), M(), A(-3), M(), A(-2), A(2), M(), A(2), A(0), A(1), A(2), A(2), A(3), M(), A(-3), A(-2), A(2), A(-2), A(3), A(-1), A(0), A(2), A(-3)});
	test_script("random 6: 300 operations, values from -2147483648 to 2147483647",
		{A(-1726090247), M(), M(), A(-323599333), A(-491236571), M(), A(1771682621), A(92270606), M(), A(1287961856), A(374822524), A(666148843), A(1422447744), A(-494652701), A(-572997322), A(-365984616), M(), M(), M(), A(-1912307136), A(1004750358), M(), M(), M(), A(273216726), A(2074356911), A(1219740780), M(), M(), A(-281579904), M(), M(), A(-939952379), A(-1499010087), M(), A(231172315), A(473324418), A(-577933775), A(1873720967), M(), A(-1655769646), M(), A(-84443985), M(), A(1816629135), M(), A(-976186762), A(648836706), A(-1034222650), A(1819995223), A(-253317586), A(1152173573), M(), M(), A(-189636085), A(196029007), A(1326168983), M(), M(), A(-400140568), M(), A(1183155853), A(428081537), A(-339275416), M(), A(1908488241), A(835841871), A(1308807540), M(), M(), M(), A(245799779), M(), M(), M(), M(), A(-150935572), A(-753636773), A(-2067366493), A(-1753460058), A(2055180262), A(304724745), A(1442255795), M(), M(), A(80550343), M(), A(-1584967901), M(), M(), A(-153969322), M(), A(-936306371), M(), M(), A(554820192), A(1923767307), A(1346785139), M(), A(-315981561), M(), M(), M(), A(-831727530), M(), M(), M(), M(), M(), A(2020041312), M(), A(-1878049872), A(-954355351), A(-688152649), A(1097171444), A(421664119), A(1773315680), A(-1215476949), A(1744866185), M(), M(), M(), A(-1650696262), A(-2082643895), A(1431289699), M(), A(1792326384), A(-855059462), M(), A(-1235070947), A(753505016), M(), M(), A(-1839326879), M(), A(1456224433), M(), A(-239102845), M(), M(), A(-1299639523), A(202553097), A(-834451920), M(), A(-2024618361), A(1596276805), M(), A(-735204520), A(-528049157), A(-1208986934), A(1789441511), M(), A(913814568), A(-634495976), A(1176447968), A(-1703184115), A(2140535202), A(-1666834507), A(-2034423628), A(1019798575), M(), M(), M(), A(-829005080), M(), A(-1517492034), A(-299100452), A(287981914), M(), A(-410814883), A(2091735794), A(56083088), A(-699484206), A(-1182327917), A(-1415818689), A(347926251), M(), A(-1899374946), A(1731983938), M(), A(-187918302), A(1378172529), M(), M(), A(1585216246), A(-349671738), M(), A(1198263234), A(1408541066), A(-1586420368), A(-786928382), M(), M(), M(), A(-1389880684), A(1515343155), M(), M(), A(1469234124), A(-737145398), M(), A(2045026268), A(-722476639), A(-2135416328), A(-1315895099), M(), A(28271025), M(), A(-87939365), A(1871462694), A(-723465901), A(841941526), M(), A(1689554777), A(1544187125), A(256407358), M(), M(), A(-2139235871), M(), M(), A(2013505927), A(-587919292), M(), M(), M(), A(1399031138), A(-1863347744), M(), A(-159500148), M(), M(), A(1062736145), A(470990942), A(-1894815470), A(-921808979), M(), M(), A(1320151893), A(-1712880643), A(712451851), M(), A(-1972510677), A(-77607317), A(-1515861002), A(231129514), M(), M(), M(), A(1609596283), A(-735352757), A(-1864237531), A(374047894), M(), A(293171665), A(1632900932), A(844369361), A(158044538), M(), M(), A(607887794), M(), M(), A(257015388), A(-1415510252), A(-1806928138), A(-197367491), A(2067009741), A(1946152556), A(-1141301886), M(), A(-387140060), A(495538392), A(-1867943611), M(), A(-998780268), A(-1220649538), A(771716552), A(-815186187), M(), M(), A(-1270863996), A(910574451), A(-1306237979), A(932963780), A(552414986), M(), A(-1204474998), A(213169839), M(), A(-1756008901), A(1910491024), A(131257722), A(-1458348424), M(), A(1480880460), A(1159862894), A(-1109333535), A(1002875930), M()});

	// ---- big tests ----
	test_big("big: 300000 random values, median after every insertion", stream(1, 300000, 1, 0));
	test_big("big: 300000 ascending values, median after every insertion", stream(2, 300000, 1, 1));
	test_big("big: 300000 descending values, median after every insertion", stream(3, 300000, 1, 2));
	test_big("big: 300000 values out of 5 distinct, median after every insertion", stream(4, 300000, 1, 3));
	test_big("big: 300000 extreme values, median after every insertion", stream(5, 300000, 1, 4));
	test_big("big: 1000000 random values, median every 10 insertions", stream(6, 1000000, 10, 0));
}

}  // namespace

int main() {
	test_all();
	return 0;
}