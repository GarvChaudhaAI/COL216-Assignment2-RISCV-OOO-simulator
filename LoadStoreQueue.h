#pragma once
#include <iostream>
#include <vector>
#include <string>
#include "Basics.h"
#include "ReservationStation.h"
#include "ReorderBuffer.h"

class LoadStoreQueue {
public:
    // LSQ reservation station
    int latency;
    ReservationStation rs;
    bool has_result = false; // result flag
    bool has_exception = false; // exception flag
    int store_data = 0;
    vector<PipelineStage> stages;
    ReorderBuffer& rob;
    LoadStoreQueue(int lat, int rs_size, ReorderBuffer& rob_ref)
        : latency(lat), rs(rs_size), rob(rob_ref) {
        stages.resize(lat, PipelineStage{});
    }
    void capture(int tag, int val);
    void executeCycle(std::vector<int>& Memory);
    void flush();
    BroadcastInfo getResult();
};

void LoadStoreQueue::capture(int tag, int val){
    rs.listenBroadcast(tag,val);
}

void LoadStoreQueue::executeCycle(std::vector<int>& Memory){
    for(int i=latency-1;i>0;i--){
        stages[i]=stages[i-1];
    }
    stages[0]=PipelineStage{};
    int oldest_ready_rs=rs.getOldestEntryIfReady();
    if(oldest_ready_rs!=-1){
        RSEntry entry=rs.getEntry(oldest_ready_rs);
        rs.deallocate(oldest_ready_rs);
        stages[0].tag=entry.dest_rob_tag;
        stages[0].opCode=entry.opCode;
        
        int addr = entry.val1+entry.imm;
        if(addr<0||addr>=Memory.size()) {
            stages[0].exception=true;
        } else {
            stages[0].addr=addr;
            if(entry.opCode==OpCode::SW){
                stages[0].val=entry.val2;
            }
        }
    }
    if(stages[latency-1].tag!=-1){
        PipelineStage& out=stages[latency-1];
        if(!out.exception && out.opCode==OpCode::LW){
            int recent_val=Memory[out.addr];
            int curr=rob.head;
            for(int k=0;k<rob.capacity;k++){
                if(curr==out.tag) break;
                if(rob.buffer[curr].valid && rob.buffer[curr].opCode == OpCode::SW 
                   && rob.buffer[curr].ready && rob.buffer[curr].addr == out.addr){
                    recent_val=rob.buffer[curr].store_val;
                }
                curr=(curr+1)%rob.size;
            }
            out.val = recent_val;
        }
        has_result=true;
        has_exception=out.exception;
    }
}



void LoadStoreQueue::flush(){
    stages.assign(latency, PipelineStage{-1,0,false});
    rs.flush();
    has_result=false;
    has_exception=false;
}

BroadcastInfo LoadStoreQueue::getResult(){
    BroadcastInfo result;
    result.rob_tag=stages[latency-1].tag;
    result.val=stages[latency-1].val;
    result.exception=stages[latency-1].exception;
    result.opCode=stages[latency-1].opCode;
    result.addr=stages[latency-1].addr;
    has_result=false;
    has_exception=false;
    return result;
}