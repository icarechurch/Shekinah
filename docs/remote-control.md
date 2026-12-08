# Remote Control API (#4A)

The Shekinah desktop application exposes a small local HTTP API for the
separate React remote-control application (#4B). The React application must use
this contract and must not access Shekinah's C++ code, SQLite database, or
filesystem directly.

## Start and pair

In Shekinah, choose **Remote Control -> Start Local Server**. The server binds
to `127.0.0.1:47922` and is not enabled automatically. Choose **Show Pairing
Token** to display the URL and bearer token for the remote application.

The token is generated for each server start. Store it only in the remote
client's in-memory connection state. All routes except health require:

```text
Authorization: Bearer <token>
```

The current MVP is localhost-only. LAN binding, account login, and internet
access are intentionally outside this slice.

## Routes

All JSON responses include `api_version: 1`.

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
- `selected_item_id`;
- `program_mode`: `cue`, `clear`, or `black`;
- `live_cue`, when a cue is live, with content kind, content ID, and cue ID;
- `show_background`, `show_text`, and `output_safety_locked`.

Service-order items contain `id`, `title`, `content_kind`, `content_id`,
`slide_count`, and `is_live`.

The snapshot contains identifiers and display data only. It never exposes
SQLite paths, imported asset paths, or arbitrary filesystem operations.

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

The client should fetch state again before retrying a stale command. Output
clear and blackout commands continue to use Shekinah's native Output Safety
Lock; a locked command returns HTTP `422` with error code `command_rejected`.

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

## CORS and connection lifecycle

The server returns permissive CORS headers for local development, including the
React browser client. Each request is independent and the server closes the
HTTP connection after its response. The client should poll state or request a
fresh state after every accepted command; push/event streaming is deferred
until the initial contract is proven.

## Frontend design handoff

The first #4B deliverable is a frontend-only Figma prototype. See the
[Figma-first frontend design spec](superpowers/specs/2026-12-09-remote-frontend-figma-design.md)
and [Figma implementation plan](superpowers/plans/2026-12-09-remote-frontend-figma.md).
The prototype is intentionally framework-neutral and may later be rebuilt in
React, Next.js, or TanStack Start.
