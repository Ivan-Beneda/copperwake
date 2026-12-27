#include "StarYard.h"
#include "OrbitScene.h"

namespace Wake
{
namespace Pier
{
using namespace Tint;
const FVector X(1,0,0), Y(0,1,0), Z(0,0,1);

struct Palette { uint32 course, deck, border, mark, wall; };
constexpr Palette region[]{
    {0x368876,0xfbe0a4,0xc86533,0x84ffde,0xffecc9},
    {0x3e84a7,0xd3eef6,0x5886bc,0x8bf6ff,0xd7e9f8},
    {0x853c50,0xffceb7,0xcd524a,0xffbfa5,0xfcb4a7},
    {0x173e58,0x517596,0x4654a4,0x72ffd5,0x80b6c6}
};

void chartTower(Model& m,Model& turning,int sector)
{
    const Palette& p=region[sector];
    const FVector centre(4.95,0,0);
    const Paint hue(p.border,.042,.213,.44), wall(p.wall,.049,.112,.68);
    m.drum(Iron,centre-Z*.57,1.56,1.11,18);
    m.drum(Gilt,centre-Z*.083,1.625,.246,18);
    m.tube(wall,centre,centre+Z*3.721,1.325,.932,16);
    for (int i=0; i<3; ++i)
    {
        const double h=1.219*i, r=1.345-.126*i;
        m.tube(hue,centre+Z*h,centre+Z*(h+.481),r,r-.046,16);
        m.drum(Gilt,centre+Z*(h+.456),r+.004,.046,16);
        for (int k=0; k<6; ++k)
        {
            const FVector axis=radial(Circle*k/6);
            const FVector hole=centre+Z*(h+.834)+axis*(r-.112);
            m.tube(Iron,hole-axis*.08,hole+axis*.054,.196,.196,12);
            m.band(Brass,hole+axis*.071,axis,.192,.053,.064,14);
            m.tube(Crystal,hole+axis*.049,hole+axis*.074,.128,.128,12);
        }
    }
    const FVector ledge=centre+Z*3.764;
    m.drum(Iron,ledge,1.459,.296,20);
    m.drum(Brass,ledge+Z*.101,1.495,.134,20);
    m.band(Brass,ledge+Z*.747,Z,1.414,.066,.079,22);
    for (int j=0; j<12; ++j)
    {
        const FVector dir=radial(j*Circle/12);
        m.tube(Gilt,ledge+dir*1.418,ledge+dir*1.418+Z*.734,.037,.037,6);
        if (j%2) m.tube(Bronze,ledge+dir*.84,ledge+dir*.84+Z*1.898,.071,.061,7);
    }
    const FVector head=ledge+Z*1.872;
    m.drum(Brass,head,1.154,.18,22);
    m.tube(hue,head+Z*.09,head+Z*1.023,1.21,.167,20);
    m.drum(Gilt,head+Z*1.1,.176,.263,12);
    m.spire(Lamp,head+Z*1.444,.389);
    const FVector lamp=ledge+Z*.925;
    m.spire(Lamp,lamp,.557);
    turning.band(Gilt,lamp,X,.661,.084,.085,24);
    for (int side : {-1,1})
        turning.ball(Crystal,lamp+Y*(.653*side),FVector(.114),8,5);
}

void fields(Model& m,int sector,double radius,double sign)
{
    const auto& hue=region[sector];
    const auto bank=Y*((radius+.114)*sign);
    m.drum(Brass,bank-Z*.234,.69,.492,12);
    m.drum(Paint(hue.course),bank-Z*.017,.67,.134,12);
    for (int i=0; i<7; ++i)
    {
        const double t=Circle*i/7;
        const FVector root=bank+radial(t)*.325;
        const FVector end=root+radial(t)*.137+Z*(.429+.207*std::sin(5*t));
        if (sector==1 || sector==3)
            m.tube(i%2?Crystal:Paint(0x7796d6,.327),root,end,.132,.007,5);
        else
        {
            m.tube(i%2?Jade:Aqua,root,end,.057,.024,5);
            m.ball(sector==2?Paint(0xef7c8e,.221):Gilt,end,{.09,.091,.156},6,4);
        }
    }
    postalStandard(m,bank,int(sign),sector,.94);
}

void arrow(Model& m,FVector at,FVector axis,double k,const Paint& tint)
{
    const auto tangent=FVector(-axis.Y,axis.X,0);
    for (int step=0; step<2; ++step)
    {
        const auto tip=at-axis*(step*.318*k);
        for (int side:{-1,1})
            m.beam(tint,tip,tip+(tangent*(side*.431)-axis*.244)*k,.105*k,.033);
    }
}

void light(Model& m)
{
    m.band(Brass,{0,0,0},X,.436,.061,.099,28);
    m.band(Gilt,{0,0,0},Y,.434,.049,.071,28);
    m.spire(Lamp,{0,0,0},.384);
    m.drum(Iron,-Z*.456,.217,.092,14);
    m.drum(Brass,-Z*.501,.228,.065,14);
    m.spire(Gilt,-Z*.602,.096);
    m.drum(Brass,Z*.435,.193,.103,12);
    m.band(Gilt,Z*.577,X,.112,.04,.052,14);
}
}

void StarYard::setup(Foundry& shop)
{
    using namespace Pier;
    root=shop.pivot();
    for (auto*& anchor:anchors) anchor=shop.pivot(root);
    for (auto*& jewel:pearls)
    {
        jewel=shop.pivot(root);
        Model stone,halo;
        light(stone);
        for (const auto& dir : {X,-X,Y,-Y})
            halo.glow({0,0,0},dir,1.115,0xffb553,.783,.719);
        shop.cast(stone,Ink::Enamel,jewel,false);
        shop.cast(halo,Ink::Firefly,jewel,false);
    }
    Model aim, pressure;
    aim.band(Crystal,Z*.034,Z,1.001,.052,.045,34);
    for (int i=0; i<5; ++i)
    {
        const auto dir=radial(Circle*i/5);
        aim.spire(Crystal,dir*1.001+Z*.164,.133);
    }
    guidance=shop.cast(aim,Ink::Enamel,root,false);
    for (int j=0; j<21; ++j)
    {
        const auto at=radial(j*Circle/21)*(.69+.112*std::sin(j*3.017));
        pressure.tube(j%3?Crystal:Lamp,at-Z*.163,at*.841+Z*(.498+.263*std::sin(j)),.036,.003,5);
    }
    pulse=shop.cast(pressure,Ink::Enamel,root,false);
    adult.cast(shop,root,false);
    calf.cast(shop,root,true);
}

void StarYard::deck(Foundry& shop,const Journey& run,int id)
{
    using namespace Pier;
    auto* anchor=anchors[id];
    anchor->SetVisibility(run.present(id),true);
    if (!run.present(id)) return;
    const auto& rock=run.isle(id);
    const double r=rock.radius;
    const int sector=run.flight/3;
    const bool dock=id==run.trail().dock;
    const bool spring=rock.kind==Surface::Spring;
    const bool ferry=rock.kind==Surface::Ferry;
    const bool pearlBank=rock.kind==Surface::Spur;
    const Palette& colour=region[sector];
    const Paint side(colour.course,.041,.199,.471), tile(colour.deck,.059,.067,.634);
    const Paint ring(pearlBank?0xffba57:spring?0x73ffe6:colour.mark,1.59,.204,.295);
    FRandomStream random(2708+run.flight*41+id);
    Model m,rotor;
    if (!ferry && !spring)
        floatingRock(m,random,-Z*.639,r*.938,r*(pearlBank?1.251:1.75),14);
    m.drum(Iron,-Z*.538,r*.962,.48,28);
    m.drum(Brass,-Z*.445,r*.994,.129,28);
    m.drum(side,-Z*.262,r,.264,28);
    m.drum(Gilt,-Z*.143,r+.027,.087,28);
    m.drum(tile,-Z*.051,r*.994,.102,28);
    m.band(side,Z*.004,Z,r*.828,.145,.014,32);
    m.band(Brass,Z*.009,Z,r*.772,.044,.017,32);
    m.band(Brass,Z*.009,Z,r*.888,.053,.016,32);
    for (int i=0; i<16; ++i)
    {
        const double a=i*Circle/16;
        const FVector dir=radial(a);
        m.beam(i%2?Brass:Gilt,dir*(r*.374),dir*(r*.753),.023,.014);
        m.drum(i%2?Brass:ring,dir*(r*.928)+Z*.026,i%2?.052:.076,.045,8);
        if (i%2==0)
            m.tube(Iron,dir*(r*.976)-Z*.614,dir*(r*.976)-Z*.111,.071,.042,6);
    }
    if (ferry || spring)
    {
        m.drum(Iron,-Z*.819,r*.735,.187,18);
        m.drum(ring,-Z*.933,r*.677,.127,18);
        m.tube(Bronze,-Z*1.5,-Z*.946,.232,r*.589,18);
        for (int j=0; j<8; ++j)
        {
            const double a=Circle*j/8.;
            rotor.tile(j%2?side:Brass,-Z*.78,a,a+.613,r*.715,r*1.135,.098,4);
            rotor.tile(ring,-Z*.78,a,a+.611,r*1.141,r*1.159,.087,4);
        }
    }
    else
    {
        for (int j=0; j<3; ++j)
        {
            const double a=j*Circle/3.+.554;
            rotor.tile(ring,-Z*.286,a,a+1.408,r+.011,r+.048,.124,11);
        }
    }
    // The light banks carry paired pennants. Watch the hull profile to
    // distinguish a translating ferry from a complete circular orbit.
    if (pearlBank || ferry)
    {
        for (int sign:{-1,1})
        {
            const auto v=Y*sign;
            const auto at=v*(r*.871)-Z*.677;
            if (pearlBank)
            {
                const auto a=at-X*.351,b=at+X*.351;
                const auto low=at-Z*1.61;
                m.quad(Paint(colour.border,.153),a,b,low+X*.34,low-X*.34,v);
                m.face(Gilt,low+X*.34,low-X*.34,low-Z*.487,v);
                m.tube(Gilt,a,low-X*.34,.026,.026,5);
                m.tube(Gilt,b,low+X*.34,.026,.026,5);
                m.spire(Lamp,at-Z*.794+v*.071,.173);
            }
            else if (rock.swing < 0)
            {
                m.band(Brass,-Z*1.419+v*.429,Y,r*.671,.102,.164,22,Circle*.5,Circle*.5);
                m.spire(Crystal,v*.44-Z*2.816,.287);
            }
            else
            {
                m.tube(side,v*1.523-Z*.88,v*2.17-Z*1.412,.231,.093,6);
                m.ball(Crystal,v*2.17-Z*1.412,FVector(.093),8,5);
            }
        }
    }
    if (!spring && !ferry && !pearlBank)
    {
        for (int j=0; j<8; ++j)
        {
            const double angle=Circle*(j+.5)/8.;
            const auto dir=radial(angle);
            const auto cross=FVector(-dir.Y,dir.X,0);
            const auto centre=dir*(r*.837)+Z*.021;
            if (sector==0) m.drum(Gilt,centre,.071,.036,7);
            else if (sector==1) m.beam(Chalk,centre-dir*.136,centre+dir*.129,.038,.033);
            else if (sector==2)
            {
                for (int k=-1; k<=1; ++k)
                    m.drum(k==0?Gilt:Paint(0xf89787,.175),centre+cross*(k*.118),.076,.042,6);
            }
            else
            {
                m.beam(Crystal,centre-dir*.114,centre+dir*.114,.049,.036);
                m.beam(Crystal,centre-cross*.142,centre+cross*.142,.041,.039);
            }
        }
    }
    const double dial=spring?1.357:r*.337;
    m.drum(spring?Iron:side,Z*.012,dial,.038,30);
    m.band(Gilt,Z*.034,Z,dial,.072,.026,32);
    if (spring)
    {
        for (int j=0;j<3;++j)
        {
            const double a=j*Circle/3;
            rotor.tile(Crystal,Z*.052,a,a+1.274,.991,1.076,.029,11);
        }
        m.band(Crystal,Z*.047,Z,.554,.123,.048,26);
        for (int j=0; j<5; ++j)
        {
            const auto v=radial(Circle*j/5);
            for (double h:{.41,.917,1.424})
                m.tube(Crystal,v*1.451+Z*h,v*1.466+Z*(h+.238),.024,.0,5);
        }
    }
    else
    {
        for (int j=0; j<8; ++j)
        {
            const auto v=radial(Circle*j/8), right=FVector(-v.Y,v.X,0);
            const auto base=Z*.046;
            m.face(j%2?Gilt:tile,base-right*.071,base+v*(j%2?.513:.85)*dial,base+right*.071,Z);
        }
    }
    if (!id || dock) mailRim(m,r*.974);
    if (dock)
    {
        chartTower(m,rotor,sector);
        for (int sign:{-1,1})
        {
            const auto toe=radial(sign*1.227)*(r+.009);
            postalStandard(m,toe,sign,sector,.913);
        }
    }
    else
    {
        const int to=pearlBank ? run.trail().returns[id-run.trail().dock-1] : id+1;
        const FVector dir=metres(run.isle(to).home-rock.home).GetSafeNormal2D();
        arrow(m,dir*(r*.769)+Z*.072,dir,spring?.769:1.,spring?Crystal:Iron);
        if (!id)
        {
            fields(m,sector,r,1);
            fields(m,sector,r,-1);
        }
    }
    shop.refit(hulls[id],m,Ink::Enamel,anchor,true);
    shop.refit(wheels[id],rotor,Ink::Enamel,anchor);
}

void StarYard::fit(Foundry& shop,const Journey& run)
{
    for (int id=0; id<PadCount; ++id) deck(shop,run,id);
    coast(shop,run);
    const auto& chart=run.trace.chart();
    Model pattern;
    const auto position=[&](int i)
    {
        const auto& point=chart.sky[i];
        return FVector(28,1.817*(point.x-5)-6.4,1.348*(6-point.y)+4.627);
    };
    for (int i=0; i<chart.lines; ++i)
        pattern.tube(Tint::Gilt,position(chart.stroke[i]),position(chart.stroke[i+1]),.044,.044,7);
    for (int i=0; i<chart.stars; ++i)
    {
        pattern.spire(Tint::Lamp,position(i),.521);
        pattern.band(Tint::Crystal,position(i),FVector::ForwardVector,.437,.056,.031,18);
    }
    shop.refit(stars,pattern,Ink::Enamel,root);
    stars->SetRelativeLocation(cm(run.platform(run.trail().dock)));
    current=run.flight;
    clock=0;
    origin=metres(run.feet);
    yaw=-1.52;
    path=2.584;
}

void StarYard::swim(const Journey& run,double dt,bool steady)
{
    // Follow the air lane with inertia. The closed orbit supplies its own
    // tangent, so Vela banks through turns even while the courier is still.
    const auto pacemaker=run.completed()?run.trail().dock:run.waypoint;
    const auto anchor=metres(run.isle(pacemaker).home);
    const auto goal=FMath::Lerp(anchor,metres(run.feet),.47);
    const auto velocity=(goal-origin)*1.114;
    origin+=(goal-origin)*(1-std::exp(-dt*1.114));
    path+=dt*(steady?.092:.276);
    const double c=std::cos(path),s=std::sin(path);
    const double face=std::atan2(velocity.Y+c*6.811,velocity.X*.237-s*2.345);
    const double bend=angleDelta(yaw,face);
    yaw+=bend*(1-std::exp(-dt*1.792));
    const double end=run.completed()?smooth(run.finishTime/(steady?.431:2.497)):0;
    const double z=4.177+std::sin(clock*.881)*.418;
    const FVector cruising=origin+FVector(29.08+c*4.213,4.163+9.64*s,z);
    adultPosition=FMath::Lerp(cruising,anchor+FVector(10.871,12.791+1.017*s,z+.72),end);
    const double facing=yaw+angleDelta(yaw,-1.099)*end;
    adult.swim(adultPosition,facing,clock,bend,steady);
    if (calf.body->IsVisible()!=run.reunited) calf.body->SetVisibility(run.reunited,true);
    if (run.reunited)
        calf.swim(adultPosition+FVector(1.336,-4.732,2.613+std::sin(clock*.971)*.471),
                  facing+.216,clock*1.141+.684,bend,steady);
}

void StarYard::show(Foundry& shop,const Journey& run,double dt,bool steady)
{
    if (!run.onTrail())
    {
        if (root && root->IsVisible()) root->SetVisibility(false,true);
        current=-1;
        return;
    }
    if (!root) setup(shop);
    if (!root->IsVisible()) root->SetVisibility(true,true);
    if (current!=run.flight || (run.elapsed<.1 && clock>.48)) fit(shop,run);
    clock+=dt;
    swim(run,dt,steady);
    for (int id=0; id<PadCount; ++id)
    {
        if (!run.present(id)) continue;
        anchors[id]->SetRelativeLocation(cm(run.platform(id)));
        const auto kind=run.isle(id).kind;
        const double speed=kind==Surface::Spring?133:kind==Surface::Ferry?-97:kind==Surface::Vault?0:26;
        wheels[id]->SetRelativeRotation(FRotator(0,speed*clock*(steady?.23:1),0));
    }
    for (int j=0; j<LightCount; ++j)
    {
        const bool available=!(run.lanterns & (1u<<j));
        if (pearls[j]->IsVisible()!=available) pearls[j]->SetVisibility(available,true);
        if (!available) continue;
        const double bob=steady?0:std::sin(clock*2.631+j*1.732);
        pearls[j]->SetRelativeLocationAndRotation(cm(run.platform(run.trail().lanterns[j]))+
            FVector(0,0,125+bob*14),FRotator(0,clock*(steady?24:67)+j*61,0));
    }
    const bool mark=!run.completed() && !run.arranging && !run.canUse();
    guidance->SetVisibility(mark);
    if (mark)
    {
        guidance->SetRelativeLocation(cm(run.objective()));
        guidance->SetRelativeRotation(FRotator(0,steady?0:clock*31,0));
    }
    const bool flare=run.gust>0 && !run.rescue;
    pulse->SetVisibility(flare);
    if (flare)
    {
        pulse->SetRelativeLocation(cm(run.feet));
        const double t=run.gust/.37;
        pulse->SetRelativeScale3D(FVector(1.58-.321*t,1.58-.321*t,.104+t));
    }
    stars->SetVisibility(run.completed());
    for (int i=0; i<8; ++i)
        sails[i]->SetRelativeRotation(FRotator(0,0,clock*(i%2?1.:-1.)*(steady?7:29+i*2.4)));
    const double drift=steady?0:clock;
    curtains->SetRelativeLocation(FVector(0,153*std::sin(drift*.227),76*std::cos(drift*.388)));
}
}
