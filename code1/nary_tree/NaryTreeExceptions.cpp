#include "NaryTreeExceptions.h"

#include <utility>

namespace nary_tree {

NaryTreeException::NaryTreeException(std::string message) : message_(std::move(message)) {}

NaryTreeException::~NaryTreeException() = default;

const char* NaryTreeException::what() const noexcept {
    return message_.c_str();
}

InvalidNException::InvalidNException(std::uint64_t n)
    : NaryTreeException("Invalid tree arity: n must be positive (got " + std::to_string(n) + ")"), n_(n) {}

std::uint64_t InvalidNException::getN() const noexcept {
    return n_;
}

NodeNotFoundException::NodeNotFoundException(const std::string& description)
    : NaryTreeException("Node not found: " + description) {}

ChildIndexException::ChildIndexException(std::uint64_t index, std::uint64_t n)
    : NaryTreeException("Child index out of range: " + std::to_string(index) + " (n = " + std::to_string(n) + ")"),
      index_(index), n_(n) {}

std::uint64_t ChildIndexException::getIndex() const noexcept {
    return index_;
}

std::uint64_t ChildIndexException::getN() const noexcept {
    return n_;
}

ChildOccupiedException::ChildOccupiedException(std::uint64_t index)
    : NaryTreeException("Child slot already occupied: index " + std::to_string(index)), index_(index) {}

std::uint64_t ChildOccupiedException::getIndex() const noexcept {
    return index_;
}

EmptyTreeException::EmptyTreeException(const std::string& operation)
    : NaryTreeException("Operation '" + operation + "' requires a non-empty tree") {}

InvalidFormatException::InvalidFormatException(const std::string& description)
    : NaryTreeException("Invalid format: " + description) {}

RootAlreadyExistsException::RootAlreadyExistsException() : NaryTreeException("Root node already exists") {}

}