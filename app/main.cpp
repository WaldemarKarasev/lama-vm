#include "lvm/analyzer.hpp"
#include "lvm/verifier.hpp"
#include "lvm/vm.hpp"
#include <lvm/disassembler.hpp>

#include <exception>
#include <iostream>
#include <string_view>

int main(int argc, char **argv) {
    try {
        std::string_view arg = argc > 1 ? argv[1] : "";

        if (argc == 3 && arg == "--disassemble") {
            lvm::disassemble(argv[2], std::cout);
        } else if (argc == 3 && arg == "--analyze") {
            lvm::analyze(argv[2], std::cout);
        } else if (argc == 3 && arg == "--verify") {
            lvm::Verifier::verify(argv[2]).print(std::cout);
        } else if (argc == 3 && arg == "--verified") {
            auto program = lvm::Verifier::verify(argv[2]);

            lvm::VerifiedVirtualMachine{}.run(program);

        } else if (argc == 2 && not arg.starts_with("--")) {
            lvm::VirtualMachine{}.run(argv[1]);
        } else {
            std::cerr
                << "Usage: lama-vm "
                   "[--disassemble|--analyze|--verify|--verified] "
                   "<file-name>.bc\n";

            return 2;
        }
    } catch (const std::exception &e) {
        std::cerr << "lama-vm: " << e.what() << '\n';
        return 1;
    }

    return 0;
}