#pragma once
#include "Basics.h"


class ReservationStation{
public:
    int id;
    int size;
    int capacity;
    int free_loc;
    std::vector<RSEntry> entries;
    ReservationStation(int sz) : size(sz), capacity(0), free_loc(0) {
        entries.resize(sz, RSEntry{});
    }
    bool isFull();
    int allocate(RSEntry& entry);
    int getOldestReadyEntry();
    int getOldestEntryIfReady();
    RSEntry getEntry(int index);
    void deallocate(int index);
    void listenBroadcast(int rob_tag,int val);
    void flush();
};

bool ReservationStation::isFull(){
    return capacity==size;
}

int ReservationStation::allocate(RSEntry& entry){
    if(isFull()) return -1;
    for(int i=0;i<size;i++){
        if(!entries[i].entry_valid) {
            entries[i]=entry;
            capacity++;
            return i;
        }
    }
    return -1;
}

int ReservationStation::getOldestReadyEntry(){
    int index=-1;
    long long min_pc =1e18; 
    for(int i=0;i<size;i++){
        if(entries[i].entry_valid && entries[i].valid1 && entries[i].valid2){
            if(entries[i].issue_cyc<min_pc){
                min_pc=entries[i].issue_cyc;
                index=i;
            }
        }
    }
    return index;
}

int ReservationStation::getOldestEntryIfReady(){
    int index=-1;
    long long min_pc =1e18; 
    for(int i=0;i<size;i++){
        if(entries[i].entry_valid && entries[i].issue_cyc<min_pc){
            min_pc=entries[i].issue_cyc;
            index=i;
        }
    }
    if(index==-1) return -1;
    return (entries[index].valid1 && entries[index].valid2) ? index : -1;
}

void ReservationStation::deallocate(int index){
    if(index< 0||index>=size) return;
    if(entries[index].entry_valid){
        entries[index].entry_valid=false;
        capacity--;
    }
}

void ReservationStation::listenBroadcast(int rob_tag,int val){
    if(rob_tag<0) return;
    for(int i=0;i<size;i++){
        if(entries[i].entry_valid){
            if(!entries[i].valid1 && entries[i].tag1==rob_tag){
                entries[i].val1=val;
                entries[i].valid1=true;
            }
            if(!entries[i].valid2 && entries[i].tag2==rob_tag){
                entries[i].val2=val;
                entries[i].valid2=true;
            }
        }
    }
}

void ReservationStation::flush(){
    entries.assign(size, RSEntry{});
    free_loc=0;
    capacity=0;
}

RSEntry ReservationStation::getEntry(int index){
    return entries[index];
}





