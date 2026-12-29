#pragma once

#include "lama_value.hpp"

namespace lvm {

class LamaStd {
  public:
    [[nodiscard]]
    static LamaValue read();

    [[nodiscard]]
    static LamaValue write(LamaValue value);
};

} // namespace lvm