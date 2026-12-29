#include <filesystem>
#include <lvm/vm.hpp>
#include <runtime_common.h>
#include <stdexcept>
#include <format>
#include <ranges>

#include "bindings/runtime.hpp"
#include "bytecode/decoder.hpp"
#include "bytecode/file.hpp"
#include "bytecode/opcode.hpp"

static_assert(sizeof(void *) == 4, "Lama 1.20 requires a 32-bit arch!");

namespace {

[[gnu::used, gnu::section("custom_data")]]
int root = BOX(0);

} // namespace

namespace lvm {

void VirtualMachine::run(const std::filesystem::path& path) {
    using enum bytecode::Opcode;

    auto file = bytecode::File::load(path);

    bytecode::Decoder decoder{file.code()};

    auto symbols = file.public_symbols();

    auto main = std::ranges::find(
        symbols,
        "main",
        &bytecode::PublicSymbol::name
    );

    if (main == symbols.end()) {
        throw std::runtime_error("Missing \"main\" symbol");
    }

    auto ip = (*main).code_offset;

    auto entry = decoder.decode(ip);

    if (not entry || entry->info.opcode != Begin) {
        throw std::runtime_error("Expected BEGIN at \"main\"");
    }

    ip = entry->next_offset;

    using Value = int;

    std::vector<Value> globals(file.global_area_size(), BOX(0));
    std::vector<Value> stack;

    auto top = [&]() {
        if (stack.empty()) {
            throw std::runtime_error(std::format("Stack underflow at 0x{:08x}", ip));
        }

        return stack.back();
    };


    auto pop_int = [&]() {
        auto value = top();

        if (not UNBOXED(value)) {
            throw std::runtime_error(std::format("Expected BOXED integer at 0x{:08x}", ip));
        }

        stack.pop_back();

        return value;
    };

    while (auto inst = decoder.decode(ip)) {
        auto next = inst->next_offset;
        auto a = inst->first;

        switch (inst->info.opcode) {

        case Line:
            break;
        
        case Const:
            stack.push_back(BOX(a));
            break;

        case Read:
            stack.push_back(Lread());
            break;

        case Write:
            stack.push_back(Lwrite(pop_int()));
            break;

        case StGlobal:
            globals.at(a) = top();
            break;

        case LdGlobal:
            stack.push_back(globals.at(a));
            break;

        case Drop:
            (void)top();
            stack.pop_back();
            break;

        case Gt: {
            auto rhs = UNBOX(pop_int());
            auto lhs = UNBOX(pop_int());

            stack.push_back(BOX(lhs > rhs));

            break;
        }

        case CjmpZ:
            if (UNBOX(pop_int()) == 0) {
                next = a;
            }
            break;
        
        case Jmp:
            next = a;
            break;

        case End:
            return;
        
        default:
            throw std::runtime_error(std::format(
                "Unsupported instruction {} at 0x{:08x}",
                inst->info.mnemonic, ip));
        }

        ip = next;
    }

    throw std::runtime_error("Reached end marker without END");
}   

} // namespace lvm