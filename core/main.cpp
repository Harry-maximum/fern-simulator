#include "checkpoint.hpp"
#include "mount.hpp"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <filesystem>

using namespace fern;
namespace fs=std::filesystem;

namespace {
struct Options {
    Scenario env;
    int days=115, detail=2, specimen=0;
    Key seed=42, breeding=20261222;
    double angle=0;
    fs::path out="build/sample", resume;
    bool quiet=false;
};
Options parse(int argc,char** argv) {
    Options o;
    for(int i=1;i<argc;i++) {
        std::string k=argv[i];
        if(k=="--no-mesh") {o.quiet=true; continue;}
        if(++i==argc) throw std::invalid_argument("missing value "+k);
        std::string v=argv[i];
        auto number=[&](double lo,double hi,bool integer=false) {
            size_t n; double q=std::stod(v,&n);
            if(n!=v.size()||!std::isfinite(q)||q<lo||q>hi||(integer && q!=std::floor(q)))
                throw std::invalid_argument("out of range "+k);
            return q;
        };
        if(k=="--out") o.out=v;
        else if(k=="--resume") o.resume=v;
        else if(k=="--days") o.days=number(0,3650,true);
        else if(k=="--detail") o.detail=number(1,5,true);
        else if(k=="--plant") o.specimen=number(0,100000,true);
        else if(k=="--seed") o.seed=number(0,2147483647,true);
        else if(k=="--breeding") o.breeding=number(0,2147483647,true);
        else if(k=="--ppfd") o.env.ppfd=number(0,2500);
        else if(k=="--hours") o.env.hours=number(0,24,true);
        else if(k=="--angle") o.angle=number(-90,90);
        else if(k=="--water") o.env.water=number(0,1000);
        else if(k=="--interval") o.env.interval=number(1,3650,true);
        else if(k=="--dry") o.env.skipDays=number(0,3650,true);
        else if(k=="--feed") o.env.feed=number(0,500);
        else if(k=="--rh") o.env.humidity=number(.1,1.);
        else if(k=="--diffuse") o.env.diffuse=number(0,1);
        else if(k=="--weather") o.env.variability=number(0,.3);
        else throw std::invalid_argument("unknown argument "+k);
    }
    return o;
}
std::ofstream output(const fs::path& p) {
    std::ofstream out;
    out.exceptions(std::ios::failbit|std::ios::badbit);
    out.open(p,std::ios::binary);
    out<<std::setprecision(12);
    return out;
}
void writeMesh(const fs::path& path,const Mesh& m) {
    // FRN1 packet, little endian, +Y up, +Z toward viewer. The alpha channel
    // carries the *abaxial* spore mask. The same triangles drive both viewers.
    auto file=output(path);
    uint32_t head[]={0x314e5246,uint32_t(m.verts.size()),uint32_t(m.tri.size())};
    if(*reinterpret_cast<const unsigned char*>(head)!='F') throw std::runtime_error("endianness");
    file.write(reinterpret_cast<char*>(head),sizeof(head));
    std::vector<float> data;
    data.reserve(9*m.verts.size());
    for(auto& v:m.verts)
        for(double x:{v.p.x,v.p.y,v.p.z,v.color.x,v.color.y,v.color.z,v.sori,v.u,v.v})
            data.push_back(float(x));
    file.write(reinterpret_cast<char*>(data.data()),data.size()*sizeof(float));
    static_assert(sizeof(m.tri[0])==12);
    file.write(reinterpret_cast<const char*>(m.tri.data()),12*m.tri.size());
    file.close();
}
void run(Options o) {
    fs::create_directories(o.out);
    const auto p=family(o.specimen,o.breeding);
    const auto g=express(p,o.seed);
    Rig rig(g,o.angle);
    const auto& env=o.env;
    std::ostringstream key;
    key<<std::setprecision(17)<<"FRN1 veitchii-m0.2 "<<o.seed<<' '<<o.specimen<<' '<<o.breeding;
    for(double v:{o.angle,env.ppfd,env.humidity,env.water,env.feed,env.variability,env.diffuse,
                  double(env.hours),double(env.interval),double(env.skipDays)}) key<<' '<<v;
    Checkpoint snap;
    if(!o.resume.empty()) snap.read(o.resume,key.str(),o.days*24);
    auto& s=snap.state;
    auto trace=output(o.out/"hourly.csv");
    auto daily=output(o.out/"growth.csv");
    daily<<"day,shield,antler,shield_cm2,antler_cm2,film_ml,moss_ml,tissue_ml,mobile_mgN,carbon_mgC,dli_leaf,gross_mgC,loss_peak,build_cm2\n";
    trace<<"hour,ppfd,water,film,infiltration,moss,tissue,drained,evap,transp,uptake,feed,slow,solution,mobile,bound,released,leached,absorbed,build_N,gross,maintenance,unpaid,build_C,export_C,carbon,damage,excess,overload,hypoxia,shortN_m2,shortC_m2\n";
    auto& photons=snap.photons;auto& gross=snap.gross;auto& loss=snap.loss;
    auto& area=snap.area;auto& peak=snap.peak;
    auto row=[&](){
        auto b=s.stock;
        daily<<s.tick/24<<','<<s.leaf.shield<<','<<s.leaf.antler<<','
          <<rig.shieldLeaf.area(s.leaf.shield)*1e4<<','<<rig.antlerLeaf.area(s.leaf.antler)*1e4<<','
          <<b.film<<','<<b.moss<<','<<b.tissue<<','<<b.mobile<<','<<b.carbon<<','
          <<photons<<','<<gross<<','<<loss<<','<<area*1e4<<'\n';
    };
    row();
    for(int d=s.tick/24;d<o.days;d++) {
        photons=gross=loss=area=0;
        for(int h=0;h<24;h++) {
            auto f=step(s,rig,o.env);
            auto b=s.stock;
            photons+=f.light*.0036;gross+=f.gross;
            loss=std::max(loss,f.waterLoss);area+=f.expansion;
            trace<<s.tick;
            for(double v:{f.light,f.water,b.film,f.infiltration,b.moss,b.tissue,f.drainage,
                f.evap,f.transp,f.uptake,f.fertilizer,b.slow,b.solution,b.mobile,b.bound,
                f.release,f.leach,f.rootN,f.buildN,f.gross,f.maintenance,f.unpaid,
                f.buildC,f.surplus,b.carbon,s.damage,f.over,s.overload,s.hypoxia,f.shortN,f.shortC})
                trace<<','<<v;
            trace<<'\n';
        }
        peak=std::max(peak,loss);row();
    }
    daily.close();trace.close();
    auto out=output(o.out/"sample.json");
    out<<"{\n\"schema\":1,\"rules\":\"veitchii-m0.2\",\"calibrated\":false,\n"
       <<"\"plant\":\""<<p.id<<"\",\"clone\":\""<<p.clone<<"\",\"generation\":\""<<p.generation
       <<"\",\"donors\":[\""<<p.egg<<"\",\""<<p.sperm<<"\"],\"genome\":[\""<<bits(p.dna[0])
       <<"\",\""<<bits(p.dna[1])<<"\"],\"origins\":[";
    for(int k=0;k<2;k++) for(int j=0;j<loci;j++)
        out<<(k||j?",":"")<<'"'<<p.dna[k][j].origin<<'"';
    auto& e=o.env;
    out<<"],\n\"seed\":"<<o.seed<<",\"breedingSeed\":"<<o.breeding<<",\"day\":"<<o.days<<",\"ppfd\":"<<e.ppfd<<",\"angle\":"<<o.angle
       <<",\"water\":"<<e.water<<",\"interval\":"<<e.interval<<",\"dry\":"<<e.skipDays<<",\"feed\":"<<e.feed
       <<",\"hours\":"<<e.hours<<",\"rh\":"<<e.humidity<<",\"diffuse\":"<<e.diffuse<<",\"weather\":"<<e.variability
       <<",\"shield\":"<<s.leaf.shield<<",\"antler\":"<<s.leaf.antler<<",\"dli\":"<<photons
       <<",\"peak_loss\":"<<peak<<",\"silver\":"<<g.silver<<",\"meshes\":[\n";
    if(!o.quiet) {
        auto meshes=plantMeshes(g,s.leaf,o.detail);
        meshes.push_back(medium(o.detail));meshes.push_back(wood());
        for(auto& m:meshes) {
            writeMesh(o.out/(m.name+".frn"),m);
            if(&m!=&meshes.front()) out<<",\n";
            out<<"{\"id\":\""<<m.name<<"\",\"area\":"<<m.area()<<",\"triangles\":"<<m.tri.size()
               <<",\"forks\":"<<m.forks<<",\"ends\":"<<m.tips<<"}";
        }
    }
    out<<"]}\n";out.close();
    snap.write(o.out/"state.frn1",key.str());
}
}
int main(int argc,char** argv) {
    try {run(parse(argc,argv));}
    catch(const std::exception& e) {std::cerr<<"fern: "<<e.what()<<'\n';return 1;}
}
