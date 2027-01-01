#pragma once

#include <filesystem>
#include <iosfwd>

namespace lvm {

void analyze(const std::filesystem::path &path, std::ostream &out);

} // namespace lvm