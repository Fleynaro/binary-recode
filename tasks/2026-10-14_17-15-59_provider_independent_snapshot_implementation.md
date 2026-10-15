# Provider-Independent Snapshot Service Implementation

## Task Statement

Implement the previously prepared provider-independent function snapshot plan in the existing `C:\RE\wt\snapshot-analysis\re` worktree. Add a new snapshot service under `services` and corresponding core contracts/models. The service must record complete function snapshots through the portable debugger contract without depending on TTD or any specific debugger implementation. It must accept precomputed ENTER/LEAVE capture schemas and call-site descriptions; perform no Sleigh, Low P-code, DFG, proof, or other function-state analysis; support register and memory paths, read/write roles, aliases, and bounded arrays; pin concrete target memory addresses at entry; record BASE state, pre-call caller deltas, callee ENTER/LEAVE state and caller-visible effects, and final LEAVE state; and emit a deterministic versioned JSON format.

Implement the planned test fixtures and tests, including approximately 15 varied scenarios with independently implemented `strlen` and `qsort`, objects/classes, aliases, globals, arrays, nested paths, register and floating-point results, call-site mocks, recursion, and stack arguments. Find fixture functions by name, provide schemas in tests, record and compare complete JSON text against fixed expectations, and exercise snapshot reconstruction/mocking behavior supported by the service.

The user explicitly requested implementation and passing tests, while deferring all SDK and runtime work. Keep those areas unchanged. Follow the repository's C++ module, documentation, telemetry, build, and validation rules. The detailed design baseline is [the provider-independent snapshot plan](2026-10-14_15-36-11_provider-independent-snapshot-plan.md).

## Execution Timeline

- 2026-10-14 17:15:59 UTC — Began in the existing snapshot-analysis worktree; confirmed its clean state and read the approved implementation plan.
- 2026-10-14 17:20 UTC — Added the optional activation-aware debugger facet and typed schema/record contracts; built the service library successfully with the focused target.
- 2026-10-14 17:27 UTC — Added the native fixture module and standalone fixture executable; initial compile exposed missing standard-module linkage and internal-linkage helpers exported from the module interface.
- 2026-10-14 17:35 UTC — Added the scripted debugger/provider and the first 16 recording scenarios. Corrected test namespace placement, rewrite-mode normalization, retargeted pointer state, and Windows x64 stack argument setup after focused failures.
- 2026-10-14 17:43 UTC — Reviewed the qsort record; replaced repeated comparator inputs with the fixture's actual adjacent-swap sequence and added an explicit target LEAVE array. Added a passthrough-memory scenario after finding that advancing the baseline could drop writes from an unrecorded call.
- 2026-10-14 17:48 UTC — Strengthened serializer validation for boundary object extents, roles, bindings, and write permissions; included target/return selectors and configured array defaults in the schema fingerprint.
- 2026-10-14 17:52 UTC — Rewrote the reviewed JSON baselines, ran the focused suite in VERIFY mode, inspected the qsort BASE/call/LEAVE data, and checked the final diff for whitespace errors.

## Implementation Details

- Added [test_snapshot_schema.cppm](../core/domain/test_snapshot_schema.cppm), [schema_function_snapshot.cppm](../core/domain/schema_function_snapshot.cppm), and [debugger_execution.cppm](../core/domain/debugger_execution.cppm) for explicit capture paths, access roles, array bounds, normalized values, and opaque execution stop tokens. Re-exported the modules through the core aggregates and documented the new contracts.
- Extended [debugger.cppm](../core/contracts/debugger.cppm) with a default-null optional facet, so existing providers remain source compatible. Added [test_snapshot_recorder.cppm](../core/contracts/test_snapshot_recorder.cppm) as the portable service boundary.
- Created [services/test_snapshots](../services/test_snapshots/README.md) with schema validation and symbol resolution, entry-pinned address capture, exact reads, array and alias handling, write-aware deltas, canonical JSON serialization, and a recorder state machine. Calls are identified entirely through supplied CALL/RET selectors; callee identities are resolved through modules, including external imports. Recording has structured span/log instrumentation.
- The recorder captures target BASE and arguments at entry, caller deltas before mock calls, callee ENTER before Step Over, callee LEAVE afterward, caller-visible effects, final target deltas, and target LEAVE at the stopped RET. It returns the record only after the provider confirms normal completion. Passthrough calls retain the last serialized checkpoint so their writes remain visible at the next mock boundary or final delta.
- Added Draft 2020-12 documents under [schemas](../services/test_snapshots/schemas/README.md), a native fixture module and smoke executable, a scripted provider, and 17 recorder scenarios under [tests](../services/test_snapshots/tests/README.md). The tests compare the complete JSON text with 17 checked-in snapshots.
- The qsort golden records the unsorted input `41, 7, 23, 9, 18`, ten comparator calls, six caller array deltas, and the sorted LEAVE `7, 9, 18, 23, 41`. The fixture itself uses an independent adjacent-swap sort and is smoke-run by the compiled fixture executable.
- The external import scenario compiles a real `GetTickCount` import fixture and records a supplied `kernel32.dll!GetTickCount` identity through the same generic callee path.
- Updated [build.bat](../build.bat), core/service CMake registration, and module READMEs. No SDK or runtime source files were changed; concrete provider adapters are deferred as requested.

## Problems and Resolutions

- Initial focused build attempts did not select a configured snapshot target (6.657s and 1.778s); added the `test_snapshots` target mapping to the root wrapper and confirmed the service target exists.
- Fixture compilation initially failed because the fixture targets did not link `ReCode::Std`, and MSVC rejected internal-linkage helpers exported from the module's `export namespace`. Linked the standard module and gave the reusable fixture helpers external module linkage. The next test compile found the parameterized fixture declared in a nested namespace while instantiated outside it; moved the fixture declaration to the correct test namespace.
- A rewrite-mode run initially used VERIFY because CMake cached `rewrite` in lowercase while the test target compared against uppercase. The test target now uses the normalized cache variable. That run also exposed incorrect fake replacement-pointer and stack shadow-space setup; the fixture state now seeds both the replacement address and the phase-specific argument slots.
- Initial qsort records used repeated comparator operands. Replaced them with the deterministic adjacent-swap order, modeled writes between comparator stops, and asserted both the complete unsorted BASE and sorted target LEAVE.
- Review found passthrough handling could move the last checkpoint past an unrecorded writable change. It now validates the after-call memory but retains the prior recorded checkpoint; a regression scenario proves the final delta retains passthrough changes.
- Review found the serializer did not reject all dangling boundary cells, overrun extents, duplicate aliases/bindings, or invalid write-cell declarations. Added semantic checks before JSON is returned.
- One early patch command used a relative path and briefly created an unrelated new file in the main checkout. That exact file was removed immediately; the implementation and report are only in this worktree, and the main checkout's pre-existing changes were not modified.

## Validation

- `build.bat test_snapshots` — focused service library build passed in approximately 4.295s.
- `build.bat test_snapshots --test --snapshot-mode=rewrite` — generated/reviewed all 17 complete JSON baselines and passed both registered CTest entries; final rewrite run passed in 19.740s. Earlier failed attempts are recorded above and below.
- `build.bat test_snapshots --test --snapshot-mode=verify` — final full focused snapshot suite passed: `schema_snapshot_tests` and `test_snapshot_fixture`, 2/2 CTest entries. Final run took 18.176s including CMake reconfiguration and incremental compilation; the CTest execution itself took 0.17s.
- The recorder suite contains 21 GoogleTest cases: 17 parameterized fixture snapshots and four validation/schema tests. The standalone native fixture executable also runs every fixture wrapper.
- Parsed the qsort golden as JSON and confirmed BASE is `2900000007000000170000000900000012000000`, there are ten comparator records and six nonempty caller deltas, and target LEAVE is `0700000009000000120000001700000029000000`.
- Both published JSON Schema files parse as JSON. The exact golden comparisons verify complete serializer text in VERIFY mode.
- `git diff --check` — passed with no output. Final status contains only core, service, tests, documentation, and build-wrapper changes; SDK and runtime paths are unchanged.
- No complete project build or unrelated suite was run; the task requested a focused service and explicitly deferred SDK/runtime work.

## Performance and Process Reflection

- Total wall-clock duration: 36m32s, from the report start at 17:15:59 UTC through the final verification at approximately 17:52 UTC.
- Estimated task time: about 9 minutes investigating the prior plan, contracts, and existing recorder code; about 22 minutes implementing and reviewing modules, tests, documentation, and goldens; about 3m23s waiting for the recorded build/test commands; the remainder was diff review and report maintenance.
- Nine build/test commands in this work segment took 8.100s, 18.719s, 23.731s, 18.748s, 12.190s, 20.822s, 18.189s, 19.740s, and 18.176s. The first three failed (fixture module compile, parameterized test compile, then missing baselines plus two fake-state setup errors); the final six passed. The earlier focused target attempts took 6.657s, 1.778s, 12.105s, 2.538s, 3.945s, approximately 4.944s, and approximately 7.922s before the focused service build passed in approximately 4.295s.
- Seven CTest executions ran during iteration: one failed while setup/golden issues were still present, and six passed. Each selected only the two snapshot CTest entries; the schema suite completed in roughly 0.1s and the native fixture smoke test in roughly 0.01s per run.
- Switching between REWRITE and VERIFY caused the wrapper to reconfigure CMake and recheck vcpkg each time; dependencies were already installed, so no package download or setup retry occurred. This accounted for most of the final command wall time; the actual CTest work was short.
- No parallel agents, worktree conflicts, rebases, or blocked files occurred. The one transient wrong-checkout file creation was removed immediately and did not enter this worktree's final status.
- A similar task would be faster by configuring snapshot mode once per build tree and avoiding repeated REWRITE passes after the qsort golden is first reviewed. Focused target selection kept the compile graph limited to the changed core, service, and test modules.

## Final Outcome

- Completed: provider-neutral core capture/execution contracts; schema-driven snapshot service; checked JSON format and schema documents; telemetry; native fixtures; scripted-provider coverage for 17 scenarios; and complete-text JSON goldens.
- Completed validation: final focused build and VERIFY test run passed, with the qsort unsorted BASE and sorted LEAVE explicitly checked.
- Intentionally deferred per user direction: SDK and runtime changes, including concrete DbgEng/TTD adapters and test replay/mock injection. Providers must implement the optional execution facet before the service can record real target sessions; the tests use a scripted provider to validate the service contract without modifying deferred layers.
- Remaining work is limited to the later provider integration and replay/mock harness when SDK/runtime work is authorized.
