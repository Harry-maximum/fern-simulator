#pragma once
#include "growth.hpp"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <filesystem>

namespace fern {
namespace fs=std::filesystem;
struct Checkpoint {
    State state;
    double peak=0, photons=0, gross=0, loss=0, area=0;
    template<class F> void fields(F visit) {
        auto& s=state;
        auto& b=s.stock;
        for(auto* p:{&s.leaf.shield,&s.leaf.antler,&s.damage,&s.overload,&s.hypoxia,&s.gust,
                    &s.turgorSum,&b.film,&b.moss,&b.tissue,&b.slow,&b.solution,&b.mobile,
                    &b.bound,&b.carbon,&peak,&photons,&gross,&loss,&area}) visit(*p);
    }
    // Boundary-only snapshots. Every scheduled input is a pure function of
    // the absolute tick; resuming starts at the next, as yet unconsumed hour.
    void write(const fs::path& path,const std::string& fingerprint) {
        fs::path tmp=path; tmp+=".tmp";
        std::ofstream out;
        out.exceptions(std::ios::failbit|std::ios::badbit);
        out.open(tmp);
        out<<fingerprint<<'\n'<<state.tick<<' '<<state.wet<<std::setprecision(17);
        fields([&](double d){out<<' '<<d;});
        out<<"\nEND\n";out.close();
        fs::rename(tmp,path);
    }
    void read(const fs::path& path,const std::string& fingerprint,int until) {
        std::ifstream in(path);
        std::string first,tail;
        if(!std::getline(in,first) || first!=fingerprint)
            throw std::invalid_argument("save not found or incompatible rules, lineage or environment");
        in>>state.tick>>state.wet;
        fields([&](double& d){
            if(!(in>>d) || !std::isfinite(d)) throw std::invalid_argument("invalid stock");
        });
        auto& s=state;
        auto& b=s.stock;
        if(!(in>>tail) || tail!="END" || s.tick<0 || s.tick%24 || s.tick>until ||
           s.wet<0 || s.wet>s.tick || std::abs(s.gust)>12)
            throw std::invalid_argument("invalid checkpoint");
        for(double d:{s.leaf.antler,s.leaf.shield,s.overload,s.hypoxia,s.damage,peak,loss})
            if(d!=sat(d)) throw std::invalid_argument("invalid fraction");
        if(b.film>2 || b.moss>165 || b.tissue>32 || s.turgorSum!=0)
            throw std::invalid_argument("invalid reservoir");
        for(double d:{b.film,b.moss,b.tissue,b.slow,b.solution,b.mobile,b.bound,b.carbon})
            if(d<0) throw std::invalid_argument("negative stock");
    }
};
}
