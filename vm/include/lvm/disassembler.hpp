#pragma once

#include <filesystem>
#include <iosfwd>

namespace lvm {

void disassemble(const std::filesystem::path &path, std::ostream &out);

} // namespace lvm