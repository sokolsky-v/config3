#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace uvm {

inline constexpr int kOpcodeLoadConst = 22;
inline constexpr int kOpcodeReadMem = 28;
inline constexpr int kOpcodeWriteMem = 37;
inline constexpr int kOpcodeLe = 25;

struct IrInstruction {
    int opcode = 0;
    std::int64_t field_b = 0;
    std::int64_t field_c = 0;

    bool operator==(const IrInstruction& other) const {
        return opcode == other.opcode &&
               field_b == other.field_b &&
               field_c == other.field_c;
    }
};

struct CliOptions {
    std::filesystem::path source_path;
    std::filesystem::path output_path;
    bool test_mode = false;
    bool help_requested = false;
};

CliOptions ParseCliArgs(int argc, char* argv[]);
std::vector<IrInstruction> AssembleToIr(const std::filesystem::path& source_path);
std::string FormatIrForTest(const std::vector<IrInstruction>& program_ir);

std::vector<std::uint8_t> EncodeInstruction(const IrInstruction& instr);
std::vector<std::uint8_t> AssembleToBytes(
    const std::vector<IrInstruction>& program_ir
);
std::string FormatBytesForTest(const std::vector<std::uint8_t>& bytes);

IrInstruction DecodeInstruction(
    const std::uint8_t* data,
    std::size_t available_bytes,
    std::size_t& consumed_bytes
);

}  // namespace uvm