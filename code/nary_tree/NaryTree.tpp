#ifndef NARY_TREE_TPP
#define NARY_TREE_TPP

#include <cstring>
#include <sstream>
#include <type_traits>
#include <stdexcept>

namespace nary_tree {

namespace detail {

inline bool isAllDigits(const std::string& s) {
    if (s.empty()) return false;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] < '0' || s[i] > '9') return false;
    }
    return true;
}

inline std::size_t parseIndex(const std::string& s) {
    std::size_t result = 0;
    for (std::size_t i = 0; i < s.size(); ++i) {
        const std::size_t digit = static_cast<std::size_t>(s[i] - '0');
        if (result > (static_cast<std::size_t>(-1) - digit) / 10) {
            throw InvalidFormatException("child index overflow");
        }
        result = result * 10 + digit;
    }
    return result;
}

template<typename T2>
T2 valueFromString(const std::string& s) {
    if constexpr (std::is_same_v<T2, std::string>) {
        return s;
    } else if constexpr (std::is_same_v<T2, char>) {
        if (s.size() != 1) {
            throw InvalidFormatException("expected single character, got '" + s + "'");
        }
        return s[0];
    } else {
        std::istringstream iss(s);
        T2 v{};
        iss >> v;
        if (iss.fail() || !iss.eof()) {
            throw InvalidFormatException("cannot parse value from '" + s + "'");
        }
        return v;
    }
}

inline std::string trim(const std::string& s) {
    std::size_t b = 0;
    while (b < s.size() && (s[b] == ' ' || s[b] == '\t' || s[b] == '\r' || s[b] == '\n')) {
        ++b;
    }
    std::size_t e = s.size();
    while (e > b && (s[e - 1] == ' ' || s[e - 1] == '\t' || s[e - 1] == '\r' || s[e - 1] == '\n')) {
        --e;
    }
    return s.substr(b, e - b);
}

} // namespace detail

template<typename T>
NaryTree<T>::Node::Node(const T& value, std::size_t n) : value_(value), children_(new Node*[n]) {
    for (std::size_t i = 0; i < n; ++i) {
        children_[i] = nullptr;
    }
}

template<typename T>
NaryTree<T>::Node::~Node() {
    delete[] children_;
}

template<typename T>
const T& NaryTree<T>::Node::getValue() const {
    return value_;
}

template<typename T>
void NaryTree<T>::Node::setValue(const T& value) {
    value_ = value;
}

template<typename T>
typename NaryTree<T>::Node* NaryTree<T>::Node::getChild(std::size_t idx) {
    return children_[idx];
}

template<typename T>
const typename NaryTree<T>::Node* NaryTree<T>::Node::getChild(std::size_t idx) const {
    return children_[idx];
}

template<typename T>
void NaryTree<T>::Node::setChild(std::size_t idx, Node* child) {
    children_[idx] = child;
}

template<typename T>
bool NaryTree<T>::Node::hasChild(std::size_t idx) const {
    return children_[idx] != nullptr;
}

template<typename T>
NaryTree<T>::NaryTree(std::size_t n) : root_(nullptr), n_(n) {
    if (n_ == 0) {
        throw InvalidNException(n_);
    }
}

template<typename T>
NaryTree<T>::NaryTree(const NaryTree& other) : root_(nullptr), n_(other.n_) {
    root_ = copySubtree(other.root_, n_);
}

template<typename T>
NaryTree<T>& NaryTree<T>::operator=(const NaryTree& other) {
    if (this != &other) {
        NaryTree tmp(other);
        std::swap(root_, tmp.root_);
        std::swap(n_, tmp.n_);
    }
    return *this;
}

template<typename T>
NaryTree<T>::~NaryTree() {
    clear();
}

template<typename T>
std::size_t NaryTree<T>::getN() const {
    return n_;
}

template<typename T>
bool NaryTree<T>::empty() const {
    return root_ == nullptr;
}

template<typename T>
void NaryTree<T>::clear() {
    deleteSubtree(root_, n_);
    root_ = nullptr;
}

template<typename T>
void NaryTree<T>::insertRoot(const T& value) {
    if (root_ != nullptr) {
        throw RootAlreadyExistsException();
    }
    root_ = new Node(value, n_);
}

template<typename T>
void NaryTree<T>::insert(const T& value, const T& parentValue, std::size_t childIndex) {
    if (root_ == nullptr) {
        throw EmptyTreeException("insert");
    }
    if (childIndex >= n_) {
        throw ChildIndexException(childIndex, n_);
    }

    Node* parent = findNodeRec(root_, parentValue);
    if (parent == nullptr) {
        throw NodeNotFoundException("parent value not found in tree");
    }
    if (parent->hasChild(childIndex)) {
        throw ChildOccupiedException(childIndex);
    }

    parent->setChild(childIndex, new Node(value, n_));
}

template<typename T>
bool NaryTree<T>::contains(const T& value) const {
    if (root_ == nullptr) {
        return false;
    }
    return containsRec(root_, value);
}

template<typename T>
void NaryTree<T>::remove(const T& value) {
    if (root_ == nullptr) {
        throw EmptyTreeException("remove");
    }
    if (root_->getValue() == value) {
        clear();
        return;
    }
    if (!removeRec(root_, value)) {
        throw NodeNotFoundException("target value not found in tree");
    }
}

template<typename T>
void NaryTree<T>::traverse(TraversalOrder order, std::function<void(const T&)> callback) const {
    if (root_ == nullptr) {
        return;
    }
    traverseRec(root_, order, callback);
}

template<typename T>
template<typename T2>
NaryTree<T2>* NaryTree<T>::map(std::function<T2(const T&)> f) const {
    if (root_ == nullptr) {
        return nullptr;
    }
    NaryTree<T2>* result = new NaryTree<T2>(n_);
    try {
        result->root_ = mapRec<T2>(root_, n_, f);
    } catch (...) {
        delete result;
        throw;
    }
    return result;
}

template<typename T>
template<typename T2>
T2 NaryTree<T>::reduce(std::function<T2(const T&, const T2&)> f, const T2& init, TraversalOrder order) const {
    T2 acc = init;
    if (root_ == nullptr) {
        return acc;
    }
    traverse(order, [&acc, &f](const T& value) {
        acc = f(value, acc);
    });
    return acc;
}

template<typename T>
NaryTree<T>* NaryTree<T>::extractSubtree(const T& value) const {
    const Node* found = findNodeRec(root_, value);
    if (found == nullptr) {
        throw NodeNotFoundException("extractSubtree: value not found");
    }

    NaryTree<T>* result = new NaryTree<T>(n_);
    try {
        result->root_ = copySubtree(found, n_);
    } catch (...) {
        delete result;
        throw;
    }
    return result;
}

template<typename T>
bool NaryTree<T>::containsSubtree(const NaryTree<T>& subtree) const {
    if (subtree.root_ == nullptr || root_ == nullptr) {
        return false;
    }
    if (n_ != subtree.n_) {
        return false;
    }
    return containsSubtreeRec(root_, subtree.root_, n_);
}

template<typename T>
std::string NaryTree<T>::toStringFixed() const {
    std::string out;
    if (root_ != nullptr) {
        toStringFixedRec(root_, out);
    }
    return out;
}

template<typename T>
std::string NaryTree<T>::toStringFormat(const std::string& format) const {
    if (root_ == nullptr) {
        return std::string();
    }
    validateFormat(format, n_);
    std::string out;
    toStringFormatRec(root_, format, out);
    return out;
}

template<typename T>
std::string NaryTree<T>::toStringParentList() const {
    std::string out;
    if (root_ != nullptr) {
        std::size_t next = 0;
        toStringParentListRec(root_, -1, 0, next, out);
    }
    return out;
}

template<typename T>
NaryTree<T>* NaryTree<T>::fromStringFixed(const std::string& str, std::size_t n) {
    if (n == 0) {
        throw InvalidNException(n);
    }
    if (str.empty()) {
        return nullptr;
    }

    std::size_t pos = 0;
    Node* root = nullptr;
    try {
        root = parseFixed(str, pos, n);
        if (pos != str.size()) {
            deleteSubtree(root, n);
            throw InvalidFormatException("trailing characters after fixed-format tree");
        }
    } catch (...) {
        throw;
    }

    NaryTree<T>* result = new NaryTree<T>(n);
    result->root_ = root;
    return result;
}

template<typename T>
NaryTree<T>* NaryTree<T>::fromStringFormat(const std::string& str, const std::string& format, std::size_t n) {
    validateFormat(format, n);

    if (str.empty()) {
        return nullptr;
    }

    std::size_t pos = 0;
    Node* root = parseFormat(str, pos, format, n);
    if (pos != str.size()) {
        deleteSubtree(root, n);
        throw InvalidFormatException("trailing characters after formatted tree");
    }

    NaryTree<T>* result = new NaryTree<T>(n);
    result->root_ = root;
    return result;
}

template<typename T>
NaryTree<T>* NaryTree<T>::fromStringParentList(const std::string& str, std::size_t n) {
    if (n == 0) {
        throw InvalidNException(n);
    }
    if (str.empty()) {
        return nullptr;
    }

    std::size_t count = 1;
    for (std::size_t i = 0; i < str.size(); ++i) {
        if (str[i] == ';') {
            ++count;
        }
    }

    Node** nodes = new Node*[count];
    long long* parents = new long long[count];
    std::size_t* childIdx = new std::size_t[count];
    std::size_t parsed = 0;

    try {
        std::size_t pos = 0;
        while (pos < str.size()) {
            std::size_t end = str.find(';', pos);
            if (end == std::string::npos) {
                end = str.size();
            }
            const std::string entry = detail::trim(str.substr(pos, end - pos));
            if (entry.empty()) {
                throw InvalidFormatException("empty entry in parent list");
            }

            const std::size_t c1 = entry.find(':');
            const std::size_t c2 = (c1 == std::string::npos) ? std::string::npos : entry.find(':', c1 + 1);
            if (c1 == std::string::npos || c2 == std::string::npos) {
                throw InvalidFormatException("expected 'value:parent:child' entry");
            }

            const std::string valueStr = entry.substr(0, c1);
            const std::string parentStr =
                entry.substr(c1 + 1, c2 - c1 - 1);
            const std::string childStr = entry.substr(c2 + 1);

            const T value = detail::valueFromString<T>(valueStr);

            long long parentIdx = 0;
            {
                std::istringstream iss(parentStr);
                iss >> parentIdx;
                if (iss.fail() || !iss.eof()) {
                    throw InvalidFormatException("invalid parent index '" + parentStr + "'");
                }
            }
            std::size_t ci = 0;
            {
                std::istringstream iss(childStr);
                iss >> ci;
                if (iss.fail() || !iss.eof()) {
                    throw InvalidFormatException("invalid child index '" + childStr + "'");
                }
            }

            nodes[parsed] = new Node(value, n);
            parents[parsed] = parentIdx;
            childIdx[parsed] = ci;
            ++parsed;

            pos = end + 1;
        }

        long long rootIndex = -1;
        for (std::size_t i = 0; i < parsed; ++i) {
            if (parents[i] == -1) {
                if (rootIndex != -1) {
                    throw InvalidFormatException(
                        "multiple roots in parent list");
                }
                rootIndex = static_cast<long long>(i);
                continue;
            }
            if (parents[i] < 0 ||
                static_cast<std::size_t>(parents[i]) >= i) {
                throw InvalidFormatException(
                    "parent reference must precede its child");
            }
            if (childIdx[i] >= n) {
                throw InvalidFormatException(
                    "child index " + std::to_string(childIdx[i]) +
                    " out of range 0.." + std::to_string(n - 1));
            }
            for (std::size_t j = 0; j < i; ++j) {
                if (parents[j] == parents[i] &&
                    childIdx[j] == childIdx[i]) {
                    throw InvalidFormatException(
                        "duplicate (parent, childIndex) pair");
                }
            }
        }
        if (rootIndex == -1) {
            throw InvalidFormatException("no root in parent list");
        }

        for (std::size_t i = 0; i < parsed; ++i) {
            if (parents[i] != -1) {
                nodes[parents[i]]->setChild(childIdx[i], nodes[i]);
            }
        }

        NaryTree<T>* result = new NaryTree<T>(n);
        result->root_ = nodes[rootIndex];
        delete[] nodes;
        delete[] parents;
        delete[] childIdx;
        return result;

    } catch (...) {
        for (std::size_t k = 0; k < parsed; ++k) {
            delete nodes[k];
        }
        delete[] nodes;
        delete[] parents;
        delete[] childIdx;
        throw;
    }
}

template<typename T>
void NaryTree<T>::deleteSubtree(Node* node, std::size_t n) {
    if (node == nullptr) {
        return;
    }
    for (std::size_t i = 0; i < n; ++i) {
        deleteSubtree(node->getChild(i), n);
    }
    delete node;
}

template<typename T>
typename NaryTree<T>::Node* NaryTree<T>::copySubtree(const typename NaryTree<T>::Node* src, std::size_t n) {
    if (src == nullptr) {
        return nullptr;
    }

    Node* newNode = new Node(src->getValue(), n);
    try {
        for (std::size_t i = 0; i < n; ++i) {
            Node* child = copySubtree(src->getChild(i), n);
            newNode->setChild(i, child);
        }
    } catch (...) {
        deleteSubtree(newNode, n);
        throw;
    }
    return newNode;
}

template<typename T>
typename NaryTree<T>::Node* NaryTree<T>::findNodeRec(Node* node, const T& value) {
    if (node->getValue() == value) {
        return node;
    }
    for (std::size_t i = 0; i < n_; ++i) {
        Node* child = node->getChild(i);
        if (child == nullptr) {
            continue;
        }
        Node* found = findNodeRec(child, value);
        if (found != nullptr) {
            return found;
        }
    }
    return nullptr;
}

template<typename T>
const typename NaryTree<T>::Node* NaryTree<T>::findNodeRec(const Node* node, const T& value) const {
    if (node == nullptr) {
        return nullptr;
    }
    if (node->getValue() == value) {
        return node;
    }
    for (std::size_t i = 0; i < n_; ++i) {
        const Node* child = node->getChild(i);
        const Node* found = findNodeRec(child, value);
        if (found != nullptr) {
            return found;
        }
    }
    return nullptr;
}

template<typename T>
bool NaryTree<T>::containsRec(const Node* node, const T& value) const {
    if (node->getValue() == value) {
        return true;
    }
    for (std::size_t i = 0; i < n_; ++i) {
        const Node* child = node->getChild(i);
        if (child == nullptr) {
            continue;
        }
        if (containsRec(child, value)) {
            return true;
        }
    }
    return false;
}

template<typename T>
bool NaryTree<T>::removeRec(Node* node, const T& value) {
    for (std::size_t i = 0; i < n_; ++i) {
        Node* child = node->getChild(i);
        if (child == nullptr) {
            continue;
        }
        if (child->getValue() == value) {
            deleteSubtree(child, n_);
            node->setChild(i, nullptr);
            return true;
        }
        if (removeRec(child, value)) {
            return true;
        }
    }
    return false;
}

template<typename T>
void NaryTree<T>::traverseRec(const Node* node, TraversalOrder order, std::function<void(const T&)>& cb) const {
    const bool visitRootFirst = (order == TraversalOrder::RootRightLeft || order == TraversalOrder::RootLeftRight);
    const bool visitRootLast = (order == TraversalOrder::RightLeftRoot || order == TraversalOrder::LeftRightRoot);

    if (visitRootFirst) {
        cb(node->getValue());
    }

    if (order == TraversalOrder::RootLeftRight || order == TraversalOrder::LeftRightRoot) {
        for (std::size_t i = 0; i < n_; ++i) {
            const Node* child = node->getChild(i);
            if (child != nullptr) {
                traverseRec(child, order, cb);
            }
        }
    } else {
        for (std::size_t i = n_; i > 0; --i) {
            const Node* child = node->getChild(i - 1);
            if (child != nullptr) {
                traverseRec(child, order, cb);
            }
        }
    }

    if (visitRootLast) {
        cb(node->getValue());
    }
}

template<typename T>
template<typename T2>
typename NaryTree<T2>::Node* NaryTree<T>::mapRec(const Node* src, std::size_t n, std::function<T2(const T&)>& f) {
    if (src == nullptr) {
        return nullptr;
    }

    typedef typename NaryTree<T2>::Node Node2;

    Node2* newNode = new Node2(f(src->getValue()), n);
    try {
        for (std::size_t i = 0; i < n; ++i) {
            Node2* child = mapRec<T2>(src->getChild(i), n, f);
            newNode->setChild(i, child);
        }
    } catch (...) {
        NaryTree<T2>::deleteSubtree(newNode, n);
        throw;
    }
    return newNode;
}

template<typename T>
bool NaryTree<T>::equalSubtrees(const Node* a, const Node* b, std::size_t n) {
    if (a == nullptr && b == nullptr) {
        return true;
    }
    if (a == nullptr || b == nullptr) {
        return false;
    }
    if (!(a->getValue() == b->getValue())) {
        return false;
    }
    for (std::size_t i = 0; i < n; ++i) {
        if (!equalSubtrees(a->getChild(i), b->getChild(i), n)) {
            return false;
        }
    }
    return true;
}

template<typename T>
bool NaryTree<T>::containsSubtreeRec(const Node* node, const Node* target, std::size_t n) const {
    if (node == nullptr) {
        return false;
    }
    if (equalSubtrees(node, target, n)) {
        return true;
    }
    for (std::size_t i = 0; i < n; ++i) {
        if (containsSubtreeRec(node->getChild(i), target, n)) {
            return true;
        }
    }
    return false;
}

template<typename T>
void NaryTree<T>::valueToString(const T& value, std::string& out) {
    std::ostringstream oss;
    oss << value;
    out += oss.str();
}

template<typename T>
void NaryTree<T>::parseNextItem(const std::string& format, std::size_t& pos, std::size_t n, FormatItem& item) {
    if (pos >= format.size()) {
        throw InvalidFormatException("unexpected end of format");
    }

    const char c = format[pos];

    const char* opens  = "({[<";
    const char* closes = ")}]>";
    const char* openPtr = std::strchr(opens, c);
    if (openPtr != nullptr) {
        const std::size_t idx = static_cast<std::size_t>(openPtr - opens);
        const char closeChar = closes[idx];
        const std::size_t closePos = format.find(closeChar, pos + 1);
        if (closePos == std::string::npos) {
            throw InvalidFormatException(std::string("unclosed delimiter '") + c + "'");
        }
        const std::string symbol = format.substr(pos + 1, closePos - pos - 1);
        if (symbol.size() == 1 && symbol[0] == 'K') {
            item.open = c;
            item.close = closeChar;
            item.isRoot = true;
            item.childIndex = 0;
        } else if (!symbol.empty() && detail::isAllDigits(symbol)) {
            const std::size_t i = detail::parseIndex(symbol);
            if (i < 1 || i > n) {
                throw InvalidFormatException("child index " + std::to_string(i) + " out of range 1.." + std::to_string(n));
            }
            item.open = c;
            item.close = closeChar;
            item.isRoot = false;
            item.childIndex = i - 1;
        } else {
            throw InvalidFormatException("unexpected symbol '" + symbol + "' inside delimiters");
        }
        pos = closePos + 1;
        return;
    }

    if (c == 'K') {
        item.open = 0;
        item.close = 0;
        item.isRoot = true;
        item.childIndex = 0;
        ++pos;
        return;
    }
    if (c >= '0' && c <= '9') {
        std::size_t start = pos;
        while (pos < format.size() && format[pos] >= '0' && format[pos] <= '9') {
            ++pos;
        }
        const std::string digits = format.substr(start, pos - start);
        const std::size_t i = detail::parseIndex(digits);
        if (i < 1 || i > n) {
            throw InvalidFormatException("child index " + std::to_string(i) + " out of range 1.." + std::to_string(n));
        }
        item.open = 0;
        item.close = 0;
        item.isRoot = false;
        item.childIndex = i - 1;
        return;
    }

    throw InvalidFormatException(
        std::string("unexpected character '") + c + "' in format");
}

template<typename T>
void NaryTree<T>::validateFormat(const std::string& format, std::size_t n) {
    if (n == 0) {
        throw InvalidNException(n);
    }
    if (format.empty()) {
        throw InvalidFormatException("empty format string");
    }

    std::size_t pos = 0;
    bool first = true;
    std::size_t rootCount = 0;

    bool* seen = new bool[n]();
    try {
        while (pos < format.size()) {
            FormatItem item;
            parseNextItem(format, pos, n, item);

            if (item.open == 0 || item.close == 0) {
                throw InvalidFormatException("every format item must have delimiters");
            }
            if (first && !item.isRoot) {
                throw InvalidFormatException("format must start with K");
            }
            if (item.isRoot) {
                ++rootCount;
            } else {
                if (seen[item.childIndex]) {
                    throw InvalidFormatException("duplicate child index " + std::to_string(item.childIndex + 1) +
                                                 " in format");
                }
                seen[item.childIndex] = true;
            }
            first = false;
        }
    } catch (...) {
        delete[] seen;
        throw;
    }
    delete[] seen;

    if (rootCount != 1) {
        throw InvalidFormatException("format must contain exactly one K (got " + std::to_string(rootCount) + ")");
    }
}

template<typename T>
void NaryTree<T>::toStringFixedRec(const Node* node, std::string& out) const {
    valueToString(node->getValue(), out);
    out += '(';
    for (std::size_t i = 0; i < n_; ++i) {
        if (i > 0) {
            out += ',';
        }
        const Node* child = node->getChild(i);
        if (child == nullptr) {
            out += '_';
        } else {
            toStringFixedRec(child, out);
        }
    }
    out += ')';
}

template<typename T>
void NaryTree<T>::toStringFormatRec(const Node* node, const std::string& format, std::string& out) const {
    std::size_t pos = 0;
    while (pos < format.size()) {
        FormatItem item;
        parseNextItem(format, pos, n_, item);

        if (item.open != 0) {
            out += item.open;
        }
        if (item.isRoot) {
            valueToString(node->getValue(), out);
        } else {
            const Node* child = node->getChild(item.childIndex);
            if (child != nullptr) {
                toStringFormatRec(child, format, out);
            }
        }
        if (item.close != 0) {
            out += item.close;
        }
    }
}

template<typename T>
void NaryTree<T>::toStringParentListRec(const Node* node, long long parentIndex, std::size_t childIndex,
                                        std::size_t& nextIndex, std::string& out) const {
    if (!out.empty()) {
        out += "; ";
    }
    valueToString(node->getValue(), out);
    out += ':';
    out += std::to_string(parentIndex);
    out += ':';
    out += std::to_string(childIndex);

    const std::size_t myIndex = nextIndex++;

    for (std::size_t i = 0; i < n_; ++i) {
        const Node* child = node->getChild(i);
        if (child != nullptr) {
            toStringParentListRec(child, static_cast<long long>(myIndex), i, nextIndex, out);
        }
    }
}

template<typename T>
typename NaryTree<T>::Node* NaryTree<T>::parseFixed(const std::string& str, std::size_t& pos, std::size_t n) {
    if (pos >= str.size()) {
        throw InvalidFormatException("unexpected end of fixed string");
    }

    const std::size_t openPos = str.find('(', pos);
    if (openPos == std::string::npos) {
        throw InvalidFormatException("expected '(' in fixed string");
    }
    const std::string valueStr = str.substr(pos, openPos - pos);
    T value = detail::valueFromString<T>(valueStr);

    Node* node = new Node(value, n);
    pos = openPos + 1;

    try {
        for (std::size_t i = 0; i < n; ++i) {
            if (i > 0) {
                if (pos >= str.size() || str[pos] != ',') {
                    throw InvalidFormatException("expected ',' in fixed string");
                }
                ++pos;
            }
            if (pos >= str.size()) {
                throw InvalidFormatException("unexpected end inside children list");
            }
            if (str[pos] == '_') {
                ++pos;
            } else {
                Node* child = parseFixed(str, pos, n);
                node->setChild(i, child);
            }
        }
        if (pos >= str.size() || str[pos] != ')') {
            throw InvalidFormatException("expected ')' at end of fixed node");
        }
        ++pos;
    } catch (...) {
        deleteSubtree(node, n);
        throw;
    }
    return node;
}

template<typename T>
typename NaryTree<T>::Node* NaryTree<T>::parseFormat(const std::string& str, std::size_t& pos, const std::string& format,
                                                     std::size_t n) {
    std::size_t fpos = 0;
    FormatItem rootItem;
    parseNextItem(format, fpos, n, rootItem);

    if (pos >= str.size() || str[pos] != rootItem.open) {
        throw InvalidFormatException(std::string("expected '") + rootItem.open + "' at position " + std::to_string(pos));
    }
    ++pos;

    const std::size_t closePos = str.find(rootItem.close, pos);
    if (closePos == std::string::npos) {
        throw InvalidFormatException(std::string("unclosed '") + rootItem.close + "'");
    }
    const T value = detail::valueFromString<T>(str.substr(pos, closePos - pos));
    pos = closePos + 1;

    Node* node = new Node(value, n);
    try {
        while (fpos < format.size()) {
            FormatItem item;
            parseNextItem(format, fpos, n, item);

            if (item.isRoot) {
                throw std::logic_error("parseFormat: duplicate K after validateFormat");
            }

            if (pos >= str.size() || str[pos] != item.open) {
                throw InvalidFormatException(std::string("expected '") + item.open + "' at position " +
                                             std::to_string(pos));
            }
            ++pos;

            if (pos < str.size() && str[pos] == item.close) {
                ++pos;
                continue;
            }

            Node* child = parseFormat(str, pos, format, n);
            node->setChild(item.childIndex, child);

            if (pos >= str.size() || str[pos] != item.close) {
                throw InvalidFormatException(std::string("expected '") + item.close + "' at position " +
                                             std::to_string(pos));
            }
            ++pos;
        }
    } catch (...) {
        deleteSubtree(node, n);
        throw;
    }
    return node;
}

} //namespace nary_tree

#endif // NARY_TREE_TPP