#include "OrbitScene.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace Wake
{
namespace
{
using namespace Tint;
const FVector up(0,0,1);

void cloud(Model& model, FVector origin, FVector r, int strokes)
{
    // Five broad tonal bands wrap each cumulus. Closely clustered lobes hide
    // the low edges, while the top contour catches the far sun.
    const double profile[] {.01,.67,1,.94,.674,.335,.01};
    const double rise[] {-1,-.82,-.324,.168,.663,.923,1};
    const uint32 ink[] {0x393e8d,0x485ba0,0x7771bd,0xbd8cc4,0xeeb4bf,0xffdac7,0xffe4cd};
    const int32 first=model.section.ProcVertexBuffer.Num();
    for (int j=0; j<7; ++j)
    {
        for (int i=0; i<strokes; ++i)
        {
            const FVector radialPart = radial(Circle*i/strokes);
            const FVector d = radialPart*profile[j]+up*rise[j];
            const double along=FVector::DotProduct(radialPart,FVector(.94,.33,0));
            const double gain=.582+.175*along+.113*std::sin(.58*i+.091*origin.Y)+.056*j;
            model.vertex(origin+d*r,d.GetSafeNormal(),Paint(ink[j],gain));
        }
    }
    for (int j=0;j<6;++j)
        for (int i=0;i<strokes;++i)
        {
            const int32 a=first+j*strokes+i;
            const int32 b=first+j*strokes+(i+1)%strokes;
            const FVector n=model.section.ProcVertexBuffer[a].Normal;
            model.index(a,b,b+strokes,n);
            model.index(a,b+strokes,a+strokes,n);
        }
}

void crystalPeak(Model& m, FRandomStream& dice, FVector base, double height, double radius)
{
    const FVector top=base+FVector(dice.FRandRange(-2,2),dice.FRandRange(-2,2),height);
    for (int i=0;i<7;++i)
    {
        const auto a=radial(Circle*i/7);
        const auto b=radial(Circle*(i+1)/7);
        const uint32 color=i%3==0 ? 0x8e8ab6 : i%2==0?0x787abe:0xab9cbf;
        m.face(Paint(color,.83),base+a*radius,base+b*radius,top,a+b);
        m.face(Paint(0xe4bed7,.83),top+(base+a*radius-top)*.183,
               top+(base+b*radius-top)*.183,top+up*.18,a+b);
    }
}

void gildedDome(Model& m, FVector p, double r, int area)
{
    const Paint copper(0xb86737,.083,.31,.32);
    const Paint sky(Tint::Cloth[area],.074,.159,.39);
    const Paint roof=area%2==0?Aqua:sky;
    const int sides=16;
    constexpr double arc[] {0,.198,.374,.548,.692,.835,.97};
    auto arcPoint=[&](int i,int j)
    {
        const double turn=Circle*i/sides;
        return p+(radial(turn)*std::cos(Circle*.25*arc[j])+
                  up*std::sin(Circle*.25*arc[j])*.97)*r;
    };
    for (int i=0;i<sides;++i)
    {
        for (int j=0;j<6;++j)
        {
            const auto a=arcPoint(i,j),b=arcPoint(i+1,j),c=arcPoint(i+1,j+1),d=arcPoint(i,j+1);
            m.quad(i%2?roof:(area%2==0?Jade:copper),a,b,c,d,(a+b+c+d)*.25-p);
            if (i%2==0) m.beam(Gilt,a,d,r*.032);
        }
    }
    m.drum(Brass,p,r*1.12,r*.087,24);
    m.drum(Iron,p+up*.11*r,r*1.024,r*.114,24);
    m.drum(Gilt,p+up*.169*r,r*1.049,r*.042,24);
    m.tube(Brass,p+up*.91*r,p+up*1.44*r,.135*r,.027*r,8);
    m.ball(Lamp,p+up*1.278*r,FVector(.101*r),8,4);
    m.spire(Gilt,p+up*1.55*r,r*.18);
}

void towerBody(Model& m, FVector origin, double width, double tall, int area)
{
    const auto ring=[&](double z,double r,double h,Paint ink)
    {
        m.drum(ink,origin+up*z*tall,width*r,h*tall,18);
    };
    ring(.09,1.19,.18,InkBlue);
    ring(.19,1.26,.051,Brass);
    ring(.24,1.102,.058,Tile);
    ring(.52,.922,.57,Chalk);
    ring(.328,1.026,.061,Iron);
    ring(.37,1.09,.025,Gilt);
    ring(.788,1.032,.094,Aqua);
    ring(.848,1.194,.047,Tile);
    ring(.894,1.267,.046,Gilt);
    ring(.943,1.119,.067,InkBlue);
    const double w=width*.181;
    for (int i=0;i<12;++i)
    {
        const double yaw=360.0*i/12;
        const FVector d=radial(Circle*i/12);
        const FVector start=origin+d*.946*width;
        m.box(Brass,start+up*tall*.562,{w,w,tall*.389},FRotator(0,yaw,0));
        m.box(Tile,start+up*tall*.714,{w*1.32,w*1.25,tall*.06},FRotator(0,yaw,0));
        const FVector f=radial(Circle*(i+.5)/12);
        const FVector glass=origin+f*width*.937+up*tall*.557;
        m.box(InkBlue,glass,{w*.389,w*1.177,tall*.274},FRotator(0,yaw+15,0));
        m.box(Lamp,glass+f*w*.202,{w*.17,w*.695,tall*.206},FRotator(0,yaw+15,0));
    }
    gildedDome(m,origin+up*tall,width*1.12,area);
}

void cloudyArcade(Model& body, FVector centre, int direction, int area)
{
    const auto facing=FVector(0,double(direction),0);
    for (int i=-2; i<=2; ++i)
    {
        const FVector p=centre+FVector(i*3.67,0,0);
        body.box(Tile,p+up*1.55,{.417,.57,3.8});
        body.box(Brass,p+up*3.219,{.66,.768,.354});
        body.box(Aqua,p+up*.293,{.62,.692,.56});
        if (i==2) break;
        body.band(Tile,p+FVector(1.835,0,3.33),facing,1.835,.367,.596,12,0,Circle*.5);
    }
    body.box(InkBlue,centre+up*5.306,{16.143,1.718,.324});
    body.box(Brass,centre+up*5.511,{16.293,1.821,.137});
    for (int side : {-1,1})
    {
        const FVector p=centre+FVector(side*6.92,0,5.528);
        towerBody(body,p,1.4,4.2,area);
    }
}
}

void OrbitScene::horizon()
{
    Model sphere;
    sphere.ball(Paint(0xffffff,1),FVector::ZeroVector,FVector(1280.0),24,14);
    skyPaint=shop.dynamic(Ink::Sky);
    sky=shop.cast(sphere,Ink::Sky,nullptr,false,skyPaint);

    FRandomStream dice(771245);
    Model ocean;
    ocean.drum(Paint(0x8871b0,.85),FVector(60,0,-23),510,1.0,54);
    for (int i=0;i<142;++i)
    {
        const double theta=Circle*i/142;
        const double dist=dice.FRandRange(147,243);
        const FVector where=FVector(64,0,-13)+radial(theta)*dist;
        crystalPeak(ocean,dice,where,dice.FRandRange(14,24),dice.FRandRange(9,24));
    }
    for (int i=0; i<134; ++i)
    {
        const double angle=Circle*i/134;
        const FVector where=FVector(65,0,-8)+radial(angle)*dice.FRandRange(116,206);
        cloud(ocean,where,FVector(dice.FRandRange(17,29),dice.FRandRange(17,31),
                                 dice.FRandRange(6,13)),11);
    }
    for (int i=0;i<278;++i)
    {
        const FVector where(dice.FRandRange(-57,204),dice.FRandRange(-108,108),dice.FRandRange(-22,-15));
        const double width=dice.FRandRange(4.7,14.4);
        const double top=std::abs(where.Y) < 25 ? 8.67 : dice.FRandRange(8.7,14.0);
        cloud(ocean,where,FVector(width,width*1.2,top),10);
    }
    wind=shop.pivot();
    for (int i=0; i<133; ++i)
    {
        const double x=dice.FRandRange(-16,167);
        const double y=dice.FRandRange(-18,20);
        const double size=dice.FRandRange(3.12,8.94);
        const double z=-13.6+.022*x;
        cloud(ocean,FVector(x,y,z),FVector(size,size*.73,dice.FRandRange(3.43,6.31)),9);
    }
    twilight=shop.dynamic(Ink::Pigment);
    shop.cast(ocean,Ink::Pigment,wind,false,twilight);
    Model glitter;
    for (int i=0;i<1250;++i)
    {
        const FVector p(dice.FRandRange(-11,155),dice.FRandRange(-21,21),dice.FRandRange(-4,15));
        const auto size=dice.FRandRange(.009f,.048f);
        glitter.face(Paint(i%3==0?0xffdc86:0xffe6c6,3.7),p-up*size,
                     p+FVector(size*.6,size*.684,0),p+up*size,FVector(-1,.11,0));
    }
    sparkles=shop.cast(glitter,Ink::Pigment,nullptr,false);
}

void OrbitScene::skyline()
{
    FRandomStream dice(94770);
    struct City { double x, y, z, radius; int area; bool bridge; };
    const City islands[] {
        { 17, -15.36,-1.16,4.12,0,false}, { 21,20.36,-3.16,6.17,0,true},
        { 42,-28.16,3.51,7.82,1,true},    { 49,20.86,-1.62,5.71,1,false},
        { 73,-10.9,.05,4.14,1,false},    { 79,28.27,2.52,6.77,2,true},
        { 90,-25.13,-1.12,7.07,2,false},{105,19.71,1.77,6.21,2,false},
        {126,-20.47,6.79,4.37,3,false}, {145,12.36,-2.61,4.52,3,false},
        {178,-26.44,6.64,9.37,3,true},  {192,14.39,2.46,6.94,3,false},
        {-24,-14.84,.77,7.11,0,true},   {-33,9.89,-3.12,4.53,0,false}
    };
    for (const City& island:islands)
    {
        const FVector p(island.x,island.y,island.z);
        const double r=island.radius;
        Model town;
        floatingRock(town,dice,p,r,r*1.78,17);
        town.drum(Tint::Aqua,p-up*.212,r,.437,26);
        town.drum(Tint::Gilt,p+up*.061,r*.976,.152,26);
        town.drum(Tint::Tile,p+up*.11,r*.93,.192,26);
        town.drum(Paint(0x418774),p+up*.195,r*.879,.142,26);
        if (island.bridge) cloudyArcade(town,p,island.y>0?-1:1,island.area);
        else
        {
            towerBody(town,p,r*.49,r*1.87,island.area);
            towers.Add(p);
        }
        for (int i=0;i<6;++i)
        {
            const FVector spot=radial(Circle*i/6+island.area)*r*.741+p;
            if (island.bridge && std::abs(spot.Y-island.y)<1.9) continue;
            if (i%2==0) maple(town,dice,spot,r*dice.FRandRange(.534,.863),island.area);
            else pennant(town,spot,r*.388,i*.68,island.area);
        }
        for (int j=0;j<4;++j)
        {
            const FVector a=p+radial(j*1.334+island.area)*r*.69-up*.977;
            const double length=dice.FRandRange(2.33f,8.53f);
            town.tube(Tint::Brass,a,a-up*length,.044,.035,6);
            town.spire(Tint::Lamp,a-up*length,.267);
        }
        shop.cast(town,Ink::Enamel,nullptr,false);
    }

    Model remnants;
    for (int i=0;i<62;++i)
    {
        const FVector root(dice.FRandRange(-58,199),
            (i%2?1:-1)*dice.FRandRange(22,86),dice.FRandRange(-8,19));
        const double r=dice.FRandRange(.884,4.342);
        floatingRock(remnants,dice,root,r,2.71*r,7);
        remnants.drum(Paint(0x408982),root,r*.962,.156,9);
        if (i%4==0) maple(remnants,dice,root,1.439*r,i%3);
        if (i%4==1)
        {
            remnants.tube(Tint::InkBlue,root,root+up*r*2.15,r*.41,r*.216,7);
            remnants.spire(Tint::Lamp,root+up*r*2.24,.412*r);
        }
    }
    shop.cast(remnants,Ink::Enamel,nullptr,false);
}
}
