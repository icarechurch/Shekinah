# Hardware-efficient lyrics transitions

Shekinah keeps lyrics animation independent from background playback. The
audience output owns a background renderer and a transparent lyrics overlay.
The overlay is a child surface above `QVideoWidget`, so a lyric change does
not stop, restart, or reload the background `QMediaPlayer`.

## Rendering path

- `TransitionController` owns deterministic start, completion, cancellation,
  and superseding-generation state.
- `transition_frame` converts normalized progress into opacity, translation,
  and scale for the outgoing and incoming lyric layers.
- Audience lyric text is laid out once and rasterized into a reusable canonical
  `QImage`. Animation frames draw that image with a painter transform.
- Preview widgets retain the layout path and do not allocate a full audience
  raster layer, which avoids multiplying 1920x1080 caches across cue cards.
- Still backgrounds are decoded once per output request and reused through a
  bounded shared decoded-image cache. Output-held `QImage` data remains valid
  when the cache is purged.
- Video playback remains asynchronous through `QMediaPlayer`/`QVideoWidget`.
  Qt's platform backend is hardware-preferred with a software-fallback policy;
  actual backend selection must be verified on the target driver.

## Controls and degradation

View > Lyrics Transition selects None/Instant Cut, Fade, Crossfade, Slide Left,
Slide Right, Slide Up, Slide Down, Scale In, or Scale Out. Duration is bounded
to 0–2000 ms and persisted in `QSettings`. None remains the default for
backward compatibility.

View > Performance Mode selects Balanced or Low Resource. Low Resource is
explicit and observable: it uses a 24 FPS overlay schedule, a 640x360 operator
preview target, a 720p video target declaration, and a smaller shared still
cache budget. The lyric overlay keeps at most one incoming and one outgoing
layer while active and releases the outgoing layer on completion. It does not
silently change or disable the selected transition.

## Per-song and per-slide settings

The View setting is the global fallback. A song can store its own default in
the Song Reflow editor by selecting a transition and duration instead of
`Global default`. Each slide can independently override that song default in
the Inspector. Selecting `Song default` removes the slide override.

The effective precedence is:

1. slide override, when present;
2. song default, when present;
3. the global View setting.

This allows a song with 10–30 slides to have a distinct transition on every
slide without duplicating or restarting its background video. The first lyric
shown also uses the resolved transition, so the setting applies consistently
from the beginning of a presentation.

## Reliability behavior

Rapid slide changes supersede the current transition generation. The most
recent incoming lyrics become the next outgoing layer, and completed outgoing
layers are released immediately. Clearing the program cancels the animation
and releases both lyric layers. The background media load count is exposed in
diagnostics and is unchanged by lyric-only changes.

No minimum-spec acceptance claim is made until the actual Celeron N4000/UHD
600 benchmark procedure has been completed. See
[transition-benchmark.md](transition-benchmark.md).

The current repository's composition root exposes one Audience Output. The
`AudienceOutput` media component can be instantiated independently for
additional outputs, and immutable stills are shared safely between instances.
Video frame sharing across stage/stream outputs is not claimed yet because
those output surfaces and a shared Qt video-sink registry do not exist in the
current application; each output remains isolated rather than sharing unsafe
GPU resources.
