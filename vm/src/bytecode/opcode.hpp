#pragma once

#include <cstdint>
#include <optional>
#include <string_view>

namespace lvm::bytecode {

enum class Opcode : std::uint8_t {

#define LVM_OP(id, byte, mnemonic, target, effect, flow) id = byte,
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

enum class ControlFlow : std::uint8_t { Next, Jump, Branch, Return, Terminate };

enum class StackEffectKind : std::uint8_t {
    None,
    Push,
    Pop,
    Unary,
    Binary,
    Dup,
    Swap,
    Address,
    StoreIndirect,
    Store,
    Fields,
    MakeArray,
    Closure,
    Call,
    CallClosure,
    Return
};

struct OpcodeInfo {
    Opcode opcode;
    std::string_view mnemonic;
    OperandFormat format;
    StackEffectKind effect;
    ControlFlow flow;
};

inline constexpr std::uint8_t end_marker = 0xff;

constexpr std::optional<OpcodeInfo> lookup_opcode(std::uint8_t raw) {
    switch (raw) {
#define LVM_OP(id, byte, mnemonic, fmt, effect, flow)                          \
    case byte:                                                                 \
        return OpcodeInfo{Opcode::id, mnemonic, OperandFormat::fmt,            \
                          StackEffectKind::effect, ControlFlow::flow};
#include "instr.def"
#undef LVM_OP

default:
    return std::nullopt;
}
} // namespace lvm::bytecode

} // namespace lvm::bytecode