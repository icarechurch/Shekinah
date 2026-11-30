# Rendering architecture audit and baseline

Date: 2026-11-30

## Current architecture

Shekinah is a single-process Qt 6 modular monolith. The media boundary owns
the audience output widget, slide renderer, image cache, video output, and
resource-pressure adapters. The UI composition root owns the operator window
and forwards live presentation state to the media boundary.

The current audience path is:

1. `LiveOutputCoordinator` updates live lyric text and selects either an image
   or loop-video background.
2. `AudienceOutput` paints clear/black states and a `SlideRenderer` in its
   `paintEvent`.
3. `SlideRenderer` delegates background painting to a `QImage` loaded through
   `QImageReader` and delegates lyric layout to `QTextLayout`.
4. `AudienceVideoOutput` owns one `QMediaPlayer` and one `QVideoWidget`.

Qt APIs currently used by the live path are `QWidget`, `QPainter`,
`QImageReader`, `QTextLayout`, `QMediaPlayer`, `QVideoWidget`, and Qt's
platform multimedia backend. No explicit render loop, transition controller,
video frame hub, or multi-output resource registry exists yet.

## Findings

- Text layout is cached after content changes, but the text is still drawn by
  `QTextLayout::draw` on every paint. This makes animation transforms more
  expensive than transforming a stable glyph layer.
- `AudienceOutput::load_slide_image` decodes an image for validation and the
  renderer decodes the same path again during its first paint. The decoded
  image is not shared.
- A `QVideoWidget` is a child surface above the parent widget. The existing
  path therefore does not provide a compositing surface for lyrics over video;
  a dedicated overlay is required.
- There is one `QMediaPlayer` per `AudienceOutput`. The application currently
  creates one audience output, so no duplicate outputs are present, but there
  is no reusable media-session contract for future stage/stream outputs.
- The existing N4000 executable is an application-policy smoke benchmark. Its
  `frame_time_p95_ms` is constant and it does not exercise a render loop or
  decode video. Its output must not be used as hardware acceptance evidence.
- Resource-pressure handling is already bounded for still-image cache and live
  media admission; transition and glyph resources are not yet bounded by a
  shared policy.

## Baseline evidence

The debug test suite passed 185/185 tests on the development machine when
launched with `C:\\msys64\\ucrt64\\bin` on `PATH`. Running CTest without that
runtime directory produced Windows error `0xc0000135`, an environment failure
rather than a product test result.

The pre-change `shekinah_n4000_bench.exe` reported:

```json
{
  "cpu_percent_p95": 100.0,
  "cpu_time_ms": 2.0,
  "cue_latency_p95_ms": 0.0024,
  "decode_path": "hardware-preflight-required",
  "frame_time_p95_ms": 33.3,
  "governor_transitions": 0,
  "peak_working_set_bytes": 5980160
}
```

These values describe the benchmark process and service-order loop only. No
minimum-spec compatibility claim is made. A later benchmark revision will
record real frame samples, process memory, CPU time, input latency, and media
workload identity.

## Incremental plan

The implementation keeps the existing QWidget/QPainter and Qt Multimedia
architecture. It adds deterministic transition policy first, then cached text
layers and compositing overlays, then bounded media/resource policy and
machine-readable workload measurement. A Qt rendering-architecture migration
is not justified by the current audit.
