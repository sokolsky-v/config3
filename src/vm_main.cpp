#include "interpreter.hpp"

#include <iostream>
#include <stdexcept>

namespace {

void PrintVmHelp(std::ostream& os) {
    os << "UVM Interpreter (Variant 23) - Stage 3\n"
       << "Usage: uvm_vm <program.bin> <dump.json> <start_addr> <end_addr>\n";
}

}  // namespace

int main(int argc, char* argv[]) {
    try {
        const uvm::VmConfig cfg = uvm::ParseVmCliArgs(argc, argv);
        if (cfg.help_requested) {
            PrintVmHelp(std::cout);
            return 0;
        }

        const auto bytecode = uvm::ReadBinaryFile(cfg.binary_path);
        uvm::VirtualMachine vm;
        vm.LoadProgram(bytecode);
        vm.Run();

        const std::string dump = vm.DumpMemoryJson(cfg.dump_start, cfg.dump_end);
        uvm::WriteTextFile(cfg.dump_path, dump);
        std::cout << "Execution finished. Dump saved to "
                  << cfg.dump_path.string() << "\n";
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << "Error: " << ex.what() << "\n";
        return 1;
    }
}