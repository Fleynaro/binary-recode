# Remove Patch-Only Global Externs

## Task Statement

Remove fallback global `extern` declarations only from the isolated Edit Source (`runtimePatch/editFunction`) translation unit. Preserve ordinary generated global headers and declarations for the rest of the project. Launch `dev:extension:analysis` and verify a freshly generated editable copy of `FUN_140001ED0`. Do not run tests.

The user attached a screenshot showing `extern ::PdbFunctionType_4196 vftable[2];` injected into the patch copy before its `data_reference` alias. The user clarified that the removal applies only to Edit Source.

## Execution Timeline

- 2026-11-21 12:42 UTC — Confirmed the declaration logic is in the patch RPC path in `backend_service.cppm`, not in global header generation.
- 2026-11-21 — Remove the patch-only declaration assembly/insertion while retaining type includes and reference metadata; update the focused test assertion.
- 2026-11-21 — Launch the analysis profile against the prepared fixture, regenerate the patch copy, and inspect it for the extern and SDK reference.

## Implementation Details

Pending.

## Problems and Resolutions

Pending.

## Validation

Tests are intentionally not run as requested.

## Performance and Process Reflection

Pending.

## Final Outcome

Pending.
