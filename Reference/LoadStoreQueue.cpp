#include "LoadStoreQueue.h"
#include "Basics.h"

LoadStoreQueue::LoadStoreQueue(int lat, int size, std::vector<ROBEntry>& ROB_, int& rob_top_, int& rob_sz_) : latency(lat), ROB(ROB_), rob_top(rob_top_), rob_sz(rob_sz_) {
  LSQ.resize(size);
}

void LoadStoreQueue::capture(int tag, int val) {
  if(tag == -1) {return;}

  for(auto&rse: LSQ) {
    if(rse.valid) {
      if(rse.tag1 == tag) {rse.ready1 = true; rse.value1 = val; rse.tag1 = -1;}
      if(rse.tag2 == tag) {rse.ready2 = true; rse.value2 = val; rse.tag2 = -1;}
    }
  }
}

void LoadStoreQueue::executeCycle(std::vector<int>& Memory) {
  has_result = has_exception = false;
  broadcast_tag = -1;
  store_addr = -1;

  if (size) {    
    int curr = top;
    int left = size;
    while (left--) {
      auto& rse = LSQ[curr];

      if (rse.cyc_comp > 0) {
        if (rse.cyc_comp < latency) {
          rse.cyc_comp++;
        }
      } else if (rse.ready1 && rse.ready2) {
        rse.cyc_comp = 1;
        break;
      } else {
        break;
      }

      curr++;
      curr %= LSQ.size();
    }

    auto &oldest_instr = LSQ[top];

    if (oldest_instr.cyc_comp == latency) {
      int address = oldest_instr.value1 + oldest_instr.imm;
      has_result = true;
      ready_op = OpCode::LW;
      broadcast_tag = oldest_instr.tag;

      if (address < 0 || address >= Memory.size()) {
        has_exception = 1;
      } else {
        if (oldest_instr.op == OpCode::LW) {
          ready_op = OpCode::LW;
          int recent_val = Memory[address];

          // check ROB for pending stores to this address and hence update the most recent value at that Memory address
          int curr = rob_top;
          for (int i = 0; i < rob_sz; i++) {
            if (curr == oldest_instr.tag) {
              break;
            }
            if (ROB[curr].op == OpCode::SW && ROB[curr].ready_bit && ROB[curr].store_addr == address) {
              recent_val = ROB[curr].store_data;
            }
            curr = (curr + 1) % ROB.size();
          }

          broadcast_val = recent_val;
        } else if(oldest_instr.op == OpCode::SW) {
          ready_op = OpCode::SW;
          store_addr = address;
          broadcast_val = oldest_instr.value2;
        }
      }

      top = (top + 1) % LSQ.size();
      size--;
      oldest_instr.valid=false;
    }
  }
}