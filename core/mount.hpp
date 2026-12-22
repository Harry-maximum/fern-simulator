#pragma once
#include "shield.hpp"
namespace fern {
inline Mesh wood() {
    Mesh m("walnut");
    Row last;
    constexpr int cols=128,rows=160;
    for(int j=0;j<=rows;j++) {
        double v=double(j)/rows, y=-.132+.19*v;
        Row row;
        for(int i=0;i<=cols;i++) {
            double u=double(i)/cols,x=(u-.5)*.187;
            double t=790*x+1.34*sin(89*x+6*v)+.6*sin(115*x+v*12);
            double grain=.69+.12*sin(t)+.082*cos(3.7*t)+.09*u01(37,Surface,i+cols*j);
            double z=-std::max(0.,.002-std::min({.0935-std::abs(x),.058-y,y+.132}));
            row.push_back(m.add({{x,y,z},Vec{.147,.073,.035}*grain,0,u,v}));
        }
        m.join(last,row);last=std::move(row);
    }
    Row edges;
    for(int i=0;i<cols;i++) edges.push_back(i);
    for(int j=0;j<rows;j++) edges.push_back(j*(cols+1)+cols);
    for(int i=cols;i>0;i--) edges.push_back(rows*(cols+1)+i);
    for(int j=rows;j>0;j--) edges.push_back(j*(cols+1));
    edges.push_back(0);Row back;
    for(int k:edges) {
        auto b=m.verts[k];b.p.z=-.012;
        back.push_back(m.add(b));
    }
    m.join(back,edges);
    int c=m.add({{0,0,-.012},{.09,.044,.02}});
    for(size_t i=1;i<back.size();i++)m.tri.push_back({c,back[i],back[i-1]});
    return m;
}
inline Mesh medium(int detail) {
    Mesh m("sphagnum");Row last;
    int n=55*detail;
    for(int j=0;j<=n;j++) {
        Row row;
        for(int i=0;i<=n;i++) {
            double x=(double(i)/n-.5)*.178,y=(double(j)/n-.5)*.18-.028;
            double t=u01(51,Surface,j*(n+1)+i);
            double q=.45+.17*sin(x*237+y*194)+.12*cos(135*y-149*x);
            auto colour=blend({.049,.039,.009},{.30,.242,.095},q*(.42+.75*t));
            double z=dome(x,y)-.0009*(1-t);
            row.push_back(m.add({{x,y,z},colour}));
        }
        m.join(last,row);last=std::move(row);
    }
    return m;
}
}
