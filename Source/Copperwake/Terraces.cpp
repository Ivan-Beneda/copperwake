#include "OrbitScene.h"

namespace Wake
{
namespace Architecture
{
using namespace Tint;
const FVector Z(0,0,1);

void garden(Model& m, FRandomStream& dice, double r, double angle, int area, bool tall)
{
    const FVector p=radial(angle)*(r+.132);
    const double height=tall?dice.FRandRange(2.44f,3.98f):dice.FRandRange(.88f,1.494f);
    const double size=tall?.739:.515;
    m.drum(Bronze,p-Z*.126,size*1.04,.421,10);
    m.drum(Brass,p+Z*.101,size*1.099,.091,10);
    m.ball(Paint(0x397358),p+Z*.144,{size,size,.161},10,4);
    if (tall) maple(m,dice,p+Z*.187,height,area);
    for (int i=0;i<7;++i)
    {
        const double a=Circle*i/7;
        const double amount=dice.FRandRange(.289f,.62f);
        const FVector leaf=p+radial(a)*size*.38+Z*.24;
        const FVector tip=leaf+radial(a)*amount*.67+Z*amount;
        m.tube(Paint(i%3==0 ? LeafTops[area] : i%2==0?0x388b65:0x98b552,.094),
               leaf,tip,.11,.0,5);
        if (i%2==0) m.ball(Paint(Leaves[area],.166),tip,{.102,.102,.127},5,3);
    }
}

void railing(Model& m, double r, double a, double b, int area)
{
    const Paint hue(Cloth[area],.118);
    m.band(InkBlue,Z*.077,Z,r,.23,.154,7,a,b-a);
    m.band(Gilt,Z*.162,Z,r,.24,.051,7,a,b-a);
    m.band(Brass,Z*.591,Z,r,.082,.068,7,a,b-a);
    m.band(hue,Z*.392,Z,r,.015,.059,7,a,b-a);
    for (int i=0; i<=3; ++i)
    {
        const FVector p=radial(a+(b-a)*i/3)*r;
        const bool tip=i==0 || i==3;
        m.tube(Brass,p+Z*.153,p+Z*.638,tip?.103:.039,.041,6);
        if (tip)
        {
            m.drum(Iron,p+Z*.617,.087,.082,8);
            m.spire(Lamp,p+Z*.733,.131);
        }
    }
}

void vanes(Model& m, double r, int area, bool spring)
{
    const auto bright=Paint(Colors[area],2.42);
    m.drum(Iron,-Z*.46,.96*r,.19,22);
    m.drum(Brass,-Z*.638,.71*r,.089,22);
    m.band(bright,-Z*.723,Z,.572*r,.25,.08,22);
    for (int k=0;k<8;++k)
    {
        const double angle=Circle*k/8;
        const FVector midpoint=radial(angle)*(.669*r);
        m.tube(Bronze,-Z*.651+midpoint*.24,-Z*.477+midpoint*1.412,.108,.188,6);
        m.tube(spring?Jade:Aqua,-Z*.736+midpoint*.621,-Z*.734+midpoint*1.121,.158,.068,5);
        m.spire(Gilt,-Z*.807+midpoint*1.063,.147);
    }
    m.tube(InkBlue,-Z*1.1,-Z*.55,.184,.593,12);
    m.spire(bright,-Z*1.131,.23);
}

void inset(Model& m, const Island& isle)
{
    const auto kind=isle.kind;
    const bool spur=kind==Surface::Spur;
    const bool spring=kind==Surface::Spring;
    const bool ferry=kind==Surface::Ferry;
    const bool bridge=kind==Surface::Stair;
    const bool major=kind==Surface::Terrace || kind==Surface::Vault;
    const int area=isle.area;
    const double r=isle.radius;
    const int facets=major?48:32;
    const int n=major?16:8;
    const Paint accent(Cloth[area],.083,.177,.45);
    const Paint enamel=spring?Jade:ferry?InkBlue:spur?accent:Aqua;
    m.tube(Iron,-Z*.538,-Z*.164,r*.794,r*.99,facets);
    m.drum(Brass,-Z*.335,r*.983,.08,facets);
    m.drum(enamel,-Z*.21,r,.168,facets);
    m.drum(Gilt,-Z*.122,r*1.006,.052,facets);
    m.drum(Bronze,-Z*.083,r,.137,facets);
    const double rim=r-(major?.306:.226);
    const double inner=bridge?.51:r*.43;
    for (int i=0;i<n;++i)
    {
        const double a=Circle*i/n, b=Circle*(i+1)/n;
        const double gap=.006/r;
        m.tile(i%3?Tile:Chalk,-Z*.046,a+gap,b-gap,inner+.032,rim-.019,.091,facets/n);
        m.tile(i%2?enamel:InkBlue,-Z*.038,a+gap,b-gap,rim+.035,r-.079,.078,facets/n);
        const FVector edge=radial(a)*(r-.136);
        m.drum(Gilt,edge+Z*.009,.046,.026,7);
        if (!bridge)
        {
            const FVector end=radial((a+b)*.5);
            m.beam(Gilt,end*(rim+.072),end*(r-.093),.029,.026);
            if (i%2==0) m.ball(Brass,end*(r*.989)-Z*.217,FVector(.073),6,3);
        }
    }
    m.band(Brass,FVector::ZeroVector,Z,rim,.056,.021,facets);
    m.band(Gilt,-Z*.008,Z,r-.031,.087,.032,facets);
    m.drum(enamel,-Z*.043,inner-.017,.086,facets);
    m.band(Brass,Z*.007,Z,inner,.071,.011,facets);
    m.band(major?Gilt:Brass,Z*.006,Z,inner*.841,.027,.014,facets);
    if (spring)
    {
        for (int k=0;k<3;++k)
        {
            const double x=.537-k*.525;
            for (int s : {-1,1})
                m.beam(Crystal,{x,0,.017},{x-.36,.651*s,.017},.122,.023);
        }
        m.band(Crystal,{0,0,.012},Z,rim-.095,.103,.015,facets);
        for (int k=0;k<6;++k)
        {
            const FVector p=radial(Circle*(k+.5)/6)*(r-.18);
            m.spire(Crystal,p+Z*.153,.193);
        }
    }
    else if (!bridge)
    {
        for (int i=0;i<8;++i)
        {
            const double a=Circle*i/8;
            const auto across=radial(a+Circle*.25)*(inner*.134);
            const auto outward=radial(a)*inner;
            const auto point=outward*(i%2?.46:.775)+Z*.014;
            const auto base=outward*.154+Z*.014;
            m.face(i%2?Brass:Gilt,point,base+across,Z*.014,Z);
            m.face(i%2?Bronze:Brass,point,Z*.014,base-across,Z);
        }
        m.drum(InkBlue,Z*.019,inner*.121,.018,12);
        m.drum(spur?Lamp:Gilt,Z*.031,inner*.084,.012,8);
    }
    if (major)
    {
        m.band(Brass,Z*.004,Z,rim-.18,.036,.014,facets);
        for (int i=0;i<48;++i)
        {
            const auto d=radial(Circle*i/48);
            const bool longTick=i%3==0;
            m.beam(longTick?Bronze:Brass,d*(rim-.197)+Z*.007,
                   d*(rim-(longTick?.481:.34))+Z*.007,longTick?.052:.025,.014);
        }
    }
    if (!spur && !spring)
    {
        for (int k=0;k<2;++k)
        {
            const double x=rim-(major?.597:.177)-.258*k;
            for (int s : {-1,1})
            {
                const double width=major?.371:.217;
                m.beam(InkBlue,{x,0,.016},{x-.168,width*s,.016},.116,.017);
                m.beam(major?Lamp:Chalk,{x,0,.027},{x-.168,width*s,.027},.054,.014);
            }
        }
    }
}
}

void floatingRock(Model& m, FRandomStream& dice, FVector centre, double radius, double drop, int count)
{
    using namespace Architecture;
    TArray<FVector> knots;
    for (int i=0;i<count;++i)
    {
        const auto side=radial(Circle*(i+dice.FRandRange(-.12f,.12f))/count);
        const double zig=dice.FRandRange(.81f,1.f);
        knots.Add(centre+side*radius*zig-Z*drop*.04);
        knots.Add(centre+side*radius*zig*dice.FRandRange(.79f,1.09f)-Z*drop*dice.FRandRange(.27f,.46f));
        knots.Add(centre+(side*.45+FVector(-.078,.17,0))*radius*zig
                     -Z*drop*dice.FRandRange(.581f,.851f));
    }
    const FVector lowest=centre+FVector(-.073,.176,0)*radius-Z*drop;
    constexpr uint32 upper[] {0x415b78,0x645571,0x3c545c,0x356173,0x624062,0x926276};
    constexpr uint32 lower[] {0x28365a,0x34284a,0x3c395d,0x2d4062};
    for (int i=0;i<count;++i)
    {
        const FVector d=radial(Circle*i/count)-Z*.25;
        const int a=i*3, b=(i+1)%count*3;
        m.face(Paint(upper[dice.RandRange(0,5)]),knots[a],knots[b],knots[a+1],d);
        m.face(Paint(upper[dice.RandRange(0,5)]),knots[b],knots[b+1],knots[a+1],d);
        m.face(Paint(upper[dice.RandRange(0,5)]),knots[a+1],knots[b+1],knots[a+2],d);
        m.face(Paint(lower[dice.RandRange(0,3)]),knots[b+1],knots[b+2],knots[a+2],d);
        m.face(Paint(lower[dice.RandRange(0,3)]),knots[a+2],knots[b+2],lowest,d);
        if (i%4==0)
            m.tube(i%3==0?Aqua:Bronze,knots[a+1]-Z*drop*.389,
                   knots[a+1]+Z*.116,.01,.111*radius,5);
    }
}

void maple(Model& m, FRandomStream& dice, FVector base, double height, int area)
{
    using namespace Architecture;
    const Paint bark(0x623343,.064);
    const Paint red(Leaves[area],.098,.013,.78);
    const Paint gold(LeafTops[area],.123,.013,.71);
    const auto split=base+FVector(.027,-.048,.313)*height;
    m.tube(bark,base,split,height*.071,height*.039,7);
    for (int j=0;j<5;++j)
    {
        const auto azimuth=radial(j*2.673+area);
        const double scale=dice.FRandRange(.131f,.221f)*height;
        const auto elbow=split+(Z*.079+azimuth*.091)*height;
        const auto p=base+azimuth*(j==4?.028:.211)*height+Z*(.487+.115*j)*height;
        m.tube(bark,split,elbow,.042*height,.029*height,6);
        m.tube(bark,elbow,p,.03*height,.018*height,5);
        m.ball(red,p,{1.336*scale,1.155*scale,.871*scale},7,4);
        m.ball(gold,p+(azimuth*.068+Z*.421)*scale,{1.187*scale,.953*scale,.674*scale},7,4);
        m.ball(j%2?gold:red,p+(azimuth*.914+Z*.146)*scale,
               {.924*scale,.657*scale,.735*scale},6,3);
    }
}

void pennant(Model& m, FVector position, double size, double angle, int area)
{
    using namespace Architecture;
    const FVector d=radial(angle), normal=radial(angle+Circle*.25);
    const FVector top=position+Z*size;
    const Paint flag(Cloth[area],.124);
    m.drum(Iron,position+Z*.101,.128,.211,8);
    m.tube(Brass,position,top,.033*size,.016*size,9);
    m.spire(Gilt,top,.074*size);
    const auto knot=[&](double x,double y)
    {
        return top+(d*.694*x+normal*.036*std::sin(x*8)
                -Z*(.081+.053*std::sin(x*4)+.326*y*(1-.955*x)))*size;
    };
    for (int i=0;i<7;++i)
    {
        const double x=double(i)/7, next=double(i+1)/7;
        for (int sign:{-1,1})
        {
            const FVector outward=normal*sign;
            m.quad(flag,knot(x,0),knot(next,0),knot(next,1),knot(x,1),outward);
            const auto fold=outward*.004;
            m.quad(Gilt,knot(x,.71)+fold,knot(next,.71)+fold,knot(next,.831)+fold,
                   knot(x,.831)+fold,outward);
        }
    }
}

void astrolabe(Model& m, FVector centre, FVector axis, double scale, int spokes, int area, bool inner)
{
    using namespace Architecture;
    axis.Normalize();
    const auto u=std::abs(axis.Z)>.991?FVector(1,0,0):FVector::CrossProduct(Z,axis).GetSafeNormal();
    const auto v=FVector::CrossProduct(axis,u);
    m.band(Brass,centre,axis,scale,.087*scale,.083*scale,40);
    m.band(Gilt,centre,axis,.944*scale,.025*scale,.119*scale,40);
    if (inner) m.band(InkBlue,centre,axis,.453*scale,.046*scale,.056*scale,26);
    for (int i=0;i<spokes*2;++i)
    {
        const double a=Circle*i/(2*spokes);
        const FVector d=(u*std::cos(a)+v*std::sin(a))*scale;
        m.beam(i%2?Bronze:Gilt,centre+d*.942,centre+d*(i%2?1.091:1.174),
               .057*scale,.115*scale);
        if (i%2==0)
        {
            if (inner) m.beam(Brass,centre+d*.423,centre+d*.946,.058*scale,.039*scale);
            m.ball(Paint(Colors[area],1.27),centre+d*1.121,FVector(.054*scale),6,3);
        }
    }
}

int OrbitScene::spurGate(int id,int side)
{
    if (id==8 && side<0) return 22;
    if (id==12 && side>0) return 23;
    if (id==18 && side<0) return 24;
    return -1;
}

void OrbitScene::plate(int id)
{
    using namespace Architecture;
    const Island& isle=Islands[id];
    const double r=isle.radius;
    const int area=isle.area;
    const bool major=isle.kind==Surface::Terrace || isle.kind==Surface::Vault;
    const bool spring=isle.kind==Surface::Spring;
    const bool ferry=isle.kind==Surface::Ferry;
    const bool bridge=isle.kind==Surface::Stair;
    auto* root=terraces[id]=shop.pivot();
    FRandomStream dice(90013+id*9893);
    Model m;
    inset(m,isle);
    const bool station=id==0 || isle.kind==Surface::Vault;
    if (station) mailRim(m,r);
    if (ferry || spring || bridge)
    {
        vanes(m,r,area,spring);
        Model disk;
        astrolabe(disk,-Z*.643,Z,r*.836,7,area,false);
        spin(shop.cast(disk,Ink::Enamel,root,false),spring?1.851:.721);
    }
    else
    {
        floatingRock(m,dice,-Z*.273,r*.987,r*dice.FRandRange(.89f,1.799f),major?16:10);
        if (major)
        {
            for (const int side : {-1,1})
            {
                const double angle=side*Circle*.25;
                const double spread=r>3.1?.458:.329;
                // The rose landings can be approached from both directions.
                // Keep the whole leap clear of poles, trees and railings.
                const int spur=spurGate(id,side);
                if (spur>=0)
                {
                    const FVector dir=metres(Islands[spur].home-isle.home).GetSafeNormal2D();
                    const FVector across(-dir.Y,dir.X,0);
                    const Paint rose(0xef6791,1.26);
                    for (int k=0;k<2;++k)
                    {
                        const FVector tip=dir*(r-.87-.234*k);
                        for (int sign:{-1,1})
                        {
                            const FVector end=tip-dir*.179+across*(.28*sign);
                            m.beam(Bronze,tip+Z*.019,end+Z*.019,.117,.022);
                            m.beam(rose,tip+Z*.034,end+Z*.034,.062,.015);
                        }
                    }
                }
                else
                {
                    railing(m,r-.046,angle-spread,angle+spread,area);
                    garden(m,dice,r,angle+side*.124,area,(id+side)%3!=0 || id==0);
                    const auto pole=radial(angle-side*spread)*(r+.021);
                    if (station) postalStandard(m,pole,side,area,.91);
                    else pennant(m,pole,1.673+.03*id,.752*side,area);
                }
                for (int j=0;j<4;++j)
                {
                    const auto p=radial(angle+.332*j-.549)*(r*.86)-Z*.16;
                    const double h=dice.FRandRange(1.619f,3.881f);
                    m.tube(Brass,p,p-Z*h,.054,.03,6);
                    m.spire(j%2?Crystal:Lamp,p-Z*h,.169+j*.06);
                }
            }
        }
    }
    shop.cast(m,Ink::Enamel,root);
    if (spring)
    {
        Model wisps;
        for (int j=0;j<9;++j)
        {
            const double a=Circle*j/9;
            const auto p=radial(a)*r*.796;
            const double h=dice.FRandRange(.671f,1.578f);
            wisps.glow(p+.09*Z,-Z,.581,0x3bffe5,1.511,.53);
            for (int k=0;k<3;++k)
            {
                const FVector mid=p+Z*(h*(k+.15)*.461);
                wisps.spire(Paint(0xa6ffe8,3.13,.0,.644,.614),mid,.069);
            }
        }
        spin(shop.cast(wisps,Ink::Firefly,root,false),1.097);
    }
}
}
