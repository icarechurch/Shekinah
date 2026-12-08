# Remote Control Frontend Design Spec (Figma-first #4B)

**Date:** 2026-12-09

**Status:** Design prototype / frontend-only handoff

## Purpose

Define the remote operator experience that will eventually pair with Shekinah
#4A. The first deliverable is a Figma prototype using mocked connection,
presentation, and command states. It is not a production web application and
must not introduce a second presentation or project model.

The prototype must remain portable to a later implementation in regular React,
Next.js, or TanStack Start. Figma is the visual and interaction source for this
phase; the versioned Shekinah API remains the behavioral source of truth.

## Product boundary

The frontend owns:

- pairing and connection setup;
- responsive remote-operator layout;
- rendering the state received from Shekinah;
- command affordances, confirmations, loading states, and visible errors;
- client-side handling of connection loss and stale revisions.

Shekinah owns:

- presentation truth and project state;
- service-order and cue validation;
- output safety and destructive-command authorization;
- persistence, media playback, and output devices.

The Figma prototype must not design or imply project editing, asset browsing,
filesystem access, content authoring, or a replacement for the native operator
workspace.

## API contract alignment

The prototype follows `docs/remote-control.md`:

- `GET /api/v1/health` checks reachability;
- `GET /api/v1/state` supplies the authoritative snapshot;
- `POST /api/v1/commands` sends one command with an optional
  `expected_revision`;
- accepted commands are `select_service_item`, `take_live`, `previous`,
  `next`, `clear_screen`, `clear_text_layer`, and `blackout`;
- HTTP `401`, `409`, `422`, and server failures must have visible UI states.

The future implementation should use a typed `RemoteApiClient` boundary. UI
components consume snapshot and command-result types through that boundary and
never call `fetch`, WebSockets, or framework server APIs directly.

## Primary user flow

1. The operator opens the remote app and sees the connection screen.
2. They enter the Shekinah URL and bearer token from the native pairing dialog.
3. The app checks health, authenticates, and loads the current snapshot.
4. The operator selects a service-order item or cue, then takes it live.
5. Previous and Next provide fast navigation while the current Program state
   remains prominent.
6. Clear Screen, Clear Text Layer, and Blackout are visually separated as
   destructive output controls.
7. Every accepted command returns a fresh state; the UI replaces its snapshot
   rather than guessing the next state locally.

## Screens and information architecture

### 1. Connect / Pair

Required elements:

- Shekinah URL field, prefilled with `http://127.0.0.1:47922` in the mock;
- bearer-token field with show/hide affordance;
- Connect button;
- connection status and short error message;
- help text explaining that the token is shown by **Remote Control -> Show
  Pairing Token** in Shekinah.

States to prototype:

- initial and empty;
- connecting;
- connected;
- invalid token;
- server unreachable;
- malformed URL.

### 2. Remote operator dashboard

Desktop layout:

- top bar: connection indicator, project title, revision, reconnect control;
- left column: service-order list and active-item context;
- center column: Program card, live cue, cue navigation, and Next preview;
- right or bottom action rail: output controls and safety status;
- compact event/toast area for command results and failures.

The Program card is the visual priority. It must always show one of `Cue`,
`Clear`, or `Black`, plus the live content and cue when available.

### 3. Service-order and cue interaction

Each service-order item shows its title, content kind, slide count, live state,
and selected state. Selecting an item updates the selected state only after the
command succeeds.

The cue area can be a compact list or grid in the prototype. Each cue needs a
stable cue ID in mock data even when the visible label is shortened. The live
cue must be visually distinct from the selected cue.

### 4. Output safety interaction

Clear and Blackout controls must be grouped away from ordinary navigation and
use explicit labels. The prototype includes:

- unlocked state;
- output-safety-locked state;
- confirmation treatment for Blackout;
- rejected-command feedback when Shekinah returns `command_rejected`;
- disabled or explanatory treatment when no project is open.

The frontend must not invent a second lock toggle. It displays
`output_safety_locked` from Shekinah and asks Shekinah to authorize commands.

## Responsive behavior

- **Wide desktop (1200px and above):** three working regions with a persistent
  Program card.
- **Tablet / split screen (768px-1199px):** service order and Program remain
  visible; output actions collapse into a bottom rail or drawer.
- **Phone / narrow window (below 768px):** one primary panel at a time with a
  sticky Program summary and large Previous / Next controls. Destructive actions
  require opening an explicit output drawer.

No breakpoint may hide the connection state, project title, Program mode, or
the current output-safety state.

## Component inventory

Create these as reusable Figma components with variants before assembling full
screens:

- `RemoteAppShell`;
- `ConnectionStatus` and `ConnectionBanner`;
- `PairingForm`;
- `ProjectHeader`;
- `ProgramCard`;
- `ServiceOrderList`, `ServiceOrderItem`;
- `CueList` / `CueCard`;
- `NavigationControls`;
- `OutputActionRail`;
- `SafetyStatus`;
- `CommandButton`;
- `Toast` / `InlineError`;
- `EmptyState` and `LoadingState`.

Each interactive component needs default, hover, pressed, disabled, loading,
and error variants where applicable. The Figma component names should remain
framework-neutral so they map cleanly to React components later.

## Mock data and prototype scenarios

Create a fixture page with these scenarios:

1. Connected project with five service-order items, one selected item, and a
   live song cue.
2. Project open with Program in Clear mode and no live cue.
3. Project open with Program in Black mode.
4. No project open.
5. Output Safety Lock enabled.
6. Stale revision after a local Shekinah action.
7. Disconnected server and reconnecting state.
8. Invalid token and rejected Blackout command.

Use stable fake IDs such as `item-1`, `song-1`, and `cue-2`. Keep mock state
shape identical to the documented API response so the fixture can later become
JSON fixtures or a mock server without redesign work.

## Visual direction

The remote should feel like a calm, high-contrast operator tool rather than a
general church-management dashboard:

- dark-first canvas with strong light/dark contrast;
- one obvious live-state color and one separate safety color;
- large touch targets for Previous, Next, and Take Live;
- restrained motion, limited to connection transitions, selection, and command
  feedback;
- no decorative imagery that competes with the Program state;
- visible focus states and a color-independent label for every status.

Use semantic names for colors and spacing in Figma variables, for example
`color.surface`, `color.program-live`, `color.safety-warning`, and
`space.control-gap`, rather than names tied to a future CSS framework.

## Handoff and future conversion rules

- Keep screens, components, and variables in separate Figma pages:
  `Foundations`, `Components`, `Screens`, `Prototype`, and `Handoff`.
- Put API field names and command payloads in component descriptions or the
  Handoff page, not only in visual annotations.
- Treat Figma-generated React code as disposable scaffolding. The production
  app should be rebuilt around typed domain models and a `RemoteApiClient`.
- Do not depend on Next.js routing, server actions, TanStack loaders, or a
  browser-specific persistence mechanism in the design contract.
- Keep the route concepts framework-neutral: `connect` and `remote` are enough
  for the first implementation, regardless of the eventual router.
- Design the client so a future transport adapter can replace HTTP polling with
  events without changing the dashboard components.

## Acceptance criteria

The Figma handoff is ready when:

- the Connect and Dashboard flows are clickable with mocked states;
- every API command has a success, loading, stale, rejected, and disconnected
  treatment;
- the Program mode and output-safety state remain visible at every breakpoint;
- the fixture data matches the Shekinah API field names;
- the Handoff page documents component states, tokens, spacing, and command
  interactions;
- a developer can implement the screens in React, Next.js, or TanStack Start
  without changing the product model.
