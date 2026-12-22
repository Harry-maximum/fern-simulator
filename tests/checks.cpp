#include "checkpoint.hpp"
#include <iostream>
#include <set>
#include <map>
#include <numeric>

using namespace fern;
namespace {
int checks=0;
void check(bool condition,const char* message) {
    if(!condition) throw std::runtime_error(message);
    ++checks;
}
void near(double actual,double expected,double eps,const char* message) {
    if(!std::isfinite(actual) || std::abs(actual-expected)>eps) {
        std::cerr<<actual<<" vs "<<expected<<" tolerance "<<eps<<"\n";
        throw std::runtime_error(message);
    }
    ++checks;
}
template<class F> void refused(F fn) {
    try {fn();} catch(const std::invalid_argument&) {++checks;return;}
    throw std::runtime_error("invalid mating accepted");
}
void genetics() {
    Plant A=founder("K-A","00000000","11111111"),B=founder("K-B","01010000","10100000");
    auto a=germinate(A,{"green"},0,0,2),ap=germinate(A,{"green"},1,1,2);
    auto b=germinate(B,{"fertile"},0,0,8),bp=germinate(B,{"fertile"},1,1,8);
    auto code=[](Plant p) {return bits(p.dna[0]).substr(0,4)+"|"+bits(p.dna[1]).substr(0,4);};
    auto X=unite(a,b,"X","F1"),Y=unite(ap,bp,"Y","F1");
    auto XX=unite(a,b,"XX","F1");
    check(code(unite(a,a,"S","self"))=="0011|0011","gametophytic self");
    check(code(unite(a,ap,"T","self"))=="0011|1100","sporophytic self");
    check(code(X)=="0011|0101" && code(Y)=="1100|1010","F1");
    check(code(X)==code(XX) && X.clone!=XX.clone,"siblings vs clones");
    auto ramet=offset(X,"ramet");
    check(code(ramet)==code(X)&&ramet.clone==X.clone&&ramet.id!=X.id,"offset");
    auto x=germinate(X,{"X01"},0,0,2),y=germinate(Y,{"Y01"},0,0,2);
    auto f2=unite(x,y,"Z","F2");
    check(code(f2)=="0001|1110" && f2.dna[1][2].origin=="K-B.1","F2 segments");
    check(code(unite(x,germinate(A,{"new"},1,1,8),"Q","BC1"))=="0001|1111","BC1");
    refused([&]{germinate(A,{"dead",false},0,1,2);});
    refused([&]{unite(a,b,"bad","F1",31);});
    refused([&]{unite(a,germinate(A,{"green"},0,0,1),"conflict","self");});
    auto mutant=germinate(A,{"test"},0,0,2,1);
    auto K=unite(mutant,b,"K","F1");
    auto pass=germinate(K,{"P"},2,0,8),miss=germinate(K,{"P"},3,1,8);
    check(pass.hap[1].mutation=="K-A/test/0@1" && miss.hap[1].mutation.empty(),"test mutation");
    check(family(2).id!=family(2,888).id,"batch identity");
    check(bits(family(2).dna[0])==bits(family(10).dna[0]) &&
          family(2).dna[0][0].origin!=family(10).dna[0][0].origin,"identity by descent");
    std::set<std::string> genomes,phenotypes;
    for(int i=2;i<1026;i++) {
        auto p=family(i);
        auto g=express(p,42);
        genomes.insert(bits(p.dna[0])+bits(p.dna[1]));
        phenotypes.insert(std::to_string(g.crown)+"-"+std::to_string(g.fork)+"-"+
            std::to_string(g.width)+"-"+std::to_string(g.silver));
        check(p.egg.substr(0,2)=="A/" && p.sperm.substr(0,2)=="B/","donors");
        for(auto& h:p.dna) for(auto& m:h) check(m.mutation.empty(),"unrequested mutation");
    }
    check(genomes.size()>20 && phenotypes.size()>12 && genomes.size()>phenotypes.size(),"family separation");
    std::cout<<"1024 siblings: "<<genomes.size()<<" genotypes / "<<phenotypes.size()<<" trait vectors\n";
}
void optics(Rig rig) {
    Mesh m("plane");
    m.add({{0,0,0},{}});m.add({{1,0,0},{}});m.add({{0,2,0},{}});
    m.tri.push_back({0,1,2});
    rig.shieldLeaf={};rig.antlerLeaf={};rig.mature2={};
    for(auto ang:{std::pair{0,0},std::pair{60,0},std::pair{0,60}}) {
        rig.mature1=Capture(m,lampDirection(ang.first,ang.second),1.);
        Scenario e;e.ppfd=100;e.diffuse=0;
        double total=0;State s;
        for(int i=0;i<24;i++) {
            auto f=step(s,rig,e);
            if(i>=12) near(f.light,0,0,"light in dark");
            total+=dli(f.light,1);
        }
        near(total,ang.first==ang.second?4.32:2.16,1e-12,"plane DLI");
    }
    rig.mature1=Capture(m,{0,0,1},1.);
    double dark=0;State s;Scenario e;e.hours=0;
    auto f=step(s,rig,e);
    check(f.maintenance>0 && f.gross==0,"dark costs");
    for(int i=0;i<12;i++) {
        check(nightLoss(i,12)>0,"night sign");
        dark+=nightLoss(i,12);
    }
    near(dark,6.9,1e-10,"Holtum & Winter integral");
    near(100*dli(1,12),200*dli(1,6),1e-12,"equal insolation");
    check(12*lightResponse(100)>6*lightResponse(200),"saturation");
    near((hydratedGross(lightResponse(100),.3)-.2)/(lightResponse(100)-.2),1.3/3.2,1e-10,"Rut fit");
    near(stomatalResponse(.30),115./160.,1e-10,"stomatal fit");
    // Held-out 20% treatment: predict using the two endpoint priors only.
    fs::create_directories("build/reports");
    std::ofstream proxy("build/reports/proxy.csv");
    proxy<<"water_loss_fraction,PN,gs\n";
    for(double loss:{0.,.2,.3}) {
        double ref=lightResponse(100);
        proxy<<loss<<','<<3.2*(hydratedGross(ref,loss)-.2)/(ref-.2)<<','
             <<160.*stomatalResponse(loss)<<'\n';
    }
    proxy.close();
    near(hydratedGross(lightResponse(100),1),0,0,"no tissue water");
}
void resources(const Rig& rig) {
    State s;Scenario e;e.variability=.14;
    double worst=0;
    for(int i=0;i<8760;i++) {
        if(i==800) e.ppfd=1400;
        if(i==950) e.ppfd=300;
        auto prev=s;
        auto f=step(s,rig,e);
        auto a=prev.stock,b=s.stock;
        for(double r:{b.water()-a.water()-f.water+f.drainage+f.evap+f.transp,
                      b.nitrogen()-a.nitrogen()-f.fertilizer+f.leach,
                      b.carbon-a.carbon-f.gross+f.maintenance+f.buildC+f.surplus}) {
            worst=std::max(worst,std::abs(r));
            near(r,0,1.e-9,"mass balance");
        }
        for(double v:{b.film,b.moss,b.tissue,b.slow,b.solution,b.mobile,b.bound,b.carbon})
            check(v>=0 && std::isfinite(v),"negative or nonfinite");
        check(b.film<=2 && b.moss<=165 && b.tissue<=32,"capacity");
        if(i%24!=23) check(s.leaf.shield==prev.leaf.shield && s.leaf.antler==prev.leaf.antler,"intraday edit");
        double delta=rig.shieldLeaf.area(s.leaf.shield)-rig.shieldLeaf.area(prev.leaf.shield)
                    +rig.antlerLeaf.area(s.leaf.antler)-rig.antlerLeaf.area(prev.leaf.antler);
        near(delta,f.expansion,1e-10,"area without payment");
        check(s.leaf.antler>=prev.leaf.antler && s.leaf.shield>=prev.leaf.shield,"shrink");
        if(i>844 && i<950 && f.light>0)
            check(s.overload>0 && f.gross<f.potentialGross,"chronic overexposure");
    }
    std::cout<<"8760 h max absolute resource residual "<<worst<<" (mL or mg)\n";
    State pulse,wet,dry,usual,noFeed;
    for(int h=0;h<72;h++) {
        auto a=step(pulse,rig,e,{h==0?500.:0.,h==0?40.:0.});
        auto b=step(wet,rig,e,{500.,h==0?40.:0.});
        if(h==0) {
            check(b.drainage>0 && b.leach>0 && b.leach<=1+b.release,"leach");
            near(40.-a.release,pulse.stock.slow,1e-12,"slow pool washout");
        }
    }
    check(pulse.hypoxia==0 && wet.hypoxia>0,"chronic vs single overflow");
    double stress=wet.hypoxia;
    for(int j=0;j<24*7;j++) step(wet,rig,e,{0,0});
    check(wet.hypoxia<stress,"recovery from saturation");
    Scenario normal,withhold,poor;
    withhold.skipDays=28;poor.feed=0;
    for(int i=0;i<28*24;i++) {
        step(dry,rig,withhold);step(usual,rig,normal);step(noFeed,rig,poor);
        if(!i) check(dry.stock.moss<usual.stock.moss && dry.stock.tissue==usual.stock.tissue,"delayed stress");
    }
    check(dry.stock.tissue<usual.stock.tissue && dry.damage>0 && dry.leaf.shield<usual.leaf.shield,"drought");
    check(noFeed.leaf.shield<usual.leaf.shield,"N limitation fixture");
    double injury=dry.damage;
    step(dry,rig,withhold);
    check(dry.damage>0 && dry.damage>=injury-.002,"injury erased on first rewatering");
    State fed,stored;fed.stock.mobile=stored.stock.mobile=14;
    for(int i=0;i<168;i++) {
        step(fed,rig,normal); step(stored,rig,poor);
    }
    near(fed.leaf.antler,stored.leaf.antler,1e-12,"unwarranted direct feeding effect");
}
void topology(const Mesh& m) {
    std::map<std::pair<int,int>,std::pair<int,int>> edges;
    std::vector<int> degree(m.verts.size());
    for(auto f:m.tri) {
        check(m.areaVector(f).norm()>1e-17,"degenerate triangle");
        for(int i=0;i<3;i++) {
            int a=f[i],b=f[(i+1)%3];
            auto& e=edges[std::minmax(a,b)];
            e.first++; e.second+=a<b?1:-1;
        }
    }
    for(auto e:edges) {
        if(e.second.first==1) {degree[e.first.first]++;degree[e.first.second]++;}
        else check(e.second.first==2 && e.second.second==0,"orientation or non-manifold");
    }
    for(int n:degree) check(n==0 || n==2,"branched boundary");
    check(m.verts.size()+m.tri.size()==edges.size()+1,"surface not a disc");
}
void morphology() {
    double maxError=0;
    for(int id=0;id<4;id++) {
        auto g=express(family(id),42);
        auto low=plantMeshes(g,{1.,1.},1);
        auto high=plantMeshes(g,{1.,1.},3);
        for(size_t i=0;i<high.size();i++) {
            topology(high[i]);
            double err=std::abs(low[i].area()/high[i].area()-1);
            maxError=std::max(maxError,err);
            check(err<.05,"proxy area");
            check(low[i].forks==high[i].forks,"LOD changed forks");
            double spore=0;
            for(auto& v:high[i].verts) {
                if(i<2) check(v.p.z>=dome(v.p.x,v.p.y),"penetration");
                spore+=v.sori;
            }
            check((spore>0)==(i>=3),"spore mask");
        }
        check(high[2].forks==3 && high[2].tips==4,"Y count");
        check(high[0].forks==12 && high[0].tips==17,"crown anatomy");
    }
    auto g=express(family(0),42);
    double last=0;
    for(double p:{.10,.3,.5,.8,1.}) {
        auto m=shield(g,p,2);
        double cover=0;
        for(auto f:m.tri) {
            auto pt=m.verts[f[0]].p;
            if(pt.z-dome(pt.x,pt.y)<.009) cover+=std::abs(m.areaVector(f).z);
        }
        check(cover>last-1e-5,"wrapping regressed");last=cover;
        std::cout<<"contact proxy phase "<<p<<" : "<<cover*1e4<<" cm2\n";
    }
    std::cout<<"max proxy area relative error "<<100*maxError<<"%\n";
}
}
int main() {
    try {
        Rig r(express(family(0),42));
        genetics();optics(r);resources(r);morphology();
        std::cout<<"core OK / "<<checks<<" invariant checks\n";
    } catch(const std::exception& e) {std::cerr<<e.what()<<"\n";return 1;}
}
