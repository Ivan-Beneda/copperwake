param(
    [Parameter(Mandatory)][string]$Mills,
    [Parameter(Mandatory)][string]$Ice,
    [Parameter(Mandatory)][string]$Plum,
    [Parameter(Mandatory)][string]$North,
    [Parameter(Mandatory)][string]$FFmpeg,
    [switch]$Web,
    [Parameter(Mandatory)][string]$Out
)

$ErrorActionPreference = 'Stop'
if (Test-Path -LiteralPath $Out) {throw 'Choose a new output file.'}

# Four 1.2.0 TrailFilm takes, scripted with all three lanterns.
# Accept both complete recordings and the smaller -Excerpts sets.
# Each clip keeps its own synchronous stereo effects and music.
$takes = @($Mills,$Ice,$Plum,$North)
$ids = @(1,4,7,12)
$lengths = @(646,1120,1235,1901)
$sources = @()
for ($i=0; $i -lt $takes.Count; ++$i) {
    $id = $ids[$i]
    $prefix = 'CW1Whale{0:00}' -f $id
    $first = @(Get-ChildItem -LiteralPath $takes[$i] -File -Recurse -Filter ($prefix + '.pcm'))
    if ($first.Count -ne 1) {throw "Expected one audio track of flight $id."}
    $source = Join-Path $first[0].Directory.FullName $prefix
    $size = $lengths[$i]
    if ((Get-Item -LiteralPath ($source + '.pcm')).Length -ne $size*3200) {
        throw "Unexpected audio length on flight $id."
    }
    $sources += $source
}

# Starts are inclusive. The last jump skips one full 16-bar score cycle.
# Cut before the final letter to leave the player the ending to read.
$starts = @(0,180,405,720,1575)
$stops = @(180,405,720,855,1856)
$frames = 0
$files = @()
$parts = @()
$pairs = ''
for ($i=0; $i -lt $starts.Count; ++$i) {
    $start = $starts[$i]
    $stop = $stops[$i]
    $count = $stop-$start
    $frames += $count
    $source = $sources[[Math]::Min(3,$i)]
    for ($j=$start; $j -lt $stop; ++$j) {
        $path = '{0}{1:0000}.png' -f $source,$j
        if (-not [IO.File]::Exists($path)) {throw "Missing frame $j in part $i."}
    }
    $files += @('-threads',2,'-thread_queue_size',24,'-framerate',30,'-start_number',$start,'-i',($source+'%04d.png'))
    $files += @('-thread_queue_size',96,'-f','s16le','-ar',24000,'-ac',2,'-i',($source+'.pcm'))
    $parts += '[{0}:v]trim=end_frame={1},setpts=PTS-STARTPTS[v{2}]' -f ($i*2),$count,$i
    $rise = if ($i -eq 0) {1920} else {360}
    $fall = if ($i -eq $starts.Count-1) {21600} else {360}
    $parts += '[{0}:a]atrim=start_sample={1}:end_sample={2},asetpts=PTS-STARTPTS,afade=t=in:ns={3},afade=t=out:ss={4}:ns={5}[a{6}]' -f ($i*2+1),($start*800),($stop*800),$rise,($count*800-$fall),$fall,$i
    $pairs += "[v$i][a$i]"
}
$parts += $pairs + 'concat=n=5:v=1:a=1[cut][audio]'
$parts += '[cut]scale=in_range=full:out_range=tv:out_color_matrix=bt709[video]'
$graph = $parts -join ';'

& "$PSScriptRoot/Encode.ps1" -FFmpeg $FFmpeg -Out $Out -Sources $files -Graph $graph -Web:$Web
Write-Output "Decoded the montage. The selection covers $frames frames at 30 fps."
