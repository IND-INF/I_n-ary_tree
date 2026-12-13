#ifndef NARY_TREE_EXCEPTIONS_H
#define NARY_TREE_EXCEPTIONS_H

#include <cstddef>
#include <exception>
#include <string>

namespace nary_tree {

class NaryTreeException : public std::exception {
public:
    explicit NaryTreeException(std::string message);
    ~NaryTreeException() override;

    const char* what() const noexcept override;

protected:
    std::string message_;
};

class InvalidNException : public NaryTreeException {
public:
    explicit InvalidNException(std::size_t n);
    std::size_t getN() const noexcept;

private:
    std::size_t n_;
};

class NodeNotFoundException : public NaryTreeException {
public:
    explicit NodeNotFoundException(const std::string& description);
};

class ChildIndexException : public NaryTreeException {
public:
    ChildIndexException(std::size_t index, std::size_t n);

    std::size_t getIndex() const noexcept;
    std::size_t getN() const noexcept;

private:
    std::size_t index_;
    std::size_t n_;
};

class ChildOccupiedException : public NaryTreeException {
public:
    explicit ChildOccupiedException(std::size_t index);
    std::size_t getIndex() const noexcept;

private:
    std::size_t index_;
};

class EmptyTreeException : public NaryTreeException {
public:
    explicit EmptyTreeException(const std::string& operation);
};

class InvalidFormatException : public NaryTreeException {
public:
    explicit InvalidFormatException(const std::string& description);
};

class RootAlreadyExistsException : public NaryTreeException {
public:
    RootAlreadyExistsException();
};

}

#endif // NARY_TREE_EXCEPTIONS_H