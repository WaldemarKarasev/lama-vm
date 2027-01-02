#include "verification/functions.hpp"

#include "bytecode/program.hpp"
#include "bytecode/reader.hpp"
#include "stack.hpp"

#include <format>
#include <stdexcept>
#include <string_view>
#include <unordered_map>

namespace lvm::verification {
namespace {

using bytecode::ControlFlow;
using bytecode::Instruction;
using bytecode::Opcode;
using bytecode::OperandFormat;

[[noreturn]] void fail(std::size_t offset, std::string_view message) {
    throw std::runtime_error(
        std::format("Code offset 0x{:08x}: {}", offset, message));
}

// File::validate_code already checked signs, global indices and capture kinds.
void check_slot(const Function &fn, OperandFormat kind, std::size_t index,
                std::size_t offset) {
    if (kind == OperandFormat::Local && index >= fn.locals)
        fail(offset, "Invalid local index");
    if (kind == OperandFormat::Argument && index >= fn.arguments)
        fail(offset, "Invalid argument index");
    if (kind == OperandFormat::Capture && fn.captures && index >= *fn.captures) {
        fail(offset, "Invalid capture index");
    }
}

void check_body(const Function &fn, std::span<const Instruction> code) {
    const auto first = code[fn.begin].next_offset;
    const auto limit = code[fn.end - 1].next_offset;

    for (auto i = fn.begin + 1; i < fn.end; ++i) {
        const auto &inst = code[i];
        if (inst.info.flow == ControlFlow::Jump ||
            inst.info.flow == ControlFlow::Branch) {
            const auto target = static_cast<std::size_t>(inst.first);
            if (target < first || target >= limit)
                fail(inst.offset, "Jump outside function body");
        }

        check_slot(fn, inst.info.format, inst.first, inst.offset);
        if (inst.info.opcode == Opcode::Closure) {
            constexpr OperandFormat kinds[] = {
                OperandFormat::Global, OperandFormat::Local,
                OperandFormat::Argument, OperandFormat::Capture};
            bytecode::Reader reader{inst.captures};
            while (!reader.empty()) {
                const auto kind = reader.read_u8();
                check_slot(fn, kinds[kind], reader.read_i32(), inst.offset);
            }
        }
    }
}

} // namespace

std::vector<Function> verify_functions(const bytecode::Program &program) {
    const auto code = program.instructions();
    std::vector<Function> functions;
    std::unordered_map<std::size_t, std::size_t> entries;

    // Discover all functions before resolving forward references.
    for (std::size_t i = 0; i < code.size(); ++i) {
        const auto &inst = code[i];
        if (inst.info.format != OperandFormat::Frame)
            continue;
        if (!functions.empty())
            functions.back().end = i;
        entries.emplace(inst.offset, functions.size());
        functions.push_back({i, code.size(),
                             static_cast<std::size_t>(inst.first),
                             static_cast<std::size_t>(inst.second)});

        if (inst.info.opcode == Opcode::CBegin) {
            functions.back().captures.reset();
        }
    }

    if (functions.empty() || functions.front().begin != 0)
        fail(0, "Expected function header");

    for (const auto &fn : functions) {
        const auto &last = code[fn.end - 1];
        if (last.info.flow != ControlFlow::Return)
            fail(last.offset, "Expected END or RET at function boundary");
    }

    bool found_main = false;
    for (auto symbol : program.file().public_symbols()) {
        if (symbol.name != "main")
            continue;
        auto it = entries.find(symbol.code_offset);
        if (found_main || it == entries.end() ||
            code[functions[it->second].begin].info.opcode != Opcode::Begin)
            fail(symbol.code_offset, "Invalid main entry");
        functions[it->second].is_main = true;
        found_main = true;
    }
    if (!found_main)
        throw std::runtime_error("Missing main symbol");

    // Infer capture counts before checking any CBEGIN body.
    for (const auto &inst : code) {
        const auto op = inst.info.opcode;
        if (op != Opcode::Call && op != Opcode::Closure)
            continue;

        auto it = entries.find(inst.first);
        if (it == entries.end())
            fail(inst.offset, "Expected function target");

        auto &target = functions[it->second];

        target.called = true;
        const auto header = code[target.begin].info.opcode;
        const auto count = static_cast<std::size_t>(inst.second);
        if (op == Opcode::Call) {
            if (header != Opcode::Begin || count != target.arguments)
                fail(inst.offset, "Invalid CALL target or argument count");
        } else {
            if (header != (count ? Opcode::CBegin : Opcode::Begin))
                fail(inst.offset, "Invalid CLOSURE target");
            if (target.captures && *target.captures != count) {
                fail(inst.offset, "Inconsistent capture count");
            }

            target.captures = count;
        }
    }

    for (const auto &fn : functions) {
        check_body(fn, code);
    }

    for (auto &fn : functions) {
        fn.max_stack = verify_stack(program, fn);
    }

    return functions;
}

} // namespace lvm::verification
