#include <lvm/verifier.hpp>

#include "bytecode/frame.hpp"
#include "bytecode/program.hpp"
#include "verification/functions.hpp"

#include <cstring>
#include <format>
#include <ostream>
#include <stdexcept>
#include <utility>

namespace lvm {

void bytecode::Program::set_frame(std::size_t index, std::size_t max_stack) {
    auto &header = layout_.instructions.at(index);
    if (header.info.format != OperandFormat::Frame)
        throw std::logic_error("Expected BEGIN or CBEGIN");

    const FrameInfo frame{static_cast<std::size_t>(header.second), max_stack};
    header.second = frame.pack();

    // The second i32 is the last operand and may be unaligned.
    auto *end = file_.data_.data() + file_.code_offset_ + header.next_offset;
    std::memcpy(end - sizeof(header.second), &header.second, sizeof(header.second));
}

VerifiedProgram::VerifiedProgram(bytecode::Program &&program)
    : program_(std::make_unique<const bytecode::Program>(std::move(program))) {}

VerifiedProgram::~VerifiedProgram() = default;
VerifiedProgram::VerifiedProgram(VerifiedProgram &&) noexcept = default;
VerifiedProgram &VerifiedProgram::operator=(VerifiedProgram &&) noexcept = default;

const bytecode::Program &VerifiedProgram::program() const & {
    if (!program_)
        throw std::logic_error("Verified program has been moved");
    return *program_;
}

VerifiedProgram Verifier::verify(const std::filesystem::path &path) {
    auto program = bytecode::Program::load(path);
    auto functions = verification::verify_functions(program);

    for (const auto &fn : functions) {
        if (fn.locals > 0xffffu)
            throw std::runtime_error(std::format(
                "Code offset 0x{:08x}: local count exceeds 16 bits",
                program.instructions()[fn.begin].offset));
        program.set_frame(fn.begin, fn.max_stack);
    }

    return VerifiedProgram{std::move(program)};
}

void VerifiedProgram::print(std::ostream &out) const {
    const auto &p = program();
    out << "Offset      Entry    Args  Locals  Max stack\n";

    for (const auto &inst : p.instructions()) {
        if (inst.info.format != bytecode::OperandFormat::Frame)
            continue;

        const auto frame = bytecode::FrameInfo::unpack(inst.second);
        out << std::format("0x{:08x}  {:<6}  {:4}  {:6}  {:9}\n",
                           inst.offset, inst.info.mnemonic, inst.first,
                           frame.locals, frame.max_stack);
    }
}

} // namespace lvm
