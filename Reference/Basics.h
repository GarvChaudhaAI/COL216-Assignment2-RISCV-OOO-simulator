#pragma once
#include <string>

enum class OpCode { ADD, SUB, ADDI, MUL, DIV, REM, LW, SW, BEQ, BNE, BLT, BLE, J, SLT, SLTI, AND, OR, XOR, ANDI, ORI, XORI };
enum class UnitType { ADDER, MULTIPLIER, DIVIDER, LOADSTORE, BRANCH, LOGIC };

struct Instruction {
    OpCode op;
    int dest = -1;
    int src1 = -1;
    int src2 = -1;
    int imm = 0;
    int pc = 0;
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

struct ROBEntry {
    // valid bit, ready bit, architectural register ID
    // other fields as required

    // using fields as in slide "precise_exceptions" pg 20 :)
    bool valid_bit = false; // something waiting in that row
    bool ready_bit = false; // ready for commit

    int dest_reg_id = -1;
    int dest_reg_value = 0;
    
    //memory_ops
    int store_addr = -1; 
    int store_data = 0;

    //branch_ops
    int pred_pc = 0;
    int imm = 0;
    bool taken = true;

    bool exception = false;
    int pc = 0;
    OpCode op;
};

struct RSEntry {
    // value, tag, ready ... for both operands
    // other fields as required

    bool valid = false;

    //operand1   
    int value1 = 0;
    int tag1 = -1;
    int ready1 = false;
    
    //operand2
    int value2 = 0;
    int tag2 = -1;
    int ready2 = false;

    int imm = 0;

    int tag = -1; //index in rob, for broadcasting

    int cyc_comp = 0;
    int entry_cyc = 0;
    OpCode op;
};