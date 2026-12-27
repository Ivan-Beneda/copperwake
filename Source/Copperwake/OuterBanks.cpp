#include "StarYard.h"
#include "OrbitScene.h"

namespace Wake
{
namespace IslandsBeyond
{
using namespace Tint;
const FVector X(1,0,0),Y(0,1,0),Z(0,0,1);

void mill(Model& m,Model& wheel,FVector centre,double height)
{
    const FVector top=centre+Z*height;
    m.tube(Paint(0xffddb4,.053),centre,top,2.348,1.479,16);
    m.drum(Bronze,centre+Z*.38,2.431,.71,16);
    m.drum(Brass,top,1.831,.267,16);
    m.tube(Paint(0xac4332,.036),top+Z*.126,top+Z*2.347,2.014,.18,12);
    m.spire(Gilt,top+Z*2.427,.389);
    m.band(Brass,centre+Z*(height*.322),Z,2.741,.121,.147,22);
    for (int i=0; i<10; ++i)
    {
        const auto v=radial(Circle*(i+.35)/10.);
        m.tube(Iron,centre+v*1.837+Z*(height*.473),centre+v*2.058+Z*(height*.473),.298,.287,9);
        m.tube(Lamp,centre+v*2.06+Z*(height*.473),centre+v*2.138+Z*(height*.473),.204,.204,9);
        m.tube(Brass,centre+v*2.579,centre+v*2.718+Z*(height*.32),.041,.051,5);
    }
    const double r=height*.731;
    for (int i=0; i<4; ++i)
    {
        const double a=Circle*i/4;
        const FVector v(0,std::cos(a),std::sin(a));
        const FVector tangent(0,-v.Z,v.Y);
        const auto tip=v*r;
        wheel.tube(Bronze,v*.068,tip,.151,.078,8);
        wheel.tube(Brass,v*.54+tangent*.011,tip+tangent*.104,.074,.053,7);
        for (int j=0; j<5; ++j)
        {
            const auto inner=v*r*(.321+.133*j);
            const auto outer=inner+v*r*.126;
            const auto ledge=tangent*(1.37-.074*j)-X*.291;
            const auto tone=j==3 ? Paint(0xdb6330,.092) : Chalk;
            wheel.quad(tone,inner,outer,outer+ledge,inner+ledge,-X);
            wheel.quad(tone,inner,outer,outer+ledge,inner+ledge,X);
            wheel.beam(Brass,inner,inner+ledge,.049);
        }
    }
    wheel.tube(Iron,-X*.315,X*1.299,.401,.277,12);
    wheel.ball(Gilt,-X*.339,FVector(.324),10,6);
}

// Mail boats moor beside the working islands. Each envelope is stitched
// from eighteen gores. The propeller sits behind the suspended basket.
FVector airPacket(Model& m,Model& prop,FVector p,int sector,double h)
{
    constexpr uint32 fabric[]{0xd66839,0x356cb3,0xba3e51,0x474e99};
    const Paint linen(fabric[sector],.104,.094,.556);
    const FVector centre=p+Z*(h+2.44);
    const auto point=[&](double a,double t)
    {
        const double radius=2.479*std::cos(t)*(.937+.103*std::sin(t));
        return centre+radial(a)*radius+Z*(3.062*std::sin(t));
    };
    for (int i=0; i<18; ++i)
    {
        const double a=i*Circle/18, b=(i+1)*Circle/18;
        for (int j=0; j<12; ++j)
        {
            const double u=Circle*(j/24.-.25),v=u+Circle/24.;
            const FVector l0=point(a,u),r0=point(b,u),l1=point(a,v),r1=point(b,v);
            m.quad(j==4 || j==9?Gilt:i%3?linen:Chalk,l0,r0,r1,l1,l0-centre);
            if (i%3==0) m.tube(Bronze,l0,l1,.026,.026,5,false);
        }
        if (i%3==0)
            m.tube(Iron,point(a,-.52),centre-Z*4.953+radial(a)*1.127,.029,.026,5);
    }
    const auto belly=centre-Z*5.306;
    m.drum(Brass,centre-Z*2.888,.669,.332,14);
    m.spire(Lamp,centre-Z*3.523,.397);
    m.box(Bronze,belly,{3.42,1.928,.81});
    m.box(Gilt,belly+Z*.356,{3.551,2.067,.157});
    m.box(Iron,belly-Z*.349,{3.267,1.897,.252});
    m.tube(Bronze,belly-X*1.1,belly-X*2.484,.284,.162,10);
    for (int i=0; i<3; ++i)
    {
        const auto axis=FVector(0,std::cos(i*Circle/3.),std::sin(i*Circle/3.));
        prop.tube(Jade,{0,0,0},axis*1.057,.128,.241,7);
        prop.tube(Gilt,axis*1.052,axis*1.193,.241,.177,7);
    }
    prop.ball(Brass,{0,0,0},FVector(.212),12,6);
    for (int sign:{-1,1})
    {
        const FVector side=Y*sign;
        m.tube(Bronze,p+side*2.713,belly+side*.973,.038,.029,5);
        m.tube(Iron,p+side*2.713,p+side*2.713+Z*.842,.19,.16,8);
        m.drum(Brass,p+side*2.713+Z*.857,.223,.126,8);
        m.spire(Crystal,belly+side*1.091,.227);
    }
    return belly-X*2.457;
}

void iceberg(Model& m,FRandomStream& dice,FVector origin,double h)
{
    for (int i=0; i<15; ++i)
    {
        const double a=Circle*i/15.;
        const auto p=origin+radial(a)*dice.FRandRange(.331f,4.698f);
        const auto top=p+Z*(h*dice.FRandRange(.28f,1.19f))+radial(a)*1.749;
        const double radius=dice.FRandRange(.492f,1.512f);
        const auto shoulder=FMath::Lerp(p,top,.761);
        m.tube(Paint(i%3==0?0x467cbb:i%3==1?0x70c5d4:0x88afdb,.153,.186,.251),
               p-Z*1.437,shoulder,radius,radius*.691,6);
        m.tube(Paint(0xdaffff,.194,.151,.219),shoulder,top,radius*.697,.015,6);
        m.tube(Crystal,shoulder,FMath::Lerp(shoulder,top,.054),radius*.721,radius*.677,6);
    }
}

void pavilion(Model& m,FVector centre,double height)
{
    const Paint crimson(0xc03c32,.078), slate(0x284457,.079,.25,.392);
    const int floors=height>8 ? 4 : 3;
    for (int n=0; n<floors; ++n)
    {
        const double size=3.506-.497*n;
        const auto at=centre+Z*(n*2.321);
        m.drum(slate,at,size,.395,8);
        m.drum(Gilt,at+Z*.218,size,.093,8);
        m.drum(Tile,at+Z*1.144,size*.663,1.834,8);
        for (int j=0; j<8; ++j)
        {
            const double a=Circle*j/8.;
            const FVector axis=radial(a);
            const auto p=at+axis*(size*.719);
            m.tube(crimson,p,p+Z*1.939,.172,.158,8);
            const FVector eave=at+Z*1.783+axis*(size+.269);
            m.spire(Lamp,eave-Z*.339,.331);
            m.tube(Brass,eave-Z*.239,eave+Z*.451,.034,.034,6);
            const FVector lip=at+Z*1.639+axis*(size*1.194);
            m.beam(slate,at+Z*2.34,lip,.177);
            m.beam(Brass,lip,lip+axis*.192+Z*.391,.133);
        }
        m.tube(slate,at+Z*1.66,at+Z*2.387,size*1.131,size*.527,8);
        m.drum(crimson,at+Z*1.618,size*1.138,.244,8);
    }
    const auto peak=centre+Z*(floors*2.321);
    m.tube(Brass,peak,peak+Z*2.304,.37,.036,10);
    m.spire(Lamp,peak+Z*1.798,.489);
}

void observingWell(Model& m,FVector centre,double height)
{
    const Paint slate(0x263e65,.054,.261,.173);
    for (int i=0; i<8; ++i)
    {
        const auto axis=radial(Circle*(i+.5)/8.);
        const auto p=centre+axis*3.611;
        const double h=height*(i%2?.538:.931);
        m.tube(slate,p-Z*.847,p+Z*h,.717,.379,6);
        m.tube(Brass,p+Z*(h-.573),p+Z*(h-.329),.461,.477,6);
        m.spire(i%2?Lamp:Crystal,p+Z*(h+.268),.662);
    }
    m.band(Gilt,centre+Z*1.847,Z,3.737,.121,.204,36);
    m.band(Crystal,centre+Z*1.454,Z,3.737,.091,.076,36);
    m.tube(Bronze,centre,centre+Z*height,1.077,.387,12);
    m.ball(Paint(0x44a9bb,.47,.451,.212),centre+Z*height,FVector(1.562),18,10);
}

void aurora(Model& m,const Journey& run)
{
    const double last=run.isle(run.trail().dock).home.x;
    for (int arm=0; arm<3; ++arm)
    {
        const auto seam=[&](int i)
        {
            const double t=i/91.;
            return FVector((last+138)*t-50,(arm==0?-1:1)*(41.669+arm*9.68+
                 7.663*std::sin(12.619*t+arm)),10.325+arm*3.711+3.46*std::sin(10*t+.697*arm));
        };
        for (int i=0; i<91; ++i)
        {
            const auto l=seam(i),r=seam(i+1);
            const auto normal=Y*(arm==0?1:-1);
            const double opacity=.251+.146*std::sin(.451*i+arm*.619);
            const uint32 tint=arm==2?0xa063ff:0x39ffcb;
            const auto column=[&](FVector p,double up,double intensity)
            {
                return m.vertex(p+Z*up,normal,Paint(tint,.684,0,1,opacity*intensity));
            };
            const auto a=column(l,0,.0), b=column(r,0,.0), c=column(l,1.21,.971), d=column(r,1.21,.971);
            const auto e=column(l,13.1+std::sin(i)*3.572,.0), f=column(r,12.741,.0);
            m.index(a,b,d,normal); m.index(a,d,c,normal);
            m.index(c,d,f,normal); m.index(c,f,e,normal);
        }
    }
}
}

void StarYard::coast(Foundry& shop,const Journey& run)
{
    using namespace IslandsBeyond;
    Model islands, weather;
    FRandomStream random(18471+run.flight*971);
    const int sector=run.flight/3;
    const auto& layout=run.trail();
    constexpr uint32 turf[] {0x768c4a,0xd7e9ff,0x646e53,0x233d61};
    // Keep an empty band around every playable deck, including the
    // out-of-order pearl banks and the swept path of the ferries.
    const auto vacant=[&](FVector p,double radius)
    {
        for (int j=0; j<PadCount; ++j)
        {
            if (!run.present(j)) continue;
            const auto& pad=layout.pads[j];
            if ((p-metres(pad.home)).Size2D()<radius+pad.radius+std::abs(pad.swing)+8.) return false;
        }
        return true;
    };
    for (int i=0; i<8; ++i)
    {
        const int stop=(i*layout.dock+4)/8;
        const int side=(i%2)?1:-1;
        const FVector anchor=metres(layout.pads[stop].home);
        FVector p=anchor+FVector(8.477+random.FRandRange(-4,5),side*18.372,random.FRandRange(-5,1));
        const double radius=random.FRandRange(5.22f,7.53f);
        const double height=random.FRandRange(6.7f,9.24f);
        for (int j=0; j<60 && !vacant(p,radius); ++j) p.Y+=2.743*side;
        floatingRock(islands,random,p,radius,1.86*radius,15);
        islands.drum(Paint(turf[sector],.073),p,radius,.287,16);
        islands.band(Brass,p-Z*.411,Z,radius*.977,.193,.292,18);
        Model wheel;
        FVector pin=p+Z*(height+2.55);
        const bool packet=(i+run.flight)%4==1 || (i+run.flight)%8==6;
        if (packet) pin=airPacket(islands,wheel,p,sector,height);
        else switch (sector)
        {
            case 0:
                mill(islands,wheel,p,height);
                pin=p+Z*(height-.221)-X*2.324;
                break;
            case 1:
                iceberg(islands,random,p,height);
                wheel.band(Gilt,{0,0,0},X,2.897,.146,.251,28);
                wheel.band(Crystal,{0,0,0},X,2.464,.093,.092,28);
                for (int j=0; j<6; ++j)
                {
                    const FVector dir(0,std::sin(j*Circle/6),std::cos(j*Circle/6));
                    wheel.tube(Chalk,dir*.248,dir*3.902,.163,.043,7);
                    wheel.ball(Crystal,dir*3.897,FVector(.139),8,5);
                }
                pin-=X*4.108;
                break;
            case 2:
                pavilion(islands,p,height);
                pin=p+FVector(-4.561,.419,height*.527);
                for (int j=0; j<5; ++j)
                {
                    const double a=Circle*j/5;
                    const FVector dir(0,std::sin(a),std::cos(a)), across(0,-dir.Z,dir.Y);
                    const auto tip=dir*2.879, l=dir*1.661-across*.783, r=dir*1.661+across*.783;
                    wheel.quad(Paint(0xffa19b,.243),{0,0,0},l,tip,r,-X);
                    wheel.tube(Gilt,{0,0,0},tip,.069,.027,6);
                }
                wheel.ball(Lamp,{0,0,0},FVector(.344),9,5);
                break;
            default:
                observingWell(islands,p,height);
                pin=p+Z*height;
                astrolabe(wheel,{0,0,0},X,4.269,16,2,true);
                wheel.band(Crystal,{0,0,0},FVector(1,1,.5),3.141,.089,.098,26);
                break;
        }
        shop.refit(sails[i],wheel,Ink::Enamel,root);
        sails[i]->SetRelativeLocation(pin*100);
        for (int k=0; k<7; ++k)
        {
            const auto tree=p+radial(Circle*k/7+.42)*(.801*radius);
            if (sector==2 || sector==0)
            {
                if (k%3) maple(islands,random,tree,random.FRandRange(2.94f,5.46f),sector);
                else pennant(islands,tree,2.67,k*.723,sector);
            }
            else
            {
                const auto end=tree-Z*(4.187+1.872*std::sin(k*1.664));
                islands.tube(Iron,tree,end,.086,.038,6);
                islands.spire(k%2?Crystal:Lamp,end,.451);
            }
        }
        if (sector==0)
        {
            for (int k=0; k<93; ++k)
            {
                const auto spot=p+radial(k*2.39996)*random.FRandRange(2.71f,float(radius-.22));
                islands.tube(k%2?Brass:Gilt,spot,spot+FVector(.277,0,random.FRandRange(.46f,1.043f)),.084,.029,5);
            }
        }
    }
    const double span=layout.pads[layout.dock].home.x;
    for (int i=0; i<52; ++i)
    {
        const double r=random.FRandRange(1.085f,4.848f);
        const FVector p(random.FRandRange(-26.f,float(span+47)),random.FRandRange(-74,72),
                        random.FRandRange(-12,10));
        if (!vacant(p,r)) continue;
        floatingRock(islands,random,p,r,r*2,8);
        islands.drum(Paint(turf[sector],.071),p,r,.138,11);
        if (sector==0 || sector==2) maple(islands,random,p,r*1.338,sector);
        else islands.tube(sector==1?Chalk:Jade,p,p+Z*(r*2),r*.62,.018,6);
    }
    if (sector==3) aurora(weather,run);
    for (int i=0; i<760; ++i)
    {
        const FVector p(random.FRandRange(-10.f,float(span+26)),random.FRandRange(-44,41),
                        random.FRandRange(-5,16));
        const double r=random.FRandRange(.021f,.081f);
        const uint32 tint=sector==0?0xffc270:sector==1?0x91eaff:sector==2?0xff7c99:0x61ffbe;
        weather.glow(p,-X,r*3.147,tint,1.134,.577);
        weather.glow(p,Y,r*2.47,tint,1.253,.638);
    }
    shop.refit(landscape,islands,Ink::Enamel,root);
    shop.refit(curtains,weather,Ink::Firefly,root);
}
}
