[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)][string]$SourcePluginDirectory,
    [Parameter(Mandatory = $true)][string]$DestinationPluginDirectory,
    [Parameter(Mandatory = $true)][string]$AllowlistFile,
    [Parameter(Mandatory = $true)][string]$ReportFile,
    [switch]$IncludeTestOnly
)
$ErrorActionPreference = "Stop"
Set-StrictMode -Version Latest
foreach ($requiredPath in @($SourcePluginDirectory, $AllowlistFile)) {
    if (-not (Test-Path -LiteralPath $requiredPath)) { throw "Required input path was not found: $requiredPath" }
}
if (-not (Test-Path -LiteralPath $SourcePluginDirectory -PathType Container)) { throw "Source plugin path must be a directory." }
if (-not (Test-Path -LiteralPath $AllowlistFile -PathType Leaf)) { throw "Allowlist path must be a file." }
$sourceRoot = (Resolve-Path -LiteralPath $SourcePluginDirectory).Path
$destinationRoot = [IO.Path]::GetFullPath($DestinationPluginDirectory)
$separator = [IO.Path]::DirectorySeparatorChar
$sourcePrefix = $sourceRoot.TrimEnd($separator, [IO.Path]::AltDirectorySeparatorChar) + $separator
$destinationPrefix = $destinationRoot.TrimEnd($separator, [IO.Path]::AltDirectorySeparatorChar) + $separator
if ($destinationRoot.Equals($sourceRoot, [StringComparison]::OrdinalIgnoreCase) -or
    $destinationRoot.StartsWith($sourcePrefix, [StringComparison]::OrdinalIgnoreCase) -or
    $sourceRoot.StartsWith($destinationPrefix, [StringComparison]::OrdinalIgnoreCase)) {
    throw "Destination must be separate from, and must not contain, the source plugin directory."
}
try { $allowlist = Get-Content -LiteralPath $AllowlistFile -Raw | ConvertFrom-Json -AsHashtable }
catch { throw "Could not parse VLC plugin allowlist JSON: $($_.Exception.Message)" }
if ($allowlist.schemaVersion -ne 1 -or $allowlist.vlcRuntimeVersion -ne "3.0.24") {
    throw "Unsupported allowlist schema or VLC runtime version."
}
function Get-PluginEntries {
    param([System.Collections.IDictionary]$Groups,[string]$Label)
    $entries = [System.Collections.Generic.List[string]]::new()
    foreach ($category in $Groups.Keys) {
        if ([string]$category -notmatch '^[A-Za-z0-9_-]+$') { throw "$Label contains an invalid category name: $category" }
        foreach ($fileName in @($Groups[$category])) {
            if ([string]$fileName -notmatch '^lib[A-Za-z0-9_-]+_plugin\.dll$') { throw "$Label contains an invalid plugin filename: $fileName" }
            $relative = ([string]$category).ToLowerInvariant() + "/" + ([string]$fileName).ToLowerInvariant()
            if ($entries.Contains($relative)) { throw "$Label contains a duplicate plugin entry: $relative" }
            $entries.Add($relative)
        }
    }
    return @($entries | Sort-Object)
}
$production = @(Get-PluginEntries -Groups $allowlist.productionPlugins -Label "productionPlugins")
$testOnly = @(Get-PluginEntries -Groups $allowlist.testOnlyPlugins -Label "testOnlyPlugins")
if ($production.Count -eq 0) { throw "Production plugin allowlist is empty." }
$selected = [System.Collections.Generic.List[string]]::new()
foreach ($entry in $production) { $selected.Add($entry) }
if ($IncludeTestOnly) { foreach ($entry in $testOnly) { $selected.Add($entry) } }
$sourceFiles = @(Get-ChildItem -LiteralPath $sourceRoot -Recurse -File -Filter "*.dll")
$sourceLookup = @{}
foreach ($file in $sourceFiles) {
    $relative = [IO.Path]::GetRelativePath($sourceRoot, $file.FullName).Replace("\", "/").ToLowerInvariant()
    if ($sourceLookup.ContainsKey($relative)) { throw "Source directory contains a case-insensitive path collision: $relative" }
    $sourceLookup[$relative] = $file
}
foreach ($entry in $selected) {
    if (-not $sourceLookup.ContainsKey($entry)) { throw "Allowlisted VLC plugin is missing from this runtime: $entry" }
}
if (Test-Path -LiteralPath $destinationRoot) { Remove-Item -LiteralPath $destinationRoot -Recurse -Force }
New-Item -ItemType Directory -Force -Path $destinationRoot | Out-Null
$stagedRecords = [System.Collections.Generic.List[object]]::new()
$totalBytes = [int64]0
foreach ($entry in $selected) {
    $sourceFile = $sourceLookup[$entry]
    $relativeParts = $entry.Split("/")
    $categoryDirectory = Join-Path $destinationRoot $relativeParts[0]
    New-Item -ItemType Directory -Force -Path $categoryDirectory | Out-Null
    $target = Join-Path $categoryDirectory $relativeParts[1]
    Copy-Item -LiteralPath $sourceFile.FullName -Destination $target -Force
    $staged = Get-Item -LiteralPath $target
    $hash = (Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash.ToLowerInvariant()
    $isTestOnly = $testOnly -contains $entry
    $role = if ($isTestOnly) { "ci-test-only" } else { "production-candidate" }
    $totalBytes += [int64]$staged.Length
    $stagedRecords.Add([pscustomobject]@{
        path = "vlc-plugins/" + $entry
        bytes = [int64]$staged.Length
        sha256 = $hash
        fileVersion = $staged.VersionInfo.FileVersion
        role = $role
    })
}
$actualFiles = @(Get-ChildItem -LiteralPath $destinationRoot -Recurse -File -Filter "*.dll")
if ($actualFiles.Count -ne $selected.Count) { throw "Staged plugin count mismatch: expected $($selected.Count), found $($actualFiles.Count)." }
$actualRelative = @($actualFiles | ForEach-Object {
    [IO.Path]::GetRelativePath($destinationRoot, $_.FullName).Replace("\", "/").ToLowerInvariant()
} | Sort-Object)
$expectedRelative = @($selected | Sort-Object)
if (Compare-Object -ReferenceObject $expectedRelative -DifferenceObject $actualRelative) { throw "Staged plugin files do not exactly match the selected allowlist." }
$reportDirectory = Split-Path -Parent $ReportFile
if (-not [string]::IsNullOrWhiteSpace($reportDirectory)) { New-Item -ItemType Directory -Force -Path $reportDirectory | Out-Null }
$sourceDllCount = $sourceFiles.Count
$payload = [pscustomobject]@{
    schemaVersion = 1
    generatedUtc = [DateTime]::UtcNow.ToString("o")
    vlcRuntimeVersion = "3.0.24"
    status = "engineering-candidate-not-legal-clearance"
    sourcePluginDllCount = $sourceDllCount
    productionCandidateCount = $production.Count
    testOnlyPluginCount = $testOnly.Count
    testOnlyIncluded = [bool]$IncludeTestOnly
    stagedPluginCount = $actualFiles.Count
    excludedPluginDllCount = $sourceDllCount - $actualFiles.Count
    stagedBytes = $totalBytes
    stagedMiB = [Math]::Round($totalBytes / 1MB, 2)
    allowlistSha256 = (Get-FileHash -LiteralPath $AllowlistFile -Algorithm SHA256).Hash.ToLowerInvariant()
    plugins = @($stagedRecords)
    limitations = @(
        "Engineering staging report only; not a legal redistribution approval.",
        "PE direct/delay-load imports do not enumerate every runtime LoadLibrary or COM dependency.",
        "The exact licence and source obligations for each included upstream component remain subject to legal review."
    )
}
$payload | ConvertTo-Json -Depth 8 | Set-Content -LiteralPath $ReportFile -Encoding utf8
Write-Host "VLC plugin staging verified: $($actualFiles.Count) DLLs, $([Math]::Round($totalBytes / 1MB, 2)) MiB."
Write-Host "Excluded $($sourceDllCount - $actualFiles.Count) of $sourceDllCount source plugin DLLs."
Write-Host "Candidate allowlist only; redistribution clearance is not granted."
