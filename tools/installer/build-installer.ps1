[CmdletBinding()]
param(
    [ValidateSet("Release")]
    [string]$Configuration = "Release",

    [ValidatePattern("^\d+\.\d+\.\d+$")]
    [string]$Version = "0.1.1",

    [string]$QtBin = "C:\msys64\ucrt64\bin",

    [string]$NsisPath = "C:\msys64\ucrt64\bin\makensis.exe",

    [string]$OutputDirectory
)

$ErrorActionPreference = "Stop"
Set-StrictMode -Version Latest

$repositoryRoot = (Resolve-Path (Join-Path $PSScriptRoot "../..")).Path
$buildPreset = "windows-ucrt64-release"
$buildDirectory = Join-Path $repositoryRoot "build\windows-ucrt64-release"
$applicationPath = Join-Path $buildDirectory "shekinah_app.exe"
$stagingRoot = Join-Path $repositoryRoot "build\installer"
$stagingDirectory = Join-Path $stagingRoot "shekinah-$Version-payload"
$installerDirectory = if ($OutputDirectory) {
    [IO.Path]::GetFullPath($OutputDirectory)
} else {
    Join-Path $repositoryRoot "out\installer"
}
$installerPath = Join-Path $installerDirectory "Shekinah-$Version-Setup.exe"
$installerDefinition = Join-Path $PSScriptRoot "Shekinah.nsi"
$licensePath = Join-Path $repositoryRoot "LICENSE"
$objdumpPath = Join-Path $QtBin "objdump.exe"
$windeployqtPath = Join-Path $QtBin "windeployqt.exe"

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

function Find-Executable([string]$PreferredPath, [string]$CommandName) {
    if (Test-Path -LiteralPath $PreferredPath -PathType Leaf) {
        return (Resolve-Path -LiteralPath $PreferredPath).Path
    }

    $command = Get-Command $CommandName -ErrorAction SilentlyContinue
    if ($command) {
        return $command.Source
    }

    throw "$CommandName was not found. Install it or pass an explicit path."
}

function Get-BinaryDependencies([string]$BinaryPath) {
    $lines = & $objdumpPath -p $BinaryPath 2>$null | Select-String "DLL Name:"
    foreach ($line in $lines) {
        $name = $line.Line -replace ".*DLL Name:\s*", ""
        if ($name) {
            $name.Trim()
        }
    }
}

function Resolve-StagedBinary([string]$Name) {
    $staged = Get-ChildItem -LiteralPath $stagingDirectory -Recurse -File -Filter $Name -ErrorAction SilentlyContinue |
        Select-Object -First 1
    if ($staged) {
        return $staged.FullName
    }

    $candidate = Join-Path $QtBin $Name
    if (Test-Path -LiteralPath $candidate -PathType Leaf) {
        return $candidate
    }

    return $null
}

function Assert-PayloadContainsNoProjectData {
    $databaseFiles = Get-ChildItem -LiteralPath $stagingDirectory -Recurse -File -Filter "shekinah.sqlite"
    if ($databaseFiles) {
        $paths = $databaseFiles.FullName -join ", "
        throw "The installer payload must not contain user project databases: $paths"
    }
}

Write-Host "Building $Configuration application..."
Invoke-Native "cmake" @("--build", "--preset", $buildPreset, "--target", "shekinah_app", "--parallel", "1")
Assert-File $applicationPath "Release application"
Assert-File $licensePath "Project license"

if (Test-Path -LiteralPath $stagingDirectory) {
    Remove-Item -LiteralPath $stagingDirectory -Recurse -Force
}
New-Item -ItemType Directory -Path $stagingDirectory -Force | Out-Null
New-Item -ItemType Directory -Path $installerDirectory -Force | Out-Null

$stagedApplicationPath = Join-Path $stagingDirectory "shekinah_app.exe"
Copy-Item -LiteralPath $applicationPath -Destination $stagedApplicationPath
Copy-Item -LiteralPath $licensePath -Destination (Join-Path $stagingDirectory "LICENSE.txt")

$windeployqtPath = Find-Executable $windeployqtPath "windeployqt.exe"
$objdumpPath = Find-Executable $objdumpPath "objdump.exe"
$nsisPathResolved = Find-Executable $NsisPath "makensis.exe"

Write-Host "Deploying Qt and Multimedia runtime..."
Invoke-Native $windeployqtPath @(
    "--release",
    "--compiler-runtime",
    "--no-translations",
    "--dir", $stagingDirectory,
    $stagedApplicationPath
)

Write-Host "Resolving non-Qt UCRT runtime dependencies..."
$pending = [Collections.Generic.Queue[string]]::new()
Get-ChildItem -LiteralPath $stagingDirectory -Recurse -File |
    Where-Object { $_.Extension -in ".exe", ".dll" } |
    ForEach-Object { $pending.Enqueue($_.FullName) }
$processed = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)

while ($pending.Count -gt 0) {
    $binary = $pending.Dequeue()
    if (-not $processed.Add($binary)) {
        continue
    }

    foreach ($dependencyName in Get-BinaryDependencies $binary) {
        $dependencyPath = Resolve-StagedBinary $dependencyName
        if (-not $dependencyPath) {
            continue
        }

        if (-not $dependencyPath.StartsWith($stagingDirectory, [StringComparison]::OrdinalIgnoreCase)) {
            $destination = Join-Path $stagingDirectory ([IO.Path]::GetFileName($dependencyPath))
            if (-not (Test-Path -LiteralPath $destination -PathType Leaf)) {
                Copy-Item -LiteralPath $dependencyPath -Destination $destination
            }
            $dependencyPath = $destination
        }

        $pending.Enqueue($dependencyPath)
    }
}

Assert-PayloadContainsNoProjectData

Write-Host "Creating NSIS installer..."
Push-Location $installerDirectory
try {
    Invoke-Native $nsisPathResolved @(
        "/DAPP_VERSION=$Version",
        "/DPAYLOAD_DIR=$stagingDirectory",
        "/DOUTPUT_FILE=$installerPath",
        $installerDefinition
    )
} finally {
    Pop-Location
}

Assert-File $installerPath "Generated installer"
$installerSizeMb = [Math]::Round((Get-Item -LiteralPath $installerPath).Length / 1MB, 2)
$payloadFileCount = (Get-ChildItem -LiteralPath $stagingDirectory -Recurse -File).Count
Write-Host "Installer created: $installerPath"
Write-Host "Payload files: $payloadFileCount"
Write-Host "Installer size: $installerSizeMb MB"
