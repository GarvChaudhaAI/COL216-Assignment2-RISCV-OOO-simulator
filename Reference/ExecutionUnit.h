#pragma once
#include <iostream>
#include <vector>
#include <string>
#include "Basics.h"

class ExecutionUnit {
public:
    // per-unit reservation station
    UnitType name;
    int latency;
    
    bool has_result = false; // result flag
    int broadcast_tag = -1;
    int broadcast_val = 0;
    bool has_exception = false; // exception flag

    RSEntry* freed_entry = nullptr;

    std::vector<RSEntry> RS; 
    
    ExecutionUnit(UnitType name_, int latency_, int rs_sz);
    void capture(int tag, int val);
    void executeCycle();
};