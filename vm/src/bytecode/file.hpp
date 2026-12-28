#pragma once

#include <cstddef>
#include <filesystem>
#include <span>
#include <vector>

namespace lvm::bytecode {

class File {
  public:
    static File load(const std::filesystem::path &path);

    static File parse(std::vector<std::byte> data);

    std::size_t global_area_size() const noexcept { return globals_; }

    std::size_t public_symbols_count() const noexcept { return symbols_; }

    std::size_t string_table_size() const noexcept {
        return code_offset_ - strings_offset_;
    }

    std::span<const std::byte> code() const & {
        return std::span{data_}.subspan(code_offset_);
    }

    std::span<const std::byte> code() const && = delete;

  private:
    File(std::vector<std::byte> data, std::size_t globals, std::size_t symbols, std::size_t strings_offset, std::size_t code_offset) noexcept
          : data_(std::move(data))
          , globals_(globals)
          , symbols_(symbols)
          , strings_offset_(strings_offset)
          , code_offset_(code_offset) {}

  private:
    std::vector<std::byte> data_;

    std::size_t globals_;
    std::size_t symbols_;

    std::size_t strings_offset_;
    std::size_t code_offset_;
};

} // namespace lvm::bytecode