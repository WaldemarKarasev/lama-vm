#include <atomic>
#include <filesystem>
#include <format>
#include <functional>
#include <lvm/vm.hpp>
#include <ranges>
#include <runtime_common.h>
#include <stdexcept>
#include <vector>

#include "bindings/runtime.hpp"
#include "bytecode/decoder.hpp"
#include "bytecode/file.hpp"
#include "bytecode/opcode.hpp"
#include "bytecode/reader.hpp"

#include "gc.hpp"
#include "lama_std.hpp"
#include "lama_value.hpp"

static_assert(sizeof(void *) == 4, "Lama 1.20 requires a 32-bit arch!");

namespace {

[[gnu::used, gnu::section("custom_data")]]
int root = BOX(0);

} // namespace

namespace lvm {

void VirtualMachine::run(const std::filesystem::path &path) {
    using enum bytecode::Opcode;

    auto file = bytecode::File::load(path);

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

    using Value = LamaValue;

    struct Frame {
        std::size_t args;
        std::size_t locals;
        std::size_t operands;
        std::size_t return_ip;
        bool has_closure;
    };

    struct Address {
        bytecode::Opcode kind;
        std::size_t index;
        std::size_t position;
    };

    constexpr std::size_t globals_begin = 1;
    std::vector<Value> stack(globals_begin + file.global_area_size(), Value{0});
    stack.resize(stack.size() + entry->first, Value{0});

    std::vector<Frame> frames;
    std::vector<Address> addresses;

    auto enter = [&](const bytecode::Instruction &begin, std::size_t return_ip,
                     bool has_closure = false) {
        const auto argc = static_cast<std::size_t>(begin.first);
        const auto count = static_cast<std::size_t>(begin.second);

        const auto locals = stack.size();

        if (count > stack.max_size() - locals) {
            throw std::runtime_error("Frame too large");
        }

        stack.resize(locals + count, LamaValue{0});

        frames.push_back({
            locals - argc,
            locals,
            stack.size(),
            return_ip,
            has_closure,
        });
    };

    enter(*entry, 0);

    auto current_closure = [&]() {
        const auto &frame = frames.back();

        if (!frame.has_closure) {
            throw std::runtime_error(
                std::format("Missing closure at 0x{:08x}", ip));
        }

        return stack[frame.args - 1];
    };

    auto depth = [&] {
        auto begin = frames.back().operands;

        if (!addresses.empty()) {
            begin = std::max(begin, addresses.back().position + 1);
        }

        return stack.size() - begin;
    };

    auto has_address = [&]() {
        return !addresses.empty() &&
               addresses.back().position >= frames.back().operands &&
               addresses.back().position + 1 == stack.size();
    };

    auto top = [&]() {
        if (depth() == 0) {
            throw std::runtime_error(
                std::format("Stack underflow at 0x{:08x}", ip));
        }

        return stack.back();
    };

    auto pop_int = [&]() {
        auto value = top();

        if (not value.is_int()) {
            throw std::runtime_error(
                std::format("Expected BOXED integer at 0x{:08x}", ip));
        }

        stack.pop_back();

        return value;
    };

    auto pop = [&]() {
        auto value = top();
        stack.pop_back();

        return value;
    };

    auto binary_op = [&](auto op) {
        const int64_t rhs = static_cast<int64_t>(pop_int());
        const int64_t lhs = static_cast<int64_t>(pop_int());

        stack.push_back(LamaValue{op(lhs, rhs)});
    };

    auto check_divisor = [&](std::int64_t rhs) {
        if (rhs == 0) {
            throw std::runtime_error(
                std::format("Zero divisor at 0x{:08x}", ip));
        }
    };

    auto slot = [&](std::size_t index, bool arg) -> Value & {
        const auto &f = frames.back();

        const auto start = arg ? f.args : f.locals;
        const auto end = arg ? f.locals : f.operands;

        if (index >= end - start) {
            throw std::runtime_error(
                std::format("Invalid frame index at 0x{:08x}", ip));
        }

        return stack[start + index];
    };

    auto store_indirect = [&](Value value) {
        if (!has_address()) {
            throw std::runtime_error(
                std::format("Expected address at 0x{:08x}", ip));
        }

        const auto address = addresses.back();

        addresses.pop_back();
        stack.pop_back();

        switch (address.kind) {
        case LdaGlobal:
            stack.at(globals_begin + address.index) = value;
            break;

        case LdaLocal:
            slot(address.index, false) = value;
            break;

        case LdaArg:
            slot(address.index, true) = value;
            break;

        case LdaCapture:
            LamaStd::set_capture(current_closure(), address.index, value);
            break;

        default:
            throw std::runtime_error("Invalid address kind");
        }
    };

    auto allocate = [&](std::size_t count, auto make) {
        if (depth() < count) {
            throw std::runtime_error(
                std::format("Stack underflow at 0x{:08x}", ip));
        }

        const auto start = stack.size() - count;

        Value result;

        {
            GcRoots roots{stack};

            auto values = std::span<const Value>{stack}.subspan(start, count);

            result = make(values);
        }

        stack.resize(start);
        stack.push_back(result);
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
            const auto rhs = pop();
            const auto lhs = pop();

            if (lhs.is_int() && rhs.is_int()) {
                stack.emplace_back(static_cast<std::int64_t>(lhs) ==
                                   static_cast<std::int64_t>(rhs));
            } else if (lhs.is_int() || rhs.is_int()) {
                stack.emplace_back(0);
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
            stack.push_back(LamaValue{a});
            break;

        case String: {
            allocate(0, [&](auto) {
                return LamaStd::make_string(file.string_at(a));
            });
            break;
        }

        case Sexp:
            allocate(inst->second, [&](auto fields) {
                return LamaStd::make_sexp(file.string_at(a), fields);
            });
            break;

        case Sti: {
            const auto value = pop();

            store_indirect(value);

            stack.push_back(value);
            break;
        }

        case Sta: {
            const auto value = pop();

            if (has_address()) {
                store_indirect(value);
            } else {
                const auto index = pop_int();
                const auto object = pop();

                LamaStd::set_elem(object, index, value);
            }

            stack.push_back(value);
            break;
        }

        case Jmp:
            next = a;
            break;

        case End:
        case Ret: {
            if (!addresses.empty() &&
                addresses.back().position >= frames.back().operands) {
                throw std::runtime_error(
                    std::format("Unused address at 0x{:08x}", ip));
            }

            if (frames.size() == 1) {
                return;
            }

            const auto result = top();
            const auto frame = frames.back();

            frames.pop_back();

            stack.resize(frame.args - frame.has_closure);
            stack.push_back(result);

            next = frame.return_ip;
            break;
        }

        case Drop:
            (void)pop();
            break;

        case Dup:
            stack.push_back(top());
            break;

        case Swap:
            if (depth() < 2) {
                throw std::runtime_error(
                    std::format("Stack underflow at 0x{:08x}", ip));
            }

            std::swap(stack.back(), stack[stack.size() - 2]);
            break;

        case Elem: {
            auto index = pop_int();
            auto object = pop();

            stack.push_back(LamaStd::elem(object, index));
            break;
        }

            // Load variable

        case LdGlobal:
            stack.push_back(stack.at(globals_begin + a));
            break;

        case LdLocal:
        case LdArg:
            stack.push_back(slot(a, inst->info.opcode == LdArg));
            break;

        case LdCapture:
            stack.push_back(LamaStd::capture(current_closure(), a));
            break;

            // Load variable address

        case LdaGlobal:
        case LdaLocal:
        case LdaArg:
        case LdaCapture: {
            addresses.push_back({
                inst->info.opcode,
                static_cast<std::size_t>(a),
                stack.size(),
            });

            stack.emplace_back(0);
            break;
        }

            // Store variable

        case StGlobal:
            stack.at(globals_begin + a) = top();
            break;

        case StLocal:
        case StArg:
            slot(a, inst->info.opcode == StArg) = top();
            break;

        case StCapture:
            LamaStd::set_capture(current_closure(), a, top());
            break;

            // Control flow and functions

        case CjmpZ:
            if (static_cast<int64_t>(pop_int()) == 0) {
                next = a;
            }
            break;

        case CjmpNz:
            if (static_cast<int64_t>(pop_int()) != 0) {
                next = a;
            }
            break;
        // LVM_OP(Begin,   0x52, "BEGIN",   Frame)
        // LVM_OP(CBegin,  0x53, "CBEGIN",  Frame)
        case Closure: {
            auto begin = decoder.decode(a);

            const auto expected = inst->second == 0 ? Begin : CBegin;

            if (!begin || begin->info.opcode != expected) {
                throw std::runtime_error(
                    std::format("Invalid closure target at 0x{:08x}", ip));
            }

            bytecode::Reader reader{inst->captures};

            while (!reader.empty()) {
                const auto kind = reader.read_u8();
                const auto index = reader.read_i32();

                switch (kind) {
                case 0:
                    stack.push_back(stack.at(globals_begin + index));
                    break;

                case 1:
                    stack.push_back(slot(index, false));
                    break;

                case 2:
                    stack.push_back(slot(index, true));
                    break;

                case 3:
                    stack.push_back(LamaStd::capture(current_closure(), index));
                    break;

                default:
                    throw std::runtime_error("Invalid capture kind");
                }
            }

            allocate(inst->second, [&](auto captures) {
                return LamaStd::make_closure(a, captures);
            });

            break;
        }

        case CallC: {
            const auto argc = static_cast<std::size_t>(a);

            if (depth() <= argc) {
                throw std::runtime_error(std::format(
                    "Missing closure or arguments at 0x{:08x}", ip));
            }

            auto closure = stack[stack.size() - argc - 1];

            auto begin = decoder.decode(LamaStd::closure_entry(closure));

            if (!begin ||
                (begin->info.opcode != Begin && begin->info.opcode != CBegin) ||
                begin->first != a) {
                throw std::runtime_error(
                    std::format("Invalid CALLC at 0x{:08x}", ip));
            }

            enter(*begin, next, true);

            next = begin->next_offset;
            break;
        }

        case Call: {
            auto begin = decoder.decode(a);

            if (!begin || begin->info.opcode != Begin ||
                begin->first != inst->second ||
                depth() < static_cast<std::size_t>(inst->second)) {
                throw std::runtime_error(
                    std::format("Invalid CALL at 0x{:08x}", ip));
            }

            enter(*begin, next);

            next = begin->next_offset;
            break;
        }
        case Tag:
            stack.push_back(
                LamaStd::match_tag(pop(), file.string_at(a), inst->second));
            break;

        case Array:
            stack.push_back(LamaStd::match_array(pop(), a));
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
            const auto rhs = pop();
            const auto lhs = pop();

            stack.emplace_back(LamaStd::string_equal(lhs, rhs));
            break;
        }

        case PattString:
            stack.emplace_back(pop().is_string());
            break;

        case PattArray:
            stack.emplace_back(pop().is_array());
            break;

        case PattSexp:
            stack.emplace_back(pop().is_sexp());
            break;

        case PattBoxed:
            stack.emplace_back(!pop().is_int());
            break;

        case PattUnboxed:
            stack.emplace_back(pop().is_int());
            break;

        case PattClosure:
            stack.emplace_back(pop().is_closure());
            break;

            // Std functions

        case Read:
            stack.push_back(LamaStd::read());
            break;

        case Write:
            stack.push_back(LamaStd::write(pop_int()));
            break;

        case Length:
            stack.push_back(LamaStd::length(pop()));
            break;

        case ToString: {
            const auto text = LamaStd::to_string(pop());

            allocate(0, [&](auto) { return LamaStd::make_string(text); });

            break;
        }
        
        case MakeArray:
            allocate(a, LamaStd::make_array);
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

} // namespace lvm