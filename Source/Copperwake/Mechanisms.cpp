#include "OrbitScene.h"
#include "FlightTrace.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace Wake
{
namespace Mechanism
{
using namespace Tint;
const FVector XAxis(1,0,0), YAxis(0,1,0), ZAxis(0,0,1);
constexpr uint32 NoteColor[3] {0xff944e,0x52eece,0xdf88fd};

void jewel(Model& m, double r, uint32 tint)
{
    const Paint dawn(tint,2.44,.32,.271);
    const Paint shell(0xd75d25,.47,.379,.31);
    for (int i=0;i<8;++i)
    {
        const auto d=radial(Circle*i/8);
        const auto e=radial(Circle*(i+1)/8);
        const double a=i%2?.63:.89, b=i%2?.89:.63;
        m.face(i%2?shell:Lamp,d*r*a,e*r*b,ZAxis*1.39*r,d+e);
        m.face(i%2?dawn:Gilt,d*r*a,e*r*b,-ZAxis*1.39*r,d+e);
    }
    const auto normal=FVector(.844,0,.331).GetSafeNormal();
    m.band(Paint(tint,1.109,.23,.347),{0,0,0},normal,1.299*r,.17*r,.141*r,14);
    m.spire(Lamp,ZAxis*1.718*r,.278*r);
    m.spire(Lamp,-ZAxis*1.718*r,.278*r);
}

void moonDial(Model& m, int i)
{
    const double r=1.168-.332*i;
    const Paint signal(NoteColor[i],1.874,.21,.33);
    const FVector centre(-i*.021,0,0);
    m.band(InkBlue,centre,XAxis,r,.271,.171,44);
    const FVector face=centre-XAxis*.092;
    m.band(Brass,face,XAxis,r+.124,.034,.064,44);
    m.band(Brass,face,XAxis,r-.124,.034,.064,44);
    for (int k=0;k<24;++k)
    {
        const double turn=Circle*k/24;
        const FVector d=YAxis*std::sin(turn)+ZAxis*std::cos(turn);
        if (!k) continue;
        m.beam(k%6?Brass:Gilt,face+d*(r-(k%6?.047:.079)),face+d*(r+.099),
               k%6?.022:.046,.039);
    }
    m.band(signal,face-XAxis*.009,XAxis,r,.044,.023,44);
    m.band(signal,face-XAxis*.021,XAxis,r,.164,.043,5,Circle*.75-.119/r,.238/r);
    const FVector tip=face-XAxis*.057+ZAxis*r;
    m.box(Gilt,tip,{.042,.206,.206},{0,0,45});
    m.box(signal,tip-XAxis*.044,{.041,.153,.153},{0,0,45});
    m.box(Chalk,tip-XAxis*.074,{.03,.076,.076},{0,0,45});
}

void musicKey(Model& m, int i)
{
    const Paint pulse(NoteColor[i],2.273,.22,.41);
    m.drum(Iron,ZAxis*.037,.826,.072,36);
    m.band(Brass,ZAxis*.081,ZAxis,.796,.054,.052,36);
    m.band(pulse,ZAxis*.099,ZAxis,.694,.084,.013,36);
    m.band(Gilt,ZAxis*.101,ZAxis,.596,.018,.014,36);
    for (int j=0;j<=i;++j)
    {
        const FVector tip=YAxis*((j-i*.5)*.298)+ZAxis*.099;
        const double h= j==1 || i==0?.764:.531;
        m.box(pulse,tip,{h,.129,.036});
        m.drum(Gilt,tip+XAxis*h*.5,.078,.047,8);
        m.drum(Gilt,tip-XAxis*h*.5,.078,.047,8);
    }
}

void pulpit(Model& m, FVector p, int area)
{
    const Paint signal(Colors[area],1.34,.214,.47);
    m.drum(Iron,p+ZAxis*.029,1.038,.052,32);
    m.band(Brass,p+ZAxis*.064,ZAxis,.953,.093,.041,32);
    m.band(signal,p+ZAxis*.076,ZAxis,.807,.063,.029,32);
    m.drum(Aqua,p+ZAxis*.114,.611,.102,24);
    m.drum(Gilt,p+ZAxis*.171,.55,.048,24);
    m.drum(InkBlue,p+ZAxis*.237,.384,.112,24);
    m.band(Brass,p+ZAxis*.331,ZAxis,.363,.043,.114,24);
    m.drum(signal,p+ZAxis*.341,.322,.082,21);
    for (int k=0;k<8;++k)
    {
        const auto where=p+radial(Circle*k/8)*.668;
        m.spire(Brass,where+ZAxis*.111,.074);
    }
}

void shroud(Model& m,FVector p, double r, uint32 tint, double gain)
{
    m.glow(p,-XAxis,r,tint,gain,.25);
    m.glow(p,YAxis,r,tint,gain,.21);
    m.glow(p,ZAxis,r,tint,gain,.17);
}
}

void OrbitScene::armillary(FVector centre, double scale, int area, bool final)
{
    using namespace Mechanism;
    Model star, glow;
    star.ball(Paint(Colors[area],2.43,.14,.313),{0,0,0},FVector(.21*scale),14,7);
    shroud(glow,centre,.911*scale,Colors[area],1.317);
    for (int i=0;i<3;++i)
    {
        const auto n=FVector(std::cos(i*1.19),std::sin(i*1.19),.291+.157*i).GetSafeNormal();
        const double r=(1-.221*i)*scale;
        Model wheel;
        if (i==0) astrolabe(wheel,{0,0,0},n,r,12,area,false);
        else wheel.band(i==1?Gilt:Aqua,{0,0,0},n,r,.036*scale,.047*scale,42);
        const auto tangent=FVector::CrossProduct(n,ZAxis).GetSafeNormal();
        wheel.ball(i%2?Bronze:InkBlue,tangent*r,FVector(.085*scale),9,4);
        wheel.ball(i%2?Crystal:Lamp,-tangent*r,FVector(.042*scale),8,4);
        const double speed=(i%2?-1:1)*(.167+i*.192);
        spin(shop.cast(wheel,Ink::Enamel,shop.pivot(city,centre),false),speed);
    }
    if (final)
    {
        for (int k=0;k<14;++k)
        {
            const double a=Circle*k/14;
            const auto v=(ZAxis*std::cos(a)+YAxis*std::sin(a))*scale;
            star.beam(k%2?Brass:Gilt,v*.233,v*(k%2?.321:.463),scale*.043);
        }
    }
    spin(shop.cast(star,Ink::Enamel,shop.pivot(city,centre),false),.341,XAxis);
    shop.cast(glow,Ink::Firefly,city,false);
}

// The same two-part seal seen on the paper map. The rotating bill sits on
// its own stem. The landing stencil stays level with the moving platform.
void OrbitScene::postalSeal()
{
    using namespace Mechanism;
    postmark=shop.pivot();
    Model seal;
    const Paint wax(0xb22c1b,.133,.28,.22);
    const Paint vellum(0xffefd0,.492,.03,.69);
    const Paint trim(0x632638,.079,.26,.38);
    seal.band(InkBlue,{0,0,.033},ZAxis,StampRadius,.197,.038,48);
    seal.band(Gilt,{0,0,.061},ZAxis,StampRadius+.081,.037,.019,48);
    seal.band(Crystal,{0,0,.063},ZAxis,StampRadius-.094,.047,.021,48);
    for (int j=0;j<20;++j)
    {
        const double a=j*Circle/20;
        seal.band(j%5==0?Crystal:Lamp,{0,0,.069},ZAxis,StampRadius,.067,.017,3,a,.167);
        if (j%5==0)
            seal.beam(Gilt,radial(a)*.712+ZAxis*.067,radial(a)*.917+ZAxis*.067,.083,.05);
    }
    shop.cast(seal,Ink::Enamel,postmark,false);
    envelope=shop.pivot(postmark);
    Model letter;
    letter.box(trim,{0,0,0},{.093,1.19,.783});
    letter.box(vellum,{-.033,0,0},{.056,1.121,.705});
    for (double side : {-1.,1.})
    {
        letter.beam(Brass,{-.069,.55*side,-.326},{-.069,.044*side,.041},.044,.039);
        letter.beam(trim,{-.088,.55*side,.323},{-.088,0,-.074},.055,.046);
        letter.beam(Brass,{-.101,.54*side,.339},{-.101,0,-.052},.024,.028);
        letter.ball(Gilt,{0,.565*side,.071},{.119,.101,.114});
    }
    letter.tube(wax,{-.168,0,-.053},{-.087,0,-.053},.146,.167,12);
    letter.band(Gilt,{-.173,0,-.053},XAxis,.107,.021,.022,14);
    letter.ball(Lamp,{-.183,0,-.053},{.029,.046,.048});
    letter.tube(Brass,{0,0,-.402},{0,0,-.614},.141,.02,6);
    shop.cast(letter,Ink::Enamel,envelope,false);
    for (int j=0;j<2;++j)
    {
        const double side=j?1.:-1.;
        fins[j]=shop.pivot(envelope,{0,.552*side,.071});
        Model fan;
        for (int k=0;k<3;++k)
        {
            const FVector end(.031*k,side*(.583-.122*k),.356-.215*k);
            fan.beam(Brass,{.016*k,0,-.055*k},end,.13,.148);
            fan.beam(k==0?Lamp:Gilt,{-.04,0,-.059*k},end-XAxis*.042,.078,.115);
            fan.ball(Gilt,end,FVector(.069),7,3);
        }
        shop.cast(fan,Ink::Enamel,fins[j],false);
    }
    postmark->SetVisibility(false,true);
}

// The foil creases on the two-sided paper glider make the folded silhouette
// legible from below and behind. Each wing rotates about its own body seam.
void OrbitScene::paperBird()
{
    using namespace Mechanism;
    swallow=shop.pivot();
    Model body;
    const Paint blue(0x184782,.31,.16,.51);
    const Paint edge(0x25d7dc,.76,.19,.317);
    const Paint ivory(0xfff9d1,.713,.04,.68);
    const FVector keel(.01,0,-.157),nose(.571,0,.027),rear(-.361,0,.057);
    for (int i=0;i<2;++i)
    {
        const double side=i?1.:-1.;
        const auto seam=YAxis*(side*.141);
        const auto fork=FVector(-.795,side*.318,.181);
        body.face(blue,nose,seam,keel,YAxis*side);
        body.face(blue,rear,keel,seam,YAxis*side);
        body.face(ivory,nose,seam,rear,ZAxis);
        body.face(edge,rear,seam,fork,ZAxis);
        body.face(blue,rear,seam,fork,-ZAxis);
        body.beam(Crystal,fork,rear,.031);
        folds[i]=shop.pivot(swallow,seam);
        Model wing;
        const FVector fore(.342,0,.011),aft(-.198,0,.021),elbow(.102,side*.481,.246);
        const FVector tip(-.409,side*.864,.239);
        wing.face(ivory,fore,elbow,aft,ZAxis);
        wing.face(edge,aft,elbow,tip,ZAxis);
        wing.face(edge,fore,elbow,aft,-ZAxis);
        wing.face(blue,aft,elbow,tip,-ZAxis);
        wing.beam(Crystal,fore,elbow,.039);
        wing.beam(Crystal,elbow,tip,.037);
        wing.beam(blue,aft,tip,.036);
        wing.beam(blue,aft,elbow,.024);
        shop.cast(wing,Ink::Enamel,folds[i],false);
    }
    body.beam(Lamp,nose,rear,.044);
    shop.cast(body,Ink::Enamel,swallow,false);
    swallow->SetVisibility(false,true);
    for(int i=0;i<7;++i)
    {
        Model tail;
        const double r=.069-.007*i;
        tail.spire(Crystal,FVector::ZeroVector,r);
        feathers[i]=shop.cast(tail,Ink::Enamel,nullptr,false);
        feathers[i]->SetVisibility(false);
    }
}

void OrbitScene::bird(const FlightTrace* ghost,const Journey& run,bool steady)
{
    const int tick=run.save.ticks;
    const bool active=ghost && ghost->ready() && tick<ghost->duration+46;
    if (swallow->IsVisible()!=active) swallow->SetVisibility(active,true);
    const auto offset=FVector(0,0,146);
    if (active)
    {
        const auto pos=ghost->at(tick);
        const auto tangent=ghost->at(tick+5)-ghost->at(tick-5);
        const auto heading=tangent.along()>.01?metres(tangent).Rotation():FRotator::ZeroRotator;
        const double distance=(pos-run.feet).length();
        const double size=limit(.46+.22*distance,.46,.88);
        swallow->SetRelativeLocationAndRotation(cm(pos)+offset,
            FRotator(limit(heading.Pitch*.38,-19,23),heading.Yaw,0));
        swallow->SetRelativeScale3D(FVector(size));
        const double flap=steady?0:std::sin(tick*Step*8.15);
        for (int i=0;i<2;++i)
            folds[i]->SetRelativeRotation(FQuat(FVector::ForwardVector,(i?1.:-1.)*(.04+flap*.247)));
    }
    for (int i=0;i<7;++i)
    {
        auto* p=feathers[i];
        const int time=tick-(i+1)*6;
        const bool trace=active && !steady && time>=0 && time<ghost->duration;
        if (p->IsVisible()!=trace) p->SetVisibility(trace);
        if (trace) p->SetRelativeLocation(cm(ghost->at(time))+offset);
    }
}

void OrbitScene::instruments()
{
    using namespace Mechanism;
    Model light, architecture, housing, endhouse;
    postalSeal();
    paperBird();
    clockworks=shop.pivot();
    gatehouse=shop.pivot();
    for (int j=0;j<ShardCount;++j)
    {
        const bool rare=Shards[j].floor>=21 || j==9 || j==14;
        auto& root=stars[j];
        root=shop.pivot();
        Model shard, shine;
        jewel(shard,rare?.204:.171,rare?0xff739b:0xff9f28);
        shroud(shine,{0,0,0},rare?.784:.574,rare?0xff97ac:0xffb436,1.563);
        shop.cast(shard,Ink::Enamel,root,false);
        shop.cast(shine,Ink::Firefly,root,false);
    }

    for (int i=0;i<GateCount;++i)
    {
        const auto& halo=Halos[i];
        auto* root=loops[i]=shop.pivot(nullptr,metres(halo.centre));
        root->SetRelativeRotation(FRotator(0,halo.yaw*360/Circle,0));
        Model hoop, corona;
        const Paint pulse(Colors[i+1],2.178,.131,.218);
        hoop.band(Gilt,{0,0,0},XAxis,1.753,.059,.12,40);
        hoop.band(pulse,{0,0,0},XAxis,1.674,.082,.071,40);
        for (int k=0;k<12;++k)
        {
            const double a=Circle*k/12;
            const FVector d=ZAxis*std::cos(a)+YAxis*std::sin(a);
            hoop.band(Brass,{0,0,0},XAxis,1.846,.044,.045,4,a,a+.395);
            if (k%3==0)
            {
                hoop.beam(Brass,d*1.756,d*2.174,.08,.08);
                hoop.ball(pulse,d*1.988,FVector(.129),8,4);
            }
            hoop.ball(Lamp,d*1.819,FVector(.067),6,4);
            corona.glow(d*1.69,XAxis,.521,Colors[i+1],1.247,.461);
        }
        spin(shop.cast(hoop,Ink::Enamel,root,false),.377,XAxis);
        shop.cast(corona,Ink::Firefly,root,false);
    }

    const FVector console=metres(Dial)+FVector(.67,0,2.31);
    const FVector enginesAt[] {
        metres(Beacon)+ZAxis*1.362,
        metres(Islands[10].home)+ZAxis*2.818,
        console+FVector(.371,0,.093)
    };
    pulpit(architecture,metres(Beacon),0);
    pulpit(endhouse,metres(Crown),3);
    for (int i=0;i<3;++i)
    {
        charges[i]=shop.dynamic(Ink::Enamel);
        auto* root=engines[i]=shop.pivot(i==2?clockworks:nullptr,enginesAt[i]);
        Model hub;
        const auto radius=i==1?.634:i==0?.531:.347;
        hub.ball(Paint(Colors[i],3.24,.354,.218),{0,0,0},FVector(.329*radius),9,5);
        for (int j=0;j<2;++j)
        {
            const FVector n=FVector(std::cos(j*1.43),std::sin(j*1.43),.466+j*.276).GetSafeNormal();
            hub.band(j==0?Gilt:Brass,{0,0,0},n,radius*(1-.261*j),.051,.062,29);
            hub.ball(Paint(Colors[i],3.31),FVector::CrossProduct(ZAxis,n).GetSafeNormal()*radius*(1-.261*j),
                     FVector(.088),7,4);
        }
        hub.spire(Paint(Colors[i],2.92),ZAxis*radius*1.291,.149);
        shop.cast(hub,Ink::Enamel,root,true,charges[i]);
        const FVector end=metres(Crown)+FVector(.346,(i-1)*1.233,1.388+(i==1?.649:0));
        auto* signal=signals[i]=shop.pivot(gatehouse,end);
        Model jewelEnd, gleam;
        jewel(jewelEnd,.248,Colors[i]);
        shroud(gleam,{0,0,0},.993,Colors[i],1.138);
        spin(shop.cast(jewelEnd,Ink::Enamel,signal,false),1.48);
        shop.cast(gleam,Ink::Firefly,signal,false);
        keys[i]=shop.dynamic(Ink::Enamel);
        pedals[i]=shop.pivot(nullptr,metres(Pedals[i]));
        Model key, band;
        musicKey(key,i);
        shop.cast(key,Ink::Enamel,pedals[i],true,keys[i]);
        dials[i]=shop.pivot(clockworks,console);
        moonDial(band,i);
        shop.cast(band,Ink::Enamel,dials[i]);
    }

    // The top index is stationary. Only the engraved bands follow the crank.
    housing.band(Bronze,console+XAxis*.09,XAxis,1.381,.109,.203,48);
    housing.band(Gilt,console,XAxis,1.421,.032,.069,48);
    housing.tube(InkBlue,console+XAxis*.122,console+XAxis*.221,1.368,1.381,48);
    housing.tube(Brass,console+XAxis*.151,console-XAxis*.142,.366,.284,24);
    housing.spire(Crystal,console-XAxis*.148,.214);
    const auto arrow=console-XAxis*.165+ZAxis*1.495;
    housing.spire(Lamp,arrow,.174);
    for (int s : {-1,1})
    {
        const FVector side=YAxis*s;
        const auto foot=console+side*1.469-ZAxis*2.31;
        housing.drum(Gilt,foot+ZAxis*.081,.339,.146,14);
        housing.tube(Aqua,foot,foot+ZAxis*2.314,.263,.093,10);
        housing.drum(Gilt,foot+ZAxis*1.269,.263,.088,12);
        housing.drum(InkBlue,foot+ZAxis*2.294,.211,.332,12);
        housing.spire(Gilt,foot+ZAxis*2.766,.418);
    }

    for (int s : {-1,1})
    {
        const auto p=metres(Crown)+FVector(1.11,3.244*s,0);
        endhouse.drum(Bronze,p+ZAxis*.212,.711,.428,20);
        endhouse.drum(Gilt,p+ZAxis*.463,.831,.146,20);
        endhouse.tube(InkBlue,p+ZAxis*.411,p+ZAxis*4.211,.512,.227,14);
        endhouse.drum(Aqua,p+ZAxis*4.288,.553,.316,18);
        endhouse.drum(Brass,p+ZAxis*4.531,.639,.153,18);
        endhouse.spire(Lamp,p+ZAxis*5.36,.74);
        pennant(endhouse,p+ZAxis*4.566,2.882,1.082*s,3);
        shroud(light,p+ZAxis*5.323,1.432,0xffdb74,1.724);
    }
    armillary(metres(Crown)+FVector(2.94,0,5.111),3.88,3,true);
    armillary({30.38,-22.92,8.35},2.91,0,false);
    armillary({62.73,18.3,8.43},3.417,1,false);
    armillary({101.41,-5.27,12.92},3.179,2,false);
    shop.cast(architecture,Ink::Enamel,city);
    shop.cast(housing,Ink::Enamel,clockworks);
    shop.cast(endhouse,Ink::Enamel,gatehouse);
    shop.cast(light,Ink::Firefly,gatehouse,false);

    // A soft landing mark gives a depth cue without changing the daylight shadow.
    landing=shop.pivot();
    Model shade, mark;
    shade.glow({0,0,.043},ZAxis,.481,0x101337,.56,.67);
    mark.band(Paint(0x23505a,.432),{0,0,.054},ZAxis,.316,.079,.011,24);
    mark.band(Paint(0xa6ffec,1.926),{0,0,.069},ZAxis,.317,.046,.017,24);
    shop.cast(shade,Ink::Mist,landing,false);
    shop.cast(mark,Ink::Pigment,landing,false);
    landing->SetVisibility(false,true);

    FRandomStream dice(671178);
    for (int i=0;i<8;++i)
    {
        Model streak;
        for (int j=0;j<11;++j)
        {
            const auto d=radial(Circle*j/11);
            const auto p=d*dice.FRandRange(.59f,.93f)+ZAxis*dice.FRandRange(-.371f,.798f);
            streak.spire(j%3==0?Crystal:Lamp,p,dice.FRandRange(.044f,.122f));
        }
        bursts[i]=shop.cast(streak,Ink::Enamel,nullptr,false);
        bursts[i]->SetVisibility(false,true);
    }
    // Each strip joins two consecutive samples of the *animated* wing tip.
    for (int i=0;i<24;++i)
    {
        Model thread;
        thread.tube(Paint(0xffcc66,2.69,.182,.34,.681),{0,0,0},{1,0,0},.013,.018,5,false);
        thread.tube(Paint(0xff9238,1.23,.182,.34,.193),{0,0,0},{1,0,0},.027,.041,5,false);
        traces[i]=shop.cast(thread,Ink::Firefly,nullptr,false);
        traces[i]->SetVisibility(false);
    }
    Model wake;
    for (int j=0;j<7;++j)
    {
        const double angle=Circle*j/7;
        wake.band(Paint(0xe4faf4,1.976,.037,.5,.49),{0,0,.051},ZAxis,.41,.039,.028,5,angle,.579);
        wake.spire(Paint(0xffc867,2.158,.18,.51,.81),radial(angle)*.322+ZAxis*.201,.063);
    }
    launch=shop.cast(wake,Ink::Firefly,nullptr,false);
    launch->SetVisibility(false);
}

void OrbitScene::effects(const Journey& run, double seconds, double dt)
{
    using namespace Mechanism;
    const int floor=run.pad<0 && run.rescue<=0 ? run.below() : -1;
    const bool project=floor>=0 && run.feet.z-run.platform(floor).z>.128;
    if (landing->IsVisible()!=project) landing->SetVisibility(project,true);
    if (project)
    {
        FVector p=cm(run.feet);
        const double base=run.platform(floor).z;
        p.Z=base*100;
        landing->SetRelativeLocation(p);
        landing->SetRelativeScale3D(FVector(1+limit((run.feet.z-base)*.163)));
    }
    const int bits=run.onTrail()?int(run.lanterns):run.training() ? run.stamped*2+count(run.save.rings) : int(run.save.shards | (run.save.rings<<ShardCount));
    if (savedBits>=0 && bits!=savedBits)
    {
        const int chosen=burstNext;
        burstNext=(chosen+1)%8;
        ages[chosen]=0;
        bursts[chosen]->SetRelativeLocation(cm(run.feet)+FVector(0,0,80));
        bursts[chosen]->SetVisibility(true);
    }
    savedBits=bits;
    fireworks=towards(fireworks,0,dt);
    const bool perfect=run.onTrail()?run.lanterns==7:count(run.save.shards)==ShardCount && count(run.save.rings)==GateCount;
    if (run.completed() && (perfect || run.night))
    {
        const double angle=run.finishTime*2.59;
        if (fireworks<=0 && run.finishTime<7.5)
        {
            fireworks=perfect?.264:.437;
            auto* p=bursts[burstNext];
            p->SetRelativeLocation(cm(run.feet)+radial(angle)*193+FVector(0,0,168+77*std::cos(angle)));
            p->SetVisibility(true);
            ages[burstNext]=0;
            burstNext=(burstNext+1)%8;
        }
    }
    for (int i=0;i<8;++i)
    {
        if (ages[i]>=.536) continue;
        const double t=limit((ages[i]+=dt)/.536);
        auto* node=bursts[i];
        node->SetRelativeRotation(FRotator(0,seconds*83+i*54,0));
        node->SetRelativeScale3D(FVector(.173+.982*std::sin(t*3.13)));
        if (t>=1) node->SetVisibility(false);
    }

    if (run.save.passage>0)
    {
        const double lift=run.save.passage==1 ? smooth((1-run.turning)*1.449) : 1;
        engines[0]->SetRelativeLocation(cm(Beacon)+FVector(0,0,136.2+241*lift));
    }
    else engines[0]->SetRelativeLocation(cm(Beacon)+FVector(0,0,136.2));
    if (run.pad<0 && (lastPad>=0 || (run.gust>.327 && launchTime>=.348)) && run.velocity.z>1.)
    {
        launchTime=0;
        launch->SetRelativeLocation(cm(run.feet)-FVector(0,0,run.gust>0?0:run.air*run.velocity.z*100));
        launch->SetVisibility(true);
    }
    lastPad=run.pad;
    if (launchTime<.348)
    {
        launchTime+=dt;
        const double t=limit(launchTime/.348);
        const double w=.421+1.93*smooth(t);
        launch->SetRelativeScale3D(FVector(w,w,(1-t)*1.811));
        launch->SetRelativeRotation(FRotator(0,t*56,0));
        if (t>=1) launch->SetVisibility(false);
    }
    const bool flying=run.wing>.783 && run.rescue<=0;
    FVector current[]{hero.wingTip(0),hero.wingTip(1)};
    if (!streaming && flying)
    {
        tipFrom[0]=current[0];
        tipFrom[1]=current[1];
        trailTime=0;
        streaming=true;
    }
    trailTime+=dt;
    if (trailTime<.023) return;
    trailTime=std::fmod(trailTime,.023);
    for (int j=0;j<2;++j)
    {
        auto* strip=traces[trailNext*2+j];
        const FVector link=current[j]-tipFrom[j];
        const double size=link.Size();
        const bool active=flying && streaming && size>1.3 && size<87.;
        strip->SetVisibility(active);
        if (active)
        {
            strip->SetRelativeLocationAndRotation(tipFrom[j],link.Rotation());
            strip->SetRelativeScale3D(FVector(size*.01,1,1));
        }
        tipFrom[j]=current[j];
    }
    streaming=flying;
    trailNext=(trailNext+1)%12;
    for (int i=0;i<24;++i)
    {
        auto* strip=traces[(trailNext*2+i)%24];
        if (!strip->IsVisible()) continue;
        const auto radius=.12+.88*double(i/2)/11;
        strip->SetRelativeScale3D(FVector(strip->GetRelativeScale3D().X,radius,radius));
    }
}
}
