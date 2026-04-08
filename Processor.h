#pragma once
#include <iostream>
#include <fstream>
#include <vector>
#include <iomanip>
#include "Basics.h"
#include "BranchPredictor.h"
#include "ExecutionUnit.h"
#include "LoadStoreQueue.h"
#include "Compiler.h"
#include "ReorderBuffer.h"

class Processor {
public:
    int pc;
    int clock_cycle;

    // pipeline registers

    std::vector<Instruction> inst_memory;
    std::vector<int> RAT;
    ReorderBuffer rob;
    // architectural state (do not change)
    std::vector<int> ARF; // regFile
    std::vector<int> Memory; // Memory
    bool exception = false; // exception bit

    // register alias table / reorder buffer

    std::vector<ExecutionUnit> units;
    LoadStoreQueue* lsq;
    BranchPredictor bp;
    bool stall=false;
    bool fetchValid=false;
    Instruction inst_fetch;

    Processor(ProcessorConfig& config) {
        pc = 0;
        clock_cycle = 0;
        ARF.resize(config.num_regs, 0);
        Memory.resize(config.mem_size);
        RAT.resize(config.num_regs, -1);
        rob=ReorderBuffer(config.rob_size);
        units.emplace_back(UnitType::ADDER, config.add_lat, config.adder_rs_size,
            [](int a,int b,bool& exc,OpCode op){
                long long result;
                switch(op){
                    case OpCode::ADD: case OpCode::ADDI: result=(long long)a+b; break;
                    case OpCode::SUB: result=(long long)a-b; break;
                    case OpCode::SLT: case OpCode::SLTI: return a<b?1:0;
                    default: return 0;
                }
                if(result>INT_MAX||result<INT_MIN){exc=true;return 0;}
                return (int)result;
            });
        units.emplace_back(UnitType::MULTIPLIER,config.mul_lat,config.mult_rs_size,
            [](int a,int b,bool& exc,OpCode op){
                long long result=(long long)a*b;
                if(result>INT_MAX||result<INT_MIN){exc=true;return 0;}
                return (int)result;
            });
        units.emplace_back(UnitType::DIVIDER, config.div_lat, config.div_rs_size,
            [](int a,int b,bool& exc,OpCode op){
                if(b==0){exc=true;return 0;}
                long long result;
                if(op==OpCode::DIV) result=(long long)a/b;
                else result=(long long)a%b;
                if(result>INT_MAX||result<INT_MIN){exc=true;return 0;}
                return (int)result;
            });
        units.emplace_back(UnitType::BRANCH, 1, config.br_rs_size,
            [](int a,int b,bool& exc,OpCode op){
                switch(op){
                    case OpCode::BEQ: return a==b? 1:0;
                    case OpCode::BNE: return a!=b? 1:0;
                    case OpCode::BLT: return a<b? 1:0;
                    case OpCode::BLE: return a<=b? 1:0;
                    default: return 0;
                }
            });
        units.emplace_back(UnitType::LOGIC, config.logic_lat, config.logic_rs_size,
            [](int a,int b,bool& exc,OpCode op){
                switch(op){
                    case OpCode::AND: case OpCode::ANDI: return a&b;
                    case OpCode::OR: case OpCode::ORI: return a|b;
                    case OpCode::XOR: case OpCode::XORI: return a^b;
                    default: return 0;
                }
            });
        lsq=new LoadStoreQueue(config.mem_lat,config.lsq_rs_size,rob);
    }

    void loadProgram(const std::string& filename) {
        std::ifstream file(filename);
        vector<string> code;
        string line;
        while(getline(file,line)) code.push_back(line);
        Compiler comp;
        comp.reset();
        code=comp.preprocess(code);
        for(auto c:code) cout<<c<<endl;
        comp.passOne(code,Memory);
        inst_memory=comp.passTwo(code);
    }

    void flush();

    void broadcastOnCDB(){};

    void stageFetch();

    void stageDecode();

    void stageExecuteAndBroadcast();

    void stageCommit();

    bool step() {
        clock_cycle++;
        int start_pc=pc;
        stageCommit();
        if(exception) return false;
        if(pc==start_pc){
            stageExecuteAndBroadcast();
            stageDecode();
            stageFetch();
        }
        if(rob.capacity==0 && !fetchValid && pc>=(int)inst_memory.size()) return false;
        return true;
    }

    void dumpArchitecturalState() {
        std::cout << "\n=== ARCHITECTURAL STATE (CYCLE " << clock_cycle << ") ===\n";
        for (int i = 0; i < ARF.size(); i++) {
            std::cout << "x" << i << ": " << std::setw(4) << ARF[i] << " | ";
            if ((i+1) % 8 == 0) std::cout << std::endl;
        }
        if (exception) {
            std::cout << "EXCEPTION raised by instruction " << pc + 1 << std::endl;
        }
        std::cout << "Branch Predictor Stats: " << bp.correct_predictions << "/" << bp.total_branches << " correct.\n";
    }

    void debug(){
        cout<<"=======Memory============"<<endl;
        for(int i=0;i<Memory.size();i++) cout<<Memory[i]<<" \n"[i==Memory.size()];
        cout<<endl;
        cout<<"=========Instructions======="<<endl;
        for(int i=0;i<inst_memory.size();i++){
            cout<<"Dest:"<<inst_memory[i].dest<<endl;
            cout<<"Imm:"<<inst_memory[i].imm<<endl;
            cout<<"----------"<<endl;
        }
    }
};

void Processor::stageFetch(){
    if(stall||exception) return;
    if(pc>=inst_memory.size()) return;
    inst_fetch = inst_memory[pc];
    inst_fetch.pc=pc;
    if(inst_fetch.op==OpCode::J){
        pc=pc+inst_fetch.imm;
    }else if(inst_fetch.op==OpCode::BEQ||inst_fetch.op==OpCode::BNE||inst_fetch.op==OpCode::BLT||inst_fetch.op==OpCode::BLE){
        pc=bp.predict(pc,inst_fetch.imm,inst_fetch.op);
    }else{
        pc++;
    }
    fetchValid=true;
}

void Processor::flush(){
    RAT.assign(RAT.size(),-1);
    rob.flush();
    for(auto& unit:units) unit.flush();
    lsq->flush();
    inst_fetch=Instruction();
    fetchValid=false;
    stall=false;
}

void Processor::stageDecode(){
    if(!fetchValid||exception) return;
    Instruction& inst = inst_fetch;
    if(inst.op==OpCode::J){
        if(rob.isFull()){
            stall=true;
            return;
        }
        int rob_tag=rob.allocate(inst);
        rob.setResult(rob_tag,0,false);
        fetchValid=false;
        stall=false;
        return;
    }
    bool isMemOp=(inst.op==OpCode::LW||inst.op==OpCode::SW);
    ReservationStation& rs = isMemOp? lsq->rs:units[getUnitIndex(inst.op)].rs;
    if(rob.isFull()||rs.isFull()){
        stall=true;
        return;
    }
    int rob_tag=rob.allocate(inst);
    if(inst.op==OpCode::BEQ||inst.op==OpCode::BNE||inst.op==OpCode::BLT||inst.op==OpCode::BLE){
        rob.getEntry(rob_tag).predicted_target=pc;
    }
    RSEntry rs_entry{};
    rs_entry.entry_valid=true;
    rs_entry.opCode=inst.op;
    rs_entry.dest_rob_tag=rob_tag;
    rs_entry.imm=inst.imm;
    rs_entry.pc=inst.pc;
    rs_entry.issue_cyc=clock_cycle;
    if(RAT[inst.src1]==-1){
        rs_entry.valid1=true;
        rs_entry.val1=ARF[inst.src1];
    }else{
        ROBEntry& rob_src=rob.getEntry(RAT[inst.src1]);
        if(rob_src.ready){
            rs_entry.valid1=true;
            rs_entry.val1=rob_src.value;
        }else{
            rs_entry.valid1=false;
            rs_entry.tag1=RAT[inst.src1];
        }
    }

    if(inst.src2==-1){
        rs_entry.valid2=true;
        rs_entry.val2=0;
    }else if(RAT[inst.src2]==-1){
        rs_entry.valid2=true;
        rs_entry.val2=ARF[inst.src2];
    }else{
        ROBEntry& rob_src=rob.getEntry(RAT[inst.src2]);
        if(rob_src.ready){
            rs_entry.valid2=true;
            rs_entry.val2=rob_src.value;
        }else{
            rs_entry.valid2=false;
            rs_entry.tag2=RAT[inst.src2];
        }
    }

    if(inst.op == OpCode::SW) {
        if(RAT[inst.dest]==-1) {
            rs_entry.valid2=true;
            rs_entry.val2=ARF[inst.dest];
        } else {
            ROBEntry& rob_src=rob.getEntry(RAT[inst.dest]);
            if(rob_src.ready) {
                rs_entry.valid2=true;
                rs_entry.val2=rob_src.value;
            } else {
                rs_entry.valid2=false;
                rs_entry.tag2=RAT[inst.dest];
            }
        }
    }
    rs.allocate(rs_entry);
    if(inst.dest!=-1 && inst.op!=OpCode::SW && 
       inst.op!=OpCode::BEQ && inst.op!=OpCode::BNE && 
       inst.op!=OpCode::BLT && inst.op!=OpCode::BLE){
        if(inst.dest!=0){ //x0 is always 0
            RAT[inst.dest]=rob_tag;
        }
    }
    fetchValid=false;
    stall=false;
}

void Processor::stageExecuteAndBroadcast(){
    if(exception) return;
    for(auto& unit:units) unit.executeCycle();
    lsq->executeCycle(Memory);
    vector<BroadcastInfo> results;
    for(auto& unit:units){
        if(unit.has_result){
            results.push_back(unit.getResult());
        }
    }
    if(lsq->has_result){
        BroadcastInfo info=lsq->getResult();
        if(info.opCode==OpCode::SW){
            rob.getEntry(info.rob_tag).addr=info.addr;
            rob.getEntry(info.rob_tag).store_val=info.val;
        }
        results.push_back(info);
    }
    for(auto& info:results){
        rob.setResult(info.rob_tag,info.val,info.exception);
        for(auto& unit:units) unit.capture(info.rob_tag,info.val);
        lsq->capture(info.rob_tag,info.val);
    }
}

void Processor::stageCommit(){
    if(!rob.isHeadReady()||exception) return;
    int committed_tag=rob.head;
    ROBEntry entry=rob.commitHead();
    if(entry.caused_exception){
        pc=entry.pc;
        exception=true;
        flush();
        return;
    }
    if(entry.opCode==OpCode::BEQ || entry.opCode==OpCode::BNE ||
        entry.opCode==OpCode::BLT || entry.opCode==OpCode::BLE) {
        bool taken=(entry.value==1);
        int correct_target=taken?(entry.pc+entry.imm):(entry.pc+1);
        bool was_correct=(correct_target==entry.predicted_target);
        bp.update(entry.pc,correct_target,taken,was_correct);
        if(!was_correct){
            pc=correct_target;
            flush();
            return;
        }
    }
    if(entry.dest_reg!=-1 && entry.dest_reg!=0 && RAT[entry.dest_reg]==committed_tag){
        RAT[entry.dest_reg]=-1;
    }
    if(entry.opCode==OpCode::SW){
        Memory[entry.addr]=entry.store_val;
    }
    else if(entry.dest_reg!=-1 && entry.opCode!=OpCode::BEQ && 
            entry.opCode!=OpCode::BNE && entry.opCode!=OpCode::BLT && 
            entry.opCode!=OpCode::BLE && entry.opCode!=OpCode::J) {
        if(entry.dest_reg!=0){ //x0 is always 0
            ARF[entry.dest_reg]=entry.value;
        }
    }
}