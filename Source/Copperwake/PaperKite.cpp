#include "OrbitScene.h"

namespace Wake
{
namespace Relay
{
using namespace Tint;
const FVector X(1,0,0),Y(0,1,0),Z(0,0,1);
const Paint vermilion(0xce3d2c,.126,.069,.623);
const Paint parchment(0xffedc4,.169,.069,.521);
const Paint indigo(0x125268,.117,.095,.593);

// A folded letter on an enamel plate. The sealing wax stands proud
// of the surface, even on the two-sided station signs.
void letter(Model& m,FVector at,FVector out,FVector up,double s)
{
    const FVector side=FVector::CrossProduct(up,out).GetSafeNormal();
    const auto point=[&](double u,double v,double depth)
    {
        return at+(side*u+up*v+out*depth)*s;
    };
    m.quad(Iron,point(-.586,-.399,0),point(.586,-.399,0),point(.586,.399,0),point(-.586,.399,0),out);
    m.quad(parchment,point(-.52,-.331,.031),point(.52,-.331,.031),
           point(.52,.331,.031),point(-.52,.331,.031),out);
    for (int sign:{-1,1})
    {
        m.beam(indigo,point(0,-.091,.055),point(sign*.524,.326,.055),s*.059,s*.043);
        m.beam(Brass,point(0,.039,.045),point(sign*.519,-.324,.045),s*.051,s*.031);
    }
    m.tube(vermilion,point(0,-.038,.047),point(0,-.038,.115),s*.131,s*.129,10);
    m.tube(Gilt,point(0,-.038,.117),point(0,-.038,.126),s*.066,s*.067,4);
}

void cover(Model& m,FVector a,FVector b,FVector c,FVector d,const Paint& top)
{
    m.quad(top,a,b,c,d,Z);
    m.quad(parchment,a,b,c,d,-Z);
}

// The span has a second joint, so the upstroke folds at the wrist.
// Each feather is a solid folded vane rather than a scaled flat mesh.
void pinions(Model& arm,Model& sail,double sign,const Paint& hue)
{
    const auto out=Y*sign;
    const auto wrist=out*.68-X*.077;
    arm.tube(Brass,{0,0,0},wrist,.081,.055,7);
    arm.ball(Gilt,wrist,FVector(.096),7,4);
    cover(arm,X*.076,wrist+X*.087,wrist-X*.576,-X*.67,hue);
    for (int i=0;i<5;++i)
    {
        const double a=i/5.,b=(i+1)/5.;
        const auto start=-X*(.581*a),end=-X*(.581*b);
        const auto tip=out*(1.138-a*.673)-X*(.176+a*1.013)+Z*(.061+.063*i);
        const auto ridge=FMath::Lerp((start+end)*.5,tip,.677)+Z*.057;
        sail.face(i%2?hue:parchment,start,ridge,tip,Z);
        sail.face(i%2?parchment:Gilt,ridge,end,tip,Z);
        sail.face(hue,start,end,ridge,Z);
        sail.face(hue,start,tip,end,-Z);
        sail.tube(Brass,start,tip,.022,.007,5);
    }
    arm.beam(Gilt,-X*.502,wrist-X*.465,.062,.032);
    arm.beam(Chalk,-X*.388,wrist-X*.348,.046,.026);
}
}

void postalStandard(Model& m,FVector foot,int side,int area,double size)
{
    using namespace Relay;
    const auto out=Y*side;
    const auto top=foot+Z*size*2.788;
    const auto bar=top-Z*.348*size;
    const auto end=bar+out*(1.389*size);
    const auto heart=bar+(out*.724-Z*.862)*size;
    const Paint hue(Cloth[area],.126,.243,.519);
    m.drum(Iron,foot+Z*.074,.147*size,.439*size,9);
    m.tube(Brass,foot,top,.078*size,.036*size,9);
    m.tube(Iron,bar-out*.196*size,end,.064*size,.036*size,8);
    m.tube(Brass,bar-Z*.495*size,bar+out*.366*size,.041*size,.036*size,7);
    m.spire(Gilt,end,.139*size);
    m.spire(Lamp,top+Z*.076*size,.156*size);
    m.band(Brass,top+Z*.076*size,X,.234*size,.038*size,.051*size,15);
    for (int sign:{-1,1})
    {
        const auto d=out*sign;
        const auto link=bar+out*.724*size+d*.368*size;
        m.band(Brass,link-Z*.108*size,Y,.119*size,.024*size,.044*size,9);
        m.tube(Brass,link-Z*.192*size,heart+d*.368*size+Z*.531*size,.026*size,.026*size,6);
        const auto normal=X*sign;
        const auto at=heart+normal*(.036*size);
        const auto corner=[&](double u,double v){return at+(out*u+Z*v)*size;};
        m.quad(hue,corner(-.531,.562),corner(.531,.562),corner(.531,-.559),corner(-.531,-.559),normal);
        m.face(hue,corner(.531,-.559),corner(-.531,-.559),corner(0,-.882),normal);
        m.tube(Brass,corner(-.531,.562),corner(-.531,-.559),.021*size,.021*size,5);
        m.tube(Brass,corner(-.531,-.559),corner(0,-.882),.021*size,.021*size,5);
        letter(m,at+normal*.011*size,normal,Z,.723*size);
        for (int i=0;i<6;++i)
        {
            const double a=i*.159-.482;
            const auto ink=i%2?parchment:Gilt;
            const auto shim=normal*.012*size;
            m.quad(ink,corner(a,.358)+shim,corner(a+.126,.358)+shim,
                   corner(a+.216,.483)+shim,corner(a+.09,.483)+shim,normal);
        }
    }
    m.tube(Brass,heart+out*.529*size+Z*.553*size,heart-out*.529*size+Z*.553*size,
           .04*size,.04*size,6);
    m.spire(Gilt,heart-Z*.861*size,.088*size);
}

void mailRim(Model& m,double radius)
{
    using namespace Relay;
    // The skewed two-colour border also appears on the edges of Pip's letters.
    const double r=radius*.705;
    m.band(Brass,Z*.013,Z,r+.154,.031,.011,72);
    m.band(Brass,Z*.013,Z,r-.067,.031,.011,72);
    for (int i=0;i<48;++i)
    {
        const double a=i*Circle/48;
        const auto point=[&](double turn,double edge)
        {
            return radial(a+turn)*(r+edge)+Z*.026;
        };
        m.quad(i%2?indigo:vermilion,point(-.045,-.045),point(.028,-.045),
               point(.068,.135),point(-.005,.135),Z);
    }
}

void PaperKite::make(Foundry& shop,int id)
{
    using namespace Relay;
    const auto hue=id==1?indigo:vermilion;
    body=shop.pivot();
    Model hull;
    hull.ball(hue,{0,0,0},{.634,.259,.211},11,6);
    hull.ball(InkBlue,X*.384+Z*.086,{.27,.241,.236},11,6);
    hull.band(Gilt,X*.365,X,.248,.041,.093,14);
    hull.tube(Brass,X*.586+Z*.095,X*.953+Z*.016,.113,.005,7);
    hull.band(Brass,-X*.203,X,.236,.043,.115,14);
    hull.box(Bronze,-Z*.201-X*.084,{.633,.56,.446});
    for (int i=0;i<2;++i)
    {
        const int sign=i?1:-1;
        const auto side=Y*sign;
        letter(hull,side*.286-Z*.217-X*.084,side,Z,.508);
        hull.ball(Crystal,X*.483+side*.201+Z*.117,FVector(.064),8,4);
        hull.face(hue,-X*.394,-X*.893+side*.577+Z*.09,-X*.936,Z);
        hull.face(Chalk,-X*.394,-X*.893+side*.577+Z*.09,-X*.936,-Z);
        hull.tube(Gilt,-X*.496,-X*.893+side*.577+Z*.09,.046,.011,5);
        wing[i]=shop.pivot(body,side*.17+X*.121+Z*.122);
        tip[i]=shop.pivot(wing[i],side*.68-X*.077);
        Model arm,sail;
        pinions(arm,sail,sign,hue);
        shop.cast(arm,Ink::Enamel,wing[i],false);
        shop.cast(sail,Ink::Enamel,tip[i],false);
    }
    shop.cast(hull,Ink::Enamel,body,false);
}

void PaperKite::glide(double elapsed,int id,bool quiet)
{
    // A real orbit in the sky, independent of camera or player position.
    // The far bank stays above the playable deck on all flights.
    const double time=quiet?0:elapsed;
    const double offset=2.31+id*.657;
    const double a=time*(.263+.016*id)+offset;
    const double ca=std::cos(a),sa=std::sin(a);
    const double beat=time*(4.19+id*.237)+3.71*id;
    const auto at=FVector(43.1+ca*19.861+id*4.438,-12.911+sa*4.181-id*1.831,
                          8.517+.891*std::sin(a*1.63+id)+.137*std::sin(beat-.35)+.422*id);
    const double yaw=std::atan2(ca*4.181,-sa*19.861)*360/Circle;
    body->SetRelativeLocationAndRotation(at*100,FRotator(3.2*std::cos(a*1.63+id),yaw,13.4*ca));
    body->SetRelativeScale3D(FVector(id?.811:1.174));
    const double spread=.263+.386*std::sin(beat);
    const double flex=-.316+.417*std::sin(beat-.994);
    for (int i=0;i<2;++i)
    {
        const auto axis=FVector::ForwardVector*(i?1.:-1.);
        wing[i]->SetRelativeRotation(FQuat(axis,spread));
        tip[i]->SetRelativeRotation(FQuat(axis,flex));
    }
}
}
