#pragma once

#include <filesystem>

namespace lvm {

void disassemble(const std::filesystem::path &path, std::ostream &out);

} // namespace lvm