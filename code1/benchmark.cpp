#include "benchmark.h"
#include "nary_tree/NaryTree.h"
#include "nary_tree/TreeSerializer.h"

#include <chrono>
#include <iostream>
#include <sstream>

namespace benchmark {
    
namespace {

using Clock = std::chrono::high_resolution_clock;
using MsDuration = std::chrono::duration<double, std::milli>;

template<typename F>
double timeMs(F&& f) {
    const auto start = Clock::now();
    f();
    const auto end = Clock::now();
    return std::chrono::duration_cast<MsDuration>(end - start).count();
}

std::string formatMs(double ms) {
    if (ms < 0) return "-" + formatMs(-ms);
    const std::uint64_t hundredths = static_cast<std::uint64_t>(ms * 100.0 + 0.5);
    std::string s = std::to_string(hundredths / 100);
    s += '.';
    const std::uint64_t frac = hundredths % 100;
    if (frac < 10) s += '0';
    s += std::to_string(frac);
    return s;
}

std::string padRight(const std::string& s, std::uint64_t w) {
    if (s.size() >= w) return s;
    return s + std::string(w - s.size(), ' ');
}

std::string padLeft(const std::string& s, std::uint64_t w) {
    if (s.size() >= w) return s;
    return std::string(w - s.size(), ' ') + s;
}

void serializeNode(std::string& out, std::uint64_t node, std::uint64_t N, std::uint64_t arity) {
    out += std::to_string(node);
    out += '(';
    const std::uint64_t maxSz = static_cast<std::uint64_t>(-1);
    for (std::uint64_t i = 0; i < arity; ++i) {
        if (i > 0) out += ',';

        if (arity != 0 && node > (maxSz - i - 1) / arity) {
            out += '_';
            continue;
        }
        const std::uint64_t child = node * arity + i + 1;
        if (child < N) {
            serializeNode(out, child, N, arity);
        } else {
            out += '_';
        }
    }
    out += ')';
}

std::string generateFixedString(std::uint64_t N, std::uint64_t arity) {
    if (N == 0) return std::string();
    std::string out;
    serializeNode(out, 0, N, arity);
    return out;
}

void printHeader() {
    std::cout << padRight("N", 12)
              << padRight("operation", 28)
              << padLeft("time (ms)", 15) << '\n';
    std::cout << std::string(55, '-') << '\n';
}

void report(std::uint64_t N, const std::string& op, const std::string& timeStr) {
    std::cout << padRight(std::to_string(N), 12)
              << padRight(op, 28)
              << padLeft(timeStr, 15) << '\n';
}

template<typename T>
std::string fixedString(const nary_tree::NaryTree<T>& tree) {
    std::ostringstream oss;
    nary_tree::TreeSerializer<T> ts(tree.getN());
    ts.writeFixed(oss, tree);
    return oss.str();
}

void testSize(std::uint64_t N, std::uint64_t arity) {
    std::cout << "  N=" << N << " arity=" << arity << " ... " << std::flush;

    try {
        std::string fixedStr = generateFixedString(N, arity);
        std::cout << "(str " << (fixedStr.size() / (1024.0 * 1024.0))
                  << " MB) " << std::flush;

        nary_tree::TreeSerializer<int> ts(arity);

        nary_tree::NaryTree<int>* tree = nullptr;
        const double buildMs = timeMs([&]() {
            std::istringstream iss(fixedStr);
            tree = ts.readFixed(iss);
        });
        report(N, "readFixed (build)", formatMs(buildMs));
        std::string().swap(fixedStr);

        volatile std::uint64_t sink = 0;
        const double tPre = timeMs([&]() {
            sink = 0;
            tree->traverse(nary_tree::TraversalOrder::RootLeftRight, [&sink](const int&) { sink = sink + 1; });
        });
        report(N, "traverse RootLeftRight", formatMs(tPre));

        const double tPost = timeMs([&]() {
            sink = 0;
            tree->traverse(nary_tree::TraversalOrder::LeftRightRoot, [&sink](const int&) { sink = sink + 1; });
        });
        report(N, "traverse LeftRightRoot", formatMs(tPost));

        const double tBest = timeMs([&]() {
            sink = tree->contains(0) ? 1 : 0;
        });
        report(N, "contains (root, best)", formatMs(tBest));

        const double tWorst = timeMs([&]() {
            sink = tree->contains(-1) ? 1 : 0;
        });
        report(N, "contains (missing, worst)", formatMs(tWorst));

        try {
            nary_tree::NaryTree<int>* mapped = nullptr;
            const double tMap = timeMs([&]() {
                mapped = tree->map<int>([](const int& v) { return v + 1; });
            });
            report(N, "map", formatMs(tMap));
            delete mapped;
        } catch (const std::bad_alloc&) {
            report(N, "map", "OOM");
        }

        volatile int sum = 0;
        const double tReduce = timeMs([&]() {
            sum = tree->reduce<int>([](const int& v, const int& acc) { return v + acc; }, 0);
        });
        report(N, "reduce (sum)", formatMs(tReduce));

        std::string serialized;
        const double tSer = timeMs([&]() {
            std::ostringstream oss;
            ts.writeFixed(oss, *tree);
            serialized = oss.str();
        });
        report(N, "writeFixed", formatMs(tSer));

        nary_tree::NaryTree<int>* restored = nullptr;
        const double tDeser = timeMs([&]() {
            std::istringstream iss(serialized);
            restored = ts.readFixed(iss);
        });
        report(N, "readFixed (round)", formatMs(tDeser));
        delete restored;
        std::string().swap(serialized);

    } catch (const std::bad_alloc&) {
        std::cout << "OUT OF MEMORY\n";
        report(N, "OUT OF MEMORY", "OOM");
    } catch (const std::exception& e) {
        std::cout << "ERROR: " << e.what() << "\n";
    }
}

} // namespace

void run() {
    std::cout << "\n=== Performance benchmark ===\n";
    std::cout << "WARNING: very large sizes (>= 10^7) require significant RAM.\n";

    std::cout << "Arity (>= 2, default 2): ";
    std::string line;
    if (!std::getline(std::cin, line)) return;
    std::uint64_t arity = 2;
    if (!line.empty()) {
        try { arity = static_cast<std::uint64_t>(std::stoull(line)); }
        catch (...) { arity = 2; }
    }
    if (arity < 2) {
        std::cout << "arity must be >= 2 (arity=1 creates a chain of depth N)\n";
        return;
    }

    std::cout << "Sizes:\n"
              << "  1. 10^4, 10^5, 10^6 (safe)\n"
              << "  2. + 10^7 (medium, needs ~1 GB free RAM)\n"
              << "  3. + 10^8 (very large, needs ~7 GB free RAM)\n"
              << "Choice (default 1): ";
    std::string choice;
    if (!std::getline(std::cin, choice)) return;
    if (choice.empty()) choice = "1";

    std::uint64_t sizes[5];
    std::uint64_t count = 0;
    sizes[count++] = 10000;
    sizes[count++] = 100000;
    sizes[count++] = 1000000;
    if (choice == "2" || choice == "3") sizes[count++] = 10000000;
    if (choice == "3") sizes[count++] = 100000000;

    std::cout << "\n--- running ---\n";
    printHeader();
    for (std::uint64_t i = 0; i < count; ++i) {
        testSize(sizes[i], arity);
    }
    std::cout << "\n=== done ===\n";
}

} // namespace benchmark