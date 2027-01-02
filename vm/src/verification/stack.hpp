#pragma once

#include "verification/functions.hpp"

namespace lvm::verification {

std::size_t verify_stack(const bytecode::Program &program, const Function &fn);

} // namespace lvm::verification