#ifndef NARY_TREE_SERIALIZER_TPP
#define NARY_TREE_SERIALIZER_TPP

#include <cstring>
#include <sstream>

namespace nary_tree {

template<typename T>
TreeSerializer<T>::TreeSerializer(std::uint64_t arity) : n_(arity) {}

namespace {

inline bool isAllDigits(const std::string& s) {
    if (s.empty()) {
        return false;
    }
    for (std::uint64_t i = 0; i < s.size(); ++i) {
        if (s[i] < '0' || s[i] > '9') {
            return false;
        }
    }
    return true;
}

inline std::uint64_t parseIndex(const std::string& s) {
    std::uint64_t r = 0;
    for (std::uint64_t i = 0; i < s.size(); ++i) {
        const std::uint64_t d = static_cast<std::uint64_t>(s[i] - '0');
        if (r > (static_cast<std::uint64_t>(-1) - d) / 10) {
            throw InvalidFormatException("child index overflow");
        }
        r = r * 10 + d;
    }
    return r;
}

inline std::string trim(const std::string& s) {
    std::uint64_t b = 0, e = s.size();
    while (b < e && (s[b] == ' ' || s[b] == '\t' || s[b] == '\r' || s[b] == '\n')) {
        ++b;
    }
    while (e > b && (s[e-1] == ' ' || s[e-1] == '\t' || s[e-1] == '\r' || s[e-1] == '\n')) {
        --e;
    }
    return s.substr(b, e - b);
}

} // namespace

template<typename T>
T TreeSerializer<T>::valueFromString(const std::string& s) const {
    if constexpr (std::is_same_v<T, std::string>) {
        return s;
    } else if constexpr (std::is_same_v<T, char>) {
        if (s.size() != 1) {
            throw InvalidFormatException("expected single char");
        }
        return s[0];
    } else {
        std::istringstream iss(s);
        T v{};
        iss >> v;
        if (iss.fail() || !iss.eof()) {
            throw InvalidFormatException("cannot parse value from '" + s + "'");
        }
        return v;
    }
}

template<typename T>
void TreeSerializer<T>::parseNextItem(const std::string& format, std::uint64_t& pos, std::uint64_t n,
                                      FormatItem& item) const {
    if (pos >= format.size()) {
        throw InvalidFormatException("unexpected end of format");
    }
    const char c = format[pos];

    if (c == 'K') {
        item.leftDelim = 0; 
        item.rightDelim = 0;
        item.isRoot = true; 
        item.childIndex = 0;
        ++pos;
        return;
    }
    const char* delims = "{}[]()<>";
    if (std::strchr(delims, c) == nullptr) {
        throw InvalidFormatException(std::string("unexpected char '") + c + "'");
    }
    item.leftDelim = c;
    ++pos;
    if (pos >= format.size()) {
        throw InvalidFormatException("unexpected end of format");
    }

    if (format[pos] == 'K') {
        ++pos;
        if (pos >= format.size() || std::strchr(delims, format[pos]) == nullptr) {
            throw InvalidFormatException("expected right delimiter after K");
        }
        item.rightDelim = format[pos]; ++pos;
        item.isRoot = true; item.childIndex = 0;
        return;
    }
    const std::uint64_t start = pos;
    while (pos < format.size() && format[pos] >= '0' && format[pos] <= '9') {
        ++pos;
    }
    if (pos == start) {
        throw InvalidFormatException("expected K or child index");
    }
    const std::uint64_t idx = parseIndex(format.substr(start, pos - start));
    if (idx < 1 || idx > n) {
        throw InvalidFormatException("child index out of range 1.." + std::to_string(n));
    }
    if (pos >= format.size() || std::strchr(delims, format[pos]) == nullptr) {
        throw InvalidFormatException("expected right delimiter");
    }
    item.rightDelim = format[pos];
    ++pos;
    item.isRoot = false;
    item.childIndex = idx - 1;
}

template<typename T>
void TreeSerializer<T>::validateFormat(const std::string& format, std::uint64_t n) const {
    if (format.empty()) {
        throw InvalidFormatException("empty format");
    }
    if (n == 0) {
        throw InvalidNException(n);
    }
    bool* seen = new bool[n]();
    std::uint64_t pos = 0, rootCount = 0;
    try {
        while (pos < format.size()) {
            FormatItem item;
            parseNextItem(format, pos, n, item);
            if (item.isRoot) {
                ++rootCount;
            } else {
                if (seen[item.childIndex]) {
                    throw InvalidFormatException("duplicate child index");
                }
                seen[item.childIndex] = true;
            }
        }
    } catch (...) {
        delete[] seen;
        throw;
    }
    delete[] seen;
    if (rootCount != 1) {
        throw InvalidFormatException("format must contain exactly one K");
    }
}

template<typename T>
void TreeSerializer<T>::writeFixedRec(std::ostream& os, const Node* node, std::uint64_t n) const {
    os << node->getValue() << '(';
    for (std::uint64_t i = 0; i < n; ++i) {
        if (i > 0) os << ',';
        const Node* child = node->getChild(i);
        if (!child) os << '_';
        else writeFixedRec(os, child, n);
    }
    os << ')';
}

template<typename T>
void TreeSerializer<T>::writeFormatRec(std::ostream& os, const Node* node, std::uint64_t n,
                                       const std::string& format) const {
    std::uint64_t pos = 0;
    while (pos < format.size()) {
        FormatItem item;
        parseNextItem(format, pos, n, item);
        if (item.isRoot) {
            if (item.leftDelim) os << item.leftDelim;
            os << node->getValue();
            if (item.rightDelim) os << item.rightDelim;
        } else {
            os << item.leftDelim;
            const Node* child = node->getChild(item.childIndex);
            if (child) {
                writeFormatRec(os, child, n, format);
            }
            os << item.rightDelim;
        }
    }
}

template<typename T>
void TreeSerializer<T>::writeParentListRec(std::ostream& os, const Node* node, std::uint64_t n,
                                           long long parentIdx, std::uint64_t childIdx,
                                           std::uint64_t& nextIdx) const {
    if (nextIdx > 0) os << "; ";
    os << node->getValue() << ':' << parentIdx << ':' << childIdx;
    const std::uint64_t myIdx = nextIdx++;
    for (std::uint64_t i = 0; i < n; ++i) {
        const Node* child = node->getChild(i);
        if (child) {
            writeParentListRec(os, child, n, static_cast<long long>(myIdx), i, nextIdx);
        }
    }
}

template<typename T>
void TreeSerializer<T>::writePrettyRec(std::ostream& os, const Node* node, std::uint64_t n,
                                       const std::string& prefix, bool showIdx) const {
    std::uint64_t lastIdx = 0;
    bool hasAny = false;
    for (std::uint64_t i = 0; i < n; ++i) {
        if (node->getChild(i)) {
            lastIdx = i;
            hasAny = true;
        }
    }
    if (!hasAny) return;
    for (std::uint64_t i = 0; i < n; ++i) {
        const Node* child = node->getChild(i);
        if (!child) {
            continue;
        }
        const bool last = (i == lastIdx);
        os << prefix << (last ? "└── " : "├── ");
        if (showIdx) os << '[' << i << "] ";
        os << child->getValue() << '\n';
        writePrettyRec(os, child, n, prefix + (last ? "    " : "│   "), showIdx);
    }
}

template<typename T>
void TreeSerializer<T>::writeFixed(std::ostream& os, const NaryTree<T>& t) const {
    if (t.empty()) {
        return;
    }
    writeFixedRec(os, t.root_, t.getN());
}

template<typename T>
void TreeSerializer<T>::writeFormat(std::ostream& os, const NaryTree<T>& t, const std::string& fmt) const {
    validateFormat(fmt, t.getN());
    if (t.empty()) {
        return;
    }
    writeFormatRec(os, t.root_, t.getN(), fmt);
}

template<typename T>
void TreeSerializer<T>::writeParentList(std::ostream& os, const NaryTree<T>& t) const {
    if (t.empty()) {
        return;
    }
    std::uint64_t next = 0;
    writeParentListRec(os, t.root_, t.getN(), -1, 0, next);
}

template<typename T>
void TreeSerializer<T>::writePretty(std::ostream& os, const NaryTree<T>& t, bool showIdx) const {
    if (t.empty()) {
        return;
    }
    os << t.root_->getValue() << '\n';
    writePrettyRec(os, t.root_, t.getN(), "", showIdx);
}

template<typename T>
typename NaryTree<T>::Node* TreeSerializer<T>::parseFixed(std::istream& is) const {
    std::string valStr;
    char c = 0;
    while (is.get(c)) {
        if (c == '(') {
            break;
        }
        valStr += c;
    }
    if (c != '(') {
        throw InvalidFormatException("expected '(' in fixed");
    }
    T val = valueFromString(valStr);
    Node* node = new Node(val, n_);
    try {
        for (std::uint64_t i = 0; i < n_; ++i) {
            if (i > 0) {
                char sep;
                if (!is.get(sep) || sep != ',') {
                    throw InvalidFormatException("expected ',' in fixed");
                }
            }
            const int peekCh = is.peek();
            if (peekCh == std::char_traits<char>::eof()) {
                throw InvalidFormatException("unexpected end in fixed");
            }
            if (peekCh == '_') {
                is.get();
                continue;
            }
            Node* child = parseFixed(is);
            node->setChild(i, child);
        }
        char close;
        if (!is.get(close) || close != ')') {
            throw InvalidFormatException("expected ')' in fixed");
        }
    } catch (...) {
        NaryTree<T>(n_).deleteSubtree(node);
        throw;
    }
    return node;
}

template<typename T>
typename NaryTree<T>::Node* TreeSerializer<T>::parseFormat(std::istream& is, const std::string& format) const {
    Node** children = new Node*[n_]();
    Node* node = nullptr;
    try {
        std::uint64_t fpos = 0;
        bool hasValue = false;
        T value{};

        while (fpos < format.size()) {
            FormatItem item;
            parseNextItem(format, fpos, n_, item);
            if (item.isRoot) {
                if (item.leftDelim) {
                    char l;
                    if (!is.get(l) || l != item.leftDelim) {
                        throw InvalidFormatException("expected left delimiter for K");
                    }
                }
                std::string valStr;
                char ch = 0;
                if (item.rightDelim) {
                    while (is.get(ch) && ch != item.rightDelim) {
                        valStr += ch;
                    }
                    if (ch != item.rightDelim) {
                        throw InvalidFormatException("missing right delimiter for K");
                    }
                } else {
                    while (is.get(ch)) {
                        if (std::strchr("{}[]()<>", ch)) {
                            is.unget();
                            break;
                        }
                        valStr += ch;
                    }
                }
                value = valueFromString(valStr);
                hasValue = true;
            } else {
                char l;
                if (!is.get(l) || l != item.leftDelim) {
                    throw InvalidFormatException("expected left delimiter");
                }
                const int pk = is.peek();
                if (pk == static_cast<unsigned char>(item.rightDelim)) {
                    is.get();
                    continue;
                }
                Node* child = parseFormat(is, format);
                children[item.childIndex] = child;
                char r;
                if (!is.get(r) || r != item.rightDelim) {
                    throw InvalidFormatException("expected right delimiter");
                }
            }
        }
        if (!hasValue) {
            throw InvalidFormatException("no K in format");
        }

        node = new Node(value, n_);
        for (std::uint64_t i = 0; i < n_; ++i) {
            if (children[i]) {
                node->setChild(i, children[i]);
            }
        }
    } catch (...) {
        if (node != nullptr) {
            NaryTree<T>(n_).deleteSubtree(node);
        } else {
            for (std::uint64_t i = 0; i < n_; ++i) {
                if (children[i]) {
                    NaryTree<T>(n_).deleteSubtree(children[i]);
                }
            }
        }
        delete[] children;
        throw;
    }
    delete[] children;
    return node;
}

template<typename T>
void TreeSerializer<T>::parsePrettyChildren(const std::string& all, std::uint64_t& pos, Node* parent,
                                            std::uint64_t expectedChildDepth) const {
    std::uint64_t nextSlot = 0;
    while (pos < all.size()) {
        std::uint64_t lineEnd = all.find('\n', pos);
        if (lineEnd == std::string::npos) {
            lineEnd = all.size();
        }
        std::string line = all.substr(pos, lineEnd - pos);
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line.empty()) {
            pos = lineEnd + 1;
            break;
        }

        std::uint64_t depth = 0, i = 0;
        while (i + 3 <= line.size() && line.compare(i, 3, "│") == 0) {
            depth++;
            i += 6;
        }
        while (i + 4 <= line.size() && line.compare(i, 4, "    ") == 0) {
            depth++;
            i += 4;
        }

        if (depth < expectedChildDepth) {
            return;
        }
        if (depth > expectedChildDepth) {
            throw InvalidFormatException("unexpected indentation");
        }

        if (line.compare(i, 10, "├── ") == 0) {
            i += 10;
        } else if (line.compare(i, 10, "└── ") == 0) {
            i += 10;
        } else {
            throw InvalidFormatException("expected connector");
        }

        std::string rest = line.substr(i);
        std::uint64_t slot = nextSlot++;
        if (!rest.empty() && rest[0] == '[') {
            const std::uint64_t cp = rest.find(']');
            if (cp != std::string::npos && cp + 1 < rest.size() && rest[cp + 1] == ' ') {
                const std::string digits = rest.substr(1, cp - 1);
                if (isAllDigits(digits)) {
                    slot = parseIndex(digits);
                    if (slot >= n_) {
                        throw InvalidFormatException("slot out of range");
                    }
                    rest = rest.substr(cp + 2);
                }
            }
        }
        T val = valueFromString(rest);
        if (parent->hasChild(slot)) {
            throw InvalidFormatException("duplicate slot");
        }
        Node* child = new Node(val, n_);
        parent->setChild(slot, child);
        pos = lineEnd + 1;
        parsePrettyChildren(all, pos, child, depth + 1);
    }
}

template<typename T>
NaryTree<T>* TreeSerializer<T>::readFixed(std::istream& is) const {
    is >> std::ws;
    if (is.peek() == std::char_traits<char>::eof()) {
        return nullptr;
    }
    Node* root = parseFixed(is);
    NaryTree<T>* r = new NaryTree<T>(n_);
    r->root_ = root;
    return r;
}

template<typename T>
NaryTree<T>* TreeSerializer<T>::readFormat(std::istream& is, const std::string& fmt) const {
    validateFormat(fmt, n_);
    is >> std::ws;
    if (is.peek() == std::char_traits<char>::eof()) {
        return nullptr;
    }
    Node* root = parseFormat(is, fmt);
    NaryTree<T>* r = new NaryTree<T>(n_);
    r->root_ = root;
    return r;
}

template<typename T>
NaryTree<T>* TreeSerializer<T>::readParentList(std::istream& is) const {
    std::string all;
    char ch;
    while (is.get(ch)) {
        all += ch;
    }
    if (trim(all).empty()) {
        return nullptr;
    }

    std::uint64_t count = 1;
    for (std::uint64_t i = 0; i < all.size(); ++i) {
        if (all[i] == ';') {
            ++count;
        }
    }

    Node** nodes = new Node*[count]();
    long long* parents = new long long[count];
    std::uint64_t* childIdx = new std::uint64_t[count];
    std::uint64_t parsed = 0;
    try {
        std::uint64_t pos = 0;
        while (pos < all.size()) {
            std::uint64_t end = all.find(';', pos);
            if (end == std::string::npos) {
                end = all.size();
            }
            const std::string entry = trim(all.substr(pos, end - pos));
            if (entry.empty()) {
                throw InvalidFormatException("empty entry");
            }

            const std::uint64_t c1 = entry.find(':');
            const std::uint64_t c2 = (c1 == std::string::npos) ? std::string::npos : entry.find(':', c1 + 1);
            if (c1 == std::string::npos || c2 == std::string::npos) {
                throw InvalidFormatException("expected 'value:parent:child'");
            }

            T val = valueFromString(entry.substr(0, c1));
            long long pi;
            {
                std::istringstream iss(entry.substr(c1 + 1, c2 - c1 - 1));
                iss >> pi;
                if (iss.fail() || !iss.eof()) {
                    throw InvalidFormatException("invalid parent index");
                }
            }
            std::uint64_t ci;
            { 
                std::istringstream iss(entry.substr(c2 + 1));
                iss >> ci;
                if (iss.fail() || !iss.eof()) {
                    throw InvalidFormatException("invalid child index");
                }
            }

            nodes[parsed] = new Node(val, n_);
            parents[parsed] = pi;
            childIdx[parsed] = ci;
            ++parsed;
            pos = end + 1;
        }

        long long rootIndex = -1;
        for (std::uint64_t i = 0; i < parsed; ++i) {
            if (parents[i] == -1) {
                if (rootIndex != -1) {
                    throw InvalidFormatException("multiple roots");
                }
                rootIndex = static_cast<long long>(i);
                continue;
            }
            if (parents[i] < 0 || static_cast<std::uint64_t>(parents[i]) >= i) {
                throw InvalidFormatException("parent must precede");
            }
            if (childIdx[i] >= n_) {
                throw InvalidFormatException("child index out of range");
            }
            for (std::uint64_t j = 0; j < i; ++j) {
                if (parents[j] == parents[i] && childIdx[j] == childIdx[i]) {
                    throw InvalidFormatException("duplicate (parent, index)");
                }
            }
        }
        if (rootIndex == -1) {
            throw InvalidFormatException("no root");
        }

        for (std::uint64_t i = 0; i < parsed; ++i) {
            if (parents[i] != -1) {
                nodes[parents[i]]->setChild(childIdx[i], nodes[i]);
            }
        }

        NaryTree<T>* r = new NaryTree<T>(n_);
        r->root_ = nodes[rootIndex];
        delete[] nodes;
        delete[] parents;
        delete[] childIdx;
        return r;
    } catch (...) {
        for (std::uint64_t k = 0; k < parsed; ++k) {
            delete nodes[k];
        }
        delete[] nodes;
        delete[] parents;
        delete[] childIdx;
        throw;
    }
}

template<typename T>
NaryTree<T>* TreeSerializer<T>::readPretty(std::istream& is) const {
    std::string all;
    char ch;
    while (is.get(ch)) {
        all += ch;
    }
    if (trim(all).empty()) {
        return nullptr;
    }

    std::uint64_t lineEnd = all.find('\n');
    if (lineEnd == std::string::npos) {
        lineEnd = all.size();
    }
    std::string rootLine = all.substr(0, lineEnd);
    if (!rootLine.empty() && rootLine.back() == '\r') {
        rootLine.pop_back();
    }
    T rootVal = valueFromString(rootLine);
    Node* root = new Node(rootVal, n_);
    std::uint64_t pos = (lineEnd == all.size()) ? all.size() : lineEnd + 1;
    try {
        parsePrettyChildren(all, pos, root, 0);
    } catch (...) {
        NaryTree<T>(n_).deleteSubtree(root);
        throw;
    }
    NaryTree<T>* r = new NaryTree<T>(n_);
    r->root_ = root;
    return r;
}

} // namespace nary_tree

#endif // NARY_TREE_SERIALIZER_TPP