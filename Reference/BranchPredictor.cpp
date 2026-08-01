#include "BranchPredictor.h"
#include <cassert>


int BranchPredictor::predict(int current_pc, int imm, OpCode op) {

  if(op == OpCode::BEQ || op == OpCode::BLE || op == OpCode::BLT || op == OpCode::BNE) {
    if (state.find(current_pc) == state.end()) {
      state[current_pc]= 0; // default state
    }

    if (state[current_pc] == 0 || state[current_pc] == 1) {
      return current_pc + imm; // predict taken
    }
    return current_pc + 1; // else predict not taken

  } else if(op == OpCode::J) {
    return current_pc + imm;
  } else {
    return current_pc+1;
  }
}

void BranchPredictor::update(int pc, int actual_target, bool taken, bool was_correct) {
  total_branches++;
  if (was_correct) {
    correct_predictions++;
    if (state[pc] <= 1) { // ie we predicted taken and it was correct -> move closer to 0
      assert(taken);
      state[pc] = std::max(0, state[pc]-1);
    } else {
      assert(!taken);
      state[pc] = std::min(3,state[pc]+1);
    }
  } else {
    if (state[pc] <= 1) {
      assert(!taken);
      state[pc]++;
    } else {
      assert(taken);
      state[pc]--;
    }
  }
}