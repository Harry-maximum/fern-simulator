#pragma once
#include "capture.hpp"

namespace fern {
// Holtum & Winter 1999, Fig 3. Whole-night net loss, not gross respiration.
// Normalize a smooth interpolant to the measured integral for 12 h at 23 C.
inline double nightLoss(int hour,int nightLength) {
    double base=9.9/12.;
    double x=(hour+.5)/nightLength;
    double dip=std::max(0.,1.-std::abs(x-.333333333333)*3.);
    return base-.75*dip; // mmol CO2 m^-2 h^-1; integrates to 6.9 over 12 steps
}
inline double lightResponse(double I) {
    constexpr double apparentDayNet=(3./.033+9.9)/43.2; // approximate inference, not raw data
    constexpr double half=150.; // scenario assumption
    return (apparentDayNet+.2)*(300+half)/300 *I/(I+half);
}
inline double waterResponse(double relativeLoss) {
    // Shape prior from Rut 2008 P. bifurcatum. Reservoir equivalence unverified.
    return sat((1.-relativeLoss)/.45)*std::exp(std::log(1.3/3.2)*sat(relativeLoss)/.30);
}
inline double stomatalResponse(double relativeLoss) {
    return sat((1.-relativeLoss)/.45)*std::exp(std::log(115./160.)*sat(relativeLoss)/.30);
}
inline double hydratedGross(double gross,double relativeLoss) {
    // Apply the empirical ratio to net carbon, while still allowing respiration in the dark.
    double r=waterResponse(relativeLoss);
    double base=std::min(.2,gross);
    return (gross-base)*r+base*sat((1.-relativeLoss)/.45);
}
struct Scenario {
    double ppfd=300, humidity=.65, water=65, feed=120, variability=0;
    int hours=12, skipDays=0, interval=3;
    bool inhibit=true;
    double diffuse=.16;
};
struct Stocks {
    // Water in ml, N equivalents and C in mg. Transfers do not alter totals.
    double film=0, moss=76, tissue=31;
    double slow=0, solution=1., mobile=3, bound=0;
    double carbon=23;
    double water() const {return film+moss+tissue;}
    double nitrogen() const {return slow+solution+mobile+bound;}
};
struct State {
    int tick=0;
    Stage leaf;
    Stocks stock;
    double damage=0, overload=0, hypoxia=0, gust=0, turgorSum=0;
    int wet=0;
};
struct Flux {
    double water=0, fertilizer=0, infiltration=0, drainage=0, evap=0, uptake=0, transp=0;
    double release=0, leach=0, rootN=0, buildN=0;
    double light=0, gross=0, maintenance=0, unpaid=0, buildC=0, surplus=0, over=0, waterLoss=0;
    double expansion=0, demand=0, shortN=0, shortC=0, potentialGross=0;
};
struct Input {double water=0, fertilizer=0;};
inline Input forcing(int tick,const Scenario& env) {
    int d=tick/24;
    return {(d>=env.skipDays && (d-env.skipDays)%env.interval==0 && tick%24==0)?env.water:0.,
            tick==0?env.feed:0.};
}
inline double draw(double& stock,double amount) {
    double n=std::clamp(amount,0.,stock);stock-=n;return n;
}
inline void waterHour(State& s,Flux& f,double area,double relativeLight,double vpd) {
    auto& b=s.stock;
    b.film+=f.water;
    double intercept=std::min(2.,b.film*.12);
    f.infiltration=draw(b.film,b.film-intercept);
    b.moss+=f.infiltration;
    f.drainage=draw(b.moss,b.moss-165);
    f.drainage+=draw(b.moss,(b.moss-134)*.18);
    s.wet=b.moss>143?s.wet+1:0;
    s.hypoxia=sat(s.hypoxia+(s.wet>18?.015:-.005));
    double demand=(.27+.17*relativeLight)*vpd;
    f.evap=draw(b.film,demand);
    f.evap+=draw(b.moss,(demand-f.evap)*std::sqrt(b.moss/165.));
    double supply=2.75*sat((b.moss-5)/35.)*(1-.75*s.hypoxia);
    f.uptake=draw(b.moss,std::min(32.-b.tissue,supply));
    b.tissue+=f.uptake;
    double open=stomatalResponse(1-b.tissue/32.);
    f.transp=draw(b.tissue,area*vpd*(.95+14*relativeLight*open));
    f.waterLoss=sat(1-b.tissue/32.);
    // History changes slowly on rewetting.
    s.damage=sat(s.damage+.008*sat((f.waterLoss-.3)/.5)-.0012);
    s.turgorSum+=sat((.48-f.waterLoss)/.38);
}
inline void nutrients(Stocks& b,Flux& f) {
    b.slow+=f.fertilizer;
    f.release=draw(b.slow,b.slow*.0012*sat(b.moss/70));
    b.solution+=f.release;
    f.leach=draw(b.solution,b.solution*f.drainage/std::max(1.,b.moss+f.drainage));
    double concentration=b.solution/std::max(1.,b.moss);
    f.rootN=draw(b.solution,.115*sat(b.moss/45.)*concentration/(.031+concentration)*sat((14-b.mobile)/4));
    b.mobile+=f.rootN;
}
inline void allocate(State& s,Flux& f,const Rig& rig) {
    auto& b=s.stock;
    auto& p=s.leaf;
    double growth=s.turgorSum/24.*rig.traits.vigor;
    s.turgorSum=0;
    // An expanding shield has priority. The next antler is already initiated.
    double targetS=std::min(1.,p.shield+growth*.017);
    double targetA=std::min(1.,p.antler+growth*(.006+.016*smooth(.4,.85,p.shield)));
    double ds=rig.shieldLeaf.area(targetS)-rig.shieldLeaf.area(p.shield);
    double da=rig.antlerLeaf.area(targetA)-rig.antlerLeaf.area(p.antler);
    constexpr double carbonPerArea=24500, nitrogenPerArea=1000; // assumed mg / m^2
    f.demand=std::max(0.,ds+da);
    double carbonBudget=std::max(0.,b.carbon-4.)/carbonPerArea;
    double nBudget=b.mobile/nitrogenPerArea;
    f.shortN=std::max(0.,f.demand-nBudget);
    f.shortC=std::max(0.,f.demand-carbonBudget);
    f.expansion=std::min({f.demand,carbonBudget,nBudget});
    if(f.demand<=0) { if(growth>0) p={targetS,targetA}; return; }
    if(f.expansion<=0) return;
    double ratio=f.expansion/f.demand;
    Stage next{ratio>=1?targetS:rig.shieldLeaf.advance(p.shield,ds*ratio),
               ratio>=1?targetA:rig.antlerLeaf.advance(p.antler,da*ratio)};
    f.buildC=draw(b.carbon,f.expansion*carbonPerArea);
    f.buildN=draw(b.mobile,f.expansion*nitrogenPerArea);
    b.bound+=f.buildN;
    p=next;
}
inline Flux step(State& s,const Rig& rig,const Scenario& env,Input event) {
    if(event.water<0 || event.fertilizer<0 || env.hours<0 || env.hours>24)
        throw std::invalid_argument("invalid forcing");
    int h=s.tick%24;
    Flux f; f.water=event.water;f.fertilizer=event.fertilizer;
    auto& b=s.stock;
    if(!h) s.gust=.73*s.gust+.683*deviate(rig.traits.seed,Air,s.tick/24);
    double lamp=h<env.hours?env.ppfd*std::clamp(1+env.variability*s.gust,.5,1.5):0.;
    Spectrum view=rig.sample(s.leaf);
    double area=view.area();
    double waterLimited=0;
    for(int i=0;i<16;i++) {
        double I=lamp*(env.diffuse+(1.-env.diffuse)*i/15.);
        f.light+=I*view.bins[i]/area;
        f.potentialGross+=view.bins[i]*lightResponse(I)*43.2; // mg C per hour
        f.over+=std::max(0.,I-650.)*view.bins[i]/area;
    }
    s.overload=sat(s.overload+f.over/45000.-.002);
    double vpd=(h<env.hours?3.78:2.81)*(1-env.humidity);
    waterHour(s,f,area,f.light/(130+f.light),vpd);
    nutrients(b,f);
    double nEffect=.6+.4*sat(b.mobile/2.5);
    double photoStress=env.inhibit?1-.42*s.overload:1.;
    for(int i=0;i<16;i++) {
        double I=lamp*(env.diffuse+(1.-env.diffuse)*i/15.);
        waterLimited+=view.bins[i]*hydratedGross(lightResponse(I),f.waterLoss)*43.2;
    }
    f.gross=waterLimited*nEffect*(1-.35*s.damage)*photoStress;
    b.carbon+=f.gross;
    double cost=(h<env.hours?.2*43.2:12*nightLoss(h-env.hours,24-env.hours))*area;
    f.maintenance=draw(b.carbon,cost);
    f.unpaid=cost-f.maintenance;
    if(h==23) allocate(s,f,rig);
    f.surplus=draw(b.carbon,b.carbon-145.);
    ++s.tick;
    return f;
}
inline Flux step(State& s,const Rig& rig,const Scenario& env) {
    return step(s,rig,env,forcing(s.tick,env));
}
inline void advance(State& s,const Rig& rig,const Scenario& env,int tick) {
    while(s.tick<tick) step(s,rig,env);
}
}
