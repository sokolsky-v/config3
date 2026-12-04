#include "assembler.hpp"
#include "interpreter.hpp"

#include <cassert>
#include <iostream>
#include <vector>

int main() {
    // Сценарий 1: 10 <= 25 -> 1 в ячейке 1
    {
        const std::vector<uvm::IrInstruction> prog = {
            {uvm::kOpcodeLoadConst, 10, 1},
            {uvm::kOpcodeLoadConst, 25, 2},
            {uvm::kOpcodeLe, 1, 2},
        };
        const auto bytes = uvm::AssembleToBytes(prog);
        uvm::VirtualMachine vm;
        vm.LoadProgram(bytes);
        vm.Run();
        assert(vm.ReadCell(1) == 1);
        assert(vm.ReadCell(2) == 25);
    }

    // Сценарий 2: 30 <= 30 -> 1 в ячейке 1
    {
        const std::vector<uvm::IrInstruction> prog = {
            {uvm::kOpcodeLoadConst, 30, 1},
            {uvm::kOpcodeLoadConst, 30, 2},
            {uvm::kOpcodeLe, 1, 2},
        };
        const auto bytes = uvm::AssembleToBytes(prog);
        uvm::VirtualMachine vm;
        vm.LoadProgram(bytes);
        vm.Run();
        assert(vm.ReadCell(1) == 1);
    }

    // Сценарий 3: 50 <= 12 -> 0 в ячейке 1
    {
        const std::vector<uvm::IrInstruction> prog = {
            {uvm::kOpcodeLoadConst, 50, 1},
            {uvm::kOpcodeLoadConst, 12, 2},
            {uvm::kOpcodeLe, 1, 2},
        };
        const auto bytes = uvm::AssembleToBytes(prog);
        uvm::VirtualMachine vm;
        vm.LoadProgram(bytes);
        vm.Run();
        assert(vm.ReadCell(1) == 0);
    }

    std::cout << "Stage 4 '<=' ALU tests passed!\n";
    return 0;
}