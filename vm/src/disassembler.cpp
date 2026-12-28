#include <lvm/disassembler.hpp>

#include "bytecode/decoder.hpp"
#include "bytecode/file.hpp"
#include "bytecode/reader.hpp"

#include <format>
#include <ostream>
#include <stdexcept>
#include <string_view>

namespace lvm {
namespace {

void print_header(const bytecode::File &file, std::ostream &out) {
    out << "String table size       : " << file.string_table_size() << '\n'
        << "Global area size        : " << file.global_area_size() << '\n'
        << "Number of public symbols: " << file.public_symbols_count() << '\n'
        << "Public symbols          :\n";

    for (auto symbol : file.public_symbols()) {
        out << std::format("   0x{:08x}: {}\n", symbol.code_offset,
                           symbol.name);
    }

    out << "Code:\n";
}

void print_instruction(const bytecode::File &file,
                       const bytecode::Instruction &inst, std::ostream &out) {
    using enum bytecode::OperandFormat;

    out << std::format("0x{:08x}:\t", inst.offset);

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

            bytecode::Reader reader{inst.captures};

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

    out << '\n';
}

} // namespace

void disassemble(const std::filesystem::path &path, std::ostream &out) {
    auto file = bytecode::File::load(path);
    bytecode::Decoder decoder{file.code()};

    print_header(file, out);

    std::size_t ip = 0;

    while (auto inst = decoder.decode(ip)) {
        print_instruction(file, *inst, out);

        ip = inst->next_offset;
    }

    out << std::format("0x{:08x}:\t<end>\n", ip);
}

} // namespace lvm