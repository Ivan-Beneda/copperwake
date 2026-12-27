#include "FlightBook.h"
#include "Wayfinder.h"

#include <cstdlib>
#include <iostream>

using namespace Wake;

namespace
{
void expect(bool ok,const char* why)
{
    if (!ok) { std::cerr << "Flight book failure: " << why << '\n'; std::exit(1); }
}

FlightBook copyOf(const FlightBook& original,int revision=17)
{
    auto bytes=original.encode(revision);
    expect(!bytes.empty() && bytes.size()<=FlightBook::MaxBytes,"encoded size");
    FlightBook book;
    int serial=0;
    expect(book.decode(bytes.data(),bytes.size(),serial) && serial==revision,"read book");
    expect(book.encode(revision)==bytes,"stable representation");
    return book;
}

void recovery()
{
    int marks=0, lines=0;
    FlightBook book;
    expect(book.valid() && copyOf(book).focus()==0,"empty book");
    for (int id=0; id<FlightCount; ++id)
    {
        Wayfinder pilot(true);
        Journey game;
        expect(game.beginFlight(id) && !book.mark(game),"no phantom state at spawn");
        for (int n=0; n<22000 && !game.completed(); ++n)
        {
            game.tick(pilot.drive(game));
            if (!(game.events&(Saved|Pickup|Rotate)) || game.completed()) continue;
            expect(book.mark(game) && !book.mark(game),"changed checkpoints only");
            const auto recovered=copyOf(book);
            Journey resume;
            expect(recovered.focus()==id && recovered.stopped[id].restore(resume,id),"continue from atlas");
            expect(resume.flight==id && resume.pad==game.waypoint && !resume.arranging && !resume.spent &&
                   (resume.feet-game.spawn(game.waypoint)).length()<.0001 && !resume.velocity.length() &&
                   resume.save.ticks==game.save.ticks && resume.save.rescues==game.save.rescues &&
                   resume.lanterns==game.lanterns && resume.trace.visited()==game.trace.visited() &&
                   resume.trace.node()==game.trace.node(),"moving deck, clock, lanterns and ink");
            ++marks;
            if (game.events&Rotate)
            {
                ++lines;
                Controls action;
                action.use=true;
                resume.tick(action);
                expect(resume.arranging && resume.trace.length()==game.trace.length(),"show restored chart");
                for (int k=0; k<ChartLines && !resume.completed(); ++k)
                {
                    Controls draw;
                    draw.target=resume.trace.hint();
                    expect(draw.target>=0,"extend restored route");
                    resume.tick(draw);
                }
                expect(resume.completed(),"finish after loading");
            }
        }
        expect(game.completed() && book.clear(id) && !book.clear(id) &&
               book.atlas.record(id,game.save.ticks,game.lanterns,game.save.rescues),"post after load");
        book=copyOf(book);
    }
    expect(book.atlas.reunited() && book.atlas.comets()==FlightCount,"completed campaign survives");
    auto damage=book;
    damage.atlas.clean[0]=1;
    expect(damage.encode(2).empty(),"implausible best");
    damage=book;
    damage.atlas.lights[3]=0;
    expect(damage.encode(2).empty(),"clean time without all lamps");
    damage=book;
    damage.stopped[1].ticks=4800;
    damage.stopped[1].deck=Flights[1].dock;
    damage.stopped[1].strokes=1;
    damage.stopped[1].path[0]=99;
    damage.recent=1;
    expect(damage.encode(2).empty(),"invalid ink");
    damage.stopped[1].strokes=0;
    damage.stopped[1].path[0]=0;
    damage.stopped[1].deck+=1;
    expect(damage.encode(2).empty(),"side bank as checkpoint");
    damage.stopped[1].deck=2;
    damage.stopped[2]=damage.stopped[1];
    damage=copyOf(damage);
    expect(damage.focus()==1 && damage.clear(1) && damage.focus()==2,"independent routes");
    std::cout << marks << " restored checkpoints including " << lines << " unfinished drawings\n";
}

void stampBook()
{
    int compared=0;
    for (int delay:{0,16807})
    {
        FlightBook book;
        for (int id=0; id<RunCount; ++id)
        {
            Journey game;
            game.beginRun(id);
            Wayfinder pilot;
            FlightTrace bird;
            bird.begin(game);
            for (int n=0; n<delay+12000 && !game.posted(); ++n)
            {
                game.tick(n<delay?Controls{}:pilot.drive(game));
                bird.push(game);
            }
            expect(book.stamp(game,bird) && !book.stamp(game,bird),"only improved stamps write");
            auto reopened=copyOf(book);
            const auto& replay=reopened.fastTrace[id];
            expect(reopened.bestRun[id]==game.save.ticks && reopened.bestGrade[id]==game.grade() &&
                   replay.ready() && replay.splits==bird.splits,"stamp seals and splits");
            for (int t=0; t<=bird.duration; ++t)
            {
                expect((bird.at(t)-replay.at(t)).length()<.0001,"reloaded replay position");
                ++compared;
            }
            game.save.rescues=1;
            game.save.ticks-=15;
            expect(reopened.stamp(game,bird) && reopened.bestGrade[id]==book.bestGrade[id] &&
                   copyOf(reopened).fastTrace[id].duration==bird.duration,"bronze cannot replace a clean bird");
        }
        auto damage=book;
        damage.fastTrace[1].splits[1]=0;
        expect(!damage.valid(),"invalid split");
        damage=book;
        damage.fastTrace[2].duration=1000000000;
        expect(!damage.valid(),"bad sample count");
    }
    std::cout << compared << " paper swallow positions after reloading\n";
}

void malformed()
{
    FlightBook book;
    expect(book.atlas.record(0,3200,5,0),"first chart");
    auto buffer=book.encode(9);
    int revision=21;
    for (std::size_t n=0; n<buffer.size(); ++n)
    {
        expect(!book.decode(buffer.data(),n,revision),"partial file");
        buffer[n]^=1;
        expect(!book.decode(buffer.data(),buffer.size(),revision),"damaged byte");
        buffer[n]^=1;
    }
    buffer[4]=2;
    expect(FlightBook::newerFormat(buffer.data(),buffer.size()),"protect future data");
    expect(revision==21 && book.atlas.best[0]==3200,"retain prior good book");
    expect(!book.decode(nullptr,0,revision) && !book.decode(buffer.data(),FlightBook::MaxBytes+1,revision),
           "empty and oversize inputs");
    FlightBook locked;
    locked.atlas.best[2]=4100;
    expect(!locked.valid(),"locked branch");
    std::cout << buffer.size() << " truncations and " << buffer.size() << " single-bit changes rejected\n";
}
}

void flightBookTests()
{
    recovery();
    stampBook();
    malformed();
}
