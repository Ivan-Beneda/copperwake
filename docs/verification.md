# Test notes for Copperwake 1.0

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
