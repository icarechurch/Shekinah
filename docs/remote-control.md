# Remote Control API (#4A)

The Shekinah desktop application exposes a small local HTTP API for the
separate React remote-control application (#4B). The React application must use
this contract and must not access Shekinah's C++ code, SQLite database, or
filesystem directly.

## Start and pair

The server is opt-in and is not enabled automatically. Choose **Remote Control
-> Start Local Server** to bind only to `127.0.0.1:47922` for use on the
presenting computer. This local-only action remains the default.

For a phone or tablet on the same Wi-Fi, choose **Remote Control -> Start LAN
Server**. Shekinah listens on loopback and discovered private IPv4 addresses
from active Wi-Fi or Ethernet interfaces. Other interface types and public
addresses are excluded from LAN discovery. Choose **Show Pairing Token** to
display the listener mode, usable base URLs, and bearer token. LAN mode omits
the loopback URL so a phone or tablet cannot mistake it for a reachable address.
Enter one of the private IPv4 URLs in the remote application. Stop the current
server before changing listener mode.

The token is generated for each server start. Store it only in the remote
client's in-memory connection state. State, preview, and command requests require:

```text
Authorization: Bearer <token>
```

LAN access is limited to the local network and still requires the bearer token.
There is no account login or internet listener.

## Routes

All JSON responses include `api_version: 1`. The preview image route returns
PNG data instead of JSON.

### `GET /api/v1/health`

This route does not require authentication and can be used to check whether
Shekinah is reachable:

```json
{
  "ok": true,
  "api_version": 1,
  "service": "shekinah",
  "authenticated": false
}
```

### `GET /api/v1/state`

Returns the current authoritative presentation snapshot. The response contains
`ok: true` and a `state` object with:

- `revision`: monotonically increasing state revision;
- `project_open`, `project_title`;
- `active_playlist_id` and `service_order`;
- `selected_item_id` and `selected_item_cues`;
- `program_mode`: `cue`, `clear`, or `black`;
- `program_preview_revision`: changes when the rendered program slide or its
  output mode changes; video frame refreshes do not advance it;
- `live_cue`, when a cue is live, with content kind, content ID, cue ID,
  label, summary, and ordinal number;
- `show_background`, `show_text`, and `output_safety_locked`.

Service-order items contain `id`, `title`, `content_kind`, `content_id`,
`slide_count`, and `is_live`.

Each selected cue contains `id`, `label`, `summary`, and `number`. For example:

```json
{
  "selected_item_cues": [
    {"id": "cue-2", "label": "Chorus", "summary": "All my life", "number": 2}
  ],
  "live_cue": {
    "content_kind": "song",
    "content_id": "song-1",
    "cue_id": "cue-2",
    "label": "Chorus",
    "summary": "All my life",
    "number": 2
  }
}
```

The snapshot contains identifiers and display data only. It never exposes
SQLite paths, imported asset paths, or arbitrary filesystem operations.

### `GET /api/v1/preview`

Returns the rendered frame from Shekinah's Program Status monitor as a PNG. The
image uses the same widget paint path as the desktop preview, including the
slide text, background, fit, and current output mode. This allows the remote to
show exact slide contents without reconstructing them from cue summaries.

The response includes `Content-Type: image/png`, `Cache-Control: no-store`, and
`X-Program-Preview-Revision`. The revision header is exposed to browser clients
through CORS and matches `program_preview_revision` in `/api/v1/state`; clients
should display a frame only when the revisions match. An unavailable frame
returns HTTP `503` with error code `preview_unavailable`.

### `POST /api/v1/commands`

Send one command as a JSON object. Successful responses include the resulting
state snapshot, so the client can replace its local view atomically.

Supported commands:

```json
{"type":"select_service_item","service_order_item_id":"item-1"}
{"type":"take_live","service_order_item_id":"item-1","cue_id":"cue-2"}
{"type":"previous"}
{"type":"next"}
{"type":"clear_screen"}
{"type":"clear_text_layer"}
{"type":"blackout"}
```

Any command may include `expected_revision`. Shekinah returns HTTP `409` with
error code `stale_revision` if it does not match the latest snapshot:

```json
{
  "type": "next",
  "expected_revision": 12
}
```

The client should fetch state again before retrying a stale command. The output
safety lock is read-only in this API. The remote displays
`output_safety_locked` and disables protected controls while Shekinah reports
it as locked. Shekinah remains the only place to change the lock. Protected
clear screen, clear text layer, and blackout commands still return HTTP `422`
with error code `command_rejected` when rejected by Shekinah.

## Error responses

Errors have this shape:

```json
{
  "ok": false,
  "api_version": 1,
  "error": {
    "code": "stale_revision",
    "message": "Remote state is stale"
  }
}
```

The first client should handle `401` authentication failure, `409` stale
state, `422` command rejection, and `5xx` transport/server failure visibly.
For the preview route, `503 preview_unavailable` means no frame could be
rendered yet; the client can retry while keeping its last valid frame hidden
when its revision no longer matches state.

## CORS and connection lifecycle

The server returns permissive CORS headers for the browser and Capacitor client
and exposes `X-Program-Preview-Revision` to the client.
Each request is independent and the server closes the HTTP connection after its
response. The client polls state while connected and replaces its snapshot
after each accepted command; push/event streaming is deferred.

## Frontend design handoff

The #4B visual handoff remains the reference for the remote's layout and
interaction design. The connected application uses the HTTP contract above.
See the [Figma-first frontend design spec](superpowers/specs/2026-12-09-remote-frontend-figma-design.md)
and [Figma implementation plan](superpowers/plans/2026-12-09-remote-frontend-figma.md).
The prototype is intentionally framework-neutral and may later be rebuilt in
React, Next.js, or TanStack Start.
