#include "santa/types.hpp"
#include "santa/csv.hpp"
#include "santa/features.hpp"
#include "santa/simulator.hpp"
#include "santa/cuda_api.hpp"
#include <nlohmann/json.hpp>
#include <filesystem>
#include <iostream>
#include <sstream>
#include <unordered_map>

using json=nlohmann::json;
namespace fs=std::filesystem;
using namespace santa;

static Value as_value(const json& x) {
    if(x.is_number_unsigned()) return x.get<std::uint64_t>();
    if(x.is_number_integer()) { auto v=x.get<std::int64_t>(); if(v<0) throw std::runtime_error("Negative puzzle value"); return (Value)v; }
    if(x.is_string()) return std::stoull(x.get<std::string>());
    throw std::runtime_error("Expected non-negative integer");
}
static std::vector<Value> parse_values(const std::string& s) {
    auto j=json::parse(s); std::vector<Value> v;
    for(auto& x:j) v.push_back(as_value(x));
    return v;
}
static std::vector<Puzzle> load_puzzles(const std::string& path) {
    auto table=read_csv(path); std::vector<Puzzle> out;
    for(auto& r:table.rows) {
        Puzzle p; p.id=r.at("id"); p.starts=parse_values(r.at("starting_values"));
        p.targets=parse_values(r.at("targets")); p.value_limit=std::stoull(r.at("value_limit"));
        p.registers=std::stoi(r.at("registers"));
        if(r.count("family")) p.family=r.at("family");
        if(r.count("design_tier")) p.design_tier=r.at("design_tier");
        if(r.count("lower_bound")&&!r.at("lower_bound").empty()) p.lower_bound=std::stoi(r.at("lower_bound"));
        out.push_back(std::move(p));
    }
    return out;
}
static Program parse_program(const std::string& s) {
    auto j=json::parse(s); Program p;
    for(auto& ins:j) {
        if(!ins.is_array()||ins.size()!=4) throw std::runtime_error("Malformed instruction");
        std::string op=ins[0].get<std::string>();
        if(op.size()!=1) throw std::runtime_error("Unknown operator");
        p.push_back({op[0],ins[1].get<int>(),ins[2].get<int>(),ins[3].get<int>()});
    }
    return p;
}
static std::string program_json(const Program& p) {
    json j=json::array();
    for(auto& x:p) j.push_back(json::array({std::string(1,x.op),x.i,x.j,x.d}));
    return j.dump();
}
int main(int argc,char** argv) try {
    if(argc<5) {
        std::cerr<<"Usage: santa_hpc <practice.csv> <puzzles.csv> <sample_submission.csv> <output_dir>\n";
        return 2;
    }
    auto practice=load_puzzles(argv[1]), scored=load_puzzles(argv[2]);
    auto sample=read_csv(argv[3]); fs::create_directories(argv[4]);
    std::string outdir=argv[4];
    write_feature_csv(outdir+"/practice_features.csv",practice);
    write_feature_csv(outdir+"/scored_features.csv",scored);

    std::vector<std::vector<std::string>> ar;
    for(const auto& p:practice) {
        auto c=arithmetic_matches(p);
        ar.push_back({p.id,std::to_string(c.add),std::to_string(c.sub),
          std::to_string(c.mul),std::to_string(c.div),std::to_string(c.total())});
    }
    write_csv(outdir+"/practice_arithmetic_candidates.csv",
      {"id","addition_matches","subtraction_matches","multiplication_matches","division_matches","total_candidate_matches"},ar);

    std::unordered_map<std::string,const Puzzle*> lookup;
    for(auto& p:scored) lookup[p.id]=&p;
    std::vector<std::vector<std::string>> sub,audit;
    for(const auto& row:sample.rows) {
        const auto& id=row.at("id");
        auto it=lookup.find(id);
        if(it==lookup.end()) throw std::runtime_error("Sample ID missing from puzzles: "+id);
        Program baseline=parse_program(row.at("program"));
        auto before=simulate(*it->second,baseline);
        if(!before.valid) throw std::runtime_error("Invalid baseline "+id+": "+before.error);
        auto pr=dependency_prune(*it->second,baseline);
        Program finalp=(pr.valid && pr.program.size()<=baseline.size())?pr.program:baseline;
        auto after=simulate(*it->second,finalp);
        if(!after.valid) throw std::runtime_error("Final verification failed: "+id);
        sub.push_back({id,program_json(finalp)});
        audit.push_back({id,pr.changed?"dependency_pruned":"baseline_fallback",
          std::to_string(baseline.size()),std::to_string(finalp.size()),
          std::to_string(baseline.size()-finalp.size()),"true",
          std::to_string(after.covered),std::to_string(after.target_count)});
    }
    write_csv(outdir+"/submission.csv",{"id","program"},sub);
    write_csv(outdir+"/submission_audit.csv",
      {"id","method","baseline_instructions","final_instructions","instructions_removed","valid","targets_covered","target_count"},audit);
    std::size_t base=0,finaln=0,removed=0;
    for(auto& r:audit) { base+=std::stoull(r[2]); finaln+=std::stoull(r[3]); removed+=std::stoull(r[4]); }
    std::cout<<"Practice puzzles: "<<practice.size()<<"\nScored puzzles: "<<scored.size()
      <<"\nSubmission rows: "<<sub.size()<<"\nCUDA available: "<<(cuda_available()?"yes":"no")
      <<"\nBaseline instructions: "<<base<<"\nFinal instructions: "<<finaln
      <<"\nInstructions removed: "<<removed<<"\nAll final programs passed exact verification.\n";
    std::cout<<"Output: "<<outdir<<"\n";
    return 0;
} catch(const std::exception& e) {
    std::cerr<<"ERROR: "<<e.what()<<"\n"; return 1;
}
