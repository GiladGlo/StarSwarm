# Run after building. Each invocation gets isolated saves and a unique output folder.
[CmdletBinding()]
param(
    [string]$Exe = (Join-Path $PSScriptRoot '..\build-ninja\starswarm.exe'),
    [string]$OutputRoot = (Join-Path $PSScriptRoot '..\..\visual-checks\smoke'),
    [ValidateSet('1', '5', 'boss', 'title', 'medals', 'dialog', 'summary', 'victory', 'gameover', 'break', 'lighting')]
    [string[]]$Scene = @('1', 'boss', 'lighting'),
    [ValidateRange(40, 3600)][int]$Frames = 120,
    [ValidateRange(0, 4)][int]$Weapon = 0,
    [ValidateRange(0, 3)][int]$Level = 3,
    [ValidateRange(10, 600)][int]$TimeoutSeconds = 120
)
$ErrorActionPreference = 'Stop'
$binary = (Resolve-Path -LiteralPath $Exe).Path
$runId = (Get-Date -Format 'yyyyMMdd-HHmmss-fff') + '-' + [guid]::NewGuid().ToString('N').Substring(0, 8)
$runRoot = [IO.Path]::GetFullPath((Join-Path $OutputRoot $runId))
New-Item -ItemType Directory -Path $runRoot -Force | Out-Null

# Remove inherited fixture switches, then restore the caller's environment even on failure.
$saved = @{}
foreach ($key in [Environment]::GetEnvironmentVariables('Process').Keys) {
    if ($key -like 'SS_*' -or $key -eq 'STARSWARM_DATA_DIR') {
        $saved[$key] = [Environment]::GetEnvironmentVariable($key, 'Process')
    }
}
$fixtureKeys = @('SS_PROFILE', 'SS_GOD', 'SS_WEAPON', 'SS_LEVEL', 'STARSWARM_DATA_DIR')
try {
    # Remove through the provider: setting a null value can leave NAME= on newer
    # PowerShell/.NET, which native getenv still treats as an enabled switch.
    foreach ($key in $saved.Keys) { Remove-Item -LiteralPath "Env:\$key" -ErrorAction SilentlyContinue }
    $env:SS_PROFILE = '1'
    $env:SS_GOD = '1'
    $env:SS_WEAPON = "$Weapon"
    $env:SS_LEVEL = "$Level"
    foreach ($name in $Scene) {
        $folder = Join-Path $runRoot $name
        New-Item -ItemType Directory -Path $folder -Force | Out-Null
        $env:STARSWARM_DATA_DIR = $folder
        $process = Start-Process -FilePath $binary -ArgumentList @('--selftest', "$Frames", $name) `
            -WorkingDirectory $folder -WindowStyle Hidden -PassThru `
            -RedirectStandardOutput (Join-Path $folder 'stdout.log') `
            -RedirectStandardError (Join-Path $folder 'stderr.log')
        if (-not $process.WaitForExit($TimeoutSeconds * 1000)) {
            $process.Kill()
            throw "Scene $name exceeded $TimeoutSeconds seconds; see $folder"
        }
        $process.WaitForExit() # flush redirected output before checking logs
        if ($process.ExitCode -ne 0) { throw "Scene $name exited with $($process.ExitCode); see $folder" }
        $picture = Join-Path $folder 'selftest.png'
        if (-not (Test-Path -LiteralPath $picture) -or (Get-Item -LiteralPath $picture).Length -eq 0) {
            throw "Scene $name did not produce a screenshot; see $folder"
        }
        $report = @(Import-Csv -LiteralPath (Join-Path $folder 'frame-profile.csv'))
        if ($report.Count -ne 1 -or [int]$report[0].frames -ne ($Frames - 30)) {
            throw "Scene $name produced an incomplete profile; see $folder"
        }
        $errors = Select-String -LiteralPath (Join-Path $folder 'stdout.log'), (Join-Path $folder 'stderr.log') -Pattern 'ERROR:|FATAL:'
        if ($errors) { throw "Scene $name logged runtime errors; see $folder" }
        [pscustomobject]@{ Scene = $name; Frames = $report[0].frames; P95ms = $report[0].p95_ms; Screenshot = $picture }
    }
}
finally {
    foreach ($key in $fixtureKeys) { Remove-Item -LiteralPath "Env:\$key" -ErrorAction SilentlyContinue }
    foreach ($key in $saved.Keys) { Set-Item -LiteralPath "Env:\$key" -Value $saved[$key] }
    Write-Host "Check output: $runRoot"
}
