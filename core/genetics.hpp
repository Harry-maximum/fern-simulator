#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <stdexcept>

namespace fern {
// Counter keyed by experiment, event domain, individual and lane. No mutable RNG.
using Key=uint64_t;
inline Key mix(Key x) {
    x += 0x9e3779b97f4a7c15ULL;
    x = (x^(x>>30))*0xbf58476d1ce4e5b9ULL;
    x = (x^(x>>27))*0x94d049bb133111ebULL;
    return x^(x>>31);
}
enum Stream : Key { Meiosis=11, Mutation=19, Leaf=31, Air=42, Surface=77 };
inline double u01(Key seed, Stream stream, Key event, Key lane=0) {
    return (mix(mix(mix(mix(seed)^stream)^event)^lane)>>11)*0x1.0p-53;
}
inline double deviate(Key seed, Stream stream, Key event, Key lane=0) {
    // Centered Irwin-Hall, variance 1, bounded at +/-3 sqrt(2). Not a measured distribution.
    double x=-3;
    for(int i=0; i<6; ++i) x+=u01(seed,stream,event,6*lane+i);
    return x*std::sqrt(2.);
}
constexpr int loci=8;
struct Allele {
    int value=0;
    std::string origin, mutation;
};
using Haplotype=std::array<Allele,loci>;
struct Plant {
    std::string id, clone, generation, egg, sperm;
    std::array<Haplotype,2> dna;
};
inline Plant founder(std::string id, std::string a, std::string b) {
    Plant p{id,id,"P","","",{}};
    for(int k=0;k<2;k++) {
        auto s=k?b:a;
        if(s.size()!=loci || s.find_first_not_of("01")!=std::string::npos)
            throw std::invalid_argument("8 binary loci required");
        for(int j=0;j<loci;j++)
            p.dna[k][j]={s[j]-'0',id+"."+std::to_string(k),""};
    }
    return p;
}
inline Plant offset(const Plant& source, const std::string& id) {
    Plant p=source; p.id=id; return p;
}
struct Batch {
    std::string id;
    bool viable=true;
    int first=0,last=30; // overlap fixture only
};
struct Gametophyte {
    std::string id;
    Batch batch;
    Haplotype hap;
};
inline Gametophyte germinate(const Plant& p, Batch b, int spore, int start, int cut,
                             int testMutation=-1) {
    if(!b.viable || start<0 || start>1 || cut<0 || cut>loci ||
       testMutation < -1 || testMutation>=loci)
        throw std::invalid_argument("invalid spore or crossover");
    Gametophyte g{p.id+"/"+b.id+"/"+std::to_string(spore),b,{}};
    for(int i=0;i<loci;i++) {
        g.hap[i]=p.dna[start^(i>=cut)][i];
        if(i==testMutation) {
            g.hap[i].value^=1;
            g.hap[i].mutation=g.id+"@"+std::to_string(i);
        }
    }
    return g;
}
inline Plant unite(const Gametophyte& a,const Gametophyte& b,std::string id,
                   std::string kind,int day=1) {
    for(auto g:{&a,&b})
        if(!g->batch.viable || day<g->batch.first || day>g->batch.last)
            throw std::invalid_argument("no viable pairing");
    if(a.id==b.id) for(int i=0;i<loci;i++) {
        auto& x=a.hap[i];auto& y=b.hap[i];
        if(x.value!=y.value || x.origin!=y.origin || x.mutation!=y.mutation)
            throw std::invalid_argument("conflicting gametophyte record");
    }
    return {id,id,kind,a.id,b.id,{a.hap,b.hap}};
}
inline std::string bits(const Haplotype& h) {
    std::string s; for(auto& a:h) s+=char('0'+a.value); return s;
}
inline Plant family(int specimen,Key breeding=20261222) {
    // Two virtual, conspecific test lines. No claim of actual cultivar DNA.
    const auto a=founder("A","11101110","10110111");
    const auto b=founder("B","00010001","01001000");
    if(specimen==0) return a;
    if(specimen==1) return b;
    auto draw=[&](const Plant& parent, Key lane) {
        int start=int(2*u01(breeding,Meiosis,specimen,lane));
        int cut=1+int(loci*u01(breeding,Meiosis,specimen,lane+1));
        return germinate(parent,{"F"+std::to_string(breeding)},specimen,start,cut);
    };
    return unite(draw(a,0),draw(b,2),"AB-"+std::to_string(breeding)+"-"+std::to_string(specimen-1),"F1");
}
struct Traits {
    double crown, fork, width, silver, vigor;
    Key seed;
};
inline double dosage(const Plant& p,int j) {
    int n=0;
    for(auto& h:p.dna) n+=h[j].value+h[j+1].value;
    return n*.25;
}
inline Traits express(const Plant& p,Key seed) {
    return {.55+.6*dosage(p,0), .69+.58*dosage(p,2), 1.29-.52*dosage(p,4),
            .1+.82*dosage(p,6), 1+.038*deviate(seed,Leaf,0), seed};
}
}
