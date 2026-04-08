#pragma once
#include <string>
#include <climits>

enum class OpCode { ADD, SUB, ADDI, MUL, DIV, REM, LW, SW, BEQ, BNE, BLT, BLE, J, SLT, SLTI, AND, OR, XOR, ANDI, ORI, XORI };
enum class UnitType { ADDER, MULTIPLIER, DIVIDER, LOADSTORE, BRANCH, LOGIC };

struct Instruction{
    OpCode op=OpCode::ADD;
    int dest =-1;
    int src1 =-1;
    int src2 =-1;
    int imm  =0;
    int pc   =-1;
    Instruction()=default;
};

struct ProcessorConfig {
    int num_regs = 32;
    int rob_size = 64;
    int mem_size = 1024;

    int logic_lat = 1;
    int add_lat = 2;
    int mul_lat = 4;
    int div_lat = 5;
    int mem_lat = 4;

    int logic_rs_size = 4;
    int adder_rs_size = 4;
    int mult_rs_size = 2;
    int div_rs_size = 2;
    int br_rs_size = 2;
    int lsq_rs_size = 32;
};

struct ROBEntry{
    bool valid=false;
    bool ready=false;
    OpCode opCode=OpCode::ADD;
    int dest_reg=-1;
    int value=0; //Result
    int predicted_target=0;
    int addr=0;
    int store_val=0;
    int imm=0;
    int pc=-1;
    long long issue_cyc=0; // to know which instruction caused exception
    bool caused_exception=false;
};

struct RSEntry
{
    bool entry_valid=false;
    OpCode opCode=OpCode::ADD;
    int dest_rob_tag=-1;
    bool valid1=false, valid2=false;
    int tag1=-1, tag2=-1; //both are rob tags
    int val1=0, val2=0;
    int imm=0;
    int pc=-1;
    long long issue_cyc=0;
};

struct BroadcastInfo{
    int rob_tag=-1;
    int val=0;
    bool exception=false;
    OpCode opCode=OpCode::ADD;
    int addr=0;
};

struct PipelineStage{
    int tag=-1;
    int val=0;
    bool exception=false;
    OpCode opCode=OpCode::ADD;
    int addr=0;
};

int getUnitIndex(OpCode op){
    switch(op){
        case OpCode::ADD: case OpCode::ADDI: case OpCode::SUB: case OpCode::SLT: case OpCode::SLTI: return 0;
        case OpCode::MUL: return 1;
        case OpCode::DIV: case OpCode::REM: return 2;
        case OpCode::LW: case OpCode::SW: return -1;
        case OpCode::BEQ: case OpCode::BNE: case OpCode::BLT: case OpCode::BLE: return 3;
        case OpCode::AND: case OpCode::OR: case OpCode::XOR: case OpCode::ANDI: case OpCode::ORI: case OpCode::XORI: return 4;
        default: return -1;
    }
}