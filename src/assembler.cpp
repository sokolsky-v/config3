#include "assembler.hpp"

#include <cctype>
#include <fstream>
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

}  // namespace uvm