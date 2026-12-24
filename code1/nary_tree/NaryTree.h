#ifndef NARY_TREE_H
#define NARY_TREE_H

#include <functional>

#include "NaryTreeExceptions.h"

template<typename T> class TreeSerializer;

namespace nary_tree {

enum class TraversalOrder {
    RootRightLeft,
    RootLeftRight,
    RightLeftRoot,
    LeftRightRoot
};

template<typename T>
class NaryTree {
    template<typename T2> friend class NaryTree;
    template<typename T2> friend class TreeSerializer;

protected:
    class Node {
    private:
        T value_;
        Node** children_;

    public:
        Node(const T& value, std::uint64_t n);
        ~Node();

        Node(const Node&) = delete;
        Node& operator=(const Node&) = delete;

        const T& getValue() const;
        void setValue(const T& value);

        Node* getChild(std::uint64_t idx);
        const Node* getChild(std::uint64_t idx) const;
        void setChild(std::uint64_t idx, Node* child);
        bool hasChild(std::uint64_t idx) const;
    };
    
    Node* root_;
    std::uint64_t n_;

    void deleteSubtree(Node* node) const;

private:
    Node* copySubtree(const Node* src) const;

    Node* findNodeRec(Node* node, const T& value);
    const Node* findNodeRec(const Node* node, const T& value) const;
    bool containsRec(const Node* node, const T& value) const;
    bool removeRec(Node* node, const T& value);
    
    void traverseRec(const Node* node, TraversalOrder order, std::function<void(const T&)>& cb) const;

    template<typename T2>
    typename NaryTree<T2>::Node* mapRec(const Node* src, std::function<T2(const T&)>& f) const;

    bool equalSubtrees(const Node* a, const Node* b) const;
    bool containsSubtreeRec(const Node* node, const Node* target) const;

public:
    explicit NaryTree(std::uint64_t n);

    NaryTree(const NaryTree& other);
    NaryTree& operator=(const NaryTree& other);
    ~NaryTree();

    std::uint64_t getN() const;
    bool empty() const;
    void clear();

    void insertRoot(const T& value);
    void insert(const T& value, const T& parentValue, std::uint64_t childIndex);
    bool contains(const T& value) const;
    void remove(const T& value);
    
    void traverse(TraversalOrder order, std::function<void(const T&)> callback) const;

    template<typename T2>
    NaryTree<T2>* map(std::function<T2(const T&)> f) const;

    template<typename T2>
    T2 reduce(std::function<T2(const T&, const T2&)> f, const T2& init,
              TraversalOrder order = TraversalOrder::RootLeftRight) const;

    NaryTree<T>* extractSubtree(const T& value) const;
    bool containsSubtree(const NaryTree<T>& subtree) const;
};

}

#include "NaryTree.tpp"

#endif // NARY_TREE_H