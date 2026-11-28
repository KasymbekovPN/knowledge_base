#include <iostream>
#include <cstddef>
#include <string>
#include <vector>
#include <set>
#include <array>
#include <algorithm>
#include <chrono>
#include <random>

namespace {

// Words and prefixes consist of lower-case latin letters and have length >= 1.
// insert adds a word (inserting the same word again changes nothing).
// search: is exactly this word stored?
// starts_with: is there a stored word that begins with this prefix?
// count_with_prefix: how many DIFFERENT stored words begin with this prefix
//   (a stored word is counted when it is equal to the prefix itself).

constexpr std::size_t ALPHABET_SIZE{26};

class Trie {
	struct Node{
		std::array<Node*, ALPHABET_SIZE> children{};
		bool is_end{false};
		int word_count{0};
	};
	
	Node* root_{new Node()};

	static std::size_t conv_idx(const char ch) {
		return static_cast<std::size_t>(ch - 'a');
	}
	
	Node* find_(const std::string& word) const {
		Node* node{root_};
		for (const char ch: word) {
			node = node->children[conv_idx(ch)];
			if (node == nullptr) return nullptr;
		}
		
		return node;
	}

public:
	Trie() = default;
	Trie(const Trie&) = delete;
	Trie(Trie&&) = delete;
	Trie& operator=(const Trie&) = delete;
	Trie& operator=(Trie&&) = delete;
	
	~Trie() {
		std::vector<Node*> buffer{root_};
		while (!buffer.empty()) {
			Node* node{buffer.back()};
			buffer.pop_back();

			for (const auto child: node->children) {
				if (child == nullptr) continue;
				buffer.push_back(child);
			}

			delete node;
		}
	}

    void insert(const std::string& word) {
	    if (search(word)) { return; }

	    Node* node{root_};
	    ++node->word_count;
	    for (const char ch: word) {
		   Node*& child{node->children[conv_idx(ch)]};
		   if (child == nullptr) { child = new Node(); }
		   node = child;
		   ++node->word_count;
	    }
	    node->is_end = true;
    }
    
    bool search(const std::string& word) const {
	    Node* node{find_(word)};
	    return node != nullptr && node->is_end;
	}

    bool starts_with(const std::string& word) const {
	    return find_(word) != nullptr;
	}
    
    int count_with_prefix(const std::string& word) const {
	    Node* node{find_(word)};
	    return node != nullptr ? node->word_count : 0;
	}
};

struct Op {
    char kind;  // 'I' insert, 'S' search, 'P' starts_with, 'C' count_with_prefix
    std::string word;
};

Op I(const std::string& w) { return {'I', w}; }
Op S(const std::string& w) { return {'S', w}; }
Op P(const std::string& w) { return {'P', w}; }
Op C(const std::string& w) { return {'C', w}; }

void report(const std::string& label, bool ok) {
    std::cout << label << ": " << (ok ? "OK" : "FAIL") << '\n';
}

// Independent reference on a sorted set of words.
class Model {
public:
    void insert(const std::string& w) {
        if (words_.insert(w).second) sorted_.clear();
    }
    bool search(const std::string& w) const { return words_.count(w) > 0; }
    bool starts_with(const std::string& p) const { return count(p) > 0; }
    int count(const std::string& p) const {
        if (sorted_.empty()) sorted_.assign(words_.begin(), words_.end());
        // '{' follows 'z', so every word with prefix p lies in [p, p + '{')
        const auto lo = std::lower_bound(sorted_.begin(), sorted_.end(), p);
        const auto hi = std::lower_bound(sorted_.begin(), sorted_.end(), p + '{');
        return static_cast<int>(hi - lo);
    }

private:
    std::set<std::string> words_;
    mutable std::vector<std::string> sorted_;
};

// results: insert -> 0, search/starts_with -> 0 or 1, count -> the count
int apply(Trie& trie, const Op& op) {
    switch (op.kind) {
        case 'I': trie.insert(op.word); return 0;
        case 'S': return trie.search(op.word) ? 1 : 0;
        case 'P': return trie.starts_with(op.word) ? 1 : 0;
        default: return trie.count_with_prefix(op.word);
    }
}

int apply(Model& model, const Op& op) {
    switch (op.kind) {
        case 'I': model.insert(op.word); return 0;
        case 'S': return model.search(op.word) ? 1 : 0;
        case 'P': return model.starts_with(op.word) ? 1 : 0;
        default: return model.count(op.word);
    }
}

void test_script(const std::string& label, const std::vector<Op>& ops) {
    Trie trie;
    Model model;
    bool ok = true;
    for (const Op& op : ops) ok = (apply(trie, op) == apply(model, op)) && ok;
    report(label, ok);
}

void test_big(const std::string& label, const std::vector<Op>& ops) {
    std::vector<int> answers(ops.size());
    const auto start = std::chrono::steady_clock::now();
    {
        Trie trie;
        for (std::size_t i = 0; i < ops.size(); ++i) answers[i] = apply(trie, ops[i]);
    }
    const auto elapsed = std::chrono::steady_clock::now() - start;
    Model model;
    bool correct = true;
    for (std::size_t i = 0; i < ops.size() && correct; ++i) correct = answers[i] == apply(model, ops[i]);
    const bool fast = elapsed < std::chrono::seconds(1);
    report(label + (fast ? "" : " (too slow)"), correct && fast);
}

std::string random_word(std::mt19937& gen, int alphabet, int max_len) {
    std::string w(1 + gen() % static_cast<unsigned>(max_len), 'a');
    for (char& c : w) c = static_cast<char>('a' + gen() % static_cast<unsigned>(alphabet));
    return w;
}

void test_all() {
	test_script("description example",
		{I("apple"), S("apple"), S("app"), P("app"), I("app"), S("app"), C("app"), C("a"), C("b")});
	test_script("empty trie",
		{S("a"), P("a"), C("a")});
	test_script("a prefix is not a word",
		{I("apple"), S("app"), S("appl"), P("app"), P("appl"), P("apple")});
	test_script("a word is not a prefix of a longer query",
		{I("app"), S("apple"), P("apple"), C("apple")});
	test_script("a word and its extension",
		{I("app"), I("apple"), S("app"), S("apple"), C("app"), C("apple"), C("appl")});
	test_script("inserting the same word twice counts once",
		{I("cat"), I("cat"), I("cat"), C("c"), C("cat"), S("cat")});
	test_script("single letter words",
		{I("a"), I("b"), S("a"), S("c"), P("a"), C("a"), C("z")});
	test_script("words with a common prefix",
		{I("car"), I("card"), I("care"), I("cart"), I("cat"), C("car"), C("ca"), C("c"), C("cart"), C("cars")});
	test_script("the first and the last letter of the alphabet",
		{I("a"), I("z"), I("az"), I("za"), I("zzz"), S("zzz"), S("zz"), P("zz"), C("z"), C("a")});
	test_script("prefix counts after many inserts",
		{I("to"), I("tea"), I("ted"), I("ten"), I("i"), I("in"), I("inn"), C("t"), C("te"), C("tea"), C("to"), C("i"), C("in"), C("inn"), C("inns"), C("x")});
	test_script("query longer than any word",
		{I("ab"), S("abcd"), P("abcd"), C("abcd")});
	test_script("query diverges in the middle",
		{I("abcdef"), S("abxdef"), P("abx"), C("abx"), P("abc"), C("abc")});
	test_script("interleaved inserts and queries",
		{I("dog"), C("do"), I("dot"), C("do"), S("do"), I("do"), S("do"), C("do"), C("dog"), C("dot")});
	test_script("long words",
		{I("aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"), I("aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaab"), S("aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"), S("aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"), P("aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"), C("aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"), C("aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaab"), C("aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa")});
	test_script("english words",
		{I("the"), I("quick"), I("brown"), I("fox"), I("jumps"), I("over"), I("the"), I("lazy"), I("dog"), I("pack"), I("my"), I("box"), I("with"), I("five"), I("dozen"), I("liquor"), I("jugs"), S("the"), S("quick"), S("brown"), S("fox"), S("jumps"), S("over"), S("the"), S("lazy"), S("dog"), S("pack"), S("my"), S("box"), S("with"), S("five"), S("dozen"), S("liquor"), S("jugs"), P("th"), P("qu"), P("br"), P("fo"), P("ju"), P("ov"), P("th"), P("la"), P("do"), P("pa"), P("my"), P("bo"), P("wi"), P("fi"), P("do"), P("li"), P("ju"), C("t"), C("q"), C("b"), C("f"), C("j"), C("o"), C("t"), C("l"), C("d"), C("p"), C("m"), C("b"), C("w"), C("f"), C("d"), C("l"), C("j")});
	test_script("random 1, 40 operations over an alphabet of 2 letters",
		{I("ab"), C("bbbb"), I("ba"), C("bba"), I("ba"), I("baaa"), C("a"), C("a"), P("bbab"), P("baba"), I("a"), I("bb"), I("bab"), S("aa"), S("aaa"), S("bb"), C("ba"), C("a"), I("bb"), C("bb"), I("aaba"), S("a"), I("b"), C("aa"), C("bbbb"), I("ab"), C("b"), P("aba"), P("bab"), C("aa"), S("bab"), I("aab"), S("aaab"), I("bbba"), S("ab"), C("babb"), P("a"), S("abb"), C("a"), S("bbb")});
	test_script("random 2, 80 operations over an alphabet of 3 letters",
		{C("bc"), P("ccc"), P("a"), S("baca"), C("babca"), P("b"), I("aaa"), P("accc"), S("cbbaa"), P("bcbbc"), S("cc"), I("bbbc"), I("aabac"), S("baa"), C("b"), I("aba"), P("b"), S("babcb"), S("ab"), S("cac"), S("c"), I("cab"), S("ab"), S("bba"), I("ccba"), S("abbb"), I("bc"), S("acc"), C("caabb"), I("b"), C("bcbbb"), S("b"), I("bcab"), C("ac"), C("a"), I("c"), I("cbac"), S("a"), S("b"), P("baa"), P("aacb"), I("b"), C("c"), I("cba"), P("bb"), P("cbc"), P("c"), I("b"), S("bab"), C("ab"), I("cb"), S("bb"), C("ccb"), S("ababc"), S("ccc"), I("ba"), I("bb"), I("bc"), I("aa"), I("ca"), C("ccac"), I("cbbba"), P("b"), S("acab"), S("b"), C("cb"), I("aaa"), I("bbcaa"), C("cb"), P("a"), C("ccaba"), I("ab"), C("b"), I("bcb"), S("aa"), I("baabc"), I("bc"), S("ab"), C("bac"), C("b")});
	test_script("random 3, 150 operations over an alphabet of 3 letters",
		{I("cccba"), P("b"), P("ca"), I("b"), P("bbabbb"), P("b"), I("cbbabaa"), S("aca"), I("accac"), S("cbcabab"), P("c"), I("bb"), C("acbbaa"), I("acab"), C("aa"), C("cbcb"), S("a"), C("aaab"), I("ba"), P("abab"), C("cabbaba"), I("bababa"), I("cabbbb"), P("aca"), S("cacbbcc"), I("cbccb"), I("abaabcc"), P("babbacb"), I("a"), I("bcaac"), S("bbba"), S("caccac"), S("bccac"), I("ca"), I("bab"), P("caaaacc"), S("caa"), P("c"), P("acaac"), I("c"), P("baa"), S("a"), I("bbcc"), P("bbc"), I("accc"), P("aabbbc"), C("bc"), I("aaabcbc"), I("bacab"), I("cac"), P("acbaa"), S("ab"), P("ccba"), C("ccbcbac"), I("ac"), C("bcbaba"), P("cacaac"), C("ba"), S("a"), S("cbbb"), P("bc"), I("aacaaab"), I("aab"), S("accbcbb"), I("abba"), C("b"), P("cbbb"), C("a"), I("acbbcc"), I("ba"), C("ccbabca"), I("ccaab"), P("b"), I("caabbcb"), I("b"), P("ccc"), S("bba"), I("cc"), C("acbb"), C("acbcac"), I("a"), I("cbbacc"), C("bbc"), C("cc"), I("bab"), I("a"), S("abbc"), C("ccacbca"), I("bacc"), P("a"), P("c"), P("bcbcaa"), C("b"), C("abbbabb"), S("acba"), I("cbb"), C("cababab"), I("aaac"), I("a"), I("accbbca"), C("bc"), C("abab"), S("cc"), I("cccbc"), C("b"), S("aaabbbb"), S("cac"), C("bccbabb"), I("caaa"), C("b"), I("bbcca"), C("ccabbb"), I("cacbcab"), C("b"), I("cc"), P("c"), C("cbccba"), P("acbb"), I("aa"), C("cc"), P("bbccac"), C("bcac"), I("bcacab"), P("bbbcbbb"), I("babb"), I("bc"), C("bb"), P("bc"), P("babbbcc"), I("cccaaaa"), C("bcbb"), I("aaaabb"), I("aca"), C("bb"), C("ac"), P("cabbba"), C("cac"), I("b"), I("bcb"), C("caaab"), C("bccb"), C("b"), C("bcabb"), C("acccbca"), I("ca"), S("c"), I("aacc"), I("accbba"), I("abaaccb"), S("acaabb")});
	test_script("random 4, 300 operations over an alphabet of 3 letters",
		{I("cacba"), P("bc"), P("ccc"), I("babccca"), I("acbcb"), P("acabacba"), I("abcba"), S("babac"), S("ccbbcbc"), P("aaa"), P("aac"), P("b"), I("cbbccba"), C("cbcccaa"), S("acba"), I("ab"), C("abaaaaaa"), I("cab"), P("bcb"), I("aabba"), C("b"), S("bacaba"), I("a"), I("accbbbca"), P("babc"), I("bacac"), I("babb"), P("cb"), C("acc"), C("abaa"), S("bb"), I("cccaabcb"), P("cc"), I("aababa"), P("cca"), I("bac"), P("caccccac"), I("acaa"), P("acbbaba"), I("cbbbbc"), S("bcccaaa"), P("acaacac"), P("aac"), I("aabba"), S("ccccccb"), I("ab"), S("cb"), P("ac"), I("b"), I("bcbcb"), I("abc"), P("bb"), S("cacabcc"), P("cbbbcabb"), S("ab"), I("babbbbbc"), I("aca"), C("caa"), C("cbaac"), S("caacacca"), P("bc"), P("ab"), I("ccaab"), S("aa"), P("bbacbac"), P("ba"), C("bccbaaaa"), S("cbacc"), C("babbabba"), P("cbc"), I("baaaab"), P("cbaaa"), I("a"), P("bc"), C("aca"), S("aabbcc"), I("bba"), I("bca"), I("accccba"), P("bbaa"), S("ccbaacbc"), I("ab"), C("baacb"), C("aaaccc"), P("abbbcaca"), I("bcacacaa"), C("bcacbcbb"), S("aaba"), I("bcbcbaa"), I("bcacccc"), P("a"), I("baca"), I("baacb"), P("bacba"), C("abcaba"), C("c"), P("acaccb"), I("bcbbc"), P("cabbbaca"), I("a"), I("baaacac"), P("bacaaccc"), I("aaaba"), I("bcaac"), S("acabba"), I("cacc"), P("a"), C("aca"), S("cc"), I("bbbbacba"), P("cacab"), I("bbcabc"), C("ccaac"), C("abbbbaca"), P("b"), S("baa"), P("bcb"), S("bcbaab"), I("ca"), P("bcbcc"), I("baab"), S("cabab"), I("bcbc"), P("cbacbac"), I("b"), I("ca"), S("bcbba"), I("cbabcaa"), I("acbcbb"), P("aa"), C("acaccaca"), I("c"), I("bc"), I("ccc"), S("cbcaaaa"), C("babccab"), S("ccaabac"), S("b"), I("accaac"), I("a"), I("bc"), I("acbcca"), I("caacbcba"), C("cccbaa"), C("bccca"), I("bbcbba"), C("ccaca"), S("caccbb"), I("b"), I("cbc"), I("caaaa"), S("a"), P("c"), S("cbc"), I("aacbac"), S("cbba"), P("aa"), I("aa"), I("b"), I("cbbaba"), I("bbaabbca"), C("cabbb"), I("babca"), P("accaaac"), S("acbbc"), C("bbaaca"), P("cb"), I("cbbca"), I("cb"), S("cbbababa"), I("cbb"), I("b"), S("ccbacbcc"), S("bcab"), I("abcbcccc"), I("aab"), C("babac"), S("accbbbb"), S("cc"), I("cc"), C("cbbabbcb"), P("bbccabb"), I("acbbba"), P("cccbc"), C("accccabb"), P("bbabacb"), I("cbacaccc"), I("bab"), P("acaba"), C("bba"), C("baccbb"), C("acccca"), I("baaacaac"), I("ccbaa"), P("c"), P("cacbbaa"), I("acacc"), P("c"), P("aaaabb"), I("bab"), I("bccabcc"), I("ac"), S("ccaccb"), C("aa"), C("ca"), I("cba"), P("bcabb"), I("cbabca"), S("acc"), C("aacbabbc"), P("aaaccbbb"), I("cbb"), I("bbbbaac"), S("aacb"), P("cccb"), C("cbcb"), I("cbcaa"), I("ba"), S("ca"), P("cb"), S("c"), C("c"), S("bca"), I("bbbcc"), I("c"), C("ba"), C("bbbbbaca"), P("abba"), I("a"), C("ca"), P("bcacbcba"), I("caaabcc"), S("c"), I("bba"), P("caacc"), I("babb"), I("b"), S("b"), I("bbbaacbb"), I("bcaaa"), C("acbc"), S("a"), I("b"), I("bac"), I("cccbcaaa"), I("bccbac"), I("abbc"), I("baccaca"), C("caabb"), P("abcab"), C("cc"), S("abaab"), P("abaabacb"), S("bbccaca"), P("cbc"), I("cbcbcc"), C("accbcbb"), I("abbcbacb"), P("bb"), C("cbcabbb"), P("b"), C("aba"), P("acacbbca"), I("cc"), P("aaaacc"), I("bb"), I("bcabc"), I("baa"), C("aacccbb"), S("c"), C("cc"), I("bbbb"), S("baaca"), C("accbbcac"), P("cabbcc"), I("baaaabc"), I("c"), S("cac"), I("bc"), P("b"), S("a"), C("a"), C("a"), I("acacbcca"), I("ccabccab"), I("c"), P("ccaaa"), I("aaccabc"), S("baababca"), C("aaaaaa"), I("bbabbcc"), C("aba"), I("cc"), S("bccccac"), S("c"), I("aa"), I("cbbc"), S("babb"), P("bcabcbcb"), I("baaaca")});

	// ---- big tests ----
	{
		std::mt19937 gen(1);
		std::vector<Op> ops;
		for (int i = 0; i < 100000; ++i) ops.push_back(I(random_word(gen, 5, 12)));
		for (int i = 0; i < 100000; ++i) {
			const std::string w = random_word(gen, 5, 12);
			const auto r = gen() % 3;
			ops.push_back(r == 0 ? S(w) : r == 1 ? P(w) : C(w));
		}
		test_big("big: 100000 words over 5 letters, 100000 queries", ops);
	}
	{
		std::mt19937 gen(2);
		std::vector<Op> ops;
		for (int i = 0; i < 50000; ++i) ops.push_back(I(random_word(gen, 26, 8)));
		for (int i = 0; i < 50000; ++i) {
			const std::string w = random_word(gen, 26, 4);
			ops.push_back(i % 2 == 0 ? P(w) : C(w));
		}
		test_big("big: 50000 words over 26 letters", ops);
	}
	{
		std::mt19937 gen(3);
		std::vector<Op> ops;
		ops.push_back(I(std::string(50000, 'a')));
		ops.push_back(I(std::string(49999, 'a') + 'b'));
		for (int i = 0; i < 300; ++i) {
			const std::string w(1 + gen() % 50000, 'a');
			ops.push_back(i % 3 == 0 ? S(w) : i % 3 == 1 ? P(w) : C(w));
		}
		test_big("big: two words of length 50000, 300 long queries", ops);
	}
	{
		std::vector<Op> ops;
		for (int i = 0; i < 200000; ++i) ops.push_back(I("ab"));
		for (int i = 0; i < 200000; ++i) ops.push_back(i % 2 == 0 ? C("a") : S("ab"));
		test_big("big: the same word inserted 200000 times", ops);
	}
}

}  // namespace

int main() {
	test_all();
	return 0;
}