#include <lvm/analyzer.hpp>

#include "analysis/frequency.hpp"
#include "bytecode/format.hpp"
#include "bytecode/program.hpp"

#include <ostream>

namespace lvm {

void analyze(const std::filesystem::path &path, std::ostream &out) {
    auto program = bytecode::Program::load(path);

    auto code = program.file().code();
    auto instructions = program.instructions();

    analysis::FrequencyAnalyzer analyzer;

    for (std::size_t i = 0; i < instructions.size(); ++i) {
        const auto &inst = instructions[i];

        if (program.is_label(inst.offset)) {
            analyzer.boundary();
        }

        auto bytes = code.subspan(inst.offset, inst.next_offset - inst.offset);

        analyzer.observe({bytes, i});
    }

    for (const auto &[sequence, count] : analyzer.results()) {
        const auto &[first, second] = sequence;

        out << count << '\t';

        bytecode::print_instruction(program.file(), instructions[first.index],
                                    out);

        if (second) {
            out << " ; ";

            bytecode::print_instruction(program.file(),
                                        instructions[second->index], out);
        }

        out << '\n';
    }
}

} // namespace lvm