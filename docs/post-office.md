# Four letters, one paper swallow

[Back to the game](../README.md) · [Slovenský návod](sk.md) · [How to run the checks](build.md)

Lea needs ribbon for a nest on a small side island. The shortest route past the island would miss it entirely. Land on the numbered marks in order, even when the next one is back on the island you just left.

![Selecting a letter and reading the itinerary in the dispatcher’s folded ledger](dispatch.webp)

| Letter | Flight skill | Stamps | Gold without recalls |
| --- | --- | ---: | ---: |
| Swallow Bend | Turn out to the small spur, then bank back to the main route | 4 | 12 s |
| The silent bell | Glide through the first halo and meet the ferry | 5 | 15 s |
| The missing minute | Use a rising current and cross two ferries moving in opposite directions | 7 | 20 s |
| A letter to a star | Read a moving launch, circle back and climb to the Sun Crown | 7 | 22 s |

Every delivery earns a copper seal. A clean delivery earns silver, or gold if it meets the target. There is no countdown. Opening the map, pausing and using photo mode stop the watch.

## The landing rule

A stop requires 14 consecutive ticks, about 117 ms, on the right island within 1.04 metres of the mark. Merely touching an edge or flying just above the landing does not qualify. The winged envelope and the collision test use the same point. At stations the mark sits in front of the instrument, leaving space for Pip to land.

Each required halo belongs to one leg. A fall before the landing resets that crossing. Recall places Pip on the last stamped island at its **current** position, even on a ferry or side island. No stamp can power a daylight instrument or unlock Moon Post. The [four routes](../Source/Copperwake/Journey.h) use the same jumps, wings, landing assistance and 120 Hz physics as the delivery.

## Racing the paper swallow

After a clean flight, choose **Race the paper swallow** on the receipt. The bird flies your fastest clean path. After a restart, highlight its letter in the list and press **G** or controller **Y** to start a rematch directly. A split compares the exact tick of a stamp with the recorded tick. Press **G** or controller **Y** to hide the bird and keep comparing times. Reducing motion removes its wing beat and trail.

![Racing a paper swallow on a previously flown path](wingman.webp)

[FlightTrace.h](../Source/Copperwake/FlightTrace.h) initially keeps one position every six ticks. At 2,401 samples it retains every other position and doubles the sample interval. The last point and the exact stamp times are stored independently of the regular interval. Interpolation gives the glider a smooth route. The model rides a little above the recorded feet so it cannot hide under a platform. It never writes to the collision system. Any recall disqualifies that recording, leaving the previous clean path available.

From version 1.2.0 the [flight book](../Source/Copperwake/FlightBook.cpp) saves positions and split times for the best clean flight on each route, along with times and seals. Each position uses three 32-bit coordinates. The [delivery ledger](../Source/Copperwake/Ledger.cpp) alternates two local files separately from the daylight delivery. The in-engine key test leaves a daytime journey, opens a different route, reads its map through a simulated controller button, returns and checks the original save on disk.

## Design references

* [Game Accessibility Guidelines on practice](https://gameaccessibilityguidelines.com/include-a-means-of-practicing-without-failure-such-as-a-practice-level-or-sandbox-mode/) informed the four independent starts, unlimited retries and usable results after a slow run.
* [Building a Better Jump at GDC](https://www.gdcvault.com/play/1023148/Math-for-Game-Programmers-Building) discusses how input and trajectory shape the feel of a jump. The routes exercise the existing tap, held glide and spring arcs in isolation. Their checks sample both continuous steering and eight digital directions.
* [Xbox guidance on reviewing objectives](https://learn.microsoft.com/en-us/xbox/accessibility/xbox-accessibility-guidelines/109) informed the route map. A star replaces each visited number. A ring marks the leg with a mandatory halo. [Text guidance](https://learn.microsoft.com/en-us/xbox/accessibility/xbox-accessibility-guidelines/101) prompted larger flight labels and control prompts. **T** toggles them and saves the chosen size.
* The [Gran Turismo 7 display manual](https://www.gran-turismo.com/us/gt7/manual/drivingoption/05) describes practicing alongside a best-time replay and the option to hide it. The paper bird is an original folded mesh generated in [Mechanisms.cpp](../Source/Copperwake/Mechanisms.cpp). The route, visuals and wing animation are local to this game.

See [verification notes](verification.md) for measured runs and limitations. The reference links were reviewed on 18 December 2026.
