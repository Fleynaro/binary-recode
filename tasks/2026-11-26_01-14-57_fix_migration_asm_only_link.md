# Link the Migration Fixture Using Only MASM Sources

## Task Statement

Review the recent MASM, PE section, and DLL `.def` commits. Fix the unresolved linker errors in [the existing migration build report](2026-11-26_00-57-38_migration_asm_build.md) until the migration fixture links into an executable. Run full decompilation in `dev:extension:migration` and build every generated assembly input, including `recode/asm` PE section files, with no C++ source or header inputs. Preserve generated DLL import libraries; fix MSVC mangling where it is the cause. The main agent owns implementation. A subagent runs the profile and compile/link validation and updates the existing diagnostics report.

## Execution Timeline

- 01:14:57 UTC: Started on `main` at `768af219a`; found the user's staged linker-language fix and report and preserved both.
- 01:16-01:19 UTC: Inspected the retained Ninja build and its 393 assembly inputs. The 29 generated global companions intentionally contain no storage; section files are the intended providers. Tempo trace `942e09453e49f38c5271e4504777e4d0` identified `.data` rejecting crossing DataObject roots and `.rdata` failing to advance its renderer cursor. Patched both defects and handed validation to a separate subagent.
- 01:20-01:33 UTC: Unified function/PE-relocation ABI recovery and long-name lowering. A read-only SQLite audit placed all `xdatasym*`, `_edata` and `_load_config_used` in main `.rdata`, and `function_pointers_` in the retained virtual tail of `.data`. Inspected references to `switchdataD_140001234`: the actual switch uses a local reconstructed table. Other externals borrowed that symbol outside its storage extent. Corrected both ownership rules while the validator operated the already-built backend.

## Implementation Details

- [`backend_source_rpc_masm_data_sections.cppm`](../runtime/rpc/backend_source_rpc_masm_data_sections.cppm) clips display annotations to the selected memory-region boundary. The SQLite index is intentionally by selected root **start**, so a root that crosses the end is valid input. The clipped count is recorded once per section span.
- [`data_section_materialization.cppm`](../services/source_materialization/src/masm/data_section_materialization.cppm) consumes interior comment boundaries after an indivisible COFF relocation and retains the established policy for linker labels: an interior linker label prevents lowering the field into a relocation.
- [`backend_source_rpc_masm.cppm`](../runtime/rpc/backend_source_rpc_masm.cppm) shares managed-declarator ABI recovery with PE data sections and prioritizes exact function entries for address-taken functions. Both render paths limit interior global references to the proven extent. The shared MASM identifier shortening rule applies equally to the section reference and function provider.
- [`project_session.cppm`](../runtime/project/project_session.cppm) admits initialized virtual data tails only when adjacent to a compatible, file-backed same-name region and backed by retained bytes. Existing artifact names are preserved. The bounded catalog remains off the interactive path and requires `O(R log R)` time and `O(R)` transient memory for at most 65,535 mapped regions, independent of function, instruction, and reference counts. Worker execution revalidates each tail with one indexed address lookup. The fixture adds a 3,528-byte region, published under the same 64 MiB cap and single-worker lane.

## Problems and Resolutions

Prior assembly completed, but MSVC reported 138 distinct undefined identities; the import libraries were present and no `__imp_*` identity was unresolved.

## Validation

- `git diff --check` passed; Git warns that the default checkout may later normalize LF to CRLF.
- The first fresh `dev:extension:migration` completed the full 355-task coordinator (356 eligible function identities). Tempo trace `b04293e55749fabdf16db5f08b57c98b` confirmed `compile_ready` for `.data` in 67 ms and `.rdata` in 246 ms, in contrast with the original failures. A case-sensitive inventory found 29 referenced identities without a generated `PUBLIC` at this point, pending real linker confirmation. The original report is maintained by the validation agent.

## Performance and Process Reflection

Initial free disk space: 27.61 GiB. Reuse the existing backend build and bound validation artifacts.

## Final Outcome

Pending.
