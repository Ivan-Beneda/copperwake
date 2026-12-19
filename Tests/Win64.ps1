param(
    [Parameter(Mandatory)][string]$Package,
    [ValidateSet('Rules','Keys','Frames','Postcards','Film','Courses')][string]$Mode = 'Rules',
    [ValidateSet('SK','EN')][string]$Language = 'SK',
    [switch]$AllLights,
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
}
if ($AllLights) {$flags += '-CopperAll'}
if ($Night) {$flags += '-CopperNight'}
if ($Clean) {$flags += '-CopperClean'}
if ($Large) {$flags += '-CopperLarge'}

# Keep all input inside this process. No focus, keyboard or audio automation.
$run = Start-Process -FilePath $exe -WindowStyle Hidden -WorkingDirectory $folder -ArgumentList $flags -PassThru
if (-not $run.WaitForExit($Timeout*1000)) {throw "The run is still in progress. Inspect process $($run.Id)."}
$run.Refresh()
if ($run.ExitCode -ne 0) {throw "Copperwake exited with status $($run.ExitCode)"}
if ($Mode -eq 'Rules') {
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
    if (-not (Get-ChildItem -LiteralPath $folder -Filter 'Copperwake*.png' -File -Recurse)) {throw 'Photo mode did not save its clean image.'}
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
if ($Mode -ne 'Film') {return}
$prefix = 'CW1'
if ($Night) {$prefix += 'Moon'}
$prefix += $(if ($AllLights) {'Aster'} else {'Copper'})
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
    & $FFmpeg -hide_banner -loglevel warning -n -framerate 30 -start_number 0 -i "$dir/$prefix%04d.png" -f s16le -ar 24000 -ac 2 -i $audio -threads 4 -c:v libx264 -preset medium -crf 18 -pix_fmt yuv420p -c:a aac -b:a 144k -ar 48000 -movflags +faststart $outFile
    if ($LASTEXITCODE -or -not (Test-Path -LiteralPath $outFile)) {throw 'Film encode failed.'}
    Get-FileHash -LiteralPath $outFile -Algorithm SHA256
}
