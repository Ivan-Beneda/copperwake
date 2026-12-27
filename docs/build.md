# Build and verify Copperwake

The target is Win64 Shipping. Version 1.2.0 uses Unreal Engine 5.9.0, Visual Studio 2026 x64 and the Windows SDK 10.0.26100. The December 2026 build used MSVC 14.52.37032. Unreal Build Tool warned that this compiler is newer than its preferred 14.50.35717. Run commands from the repository root in PowerShell. A short local checkout path helps with Unreal’s generated intermediate paths. All runtime artwork is included.

## Test the movement rules

The standalone test runner checks the project has the Android file server disabled, rejects nonempty device tokens and locates the Visual C++ x64 compiler through Visual Studio Installer. No Unreal Editor process is needed.

```powershell
./Tests/Run.ps1
python -B ./art/hero/verify.py
```

The C++ tests cover jump grace, input buffering, diagonal movement, recovery, puzzle reachability, hard and assisted landings, digital direction inputs, both delivery modes, four stamp runs, save validation, character poses and stereo PCM levels. The Python check reads the bundled courier GLB with the standard library. The [flight book tests](../Tests/FlightBookTests.cpp) restore each saved landing and partial chart, reload clean runs and examine every truncated prefix of a small book.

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

The runner invokes the archive’s real Shipping executable with a separate user directory and a hidden window. Normal saved deliveries stay separate. The Rules run uses NullRHI. Keys and all visual modes require a working Direct3D 11 graphics device. The Keys run injects events into Unreal’s own player controller. It checks language, options, movement, jumping, recall, save and reload, menu navigation, camera, a clean photo save and simulated controller buttons. This run starts in Slovak and checks both languages. It saves 70 interface samples plus a clean photograph. It also cancels a request to replace the day delivery, lets the Moon Post clock run out and retries without losing the daytime checkpoint.

Courses flies all four [stamp runs](post-office.md), flies a rematch on each route, checks that delivery progress is untouched and expects 43 images. The editor flags are `-CopperCourses -CopperFrames`. The titles use `-CopperSK` or `-CopperEN` and the optional `-CopperLarge` switch. Keys also enters a course through menu input, checks the route map with a simulated controller button, then reloads the previous delivery from the isolated input-test file.

In a Development Editor run, add `-CopperMargins` to `-CopperKeys -CopperFrames` or a rendered flight. At shutdown, search the game log for `COPPER: proof`. [Folio.cpp](../Source/Copperwake/Folio.cpp) forms a bounding box around each placed text run, ignoring the two transparent texels of atlas padding. It counts clipped boxes and intersections deeper than 1.5 logical units in both axes. It cannot detect a low-contrast scene, a bird covering a stamp or text that feels too small. Review the corresponding captures at the intended display size.

Each take uses a new directory under `test-results` or the explicit `-Out` destination. Exit status zero means the requested checks passed. The runner also checks that the requested images were produced.

## Check local saves across restarts

```powershell
$saveTests = Join-Path $PWD 'test-results/save-roundtrip'
./Tests/Saves.ps1 -Package $archive -Out $saveTests
```

[The save runner](../Tests/Saves.ps1) launches eight independent processes. It creates a new profile with an unfinished day delivery, four chart results, an interrupted fifth drawing and four clean stamp runs. Cases three through six use new copies for one incomplete file, two incomplete files, a future version and a legacy delivery. The seventh launch uses Direct3D 11 to complete the interrupted chart and race a stored paper swallow using both controller and keyboard shortcuts. The eighth launch checks the posted result. The original delivery file must remain byte-identical throughout the new campaign. Use an unused output path for each run.

To test a compiled Development Editor module, replace `-Package $archive` with `-Editor "$ue/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" -Project ./Copperwake.uproject`.

## Check the Whale Trail

```powershell
./Tests/Win64.ps1 -Package $archive -Mode Trail
./Tests/Win64.ps1 -Package $archive -Mode Trail -AllLights
./Tests/Win64.ps1 -Package $archive -Mode TrailFrames -Flight 1 -Large -Width 960 -Height 540
./Tests/Win64.ps1 -Package $archive -Mode TrailFrames -Flight 12 -Language EN -AllLights
$encoder = 'C:\Tools\ffmpeg.exe'
$mills = Join-Path $PWD 'test-results/wheat-quay'
./Tests/Win64.ps1 -Package $archive -Mode TrailFilm -Flight 1 -AllLights -Language SK -FFmpeg $encoder -Web -Out $mills
```

The `Trail` run uses NullRHI and checks an ordinary finish. With `-AllLights` it takes every detour and expects 36 lanterns, 12 comets and a reunion. `TrailFrames` uses DX11 and checks the atlas plus eight frames per flight. `-Flight` chooses a single lighthouse from 1 through 12. For a single take, the pilot first clears the preceding charts in memory with the same movement rules. The player’s save stays separate. `TrailFilm` captures the selected flight and defaults to Wheat Quay. Supply a local FFmpeg path as `$encoder` to encode the frame sequence. Without that argument the script keeps the PNGs and raw PCM. The [Slovak](copperwake-whale.sk.vtt) and [English](copperwake-whale.en.vtt) captions match the illustrated command with the first flight and all three lanterns.

The editor equivalents are `-CopperWhale -NullRHI`, `-CopperWhale -CopperAll -CopperFrames` and `-CopperWhale -CopperFilm -CopperFlight=1`. The updated Keys test flies to the first chart. It checks an undo, a wrong turn, a hint, gamepad reset, leaving the chart and returning to finish it.

## Cut the four-region film

The 37.87-second edit includes the last constellation and shows the reunion. [WhaleFilm.ps1](../Scripts/WhaleFilm.ps1) takes five sections from the four flights. It keeps matching samples from the game's mixer, fades the cut edges and skips a complete score cycle in the northern flight. The last shot ends before the letter appears. Use the [Slovak](copperwake-skies.sk.vtt) or [English](copperwake-skies.en.vtt) track.

```powershell
$takes = Join-Path $PWD 'test-results/skies'
foreach ($id in 1,4,7,12) {
    $out = Join-Path $takes "flight-$id"
    ./Tests/Win64.ps1 -Package $archive -Mode TrailFilm -Flight $id -AllLights -Language SK -Excerpts -Out $out
}
./Scripts/WhaleFilm.ps1 -Mills "$takes/flight-1" -Ice "$takes/flight-4" -Plum "$takes/flight-7" -North "$takes/flight-12" -FFmpeg $encoder -Out "$takes/copperwake-skies.mp4"
```

`-Excerpts` saves exactly 1,136 PNGs across the four runs. It keeps the original frame numbers, runs each flight to its end and writes its full stereo track. The script checks the selected PNGs and audio lengths before encoding. Leave out `-Excerpts` for full recordings. The standalone Wheat Quay clip uses the full first run.

## Prepare a release ZIP

```powershell
$zip = Join-Path $PWD 'dist-win/Copperwake-Windows-1.2.0.zip'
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

## Make smaller copies for the web

Pass `-Web` to [Showcase.ps1](../Scripts/Showcase.ps1), [WhaleFilm.ps1](../Scripts/WhaleFilm.ps1) or [Win64.ps1](../Tests/Win64.ps1) with `-Mode TrailFilm -FFmpeg $encoder`. [Encode.ps1](../Scripts/Encode.ps1) reads the original PNG and PCM files twice, targets 2,420 kbit/s H.264 video and adds a 144 kbit/s stereo AAC track. Keep the `.analysis-0.log` and `.analysis-0.log.mbtree` files in the local recording folder. Only the MP4 and matching captions are needed for playback. The default encoding uses CRF 18 and needs no analysis files.

The silent four-second preview is a continuous take. Its source is frames 57 through 176 of a full Wheat Quay recording with all lanterns, stored in `$mills` by [the first flight command](#check-the-whale-trail). Use a fresh destination. The preview has no audio stream.

```powershell
$first = @(Get-ChildItem -LiteralPath $mills -Filter CW1Whale010057.png -Recurse -File)
if ($first.Count -ne 1) {throw 'Expected a single Wheat Quay take.'}
$sequence = Join-Path $first[0].Directory.FullName 'CW1Whale01%04d.png'
$output = Join-Path $mills 'copperwake-loop.mp4'
& $encoder -nostdin -hide_banner -loglevel error -n -threads 2 -framerate 30 -start_number 57 `
    -i $sequence -frames:v 120 -an -map_metadata -1 `
    -vf 'scale=in_range=full:out_range=tv:out_color_matrix=bt709' -pix_fmt yuv420p `
    -colorspace bt709 -color_primaries bt709 -color_trc bt709 -color_range tv `
    -movflags +faststart -threads 3 -b:v 2120k -maxrate 2860k -bufsize 4240k `
    -g 60 -c:v libx264 -preset medium $output
if ($LASTEXITCODE) {throw 'Preview encoding failed.'}
& $encoder -nostdin -hide_banner -loglevel error -xerror -threads 2 -i $output -f null -
if ($LASTEXITCODE) {throw 'Preview playback failed.'}
```

## Rebuild the art

[Printshop.cjs](../Scripts/Printshop.cjs) contains the original SVG drawing instructions for the seal, compass, postmark, regional stamps and folded letter. It writes the six PNGs using Node 24 and sharp 0.35.4. The game reads the checked-in copies from [Content/Folio](../Content/Folio/Press.png). To export an independent proof, choose unused locations for the dependencies and output.

```powershell
$tools = Join-Path $PWD 'test-results/press-tools'
npm.cmd install --prefix $tools --no-save sharp@0.35.4
$env:NODE_PATH = Join-Path $tools 'node_modules'
node ./Scripts/Printshop.cjs ./test-results/press-proof
```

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
