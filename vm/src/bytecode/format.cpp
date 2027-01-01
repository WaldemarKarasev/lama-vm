#include <format>

#include "format.hpp"

#include "decoder.hpp"
#include "file.hpp"
#include "reader.hpp"

namespace lvm::bytecode {

void print_instruction(const File &file, const Instruction &inst,
                       std::ostream &out) {

    using enum bytecode::OperandFormat;

    for (char c : inst.info.mnemonic) {
        out << (c == ' ' ? '\t' : c);
    }

    auto a = inst.first;
    auto b = inst.second;

    switch (inst.info.format) {
    case None:
        break;

    case Integer:
    case Count:
    case Line:
        out << '\t' << a;
        break;

    case StringOffset:
        out << '\t' << file.string_at(a);
        break;

    case StringAndCount:
        out << '\t' << file.string_at(a) << ' ' << b;
        break;

    case Global:
        out << "\tG(" << a << ')';
        break;

    case Local:
        out << "\tL(" << a << ')';
        break;

    case Argument:
        out << "\tA(" << a << ')';
        break;

    case Capture:
        out << "\tC(" << a << ')';
        break;

    case Frame:
        out << '\t' << a << ' ' << b;
        break;

    case Location:
        out << '\t' << a << b;
        break;

    case Target:
    case TargetAndCount:
    case Closure: {
        out << std::format("\t0x{:08x}", static_cast<std::uint32_t>(a));

        if (inst.info.format == TargetAndCount) {
            out << ' ' << b;
        }

        if (inst.info.format == Closure) {
            constexpr std::string_view kinds = "GLAC";

            Reader reader{inst.captures};

            while (!reader.empty()) {
                auto kind = reader.read_u8();

                if (kind >= kinds.size()) {
                    throw std::runtime_error(std::format(
                        "Invalid capture kind at code offset 0x{:08x}",
                        inst.offset));
                }

                out << kinds[kind] << '(' << reader.read_i32() << ')';
            }
        }

        break;
    }
    }
}

} // namespace lvm::bytecode