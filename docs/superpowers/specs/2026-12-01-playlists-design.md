# Playlists Design

**Date:** 2026-12-01
**Status:** Approved for implementation planning
**Scope:** First-class, accessible playlists for preparing and switching worship services

## Summary

Shekinah currently exposes one hard-coded service order backed by the
`default-service` identifier. This feature generalizes that ordered aggregate
into user-facing playlists while preserving the existing Song/Sermon item
model, cue behavior, live-output safety, and project compatibility.

Operators will be able to create blank playlists, switch between playlists,
rename playlists, delete playlists when another remains, and continue using
the existing content drag/drop, item ordering, editing, and cue workflows
against the active playlist.

The feature follows the visible playlist-management patterns used by
ProPresenter: a clear create action, direct playlist selection, rename and
delete actions, and an item area showing the selected playlist. FreeShow also
uses a project/playlist concept containing songs, videos, presentations, and
other elements.

- [ProPresenter 7 User Guide](https://files.renewedvision.com/propresenter/support/Pro7UserGuide.pdf#page=24)
- [FreeShow project documentation](https://freeshow.app/docs/project-list)

## Goals

- Make multiple named playlists available in the operator workspace.
- Support create, switch, rename, and delete operations through visible,
  keyboard-accessible controls.
- Create every new playlist blank and activate it immediately.
- Keep at least one playlist in every project.
- Preserve the existing project database and service-order item data.
- Keep playlist selection separate from the audience Program state.
- Keep clicking a playlist item as a selection/cue-loading action only; an
  explicit cue action remains required to change audience output.
- Preserve existing library drag/drop, add, remove, edit, and reorder behavior
  for items in the active playlist.
- Keep playlist management responsive on Intel Celeron-class hardware with
  approximately 4 GB RAM.
- Deliver the implementation in at least 30 coherent, testable commits, with
  no empty or artificial commits.

## Non-goals

- Playlist folders, nested playlists, smart playlists, playlist templates, or
  playlist export/import.
- Duplicating a playlist when creating a new one.
- Changing the live-output model or adding implicit take-live behavior.
- Replacing reusable Songs, Sermons, or Assets with playlist-owned copies.
- Redesigning the cue grid, Program Status panel, audience output, or media
  renderer beyond the wiring needed to preserve current behavior.
- Claiming a measured 30–60% CPU range without a real target-device run.

## Existing context

The project is a C++20/Qt 6.7 Windows-first modular monolith with the
following enforced direction:

```text
domain <- application <- storage
   ^          ^             ^
   |          |             |
   +-------- media ---------+
                ^
                |
                ui (composition root and feature adapters)
```

The current persistence schema contains:

- `service_orders(id, title, created_at)`;
- `service_order_items(id, service_order_id, content_kind, content_id,
  ordinal)`;
- foreign-key cascade from items to their owning service order.

The current UI has a `ServiceOrderWidget`, a `ServiceOrderCoordinator`, and a
`ProjectOperationsServices` composition boundary. The current coordinator
hard-codes `default-service` and the current UI header is labelled
`SERVICE ORDER`.

## Domain and persistence design

### User-facing playlist model

The application layer will expose playlist-oriented contracts for:

- playlist identity and title;
- listing playlists in stable creation order;
- creating a blank playlist;
- renaming a playlist;
- deleting a playlist;
- loading and mutating ordered playlist items.

The existing service-order item shape remains the ordered reference from a
playlist to reusable Song or Sermon content. The implementation may retain
compatibility aliases during migration, but new public feature boundaries and
UI names will use playlist terminology.

Playlist names are trimmed, non-empty, and unique case-insensitively within a
project. Duplicate or invalid names return a recoverable validation error and
do not modify storage or active UI state.

### Backward-compatible storage

The existing `service_orders` and `service_order_items` tables remain the
physical backing schema for this feature. This avoids renaming tables or
rewriting item references in existing projects. The storage boundary and
application coordinators will provide playlist terminology over the existing
aggregate.

Existing projects retain the `default-service` record, its current title, and
all of its item references. New projects continue to receive one initial
playlist through the same initialization path. No destructive migration or
content duplication is allowed.

Case-insensitive name uniqueness will be enforced by a title lookup inside the
same SQLite write transaction as each create or rename. This avoids a risky
table rewrite and preserves legacy projects even if they contain historical
duplicate titles; the feature will not silently rename or delete existing
playlist records.

### CRUD semantics

- **Create:** validate the name, insert a new empty playlist, and return its
  stable ID. The caller then activates it.
- **Rename:** validate the new name and update only the playlist title.
- **Delete:** delete the playlist and its ordered item references in one
  transaction. Reusable content and assets remain intact.
- **Final playlist:** the application rejects deletion when only one playlist
  exists.
- **Active deletion:** after deleting the active playlist, activate the
  nearest remaining playlist by displayed order and load its items.
- **Non-active deletion:** preserve the active playlist and its projection.

The selected playlist is session/UI state. Opening a project selects the
existing/default playlist but does not turn playlist selection into a live
presentation command.

## Operator UI design

The current service-order panel becomes the playlist workspace. The cue grid,
Program Status panel, audience-output controls, and overall operator layout
remain in place.

The panel header will contain:

- a `PLAYLIST` label;
- a keyboard-friendly combo box listing playlist names and showing the active
  playlist;
- a visible `New` action;
- a visible `Rename` action;
- a visible `Delete` action;
- the existing item-count indicator.

Playlist names may be visually elided to fit the compact panel, but the full
name remains available through the combo box and tooltip. Controls receive
stable object names, explicit accessible names/descriptions, predictable tab
order, and tooltips. Playlist actions are also available through a context
menu and keyboard shortcuts where they match existing application conventions.

### Create flow

1. The operator activates `New`.
2. A labelled playlist-name dialog opens with focus in the name field.
3. Validation reports blank or duplicate names without closing the dialog.
4. On success, the blank playlist is persisted and becomes active.
5. The item list becomes empty and the cue selection/projection is cleared.
6. Program and Audience Output remain unchanged.

### Rename flow

Rename is available from the visible button, context menu, and `F2`. The
dialog uses the same validation rules as creation. Successful rename keeps the
same playlist active and refreshes only its displayed title.

### Delete flow

Delete is available from the visible button, context menu, and `Delete`. The
action is disabled when the project contains only one playlist. Otherwise the
operator receives a confirmation naming the playlist. On success, the UI
activates the nearest remaining playlist, refreshes its items, and leaves the
audience Program state unchanged.

### Switch and item-selection flow

Changing the combo-box selection changes only the working playlist. The UI
loads that playlist's ordered item metadata, clears the previously selected
presentation/cue projection, and does not call the live presentation service.

Clicking a Song or Sermon item selects it and loads its cues for preparation.
It does not take the first cue live. Existing explicit cue actions remain the
only route from preparation to audience output.

Existing content drag/drop, add, remove, edit, and item reorder commands use
the active playlist ID. A playlist switch never changes the live output, even
when the old live content is not present in the new playlist.

## Architecture and data flow

The feature will preserve the existing dependency boundaries:

1. The playlist widget emits create, rename, delete, switch, and existing item
   commands.
2. A UI application playlist coordinator validates command preconditions,
   owns active-playlist selection, and coordinates refresh sequencing.
3. `ProjectSession` exposes typed playlist operations and owns the open-session
   error policy.
4. Storage performs playlist and item mutations through transactional SQLite
   operations.
5. The coordinator returns playlist/item projections to the widget.
6. Only an explicit item/cue command enters the existing cue presentation and
   live-output paths.

The main window remains the composition root and owns dialogs, notifications,
and feature-service lifetime. The widget will not include SQLite headers,
construct repositories, or mutate domain/storage objects directly.

Failed operations do not partially refresh the UI. The active playlist and
current item projection remain unchanged when validation, storage, or
transaction commit fails.

## Low-end performance contract

Playlist operations must be metadata-only:

- switching loads playlist/item metadata and visible labels only;
- no image/video decoding or thumbnail generation occurs during switching;
- no renderer recreation or audience-output refresh occurs during switching;
- old item projections are released before the new projection is built;
- mutations use one bounded transaction;
- no polling, busy loops, or per-playlist background workers are introduced;
- live-media resource-governor behavior remains independent of playlist CRUD.

The feature adds a deterministic performance test with many playlists and
hundreds of ordered items. It verifies bounded switch/mutation latency and
that playlist operations do not invoke media loading. The normal test lanes
must remain below the repository's 110-second execution target.

The existing N4000 benchmark and actual Fujitsu Q5010/N4000-class validation
remain separate. Real-device validation must record CPU usage, current and
peak working set, playlist-switch latency, build identity, workload, and
hardware. The feature must be designed for approximately 30–60% CPU usage
under the user's low-end workflow, but the repository will not present that
range as measured until the hardware run exists.

## Verification strategy

### Domain/application tests

- accept trimmed unique playlist names;
- reject blank and case-insensitive duplicate names;
- create a blank playlist and activate its ID;
- choose the nearest remaining playlist after active deletion;
- reject deletion of the final playlist;
- preserve active selection on non-active deletion;
- keep playlist switching and item selection separate from Program state.

### Storage tests

- open a current project without changing its existing service-order data;
- list playlists in stable order;
- create, rename, and delete playlists;
- verify blank creation has no items;
- verify cascade removes only ordered references;
- verify reusable Song/Sermon/Asset data survives playlist deletion;
- verify duplicate-name and transaction-failure behavior.

### UI and end-to-end tests

- verify visible playlist controls and accessible names/object names;
- create and activate a blank playlist;
- switch between playlists and verify item projections;
- select an item and verify cues load without changing Program;
- rename through the visible action and keyboard/context paths;
- delete the active playlist and verify fallback selection;
- verify the final playlist cannot be deleted;
- verify existing item drag/drop, add, remove, edit, and reorder flows target
  the active playlist;
- verify audience output remains unchanged throughout playlist management.

### Completion gates

Targeted debug and release checks will run after each bounded implementation
slice. The completion gate is:

```text
git diff --check
cmake --build --preset windows-ucrt64-debug --parallel 2
ctest --test-dir build/windows-ucrt64-debug --output-on-failure
cmake --build --preset windows-ucrt64-release --parallel 2
ctest --test-dir build/windows-ucrt64-release --output-on-failure
cmake --build --preset windows-ucrt64-debug --target shekinah_hotspots
```

The N4000 benchmark and low-end performance lane will run for media/resource
changes and at the feature milestone. GitHub Actions remains a blocking gate;
remote CI will be reported as unverified if access or execution is unavailable.

## Commit discipline

Implementation will be split into at least 30 logically complete commits.
Each commit must compile and pass the smallest applicable test set. The slices
will separate characterization, domain/application contracts, storage, schema
compatibility, UI projections, widget controls, interaction behavior,
performance coverage, documentation, and final integration. No empty commits,
focused tests, skipped tests, weakened assertions, or unrelated refactors are
allowed.
