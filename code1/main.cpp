#include "nary_tree/NaryTree.h"
#include "nary_tree/TreeSerializer.h"
#include "tests.h"
#include "benchmark.h"

#include <cctype>
#include <iostream>
#include <sstream>

struct InputClosedException {};

std::string readLine(const std::string& prompt) {
    std::cout << prompt << std::flush;
    std::string line;
    if (!std::getline(std::cin, line)) {
        throw InputClosedException{};
    }
    return line;
}

template<typename T>
bool tryParse(const std::string& s, T& out) {
    if constexpr (std::is_same_v<T, std::string>) {
        out = s;
        return true;
    } else {
        std::istringstream iss(s);
        iss >> out;
        return !iss.fail() && iss.eof();
    }
}

template<typename T>
T readValue(const std::string& prompt) {
    while (true) {
        const std::string line = readLine(prompt);
        T v;
        if (tryParse<T>(line, v)) {
            return v;
        }
        std::cout << "  [invalid value, try again]\n";
    }
}

std::uint64_t readSize(const std::string& prompt, std::uint64_t minValue) {
    while (true) {
        const std::string line = readLine(prompt);
        std::istringstream iss(line);
        std::uint64_t v = 0;
        if ((iss >> v) && iss.eof() && v >= minValue) {
            return v;
        }
        std::cout << "  [expected integer >= " << minValue << "]\n";
    }
}

template<typename T>
std::string formatValue(const T& v) {
    std::ostringstream oss;
    if constexpr (std::is_same_v<T, std::string>) {
        oss << '"' << v << '"';
    } else {
        oss << v;
    }
    return oss.str();
}

std::string traversalName(nary_tree::TraversalOrder o) {
    switch (o) {
        case nary_tree::TraversalOrder::RootLeftRight:
            return "RootLeftRight (KLP: K,1..n)";
        case nary_tree::TraversalOrder::RootRightLeft:
            return "RootRightLeft (KPL: K,n..1)";
        case nary_tree::TraversalOrder::LeftRightRoot:
            return "LeftRightRoot (LPK: 1..n,K)";
        case nary_tree::TraversalOrder::RightLeftRoot:
            return "RightLeftRoot (PLK: n..1,K)";
    }
    return "unknown";
}

nary_tree::TraversalOrder readTraversalOrder() {
    std::cout << "  orders:\n"
              << "   1. RootLeftRight (KLP)\n"
              << "   2. RootRightLeft (KPL)\n"
              << "   3. LeftRightRoot (LPK)\n"
              << "   4. RightLeftRoot (PLK)\n";
    while (true) {
        const std::uint64_t c = readSize("  order: ", 1);
        switch (c) {
            case 1: return nary_tree::TraversalOrder::RootLeftRight;
            case 2: return nary_tree::TraversalOrder::RootRightLeft;
            case 3: return nary_tree::TraversalOrder::LeftRightRoot;
            case 4: return nary_tree::TraversalOrder::RightLeftRoot;
            default: std::cout << "  [1..4, please]\n";
        }
    }
}

std::string defaultFormat(std::uint64_t n) {
    std::string f = "{K}";
    for (std::uint64_t i = 1; i <= n; ++i) {
        f += "(" + std::to_string(i) + ")";
    }
    return f;
}

template<typename T>
std::string fixedString(const nary_tree::NaryTree<T>& tree) {
    std::ostringstream oss;
    nary_tree::TreeSerializer<T> ts(tree.getN());
    ts.writeFixed(oss, tree);
    return oss.str();
}

template<typename T>
T makeStandardValue(int i) {
    if constexpr (std::is_same_v<T, std::string>) {
        return std::to_string(i);
    } else {
        return static_cast<T>(i);
    }
}

template<typename T>
void doMap(nary_tree::NaryTree<T>& tree) {
    if (tree.empty()) {
        std::cout << "  tree is empty; map would return nullptr (no-op).\n";
        return;
    }
    std::cout << "  functions:\n";
    if constexpr (std::is_same_v<T, std::string>) {
        std::cout << "   1. uppercase\n"
                  << "   2. lowercase\n"
                  << "   3. duplicate (v+v)\n";
    } else {
        std::cout << "   1. v + 1\n"
                  << "   2. v * 2\n"
                  << "   3. v * v\n";
    }
    const std::uint64_t c = readSize("  choice: ", 1);

    std::function<T(const T&)> f;
    if constexpr (std::is_same_v<T, std::string>) {
        switch (c) {
            case 1: f = [](const T& v) {
                T r = v;
                for (char& ch : r) {
                    ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
                }
                return r;
            }; break;
            case 2: f = [](const T& v) {
                T r = v;
                for (char& ch : r) {
                    ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
                }
                return r;
            }; break;
            case 3: f = [](const T& v) { return v + v; }; break;
            default: std::cout << "  cancelled.\n"; return;
        }
    } else {
        switch (c) {
            case 1: f = [](const T& v) { return v + T(1); }; break;
            case 2: f = [](const T& v) { return v * T(2); }; break;
            case 3: f = [](const T& v) { return v * v; }; break;
            default: std::cout << "  cancelled.\n"; return;
        }
    }

    nary_tree::NaryTree<T>* mapped = tree.template map<T>(f);
    if (mapped == nullptr) {
        tree.clear();
    } else {
        tree = *mapped;
        delete mapped;
    }
    std::cout << "  mapped. new tree: " << fixedString(tree) << '\n';
}

template<typename T>
void doReduce(nary_tree::NaryTree<T>& tree) {
    const nary_tree::TraversalOrder order = readTraversalOrder();
    if constexpr (std::is_same_v<T, std::string>) {
        const T init = readValue<T>("  initial value: ");
        const T result = tree.template reduce<T>([](const T& v, const T& acc) { return v + acc; }, init, order);
        std::cout << "  result: " << formatValue(result) << '\n';
    } else {
        std::cout << "  operations:\n   1. sum\n   2. product\n";
        const std::uint64_t c = readSize("  choice: ", 1);
        T init;
        std::function<T(const T&, const T&)> f;
        if (c == 1) {
            init = T(0);
            f = [](const T& v, const T& acc) { return v + acc; };
        } else if (c == 2) {
            init = T(1);
            f = [](const T& v, const T& acc) { return v * acc; };
        } else {
            std::cout << "  cancelled.\n";
            return;
        }
        const T result = tree.template reduce<T>(f, init, order);
        std::cout << "  result: " << formatValue(result) << '\n';
    }
}

template<typename T>
void doSerialize(const nary_tree::NaryTree<T>& tree) {
    if (tree.empty()) {
        std::cout << "  (empty tree, empty stream)\n";
        return;
    }
    if constexpr (std::is_same_v<T, std::string>) {
        std::cout << "  NOTE: string values must not contain delimiters.\n";
    }
    if constexpr (std::is_same_v<T, double>) {
        std::cout << "  NOTE: doubles use default 6-digit precision.\n";
    }
    std::cout << "  formats:\n"
              << "   1. fixed\n"
              << "   2. formatted traversal\n"
              << "   3. parent list\n"
              << "   4. tree-style (pretty)\n";
    const std::uint64_t c = readSize("  choice: ", 1);

    nary_tree::TreeSerializer<T> ts(tree.getN());

    if (c == 1) {
        ts.writeFixed(std::cout, tree);
    } else if (c == 2) {
        const std::string def = defaultFormat(tree.getN());
        std::cout << "  default format for n=" << tree.getN() << ": " << def << '\n';
        std::string fmt = readLine("  format (empty = default): ");
        if (fmt.empty()) fmt = def;
        ts.writeFormat(std::cout, tree, fmt);
    } else if (c == 3) {
        ts.writeParentList(std::cout, tree);
    } else if (c == 4) {
        const std::uint64_t showIdx = readSize("  show [i] indices (0/1): ", 0);
        ts.writePretty(std::cout, tree, showIdx != 0);
    } else {
        std::cout << "  cancelled.\n";
        return;
    }
    std::cout << '\n';
}

template<typename T>
void doDeserialize(nary_tree::NaryTree<T>& tree) {
    std::cout << "  formats:\n"
              << "   1. fixed\n"
              << "   2. formatted traversal\n"
              << "   3. parent list\n"
              << "   4. tree-style (pretty)\n";
    const std::uint64_t c = readSize("  choice: ", 1);
    if (c > 4) {
        std::cout << "  cancelled.\n";
        return;
    }

    const std::uint64_t n = readSize("  n: ", 1);

    std::string payload;
    if (c == 4) {
        std::cout << "  enter pretty tree, then EOF (Ctrl+Z):\n";
        std::string line;
        while (std::getline(std::cin, line)) {
            payload += line;
            payload += '\n';
        }
    } else {
        payload = readLine("  string: ");
    }

    std::istringstream iss(payload);
    nary_tree::TreeSerializer<T> ts(n);

    nary_tree::NaryTree<T>* parsed = nullptr;
    try {
        if (c == 1) parsed = ts.readFixed(iss);
        else if (c == 2) {
            const std::string def = defaultFormat(n);
            std::cout << "  default format for n=" << n << ": " << def << '\n';
            std::string fmt = readLine("  format (empty = default): ");
            if (fmt.empty()) fmt = def;
            parsed = ts.readFormat(iss, fmt);
        }
        else if (c == 3) parsed = ts.readParentList(iss);
        else parsed = ts.readPretty(iss);
    } catch (...) {
        if (parsed) delete parsed;
        throw;
    }

    if (parsed == nullptr) {
        tree.clear();
        std::cout << "  empty result, tree cleared.\n";
    } else {
        tree = *parsed;
        delete parsed;
        std::cout << "  restored. n = " << tree.getN() << '\n';
    }
}

template<typename T>
void doCreateStandard(nary_tree::NaryTree<T>& tree) {
    if (!tree.empty()) {
        const std::uint64_t c = readSize("  tree is not empty. Replace it? (1 = yes, 0 = no): ", 0);
        if (c != 1) {
            std::cout << "  cancelled.\n";
            return;
        }
        tree.clear();
    }

    if (tree.getN() < 3) {
        std::cout << "  standard tree needs arity >= 3, current n = " << tree.getN() << "\n";
        return;
    }

    tree.insertRoot(makeStandardValue<T>(1));
    tree.insert(makeStandardValue<T>(2), makeStandardValue<T>(1), 0);
    tree.insert(makeStandardValue<T>(3), makeStandardValue<T>(1), 1);
    tree.insert(makeStandardValue<T>(4), makeStandardValue<T>(1), 2);
    tree.insert(makeStandardValue<T>(5), makeStandardValue<T>(2), 0);
    tree.insert(makeStandardValue<T>(6), makeStandardValue<T>(2), 1);
    tree.insert(makeStandardValue<T>(7), makeStandardValue<T>(4), 1);

    std::cout << "  standard tree created (matches buildReferenceTree):\n"
              << "  " << fixedString(tree) << '\n';
}

template<typename T>
void runMenu(const std::string& typeName) {
    std::cout << "\n=== N-ary tree, T = " << typeName << " ===\n";
    const std::uint64_t n = readSize("Arity n: ", 1);
    nary_tree::NaryTree<T> tree(n);
    std::cout << "Created empty tree with n = " << n << ".\n";

    while (true) {
        std::cout << "\n--- menu (T=" << typeName
                  << ", n=" << tree.getN()
                  << ", empty=" << (tree.empty() ? "yes" : "no") << ") ---\n"
                  << " 1. Insert root\n"
                  << " 2. Insert child (parent + index)\n"
                  << " 3. Remove node\n"
                  << " 4. Find node\n"
                  << " 5. Traverse\n"
                  << " 6. Map\n"
                  << " 7. Reduce\n"
                  << " 8. Extract subtree\n"
                  << " 9. Contains subtree\n"
                  << "10. Serialize\n"
                  << "11. Deserialize\n"
                  << "12. Print tree (tree-style)\n"
                  << "13. Clear tree\n"
                  << "14. Build standard demo tree\n"
                  << " 0. Back to type selection\n";
        const std::uint64_t choice = readSize("choice: ", 0);

        try {
            switch (choice) {
                case 0:
                    return;

                case 1: {
                    const T v = readValue<T>("value: ");
                    tree.insertRoot(v);
                    std::cout << "  OK.\n";
                    break;
                }
                case 2: {
                    const T v = readValue<T>("new value: ");
                    const T parent = readValue<T>("parent value: ");
                    const std::uint64_t idx =
                        readSize("child index (0-based): ", 0);
                    tree.insert(v, parent, idx);
                    std::cout << "  OK.\n";
                    break;
                }
                case 3: {
                    const T v = readValue<T>("value to remove: ");
                    tree.remove(v);
                    std::cout << "  OK.\n";
                    break;
                }
                case 4: {
                    const T v = readValue<T>("value to find: ");
                    std::cout << (tree.contains(v) ? "  found.\n" : "  not found.\n");
                    break;
                }
                case 5: {
                    const nary_tree::TraversalOrder o = readTraversalOrder();
                    std::cout << "  order: " << traversalName(o) << "\n  ";
                    tree.traverse(o, [](const T& v) {
                        std::cout << formatValue(v) << ' ';
                    });
                    std::cout << '\n';
                    break;
                }
                case 6:
                    doMap<T>(tree);
                    break;
                case 7:
                    doReduce<T>(tree);
                    break;
                case 8: {
                    const T v = readValue<T>("root value of subtree: ");
                    nary_tree::NaryTree<T>* sub = tree.extractSubtree(v);
                    std::cout << "  extracted: " << fixedString(*sub) << '\n';
                    delete sub;
                    break;
                }
                case 9: {
                    std::cout << "  subtree is entered in fixed format with its own n.\n";
                    const std::uint64_t sn = readSize("  subtree n: ", 1);
                    const std::string ss = readLine("  subtree fixed string: ");

                    std::istringstream iss(ss);
                    nary_tree::TreeSerializer<T> subTs(sn);
                    nary_tree::NaryTree<T>* sub = subTs.readFixed(iss);

                    if (sub == nullptr) {
                        std::cout << "  empty subtree — not contained (by definition).\n";
                    } else {
                        std::cout << (tree.containsSubtree(*sub) ? "  contained.\n" : "  not contained.\n");
                        delete sub;
                    }
                    break;
                }
                case 10:
                    doSerialize<T>(tree);
                    break;
                case 11:
                    doDeserialize<T>(tree);
                    break;
                case 12:
                    if (tree.empty()) {
                        std::cout << "  (empty tree)\n";
                    } else {
                        std::cout << '\n';
                        nary_tree::TreeSerializer<T> ts(tree.getN());
                        ts.writePretty(std::cout, tree, true);
                        std::cout << '\n';
                    }
                    break;
                case 13:
                    tree.clear();
                    std::cout << "  cleared.\n";
                    break;
                case 14:
                    doCreateStandard<T>(tree);
                    break;
                default:
                    std::cout << "  unknown choice.\n";
            }
        } catch (const nary_tree::NaryTreeException& e) {
            std::cout << "  ERROR: " << e.what() << '\n';
        } catch (const std::runtime_error& e) {
            std::cout << "  ERROR: " << e.what() << '\n';
        }
    }
}

int main() {
    std::cout << "=== N-ary tree ===\n";
    try {
        while (true) {
            std::cout << "\nType:\n"
                      << "  1. int\n"
                      << "  2. double\n"
                      << "  3. string\n"
                      << "  4. Run module tests\n"
                      << "  5. Run performance benchmark\n"
                      << "  0. Exit\n";
            const std::uint64_t choice = readSize("choice: ", 0);
            switch (choice) {
                case 0: return 0;
                case 1: runMenu<int>("int");            break;
                case 2: runMenu<double>("double");      break;
                case 3: runMenu<std::string>("string"); break;
                case 4: {
                    tests::runAll();
                    break;
                }
                case 5:
                    benchmark::run();
                    break;
                default: std::cout << "unknown choice.\n";
            }
        }
    } catch (const InputClosedException&) {
        std::cerr << "\n[input closed, exiting]\n";
        return 1;
    } catch (const std::exception& e) {
        std::cerr << "\n[FATAL] " << e.what() << "\n";
        return 1;
    }
}