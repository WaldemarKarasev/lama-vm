#pragma once

#include "bytecode/frame.hpp"
#include "bytecode/opcode.hpp"
#include "gc.hpp"
#include "lama_std.hpp"
#include "lama_value.hpp"

#include <algorithm>
#include <cstddef>
#include <format>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace lvm::execution {

template <bool Verified> class Stack {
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

    static constexpr std::size_t globals_begin = 1;

    std::vector<LamaValue> values_;
    std::vector<Frame> frames_;
    std::vector<Address> addresses_;

  public:
    Stack(std::size_t globals, std::size_t main_args)
        : values_(globals_begin + globals, LamaValue{0}) {
        if (main_args > values_.max_size() - values_.size())
            throw std::runtime_error("Frame too large");
        values_.resize(values_.size() + main_args, LamaValue{0});
    }

    void enter(std::size_t argc, std::int32_t operand, std::size_t return_ip,
               bool has_closure = false) {
        const auto locals = values_.size();

        auto count = static_cast<std::size_t>(operand);

        if constexpr (Verified) {
            const auto frame = bytecode::FrameInfo::unpack(operand);

            count = frame.locals;

            // GcRoots temporarily appends one sentinel.
            const auto extra = count + frame.max_stack + 1;
            const auto limit = values_.max_size();

            if (extra > limit - locals) {
                throw std::runtime_error("Stack overflow");
            }

            const auto required = locals + extra;
            const auto capacity = values_.capacity();

            if (required > capacity) {
                const auto growth = std::min(capacity, limit - capacity);

                values_.reserve(std::max(required, capacity + growth));
            }
        } else if (count > values_.max_size() - locals) {
            throw std::runtime_error("Frame too large");
        }

        values_.resize(locals + count, LamaValue{0});
        frames_.push_back(
            {locals - argc, locals, values_.size(), return_ip, has_closure});
    }

    std::optional<std::size_t> leave(std::size_t ip) {
        const auto frame = frames_.back();

        if constexpr (!Verified) {
            if (!addresses_.empty() &&
                addresses_.back().position >= frame.operands) {
                throw std::runtime_error(
                    std::format("Unused address at 0x{:08x}", ip));
            }
        }

        if (frames_.size() == 1) {
            return std::nullopt;
        }

        const auto result = top(ip);
        frames_.pop_back();
        values_.resize(frame.args - frame.has_closure);
        push(result);
        return frame.return_ip;
    }

    std::size_t depth() const {
        auto begin = frames_.back().operands;
        if (!addresses_.empty())
            begin = std::max(begin, addresses_.back().position + 1);
        return values_.size() - begin;
    }

    void push(LamaValue value) { values_.push_back(value); }

    LamaValue top(std::size_t ip) const {
        if constexpr (!Verified) {
            if (depth() == 0) {
                throw std::runtime_error(
                    std::format("Stack underflow at 0x{:08x}", ip));
            }
        }

        return values_.back();
    }

    LamaValue pop(std::size_t ip) {
        auto value = top(ip);
        values_.pop_back();
        return value;
    }

    LamaValue pop_int(std::size_t ip) {
        auto value = top(ip);
        if (!value.is_int())
            throw std::runtime_error(
                std::format("Expected BOXED integer at 0x{:08x}", ip));
        values_.pop_back();
        return value;
    }

    void swap_top(std::size_t ip) {
        if constexpr (!Verified) {
            if (depth() < 2) {
                throw std::runtime_error(
                    std::format("Stack underflow at 0x{:08x}", ip));
            }
        }

        std::swap(values_.back(), values_[values_.size() - 2]);
    }

    LamaValue &global(std::size_t index) {
        if constexpr (Verified) {
            return values_[globals_begin + index];
        } else {
            return values_.at(globals_begin + index);
        }
    }

    LamaValue &slot(std::size_t index, bool arg, std::size_t ip) {
        const auto &f = frames_.back();

        const auto start = arg ? f.args : f.locals;

        if constexpr (!Verified) {
            const auto end = arg ? f.locals : f.operands;

            if (index >= end - start) {
                throw std::runtime_error(
                    std::format("Invalid frame index at 0x{:08x}", ip));
            }
        }

        return values_[start + index];
    }

    LamaValue current_closure(std::size_t ip) const {
        const auto &frame = frames_.back();
        if (!frame.has_closure)
            throw std::runtime_error(
                std::format("Missing closure at 0x{:08x}", ip));
        return values_[frame.args - 1];
    }

    LamaValue callee(std::size_t argc, std::size_t ip) const {
        if constexpr (!Verified) {
            if (depth() <= argc) {
                throw std::runtime_error(std::format(
                    "Missing closure or arguments at 0x{:08x}", ip));
            }
        }

        return values_[values_.size() - argc - 1];
    }

    bool has_address() const {
        return !addresses_.empty() &&
               addresses_.back().position >= frames_.back().operands &&
               addresses_.back().position + 1 == values_.size();
    }

    void push_address(bytecode::Opcode kind, std::size_t index) {
        addresses_.push_back({kind, index, values_.size()});
        values_.emplace_back(0);
    }

    void store_indirect(LamaValue value, std::size_t ip) {
        using enum bytecode::Opcode;

        if (!has_address())
            throw std::runtime_error(
                std::format("Expected address at 0x{:08x}", ip));

        const auto address = addresses_.back();
        addresses_.pop_back();
        values_.pop_back();

        switch (address.kind) {
        case LdaGlobal:
            global(address.index) = value;
            break;
        case LdaLocal:
        case LdaArg:
            slot(address.index, address.kind == LdaArg, ip) = value;
            break;
        case LdaCapture:
            LamaStd::set_capture(current_closure(ip), address.index, value);
            break;
        default:
            throw std::runtime_error("Invalid address kind");
        }
    }

    template <class Make>
    void allocate(std::size_t count, std::size_t ip, Make make) {
        if constexpr (!Verified) {
            if (depth() < count) {
                throw std::runtime_error(
                    std::format("Stack underflow at 0x{:08x}", ip));
            }
        }

        const auto start = values_.size() - count;

        LamaValue result;

        {
            GcRoots roots{values_};

            result =
                make(std::span<const LamaValue>{values_}.subspan(start, count));
        }

        values_.resize(start);

        push(result);
    }
};

} // namespace lvm::execution
