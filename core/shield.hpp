#pragma once
#include "crown.hpp"

namespace fern {
inline Mesh olderShield(int detail) {
    Mesh m("shield_old");
    Row last;
    for(int j=0;j<=21*detail;j++) {
        double t=.025+.975*j/(21*detail);
        Row row;
        for(int i=0;i<=110*detail;i++) {
            double u=double(i)/(110*detail), a=rad(-117.+222*u);
            double r=.038*(1+.09*sin(6*a)+.03*cos(23*a)+.018*sin(58*a))*t;
            double x=.018+r*cos(a),y=-.009+r*sin(a)*.98;
            double z=dome(x,y)+.00085+.00057*t*t*(1+cos(9*a+t));
            Vec c=blend({.328,.244,.16},{.714,.551,.374},.53+.15*cos(31*a+t*5)+.076*cos(108*a));
            row.push_back(m.add({{x,y,z},c,0,u,.05*t}));
        }
        m.join(last,row,true);last=std::move(row);
    }
    return m;
}
inline Mesh shield(const Traits& g,double stage,int detail,bool old=false) {
    using namespace sculpt;
    if(old) return olderShield(detail);
    Mesh m("shield_new");
    const Shape shape{g,stage};
    // Angular knots trace the large basal lobes, unequal sinuses and fine spurs.
    // The terminal station and the free margin have a shared row of vertices.
    const std::vector<std::pair<double,double>> key{
        {-119,57},{-111,89},{-105,118},{-99,145},{-93,148},{-89,151},
        {-84,149},{-79,141},{-74,166},{-72,162},{-70,171},{-65,148},{-61,136},
        {-57,141},{-53,160},{-51,177},{-47,171},{-43,148},{-39,155},
        {-36,167},{-33,145},{-30,132},{-27,136},{-24,126},{-20,116},
        {-15,115},{-11,128},{-8,146},{-5,150},{-1,155},{3,164},
        {6.4,171},{7.5,149},{10,146},{12.5,153},{14,133},{16,122},
        {21,124},{24,133},{26,139},{28,150},{31.5,185},{33,159},{35,154},
        {36.2,163},{38,173},{39.5,191},{41,181},{42.2,186},{43.7,177},
        {45,std::hypot(130.,130.)}
    };
    std::vector<Vec> rim;
    for(size_t i=1;i<key.size();i++) {
        auto [a,b]=key[i-1];auto [c,d]=key[i];
        int steps=std::max(4,int(ceil((c-a)*.82)))*detail;
        double pre=i>1?key[i-2].second:b;
        double post=i+1<key.size()?key[i+1].second:d;
        for(int k=0;k<steps;k++) {
            double t=double(k)/steps;
            double angle=rad(a+(c-a)*t);
            double r=hermite(pre,b,d,post,t,1,1);
            r+=.76*sin(angle*87.)+.53*sin(angle*127.);
            rim.push_back({originX-r*cos(angle),originY-r*sin(angle),0.});
        }
    }
    const std::vector<double> edge={140,164,198,222,273,288};
    const int widths[]={16,28,7,68,14};
    std::vector<int> cuts;
    for(int i=0;i<5;i++) {
        int steps=widths[i]*detail;
        cuts.push_back(int(rim.size()));
        for(int j=0;j<steps;j++)
            rim.push_back({edge[i]+(edge[i+1]-edge[i])*j/steps,joinY,0.});
    }
    cuts.push_back(int(rim.size()));
    rim.push_back({edge.back(),joinY,0.});
    double r=shape.radius();
    Row last;
    int rows=detail*34;
    for(int j=0;j<=rows;j++) {
        double t=.012+.988*j/rows;
        Row row;
        for(size_t i=0;i<rim.size();i++) {
            double x=originX+t*(rim[i].x-originX),y=originY+t*(rim[i].y-originY);
            double a=atan2(originY-y,originX-x);
            double length=std::hypot(x-originX,y-originY);
            double path=a+.064*sin(4*a+length*.028)+.017*sin(13*a-length*.067);
            double vein=pow(.5+.5*cos(path*59+sin(a*17+length*.031)),9);
            double stria=pow(.5+.5*cos(path*137+length*.077),4);
            double lift=smooth(470.,joinY,y);
            double curl=.55+.29*cos(10*a+t*4)+.16*sin(25*a-t*7);
            Vec p{bud.x+(x-originX)*unit*r,bud.y+(originY-y)*unit*r,0.};
            double radial=smooth(3.,143.,length);
            double base=dome(p.x,p.y)+.0055+r*(.00024*vein+.000062*stria+.00167*curl)*radial;
            base+=r*smooth(65.,161.,length)*(.006+.004*cos(6*a+length*.024)+.0027*cos(13*a));
            base+=.006*smooth(116,169,length)*sin(22*a+4*radial);
            double lobes=smooth(96.,147.,length);
            base+=lobes*(.0025*sin(31*a+.06*length)+.0012*cos(46*a-.076*length));
            base+=.0069*exp(-pow((x-119)/24.,2.)-pow((y-514)/22.,2.));
            base+=.011*exp(-pow((x-300)/21.,2.)-pow((y-585)/23.,2.));
            base+=.006*radial*(1-smooth(.09,.73,stage));
            p.z=std::max(dome(p.x,p.y)+.0027,base*(1-lift)+.001*rootZ(x)*lift);
            Vec c=shape.color(x,y,.75*vein+.23*stria);
            c=c*(1.024+.046*curl-.059*smooth(584,674,y));
            row.push_back(m.add({p,c,0,double(i)/(rim.size()-1),length*unit*r}));
        }
        m.join(last,row);last=std::move(row);
    }
    if(shape.upperLimit()<joinY-.04) Crown{m,shape,detail}.draw(last,cuts,edge);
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
