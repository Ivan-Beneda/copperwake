#include "Voyage.h"
#include "CopperMode.h"

namespace Wake
{
namespace ChartTable
{
struct Layout
{
    double x, y;
    const StarChart& chart;
    Layout(const Folio& f,const StarChart& pattern) : x((f.w-1092)*.5), y((f.h-810)*.5), chart(pattern) {}
    double px(int n) const { return x+55+61*chart.sky[n].x; }
    double py(int n) const { return y+203+65*chart.sky[n].y; }
    double row(int k) const { return y+371+k*61; }
    double col() const { return x+762; }
    int starAt(double a,double b) const
    {
        for (int n=0; n<chart.stars; ++n)
        {
            const double dx=a-px(n), dy=b-py(n);
            if (dx*dx+dy*dy<=28*28) return n;
        }
        return -1;
    }
    int buttonAt(double a,double b) const
    {
        if (a<col() || a>col()+319) return -1;
        for (int k=0; k<5; ++k)
            if (b>=row(k) && b<=row(k)+51) return k;
        return -1;
    }
};
}

void Voyage::chartMouse()
{
    if (hidden) return;
    double x=0,y=0;
    if (!player->GetMousePosition(x,y)) return;
    mouseX=x/page.units;
    mouseY=y/page.units;
    if (!pressed(EKeys::LeftMouseButton)) return;
    const ChartTable::Layout layout(page,trip.trace.chart());
    const int node=layout.starAt(mouseX,mouseY);
    if (node>=0) { queued.target=node; return; }
    switch (layout.buttonAt(mouseX,mouseY))
    {
        case 0: queued.use=true; break;
        case 1: queued.recall=true; break;
        case 2: queued.clue=true; break;
        case 3: queued.reset=true; break;
        case 4: queued.leave=true; break;
        default: break;
    }
}

void Voyage::drawChart()
{
    using namespace Scrip;
    const auto& trace=trip.trace;
    const auto& chart=trace.chart();
    const ChartTable::Layout table(page,chart);
    const double x=table.x,y=table.y,col=table.col();
    const double pulse=ledger.settings.steady?0:std::sin(seconds*2.813);
    const bool back=trip.suggestion==-2 || trace.choice()<0;
    const int cursor=controller || hidden?-1:table.starAt(mouseX,mouseY);
    const int hover=controller || hidden?-1:table.buttonAt(mouseX,mouseY);
    // Pointer hover has its own outline. It cannot change which line
    // Enter draws after the player selects a neighbour with the keys.
    const int aim=trace.choice();
    page.spread(x-57,y+2,1206,806,x+734);
    page.plate(Plate::Sphere,x+360,y+396,548,548,ledger.settings.steady?0:seconds*.89,.158);
    page.plate(Plate::Quill,x+552,y+89,138,39,-8,.81);
    page.print(chartName(trip.flight),x+19,y+44,56,Marine,Font::Display,Edge::Left,1,451);
    page.print(FString::Printf(TEXT("%d / %d"),trace.length(),chart.lines),x+705,y+65,31,
               Sienna,Font::Book,Edge::Right);
    for (int i=0;i<chart.lines;++i)
    {
        const double pitch=696./chart.lines;
        const double u=x+9+i*pitch;
        const bool drawn=i<trace.length();
        page.line(u,y+130,u+pitch-4,y+130,drawn?3.2:1.55,drawn?Teal:Rule);
        if (drawn) page.lozenge(u+pitch*.5,y+130,4.76,Teal);
    }
    for (int k=0;k<11;++k)
    {
        const double u=x+55+k*61;
        page.line(u,y+171,u,y+622,1.02,0xdcbf91,.52);
    }
    for (int k=0;k<7;++k)
    {
        const double v=y+203+k*65;
        page.line(x+21,v,x+697,v,1.02,0xdcbf91,.52);
    }
    for (int k=0; k<75; ++k)
    {
        const double a=x+36+(k*197)%653, b=y+176+(k*121)%437;
        page.disc(a,b,k%5==0?1.93:1.16,Rule,.516);
    }
    // Draw crossings in three passes. A wider outline preserves the
    // selected line over already drawn strokes at an intersection.
    for (int pass=0; pass<3; ++pass)
    for (int i=0; i<chart.lines; ++i)
    {
        const int a=chart.stroke[i],b=chart.stroke[i+1];
        const bool current=trace.edgeTo(aim)==i;
        const bool done=trace.used(i);
        if (pass!=(current?2:done?1:0)) continue;
        const auto tint=current?Sienna:done?Teal:Slate;
        const double weight=current?6.1:done?4.7:2.33;
        const auto ax=table.px(a),ay=table.py(a),bx=table.px(b),by=table.py(b);
        page.line(ax,ay,bx,by,weight+5.33,Cream);
        page.line(ax,ay,bx,by,weight,tint,current || done?1:.841);
        if (current)
        {
            // Moving leading bead reinforces direction. Its static version
            // remains closer to the chosen neighbour than to the start.
            const double along=trace.node()==a?.638+.06*pulse:.362-.06*pulse;
            const double dx=ax+(bx-ax)*along,dy=ay+(by-ay)*along;
            page.disc(dx,dy,7.6,Marine);
            page.disc(dx,dy,4.7,Paper::Gold);
        }
        if (done)
        {
            const auto mx=(ax+bx)*.5,my=(ay+by)*.5;
            page.lozenge(mx,my,5.23,Teal);
        }
    }
    for (int k=0; k<chart.stars; ++k)
    {
        const auto u=table.px(k),v=table.py(k);
        const bool active=k==trace.node(),chosen=k==aim,available=trace.edgeTo(k)>=0;
        const bool hinted=trip.suggestion==k;
        const bool toward=active || chosen || available;
        const auto ink=active?Teal:chosen?Sienna:available?Marine:Slate;
        if (active || chosen || hinted) page.halo(u,v,36+3*pulse,ink,.38);
        page.disc(u,v,23,Cream);
        if (active || chosen) page.disc(u,v,19,ink);
        else page.ring(u,v,18.3,available?2.45:1.57,ink,toward?1:.66);
        if (active) page.ring(u,v,25,2.24,Teal);
        if (cursor==k && available) page.ring(u,v,26.5,2.35,Marine);
        if (hinted)
        {
            page.disc(u+17,v-17,13,Marine);
            page.star(u+17,v-17,10,Paper::Gold);
        }
        if (chosen)
        {
            page.lozenge(u-25,v,4.84,Sienna);
            page.lozenge(u+25,v,4.84,Sienna);
        }
        page.print(FString::FromInt(k+1),u,v-10,21,chosen||active?Milk:ink,Font::Book,Edge::Middle);
    }
    page.print(say(TEXT("Mapa hviezd"),TEXT("Star chart")),col,y+70,32,Sienna,Font::Display,Edge::Left,1,310);
    page.paragraph(say(TEXT("Začni pri dvojitom kruhu. Prejdi všetky čiary práve raz. Cez hviezdu smieš prejsť aj viackrát."),
                       TEXT("Start at the double ring. Use every line exactly once. You can visit a star more than once.")),
                   col,y+140,315,bigger()?23:21,Black,1.268);
    const auto* changeKey=controller?TEXT("D-pad"):TEXT("A  D");
    page.key(changeKey,col+37,y+311,32,Slate);
    page.print(say(TEXT("Vybrať susednú"),TEXT("Cycle neighbours")),col+95,y+300,21,Slate,Font::Book,Edge::Left,1,221);
    const TCHAR* labels[]{say(TEXT("Spojiť"),TEXT("Connect")),say(TEXT("O krok späť"),TEXT("Undo one line")),
        say(TEXT("Ukázať radu"),TEXT("Hint")),say(TEXT("Od začiatku"),TEXT("Start over")),
        say(TEXT("Späť k majáku"),TEXT("Leave chart"))};
    const TCHAR* keys[]{controller?TEXT("A"):TEXT("E"),controller?TEXT("LB"):TEXT("R"),
                        controller?TEXT("Y"):TEXT("H"),controller?TEXT("RB"):TEXT("G"),
                        controller?TEXT("B"):TEXT("Esc")};
    for (int k=0; k<5; ++k)
    {
        const auto pos=table.row(k);
        const bool proposed=k==(back?1:0);
        const bool highlight=hover>=0?k==hover:proposed;
        if (highlight)
        {
            page.plate(Plate::Letter,col+293,pos+25,32,32,-7);
            page.strike(col+15,pos+49,286);
        }
        else page.line(col+17,pos+49,col+299,pos+49,1.1,Rule,.64);
        page.key(keys[k],col+38,pos+25.5,33,highlight?Sienna:Marine);
        page.print(labels[k],col+85,pos+14,bigger()?24:22,highlight?SealRed:Marine,Font::Book,Edge::Left,1,188);
    }
    page.plate(Plate::Wings,col+152,y+722,163,81,0,.83);
    const auto step=aim>=0?FString::Printf(TEXT("%d   >   %d"),trace.node()+1,aim+1):FString{};
    page.print(step,x+21,y+688,25,Sienna);
    const FString status=promptTime>0?banner:
        back?say(TEXT("Táto cesta sa končí. Vráť sa o krok."),TEXT("No way through here. Undo one line.")):
        trip.suggestion>=0?say(TEXT("Zlatá hviezda ukazuje možný ďalší krok."),TEXT("The gold star marks a safe next move.")):
        say(TEXT("Spoj susedné hviezdy po vyznačených čiarach."),TEXT("Join neighbouring stars along the marked lines."));
    page.print(status,x+144,y+687,bigger()?25:23,promptTime>0?SealRed:back?SealRed:Teal,Font::Book,Edge::Left,1,575);
    if (!controller) page.print(say(TEXT("Môžeš aj kliknúť priamo na hviezdu."),TEXT("You can also click a star directly.")),
                                x+144,y+734,20,Slate);
}
}
