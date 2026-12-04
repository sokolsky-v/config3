#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace uvm {

inline constexpr std::size_t kDefaultMemorySize = 4096;

struct VmConfig {
    std::filesystem::path binary_path;
    std::filesystem::path dump_path;
    std::size_t dump_start = 0;
    std::size_t dump_end = 0;
    bool help_requested = false;
};

class VirtualMachine {
public:
    explicit VirtualMachine(std::size_t mem_size = kDefaultMemorySize);

    void LoadProgram(const std::vector<std::uint8_t>& bytecode);
    void Step();
    void Run();

    std::int64_t ReadCell(std::size_t addr) const;
    void WriteCell(std::size_t addr, std::int64_t value);
    std::size_t MemorySize() const noexcept;
    bool IsHalted() const noexcept;

    std::string DumpMemoryJson(
        std::size_t start_addr,
        std::size_t end_addr
    ) const;

private:
    std::vector<std::int64_t> memory_;
    std::vector<std::uint8_t> code_;
    std::size_t pc_ = 0;
    bool halted_ = false;
};

VmConfig ParseVmCliArgs(int argc, char* argv[]);
std::vector<std::uint8_t> ReadBinaryFile(const std::filesystem::path& path);
void WriteTextFile(
    const std::filesystem::path& path,
    const std::string& content
);

}  // namespace uvm