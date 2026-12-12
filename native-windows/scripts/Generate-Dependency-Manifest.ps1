param(
  [Parameter(Mandatory=$true)][string]$RuntimeDirectory,
  [Parameter(Mandatory=$true)][string]$OutputFile
)
$ErrorActionPreference = "Stop"
if (!(Test-Path $RuntimeDirectory)) { throw "Runtime directory not found: $RuntimeDirectory" }
$root = (Resolve-Path $RuntimeDirectory).Path
$items = Get-ChildItem -LiteralPath $root -Recurse -File | Where-Object {
  $_.Extension -ieq ".dll" -or $_.Name -ieq "yt-dlp.exe" -or $_.Name -ieq "deno.exe" -or $_.FullName -match "[\\/]plugins[\\/]"
} | Sort-Object FullName
$manifest = foreach ($item in $items) {
  $relative = $item.FullName.Substring($root.Length).TrimStart([IO.Path]::DirectorySeparatorChar)
  $version = $item.VersionInfo.FileVersion
  [pscustomobject]@{
    path = $relative.Replace([IO.Path]::DirectorySeparatorChar, [char]"/")
    bytes = $item.Length
    sha256 = (Get-FileHash -LiteralPath $item.FullName -Algorithm SHA256).Hash.ToLowerInvariant()
    fileVersion = $version
    product = $item.VersionInfo.ProductName
  }
}
$payload = [pscustomobject]@{
  generatedUtc = [DateTime]::UtcNow.ToString("o")
  runtimeDirectory = "Release"
  fileCount = @($manifest).Count
  files = @($manifest)
}
$payload | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath $OutputFile -Encoding utf8
Write-Host "Wrote dependency inventory for $(@($manifest).Count) files to $OutputFile"
