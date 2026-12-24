#ifndef NARY_TREE_SERIALIZER_H
#define NARY_TREE_SERIALIZER_H

#include <istream>
#include <ostream>

#include "NaryTree.h"

namespace nary_tree {

template<typename T>
class TreeSerializer {
public:
    explicit TreeSerializer(std::uint64_t arity);

    void writeFixed(std::ostream& os, const NaryTree<T>& tree) const;
    void writeFormat(std::ostream& os, const NaryTree<T>& tree, const std::string& format) const;
    void writeParentList(std::ostream& os, const NaryTree<T>& tree) const;
    void writePretty(std::ostream& os, const NaryTree<T>& tree, bool showChildIndices = false) const;

    NaryTree<T>* readFixed(std::istream& is) const;
    NaryTree<T>* readFormat(std::istream& is, const std::string& format) const;
    NaryTree<T>* readParentList(std::istream& is) const;
    NaryTree<T>* readPretty(std::istream& is) const;

private:
    using Node = typename NaryTree<T>::Node;

    struct FormatItem {
        char leftDelim;
        char rightDelim;
        bool isRoot;
        std::uint64_t childIndex;
    };

    std::uint64_t n_;

    T valueFromString(const std::string& s) const;
    void validateFormat(const std::string& format, std::uint64_t n) const;
    void parseNextItem(const std::string& format, std::uint64_t& pos, std::uint64_t n, FormatItem& item) const;

    void writeFixedRec(std::ostream& os, const Node* node, std::uint64_t n) const;
    void writeFormatRec(std::ostream& os, const Node* node, std::uint64_t n, const std::string& format) const;
    void writeParentListRec(std::ostream& os, const Node* node, std::uint64_t n, long long parentIdx,
                            std::uint64_t childIdx, std::uint64_t& nextIdx) const;
    void writePrettyRec(std::ostream& os, const Node* node, std::uint64_t n, const std::string& prefix,
                        bool showIdx) const;

    Node* parseFixed(std::istream& is) const;
    Node* parseFormat(std::istream& is, const std::string& format) const;
    void parsePrettyChildren(const std::string& all, std::uint64_t& pos, Node* parent,
                             std::uint64_t parentLevel) const;
};

} // namespace nary_tree

#include "TreeSerializer.tpp"

#endif // NARY_TREE_SERIALIZER_H