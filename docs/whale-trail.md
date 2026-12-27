# The Whale Trail

A storm has separated Vela, a brass whale, from her calf. Pip carries the calf's bell between twelve lighthouses. Each keeper sends a note back. Light the stars above a lighthouse to open the next part of the atlas.

![Pip uses the bellows to cross the Plum Gardens at sunset](whale-plum.webp)

## Your first crossing

Select **The Whale Trail** from the title screen, then **Wheat Quay**. You can start here on your first launch. Press **Tab** for a map. A letter shows Pip’s position, a circle marks the next landing and stars mark uncollected lanterns. The red needle on the flight compass points toward the active deck. An illuminated wing means your bellows can lift again. Use **C** to face the next landing. Check the mark on the deck before you jump.

1. Run towards the edge and hold **Space** to jump and glide. Over a long gap, press **E** near the top of the arc. The bellows give one extra lift. Landing charges them again. A green launch deck provides a higher takeoff.
2. Release **Space** when the landing mark appears. The optional landing assist in Options folds Pip's wings over a nearby deck. A recall with **R** returns Pip to the furthest main landing reached so far. The lift recharges and the lanterns you found stay with you.
3. Three lanterns are hidden along each flight. The side banks are off the main route. After visiting one, use **C** to face the way back. At the lighthouse, press **E** to open the chart.
4. Start at the double ring. Use each line once. You can pass through the same star more than once. Follow the copper line with its gold bead to the highlighted star or click a neighbouring star. A diamond marks a line already traced. The flight clock stops here.

| Action | Keyboard | Controller |
| --- | --- | --- |
| Move between flights | W / S | D-pad up / down |
| Skip to a neighbouring region | A / D | LB / RB |
| Jump and hold to glide | Space | A |
| Lift in flight or open chart on the pier | E | X |
| Face the next deck | C | RB |
| Find your way or read controls | Tab | View |
| Select a connected star | A / D or arrows | D-pad |
| Draw a line | E, Space or Enter | A or X |
| Undo a line | R | LB |
| Highlight one possible step | H | Y |
| Reset the drawing | G | RB |
| Leave the chart with the drawing intact | Esc | B |

![A charged lift carries Pip past the ice spires in Glass Strait](whale-ice.webp)

## Two ways home

There is no deadline. The first lighthouse in each of the first three regions opens two branches. Completing either opens the next region. The final three lighthouses form a single route. This lets you reach Home Water in nine flights. The short ending leaves a clue to Ember's whereabouts.

Light all 36 lanterns for the reunion. A finished flight adds its lanterns to the atlas, including previously missed ones on another visit. Collect the last missing lantern in an earlier region and finish that chart to see the reunion there. On a replay the fastest time wins. A **comet** requires all three lanterns in a single flight, no recalls and a time at or below the listed target. The chart itself has no time limit.

## Returning to the atlas

Each flight has its own checkpoint. Choose a route marked **Resume** after launching the game again. Pip starts on the last main deck. Elapsed flight time, collected lanterns, recalls and any drawing in progress come back with him. At a lighthouse, press **E** to reopen the chart. Use **Fly this route again** in the pause menu to clear the current attempt and start fresh. The completed chart, times and lanterns already posted to the atlas stay intact.

![The fifth letter is ready to resume with three of fifteen lines drawn after a restart](kept-letter.webp)

[FlightBook.cpp](../Source/Copperwake/FlightBook.cpp) stores the deck number and flight clock. The game reconstructs the moving deck at the saved time. It checks every segment of an unfinished drawing against the original constellation. A recall stays on the record when you resume an attempt.

The [local ledger](../Source/Copperwake/Ledger.cpp) alternates between `CopperwakeAtlasA.sav` and `CopperwakeAtlasB.sav`. It loads the newest valid revision. Each file is limited to 128 KiB and carries an Adler-32 checksum to detect accidental damage. The game leaves unreadable files in place and displays a save warning when neither slot is valid. A newer file format also blocks writes, even when the other slot still loads. Keep both files when copying a save. The older `Copperwake.ini` still holds the daytime delivery, delivery records and settings.

## A brass animal and four skies

[Whalebone.cpp](../Source/Copperwake/Whalebone.cpp) builds Vela from a set of cross-sections. Copper strakes follow the chin. Cambered fins, the narrow tail joint, the flukes, the blowhole and the rotating instrument on her back move independently. Ember uses the same skeleton at a smaller scale. The project generates the whale calls and the rush from a boost as stereo effects in [Score.cpp](../Source/Copperwake/Score.cpp).

[Flights.cpp](../Source/Copperwake/Flights.cpp) holds the hand-placed landings in metres. Golden Mills has windmill sails and grain, Glass Strait has rolling ice spires, Plum Gardens has tiered rooflines and turning flowers, and Northern Waters has instrument towers under a curtain of aurora. [StarYard.cpp](../Source/Copperwake/StarYard.cpp) and [OuterBanks.cpp](../Source/Copperwake/OuterBanks.cpp) refit the same pool of procedural mesh components each time the route changes. The deck positions, map and collision tests all read the same platform motion.

![Vela passes the brass instruments beneath the aurora at Starfish Reef](whale-north.webp)

## How a hint works

Each chart is an undirected graph. A stroke spends one edge. To offer a hint, [StarTrail.cpp](../Source/Copperwake/StarTrail.cpp) tries each unused neighbour of the active star. With that line removed, every remaining edge must still be reachable. For an open path, exactly two stars must have odd degree and the new active star must be one of them. A closed path has no odd stars. If no move is possible and the chart is unfinished, the game asks for an undo.

The [tests](../Tests/StarTrailTests.cpp) independently search every legal extension of each reachable drawing state and check the suggested move against those results. They also check that undo restores the exact state and that a reversed line cannot be reused.

The [airmail instrument notes](air-mail.md) explain the hand-drawn regional stamps, the atlas spread and the flight compass.

## Design references

Reviewed on 27 December 2026.

- [Xbox Accessibility Guideline 109](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/109) informed the way the map repeats the current objective and the route controls.
- [Guideline 103](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/103) informed the double ring at the active star, the different line weights and the diamonds on completed segments. Every puzzle can be finished with the audio muted.
- [Guideline 107](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/107) informed the controller, keyboard and pointer alternatives for tracing. Flight still requires simultaneous movement and a held glide button.
- [Finding an Eulerian path](https://cp-algorithms.com/graph/euler_path.html) explains why parity and connectivity can determine whether a route can still be finished.
