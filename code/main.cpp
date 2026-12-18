#include "nary_tree/NaryTree.h"
#include "TreePrint.h"
#include "tests.h"
#include "benchmark.h"

#include <cctype>
#include <iostream>
#include <sstream>
#include <type_traits>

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
    std::cout << "  mapped. new tree: " << tree.toStringFixed() << '\n';
}

template<typename T>
void doWhere(nary_tree::NaryTree<T>& tree) {
    if (tree.empty()) {
        std::cout << "  tree is empty; where would return nullptr (no-op).\n";
        return;
    }
    std::cout << "  conditions:\n";
    if constexpr (std::is_same_v<T, std::string>) {
        std::cout << "   1. non-empty\n"
                  << "   2. length >= k\n";
    } else {
        std::cout << "   1. v > 0\n"
                  << "   2. v >= k\n";
    }
    const std::uint64_t c = readSize("  choice: ", 1);

    std::function<bool(const T&)> pred;
    if constexpr (std::is_same_v<T, std::string>) {
        switch (c) {
            case 1:
                pred = [](const T& v) { return !v.empty(); };
                break;
            case 2: {
                const std::uint64_t k = readSize("  min length: ", 0);
                pred = [k](const T& v) { return v.size() >= k; };
                break;
            }
            default:
                std::cout << "  cancelled.\n";
                return;
        }
    } else {
        switch (c) {
            case 1:
                pred = [](const T& v) { return v > T(0); };
                break;
            case 2: {
                const T k = readValue<T>("  threshold: ");
                pred = [k](const T& v) { return v >= k; };
                break;
            }
            default:
                std::cout << "  cancelled.\n";
                return;
        }
    }

    nary_tree::NaryTree<T>* filtered = tree.where(pred);
    if (filtered == nullptr) {
        tree.clear();
        std::cout << "  all nodes removed (root failed the condition).\n";
    } else {
        tree = *filtered;
        delete filtered;
        std::cout << "  filtered. new tree: " << tree.toStringFixed() << '\n';
    }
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
        std::cout << "  (empty tree → empty string)\n";
        return;
    }
    if constexpr (std::is_same_v<T, std::string>) {
        std::cout << "  NOTE: string values must not contain delimiters "
                     "(, ( ) _ : ; { } [ ] < >) for round-trip.\n";
    }
    if constexpr (std::is_same_v<T, double>) {
        std::cout << "  NOTE: doubles are printed with default 6-digit "
                     "precision; round-trip exactness is not guaranteed.\n";
    }
    std::cout << "  formats:\n"
              << "   1. fixed (preorder)\n"
              << "   2. formatted traversal\n"
              << "   3. parent list\n";
    const std::uint64_t c = readSize("  choice: ", 1);
    if (c == 1) {
        std::cout << "  " << tree.toStringFixed() << '\n';
    } else if (c == 2) {
        const std::string def = defaultFormat(tree.getN());
        std::cout << "  default format for n=" << tree.getN() << ": " << def << '\n';
        std::string fmt = readLine("  format (empty = default): ");
        if (fmt.empty()) fmt = def;
        std::cout << "  " << tree.toStringFormat(fmt) << '\n';
    } else if (c == 3) {
        std::cout << "  " << tree.toStringParentList() << '\n';
    } else {
        std::cout << "  cancelled.\n";
    }
}

template<typename T>
void doDeserialize(nary_tree::NaryTree<T>& tree) {
    std::cout << "  formats:\n"
              << "   1. fixed\n"
              << "   2. formatted traversal\n"
              << "   3. parent list\n";
    const std::uint64_t c = readSize("  choice: ", 1);
    if (c > 3) {
        std::cout << "  cancelled.\n";
        return;
    }
    const std::uint64_t n = readSize("  n: ", 1);
    const std::string s = readLine("  string: ");

    nary_tree::NaryTree<T>* parsed = nullptr;
    try {
        if (c == 1) {
            parsed = nary_tree::NaryTree<T>::fromStringFixed(s, n);
        } else if (c == 2) {
            const std::string def = defaultFormat(n);
            std::cout << "  default format for n=" << n << ": " << def << '\n';
            std::string fmt = readLine("  format (empty = default): ");
            if (fmt.empty()) fmt = def;
            parsed = nary_tree::NaryTree<T>::fromStringFormat(s, fmt, n);
        } else {
            parsed = nary_tree::NaryTree<T>::fromStringParentList(s, n);
        }
    } catch (...) {
        if (parsed != nullptr) delete parsed;
        throw;
    }

    if (parsed == nullptr) {
        tree.clear();
        std::cout << "  empty result → tree cleared (current n remains " << tree.getN() << ").\n";
    } else {
        tree = *parsed;
        delete parsed;
        std::cout << "  restored. n = " << tree.getN() << '\n';
    }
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
                  << " 7. Where\n"
                  << " 8. Reduce\n"
                  << " 9. Extract subtree\n"
                  << "10. Contains subtree\n"
                  << "11. Serialize\n"
                  << "12. Deserialize\n"
                  << "13. Print tree (tree-style)\n"
                  << "14. Clear tree\n"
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
                    doWhere<T>(tree);
                    break;
                case 8:
                    doReduce<T>(tree);
                    break;
                case 9: {
                    const T v = readValue<T>("root value of subtree: ");
                    nary_tree::NaryTree<T>* sub = tree.extractSubtree(v);
                    std::cout << "  extracted: " << sub->toStringFixed() << '\n';
                    delete sub;
                    break;
                }
                case 10: {
                    std::cout << "  subtree is entered in fixed format with its own n.\n";
                    const std::uint64_t sn = readSize("  subtree n: ", 1);
                    const std::string ss =
                        readLine("  subtree fixed string: ");
                    nary_tree::NaryTree<T>* sub =
                        nary_tree::NaryTree<T>::fromStringFixed(ss, sn);
                    if (sub == nullptr) {
                        std::cout << "  empty subtree — not contained (by definition).\n";
                    } else {
                        std::cout << (tree.containsSubtree(*sub) ? "  contained.\n" : "  not contained.\n");
                        delete sub;
                    }
                    break;
                }
                case 11:
                    doSerialize<T>(tree);
                    break;
                case 12:
                    doDeserialize<T>(tree);
                    break;
                case 13:
                    if (tree.empty()) {
                        std::cout << "  (empty tree)\n";
                    } else {
                        std::cout << '\n' << tree_print::fromFixed(tree.toStringFixed(), tree.getN(), true) << '\n';
                    }
                    break;
                case 14:
                    tree.clear();
                    std::cout << "  cleared.\n";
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
                    const int fails = tests::runAll();
                    std::cout << (fails == 0 ? "All tests passed.\n" : "Tests failed.\n");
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