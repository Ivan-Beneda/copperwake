param([string]$Out = (Join-Path $PSScriptRoot 'Binaries'))
$ErrorActionPreference = 'Stop'
if (-not (Get-Command cl.exe -ErrorAction SilentlyContinue)) {
    $finder = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
    if (-not (Test-Path -LiteralPath $finder)) {throw 'Use an x64 Developer PowerShell prompt.'}
    $vs = & $finder -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if (-not $vs) {throw 'Install the Visual C++ x64 toolchain.'}
    & "$vs/Common7/Tools/Launch-VsDevShell.ps1" -Arch amd64 -HostArch amd64 -SkipAutomaticLocation
}
if (-not (Test-Path -LiteralPath $Out)) {New-Item -ItemType Directory -Path $Out | Out-Null}
$source = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '../Source/Copperwake')).Path
Push-Location -LiteralPath $Out
try {
    & cl.exe /nologo /EHsc /std:c++20 /W4 /WX /O2 "/I$source" /Fe:JourneyTests.exe "$PSScriptRoot/JourneyTests.cpp" "$source/Journey.cpp" "$source/Chart.cpp" "$source/Wayfinder.cpp" "$source/Score.cpp"
    if ($LASTEXITCODE) {throw 'Test compilation failed'}
    & ./JourneyTests.exe
    if ($LASTEXITCODE) {throw 'Journey tests failed'}
} finally {
    Pop-Location
}
