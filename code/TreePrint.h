#ifndef TREE_PRINT_H
#define TREE_PRINT_H

#include <cstdint>
#include <ostream>
#include <string>

namespace tree_print {

void fromFixed(std::ostream& os, const std::string& fixed, std::uint64_t n, bool showChildIndices = false);

std::string fromFixed(const std::string& fixed, std::uint64_t n, bool showChildIndices = false);

} // namespace tree_print

#endif // TREE_PRINT_H