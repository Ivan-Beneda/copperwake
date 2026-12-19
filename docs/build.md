# Build and verify Copperwake

The target is Win64 Shipping. The project was developed with Unreal Engine 5.9.0, Visual Studio 2026 x64 Build Tools, MSVC 14.50 and the Windows SDK 10.0.26100. Run commands from the repository root in PowerShell. A short local checkout path helps with Unreal’s generated intermediate paths. All runtime artwork is included.

## Test the movement rules

The standalone test runner checks the project has the Android file server disabled, rejects nonempty device tokens and locates the Visual C++ x64 compiler through Visual Studio Installer. No Unreal Editor process is needed.

```powershell
./Tests/Run.ps1
python -B ./art/hero/verify.py
```

The C++ tests cover jump grace, input buffering, diagonal movement, recovery, puzzle reachability, hard and assisted landings, digital direction inputs, both delivery modes, four stamp runs, save validation, character poses and stereo PCM levels. The Python check reads the bundled courier GLB with the standard library.

## Build the Windows package

```powershell
$ue = 'D:\EpicGames\UE_5.9'
$archive = Join-Path $PWD 'dist-win/first-build'
./Scripts/Build.ps1 -Unreal $ue -Target Shipping -Out $archive -Cores 4
```

Set `$ue` to the local engine root. The script first builds the editor module. For an editor-only build, use `-Target Editor`. For Shipping it runs BuildCookRun with the engine Entry map, project materials, GLB and type atlases. It creates a new archive, or uses an empty one, and verifies the Windows launcher. Start `Windows/Copperwake.exe` with the complete surrounding directory in place.

## Check the packaged executable

```powershell
./Tests/Win64.ps1 -Package $archive -Mode Rules
./Tests/Win64.ps1 -Package $archive -Mode Keys
./Tests/Win64.ps1 -Package $archive -Mode Courses -Language EN
./Tests/Win64.ps1 -Package $archive -Mode Courses -Language SK -Width 960 -Height 540 -Large
./Tests/Win64.ps1 -Package $archive -Mode Frames -AllLights -Language EN
./Tests/Win64.ps1 -Package $archive -Mode Frames -Night -Language SK
```

The runner invokes the archive’s real Shipping executable with a separate user directory and a hidden window. Normal saved deliveries stay separate. The Rules run uses NullRHI. Keys and all visual modes require a working Direct3D 11 graphics device. The Keys run injects events into Unreal’s own player controller. It checks language, options, movement, jumping, recall, save and reload, menu navigation, camera, a clean photo save and simulated controller buttons. This run starts in Slovak and checks both languages.

Courses flies all four [stamp runs](post-office.md), flies a rematch on each route, checks that delivery progress is untouched and expects 43 images. The editor flags are `-CopperCourses -CopperFrames`. The titles use `-CopperSK` or `-CopperEN` and the optional `-CopperLarge` switch. Keys also enters a course through menu input, checks the route map with a simulated controller button, then reloads the previous delivery from the isolated input-test file.

Each take uses a new directory under `test-results` or the explicit `-Out` destination. Exit status zero means the requested checks passed. The runner also checks that the requested images were produced.

## Prepare a release ZIP

```powershell
$zip = Join-Path $PWD 'dist-win/Copperwake-Windows-1.1.0.zip'
./Scripts/Archive.ps1 -Package $archive -Zip $zip
```

[Archive.ps1](../Scripts/Archive.ps1) includes the launcher, both runtime folders, the engine-generated notice, [the player guide](PLAY.txt) and both font notices. It creates a new file, decompresses every entry and checks its SHA-256 digest against the source. It then prints the SHA-256 digest of the complete ZIP. To verify a player download, extract the ZIP in a new directory and use that directory as `-Package` with the same test commands.

## Record gameplay or camera studies

```powershell
./Tests/Win64.ps1 -Package $archive -Mode Postcards -Width 1920 -Height 1080
./Tests/Win64.ps1 -Package $archive -Mode Film -Language SK -FFmpeg 'C:\Tools\ffmpeg.exe'
./Tests/Win64.ps1 -Package $archive -Mode Film -Language EN -AllLights
```

Use a new empty disk location with several gigabytes available for PNG frames. Postcards creates ten clean views of a normal daytime run. Film saves the complete traversal at 30 frames per second. Add `-Clean` to hide the game interface or `-Night` to record Moon Post. The optional encoder argument points to a separate local FFmpeg installation with H.264 and AAC support.

A frame sequence and its signed 16-bit, 24 kHz stereo track are kept together. The runner counts contiguous images and checks 3,200 audio bytes per frame before encoding. The recording uses the game’s camera and audio mixer, with no microphone, screen capture or system input.

## Make the short clips

[Showcase.ps1](../Scripts/Showcase.ps1) reads the original daytime PNGs and PCM. Run it on a fresh Film take. The ordinary clip begins on frame eight, after the camera cut has settled, and then plays continuously. The all-lights edit keeps seven sections on the musical beat. Both use the original speed and preserve the matching audio samples. The script checks the new file with a second decode pass.

```powershell
$ffmpeg = 'C:\Tools\ffmpeg.exe'
$day = Join-Path $PWD 'test-results/day-sk'
$all = Join-Path $PWD 'test-results/all-en'
./Tests/Win64.ps1 -Package $archive -Mode Film -Language SK -Out $day
./Tests/Win64.ps1 -Package $archive -Mode Film -Language EN -Out $all -AllLights
./Scripts/Showcase.ps1 -Take $day -FFmpeg $ffmpeg
./Scripts/Showcase.ps1 -Take $all -FFmpeg $ffmpeg -AllLights
```

Look for `Showcase.mp4` in each recording directory. The continuous version runs for 39.33 seconds and the all-lights cut for 34.50 seconds. Use `-Out` on Showcase.ps1 to choose a different, unused file name.

## Rebuild the art

- The [Blender courier](../art/hero/README.md) includes its construction and geometry checks. A separate export path lets you inspect a new version without changing the shipped asset.
- [materials.py](../art/materials.py) builds the Unreal material graphs. In a separate build copy with the editor module built, use an empty `Content/Finishes` directory to generate a complete set. The Python Script plugin is restricted to the editor target. A cold shader cache can take several minutes.
- [typefaces.mjs](../art/type/typefaces.mjs) renders both bitmap fonts with a local Edge installation. Its dependencies are pinned in [art/type/package.json](../art/type/package.json). The generated atlases and OFL notices are checked in.

```powershell
$project = (Resolve-Path './Copperwake.uproject').Path
$script = (Resolve-Path './art/materials.py').Path
& "$ue/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" $project -run=pythonscript "-script=$script" -AllowCommandletRendering -RenderOffscreen -dx11 -NoSound -Unattended -NoP4 -CoreLimit=4 -NumShaderCompileWorkers=3

Push-Location ./art/type
npm.cmd install --ignore-scripts
node ./typefaces.mjs ../../test-results/type-preview
Pop-Location
```

[Measured test results](verification.md) · [Design notes](design.md) · [Credits](credits.md) · [Back to overview](../README.md)
