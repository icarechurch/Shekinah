# Shekinah development

## Windows UCRT64 setup

Install MSYS2, then run from PowerShell:

```powershell
& C:\msys64\usr\bin\bash.exe -lc 'pacman -Syu --noconfirm'
& C:\msys64\usr\bin\bash.exe -lc 'pacman -S --needed --noconfirm mingw-w64-ucrt-x86_64-qt6-base mingw-w64-ucrt-x86_64-qt6-multimedia mingw-w64-ucrt-x86_64-qt6-multimedia-widgets mingw-w64-ucrt-x86_64-sqlite3 mingw-w64-ucrt-x86_64-catch mingw-w64-ucrt-x86_64-nlohmann-json'
```

The repository presets use `C:/msys64/ucrt64/bin/g++.exe` and `C:/msys64/ucrt64` as the Qt/package prefix.

## First-release Windows installer

The repository includes a reproducible NSIS packaging script for the first release. It packages the release executable with the Qt, Qt Multimedia/FFmpeg, SQLite, and UCRT runtime closure used by the current MSYS2 UCRT64 build:

```powershell
.\tools\installer\build-installer.ps1
```

The default tool locations are `C:\msys64\ucrt64\bin\windeployqt.exe` and `C:\msys64\ucrt64\bin\makensis.exe`. Override them when the toolchain is installed elsewhere:

```powershell
.\tools\installer\build-installer.ps1 `
  -QtBin "D:\msys64\ucrt64\bin" `
  -NsisPath "D:\msys64\ucrt64\bin\makensis.exe"
```

The generated per-user installer is written to `out/installer/Shekinah-0.1.0-Setup.exe`. It installs binaries under `%LOCALAPPDATA%\Programs\Shekinah`, creates a Start Menu shortcut, registers an uninstall entry for the current user, and does not require elevation. The application keeps its default project database and imported media under `%LOCALAPPDATA%\Shekinah`, outside the install directory. Reinstalling, updating, or uninstalling the application therefore leaves project contents in place.

## Build and test

```powershell
cmake --preset windows-ucrt64-debug
cmake --build --preset windows-ucrt64-debug
ctest --test-dir build/windows-ucrt64-debug --output-on-failure
```

Use the release preset for performance checks:

```powershell
cmake --preset windows-ucrt64-release
cmake --build --preset windows-ucrt64-release
ctest --test-dir build/windows-ucrt64-release --output-on-failure
```

CTest labels are `smoke`, `support`, `domain`, `storage`, `application`, `media`, `ui`, `e2e`, and `performance`. Targeted checks are useful during development, but the full unfiltered command is the completion gate.

The test executables can be built without the application or benchmark targets:

```powershell
cmake --build --preset windows-ucrt64-debug --target shekinah_all_tests
```

CI keeps application builds, test execution, the transition benchmark, and source-quality checks in separate GitHub Actions workflows. This lets the test workflow report independently when an application-only build fails.

## Low-end verification

The minimum target is an Intel Celeron N4000-class machine with UHD 600 graphics. The runtime keeps still-image decode bounded to 1920×1080, permits one active loop video, samples the process working set every second, and stops admitting new live video at 270,000,000 bytes. The hard performance gate is 300,000,000 bytes.

Run the end-to-end and performance lanes directly when tuning a low-end build:

```powershell
ctest --test-dir build/windows-ucrt64-debug -L e2e --output-on-failure
ctest --test-dir build/windows-ucrt64-debug -L performance --output-on-failure
.\build\windows-ucrt64-debug\shekinah_n4000_bench.exe --json shekinah-n4000.json
```

The benchmark executable reports bounded synthetic transition-policy timings. It does not establish N4000 compatibility or measure H.264/GPU performance. Follow [the transition benchmark procedure](performance/transition-benchmark.md) for the actual target-device run; missing measurements must remain unavailable rather than being fabricated.
