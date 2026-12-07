# Remote Control Implementation Plan (#4)

**Design spec:** `docs/superpowers/specs/2026-12-08-remote-control-design.md`

**Status:** Planned; implementation begins after the current MVP handoff.

## Boundary

This plan covers both parts of #4 but only the Shekinah-side work belongs in
this repository. The React application is a separate repository and should be
planned and committed there.

There is no commit-count quota for #4 yet. Commits should remain independently
buildable and grouped by contract, transport, command behavior, tests, and
documentation.

## Part A — #4A Shekinah side

### 1. Contract and state snapshot

- Define a versioned remote protocol and structured request/response errors.
- Define the minimum read model for connection status, project, service order,
  current cue, next cue, program mode, and output state.
- Keep the remote projection separate from SQLite records and Qt widgets.
- Add application-level tests for snapshot creation and stale-state handling.

### 2. Local transport and pairing

- Add a local-first server boundary owned by the application composition root.
- Bind only to localhost by default.
- Add explicit LAN enablement and a short-lived or revocable access token.
- Expose connection and authentication failures without leaking filesystem or
  database details.
- Add lifecycle tests for start, stop, reconnect, project close, and client
  disconnect.

### 3. Command execution

- Implement read-only status first.
- Add cue selection/live take, Previous, Next, Clear Screen, Clear Text Layer,
  and Blackout through existing presentation control services.
- Return accepted/rejected command results with a state revision or timestamp.
- Broadcast the resulting state after both remote and local actions.
- Reject commands when no project is open or when the requested cue is stale or
  unavailable.

### 4. Safety, limits, and verification

- Reuse #3's output-safety and backup/recovery decisions rather than creating
  a second safety model.
- Rate-limit or coalesce repeated navigation commands so a weak network cannot
  flood the presentation loop.
- Test concurrent local and remote commands, output clear/black behavior, and
  shutdown while clients are connected.
- Add a local fixture/mock server contract that the separate React repository
  can use without launching the full desktop application.
- Document the local-only default, pairing flow, supported commands, and known
  failure modes.

## Part B — #4B React application side

Create this in a separate repository after #4A's contract is stable:

1. Scaffold the React application and API client from the versioned contract.
2. Add connection, pairing, reconnect, and clear error states.
3. Build the read-only presentation dashboard first.
4. Add cue navigation and safe command controls.
5. Add state revision handling so stale responses cannot overwrite newer state.
6. Test against the #4A fixture/mock server and a real local Shekinah instance.
7. Package and document the application independently from the native desktop
   release.

## Sequencing with #3

Tomorrow's combined phase is:

1. Complete #3 in the Shekinah repository: project backup/export/import and
   output-safety protections.
2. Begin #4A using those safety boundaries and the existing presentation
   services.
3. Start #4B only after the #4A contract, local fixture, and basic command
   behavior are testable.

The React repository must remain optional: Shekinah's native operator workflow
must continue to work when no remote client is connected.
