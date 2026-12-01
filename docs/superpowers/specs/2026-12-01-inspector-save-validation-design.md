# Inspector Save Validation Design

## Goal

Prevent the Inspector from presenting a misleading Save action for slide types that the current persistence boundary cannot edit.

## Behavior

- Song slides keep an enabled Save button when the Inspector has a valid cue and a save handler.
- Sermon slides show a visible read-only validation message and disable Save.
- An Inspector without a save handler also disables Save and explains that saving is unavailable.
- Saving a valid Song keeps the existing non-modal Inspector open.

## Implementation

`InspectorDialog` owns the Save button and validation label. A single refresh method updates both from the current content type, cue, and save-handler presence whenever the dialog is shown or the handler is installed. This keeps unsupported states out of the callback path instead of silently ignoring clicks in `ShekinahWindow`.

## Testing

Add a UI regression test that opens a Sermon slide, asserts Save is disabled and the read-only message is visible, and verifies clicking Save does not invoke the handler. Preserve the existing Song save test as proof that valid editing remains enabled.
