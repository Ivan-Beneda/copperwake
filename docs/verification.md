# Copperwake verification

## Whale Trail in version 1.2.0

Tested on 27 December 2026. The [C++20 flight suite](../Tests/StarTrailTests.cpp) ran twelve charts at 120 Hz. The figures below use continuous steering, every detour and default landings. Time begins on the first input frame and stops when the chart opens. These are measurements of the scripted pilot. They exclude time spent reading letters and solving the charts.

| # | Flight | Decks | Side banks | Lines | Ticks | Seconds | Comet target in seconds |
| ---: | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | Wheat Quay | 9 | 1 | 6 | 1843 | 15.36 | 22 |
| 2 | Bell Orchard | 12 | 2 | 9 | 2712 | 22.60 | 32 |
| 3 | Windward Feather | 13 | 2 | 11 | 3200 | 26.67 | 35 |
| 4 | Needlepoint | 14 | 2 | 15 | 3396 | 28.30 | 37 |
| 5 | Mirror Sound | 15 | 3 | 15 | 4073 | 33.94 | 43 |
| 6 | White Tern | 15 | 2 | 19 | 4200 | 35.00 | 44 |
| 7 | Ink Harbour | 15 | 2 | 16 | 3779 | 31.49 | 44 |
| 8 | Rose Wheel | 17 | 3 | 16 | 4638 | 38.65 | 49 |
| 9 | Caravan of Lamps | 18 | 3 | 18 | 5100 | 42.50 | 52 |
| 10 | The Sunken Crown | 18 | 3 | 17 | 5181 | 43.17 | 54 |
| 11 | Starfish Reef | 19 | 3 | 19 | 5450 | 45.42 | 58 |
| 12 | Home Water | 22 | 3 | 19 | 6368 | 53.07 | 65 |

- Across all twelve flights the pilot reached the final pier with all three lanterns in 49,940 ticks, or 416.17 seconds. The route set has 187 deck placements, including 51 moving decks and 29 side banks.
- All 144 combinations of flight, normal or assisted landings, direct or lantern route and input cadence passed with no forced recovery. The slower cadences used digital directions at 30 and 12 decisions per second. A further 1,752 deliberate recalls tested recovery on the actual moving or static deck.
- The [chart solver](../Source/Copperwake/StarTrail.cpp) was checked against an independent search over 21,665 reachable states. The test compares each hint with the set of completable moves across 180 unique segments. It exercises direct selection, backwards traversal, undo, reset, closing a drawing and returning to it.
- Both whale calls ran through the stereo mixer with the effect level at maximum. The highest absolute signed 16-bit sample was 12,258. The original delivery, clock, Moon Post, stamps and paper swallow tests also passed.

The [local flight book tests](../Tests/FlightBookTests.cpp) restored 350 checkpoints, including 168 unfinished drawings. After loading, all 168 drawings could be completed from the restored line. The paper swallow check compared 75,367 positions after serializing and reloading short and long routes. It allowed a maximum position error of 0.1 mm when converting between 64-bit simulation and 32-bit file coordinates. All 436 truncated prefixes of a small book and 436 different single-bit changes were rejected.

## The sky post in Development Editor

On 27 December 2026 the Unreal Engine 5.9.0 editor module compiled for Win64 Development. It reported 405,465 triangles in 228 batches for the initial generated world. The [layout proof](build.md#check-the-packaged-executable) ran in the Direct3D 11 renderer on the following routes during UI testing.

| Run | Viewport | Frames | Measured labels |
| --- | ---: | ---: | ---: |
| Keys, including both languages | 1152 × 864 | 1,245 | 20,180 |
| Home Water and reunion, Slovak, larger text | 960 × 540 | 1,974 | 28,532 |
| Four letters and four rematches, English | 1280 × 720 | 2,926 | 38,207 |
| Moon Post with all lights, Slovak, larger text | 1152 × 864 | 1,554 | 19,293 |

Across those 7,699 rendered frames the proof flagged no clipped labels and no overlaps beyond its 1.5-unit tolerance. The tally counts repeated labels on successive frames. After reviewing the 4:3 title portrait, the camera moved slightly to keep both of Pip’s gloves in view. The 4:3 Keys run was repeated with the same counts. These measurements cover the sampled states and exclude decorative artwork. See [the instrument notes](air-mail.md) for contrast, motion and input limitations.

## Windows x64 Shipping, 27 December 2026

The 1.2.0 build used the [PowerShell recipe](build.md) with up to two concurrent build actions. The isolated copy matched 89 project, script, test and guide files when the game was packaged. The later timing correction to [Showcase.ps1](../Scripts/Showcase.ps1) affects only offline encoding. [Archive.ps1](../Scripts/Archive.ps1) read every entry back. All 27 extracted files matched the ZIP. A separate `sha256sum -c` check passed. UnrealPak tested and extracted 1,957 files from the PAK. The embedded courier GLB and all twelve files in the Folio directory matched the project. The packaged player guide also matched its source.

| File | Bytes | SHA-256 |
| --- | ---: | --- |
| `Copperwake-Windows-1.2.0.zip` | 235,288,006 | `c2e46bb915731d9bdd8e2ebd66573316d8bf3aeed3ec9d82443eb0d0f361f949` |
| `Copperwake-Win64-Shipping.exe` | 187,239,936 | `e75f643f3b2633211507cd2404484c1e735100df70802fa243caea08829ff16c` |

Starting the extracted **Copperwake.exe** launcher with the twelfth flight and all lanterns produced nine different 1280 × 720 frames, including the reunion. The child process checks used the actual Shipping executable from the same directory. The four combinations of day or night, direct or all lights, and both twelve-flight checks passed with the null renderer.

[Eight fresh launches](../Tests/Saves.ps1) exercised an interrupted drawing on the fifth island route, every stamp record, a valid backup, two truncated saves, a future file format, an older daytime delivery, resuming with keyboard and simulated gamepad events, and posting the restored chart. The daylight record stayed byte-identical across those operations. The game used an isolated profile for each test case.

The Keys run produced 70 labelled images and a clean photo. It injected keyboard and gamepad button events through Unreal’s player controller. It included language, camera, settings, recall, save and reload, a rematch, switching input device, cancelling a new delivery and returning from a chart. The pilot waited for the 90-second Moon Post timer to expire, retried the night route and checked that the daytime save remained intact. The chart sequence included a wrong line, a hint, undo, reset and a finished drawing.

The [packaged runner](../Tests/Win64.ps1) passed 24 cases, six without a renderer and eighteen with Direct3D 11. The rendered cases produced 535 numbered PNGs. These included 157 daytime and moonlit views, 129 stamp-run pictures, ten camera studies, 70 Keys views, 97 images across the twelve-flight campaign and eight individual lighthouse tests with nine images each. The launcher contributed nine more, the restart suite six and photo mode one. All 551 PNGs decoded at the requested dimensions and had distinct SHA-256 digests.

The review included the twelve different star charts in English, the illustrated opening letter in Slovak, both endings of the Whale Trail and the rematch after resuming from disk. Test viewports included 960 × 540 and 1152 × 864 with larger text, 1280 × 720, 1720 × 720 and 1920 × 1080. The gallery uses images from these checks.

The measurements come from scripted inputs on one Windows machine. No physical gamepad, second PC, human playthrough timing or hardware audio loopback was tested. The recordings use the stereo mixer before the output device.

## Gameplay captures from the extracted game

Each film used the game’s camera and mixer. The pilot recorded 1,188 frames on the ordinary delivery, 1,489 on the all-lights delivery and 646 at Wheat Quay. Further runs retained 225 frames at Needlepoint, 315 at Ink Harbour and 416 at Home Water for the four-region edit. These are 30 fps captures made from scripted play. The game simulation ran four ticks per recorded frame.

| Web copy | Frames | Duration | Bytes | Caption pairs |
| --- | ---: | ---: | ---: | ---: |
| Direct | 1,180 | 39.33 s | 12,638,446 | 14 |
| All lights | 1,035 | 34.50 s | 11,080,499 | 15 |
| Wheat Quay | 646 | 21.53 s | 6,917,302 | 9 |
| Four regions | 1,136 | 37.87 s | 12,165,504 | 14 |
| Silent preview | 120 | 4.00 s | 1,047,322 | 0 |

All 4,117 frames decoded at 1280 × 720 in H.264 with 30 evenly spaced picture timestamps per second. The first four copies carry 48 kHz stereo AAC. The silent preview plays Wheat Quay frames 57 through 176. It contains no audio stream.

The edit checks compared decoded video to 90 selected source PNGs across the 15 retained segments. These were the first, second, sixteenth, middle and last two pictures of each segment. At 64 × 36, the highest mean absolute channel difference was 7.31 on a scale of 0 to 255. After resampling the decoded audio to 24 kHz, the minimum normalized sample correlation with the source was above 0.9995 across the 14 segments with sound. The comparison skipped seven frames at the start and 29 at the end of each segment to avoid the fades.

The eight WebVTT tracks have 104 cues in total. The checks compared the two languages’ timing and verified that every cue fits its recording. The caption position moves away from the instruments in flight, then below the chart or clock controls. A local Edge 159 test selected each cue by seeking to its midpoint on a native video element at 352 × 198 and 1280 × 720. All 208 checks found the expected active cue. This test used the local media files. It does not cover a particular host’s player, custom user caption sizes or every browser.

## Earlier screen studies

The earlier [flight](flight.webp), [courier portrait](courier.webp), [islands](preview.webp), [Moon Post](moon.webp), [dispatch desk](post-office.webp), [stamp route](post-run.webp) and [paper swallow](swallow.webp) images are retained for comparison. The [current guide](../README.md) shows the letterpress interface from 1.2.0.

## Stamp runs in version 1.1.0

The [C++20 suite](../Tests/JourneyTests.cpp) retained all 13 delivery checkpoint checks, all 64 clock positions and the same four delivery times listed below. The [courier geometry check](../art/hero/verify.py) reported 25 joints, 19,266 triangles and a 695,328-byte GLB. The following stamp times were measured on the scripted courier. The target times allow room to steer and read the course.

| Run | Stamps | Fixed ticks | Seconds | Recorded rematch delay |
| --- | ---: | ---: | ---: | ---: |
| Swallow Bend | 4 | 658 | 5.48 | 1.00 s |
| The silent bell | 5 | 868 | 7.23 | 5.30 s |
| The missing minute | 7 | 1,149 | 9.58 | 5.70 s |
| A letter to a star | 7 | 1,387 | 11.56 | 4.90 s |

- All 24 combinations of four runs, assisted or ordinary landings, and 120, 30 or 12 decisions per second reached gold without a recall. The slower cadences used digital directions. Separate tests attempted to skip stops and hoops, crossed the edge of a stamp too early, and recalled to each intermediate landing including the moving ones.
- The [paper swallow](post-office.md) suite compared 79,710 interpolated positions with the actual flight. It included waits longer than two minutes to exercise sample thinning. The tolerances were 0.224 m at the original rate and 0.46 m after thinning. A run with a recall could never displace a clean reference.
- Two copies of the stereo mixer ran side by side, one with the new seal sound suppressed. Each of the 23 stamps produced a measurable difference. At the default mix the peak across four runs was 11,757 in signed 16-bit samples.
- In the rematches the test courier waits one second on the static course, or one complete ferry period on a moving course. The extra ticks must equal the observed deficit and the original record must remain intact. Each race uses the controller Y button and the keyboard G key through Unreal input to hide and show the bird.
- The generated world reported 388,628 triangles across 213 batches. Both bundled font atlases cover the characters in the English and Slovak interface strings.

## Windows x64 Shipping, 18 December 2026

The 5.9.0 Shipping package was extracted to a fresh directory. All 27 files matched. UnrealPak tested the archive and listed 1,951 entries. The embedded `Courier.glb` matched the source byte for byte.

| File | Bytes | SHA-256 |
| --- | ---: | --- |
| Copperwake-Windows-1.1.0.zip | 236,058,248 | `9bbc761a96c23fc1c0351df6cd96b6577094dde1a9686c70a1574b0dd9b29ab6` |
| Copperwake-Win64-Shipping.exe | 187,018,240 | `e216e7eb5b6f33dbf8bbdccfea994f5b9a6cb7c3d093d2ff3e82c346276570d2` |

All four day and night combinations passed with NullRHI. Nine rendered runs captured 334 decodable images, each distinct within its run. These included 38 from the input path with photo mode, 43 each from the Slovak and English stamp runs, 78 from the two daylight routes, 79 from the two night routes, 10 postcards and 43 from repeating the courses through the Windows launcher.

All display checks used offscreen Direct3D 11 and isolated profiles. Larger type was reviewed at effective viewport sizes including 1536 × 864, 1280 × 720 and 960 × 540. These correspond to the space available at 125%, 150% and 200% of 1920 × 1080. The host DPI setting stayed unchanged. Controller buttons were simulated. Sound was assessed in the PCM mix. Physical gamepads, speaker playback, end-user performance and human completion times remain unmeasured.

# Archived results for Copperwake 1.0

## Movement and completion

The deterministic courier in [Wayfinder.cpp](../Source/Copperwake/Wayfinder.cpp) sends direction, jump, glide and interaction inputs. The same [simulation](../Source/Copperwake/Journey.cpp) runs the playable game at 120 steps per second. It also drives the capture passes. These times measure rehearsed routes. A player can stop, explore side islands, open the journal and solve the clock at their own pace on the daytime journey.

| Run | Simulation steps | Seconds | Jumps | Updrafts | Shards | Halos | Recalls |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Daytime | 4,238 | 35.32 | 14 | 2 | 14 | 3 | 0 |
| Daytime with all lights | 5,443 | 45.36 | 21 | 2 | 20 | 3 | 0 |
| Moon Post | 4,290 | 35.75 | 14 | 2 | 13 | 3 | 0 |
| Moon Post with all lights | 5,412 | 45.10 | 21 | 2 | 20 | 3 | 0 |

## Player timing and recovery

The [standalone C++ suite](../Tests/JourneyTests.cpp) passed with warnings treated as errors.

- The first three jumps were completed using forward movement and 12 combinations of tap length and launch distance. A separate crossing checked assisted wing folding.
- Sixteen combinations of the two delivery modes, optional detours, landing assistance and input cadence reached the destination with no recalls. Each decision used one of eight keyboard directions or a stop. The test sampled inputs at 12 and 30 decisions per second.
- Recovery after leaving a ledge, a buffered jump before touchdown, diagonal speed and a missed mandatory halo were checked independently.
- All 13 recorded checkpoints resumed. The suite also tried a wrong chime, a repeated first note, a partial melody save and malformed progress. Of the 64 possible clock positions, 32 are reachable. Repeated hints solved each reachable position.
- The night timer stopped at zero. Each of the six rose shards awarded four extra seconds once.
- [Rigid-joint pose checks](../art/hero/PoseChecks.h) ran alongside the movement suite. The stereo score test measured a peak of 14,280 and RMS of 2,534 in signed 16-bit samples at the default mix.

## In-engine checks

The game ran through Unreal Engine 5.9.0 with the NullRHI display backend and with Direct3D 11 rendering offscreen. The input sequence ran for 290 frames. It navigated the menus in both languages, changed the score volume, jumped, recalled, opened the journal, reloaded a saved delivery, turned the camera and saved a clean photo. It also switched between keyboard and simulated gamepad button prompts.

The display review included 960 × 540, 1024 × 768 and 1280 × 720. A camera study at 1344 × 756 revealed an obscured view near a side landing. The three terrace approaches now have an open edge and a rose marking. Another pass checked the character silhouette through the jump.

## Windows release

On 13 December 2026 the Win64 Shipping build passed the Rules and Keys runs again from a fresh extraction. [Archive.ps1](../Scripts/Archive.ps1) decompressed and verified the SHA-256 digest of each of the 27 entries. The reference download has these digests. A separate local build may produce different bytes.

| File | Bytes | SHA-256 |
| --- | ---: | --- |
| `Copperwake-Windows.zip` | 236,093,090 | `330D3AEC3FE9953031E1CF6987BEDCE5BD9CD8836513E7DF27DC49C3DE875759` |
| `Copperwake-Win64-Shipping.exe` | 186,967,040 | `84183F8C96116409A054E3DA0B0953854079E764789593E03671AF6D98F32646` |

The local recipe names the same archive `Copperwake-Win64.zip`. The GitHub asset is `Copperwake-Windows.zip`. The two files are byte-identical.

After extracting the ZIP, open PowerShell in the folder containing `Copperwake.exe` and check the game binary.

```powershell
Get-FileHash ./Copperwake/Binaries/Win64/Copperwake-Win64-Shipping.exe -Algorithm SHA256
```

The packaged game produced 42 daylight frames at 1600 × 900, 38 Moon Post frames at 1920 × 1080 and 41 ultrawide Moon Post frames at 1680 × 720. Ten daytime camera studies were recorded at 1920 × 1080. The Keys run produced 26 interface samples plus a separate photo without controls.

The complete daytime recordings from the extracted game contain 1,188 frames on the ordinary route in Slovak and 1,489 on the all-lights route in English. Each frame has 800 stereo samples at 24 kHz. Both original takes decoded successfully with no reported black intervals lasting 0.1 seconds or longer.

## Scope

All inputs in this report were generated in the test process. No physical controller, human completion-time study or second PC was involved. Film audio comes from the same stereo mixer as the game, before the hardware playback device. Menu input and recorded play can be checked with the commands in [Build and capture](build.md).
