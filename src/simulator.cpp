#include "santa/simulator.hpp"
#include <algorithm>
#include <unordered_set>
#include <unordered_map>

namespace santa {
static bool calculate(char op, Value a, Value b, Value limit, Value& out) {
    switch(op) {
      case '+': if(a>UINT64_MAX-b) return false; out=a+b; break;
      case '-': if(a<=b) return false; out=a-b; break;
      case '*': if(a && b>UINT64_MAX/a) return false; out=a*b; break;
      case '/': if(!b || a%b) return false; out=a/b; break;
      default: return false;
    }
    return out>0 && out<=limit;
}
Simulation simulate(const Puzzle& p,const Program& program) {
    Simulation s; s.target_count=p.targets.size();
    if(p.starts.size()>static_cast<std::size_t>(p.registers)) { s.error="Too many starting registers"; return s; }
    std::vector<Value> regs(p.registers,0);
    std::vector<bool> defined(p.registers,false);
    std::unordered_set<Value> targets(p.targets.begin(),p.targets.end()), covered;
    for(std::size_t i=0;i<p.starts.size();++i) {
        regs[i]=p.starts[i]; defined[i]=true; s.peak=std::max(s.peak,regs[i]);
        if(targets.count(regs[i])) covered.insert(regs[i]);
    }
    for(std::size_t step=0;step<program.size();++step) {
        const auto& x=program[step];
        if(x.i<0||x.j<0||x.d<0||x.i>=p.registers||x.j>=p.registers||x.d>=p.registers) {
            s.error="Invalid register at step "+std::to_string(step); return s;
        }
        if(!defined[x.i]||!defined[x.j]) { s.error="Undefined source at step "+std::to_string(step); return s; }
        Value result=0;
        if(!calculate(x.op,regs[x.i],regs[x.j],p.value_limit,result)) {
            s.error="Illegal arithmetic/value limit at step "+std::to_string(step); return s;
        }
        regs[x.d]=result; defined[x.d]=true; ++s.executed;
        s.peak=std::max(s.peak,result);
        if(targets.count(result)) covered.insert(result);
    }
    s.covered=covered.size();
    s.valid=(covered.size()==targets.size());
    if(!s.valid) s.error="Missing targets";
    return s;
}
PruneResult dependency_prune(const Puzzle& p,const Program& program) {
    PruneResult out{program,false,false};
    const int n=p.registers;
    if(n<=0 || p.starts.size()>static_cast<std::size_t>(n)) return out;
    std::vector<Value> regs(n,0);
    std::vector<int> version(n,-1);
    std::vector<bool> defined(n,false);
    for(std::size_t i=0;i<p.starts.size();++i) { regs[i]=p.starts[i]; version[i]=-int(i)-2; defined[i]=true; }
    std::unordered_set<Value> targets(p.targets.begin(),p.targets.end());
    std::unordered_map<Value,int> producer;
    for(auto v:regs) if(targets.count(v)) producer[v]=-1;
    std::vector<std::pair<int,int>> deps;
    Program norm;
    for(std::size_t step=0;step<program.size();++step) {
        auto x=program[step];
        if(x.i<0||x.j<0||x.d<0||x.i>=n||x.j>=n||x.d>=n||!defined[x.i]||!defined[x.j]) return out;
        Value result=0;
        if(!calculate(x.op,regs[x.i],regs[x.j],p.value_limit,result)) return out;
        deps.emplace_back(version[x.i],version[x.j]);
        regs[x.d]=result; defined[x.d]=true; version[x.d]=int(step);
        norm.push_back(x);
        if(targets.count(result) && !producer.count(result)) producer[result]=int(step);
    }
    if(producer.size()!=targets.size()) return out;
    std::vector<int> stack;
    for(auto& kv:producer) if(kv.second>=0) stack.push_back(kv.second);
    std::vector<bool> keep(norm.size(),false);
    while(!stack.empty()) {
        int k=stack.back(); stack.pop_back();
        if(k<0||keep[k]) continue;
        keep[k]=true;
        auto [a,b]=deps[k];
        if(a>=0) stack.push_back(a);
        if(b>=0) stack.push_back(b);
    }
    Program candidate;
    for(std::size_t i=0;i<norm.size();++i) if(keep[i]) candidate.push_back(norm[i]);
    auto check=simulate(p,candidate);
    if(check.valid && candidate.size()<=program.size()) {
        out.program=std::move(candidate); out.changed=out.program.size()<program.size(); out.valid=true;
    }
    return out;
}
}
