# Lyrics transition benchmark procedure

The workload matrix is [workload-matrix.json](../../tools/benchmarks/workload-matrix.json).
It uses a 1280x720 H.264/30 FPS source and a 350 ms transition duration. The
matrix is deliberately stored as configuration only; no video is copied into
the repository or generated during a build.

## Local policy benchmark

Build only the benchmark target with the normal UCRT64 environment. Use a
short duration while developing:

```powershell
$env:Path = "C:\msys64\ucrt64\bin;" + $env:Path
cmake --build --preset windows-ucrt64-debug --target shekinah_n4000_bench -- -j1
.
build\windows-ucrt64-debug\shekinah_n4000_bench.exe `
  --duration-seconds 5 `
  --json transition-policy.json `
  --summary transition-policy.txt
```

The executable measures the deterministic transition-policy loop and reports
median, p95, p99, maximum frame time, dropped-frame count, and bounded process
working set. It labels every result `synthetic_transition_policy_only` and
`not_hardware_validation`. It does not claim to decode H.264, measure GPU
utilization, or prove operator responsiveness.

## Celeron N4000 acceptance run

Run the release build on the actual Windows Celeron N4000/UHD 600 machine. Use
one existing local 720p H.264/30 FPS file; do not copy it into the repository.
Verify that the file is present and record its path, size, duration, codec,
display arrangement, Windows version, Qt build, and driver version.

For each matrix row:

1. Configure the requested transition and duration in View > Lyrics
   Transition.
2. Configure the requested output count and background. Keep the operator
   window responsive and record the selected Performance Mode.
3. Play the workload for the full duration. For the stress row, change lyrics
   at least once every five seconds and include rapid successive changes.
4. Capture process CPU, working set, private bytes, GPU utilization when the
   driver exposes it, and operator input latency at one-second intervals.
5. Export the application's overlay metrics and record dropped frames plus
   median, p95, and p99 frame times.

The two-hour row is an acceptance requirement, not a default developer test.
It should be started only when the machine is available for the full run. A
result is accepted only when the report identifies the actual N4000 hardware.
Development-machine results are useful for regressions but cannot substitute
for this run.

## Required report fields

Reports should include executable/build identity, hardware and driver, source
media identity, display count and dimensions, transition settings, duration,
CPU utilization, GPU utilization or `unavailable`, working set, private bytes,
median/p95/p99/max frame time, dropped frames, transition latency, operator
input latency, and memory growth from start to finish.

Missing measurements must be recorded as unavailable. Do not replace them with
constants, averages from another machine, or process working-set trimming.
