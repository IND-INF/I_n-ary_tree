#ifndef NARY_TREE_TPP
#define NARY_TREE_TPP

#include <cstring>
#include <sstream>

namespace nary_tree {

namespace detail {

inline bool isAllDigits(const std::string& s) {
    if (s.empty()) return false;
    for (std::uint64_t i = 0; i < s.size(); ++i) {
        if (s[i] < '0' || s[i] > '9') return false;
    }
    return true;
}

inline std::uint64_t parseIndex(const std::string& s) {
    std::uint64_t result = 0;
    for (std::uint64_t i = 0; i < s.size(); ++i) {
        const std::uint64_t digit = static_cast<std::uint64_t>(s[i] - '0');
        if (result > (static_cast<std::uint64_t>(-1) - digit) / 10) {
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
    std::uint64_t b = 0;
    while (b < s.size() && (s[b] == ' ' || s[b] == '\t' || s[b] == '\r' || s[b] == '\n')) {
        ++b;
    }
    std::uint64_t e = s.size();
    while (e > b && (s[e - 1] == ' ' || s[e - 1] == '\t' || s[e - 1] == '\r' || s[e - 1] == '\n')) {
        --e;
    }
    return s.substr(b, e - b);
}

} // namespace detail

template<typename T>
NaryTree<T>::Node::Node(const T& value, std::uint64_t n) : value_(value), children_(new Node*[n]) {
    for (std::uint64_t i = 0; i < n; ++i) {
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
typename NaryTree<T>::Node* NaryTree<T>::Node::getChild(std::uint64_t idx) {
    return children_[idx];
}

template<typename T>
const typename NaryTree<T>::Node* NaryTree<T>::Node::getChild(std::uint64_t idx) const {
    return children_[idx];
}

template<typename T>
void NaryTree<T>::Node::setChild(std::uint64_t idx, Node* child) {
    children_[idx] = child;
}

template<typename T>
bool NaryTree<T>::Node::hasChild(std::uint64_t idx) const {
    return children_[idx] != nullptr;
}

template<typename T>
NaryTree<T>::NaryTree(std::uint64_t n) : root_(nullptr), n_(n) {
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
std::uint64_t NaryTree<T>::getN() const {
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
void NaryTree<T>::insert(const T& value, const T& parentValue, std::uint64_t childIndex) {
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
NaryTree<T>* NaryTree<T>::where(std::function<bool(const T&)> pred) const {
    if (root_ == nullptr) {
        return nullptr;
    }
    NaryTree<T>* result = new NaryTree<T>(n_);
    try {
        result->root_ = whereRec(root_, n_, pred);
    } catch (...) {
        delete result;
        throw;
    }
    if (result->root_ == nullptr) {
        delete result;
        return nullptr;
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
        std::uint64_t next = 0;
        toStringParentListRec(root_, -1, 0, next, out);
    }
    return out;
}

template<typename T>
NaryTree<T>* NaryTree<T>::fromStringFixed(const std::string& str, std::uint64_t n) {
    if (n == 0) {
        throw InvalidNException(n);
    }
    if (str.empty()) {
        return nullptr;
    }

    std::uint64_t pos = 0;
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
NaryTree<T>* NaryTree<T>::fromStringFormat(const std::string& str, const std::string& format, std::uint64_t n) {
    validateFormat(format, n);

    if (str.empty()) {
        return nullptr;
    }

    std::uint64_t pos = 0;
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
NaryTree<T>* NaryTree<T>::fromStringParentList(const std::string& str, std::uint64_t n) {
    if (n == 0) {
        throw InvalidNException(n);
    }
    if (str.empty()) {
        return nullptr;
    }

    std::uint64_t count = 1;
    for (std::uint64_t i = 0; i < str.size(); ++i) {
        if (str[i] == ';') {
            ++count;
        }
    }

    Node** nodes = new Node*[count];
    long long* parents = new long long[count];
    std::uint64_t* childIdx = new std::uint64_t[count];
    std::uint64_t parsed = 0;

    try {
        std::uint64_t pos = 0;
        while (pos < str.size()) {
            std::uint64_t end = str.find(';', pos);
            if (end == std::string::npos) {
                end = str.size();
            }
            const std::string entry = detail::trim(str.substr(pos, end - pos));
            if (entry.empty()) {
                throw InvalidFormatException("empty entry in parent list");
            }

            const std::uint64_t c1 = entry.find(':');
            const std::uint64_t c2 = (c1 == std::string::npos) ? std::string::npos : entry.find(':', c1 + 1);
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
            std::uint64_t ci = 0;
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
        for (std::uint64_t i = 0; i < parsed; ++i) {
            if (parents[i] == -1) {
                if (rootIndex != -1) {
                    throw InvalidFormatException("multiple roots in parent list");
                }
                rootIndex = static_cast<long long>(i);
                continue;
            }
            if (parents[i] < 0 ||
                static_cast<std::uint64_t>(parents[i]) >= i) {
                throw InvalidFormatException("parent reference must precede its child");
            }
            if (childIdx[i] >= n) {
                throw InvalidFormatException("child index " + std::to_string(childIdx[i]) + " out of range 0.."
                                             + std::to_string(n - 1));
            }
            for (std::uint64_t j = 0; j < i; ++j) {
                if (parents[j] == parents[i] &&
                    childIdx[j] == childIdx[i]) {
                    throw InvalidFormatException("duplicate (parent, childIndex) pair");
                }
            }
        }
        if (rootIndex == -1) {
            throw InvalidFormatException("no root in parent list");
        }

        for (std::uint64_t i = 0; i < parsed; ++i) {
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
void NaryTree<T>::deleteSubtree(Node* node, std::uint64_t n) {
    if (node == nullptr) {
        return;
    }
    for (std::uint64_t i = 0; i < n; ++i) {
        deleteSubtree(node->getChild(i), n);
    }
    delete node;
}

template<typename T>
typename NaryTree<T>::Node* NaryTree<T>::copySubtree(const typename NaryTree<T>::Node* src, std::uint64_t n) {
    if (src == nullptr) {
        return nullptr;
    }

    Node* newNode = new Node(src->getValue(), n);
    try {
        for (std::uint64_t i = 0; i < n; ++i) {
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
    for (std::uint64_t i = 0; i < n_; ++i) {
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
    for (std::uint64_t i = 0; i < n_; ++i) {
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
    for (std::uint64_t i = 0; i < n_; ++i) {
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
    for (std::uint64_t i = 0; i < n_; ++i) {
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
        for (std::uint64_t i = 0; i < n_; ++i) {
            const Node* child = node->getChild(i);
            if (child != nullptr) {
                traverseRec(child, order, cb);
            }
        }
    } else {
        for (std::uint64_t i = n_; i > 0; --i) {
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
typename NaryTree<T2>::Node* NaryTree<T>::mapRec(const Node* src, std::uint64_t n, std::function<T2(const T&)>& f) {
    if (src == nullptr) {
        return nullptr;
    }

    typedef typename NaryTree<T2>::Node Node2;

    Node2* newNode = new Node2(f(src->getValue()), n);
    try {
        for (std::uint64_t i = 0; i < n; ++i) {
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
typename NaryTree<T>::Node* NaryTree<T>::whereRec(const Node* node, std::uint64_t n,
                                                  std::function<bool(const T&)>& pred) {
    if (node == nullptr) {
        return nullptr;
    }
    if (!pred(node->getValue())) {
        return nullptr;
    }
    Node* newNode = new Node(node->getValue(), n);
    try {
        for (std::uint64_t i = 0; i < n; ++i) {
            Node* child = whereRec(node->getChild(i), n, pred);
            if (child != nullptr) {
                newNode->setChild(i, child);
            }
        }
    } catch (...) {
        deleteSubtree(newNode, n);
        throw;
    }
    return newNode;
}

template<typename T>
bool NaryTree<T>::equalSubtrees(const Node* a, const Node* b, std::uint64_t n) {
    if (a == nullptr && b == nullptr) {
        return true;
    }
    if (a == nullptr || b == nullptr) {
        return false;
    }
    if (!(a->getValue() == b->getValue())) {
        return false;
    }
    for (std::uint64_t i = 0; i < n; ++i) {
        if (!equalSubtrees(a->getChild(i), b->getChild(i), n)) {
            return false;
        }
    }
    return true;
}

template<typename T>
bool NaryTree<T>::containsSubtreeRec(const Node* node, const Node* target, std::uint64_t n) const {
    if (node == nullptr) {
        return false;
    }
    if (equalSubtrees(node, target, n)) {
        return true;
    }
    for (std::uint64_t i = 0; i < n; ++i) {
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
void NaryTree<T>::parseNextItem(const std::string& format, std::uint64_t& pos, std::uint64_t n, FormatItem& item) {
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
        throw InvalidFormatException(std::string("unexpected character '") + c + "' in format");
    }
    item.leftDelim = c;
    ++pos;

    if (pos >= format.size()) {
        throw InvalidFormatException("unexpected end of format after left delimiter");
    }

    if (format[pos] == 'K') {
        ++pos;
        if (pos >= format.size() || std::strchr(delims, format[pos]) == nullptr) {
            throw InvalidFormatException("expected right delimiter after K");
        }
        item.rightDelim = format[pos];
        ++pos;
        item.isRoot = true;
        item.childIndex = 0;
        return;
    }

    const std::uint64_t start = pos;
    while (pos < format.size() && format[pos] >= '0' && format[pos] <= '9') {
        ++pos;
    }
    if (pos == start) {
        throw InvalidFormatException("expected K or child index after '" + std::string(1, c) + "'");
    }
    const std::string digits = format.substr(start, pos - start);
    const std::uint64_t idx = detail::parseIndex(digits);
    if (idx < 1 || idx > n) {
        throw InvalidFormatException("child index " + std::to_string(idx) + " out of range 1.." + std::to_string(n));
    }

    if (pos >= format.size() || std::strchr(delims, format[pos]) == nullptr) {
        throw InvalidFormatException("expected right delimiter after child index");
    }
    item.rightDelim = format[pos];
    ++pos;

    item.isRoot = false;
    item.childIndex = idx - 1;
}

template<typename T>
void NaryTree<T>::validateFormat(const std::string& format, std::uint64_t n) {
    if (n == 0) throw InvalidNException(n);
    if (format.empty()) throw InvalidFormatException("empty format string");

    bool* seen = new bool[n]();
    std::uint64_t pos = 0;
    std::uint64_t rootCount = 0;

    try {
        while (pos < format.size()) {
            FormatItem item;
            parseNextItem(format, pos, n, item);

            if (item.isRoot) {
                ++rootCount;
            } else {
                if (seen[item.childIndex]) {
                    throw InvalidFormatException("duplicate child index " + std::to_string(item.childIndex + 1));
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
        throw InvalidFormatException("format must contain exactly one K (got " + std::to_string(rootCount) + ")");
    }
}

template<typename T>
void NaryTree<T>::toStringFixedRec(const Node* node, std::string& out) const {
    valueToString(node->getValue(), out);
    out += '(';
    for (std::uint64_t i = 0; i < n_; ++i) {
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
    std::uint64_t pos = 0;
    while (pos < format.size()) {
        FormatItem item;
        parseNextItem(format, pos, n_, item);

        if (item.isRoot) {
            if (item.leftDelim != 0) {
                out += item.leftDelim;
            }
            valueToString(node->getValue(), out);
            if (item.rightDelim != 0) {
                out += item.rightDelim;
            }
        } else {
            out += item.leftDelim;
            const Node* child = node->getChild(item.childIndex);
            if (child != nullptr) {
                toStringFormatRec(child, format, out);
            }
            out += item.rightDelim;
        }
    }
}

template<typename T>
void NaryTree<T>::toStringParentListRec(const Node* node, long long parentIndex, std::uint64_t childIndex,
                                        std::uint64_t& nextIndex, std::string& out) const {
    if (!out.empty()) {
        out += "; ";
    }
    valueToString(node->getValue(), out);
    out += ':';
    out += std::to_string(parentIndex);
    out += ':';
    out += std::to_string(childIndex);

    const std::uint64_t myIndex = nextIndex++;

    for (std::uint64_t i = 0; i < n_; ++i) {
        const Node* child = node->getChild(i);
        if (child != nullptr) {
            toStringParentListRec(child, static_cast<long long>(myIndex), i, nextIndex, out);
        }
    }
}

template<typename T>
typename NaryTree<T>::Node* NaryTree<T>::parseFixed(const std::string& str, std::uint64_t& pos, std::uint64_t n) {
    if (pos >= str.size()) {
        throw InvalidFormatException("unexpected end of fixed string");
    }

    const std::uint64_t openPos = str.find('(', pos);
    if (openPos == std::string::npos) {
        throw InvalidFormatException("expected '(' in fixed string");
    }
    const std::string valueStr = str.substr(pos, openPos - pos);
    T value = detail::valueFromString<T>(valueStr);

    Node* node = new Node(value, n);
    pos = openPos + 1;

    try {
        for (std::uint64_t i = 0; i < n; ++i) {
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
typename NaryTree<T>::Node* NaryTree<T>::parseFormat(const std::string& str, std::uint64_t& pos,
                                                     const std::string& format, std::uint64_t n) {
    Node** children = new Node*[n]();
    bool hasValue = false;
    T value{};

    try {
        std::uint64_t fpos = 0;
        while (fpos < format.size()) {
            FormatItem item;
            parseNextItem(format, fpos, n, item);

            if (item.isRoot) {
                if (item.leftDelim != 0) {
                    if (pos >= str.size() || str[pos] != item.leftDelim) {
                        throw InvalidFormatException(std::string("expected '") + item.leftDelim
                                                     + "' at position " + std::to_string(pos));
                    }
                    ++pos;
                    const std::uint64_t start = pos;
                    while (pos < str.size() && str[pos] != item.rightDelim) {
                        ++pos;
                    }
                    if (pos >= str.size()) {
                        throw InvalidFormatException(std::string("missing right delimiter '")
                                                     + item.rightDelim + "' for K");
                    }
                    value = detail::valueFromString<T>(str.substr(start, pos - start));
                    ++pos;
                } else {
                    const std::uint64_t start = pos;
                    while (pos < str.size() && std::strchr("{}[]()<>", str[pos]) == nullptr) {
                        ++pos;
                    }
                    value = detail::valueFromString<T>(str.substr(start, pos - start));
                }
                hasValue = true;
            } else {
                if (pos >= str.size() || str[pos] != item.leftDelim) {
                    throw InvalidFormatException(std::string("expected '") + item.leftDelim
                                                 + "' at position " + std::to_string(pos));
                }
                ++pos;
                if (pos < str.size() && str[pos] == item.rightDelim) {
                    ++pos;
                } else {
                    Node* child = parseFormat(str, pos, format, n);
                    children[item.childIndex] = child;
                    if (pos >= str.size() || str[pos] != item.rightDelim) {
                        throw InvalidFormatException(std::string("expected '") + item.rightDelim
                                                     + "' at position " + std::to_string(pos));
                    }
                    ++pos;
                }
            }
        }

        if (!hasValue) {
            throw InvalidFormatException("format must contain K (no value parsed)");
        }
    } catch (...) {
        for (std::uint64_t i = 0; i < n; ++i) delete children[i];
        delete[] children;
        throw;
    }

    Node* node = new Node(value, n);
    for (std::uint64_t i = 0; i < n; ++i) {
        if (children[i] != nullptr) node->setChild(i, children[i]);
    }
    delete[] children;
    return node;
}

} //namespace nary_tree

#endif // NARY_TREE_TPP