#pragma once
#include "surface.hpp"

namespace fern::sculpt {
// Station coordinates in the 460 x 720 survey frame. Depth is an independent
// artistic estimate in mm, positive away from the mount. No texture projection.
constexpr double joinY=383., originX=270., originY=513., unit=.0006;
inline double rootZ(double x) {
    return 42.+5.4*std::cos((x-145.)*.059)+4.*std::sin(x*.094);
}
struct Shape {
    const Traits& g;
    double stage;
    double radius() const {return .128+.872*smooth(0.,.56,stage);}
    double upperLimit() const {return joinY-331.*smooth(.42,1.,stage);}
    Vec position(double x,double y,double z) const {
        double q=sat((joinY-y)/324.);
        double h=smooth(0.,.45,q);
        // Connected distortions are the same on both sides of a shared edge.
        x+=(x-223.)*(g.fork-.98)*h*.51 + q*3.2*deviate(g.seed,Leaf,217);
        x+=h*1.9*sin(y*.041+x*.034+6*u01(g.seed,Leaf,302));
        y-=(joinY-y)*(.68*(g.crown-1.0)+.016*deviate(g.seed,Leaf,219));
        z+=h*(2.5*sin(y*.038+x*.057)+1.4*deviate(g.seed,Leaf,220));
        Vec p{bud.x+unit*(x-originX)*radius(),bud.y+unit*(originY-y)*radius(),z*.001};
        p.z=std::max(p.z,dome(p.x,p.y)+.0027);
        return p;
    }
    Vec color(double x,double y,double rib,double tip=0.) const {
        double age=smooth(0.,172.,std::hypot(x-originX,y-originY));
        double shade=1.009+.043*sin(.037*x+.026*y)+.025*sin(.082*y-.014*x)+.014*sin(.153*x-.056*y);
        double chill=smooth(406.,263.,y);
        Vec young=blend({.86,.732,.392},{.218,.316,.212},age);
        Vec white=blend(blend({.992,.922,.682},{.696,.77,.632},age),
                        {.715,.81,.807},chill);
        Vec tone=blend(young,white,.14+g.silver*.95+tip*.08-.10*smooth(574.,661.,y));
        double blush=smooth(147,23,std::hypot(x-211.,y-493.));
        tone=blend(tone,{.999,.899,.587},.49*blush);
        return blend(tone,{.98,.968,.799},rib*.57)*shade;
    }
};

struct Section {
    double y, left, right, nearL, nearR;
};
struct Strip {
    Row indices;
    Section end;
    explicit operator bool() const {return !indices.empty();}
    Strip slice(int lo,int hi) const {
        double n=double(indices.size()-1);
        auto linear=[&](int i,double l,double r){return l+(r-l)*(i/n);};
        return {part(indices,lo,hi),{end.y,linear(lo,end.left,end.right),linear(hi,end.left,end.right),
                   linear(lo,end.nearL,end.nearR),linear(hi,end.nearL,end.nearR)}};
    }
};
inline double hermite(double a,double b,double c,double d,double f,double pre,double post) {
    auto slope=[](double u,double v) {return u*v<=0.?0.:2*u*v/(u+v);};
    double s=slope((b-a)*pre,c-b),t=slope(c-b,(d-c)*post);
    return b+(c-b)*f*f*(3.-2.*f)+f*(1.-f)*((1.-f)*s-f*t);
}
struct Crown {
    Mesh& m;
    Shape shape;
    int detail;

    // The cut is a real shared vertex, not two intersecting ribbons.
    std::pair<Strip,Strip> split(const Strip& s,double fraction) {
        int last=int(s.indices.size())-1;
        int k=std::clamp(int(std::round(last*fraction)),2,last-2);
        ++m.forks;
        return {s.slice(0,k),s.slice(k,last)};
    }

    // Each band interpolates both free edges and their separate depth profiles.
    // teeth == 0 continues at a saddle, 1 is a lance, 2/3 are shallow distal lobes.
    Strip band(const Strip& from,std::initializer_list<Section> stations,int teeth,int id) {
        if(!from || shape.upperLimit()>=from.end.y) return {};
        std::vector<Section> keys{from.end};
        keys.insert(keys.end(),stations);
        Row last=from.indices;
        int cols=int(last.size())-1;
        const double cap=keys.back().y;
        double eta=2*pi*u01(shape.g.seed,Leaf,id,6);
        double depth=m.verts[last[cols/2]].v;
        double top=std::max(cap,shape.upperLimit());
        for(int k=1;k<int(keys.size());k++) {
            Section b=keys[k-1],c=keys[k];
            Section a=k>1?keys[k-2]:b,d=k+1<int(keys.size())?keys[k+1]:c;
            if(k==1) {a.left=2*b.left-c.left;a.right=2*b.right-c.right;a.y=b.y+(b.y-c.y);}
            if(k+1==int(keys.size())) {d.left=2*c.left-b.left;d.right=2*c.right-b.right;d.y=c.y-(b.y-c.y);}
            double segment=b.y-std::max(c.y,top);
            if(segment<1e-5) break;
            double span=b.y-c.y;
            int count=std::max(2,int(ceil((segment+.28*(std::abs(c.left-b.left)+std::abs(c.right-b.right)))*detail*.19)));
            for(int j=1;j<=count;j++) {
                double y=b.y-segment*j/count,t=(b.y-y)/span;
                auto val=[&](double Section::* q) {
                    return hermite(a.*q,b.*q,c.*q,d.*q,t,span/(a.y-b.y),span/(c.y-d.y));
                };
                double l=val(&Section::left),r=val(&Section::right);

                double distance=from.end.y-y, f=distance/(from.end.y-cap);
                double start=smooth(0,11,distance),transition=start*smooth(0,10,y-cap);
                double wave=sin(pi*f),swirl=sin(eta+f*4.);
                double spread=1+((shape.g.width-.90)*.14+deviate(shape.g.seed,Leaf,id,1)*.011)*transition;
                double sway=wave*swirl*.63;
                double flutter=transition*(.58*sin(y*.38+eta)+.23*cos(y*.871+eta));
                spread+=flutter*.036;
                double reach=std::clamp((from.end.y-cap)*.5,6.,22.);
                double end=smooth(cap+reach,cap,y);
                Row row;
                for(int i=0;i<=cols;i++) {
                    double u=double(i)/cols,q=2*u-1,edge=std::abs(q);
                    double rib=exp(-q*q*96),ripple=pow(.5+.5*cos(q*23+1.3*sin(eta+3*f)),7.);
                    double x=(l+r)*.5+.5*(r-l)*q*spread+sway;
                    double zl=val(&Section::nearL),zr=val(&Section::nearR);
                    double yy=y;
                    if(teeth>1 && k==int(keys.size())-1) {
                        // An asymmetric rounded plate with one or two real edge sinuses.
                        double bias=id==326?-.36:(id==313?.22:.21*cos(eta));
                        double v=u+.039*sin(2*pi*u+eta);
                        double dent=pow(.5+.5*cos(2*pi*teeth*v),1.04);
                        double intensity=.88+.42*cos(3*pi*u+eta);
                        if(id==313) {v=u+.052*sin(2*pi*u);dent=pow(.5+.5*cos(4*pi*v),1.35);}
                        if(id==326) {v=u-.042*sin(2*pi*u);dent=pow(.5+.5*cos(4*pi*v),1.1);}
                        // Reparameterize the last section along each rail: an oblique
                        // tip cannot safely move along world Y alone.
                        double dimple=std::min(7.6,span*.38)*(.86*dent*intensity+.27*edge*edge+.37+bias*q);
                        dimple=std::clamp(dimple,0.,span*.53);
                        double dt=dimple*smooth(.05,1.,t)/span;
                        yy+=dt*span;
                        t-=dt;
                        double xl=val(&Section::left),xr=val(&Section::right);
                        x=xl+(xr-xl)*u+sway;
                        if(id==326) x-=6.9*pow(1.-u,5.)*exp(-pow((yy-cap-9.6)/2.5,2.));
                        if(id==313) x+=1.85*q*pow(t+dt,3.);
                        zl=val(&Section::nearL);zr=val(&Section::nearR);
                        t+=dt;
                    }
                    double w=(r-l)*unit;
                    double corrugation=.145*q*q+.043*rib+.014*ripple+
                        .042*sin(eta+5*f+q*2.1)+.10*swirl*q+.018*cos(15*f+2.7*q);
                    double z=zl+(zr-zl)*u+1000.*w*corrugation*start;
                    z+=transition*(.58*cos(eta+q*2+y*.16)+.22*sin(.34*y+eta)*q*q);
                    if(teeth>1) z+=end*1.07*sin(eta+q*teeth*2.4)*start;
                    Vec p=shape.position(x,yy,z);
                    const auto& parent=m.verts[from.indices[i]];
                    if(distance<9.) {
                        auto p0=shape.position(from.end.left+(from.end.right-from.end.left)*u,
                            from.end.y,from.end.nearL+(from.end.nearR-from.end.nearL)*u);
                        p=p+(parent.p-p0)*(1-smooth(0,9,distance));
                    }
                    Vec c0=shape.color(x,yy,.42*rib+.33*ripple,end);
                    Vec color=blend(parent.color,c0,smooth(0,8,distance));
                    row.push_back(m.add({p,color,0,u,depth+distance*unit}));
                }
                m.join(last,row);last=std::move(row);
            }
            if(top>=c.y) break;
        }
        if(top>cap || teeth) {m.tips++;return {};}
        return {last,keys.back()};
    }

    void draw(const Row& rim,const std::vector<int>& cuts,const std::vector<double>& edge) {
        // Co-dominant bundles and recessed arcs, listed in order along the rim.
        auto root=[&](int i) {
            return Strip{part(rim,cuts[i],cuts[i+1]),
              {joinY,edge[i],edge[i+1],rootZ(edge[i]),rootZ(edge[i+1])}};
        };
        auto a=band(root(0),{{365,138,155,52,50},{342,120,133,56,52},
                            {325,105,118,57,54}},0,301);
        if(a) {
            auto [lo,hi]=split(a,.54);
            band(lo,{{317,89,105,57,58},{303,61,79,58,60},{292,48,61,59,60},
                     {283,45,53,58,60}},3,304);
            band(hi,{{315,103,111,55,53},{288,80,87,49,48},{259,59,61,44,44}},1,305);
        }
        auto b=band(root(1),{{361,162,182,58,49},{337,148,166,62,52},
               {292,119,141,65,57},{267,96,130,66,58},{252,93,124,67,61}},0,310);
        if(b) {
            auto [wing,main]=split(b,.31);
            band(wing,{{245,74,92,66,68},{233,50,67,63,67},{220,33,35,62,63}},1,311);
            auto [h,k]=split(main,.53);
            band(h,{{243,94,109,70,69},{220,67,87,75,73},{201,51,66,75,71},
                    {175,39,53,74,71}},3,312);
            band(k,{{240,113,122,68,62},{197,106,118,67,62},{181,103,120,67,62},
                    {156,98,124,69,64}},3,313);
        }
        // A strongly foreshortened arch disappears behind the left hand.
        band(root(2),{{355,201,221,29,29},{310,202,211,16,20},{252,164,180,14,18},
             {211,118,132,16,18},{168,62,74,19,21},{146,46,48,21,22}},1,316);
        auto trunk=band(root(3),{{365,231,272,54,38},{331,235,271,62,45},
                                 {292,235,275,65,48},{269,231,279,65,50}},0,320);
        if(trunk) {
            auto [left,right]=split(trunk,.49);
            auto elbow=band(left,{{251,228,251,69,63},{226,218,251,70,65}},0,321);
            if(elbow) {
                auto [twig,up]=split(elbow,.35);
                auto bend=band(twig,{{216,211,224,72,72},{197,191,202,70,70},
                                     {187,179,194,69,71}},0,322);
                if(bend) {
                    auto [u,v]=split(bend,.56);
                    band(u,{{179,168,180,68,68},{167,140,158,64,63},
                            {161,114,116,62,62}},1,323);
                    band(v,{{177,179,186,71,71},{157,165,174,68,70}},2,324);
                }
                auto palm=band(up,{{207,226,254,72,61},{184,224,259,76,65},
                                   {169,222,260,78,66}},0,325);
                if(palm) {
                    auto [f,g]=split(palm,.58);
                    band(f,{{153,216,233,81,74},{123,203,222,86,81},
                            {95,194,217,88,82}},3,326);
                    auto [j,k]=split(g,.62);
                    band(j,{{152,239,249,76,74},{126,243,253,79,76},{101,243,255,80,76}},2,327);
                    band(k,{{149,257,264,57,54},{119,272,275,52,49}},1,328);
                }
            }
            auto upright=band(right,{{244,265,287,61,51},{205,270,298,59,47},
                                     {171,267,309,58,41}},0,330);
            if(upright) {
                auto [f,g]=split(upright,.47);
                auto fork=band(f,{{153,267,286,61,57},{146,263,286,65,59}},0,331);
                if(fork) {
                    auto [l,r]=split(fork,.55);
                    band(l,{{116,255,275,67,65}},3,332);
                    band(r,{{129,280,290,57,54},{116,283,294,55,53}},2,333);
                }
                auto needles=band(g,{{156,293,313,51,38},{148,294,315,52,39}},0,334);
                if(needles) {
                    auto [l,r]=split(needles,.57);
                    band(l,{{129,293,303,54,48}},2,335);
                    band(r,{{135,311,319,43,39},{103,323,331,40,38},
                            {73,336,341,38,36},{60,342,343,38,37}},1,336);
                }
            }
        }
        // Lateral margins receding behind the raised central blade.
        auto rear=band(root(4),{{362,277,289,30,27},{319,286,297,23,20},
                                {287,297,309,18,15}},0,341);
        if(rear) {
            auto [u,v]=split(rear,.55);
            band(u,{{265,305,311,15,14},{205,322,323,14,14}},1,342);
            band(v,{{265,316,324,19,18},{237,336,338,21,22}},1,343);
        }
    }
};
}
