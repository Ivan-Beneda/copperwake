#include "Folio.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "GameFramework/HUD.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"

namespace Wake
{
namespace
{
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
    dot=maskPage(1);
    wash=maskPage(2);
    frost=maskPage(3);
    pixel=maskPage(4);
    return dot && wash && frost && pixel && book.open(TEXT("Book")) && display.open(TEXT("Display"));
}

void Folio::close()
{
    releasePage(dot);
    releasePage(wash);
    releasePage(frost);
    releasePage(pixel);
    book.close();
    display.close();
}

void Folio::begin(AHUD& hud,UCanvas& surface)
{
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
            const double gain=units*factor;
            paint->DrawTexture(data.page,float(u*units),float(v*units),float(g.w*gain),float(g.h*gain),
                float(g.x)/data.width,float(g.y)/data.height,float(g.w)/data.width,float(g.h)/data.height,
                color,BLEND_Translucent);
        }
        head+=g.advance*factor;
        previous=int(code);
    }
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
    const double width=FMath::Max(size,widthOf(symbol,size*.56)+size*.48);
    panel(x-width*.5,y-size*.5+2.6,width,size,size*.192,ink,opacity*.55);
    panel(x-width*.5,y-size*.5,width,size,size*.192,tint,opacity);
    print(symbol,x,y-size*.274,size*.56,ink,Font::Book,Edge::Middle,opacity);
}
}
