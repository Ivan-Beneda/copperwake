param(
    [Parameter(Mandatory)][string]$Unreal,
    [ValidateSet('Editor','Shipping')][string]$Target = 'Shipping',
    [string]$Out,
    [ValidateRange(1,32)][int]$Cores = 4
)

$ErrorActionPreference = 'Stop'
$root = (Get-Item -LiteralPath $PSScriptRoot).Parent.FullName
$project = Join-Path $root 'Copperwake.uproject'
$batch = Join-Path $Unreal 'Engine/Build/BatchFiles'
if (-not (Test-Path -LiteralPath "$batch/Build.bat")) {throw 'Expected the root of an Unreal Engine 5.9 installation.'}
if (-not (Test-Path -LiteralPath "$root/Content/Messenger/Courier.glb")) {throw 'Courier.glb is missing.'}
if ((Get-ChildItem -LiteralPath "$root/Content/Finishes" -Filter '*.uasset' -File).Count -ne 5) {
    throw 'All five materials should be present.'
}

# BuildCookRun uses the editor target when cooking the source assets.
$logs = Join-Path $root 'Saved/Logs'
if (-not (Test-Path -LiteralPath $logs)) {New-Item -ItemType Directory -Path $logs | Out-Null}
& "$batch/Build.bat" CopperwakeEditor Win64 Development "-Project=$project" "-Log=$logs/Copperwake-Build.log" -WaitMutex -NoHotReloadFromIDE "-MaxParallelActions=$Cores" -NoUBA
if ($LASTEXITCODE) {throw 'Editor target failed'}
if ($Target -eq 'Editor') {return}

if (-not $Out) {
    $Out = Join-Path $root ('dist-win/' + (Get-Date -Format 'yyyyMMdd-HHmmss'))
}
if (Test-Path -LiteralPath $Out) {
    if (-not (Test-Path -LiteralPath $Out -PathType Container)) {throw 'Expected an archive directory.'}
    if (Get-ChildItem -LiteralPath $Out -Force | Select-Object -First 1) {throw 'Choose an empty archive directory.'}
} else {
    New-Item -ItemType Directory -Path $Out | Out-Null
}
$archive = (Get-Item -LiteralPath $Out).FullName
$workers = [Math]::Max(1,$Cores-1)

& "$batch/RunUAT.bat" BuildCookRun "-project=$project" -noP4 -platform=Win64 -clientconfig=Shipping -build -cook -map=/Engine/Maps/Entry -stage -pak -iostore -compressed -archive "-archivedirectory=$archive" -unattended -NoCompileEditor -utf8output -nocompileuat -nodebuginfo "-UbtArgs=-MaxParallelActions=$Cores -NoUBA" "-AdditionalCookerOptions=-CoreLimit=$Cores -NumShaderCompileWorkers=$workers -NoSplash -Unattended -NoSound"
if ($LASTEXITCODE) {throw 'Packaging failed'}
$launch = Join-Path $archive 'Windows/Copperwake.exe'
if (-not (Test-Path -LiteralPath $launch)) {throw 'Missing Windows launcher'}
Write-Output "Win64 package ready in $archive"
