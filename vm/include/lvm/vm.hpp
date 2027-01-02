#pragma once

#include <filesystem>
namespace lvm {

class VerifiedProgram;

class VirtualMachine {
  public:
    void run(const std::filesystem::path &path);
};

class VerifiedVirtualMachine {
  public:
    void run(const VerifiedProgram &program);
};

} // namespace lvm