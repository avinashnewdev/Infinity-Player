#Requires -Version 7.0
[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)]
    [string]$ReferenceDirectory,

    [Parameter(Mandatory = $true)]
    [string]$NativeDirectory,

    [string]$OutputDirectory = "",

    # Optional gate. Omit/leave negative to collect raw metrics without pass/fail thresholding.
    [double]$MaxChangedPixelPercent = -1
)

$ErrorActionPreference = "Stop"

if (-not $IsWindows) {
    throw "This screenshot comparison helper requires Windows PowerShell 7+ and System.Drawing."
}

$referenceRoot = (Resolve-Path -LiteralPath $ReferenceDirectory).Path.TrimEnd('\')
$nativeRoot = (Resolve-Path -LiteralPath $NativeDirectory).Path.TrimEnd('\')

if ([string]::IsNullOrWhiteSpace($OutputDirectory)) {
    $OutputDirectory = Join-Path $PWD "parity-report"
}
$OutputDirectory = [System.IO.Path]::GetFullPath($OutputDirectory)
$diffRoot = Join-Path $OutputDirectory "diff"
New-Item -ItemType Directory -Path $diffRoot -Force | Out-Null

Add-Type -AssemblyName System.Drawing

if (-not ("InfinityPlayerParity.PixelComparer" -as [type])) {
    Add-Type -Language CSharp -TypeDefinition @"
using System;
using System.Drawing;
using System.Drawing.Imaging;
using System.Runtime.InteropServices;

namespace InfinityPlayerParity
{
    public sealed class PixelResult
    {
        public string Status { get; set; }
        public int Width { get; set; }
        public int Height { get; set; }
        public long PixelCount { get; set; }
        public long ChangedPixelCount { get; set; }
        public double ChangedPixelPercent { get; set; }
        public double MeanAbsoluteRgbError { get; set; }
    }

    public static class PixelComparer
    {
        public static PixelResult Compare(string referencePath, string nativePath, string diffPath)
        {
            using (var referenceSource = new Bitmap(referencePath))
            using (var nativeSource = new Bitmap(nativePath))
            {
                if (referenceSource.Width != nativeSource.Width ||
                    referenceSource.Height != nativeSource.Height)
                {
                    return new PixelResult {
                        Status = "size-mismatch",
                        Width = referenceSource.Width,
                        Height = referenceSource.Height
                    };
                }

                int width = referenceSource.Width;
                int height = referenceSource.Height;
                var rect = new Rectangle(0, 0, width, height);

                using (var reference = new Bitmap(width, height, PixelFormat.Format32bppArgb))
                using (var native = new Bitmap(width, height, PixelFormat.Format32bppArgb))
                using (var difference = new Bitmap(width, height, PixelFormat.Format32bppArgb))
                {
                    using (var graphics = Graphics.FromImage(reference))
                    {
                        graphics.CompositingMode = System.Drawing.Drawing2D.CompositingMode.SourceCopy;
                        graphics.DrawImage(referenceSource, rect, rect, GraphicsUnit.Pixel);
                    }
                    using (var graphics = Graphics.FromImage(native))
                    {
                        graphics.CompositingMode = System.Drawing.Drawing2D.CompositingMode.SourceCopy;
                        graphics.DrawImage(nativeSource, rect, rect, GraphicsUnit.Pixel);
                    }

                    BitmapData referenceData = null;
                    BitmapData nativeData = null;
                    BitmapData differenceData = null;
                    long changedPixels = 0;
                    long rgbError = 0;
                    int rowBytes = checked(width * 4);

                    try
                    {
                        referenceData = reference.LockBits(rect, ImageLockMode.ReadOnly, PixelFormat.Format32bppArgb);
                        nativeData = native.LockBits(rect, ImageLockMode.ReadOnly, PixelFormat.Format32bppArgb);
                        differenceData = difference.LockBits(rect, ImageLockMode.WriteOnly, PixelFormat.Format32bppArgb);

                        byte[] referenceRow = new byte[rowBytes];
                        byte[] nativeRow = new byte[rowBytes];
                        byte[] differenceRow = new byte[rowBytes];

                        for (int y = 0; y < height; y++)
                        {
                            Marshal.Copy(IntPtr.Add(referenceData.Scan0, y * referenceData.Stride), referenceRow, 0, rowBytes);
                            Marshal.Copy(IntPtr.Add(nativeData.Scan0, y * nativeData.Stride), nativeRow, 0, rowBytes);

                            for (int x = 0; x < width; x++)
                            {
                                int i = x * 4;
                                int db = Math.Abs(referenceRow[i] - nativeRow[i]);
                                int dg = Math.Abs(referenceRow[i + 1] - nativeRow[i + 1]);
                                int dr = Math.Abs(referenceRow[i + 2] - nativeRow[i + 2]);
                                int da = Math.Abs(referenceRow[i + 3] - nativeRow[i + 3]);

                                if ((db | dg | dr | da) != 0)
                                    changedPixels++;

                                rgbError += db + dg + dr;
                                differenceRow[i] = (byte)db;
                                differenceRow[i + 1] = (byte)dg;
                                differenceRow[i + 2] = (byte)dr;
                                differenceRow[i + 3] = 255;
                            }

                            Marshal.Copy(differenceRow, 0, IntPtr.Add(differenceData.Scan0, y * differenceData.Stride), rowBytes);
                        }
                    }
                    finally
                    {
                        if (differenceData != null) difference.UnlockBits(differenceData);
                        if (nativeData != null) native.UnlockBits(nativeData);
                        if (referenceData != null) reference.UnlockBits(referenceData);
                    }

                    difference.Save(diffPath, ImageFormat.Png);

                    long pixels = (long)width * height;
                    return new PixelResult {
                        Status = "measured",
                        Width = width,
                        Height = height,
                        PixelCount = pixels,
                        ChangedPixelCount = changedPixels,
                        ChangedPixelPercent = pixels == 0 ? 0 : (double)changedPixels * 100.0 / pixels,
                        MeanAbsoluteRgbError = pixels == 0 ? 0 : (double)rgbError / (pixels * 3.0)
                    };
                }
            }
        }
    }
}
"@ | Out-Null
}

$referenceFiles = @(Get-ChildItem -LiteralPath $referenceRoot -Filter "*.png" -File -Recurse)
$nativeFiles = @(Get-ChildItem -LiteralPath $nativeRoot -Filter "*.png" -File -Recurse)

$nativeByRelativePath = @{}
foreach ($file in $nativeFiles) {
    $relative = $file.FullName.Substring($nativeRoot.Length).TrimStart([char[]]@('\', '/'))
    $nativeByRelativePath[$relative] = $file
}

$results = [System.Collections.Generic.List[object]]::new()
$matched = 0

foreach ($referenceFile in $referenceFiles) {
    $relative = $referenceFile.FullName.Substring($referenceRoot.Length).TrimStart([char[]]@('\', '/'))
    $nativeFile = $nativeByRelativePath[$relative]

    if ($null -eq $nativeFile) {
        $results.Add([pscustomobject]@{
            file = $relative
            status = "missing-native"
            width = $null
            height = $null
            pixelCount = $null
            changedPixelCount = $null
            changedPixelPercent = $null
            meanAbsoluteRgbError = $null
            diffImage = $null
        })
        continue
    }

    $matched++
    $diffPath = Join-Path $diffRoot $relative
    $diffParent = Split-Path -Parent $diffPath
    New-Item -ItemType Directory -Path $diffParent -Force | Out-Null

    $pixelResult = [InfinityPlayerParity.PixelComparer]::Compare(
        $referenceFile.FullName,
        $nativeFile.FullName,
        $diffPath
    )

    $status = $pixelResult.Status
    if ($status -eq "measured" -and $MaxChangedPixelPercent -ge 0) {
        $status = if ($pixelResult.ChangedPixelPercent -le $MaxChangedPixelPercent) {
            "within-threshold"
        } else {
            "over-threshold"
        }
    }

    $results.Add([pscustomobject]@{
        file = $relative
        status = $status
        width = $pixelResult.Width
        height = $pixelResult.Height
        pixelCount = $pixelResult.PixelCount
        changedPixelCount = $pixelResult.ChangedPixelCount
        changedPixelPercent = [Math]::Round($pixelResult.ChangedPixelPercent, 5)
        meanAbsoluteRgbError = [Math]::Round($pixelResult.MeanAbsoluteRgbError, 5)
        diffImage = if ($pixelResult.Status -eq "size-mismatch") { $null } else { $diffPath }
    })
}

$referenceRelatives = @(
    $referenceFiles | ForEach-Object {
        $_.FullName.Substring($referenceRoot.Length).TrimStart([char[]]@('\', '/'))
    }
)
$nativeOnly = @(
    $nativeFiles | Where-Object {
        $relative = $_.FullName.Substring($nativeRoot.Length).TrimStart([char[]]@('\', '/'))
        $relative -notin $referenceRelatives
    } | ForEach-Object {
        $_.FullName.Substring($nativeRoot.Length).TrimStart([char[]]@('\', '/'))
    }
)

$missingNative = @($results | Where-Object status -eq "missing-native").Count
$sizeMismatch = @($results | Where-Object status -eq "size-mismatch").Count
$overThreshold = @($results | Where-Object status -eq "over-threshold").Count
$exact = @($results | Where-Object {
    $_.status -in @("measured", "within-threshold") -and $_.changedPixelCount -eq 0
}).Count

$report = [pscustomobject]@{
    schemaVersion = 1
    createdUtc = [DateTime]::UtcNow.ToString("o")
    referenceDirectory = $referenceRoot
    nativeDirectory = $nativeRoot
    comparison = "Exact RGBA changed-pixel count plus mean absolute RGB channel error; no scaling or registration is performed."
    thresholdPercent = if ($MaxChangedPixelPercent -ge 0) { $MaxChangedPixelPercent } else { $null }
    summary = [pscustomobject]@{
        referencePngCount = $referenceFiles.Count
        nativePngCount = $nativeFiles.Count
        matchedPairs = $matched
        exactPixelPairs = $exact
        missingNative = $missingNative
        nativeOnly = $nativeOnly.Count
        dimensionMismatches = $sizeMismatch
        overThreshold = $overThreshold
    }
    nativeOnlyFiles = $nativeOnly
    results = @($results)
}

$reportPath = Join-Path $OutputDirectory "pixel-comparison-report.json"
$report | ConvertTo-Json -Depth 8 | Set-Content -LiteralPath $reportPath -Encoding UTF8
$results | Export-Csv -LiteralPath (Join-Path $OutputDirectory "pixel-comparison-report.csv") -NoTypeInformation -Encoding UTF8

Write-Host ""
Write-Host "Reference PNGs: $($referenceFiles.Count) | Native PNGs: $($nativeFiles.Count) | Matched: $matched"
Write-Host "Exact pairs: $exact | Missing native: $missingNative | Native-only: $($nativeOnly.Count) | Size mismatches: $sizeMismatch"
Write-Host "JSON report: $reportPath"
Write-Host "Diff images: $diffRoot"
Write-Host "Raw pixel differences include font antialiasing and rendering differences; use the diff images and human review before changing UI code."

if ($matched -eq 0 -or $missingNative -gt 0 -or $nativeOnly.Count -gt 0 -or $sizeMismatch -gt 0) {
    exit 1
}
if ($MaxChangedPixelPercent -ge 0 -and $overThreshold -gt 0) {
    exit 2
}
exit 0
