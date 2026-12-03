[CmdletBinding()]
param(
    [switch]$Run,

    [switch]$Tests,

    [ValidateRange(1, 4)]
    [int]$Jobs = 1,

    [string]$QtBin = "C:\msys64\ucrt64\bin"
)

$ErrorActionPreference = "Stop"
Set-StrictMode -Version Latest

$repositoryRoot = (Resolve-Path (Join-Path $PSScriptRoot "..\")).Path
$buildPreset = "windows-ucrt64-debug"
$buildDirectory = Join-Path $repositoryRoot "build\windows-ucrt64-debug"
$applicationPath = Join-Path $buildDirectory "shekinah_app.exe"
$cmakePath = Join-Path $QtBin "cmake.exe"
$ctestPath = Join-Path $QtBin "ctest.exe"

function Assert-File([string]$Path, [string]$Description) {
    if (-not (Test-Path -LiteralPath $Path -PathType Leaf)) {
        throw "$Description was not found: $Path"
    }
}

function Invoke-Native([string]$FilePath, [string[]]$Arguments) {
    & $FilePath @Arguments
    if ($LASTEXITCODE -ne 0) {
        throw "Command failed with exit code $LASTEXITCODE`: $FilePath $($Arguments -join ' ')"
    }
}

Assert-File $cmakePath "CMake"

$previousPath = $env:Path
$env:Path = "$QtBin;$previousPath"
try {
    Write-Host "Building $buildPreset with $Jobs job(s)..."
    Invoke-Native $cmakePath @(
        "--build",
        "--preset", $buildPreset,
        "--target", "shekinah_app",
        "--parallel", $Jobs
    )

    Assert-File $applicationPath "Debug application"

    if ($Tests) {
        Assert-File $ctestPath "CTest"
        Write-Host "Running the test suite with one job..."
        Invoke-Native $ctestPath @(
            "--test-dir", $buildDirectory,
            "--output-on-failure",
            "-j1"
        )
    }

    Write-Host ""
    Write-Host "Manual test executable: $applicationPath"
    Write-Host ""

    if ($Run) {
        Write-Host "Launching Shekinah. Close the app to return to PowerShell."
        & $applicationPath
        if ($LASTEXITCODE -ne 0) {
            throw "Shekinah exited with code $LASTEXITCODE."
        }
    }
} finally {
    $env:Path = $previousPath
}
