#include "assembler.hpp"
#include "interpreter.hpp"

#include <cassert>
#include <iostream>
#include <vector>

int main() {
    const std::vector<uvm::IrInstruction> prog = {
        {uvm::kOpcodeLoadConst, 42, 10},
        {uvm::kOpcodeLoadConst, 99, 11},
        {uvm::kOpcodeLoadConst, 10, 1},
        {uvm::kOpcodeLoadConst, 12, 2},
        {uvm::kOpcodeReadMem, 1, 3},
        {uvm::kOpcodeWriteMem, 2, 3},
        {uvm::kOpcodeLoadConst, 11, 1},
        {uvm::kOpcodeLoadConst, 13, 2},
        {uvm::kOpcodeReadMem, 1, 3},
        {uvm::kOpcodeWriteMem, 2, 3},
    };

    const auto bytes = uvm::AssembleToBytes(prog);
    uvm::VirtualMachine vm;
    vm.LoadProgram(bytes);
    vm.Run();

    assert(vm.ReadCell(12) == 42);
    assert(vm.ReadCell(13) == 99);

    const std::string json = vm.DumpMemoryJson(10, 13);
    assert(json.find("\"10\": 42") != std::string::npos);
    assert(json.find("\"11\": 99") != std::string::npos);
    assert(json.find("\"12\": 42") != std::string::npos);
    assert(json.find("\"13\": 99") != std::string::npos);

    std::cout << "Stage 3 C++ VM tests passed!\n";
    return 0;
}