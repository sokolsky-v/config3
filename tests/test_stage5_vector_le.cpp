#include "assembler.hpp"
#include "interpreter.hpp"

#include <cassert>
#include <iostream>
#include <vector>

int main() {
    // Поэлементное сравнение <= двух векторов длины 4:
    // A = [3, 9, 4, -2] (адреса 10..13)
    // B = [5, 9, 1, -2] (адреса 20..23)
    // Ожидаемый результат C = [1, 1, 0, 1] (адреса 30..33)
    const std::vector<uvm::IrInstruction> prog = {
        {uvm::kOpcodeLoadConst, 3, 10},
        {uvm::kOpcodeLoadConst, 9, 11},
        {uvm::kOpcodeLoadConst, 4, 12},
        {uvm::kOpcodeLoadConst, -2, 13},

        {uvm::kOpcodeLoadConst, 5, 20},
        {uvm::kOpcodeLoadConst, 9, 21},
        {uvm::kOpcodeLoadConst, 1, 22},
        {uvm::kOpcodeLoadConst, -2, 23},

        // i = 0
        {uvm::kOpcodeLoadConst, 10, 1},
        {uvm::kOpcodeLoadConst, 20, 2},
        {uvm::kOpcodeReadMem, 1, 3},
        {uvm::kOpcodeReadMem, 2, 4},
        {uvm::kOpcodeLe, 3, 4},
        {uvm::kOpcodeLoadConst, 30, 5},
        {uvm::kOpcodeWriteMem, 5, 3},

        // i = 1
        {uvm::kOpcodeLoadConst, 11, 1},
        {uvm::kOpcodeLoadConst, 21, 2},
        {uvm::kOpcodeReadMem, 1, 3},
        {uvm::kOpcodeReadMem, 2, 4},
        {uvm::kOpcodeLe, 3, 4},
        {uvm::kOpcodeLoadConst, 31, 5},
        {uvm::kOpcodeWriteMem, 5, 3},

        // i = 2
        {uvm::kOpcodeLoadConst, 12, 1},
        {uvm::kOpcodeLoadConst, 22, 2},
        {uvm::kOpcodeReadMem, 1, 3},
        {uvm::kOpcodeReadMem, 2, 4},
        {uvm::kOpcodeLe, 3, 4},
        {uvm::kOpcodeLoadConst, 32, 5},
        {uvm::kOpcodeWriteMem, 5, 3},

        // i = 3
        {uvm::kOpcodeLoadConst, 13, 1},
        {uvm::kOpcodeLoadConst, 23, 2},
        {uvm::kOpcodeReadMem, 1, 3},
        {uvm::kOpcodeReadMem, 2, 4},
        {uvm::kOpcodeLe, 3, 4},
        {uvm::kOpcodeLoadConst, 33, 5},
        {uvm::kOpcodeWriteMem, 5, 3},
    };

    const auto bytes = uvm::AssembleToBytes(prog);
    uvm::VirtualMachine vm;
    vm.LoadProgram(bytes);
    vm.Run();

    assert(vm.ReadCell(30) == 1);
    std::cout << "m1=" << vm.ReadCell(1) << " m2=" << vm.ReadCell(2) << " m3=" << vm.ReadCell(3) << " m4=" << vm.ReadCell(4) << " m5=" << vm.ReadCell(5) << " m30=" << vm.ReadCell(30) << " m31=" << vm.ReadCell(31) << "\n"; assert(vm.ReadCell(31) == 1);
    assert(vm.ReadCell(32) == 0);
    assert(vm.ReadCell(33) == 1);

    const std::string dump = vm.DumpMemoryJson(30, 33);
    assert(dump.find("\"30\": 1") != std::string::npos);
    assert(dump.find("\"31\": 1") != std::string::npos);
    assert(dump.find("\"32\": 0") != std::string::npos);
    assert(dump.find("\"33\": 1") != std::string::npos);

    std::cout << "Stage 5 vector '<=' tests passed!\n";
    return 0;
}
