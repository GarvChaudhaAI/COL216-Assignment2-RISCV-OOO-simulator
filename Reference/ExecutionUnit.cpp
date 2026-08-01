#include "ExecutionUnit.h"
#include "Basics.h"

ExecutionUnit::ExecutionUnit(UnitType name_, int latency_, int rs_sz) : name(name_), latency(latency_) {
  RS.resize(rs_sz);
}

void ExecutionUnit::capture(int tag, int val) {
  for(auto&rse : RS) {
    if(rse.valid) {
      if(rse.tag1 == tag) {rse.ready1 = true; rse.value1 = val; rse.tag1 = -1;}
      if(rse.tag2 == tag) {rse.ready2 = true; rse.value2 = val; rse.tag2 = -1;}
    }
  }
}

void ExecutionUnit::executeCycle() {
  has_result = has_exception = false;
  broadcast_tag = -1;
  freed_entry = nullptr;

  int new_entry = -1;
  int oldest_ready_entry_time = 1e9;

  auto maths = [&] (auto& rse) {
    if(name == UnitType::ADDER) {
      long long res;
      if(rse.op == OpCode::ADD || rse.op == OpCode::ADDI) {
        res = (long long)rse.value1+((rse.op == OpCode::ADDI) ? rse.imm : rse.value2);
      } else if(rse.op == OpCode::SUB) {
        res = (long long)rse.value1-rse.value2;
      } else if (rse.op == OpCode::SLT || rse.op == OpCode::SLTI) {
        res = ((rse.value1 < ((rse.op == OpCode::SLTI) ? rse.imm : rse.value2)) ? 1 : 0);
      }

      if(res > ((1ll<<31)-1) || res < -(1ll<<31)) {
        has_exception = true;
      }
      broadcast_val = res;

    } else if(name == UnitType::BRANCH) {
      if (rse.op == OpCode::BEQ) {
        broadcast_val = ((rse.value1 == rse.value2) ? 1 : 0);
      } else if (rse.op == OpCode::BNE) {
        broadcast_val = ((rse.value1 != rse.value2) ? 1 : 0);
      } else if (rse.op == OpCode::BLT) {
        broadcast_val = ((rse.value1 < rse.value2) ? 1 : 0);
      } else if (rse.op == OpCode::BLE) { 
        broadcast_val = ((rse.value1 <= rse.value2) ? 1 : 0);
      }
    } else if(name == UnitType::DIVIDER) {
      if(rse.value2) {
        if(rse.op == OpCode::DIV) {
          broadcast_val = rse.value1/rse.value2;
        } else {
          broadcast_val = (rse.value1%rse.value2);
        }
      } else {
        has_exception = true;
      }
    } else if(name == UnitType::LOGIC) {
      if(rse.op == OpCode::AND || rse.op == OpCode::ANDI) {
        broadcast_val = (rse.value1&((rse.op == OpCode::ANDI) ? rse.imm : rse.value2));
      } else if(rse.op == OpCode::OR || rse.op == OpCode::ORI) {
        broadcast_val = (rse.value1|((rse.op == OpCode::ORI) ? rse.imm : rse.value2));
      } else if(rse.op == OpCode::XOR || rse.op == OpCode::XORI) {
        broadcast_val = (rse.value1^((rse.op == OpCode::XORI) ? rse.imm : rse.value2));
      }
    } else if(name == UnitType::MULTIPLIER) {
      long long res = (1ll*rse.value1)*rse.value2;

      if(res > ((1ll<<31)-1) || res < -(1ll<<31)) {
        has_exception = true;
      }
      broadcast_val = res;
    }
  };

  for(size_t i = 0; i<RS.size(); i++) {
    auto& rse = RS[i];

    if(rse.valid && rse.ready1 && rse.ready2) {

      if(rse.cyc_comp == 0) {
        if(rse.entry_cyc < oldest_ready_entry_time) {
          new_entry = i;
          oldest_ready_entry_time = rse.entry_cyc;
        }
        continue;
      }

      rse.cyc_comp++;
      if(rse.cyc_comp == latency) {
        maths(rse);
        freed_entry = &rse;
        broadcast_tag = rse.tag;
        has_result = true;
        rse.valid = false;
      }

    }
  }

  if(new_entry != -1) {
    auto& rse = RS[new_entry];

    rse.cyc_comp++;
    if(rse.cyc_comp == latency) {
      maths(rse);
      freed_entry = &rse;
      broadcast_tag = rse.tag;
      has_result = true;
      rse.valid = false;
    }
  }
}