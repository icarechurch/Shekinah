# Remote Control Design (#4)

**Date:** 2026-12-08

**Status:** Planned follow-on initiative

## Goal

Allow an operator to control a running Shekinah presentation from a separate
React application while keeping the native Shekinah process authoritative for
project data, presentation state, output safety, and media playback.

Remote control is deliberately split into two parts:

- **#4A — Shekinah side:** implemented in this repository. Shekinah exposes a
  versioned remote-control interface, publishes the state needed by a client,
  validates commands, and applies accepted commands through existing
  presentation services.
- **#4B — React application side:** implemented in a separate repository. The
  React application connects to the #4A interface, renders the remote operator
  experience, handles connection state, and sends user commands.

The two parts must communicate through a documented contract; the React
repository must not reach into Shekinah's C++ or SQLite implementation.

## Ownership boundary

### #4A — Shekinah side

Shekinah owns:

- the remote API contract and protocol version;
- connection lifecycle and client authentication;
- the published presentation snapshot, including project status, service
  order, current cue, next cue, program mode, output state, and relevant stage
  information;
- command validation and permission checks;
- execution of accepted commands through the existing presentation and output
  coordinators;
- synchronization after local operator actions;
- safe behavior when no project is open, the project changes, or output is
  unavailable;
- automated contract, command, lifecycle, and output-safety tests.

### #4B — React application side

The separate React repository owns:

- the remote operator layout and responsive interaction design;
- connection setup, reconnect behavior, and visible connection errors;
- rendering the snapshot received from Shekinah;
- command buttons, confirmation flows, and client-side interaction state;
- browser or desktop packaging decisions for the remote application;
- client tests against a documented API fixture or mock server.

It does not own presentation truth, project persistence, media paths, or output
device control.

## Initial remote surface

The first remote slice should be intentionally narrow:

- read the connection and project status;
- read service-order items and the active cue context;
- select or take a cue live;
- navigate Previous and Next;
- Clear Screen, Clear Text Layer, and Blackout;
- observe program-mode and output-state changes made locally in Shekinah.

Stage notes, the confidence timer, asset management, content editing, and
project backup/import are not required for the first remote-control slice.
They can be added only after the initial contract is stable and safety-tested.

## Safety and security principles

- Bind to localhost by default; LAN access must be an explicit operator choice.
- Require an explicit pairing or access token before accepting commands.
- Never expose SQLite files, imported asset paths, or arbitrary filesystem
  operations through the remote interface.
- Reject commands when the project/session state makes them unsafe, and return
  a structured error that the client can display.
- Keep destructive or ambiguous operations out of the first command surface.
- Make local operator control authoritative when local and remote actions race.
- Do not claim internet or multi-site operation until transport, authentication,
  and failure behavior have been tested on the intended network.

## Sequencing

The next development phase combines #3 (backup/export and output safety) with
#4A (the Shekinah side of remote control). #4B begins in the separate React
repository once the #4A contract and a local test server are usable.
