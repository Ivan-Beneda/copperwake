#include "FlightBook.h"

#include <bit>
#include <cmath>
#include <utility>

namespace Wake
{
namespace Journal
{
using Word=std::uint32_t;
using Byte=std::uint8_t;
constexpr Word Magic=0x4b425743; // CWBK in little-endian order
constexpr Word Version=1;
constexpr int Limit=1000000000;

Word get(const Byte* src)
{
    return Word(src[0]) | (Word(src[1])<<8) | (Word(src[2])<<16) | (Word(src[3])<<24);
}

// Adler-32 catches accidental truncation and edits. The semantic checks
// below still run on every field before the book enters the game.
Word checksum(const Byte* src,std::size_t n)
{
    Word a=1,b=0;
    for (std::size_t i=0; i<n; ++i)
    {
        a=(a+src[i])%65521;
        b=(b+a)%65521;
    }
    return a | (b<<16);
}

struct Reader
{
    const Byte* ptr;
    std::size_t left;
    bool ok=true;
    Word word()
    {
        if (left<4) { ok=false; return 0; }
        ptr+=4;
        left-=4;
        return get(ptr-4);
    }
    int number()
    {
        const auto n=word();
        if (n>Word(Limit)) { ok=false; return 0; }
        return int(n);
    }
    double position() { return double(std::bit_cast<float>(word())); }
};

bool coordinate(double n) { return std::isfinite(n) && std::abs(n)<=8192.; }
bool timeValue(int ticks) { return ticks>=0 && ticks<=Limit; }
}

bool FlightMark::validFor(int id) const
{
    if (id<0 || id>=FlightCount || !Journal::timeValue(ticks)) return false;
    if (!active()) return *this==FlightMark{};
    if (recalls<0 || recalls>1000000 || deck<0 || deck>Flights[id].dock ||
        lanterns<0 || lanterns>7 || (!deck && !lanterns)) return false;
    if (strokes<0 || strokes>=SkyCharts[id].lines || (strokes && deck!=Flights[id].dock)) return false;
    Trace drawing;
    drawing.open(id);
    for (int i=0; i<strokes; ++i)
        if (!drawing.link(path[i])) return false;
    for (int i=strokes; i<ChartLines; ++i)
        if (path[i]) return false;
    return true;
}

bool FlightMark::restore(Journey& game,int id) const
{
    if (!active() || !validFor(id) || !game.beginFlight(id)) return false;
    game.save.ticks=ticks;
    game.save.rescues=recalls;
    game.elapsed=Step*ticks;
    game.waypoint=deck;
    game.lanterns=unsigned(lanterns);
    for (int i=0; i<strokes; ++i) game.trace.link(path[i]);
    game.restore(); // sample the ferry at the original flight time
    return true;
}

bool FlightBook::mark(const Journey& game)
{
    const int id=game.flight;
    if (!atlas.open(id) || game.completed() || (!game.waypoint && !game.lanterns)) return false;
    FlightMark next;
    next.ticks=game.save.ticks;
    next.recalls=game.save.rescues;
    next.deck=game.waypoint;
    next.lanterns=int(game.lanterns);
    next.strokes=game.trace.length();
    for (int i=0; i<next.strokes; ++i) next.path[i]=game.trace.stepAt(i+1);
    if (!next.validFor(id) || (recent==id && stopped[id]==next)) return false;
    recent=id;
    stopped[id]=next;
    return true;
}

bool FlightBook::clear(int id)
{
    if (id<0 || id>=FlightCount || !stopped[id].active()) return false;
    stopped[id]={};
    if (recent==id)
    {
        recent=-1;
        for (int i=0; i<FlightCount; ++i)
            if (stopped[i].active()) { recent=i; break; }
    }
    return true;
}

int FlightBook::focus() const
{
    return atlas.open(recent) && stopped[recent].active()?recent:atlas.next(-1);
}

bool FlightBook::stamp(const Journey& game,const FlightTrace& attempt)
{
    const int id=game.course;
    if (id<0 || id>=RunCount || !game.posted() || game.save.ticks<=0) return false;
    if (!game.save.rescues && (!attempt.ready() || attempt.course!=id || attempt.duration!=game.save.ticks))
        return false;
    bool changed=!game.save.rescues && fastTrace[id].offer(attempt);
    if (!bestRun[id] || game.save.ticks<bestRun[id]) { bestRun[id]=game.save.ticks; changed=true; }
    if (game.grade()>bestGrade[id]) { bestGrade[id]=game.grade(); changed=true; }
    return changed;
}

bool FlightBook::valid() const
{
    if (recent<-1 || recent>=FlightCount || (recent>=0 && !stopped[recent].active())) return false;
    bool any=false;
    for (int i=0; i<FlightCount; ++i)
    {
        const int time=atlas.best[i], clean=atlas.clean[i], lights=atlas.lights[i];
        if (!Journal::timeValue(time) || !Journal::timeValue(clean) || lights<0 || lights>7) return false;
        if ((!time && (lights || clean)) || (clean && (lights!=7 || clean<time))) return false;
        if (!stopped[i].validFor(i) || ((time || stopped[i].active()) && !atlas.open(i))) return false;
        any|=stopped[i].active();
    }
    if (any!=(recent>=0)) return false;
    for (int i=0; i<RunCount; ++i)
    {
        const auto& bird=fastTrace[i];
        const int rank=bestGrade[i];
        if (rank<0 || rank>3 || !Journal::timeValue(bestRun[i]) || bool(rank)!=bool(bestRun[i])) return false;
        if ((rank>=2)!=bird.ready()) return false;
        if (!bird.ready()) continue;
        if (bird.course!=i || !Journal::timeValue(bird.duration) || bird.duration<bestRun[i]) return false;
        if ((rank==3)!=(bird.duration<=Runs[i].parSeconds*Hertz)) return false;
        int stride=Hertz/20;
        while (bird.duration>(FlightTrace::Capacity-1)*stride) stride*=2;
        if (bird.stride!=stride || bird.samples()!=(bird.duration+stride-1)/stride+1) return false;
        int prior=0;
        for (int k=0; k<int(bird.splits.size()); ++k)
        {
            if (k<Runs[i].length)
            {
                if (bird.splits[k]<=prior || bird.splits[k]>bird.duration) return false;
                prior=bird.splits[k];
            }
            else if (bird.splits[k]) return false;
        }
        if (prior!=bird.duration) return false;
        for (const Point& point:bird.points)
            if (!Journal::coordinate(point.x) || !Journal::coordinate(point.y) || !Journal::coordinate(point.z))
                return false;
    }
    return true;
}

std::vector<std::uint8_t> FlightBook::encode(int revision) const
{
    using namespace Journal;
    if (revision<=0 || revision>Limit || !valid()) return {};
    std::vector<Byte> bytes;
    const auto put=[&](Word n)
    {
        for (unsigned shift=0; shift<32; shift+=8) bytes.push_back(Byte(n>>shift));
    };
    put(Magic);
    put(Version);
    put(revision);
    put(recent+1);
    for (int i=0; i<FlightCount; ++i)
    {
        put(atlas.best[i]); put(atlas.clean[i]); put(atlas.lights[i]);
        const auto& mark=stopped[i];
        put(mark.ticks); put(mark.recalls); put(mark.deck); put(mark.lanterns); put(mark.strokes);
        for (int j=0; j<mark.strokes; ++j) put(mark.path[j]);
    }
    for (int i=0; i<RunCount; ++i)
    {
        const auto& bird=fastTrace[i];
        put(bestRun[i]); put(bestGrade[i]);
        if (!bird.ready()) continue;
        put(bird.duration); put(bird.stride); put(bird.samples());
        for (int split:bird.splits) put(split);
        for (const auto& p:bird.points)
        {
            put(std::bit_cast<Word>(float(p.x)));
            put(std::bit_cast<Word>(float(p.y)));
            put(std::bit_cast<Word>(float(p.z)));
        }
    }
    put(checksum(bytes.data(),bytes.size()));
    if (bytes.size()>MaxBytes) return {};
    return bytes;
}

bool FlightBook::newerFormat(const std::uint8_t* bytes,std::size_t length)
{
    return bytes && length>=8 && Journal::get(bytes)==Journal::Magic &&
           Journal::get(bytes+4)>Journal::Version;
}

bool FlightBook::decode(const std::uint8_t* bytes,std::size_t length,int& revision)
{
    using namespace Journal;
    if (!bytes || length<20 || length>MaxBytes || length%4) return false;
    if (get(bytes+length-4)!=checksum(bytes,length-4)) return false;
    Reader input{bytes,length-4};
    if (input.word()!=Magic || input.word()!=Version) return false;
    const int sequence=input.number();
    if (!sequence) return false;
    FlightBook book;
    book.recent=input.number()-1;
    for (int i=0; i<FlightCount; ++i)
    {
        book.atlas.best[i]=input.number();
        book.atlas.clean[i]=input.number();
        book.atlas.lights[i]=input.number();
        auto& mark=book.stopped[i];
        mark.ticks=input.number();
        mark.recalls=input.number();
        mark.deck=input.number();
        mark.lanterns=input.number();
        mark.strokes=input.number();
        if (mark.strokes>=ChartLines) return false;
        for (int j=0; j<mark.strokes; ++j) mark.path[j]=input.number();
    }
    for (int i=0; i<RunCount; ++i)
    {
        book.bestRun[i]=input.number();
        book.bestGrade[i]=input.number();
        if (book.bestGrade[i]<2) continue;
        auto& bird=book.fastTrace[i];
        bird.course=i;
        bird.validRun=true;
        bird.duration=input.number();
        bird.stride=input.number();
        const int count=input.number();
        if (count<2 || count>FlightTrace::Capacity || input.left<12u*unsigned(count)) return false;
        for (auto& split:bird.splits) split=input.number();
        bird.points.reserve(count);
        for (int j=0; j<count; ++j)
            bird.points.push_back({input.position(),input.position(),input.position()});
    }
    if (!input.ok || input.left || !book.valid()) return false;
    *this=std::move(book);
    revision=sequence;
    return true;
}
}
