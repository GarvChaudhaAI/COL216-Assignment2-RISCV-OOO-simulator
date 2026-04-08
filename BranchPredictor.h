#pragma once
#include "Basics.h"
#include <iostream>
#include <map>

class BranchPredictor {
public:
    int total_branches = 0;
    int correct_predictions = 0;
    std::map<int,int> state;
    int predict(int current_pc, int imm, OpCode op) {
        return state[current_pc]<=1 ? current_pc+imm : current_pc+1;
    }
    void update(int pc, int actual_target, bool taken, bool was_correct) {
        total_branches++;
        if (was_correct) {
            correct_predictions++;
        }
        if(taken){
            state[pc]=std::max(0,state[pc]-1);
        }else{
            state[pc]=std::min(3,state[pc]+1);
        }
    }
};