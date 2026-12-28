#pragma once

#include "bytecode/opcode.hpp"
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

namespace lvm::bytecode {

struct Instruction {
    OpcodeInfo info;

    std::size_t offset;
    std::size_t next_offset{};

    std::int32_t first{};
    std::int32_t second{};

    std::span<const std::byte> captures{};
};

class Decoder {
  public:
    explicit Decoder(std::span<const std::byte> code) noexcept
        : code_(code) {}

    std::optional<Instruction> decode(std::size_t offset) const;

  private:
    std::span<const std::byte> code_;
};

} // namespace lvm::bytecode