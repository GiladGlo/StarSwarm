# Package already-validated builds. Does not build, delete folders, or publish.
[CmdletBinding()]
param(
    [string]$Exe = (Join-Path $PSScriptRoot '..\build-ninja\starswarm.exe'),
    [string]$Apk = (Join-Path $PSScriptRoot '..\build-android\StarSwarm.apk'),
    [string]$Destination = (Join-Path $PSScriptRoot '..\..\release')
)
$ErrorActionPreference = 'Stop'
$binary = (Resolve-Path -LiteralPath $Exe).Path
$android = (Resolve-Path -LiteralPath $Apk).Path
[xml]$manifest = Get-Content -LiteralPath (Join-Path $PSScriptRoot '..\android\AndroidManifest.xml') -Raw
$version = $manifest.manifest.GetAttribute('versionName', 'http://schemas.android.com/apk/res/android')
if ($version -notmatch '^\d+\.\d+\.\d+$') { throw 'Expected a semantic release version in AndroidManifest.xml' }
$folder = [IO.Path]::GetFullPath($Destination)
New-Item -ItemType Directory -Path $folder -Force | Out-Null
foreach ($item in @(@{Source=$binary; Name='StarSwarm.exe'}, @{Source=$android; Name='StarSwarm.apk'})) {
    $target = Join-Path $folder $item.Name
    if ($item.Source -ne $target) { Copy-Item -LiteralPath $item.Source -Destination $target -Force }
    if ((Get-FileHash -LiteralPath $item.Source).Hash -ne (Get-FileHash -LiteralPath $target).Hash) {
        throw "Copy verification failed: $target"
    }
}
$archive = Join-Path $folder "StarSwarm-v$version-win64.zip"
Compress-Archive -LiteralPath (Join-Path $folder 'StarSwarm.exe') -DestinationPath $archive -Force
$names = @('StarSwarm.exe', 'StarSwarm.apk', "StarSwarm-v$version-win64.zip")
$checksums = foreach ($name in $names) {
    $hash = (Get-FileHash -LiteralPath (Join-Path $folder $name) -Algorithm SHA256).Hash.ToLowerInvariant()
    "$hash  $name"
}
$checksums | Set-Content -LiteralPath (Join-Path $folder 'SHA256SUMS.txt') -Encoding ascii
$outputs = @($names | ForEach-Object { Join-Path $folder $_ })
$outputs += Join-Path $folder 'SHA256SUMS.txt'
Get-Item -LiteralPath $outputs | Select-Object FullName, Length
