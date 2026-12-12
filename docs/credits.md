# Credits

Copperwake is an original game prototype created with OpenAI Codex assistance. The courier, the islands and astronomical instruments, the level design, the progression rules, the two arrangements of the music and the interface were made for this project.

## Tools and source assets

- [Unreal Engine](https://www.unrealengine.com/) by Epic Games powers the Win64 game. The repository contains project code and project assets. Building requires a local Unreal Engine installation. The Windows ZIP includes Unreal’s generated FreeType notice in `NOTICES.txt`.
- [Blender](https://www.blender.org/) 5.3 and its glTF exporter produced the [rigid courier model](../art/hero/README.md). The runtime loads the exported GLB directly.
- [Fraunces](https://github.com/undercasetype/Fraunces), copyright 2020 The Fraunces Project Authors, is the display typeface. [SIL Open Font License 1.1](../Content/Folio/License-fraunces.txt).
- [Figtree](https://github.com/erikdkennedy/figtree), copyright 2022 The Figtree Project Authors, is the text typeface. [SIL Open Font License 1.1](../Content/Folio/License-figtree.txt).

The [type generator](../art/type/typefaces.mjs) renders local Fontsource packages into bitmap pages using Playwright and Edge. The Win64 game reads the two bitmap pages and their BMFont metrics. Both typeface notices accompany the pages. The scenes, particles and stereo music are generated from the project source. No stock sound recordings or downloaded models are used.

Game stills are from the native renderer. The camera studies use the same scene and poses as the flight. The optional recording script can invoke a separately installed FFmpeg to encode the frame sequence. No FFmpeg binary is shipped with the game.
