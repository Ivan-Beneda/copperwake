#pragma once

#include "Foundry.h"

class AHUD;
class UCanvas;
class UTexture2D;

namespace Wake
{
// All coordinates in the interface are logical points. Body type and
// headlines have a common cap line, so the two faces can share a grid.
enum class Font : uint8 { Book, Display, Caps };
enum class Edge : uint8 { Left, Middle, Right };

struct Letter
{
    int x=0,y=0,w=0,h=0,ox=0,oy=0,advance=0;
};
struct Typecase
{
    UTexture2D* page=nullptr;
    TMap<int,Letter> letters;
    TMap<uint32,int> pairs;
    int em=1, width=0, height=0;
    bool open(const FString& name);
    void close();
};

namespace Paper
{
constexpr uint32 Night=0x11223a, Shade=0x091929, Deep=0x182e48, Line=0x375469;
constexpr uint32 Ivory=0xfff3d9, White=0xfffdf4, Gold=0xffcb76, Copper=0xe8875b;
constexpr uint32 Ink=0x14283a, Mint=0x89edcf, Coral=0xff8a66, Quiet=0xb6ccd4;
}

// Vector plates in the Copperwake print shop, baked into one small atlas.
// Each inscription keeps its own language, tracking and live animation.
enum class Plate : uint8
{
    Compass, Needle, Wax, Letter, Mills, Glass, Harbour, Aurora, Wings,
    Sphere, Lantern, Lit, Quill, Cancellation, Tab, Folded, Lift, Beacon
};

namespace Scrip
{
constexpr uint32 Cream=0xfff4da, Milk=0xfffbec, Marine=0x143744, Black=0x132d35;
constexpr uint32 Teal=0x00595b, Sienna=0x963c1e, SealRed=0x9a2718, Slate=0x40545b;
constexpr uint32 Brass=0xab6d32, Rule=0x9e754c, SkyBlue=0x307777, Ochre=0xecc78d;
}

class Folio
{
public:
    bool open();
    void close();
    void begin(AHUD& hud,UCanvas& surface);
    void rectangle(double x,double y,double w,double h,uint32 tint,double opacity=1);
    void shade(double x,double y,double w,double h,uint32 tint,double opacity=1);
    void line(double x,double y,double u,double v,double width,uint32 tint,double opacity=1);
    void disc(double x,double y,double r,uint32 tint,double opacity=1);
    void halo(double x,double y,double r,uint32 tint,double opacity=1);
    void plate(Plate stamp,double x,double y,double width,double height,double angle=0,double opacity=1);
    void mist(double x,double y,double width,double height,double opacity=1,uint32 tint=Scrip::Cream);
    void stationery(double right,double intro=1);
    void spread(double x,double y,double width,double height,double crease);
    void strike(double x,double y,double width,double opacity=1);
    void panel(double x,double y,double w,double h,double r,uint32 tint,double opacity=1);
    void lozenge(double x,double y,double r,uint32 tint,double opacity=1,double angle=45);
    void star(double x,double y,double r,uint32 tint,double opacity=1);
    void lantern(double x,double y,bool lit);
    void sunrise(double x,double y,double r,uint32 tint,double opacity=1);
    void ring(double x,double y,double r,double stroke,uint32 tint,double opacity=1,
              double from=0,double sweep=Circle);
    double widthOf(const FString& text,double size,Font face=Font::Book) const;
    void print(const FString& text,double x,double y,double size,uint32 tint,
               Font face=Font::Book,Edge edge=Edge::Left,double opacity=1,double maxWidth=0);
    double paragraph(const FString& text,double x,double y,double w,double size,uint32 tint,
                     double leading=1.28, double opacity=1);
    void key(const FString& symbol,double x,double y,double size,uint32 tint,
             uint32 ink=Scrip::Milk,double opacity=1);
    double units=1,w=1440,h=810;

private:
    Typecase book, display;
    UTexture2D *press=nullptr,*cloud=nullptr,*stock=nullptr;
    UTexture2D *largePress=nullptr,*smallPress=nullptr,*miniPress=nullptr;
    AHUD* canvas=nullptr;
    UTexture2D *dot=nullptr,*wash=nullptr,*frost=nullptr,*pixel=nullptr;
    void tile(UTexture2D* page,double x,double y,double width,double height,
              double u,double v,double du,double dv,uint32 tint,double opacity,double rotation=0);
    double typeset(const FString& text,double size,Font face,double x,double y,
                   uint32 tint,double opacity,AHUD* paint) const;
};
}
