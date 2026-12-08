# Project Backup and Output Safety

## Portable project backups

Use **File → Export Project Backup...** while a project is open. The MVP
creates a directory bundle containing:

- `manifest.json`, with the backup format version and file sizes;
- `shekinah.sqlite`, the project database;
- `assets/`, containing the project’s imported media files.

The export is assembled in a temporary sibling directory and renamed into
place only after all files and the manifest are complete. An existing
destination is rejected rather than overwritten.

Use **File → Restore Project Backup...** to select a bundle and a new target
folder. The manifest, paths, required database, and file sizes are validated
before copying. Restore also uses a temporary sibling and refuses to replace an
existing folder.

The current MVP uses a portable directory bundle instead of a compressed ZIP so
that restore remains transparent and does not require an additional archive
dependency. The bundle can be copied or compressed by the operator after
export.

## Autosave recovery copy

When a project is closed or another project is opened, Shekinah refreshes a
recovery copy beside the project using the suffix `.shekinah-autosave`. This
copy is replaceable and is never used as the active project automatically. It
exists so a future recovery prompt can inspect the last known-good copy without
changing the operator’s project unexpectedly.

## Output safety lock

Use **Presentation → Output Safety Lock** before handing the operator console
to someone who should not accidentally clear or black the audience output.
When enabled, Clear Screen, Clear Text Layer, and Blackout are rejected with a
visible status-bar message. Cue selection, live navigation, and normal project
editing remain available.

The same application-level policy is intended for the #4A Shekinah-side remote
control API. A remote client must not bypass the native output-safety guard.
