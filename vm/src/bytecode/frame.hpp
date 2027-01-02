#pragma once

#include <bit>
#include <cstddef>
#include <cstdint>
#include <stdexcept>

namespace lvm::bytecode {

struct FrameInfo {
    std::size_t locals;
    std::size_t max_stack;

    constexpr std::int32_t pack() const {
        if (locals > 0xffffu || max_stack > 0xffffu)
            throw std::runtime_error("Frame field exceeds 16 bits");

        auto bits = (static_cast<std::uint32_t>(max_stack) << 16) |
                    static_cast<std::uint32_t>(locals);
        return std::bit_cast<std::int32_t>(bits);
    }

    static constexpr FrameInfo unpack(std::int32_t operand) noexcept {
        auto bits = static_cast<std::uint32_t>(operand);
        return {bits & 0xffffu, bits >> 16};
    }
};

} // namespace lvm::bytecode
