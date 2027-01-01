#pragma once

#include <iosfwd>

#include "bytecode/decoder.hpp"

namespace lvm::bytecode {

class File;
class Instruction;

void print_instruction(const File &file, const Instruction &inst,
                       std::ostream &out);

} // namespace lvm::bytecode