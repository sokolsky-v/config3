#include "assembler.hpp"

#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>

int main() {
    namespace fs = std::filesystem;
    const fs::path tmp_file =
        fs::temp_directory_path() / "uvm_var23_stage1_test.yaml";

    {
        std::ofstream out(tmp_file);
        out << "program:\n"
            << "  - op: load_const\n"
            << "    value: 537\n"
            << "    addr: 8\n"
            << "  - op: read_mem\n"
            << "    src_addr: 12\n"
            << "    dst_addr: 13\n"
            << "  - op: write_mem\n"
            << "    dst_addr: 1\n"
            << "    src_addr: 9\n"
            << "  - op: le\n"
            << "    lhs_addr: 0\n"
            << "    rhs_addr: 217\n";
    }

    const auto ir = uvm::AssembleToIr(tmp_file);
    fs::remove(tmp_file);

    const std::vector<uvm::IrInstruction> expected = {
        {22, 537, 8},
        {28, 12, 13},
        {37, 1, 9},
        {25, 0, 217},
    };
    assert(ir == expected);

    const std::string formatted = uvm::FormatIrForTest(ir);
    assert(formatted.find("[0] (A=22, B=537, C=8)") != std::string::npos);
    assert(formatted.find("[1] (A=28, B=12, C=13)") != std::string::npos);
    assert(formatted.find("[2] (A=37, B=1, C=9)") != std::string::npos);
    assert(formatted.find("[3] (A=25, B=0, C=217)") != std::string::npos);

    std::cout << "Stage 1 C++ tests passed!\n";
    return 0;
}