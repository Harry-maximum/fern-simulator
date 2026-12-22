#pragma once
#include "shield.hpp"

namespace fern {
inline Vec lampDirection(double lamp,double board) {
    double a=rad(lamp-board);
    return {sin(a),0,cos(a)};
}
inline double dli(double light,int hours) {return light*hours*.0036;}
// Fixed simulation resolution. Integrate area into 16 bins of incidence;
// illumination affects this operator, camera and render tessellation do not.
struct Capture {
    double area=0;
    std::array<double,16> patches{};
    Capture(const Mesh& m,Vec lamp,double shade) {
        for(auto f:m.tri) {
            Vec n=m.areaVector(f);
            double a=n.norm(); area+=a;
            if(a==0) continue;
            double facing=std::max(0.,n.dot(lamp)/a)*shade;
            double b=sat(facing)*15.;
            int j=int(b);
            patches[j]+=(1.-(b-j))*a;
            if(j<15) patches[j+1]+=(b-j)*a;
        }
    }
    Capture()=default;
};
struct Spectrum {
    // units are m2 per incidence bin
    std::array<double,16> bins{};
    double area() const {double a=0; for(double b:bins) a+=b;return a;}
    void add(const Capture& c,double scale) {
        for(int i=0;i<16;i++) bins[i]+=scale*c.patches[i];
    }
};
struct OrganTable {
    static constexpr int steps=48;
    std::array<Capture,steps+1> data;
    double area(double p) const {
        int i=std::min(steps-1,int(p*steps));
        return data[i].area+(p*steps-i)*(data[i+1].area-data[i].area);
    }
    void collect(Spectrum& s,double p,double weight) const {
        int i=std::min(steps-1,int(p*steps));
        s.add(data[i],weight*(1-(steps*p-i)));
        s.add(data[i+1],weight*(steps*p-i));
    }
    double advance(double p,double allowed) const {
        if(allowed<=0 || p>=1) return p;
        double target=area(p)+allowed;
        if(target>=area(1)-1e-12) return 1;
        for(int i=int(p*steps);i<steps;++i) {
            if(data[i+1].area>=target)
                return (i+(target-data[i].area)/(data[i+1].area-data[i].area))/steps;
        }
        return 1;
    }
};
struct Rig {
    Traits traits;
    Capture mature1,mature2;
    OrganTable shieldLeaf,antlerLeaf;
    explicit Rig(Traits g,double lampDegrees=0,double boardDegrees=0):traits(g) {
        Vec lamp=lampDirection(lampDegrees,boardDegrees);
        mature1=Capture(antler(g,1,1,1),lamp,1.);
        mature2=Capture(antler(g,1,1,2),lamp,.93);
        // Linear interpolation across phase knots. Fix a small discretization
        // decrease at the very end by keeping the previous shape's photo proxy.
        for(int i=0;i<=OrganTable::steps;i++) {
            double p=double(i)/OrganTable::steps;
            auto build=[i,lamp](OrganTable& tab,const Mesh& m,double transmission) {
                tab.data[i]=Capture(m,lamp,transmission);
                if(i && tab.data[i].area<tab.data[i-1].area) tab.data[i]=tab.data[i-1];
            };
            build(shieldLeaf,shield(g,p,1),.85);
            build(antlerLeaf,antler(g,p,1,0),1.);
        }
    }
    Spectrum sample(Stage s) const {
        Spectrum out;
        out.add(mature1,1.);out.add(mature2,1.);
        shieldLeaf.collect(out,s.shield,.15+.85*smooth(.05,.85,s.shield));
        antlerLeaf.collect(out,s.antler,.1+.9*smooth(.1,.82,s.antler));
        // A retained, already brown shield is present but not assimilating.
        return out;
    }
};
}
