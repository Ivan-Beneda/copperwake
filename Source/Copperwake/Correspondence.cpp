#include "Voyage.h"

namespace Wake
{
namespace Postbag
{
struct Pair { const TCHAR* sk; const TCHAR* en; };
struct Dispatch
{
    Pair name, chart, outbound, reply;
};

constexpr Pair water[] {
    {TEXT("Zlaté mlyny"),TEXT("Golden Mills")},
    {TEXT("Sklenený prieliv"),TEXT("Glass Strait")},
    {TEXT("Slivkové záhrady"),TEXT("Plum Gardens")},
    {TEXT("Severné vody"),TEXT("Northern Waters")}
};

constexpr Dispatch mail[] {
    {
        {TEXT("Obilné mólo"),TEXT("Wheat Quay")},
        {TEXT("Šarkan"),TEXT("Paper kite")},
        {TEXT("Po búrke pristála pri mlyne Vela, mosadzná veľryba. Má prázdne sedlo a v ústach drží malý zvonček. Dones ho k majáku."),
         TEXT("Vela, the brass whale, washed up beside the mill after the storm. Her saddle is empty. Take the little bell in her mouth to the lighthouse.")},
        {TEXT("Zvonček patrí jej mláďaťu. Vela hľadá Iskru. Pri každom majáku spoj hviezdy a rozsvieť jej cestu. Stačí navštíviť jeden zo susedných ostrovov."),
         TEXT("The bell belongs to her calf. Vela is looking for Ember. Join the stars at each lighthouse to show her the way. Try either neighbouring island.")}
    },
    {
        {TEXT("Sad zvončekov"),TEXT("Bell Orchard")},
        {TEXT("Dva zvony"),TEXT("Twin bells")},
        {TEXT("Keď prúd zmení smer, v sade sa rozozvučia zvony. Dnes jeden z nich vyzváňa proti vetru."),
         TEXT("The orchard rings when the current changes. One of the bells is ringing against the wind today.")},
        {TEXT("V korune hrušky visí šnúrka z malého sedla. Na konci má uzlík, akým strážcovia značia sever."),
         TEXT("A saddle cord hangs from a pear tree. Its end is tied in the knot the keepers use for north.")}
    },
    {
        {TEXT("Veterné pero"),TEXT("Windward Feather")},
        {TEXT("Pierko"),TEXT("Feather")},
        {TEXT("Mlynár našiel vo vreci múky medenú šupinu. Vraj mu ju zhodil do komína biely vták."),
         TEXT("A miller found a copper scale in his flour. He swears a white bird dropped it down the chimney.")},
        {TEXT("Šupina presne zapadá do zvončeka. Vták odlieta k ľadovcom. Vela sa púšťa za ním."),
         TEXT("The scale fits neatly into the bell. The bird wheels towards the ice and Vela follows.")}
    },
    {
        {TEXT("Ihličie"),TEXT("Needlepoint")},
        {TEXT("Borovica"),TEXT("Wind pine")},
        {TEXT("Vo vysokom ľade sa ozvena vracia aj o deň neskôr. Zanes zvonček k prvej borovici za prielivom."),
         TEXT("An echo in the high ice can take a day to come back. Carry the bell to the first pine across the strait.")},
        {TEXT("Tri údery, ticho a jeden úder. Tak sa Iskra hlásila vždy, keď zaspávala. Strážkyňa Ada to počula z východu."),
         TEXT("Three knocks, a pause, one knock. Ember always did that before falling asleep. Ada the keeper heard it in the east.")}
    },
    {
        {TEXT("Zrkadlový záliv"),TEXT("Mirror Sound")},
        {TEXT("Ľadové zrkadlo"),TEXT("Ice mirror")},
        {TEXT("Na druhej strane zálivu ležia dve rovnaké lode. Len jedna za sebou necháva vlnky."),
         TEXT("Two identical boats sit across the sound. Only one of them leaves ripples in the water.")},
        {TEXT("Na palube sú tri malé otlačky plutvy. Pod nimi je vyryté meno prístavu, kde sa kedysi vyrábal atrament."),
         TEXT("Three small flipper prints mark the deck. Underneath, someone carved the name of a port that once made ink.")}
    },
    {
        {TEXT("Biely rybár"),TEXT("White Tern")},
        {TEXT("Rybár"),TEXT("Tern")},
        {TEXT("Vták z mlyna čaká na poslednej ľadovej kryhe. Zobákom márne ťahá zo snehu modrú stuhu."),
         TEXT("The miller's bird waits on the last floe, tugging at a blue ribbon caught in the snow.")},
        {TEXT("Na stuhe je pečiatka atramentového cechu. Ryby pod ľadom sa obracajú k juhu. Odtiaľ prichádza teplejší prúd."),
         TEXT("The ribbon bears the ink makers' stamp. Fish under the ice turn south, towards a warmer current.")}
    },
    {
        {TEXT("Atramentový prístav"),TEXT("Ink Harbour")},
        {TEXT("Žeriav"),TEXT("Crane")},
        {TEXT("Vo vode plávajú papierové žeriavy. Vela jeden vylovila a opatrne ho položila na tvoju brašnu."),
         TEXT("Paper cranes drift in the harbour. Vela lifts one out and gently lays it on your satchel.")},
        {TEXT("Vo vnútri je obrázok malej veľryby medzi stromami. Atrament je ešte mokrý. Ktosi ju ráno videl v záhradách."),
         TEXT("Inside is a drawing of a little whale among the trees. The ink is still wet. Someone saw her in the gardens this morning.")}
    },
    {
        {TEXT("Ružové koleso"),TEXT("Rose Wheel")},
        {TEXT("Divá ruža"),TEXT("Wild rose")},
        {TEXT("Vo vetre sa otáčajú aj ostrovy. Záhradníčka opísala miesto, kde sa dve ružové kolesá raz za deň dotknú."),
         TEXT("Even the islands turn in this wind. A gardener told us where two rose wheels touch once a day.")},
        {TEXT("Na osi jedného kolesa sa zachytil kúsok sedla. Kým ho vyberieš, celý sad sa otočí na sever."),
         TEXT("A scrap of saddle leather catches on the axle. As you free it, the whole orchard turns north.")}
    },
    {
        {TEXT("Sprievod lampášov"),TEXT("Caravan of Lamps")},
        {TEXT("Lampáš"),TEXT("Lantern")},
        {TEXT("Majstri v noci vypustili nad záhrady lampáše. Menšie svetlo sa medzi nimi snažilo udržať krok."),
         TEXT("The makers released lanterns above the gardens last night. A smaller light was trying to keep up.")},
        {TEXT("Posledný lampáš zhasol nad starou korunou. To malé svetlo pokračovalo samo, ďalej do tmy."),
         TEXT("The last lantern went dark above the old crown. The small light kept going, alone.")}
    },
    {
        {TEXT("Potopená koruna"),TEXT("Sunken Crown")},
        {TEXT("Koruna"),TEXT("Crown")},
        {TEXT("Ada posiela severnú mapu. Pobrežie sa od búrky pohlo a tri majáky prišli o svoje súhvezdia."),
         TEXT("Ada has sent a map of the north. The coast shifted in the storm and three lighthouses lost their constellations.")},
        {TEXT("Prvý lúč ukázal útes s piatimi výbežkami. Medzi skalami sa na okamih blyslo oko."),
         TEXT("The first beam picks out a reef with five long arms. An eye glints between the rocks.")}
    },
    {
        {TEXT("Hviezdicový útes"),TEXT("Starfish Reef")},
        {TEXT("Morská hviezdica"),TEXT("Sea star")},
        {TEXT("Vela sa k útesu nezmestí. Preleť pomedzi jeho ramená a ukáž Iskre svetlo na otvorenej vode."),
         TEXT("Vela cannot fit inside the reef. Thread the arms and show Ember the light on open water.")},
        {TEXT("Z útrob útesu sa ozýva tiché klopanie. Tentoraz odpovie aj Vela. Zostáva posledný maják."),
         TEXT("A soft tapping comes from deep inside the reef. This time Vela answers. One lighthouse remains.")}
    },
    {
        {TEXT("Domáce vody"),TEXT("Home Water")},
        {TEXT("Dve plutvy"),TEXT("Twin flukes")},
        {TEXT("Za posledným majákom sa už prúd nedelí. Spoj obe plutvy na nočnej oblohe a počkaj na odpoveď."),
         TEXT("Beyond the last lighthouse the current runs straight. Join the twin flukes in the night sky and wait for an answer.")},
        {TEXT("Vela našla cestu domov. Z diaľky počuť drobný zvonček. Rozsvieť všetkých 36 lampášov a Iskra uvidí aj posledný úsek."),
         TEXT("Vela has found the way home. A tiny bell sounds in the distance. Find all 36 lanterns so Ember can see the final stretch.")}
    }
};
}

FString Voyage::trailName(int index) const
{
    const auto& text=Postbag::mail[index].name;
    return say(text.sk,text.en);
}

FString Voyage::chartName(int index) const
{
    const auto& text=Postbag::mail[index].chart;
    return say(text.sk,text.en);
}

FString Voyage::trailRegion(int index) const
{
    const auto& text=Postbag::water[index/3];
    return say(text.sk,text.en);
}

FString Voyage::trailStory(int index,bool response) const
{
    if (response && ((finalLantern && index==trip.flight) || (index==FlightCount-1 && ledger.book.atlas.reunited())))
        return say(TEXT("Všetkých 36 svetiel sa odráža na hladine. Iskra sa konečne vynorí. Vela jej vracia zvonček a obe plávajú domov."),
                   TEXT("All 36 lights reflect on the water. Ember finally surfaces. Vela returns her bell and the two of them swim home."));
    const auto& card=Postbag::mail[index];
    const auto& text=response?card.reply:card.outbound;
    return say(text.sk,text.en);
}

FString Voyage::trailAdvice(int index) const
{
    if (!ledger.book.atlas.open(index))
    {
        if (index==FlightCount-1)
            return say(TEXT("Najskôr rozsvieť Hviezdicový útes."),TEXT("Light Starfish Reef first."));
        if (index%3==0)
            return say(TEXT("Stačí dokončiť jeden z dvoch predchádzajúcich letov."),
                       TEXT("Finish either of the two preceding flights to enter this region."));
        return FString(say(TEXT("Najskôr dokonči let "),TEXT("First finish ")))+trailName(index-index%3)+TEXT(".");
    }
    if (!index)
        return say(TEXT("Skoč z okraja a drž skok. Vo vzduchu sa raz môžeš zdvihnúť. Pri majáku otvor mapu hviezd."),
                   TEXT("Jump from an edge and hold to glide. Lift once in the air. Open the star chart at the lighthouse."));
    if (index<3)
        return say(TEXT("Mimo trasy nájdeš zlaté lampáše. Po návrate z odbočky sa otoč smerom k ďalšiemu ostrovu."),
                   TEXT("Gold lanterns wait off the main route. After a detour, face the next island to continue."));
    if (index<6)
        return say(TEXT("Zelený mech ťa vystrelí vysoko. Pridaj zdvih na vrchole skoku a nad cieľom zlož krídla."),
                   TEXT("Green bellows launch you high. Lift at the top of the jump, then fold your wings over the target."));
    if (index<9)
        return say(TEXT("Pohyblivé plošiny krúžia. Mier tam, kde budú pri pristátí. Návrat na plošinu ti lampáše nevezme."),
                   TEXT("Some decks move in circles. Aim where they will be when you land. A recall keeps the lanterns you found."));
    return say(TEXT("Získaj všetky tri lampáše za cieľový čas bez pádu či návratu na plošinu a dostaneš kométu."),
               TEXT("Beat the target time with all three lanterns and no recalls to earn a comet."));
}

FString Voyage::trailControls(bool bellows) const
{
    if (bellows) return controller?TEXT("X"):TEXT("E");
    return controller?TEXT("A"):say(TEXT("Medzera"),TEXT("Space"));
}
}
