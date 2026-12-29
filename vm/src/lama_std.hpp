#pragma once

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
};

} // namespace lvm