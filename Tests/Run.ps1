param([string]$Out = (Join-Path $PSScriptRoot 'Binaries'))
$ErrorActionPreference = 'Stop'

# This offline game does not use a file server. Check before an editor
# launch can populate project settings with generated device credentials.
$descriptor = Join-Path $PSScriptRoot '../Copperwake.uproject'
$plugins = (Get-Content -LiteralPath $descriptor -Raw | ConvertFrom-Json).Plugins
$server = @($plugins | Where-Object { $_.Name -eq 'AndroidFileServer' })
if ($server.Count -ne 1 -or $server[0].Enabled -ne $false) {throw 'AndroidFileServer must be disabled.'}
$settings = Get-ChildItem -LiteralPath (Join-Path $PSScriptRoot '../Config') -Filter '*.ini' -File -Recurse
foreach ($file in $settings) {
    if (Select-String -LiteralPath $file.FullName -Quiet -Pattern '^\s*SecurityToken\s*=\s*\S') {
        throw 'Unexpected file-server token in project settings.'
    }
}
Write-Output 'Offline settings checked.'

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
    & cl.exe /nologo /EHsc /std:c++20 /W4 /WX /O2 "/I$source" /Fe:JourneyTests.exe "$PSScriptRoot/JourneyTests.cpp" "$PSScriptRoot/StarTrailTests.cpp" "$PSScriptRoot/FlightBookTests.cpp" "$source/FlightBook.cpp" "$source/Journey.cpp" "$source/Chart.cpp" "$source/StarTrail.cpp" "$source/Flights.cpp" "$source/Wayfinder.cpp" "$source/Score.cpp"
    if ($LASTEXITCODE) {throw 'Test compilation failed'}
    & ./JourneyTests.exe
    if ($LASTEXITCODE) {throw 'Journey tests failed'}
} finally {
    Pop-Location
}
