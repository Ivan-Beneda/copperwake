#include "StarYard.h"
#include "OrbitScene.h"

namespace Wake
{
namespace Hull
{
using namespace Tint;
const FVector X(1,0,0), Y(0,1,0), Z(0,0,1);

struct Rib
{
    double x, z, width, height;
    FVector point(double t) const { return {x,width*std::cos(t),z+height*std::sin(t)}; }
};

// An asymmetric loft gives the whale its rounded forehead, long chin and
// narrow tail. The lower strakes follow the curve all the way to the bow.
constexpr Rib fore[] {
    {-2.67,.02,.766,.877}, {-2.12,.02,1.001,1.128}, {-1.43,.04,1.308,1.36},
    {-.51,.05,1.576,1.536}, {.39,.073,1.768,1.656}, {1.46,.061,1.823,1.699},
    {2.47,.026,1.776,1.657}, {3.17,.003,1.666,1.541}, {3.74,-.023,1.448,1.358},
    {4.17,-.073,1.161,1.095}, {4.505,-.131,.717,.793}, {4.676,-.196,.342,.402},
    {4.72,-.203,.006,.007}
};
constexpr Rib stem[] {
    {-2.66,.22,.295,.277}, {-2.24,.212,.312,.324}, {-1.69,.183,.377,.411},
    {-.95,.122,.543,.594}, {-.34,.053,.686,.787}, {.16,.02,.769,.89}
};

void skin(Model& body,const Rib* form,int n,bool calf)
{
    constexpr int facets = 36;
    const Paint lacquer(calf?0x71d1c7:0x168a96,.067,.41,.35);
    const Paint deep(calf?0x207f8b:0x164264,.084,.34,.411);
    const Paint belly(calf?0xffefc6:0xf7ceb0,.092,.128,.471);
    for (int j=0; j<n-1; ++j)
    {
        const auto& a = form[j];
        const auto& b = form[j+1];
        for (int i=0; i<facets; ++i)
        {
            const double start=Circle*i/facets, end=Circle*(i+1)/facets;
            const double mid=(start+end)*.5;
            const auto v0=a.point(start), v1=b.point(start), v2=b.point(end), v3=a.point(end);
            const FVector radialPart(0,std::cos(mid),std::sin(mid));
            const double stripe=std::sin(mid);
            const Paint tint=stripe<-.39 ? belly : stripe<-.32 ? Gilt :
                             stripe<.032 ? deep : stripe<.65 ? lacquer : deep;
            body.quad(tint,v0,v1,v2,v3,radialPart);
            if (stripe<-.46 || i==4 || i==14)
            {
                const double r=stripe<-.46 ? .014 : .027;
                body.tube(stripe<-.46 ? Bronze : Gilt,v0,v1,r,r,5,false);
            }
            if (j%3==1 && j<7 && stripe>-.37)
                body.tube(Brass,v0,v3,.019,.019,5,false);
        }
    }
}

void foil(Model& m,double side,bool fluke,bool young)
{
    // Five cambered stations and a swept tip. A second surface closes
    // the hull so the underside reads when the courier is beneath Vela.
    struct Station { double u, ahead, behind, height; };
    constexpr Station plane[] {
        {0,.651,-.518,0},{.52,.332,-1.03,-.112},{1.37,-.049,-1.75,-.274},
        {2.127,-.732,-2.16,-.447},{2.742,-1.628,-2.4,-.513},{3.284,-2.721,-2.73,-.398}
    };
    constexpr Station tail[] {
        {0,.221,-1.267,.128},{.498,.061,-1.785,.073},{1.28,-.393,-2.03,-.035},
        {1.96,-1.026,-2.22,-.094},{2.484,-1.657,-2.406,-.043},{2.931,-2.758,-2.764,.104}
    };
    const auto* form=fluke ? tail : plane;
    const Paint top(young?0x44b7a3:0x185877,.08,.28,.339);
    for (int j=0; j<5; ++j)
    {
        const auto& a=form[j]; const auto& b=form[j+1];
        const FVector l0(a.ahead,a.u*side,a.height), r0(a.behind,a.u*side,a.height);
        const FVector l1(b.ahead,b.u*side,b.height), r1(b.behind,b.u*side,b.height);
        for (int sign:{-1,1})
        {
            const auto n=Z*sign;
            const FVector c0=FMath::Lerp(l0,r0,.374)+n*(.176-j*.033);
            const FVector c1=FMath::Lerp(l1,r1,.374)+n*(.143-j*.033);
            m.quad(sign>0?Jade:Chalk,l0,l1,c1,c0,n);
            m.quad(sign>0?top:Tile,c0,c1,r1,r0,n);
            m.tube(Brass,c0,l0,.018,.018,5);
            m.tube(Brass,c0,r0,.018,.018,5);
        }
        m.tube(Gilt,l0,l1,.052,.044,6);
        m.tube(Brass,r0,r1,.033,.026,6);
        if (j==4) m.ball(Crystal,l1,FVector(.093),8,5);
    }
}

void port(Model& m,FVector p,double side,double size,bool eye)
{
    const FVector n=Y*side;
    m.tube(Bronze,p-n*.096,p+n*.119,size*1.17,size*1.128,20);
    m.band(Gilt,p+n*.13,n,size,.066,.136,24);
    m.tube(eye?Iron:Crystal,p+n*.119,p+n*.203,size*.868,size*.83,24);
    if (!eye) return;
    m.band(Crystal,p+n*.205,n,size*.69,.046,.032,20);
    m.ball(Chalk,p+n*.234+X*.078+Z*.064,FVector(.067),10,6);
    m.ball(Chalk,p+n*.227-X*.036-Z*.093,FVector(.033),8,5);
    for (int j=0; j<8; ++j)
    {
        const double a=Circle*j/8;
        m.ball(Brass,p+n*.207+(X*std::cos(a)+Z*std::sin(a))*size,FVector(.028),6,4);
    }
}
}

void SkyWhale::cast(Foundry& shop,USceneComponent* parent,bool young)
{
    using namespace Hull;
    body=shop.pivot(parent);
    spine=shop.pivot(body,{-2.55,0,.0});
    flukes=shop.pivot(spine,{-2.41,0,.168});
    Model hull, joint, blade, diadem, spray;
    skin(hull,fore,UE_ARRAY_COUNT(fore),young);
    skin(joint,stem,UE_ARRAY_COUNT(stem),young);
    hull.ball(InkBlue,{-2.521,0,0},{.565,.862,.952},22,12);
    hull.band(Gilt,{-2.516,0,0},X,.865,.081,.178,28);
    joint.ball(Iron,{-2.439,0,.218},{.411,.362,.357},16,9);
    joint.band(Brass,{-2.456,0,.215},X,.396,.125,.297,22);
    for (int j=0; j<2; ++j)
    {
        const double side=j?1.:-1.;
        port(hull,{2.521,1.741*side,.151},side,.337,true);
        const auto chin=[&](int i)
        {
            const double arc=.097+.172*std::sin((i-6)*Circle/14.);
            const double theta=j?-arc:Circle*.5+arc;
            return fore[i].point(theta)+Y*(side*.036)+X*(i>=10?.037:.0);
        };
        for (int i=7;i<12;++i)
        {
            hull.tube(Iron,chin(i),chin(i+1),.072,.066,9);
            hull.tube(Gilt,chin(i)-Z*.084,chin(i+1)-Z*.084,.024,.021,7);
        }
        hull.ball(Iron,chin(7),FVector(.089),8,5);
        port(hull,{.672,1.737*side,.565},side,.108,false);
        port(hull,{-.071,1.569*side,.522},side,.096,false);
        port(hull,{-.769,1.427*side,.438},side,.081,false);
        const FVector seam(.261,side*1.573,-.541);
        port(hull,seam,side,.393,false);
        flipper[j]=shop.pivot(body,seam+Y*(side*.183));
        Model wing;
        foil(wing,side,false,young);
        shop.cast(wing,Ink::Enamel,flipper[j],false);
        foil(blade,side,true,young);
        hull.tube(Brass,{2.627,1.32*side,1.056},{2.29,.681*side,1.671},.064,.042,7);
        for (int k=0; k<5; ++k)
        {
            const double x=2.997+.211*k;
            const double y=1.61-.079*k-.012*k*k;
            hull.ball(k%2?Chalk:Brass,{x,side*y,.389-.056*k},FVector(.057-.003*k),8,5);
        }
    }
    // A small brass harbour sits on the back of the older animal.
    const FVector beacon(1.38,0,1.685);
    hull.drum(Bronze,beacon,.548,.181,22);
    hull.drum(Gilt,beacon+Z*.14,.492,.142,22);
    hull.drum(Aqua,beacon+Z*.31,.418,.242,22);
    for (int j=0; j<2; ++j)
    {
        const FVector p=beacon+Y*(j?.206:-.206);
        hull.drum(Brass,p+Z*.505,.171,.188,14);
        hull.drum(Iron,p+Z*.606,.136,.021,14);
    }
    if (!young)
    {
        for (int j=0; j<8; ++j)
        {
            const double angle=Circle*j/8.;
            const FVector p=radial(angle)*.631+FVector(-.734,0,1.38);
            hull.tube(Brass,p,p+Z*.458,.03,.044,6);
            hull.ball(Gilt,p+Z*.5,FVector(.061),7,4);
        }
        hull.drum(Bronze,{-.734,0,1.381},.772,.182,20);
        hull.drum(Brass,{-.734,0,1.464},.812,.082,20);
        hull.drum(Iron,{-.734,0,1.621},.467,.244,18);
        crown=shop.pivot(body,{-.734,0,2.079});
        diadem.band(Brass,{0,0,0},Y,.66,.054,.096,24);
        diadem.band(Gilt,{0,0,0},X,.57,.047,.049,22);
        diadem.spire(Lamp,{0,0,0},.369);
        shop.cast(diadem,Ink::Enamel,crown,false);
    }
    spout=shop.pivot(body,beacon+Z*.606);
    for (int i=0; i<41; ++i)
    {
        const double a=i*2.399963, t=(i+1)/42.;
        const FVector p=Z*(t*2.08)+radial(a)*(.117+t*t*.939)-X*(.777*t*t);
        spray.ball(i%4?Crystal:Lamp,p,FVector(.024+.049*std::sin(i*.595)*std::sin(i*.595)),6,4);
    }
    shop.cast(spray,Ink::Enamel,spout,false);
    shop.cast(hull,Ink::Enamel,body,false);
    shop.cast(joint,Ink::Enamel,spine,false);
    shop.cast(blade,Ink::Enamel,flukes,false);
    if (young) body->SetRelativeScale3D(FVector(.531));
}

void SkyWhale::swim(FVector location,double bearing,double clock,double bend,bool quiet)
{
    const double beat=clock*1.89;
    const double bank=quiet?0:limit(bend,-1.,1.)*7.9;
    const double swell=quiet?.32:1.;
    body->SetRelativeLocationAndRotation(location*100,
        FRotator(swell*3.48*std::sin(beat-.71),bearing*360/Circle,bank));
    spine->SetRelativeRotation(FRotator(swell*17.1*std::sin(beat),0,0));
    flukes->SetRelativeRotation(FRotator(swell*19.86*std::sin(beat-.915),0,0));
    for (int i=0; i<2; ++i)
        flipper[i]->SetRelativeRotation(FRotator(0,0,
            (i?-1:1)*swell*(8.1*std::sin(beat*.5+.356*i)-4.5)-bank*.55));
    if (crown) crown->SetRelativeRotation(FRotator(0,clock*(quiet?4.:29.),0));
    const double breath=std::fmod(clock+1.55,6.42);
    const bool visible=!quiet && breath<1.867;
    if (spout->IsVisible()!=visible) spout->SetVisibility(visible,true);
    if (visible)
    {
        const double height=std::sin(breath*Circle/3.734);
        spout->SetRelativeScale3D(FVector(.44+.564*breath,.47+.51*breath,.006+height));
        spout->SetRelativeRotation(FRotator(0,breath*57,0));
    }
}
}
