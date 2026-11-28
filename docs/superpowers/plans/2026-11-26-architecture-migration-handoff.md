# Shekinah architecture migration handoff

This file is the durable continuation context for the full Shekinah
architecture migration. A new coding session must read this file and
`2026-11-26-architecture-migration-roadmap.md` before changing code.

## User directive

Execute the entire agreed refactor plan across the application. Do not stop at
the first few commits or merely produce another plan. Work in bounded,
coherent, test-passing commits until the feasible migration work is complete.

The rough 350–400 commit figure is a capacity estimate, not a quota. Commits
must represent real, reviewable architectural slices; never manufacture empty
or meaningless commits.

## Non-negotiable constraints

- Preserve all current UI/UX, including the committed Gemini-assisted UI
  improvements. Do not change layouts, colors, labels, focus behavior,
  keyboard behavior, drag/drop behavior, responsive behavior, or interaction
  semantics as part of architecture work.
- Keep the application a single-process native modular monolith. Use
  microservice-style ownership, contracts, and feature boundaries inside the
  process; do not split into runtime services.
- The 500-LOC target is a strong heuristic and hotspot report only. It is never
  a CI pass/fail rule.
- Typical-use working set target is 100 MB. Regular workflows must remain under
  300,000,000 bytes in tests; exceptional workloads may exceed that benchmark
  when unavoidable and must degrade gracefully.
- The exploratory whole-application 10 MB memory and 3% CPU goals are not
  promises. N4000 claims require later measurement on the Fujitsu Q5010
  (Celeron N4000, 4 GB RAM, 128 GB storage).
- Treat the current application and tests as the behavioral baseline. The new
  benchmark is deferred until the architecture work is sufficiently stable.
- Every commit must compile and pass its applicable tests. Do not weaken,
  skip, focus, or delete tests. Use TDD for new behavior and verify before
  claiming success.
- Do not use MeatLens-style architecture or assume C++ native expertise. Keep
  the migration incremental and explain ownership, lifetime, dependencies,
  threading, errors, invariants, and tests at each seam.

## Architecture decisions

The target is a strict feature-owned modular monolith:

```text
domain <- application <- storage
   ^          ^             ^
   |          |             |
   +-------- media ---------+
                ^
                |
                ui (composition root and feature adapters)
```

The enforced rules are documented in
`docs/architecture/architecture-boundaries.md` and implemented by
`cmake/ArchitecturePolicy.cmake`. The `shekinah_hotspots` target reports files
over 500 LOC without failing the build.

## Repository state at handoff

- Branch: `master`
- Latest implementation commit: `a844ae2 refactor: group window resource services`
- Worktree is clean at this handoff.
- The user confirmed that the previously accumulated migration history through
  `b7bd33d` was pushed before the current sprint. The migration commits after
  that push are local and should remain unpushed unless the user explicitly
  asks for a push.
- Do not reset, rebase, force-push, or discard user changes.

## Completed migration commits

1. `dc6d7d2 docs: define architecture migration roadmap`
2. `e6e5dae refactor: centralize song background resolution`
3. `e941393 refactor: centralize project session ownership`
4. `638bec3 refactor: extract cue presentation model`
5. `a9235d1 refactor: extract service order presentation`
6. `96d0d83 refactor: extract live slide presentation`
7. `7ee8d7c build: enforce architecture boundaries and report hotspots`
8. `3b2019e refactor: centralize sqlite support primitives`
9. `8d70603 refactor: isolate song persistence`

The first six commits extracted application/session/presentation seams while
preserving the UI. `7ee8d7c` added strict source-boundary checks and advisory
hotspot reporting. `3b2019e` moved SQLite statement/binding primitives into
`src/storage/sqlite/internal/sqlite_support.hpp`. The persistence migration now
also has typed Song, Sermon, Asset, Service Order, and archive adapters behind
the compatibility facade. Asset path resolution, importer ownership, and the
window resource-pressure ownership are behind focused boundaries. The UI no longer
reaches `ProjectStore` or constructs storage importers directly, and
`ProjectSession` exposes typed repositories/import services instead of its
legacy store/repository accessors. Audience output no longer retains a
redundant decoded slide buffer in addition to the renderer's bounded image;
the existing loaded/cleared state contract is unchanged.

Since the previous handoff, the media and window seams were tightened further:

- `5a2810c` isolates slide background rendering from text rendering.
- `e0e99c6` isolates canonical text fitting and transformed text painting.
- `acc5643` isolates the audience video-player/widget lifecycle.
- `7c15037` centralizes default service-order identity and mutations behind a
  window-owned coordinator.
- `f94956b`, `c5d39ee`, and `4fac711` centralize aggregate persistence and
  presentation-registry refreshes across background, insertion, deletion,
  duplication, import, and editor flows.
- `27ea277` isolates the Library catalog projection.
- `85dbc77` isolates cue presentation loading and asset-path resolution.
- `0ed2083` isolates service-order view projection and removes the raw-repository
  view-builder seam.
- `3c79ae6` isolates live-media resolution behind the project session.
- `c5b33e2` repairs explicit `Result` wrapping in the cue presentation
  coordinator after the typed result boundary was tightened.
- `93c7161` isolates live-output presentation, including the existing image,
  video, missing-asset, and memory-admission branches.
- `89e5849` makes `ProjectSession` compose independent typed repository
  adapters instead of using the aggregate compatibility facade at runtime.
- `acb99cb` isolates Song and Sermon asset-slide insertion, including asset
  lookup, domain mutation, persistence, and returned slide-count projection.
- `7f62370` isolates Song asset background assignment, forward-range assignment,
  removal, and exact single-slide background persistence behind a typed
  coordinator.
- `76d8253` isolates Song and Sermon slide deletion and duplication, including
  cue lookup, minimum-slide protection, existing `*-copy-N` ID generation, and
  persistence. The window retains live-cue clearing and refresh policy.
- `eabfbf2` isolates slide inspection projection and Song-slide persistence,
  while the window retains Inspector widget invocation and refresh behavior.
- `67b737a` isolates asset importing and removes the raw AssetImporter accessor
  from the main-window header.
- `98c7e91` isolates reusable Sermon importing and removes the raw
  SermonDeckImporter accessor from the main-window header.
- `5a6047a` isolates reusable Song editing load/save policy, including Reflow
  loading, cue-ID preservation, background preservation, and appended-slide ID
  generation.
- `a874427` isolates reusable Song file importing, including binary file
  reading, text parsing, allocated-ID assignment, cue-ID normalization, and
  persistence through the existing content-persistence boundary.
- `c31f003` extends that boundary to the interactive Song text-import flow:
  file preparation and save policy now stay in the coordinator while the
  window retains file-dialog and Reflow-editor presentation behavior.
- `a0d8f0b` isolates Sermon editing policy, including stored-deck loading,
  asset-path projection, replacement-media importing, slide-ID rebuilding,
  and persistence. The window retains editor lifecycle and refresh behavior.
- `d93e6f3` isolates shared Song/Sermon ID allocation and project-open reset
  policy, preserving the existing collision loop and generated-ID behavior.
- `7cfd7c2` isolates asset listing, loading, and filename projection behind an
  AssetCatalogCoordinator reused by the Library projection, background chooser,
  and cue asset-label inspection flow.
- `fe5ab05` isolates service-order refresh preparation, including presentation
  reset, session readiness, default-order loading, reusable-content view
  projection, and the first-row selection decision. The window retains the
  existing widget clearing, selection, cue/status refresh, and interaction
  behavior.
- `0f0f5ac` isolates cue refresh readiness, presentation loading, cue-view
  projection, and the existing empty-selection versus load-failure title
  semantics. The window retains widget mutation and the established UI
  behavior.
- `a07097a` isolates program-state projection for service-order live-content
  highlighting and selected-cue highlighting. The window retains all widget,
  Audience Output, and live-media presentation mutations.
- `2d8fc61` moves generated Song/Sermon content-ID reset into the project
  lifecycle coordinator, after session open and default-order initialization
  succeed. The window retains the existing library and service-order refresh
  behavior.
- `c8e5c0f` isolates window resource-pressure ownership behind a
  `WindowResourceCoordinator`. The coordinator composes the existing resource
  governor and window resource pools, while the window retains the one-second
  sampling timer, Program Status projection, live-media admission behavior,
  and Library purge callback semantics. The focused coordinator test covers
  purge, rejection, and recovery transitions.
- `6f32e20` removes the redundant `ShekinahWindow::songs()`, `sermons()`, and
  `assets()` forwarding facade and its unused storage forward declarations.
  Song creation and text-import flows now depend directly on the existing
  `ProjectSession` boundary; behavior, editor lifecycle, and persistence are
  unchanged.
- `ba71a5c` moves asset and Sermon import operations behind typed
  `ProjectSession` methods. Raw `AssetImporter*` and `SermonDeckImporter*`
  accessors are no longer part of the session contract; the UI coordinators
  retain their feature-facing APIs while storage owns the open-session error
  policy and importer lifetime.
- `9b6fff3` isolates operator presentation commands behind a
  `PresentationControlCoordinator`. Selection, take-live, previous/next,
  clear, and blackout now share one command boundary across widget bindings
  and the Presentation menu. The window retains refresh/status policy,
  inspection, background selection, and all existing UI behavior.
- `3d7068a` adds typed asset listing, loading, and path-resolution operations
  to `ProjectSession` and moves `AssetCatalogCoordinator` off the raw asset
  repository pointer. The session now owns the open-project error policy for
  this feature boundary; the Library and asset-label flows retain their
  existing projections and behavior.
- `8d9d9a5` routes the remaining UI asset consumers through the typed session
  boundary: cue presentation, live media, slide insertion, Sermon authoring,
  and Song asset mutation no longer include or dereference `AssetRepository`.
  The production UI layer now has no raw asset-repository references.
- `6b9d657` adds typed Song and Sermon load operations to `ProjectSession` and
  migrates `CuePresentationCoordinator` to those operations. Cue loading now
  depends on a session-owned content boundary instead of raw repository
  pointers; the existing cue projections and failure behavior are unchanged.
- `7d3ca7d` extends the typed `ProjectSession` content boundary with Song and
  Sermon save, list, and Song Reflow-load operations. The remaining UI
  coordinators and Song authoring/import flows now use those operations instead
  of `session_.songs()` or `session_.sermons()`; the production `src/ui/app`
  layer has no remaining direct Song/Sermon repository access.
- `a89defe` extends the typed session boundary to service-order creation,
  append, removal, movement, and loading, and migrates
  `ServiceOrderCoordinator` off the raw service-order repository pointer.
- `e5904cb` removes the public raw repository accessors from `ProjectSession`
  entirely. Characterization tests now exercise typed session operations and
  open-session error policy; the repository adapters remain private composition
  details.
- `7aea279` isolates application of cue, service-order, and program-status
  projections behind `OperatorPageProjectionCoordinator`. The window retains
  command policy, Audience Output synchronization, and refresh sequencing;
  the adapter owns only the existing Operator-page widget mutations. The
  projection boundary has a focused UI characterization test.
- `47056ed` groups project-scoped session and feature coordinators behind
  `ProjectFeatureServices`. `ShekinahWindow` now owns one project composition
  handle instead of individually owning every project use case; feature files
  consume the same coordinator APIs through that boundary. Construction order,
  project-session semantics, and all existing UI interactions remain unchanged.
- `80ba3fb` groups cue refresh, program status, presentation commands, live
  media/output, service-order refresh, and Operator-page projection behind
  `OperatorFeatureServices`. `ShekinahWindow` now owns one operator-runtime
  composition handle; interaction policy remains in the existing handler files,
  and widget construction, output behavior, and UI semantics are unchanged.
- `c9e9610` groups asset catalog, importing, slide insertion, and Song asset
  mutation behind `AssetFeatureServices`. `ProjectFeatureServices` exposes one
  asset capability instead of four direct coordinator getters, while the
  existing asset flows and their UI behavior remain unchanged.
- `eee5017` groups content IDs, persistence access, authoring, importing, and
  slide operations behind `ContentFeatureServices`. `ProjectFeatureServices`
  now exposes one content capability instead of the individual content
  coordinator getters; shared persistence remains project-owned and is
  injected into the asset and content feature groups. Existing content flows,
  UI behavior, and construction semantics remain unchanged.
- `e88d794` narrows the content boundary further: the window uses
  `ContentFeatureServices::save_song(...)` instead of receiving a persistence
  coordinator accessor. Persistence remains an internal composition detail,
  while Song creation keeps its existing save and Library-refresh behavior.
- `dd4cdf3` groups library catalog refresh, service-order operations, and
  project lifecycle behind `ProjectOperationsServices`. `ProjectFeatureServices`
  now exposes session, assets, content, and operations capabilities; the
  project handlers and operator composition keep their existing command and
  refresh behavior.
- `4d3faea` narrows `OperatorFeatureServices` to the `ProjectSession` and
  `ServiceOrderCoordinator` capabilities it actually consumes. The operator
  composition no longer depends on the entire `ProjectFeatureServices` root;
  command dispatch, cue refresh, output behavior, and UI semantics remain
  unchanged.
- `8d95590` isolates lazy Audience Output creation, icon setup, live-output
  binding, program presentation, show/hide behavior, and post-creation live
  media refresh behind `AudienceOutputCoordinator`. The public
  `ShekinahWindow::audience_output()` compatibility boundary and all output
  status interactions remain unchanged.
- `c7a79fe` isolates Library catalog refresh behind `LibraryFeatureServices`.
  `ProjectOperationsServices` now owns only project lifecycle and service-order
  operations; the Library dock refresh path and its existing UI behavior remain
  unchanged.
- `a844ae2` groups window resource-pressure sampling and Program Status memory
  admission projection behind `WindowResourceServices`. The existing 100 MB
  typical target, 300 MB regular-workflow benchmark, graceful fallback policy,
  cache-purge callback, and public window diagnostics remain unchanged.

## Verification state

- The latest complete full debug gate passes 212/212 in 98.81 seconds, and the
  latest complete full release gate passes 212/212 in 97.52 seconds, with the
  architecture policy enabled, after the window resource-pressure extraction.
  Debug was clean-rebuilt at `--parallel 2`; release was rebuilt at bounded
  concurrency before its full gate. The repository's known Ninja
  recovered-object race remains the reason for avoiding higher build
  concurrency.
- The focused storage gate passes 22/22 in both debug and release
  configurations after typed-session composition and importer encapsulation.
- The UI gate passes 122/122 in both debug and release configurations after
  the Song asset and slide-mutation extractions. The latest slide-mutation run
  completed in 68.25 seconds for debug and 63.95 seconds for release.
- The latest slide-inspection UI gate passes 122/122 in both debug and release
  configurations in 62.42 and 61.57 seconds respectively.
- The latest Song authoring UI gate passes 122/122 in both debug and release
  configurations in 62.92 and 61.87 seconds respectively.
- The latest Song importing UI gate passes 122/122 in both debug and release
  configurations in 68.01 and 62.53 seconds respectively.
- The latest Song text-import policy UI gate passes 122/122 in both debug and
  release configurations in 74.07 and 61.19 seconds respectively.
- The latest Sermon authoring UI gate passes 122/122 in both debug and release
  configurations in 62.07 and 60.02 seconds respectively.
- The latest content-ID allocation UI gate passes 122/122 in both debug and
  release configurations in 70.69 and 71.05 seconds respectively.
- The latest Asset catalog UI gate passes 122/122 in both debug and release
  configurations in 65.43 and 66.87 seconds respectively. The release run
  included a clean rebuild and a focused main-window smoke test after recovered
  build metadata had previously produced stale-layout failures.
- The latest debug hotspot report says no source files exceed 500 LOC after the
  Asset catalog extraction.
- The latest service-order refresh UI gate passes 123/123 in both debug and
  release configurations in 65.75 and 70.39 seconds respectively. A stale
  incremental build initially produced layout-related segfaults after the
  window header changed; cleaning generated artifacts and rebuilding all 688
  tasks made both configurations green.
- The latest cue-refresh UI gate passes 124/124 in both debug and release
  configurations in 69.02 and 69.41 seconds respectively. Both configurations
  were clean-rebuilt after the window composition changed. The debug hotspot
  report remains clear: no source files exceed 500 LOC.
- The latest program-status UI gate passes 125/125 in both debug and release
  configurations in 72.02 and 71.83 seconds respectively. After relocating
  the focused projection test to keep the test-file heuristic clear, the
  final debug hotspot report again reports no source files over 500 LOC.
- The latest lifecycle UI gate passes 126/126 in both debug and release
  configurations in 71.52 and 75.54 seconds respectively. Both configurations
  were clean-rebuilt after the lifecycle coordinator dependency changed. The
  focused lifecycle test passes.
- The latest resource-pressure UI gate passes 127/127 in both debug and
  release configurations in 69.39 and 67.35 seconds respectively. The focused
  coordinator and main-window threshold tests pass in both configurations, and
  the debug hotspot report remains clear: no source files exceed 500 LOC.
- After removing the window repository facade, the complete UI gate passes
  127/127 in 69.29 seconds for debug and 68.72 seconds for release. The
  focused Song creation/import regression set passes 4/4 in both
  configurations, and the hotspot report remains clear.
- After importer encapsulation, the storage gate passes 22/22 in 2.10 seconds
  for debug and 2.13 seconds for release. The project-session/import UI
  regression set passes 6/6 in both configurations, and the complete UI gate
  passes 127/127 in 71.19 seconds for debug and 68.97 seconds for release.
- After presentation-control extraction, the clean debug UI gate passes
  128/128 in 68.14 seconds and the release UI gate passes 128/128 in 70.55
  seconds. The focused coordinator test passes 9/9 assertions in both
  configurations. An initial recovered incremental build produced 35 known
  window-test segfaults; cleaning the debug tree and rebuilding serially made
  the full UI gate green, confirming the failures were stale/corrupt build
  artifacts rather than source behavior. The debug hotspot report remains
  clear: no source files exceed 500 LOC.
- After typed session asset access, the storage gate passes 22/22 in 2.25
  seconds for debug and 2.41 seconds for release. The complete UI gate passes
  128/128 in 69.44 seconds for debug and 68.41 seconds for release. Debug was
  clean-rebuilt serially after the known Ninja archive race; the hotspot
  report remains clear with no source files over 500 LOC.
- After routing all UI asset consumers through the session, the complete UI
  gate passes 128/128 in 67.64 seconds for debug and 70.36 seconds for
  release. The raw-reference scan is clear for `src/ui`, and the debug
  hotspot report remains clear. Debug was rebuilt with bounded serial Ninja
  after recovered metadata forced a broader rebuild.
- After typed session content loading, the storage gate passes 22/22 in 2.44
  seconds for debug and 2.45 seconds for release. The complete UI gate passes
  128/128 in 71.24 seconds for debug and 67.19 seconds for release. The debug
  hotspot report remains clear with no source files over 500 LOC.
- After routing UI content operations through the session, the targeted storage
  gate passes 22/22 and the UI gate passes 128/128 in debug. The complete debug
  gate passes 213/213 in 92.10 seconds, and the complete release gate passes
  213/213 in 92.67 seconds. The raw `session_.songs()`/`session_.sermons()`
  scan is clear for production `src/ui/app`; the first bounded parallel debug
  link reproduced the known recovered-Ninja archive race, so the debug target
  was clean-rebuilt serially before the green gates.
- After service-order migration and removal of the session repository
  accessors, the focused storage gate passes 22/22 and the focused UI gate
  passes 128/128 in both debug and release. The raw repository-accessor scan is
  clear across `src` and `tests`; no UI/UX behavior or test count changed.
- After Operator-page projection extraction, the complete UI gate passes
  129/129 in debug in 59.53 seconds and 129/129 in release in 58.71 seconds.
  The focused projection test passes 7/7 assertions in both configurations,
  and the debug hotspot report remains clear. The first bounded parallel
  rebuild reproduced the known recovered-Ninja archive race; a clean serial
  rebuild restored the previously established storage/import and UI results.
- After project-feature composition extraction, the clean debug UI gate passes
  129/129 in 59.24 seconds and the release UI gate passes 129/129 in 58.94
  seconds. The debug hotspot report remains clear: no source files exceed 500
  LOC. Both configurations were rebuilt serially after the public window-header
  and ownership changes to avoid the known recovered-Ninja artifact race.
- After operator-feature composition extraction, the clean debug UI gate passes
  129/129 in 59.60 seconds and the clean release UI gate passes 129/129 in
  58.58 seconds. The debug hotspot report remains clear: no source files exceed
  500 LOC. An initial incremental debug run reproduced the known stale-object
  failures in live-output and memory paths; clean serial rebuilds restored all
  129 tests in both configurations.
- After asset-feature composition extraction, the debug UI gate passes 129/129
  in 59.05 seconds and the release UI gate passes 129/129 in 57.81 seconds.
  The debug hotspot report remains clear: no source files exceed 500 LOC.
- After content-feature composition extraction, the debug UI gate passes
  129/129 in 57.68 seconds and the release UI gate passes 129/129 in 58.64
  seconds. Both configurations were rebuilt serially after the final
  composition declaration-order correction. The debug hotspot report remains
  clear: no source files exceed 500 LOC, and the raw window-to-content-service
  accessor scan is clear.
- After narrowing content persistence, the complete UI gate passes 129/129 in
  both debug and release configurations; the final release run completes in
  59.53 seconds. The debug hotspot report remains clear, and the raw UI scan
  shows no persistence accessor exposed by `ContentFeatureServices`.
- After project-operations composition extraction, the complete UI gate passes
  129/129 in both debug and release configurations; the final release run
  completes in 57.89 seconds. The debug hotspot report remains clear, and the
  raw scan finds no remaining root-level library, lifecycle, or service-order
  accessors on `ProjectFeatureServices`.
- After narrowing operator project dependencies, the complete UI gate passes
  129/129 in both debug and release configurations; the final release run
  completes in 58.69 seconds. The debug hotspot report remains clear, and
  `OperatorFeatureServices` has no remaining dependency on
  `ProjectFeatureServices`.
- After isolating Audience Output lifecycle, the complete UI gate passes
  129/129 in both debug and release configurations; the final release run
  completes in 58.78 seconds. The debug hotspot report remains clear, and the
  main window no longer owns the raw Audience Output lifetime directly.
- After isolating Library feature services, the clean serial debug UI gate
  passes 129/129 in 59.66 seconds and the release UI gate passes 129/129 in
  59.18 seconds. The incremental debug run reproduced recovered-Ninja heap and
  segfault failures; cleaning all generated debug artifacts and rebuilding
  serially restored the full green result. The hotspot report remains clear.
- After grouping window resource services, the complete UI gate passes 129/129
  in both debug and release configurations; the final release run completes in
  58.15 seconds. The hotspot report remains clear, and resource-pressure
  policy is now isolated from the main-window composition handlers.
- The current media gate passes 19/19 in both debug and release configurations
  after the renderer and audience-video extractions.
- Earlier UI gates passed 122/122 in both debug and release configurations
  after the window coordinator, Song asset, and slide-mutation extractions;
  the current UI gate is recorded above at 127/127.
- Build/test commands:

```text
cmake --preset windows-ucrt64-debug
cmake --build --preset windows-ucrt64-debug --parallel 2
ctest --test-dir build/windows-ucrt64-debug --output-on-failure

cmake --preset windows-ucrt64-release
cmake --build --preset windows-ucrt64-release --parallel 2
ctest --test-dir build/windows-ucrt64-release --output-on-failure

cmake --build --preset windows-ucrt64-debug --target shekinah_hotspots
```

## Exact continuation order

The SQLite aggregate responsibilities are now split behind typed contracts.
Continue with the next bounded architectural seams:

1. Reassess whether the compatibility `SqliteContentRepository` can be made
   internal to the composition root without weakening useful test contracts.
2. Extract application use-case/coordinator contracts from the remaining main
   window orchestration, preserving the current UI and interaction tests.
3. Decompose library, service order, cue grid, program status, editors, and
   theming by feature ownership without visual changes.
4. Split media renderer/output/cache/resource-pressure ownership.
5. Add trustworthy application-process measurement later, separate from the
   existing proxy benchmark.
6. Finish comprehensive architecture handbook documentation.
7. Perform final Fujitsu Q5010 hardware validation and record unmet targets
   honestly.

Continue through the roadmap:

- extract application use-case/coordinator contracts from `main_window.cpp`;
- decompose library, service order, cue grid, program status, editors, and
  theming by feature ownership without visual changes;
- split media renderer/output/cache/resource-pressure ownership;
- add trustworthy application-process measurement later, separate from the
  existing proxy benchmark;
- finish comprehensive architecture handbook documentation;
- perform final Fujitsu Q5010 hardware validation and record unmet targets
  honestly.

## Working protocol for every slice

1. Inspect the affected code and tests.
2. Add or update a focused failing test when behavior/policy is introduced.
3. Implement one bounded extraction or policy change.
4. Run the smallest complete debug and release checks for the affected target.
5. Run full gates at milestone boundaries and before completion claims.
6. Run `git diff --check`, inspect scope, commit a coherent slice, and verify
   the worktree.
7. Preserve unrelated user changes and never alter the established UI/UX.

The current next action is therefore: inspect the remaining compatibility
facade and main-window orchestration seams, select one bounded extraction,
test both configurations as applicable, and continue without creating a goal
or stopping at a planning checkpoint.
