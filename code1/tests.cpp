#include "tests.h"
#include "nary_tree/NaryTree.h"
#include "nary_tree/TreeSerializer.h"

#include <iostream>
#include <sstream>

namespace {

int g_total = 0;
int g_failed = 0;

template<typename T>
std::string fixedString(const nary_tree::NaryTree<T>& tree) {
    std::ostringstream oss;
    nary_tree::TreeSerializer<T> ts(tree.getN());
    ts.writeFixed(oss, tree);
    return oss.str();
}

template<typename T>
std::string formatString(const nary_tree::NaryTree<T>& tree, const std::string& fmt) {
    std::ostringstream oss;
    nary_tree::TreeSerializer<T> ts(tree.getN());
    ts.writeFormat(oss, tree, fmt);
    return oss.str();
}

template<typename T>
std::string parentListString(const nary_tree::NaryTree<T>& tree) {
    std::ostringstream oss;
    nary_tree::TreeSerializer<T> ts(tree.getN());
    ts.writeParentList(oss, tree);
    return oss.str();
}

template<typename T>
std::string prettyString(const nary_tree::NaryTree<T>& tree, bool showIdx) {
    std::ostringstream oss;
    nary_tree::TreeSerializer<T> ts(tree.getN());
    ts.writePretty(oss, tree, showIdx);
    return oss.str();
}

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
    CHECK(fixedString(unary) == "10(20(_))", "unary tree works");

    CHECK_THROWS(nary_tree::NaryTree<int>(0), nary_tree::InvalidNException);
}

void testCopyConstructor() {
    nary_tree::NaryTree<int>* orig = buildReferenceTree();
    nary_tree::NaryTree<int> copy(*orig);

    CHECK(copy.getN() == orig->getN(), "copy preserves n");
    CHECK(fixedString(copy) == fixedString(*orig), "copy equals original");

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
    CHECK(fixedString(dst) == fixedString(*src), "dst equals src");

    dst = dst;
    CHECK(fixedString(dst) == fixedString(*src), "self-assignment safe");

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

void testSerializerFixed() {
    nary_tree::NaryTree<int>* t = buildReferenceTree();
    nary_tree::TreeSerializer<int> ts(3);

    const std::string expected = "1(2(5(_,_,_),6(_,_,_),_),3(_,_,_),4(_,7(_,_,_),_))";
    std::ostringstream oss;
    ts.writeFixed(oss, *t);
    CHECK(oss.str() == expected, "writeFixed: " + oss.str());

    std::istringstream iss(expected);
    nary_tree::NaryTree<int>* back = ts.readFixed(iss);
    CHECK(back != nullptr, "readFixed non-null");
    CHECK(fixedString(*back) == expected, "readFixed round-trip");
    delete back;

    nary_tree::NaryTree<int> empty(3);
    std::ostringstream eOut;
    ts.writeFixed(eOut, empty);
    CHECK(eOut.str().empty(), "writeFixed empty");
    std::istringstream eIn("");
    CHECK(ts.readFixed(eIn) == nullptr, "readFixed empty → nullptr");

    delete t;
}

void testSerializerFormat() {
    nary_tree::NaryTree<int>* t = buildReferenceTree();
    nary_tree::TreeSerializer<int> ts(3);
    const std::string fixed = fixedString(*t);

    const char* formats[] = {
        "K(1)(2)(3)",
        "{K}(1)(2)(3)",
        "(1)K(2)(3)",
        "{1]K[2][3}"
    };
    for (const char* fmt : formats) {
        std::ostringstream oss;
        ts.writeFormat(oss, *t, fmt);
        std::istringstream iss(oss.str());
        nary_tree::NaryTree<int>* back = ts.readFormat(iss, fmt);
        CHECK(back != nullptr && fixedString(*back) == fixed, std::string("writeFormat+readFormat ") + fmt);
        delete back;
    }

    CHECK(formatString(*t, "K(1)(2)(3)") == "1(2(5()()())(6()()())())(3()()())(4()(7()()())())",
          "formatString K(1)(2)(3)");

    delete t;
}

void testSerializerParentList() {
    nary_tree::NaryTree<int>* t = buildReferenceTree();
    nary_tree::TreeSerializer<int> ts(3);

    const std::string expected = "1:-1:0; 2:0:0; 5:1:0; 6:1:1; 3:0:1; 4:0:2; 7:5:1";
    CHECK(parentListString(*t) == expected, "writeParentList: " + parentListString(*t));

    std::istringstream iss(expected);
    nary_tree::NaryTree<int>* back = ts.readParentList(iss);
    CHECK(back != nullptr && fixedString(*back) == fixedString(*t), "readParentList round-trip");
    delete back;

    nary_tree::NaryTree<int> empty(3);
    std::ostringstream eOut;
    ts.writeParentList(eOut, empty);
    CHECK(eOut.str().empty(), "writeParentList empty");
    std::istringstream eIn("");
    CHECK(ts.readParentList(eIn) == nullptr, "readParentList empty → nullptr");

    delete t;
}

void testSerializerPretty() {
    nary_tree::NaryTree<int>* t = buildReferenceTree();
    nary_tree::TreeSerializer<int> ts(3);

    std::ostringstream ossIdx;
    ts.writePretty(ossIdx, *t, true);
    const std::string prettyIdx = ossIdx.str();
    CHECK(prettyIdx.find("[1]") != std::string::npos, "writePretty has [1]");
    CHECK(prettyIdx.find("└── ") != std::string::npos, "writePretty has └──");

    std::istringstream iss(prettyIdx);
    nary_tree::NaryTree<int>* back = ts.readPretty(iss);
    CHECK(back != nullptr && fixedString(*back) == fixedString(*t), "readPretty (indices) round-trip");
    delete back;

    std::ostringstream oss;
    ts.writePretty(oss, *t, false);
    const std::string pretty = oss.str();
    std::istringstream iss2(pretty);
    nary_tree::NaryTree<int>* back2 = ts.readPretty(iss2);
    CHECK(back2 != nullptr, "readPretty (no indices) non-null");
    delete back2;

    nary_tree::NaryTree<int> empty(3);
    std::ostringstream eOut;
    ts.writePretty(eOut, empty);
    CHECK(eOut.str().empty(), "writePretty empty");
    std::istringstream eIn("");
    CHECK(ts.readPretty(eIn) == nullptr, "readPretty empty → nullptr");

    delete t;
}

void testSerializerErrors() {
    nary_tree::NaryTree<int> t(3);
    t.insertRoot(1);
    nary_tree::TreeSerializer<int> ts(3);

    {
        std::istringstream iss("1(");
        CHECK_THROWS(ts.readFixed(iss), nary_tree::InvalidFormatException);
    }
    {
        std::istringstream iss("(_,_,_)");
        CHECK_THROWS(ts.readFixed(iss), nary_tree::InvalidFormatException);
    }

    {
        std::ostringstream oss;
        CHECK_THROWS(ts.writeFormat(oss, t, ""), nary_tree::InvalidFormatException);
    }
    {
        std::ostringstream oss;
        CHECK_THROWS(ts.writeFormat(oss, t, "KK"), nary_tree::InvalidFormatException);
    }
    {
        std::ostringstream oss;
        CHECK_THROWS(ts.writeFormat(oss, t, "{1]K[1]"), nary_tree::InvalidFormatException);
    }
    {
        std::ostringstream oss;
        CHECK_THROWS(ts.writeFormat(oss, t, "K[5]"), nary_tree::InvalidFormatException);
    }

    {
        std::istringstream iss("1:0:0");
        CHECK_THROWS(ts.readParentList(iss), nary_tree::InvalidFormatException);
    }
    {
        std::istringstream iss("1:-1:0; 2:-1:0");
        CHECK_THROWS(ts.readParentList(iss), nary_tree::InvalidFormatException);
    }
    {
        std::istringstream iss("1:-1:0; 2:5:0");
        CHECK_THROWS(ts.readParentList(iss), nary_tree::InvalidFormatException);
    }
    {
        std::istringstream iss("1:-1:0; 2:0:5");
        CHECK_THROWS(ts.readParentList(iss), nary_tree::InvalidFormatException);
    }
    {
        std::istringstream iss("bad");
        CHECK_THROWS(ts.readParentList(iss), nary_tree::InvalidFormatException);
    }
}

void testSerializerRoundTrip() {
    nary_tree::NaryTree<int>* orig = buildReferenceTree();
    nary_tree::TreeSerializer<int> ts(3);
    const std::string fixed = fixedString(*orig);

    {
        std::ostringstream o; ts.writeFixed(o, *orig);
        std::istringstream i(o.str());
        nary_tree::NaryTree<int>* b = ts.readFixed(i);
        CHECK(b && fixedString(*b) == fixed, "round-trip fixed");
        delete b;
    }
    for (const char* fmt : {"K(1)(2)(3)", "{K}(1)(2)(3)", "(1)K(2)(3)", "{1]K[2][3}"}) {
        std::ostringstream o; ts.writeFormat(o, *orig, fmt);
        std::istringstream i(o.str());
        nary_tree::NaryTree<int>* b = ts.readFormat(i, fmt);
        CHECK(b && fixedString(*b) == fixed,
              std::string("round-trip format ") + fmt);
        delete b;
    }
    {
        std::ostringstream o; ts.writeParentList(o, *orig);
        std::istringstream i(o.str());
        nary_tree::NaryTree<int>* b = ts.readParentList(i);
        CHECK(b && fixedString(*b) == fixed, "round-trip parent list");
        delete b;
    }
    {
        std::ostringstream o; ts.writePretty(o, *orig, true);
        std::istringstream i(o.str());
        nary_tree::NaryTree<int>* b = ts.readPretty(i);
        CHECK(b && fixedString(*b) == fixed, "round-trip pretty");
        delete b;
    }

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
    testReduce();
    testExtractSubtree();
    testContainsSubtree();
    testSerializerFixed();
    testSerializerFormat();
    testSerializerParentList();
    testSerializerPretty();
    testSerializerErrors();
    testSerializerRoundTrip();

    std::cout << "Total checks: " << g_total << "\n";
    if (g_failed == 0) {
        std::cout << "All tests passed.\n";
    } else {
        std::cout << "Failed checks: " << g_failed << "\n";
    }
    return g_failed;
}

} // namespace tests