#include "lama_std.hpp"

#include "bindings/runtime.hpp"

namespace lvm {

LamaValue LamaStd::read() { return LamaValue::from_raw(Lread()); }

LamaValue LamaStd::write(LamaValue value) {
    if (!value.is_int()) {
        throw std::runtime_error("Expected integer in write");
    }

    return LamaValue::from_raw(Lwrite(value.raw_));
}

} // namespace lvm