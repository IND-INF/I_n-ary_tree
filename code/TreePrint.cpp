#include "TreePrint.h"
#include "nary_tree/NaryTreeExceptions.h"

#include <sstream>

namespace tree_print {
namespace {

const std::size_t kNoChild = static_cast<std::size_t>(-1);

std::size_t skipSubtree(const std::string& s, std::size_t pos) {
    pos = s.find('(', pos);
    int depth = 0;
    while (pos < s.size()) {
        if (s[pos] == '(') ++depth;
        else if (s[pos] == ')') {
            --depth;
            if (depth == 0) return pos + 1;
        }
        ++pos;
    }
    throw nary_tree::InvalidFormatException("unbalanced parentheses");
}

void printSubtree(std::ostream& os, const std::string& s, std::size_t& pos, std::size_t n, const std::string& prefix,
                  bool isLast, std::size_t childIdx, bool showIdx) {
    const std::size_t open = s.find('(', pos);
    if (open == std::string::npos) {
        throw nary_tree::InvalidFormatException("expected '('");
    }
    const std::string value = s.substr(pos, open - pos);
    pos = open + 1;

    if (childIdx == kNoChild) {
        os << value << '\n';
    } else {
        os << prefix << (isLast ? "└── " : "├── ");
        if (showIdx) os << '[' << childIdx << "] ";
        os << value << '\n';
    }

    const std::string childPrefix = (childIdx == kNoChild) ? std::string() : prefix + (isLast ? "    " : "│   ");

    std::size_t scan = pos;
    std::size_t last = kNoChild;
    for (std::size_t i = 0; i < n; ++i) {
        if (i > 0) ++scan;
        if (s[scan] == '_') ++scan;
        else {
            scan = skipSubtree(s, scan);
            last = i;
        }
    }

    for (std::size_t i = 0; i < n; ++i) {
        if (i > 0) ++pos;
        if (s[pos] == '_') { ++pos; continue; }
        printSubtree(os, s, pos, n, childPrefix, i == last, i, showIdx);
    }

    if (pos >= s.size() || s[pos] != ')') {
        throw nary_tree::InvalidFormatException("expected ')'");
    }
    ++pos;
}

} // namespace

void fromFixed(std::ostream& os, const std::string& fixed, std::size_t n, bool showChildIndices) {
    if (fixed.empty()) return;
    if (n == 0) throw nary_tree::InvalidNException(n);

    std::size_t pos = 0;
    printSubtree(os, fixed, pos, n, std::string(), true, kNoChild, showChildIndices);
    if (pos != fixed.size()) {
        throw nary_tree::InvalidFormatException("trailing characters");
    }
}

std::string fromFixed(const std::string& fixed, std::size_t n, bool showChildIndices) {
    std::ostringstream oss;
    fromFixed(oss, fixed, n, showChildIndices);
    return oss.str();
}

} // namespace tree_print