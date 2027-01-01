#include <lvm/disassembler.hpp>

#include "bytecode/decoder.hpp"
#include "bytecode/file.hpp"
#include "bytecode/format.hpp"

#include <format>
#include <ostream>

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
} // namespace

void disassemble(const std::filesystem::path &path, std::ostream &out) {
    auto file = bytecode::File::load(path);
    bytecode::Decoder decoder{file.code()};

    print_header(file, out);

    std::size_t ip = 0;

    while (auto inst = decoder.decode(ip)) {
        out << std::format("0x{:08x}:\t", inst->offset);

        bytecode::print_instruction(file, *inst, out);

        out << '\n';

        ip = inst->next_offset;
    }

    out << std::format("0x{:08x}:\t<end>\n", ip);
}

} // namespace lvm