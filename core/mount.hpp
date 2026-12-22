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
            double grain=.89+.083*sin(t)+.043*cos(3.7*t)+.09*u01(37,Surface,i+cols*j);
            double wear=.59+.141*cos(122*x+v)+.139*sin(88*x-v*6)+.071*cos(t*1.38);
            double z=-std::max(0.,.002-std::min({.0935-std::abs(x),.058-y,y+.132}));
            row.push_back(m.add({{x,y,z},blend({.321,.179,.125},{.695,.51,.442},wear)*grain,0,u,v}));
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
    int c=m.add({{0,0,-.012},{.365,.203,.154}});
    for(size_t i=1;i<back.size();i++)m.tri.push_back({c,back[i],back[i-1]});
    return m;
}
inline Mesh medium(int detail) {
    Mesh m("sphagnum");Row last;
    int n=55*detail;
    for(int j=0;j<=n;j++) {
        Row row;
        for(int i=0;i<=n;i++) {
            double a=(2.*i/n-1), b=(2.*j/n-1);
            double x=a*sqrt(1.-.486*b*b), y=b*sqrt(1.-.486*a*a);
            double r=std::hypot(x,y),w=atan2(y,x);
            double noise=1+smooth(.56,1.,r)*(.047*sin(12*w)+.025*sin(33*w+2)+.02*cos(67*w));
            x=x*noise*.082;
            y=y*noise*.079-.031;
            double t=u01(51,Surface,j*(n+1)+i);
            double q=.39+.22*sin(x*237+y*194)+.17*cos(135*y-149*x);
            double lump=.34+.13*cos(y*689+x*283)+.14*sin(x*692-y*917)+.36*t;
            auto colour=blend({.027,.021,.011},{.185,.198,.052},q*(.19+1.2*t));
            colour=blend(colour,{.516,.429,.257},smooth(.54,.88,lump)*(.27+.65*t));
            double z=std::max(.0001,dome(x,y)-.0017*(1-t));
            z+=smooth(.51,.97,r)*(.002+.021*lump+.003*sin(11*w))*(1.-smooth(.91,1.01,r));
            row.push_back(m.add({{x,y,z},colour}));
        }
        m.join(last,row);last=std::move(row);
    }
    return m;
}
}
