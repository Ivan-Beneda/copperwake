# Building a flight above the clouds

Copperwake is a compact third-person platform adventure. The four stops share one continuous world. The empty engine entry map supplies the world context. C++ constructs the islands, the instruments, the courier’s articulated model, the cloud sea, lighting and interface at runtime.

## One chart for movement, art and testing

[Chart.cpp](../Source/Copperwake/Chart.cpp) describes 25 landings, 20 shards and three flight halos in metres. A landing has a top plane, a walkable radius, a surface type and a chapter lock. A moving landing also has a period and a lateral excursion. The renderer, the collision rules and the collectible positions all sample that same chart.

[Journey.cpp](../Source/Copperwake/Journey.cpp) runs the delivery at 120 fixed steps per second. Variable-rate input edges stay queued until a step consumes them. A jump is accepted up to 125 ms after leaving an edge. A press up to 160 ms before touchdown can launch the next jump. The wings open past the apex. Space still controls the descent and releasing it restores gravity. The route has two updraft jumps and two long crossings. The turquoise ring below the courier projects onto a real landing.

The optional assistance setting widens the landing margin, adds grace time and folds the wings when a different landing is close below. Added contact tolerance applies to the courier’s feet. The visible edges and collision radii still come from the same chart. World ornaments are visual, with camera retraction near tall trees, the clock and towers.

## The two locks

The garden has three chimes. Their colours also have distinct counts of engraved bars. The order and player progress are shown numerically, so no pitch discrimination is required.

The clock stores three quarter-turn positions. One crank affects its ring and the next ring, wrapping around from the smallest to the largest. Four equal turns cancel. A hint can enumerate all triples of zero through three turns and choose the first move in a shortest solution. Exactly 32 of the 64 possible arrangements are reachable. The save validator rejects the other parity.

## A second delivery

Moon Post unlocks after a daytime completion. It uses a faster, phase-shifted ferry cycle, a different chime sequence, a different clock arrangement and three mandatory halos. A missed halo triggers a return to the last safe landing. The 90-second limit advances with the simulation. Pausing and photo mode freeze the clock. Each of the six rose shards adds four seconds once. The night flight only updates its best completion time, leaving the daytime checkpoint intact.

## Art pipeline

- [Messenger.cpp](../Source/Copperwake/Messenger.cpp) reads the supplied translation-only GLB, preserves parent pivots and merges material batches into vertex attributes per moving joint. This reader targets the bundled asset. It is not a general-purpose file importer.
- [CourierPose.h](../art/hero/CourierPose.h) samples stride, landing compression, reach, blinking, the spinning pack, scarf and folding wings. The light trails join consecutive world positions of the animated wing tips.
- [Foundry.cpp](../Source/Copperwake/Foundry.cpp) builds indexed geometry in metres and emits centimetres at the Unreal boundary. Material parameters travel in colour and two UV channels. Static details are grouped by island or motif. Interactive parts have independent transforms.
- [Terraces.cpp](../Source/Copperwake/Terraces.cpp), [Clouds.cpp](../Source/Copperwake/Clouds.cpp) and [Mechanisms.cpp](../Source/Copperwake/Mechanisms.cpp) create the patterned stone floors, gilded dials, enamel domes and hanging rocks, with repeatable seeds for foliage and distant landmarks.
- [OrbitScene.cpp](../Source/Copperwake/OrbitScene.cpp) controls the continuous camera, shadowed sunlight, cool fill, bloom and distance fog. The [sky shader](../art/orbital.hlsl) draws a low sun, inclined rings, a planet, a crescent and animated ribbons of light.
- [Folio.cpp](../Source/Copperwake/Folio.cpp) draws bilingual text, folded stationery and original copperplate symbols on the Unreal HUD canvas. [Flight instruments and atlas](air-mail.md) explains the reading order, projected markers, camera-relative compass, input hand-off and design sources.

## Sound and capture

[Score.cpp](../Source/Copperwake/Score.cpp) synthesizes a repeating 6/8 phrase and its minor-key night variation. Voices for bells, plucked strings, short impacts and filtered air feed a stereo echo. Pitch, gain, position and decays are calculated at 24 kHz. Gameplay events trigger the chimes, jumps, wings, pickups, clock and completion chord.

[Soundstage.cpp](../Source/Copperwake/Soundstage.cpp) queues the small stereo blocks into an Unreal procedural sound wave. The offscreen film mode asks the same mixer for 800 stereo samples per video frame. A film can therefore be encoded with synchronized audio without touching the desktop audio device.

[Wayfinder.cpp](../Source/Copperwake/Wayfinder.cpp) drives exhibition runs with the regular movement and interaction controls. It has no route to teleport, grant a collectible or complete a puzzle directly. [Exhibition.cpp](../Source/Copperwake/Exhibition.cpp) checks the result, exercises Unreal input in a separate run and captures the viewport. The camera-study presets only move the camera.

[Build and verification](build.md) · [Back to overview](../README.md)
