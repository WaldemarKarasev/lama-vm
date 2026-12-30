#include "lama_std.hpp"

#include <cstring>
#include <limits>
#include <string>
#include <format>
#include <unordered_set>
#include <vector>

#include "bindings/runtime.hpp"

namespace lvm {

namespace {

int tag_hash(std::string_view name) {
    std::string str{name};

    return LtagHash(str.data());
}

} // namespace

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

    if (TAG(TO_DATA(ptr)->data_header) == CLOSURE_TAG) {
        throw std::runtime_error("Cannot index closure");
    }

    return LamaValue::from_raw(reinterpret_cast<int>(Belem(ptr, index.raw_)));
}

LamaValue LamaStd::make_array(std::span<const LamaValue> values) {

    if (values.size() >
        static_cast<std::size_t>(std::numeric_limits<int>::max() >> 3)) {
        throw std::runtime_error("Array too large");
    }

    auto *object =
        static_cast<data *>(alloc_array(static_cast<int>(values.size())));

    if (!values.empty()) {
        std::memcpy(object->contents, values.data(), values.size_bytes());
    }

    return LamaValue::from_raw(reinterpret_cast<int>(object->contents));
}

LamaValue LamaStd::make_sexp(std::string_view name,
                             std::span<const LamaValue> fields) {

    if (fields.size() >
        static_cast<std::size_t>(std::numeric_limits<int>::max() >> 3)) {
        throw std::runtime_error("S-expression too large");
    }

    const auto tag = tag_hash(name);

    auto *object =
        static_cast<sexp *>(alloc_sexp(static_cast<int>(fields.size())));

    object->tag = UNBOX(tag);

    if (!fields.empty()) {
        std::memcpy(object->contents, fields.data(), fields.size_bytes());
    }

    return LamaValue::from_raw(reinterpret_cast<int>(&object->tag));
}

LamaValue LamaStd::match_tag(LamaValue value, std::string_view name,
                             int count) {

    if (value.is_int() || value.raw_ == 0) {
        return LamaValue{0};
    }

    auto *ptr = reinterpret_cast<void *>(value.raw_);

    return LamaValue::from_raw(Btag(ptr, tag_hash(name), BOX(count)));
}

LamaValue LamaStd::match_array(LamaValue value, int count) {

    if (value.is_int() || value.raw_ == 0) {
        return LamaValue{0};
    }

    auto *ptr = reinterpret_cast<void *>(value.raw_);

    return LamaValue::from_raw(Barray_patt(ptr, BOX(count)));
}

LamaValue LamaStd::make_closure(int entry,
                                std::span<const LamaValue> captures) {

    if (captures.size() >=
        static_cast<std::size_t>(std::numeric_limits<int>::max() >> 3)) {
        throw std::runtime_error("Closure too large");
    }

    auto *object = static_cast<data *>(
        alloc_closure(static_cast<int>(captures.size()) + 1));

    std::memcpy(object->contents, &entry, sizeof(entry));

    if (!captures.empty()) {
        std::memcpy(object->contents + sizeof(entry), captures.data(),
                    captures.size_bytes());
    }

    return LamaValue::from_raw(reinterpret_cast<int>(object->contents));
}

std::span<int> LamaStd::closure_words(LamaValue value) {
    if (value.is_int() || value.raw_ == 0) {
        throw std::runtime_error("Expected closure");
    }

    auto *ptr = reinterpret_cast<int *>(value.raw_);
    const auto header = TO_DATA(ptr)->data_header;

    if (TAG(header) != CLOSURE_TAG || LEN(header) == 0) {
        throw std::runtime_error("Expected closure");
    }

    return {ptr, LEN(header)};
}

int LamaStd::closure_entry(LamaValue value) { return closure_words(value)[0]; }

LamaValue LamaStd::capture(LamaValue value, std::size_t index) {

    auto words = closure_words(value);

    if (index >= words.size() - 1) {
        throw std::runtime_error("Invalid capture index");
    }

    return LamaValue::from_raw(words[index + 1]);
}

void LamaStd::set_capture(LamaValue value, std::size_t index,
                          LamaValue captured) {

    auto words = closure_words(value);

    if (index >= words.size() - 1) {
        throw std::runtime_error("Invalid capture index");
    }

    words[index + 1] = captured.raw_;
}

void LamaStd::set_elem(LamaValue object, LamaValue index, LamaValue value) {

    const auto i = static_cast<std::int64_t>(index);
    const auto size = static_cast<std::int64_t>(length(object));

    if (i < 0 || i >= size) {
        throw std::runtime_error("Element index out of bounds");
    }

    auto *ptr = reinterpret_cast<void *>(object.raw_);
    const auto tag = TAG(TO_DATA(ptr)->data_header);

    switch (tag) {
    case STRING_TAG:
        if (!value.is_int()) {
            throw std::runtime_error("Expected integer in string assignment");
        }
        break;

    case ARRAY_TAG:
    case SEXP_TAG:
        break;

    default:
        throw std::runtime_error("Cannot modify object");
    }

    Bsta(reinterpret_cast<void *>(value.raw_), index.raw_, ptr);
}

bool LamaStd::string_equal(LamaValue lhs, LamaValue rhs) {

    if (!lhs.is_string() || !rhs.is_string()) {
        return false;
    }

    auto *left = reinterpret_cast<const char *>(lhs.raw_);
    auto *right = reinterpret_cast<const char *>(rhs.raw_);

    return std::strcmp(left, right) == 0;
}

std::string LamaStd::to_string(LamaValue value) {
    struct Task {
        LamaValue value;
        std::string_view text{};
        bool tail = false;
    };

    std::vector<Task> tasks{{value}};
    std::unordered_set<int> active;
    std::string out;

    while (!tasks.empty()) {
        auto [v, text, tail] = tasks.back();
        tasks.pop_back();

        if (text.data()) {
            out += text;
            active.erase(v.raw_);
            continue;
        }

        if (v.is_int()) {
            out += std::to_string(static_cast<std::int64_t>(v));
            continue;
        }

        if (v.raw_ == 0) {
            out += "0x0";
            continue;
        }

        if (v.is_string()) {
            out += '"';
            out += reinterpret_cast<const char *>(v.raw_);
            out += '"';
            continue;
        }

        if (!active.insert(v.raw_).second) {
            throw std::runtime_error("Cyclic value in string()");
        }

        auto *ptr = reinterpret_cast<int *>(v.raw_);
        auto n = LEN(TO_DATA(ptr)->data_header);

        if (v.is_sexp()) {
            std::string_view name = de_hash(*ptr++);

            if (name == "cons" && n == 2) {
                if (!tail) {
                    out += '{';
                }

                tasks.push_back({v, tail ? "" : "}"});

                auto rest = LamaValue::from_raw(ptr[1]);

                if (!rest.is_int()) {
                    tasks.push_back({rest, {}, true});
                    tasks.push_back({{}, ", "});
                }

                tasks.push_back({LamaValue::from_raw(ptr[0])});

                continue;
            }

            out += name;

            if (n) {
                out += " (";
            }

            tasks.push_back({v, n ? ")" : ""});

        } else if (v.is_array()) {
            out += '[';

            tasks.push_back({v, "]"});

        } else if (v.is_closure()) {
            out += std::format("<closure 0x{:x}", closure_entry(v));

            tasks.push_back({v, ">"});

            ++ptr;
            --n;

            if (n) {
                out += ", ";
            }

        } else {
            throw std::runtime_error("Invalid object in string()");
        }

        while (n > 0) {
            tasks.push_back({LamaValue::from_raw(ptr[--n])});

            if (n) {
                tasks.push_back({{}, ", "});
            }
        }
    }

    return out;
}

} // namespace lvm