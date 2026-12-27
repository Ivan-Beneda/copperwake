# Reading the sky post

Design and reference check on 27 December 2026 for Copperwake 1.2.0.

Pip carries one small instrument and a folded letter. At a glance, the pilot needs to know where to go and whether the next landing is near. Planning a detour, choosing a route or reading a keeper’s reply can wait until the game stops. The interface follows those two moments.

## The bearing and the landing

- The red end of the brass needle points toward the active objective relative to the camera. The dots count landmarks on the dawn route, stamps on a delivery or main decks on a whale flight. A letter appears above the projected destination. A sideways letter at the edge asks the pilot to turn.
- The number beneath the dial is horizontal range in metres. With flight tips on, descending over a different deck replaces the range with height above that surface. A down arrow over a short rule identifies height. The contact shadow on the actual deck remains visible.
- In the Whale Trail, three little lanterns record the detours. The open wing and folded wing differ in shape, and a label repeats the lift state. On the station map, a letter marks the courier, a circle marks the next destination and stars identify lanterns still to collect.
- A chime is identified by its Roman numeral. A chart shows the current node with a double ring, the selected edge with a bead, and each used edge with a small diamond. The hint star also works with the keyboard. The game clock stops on a constellation.

[FlightHUD.cpp](../Source/Copperwake/FlightHUD.cpp) reads the same objective as the [journey](../Source/Copperwake/Chart.cpp). The ground marker is a world mesh. The bearing and floating letter are screen graphics. The projection deliberately leaves room around Pip’s silhouette, so the letter can sit above its exact projected point. A long leg may still require several jumps or a detour.

![A night flight through the second halo with the brass compass showing the goal and time remaining](after-dark.webp)

## From flight log to atlas

The National Postal Museum’s [pilot directions dated 20 February 1921](https://postalmuseum.si.edu/exhibition/fad-to-fundamental-airmail-in-america-airmail-object-showcase-airmail-miscellany-maps) divide a route into legs and describe landmarks on the ground. Its collection also documents [lighted airways](https://postalmuseum.si.edu/exhibition/fad-to-fundamental-airmail-in-america-airmail-creates-an-industry-innovations/beacons), [airmail flags](https://postalmuseum.si.edu/collections/object-spotlight/airmail-service-flag) and [stamped envelopes](https://postalmuseum.si.edu/exhibition/fad-to-fundamental-airmail-in-america-airmail-object-showcase-stamps-and-covers/us-1). The reference pass used the museum’s indexed descriptions. The [FAA chart guide](https://www.faa.gov/air_traffic/flight_info/aeronav/Digital_Products/aero_guide/) provided a useful example of maintaining one legend for related charts. Copperwake’s routes, markings and scale are fictional.

The left page of the atlas is an index. The right page holds a keeper’s letter, the next chart, progress and the conditions for a comet. Each group of three flights has a different stamp. Look for the mill, ice needles, a brass whale and the aurora. The flight map uses lateral deck motion from the game. Distances are compressed to fit an open letter, and the drawing does not encode altitude.

[Printshop.cjs](../Scripts/Printshop.cjs) draws the illustrations, grain, torn edge, cancellation curves and individually cut stamps. Three smaller filtered plates keep the needle and postage legible when scaled down. [PaperKite.cpp](../Source/Copperwake/PaperKite.cpp) takes the same striped edge out into the world. The enamel letter is a physical sign on a brass mast, and the little postal birds have separate shoulder and wrist pivots. A bird carrying a satchel in the sky is scenery. The folded paper swallow on a race line is a saved run.

![The atlas opens on a letter from Wheat Quay, a windmill stamp and a preview of the Kite constellation](whale-atlas.webp)

## Why keep both the map and the compass?

A [2018 study of game information displays](https://experts.mcmaster.ca/scholarly-works/1510072) found different strengths for different display types. In its navigation task, a spatial route worked well and a small overview map remained competitive. Those experiments used first-person shooters. Applying the principle to a third-person flight platformer is a design judgement.

The developer notes on [measuring jumps in Suzy Cube](https://www.gamedeveloper.com/design/lessons-from-suzy-cube-measuring-up) and the [2024 interview about camera and control design](https://news.xbox.com/en-us/2024/02/16/inside-the-dazzling-design-of-3d-platformer-pennys-big-breakaway/) informed a separate check of the approach view. Both upper corners stay clear in ordinary flight. The controls remain relative to the camera. **C** or **RB** faces the route again. The postmark, paper, photographs and models were made for this game.

## Type and controls

[Fraunces](https://github.com/undercasetype/Fraunces) prints the masthead and names. [Figtree](https://github.com/erikdkennedy/figtree) carries instructions, values, controls and Slovak diacritics. Both bitmap sets are local and retain their original [licence notices](credits.md). **T** switches the flight text size. Narrow windows default to larger text unless the player has already made a choice.

The reading pass used Xbox guidance on [body height](https://docs.xbox.com/build/game-principles/accessibility/xag-deep-dives/xag-101-text-display), [contrast](https://docs.xbox.com/build/game-principles/accessibility/xag-deep-dives/xag-102-contrast), [more than one cue](https://learn.microsoft.com/en-us/xbox/accessibility/xbox-accessibility-guidelines/103), [input](https://learn.microsoft.com/en-us/xbox/accessibility/xbox-accessibility-guidelines/107), [reviewing objectives](https://learn.microsoft.com/en-us/xbox/accessibility/xbox-accessibility-guidelines/109), [navigation](https://docs.xbox.com/build/game-principles/accessibility/xag-deep-dives/xag-112-ui-navigation) and [camera movement](https://learn.microsoft.com/en-us/xbox/accessibility/xbox-accessibility-guidelines/117).

On the nominal sheet colour `#f9eed1`, the sRGB contrast ratios are 12.50:1 for body ink `#132d35`, 10.95:1 for the headline `#143744`, 7.05:1 for teal `#00595b`, and 6.14:1 for burnt sienna `#963c1e`. These figures describe opaque swatches only. Grain, antialiasing and the moving scene behind a translucent cloud change actual pixel contrast. The em size in a bitmap file also differs from the measured height of text.

A moving envelope and an underline identify the selected action. The pointer and controller use the same menu order. Hovering over a star has its own outline and leaves the keyboard’s next line intact. Reduced camera motion also calms the compass marker, moving postmarks and chart bead. Moving platforms still move. Automatic wing folding and extra jump grace are controlled separately.

## Engine and limits

The [Unreal 5.9 HUD overview](https://dev.epicgames.com/documentation/unreal-engine/user-interfaces-and-huds-in-unreal-engine?lang=en-US) and [canvas lifetime notes](https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Engine/AHUD/ReceiveDrawHUD?lang=en-US) informed the native implementation. [Folio](../Source/Copperwake/Folio.cpp) draws only inside the HUD callback. The layout uses the same logical coordinates for texture placement and hit testing. [Safe zones](https://dev.epicgames.com/documentation/unreal-engine/umg-safe-zones-in-unreal-engine?application_version=5.9) and [CommonUI input routing](https://dev.epicgames.com/documentation/en-us/unreal-engine/commonui-input-technical-guide-for-unreal-engine) were reviewed as references. The project still uses its own AHUD, player controller and [chart hit testing](../Source/Copperwake/ChartBook.cpp).

The [test notes](verification.md) describe the rendered samples and scripted inputs. They cannot establish readability on every monitor, tactile gamepad feel or the needs of a particular player. The bitmap HUD has no screen-reader layer or complete key remapping. This is a Windows prototype with no accessibility certification.

[Build and record](build.md) · [Whale Trail](whale-trail.md) · [Overview](../README.md)
