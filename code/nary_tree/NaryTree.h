#ifndef NARY_TREE_H
#define NARY_TREE_H

#include <functional>

#include "NaryTreeExceptions.h"

namespace nary_tree {

enum class TraversalOrder {
    RootRightLeft,
    RootLeftRight,
    RightLeftRoot,
    LeftRightRoot
};

template<typename T>
class NaryTree {
protected:
    struct Node {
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
    
    template<typename T2> friend class NaryTree;

    Node* root_;
    std::uint64_t n_;

    static void deleteSubtree(Node* node, std::uint64_t n);

private:
    static Node* copySubtree(const Node* src, std::uint64_t n);

    Node* findNodeRec(Node* node, const T& value);
    const Node* findNodeRec(const Node* node, const T& value) const;
    bool containsRec(const Node* node, const T& value) const;
    bool removeRec(Node* node, const T& value);
    
    void traverseRec(const Node* node, TraversalOrder order, std::function<void(const T&)>& cb) const;

    template<typename T2>
    static typename NaryTree<T2>::Node* mapRec(const Node* src, std::uint64_t n, std::function<T2(const T&)>& f);
    
    static Node* whereRec(const Node* node, std::uint64_t n, std::function<bool(const T&)>& pred);

    static bool equalSubtrees(const Node* a, const Node* b, std::uint64_t n);
    bool containsSubtreeRec(const Node* node, const Node* target, std::uint64_t n) const;
    
    struct FormatItem {
        char leftDelim;
        char rightDelim;
        bool isRoot;
        std::uint64_t childIndex;
    };
    
    static void valueToString(const T& value, std::string& out);
    static void parseNextItem(const std::string& format, std::uint64_t& pos, std::uint64_t n, FormatItem& item);
    
    static void validateFormat(const std::string& format, std::uint64_t n);
    
    void toStringFixedRec(const Node* node, std::string& out) const;
    void toStringFormatRec(const Node* node, const std::string& format, std::string& out) const;
    void toStringParentListRec(const Node* node, long long parentIndex, std::uint64_t childIndex,
                               std::uint64_t& nextIndex, std::string& out) const;
    
    static Node* parseFixed(const std::string& str, std::uint64_t& pos, std::uint64_t n);
    static Node* parseFormat(const std::string& str, std::uint64_t& pos, const std::string& format, std::uint64_t n);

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
    
    NaryTree<T>* where(std::function<bool(const T&)> pred) const;

    template<typename T2>
    T2 reduce(std::function<T2(const T&, const T2&)> f, const T2& init,
              TraversalOrder order = TraversalOrder::RootLeftRight) const;

    NaryTree<T>* extractSubtree(const T& value) const;
    bool containsSubtree(const NaryTree<T>& subtree) const;
    
    std::string toStringFixed() const;
    std::string toStringFormat(const std::string& format) const;
    std::string toStringParentList() const;
    
    static NaryTree<T>* fromStringFixed(const std::string& str, std::uint64_t n);
    static NaryTree<T>* fromStringFormat(const std::string& str, const std::string& format, std::uint64_t n);
    static NaryTree<T>* fromStringParentList(const std::string& str, std::uint64_t n);
};

}

#include "NaryTree.tpp"

#endif // NARY_TREE_H