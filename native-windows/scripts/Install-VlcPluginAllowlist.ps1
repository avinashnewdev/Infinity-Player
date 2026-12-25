[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)][string]$RuntimeDirectory,
    [Parameter(Mandatory = $true)][string]$SourcePluginDirectory,
    [Parameter(Mandatory = $true)][string]$AllowlistPath
)
$ErrorActionPreference = "Stop"
Set-StrictMode -Version Latest
if (-not (Test-Path -LiteralPath $RuntimeDirectory -PathType Container)) { throw "Runtime directory was not found: $RuntimeDirectory" }
if (-not (Test-Path -LiteralPath $SourcePluginDirectory -PathType Container)) { throw "VLC source plugin directory was not found: $SourcePluginDirectory" }
if (-not (Test-Path -LiteralPath $AllowlistPath -PathType Leaf)) { throw "Plugin candidate allowlist was not found: $AllowlistPath" }
$runtimeRoot = (Resolve-Path -LiteralPath $RuntimeDirectory).Path
$sourceRoot = (Resolve-Path -LiteralPath $SourcePluginDirectory).Path
$allowlist = Get-Content -LiteralPath $AllowlistPath -Raw | ConvertFrom-Json
if ([int]$allowlist.schemaVersion -ne 1 -or [string]$allowlist.vlcVersion -ne "3.0.24") { throw "Unsupported VLC plugin allowlist schema or VLC version." }
if ([string]$allowlist.status -ne "CANDIDATE_NOT_APPROVED" -or [bool]$allowlist.releaseApproval) { throw "The candidate allowlist must remain explicitly unapproved for redistribution." }
if (@($allowlist.plugins).Count -eq 0) { throw "The VLC plugin candidate allowlist is empty." }
$destinationRoot = Join-Path $runtimeRoot "plugins"
if (Test-Path -LiteralPath $destinationRoot) {
    $existing = @(Get-ChildItem -LiteralPath $destinationRoot -Force -Recurse)
    if ($existing.Count -gt 0) { throw "Destination plugin folder is not empty; refusing to leave unapproved/stale DLLs: $destinationRoot" }
} else { New-Item -ItemType Directory -Path $destinationRoot -Force | Out-Null }
$seen = @{}
$records = [System.Collections.Generic.List[object]]::new()
foreach ($entry in @($allowlist.plugins)) {
    $category = [string]$entry.category
    $file = [string]$entry.file
    if ($category -notmatch '^[a-z0-9_]+$') { throw "Unsafe VLC plugin category in candidate allowlist: $category" }
    if ($file -notmatch '^lib[a-z0-9_-]+_plugin\.dll$') { throw "Unsafe VLC plugin filename in candidate allowlist: $file" }
    $relative = "plugins/$category/$file"
    $key = $relative.ToLowerInvariant()
    if ($seen.ContainsKey($key)) { throw "Duplicate VLC plugin entry in candidate allowlist: $relative" }
    $seen[$key] = $true
    $source = Join-Path (Join-Path $sourceRoot $category) $file
    if (-not (Test-Path -LiteralPath $source -PathType Leaf)) { throw "Required candidate plugin is missing from VLC 3.0.24: $relative" }
    $targetCategory = Join-Path $destinationRoot $category
    New-Item -ItemType Directory -Path $targetCategory -Force | Out-Null
    $target = Join-Path $targetCategory $file
    Copy-Item -LiteralPath $source -Destination $target -Force
    $copied = Get-Item -LiteralPath $target
    $records.Add([pscustomobject]@{
        path = $relative
        bytes = $copied.Length
        fileVersion = $copied.VersionInfo.FileVersion
        sha256 = (Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash.ToLowerInvariant()
        licenceStatus = "NOT_REVIEWED"
    })
}
$manifest = [ordered]@{
    schemaVersion = 1
    generatedUtc = [DateTime]::UtcNow.ToString("o")
    vlcVersion = [string]$allowlist.vlcVersion
    status = "CANDIDATE_NOT_APPROVED"
    releaseApproval = $false
    pluginCount = $records.Count
    excludedFromThisCandidate = "All source VLC plugins not named in VLC-PLUGIN-ALLOWLIST.json"
    reminder = "Technical CI candidate only. Per-file licence/source mapping and redistribution approval remain mandatory."
    plugins = @($records)
}
$manifestPath = Join-Path $runtimeRoot "VLC-PLUGIN-ALLOWLIST-MANIFEST.json"
$manifest | ConvertTo-Json -Depth 8 | Set-Content -LiteralPath $manifestPath -Encoding UTF8
Write-Host "Staged $($records.Count) VLC candidate plugins from VLC 3.0.24."
Write-Host "Candidate manifest: $manifestPath"
Write-Warning "This candidate allowlist is not legal clearance and must not be redistributed."
