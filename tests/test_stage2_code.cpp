#include "assembler.hpp"

#include <cassert>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>

int main() {
    namespace fs = std::filesystem;
    const fs::path tmp_file =
        fs::temp_directory_path() / "uvm_var23_stage2_test.yaml";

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

    const auto bytes = uvm::AssembleToBytes(ir);
    const std::vector<std::uint8_t> expected = {
        0x56, 0x86, 0x00, 0x01,
        0x1C, 0x37,
        0x65, 0x24,
        0x19, 0x64, 0x03, 0x00, 0x00, 0x00
    };
    assert(bytes == expected);
    assert(bytes.size() == 14);

    const std::string formatted = uvm::FormatBytesForTest(bytes);
    assert(
        formatted ==
        "0x56, 0x86, 0x00, 0x01, 0x1C, 0x37, 0x65, 0x24, "
        "0x19, 0x64, 0x03, 0x00, 0x00, 0x00"
    );

    std::cout << "Stage 2 C++ tests passed!\n";
    return 0;
}