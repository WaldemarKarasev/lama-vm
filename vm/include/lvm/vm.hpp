#pragma once

#include <filesystem>
namespace lvm {
class VirtualMachine {
  public:
    void run(const std::filesystem::path& path);
};
} // namespace lvm