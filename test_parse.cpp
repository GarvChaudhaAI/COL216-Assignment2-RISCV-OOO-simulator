#include "Compiler.h"
int main() {
    Compiler c;
    vector<string> code = {"lw x1, 4(x2)"};
    code = c.preprocess(code);
    auto insts = c.passTwo(code);
    for(auto i: insts) cout << i.imm << endl;
    return 0;
}
