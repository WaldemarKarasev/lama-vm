#pragma once

#include "bytecode/decoder.hpp"

#include <cstddef>
#include <stdexcept>

namespace lvm::verification {

struct StackEffect {
    std::size_t pops;
    std::size_t pushes;
    std::size_t temporary = 0;
};

struct StackContext {
    bool address_below_top = false;
    bool entry_frame = false;
};

constexpr StackEffect stack_effect(const bytecode::Instruction &inst,
                                   StackContext context) {
    using enum bytecode::StackEffectKind;

    switch (inst.info.effect) {
    case None:
        return {0, 0};

    case Push:
    case Address:
        return {0, 1};

    case Pop:
        return {1, 0};

    case Unary:
        return {1, 1};

    case Binary:
        return {2, 1};

    case Dup:
        return {1, 2};

    case Swap:
        return {2, 2};

    case StoreIndirect:
        if (!context.address_below_top) {
            throw std::runtime_error("STI requires an address below the value");
        }

        return {2, 1};

    case Store:
        return {context.address_below_top ? 2u : 3u, 1};

    case Fields:
    case Call:
        return {static_cast<std::size_t>(inst.second), 1};

    case MakeArray:
        return {static_cast<std::size_t>(inst.first), 1};

    case CallClosure:
        return {static_cast<std::size_t>(inst.first) + 1, 1};

    case Closure:
        return {0, 1, static_cast<std::size_t>(inst.second)};

    case Return:
        return {context.entry_frame ? 0u : 1u, 0};
    }

    throw std::logic_error("Unknown stack effect");
}

} // namespace lvm::verification