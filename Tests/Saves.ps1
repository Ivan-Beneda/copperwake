[CmdletBinding(DefaultParameterSetName='Shipping')]
param(
    [Parameter(Mandatory,ParameterSetName='Shipping')][string]$Package,
    [Parameter(Mandatory,ParameterSetName='Editor')][string]$Editor,
    [Parameter(Mandatory,ParameterSetName='Editor')][string]$Project,
    [Parameter(Mandatory)][string]$Out,
    [ValidateRange(60,3600)][int]$Timeout=600
)

$ErrorActionPreference='Stop'
if (Test-Path -LiteralPath $Out) {throw 'Use a new empty destination.'}
$prefix=@()
if ($PSCmdlet.ParameterSetName -eq 'Editor') {
    $exe=(Get-Item -LiteralPath $Editor).FullName
    $prefix=@(('"'+(Get-Item -LiteralPath $Project).FullName+'"'),'-game','-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False')
} else {
    $dir=(Get-Item -LiteralPath $Package).FullName
    if (Test-Path -LiteralPath (Join-Path $dir 'Windows/Copperwake.exe')) {$dir=Join-Path $dir 'Windows'}
    $exe=(Get-Item -LiteralPath (Join-Path $dir 'Copperwake/Binaries/Win64/Copperwake-Win64-Shipping.exe')).FullName
}

$root=(New-Item -ItemType Directory -Path $Out).FullName
$main=(New-Item -ItemType Directory -Path (Join-Path $root 'Journey')).FullName
function Start-CopperwakeSaveTest([string]$location,[int]$pass) {
    $flags=$prefix+@('-NoP4','-NoSplash','-NoSound','-Unattended','-NoLiveCoding','-RenderOffscreen',
        '-Windowed','-NoVSync','-NoScreenMessages','-ForceRes','-CoreLimit=4','-CopperTake=1',
        ('-UserDir="'+$location.Replace('\','/')+'"'))
    if ($pass -eq 7) {$flags+=@('-DX11','-ResX=1280','-ResY=720','-CopperReload','-CopperFrames')}
    else {$flags+=@('-NullRHI',"-CopperSavePass=$pass")}
    $run=Start-Process -FilePath $exe -WorkingDirectory $location -ArgumentList $flags -WindowStyle Hidden -PassThru
    if (-not $run.WaitForExit($Timeout*1000)) {throw "Inspect test $pass still running under process $($run.Id)."}
    $run.Refresh()
    if ($run.ExitCode -ne 0) {throw "Save test $pass exited with $($run.ExitCode)."}
    Write-Output "Pass $pass succeeded."
}

function Write-CopperwakeFixture([string]$file,[byte[]]$data) {
    if (Test-Path -LiteralPath $file) {throw 'A fixture would overwrite a file.'}
    [IO.File]::WriteAllBytes($file,$data)
    if ([Convert]::ToBase64String([IO.File]::ReadAllBytes($file)) -cne [Convert]::ToBase64String($data)) {
        throw 'Fixture write mismatch.'
    }
}

# The ordinary player save filenames are never used by this test.
Start-CopperwakeSaveTest $main 1
$profiles=@(Get-ChildItem -LiteralPath $main -Recurse -File -Filter 'CopperwakeInputTest.ini')
if ($profiles.Count -ne 1) {throw 'Test save was not isolated.'}
$folder=$profiles[0].Directory.FullName
$branch=$folder.Substring($main.Length+1)
$ini=[IO.File]::ReadAllBytes($profiles[0].FullName)
$a=[IO.File]::ReadAllBytes((Join-Path $folder 'CopperwakeInputAtlasA.sav'))
$b=[IO.File]::ReadAllBytes((Join-Path $folder 'CopperwakeInputAtlasB.sav'))
if ($a.Length -lt 400 -or $b.Length -lt 400) {throw 'Incomplete slots.'}
Start-CopperwakeSaveTest $main 2

# Each fault is injected only into a new copy. Keep every pristine input.
$future=$b.Clone()
$future[4]=2
$broken=[byte[]]$b[0..63]
foreach ($pass in 3..6) {
    $copy=Join-Path $root "Case$pass"
    $save=(New-Item -ItemType Directory -Path (Join-Path $copy $branch) -Force).FullName
    if ($pass -eq 6) {
        $legacy=@('[Journey]','Active=1','Camp=0','Passage=0','Time=1719','Notes=0','Clock=25',
                  'Shards=0','Halos=0','Recalls=3','','[Preferences]','Slovak=0','Music=5','') -join [Environment]::NewLine
        Write-CopperwakeFixture (Join-Path $save 'CopperwakeInputTest.ini') ([Text.Encoding]::ASCII.GetBytes($legacy))
    } else {
        $first=if ($pass -eq 4) {$broken} else {$a}
        $second=if ($pass -eq 5) {$future} else {$broken}
        Write-CopperwakeFixture (Join-Path $save 'CopperwakeInputTest.ini') $ini
        Write-CopperwakeFixture (Join-Path $save 'CopperwakeInputAtlasA.sav') $first
        Write-CopperwakeFixture (Join-Path $save 'CopperwakeInputAtlasB.sav') $second
    }
    $before=@(Get-ChildItem -LiteralPath $save -File | Sort-Object Name | Get-FileHash)
    Start-CopperwakeSaveTest $copy $pass
    $after=@(Get-ChildItem -LiteralPath $save -File | Sort-Object Name | Get-FileHash)
    if (($before.Hash -join ',') -cne ($after.Hash -join ',')) {throw "Test $pass changed a protected fixture."}
}

Start-CopperwakeSaveTest $main 7
$photos=@(Get-ChildItem -LiteralPath $main -Recurse -File -Filter 'CW1Resume*.png')
foreach ($stage in 'Atlas','Pier','Chart','Reply','Desk','Race') {
    if ($photos.Name -notcontains "CW1Resume$stage.png") {throw "The $stage view is missing."}
}
Start-CopperwakeSaveTest $main 8
if ([Convert]::ToBase64String([IO.File]::ReadAllBytes($profiles[0].FullName)) -cne [Convert]::ToBase64String($ini)) {
    throw 'A completed chart modified the original delivery.'
}
$playerFiles=@(Get-ChildItem -LiteralPath $root -Recurse -File |
    Where-Object {$_.Name -in @('Copperwake.ini','CopperwakeAtlasA.sav','CopperwakeAtlasB.sav')})
if ($playerFiles.Count) {throw 'Unexpected player file in the test.'}
Write-Output 'Eight launches passed. The day delivery and older file format remain readable.'
