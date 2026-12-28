#pragma once

#include <cstdint>
#include <optional>
#include <string_view>

namespace lvm::bytecode {

enum class Opcode : std::uint8_t {

#define LVM_OP(id, byte, mnemonic, target) id = byte,
#include "instr.def"
#undef LVM_OP

};

enum class OperandFormat {
    None,
    Integer,
    StringOffset,
    StringAndCount,
    Target,
    Global,
    Local,
    Argument,
    Capture,
    Frame,
    Closure,
    Count,
    TargetAndCount,
    Location,
    Line
};

struct OpcodeInfo {
    Opcode opcode;
    std::string_view mnemonic;
    OperandFormat format;
};

inline constexpr std::uint8_t end_marker = 0xff;

constexpr std::optional<OpcodeInfo> lookup_opcode(std::uint8_t raw) {
    switch (raw) {
#define LVM_OP(id, byte, mnemonic, fmt)                                        \
    case byte:                                                                 \
        return OpcodeInfo{Opcode::id, mnemonic, OperandFormat::fmt};
#include "instr.def"
#undef LVM_OP

    default:
        return std::nullopt;
    }
}

} // namespace lvm::bytecode