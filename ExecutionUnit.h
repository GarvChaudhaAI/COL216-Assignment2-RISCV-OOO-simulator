#pragma once
#include <iostream>
#include <vector>
#include <string>
#include "Basics.h"
#include "ReservationStation.h"
#include <functional>
using namespace std;



class ExecutionUnit {
public:
    // per-unit reservation station
    ExecutionUnit(UnitType t, int lat, int rs_size, function<int(int,int,bool&,OpCode)> op)
        : name(t), latency(lat), rs(rs_size), operation(op) {
        stages.resize(lat, PipelineStage{});
    }
    UnitType name;
    function<int(int,int,bool&,OpCode)> operation;
    int latency;
    ReservationStation rs;
    vector<PipelineStage> stages;
    bool has_result = false; // result flag
    bool has_exception = false; // exception flag
    BroadcastInfo getResult();
    void capture(int tag, int val);
    void executeCycle();
    void flush();
};

void ExecutionUnit::executeCycle(){
    for(int i=latency-1;i>0;i--){
        stages[i]=stages[i-1];
    }
    stages[0]=PipelineStage{};
    int oldest_ready_rs=rs.getOldestReadyEntry();
    if(oldest_ready_rs!=-1){
        RSEntry entry=rs.getEntry(oldest_ready_rs);
        rs.deallocate(oldest_ready_rs);
        bool exception = false;
        if(entry.opCode==OpCode::ADDI||entry.opCode==OpCode::SLTI||entry.opCode==OpCode::ANDI||entry.opCode==OpCode::ORI||entry.opCode==OpCode::XORI) stages[0].val=operation(entry.val1,entry.imm,exception,entry.opCode);
        else stages[0].val=operation(entry.val1,entry.val2,exception,entry.opCode);
        stages[0].tag=entry.dest_rob_tag;
        stages[0].exception=exception;
        stages[0].opCode=entry.opCode;
    }
    if(stages[latency-1].tag!=-1){
        has_result=true;
        has_exception=stages[latency-1].exception;
    }
}

void ExecutionUnit::flush(){
    stages.assign(latency, PipelineStage{-1,0,false});
    rs.flush();
    has_result=false;
    has_exception=false;
}

void ExecutionUnit::capture(int tag, int val){
    rs.listenBroadcast(tag,val);
}

BroadcastInfo ExecutionUnit::getResult(){
    BroadcastInfo result;
    result.rob_tag=stages[latency-1].tag;
    result.val=stages[latency-1].val;
    result.exception=stages[latency-1].exception;
    result.opCode=stages[latency-1].opCode;
    has_result=false;
    has_exception=false;
    return result;
}