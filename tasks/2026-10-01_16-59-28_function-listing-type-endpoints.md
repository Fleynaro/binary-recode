# Backend Function, Listing, and Type Endpoint Refactor

## Task Statement

Continue the backend refactor for the function, listing, and type RPC endpoint groups, following the existing architecture checklist. Mark completed work in `REFACTOR.md`, preserve existing dispatch and wire behavior, and finish with the full test suite passing.

## Execution Timeline

- 2026-10-01 16:59:28 UTC — Started the endpoint-group refactor and created this report.
- Approximately 17:31 UTC — Added the function, listing, and type service modules. Moved endpoint bodies and DTO/validation logic behind request-scoped contexts, snapshots, and callbacks; kept resource ownership, the request lock, and live debugger-session synchronization in `BackendService`.
- Approximately 17:34 UTC — Updated RPC navigation documentation and checked the corresponding endpoint extraction items in [`REFACTOR.md`](../REFACTOR.md).
- After implementation — Repaired three compile-time integration issues across four RPC build attempts, then built the RPC target successfully.
- After the focused RPC suite passed — Ran the full project build and all registered tests; all 56 CTest entries passed.
- Final review at 2026-10-01 18:00:04 UTC — Re-ran runtime formatting, tidy, and diff checks; verified report links and whitespace; added three scoped self-review reports and completed this report.

## Implementation Details

Added [`functions.cppm`](../runtime/rpc/service/functions.cppm), [`listing.cppm`](../runtime/rpc/service/listing.cppm), and [`types.cppm`](../runtime/rpc/service/types.cppm). The services own their endpoint response mapping and validation. `BackendService` now routes function/prototype/CFG/instruction/decompiler/High P-Code, listing/marker/settings, and type/file/impact calls to those services while continuing to own project/debugger resources and serialized access.

Added a shared listing-row address projection in [`listing_row.cppm`](../runtime/rpc/service/listing_row.cppm) and registered the modules in [`runtime/rpc/CMakeLists.txt`](../runtime/rpc/CMakeLists.txt). Function and listing contexts borrow canonical snapshots for one locked request. Type changes still pass through `ProjectFacade`; breakpoint-to-live-session mapping remains in the backend and is exposed to the listing service through a callback.

Updated [`runtime/rpc/README.md`](../runtime/rpc/README.md), [`runtime/rpc/service/README.md`](../runtime/rpc/service/README.md), and [`runtime/rpc/tests/README.md`](../runtime/rpc/tests/README.md). Existing production integration tests already cover the moved endpoints, so no test module or CTest registration changed. Added scoped reports: [dispatch review](../runtime/rpc/review/2026-10-01_16-59-28_function-listing-type-dispatch.md), [service review](../runtime/rpc/service/review/2026-10-01_16-59-28_function-listing-type-services.md), and [coverage review](../runtime/rpc/tests/review/2026-10-01_16-59-28_function-listing-type-coverage.md).

## Problems and Resolutions

- An extraction script used stale string offsets after inserting a context builder and temporarily malformed the working copy of `backend_service.cppm`. The file was restored from the task-start revision; endpoint changes were reapplied using stable markers and normalized line endings. The restored result compiled and passed the full suite.
- `build.bat rpc --clean --test` initially failed because a `ListingRpcService` member hid the shared listing-row address helper. The service now calls the helper with its qualified name. This first failed command took about 30 seconds.
- The first subsequent `build.bat rpc` attempt failed because a type-mutation callback was called with two arguments instead of three and generated-source output was treated as an artifact object. Both call sites were corrected. This failed command took about 30 seconds.
- The next `build.bat rpc` attempt failed because source-mutation code still referenced the moved integer-bitfield-width helper on `BackendService`. The call now goes through `TypeRpcService`; this failed command took 18.67 seconds.
- One final report inspection command was run with `C:\RE` as its working directory instead of the repository root and failed to find the file (0.09 seconds). A report patch also had a stale context line and was rejected without changing files. Both were corrected by reading the report from `C:\RE\re` and applying the update against its current text.
- Transient unrelated workspace changes appeared in `.agents/skills/integrate-current-worktree/SKILL.md`, `.agents/skills/project-architecture-overview/`, `PROJECT_OVERVIEW.md`, and task report [`2026-10-01_17-40-33_project-architecture-overview-and-skill.md`](2026-10-01_17-40-33_project-architecture-overview-and-skill.md). This task did not create or modify them; they later disappeared from `git status`. At the final status check, a separate task report, [`2026-10-01_17-59-51_missing-repo-skills.md`](2026-10-01_17-59-51_missing-repo-skills.md), appeared as untracked and was left untouched.

## Validation

- `format.bat runtime` — Passed five runs; the final run formatted 169 runtime files successfully. Recorded run durations were 6.77, 6.67, 7.04, 6.78, and 6.56 seconds.
- `tidy.bat runtime --check` — Passed twice (about 5.58 and 5.64 seconds). The final run analyzed one translation unit and skipped 168 module consumers because clang-tidy cannot parse MSVC `.ifc` files.
- `git diff --check` / `git diff HEAD --check` — Passed twice; the final tracked-diff check took 0.12 seconds, with Git line-ending notices but no whitespace errors. A PowerShell audit of the new reports also passed relative-link and trailing-whitespace checks.
- `build.bat rpc --clean --test` — Failed once during extraction integration for the name-hiding issue described above; the compile failure was fixed.
- `build.bat rpc` — Failed twice for the callback/artifact and moved-helper issues described above, then passed on the third run.
- `build.bat rpc --test` — Passed `recode_runtime_rpc_tests` (1/1); CTest reported 343.41 seconds total.
- `build.bat all --test` — Passed all 56/56 registered CTest entries; CTest reported 365.98 seconds total. The wrapper rebuilt all targets and completed successfully.
- The RPC suite was run once as a focused milestone and again as part of the required full suite. The full run was reserved for final verification rather than repeated after each compile correction.

## Performance and Process Reflection

- Total wall-clock duration was approximately 60 minutes 36 seconds, from the recorded 16:59:28 UTC start to the 18:00:04 UTC final review checkpoint.
- Investigation and implementation took about 35 minutes, measured from the start to the approximately 17:34 documentation/checklist milestone. Build, test, and final review work took about 18 additional minutes.
- The two measured CTest phases took 343.41 seconds and 365.98 seconds. Exact wrapper wall time was not separately captured; the full build/test command was observed across bounded 30-second command waits and took approximately 6.5–7 minutes. The focused RPC build/test command took slightly longer than its 343.41-second CTest phase because it also built the target.
- Formatting took about 33.82 seconds total across five successful runs. Tidy took about 11.22 seconds across two successful runs. The final diff check took 0.12 seconds.
- Three compile failures were corrected across the first three RPC build attempts. The fast iteration exposed each dependency-boundary issue before the expensive integration and full-suite runs. No clean build was repeated after the module graph refresh.
- One extraction script retry required restoring and reapplying `backend_service.cppm`; exact recovery time was not measured. No parallel agent or worktree was used. The unrelated workspace artifacts were left untouched.
- The final documentation pass included one wrong-directory read and one rejected stale-context patch; together they cost less than a minute, changed no task code, and were corrected immediately.
- For a similar refactor, extracting one endpoint group at a time and compiling after each context seam would avoid the initial script recovery and reduce the number of integration corrections. The full RPC integration target is expensive, so targeted filters are useful during iteration; the complete RPC target and full suite remain appropriate milestone gates.

## Final Outcome

The function, listing, and type endpoint groups are split into dedicated service modules, their checklist items are checked, the RPC target builds, and the complete registered test suite passes. Review reports found no critical, high, medium, or low findings. Remaining unchecked source-generation, source-mapping, mutation, and query refactor items remain outside this endpoint-group task. Tidy's 168-module-consumer limitation is the remaining validation limitation in this environment.
