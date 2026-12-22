#pragma once
#include "genetics.hpp"
#include <vector>

namespace fern {
constexpr double pi=3.141592653589793;
inline double rad(double deg) {return deg*pi/180.;}
inline double sat(double x) {return std::clamp(x,0.,1.);}
inline double smooth(double lo,double hi,double x) {
    x=sat((x-lo)/(hi-lo));return x*x*(3-2*x);
}
struct Vec {
    double x=0,y=0,z=0;
    Vec operator+(Vec b) const {return {x+b.x,y+b.y,z+b.z};}
    Vec operator-(Vec b) const {return {x-b.x,y-b.y,z-b.z};}
    Vec operator*(double s) const {return {x*s,y*s,z*s};}
    double dot(Vec b) const {return x*b.x+y*b.y+z*b.z;}
    Vec cross(Vec b) const {return {y*b.z-z*b.y,z*b.x-x*b.z,x*b.y-y*b.x};}
    double norm() const {return std::sqrt(dot(*this));}
    Vec unit() const {return *this*(1/std::max(1.e-18,norm()));}
};
inline Vec blend(Vec a,Vec b,double t) {return a+(b-a)*sat(t);}
inline double dome(double x,double y) {
    double r=1-std::pow(x/.085,2)-std::pow((y+.019)/.091,2);
    return .060*std::pow(std::max(0.,r),1.55);
}
constexpr Vec bud{.024,.003,.061};
struct Vertex {
    Vec p, color;
    double sori=0;
    double u=0,v=0;
};
using Row=std::vector<int>;
struct Mesh {
    std::string name;
    std::vector<Vertex> verts;
    std::vector<std::array<int,3>> tri;
    int forks=0, tips=0;
    Mesh(std::string label):name(std::move(label)) {}
    int add(Vertex v) {verts.push_back(v);return int(verts.size())-1;}
    void join(const Row& a,const Row& b,bool reverse=false) {
        if(a.empty()) return;
        if(a.size()!=b.size()) throw std::logic_error("broken strip");
        for(size_t i=1;i<b.size();i++) {
            int j=a[i-1],k=a[i],q=b[i-1],r=b[i];
            if(reverse) {std::swap(j,k);std::swap(q,r);}
            tri.push_back({j,k,q});tri.push_back({k,r,q});
        }
    }
    Vec areaVector(std::array<int,3> face) const {
        Vec a=verts[face[0]].p;
        return (verts[face[1]].p-a).cross(verts[face[2]].p-a)*.5;
    }
    double area() const {
        double a=0;for(auto f:tri) a+=areaVector(f).norm();return a;
    }
};
inline Row part(const Row& row,int lo,int hi) {
    return {row.begin()+lo,row.begin()+hi+1};
}
inline Vec lamina(double silver,double age,double vein,double shade) {
    Vec fresh{.57,.62,.329}, adult{.076,.201,.086};
    Vec felt=blend({.75,.767,.572},{.524,.638,.582},age);
    Vec base=blend(blend(fresh,adult,age),felt,silver);
    return blend(base,{.71,.766,.51},vein*.49)*shade;
}

// Antler axes are spatial cubic splines. Sections are perpendicular to the
// moving tangent, with the costal keel and both margins carried through forks.
struct Beam {
    Mesh& m;
    const Traits& g;
    int detail,organ;
    Vec P(double x,double y,double depth) const {
        double drift=deviate(g.seed,Leaf,11+organ);
        return {bud.x+(x-270)*.0006*(1+.018*drift),
                bud.y+(513-y)*.0006*(1+.014*drift),.001*depth};
    }
    Row sweep(const Row& root,Vec b,Vec c,Vec d,double width,double roll0,double roll1,
              double phase,double start,double finish,int key,bool end) {
        if(root.empty() || phase<=start+1e-6) return {};
        int cols=int(root.size())-1;
        Vec a=m.verts[root[cols/2]].p;
        double base=m.verts[root[cols/2]].v;
        double approx=(a-b).norm()+(b-c).norm()+(c-d).norm();
        double reach=sat((phase-start)/(finish-start));
        int rows=std::max(5,int(ceil(approx*detail*reach*330)));
        double eta=2*pi*u01(g.seed,Leaf,key,4),arc=0;
        Row prev=root;
        Vec pos=a;
        for(int k=1;k<=rows;k++) {
            double f=double(k)/rows,t=f*reach,r=1-t;
            Vec p=a*(r*r*r)+b*(3*r*r*t)+c*(3*r*t*t)+d*(t*t*t);
            arc+=(p-pos).norm();pos=p;
            Vec tangent=((b-a)*(r*r)+(c-b)*(2*r*t)+(d-c)*(t*t)).unit();
            Vec side=tangent.cross({0,0,1}).unit();
            double twist=roll0+(roll1-roll0)*smooth(.06,.91,t)+.134*sin(t*7.1+eta);
            side=(side*cos(twist)+side.cross(tangent)*sin(twist)).unit();
            Vec front=side.cross(tangent).unit();
            double w=width*g.width*(.953+.06*sin(8*t+eta));
            if(start==0) w*=.16+.84*pow(smooth(0,organ==1?.71:.8,t),.72);
            else w*=.9+.13*sin(pi*t);
            double taper=end?1.:1-smooth(.78,1.,reach);
            w*=1.-taper*.982*(1.-pow(1.-pow(f,organ==1?5.8:3.7),.62));
            Row next;
            for(int j=0;j<=cols;j++) {
                double u=double(j)/cols,q=u*2-1;
                double keel=std::exp(-q*q*107.);
                double vein=pow(.5+.5*cos(q*32-t*5+sin(11*t+q)),8.);
                double waviness=sin(15*t+4*q+eta)+.28*cos(t*31+3*q);
                double fold=.21*q*q+.052*keel+.065*q*q*waviness+.012*vein;
                Vec delta=side*(q*w*(1+.025*waviness))+front*(fold*w);
                const Vertex& at=m.verts[root[j]];
                double ease=smooth(0,.019,arc);
                Vec pt=p+blend(at.p-a,delta,ease);
                Vec silver=blend({.086,.171,.086},{.638,.708,.785},g.silver*1.14);
                double age=smooth(.01,.114,base+arc);
                Vec color=blend({.065,.056,.021},silver,age);
                color=blend(color,{.75,.754,.564},.2*keel+.078*vein);
                double sori=end && organ!=0 ? smooth(organ==1?.786:.33,organ==1?.838:.47,
                    t+.013*sin(7*q+eta))*(1-smooth(.83,1.,std::abs(q))) : 0;
                next.push_back(m.add({pt,blend(at.color,color*(.91+.05*sin(12*t+q)),ease),sori,u,arc+base}));
            }
            m.join(prev,next);prev=std::move(next);
        }
        if(end || reach<1.) {m.tips++;return {};}
        m.forks++;
        return prev;
    }
    void grow(double phase) {
        Row root;int cols=16*detail;
        Vec axis=organ==0?Vec{.58,-.815,0}:Vec{.96,-.25,0};
        Vec socket=bud+(organ==0?Vec{.004,-.0006,.001}:
                       (organ==1?Vec{.001,0,-.003}:Vec{-.002,.001,.003}));
        for(int j=0;j<=cols;j++) {
            double u=double(j)/cols;
            root.push_back(m.add({socket+axis*((2*u-1)*.00135),{.063,.054,.022},0,u,0}));
        }
        if(organ==1) {
            // A narrow fertile blade rolls over to expose its abaxial spore patch.
            sweep(root,P(333,434,76),P(317,170,111),P(420,-38,164),
                  .0116,.26,2.87,phase,0.,1.,101,true);
        } else if(organ==2) {
            auto x=sweep(root,P(271,478,103),P(286,353,140),P(295,315,169),
                       .0076,-.08,.42,phase,0.,.70,102,false);
            if(x.empty())return;
            sweep(part(x,0,cols/2),P(291,290,184),P(291,257,197),P(291,218,221),
                  .004,.42,-.32,phase,.70,1.,103,true);
            sweep(part(x,cols/2,cols),P(308,292,183),P(310,279,208),P(317,250,227),
                  .0035,.42,.74,phase,.70,.97,104,true);
        } else {
            auto x=sweep(root,P(351,475,117),P(323,400,171),P(463,340,203),
                    .0143,.15,-.33,phase,0.,.526,110,false);
            if(x.empty())return;
            double s=(g.fork-.98)*87.;
            auto left=sweep(part(x,0,cols/2),P(502,313-s,220),P(555,285-s,242),P(596,302-s,259),
                    .0112,-.35,.11,phase,.526,.757,111,false);
            if(!left.empty()) {
                sweep(part(left,0,cols/4),P(634,302-s,266),P(652,304-s,282),P(724,338-s,305),
                       .0068,.1,.89,phase,.757,.988,115,true);
                sweep(part(left,cols/4,cols/2),P(613,317-s,272),P(686,365-s,316),P(675,401-s,349),
                       .0062,.1,-.35,phase,.757,1.,116,true);
            }
            auto right=sweep(part(x,cols/2,cols),P(494,343+s,232),P(518,354+s,266),P(551,392+s,283),
                    .0114,-.24,.18,phase,.526,.752,112,false);
            if(!right.empty()) {
                sweep(part(right,0,cols/4),P(577,411+s,294),P(607,443+s,320),P(612,509+s,316),
                      .0069,.22,.87,phase,.752,.995,117,true);
                sweep(part(right,cols/4,cols/2),P(559,432+s,308),P(564,474+s,352),P(534,515+s,375),
                      .0062,.22,-.46,phase,.752,.972,118,true);
            }
        }
    }
};
inline Mesh antler(const Traits& g,double fraction,int detail,int id) {
    Mesh m("antler_"+std::to_string(id));
    Beam{m,g,detail,id}.grow(id==0?fraction:1.);
    return m;
}
}
