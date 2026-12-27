#include "Folio.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "GameFramework/HUD.h"
#include "ImageUtils.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"

namespace Wake
{
namespace
{
#if WITH_EDITOR
// Optional layout proof for the editor runner. Measure the actual placed
// glyphs, excluding the two transparent texels around the type plates.
// Only coordinates and counts are logged. No strings leave the canvas.
struct Placement
{
    double left=1e6,top=1e6,right=-1e6,bottom=-1e6;
    void include(const Letter& g,double x,double y,double k)
    {
        left=FMath::Min(left,x+2*k);
        top=FMath::Min(top,y+2*k);
        right=FMath::Max(right,x+(g.w-2)*k);
        bottom=FMath::Max(bottom,y+(g.h-2)*k);
    }
};
struct Proof
{
    bool enabled=false;
    int frames=0,labels=0,overlaps=0,clipped=0;
    TArray<Placement> rows;
    void begin()
    {
        enabled=FParse::Param(FCommandLine::Get(),TEXT("CopperMargins"));
        frames=labels=overlaps=clipped=0;
        rows.Reset();
    }
    void frame() { if (enabled) { ++frames; rows.Reset(); } }
    void measure(const Placement& box,double w,double h)
    {
        if (box.left>=box.right) return;
        ++labels;
        if (box.left<0 || box.top<0 || box.right>w || box.bottom>h) ++clipped;
        for (const auto& old:rows)
        {
            const double dx=FMath::Min(old.right,box.right)-FMath::Max(old.left,box.left);
            const double dy=FMath::Min(old.bottom,box.bottom)-FMath::Max(old.top,box.top);
            if (dx<=1.5 || dy<=1.5) continue;
            if (++overlaps<=12)
                UE_LOG(LogTemp,Display,TEXT("COPPER: proof on frame %d, overlap at %.1f,%.1f by %.1f,%.1f"),
                       frames,box.left,box.top,dx,dy);
        }
        rows.Add(box);
    }
    void finish()
    {
        if (enabled)
            UE_LOG(LogTemp,Display,TEXT("COPPER: proof %d frames, %d labels, %d clipped, %d overlaps"),
                   frames,labels,clipped,overlaps);
        rows.Empty();
        enabled=false;
    }
};
Proof margins;
#endif

FLinearColor pencil(uint32 color,double opacity)
{
    return FLinearColor(rgb(color,uint8(255*limit(opacity))));
}

void releasePage(UTexture2D*& page)
{
    if (IsValid(page)) page->RemoveFromRoot();
    page=nullptr;
}

UTexture2D* maskPage(int style)
{
    constexpr int n=128;
    TArray<uint8> bgra;
    bgra.Reserve(n*n*4);
    for (int j=0;j<n;++j)
        for (int i=0;i<n;++i)
        {
            const double x=2*(i+.5)/n-1;
            const double y=2*(j+.5)/n-1;
            const double r=std::sqrt(x*x+y*y);
            const double alpha=style==1?smooth((1-r)*32):
                               style==2?1-smooth((x+1)*.5):
                               style==3?smooth(1-r):1.;
            bgra.Append({255,255,255,uint8(alpha*255)});
        }
    auto* out=UTexture2D::CreateTransient(n,n,PF_B8G8R8A8,NAME_None,bgra);
    if (!out) return nullptr;
    out->AddToRoot();
    out->Filter=TF_Bilinear;
    out->AddressX=TA_Clamp;
    out->AddressY=TA_Clamp;
    out->UpdateResource();
    return out;
}

UTexture2D* copperPlate(const TCHAR* file,int w,int h)
{
    TArray<uint8> png;
    const auto path=FPaths::ProjectContentDir()/TEXT("Folio")/file;
    if (!FFileHelper::LoadFileToArray(png,*path)) return nullptr;
    auto* out=FImageUtils::ImportBufferAsTexture2D(png);
    if (!out || out->GetSizeX()!=w || out->GetSizeY()!=h) return nullptr;
    out->AddToRoot();
    out->Filter=TF_Bilinear;
    out->AddressX=TA_Clamp;
    out->AddressY=TA_Clamp;
    out->UpdateResource();
    return out;
}

uint32 pairKey(int a,int b)
{
    return (uint32(a)<<16)|uint32(b);
}
}

bool Typecase::open(const FString& name)
{
    const FString base=FPaths::ProjectContentDir()/TEXT("Folio")/name;
    TArray<FString> rows;
    TArray<uint8> image;
    if (!FFileHelper::LoadFileToStringArray(rows,*(base+TEXT(".fnt"))) ||
        !FFileHelper::LoadFileToArray(image,*(base+TEXT(".png")))) return false;
    page=FImageUtils::ImportBufferAsTexture2D(image);
    if (!page) return false;
    page->AddToRoot();
    page->Filter=TF_Bilinear;
    page->UpdateResource();
    for (auto& row:rows)
    {
        const auto read=[&](const TCHAR* label)
        {
            int value=0;
            FParse::Value(*row,label,value);
            return value;
        };
        if (row.StartsWith(TEXT("common ")))
        {
            em=read(TEXT("lineHeight="));
            width=read(TEXT("scaleW="));
            height=read(TEXT("scaleH="));
        }
        else if (row.StartsWith(TEXT("char ")))
        {
            Letter ch;
            ch.x=read(TEXT("x="));
            ch.y=read(TEXT("y="));
            ch.w=read(TEXT("width="));
            ch.h=read(TEXT("height="));
            ch.ox=read(TEXT("xoffset="));
            ch.oy=read(TEXT("yoffset="));
            ch.advance=read(TEXT("xadvance="));
            letters.Add(read(TEXT("id=")),ch);
        }
        else if (row.StartsWith(TEXT("kerning ")))
        {
            pairs.Add(pairKey(read(TEXT("first=")),read(TEXT("second="))),read(TEXT("amount=")));
        }
    }
    const auto* cap=letters.Find(65);
    return em>0 && letters.Num()>130 && cap && cap->x>0 && cap->y>0 && cap->w>0 && cap->h>0 && cap->advance>0 &&
           width==page->GetSizeX() && height==page->GetSizeY();
}

void Typecase::close()
{
    releasePage(page);
    letters.Empty();
    pairs.Empty();
}

bool Folio::open()
{
#if WITH_EDITOR
    margins.begin();
#endif
    dot=maskPage(1);
    wash=maskPage(2);
    frost=maskPage(3);
    pixel=maskPage(4);
    press=copperPlate(TEXT("Press.png"),2048,2048);
    largePress=copperPlate(TEXT("Press1024.png"),1024,1024);
    smallPress=copperPlate(TEXT("Press512.png"),512,512);
    miniPress=copperPlate(TEXT("Press256.png"),256,256);
    stock=copperPlate(TEXT("Scrip.png"),1024,1024);
    cloud=copperPlate(TEXT("Mist.png"),768,384);
    return dot && wash && frost && pixel && press && stock && cloud && smallPress && largePress && miniPress &&
           book.open(TEXT("Book")) && display.open(TEXT("Display"));
}

void Folio::close()
{
    releasePage(cloud);
    releasePage(press);
    releasePage(largePress);
    releasePage(smallPress);
    releasePage(miniPress);
    releasePage(stock);
#if WITH_EDITOR
    margins.finish();
#endif
    releasePage(dot);
    releasePage(wash);
    releasePage(frost);
    releasePage(pixel);
    book.close();
    display.close();
}

void Folio::begin(AHUD& hud,UCanvas& surface)
{
#if WITH_EDITOR
    margins.frame();
#endif
    canvas=&hud;
    units=FMath::Max(.092,FMath::Min(surface.SizeX/1152.,surface.SizeY/810.));
    w=surface.SizeX/units;
    h=surface.SizeY/units;
}

void Folio::tile(UTexture2D* page,double x,double y,double width,double height,
                 double u,double v,double du,double dv,uint32 tint,double opacity,double rotation)
{
    if (opacity<=0 || width<=0 || height<=0) return;
    canvas->DrawTexture(page,float(x*units),float(y*units),float(width*units),float(height*units),
        float(u),float(v),float(du),float(dv),pencil(tint,opacity),BLEND_Translucent,1,false,
        float(rotation),FVector2D(.5,.5));
}

void Folio::plate(Plate stamp,double x,double y,double width,double height,double angle,double opacity)
{
    struct Cut { int a,b,u,v; };
    static constexpr Cut cuts[] {
        {0,0,512,512},{512,0,512,512},{1024,0,512,512},{1536,0,512,512},
        {0,512,512,512},{512,512,512,512},{1024,512,512,512},{1536,512,512,512},
        {0,1024,1024,512},{1024,1024,512,512},{1536,1024,256,512},{1792,1024,256,512},
        {0,1536,1024,256},{0,1792,1024,256},{1024,1536,512,192},
        {1024,1739,256,288},{1280,1739,256,288},{1536,1536,512,512}
    };
    static_assert(sizeof(cuts)/sizeof(Cut)==int(Plate::Beacon)+1);
    const auto& c=cuts[int(stamp)];
    // Keep fine compass ticks and small letters legible at 540p.
    const double pixels=units*2048*FMath::Max(width/c.u,height/c.v);
    auto* ink=pixels<344?miniPress:pixels<712?smallPress:pixels<1424?largePress:press;
    tile(ink,x-width*.5,y-height*.5,width,height,(c.a+.5)/2048.,(c.b+.5)/2048.,
         (c.u-1)/2048.,(c.v-1)/2048.,0xffffff,opacity,angle);
}

void Folio::mist(double x,double y,double width,double height,double opacity,uint32 tint)
{
    tile(cloud,x-width*.5,y-height*.5,width,height,0,0,1,1,tint,opacity);
}

void Folio::stationery(double right,double intro)
{
    // One unbound letter, with a folded edge and exposed sky to the right.
    const double width=right+134;
    const double off=-22*(1-smooth(intro));
    const double start=right-width+off;
    tile(stock,start+18,-9,width,h+30,0,0,1,1,Paper::Shade,.32);
    tile(stock,start+6,-13,width,h+28,0,0,1,1,Scrip::Sienna,.83);
    tile(stock,start,-14,width,h+28,0,0,1,1,0xffffff,1);
}

void Folio::spread(double x,double y,double width,double height,double crease)
{
    // An opened map. Use the same finely printed selvage at both outside edges.
    rectangle(0,0,w,h,Paper::Shade,.606);
    const double left=crease-x,right=x+width-crease;
    tile(stock,x+12,y+11,left,height,1,0,-1,1,Paper::Shade,.68);
    tile(stock,crease+11,y+11,right,height,0,0,1,1,Paper::Shade,.68);
    tile(stock,x,y,left+1,height,1,0,-1,1,0xffffff,1);
    tile(stock,crease,y,right,height,0,0,1,1,0xfffcf6,1);
    tile(wash,crease-32,y,32,height,1,0,-1,1,Scrip::Sienna,.084);
    shade(crease,y,47,height,Scrip::Sienna,.11);
    line(crease,y,crease,y+height,2.1,Scrip::Rule,.64);
    line(crease+3,y,crease+3,y+height,1.3,Scrip::Milk,.91);
    for (double at : {y+13,y+height-13})
    {
        line(x+57,at,crease-13,at,1.1,Scrip::Rule,.72);
        line(crease+13,at,x+width-57,at,1.1,Scrip::Rule,.72);
        lozenge(crease,at,5,Scrip::Brass);
    }
}

void Folio::strike(double x,double y,double width,double opacity)
{
    // A double ruling, with a calligraphic finish at the two ends.
    line(x,y,x+width,y-.6,1.55,Scrip::Sienna,opacity);
    line(x+12,y+3,x+width-31,y+2,1.16,Scrip::Brass,opacity*.69);
    lozenge(x,y,3.8,Scrip::Sienna,opacity);
    lozenge(x+width,y-.6,3.8,Scrip::Sienna,opacity);
}

void Folio::rectangle(double x,double y,double width,double height,uint32 tint,double opacity)
{
    if (opacity<=0 || width<=0 || height<=0) return;
    canvas->DrawRect(pencil(tint,opacity),float(x*units),float(y*units),
                     float(width*units),float(height*units));
}

void Folio::line(double x,double y,double u,double v,double width,uint32 tint,double opacity)
{
    if (opacity<=0) return;
    canvas->DrawLine(float(x*units),float(y*units),float(u*units),float(v*units),
                     pencil(tint,opacity),float(width*units));
}

void Folio::shade(double x,double y,double width,double height,uint32 tint,double opacity)
{
    tile(wash,x,y,width,height,0,0,1,1,tint,opacity);
}

void Folio::lantern(double x,double y,bool lit)
{
    plate(lit?Plate::Lit:Plate::Lantern,x,y,23,46);
}

void Folio::disc(double x,double y,double radius,uint32 tint,double opacity)
{
    tile(dot,x-radius,y-radius,2*radius,2*radius,0,0,1,1,tint,opacity);
}

void Folio::halo(double x,double y,double radius,uint32 tint,double opacity)
{
    tile(frost,x-radius,y-radius,2*radius,2*radius,0,0,1,1,tint,opacity);
}

void Folio::panel(double x,double y,double width,double height,double round,uint32 tint,double opacity)
{
    const double r=FMath::Min(round,FMath::Min(width,height)*.5);
    rectangle(x+r,y,width-2*r,height,tint,opacity);
    rectangle(x,y+r,r,height-2*r,tint,opacity);
    rectangle(x+width-r,y+r,r,height-2*r,tint,opacity);
    for (int i=0;i<2;++i)
        for (int j=0;j<2;++j)
            tile(dot,x+i*(width-r),y+j*(height-r),r,r,i*.5,j*.5,.5,.5,tint,opacity);
}

void Folio::lozenge(double x,double y,double r,uint32 tint,double opacity,double angle)
{
    const double q=r*.707107;
    tile(pixel,x-q,y-q,2*q,2*q,0,0,1,1,tint,opacity,angle);
}

void Folio::star(double x,double y,double r,uint32 tint,double opacity)
{
    lozenge(x,y,r*.632,tint,opacity);
    line(x,y-r,x,y+r,r*.235,tint,opacity);
    line(x-.823*r,y,x+.823*r,y,r*.222,tint,opacity);
    disc(x,y,r*.321,Paper::White,.51*opacity);
}

void Folio::ring(double x,double y,double r,double stroke,uint32 tint,double opacity,
                 double from,double sweep)
{
    const int count=FMath::Clamp(int(std::abs(sweep)*r*.23),10,110);
    double u=x+r*std::cos(from), v=y+r*std::sin(from);
    for (int i=1;i<=count;++i)
    {
        const double a=from+sweep*i/count;
        const double nx=x+r*std::cos(a), ny=y+r*std::sin(a);
        line(u,v,nx,ny,stroke,tint,opacity);
        u=nx;
        v=ny;
    }
}

void Folio::sunrise(double x,double y,double r,uint32 tint,double opacity)
{
    ring(x,y,r*.668,r*.046,tint,opacity);
    ring(x,y,r*.518,r*.023,tint,opacity);
    for (int k=0;k<16;++k)
    {
        const double a=Circle*k/16;
        const double s=r*std::cos(a), t=r*std::sin(a);
        const double e=k%4==0?1.14:k%2?.864:1.04;
        line(x+s*.751,y+t*.751,x+s*e,y+t*e,r*(k%2?.041:.076),tint,opacity);
    }
    star(x,y,r*.36,tint,opacity);
}

double Folio::typeset(const FString& text,double size,Font face,double x,double y,
                      uint32 tint,double opacity,AHUD* paint) const
{
#if WITH_EDITOR
    Placement bounds;
#endif
    const auto& data=face==Font::Display?display:book;
    const auto factor=size/data.em;
    const double tracking=face==Font::Caps?.126*size:face==Font::Display?-.025*size:0;
    double head=0;
    int previous=0;
    const FLinearColor color=pencil(tint,opacity);
    for (const TCHAR code:text)
    {
        const auto* letter=data.letters.Find(int(code));
        if (!letter) letter=data.letters.Find(63);
        if (!letter) continue;
        const auto& g=*letter;
        if (previous)
        {
            if (const auto* gap=data.pairs.Find(pairKey(previous,int(code)))) head+=*gap*factor;
            head+=tracking;
        }
        if (paint && code!=TEXT(' '))
        {
            const double u=x+head+factor*g.ox;
            const double v=y+factor*g.oy;
#if WITH_EDITOR
            if (margins.enabled) bounds.include(g,u,v,factor);
#endif
            const double gain=units*factor;
            paint->DrawTexture(data.page,float(u*units),float(v*units),float(g.w*gain),float(g.h*gain),
                float(g.x)/data.width,float(g.y)/data.height,float(g.w)/data.width,float(g.h)/data.height,
                color,BLEND_Translucent);
        }
        head+=g.advance*factor;
        previous=int(code);
    }
#if WITH_EDITOR
    if (paint && margins.enabled) margins.measure(bounds,w,h);
#endif
    return head;
}

double Folio::widthOf(const FString& text,double size,Font face) const
{
    return typeset(text,size,face,0,0,0,0,nullptr);
}

void Folio::print(const FString& text,double x,double y,double size,uint32 tint,
                  Font face,Edge edge,double opacity,double maxWidth)
{
    if (text.IsEmpty() || opacity<=0) return;
    if (maxWidth>0 || edge!=Edge::Left)
    {
        auto width=widthOf(text,size,face);
        if (maxWidth>0 && width>maxWidth) { size*=maxWidth/width; width=maxWidth; }
        if (edge==Edge::Middle) x-=width*.5;
        if (edge==Edge::Right) x-=width;
    }
    typeset(text,size,face,x,y,tint,opacity,canvas);
}

double Folio::paragraph(const FString& text,double x,double y,double width,double size,uint32 tint,
                        double leading,double opacity)
{
    TArray<FString> words;
    text.ParseIntoArray(words,TEXT(" "),true);
    FString lineText;
    for (const auto& word:words)
    {
        const FString joined=lineText.IsEmpty()?word:lineText+TEXT(" ")+word;
        if (widthOf(joined,size)>width && !lineText.IsEmpty())
        {
            print(lineText,x,y,size,tint,Font::Book,Edge::Left,opacity);
            y+=size*leading;
            lineText=word;
        }
        else lineText=joined;
    }
    if (!lineText.IsEmpty())
    {
        print(lineText,x,y,size,tint,Font::Book,Edge::Left,opacity);
        y+=size*leading;
    }
    return y;
}

void Folio::key(const FString& symbol,double x,double y,double size,uint32 tint,uint32 ink,double opacity)
{
    const double width=FMath::Max(size,widthOf(symbol,size*.59)+size*.57);
    // Round enamel typewriter keys. Wide keys share the same metal lip.
    panel(x-width*.5-1.6,y-size*.5-.3,width+3.2,size+3.8,size*.5,Scrip::Brass,opacity);
    panel(x-width*.5-1.2,y-size*.5-1.2,width+2.4,size+2.4,size*.5,Scrip::Milk,opacity);
    panel(x-width*.5,y-size*.5,width,size,size*.5,tint,opacity);
    print(symbol,x,y-size*.303,size*.59,ink,Font::Book,Edge::Middle,opacity);
}
}
