param(
    [Parameter(Mandatory)][string]$Take,
    [Parameter(Mandatory)][string]$FFmpeg,
    [switch]$AllLights,
    [string]$Out
)

$ErrorActionPreference = 'Stop'
$root = (Get-Item -LiteralPath $Take).FullName
if (-not $Out) {$Out = Join-Path $root 'Showcase.mp4'}
if (Test-Path -LiteralPath $Out) {throw 'Choose a new destination for the clip.'}

# Source frame numbers are zero-based. The end of each cut is exclusive.
# The continuous version begins after the opening camera cut has settled.
$prefix = 'CW1Copper'
$expected = 1188
$starts = @(8)
$ends = @($expected)
if ($AllLights) {
    $prefix = 'CW1Aster'
    $expected = 1489
    # One 6/8 measure is 45 frames. These seven sections keep the jumps,
    # four detours, two puzzles and the complete ending at the original pace.
    $starts = @(45,270,450,630,855,1080,1260)
    $ends = @(180,405,585,765,990,1215,1485)
}

$opening = @(Get-ChildItem -LiteralPath $root -File -Recurse -Filter ($prefix + '0000.png'))
if ($opening.Count -ne 1) {throw 'Expected one daytime sequence from Tests/Win64.ps1 -Mode Film.'}
$dir = $opening[0].Directory.FullName
$pcm = Join-Path $dir ($prefix + '.pcm')
if ((Get-Item -LiteralPath $pcm).Length -ne $expected*3200) {throw 'Unexpected PCM duration.'}
for ($i=0; $i -lt $expected; ++$i) {
    $path = Join-Path $dir ('{0}{1:0000}.png' -f $prefix,$i)
    if (-not (Test-Path -LiteralPath $path -PathType Leaf)) {throw "Missing frame $i"}
}

# Preserve all retained video and audio in lockstep. Each frame has exactly
# 800 stereo samples. A short ramp on either side of a cut prevents clicks.
$frames = 0
$keep = @()
$parts = @()
$inputs = ''
$outputs = ''
$n = $starts.Count
for ($i=0; $i -lt $n; ++$i) {
    $start = $starts[$i]
    $end = $ends[$i]
    $frames += $end-$start
    $keep += 'between(n,{0},{1})' -f $start,($end-1)
    $in = if ($i -eq 0) {2880} else {360}
    $fade = if ($i -eq $n-1) {21600} else {360}
    $track = 'atrim=start_sample={0}:end_sample={1},asetpts=PTS-STARTPTS,afade=t=in:ns={2},afade=t=out:ss={3}:ns={4}' -f ($start*800),($end*800),$in,(($end-$start)*800-$fade),$fade
    $inputs += "[s$i]"
    $outputs += "[t$i]"
    $parts += "[s$i]$track[t$i]"
}

$audio = if ($n -eq 1) {
    "[1:a]$track[a]"
} else {
    "[1:a]asplit=$n$inputs;" + ($parts -join ';') + ";$outputs" + "concat=n=$n" + ':v=0:a=1[a]'
}
$video = "[0:v]select='" + ($keep -join '+') + "',setpts=N/30/TB,scale=in_range=full:out_range=tv:out_color_matrix=bt709[v]"
$graph = $video + ';' + $audio
$pattern = Join-Path $dir ($prefix + '%04d.png')
& $FFmpeg -hide_banner -loglevel error -n -threads 2 -thread_queue_size 32 -framerate 30 -start_number 0 -i $pattern -thread_queue_size 128 -f s16le -ar 24000 -ac 2 -i $pcm -filter_complex_threads 2 -filter_complex $graph -map '[v]' -map '[a]' -threads 4 -c:v libx264 -preset medium -crf 18 -pix_fmt yuv420p -colorspace bt709 -color_primaries bt709 -color_trc bt709 -color_range tv -c:a aac -b:a 144k -ar 48000 -movflags +faststart $Out
if ($LASTEXITCODE -or -not (Test-Path -LiteralPath $Out)) {throw 'Clip encode failed.'}
& $FFmpeg -hide_banner -loglevel error -xerror -threads 2 -i $Out -f null -
if ($LASTEXITCODE) {throw 'Clip decode failed.'}
Write-Output ("Decoded the clip. Source selection contains {0} frames at 30 fps." -f $frames)
Get-FileHash -LiteralPath $Out -Algorithm SHA256
