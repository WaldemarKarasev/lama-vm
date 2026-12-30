#pragma once

#include <span>
#include <string_view>

#include "lama_value.hpp"

namespace lvm {

class LamaStd {
  public:
    [[nodiscard]]
    static LamaValue read();

    [[nodiscard]]
    static LamaValue write(LamaValue value);

    [[nodiscard]]
    static LamaValue make_string(std::string_view value);

    [[nodiscard]]
    static LamaValue length(LamaValue value);

    [[nodiscard]]
    static LamaValue elem(LamaValue object, LamaValue index);

    [[nodiscard]]
    static LamaValue make_array(std::span<const LamaValue> values);

    [[nodiscard]]
    static LamaValue make_sexp(std::string_view name, std::span<const LamaValue> fields);

    [[nodiscard]]
    static LamaValue match_tag(LamaValue value, std::string_view name, int count);

    [[nodiscard]]
    static LamaValue match_array(LamaValue value, int count);
};

} // namespace lvm