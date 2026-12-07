# Manual presentation keybind test

Use this checklist to verify the operator keyboard controls against a live Song
or Sermon presentation.

## Build and launch

From the repository root in PowerShell, the simplest path is:

```powershell
.\tools\build-manual-test.ps1 -Run
```

To run the automated tests before launching the app:

```powershell
.\tools\build-manual-test.ps1 -Tests -Run
```

If the helper is unavailable, build and launch directly:

```powershell
$qtBin = "C:\msys64\ucrt64\bin"
$env:Path = "$qtBin;$env:Path"
& "$qtBin\cmake.exe" --build --preset windows-ucrt64-debug --target shekinah_app --parallel 1
& ".\build\windows-ucrt64-debug\shekinah_app.exe"
```

## Prepare the presentation

1. Open or create a project.
2. Add a Song or Sermon with at least three slides.
3. If possible, use a Song with visible text and a background image/video.
4. Add it to the service order and select its first cue.
5. Click the first cue to take it live.
6. Open **Show Audience Output** and keep the operator window focused when testing keys.

## Test navigation

| Key | Expected result |
| --- | --- |
| `Right Arrow`, `Down Arrow`, `Page Down`, or `Space` | Advances to the next slide. |
| `Left Arrow`, `Up Arrow`, or `Page Up` | Returns to the previous slide. |
| At the first slide | Previous does nothing. |
| At the last slide | Next does nothing. |

## Test output layers

Start from a fresh live slide before each independent test.

| Key | Expected result |
| --- | --- |
| `Esc` | Clears the background/image/video layer, while the live text remains visible. |
| `F2` | Clears the text layer, while the background/image/video remains visible. |
| `F1` | Blackouts the Audience Output. |

Also verify the sequence behavior:

1. Take a slide live.
2. Press `F2`; text disappears but the background remains.
3. Press `Esc`; the background also disappears, and text stays cleared.
4. Advance to another slide; both background and text appear again.
5. Take a slide live, press `Esc`, then advance; the new slide restores both layers.

The existing `B` key remains an alias for blackout.
