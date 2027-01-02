#include <cstddef>
#include <filesystem>
#include <format>
#include <functional>
#include <lvm/vm.hpp>
#include <ranges>
#include <runtime_common.h>
#include <stdexcept>

#include "bindings/runtime.hpp"
#include "bytecode/decoder.hpp"
#include "bytecode/file.hpp"
#include "bytecode/opcode.hpp"
#include "bytecode/reader.hpp"
#include "execution/stack.hpp"
#include <bytecode/program.hpp>
#include <lvm/verifier.hpp>

#include "gc.hpp"
#include "lama_std.hpp"
#include "lama_value.hpp"

static_assert(sizeof(void *) == 4, "Lama 1.20 requires a 32-bit arch!");

namespace {

[[gnu::used, gnu::section("custom_data")]]
int root = BOX(0);

} // namespace

namespace lvm {

namespace {

template <bool Verified> void execute(const bytecode::File &file) {
    using enum bytecode::Opcode;

    bytecode::Decoder decoder{file.code()};

    auto symbols = file.public_symbols();

    auto main =
        std::ranges::find(symbols, "main", &bytecode::PublicSymbol::name);

    if (main == symbols.end()) {
        throw std::runtime_error("Missing \"main\" symbol");
    }

    auto ip = (*main).code_offset;

    auto entry = decoder.decode(ip);

    if (not entry || entry->info.opcode != Begin) {
        throw std::runtime_error("Expected BEGIN at \"main\"");
    }

    ip = entry->next_offset;

    GarbageCollector gc;

    execution::Stack<Verified> stack{file.global_area_size(),
                                     static_cast<std::size_t>(entry->first)};

    stack.enter(entry->first, entry->second, 0);

    auto binary_op = [&](auto op) {
        const int64_t rhs = static_cast<int64_t>(stack.pop_int(ip));
        const int64_t lhs = static_cast<int64_t>(stack.pop_int(ip));

        stack.push(LamaValue{op(lhs, rhs)});
    };

    auto check_divisor = [&](std::int64_t rhs) {
        if (rhs == 0) {
            throw std::runtime_error(
                std::format("Zero divisor at 0x{:08x}", ip));
        }
    };

    while (auto inst = decoder.decode(ip)) {
        auto next = inst->next_offset;
        auto a = inst->first;

        switch (inst->info.opcode) {
        // Binary operations
        case Add:
            binary_op(std::plus{});
            break;

        case Sub:
            binary_op(std::minus{});
            break;

        case Mul:
            binary_op(std::multiplies{});
            break;

        case Div:
            binary_op([&](auto lhs, auto rhs) {
                check_divisor(rhs);
                return lhs / rhs;
            });
            break;

        case Mod:
            binary_op([&](auto lhs, auto rhs) {
                check_divisor(rhs);
                return lhs % rhs;
            });
            break;

        case Lt:
            binary_op(std::less{});
            break;

        case Le:
            binary_op(std::less_equal{});
            break;

        case Gt:
            binary_op(std::greater{});
            break;

        case Ge:
            binary_op(std::greater_equal{});
            break;

        case Eq: {
            const auto rhs = stack.pop(ip);
            const auto lhs = stack.pop(ip);

            if (lhs.is_int() && rhs.is_int()) {
                stack.push(LamaValue{static_cast<std::int64_t>(lhs) ==
                                     static_cast<std::int64_t>(rhs)});
            } else if (lhs.is_int() || rhs.is_int()) {
                stack.push(LamaValue{0});
            } else {
                throw std::runtime_error(
                    std::format("Invalid equality operands at 0x{:08x}", ip));
            }

            break;
        }

        case Ne:
            binary_op(std::not_equal_to{});
            break;

        case And:
            binary_op(std::logical_and<>{});
            break;

        case Or:
            binary_op(std::logical_or<>{});
            break;

        // Constants and stack operations
        case Const:
            stack.push(LamaValue{a});
            break;

        case String: {
            stack.allocate(0, ip, [&](auto) {
                return LamaStd::make_string(file.string_at(a));
            });
            break;
        }

        case Sexp:
            stack.allocate(inst->second, ip, [&](auto fields) {
                return LamaStd::make_sexp(file.string_at(a), fields);
            });
            break;

        case Sti: {
            const auto value = stack.pop(ip);

            stack.store_indirect(value, ip);

            stack.push(value);
            break;
        }

        case Sta: {
            const auto value = stack.pop(ip);

            if (stack.has_address()) {
                stack.store_indirect(value, ip);
            } else {
                const auto index = stack.pop_int(ip);
                const auto object = stack.pop(ip);

                LamaStd::set_elem(object, index, value);
            }

            stack.push(value);
            break;
        }

        case Jmp:
            next = a;
            break;

        case End:
        case Ret: {
            auto return_ip = stack.leave(ip);
            if (!return_ip)
                return;
            next = *return_ip;
            break;
        }

        case Drop:
            (void)stack.pop(ip);
            break;

        case Dup:
            stack.push(stack.top(ip));
            break;

        case Swap:
            stack.swap_top(ip);
            break;

        case Elem: {
            auto index = stack.pop_int(ip);
            auto object = stack.pop(ip);

            stack.push(LamaStd::elem(object, index));
            break;
        }

            // Load variable

        case LdGlobal:
            stack.push(stack.global(a));
            break;

        case LdLocal:
        case LdArg:
            stack.push(stack.slot(a, inst->info.opcode == LdArg, ip));
            break;

        case LdCapture:
            stack.push(LamaStd::capture(stack.current_closure(ip), a));
            break;

            // Load variable address

        case LdaGlobal:
        case LdaLocal:
        case LdaArg:
        case LdaCapture:
            stack.push_address(inst->info.opcode, a);
            break;

            // Store variable

        case StGlobal:
            stack.global(a) = stack.top(ip);
            break;

        case StLocal:
        case StArg:
            stack.slot(a, inst->info.opcode == StArg, ip) = stack.top(ip);
            break;

        case StCapture:
            LamaStd::set_capture(stack.current_closure(ip), a, stack.top(ip));
            break;

            // Control flow and functions

        case CjmpZ:
            if (static_cast<int64_t>(stack.pop_int(ip)) == 0) {
                next = a;
            }
            break;

        case CjmpNz:
            if (static_cast<int64_t>(stack.pop_int(ip)) != 0) {
                next = a;
            }
            break;
        case Closure: {
            if constexpr (!Verified) {
                auto begin = decoder.decode(a);

                const auto expected = inst->second == 0 ? Begin : CBegin;

                if (!begin || begin->info.opcode != expected) {
                    throw std::runtime_error(
                        std::format("Invalid closure target at 0x{:08x}", ip));
                }
            }

            bytecode::Reader reader{inst->captures};

            while (!reader.empty()) {
                const auto kind = reader.read_u8();
                const auto index = reader.read_i32();

                switch (kind) {
                case 0:
                    stack.push(stack.global(index));
                    break;

                case 1:
                    stack.push(stack.slot(index, false, ip));
                    break;

                case 2:
                    stack.push(stack.slot(index, true, ip));
                    break;

                case 3:
                    stack.push(
                        LamaStd::capture(stack.current_closure(ip), index));
                    break;

                default:
                    throw std::runtime_error("Invalid capture kind");
                }
            }

            stack.allocate(inst->second, ip, [&](auto captures) {
                return LamaStd::make_closure(a, captures);
            });

            break;
        }

        case CallC: {
            const auto argc = static_cast<std::size_t>(a);

            auto closure = stack.callee(argc, ip);

            auto begin = decoder.decode(LamaStd::closure_entry(closure));

            if (!begin ||
                (begin->info.opcode != Begin && begin->info.opcode != CBegin) ||
                begin->first != a) {
                throw std::runtime_error(
                    std::format("Invalid CALLC at 0x{:08x}", ip));
            }

            stack.enter(begin->first, begin->second, next, true);

            next = begin->next_offset;
            break;
        }

        case Call: {
            auto begin = decoder.decode(a);

            if constexpr (!Verified) {
                if (!begin || begin->info.opcode != Begin ||
                    begin->first != inst->second ||
                    stack.depth() < static_cast<std::size_t>(inst->second)) {
                    throw std::runtime_error(
                        std::format("Invalid CALL at 0x{:08x}", ip));
                }
            }

            stack.enter(begin->first, begin->second, next);

            next = begin->next_offset;
            break;
        }
        case Tag:
            stack.push(LamaStd::match_tag(stack.pop(ip), file.string_at(a),
                                          inst->second));
            break;

        case Array:
            stack.push(LamaStd::match_array(stack.pop(ip), a));
            break;

        case Fail:
            throw std::runtime_error(
                std::format("Pattern matching failed at {}:{} "
                            "(bytecode offset 0x{:08x})",
                            a, inst->second, ip));

        case Line:
            break;

            // Pattern matching

        case PattStrCmp: {
            const auto rhs = stack.pop(ip);
            const auto lhs = stack.pop(ip);

            stack.push(LamaValue{LamaStd::string_equal(lhs, rhs)});
            break;
        }

        case PattString:
            stack.push(LamaValue{stack.pop(ip).is_string()});
            break;

        case PattArray:
            stack.push(LamaValue{stack.pop(ip).is_array()});
            break;

        case PattSexp:
            stack.push(LamaValue{stack.pop(ip).is_sexp()});
            break;

        case PattBoxed:
            stack.push(LamaValue{!stack.pop(ip).is_int()});
            break;

        case PattUnboxed:
            stack.push(LamaValue{stack.pop(ip).is_int()});
            break;

        case PattClosure:
            stack.push(LamaValue{stack.pop(ip).is_closure()});
            break;

            // Std functions

        case Read:
            stack.push(LamaStd::read());
            break;

        case Write:
            stack.push(LamaStd::write(stack.pop_int(ip)));
            break;

        case Length:
            stack.push(LamaStd::length(stack.pop(ip)));
            break;

        case ToString: {
            const auto text = LamaStd::to_string(stack.pop(ip));

            stack.allocate(0, ip,
                           [&](auto) { return LamaStd::make_string(text); });

            break;
        }

        case MakeArray:
            stack.allocate(a, ip, LamaStd::make_array);
            break;

        default:
            throw std::runtime_error(
                std::format("Unsupported instruction {} at 0x{:08x}",
                            inst->info.mnemonic, ip));
        }

        ip = next;
    }

    throw std::runtime_error("Reached end marker without END");
}

} // namespace

void VirtualMachine::run(const std::filesystem::path& path) {
    execute<false>(bytecode::File::load(path));
}

void VerifiedVirtualMachine::run(const VerifiedProgram& program) {
    execute<true>(program.program().file());
}

} // namespace lvm