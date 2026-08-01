#pragma once
#include "Basics.h"
#include <iostream>
#include <vector>
#include <unordered_map>

class BranchPredictor {
    public:
    int total_branches = 0;
    int correct_predictions = 0;
    std::unordered_map<int,int> state; // state[x] stores the current counter for that instruction with program counter = x

    int predict(int current_pc, int imm, OpCode op);

    void update(int pc, int actual_target, bool taken, bool was_correct);
};