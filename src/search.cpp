#include "santa/search.hpp"
#include <algorithm>
#include <limits>
namespace santa {
std::vector<Candidate> enumerate_one_step(const Puzzle& p,
    const std::vector<Value>& r,const SearchConfig& cfg) {
    std::vector<Candidate> out;
    const char ops[]={'+','-','*','/'};
    for(int i=0;i<(int)r.size();++i) for(int j=0;j<(int)r.size();++j) {
        for(char op:ops) {
            Value v=0; bool ok=false;
            if(op=='+' && r[i]<=UINT64_MAX-r[j]) { v=r[i]+r[j]; ok=true; }
            if(op=='-' && r[i]>r[j]) { v=r[i]-r[j]; ok=true; }
            if(op=='*' && (!r[i] || r[j]<=UINT64_MAX/r[i])) { v=r[i]*r[j]; ok=true; }
            if(op=='/' && r[j] && r[i]%r[j]==0) { v=r[i]/r[j]; ok=true; }
            if(!ok||!v||v>p.value_limit) continue;
            for(int d=0;d<p.registers;++d) {
                out.push_back({Instruction{op,i,j,d},v,-1});
                if(out.size()>=cfg.max_candidates_per_puzzle) return out;
            }
        }
    }
    return out;
}
}
