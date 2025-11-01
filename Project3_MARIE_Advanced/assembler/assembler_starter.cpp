// CSIS 3740 – Project 3 (Advanced): Minimal MARIE Assembler (Starter)
// Goal: Students complete encoding in pass2() for all required mnemonics.
// Build: g++ -std=c++17 -O2 assembler/assembler_starter.cpp -o marie_asm
// Run:   ./marie_asm examples/loop.asm > examples/loop.txt

#include <bits/stdc++.h>
using namespace std;

// Supported baseline mnemonics: LOAD, STORE, ADD, SUBT, INPUT, OUTPUT, HALT, JUMP, SKIPCOND
// Extra (choose ONE and implement in both assembler and simulator): CLEAR/ADDI/JUMPI
// Labels end with ':'; DEC defines constants:  NAME, DEC 5
// Address field is 12 bits. Output is 16-bit hex words, one per line. '@ADDR' for ORG emitted automatically at start.

struct AsmLine { string label, op, arg, raw; int lineno; };

static string trim(const string& s){
    size_t i=0,j=s.size();
    while(i<j && isspace((unsigned char)s[i])) i++;
    while(j>i && isspace((unsigned char)s[j-1])) j--;
    return s.substr(i,j-i);
}

vector<AsmLine> tokenize(istream& in){
    vector<AsmLine> v; string line; int ln=0;
    while(getline(in,line)){
        ln++;
        auto p=line.find_first_of(";#"); if(p!=string::npos) line=line.substr(0,p);
        line=trim(line); if(line.empty()) continue;
        AsmLine a; a.raw=line; a.lineno=ln;
        // label?
        if(line.find(':')!=string::npos){
            auto pos=line.find(':');
            a.label=trim(line.substr(0,pos)); line=line.substr(pos+1);
        }
        stringstream ss(line);
        ss>>a.op; string rest; getline(ss, rest); a.arg=trim(rest);
        // support "NAME, DEC 5"
        if(a.op.empty() && !a.label.empty()){ // label-only line
            // leave op empty
        }
        v.push_back(a);
    }
    return v;
}

struct Assembler {
    unordered_map<string,uint16_t> sym;
    vector<AsmLine> IR;
    uint16_t loc=0;

    bool pass1(){
        loc=0;
        for(auto& a: IR){
            if(!a.label.empty()){
                if(sym.count(a.label)){ cerr<<"Duplicate label: "<<a.label<<"\n"; return false; }
                sym[a.label]=loc;
            }
            if(a.op=="DEC"){
                loc += 1;
            }else{
                loc += 1; // each instruction/data occupies one word
            }
        }
        return true;
    }

    static uint16_t addr12(uint16_t x){ return x & 0x0FFF; }
    static uint16_t op4(uint16_t x){ return (x & 0xF) << 12; }

    bool pass2(ostream& out){
        uint16_t pc=0;
        for(auto& a: IR){
            uint16_t word=0;
            string op=a.op;
            // handle empty op with only label -> treat as NOP (0x0000) or error
            if(op.empty()){ word=0x0000; out<<uppercase<<hex<<setw(4)<<setfill('0')<<word<<"\n"; pc++; continue; }

            // data
            if(op=="DEC"){
                int val = stoi(a.arg); // allow negative
                word = static_cast<uint16_t>(val);
                out<<uppercase<<hex<<setw(4)<<setfill('0')<<word<<"\n"; pc++; continue;
            }

            // resolve address if arg is a symbol or hex number
            auto resolve = [&](const string& s)->uint16_t{
                if(s.empty()) return 0;
                if(sym.count(s)) return sym[s];
                // hex like 0x00AB or plain decimal
                try{
                    if(s.size()>2 && (s[0]=='0') && (s[1]=='x' || s[1]=='X'))
                        return static_cast<uint16_t>(stoul(s,nullptr,16));
                    if(all_of(s.begin(), s.end(), ::isxdigit) && !isdigit(s[0])) return 0; // conservative
                    // allow plain hex without 0x
                    if(all_of(s.begin(), s.end(), ::isxdigit)) return static_cast<uint16_t>(stoul(s,nullptr,16));
                    return static_cast<uint16_t>(stoul(s,nullptr,10));
                }catch(...){
                    cerr<<"Cannot resolve address: '"<<s<<"' (line "<<a.lineno<<")\n"; return 0;
                }
            };

            // map opcodes
            auto A = [&](uint16_t opc, const string& arg){ return op4(opc) | addr12(resolve(arg)); };

            if(op=="LOAD")   word = A(0x1, a.arg);
            else if(op=="STORE")  word = A(0x2, a.arg);
            else if(op=="ADD")    word = A(0x3, a.arg);
            else if(op=="SUBT")   word = A(0x4, a.arg);
            else if(op=="INPUT")  word = A(0x5, "0");
            else if(op=="OUTPUT") word = A(0x6, "0");
            else if(op=="HALT")   word = A(0x7, "0");
            else if(op=="JUMP")   word = A(0x9, a.arg);
            else if(op=="SKIPCOND"){
                // TODO (Phase A): encode condition from arg tokens to bits 11..9
                // Accept forms:
                //   SKIPCOND LT     -> 0x8 000
                //   SKIPCOND ZE     -> 0x8 400
                //   SKIPCOND GT     -> 0x8 800
                // or numeric forms: SKIPCOND 0 / 400 / 800
                // ---- YOUR CODE HERE ----
                word = A(0x8, "0"); // placeholder
            }
            else if(op=="CLEAR"){ // optional extra
                word = A(0xB, "0"); // implement in simulator too
            }
            else if(op=="ADDI"){  // optional extra
                word = A(0xC, a.arg);
            }
            else if(op=="JUMPI"){ // optional extra
                word = A(0xD, a.arg);
            }
            else {
                cerr<<"Unknown opcode '"<<op<<"' at line "<<a.lineno<<"\n";
            }

            out<<uppercase<<hex<<setw(4)<<setfill('0')<<word<<"\n";
            pc++;
        }
        return true;
    }
};

int main(int argc, char** argv){
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    if(argc<2){ cerr<<"Usage: "<<argv[0]<<" program.asm\n"; return 1; }
    ifstream fin(argv[1]); if(!fin){ cerr<<"Cannot open "<<argv[1]<<"\n"; return 1; }
    auto toks = tokenize(fin);
    Assembler as; as.IR = std::move(toks);
    if(!as.pass1()) return 1;
    if(!as.pass2(cout)) return 1;
    return 0;
}
