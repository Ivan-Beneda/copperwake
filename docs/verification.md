# Copperwake verification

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
