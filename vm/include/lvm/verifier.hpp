#pragma once

#include <filesystem>
#include <iosfwd>
#include <memory>

namespace lvm {

namespace bytecode {
class Program;
}

class VerifiedProgram {
  public:
    ~VerifiedProgram();
    VerifiedProgram(VerifiedProgram &&) noexcept;
    VerifiedProgram &operator=(VerifiedProgram &&) noexcept;

    const bytecode::Program &program() const &;
    const bytecode::Program &program() const && = delete;
    void print(std::ostream &out) const;

  private:
    friend class Verifier;
    explicit VerifiedProgram(bytecode::Program &&program);

    std::unique_ptr<const bytecode::Program> program_;
};

class Verifier {
  public:
    static VerifiedProgram verify(const std::filesystem::path &path);
};

} // namespace lvm
