#pragma once

#include "bytecode/file.hpp"

#include <cstddef>
#include <filesystem>
#include <span>
#include <utility>

namespace lvm {
class Verifier;
}

namespace lvm::bytecode {

class Program {
  public:
    static Program load(const std::filesystem::path &path) {
        CodeLayout layout;

        auto file = File::load(path, &layout);

        return Program{std::move(file), std::move(layout)};
    }

    Program(const Program &) = delete;
    Program &operator=(const Program &) = delete;

    Program(Program &&) noexcept = default;
    Program &operator=(Program &&) noexcept = default;

    const File &file() const & noexcept { return file_; }

    const File &file() const && = delete;

    std::span<const Instruction> instructions() const & noexcept {
        return layout_.instructions;
    }

    std::span<const Instruction> instructions() const && = delete;

    bool is_label(std::size_t offset) const noexcept {
        return offset < layout_.labels.size() && layout_.labels[offset];
    }

  private:
    friend class ::lvm::Verifier;

    void set_frame(std::size_t index, std::size_t max_stack);

    Program(File file, CodeLayout layout) noexcept
        : file_(std::move(file)), layout_(std::move(layout)) {}

    File file_;
    CodeLayout layout_;
};

} // namespace lvm::bytecode
