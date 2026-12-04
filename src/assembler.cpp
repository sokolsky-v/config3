#include "assembler.hpp"

#include <cctype>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string_view>

namespace uvm {

namespace {

std::string Trim(const std::string& s) {
    std::size_t start = 0;
    while (start < s.size() &&
           std::isspace(static_cast<unsigned char>(s[start]))) {
        ++start;
    }
    std::size_t end = s.size();
    while (end > start &&
           std::isspace(static_cast<unsigned char>(s[end - 1]))) {
        --end;
    }
    return s.substr(start, end - start);
}

std::string StripComment(const std::string& line) {
    const std::size_t hash_pos = line.find('#');
    if (hash_pos == std::string::npos) {
        return line;
    }
    return line.substr(0, hash_pos);
}

struct RawEntry {
    std::string op;
    bool has_value = false;
    std::int64_t value = 0;
    bool has_addr = false;
    std::int64_t addr = 0;
    bool has_src = false;
    std::int64_t src_addr = 0;
    bool has_dst = false;
    std::int64_t dst_addr = 0;
    bool has_lhs = false;
    std::int64_t lhs_addr = 0;
    bool has_rhs = false;
    std::int64_t rhs_addr = 0;
};

void ApplyKeyValue(
    RawEntry& entry,
    const std::string& key,
    const std::string& val
) {
    if (key == "op") {
        entry.op = val;
        return;
    }
    const std::int64_t num = std::stoll(val);
    if (key == "value") {
        entry.has_value = true;
        entry.value = num;
    } else if (key == "addr") {
        entry.has_addr = true;
        entry.addr = num;
    } else if (key == "src_addr") {
        entry.has_src = true;
        entry.src_addr = num;
    } else if (key == "dst_addr") {
        entry.has_dst = true;
        entry.dst_addr = num;
    } else if (key == "lhs_addr") {
        entry.has_lhs = true;
        entry.lhs_addr = num;
    } else if (key == "rhs_addr") {
        entry.has_rhs = true;
        entry.rhs_addr = num;
    } else {
        throw std::runtime_error("Unknown YAML key: " + key);
    }
}

IrInstruction BuildInstruction(const RawEntry& e, std::size_t idx) {
    if (e.op == "load_const") {
        if (!e.has_value || !e.has_addr) {
            throw std::runtime_error("load_const requires value and addr");
        }
        return IrInstruction{kOpcodeLoadConst, e.value, e.addr};
    }
    if (e.op == "read_mem") {
        if (!e.has_src || !e.has_dst) {
            throw std::runtime_error("read_mem requires src_addr and dst_addr");
        }
        return IrInstruction{kOpcodeReadMem, e.src_addr, e.dst_addr};
    }
    if (e.op == "write_mem") {
        if (!e.has_dst || !e.has_src) {
            throw std::runtime_error("write_mem requires dst_addr and src_addr");
        }
        return IrInstruction{kOpcodeWriteMem, e.dst_addr, e.src_addr};
    }
    if (e.op == "le") {
        if (!e.has_lhs || !e.has_rhs) {
            throw std::runtime_error("le requires lhs_addr and rhs_addr");
        }
        return IrInstruction{kOpcodeLe, e.lhs_addr, e.rhs_addr};
    }
    throw std::runtime_error(
        "Unknown opcode '" + e.op + "' at item " + std::to_string(idx)
    );
}

std::vector<RawEntry> ParseYamlEntries(const std::filesystem::path& path) {
    std::ifstream in(path);
    if (!in) {
        throw std::runtime_error("Cannot open YAML file: " + path.string());
    }

    std::vector<RawEntry> entries;
    bool seen_program = false;
    bool current_active = false;
    RawEntry current;
    std::string line;

    while (std::getline(in, line)) {
        const std::string clean = Trim(StripComment(line));
        if (clean.empty()) {
            continue;
        }
        if (clean == "program:") {
            seen_program = true;
            continue;
        }
        if (!seen_program) {
            throw std::runtime_error("Expected 'program:' root key");
        }

        std::string item_body = clean;
        if (clean.front() == '-') {
            if (current_active) {
                entries.push_back(current);
                current = RawEntry{};
            }
            current_active = true;
            item_body = Trim(clean.substr(1));
            if (item_body.empty()) {
                continue;
            }
        }

        const std::size_t colon = item_body.find(':');
        if (colon == std::string::npos || !current_active) {
            throw std::runtime_error("Invalid YAML line: " + clean);
        }
        const std::string key = Trim(item_body.substr(0, colon));
        const std::string val = Trim(item_body.substr(colon + 1));
        ApplyKeyValue(current, key, val);
    }

    if (current_active) {
        entries.push_back(current);
    }
    return entries;
}

std::uint64_t PackLittleEndian(
    std::uint64_t value,
    int opcode,
    int b_shift,
    std::uint64_t b_mask,
    int c_shift,
    std::uint64_t c_mask,
    std::uint64_t field_b,
    std::uint64_t field_c
) {
    value |= static_cast<std::uint64_t>(opcode) & 0x3FULL;
    value |= (field_b & b_mask) << b_shift;
    value |= (field_c & c_mask) << c_shift;
    return value;
}

std::vector<std::uint8_t> WordToBytes(std::uint64_t word, std::size_t size) {
    std::vector<std::uint8_t> out(size, 0);
    for (std::size_t i = 0; i < size; ++i) {
        out[i] = static_cast<std::uint8_t>((word >> (i * 8U)) & 0xFFULL);
    }
    return out;
}

std::uint64_t BytesToWord(const std::uint8_t* data, std::size_t size) {
    std::uint64_t word = 0;
    for (std::size_t i = 0; i < size; ++i) {
        word |= static_cast<std::uint64_t>(data[i]) << (i * 8U);
    }
    return word;
}

std::int64_t SignExtend(std::uint64_t raw, int bits) {
    const std::uint64_t sign_bit = 1ULL << (bits - 1);
    if ((raw & sign_bit) == 0ULL) {
        return static_cast<std::int64_t>(raw);
    }
    const std::uint64_t mask = (~0ULL) << bits;
    return static_cast<std::int64_t>(raw | mask);
}

}  // namespace

CliOptions ParseCliArgs(int argc, char* argv[]) {
    CliOptions opts;
    std::vector<std::string_view> positional;

    for (int i = 1; i < argc; ++i) {
        const std::string_view arg(argv[i]);
        if (arg == "-h" || arg == "--help") {
            opts.help_requested = true;
        } else if (arg == "--test") {
            opts.test_mode = true;
        } else if (!arg.empty() && arg.front() == '-') {
            throw std::runtime_error("Unknown option: " + std::string(arg));
        } else {
            positional.push_back(arg);
        }
    }

    if (opts.help_requested) {
        return opts;
    }

    constexpr std::size_t kExpectedPositionalArgs = 2;
    if (positional.size() != kExpectedPositionalArgs) {
        throw std::runtime_error(
            "Usage: uvm_asm <source.yaml> <output.bin> [--test]"
        );
    }

    opts.source_path = std::filesystem::path(positional[0]);
    opts.output_path = std::filesystem::path(positional[1]);
    return opts;
}

std::vector<IrInstruction> AssembleToIr(
    const std::filesystem::path& source_path
) {
    const std::vector<RawEntry> raw_entries = ParseYamlEntries(source_path);
    std::vector<IrInstruction> ir;
    ir.reserve(raw_entries.size());
    for (std::size_t i = 0; i < raw_entries.size(); ++i) {
        ir.push_back(BuildInstruction(raw_entries[i], i));
    }
    return ir;
}

std::string FormatIrForTest(const std::vector<IrInstruction>& program_ir) {
    std::ostringstream out;
    for (std::size_t i = 0; i < program_ir.size(); ++i) {
        const auto& instr = program_ir[i];
        out << "[" << i << "] (A=" << instr.opcode
            << ", B=" << instr.field_b
            << ", C=" << instr.field_c << ")";
        if (i + 1 < program_ir.size()) {
            out << "\n";
        }
    }
    return out.str();
}

std::vector<std::uint8_t> EncodeInstruction(const IrInstruction& instr) {
    const auto b = static_cast<std::uint64_t>(instr.field_b);
    const auto c = static_cast<std::uint64_t>(instr.field_c);

    if (instr.opcode == kOpcodeLoadConst) {
        const std::uint64_t word = PackLittleEndian(
            0ULL, kOpcodeLoadConst, 6, 0x7FFFULL, 21, 0xFULL, b, c
        );
        return WordToBytes(word, 4);
    }
    if (instr.opcode == kOpcodeReadMem) {
        const std::uint64_t word = PackLittleEndian(
            0ULL, kOpcodeReadMem, 6, 0xFULL, 10, 0xFULL, b, c
        );
        return WordToBytes(word, 2);
    }
    if (instr.opcode == kOpcodeWriteMem) {
        const std::uint64_t word = PackLittleEndian(
            0ULL, kOpcodeWriteMem, 6, 0xFULL, 10, 0xFULL, b, c
        );
        return WordToBytes(word, 2);
    }
    if (instr.opcode == kOpcodeLe) {
        const std::uint64_t word = PackLittleEndian(
            0ULL, kOpcodeLe, 6, 0xFULL, 10, 0x7FFFFFFFULL, b, c
        );
        return WordToBytes(word, 6);
    }

    throw std::runtime_error(
        "Unsupported opcode in encoder: " + std::to_string(instr.opcode)
    );
}

std::vector<std::uint8_t> AssembleToBytes(
    const std::vector<IrInstruction>& program_ir
) {
    std::vector<std::uint8_t> machine_code;
    for (const auto& instr : program_ir) {
        const auto encoded = EncodeInstruction(instr);
        machine_code.insert(machine_code.end(), encoded.begin(), encoded.end());
    }
    return machine_code;
}

std::string FormatBytesForTest(const std::vector<std::uint8_t>& bytes) {
    std::ostringstream out;
    out << std::hex << std::uppercase << std::setfill('0');
    for (std::size_t i = 0; i < bytes.size(); ++i) {
        if (i > 0) {
            out << ", ";
        }
        out << "0x" << std::setw(2) << static_cast<unsigned int>(bytes[i]);
    }
    return out.str();
}

IrInstruction DecodeInstruction(
    const std::uint8_t* data,
    std::size_t available_bytes,
    std::size_t& consumed_bytes
) {
    if (data == nullptr || available_bytes == 0) {
        throw std::runtime_error("Unexpected end of binary stream");
    }

    const int opcode = static_cast<int>(data[0] & 0x3FU);
    if (opcode == kOpcodeLoadConst) {
        constexpr std::size_t kLen = 4;
        if (available_bytes < kLen) {
            throw std::runtime_error("Truncated load_const instruction");
        }
        const std::uint64_t word = BytesToWord(data, kLen);
        consumed_bytes = kLen;
        return IrInstruction{
            opcode,
            SignExtend((word >> 6) & 0x7FFFULL, 15),
            static_cast<std::int64_t>((word >> 21) & 0xFULL)
        };
    }
    if (opcode == kOpcodeReadMem || opcode == kOpcodeWriteMem) {
        constexpr std::size_t kLen = 2;
        if (available_bytes < kLen) {
            throw std::runtime_error("Truncated memory instruction");
        }
        const std::uint64_t word = BytesToWord(data, kLen);
        consumed_bytes = kLen;
        return IrInstruction{
            opcode,
            static_cast<std::int64_t>((word >> 6) & 0xFULL),
            static_cast<std::int64_t>((word >> 10) & 0xFULL)
        };
    }
    if (opcode == kOpcodeLe) {
        constexpr std::size_t kLen = 6;
        if (available_bytes < kLen) {
            throw std::runtime_error("Truncated le instruction");
        }
        const std::uint64_t word = BytesToWord(data, kLen);
        consumed_bytes = kLen;
        return IrInstruction{
            opcode,
            static_cast<std::int64_t>((word >> 6) & 0xFULL),
            SignExtend((word >> 10) & 0x7FFFFFFFULL, 31)
        };
    }

    throw std::runtime_error(
        "Unknown opcode in binary: " + std::to_string(opcode)
    );
}

}  // namespace uvm