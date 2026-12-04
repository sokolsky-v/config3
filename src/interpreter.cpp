#include "interpreter.hpp"
#include "assembler.hpp"

#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string_view>

namespace uvm {

VirtualMachine::VirtualMachine(std::size_t mem_size) : memory_(mem_size, 0) {
    if (mem_size == 0) {
        throw std::runtime_error("Memory size must be greater than zero");
    }
}

void VirtualMachine::LoadProgram(const std::vector<std::uint8_t>& bytecode) {
    code_ = bytecode;
    pc_ = 0;
    halted_ = code_.empty();
    const std::size_t limit =
        code_.size() < memory_.size() ? code_.size() : memory_.size();
    for (std::size_t i = 0; i < limit; ++i) {
        memory_[i] = static_cast<std::int64_t>(code_[i]);
    }
}

void VirtualMachine::Step() {
    if (halted_) {
        return;
    }
    if (pc_ >= code_.size()) {
        halted_ = true;
        return;
    }

    std::size_t consumed = 0;
    const IrInstruction instr = DecodeInstruction(
        code_.data() + pc_,
        code_.size() - pc_,
        consumed
    );
    pc_ += consumed;

    if (instr.opcode == kOpcodeLoadConst) {
        WriteCell(static_cast<std::size_t>(instr.field_c), instr.field_b);
    } else if (instr.opcode == kOpcodeReadMem) {
        const std::size_t ptr_addr = static_cast<std::size_t>(instr.field_b);
        const std::size_t src_addr =
            static_cast<std::size_t>(ReadCell(ptr_addr));
        const std::size_t dst_addr = static_cast<std::size_t>(instr.field_c);
        WriteCell(dst_addr, ReadCell(src_addr));
    } else if (instr.opcode == kOpcodeWriteMem) {
        const std::size_t ptr_addr = static_cast<std::size_t>(instr.field_b);
        const std::size_t dst_addr =
            static_cast<std::size_t>(ReadCell(ptr_addr));
        const std::size_t src_addr = static_cast<std::size_t>(instr.field_c);
        WriteCell(dst_addr, ReadCell(src_addr));
    } else if (instr.opcode == kOpcodeLe) {
        const std::size_t lhs_addr = static_cast<std::size_t>(instr.field_b);
        const std::size_t rhs_addr = static_cast<std::size_t>(instr.field_c);
        const std::int64_t lhs_val = ReadCell(lhs_addr);
        const std::int64_t rhs_val = ReadCell(rhs_addr);
        const std::int64_t result = (lhs_val <= rhs_val) ? 1 : 0;
        WriteCell(lhs_addr, result);
    } else {
        throw std::runtime_error(
            "Unsupported opcode during execution: " +
            std::to_string(instr.opcode)
        );
    }

    if (pc_ >= code_.size()) {
        halted_ = true;
    }
}

void VirtualMachine::Run() {
    while (!halted_) {
        Step();
    }
}

std::int64_t VirtualMachine::ReadCell(std::size_t addr) const {
    if (addr >= memory_.size()) {
        throw std::out_of_range(
            "Memory read out of bounds: " + std::to_string(addr)
        );
    }
    return memory_[addr];
}

void VirtualMachine::WriteCell(std::size_t addr, std::int64_t value) {
    if (addr >= memory_.size()) {
        throw std::out_of_range(
            "Memory write out of bounds: " + std::to_string(addr)
        );
    }
    memory_[addr] = value;
}

std::size_t VirtualMachine::MemorySize() const noexcept {
    return memory_.size();
}

bool VirtualMachine::IsHalted() const noexcept {
    return halted_;
}

std::string VirtualMachine::DumpMemoryJson(
    std::size_t start_addr,
    std::size_t end_addr
) const {
    if (start_addr > end_addr || end_addr >= memory_.size()) {
        throw std::out_of_range("Invalid memory dump address range");
    }

    std::ostringstream out;
    out << "{\n  \"memory\": {\n";
    for (std::size_t addr = start_addr; addr <= end_addr; ++addr) {
        out << "    \"" << addr << "\": " << memory_[addr];
        if (addr < end_addr) {
            out << ",";
        }
        out << "\n";
    }
    out << "  }\n}\n";
    return out.str();
}

VmConfig ParseVmCliArgs(int argc, char* argv[]) {
    VmConfig cfg;
    std::vector<std::string_view> positional;

    for (int i = 1; i < argc; ++i) {
        const std::string_view arg(argv[i]);
        if (arg == "-h" || arg == "--help") {
            cfg.help_requested = true;
        } else if (!arg.empty() && arg.front() == '-') {
            throw std::runtime_error("Unknown option: " + std::string(arg));
        } else {
            positional.push_back(arg);
        }
    }

    if (cfg.help_requested) {
        return cfg;
    }

    constexpr std::size_t kExpectedArgs = 4;
    if (positional.size() != kExpectedArgs) {
        throw std::runtime_error(
            "Usage: uvm_vm <program.bin> <dump.json> <start_addr> <end_addr>"
        );
    }

    cfg.binary_path = std::filesystem::path(positional[0]);
    cfg.dump_path = std::filesystem::path(positional[1]);
    cfg.dump_start =
        static_cast<std::size_t>(std::stoull(std::string(positional[2])));
    cfg.dump_end =
        static_cast<std::size_t>(std::stoull(std::string(positional[3])));
    return cfg;
}

std::vector<std::uint8_t> ReadBinaryFile(const std::filesystem::path& path) {
    std::ifstream in(path, std::ios::binary | std::ios::ate);
    if (!in) {
        throw std::runtime_error("Cannot open binary file: " + path.string());
    }
    const auto file_size = static_cast<std::size_t>(in.tellg());
    in.seekg(0, std::ios::beg);

    std::vector<std::uint8_t> buffer(file_size);
    if (file_size > 0) {
        in.read(
            reinterpret_cast<char*>(buffer.data()),
            static_cast<std::streamsize>(file_size)
        );
        if (!in) {
            throw std::runtime_error(
                "Failed reading binary file: " + path.string()
            );
        }
    }
    return buffer;
}

void WriteTextFile(
    const std::filesystem::path& path,
    const std::string& content
) {
    if (path.has_parent_path()) {
        std::filesystem::create_directories(path.parent_path());
    }
    std::ofstream out(path, std::ios::binary);
    if (!out) {
        throw std::runtime_error("Cannot open output file: " + path.string());
    }
    out.write(content.data(), static_cast<std::streamsize>(content.size()));
    if (!out) {
        throw std::runtime_error(
            "Failed writing output file: " + path.string()
        );
    }
}

}  // namespace uvm