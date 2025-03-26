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
    struct MEM_WB { uint32_t mem_data = 0, alu_result = 0, rd = 0, pc=0; ControlSignals ctrl; bool valid = false; };
    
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

// Generate immediate value based on instruction type
void generateImmediate(uint32_t instr, PipelineRegisters& tempRegs) {
    switch (tempRegs.id_ex.opcode) {
        case 0x13: // addi
        case 0x03: // lb
        case 0x67: // jalr
            tempRegs.id_ex.imm = static_cast<int32_t>(instr >> 20);
            tempRegs.id_ex.imm = (tempRegs.id_ex.imm & 0x800) ? (tempRegs.id_ex.imm | 0xFFFFF000) : tempRegs.id_ex.imm;
            break;
        case 0x63: // beq
            tempRegs.id_ex.imm = ((instr >> 31) << 12) | (((instr >> 25) & 0x3F) << 5) |
                                 (((instr >> 8) & 0xF) << 1) | (((instr >> 7) & 0x1) << 11);
            tempRegs.id_ex.imm = (tempRegs.id_ex.imm & 0x800) ? (tempRegs.id_ex.imm | 0xFFFFF000) : tempRegs.id_ex.imm;
            break;
        case 0x6F: // jal
            tempRegs.id_ex.imm = ((instr >> 31) << 20) | (((instr >> 12) & 0xFF) << 12) |
                                 (((instr >> 20) & 0x1) << 11) | (((instr >> 21) & 0x3FF) << 1);
            tempRegs.id_ex.imm = (tempRegs.id_ex.imm & 0x80000) ? (tempRegs.id_ex.imm | 0xFFF00000) : tempRegs.id_ex.imm;
            break;
    }
}

// No Forwarding Processor
class NoForwardingProcessor {
private:
    vector<uint32_t> registers; // 32 registers
    vector<uint32_t> instrMemory; // Instruction memory
    vector<uint32_t> dataMemory; // Data memory (simplified, word-addressable)
    vector<string> instructions; // Instruction strings for display
    PipelineRegisters pipeRegs;
    uint32_t pc = 0;
    bool is_stall=false;
    bool pc_src=false;
    uint32_t branch_pc=0;


    // Check for stalls due to data hazards
    bool check_stall(PipelineRegisters& pipeRegs) {
        if (!pipeRegs.if_id.valid) {
            return false; // No instruction in ID, no stall needed
        }

        uint32_t instr = pipeRegs.if_id.instr;
        uint32_t opcode = instr & 0x7F;
        uint32_t rs1 = (instr >> 15) & 0x1F;
        uint32_t rs2 = (instr >> 20) & 0x1F;

        // Instructions that don’t use rs1 or rs2 (e.g., jal) don’t cause stalls
        bool uses_rs1 = (opcode == 0x13 || opcode == 0x33 || opcode == 0x03 || opcode == 0x63 || opcode == 0x67); // addi, add, lb, beq, jalr
        bool uses_rs2 = (opcode == 0x33 || opcode == 0x63); // add, beq

        // Check hazard with EX stage
        if (pipeRegs.id_ex.valid && pipeRegs.id_ex.ctrl.regWrite && pipeRegs.id_ex.rd != 0) {
            if ((uses_rs1 && pipeRegs.id_ex.rd == rs1) || (uses_rs2 && pipeRegs.id_ex.rd == rs2)) {
                return true;
            }
        }

        // Check hazard with MEM stage
        if (pipeRegs.ex_mem.valid && pipeRegs.ex_mem.ctrl.regWrite && pipeRegs.ex_mem.rd != 0) {
            if ((uses_rs1 && pipeRegs.ex_mem.rd == rs1) || (uses_rs2 && pipeRegs.ex_mem.rd == rs2)) {
                return true;
            }
        }

        return false;
    }

    // Instruction Fetch
    void fetch(PipelineRegisters& pipeRegs, PipelineRegisters& tempRegs, bool is_stall) {
        if (is_stall) {
            // Stall: Do not fetch a new instruction, keep tempRegs.if_id unchanged
            tempRegs.if_id = pipeRegs.if_id; // Retain the current IF/ID register content
            return;
        }

        if (pc / 4 < instrMemory.size()) {
            tempRegs.if_id.pc = pc;
            tempRegs.if_id.instr = instrMemory[pc / 4]; // Fetch new instruction
            tempRegs.if_id.valid = true;
            if(pc_src){
                pc=branch_pc;
            }else{
                pc += 4; // Increment PC by 4
            }
        } else {
            tempRegs.if_id.valid = false; // No more instructions to fetch
        }
    }

    // Instruction Decode
    void decode(PipelineRegisters& pipeRegs, PipelineRegisters& tempRegs, bool is_stall) {
        if (!pipeRegs.if_id.valid) {
            tempRegs.id_ex.valid = false;
            return;
        }

        if (is_stall) {
            // Stall: Insert a bubble (NOP) by clearing ID/EX
            tempRegs.id_ex = PipelineRegisters::ID_EX(); // Reset to default (invalid)
            return;
        }

        uint32_t instr = pipeRegs.if_id.instr;
        tempRegs.id_ex.pc = pipeRegs.if_id.pc;
        tempRegs.id_ex.opcode = instr & 0x7F;
        tempRegs.id_ex.rd = (instr >> 7) & 0x1F;
        tempRegs.id_ex.rs1 = (instr >> 15) & 0x1F;
        tempRegs.id_ex.rs2 = (instr >> 20) & 0x1F;

        generateImmediate(instr, tempRegs); // Generate immediate value

        setControlSignals(instr, tempRegs.id_ex.ctrl, tempRegs.id_ex.opcode);
        tempRegs.id_ex.valid = true;
    }

    // Execute
    void execute(PipelineRegisters& pipeRegs, PipelineRegisters& tempRegs) {
        if (!pipeRegs.id_ex.valid) {
            tempRegs.ex_mem.valid = false;
            return;
        }
        tempRegs.ex_mem.pc = pipeRegs.id_ex.pc;
        tempRegs.ex_mem.rd = pipeRegs.id_ex.rd;
        tempRegs.ex_mem.rs2 = pipeRegs.id_ex.rs2;
        tempRegs.ex_mem.ctrl = pipeRegs.id_ex.ctrl;

        uint32_t operand1 = registers[pipeRegs.id_ex.rs1];
        uint32_t operand2 = (pipeRegs.id_ex.ctrl.aluSrc) ? pipeRegs.id_ex.imm : registers[pipeRegs.id_ex.rs2];

        if (pipeRegs.id_ex.ctrl.aluOp == 0) { // add
            tempRegs.ex_mem.alu_result = operand1 + operand2;
        } else if (pipeRegs.id_ex.ctrl.aluOp == 1) { // beq
            tempRegs.ex_mem.is_zero = (operand1 == operand2);
        }

        if (pipeRegs.id_ex.ctrl.branch) {
            if (pipeRegs.id_ex.opcode == 0x6F || pipeRegs.id_ex.opcode == 0x67) { // jal, jalr
                tempRegs.ex_mem.alu_result = pipeRegs.id_ex.pc + 4; // Return address
                branch_pc = (pipeRegs.id_ex.opcode == 0x6F) ? (pipeRegs.id_ex.pc + pipeRegs.id_ex.imm) : (operand1 + pipeRegs.id_ex.imm);
            } else if (tempRegs.ex_mem.alu_result == 1) { // beq taken
                branch_pc = pipeRegs.id_ex.pc + pipeRegs.id_ex.imm;
            }
        }
        tempRegs.ex_mem.valid = true;
    }

    // Memory
    void memory(PipelineRegisters& pipeRegs, PipelineRegisters& tempRegs) {
        if (!pipeRegs.ex_mem.valid) {
            tempRegs.mem_wb.valid = false;
            return;
        }
        tempRegs.mem_wb.alu_result = pipeRegs.ex_mem.alu_result;
        tempRegs.mem_wb.rd = pipeRegs.ex_mem.rd;
        tempRegs.mem_wb.ctrl = pipeRegs.ex_mem.ctrl;

        if (pipeRegs.ex_mem.ctrl.memRead) {
            tempRegs.mem_wb.mem_data = dataMemory[pipeRegs.ex_mem.alu_result / 4]; // Word-addressable
        } else if (pipeRegs.ex_mem.ctrl.memWrite) {
            dataMemory[pipeRegs.ex_mem.alu_result / 4] = pipeRegs.ex_mem.rs2;
        }
        pc_src = pipeRegs.ex_mem.ctrl.branch && pipeRegs.ex_mem.is_zero;
        tempRegs.mem_wb.valid = true;
    }

    // Write Back
    void writeBack(PipelineRegisters& pipeRegs, PipelineRegisters& tempRegs) {
        if (!pipeRegs.mem_wb.valid) {
            return; // Nothing to write back, no need to update tempRegs.mem_wb
        }

        if (pipeRegs.mem_wb.ctrl.regWrite) {
            uint32_t writeData = (pipeRegs.mem_wb.ctrl.memToReg) ? pipeRegs.mem_wb.mem_data : pipeRegs.mem_wb.alu_result;
            if (pipeRegs.mem_wb.rd != 0) { // x0 is hardwired to 0
                registers[pipeRegs.mem_wb.rd] = writeData;
            }
        }
    }

    // Update pipeline registers from temporary registers
    void updatePipelineRegisters(PipelineRegisters& tempRegs) {
        pipeRegs.if_id = tempRegs.if_id;
        pipeRegs.id_ex = tempRegs.id_ex;
        pipeRegs.ex_mem = tempRegs.ex_mem;
        pipeRegs.mem_wb = tempRegs.mem_wb;
    }

public:
    NoForwardingProcessor(const string& filename) : registers(32, 0), dataMemory(1024, 0) {
        ifstream file(filename);
        if (!file.is_open()) {
            cerr << "Error opening file: " << filename << endl;
            exit(1);
        }
        string line;
        while (getline(file, line)) {
            stringstream ss(line);
            string addr, code, instr;
            getline(ss, addr, ':');
            getline(ss, code, ' ');
            ss >> ws; // Skip whitespace
            getline(ss, instr);
            instrMemory.push_back(stoul(code, nullptr, 16));
            instructions.push_back(instr);
        }
        file.close();
    }

    void simulate(int cycles, ostream& out) {
        vector<vector<string>> pipeline(cycles, vector<string>(instructions.size(), " "));
        PipelineRegisters tempRegs;

        for (int cycle = 0; cycle < cycles; cycle++) {
            // Check for stall condition
            is_stall = check_stall(pipeRegs);

            // Execute stages in reverse order (WB first, IF last)
            writeBack(pipeRegs, tempRegs);
            memory(pipeRegs, tempRegs);
            execute(pipeRegs, tempRegs);
            decode(pipeRegs, tempRegs, is_stall);
            fetch(pipeRegs, tempRegs, is_stall);

            // Update pipeline diagram
            if (tempRegs.if_id.valid) pipeline[cycle][tempRegs.if_id.pc / 4] = "IF";
            if (tempRegs.id_ex.valid) pipeline[cycle][tempRegs.id_ex.pc / 4] = "ID";
            if (tempRegs.ex_mem.valid) pipeline[cycle][tempRegs.ex_mem.pc / 4] = "EX";
            if (tempRegs.mem_wb.valid) pipeline[cycle][tempRegs.mem_wb.pc / 4] = "MEM";
            if (pipeRegs.mem_wb.valid) pipeline[cycle][pipeRegs.mem_wb.pc / 4] = "WB"; // Use pipeRegs for WB to reflect completed write

            // Update pipeline registers
            updatePipelineRegisters(tempRegs);

            // Check if pipeline is empty
            if (!pipeRegs.if_id.valid && !pipeRegs.id_ex.valid && !pipeRegs.ex_mem.valid && 
                !pipeRegs.mem_wb.valid && pc / 4 >= instrMemory.size()) {
                break;
            }
        }

        // Output pipeline diagram to the provided ostream
        for (int instr = 0; instr < instructions.size(); instr++) {
            out << instructions[instr];
            for (int cycle = 0; cycle < cycles; cycle++) {
                out << ";" << (pipeline[cycle][instr] == " " ? "-" : pipeline[cycle][instr]);
                if (cycle == cycles - 1 || all_of(pipeline.begin() + cycle + 1, pipeline.end(), 
                    [&instr](const vector<string>& row) { return row[instr] == " "; })) break;
            }
            out << endl;
        }
    }
};

int main(int argc, char* argv[]) {
    if (argc != 2) {
        cerr << "Usage: " << argv[0] << " <input_file>" << endl;
        return 1;
    }

    string inputFile = argv[1];
    ofstream outFile("output.txt");
    if (!outFile.is_open()) {
        cerr << "Error opening output.txt" << endl;
        return 1;
    }

    NoForwardingProcessor processor(inputFile);
    processor.simulate(20, outFile); // Simulate for 20 cycles, adjust as needed

    outFile.close();
    return 0;
}