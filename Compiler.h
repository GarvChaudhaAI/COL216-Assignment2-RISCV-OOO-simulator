#pragma once
#include <string>
#include <iostream> 
#include "Basics.h"
#include <map>
#include <regex>
#include <vector>
#include <cctype>
#include <sstream>
#include <algorithm>
using namespace std;
class Compiler{
    map<string, int> label_table;
    int current_pos;
    int data_pos;
public:
    void cleanLine(string &line);
    vector<string> preprocess(vector<string> &code);
    void passOne(vector<string> &code, vector<int> & memory);
    vector<Instruction> passTwo(vector<string> &code);
    void reset(){
        label_table.clear();
        current_pos=0;
        data_pos=0;
    }
    int convertRegToInt(const string& reg){
        if(reg[0]!='x'){
            cerr<<"Error while parsing reg string:"<<reg<<endl;
            return 0;
        }
        return stoi(reg.substr(1));
    }
};
void Compiler::cleanLine(string& line){
    // Strip comments
    size_t commentPos = line.find("#");
    if(commentPos!=string::npos){
        line=line.substr(0,commentPos);
    }
    // Handle optional space between label and :
    line = regex_replace(line, regex("\\s+:"),":");
    // Make everything space separated
    replace(line.begin(), line.end(), ',', ' ');
    replace(line.begin(), line.end(), '(', ' ');
    replace(line.begin(), line.end(), ')', ' ');
    transform(line.begin(), line.end(), line.begin(), [](unsigned char c){
        return tolower(c);
    });
}
vector<string> Compiler::preprocess(vector<string> &code){
    vector<string> clean_code;
    for(auto line:code){
        cleanLine(line);
        clean_code.push_back(line);
    }
    return clean_code;
}
void Compiler::passOne(vector<string> &code,vector<int>& memory){
    int current_pos = 0;
    string token;
    for(auto line:code){
        istringstream iss(line);
        if(!(iss>>token)) continue;
        if(token[0]=='.'){
            string label = token.substr(1,token.size()-2);
            label_table[label]=data_pos;
            int val;
            while(iss>>val) memory[data_pos++]=val; // set up the memory
            continue;
        }
        if(token.back()==':'){
            string label = token.substr(0, token.size()-1);
            label_table[label]=current_pos;
            if(!(iss>>token)) continue; // if no instruction in same line continue
        }
        current_pos++;
    }
}
vector<Instruction> Compiler::passTwo(vector<string>& code){
    vector<Instruction> insts;
    current_pos=0;
    for(auto line:code){    
        Instruction inst;
        istringstream iss(line);
        string token;
        if(!(iss>>token)) continue; //handle empty line
        if(token[0]=='.') continue; // handle data directives
        if(token.back()==':'){
            if(!(iss>>token)) continue; // if no instruction on label line continue
        }
        // R Type 
        if(token=="add"||token=="sub"||token=="mul"||token=="div"||token=="rem"||token=="slt"
            ||token=="and"||token=="or"||token=="xor"){
            if(token=="add") inst.op=OpCode::ADD;
            else if(token=="sub") inst.op=OpCode::SUB;
            else if(token=="mul") inst.op=OpCode::MUL;
            else if(token=="div") inst.op=OpCode::DIV;
            else if(token=="rem") inst.op=OpCode::REM;
            else if(token=="slt") inst.op=OpCode::SLT;
            else if(token=="and") inst.op=OpCode::AND;
            else if(token=="or")  inst.op=OpCode::OR;
            else if(token=="xor") inst.op=OpCode::XOR;
            string r1,r2,r3;
            iss>>r1>>r2>>r3;
            inst.dest=convertRegToInt(r1);
            inst.src1=convertRegToInt(r2);
            inst.src2=convertRegToInt(r3);
        }
        // I Type
        else if(token=="addi"||token=="slti"||token=="andi"||token=="ori"||token=="xori"){
            if(token=="addi") inst.op=OpCode::ADDI;
            else if(token=="slti") inst.op=OpCode::SLTI;
            else if(token=="andi") inst.op=OpCode::ANDI;
            else if(token=="ori")  inst.op=OpCode::ORI;
            else if(token=="xori") inst.op=OpCode::XORI;
            string r1,r2,imm;
            iss>>r1>>r2>>imm;
            inst.dest=convertRegToInt(r1);
            inst.src1=convertRegToInt(r2);
            inst.imm =stoi(imm);
        }
        // Branch
        else if(token=="beq"||token=="bne"||token=="blt"||token=="ble"||token=="j"){
            if(token=="j"){
                string label;
                iss>>label;
                inst.op=OpCode::J;
                if(isdigit(label[0])||label[0]=='-'){
                    inst.imm=stoi(label);
                }else{
                    if(!label_table.count(label)){
                        cerr<<"Jump to undefined label:"<<label<<endl;
                    }
                    inst.imm=label_table[label]-current_pos;
                }
                current_pos++;
                insts.push_back(inst);
                continue;

            }
            else if(token=="beq") inst.op=OpCode::BEQ;
            else if(token=="bne") inst.op=OpCode::BNE;
            else if(token=="blt") inst.op=OpCode::BLT;
            else if(token=="ble") inst.op=OpCode::BLE;
            string r1,r2,label;
            iss>>r1>>r2>>label;
            inst.src1=convertRegToInt(r1);
            inst.src2=convertRegToInt(r2);
            if(isdigit(label[0])||label[0]=='-'){
                inst.imm=stoi(label);
            }else{
                if(!label_table.count(label)){
                    cerr<<"Jump to undefined label:"<<label<<endl;
                }
                inst.imm=label_table[label]-current_pos;
            }
        }
        else if(token=="lw"||token=="sw"){
            if(token=="lw") inst.op=OpCode::LW;
            else if(token=="sw") inst.op=OpCode::SW;
            string r1, label, r2;
            iss>>r1>>label>>r2;
            inst.dest=convertRegToInt(r1);
            if(isdigit(label[0])||label[0]=='-'){
                inst.imm=stoi(label);
            }else{
                if(!label_table.count(label)){
                    cerr<<"Undefined label:"<<label<<endl;
                }
                inst.imm=label_table[label];
            }
            if(!r2.empty() && r2[0]=='x') inst.src1=convertRegToInt(r2);
            else inst.src1=0;
        }
        else{
            cerr<<"Undefined token:"<<token<<endl;
        }
        current_pos++;
        insts.push_back(inst);
    }
    return insts;
}
