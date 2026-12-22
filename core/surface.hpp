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
// Each child starts with the actual parent indices including a shared saddle.
// A short Hermite-like transition carries position and cross section to its own frame.
struct Blade {
    Mesh& m;
    const Traits& g;
    int detail;
    bool fertile;
    void grow(Row root,Vec direction,double length,double halfWidth,double bend,
              double lift,double roll,double visible,int splits,int path,bool crown=false) {
        if(visible<1e-7) return;
        int cols=int(root.size())-1;
        Vec origin=m.verts[root[cols/2]].p;
        double start=m.verts[root[cols/2]].v;
        double sign=path%2?1.:-1.;
        double offset=3*u01(g.seed,Leaf,path,3);
        double len=std::min(length,visible);
        bool terminal=!splits || visible<length+1e-7;
        int rows=std::max(4,int(std::ceil(len*detail*295)));
        Vec center=origin,dir=direction.unit();
        Row last=root;
        for(int k=1;k<=rows;k++) {
            double s=len*k/rows,t=s/length, f=double(k)/rows;
            double a=bend*t+(crown?.063:.101)*(sin(5.5*t+offset)-sin(offset))+.022*sin(t*12+offset);
            dir=Vec{direction.x*cos(a)+direction.y*sin(a),
                    direction.y*cos(a)-direction.x*sin(a),direction.z+lift*t}.unit();
            center=center+dir*(len/rows);
            Vec axis=dir.cross({0,0,1}).unit();
            double angle=roll*sin(t*1.85)+.175*sin(5.5*t+offset);
            axis=(axis*cos(angle)+axis.cross(dir)*sin(angle)).unit();
            Vec face=axis.cross(dir);
            double w=halfWidth*(1+.05*sin(9*t+offset));
            if(splits) w*=crown ? .78+.21*t : .22+.84*std::pow(t,.74);
            else w*=crown ? (.78+.31*pow(t,3)) : (.94+.16*sin(2*t));
            double taper=splits?1-smooth(length*.81,length,visible):1.;
            w*=1-taper*(crown?.43:.965)*(1-std::pow(1-std::pow(f,crown?4.:3.9),crown?.91:.55));
            double ease=smooth(0,.023,s);
            Row row;
            for(int j=0;j<=cols;++j) {
                double u=double(j)/cols,q=2*u-1,edge=std::abs(q);
                double rib=std::exp(-q*q*72);
                double fluting=.035*sin(8*q+offset+3*t)+.075*sin(13*t+q*4+offset)*edge*edge;
                Vec delta=axis*(q*w*(1+.022*sin(25*t+offset+q*2)))+
                    face*(w*(.20*q*q+.078*rib+fluting));
                const auto& old=m.verts[root[j]];
                Vec p=center+blend(old.p-origin,delta,ease);
                if(crown && !splits) {
                    // Shallow, secondary marginal clefts on selected fingers
                    double lobes=path%3==0?3.:2.;
                    double notch=pow(.5+.5*cos(2*pi*lobes*u),2.);
                    p=p-dir*(.0023*smooth(.55,1.,f)*notch*std::min(1.,len/.039));
                }
                if(crown) p.z=std::max(p.z,dome(p.x,p.y)+.0023);
                double vein=.57*rib+.26*std::pow(.5+.5*cos(q*24-t*3.),8);
                double light=(.94+.083*edge+.034*sin(t*8+offset)+.014*sin(q*25+3*t));
                Vec c=lamina(g.silver*(crown?1.15:.88),crown?.86:1,vein,light);
                double spore=(!splits && fertile)?smooth(.32,.47,t)*(1-smooth(.82,.99,edge)):0.;
                row.push_back(m.add({p,blend(old.color,c,ease),spore,u,start+s}));
            }
            m.join(last,row); last=std::move(row);
        }
        if(terminal) { m.tips++;return; }
        m.forks++;
        for(int j=0;j<2;j++) {
            double side=j?1:-1;
            double divergence=(crown?.156:(splits==2?.248:.199))*g.fork;
            Vec d=(dir+dir.cross({0,0,1}).unit()*(divergence*side)+
                  Vec{0,0,side*(crown?.091:.123)}).unit();
            double ratio=(crown?.282:(splits==2?.77:1.16))*
                         (.925+.145*u01(g.seed,Leaf,path*2+j,4));
            grow(part(last,j*cols/2,(j+1)*cols/2),d,length*ratio,
                 halfWidth*(crown?.475:(splits==2?.87:.61)),
                 side*(crown?.13:.132)+sign*.045,crown?.02:.195,side*.67,
                 visible-length,splits-1,path*2+j,crown);
        }
    }
};
inline Mesh antler(const Traits& g,double fraction,int detail,int id) {
    Mesh m("antler_"+std::to_string(id));
    // The first is a developing antler. The other two are mature reference organs.
    double yaw=rad(id==0?44:(id==1?5:56));
    Vec base=bud+Vec{id==0?.001:(id==1?-.004:.005),.000,id==2?-.001:.003*id};
    Vec d{sin(yaw),cos(yaw),id==0?.86:(id==1?.39:.34)};
    Vec right=d.cross({0,0,1}).unit();
    int n=detail*16; Row root;
    for(int i=0;i<=n;i++) {
        double u=double(i)/n;
        root.push_back(m.add({base+right*((2*u-1)*.0022),{.075,.088,.031},0,u,0}));
    }
    double scale=1.+.022*deviate(g.seed,Leaf,id+11);
    int levels=id==0?2:1;
    double len=(id==0?.15:(id==1?.178:.142))*scale;
    double visible=id==0?.432*fraction:1.;
    Blade{m,g,detail,id!=0}.grow(root,d,len,.0162*g.width,
         id==0?-.56:(id==1?.15:.49),id==0?-.25:(id==1?-.18:.23),
         id==0?-.48:(id==1?.83:-.91),visible,levels,10+id);
    return m;
}
}
