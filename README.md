# Copperwake

Pip carries the last ray of dawn in a sealed envelope. Jump between the observatories, use air currents to open your brass wings and bring the sun back to the valley.

**Windows · Unreal Engine 5.9 · C++ · Single player · Slovensky / English**

[Windows releases](https://github.com/Ivan-Beneda/copperwake/releases) · [Slovenský návod](docs/sk.md) · [Build and capture](docs/build.md) · [How it works](docs/design.md) · [Stamp runs](docs/post-office.md) · [Verification](docs/verification.md)

![Pip flying over the observatory islands](docs/preview.webp)

[Watch both routes with captions](https://ivan-beneda.vezen.chatgpt.site/?p=copperwake&lang=en) · [Pozrieť oba lety](https://ivan-beneda.vezen.chatgpt.site/?p=copperwake)

The direct daytime run lasts 39 seconds. The 35-second edit shows how to collect the extra lights. Both recordings use scripted inputs in the Shipping build, keep the game's audio and reveal the ending. The text tracks match the frame ranges from [Showcase.ps1](Scripts/Showcase.ps1).

| Route | Slovenčina | English |
| --- | --- | --- |
| Direct | [Titulky](docs/copperwake.sk.vtt) | [Captions](docs/copperwake.en.vtt) |
| All lights | [Titulky](docs/copperwake-all.sk.vtt) | [Captions](docs/copperwake-all.en.vtt) |

## Play

The game uses Direct3D 11 and the Microsoft Visual C++ x64 runtime. Extract the entire Windows package and launch **Copperwake.exe**. A [bilingual quick guide](docs/PLAY.txt) is also included in the download. Press **L** in any menu to switch between Slovak and English. Choose **Begin journey** to take the letter. Your last safe landing, puzzle state and collected lights are remembered locally. A new journey asks before replacing an unfinished delivery.

This short platform adventure introduces a move or puzzle at each of its four stops. The short route heads straight to the Sun Crown. Look for rose-coloured rings around six hidden shards. The complete ending takes all 20 shards and all three flight halos in one delivery. The flight log shows which chapter still holds a secret.

| Action | Keyboard and mouse | Controller |
| --- | --- | --- |
| Move | W A S D | Left stick |
| Turn the camera | Mouse or arrow keys | Right stick |
| Face the route | C | RB |
| Jump, hold to glide, release to land | Space | A |
| Interact | E | X |
| Recall to the last safe landing | R | LB |
| Read the flight log or route map | Tab | View |
| Larger flight text | T | Options |
| Enter photo mode | P | D-pad up |
| Pause | Esc | Menu |

Tap for the first short jumps. At a long gap, run to the edge, jump and keep holding. Steer through the halo and release when the turquoise landing mark appears. The striped updraft platforms give a higher jump. **Landing assistance** adds timing and landing margin and folds the wings over a nearby destination.

In the garden, stand on the numbered chimes and play them in the order shown. At the clock, A and D select a ring. E turns that ring and its neighbour. H suggests the next turn, R resets the rings and Esc steps away.

![A letter from the sky post](docs/courier.webp)

## Stamp runs

Lea needs ribbon for a swallow's nest. Teo's ferry is waiting for its bell. Ina has lost a minute from the clock tower. Zora would like to write to a star. Each letter gives Pip a short, repeatable route through one part of the valley.

Choose **Stamp runs** on the title screen. Press **C** or **RB** to face the winged envelope, land in its brass circle and pause for the seal. Use **Tab** to trace the route. A fall or **R** returns you to the last stamp, even if it is riding a ferry. Cross the glowing halo before landing on a long leg.

![The post run above the clouds](docs/post-run.webp)

All four runs are available immediately. Finish for a copper seal, fly without recalls for silver or beat the target without recalls for gold. There is no time limit. Seals and records last until you quit. Your daytime journey and Moon Post record stay separate.

Finish a clean run to unlock **Race the paper swallow** on the receipt. The folded bird follows the route you actually flew. Each stamp shows your lead or deficit against your fastest clean time. Press **G** or **Y** to hide the bird and keep the splits. See [the route table and design notes](docs/post-office.md).

## Moon Post

Complete a daytime delivery to unlock a second flight beneath the crescent moon. The moving platforms run faster. The chimes and clock have new arrangements. Pass through every halo and deliver the letter in 90 seconds. Each hidden rose shard buys four more seconds. This run keeps its own best time. Your daytime journey is preserved.

![A night flight through the observatories](docs/moon.webp)

## Photo mode

Press P in flight to stop time. Move the mouse or use WASD to orbit, use Q and E or the wheel to zoom, and press R to reset. H hides the controls. Enter saves a clean PNG in the game's local `Saved/Screenshots/Windows` folder. Press P or Esc to return to the same point in the jump.

## Source and credits

The project contains the [courier’s Blender source](art/hero/README.md), procedural scenery, material graphs and shader source, a stereo music synthesizer and a CPU-only rule suite. The game has no account, server or network requirement.

This original prototype was created with OpenAI Codex assistance for code, modelling, UI, sound, testing and documentation. See [Credits](docs/credits.md) for engine and typeface acknowledgements.
