#include "bytecode/decoder.hpp"
#include "bytecode/reader.hpp"

namespace lvm::bytecode {

std::optional<Instruction> Decoder::decode(std::size_t offset) const {
    auto error = [offset](const char *message) {
        return std::runtime_error("Code offset " + std::to_string(offset) +
                                  ": " + message);
    };

    if (offset >= code_.size()) {
        throw error("Offset out of range");
    }

    if (code_.back() != std::byte{end_marker}) {
        throw error("Missing end marker");
    }

    auto body = code_.first(code_.size() - 1);

    if (offset == body.size()) {
        return std::nullopt;
    }

    Reader reader{body.subspan(offset)};

    auto raw = reader.read_u8();
    auto info = lookup_opcode(raw);

    if (!info) {
        throw error("Unknown opcode or premature end marker");
    }

    Instruction inst{*info, offset};

    auto read = [&] {
        if (reader.remaining() < sizeof(std::int32_t)) {
            throw error("Truncated operand");
        }

        return reader.read_i32();
    };

    using enum OperandFormat;

    switch (info->format) {
    case None:
        break;

    case Integer:
    case StringOffset:
    case Target:
    case Global:
    case Local:
    case Argument:
    case Capture:
    case Count:
    case Line:
        inst.first = read();
        break;

    case StringAndCount:
    case Frame:
    case TargetAndCount:
    case Location:
        inst.first = read();
        inst.second = read();
        break;

    case Closure: {
        inst.first = read();
        inst.second = read();

        constexpr auto width = 1 + sizeof(std::int32_t);

        if (inst.second < 0 || static_cast<std::size_t>(inst.second) >
                                   reader.remaining() / width) {
            throw error("Invalid capture count");
        }

        inst.captures =
            reader.read_bytes(static_cast<std::size_t>(inst.second) * width);

        break;
    }
    }

    inst.next_offset = offset + reader.offset();

    return inst;
}

} // namespace lvm::bytecode