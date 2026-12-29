#pragma once

#include <vector>

#include "bindings/runtime.hpp"
#include "lama_value.hpp"

namespace lvm {

class GarbageCollector {
  public:
    GarbageCollector() { __init(); }

    ~GarbageCollector() { __shutdown(); }

    GarbageCollector(const GarbageCollector &) = delete;
    GarbageCollector &operator=(const GarbageCollector &) = delete;
};

class GcRoots {
  public:
    explicit GcRoots(std::vector<LamaValue> &stack) : stack_(stack) {
        stack_.emplace_back(0);

        __gc_stack_top = reinterpret_cast<std::size_t>(stack_.data());

        __gc_stack_bottom = reinterpret_cast<std::size_t>(&stack_.back());
    }

    ~GcRoots() {
        __gc_stack_top = 0;
        __gc_stack_bottom = 0;

        stack_.pop_back();
    }

    GcRoots(const GcRoots &) = delete;
    GcRoots &operator=(const GcRoots &) = delete;

  private:
    std::vector<LamaValue> &stack_;
};

} // namespace lvm