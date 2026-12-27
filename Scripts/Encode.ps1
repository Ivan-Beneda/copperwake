param(
    [Parameter(Mandatory)][string]$FFmpeg,
    [Parameter(Mandatory)][string]$Out,
    [Parameter(Mandatory)][object[]]$Sources,
    [Parameter(Mandatory)][string]$Graph,
    [string]$Video = '[video]',
    [string]$Audio = '[audio]',
    [switch]$Web
)

$ErrorActionPreference = 'Stop'
if (Test-Path -LiteralPath $Out) {throw 'Choose a new output file.'}

# Both passes read the same PNGs and the game's own audio timeline. The
# smaller web copies never use an earlier lossy encode as their source.
$common = @('-nostdin','-hide_banner','-loglevel','error','-n') + $Sources + @(
    '-filter_complex_threads',2,'-filter_complex',$Graph,'-map',$Video,'-map',$Audio,
    '-map_metadata',-1,'-threads',3,'-c:v','libx264','-preset','medium','-pix_fmt','yuv420p',
    '-colorspace','bt709','-color_primaries','bt709','-color_trc','bt709','-color_range','tv',
    '-c:a','aac','-b:a','144k','-ar',48000
)
$rate = @('-crf',18)
if ($Web) {
    $proof = [IO.Path]::GetFullPath($Out) + '.analysis'
    foreach ($suffix in @('-0.log','-0.log.mbtree')) {
        if (Test-Path -LiteralPath ($proof+$suffix)) {throw 'Choose a fresh analysis path.'}
    }
    $rate = @('-b:v','2420k','-maxrate','3900k','-bufsize','4840k','-g',60,'-passlogfile',$proof)
    & $FFmpeg @common @rate -pass 1 -f null -
    if ($LASTEXITCODE -or -not (Test-Path -LiteralPath ($proof+'-0.log'))) {throw 'Video analysis failed.'}
    $rate += @('-pass',2)
}

& $FFmpeg @common @rate -movflags +faststart $Out
if ($LASTEXITCODE -or -not (Test-Path -LiteralPath $Out -PathType Leaf)) {throw 'Video encode failed.'}
& $FFmpeg -nostdin -hide_banner -loglevel error -xerror -threads 2 -i $Out -f null -
if ($LASTEXITCODE) {throw 'Video decode failed.'}
Get-FileHash -LiteralPath $Out -Algorithm SHA256
