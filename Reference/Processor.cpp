#include "Processor.h"
#include "Basics.h"
#include <string>

Processor::Processor(ProcessorConfig& config) {
  pc = 0;
  clock_cycle = 0;
  fetched = false;
  flushed = false;
  top = bottom = size = 0;
  ARF.resize(config.num_regs, 0);
  Memory.resize(config.mem_size);

  RAT.resize(config.num_regs, -1);
  ROB.resize(config.rob_size);

  // Instantiate Hardware Units
  // Adder
  ExecutionUnit adder(UnitType::ADDER, config.add_lat, config.adder_rs_size);
  units.emplace_back(adder);
  
  // Multiplier
  ExecutionUnit multiplier(UnitType::MULTIPLIER, config.mul_lat, config.mult_rs_size);
  units.emplace_back(multiplier);
  
  // Divider
  ExecutionUnit divider(UnitType::DIVIDER, config.div_lat, config.div_rs_size);
  units.emplace_back(divider);
  
  // Branch Computation
  ExecutionUnit branch_computation(UnitType::BRANCH, config.add_lat, config.br_rs_size); //LATENCY?
  units.emplace_back(branch_computation);

  // Bitwise Logic
  ExecutionUnit bitwise_logic(UnitType::LOGIC, config.logic_lat, config.logic_rs_size);
  units.emplace_back(bitwise_logic);

  // Load-Store Unit
  lsq = new LoadStoreQueue(config.mem_lat, config.lsq_rs_size, ROB, top, size);
}

Processor::~Processor() {
  delete lsq;
}

void Processor::loadProgram(const std::string& filename) {
  std::ifstream file(filename);
  if (!file.is_open()) {
    throw std::runtime_error("File not found!");
  }

  std::string line;
  int curr_mem_idx = 0; 
  int curr_pc = 0;

  while (std::getline(file, line)) {
    if (line.empty()) continue;

    if (line[0] == '.') {
      // replace everything by spaces
      std::replace(line.begin(), line.end(), ':', ' '); 
      std::stringstream cin(line);
      std::string mem_label;
      cin >> mem_label;
      int val;
      while (cin >> val) {
        Memory[curr_mem_idx] = val;
        curr_mem_idx++;
      }
    } else {
      // replace everything by spaces
      std::replace(line.begin(), line.end(), ',', ' ');
      std::replace(line.begin(), line.end(), '(', ' ');
      std::replace(line.begin(), line.end(), ')', ' ');
      std::stringstream cin(line);
      std::string op_name;
      cin >> op_name;

      Instruction instr;
      instr.pc = curr_pc;
          
      //  default values
      instr.dest = -1;
      instr.src1 = -1;
      instr.src2 = -1;
      instr.imm = 0;

      if (op_name == "add") { instr.op = OpCode::ADD; }
      else if (op_name == "sub") { instr.op = OpCode::SUB; }
      else if (op_name == "addi") { instr.op = OpCode::ADDI; }
      else if (op_name == "mul") { instr.op = OpCode::MUL; }
      else if (op_name == "div") { instr.op = OpCode::DIV; }
      else if (op_name == "rem") { instr.op = OpCode::REM; }
      else if (op_name == "slt") { instr.op = OpCode::SLT; }
      else if (op_name == "slti") { instr.op = OpCode::SLTI; }
      else if (op_name == "and") { instr.op = OpCode::AND; }
      else if (op_name == "or") { instr.op = OpCode::OR; }
      else if (op_name == "xor") { instr.op = OpCode::XOR; }
      else if (op_name == "andi") { instr.op = OpCode::ANDI; }
      else if (op_name == "ori") { instr.op = OpCode::ORI; }
      else if (op_name == "xori") { instr.op = OpCode::XORI; }
      else if (op_name == "lw") { instr.op = OpCode::LW; }
      else if (op_name == "sw") { instr.op = OpCode::SW; }
      else if (op_name == "beq") { instr.op = OpCode::BEQ; }
      else if (op_name == "bne") { instr.op = OpCode::BNE; }
      else if (op_name == "blt") { instr.op = OpCode::BLT; }
      else if (op_name == "ble") { instr.op = OpCode::BLE; }
      else if (op_name == "j") { instr.op = OpCode::J; }

      // extract arguments based on the instruction format
      std::string arg1, arg2, arg3;

      if (instr.op == OpCode::ADD || instr.op == OpCode::SUB || instr.op == OpCode::MUL || instr.op == OpCode::DIV || 
          instr.op == OpCode::REM || instr.op == OpCode::SLT || instr.op == OpCode::AND || instr.op == OpCode::OR || 
          instr.op == OpCode::XOR) {
        cin >> arg1 >> arg2 >> arg3;
        instr.dest = std::stoi(arg1.substr(1)); // drops the 'x', converts to int
        instr.src1 = std::stoi(arg2.substr(1));
        instr.src2 = std::stoi(arg3.substr(1));
      } else if (instr.op == OpCode::ADDI || instr.op == OpCode::SLTI || instr.op == OpCode::ANDI || instr.op == OpCode::ORI || instr.op == OpCode::XORI) {
        cin >> arg1 >> arg2 >> arg3;
        instr.dest = std::stoi(arg1.substr(1));
        instr.src1 = std::stoi(arg2.substr(1));
        instr.imm = std::stoi(arg3);
      } else if (instr.op == OpCode::BEQ || instr.op == OpCode::BNE || instr.op == OpCode::BLT || instr.op == OpCode::BLE) {
        cin >> arg1 >> arg2 >> arg3;
        instr.src1 = std::stoi(arg1.substr(1));
        instr.src2 = std::stoi(arg2.substr(1));
        instr.imm = std::stoi(arg3);
      } else if (instr.op == OpCode::LW) {
          cin >> arg1 >> arg2 >> arg3;
          instr.dest = std::stoi(arg1.substr(1));
          instr.imm = std::stoi(arg2);            // offset
          instr.src1 = std::stoi(arg3.substr(1)); // base register
      } else if (instr.op == OpCode::SW) {
        cin >> arg1 >> arg2 >> arg3;
        instr.src2 = std::stoi(arg1.substr(1)); // register containing value to store
        instr.imm = std::stoi(arg2);            // offset
        instr.src1 = std::stoi(arg3.substr(1)); // base register
      } else if (instr.op == OpCode::J) {
        cin >> arg1;
        instr.imm = std::stoi(arg1);
      }

      inst_memory.push_back(instr);
      curr_pc++;
    }
  }
}

void Processor::flush() {
  for(auto&u : units) {
    for(auto&rs : u.RS) {
      rs.valid = false;
    }
  }
  
  lsq->top = lsq->bottom = lsq->size = 0;
  for(auto&rs : lsq->LSQ) {
    rs.valid = false;
  }

  top = bottom = size = 0; // clear rob
  for(auto&e : ROB) {
    e.valid_bit = false;
  }

  for(auto&r : RAT) {
    r = -1;
  }

  fetched = false;
  flushed = true;
}

void Processor::broadcastOnCDB() {
  for(auto&u : units) {
    if(u.has_result) {
      ROB[u.broadcast_tag].ready_bit = true;
      if(u.name == UnitType::BRANCH) {
        ROB[u.broadcast_tag].taken = u.broadcast_val;
      } else {
        ROB[u.broadcast_tag].dest_reg_value = u.broadcast_val;

        for(auto&v : units) {
          v.capture(u.broadcast_tag, u.broadcast_val);
        }
        lsq->capture(u.broadcast_tag, u.broadcast_val);
      }
      ROB[u.broadcast_tag].exception = u.has_exception;
    }
  }

  if(lsq->has_result) {
    ROB[lsq->broadcast_tag].ready_bit = true;
    ROB[lsq->broadcast_tag].exception = lsq->has_exception;

    if(ROB[lsq->broadcast_tag].op == OpCode::LW) {
      ROB[lsq->broadcast_tag].dest_reg_value = lsq->broadcast_val;
      for(auto&v : units) {
        v.capture(lsq->broadcast_tag, lsq->broadcast_val);
      }
      lsq->capture(lsq->broadcast_tag, lsq->broadcast_val);
    } else { // SW
      ROB[lsq->broadcast_tag].store_addr = lsq->store_addr;
      ROB[lsq->broadcast_tag].store_data = lsq->broadcast_val;
    }
  }
}

void Processor::stageFetch() {
  if(fetched || pc >= inst_memory.size()) {
    return;
  }

  fetch_decode = inst_memory[pc];
  pc = bp.predict(pc, inst_memory[pc].imm, inst_memory[pc].op);
  fetched = true;
}

void Processor::stageDecode() {
  if(!fetched || size >= ROB.size()) {
    return;
  }

  UnitType need;
  OpCode perform = fetch_decode.op;
  if(perform == OpCode::ADD || perform == OpCode::SUB || perform == OpCode::ADDI || perform == OpCode::SLT || perform == OpCode::SLTI ) {
    need = UnitType::ADDER;
  } else if(perform == OpCode::MUL) {
    need = UnitType::MULTIPLIER;
  } else if (perform == OpCode::DIV || perform == OpCode::REM) {
    need = UnitType::DIVIDER; 
  } else if ( perform == OpCode::AND || perform == OpCode::OR || perform == OpCode::XOR || perform == OpCode::ANDI || perform == OpCode::ORI || perform == OpCode::XORI) {
    need = UnitType::LOGIC;
  } else if (perform == OpCode::LW || perform == OpCode::SW) {
    need = UnitType::LOADSTORE;
  } else if (perform == OpCode::BEQ || perform == OpCode::BLE || perform == OpCode::BLT || perform == OpCode::BNE) {
    need = UnitType::BRANCH;
  } else { //J
    ROB[bottom].valid_bit = true;
    ROB[bottom].ready_bit = true; // Jumps complete instantly
    ROB[bottom].dest_reg_id = -1;
    ROB[bottom].op = OpCode::J;
    ROB[bottom].pc = fetch_decode.pc;
    ROB[bottom].exception = false;

    bottom = (bottom + 1) % ROB.size();
    size++;

    fetched = false;
    return;    
  }

  RSEntry* free_rs_entry = nullptr;
  
  if(need == UnitType::LOADSTORE) {

    if(lsq->size == lsq->LSQ.size()) {
      return;
    }

    free_rs_entry = &lsq->LSQ[lsq->bottom];
    lsq->bottom++;
    lsq->bottom %= lsq->LSQ.size();
    lsq->size++;

  } else {
    for(auto&u : units) {
      if(u.name == need) {
        for(auto&rse : u.RS) {
          if(!rse.valid && &rse != u.freed_entry ) {
            free_rs_entry = &rse;
            break;
          }
        }
        break;
      }
    }
  }

  if(free_rs_entry) {
    ROB[bottom].valid_bit = true;
    ROB[bottom].ready_bit = false;
    ROB[bottom].dest_reg_id = fetch_decode.dest;
    
    ROB[bottom].pred_pc = pc;
    ROB[bottom].imm = fetch_decode.imm;
    ROB[bottom].pc = fetch_decode.pc;
    ROB[bottom].op = fetch_decode.op;
    ROB[bottom].exception = false;


    free_rs_entry->valid = true;
    free_rs_entry->tag = bottom;
    free_rs_entry->entry_cyc = clock_cycle;
    free_rs_entry->imm = fetch_decode.imm;
    free_rs_entry->cyc_comp = 0;
    free_rs_entry->op = fetch_decode.op;

    if(fetch_decode.src1 <= 0) {
      free_rs_entry->ready1 = true;
      free_rs_entry->value1 = 0;
      free_rs_entry->tag1 = -1;
    } else if (RAT[fetch_decode.src1] == -1) {
      free_rs_entry->ready1 = true;
      free_rs_entry->value1 = ARF[fetch_decode.src1];
      free_rs_entry->tag1 = -1;
    } else {
      int rob_pos = RAT[fetch_decode.src1];
      if(ROB[rob_pos].ready_bit) {
        free_rs_entry->ready1 = true;
        free_rs_entry->value1 = ROB[rob_pos].dest_reg_value;
        free_rs_entry->tag1 = -1;
      } else {
        free_rs_entry->ready1 = false;
        free_rs_entry->tag1 = rob_pos;
      }
    }

    if(fetch_decode.src2 <= 0) {
      free_rs_entry->ready2 = true;
      free_rs_entry->value2 = 0;
      free_rs_entry->tag2 = -1;
    } else if (RAT[fetch_decode.src2] == -1) {
      free_rs_entry->ready2 = true;
      free_rs_entry->value2 = ARF[fetch_decode.src2];
      free_rs_entry->tag2 = -1;
    } else {
      int rob_pos = RAT[fetch_decode.src2];
      if(ROB[rob_pos].ready_bit) {
        free_rs_entry->ready2 = true;
        free_rs_entry->value2 = ROB[rob_pos].dest_reg_value;
        free_rs_entry->tag2 = -1;
      } else {
        free_rs_entry->ready2 = false;
        free_rs_entry->tag2 = rob_pos;
      }
    }

    if(fetch_decode.dest > 0) {
      RAT[fetch_decode.dest] = bottom; 
    }

    bottom++;
    bottom %= ROB.size();
    size++;

    fetched = false;
  }
}

void Processor::stageExecuteAndBroadcast() {
  for(auto&u : units) {
    u.executeCycle();
  }
  lsq->executeCycle(Memory);

  broadcastOnCDB();
}

void Processor::stageCommit() {
  if(size) {
    if(ROB[top].ready_bit) {
      if(ROB[top].exception) {
        exception = true;
        pc = ROB[top].pc;
        flush();
        return;
      }

      OpCode op = ROB[top].op;

      if(op == OpCode::BEQ || op == OpCode::BNE || op == OpCode::BLT || op == OpCode::BLE) {
        int taken_pc = ((ROB[top].taken) ? ROB[top].pc+ROB[top].imm : ROB[top].pc+1);

        if(taken_pc == ROB[top].pred_pc) {
          bp.update(ROB[top].pc, taken_pc, ROB[top].taken, true);
        } else {
          bp.update(ROB[top].pc, taken_pc, ROB[top].taken, false);
          pc = taken_pc;
          flush();
          return;
        }
      } else if(ROB[top].dest_reg_id > 0) {
        ARF[ROB[top].dest_reg_id] = ROB[top].dest_reg_value;
        if(RAT[ROB[top].dest_reg_id] == top) {
          RAT[ROB[top].dest_reg_id] = -1;
        }
      } else if(op == OpCode::SW) {
        Memory[ROB[top].store_addr] = ROB[top].store_data;
      }

      ROB[top].valid_bit = false;
      top++;
      top %= ROB.size();
      size--;
    }
  }
}

bool Processor::step() {
  if(size == 0 && pc >= inst_memory.size() && !fetched) {
    return false;
  }

  clock_cycle++;
  
  stageCommit();
  if(exception) {
    return false;
  }

  if(flushed) {
    flushed = false;
  } else {
    stageExecuteAndBroadcast();
    stageDecode();
    stageFetch();
  }

  return true; // return false if CPU has no more to do after this cycle
}