#pragma once 
#include "Basics.h"



class ReorderBuffer{
public:
    int size;
    int head; // points to oldest entry
    int tail; // points to empty slot
    int capacity; //current how much filled
    vector<ROBEntry> buffer;
    ReorderBuffer() = default;
    ReorderBuffer(int sz) : size(sz), capacity(0), head(0), tail(0) {
        buffer.resize(sz, ROBEntry{});
    }
    bool isFull();
    int allocate(Instruction &instruction);
    ROBEntry& getEntry(int tag);
    ROBEntry commitHead();
    bool isHeadReady();
    void flush();
    void setResult(int tag,int val,bool exception);
    bool isEmpty();
    int olderStoreCount(int tag);
};

bool ReorderBuffer::isFull(){
    return capacity==size;
}
bool ReorderBuffer::isHeadReady(){
    return capacity>0 && buffer[head].valid && buffer[head].ready;
}
bool ReorderBuffer::isEmpty(){
    return capacity==0;
}
void ReorderBuffer::flush(){
    buffer.assign(size, ROBEntry{});
    head=0;
    tail=0;
    capacity=0;
}

int ReorderBuffer::allocate(Instruction &instruction){
    if(isFull()) return -1;
    ROBEntry &entry=buffer[tail];
    entry=ROBEntry{};
    entry.valid=true;
    entry.ready=false;
    entry.opCode=instruction.op;
    entry.dest_reg=instruction.dest;
    entry.imm=instruction.imm;
    entry.pc=instruction.pc;
    entry.caused_exception=false;
    int tag = tail;
    tail=(tail+1)%size;
    capacity++;
    return tag;
}

ROBEntry& ReorderBuffer::getEntry(int tag){
    return buffer[tag];
}
    
void ReorderBuffer::setResult(int tag,int val,bool exception){
    ROBEntry &entry=buffer[tag];
    entry.value=val;
    entry.caused_exception=exception;
    entry.ready=true;
}

ROBEntry ReorderBuffer::commitHead(){
    ROBEntry &entry=buffer[head];
    ROBEntry result=entry;
    entry.valid=false;
    head=(head+1)%size;
    capacity--;
    return result;
}

int ReorderBuffer::olderStoreCount(int tag){
    int count=0;
    if(capacity==0) return 0;
    int i=head;
    for(int k=0;k<capacity;k++){
        if(i==tag) break;
        if(buffer[i].valid && buffer[i].opCode==OpCode::SW) count++;
        i=(i+1)%size;
    }
    return count;
}

