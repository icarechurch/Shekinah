# Figma-first Remote Frontend Plan (#4B)

**Design spec:** `docs/superpowers/specs/2026-12-09-remote-frontend-figma-design.md`

**Status:** Ready for design work; no production frontend repository yet

## Boundary

This phase produces a frontend-only Figma prototype for the separate remote
operator app. It does not add React, Next.js, TanStack Start, a backend, or a
second copy of Shekinah's state model to this repository.

The prototype must follow the documented #4A contract through mock data. The
eventual frontend repository can choose React, Next.js, or TanStack Start after
the Figma handoff is approved.

## Figma file structure

Create these pages in order:

1. **Cover / Read Me** - product boundary, target viewport, and API link.
2. **Foundations** - color variables, typography, spacing, radii, elevation,
   focus treatment, and status semantics.
3. **Components** - component inventory and all interaction variants.
4. **Screens** - Connect, Dashboard, Output Drawer, and narrow layouts.
5. **Prototype** - clickable happy path and failure paths.
6. **Handoff** - fixture JSON, API field mapping, command payloads, and notes
   for the future frontend repository.

## Work sequence

### Phase 1: model the states

- Copy the API snapshot shape into a Figma fixture page.
- Define the eight required mock scenarios from the design spec.
- Decide which state changes are represented as variants and which are separate
  frames.

### Phase 2: establish the operator shell

- Build the desktop Dashboard frame first.
- Make Program state the visual anchor.
- Add service-order selection, cue selection, and navigation controls.
- Add the output action rail and safety status.

### Phase 3: build connection and failure flows

- Create Connect / Pair screens for initial, connecting, authenticated,
  unauthorized, and unreachable states.
- Add stale revision, rejected command, and disconnected feedback.
- Show how the operator returns to a usable state without losing the current
  project context.

### Phase 4: responsive layouts

- Adapt the Dashboard to tablet and phone widths.
- Preserve connection state, Program mode, project title, and safety status.
- Move destructive actions into an explicit drawer on narrow screens.

### Phase 5: prototype and handoff

- Link the happy path: Connect -> State -> Select -> Take Live -> Next.
- Link failure paths: invalid token, stale revision, output lock, disconnect.
- Add component descriptions, tokens, fixture data, and API command mapping.
- Review the prototype against the acceptance criteria before starting the
  separate frontend repository.

## Future implementation handoff

When the separate frontend repository begins:

1. Define TypeScript types from `docs/remote-control.md`, not from generated
   Figma code.
2. Implement a framework-neutral `RemoteApiClient` interface.
3. Add an HTTP adapter for Shekinah #4A and a fixture/mock adapter for UI tests.
4. Build the Connect and Dashboard routes from the Figma component boundaries.
5. Preserve `expected_revision` handling and replace the local snapshot after
   every accepted command.
6. Keep transport, routing, and storage choices outside presentational
   components so React, Next.js, or TanStack Start remain viable.

## Out of scope

- production React or Next.js code;
- TanStack Start setup;
- user accounts, cloud pairing, or LAN discovery;
- editing songs, sermons, media, playlists, or stage notes;
- asset upload or filesystem access;
- push events, multi-operator arbitration, or offline command queues;
- replacing the native Shekinah operator workspace.

## Design review checklist

- [ ] Figma component variants cover loading, failure, stale, and safety states.
- [ ] Mock field names match the #4A API guide exactly.
- [ ] Destructive actions are visually distinct and never presented as local
      state mutations.
- [ ] Desktop, tablet, and phone frames keep critical status visible.
- [ ] Handoff page explains the future typed client boundary.
- [ ] No design decision requires a particular frontend framework.
