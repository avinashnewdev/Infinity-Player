param(
    [Parameter(Mandatory = $true)][string]$RuntimeDirectory,
    [Parameter(Mandatory = $true)][string]$OutputFile,
    [string]$DumpbinPath = ""
)

$ErrorActionPreference = "Stop"
Set-StrictMode -Version Latest

if (-not (Test-Path -LiteralPath $RuntimeDirectory -PathType Container)) {
    throw "Runtime directory not found: $RuntimeDirectory"
}
$runtimeRoot = (Resolve-Path -LiteralPath $RuntimeDirectory).Path
$pluginRoot = Join-Path $runtimeRoot "vlc-plugins"
if (-not (Test-Path -LiteralPath $pluginRoot -PathType Container)) {
    throw "VLC plugin directory not found: $pluginRoot"
}

function Resolve-DumpbinPath {
    param([string]$ExplicitPath)

    if (-not [string]::IsNullOrWhiteSpace($ExplicitPath)) {
        if (-not (Test-Path -LiteralPath $ExplicitPath -PathType Leaf)) {
            throw "Specified dumpbin.exe was not found: $ExplicitPath"
        }
        return (Resolve-Path -LiteralPath $ExplicitPath).Path
    }

    $programFilesX86 = [System.Environment]::GetFolderPath([System.Environment+SpecialFolder]::ProgramFilesX86)
    $vswhereCandidates = [System.Collections.Generic.List[string]]::new()
    foreach ($candidate in @(
        (Join-Path $programFilesX86 "Microsoft Visual Studio\Installer\vswhere.exe"),
        (Join-Path $env:ProgramFiles "Microsoft Visual Studio\Installer\vswhere.exe")
    )) {
        if (Test-Path -LiteralPath $candidate -PathType Leaf) {
            $vswhereCandidates.Add((Resolve-Path -LiteralPath $candidate).Path)
        }
    }

    if ($vswhereCandidates.Count -eq 0) {
        throw "vswhere.exe was not found; Visual Studio C++ tools are required for the PE import audit."
    }

    $installations = @(& $vswhereCandidates[0] -latest -products "*" -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath 2>$null)
    if ($LASTEXITCODE -ne 0 -or $installations.Count -eq 0) {
        throw "Could not locate a Visual Studio C++ Build Tools installation."
    }

    $vcToolsRoot = Join-Path ([string]$installations[0]) "VC\Tools\MSVC"
    if (-not (Test-Path -LiteralPath $vcToolsRoot -PathType Container)) {
        throw "Visual Studio MSVC tools directory was not found: $vcToolsRoot"
    }

    $toolDirectories = Get-ChildItem -LiteralPath $vcToolsRoot -Directory | Sort-Object Name -Descending
    foreach ($toolDirectory in $toolDirectories) {
        $candidate = Join-Path $toolDirectory.FullName "bin\Hostx64\x64\dumpbin.exe"
        if (Test-Path -LiteralPath $candidate -PathType Leaf) {
            return (Resolve-Path -LiteralPath $candidate).Path
        }
    }

    throw "dumpbin.exe was not found under the installed MSVC tool directories."
}

function Get-RelativePath {
    param([string]$Root, [string]$FullName)

    $relative = $FullName.Substring($Root.Length).TrimStart([IO.Path]::DirectorySeparatorChar, [IO.Path]::AltDirectorySeparatorChar)
    return $relative.Replace([IO.Path]::DirectorySeparatorChar, [char]"/").Replace([IO.Path]::AltDirectorySeparatorChar, [char]"/")
}

function Get-ImportedDllNames {
    param([string]$Dumpbin, [string]$BinaryPath)

    $output = @(& $Dumpbin /nologo /dependents $BinaryPath 2>&1)
    $exitCode = $LASTEXITCODE
    if ($exitCode -ne 0) {
        throw "dumpbin /DEPENDENTS failed for a runtime module (exit code $exitCode)."
    }

    $dependencies = [System.Collections.Generic.List[string]]::new()
    $readingDependencies = $false
    foreach ($line in $output) {
        $text = [string]$line
        if ($text -match "Image has the following dependencies:") {
            $readingDependencies = $true
            continue
        }
        if (-not $readingDependencies) {
            continue
        }

        $name = $text.Trim()
        if ([string]::IsNullOrWhiteSpace($name)) {
            if ($dependencies.Count -gt 0) {
                break
            }
            continue
        }
        if ($name -match "^[A-Za-z0-9_.+-]+\.dll$") {
            $normalized = $name.ToLowerInvariant()
            if (-not $dependencies.Contains($normalized)) {
                $dependencies.Add($normalized)
            }
        }
    }

    return @($dependencies | Sort-Object)
}

function Get-DelayLoadDllNames {
    param([string]$Dumpbin, [string]$BinaryPath)

    $output = @(& $Dumpbin /nologo /imports $BinaryPath 2>&1)
    $exitCode = $LASTEXITCODE
    if ($exitCode -ne 0) {
        throw "dumpbin /IMPORTS failed for a runtime module (exit code $exitCode)."
    }

    $dependencies = [System.Collections.Generic.List[string]]::new()
    $readingDelayImports = $false
    foreach ($line in $output) {
        $text = [string]$line
        if ($text -match "Section contains the following delay load imports:") {
            $readingDelayImports = $true
            continue
        }
        if ($text -match "Section contains the following imports:") {
            $readingDelayImports = $false
            continue
        }
        if (-not $readingDelayImports) {
            continue
        }

        $name = $text.Trim()
        if ($name -match "^[A-Za-z0-9_.+-]+\.dll$") {
            $normalized = $name.ToLowerInvariant()
            if (-not $dependencies.Contains($normalized)) {
                $dependencies.Add($normalized)
            }
        }
    }

    return @($dependencies | Sort-Object)
}

$dumpbin = Resolve-DumpbinPath -ExplicitPath $DumpbinPath
$stagedDllLookup = @{}
$stagedDlls = Get-ChildItem -LiteralPath $runtimeRoot -Recurse -File -Filter "*.dll"
foreach ($dll in $stagedDlls) {
    $key = $dll.Name.ToLowerInvariant()
    if (-not $stagedDllLookup.ContainsKey($key)) {
        $stagedDllLookup[$key] = [System.Collections.Generic.List[string]]::new()
    }
    $stagedDllLookup[$key].Add((Get-RelativePath -Root $runtimeRoot -FullName $dll.FullName))
}

function Resolve-Import {
    param([string]$DependencyName)

    $stagedPaths = @()
    if ($stagedDllLookup.ContainsKey($DependencyName)) {
        return [pscustomobject]@{
            name = $DependencyName
            resolution = "staged"
            stagedPaths = @($stagedDllLookup[$DependencyName] | Sort-Object)
        }
    }
    if ($DependencyName.StartsWith("api-ms-win-", [StringComparison]::OrdinalIgnoreCase) -or
        $DependencyName.StartsWith("ext-ms-win-", [StringComparison]::OrdinalIgnoreCase)) {
        return [pscustomobject]@{
            name = $DependencyName
            resolution = "windows-api-set"
            stagedPaths = @()
        }
    }

    $systemDllPath = Join-Path (Join-Path $env:WINDIR "System32") $DependencyName
    if (Test-Path -LiteralPath $systemDllPath -PathType Leaf) {
        return [pscustomobject]@{
            name = $DependencyName
            resolution = "windows-system"
            stagedPaths = @()
        }
    }

    return [pscustomobject]@{
        name = $DependencyName
        resolution = "unresolved"
        stagedPaths = @()
    }
}

$modules = [System.Collections.Generic.List[object]]::new()
$pluginDlls = @(Get-ChildItem -LiteralPath $pluginRoot -Recurse -File -Filter "*.dll" | Sort-Object FullName)
foreach ($file in $pluginDlls) {
    $imports = [System.Collections.Generic.List[object]]::new()
    foreach ($dependencyName in (Get-ImportedDllNames -Dumpbin $dumpbin -BinaryPath $file.FullName)) {
        $imports.Add((Resolve-Import -DependencyName $dependencyName))
    }
    $delayLoadImports = [System.Collections.Generic.List[object]]::new()
    foreach ($dependencyName in (Get-DelayLoadDllNames -Dumpbin $dumpbin -BinaryPath $file.FullName)) {
        $delayLoadImports.Add((Resolve-Import -DependencyName $dependencyName))
    }

    $modules.Add([pscustomobject]@{
        path = Get-RelativePath -Root $runtimeRoot -FullName $file.FullName
        moduleType = "vlc-plugin"
        bytes = $file.Length
        sha256 = (Get-FileHash -LiteralPath $file.FullName -Algorithm SHA256).Hash.ToLowerInvariant()
        fileVersion = $file.VersionInfo.FileVersion
        imports = @($imports)
        delayLoadImports = @($delayLoadImports)
    })
}

foreach ($coreName in @("libvlc.dll", "libvlccore.dll")) {
    $corePath = Join-Path $runtimeRoot $coreName
    if (Test-Path -LiteralPath $corePath -PathType Leaf) {
        $file = Get-Item -LiteralPath $corePath
        $imports = [System.Collections.Generic.List[object]]::new()
        foreach ($dependencyName in (Get-ImportedDllNames -Dumpbin $dumpbin -BinaryPath $file.FullName)) {
            $imports.Add((Resolve-Import -DependencyName $dependencyName))
        }
        $delayLoadImports = [System.Collections.Generic.List[object]]::new()
        foreach ($dependencyName in (Get-DelayLoadDllNames -Dumpbin $dumpbin -BinaryPath $file.FullName)) {
            $delayLoadImports.Add((Resolve-Import -DependencyName $dependencyName))
        }
        $modules.Add([pscustomobject]@{
            path = Get-RelativePath -Root $runtimeRoot -FullName $file.FullName
            moduleType = "vlc-core"
            bytes = $file.Length
            sha256 = (Get-FileHash -LiteralPath $file.FullName -Algorithm SHA256).Hash.ToLowerInvariant()
            fileVersion = $file.VersionInfo.FileVersion
            imports = @($imports)
            delayLoadImports = @($delayLoadImports)
        })
    }
}

if ($modules.Count -eq 0) {
    throw "No VLC plugin or core DLLs were found for the PE import audit."
}

$allImports = @($modules | ForEach-Object { $_.imports })
$allDelayLoadImports = @($modules | ForEach-Object { $_.delayLoadImports })
$summary = [pscustomobject]@{
    moduleCount = $modules.Count
    directImportCount = $allImports.Count
    stagedDependencyCount = @($allImports | Where-Object { $_.resolution -eq "staged" }).Count
    windowsSystemDependencyCount = @($allImports | Where-Object { $_.resolution -eq "windows-system" }).Count
    windowsApiSetDependencyCount = @($allImports | Where-Object { $_.resolution -eq "windows-api-set" }).Count
    unresolvedDependencyCount = @($allImports | Where-Object { $_.resolution -eq "unresolved" }).Count
    delayLoadImportCount = $allDelayLoadImports.Count
    delayLoadStagedDependencyCount = @($allDelayLoadImports | Where-Object { $_.resolution -eq "staged" }).Count
    delayLoadWindowsSystemDependencyCount = @($allDelayLoadImports | Where-Object { $_.resolution -eq "windows-system" }).Count
    delayLoadWindowsApiSetDependencyCount = @($allDelayLoadImports | Where-Object { $_.resolution -eq "windows-api-set" }).Count
    delayLoadUnresolvedDependencyCount = @($allDelayLoadImports | Where-Object { $_.resolution -eq "unresolved" }).Count
}

$payload = [pscustomobject]@{
    schemaVersion = 1
    generatedUtc = [DateTime]::UtcNow.ToString("o")
    runtimeDirectory = "Release"
    analysisTool = "Microsoft dumpbin /DEPENDENTS + /IMPORTS"
    scope = "PE direct and delay-load import tables for VLC plugin DLLs and libVLC core DLLs; runtime LoadLibrary dependencies are not fully represented."
    summary = $summary
    modules = @($modules)
}

$parent = Split-Path -Parent $OutputFile
if (-not [string]::IsNullOrWhiteSpace($parent)) {
    New-Item -ItemType Directory -Force -Path $parent | Out-Null
}
$payload | ConvertTo-Json -Depth 8 | Set-Content -LiteralPath $OutputFile -Encoding utf8

Write-Host "Wrote PE import dependency map for $($modules.Count) VLC modules to $OutputFile"
Write-Host "Direct imports: $($summary.directImportCount); delay-load imports: $($summary.delayLoadImportCount); unresolved direct imports: $($summary.unresolvedDependencyCount); unresolved delay-load imports: $($summary.delayLoadUnresolvedDependencyCount)"
