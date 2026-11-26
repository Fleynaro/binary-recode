# MASM Link Error Log — No-PDB Migration Project

This file tracks each full MASM link attempt for the preserved
`dev:extension:test_analyzers_integration_no_pdb` project. Fixed entries are
removed from the current unresolved-error list and retained in the attempt
history so the reason for each retry remains reviewable.

## Current Unresolved Link Errors

None confirmed after the switch-table capture change. The next full link attempt
will verify this result against the current regenerated source tree.

## Attempt History

### Attempt 1 — Initial all-assembly link

- **Result:** Failed at link; MASM assembly compilation completed.
- **Unresolved symbol:** `?switchdataD_140001234@n_1400011f9@switchD@@3IA`.
- **Use site:** `switch_mode` (`FUN_1400011E0`), dispatch load at RAM address
  `0x140001234`.
- **Cause:** The switch recognizer found an eight-entry, 32-byte dispatch table,
  but ordinary read-only capture skips executable PE regions. In assembly-only
  mode the C++-owned table symbol was therefore referenced without its C++
  definition being linked.
- **General fix:** A verified switch dispatch table is now explicitly captured
  as read-only data even when its containing PE region is executable. When the
  table is present in a MASM companion, its instruction reference binds to that
  local table definition instead of an external C++ symbol.
- **Evidence:** Tempo trace `217eabfc9676b4a5a04be369c4fa0576` showed one
  recognized table with eight slots but zero captured read-only bytes. The
  regenerated `FUN_1400011E0.asm` now contains `_recode_jt_ram_140001234` with
  eight `DD IMAGEREL` entries and no external `switchdataD_...` reference.

### Attempt 2 — Pending

The next full compile/link result will be recorded here. If it fails, this
section will list every unresolved symbol and the source object that references
it before any fix is applied.
