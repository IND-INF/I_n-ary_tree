#ifndef NARY_TREE_TPP
#define NARY_TREE_TPP

namespace nary_tree {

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
    root_ = copySubtree(other.root_);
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
    deleteSubtree(root_);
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
        result->root_ = mapRec<T2>(root_, f);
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
        result->root_ = copySubtree(found);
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
    return containsSubtreeRec(root_, subtree.root_);
}

template<typename T>
void NaryTree<T>::deleteSubtree(Node* node) const {
    if (node == nullptr) {
        return;
    }
    for (std::uint64_t i = 0; i < n_; ++i) {
        deleteSubtree(node->getChild(i));
    }
    delete node;
}

template<typename T>
typename NaryTree<T>::Node* NaryTree<T>::copySubtree(const typename NaryTree<T>::Node* src) const {
    if (src == nullptr) {
        return nullptr;
    }

    Node* newNode = new Node(src->getValue(), n_);
    try {
        for (std::uint64_t i = 0; i < n_; ++i) {
            Node* child = copySubtree(src->getChild(i));
            newNode->setChild(i, child);
        }
    } catch (...) {
        deleteSubtree(newNode);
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
            deleteSubtree(child);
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
typename NaryTree<T2>::Node* NaryTree<T>::mapRec(const Node* src, std::function<T2(const T&)>& f) const{
    if (src == nullptr) {
        return nullptr;
    }

    typedef typename NaryTree<T2>::Node Node2;

    Node2* newNode = new Node2(f(src->getValue()), n_);
    try {
        for (std::uint64_t i = 0; i < n_; ++i) {
            Node2* child = mapRec<T2>(src->getChild(i), f);
            newNode->setChild(i, child);
        }
    } catch (...) {
        NaryTree<T2>(n_).deleteSubtree(newNode);
        throw;
    }
    return newNode;
}

template<typename T>
bool NaryTree<T>::equalSubtrees(const Node* a, const Node* b) const {
    if (a == nullptr && b == nullptr) {
        return true;
    }
    if (a == nullptr || b == nullptr) {
        return false;
    }
    if (!(a->getValue() == b->getValue())) {
        return false;
    }
    for (std::uint64_t i = 0; i < n_; ++i) {
        if (!equalSubtrees(a->getChild(i), b->getChild(i))) {
            return false;
        }
    }
    return true;
}

template<typename T>
bool NaryTree<T>::containsSubtreeRec(const Node* node, const Node* target) const {
    if (node == nullptr) {
        return false;
    }
    if (equalSubtrees(node, target)) {
        return true;
    }
    for (std::uint64_t i = 0; i < n_; ++i) {
        if (containsSubtreeRec(node->getChild(i), target)) {
            return true;
        }
    }
    return false;
}

} //namespace nary_tree

#endif // NARY_TREE_TPP