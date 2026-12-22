#pragma once
#include "surface.hpp"

namespace fern {
inline Mesh shield(const Traits& g,double stage,int detail,bool old=false) {
    // Polar sheet. Its attached part follows the substrate, the superior margin
    // lifts away from it. The blade strips below share that free edge.
    Mesh m(old?"shield_old":"shield_new");
    const int per=8*detail, n=22*per, rows=27*detail;
    const double radius=old?1.:.14+.86*smooth(0.,.72,stage);
    Row last;
    for(int j=0;j<=rows;j++) {
        double t=.015+.985*j/rows;
        Row row;
        for(int k=0;k<=n;k++) {
            double sector=double(k)/per;
            double a=rad(-127.+sector*10.18);
            double fissures=std::pow(.5+.5*sin(sector*2*pi-1.5),1.5);
            double lower=1.-smooth(.33,.83,a);
            double waviness=.067*sin(7*a)+.041*sin(16*a+.5)+.03*cos(26*a+.32)+
                (.07*fissures+.043*sin(33*a)+.056*cos(9*a))*lower;
            double r=(.085+.025*cos(a)+.012*sin(a))*
                (1+waviness*std::pow(t,4.0))*t*radius;
            double x=.024-r*cos(a), y=.003+r*sin(a);
            if(old) {x=.019+(.024-x)*.516;y-=.006;}
            double free=smooth(.008,.086,y)*smooth(.12,.75,a);
            double path=sector+.26*sin(4*t+3*a)+.096*cos(8*t-7*a);
            double ridge=std::pow(.5+.5*cos(2*pi*(path+.5)),9);
            double veins=std::pow(.5+.5*sin(5.1*path*pi+1.4*sin(6*t+a*19)),7);
            double folds=(.52+.27*cos(5.1*a+3*t)+.18*sin(14*a-5*t)+.077*sin(27*a+4*t));
            double z=dome(x,y)+(old?.001:.0026)+(.003*folds+.00026*ridge+
                      .000092*veins)*t*radius;
            double lift=(old?.012:.046)+.012*sin(4*a)+.009*cos(13*a+t);
            z+=free*std::max(.0007,lift)+.004*t*t*t*lower*radius*(.55+.45*sin(11*a)*cos(9*a));
            if(old) z=dome(x,y)+.0007+.31*(z-dome(x,y)-.001);
            if(!old) z+=.006*t*t*(1-smooth(.1,.8,stage));
            double tint=.907+.085*folds+.02*fissures+.027*cos(41*a+2.71*t);
            Vec c=old ? blend({.129,.055,.023},{.355,.217,.106},.37+ridge*.28+veins*.2+folds*.15)
                      : lamina(g.silver*1.09,.13+.76*t,.56*ridge+.28*veins,tint);
            row.push_back(m.add({{x,y,z},c,0,sector/22.,t*.09}));
        }
        m.join(last,row,old);last=std::move(row);
    }
    if(old) return m;
    // Unpaired fingers are interleaved with long forked ones, from left to right.
    const double reach[]={.036,.096,.137,.063,.142,.156,.183,.132};
    const double yaw[]={-62,-52,-39,-23,-24,-9,0,14};
    for(int i=0;i<8;i++) {
        double phase=.38+.028*(i%4);
        double amount=smooth(phase,.95+.015*(i%4),stage);
        if(amount<.001) continue;
        int path=200+i;
        double drift=deviate(g.seed,Leaf,path);
        double a=rad(yaw[i]+drift*2.);
        double depth=.035+.15*cos(3.63*i)+.038*drift;
        double length=reach[i]*g.crown*(1+.031*drift);
        int cut=(i==0 || i==3 || i==7) ? 0 : 1;
        Row root=part(last,(i+14)*per,(i+15)*per);
        double w=.0084*(.91+.23*u01(g.seed,Leaf,path,5))*g.width;
        Blade{m,g,detail,false}.grow(root,Vec{sin(a),cos(a),depth}.unit(),
              length*(cut?.75:1.),w,rad((i%3-1)*12-3),.11*sin(3.1*i+.6),
              .59*sin(i*5.-2),length*amount,cut,path,true);
    }
    return m;
}
struct Stage {double shield=.098, antler=.065;};
inline std::vector<Mesh> plantMeshes(const Traits& g,Stage s,int detail) {
    std::vector<Mesh> out;
    out.push_back(shield(g,s.shield,detail));
    out.push_back(shield(g,1.,detail,true));
    for(int i:{0,1,2}) out.push_back(antler(g,s.antler,detail,i));
    return out;
}
}
