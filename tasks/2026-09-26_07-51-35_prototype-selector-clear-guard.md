# Prototype Selector Clear Guard

## Task Statement

Fix the prototype selector clear behavior and presentation in the paired worktree:

- Keep the clear `X` from overlapping the type badge (the attached screenshot shows it obscuring the `Function` badge next to `callback_rotate @ 0x1400010F0` in the `FUN_140001B10` prototype editor).
- Explain in the editor that applying an existing prototype copies its data into the current function's editor as an independent copy; editing/saving the current draft does not modify the source prototype.
- Clicking clear must reset the editor to its blank/default signature only when the draft is still unchanged from the selected prototype. If the user has edited any signature field, added/removed/changed a parameter, or otherwise changed the draft after applying, clear must do nothing (including retaining the selector choice).

## Execution Timeline

- 2026-09-26 07:51:35: Started follow-up and recorded screenshot/UI behavior.

## Implementation Details

Inspection and implementation are pending in `C:\RE\wt\prototype-editor`.

## Problems and Resolutions

- Prior implementation changes in the paired worktree are the intended baseline and will be preserved.

## Validation

- No checks have run yet.

## Performance and Process Reflection

- Duration and validation runtimes will be recorded before completion.

## Final Outcome

Pending implementation and validation.
