#include "lama_std.hpp"

#include <cstring>
#include <limits>

#include "bindings/runtime.hpp"

namespace lvm {

LamaValue LamaStd::read() { return LamaValue::from_raw(Lread()); }

LamaValue LamaStd::write(LamaValue value) {
    if (!value.is_int()) {
        throw std::runtime_error("Expected integer in write");
    }

    return LamaValue::from_raw(Lwrite(value.raw_));
}

LamaValue LamaStd::make_string(std::string_view value) {
    if (value.size() >
        static_cast<std::size_t>(std::numeric_limits<int>::max() >> 3)) {
        throw std::runtime_error("String too large");
    }

    auto *object =
        static_cast<data *>(alloc_string(static_cast<int>(value.size())));

    if (!value.empty()) {
        std::memcpy(object->contents, value.data(), value.size());
    }

    object->contents[value.size()] = '\0';

    return LamaValue::from_raw(reinterpret_cast<int>(object->contents));
}

LamaValue LamaStd::length(LamaValue value) {
    if (value.is_int() || value.raw_ == 0) {
        throw std::runtime_error("Expected object in length");
    }

    auto *ptr = reinterpret_cast<void *>(value.raw_);

    return LamaValue::from_raw(Llength(ptr));
}

LamaValue LamaStd::elem(LamaValue object, LamaValue index) {
    const auto i = static_cast<std::int64_t>(index);
    const auto size = static_cast<std::int64_t>(length(object));

    if (i < 0 || i >= size) {
        throw std::runtime_error("Element index out of bounds");
    }

    auto *ptr = reinterpret_cast<void *>(object.raw_);

    return LamaValue::from_raw(reinterpret_cast<int>(Belem(ptr, index.raw_)));
}

} // namespace lvm