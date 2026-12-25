#include "santa/features.hpp"
#include "santa/cuda_api.hpp"
#include "santa/csv.hpp"
#include <algorithm>
#include <cmath>
#include <numeric>
#include <set>
#include <sstream>
#include <cstdint>
#ifdef _OPENMP
#include <omp.h>
#endif

namespace santa {
static double mean(const std::vector<Value>& v) {
    if(v.empty()) return 0;
    long double s=0; for(auto x:v) s+=static_cast<long double>(x);
    return static_cast<double>(s/v.size());
}
static double stddev(const std::vector<Value>& v) {
    if(v.empty()) return 0;
    long double m=mean(v), s=0;
    for(auto x:v) { long double d=static_cast<long double>(x)-m; s+=d*d; }
    return std::sqrt(static_cast<double>(s/v.size()));
}
static Value gcd_values(const std::vector<Value>& v) {
    Value g=0; for(auto x:v) g=std::gcd(g,x); return g;
}
static double logv(double x) { return std::log1p(std::max(0.0,x)); }
static Value minv(const std::vector<Value>& v) { return v.empty()?0:*std::min_element(v.begin(),v.end()); }
static Value maxv(const std::vector<Value>& v) { return v.empty()?0:*std::max_element(v.begin(),v.end()); }
static double median(std::vector<Value> v) {
    if(v.empty()) return 0;
    std::sort(v.begin(),v.end());
    const auto n=v.size();
    if(n%2) return static_cast<double>(v[n/2]);
    return (static_cast<long double>(v[n/2-1])+v[n/2])/2.0L;
}
static double log10_mean(const std::vector<Value>& v) {
    if(v.empty()) return 0;
    double s=0; for(auto x:v) s+=std::log10(static_cast<double>(x));
    return s/v.size();
}

FeatureMap extract_features(const Puzzle& p) {
    FeatureMap f;
    std::set<Value> ss(p.starts.begin(),p.starts.end()), ts(p.targets.begin(),p.targets.end());
    std::vector<Value> a=p.starts,b=p.targets;
    std::sort(a.begin(),a.end()); std::sort(b.begin(),b.end());
    std::size_t newt=0, exist=0, oddS=0, evenS=0, pow2=0, oddT=0, evenT=0;
    for(auto x:ts) (ss.count(x)?exist:newt)++;
    for(auto x:p.starts) { oddS+=x%2; evenS+=(x%2==0); pow2+=(x>0 && (x&(x-1))==0); }
    for(auto x:p.targets) { oddT+=x%2; evenT+=(x%2==0); }
    std::vector<double> diffs, ratios;
    for(std::size_t i=1;i<b.size();++i) {
        diffs.push_back(double(b[i]-b[i-1]));
        if(b[i-1]) ratios.push_back(double(b[i])/double(b[i-1]));
    }
    auto avg=[](const std::vector<double>& v){ return v.empty()?0.0:std::accumulate(v.begin(),v.end(),0.0)/v.size(); };
    f["start_count"]=a.size(); f["start_min"]=minv(a); f["start_max"]=maxv(a);
    f["start_mean"]=mean(a); f["start_median"]=median(a); f["start_std"]=stddev(a);
    f["start_sum"]=std::accumulate(a.begin(),a.end(),0.0L);
    f["start_gcd"]=gcd_values(a); f["start_unique"]=ss.size();
    f["start_odd"]=oddS; f["start_even"]=evenS; f["start_power2"]=pow2;
    f["start_log10_mean"]=log10_mean(a);
    double sl=0; for(auto x:a) sl+=logv(double(x)); f["start_log_mean"]=a.empty()?0:sl/a.size();
    f["target_count"]=b.size(); f["new_targets"]=newt; f["existing_targets"]=exist;
    f["target_min"]=minv(b); f["target_max"]=maxv(b); f["target_mean"]=mean(b); f["target_median"]=median(b);
    f["target_std"]=stddev(b); f["target_sum"]=std::accumulate(b.begin(),b.end(),0.0L);
    f["target_gcd"]=gcd_values(b); f["target_odd"]=oddT; f["target_even"]=evenT;
    f["target_log10_mean"]=log10_mean(b);
    double tl=0; for(auto x:b) tl+=logv(double(x)); f["target_log_mean"]=b.empty()?0:tl/b.size();
    f["difference_mean"]=avg(diffs);
    std::vector<double> input_diffs;
    for(std::size_t i=1;i<p.targets.size();++i)
        input_diffs.push_back(static_cast<double>(p.targets[i])-static_cast<double>(p.targets[i-1]));
    f["input_order_difference_mean"]=avg(input_diffs);
    f["input_order_difference_min"]=input_diffs.empty()?0:*std::min_element(input_diffs.begin(),input_diffs.end());
    f["input_order_difference_max"]=input_diffs.empty()?0:*std::max_element(input_diffs.begin(),input_diffs.end());
    f["difference_min"]=diffs.empty()?0:*std::min_element(diffs.begin(),diffs.end());
    f["difference_max"]=diffs.empty()?0:*std::max_element(diffs.begin(),diffs.end());
    f["ratio_mean"]=avg(ratios); f["ratio_max"]=ratios.empty()?0:*std::max_element(ratios.begin(),ratios.end());
    Value sm=maxv(a), tm=maxv(b), lim=p.value_limit;
    f["value_limit"]=lim; f["log_value_limit"]=logv(double(lim));
    f["log_start_max"]=logv(double(sm)); f["log_target_max"]=logv(double(tm));
    f["limit_start_ratio"]=double(lim)/std::max(1.0,double(sm));
    f["limit_target_ratio"]=double(lim)/std::max(1.0,double(tm));
    f["initial_register_usage"]=a.size();
    f["free_registers"]=std::max(0,p.registers-int(a.size()));
    f["register_utilization"]=double(a.size())/std::max(1,p.registers);
    f["target_headroom"]=double(lim)/std::max(1.0,double(tm));
    f["target_headroom_gap"]=double(lim)-double(tm);
    f["target_start_scale"]=double(tm)/std::max(1.0,double(sm));
    const char* keys[]={"start_min","start_max","start_mean","start_std","start_sum","start_gcd",
      "target_min","target_max","target_mean","target_std","target_sum","target_gcd",
      "difference_mean","difference_min","difference_max"};
    for(auto k:keys) f[std::string("log_")+k]=logv(f[k]);
    return f;
}
std::vector<Value> unique_candidates(const Puzzle& p) {
    std::set<Value> s(p.starts.begin(),p.starts.end());
    s.insert(p.targets.begin(),p.targets.end());
    return {s.begin(),s.end()};
}
ArithmeticCounts arithmetic_matches_cpu(const Puzzle& p) {
    auto c=unique_candidates(p); std::set<Value> target_set(p.targets.begin(),p.targets.end());
    std::vector<Value> targets(target_set.begin(),target_set.end());
    ArithmeticCounts out;
    const std::int64_t nt=static_cast<std::int64_t>(targets.size());
    const std::int64_t nc=static_cast<std::int64_t>(c.size());
    long long add=0, sub=0, mul=0, div=0;
    // Parallelize independent target/candidate tuples. OpenMP is optional.
    #pragma omp parallel for collapse(3) reduction(+:add,sub,mul,div) schedule(static)
    for(std::int64_t ti=0;ti<nt;++ti) for(std::int64_t ai=0;ai<nc;++ai) for(std::int64_t bi=0;bi<nc;++bi) {
        Value t=targets[ti], a=c[ai], b=c[bi];
        if(a<=UINT64_MAX-b && a+b==t) ++add;
        if(a>b && a-b==t) ++sub;
        if((a==0 || b<=UINT64_MAX/a) && a*b==t) ++mul;
        if(b && a%b==0 && a/b==t) ++div;
    }
    out={static_cast<std::uint64_t>(add),static_cast<std::uint64_t>(sub),
         static_cast<std::uint64_t>(mul),static_cast<std::uint64_t>(div)};
    return out;
}
ArithmeticCounts arithmetic_matches(const Puzzle& p) {
#ifdef SANTA_HAS_CUDA
    if(cuda_available()) return arithmetic_matches_cuda(p);
#endif
    return arithmetic_matches_cpu(p);
}
void write_feature_csv(const std::string& path,const std::vector<Puzzle>& puzzles) {
    std::vector<FeatureMap> all; std::vector<std::string> h={"id"};
    for(const auto& p:puzzles) all.push_back(extract_features(p));
    if(!all.empty()) for(const auto& kv:all.front()) h.push_back(kv.first);
    std::vector<std::vector<std::string>> rows;
    for(std::size_t i=0;i<puzzles.size();++i) {
        std::vector<std::string> r={puzzles[i].id};
        for(const auto& k:h) if(k!="id") { std::ostringstream os; os.precision(12); os<<all[i][k]; r.push_back(os.str()); }
        rows.push_back(std::move(r));
    }
    write_csv(path,h,rows);
}
}
