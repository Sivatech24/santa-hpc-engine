#include "santa/cuda_api.hpp"
#include <cuda_runtime.h>
#include <climits>
#include <algorithm>
#include <set>
#include <stdexcept>
#include <vector>

namespace santa {
__global__ void arithmetic_kernel(const unsigned long long* c,int nc,
    const unsigned long long* t,int nt,unsigned long long limit,
    unsigned long long* counts) {
    unsigned long long idx=(unsigned long long)blockIdx.x*blockDim.x+threadIdx.x;
    unsigned long long total=(unsigned long long)nc*nc*nt;
    if(idx>=total) return;
    int ti=idx/(nc*nc), rem=idx%(nc*nc), ai=rem/nc, bi=rem%nc;
    unsigned long long a=c[ai], b=c[bi], target=t[ti];
    if(a<=ULLONG_MAX-b && a+b==target) atomicAdd(&counts[0],1ULL);
    if(a>b && a-b==target) atomicAdd(&counts[1],1ULL);
    if((a==0 || b<=ULLONG_MAX/a) && a*b==target) atomicAdd(&counts[2],1ULL);
    if(b && a%b==0 && a/b==target) atomicAdd(&counts[3],1ULL);
}
bool cuda_available() {
    int n=0; return cudaGetDeviceCount(&n)==cudaSuccess && n>0;
}
ArithmeticCounts arithmetic_matches_cuda(const Puzzle& p) {
    std::set<Value> cs(p.starts.begin(),p.starts.end()), ts(p.targets.begin(),p.targets.end());
    cs.insert(p.targets.begin(),p.targets.end());
    std::vector<unsigned long long> c(cs.begin(),cs.end()), all_targets(ts.begin(),ts.end());
    ArithmeticCounts out;
    if(c.empty()||all_targets.empty()) return out;
    int device_count=0;
    auto ck=[](cudaError_t e){ if(e!=cudaSuccess) throw std::runtime_error(cudaGetErrorString(e)); };
    ck(cudaGetDeviceCount(&device_count));
    if(device_count<=0) return out;

    // Partition targets across all visible GPUs. On Kaggle T4 x2 this schedules
    // independent target batches on device 0 and device 1.
    for(int device=0; device<device_count; ++device) {
        const std::size_t begin=all_targets.size()*static_cast<std::size_t>(device)/device_count;
        const std::size_t finish=all_targets.size()*static_cast<std::size_t>(device+1)/device_count;
        if(begin==finish) continue;
        ck(cudaSetDevice(device));
        std::vector<unsigned long long> t(all_targets.begin()+begin,all_targets.begin()+finish);
        unsigned long long *dc=nullptr,*dt=nullptr,*do_=nullptr;
        unsigned long long zero[4]={0,0,0,0}, host[4]={0,0,0,0};
        try {
            ck(cudaMalloc(&dc,c.size()*sizeof(*dc)));
            ck(cudaMalloc(&dt,t.size()*sizeof(*dt)));
            ck(cudaMalloc(&do_,sizeof(zero)));
            ck(cudaMemcpy(dc,c.data(),c.size()*sizeof(*dc),cudaMemcpyHostToDevice));
            ck(cudaMemcpy(dt,t.data(),t.size()*sizeof(*dt),cudaMemcpyHostToDevice));
            ck(cudaMemcpy(do_,zero,sizeof(zero),cudaMemcpyHostToDevice));
            unsigned long long total=static_cast<unsigned long long>(c.size())*c.size()*t.size();
            arithmetic_kernel<<<static_cast<unsigned int>((total+255)/256),256>>>(
                dc,static_cast<int>(c.size()),dt,static_cast<int>(t.size()),p.value_limit,do_);
            ck(cudaGetLastError()); ck(cudaDeviceSynchronize());
            ck(cudaMemcpy(host,do_,sizeof(host),cudaMemcpyDeviceToHost));
            out.add+=host[0]; out.sub+=host[1]; out.mul+=host[2]; out.div+=host[3];
        } catch(...) {
            if(dc) cudaFree(dc); if(dt) cudaFree(dt); if(do_) cudaFree(do_); throw;
        }
        cudaFree(dc); cudaFree(dt); cudaFree(do_);
    }
    cudaSetDevice(0);
    return out;
}
}
