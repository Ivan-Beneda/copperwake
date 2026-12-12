param(
    [Parameter(Mandatory)][string]$Package,
    [Parameter(Mandatory)][string]$Zip
)

$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem
$root = (Get-Item -LiteralPath $PSScriptRoot).Parent.FullName
$stage = (Get-Item -LiteralPath $Package).FullName
if (Test-Path -LiteralPath (Join-Path $stage 'Windows/Copperwake.exe')) {
    $stage = Join-Path $stage 'Windows'
}
$stage = $stage.TrimEnd('\','/')
$destination = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Zip)
if (Test-Path -LiteralPath $destination) {throw 'Choose a new ZIP path.'}
if ([IO.Path]::GetExtension($destination) -ne '.zip') {throw 'Expected a ZIP file name.'}
$parent = Split-Path -Parent $destination
if (-not (Test-Path -LiteralPath $parent)) {New-Item -ItemType Directory -Path $parent | Out-Null}

# Collect the two runtime trees and the launcher. Build manifests, logs and
# development symbols have no place in a player download.
$files = [ordered]@{}
$files['Copperwake.exe'] = (Get-Item -LiteralPath (Join-Path $stage 'Copperwake.exe')).FullName
foreach ($tree in @('Engine','Copperwake')) {
    $folder = Join-Path $stage $tree
    foreach ($item in (Get-ChildItem -LiteralPath $folder -File -Recurse | Sort-Object FullName)) {
        $key = $item.FullName.Substring($stage.Length+1).Replace('\','/')
        if ($key -match '/(Saved|Intermediate|DerivedDataCache|Logs)/|\.(pdb|log|tmp)$') {continue}
        $files[$key] = $item.FullName
    }
}
if (-not $files.Contains('Copperwake/Binaries/Win64/Copperwake-Win64-Shipping.exe')) {
    throw 'Missing the Shipping executable.'
}
foreach ($kind in @('pak','ucas','utoc')) {
    if (-not ($files.Keys -like "Copperwake/Content/Paks/*.$kind")) {throw "Missing $kind files."}
}
$notice = Join-Path $stage 'NOTICES.txt'
if (Test-Path -LiteralPath $notice -PathType Leaf) {$files['NOTICES.txt'] = $notice}
$files['PLAY.txt'] = Join-Path $root 'docs/PLAY.txt'
foreach ($name in @('License-figtree.txt','License-fraunces.txt')) {
    $files[$name] = Join-Path $root "Content/Folio/$name"
}

$hashes = @{}
foreach ($key in $files.Keys) {
    $hashes[$key] = (Get-FileHash -LiteralPath $files[$key] -Algorithm SHA256).Hash
}
$archive = [IO.Compression.ZipFile]::Open($destination, [IO.Compression.ZipArchiveMode]::Create)
try {
    foreach ($key in $files.Keys) {
        [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile(
            $archive, $files[$key], $key, [IO.Compression.CompressionLevel]::Optimal)
    }
} finally {
    $archive.Dispose()
}

# Check the contents, including the playable data, by decompressing every
# entry and comparing its digest to the corresponding source.
$archive = [IO.Compression.ZipFile]::OpenRead($destination)
try {
    if ($archive.Entries.Count -ne $files.Count) {throw 'Entry count mismatch.'}
    foreach ($entry in $archive.Entries) {
        $stream = $entry.Open()
        try {
            $sum = (Get-FileHash -InputStream $stream -Algorithm SHA256).Hash
            if ($sum -ne $hashes[$entry.FullName]) {throw "Unexpected content in $($entry.FullName)"}
        } finally {
            $stream.Dispose()
        }
    }
} finally {
    $archive.Dispose()
}
Write-Output ("Verified {0} entries. Extract the entire folder and start Copperwake.exe." -f $files.Count)
Get-FileHash -LiteralPath $destination -Algorithm SHA256
