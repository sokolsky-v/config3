#include "assembler.hpp"

#include <fstream>
#include <iostream>
#include <stdexcept>

namespace {

void PrintHelp(std::ostream& os) {
    os << "UVM Assembler (Variant 23) - Stage 2\n"
       << "Usage: uvm_asm <source.yaml> <output.bin> [--test]\n"
       << "  <source.yaml>  Path to source program in YAML format\n"
       << "  <output.bin>   Path to output binary file\n"
       << "  --test         Print assembled bytes in hex format\n";
}

}  // namespace

int main(int argc, char* argv[]) {
    try {
        const uvm::CliOptions opts = uvm::ParseCliArgs(argc, argv);
        if (opts.help_requested) {
            PrintHelp(std::cout);
            return 0;
        }

        const auto program_ir = uvm::AssembleToIr(opts.source_path);
        const auto machine_code = uvm::AssembleToBytes(program_ir);

        if (opts.test_mode) {
            std::cout << uvm::FormatBytesForTest(machine_code) << "\n";
        }

        if (opts.output_path.has_parent_path()) {
            std::filesystem::create_directories(opts.output_path.parent_path());
        }
        std::ofstream bin_out(opts.output_path, std::ios::binary);
        if (!bin_out) {
            throw std::runtime_error(
                "Cannot open output file: " + opts.output_path.string()
            );
        }
        bin_out.write(
            reinterpret_cast<const char*>(machine_code.data()),
            static_cast<std::streamsize>(machine_code.size())
        );
        if (!bin_out) {
            throw std::runtime_error(
                "Failed writing binary output: " + opts.output_path.string()
            );
        }

        std::cout << "Binary size: " << machine_code.size() << " bytes\n";
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << "Error: " << ex.what() << "\n";
        return 1;
    }
}