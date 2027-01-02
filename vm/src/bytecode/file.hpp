#pragma once

#include <cstddef>
#include <filesystem>
#include <ranges>
#include <span>
#include <string_view>
#include <vector>

#include "decoder.hpp"

namespace lvm::bytecode {

struct PublicSymbol {
    std::string_view name;
    std::size_t code_offset;
};

struct CodeLayout {
    std::vector<Instruction> instructions;
    std::vector<bool> labels;
};

class File {
  public:
    static File load(const std::filesystem::path &path,
                     CodeLayout *layout = nullptr);

    static File parse(std::vector<std::byte> data,
                      CodeLayout *layout = nullptr);

    std::size_t global_area_size() const noexcept { return globals_; }

    std::size_t public_symbols_count() const noexcept { return symbols_; }

    std::size_t string_table_size() const noexcept {
        return code_offset_ - strings_offset_;
    }

    std::span<const std::byte> code() const & {
        return std::span{data_}.subspan(code_offset_);
    }

    std::span<const std::byte> code() const && = delete;

    std::string_view string_at(std::size_t offset) const &;
    std::string_view string_at(std::size_t) const && = delete;

    PublicSymbol public_symbol(std::size_t offset) const &;
    PublicSymbol public_symbol(std::size_t) const && = delete;

    auto public_symbols() const & {
        return std::views::iota(std::size_t{0}, symbols_) |
               std::views::transform(
                   [this](std::size_t index) { return public_symbol(index); });
    }

    auto public_symbols() const && = delete;

  private:
    friend class Program;

    File(std::vector<std::byte> data, std::size_t globals, std::size_t symbols,
         std::size_t strings_offset, std::size_t code_offset) noexcept
        : data_(std::move(data)), globals_(globals), symbols_(symbols),
          strings_offset_(strings_offset), code_offset_(code_offset) {}

    std::pair<std::size_t, std::size_t> symbol_offsets(std::size_t index) const;

    void validate_code(CodeLayout *layout) const;

  private:
    std::vector<std::byte> data_;

    std::size_t globals_;
    std::size_t symbols_;

    std::size_t strings_offset_;
    std::size_t code_offset_;
};

} // namespace lvm::bytecode
