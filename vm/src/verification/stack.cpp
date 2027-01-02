#include "verification/stack.hpp"

#include "bytecode/program.hpp"
#include "verification/stack_effect.hpp"

#include <algorithm>
#include <cstdint>
#include <deque>
#include <format>
#include <limits>
#include <optional>
#include <queue>
#include <stdexcept>
#include <string_view>

namespace lvm::verification {
namespace {

using bytecode::ControlFlow;
using bytecode::Instruction;
using bytecode::StackEffectKind;

[[noreturn]] void fail(std::size_t offset, std::string_view message) {
    throw std::runtime_error(
        std::format("Code offset 0x{:08x}: {}", offset, message));
}

struct Address {
    std::size_t position;
    const Address *previous;
};

struct State {
    std::size_t depth = 0;
    const Address *address = nullptr;
};

bool same_addresses(const Address *a, const Address *b) {
    while (a != b) {
        if (!a || !b || a->position != b->position)
            return false;
        a = a->previous;
        b = b->previous;
    }
    return true;
}

std::size_t apply(const Instruction &inst, State &state,
                  std::deque<Address> &addresses, bool entry_frame) {
    const auto kind = inst.info.effect;
    const auto *address = state.address;
    const auto available =
        address ? state.depth - address->position - 1 : state.depth;
    const bool indirect = address && available == 1;

    if (kind == StackEffectKind::Return && address)
        fail(inst.offset, "Unused address at return");
    if (kind == StackEffectKind::StoreIndirect && !indirect)
        fail(inst.offset, "STI requires an address below the value");

    const auto effect = stack_effect(inst, {indirect, entry_frame});
    if (indirect && (kind == StackEffectKind::StoreIndirect ||
                     kind == StackEffectKind::Store)) {
        state.address = address->previous;
    } else if (available < effect.pops) {
        fail(inst.offset, "Stack underflow or address used as a value");
    }

    // The next stage stores the maximum in a 16-bit field.
    constexpr auto limit = std::numeric_limits<std::uint16_t>::max();
    if (effect.temporary > limit - state.depth ||
        effect.pushes > limit - (state.depth - effect.pops))
        fail(inst.offset, "Stack depth exceeds 16 bits");

    if (kind == StackEffectKind::Address) {
        addresses.push_back({state.depth, address});
        state.address = &addresses.back();
    }

    const auto peak = state.depth + effect.temporary;
    state.depth = state.depth - effect.pops + effect.pushes;
    return std::max(peak, state.depth);
}

} // namespace

std::size_t verify_stack(const bytecode::Program &program, const Function &fn) {
    const auto body =
        program.instructions().subspan(fn.begin + 1, fn.end - fn.begin - 1);

    std::deque<Address> addresses;
    std::vector<std::optional<State>> inputs(body.size());
    std::queue<std::size_t> pending;
    std::size_t maximum = 0;

    auto propagate = [&](std::size_t index, State state) {
        if (index >= body.size())
            fail(program.instructions()[fn.begin].offset, "Missing successor");

        auto &known = inputs[index];
        if (!known) {
            known = state;
            pending.push(index);
        } else if (known->depth != state.depth) {
            fail(body[index].offset, "Inconsistent stack depth");
        } else if (!same_addresses(known->address, state.address)) {
            fail(body[index].offset, "Inconsistent address positions");
        }
    };

    propagate(0, {});
    while (!pending.empty()) {
        const auto i = pending.front();
        pending.pop();
        const auto &inst = body[i];
        auto state = *inputs[i];
        const auto peak =
            apply(inst, state, addresses, fn.is_main && !fn.called);
        maximum = std::max(maximum, peak);

        const auto flow = inst.info.flow;
        if (flow == ControlFlow::Jump || flow == ControlFlow::Branch) {
            const auto target = static_cast<std::size_t>(inst.first);
            const auto it = std::ranges::lower_bound(body, target, {},
                                                     &Instruction::offset);
            if (it == body.end() || it->offset != target)
                fail(inst.offset, "Invalid jump target");
            propagate(static_cast<std::size_t>(it - body.begin()), state);
        }
        if (flow == ControlFlow::Next || flow == ControlFlow::Branch)
            propagate(i + 1, state);
    }
    return maximum;
}

} // namespace lvm::verification
