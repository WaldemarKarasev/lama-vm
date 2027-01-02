#include "lvm/analyzer.hpp"
#include "lvm/verifier.hpp"
#include "lvm/vm.hpp"
#include <exception>
#include <lvm/disassembler.hpp>
#include <string_view>

#include <iostream>

int main(int argc, char **argv) {

    try {
        std::string_view arg = argc > 1 ? argv[1] : "";

        if (argc == 3 && arg == "--disassemble") {
            lvm::disassemble(argv[2], std::cout);
        } else if (argc == 3 && arg == "--analyze") {
            lvm::analyze(argv[2], std::cout);
        } else if (argc == 3 && arg == "--verify") {
            lvm::Verifier::verify(argv[2]).print(std::cout);
        } else if (argc == 2 && not arg.starts_with("--")) {
            lvm::VirtualMachine{}.run(argv[1]);
        } else {
            std::cerr << "Usage: lama-vm [--disassemble|--analyze|--verify] "
                         "<file-name>.bc"
                      << std::endl;
            return 2;
        }
    } catch (const std::exception &e) {
        std::cerr << "lama-vm: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
