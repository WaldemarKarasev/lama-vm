#pragma once

#include <cstdint>
#include <stdexcept>
#include <type_traits>

#include "bindings/runtime.hpp"

namespace lvm {

class LamaValue {
  public:
    constexpr LamaValue() noexcept = default;

    explicit constexpr LamaValue(std::int64_t value) noexcept
        : raw_(BOX(value)) {}

    [[nodiscard]]
    constexpr bool is_int() const noexcept {
        return UNBOXED(raw_) != 0;
    }

    explicit constexpr operator std::int64_t() const {
        if (!is_int()) {
            throw std::runtime_error("Expected integer");
        }

        return UNBOX(raw_);
    }

  private:
    friend class LamaStd;

    static constexpr LamaValue from_raw(int raw) noexcept {
        LamaValue value;
        value.raw_ = raw;
        return value;
    }

    int raw_ = 0;
};

static_assert(sizeof(LamaValue) == sizeof(int));
static_assert(std::is_trivially_copyable_v<LamaValue>);

} // namespace lvm