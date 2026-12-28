#include <exception>
#include <lvm/disassembler.hpp>
#include <string_view>

#include <iostream>

int main(int argc, char** argv) {
    if (argc != 3 || std::string_view{argv[1]} != "--disassemble") {
        std::cerr << "Usage: lama-vm --disassemble <file-name>.bc" << std::endl;
        return 2;
    }

    try {
        lvm::disassemble(argv[2], std::cout);
    } catch (const std::exception& e) {
        std::cerr << "lama-vm: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}