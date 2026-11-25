# Reference-Driven MASM Address Relocation — Execution Report

## Task Statement

Implement the reference-driven MASM address-relocation plan at `tasks/masm_reference_driven_address_relocation_plan.md` in the paired worktree `C:\RE\wt\masm-compileability-base`. Preserve decoded instruction order and instruction boundaries. Use existing instruction references, the preferred PE image base, MSVC decorated linker names, global storage extents/addends, and existing local instruction labels to relocate addresses. Support `__ImageBase`, `IMAGEREL`, global interior addresses, and referenced switch-table entries without inserting, deleting, reordering, or emulating function instructions. Do not reinterpret unreferenced numbers as addresses. After implementation, launch `dev:extension:migration`, fully decompile the project, inspect representative `.asm` files from the address-case inventory, and search the generated files for `__ImageBase`. Do not assemble or compile any `.asm` file.

## Execution Timeline

- 2026-11-24 00:21 UTC — Started the task, confirmed the paired backend/frontend worktrees, reviewed the plan and case inventory, and created this report.
- 2026-11-24 00:22–00:45 UTC (approx.) — Passed the preferred image base through the existing MASM input and added reference-gated image-base anchor and global-owner/addend handling. Added unit cases for the anchor, interior global, and indexed-global forms.
- 2026-11-24 00:45 UTC (approx.) — First migration-profile build completed and launched. Full decompilation completed with 355/355 work items and 356 eligible functions. Initial inspection showed the switch table and `__pioinfo` relocation; direct reference-backed addresses without a linker identity still remained absolute.
- 2026-11-24 00:55–01:03 UTC (approx.) — Added a reference-gated `__ImageBase + RVA` fallback for unnamed/invalidly named global references, conservative image-base register invalidation at branches/calls, and a focused fallback unit test.
- 2026-11-24 01:03 UTC — A profile retry failed because the task-owned migration VS Code host held the backend DLLs. Identified and stopped that isolated host and its backend process, then relaunched the profile. The rebuilt backend and frontend succeeded.
- 2026-11-24 01:04–01:06 UTC — Decompile-all completed. The first artifact count found two `.cpp` files without companions. Both had `generateMasm=true`; refreshing those two entities caused their `.asm` companions to be published. A subsequent scan found 356 `.cpp` files and 356 `.asm` files.
- 2026-11-24 01:10–01:18 UTC (approx.) — Replaced per-reference scans over all visible globals with a per-source sorted owner-candidate vector and binary predecessor lookup. A first `rpc_compile` attempt caught an unsupported heterogeneous `std::ranges::upper_bound` comparator; changed it to `std::upper_bound` and the next `rpc_compile` passed.
- 2026-11-24 01:18–01:26 UTC (approx.) — Restarted the migration profile with the final backend build, waited for indexing, and ran decompile-all again. Task 603 completed 355/355; no queue failures or pending functions remained.
- 2026-11-24 01:27 UTC — Inspected switch, `__pioinfo`, interior-global, and unnamed-data outputs; recursively counted sidecars and searched all `.asm` files for absolute `[1400…]` operands and `__ImageBase`.
- 2026-11-24 01:27–01:28 UTC — Reran the complete source-materialization gtest executable and `git diff --check`; both passed.

## Implementation Details

- Updated [masm_materialization.cppm](../services/source_materialization/src/masm/masm_materialization.cppm) to carry the preferred image base, reference addends, and bounded jump-table descriptors. The existing instruction renderer now:
  - emits `LEA reg, [__ImageBase]` only when an instruction reference targets the exact preferred base;
  - tracks a proven image-base register during the existing per-function render walk and clears the fact when control-flow labels, branches, calls, or writes make it unsafe;
  - rewrites only reference-matched address tokens to a decorated global plus byte addend, a decorated symbol in an `IMAGEREL` displacement, a private jump-table label, or `__ImageBase + RVA` when no usable global linker name exists;
  - emits the one proven eight-entry switch table as ordered `DD IMAGEREL L_ram_…` records in `.const` and returns to `.code` without changing any function instruction.
- Updated [backend_source_rpc_masm.cppm](../runtime/rpc/backend_source_rpc_masm.cppm) to pass the preferred base, attach containing-global addends using same-space nonzero storage extents, and construct referenced jump-table data from bounded original-memory reads. Owner candidates come only from globals already resolved for the current materialized source; they are sorted once and searched by binary predecessor lookup. Same-address aliases without a canonical identity are left unresolved for the image-relative fallback.
- Added focused tests in [masm_materialization_tests.cppm](../services/source_materialization/tests/masm/masm_materialization_tests.cppm) for exact image-base anchoring, global interior addends, image-relative indexed operands, and an unnamed reference-backed `__ImageBase + RVA` fallback. The tests assert instruction count preservation.
- No new assembly-analysis layer, global database index, persistent schema, or generated-source contract was added. The resolver reuses the existing `Instruction.references`, current generated globals, exact MSVC linker identities, and label mapping.

## Problems and Resolutions

- An initial `cmake --build build --target source_materialization_tests --config Development --parallel 4` failed because the configured Ninja tree did not contain that target (`BUILD_TESTING=0`). A direct CMake configure/build attempt also failed outside the repository's MSVC setup because `kernel32.lib` was unavailable. Switched to the repository's `build.bat` wrapper, which initializes the Visual Studio environment.
- The first new fallback unit-test run reported 441/442 passing. The implementation output was correct; the failing assertion expected a reference display comment to be absent. Changed the assertion to check that no unresolved-reference diagnostic remained. The full suite then passed 442/442.
- The first `rpc_compile` after adding the sorted owner lookup failed at compile time because MSVC's ranges comparator constraints rejected the heterogeneous comparator. Replaced the call with `std::upper_bound`; the following `rpc_compile` completed successfully.
- A migration-host restart initially failed with access denied while copying `abseil_dll.dll`; the prior isolated profile still held the backend DLLs. Stopped only processes whose command lines identified the task-owned isolated migration profile and backend, then relaunched successfully.
- The first complete decompile pass left two `.cpp` sidecars absent even though both implementation layouts had `generateMasm=true`. Explicit `source/refreshEntity` calls regenerated those two entities. The final migration rerun produced all 356 companions without this gap.
- The plan calls for an ML64 syntax/link fixture, but the task explicitly prohibited compiling `.asm`. Consequently, MASM parser/linker acceptance of the emitted `IMAGEREL` expressions is not claimed as validated. The C++ backend and unit tests compiled; `.asm` files were only inspected and searched.

## Validation

- `git diff --check` — passed. Git emitted only line-ending normalization notices for the modified `.cppm` files.
- `cmd /c build.bat source_materialization --test` — after correcting the test assertion, passed 1/1 test executable, 442/442 test cases. Final rerun passed again; gtest reported 0.12 seconds and the wrapper completed in about 9.5 seconds.
- `cmd /c build.bat rpc_compile` — passed after the comparator correction; built `recode_runtime_rpc` in 21.1 seconds.
- `pnpm run dev:extension:migration` — final run built frontend/backend and launched the migration host successfully. `blindtiger.masm` v0.0.5 was installed in the isolated profile. The backend build reached 220 build steps and completed in about 68 seconds after the host was stopped.
- `taskQueue/startDecompileAll` and `taskQueue/status` — final task 603 reported `completed`, progress 355/355, `eligibleFunctions=356`, `pendingFunctions=0`, `activeWorkers=0`, and zero failed/pending/running/retry tasks.
- Recursive generated-function scan of the final migration project — 356 `.cpp`, 356 `.asm`, 0 missing companions; `__ImageBase` appears in 18 `.asm` files; one relocated local jump table was emitted; zero instructions contain a direct absolute `[1400…]` operand.
- Manual representative inspection in the final migration project:
  - `FUN_1400011E0.asm`: `LEA RDX, [__ImageBase]`; indexed displacement points to `IMAGEREL _recode_jt_ram_140001234`; all eight slots are ordered `DD IMAGEREL L_ram_…` labels.
  - `FUN_14000A1BC.asm`: `__pioinfo` accesses retain the base/index/scale and use `IMAGEREL ?__pioinfo@@…`.
  - `FUN_1400040F4.asm`: interior references resolve to `?initial_multibyte_data@acrt@@… + 18h` and `+ 119h`.
  - `FUN_140001290.asm` and `FUN_140003C30.asm`: unnamed but reference-backed addresses use `__ImageBase + 13a00h` and `__ImageBase + 0d31ch`.
- No `.asm` was assembled or compiled; no migration EXE source-selection build was run.

## Performance and Process Reflection

Total wall-clock time was approximately 67 minutes, from 00:21:28 to 01:28 UTC. Roughly 14 minutes went to implementation and tests, 16 minutes to repository/plan and generated-output investigation, about 4 minutes to profile/decompilation waits, and about 3 minutes to report/final checks; the remainder was dominated by CMake reconfiguration and full backend rebuilds. The final profile build took about 68 seconds; an earlier full profile build took about 85 seconds. `source_materialization` tests ran three times: once to expose the mistaken assertion (15.2 seconds), once after correction (6.7 seconds), and once as the final check (about 9.5 seconds including wrapper setup). `rpc_compile` ran twice: the first failed on the comparator constraint after about 77 seconds, and the corrected run passed in 21.1 seconds. One final profile rerun rebuilt the backend after the resolver optimization. No `.asm` compiler or linker validation was run because the task explicitly prohibited it.

The owner lookup now performs one sort over the already-bounded per-source global candidate set and an `O(log G)` predecessor lookup per referenced address, rather than scanning all candidates for every reference. This trades one transient vector of the current source's resolved global descriptors for reducing owner resolution from `O(R × G)` to approximately `O(G log G + R log G)`. It adds no project-wide scan, persistent storage, or project-open RAM. No large-binary benchmark was run; the candidate set remains bounded by current-file globals and globals referenced from its captured instructions.

The main time loss was repeated CMake reconfiguration between test-enabled and profile builds, which forced broad backend rebuilds. A dedicated independent build directory for profile versus test configuration would avoid that churn. The initial test failure was an assertion mistake; the compile failure was a standard-library comparator constraint and was corrected. No agent or worktree conflicts occurred.

## Final Outcome

The reference-driven relocation pass is implemented in the existing MASM materialization path. It covers the inventory's proven image-base anchors, image-relative global array accesses, named interior global addresses, unowned reference-backed image addresses, and the eight-entry switch table while preserving instruction count and order. The migration profile completed full decompilation and produced 356 `.asm` companions for 356 implementation `.cpp` files; the generated outputs were searched and representative files were inspected.

Runtime equivalence is not asserted. MASM assembly/link validation is intentionally omitted per the user's instruction, so exact ML64 acceptance of the emitted relocation syntax remains unverified. Dedicated RPC gtest coverage for the owner lookup was not added; the backend path was compiled and exercised by the manual migration/decompilation run, while the renderer cases are covered by gtests.
