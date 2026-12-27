#include <lvm/vm.hpp>

#include "bindings/runtime.hpp"

static_assert(sizeof(void *) == 4, "Lama 1.20 requires a 32-bit arch!");

namespace {

[[gnu::used, gnu::section("custom_data")]]
int root = BOX(0);

} // namespace

namespace lvm {

void VirtualMachine::run() { 
    Lwrite(BOX(42)); 
    // Lwrite(42); 
}

} // namespace lvm