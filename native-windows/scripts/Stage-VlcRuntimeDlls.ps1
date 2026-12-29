[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)][string]$SourceRuntimeDirectory,
    [Parameter(Mandatory = $true)][string]$DestinationRuntimeDirectory,
    [Parameter(Mandatory = $true)][string]$AllowlistFile,
    [Parameter(Mandatory = $true)][string]$ReportFile
)
$ErrorActionPreference = "Stop"
Set-StrictMode -Version Latest
if (-not (Test-Path -LiteralPath $SourceRuntimeDirectory -PathType Container)) {
    throw "VLC source runtime directory was not found: $SourceRuntimeDirectory"
}
if (-not (Test-Path -LiteralPath $AllowlistFile -PathType Leaf)) {
    throw "VLC root runtime allowlist was not found: $AllowlistFile"
}
$sourceRoot = (Resolve-Path -LiteralPath $SourceRuntimeDirectory).Path
$destinationRoot = [IO.Path]::GetFullPath($DestinationRuntimeDirectory)
if (-not (Test-Path -LiteralPath $destinationRoot -PathType Container)) {
    New-Item -ItemType Directory -Force -Path $destinationRoot | Out-Null
}
try { $allowlist = Get-Content -LiteralPath $AllowlistFile -Raw | ConvertFrom-Json -AsHashtable }
catch { throw "Could not parse VLC root runtime allowlist: $($_.Exception.Message)" }
if ($allowlist.schemaVersion -ne 1 -or $allowlist.vlcRuntimeVersion -ne "3.0.24") {
    throw "Unsupported VLC root runtime allowlist schema/version."
}
$selected = @($allowlist.productionFiles)
if ($selected.Count -ne 4) { throw "Expected exactly four VLC root runtime files; found $($selected.Count)." }
$seen = @{}
$records = [System.Collections.Generic.List[object]]::new()
$totalBytes = [int64]0
foreach ($name in $selected) {
    if ([string]$name -notmatch '^[A-Za-z0-9_.-]+\.dll$') { throw "Invalid VLC root runtime filename: $name" }
    $key = ([string]$name).ToLowerInvariant()
    if ($seen.ContainsKey($key)) { throw "Duplicate VLC root runtime filename: $name" }
    $seen[$key] = $true
    $sourceFile = Join-Path $sourceRoot $name
    $destinationFile = Join-Path $destinationRoot $name
    $sourceKind = $null
    if (Test-Path -LiteralPath $sourceFile -PathType Leaf) {
        Copy-Item -LiteralPath $sourceFile -Destination $destinationFile -Force
        $sourceKind = "vlc-runtime"
    } elseif (Test-Path -LiteralPath $destinationFile -PathType Leaf) {
        # Qt's windeployqt already stages D3Dcompiler_47.dll and opengl32sw.dll.
        # Reuse those verified, application-local files rather than incorrectly
        # requiring them to exist in the VLC archive.
        $sourceKind = "predeployed-application-runtime"
    } else {
        throw "Allowlisted runtime DLL is missing from both the VLC source and predeployed application runtime: $name"
    }
    $file = Get-Item -LiteralPath $destinationFile
    $hash = (Get-FileHash -LiteralPath $destinationFile -Algorithm SHA256).Hash.ToLowerInvariant()
    $totalBytes += [int64]$file.Length
    $records.Add([pscustomobject]@{
        file = $name
        sourceKind = $sourceKind
        bytes = [int64]$file.Length
        sha256 = $hash
        fileVersion = $file.VersionInfo.FileVersion
    })
}
$excluded = @($allowlist.excludedFiles)
foreach ($name in $excluded) {
    if ([string]$name -notmatch '^[A-Za-z0-9_.-]+\.dll$') { throw "Invalid excluded VLC runtime filename: $name" }
    $destinationFile = Join-Path $destinationRoot $name
    if (Test-Path -LiteralPath $destinationFile -PathType Leaf) {
        Remove-Item -LiteralPath $destinationFile -Force
    }
}
$reportDirectory = Split-Path -Parent $ReportFile
if (-not [string]::IsNullOrWhiteSpace($reportDirectory)) { New-Item -ItemType Directory -Force -Path $reportDirectory | Out-Null }
$report = [pscustomobject]@{
    schemaVersion = 1
    generatedUtc = [DateTime]::UtcNow.ToString("o")
    vlcRuntimeVersion = "3.0.24"
    status = "engineering-candidate-not-legal-clearance"
    sourceDirectory = $sourceRoot
    stagedFileCount = $records.Count
    stagedBytes = $totalBytes
    stagedMiB = [Math]::Round($totalBytes / 1MB, 2)
    allowlistSha256 = (Get-FileHash -LiteralPath $AllowlistFile -Algorithm SHA256).Hash.ToLowerInvariant()
    files = @($records)
    excludedFiles = $excluded
    limitations = @(
        "This is a technical staging report, not legal redistribution approval.",
        "D3Dcompiler_47.dll and opengl32sw.dll may be supplied by Qt deployment and are recorded as predeployed application runtime files.",
        "Qt deployment, MSVC runtime, Deno and yt-dlp are separate application package components.",
        "Runtime LoadLibrary/COM dependencies still require separate review."
    )
}
$report | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath $ReportFile -Encoding utf8
Write-Host "VLC/application root runtime candidate verified: $($records.Count) DLLs, $([Math]::Round($totalBytes / 1MB, 2)) MiB."
Write-Host "Predeployed application runtime files reused: $(@($records | Where-Object sourceKind -eq 'predeployed-application-runtime').Count)."
