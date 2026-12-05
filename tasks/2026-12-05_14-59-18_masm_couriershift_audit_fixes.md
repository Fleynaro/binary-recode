# MASM materializer fixes from the CourierShift audit

## Task Statement

Address every actionable issue in the [CourierShift MASM diff audit](2026-12-05_14-25-57_couriershift_diff_audit.md). Implement general fixes in the main ReCode checkout and remove case-specific or redundant fallback logic where practical. Do not start a development profile or regenerate project files. Use the existing audit artifacts as read-only evidence.

## Execution Timeline

- 2026-12-05 14:59:18 UTC. Started from the audited CourierShift working tree and the current ReCode implementation at `0ffbcf0b4`.
- Reviewed the two unresolved indexed dispatches and prior source changes. The current materializer already has bounded lookup map capture, PE TLS emission, true thunk capture, stack SIMD normalization, and shared ABI metadata.
- Consolidated ordinary data ownership with the PE section artifacts. Removed the private alias representation and sized the global lookup by the captured reference set.
- Reordered and reindexed recovered code before rediscovering nested switches. Carried detected table requirements through to rendering. Removed synthetic return bodies and made malformed or incomplete captures visible at their source.
- Added regression coverage for table stride, missing dispatch storage, reordered captures, an intervening shorter global, shared instruction/data symbol references, missing function bodies, and mixed procedure/address uses of a linker name.
- Ran the focused materializer suite and compiled the RPC library that supplies its inputs. No extension host or project regeneration was used.

- 2026-12-05 15:10:19 UTC. Completed build validation and reviewed the final worktree.

## Implementation Details

| Audit group | Implementation and disposition |
|---|---|
| 1. Runtime callback slots | A containing emitted global takes priority even when a shorter unrelated symbol sits closer to the target. For a slot outside declared objects, a mapped section anchor plus the original offset preserves access to the shared writable location. The alias owner and temporary copy are no longer created. The hand-added callback label names are not required for this representation. |
| 2. Two omitted jump tables | Case blocks recovered in separate batches now participate in structural analysis in address order. Discovery verifies the decoded displacement, exact base register and DWORD stride. Slot validation accepts exact captured targets and owned cold case ranges beyond the proximity heuristic. Every recognized dispatch records its source and table addresses. If capture or operand substitution still fails, the instruction emits the existing strict/non-strict assembler diagnostic. No fixture addresses are in the implementation. |
| 3. Byte lookup tables | Bounded executable byte maps still retain readable local data when no emitted global owns the full read extent. Ordinary initialized PE data uses its shared section. Switch tables keep separate relocation semantics for case entries. |
| 4. Local copies and section-relative addresses | The instruction publisher skips private memory capture for storage with a published section anchor. Global ownership is shared by instruction and copied-field resolution. A projected entity that fails the address/extent check cannot override the section fallback. Warnings reflect the operand that was actually rewritten. Existing proven repeated image-base references continue to use their symbol or section offset. |
| 5. SIMD alignment | Preserved the existing stack-memory conversion from alignment-sensitive instructions to equivalent unaligned moves and its tests. The renderer does not promote decoded unaligned moves to aligned moves. Section-backed static data retains its original placement within the emitted section instead of moving into per-function copies. |
| 6. Shared tails and missing bodies | Captured thunks retain real instructions and their terminal transfers. Unresolved nonlocal function references now stay unresolved and get the normal assembler diagnostic. Empty bodies get a diagnostic and an explicit `UD2` marker. Removed the private synthetic `RET` fallback. |
| 7. TLS and diagnostic title | The existing section materializer's TLS path and original payload remain authoritative. The previous window title edit was a diagnostic marker in the hand-fixed artifact, so it requires no generator feature. |
| 8. Linkage and mangling | Kept the symbol identities supplied by same-generation C++ ABI metadata for definitions and consumers. A function used both as a call target and as an address is declared `PROC`. IAT symbols retain `QWORD`. The diff's broad inferred signature changes alone do not establish ABI errors, so this patch does not change inferred prototypes to match the old text. |
| 9. Layout, warnings, and fix comments | The published PE section artifacts remain the authority for ordinary data layout and their checked offsets. Avoiding private copies also removes their extra data directives and alignment directives. Diagnostic text identifies the fallback that participates in the emitted operand. Human fix markers need no generated replacement. |
| 10. Untracked files | These were an artifact inventory finding. The audit established no generator defect from their untracked status. |

The rendering and capture policies are in [masm_materialization.cppm](../services/source_materialization/src/masm/masm_materialization.cppm), [reference_resolver.cppm](../services/source_materialization/src/masm/reference_resolver.cppm), and the [MASM publication adapter](../runtime/rpc/backend_source_rpc_masm.cppm). The [PE data publisher](../runtime/rpc/backend_source_rpc_masm_data_sections.cppm) now uses the same smaller instruction-reference attachment API. The [module README](../services/source_materialization/src/masm/README.md) records the ownership and diagnostic behavior.

## Problems and Resolutions

- Case code can be recovered in address order within each batch while arriving out of order across batches. Guard inference requires adjacent decoded rows. The publisher now sorts the bounded per-file instructions and rebuilds the matching index before the next discovery pass. Both passes use the same coordinates.
- A detected dispatch previously could keep a raw RVA after downstream capture fell through. A detected dispatch now carries an explicit obligation to produce and use a local relocatable table. Rejection produces a diagnostic at the original load rather than depending on whether an ordinary reference happens to be present.
- A nearby unrelated data symbol could hide a containing object or mask an address field that should bind to the section. The interval lookup validates object coverage and PE region identity. It reuses the bounded candidate index and adds one 64-bit prefix bound per candidate, at most 32 KiB for 4,096 candidates. There is no project-wide index or query.
- Materializing zero- or short-length private data for an ordinary address can lose the original storage identity. The normal PE data region is reused and can represent reads of adjacent bytes without a duplicate. Verified executable dispatch tables and guarded maps keep their separate capture path.
- A synthetic return can make a missing procedure look like a successful transfer. Genuine captured private code is still available. Missing code follows assembler strictness.
- An early PowerShell validation wrapper did not reliably retrieve the subprocess exit code for its second command. The source suite itself reported success. The final validation uses Python subprocess exit codes and a 240-second limit per command.

## Validation

- `build.bat source_materialization --test` passed. The [suite](../services/source_materialization/tests/masm/masm_materialization_tests.cppm) runs 653 tests. The final build and test command took 18.44 seconds. CTest took 0.21 seconds. [Test log](../build/masm-audit-unit.stdout.log)
- `build.bat rpc_compile` passed in 102.89 seconds, compiling both MASM publishers and linking the RPC static library. No backend was started. [Build log](../build/masm-audit-rpc.stdout.log)
- `git -c core.safecrlf=false diff --check` passed during the source review. Git status also showed the existing staged audit file, which belongs to the prior task.
- Validation covered native C++ source and module behavior. The game executable, live profiles, and regenerated game artifacts are outside this run, so the exact two CourierShift tables and linked image were not verified with this implementation.

## Performance and Process Reflection

- Total wall time was about 11 minutes and 1 seconds from 14:59:18 UTC. Initial discovery and edits occupied most of the first eight minutes. The suite itself took about 0.2 seconds each run. The materializer suite ran three times while the patch evolved. The RPC compile ran once after the final source changes. The first two service invocations were approximately 19 seconds each, including compilation. No extension startup, project-wide scans on the request path, or artifact regeneration was needed.
- The principal build cost was compiling C++ module importers after changing the exported service and reference resolver. The process-wrapper retry added one incremental source build. No agent or worktree conflicts occurred.
- Free space before the native build was approximately 29.9 GB. Build logs under the ignored build directory are small.

## Final Outcome

The change addresses actionable source findings and removes duplicate ownership and synthetic procedure fallbacks. Exact regenerated CourierShift output and executable behavior remain unverified under the requested code-only scope.
