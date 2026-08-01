#pragma once
#include <iostream>
#include <vector>
#include <string>
#include "Basics.h"

class LoadStoreQueue {
public:
    // LSQ reservation station
    int latency;
    
    bool has_result = false; // result flag
    OpCode ready_op;
    int broadcast_tag = -1;
    int store_addr = -1;
    int broadcast_val = 0;
    bool has_exception = false; // exception flag

    std::vector<RSEntry> LSQ;
    LoadStoreQueue(int latency, int size, std::vector<ROBEntry>& ROB_, int& rob_top_, int& rob_sz_);
    int top = 0;
    int bottom = 0;
    int size = 0;

    std::vector<ROBEntry>& ROB;
    int& rob_top;
    int& rob_sz;
    
    void capture(int tag, int val);
    void executeCycle(std::vector<int>& Memory);
};