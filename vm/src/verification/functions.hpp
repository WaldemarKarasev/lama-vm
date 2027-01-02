#pragma once

#include <cstddef>
#include <vector>
#include <optional>

namespace lvm::bytecode {
class Program;
}

namespace lvm::verification {

struct Function {
    std::size_t begin;
    std::size_t end;

    std::size_t arguments;
    std::size_t locals;

    std::optional<std::size_t> captures = 0;

    bool is_main = false;
    bool called = false;

    std::size_t max_stack = 0;
};

std::vector<Function> verify_functions(const bytecode::Program &program);

} // namespace lvm::verification