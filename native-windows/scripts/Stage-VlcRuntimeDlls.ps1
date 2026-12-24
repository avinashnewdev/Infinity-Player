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
    if (-not (Test-Path -LiteralPath $sourceFile -PathType Leaf)) { throw "Allowlisted VLC runtime DLL is missing: $name" }
    $destinationFile = Join-Path $destinationRoot $name
    Copy-Item -LiteralPath $sourceFile -Destination $destinationFile -Force
    $file = Get-Item -LiteralPath $destinationFile
    $hash = (Get-FileHash -LiteralPath $destinationFile -Algorithm SHA256).Hash.ToLowerInvariant()
    $totalBytes += [int64]$file.Length
    $records.Add([pscustomobject]@{
        file = $name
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
        "Qt deployment, MSVC runtime, Deno and yt-dlp are separate application package components.",
        "Runtime LoadLibrary/COM dependencies still require separate review."
    )
}
$report | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath $ReportFile -Encoding utf8
Write-Host "VLC root runtime candidate staged: $($records.Count) DLLs, $([Math]::Round($totalBytes / 1MB, 2)) MiB."
