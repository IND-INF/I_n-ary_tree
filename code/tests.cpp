#include "tests.h"
#include "nary_tree/NaryTree.h"

#include <iostream>

namespace {

int g_total = 0;
int g_failed = 0;

#define CHECK(cond, msg)                                                \
    do {                                                                \
        ++g_total;                                                      \
        if (!(cond)) {                                                  \
            ++g_failed;                                                 \
            std::cerr << "[FAIL] " << __FILE__ << ":" << __LINE__       \
                      << " — " << (msg) << "\n";                        \
        }                                                               \
    } while (0)

#define CHECK_THROWS(expr, exc_type)                                    \
    do {                                                                \
        ++g_total;                                                      \
        bool ok_ = false;                                               \
        try { (void)(expr); }                                           \
        catch (const exc_type&) { ok_ = true; }                         \
        catch (...) { }                                                 \
        if (!ok_) {                                                     \
            ++g_failed;                                                 \
            std::cerr << "[FAIL] " << __FILE__ << ":" << __LINE__       \
                      << " — expected " #exc_type " from: " #expr "\n"; \
        }                                                               \
    } while (0)

nary_tree::NaryTree<int>* buildReferenceTree() {
    nary_tree::NaryTree<int>* t = new nary_tree::NaryTree<int>(3);
    t->insertRoot(1);
    t->insert(2, 1, 0);
    t->insert(3, 1, 1);
    t->insert(4, 1, 2);
    t->insert(5, 2, 0);
    t->insert(6, 2, 1);
    t->insert(7, 4, 1);
    return t;
}

std::string collectTraversal(const nary_tree::NaryTree<int>& t, nary_tree::TraversalOrder order) {
    std::string result;
    t.traverse(order, [&result](const int& v) {
        if (!result.empty()) result += ",";
        result += std::to_string(v);
    });
    return result;
}

void testConstructor() {
    nary_tree::NaryTree<int> t(3);
    CHECK(t.getN() == 3, "getN returns 3");

    nary_tree::NaryTree<int> unary(1);
    unary.insertRoot(10);
    unary.insert(20, 10, 0);
    CHECK(unary.toStringFixed() == "10(20(_))", "unary tree works");

    CHECK_THROWS(nary_tree::NaryTree<int>(0), nary_tree::InvalidNException);
}

void testCopyConstructor() {
    nary_tree::NaryTree<int>* orig = buildReferenceTree();
    nary_tree::NaryTree<int> copy(*orig);

    CHECK(copy.getN() == orig->getN(), "copy preserves n");
    CHECK(copy.toStringFixed() == orig->toStringFixed(), "copy equals original");

    copy.remove(2);
    CHECK(!copy.contains(2), "copy modified independently");
    CHECK(orig->contains(2), "original unchanged after copy modification");

    orig->insert(8, 3, 0);
    CHECK(orig->contains(8), "original modified");
    CHECK(!copy.contains(8), "copy unchanged");

    delete orig;
}

void testAssignment() {
    nary_tree::NaryTree<int>* src = buildReferenceTree();
    nary_tree::NaryTree<int> dst(2);
    dst.insertRoot(100);

    dst = *src;
    CHECK(dst.getN() == 3, "n updated after assignment");
    CHECK(dst.toStringFixed() == src->toStringFixed(), "dst equals src");

    dst = dst;
    CHECK(dst.toStringFixed() == src->toStringFixed(), "self-assignment safe");

    delete src;
}

void testProperties() {
    nary_tree::NaryTree<int> t(5);
    CHECK(t.getN() == 5, "getN");
    CHECK(t.empty(), "empty on new");

    t.insertRoot(1);
    CHECK(!t.empty(), "not empty after insertRoot");

    t.clear();
    CHECK(t.empty(), "empty after clear");
    CHECK(t.getN() == 5, "n preserved after clear");
}

void testInsertRoot() {
    nary_tree::NaryTree<int> t(3);
    t.insertRoot(42);
    CHECK(!t.empty(), "root inserted");
    CHECK(t.contains(42), "root value present");
    CHECK_THROWS(t.insertRoot(1), nary_tree::RootAlreadyExistsException);
}

void testInsert() {
    nary_tree::NaryTree<int> t(3);
    CHECK_THROWS(t.insert(1, 0, 0), nary_tree::EmptyTreeException);

    t.insertRoot(1);
    CHECK_THROWS(t.insert(2, 99, 0), nary_tree::NodeNotFoundException);
    CHECK_THROWS(t.insert(2, 1, 5), nary_tree::ChildIndexException);

    t.insert(2, 1, 0);
    CHECK(t.contains(2), "child inserted");
    CHECK_THROWS(t.insert(3, 1, 0), nary_tree::ChildOccupiedException);
}

void testContains() {
    nary_tree::NaryTree<int>* t = buildReferenceTree();
    CHECK(t->contains(1), "root found");
    CHECK(t->contains(7), "leaf found");
    CHECK(!t->contains(100), "missing not found");
    delete t;

    nary_tree::NaryTree<int> empty(3);
    CHECK(!empty.contains(1), "empty tree contains nothing");
}

void testRemove() {
    nary_tree::NaryTree<int>* t = buildReferenceTree();
    t->remove(5);
    CHECK(!t->contains(5), "leaf removed");
    CHECK(t->contains(6), "sibling retained");

    t->remove(2);
    CHECK(!t->contains(2), "subtree root removed");
    CHECK(!t->contains(6), "subtree child removed");

    t->remove(1);
    CHECK(t->empty(), "root removal empties tree");

    CHECK_THROWS(t->remove(1), nary_tree::EmptyTreeException);
    delete t;

    nary_tree::NaryTree<int>* t2 = buildReferenceTree();
    CHECK_THROWS(t2->remove(100), nary_tree::NodeNotFoundException);
    delete t2;
}

void testTraverse() {
    nary_tree::NaryTree<int>* t = buildReferenceTree();

    const std::string kpl = collectTraversal(*t, nary_tree::TraversalOrder::RootLeftRight);
    CHECK(kpl == "1,2,5,6,3,4,7", "RootLeftRight: " + kpl);

    const std::string kpl2 = collectTraversal(*t, nary_tree::TraversalOrder::RootRightLeft);
    CHECK(kpl2 == "1,4,7,3,2,6,5", "RootRightLeft: " + kpl2);

    const std::string lpk = collectTraversal(*t, nary_tree::TraversalOrder::LeftRightRoot);
    CHECK(lpk == "5,6,2,3,7,4,1", "LeftRightRoot: " + lpk);

    const std::string plk = collectTraversal(*t, nary_tree::TraversalOrder::RightLeftRoot);
    CHECK(plk == "7,4,3,6,5,2,1", "RightLeftRoot: " + plk);

    nary_tree::NaryTree<int> empty(3);
    int count = 0;
    empty.traverse(nary_tree::TraversalOrder::RootLeftRight, [&count](const int&) { ++count; });
    CHECK(count == 0, "empty traverse makes no callbacks");

    delete t;
}

void testMap() {
    nary_tree::NaryTree<int>* t = buildReferenceTree();

    nary_tree::NaryTree<std::string>* mapped = t->map<std::string>(
        [](const int& v) { return "<" + std::to_string(v) + ">"; });
    CHECK(mapped != nullptr, "map result not null");
    CHECK(mapped->getN() == 3, "map preserves n");
    CHECK(mapped->contains("<1>"), "map applied to root");
    CHECK(mapped->contains("<7>"), "map applied to leaf");
    delete mapped;

    nary_tree::NaryTree<double>* dmapped = t->map<double>(
        [](const int& v) { return static_cast<double>(v) * 0.5; });
    CHECK(dmapped != nullptr, "map to double");
    CHECK(dmapped->contains(0.5), "map to double root");
    CHECK(dmapped->contains(3.5), "map to double leaf");
    delete dmapped;

    delete t;

    nary_tree::NaryTree<int> empty(3);
    nary_tree::NaryTree<int>* em = empty.map<int>([](const int& v) { return v; });
    CHECK(em == nullptr, "map on empty returns nullptr");
}

void testWhere() {
    {
        nary_tree::NaryTree<int> empty(3);
        nary_tree::NaryTree<int>* r = empty.where([](const int&) { return true; });
        CHECK(r == nullptr, "where: empty tree → nullptr");
        delete r;
    }

    {
        nary_tree::NaryTree<int>* t = buildReferenceTree();
        nary_tree::NaryTree<int>* r = t->where([](const int& v) { return v > 10; });
        CHECK(r == nullptr, "where: root fails → nullptr");
        delete r;
        delete t;
    }

    {
        nary_tree::NaryTree<int>* t = buildReferenceTree();
        nary_tree::NaryTree<int>* r = t->where([](const int& v) { return v == 1; });
        CHECK(r != nullptr, "where: only root matches");
        CHECK(r->toStringFixed() == "1(_,_,_)", "where: only-root result: " + r->toStringFixed());
        delete r;
        delete t;
    }

    {
        nary_tree::NaryTree<int>* t = buildReferenceTree();
        nary_tree::NaryTree<int>* r = t->where([](const int& v) { return v < 7; });
        CHECK(r != nullptr, "where: v<7 non-null");
        CHECK(r->toStringFixed() == "1(2(5(_,_,_),6(_,_,_),_),3(_,_,_),4(_,_,_))",
              "where: v<7 result: " + r->toStringFixed());
        delete r;
        delete t;
    }

    {
        nary_tree::NaryTree<int>* t = buildReferenceTree();
        nary_tree::NaryTree<int>* r = t->where([](const int& v) { return v != 4; });
        CHECK(r != nullptr, "where: v!=4 non-null");
        CHECK(r->toStringFixed() == "1(2(5(_,_,_),6(_,_,_),_),3(_,_,_),_)",
              "where: v!=4 result: " + r->toStringFixed());
        delete r;
        delete t;
    }

    {
        nary_tree::NaryTree<int>* t = buildReferenceTree();
        const std::string before = t->toStringFixed();
        nary_tree::NaryTree<int>* r = t->where([](const int& v) { return v > 1; });
        CHECK(t->toStringFixed() == before, "where: original unchanged");
        delete r;
        delete t;
    }

    {
        nary_tree::NaryTree<int>* t = buildReferenceTree();
        nary_tree::NaryTree<int>* r = t->where([](const int&) { return true; });
        CHECK(r != nullptr && r->getN() == 3, "where: arity preserved");
        delete r;
        delete t;
    }
}

void testReduce() {
    nary_tree::NaryTree<int>* t = buildReferenceTree();

    const int sum = t->reduce<int>([](const int& v, const int& acc) { return v + acc; }, 0);
    CHECK(sum == 28, "reduce sum");

    const int product = t->reduce<int>([](const int& v, const int& acc) { return v * acc; }, 1);
    CHECK(product == 5040, "reduce product");

    const std::string catL = t->reduce<std::string>(
        [](const int& v, const std::string& acc) { return std::to_string(v) + acc; }, std::string(),
        nary_tree::TraversalOrder::RootLeftRight);
    CHECK(catL == "7436521", "reduce concat RootLeftRight: " + catL);

    const std::string catR = t->reduce<std::string>(
        [](const int& v, const std::string& acc) { return std::to_string(v) + acc; }, std::string(),
        nary_tree::TraversalOrder::RootRightLeft);
    CHECK(catR == "5623741", "reduce concat RootRightLeft: " + catR);

    delete t;

    nary_tree::NaryTree<int> empty(3);
    const int es = empty.reduce<int>([](const int& v, const int& acc) { return v + acc; }, 42);
    CHECK(es == 42, "reduce on empty returns init");
}

void testExtractSubtree() {
    nary_tree::NaryTree<int>* t = buildReferenceTree();

    nary_tree::NaryTree<int>* sub = t->extractSubtree(2);
    CHECK(sub != nullptr, "extract result not null");
    CHECK(sub->getN() == 3, "extract preserves n");
    CHECK(sub->contains(2), "extract has root");
    CHECK(sub->contains(5), "extract has child 5");
    CHECK(sub->contains(6), "extract has child 6");
    CHECK(!sub->contains(7), "extract does not include 7");
    delete sub;

    CHECK(t->contains(2), "original tree intact after extract");
    CHECK_THROWS(t->extractSubtree(100), nary_tree::NodeNotFoundException);

    delete t;
}

void testContainsSubtree() {
    nary_tree::NaryTree<int>* t = buildReferenceTree();

    nary_tree::NaryTree<int> pat(3);
    pat.insertRoot(2);
    pat.insert(5, 2, 0);
    pat.insert(6, 2, 1);
    CHECK(t->containsSubtree(pat), "pattern 2(5,6,_) found");

    nary_tree::NaryTree<int> pat2(3);
    pat2.insertRoot(99);
    CHECK(!t->containsSubtree(pat2), "pattern 99 not found");

    nary_tree::NaryTree<int> pat3(2);
    pat3.insertRoot(2);
    CHECK(!t->containsSubtree(pat3), "different n does not match");

    nary_tree::NaryTree<int> patEmpty(3);
    CHECK(!t->containsSubtree(patEmpty), "empty subtree not found");

    delete t;

    nary_tree::NaryTree<int> empty(3);
    nary_tree::NaryTree<int> pat4(3);
    pat4.insertRoot(1);
    CHECK(!empty.containsSubtree(pat4), "empty tree contains nothing");
}

void testToStringFixed() {
    nary_tree::NaryTree<int>* t = buildReferenceTree();
    const std::string s = t->toStringFixed();
    CHECK(s == "1(2(5(_,_,_),6(_,_,_),_),3(_,_,_),4(_,7(_,_,_),_))", "toStringFixed: " + s);
    delete t;

    nary_tree::NaryTree<int> empty(3);
    CHECK(empty.toStringFixed() == "", "empty toStringFixed");

    nary_tree::NaryTree<std::string> st(3);
    st.insertRoot("root");
    st.insert("a", "root", 0);
    st.insert("b", "root", 1);
    st.insert("c", "root", 2);
    CHECK(st.toStringFixed() == "root(a(_,_,_),b(_,_,_),c(_,_,_))", "string tree toStringFixed");
}

void testToStringFormat() {
    nary_tree::NaryTree<int> t(3);
    t.insertRoot(1);
    t.insert(2, 1, 0);
    t.insert(3, 1, 1);

    CHECK(t.toStringFormat("K(1)(2)(3)") == "1(2()()())(3()()())()",
          "K-first, no delimiters: " + t.toStringFormat("K(1)(2)(3)"));

    CHECK(t.toStringFormat("{K}(1)(2)(3)") == "{1}({2}()()())({3}()()())()",
          "K-first, with delimiters");

    CHECK(t.toStringFormat("(1)K(2)(3)") == "(()2()())1(()3()())()",
          "K-middle, no delimiters");

    CHECK(t.toStringFormat("{1]K[2][3}") == "{{]2[][}]1[{]3[][}][}",
          "spec example: " + t.toStringFormat("{1]K[2][3}"));

    const char* formats[] = {
        "K(1)(2)(3)",
        "{K}(1)(2)(3)",
        "(1)K(2)(3)",
        "{1]K[2][3}"
    };
    for (const char* fmt : formats) {
        const std::string s = t.toStringFormat(fmt);
        nary_tree::NaryTree<int>* back = nary_tree::NaryTree<int>::fromStringFormat(s, fmt, 3);
        CHECK(back != nullptr && back->toStringFixed() == t.toStringFixed(), std::string("round-trip ") + fmt);
        delete back;
    }

    nary_tree::NaryTree<int> single(3);
    single.insertRoot(7);
    CHECK_THROWS(single.toStringFormat(""), nary_tree::InvalidFormatException);
    CHECK_THROWS(single.toStringFormat("("), nary_tree::InvalidFormatException);
    CHECK_THROWS(single.toStringFormat("{X}"), nary_tree::InvalidFormatException);
    CHECK_THROWS(single.toStringFormat("KK"), nary_tree::InvalidFormatException);
    CHECK_THROWS(single.toStringFormat("{K}K"), nary_tree::InvalidFormatException);
    CHECK_THROWS(single.toStringFormat("{1]K[1]"), nary_tree::InvalidFormatException);
    CHECK_THROWS(single.toStringFormat("K[5]"), nary_tree::InvalidFormatException);
}

void testFormatOrderMatters() {
    nary_tree::NaryTree<int> t(3);
    t.insertRoot(1);
    t.insert(2, 1, 0);
    t.insert(3, 1, 1);
    t.insert(4, 1, 2);

    const std::string kFirst = t.toStringFormat("K(1)(2)(3)");
    const std::string kLast  = t.toStringFormat("(1)(2)(3)K");
    const std::string kMid   = t.toStringFormat("(1)K(2)(3)");
    CHECK(kFirst.front() == '1', "K-first starts with root");
    CHECK(kLast.back()   == '1', "K-last ends with root");
    CHECK(kMid.find('1') < kMid.size(), "K-mid contains root");

    for (const char* fmt : {"K(1)(2)(3)", "(1)(2)(3)K", "(1)K(2)(3)"}) {
        nary_tree::NaryTree<int>* back = nary_tree::NaryTree<int>::fromStringFormat(t.toStringFormat(fmt), fmt, 3);
        CHECK(back != nullptr && back->toStringFixed() == t.toStringFixed(), std::string("round-trip ") + fmt);
        delete back;
    }
}

void testFormatArbitraryDelimiters() {
    nary_tree::NaryTree<int> t(3);
    t.insertRoot(10);
    t.insert(20, 10, 0);
    t.insert(30, 10, 1);

    const std::string s = t.toStringFormat("{1]K[2][3}");
    nary_tree::NaryTree<int>* back = nary_tree::NaryTree<int>::fromStringFormat(s, "{1]K[2][3}", 3);
    CHECK(back != nullptr && back->toStringFixed() == t.toStringFixed(), "arbitrary delimiters round-trip");
    delete back;
}

void testToStringParentList() {
    nary_tree::NaryTree<int>* t = buildReferenceTree();
    const std::string s = t->toStringParentList();
    const std::string expected = "1:-1:0; 2:0:0; 5:1:0; 6:1:1; 3:0:1; 4:0:2; 7:5:1";
    CHECK(s == expected, "toStringParentList: " + s);
    delete t;

    nary_tree::NaryTree<int> empty(3);
    CHECK(empty.toStringParentList() == "", "empty toStringParentList");
}

void testFromStringFixed() {
    const std::string src = "1(2(5(_,_,_),6(_,_,_),_),3(_,_,_),4(_,7(_,_,_),_))";
    nary_tree::NaryTree<int>* t = nary_tree::NaryTree<int>::fromStringFixed(src, 3);
    CHECK(t != nullptr, "fromStringFixed not null");
    CHECK(t->getN() == 3, "fromStringFixed n");
    CHECK(t->toStringFixed() == src, "fromStringFixed round-trip");
    delete t;

    nary_tree::NaryTree<int>* e = nary_tree::NaryTree<int>::fromStringFixed("", 3);
    CHECK(e == nullptr, "empty string → nullptr");

    CHECK_THROWS(nary_tree::NaryTree<int>::fromStringFixed(src, 0), nary_tree::InvalidNException);
    CHECK_THROWS(nary_tree::NaryTree<int>::fromStringFixed("1(", 3), nary_tree::InvalidFormatException);
    CHECK_THROWS(nary_tree::NaryTree<int>::fromStringFixed("1(_,_,_) extra", 3), nary_tree::InvalidFormatException);
    CHECK_THROWS(nary_tree::NaryTree<int>::fromStringFixed("(_,_,_)", 3), nary_tree::InvalidFormatException);
}

void testFromStringFormat() {
    const std::string fmt = "{K}(1)[2]{3}";
    const std::string src = "{1}({2}({5}()[]{})[{6}()[]{}]{})[{3}()[]{}]{{4}()[{7}()[]{}]{}}";

    nary_tree::NaryTree<int>* t = nary_tree::NaryTree<int>::fromStringFormat(src, fmt, 3);
    CHECK(t != nullptr, "fromStringFormat not null");
    CHECK(t->toStringFixed() == "1(2(5(_,_,_),6(_,_,_),_),3(_,_,_),4(_,7(_,_,_),_))", "fromStringFormat reconstructs");
    delete t;

    nary_tree::NaryTree<int>* e = nary_tree::NaryTree<int>::fromStringFormat("", fmt, 3);
    CHECK(e == nullptr, "empty string → nullptr");

    CHECK_THROWS(nary_tree::NaryTree<int>::fromStringFormat(src, "", 3), nary_tree::InvalidFormatException);
    CHECK_THROWS(nary_tree::NaryTree<int>::fromStringFormat(src, "(1)[2]{3}", 3), nary_tree::InvalidFormatException);
    CHECK_THROWS(nary_tree::NaryTree<int>::fromStringFormat("garbage", fmt, 3), nary_tree::InvalidFormatException);
    CHECK_THROWS(nary_tree::NaryTree<int>::fromStringFormat(src, fmt, 0), nary_tree::InvalidNException);

    CHECK_THROWS(nary_tree::NaryTree<int>::fromStringFormat("{1}({2}()[]{})({2}()[]{})", "{K}(1)(1)", 3),
                 nary_tree::InvalidFormatException);
    CHECK_THROWS( nary_tree::NaryTree<int>::fromStringFormat("{1}{2}", "{K}{K}", 3), nary_tree::InvalidFormatException);
    CHECK_THROWS(nary_tree::NaryTree<int>::fromStringFormat("1 2", "K 1", 3), nary_tree::InvalidFormatException);
}

void testFromStringParentList() {
    const std::string src = "1:-1:0; 2:0:0; 5:1:0; 6:1:1; 3:0:1; 4:0:2; 7:5:1";

    nary_tree::NaryTree<int>* t = nary_tree::NaryTree<int>::fromStringParentList(src, 3);
    CHECK(t != nullptr, "fromStringParentList not null");
    CHECK(t->toStringFixed() == "1(2(5(_,_,_),6(_,_,_),_),3(_,_,_),4(_,7(_,_,_),_))", "fromStringParentList reconstructs");
    delete t;

    nary_tree::NaryTree<int>* e = nary_tree::NaryTree<int>::fromStringParentList("", 3);
    CHECK(e == nullptr, "empty string → nullptr");

    CHECK_THROWS(
        nary_tree::NaryTree<int>::fromStringParentList("1:0:0", 3), nary_tree::InvalidFormatException);
    CHECK_THROWS(
        nary_tree::NaryTree<int>::fromStringParentList("1:-1:0; 2:-1:0", 3), nary_tree::InvalidFormatException);
    CHECK_THROWS(
        nary_tree::NaryTree<int>::fromStringParentList("1:-1:0; 2:5:0", 3), nary_tree::InvalidFormatException);
    CHECK_THROWS(
        nary_tree::NaryTree<int>::fromStringParentList("1:-1:0; 2:0:5", 3), nary_tree::InvalidFormatException);
    CHECK_THROWS(
        nary_tree::NaryTree<int>::fromStringParentList("bad", 3), nary_tree::InvalidFormatException);
    CHECK_THROWS(
        nary_tree::NaryTree<int>::fromStringParentList(src, 0), nary_tree::InvalidNException);
}

void testRoundTrip() {
    nary_tree::NaryTree<int>* orig = buildReferenceTree();
    const std::string fixedStr = orig->toStringFixed();
    const std::string fmt = "{K}(1)[2]{3}";
    const std::string fmtStr = orig->toStringFormat(fmt);
    const std::string plistStr = orig->toStringParentList();

    nary_tree::NaryTree<int>* fromFixed = nary_tree::NaryTree<int>::fromStringFixed(fixedStr, 3);
    nary_tree::NaryTree<int>* fromFmt = nary_tree::NaryTree<int>::fromStringFormat(fmtStr, fmt, 3);
    nary_tree::NaryTree<int>* fromPlist = nary_tree::NaryTree<int>::fromStringParentList(plistStr, 3);

    CHECK(fromFixed != nullptr && fromFixed->toStringFixed() == fixedStr, "round-trip fixed");
    CHECK(fromFmt != nullptr && fromFmt->toStringFixed() == fixedStr, "round-trip format");
    CHECK(fromPlist != nullptr && fromPlist->toStringFixed() == fixedStr, "round-trip parent list");

    delete fromFixed;
    delete fromFmt;
    delete fromPlist;
    delete orig;
}

} // namespace

namespace tests {

int runAll() {
    g_total = 0;
    g_failed = 0;

    std::cout << "Running tests\n";

    testConstructor();
    testCopyConstructor();
    testAssignment();
    testProperties();
    testInsertRoot();
    testInsert();
    testContains();
    testRemove();
    testTraverse();
    testMap();
    testWhere();
    testReduce();
    testExtractSubtree();
    testContainsSubtree();
    testToStringFixed();
    testToStringFormat();
    testFormatOrderMatters();
    testFormatArbitraryDelimiters();
    testToStringParentList();
    testFromStringFixed();
    testFromStringFormat();
    testFromStringParentList();
    testRoundTrip();

    std::cout << "Total checks: " << g_total << "\n";
    if (g_failed == 0) {
        std::cout << "All tests passed.\n";
    } else {
        std::cout << "Failed checks: " << g_failed << "\n";
    }
    return g_failed;
}

} // namespace tests