#include<bits/stdc++.h>

using namespace std;

// Struct for control signals
struct ControlSignals {
    bool regWrite = false;
    bool memRead = false;
    bool memWrite = false;
    int aluSrc = 0; // 0: use register value, 1: use immediate value
    int aluOp = 0; // 0: add, 1: beq
    int memToReg = 0; // 0: use ALU result, 1: use memory read value
    int branch = 0; // 0: no branch, 1: branch
};


// Struct for pipeline registers
struct PipelineRegisters {
    struct IF_ID { uint32_t instr = 0; uint32_t pc = 0; bool valid = false; };
    struct ID_EX { 
        uint32_t pc = 0;
        uint32_t funct = 0, rs1 = 0, rs2 = 0, rd = 0, imm = 0, opcode = 0;
        ControlSignals ctrl;
        bool valid = false;
    };
    struct EX_MEM { uint32_t alu_result = 0, rs2 = 0, rd = 0, pc = 0; ControlSignals ctrl; bool valid = false; bool is_zero=false;};
    struct MEM_WB { uint32_t mem_data = 0, alu_result = 0, rd = 0; ControlSignals ctrl; bool valid = false; };
    
    IF_ID if_id;
    ID_EX id_ex;
    EX_MEM ex_mem;
    MEM_WB mem_wb;
};

void setControlSignals(uint32_t instr, ControlSignals& ctrl, uint32_t& opcode) {
    opcode = instr & 0x7F; // Bits 6-0
    uint32_t funct3 = (instr >> 12) & 0x7; // Bits 14-12
    uint32_t funct7 = (instr >> 25) & 0x7F; // Bits 31-25 (for R-type)
    switch (opcode) {
        case 0x33: // R-type
            ctrl.regWrite = true;
            ctrl.memRead = false;
            ctrl.memWrite = false;
            ctrl.aluSrc = 0;
            ctrl.aluOp = 1;
            ctrl.memToReg = 0;
            ctrl.branch = 0;
            break;
        case 0x03: // Load
            ctrl.regWrite = true;
            ctrl.memRead = true;
            ctrl.memWrite = false;
            ctrl.aluSrc = 1;
            ctrl.aluOp = 0;
            ctrl.memToReg = 1;
            ctrl.branch = 0;
            break;

        case 0x13: // Immediate
            ctrl.regWrite = true;
            ctrl.memRead = false;
            ctrl.memWrite = false;
            ctrl.aluSrc = 1;
            ctrl.aluOp = 0;
            ctrl.memToReg = 0;
            ctrl.branch = 0;
            break;

        // case 0x73: // System
        //     ctrl.regWrite = false;
        //     ctrl.memRead = false;
        //     ctrl.memWrite = false;
        //     ctrl.aluSrc = 0;
        //     ctrl.aluOp = 0;
        //     ctrl.memToReg = 0;
        //     ctrl.branch = 0;
        //     break;
        
        case 0x23: // Store
            ctrl.regWrite = false;
            ctrl.memRead = false;
            ctrl.memWrite = true;
            ctrl.aluSrc = 1;
            ctrl.aluOp = 0;
            ctrl.memToReg = 0; // Don't care
            ctrl.branch = 0;
            break;
        case 0x63: // Branch
            ctrl.regWrite = false;
            ctrl.memRead = false;
            ctrl.memWrite = false;
            ctrl.aluSrc = 0;
            ctrl.aluOp = 1;
            ctrl.memToReg = 0; // Don't care
            ctrl.branch = 1;
            break;

        case 0x37: // lui
            ctrl.regWrite = true;
            ctrl.memRead = false;
            ctrl.memWrite = false;
            ctrl.aluSrc = 1;
            ctrl.aluOp = 0;
            ctrl.memToReg = 0;
            ctrl.branch = 0;
            break;
        case 0x67: // jalr
            ctrl.regWrite = true;
            ctrl.memRead = true;
            ctrl.memWrite = false;
            ctrl.aluSrc = 1;
            ctrl.aluOp = 0;
            ctrl.memToReg = 0;
            ctrl.branch = 0;
            break;

        case 0x6F: // jal
            ctrl.regWrite = true;
            ctrl.memRead = false;
            ctrl.memWrite = false;
            ctrl.aluSrc = 1;
            ctrl.aluOp = 0;
            ctrl.memToReg = 0;
            ctrl.branch = 0;
            break;

        case 0x17: // auipc
            ctrl.regWrite = true;
            ctrl.memRead = false;
            ctrl.memWrite = false;
            ctrl.aluSrc = 1;
            ctrl.aluOp = 0;
            ctrl.memToReg = 0;
            ctrl.branch = 0;
            break;
        
        default: // Unknown instruction
            ctrl.regWrite = false;
            ctrl.memRead = false;
            ctrl.memWrite = false;
            ctrl.aluSrc = 0;
            ctrl.aluOp = 0;
            ctrl.memToReg = 0;
            ctrl.branch = 0;
            break;
    }
}