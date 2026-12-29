#include "lvm/vm.hpp"
#include <exception>
#include <lvm/disassembler.hpp>
#include <string_view>

#include <iostream>

int main(int argc, char **argv) {

    try {
        if (argc == 3 && std::string_view{argv[1]} == "--disassemble") {
            lvm::disassemble(argv[2], std::cout);
        } else if (argc == 2 && std::string_view{argv[1]} != "--disassemble") {
            lvm::VirtualMachine{}.run(argv[1]);
        } else {
            std::cerr << "Usage: lama-vm [--disassemble] <file-name>.bc"
                      << std::endl;
            return 2;
        }
    } catch (const std::exception &e) {
        std::cerr << "lama-vm: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}