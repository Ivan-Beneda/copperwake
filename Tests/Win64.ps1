param(
    [Parameter(Mandatory)][string]$Package,
    [ValidateSet('Rules','Keys','Frames','Postcards','Film','Courses','Trail','TrailFrames','TrailFilm')][string]$Mode = 'Rules',
    [ValidateSet('SK','EN')][string]$Language = 'SK',
    [switch]$AllLights,
    [switch]$Excerpts,
    [switch]$Web,
    [ValidateRange(0,12)][int]$Flight=0,
    [switch]$Night,
    [switch]$Clean,
    [switch]$Large,
    [string]$Out,
    [ValidateRange(640,3840)][int]$Width=1280,
    [ValidateRange(360,2160)][int]$Height=720,
    [ValidateRange(30,3600)][int]$Timeout=720,
    [string]$FFmpeg
)

$ErrorActionPreference = 'Stop'
if ($Mode -like 'Trail*' -and $Night) {throw 'Moon Post and Whale Trail belong to different routes.'}
if ($Mode -notlike 'Trail*' -and $Flight) {throw 'Use Flight only with a Trail test.'}
if ($Mode -eq 'TrailFilm' -and !$Flight) {$Flight=1}
if ($Web -and ($Mode -notin 'Film','TrailFilm' -or !$FFmpeg)) {
    throw 'Use Web only with Film or TrailFilm and a local FFmpeg path.'
}
if ($Excerpts -and ($Mode -ne 'TrailFilm' -or !$AllLights -or $Flight -notin 1,4,7,12 -or $FFmpeg)) {
    throw 'Use Excerpts for an AllLights TrailFilm with Flight 1, 4, 7 or 12. Encode it later with WhaleFilm.ps1.'
}
$packagePath = (Get-Item -LiteralPath $Package).FullName
if (Test-Path -LiteralPath (Join-Path $packagePath 'Windows/Copperwake.exe')) {
    $packagePath = Join-Path $packagePath 'Windows'
}
$exe = Join-Path $packagePath 'Copperwake/Binaries/Win64/Copperwake-Win64-Shipping.exe'
if (-not (Test-Path -LiteralPath $exe -PathType Leaf)) {throw 'Pass a packaged Windows directory or its parent.'}
if (-not $Out) {
    $Out = Join-Path $PSScriptRoot ('../test-results/' + (Get-Date -Format 'yyyyMMdd-HHmmss') + '-' + $Mode)
}
if (Test-Path -LiteralPath $Out) {throw 'Choose a new test directory for this take.'}
$folder = (New-Item -ItemType Directory -Path $Out).FullName

$flags = @(
    '-RenderOffscreen','-Windowed','-DX11','-ForceRes','-NoSound','-NoSplash','-Unattended',
    '-CoreLimit=4','-NoP4','-NoScreenMessages','-NoLiveCoding','-NoVSync',
    "-ResX=$Width","-ResY=$Height","-Copper$Language",'-CopperTake=1',
    ('-UserDir="' + $folder.Replace('\','/') + '"')
)
switch ($Mode) {
    'Rules'     {$flags = @($flags | Where-Object {$_ -ne '-DX11'}) + @('-CopperCheck','-NullRHI')}
    'Keys'      {$flags += @('-CopperKeys','-CopperFrames')}
    'Courses'   {$flags += @('-CopperCourses','-CopperFrames')}
    'Frames'    {$flags += '-CopperFrames'}
    'Postcards' {$flags += '-CopperPostcards'}
    'Film'      {$flags += '-CopperFilm'}
    'Trail'     {$flags = @($flags | Where-Object {$_ -ne '-DX11'}) + @('-CopperWhale','-NullRHI')}
    'TrailFrames' {$flags += @('-CopperWhale','-CopperFrames')}
    'TrailFilm'   {$flags += @('-CopperWhale','-CopperFilm')}
}
if ($Flight) {$flags += "-CopperFlight=$Flight"}
if ($AllLights) {$flags += '-CopperAll'}
if ($Night) {$flags += '-CopperNight'}
if ($Clean) {$flags += '-CopperClean'}
if ($Excerpts) {$flags += '-CopperExcerpts'}
if ($Large) {$flags += '-CopperLarge'}

# Keep all input inside this process. No focus, keyboard or audio automation.
$run = Start-Process -FilePath $exe -WindowStyle Hidden -WorkingDirectory $folder -ArgumentList $flags -PassThru
if (-not $run.WaitForExit($Timeout*1000)) {throw "The run is still in progress. Inspect process $($run.Id)."}
$run.Refresh()
if ($run.ExitCode -ne 0) {throw "Copperwake exited with status $($run.ExitCode)"}
if ($Mode -in 'Rules','Trail') {
    Write-Output 'Pass. The packaged simulation returned success.'
    return
}
$shots = @(Get-ChildItem -LiteralPath $folder -Filter 'CW1*.png' -File -Recurse)
if (-not $shots.Count) {throw "No screenshots found in $folder"}
if ($Mode -eq 'Keys') {
    if (-not ($shots.Name -contains 'CW1Key205.png')) {throw 'Input test did not reach its save check.'}
    if (-not ($shots.Name -contains 'CW1Key233.png')) {throw 'Input test did not reach its photo check.'}
    if (-not ($shots.Name -contains 'CW1Key287.png')) {throw 'Input test did not reach the controller check.'}
    if (-not ($shots.Name -contains 'CW1Key385.png')) {throw 'Daytime save check missing after practice.'}
    if (-not ($shots.Name -contains 'CW1Key427.png')) {throw 'Longest title menu was not reached.'}
    if ($shots.Name -notcontains 'CW1Key484.png') {throw 'No airborne lift recorded.'}
    if ($shots.Name -notcontains 'CW1Key496.png') {throw 'Missing flight map.'}
    if ($shots.Name -notcontains 'CW1Key534.png') {throw 'Missing English atlas.'}
    if ($shots.Count -ne 70) {throw 'Expected 70 menu, gameplay, chart and Moon Post samples.'}
    if (-not (Get-ChildItem -LiteralPath $folder -Filter 'Copperwake*.png' -File -Recurse)) {throw 'Photo mode did not save its clean image.'}
}
if ($Mode -eq 'TrailFrames') {
    if ($shots.Name -notcontains 'CW1Trail00Atlas.png') {throw 'Missing route atlas.'}
    $flights = if ($Flight) {$Flight} else {1..12}
    foreach ($number in $flights) {
        foreach ($stage in 'Pier','Leap','Wind','Sky','Stars','Stroke','Light','Reply') {
            $frame = 'CW1Trail{0:00}{1}.png' -f $number,$stage
            if ($shots.Name -notcontains $frame) {throw "Missing $frame"}
        }
    }
}
if ($Mode -eq 'Courses') {
    foreach ($runNumber in 1..4) {
        foreach ($stage in 'Start','Receipt','Race','Split','RaceReceipt') {
            if ($shots.Name -notcontains "CW1Run$runNumber$stage.png") {throw "Missing $runNumber $stage"}
        }
    }
    if ($shots.Count -ne 43) {throw "Expected 31 regular stamp-run views and 12 rematch images"}
}
if ($Mode -eq 'Postcards' -and $shots.Count -ne 10) {throw 'Expected ten camera studies.'}
if ($Mode -eq 'Frames' -and $shots.Count -lt 24) {throw 'Incomplete traversal samples.'}

$dir = $shots[0].Directory.FullName
Write-Output "Pass. Found $($shots.Count) screenshots in $dir"
if ($Mode -notin 'Film','TrailFilm') {return}
$prefix = 'CW1'
if ($Night) {$prefix += 'Moon'}
$prefix += $(if ($Mode -eq 'TrailFilm') {'Whale{0:00}' -f $Flight} elseif ($AllLights) {'Aster'} else {'Copper'})
if ($Excerpts) {
    $parts = @{
        1  = @{frames=0..179; full=646}
        4  = @{frames=180..404; full=1120}
        7  = @{frames=405..719; full=1235}
        12 = @{frames=(720..854)+(1575..1855); full=1901}
    }
    $part = $parts[$Flight]
    if ($shots.Count -ne $part.frames.Count) {throw 'Incorrect excerpt length.'}
    foreach ($n in $part.frames) {
        $file = Join-Path $dir ('{0}{1:0000}.png' -f $prefix,$n)
        if (-not [IO.File]::Exists($file)) {throw "Missing frame $n"}
    }
    if ((Get-Item -LiteralPath (Join-Path $dir "$prefix.pcm")).Length -ne $part.full*3200) {
        throw 'Missing full stereo timeline.'
    }
    Write-Output 'Pass. All selected frames and the complete audio track are present.'
    return
}
for ($i=0; $i -lt $shots.Count; ++$i) {
    $file = Join-Path $dir ('{0}{1:0000}.png' -f $prefix,$i)
    if (-not (Test-Path -LiteralPath $file -PathType Leaf)) {throw "Missing frame $i"}
}
$audio = Join-Path $dir "$prefix.pcm"
if ((Get-Item -LiteralPath $audio).Length -ne $shots.Count*3200) {
    throw 'Expected stereo signed 16-bit samples at 24 kHz and 30 frames per second.'
}
if ($FFmpeg) {
    $outFile = Join-Path $folder "$prefix.mp4"
    $sources = @(
        '-threads',2,'-thread_queue_size',32,'-framerate',30,'-start_number',0,'-i',"$dir/$prefix%04d.png",
        '-thread_queue_size',128,'-f','s16le','-ar',24000,'-ac',2,'-i',$audio
    )
    $graph = '[0:v]scale=in_range=full:out_range=tv:out_color_matrix=bt709[video];[1:a]anull[audio]'
    & "$PSScriptRoot/../Scripts/Encode.ps1" -FFmpeg $FFmpeg -Out $outFile -Sources $sources -Graph $graph -Web:$Web
}
