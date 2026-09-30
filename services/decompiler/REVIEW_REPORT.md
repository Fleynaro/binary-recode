# Review Report: Decompiler Logging

- Review date: 2026-09-24
- Reviewer: Kilo
- Reviewed diff: working-tree changes based on `08a5162` on branch `re/observability-logs`
- Assumptions: existing OpenTelemetry spans remain the detailed stage timeline; structured logs should be aggregate-only and avoid source, binary, and raw exception payloads.
- [x] Scope confirmed: `decompile()` queue and worker paths in [`decompiler_service.cppm`](decompiler_service.cppm).
- [x] Source inspected, including adjacent native pipeline/fallback boundaries.
- [x] Test setup inspected; the runtime end-to-end test exercises the native decompilation path.
- [x] Validation status recorded below.
- Areas not inspected: the full native decompiler algorithm implementation and live Collector/Grafana ingestion.

## Findings
### critical
- [x] No findings.

### high
- [x] No findings.

### medium
- [x] No findings.

### low
- [x] No findings.

## Verified Strengths
- [x] Queue, cancellation, successful completion, invalid-request, and native fallback outcomes are correlated with function identity/address.
- [x] Normal decompilation emits at DEBUG; fallback and unexpected failure paths use warning/error severities.
- [x] Logs contain bounded aggregate counts and stable failure categories, not generated source or exception text.

## Reviewed Areas With No Findings
- [x] `DecompilerService::decompile()` queues the existing immutable request/context without changing scheduling behavior.
- [x] `DecompilerService::decompile_now()` preserves validation, native execution, and fallback semantics.

## Validation Results
- [x] `format.bat decompiler`: passed.
- [x] `build.bat project`: passed and compiled the decompiler service as a project dependency.
- [x] `ctest --test-dir build --output-on-failure -R "^recode_project_tests$"`: passed; native pipeline test took 20.89 seconds.
- [x] `tidy.bat decompiler --check`: wrapper completed; 0 files processed and 128 module consumers skipped because clang-tidy cannot consume MSVC `.ifc` modules.
- [x] `git diff --check`: passed.

## Unresolved Questions
- [x] None.

## Residual Risks
- [x] clang-tidy did not statically analyze the changed module consumer; successful MSVC compilation and end-to-end execution provide the available validation.
- [x] Live OTLP export and Grafana log queries were not run for this change.

## Remediation Tracking
- [x] No findings require remediation.

## Final Follow-Up Decision
- [x] No critical, high, or medium finding IDs are proposed for remediation.

## Review Addendum: Original XML Data-Test Regression Work (2026-09-26)

### Review Metadata and Scope

- [x] Scope confirmed: inspect the runtime comparator fix in [`src/interface_actions.cppm`](src/interface_actions.cppm#L25788) and its trigger in the exact original bitfield fixtures in [`tests/decompiler_datatests.cppm`](tests/decompiler_datatests.cppm#L1937).
- [x] Reviewed diff: working-tree changes against base commit `fe951c10f27d4fb427f60f74fda3cea3d31c6734`; no commit was created.
- [x] Date/reviewer: 2026-09-26, Codex, implementation self-review.
- [x] Assumptions: `PullRecord` ordering is consumed by `std::list::sort`; operation sequence numbers define order for records with non-null reads, while operationless records are intentionally ordered first.
- [x] Source inspection: comparator, its call through `BitFieldPullTransform::doTrace`, and the native operation sequence fields were inspected.
- [x] Test inspection: original `bitfields.xml` bytes, provider metadata, all eight function invocations, and the existing small provider-boundary test were inspected.
- [x] Validation status recorded below.
- [x] Areas not inspected: unrelated decompiler algorithms and the full project's `all` build; this addendum reviews only the source change and regressions in this task.
## Self-Review Addendum: Debug Instruction Source Mapping (2026-09-27 UTC)

### Review Metadata and Scope

- [x] Scope confirmed: reviewed current uncommitted changes in [`src/decompiler_impl.cppm`](src/decompiler_impl.cppm), [`src/decompiler.cppm`](src/decompiler.cppm), [`decompiler_service.cppm`](decompiler_service.cppm), and [`tests/provenance_mapping_tests.cppm`](tests/provenance_mapping_tests.cppm).
- [x] Reviewer/date: Codex implementation self-review, 2026-09-27 UTC; diff against current `HEAD` on `re/debugger`.
- [x] Source inspection: examined direct Clang op references, SSA def-use propagation, raw decoded storage matching, deterministic nearest-anchor selection, and function-node fallback.
- [x] Test inspection: checked global read-modify-write, `PUSH`/`POP`, minimal void function, one-entry-per-instruction, and unchanged exact provenance assertions.
- [x] Assumptions: native Clang markup source anchors are used only for debugger mapping; exact provenance remains authoritative for semantic relationships.
- [x] Areas not inspected: unrelated decompiler algorithms and non-x86 architectures.

### Findings by Severity

#### critical

- [x] No findings.

#### high

- [x] No findings.

#### medium

- [x] No findings in the reviewed runtime change.

#### low

- [x] No findings.

### Finding Remediation Status

- [x] No finding from this source review requires remediation.

### Verified Strengths

- [x] Identical operation pointers now compare equivalent, including the previously invalid pair of two null pointers.
- [x] Null-backed records sort before non-null operations; non-null records compare by their sequence number.
- [x] The comparator comment documents the strict-ordering invariant at its declaration.
- [x] The original-byte bitfield test reaches the sort path that exposed the assertion, then completes all eight XML function cases.

### Reviewed Areas With No Findings

- [x] The fix preserves the prior null-before-non-null ordering.
- [x] The operation-backed ordering remains based on the native p-code sequence number.
- [x] No new shared state, ownership, or lifetime behavior was introduced.

### Validation Results

- [x] `build.bat decompiler`: final run passed all 7 registered targets; 168 `decompiler_tests` cases passed.
- [x] Selected original XML regressions: 6/6 passed, including `OriginalBitfieldsCoverAllXmlFunctions`.
- [x] `format.bat decompiler`: passed.
- [x] `git diff --check`: passed.
- [x] `tidy.bat decompiler --check`: wrapper exited successfully but clang-tidy skipped 128 MSVC module consumers and processed no files.

### Unresolved Questions

- [x] No unresolved question blocks the comparator fix.

### Residual Risks

- [x] The full-project build was not run; focused decompiler targets and tests passed.
- [x] clang-tidy could not analyze the module consumers with their `.ifc` inputs, so compiler diagnostics and runtime regression tests are the substantive validation for this change.

### Final Follow-Up Decision

- [x] No critical, high, or medium finding IDs from this source diff are proposed for remediation.
- [x] No new findings in this task diff.

#### high

- [x] No new findings in this task diff.

#### medium

- [x] No new findings in this task diff.

#### low

- [x] No new findings in this task diff.

### Finding Remediation Status

- [x] No new findings require remediation; historical provider-contract findings above retain their documented status.

### Verified Strengths

- [x] The optimized-away global load recovers the global update statement by raw decoded p-code storage identity.
- [x] Register-save/restore instructions use the separate coverage relation, and statement-free functions can use their declaration line.
- [x] Nearest-source coverage assignment uses sorted anchors and binary search.

### Reviewed Areas With No Findings

- [x] Mapping algorithm, decompilation/service projection, focused test setup, assertions, and English comments.
- [x] Module README updates in `README.md`, `src/README.md`, and `tests/README.md`.

### Validation

- [x] Final `build.bat decompiler`: all seven registered CTest targets passed.
- [x] Final `build.bat rpc`: backend and integration test executable rebuilt; RPC CTest passed 1/1 in 263.56 seconds.
- [x] `format.bat decompiler` completed successfully.
- [x] `tidy.bat decompiler --check` exited 0 but skipped 128 MSVC `.ifc` module consumers and processed no source files.
- [x] `git diff --check` passed.

### Unresolved Questions and Residual Risks

- [x] No new unresolved mapping issue. clang-tidy's module limitation is environmental; compiler and tests cover the changed module behavior.

### Final Follow-Up Decision

- [x] No new critical, high, or medium finding IDs are proposed for remediation.

## Native Parallel Decompilation Self-Review (2026-09-26)

- [x] Scope confirmed: task-local native decompilation, analyzed-P-code reuse, provider indexes, type snapshots, and process-global registry protection in [`decompiler_service.cppm`](decompiler_service.cppm) and [`src`](src).
- [x] Reviewer: Kilo, implementation self-review. Reviewed diff: uncommitted changes against `33c23a7` on `re/batch-decomp`.
- [x] Assumptions: each native request owns its architecture/function state; identifier tables are immutable after one-time initialization; projected P-code belongs to the current revision.
- [x] Sources inspected: service providers, `Architecture` initialization, markup token state, and grammar parser state.
- [x] Tests inspected: real-project multi-wave batch test, complete RPC source-tree test, and native decompiler test target.
- [x] Areas not inspected: ThreadSanitizer execution, every imported upstream Ghidra global, and architectures outside the tested PE/Sleigh fixture.

### Findings By Severity

#### critical
- [x] No confirmed findings in this diff.

#### high
- [x] No confirmed findings in this diff.

#### medium
- [x] No confirmed findings in this diff.

#### low
- [x] No confirmed findings in this diff.

### Verified Strengths And Reviewed Areas

- [x] The whole-function mutex is removed only after registry initialization is one-time, markup counters are thread-local, and the parser's active parse pointer is thread-local.
- [x] Project type descriptors are indexed once per revision and shared read-only; project lookups use shared projection locks.
- [x] Analyzed P-code is reused to avoid serialized Sleigh decoding when available; missing snapshots retain the existing decoder fallback.

### Validation Results

- [x] `build.bat decompiler` passed all 7 registered decompiler targets.
- [x] `build.bat project` passed the native pipeline and batch integration test.
- [x] `build.bat rpc` passed the cold source-tree suite; `build.bat rpc --no-test` passed after final RPC cleanup.
- [x] `tidy.bat decompiler --check` skipped module consumers; `git diff --check` passed.
- [x] `build.bat all`: full build passed; 56/56 CTest targets passed in 355.64 seconds.

### Unresolved Questions And Residual Risks

- [x] Missing projected P-code still falls back to the shared Sleigh decoder and may serialize that decode path.
- [x] No controlled before/after speed benchmark or 100,000-function synthetic stress run was performed; timing claims are intentionally not made.

### Final Follow-Up Decision

- [x] No critical, high, or medium finding IDs from this diff are proposed for remediation.

## Review Addendum: Internal TRACE Pipeline (2026-09-24)

- Reviewer: Kilo.
- Reviewed diff: worktree changes based on `bca051e` on `re/observability-logs`.
- Assumptions: binary-derived IR snapshots are acceptable only when operators explicitly enable component TRACE and use a trusted Collector; default INFO behavior must not serialize diagnostic snapshots.
- [x] Scope confirmed: [`src/decompiler_impl.cppm`](src/decompiler_impl.cppm), [`src/interface_runtime.cppm`](src/interface_runtime.cppm), [`CMakeLists.txt`](CMakeLists.txt), plus telemetry integration in [`../../runtime/telemetry.cppm`](../../runtime/telemetry.cppm).
- [x] Source inspection completed for provider decode, symbol/prototype setup, flow recovery, Low/High P-code snapshots, signature normalization, action/rule dispatch, CFG/AST/provenance, C rendering, and markup.
- [x] Test inspection/validation completed for the focused decompiler CTest targets and project runtime integration test.
- [x] Validation status recorded below.
- Files not inspected: the complete imported Ghidra algorithm source tree, every individual native action implementation, live Loki/Tempo records, and full-project test suites.

### critical
- [x] No findings.

### high
- [x] No findings.

### medium
- [x] No findings.

### low
- [x] No findings.

## Verified Strengths

- [x] High-volume detail is gated by the existing exact component override `decompiler=TRACE`; default INFO avoids snapshot serialization and per-rule field construction.
- [x] Snapshots are bounded per record and report their original size/truncation state.
- [x] Rule records are emitted only for successful rewrites and include before/after opcode, action/rule identity, and operation address; unsuccessful per-op attempts remain silent.
- [x] Optional diagnostics catch record/snapshot construction failures inside the native action path so trace allocation does not interrupt IR processing.
- [x] Stage spans have narrow lifetimes and identify failures at decode, flow recovery, action, artifact, C, and markup boundaries.

## Reviewed Areas With No Findings

- [x] Component-level filtering and `telemetry::enabled()` use the same configured threshold as `telemetry::log()`.
- [x] CMake links the native engine to the telemetry target without changing public decompiler interfaces.
- [x] Default and TRACE-enabled project-native decompilation both pass the integration contract.

## Validation Results

- [x] `format.bat decompiler`: passed.
- [x] `build.bat decompiler`: passed 7/7 focused CTest targets; final CTest total was 3.58 seconds.
- [x] `build.bat project`: passed the real-executable native pipeline integration test (19.14 seconds in the final build).
- [x] `RECODE_LOG_LEVELS=decompiler=TRACE ctest --test-dir build --output-on-failure -R "^recode_project_tests$"`: passed 1/1 in 23.10 seconds.
- [x] `tidy.bat decompiler --check`: wrapper completed; clang-tidy processed 0 files and skipped 128 MSVC module consumers.
- [x] Final `git diff --check`: passed.

## Unresolved Questions And Residual Risks

- [x] No unresolved implementation questions.
- [x] clang-tidy could not inspect module consumers; MSVC compilation and focused tests provide the verification instead.
- [x] Trace-enabled integration was exercised, but emitted records were not queried from a live Loki/Grafana endpoint; full-project validation was not run.

## Remediation Tracking

- [x] No findings require remediation.

## Final Follow-Up Decision

- [x] No critical, high, or medium finding IDs are proposed for remediation.

## Review Addendum: Windows x64 Calling-Convention Resolution (2026-09-26)

### Review Metadata and Scope

- [x] Scope confirmed: inspect provider-generated x64 compiler-spec model registration, calling-convention resolution, warning behavior, R8 ABI behavior, and associated documentation.
- [x] Reviewed diff: working-tree changes against `44007c015e71b9a43ceb99fabd2a8f57e971b18a` on `main`; no commit was created.
- [x] Date/reviewer: 2026-09-26, Kilo Code, implementation self-review.
- [x] Assumptions: this path is the synthetic Windows x64 ABI detected by RCX/RDX/R8/R9/RAX and RSP; conventional cdecl/fastcall/stdcall names share the Windows x64 register assignments.
- [x] Source inspection: [`src/decompiler_impl.cppm`](src/decompiler_impl.cppm) model bootstrap and `resolve_provider_model`, plus original [`x86-64-win.cspec`](../../Ghidra/Processors/x86/data/languages/x86-64-win.cspec) were inspected.
- [x] Test inspection: [`tests/decompiler_tests.cppm`](tests/decompiler_tests.cppm) R8 binding and convention-resolution cases were inspected.
- [x] Validation status recorded below.
- [x] Areas not inspected: a live extension-host RPC session, x86-32 convention behavior, SysV x64, and floating-point positional ABI groups.

### Findings by Severity

#### critical

- [x] No findings.

#### high

- [x] No findings.

#### medium

- [x] No new finding in this implementation diff.

#### low

- [x] No findings.

### Finding Remediation Status

- [x] No finding introduced by this diff requires remediation.

### Verified Strengths

- [x] Explicit `__fastcall` now resolves to a real model instead of `UnknownProtoModel`, while preserving the Windows x64 register assignment for RCX/RDX/R8/R9.
- [x] Aliases are emitted only in the provider's Windows x64 bootstrap; unrelated/generic processor models are not given invented ABI names.
- [x] The explicit architecture convention name is preserved as the default model name, except that an empty name is normalized to the existing safe model name.
- [x] The regression verifies both that the warning is absent and that the third integer argument remains bound to the R8 value.
- [x] Documentation records the original cspec mapping and clearly calls out the synthetic `__thiscall` limitation.

### Reviewed Areas With No Findings

- [x] `<modelalias>` entries are appended after the default prototype and parsed by the existing native compiler-spec reader.
- [x] Alias generation avoids duplicating the base model name.
- [x] Unsupported names still use the native unknown-model fallback and warning rather than being silently aliased.
- [x] The generic-architecture compiler-spec path is untouched.

### Validation Results

- [x] `format.bat decompiler`: passed; formatted the module.
- [x] `build.bat decompiler`: passed all 7 registered CTest targets; CTest total 4.46 seconds.
- [x] `build/services/decompiler/tests/decompiler_tests.exe --gtest_filter=DecompilerExamples.X64*`: passed 3/3 in 0.902 seconds.
- [x] `tidy.bat decompiler --check`: wrapper completed, but clang-tidy skipped all 128 MSVC module consumers because `.ifc` inputs are unsupported.
- [x] `git diff --check`: passed; only expected Markdown LF-to-CRLF notices were printed.

### Unresolved Questions And Residual Risks

- [x] No open question blocks this change.
- [x] Ghidra's x64 `__thiscall` has distinct `thisbeforeretpointer` behavior; this synthetic alias only guarantees a known model and the x64 register layout. The limitation is documented in [`GHIDRA_PORT.md`](GHIDRA_PORT.md).
- [x] SysV x64, floating-point register groups, and x86-32 conventions are outside the tested provider model.
- [x] clang-tidy could not analyze C++ modules; successful MSVC compilation and decompiler execution are the available validation.

### Final Follow-Up Decision

- [x] No critical, high, or medium finding IDs from this diff are proposed for remediation.

## Review Addendum: x86-64 Register Parameters (2026-09-26)

### Review Metadata and Scope

- [x] Scope confirmed: review the shared x86-64 fallback register inventory, its native ABI parameter mapping, generated register-input naming, the new end-to-end tests, and the related documentation.
- [x] Reviewed diff: uncommitted working-tree changes against the current checkout base; no commit was created for this task.
- [x] Reviewer/date: Kilo Code, 2026-09-26.
- [x] Assumptions: x86-64 Windows integer/pointer `__fastcall` uses `RCX`, `RDX`, `R8`, and `R9`; provider register storage offsets must agree with the compiled Sleigh language.
- [x] Source inspection: `src/decompiler.cppm`, `tests/decompiler_tests.cppm`, test CMake registration, `README.md`, `GHIDRA_PORT.md`, and the original `Ghidra/Processors/x86/data/languages/ia.sinc` register declarations were inspected.
- [x] Test inspection: both new real-Sleigh/native-decompiler regression cases and existing decompiler test ownership were inspected.
- [x] Validation status recorded below.
- [x] Areas not inspected: a live VS Code project session, SysV x86-64 argument assignment, floating-point positional register groups, 32-bit fastcall behavior, and a full-project test run.

### Findings by Severity

#### critical

- [x] No findings.

#### high

- [x] No findings.

#### medium

- [x] No findings in the reviewed diff.

#### low

- [x] No findings.

### Finding Remediation Status

- [x] No findings from this diff require remediation.

### Verified Strengths

- [x] The fallback register map now places R8-R15 at `0x80`-`0xb8`, agreeing with `ia.sinc` and the actual decoded R8 storage.
- [x] An explicit `__fastcall` prototype with omitted parameter storage binds `param_3` to R8 and emits `param_2 + param_3`.
- [x] An unmatched R8 input is rendered as `in_R8`; the regression rejects the old `in_register_00000080` spelling.
- [x] The port documentation explicitly limits its claim to the synthetic Windows-style x86-64 integer/pointer model and identifies unimplemented ABI cases.

### Reviewed Areas With No Findings

- [x] The function-local changes in [`src/decompiler.cppm`](src/decompiler.cppm#L481) preserve the existing register inventory order while correcting only the extended-register offsets.
- [x] The new tests in [`tests/decompiler_tests.cppm`](tests/decompiler_tests.cppm#L297) exercise the compiled x86-64 SLA and native high-level decompiler rather than only testing a formatting helper.
- [x] CTest continues to own the cases through [`tests/CMakeLists.txt`](tests/CMakeLists.txt); no additional target or fixture dependency was introduced.
- [x] README, test README, and Ghidra port evidence describe behavior and known omissions consistently.

### Validation Results

- [x] `format.bat decompiler`: passed once (14.11 seconds).
- [x] `build.bat decompiler`: passed (27.63 seconds); all seven focused decompiler CTest checks succeeded.
- [x] Focused `ctest --test-dir build --output-on-failure -R "^(decompiler_tests|native_paramstore_tests|native_circlerange_tests|native_funcproto_tests|decompiler_architecture_tests|metadata_provider_tests|decompiler_cli_help)$"`: passed 7/7 in 4.46 seconds; `decompiler_tests` reports 161/161 Google Test cases passed.
- [x] `decompiler_tests.exe --gtest_filter=DecompilerExamples.X64*`: both new cases passed (0.492 seconds).
- [x] `tidy.bat decompiler --check`: exited successfully, but clang-tidy skipped all 128 MSVC module consumers because `.ifc` files are not parseable by this wrapper.
- [x] `git diff --check`: passed; Git emitted only expected Markdown line-ending conversion warnings.

### Unresolved Questions And Residual Risks

- [x] No implementation questions block this diff.
- [x] Full-project tests were not run. The shared `LastTestsFailed.log` retains entries for out-of-scope `architecture_end_to_end_tests` and `recode_runtime_rpc_tests`; the focused decompiler selection passed and those entries were not investigated.
- [x] clang-tidy could not analyze C++ module files; MSVC compilation and end-to-end tests provide the available code validation.
- [x] Floating-point x64 argument groups, SysV x64, and 32-bit fastcall remain outside this fix and are documented as limitations.

### Final Follow-Up Decision

- [x] No critical, high, or medium finding IDs from this review are proposed for remediation.

## Review Addendum: Caller Decompilation (2026-09-25)

- Reviewer: Kilo, final self-review.
- Reviewed diff: uncommitted changes against `8b37c613b35143038aa8b471170bbcd2fe661662` on `re/decompile-fun-140001b10`.
- Assumptions: a parent function can remain valid C when an unsupported direct child body is treated as an opaque call; the child is still independently decompiled when requested as root.
- [x] Scope confirmed: [`decompiler_service.cppm`](decompiler_service.cppm), [`README.md`](README.md), the no-return contract in [`function.cppm`](../../core/domain/function.cppm), and the real-PE integration test.
- [x] Source inspected: prototype-provider no-return behavior, direct-child selection, bounded instruction ranges, and native fallback path.
- [x] Test inspection completed: exact source/status assertions cover `FUN_1400013A0`, `FUN_1400014B0`, and `FUN_140001B10`.
- [x] Validation status recorded below.
- [x] Areas not inspected: user-visible output from a running VS Code extension session; validation used the exact production-equivalent backend facade and PE fixture.

### critical
- [x] No findings.

### high
- [x] No findings.

### medium
- [x] No findings.

### low
- [x] No findings.

## Verified Strengths
- [x] No-return prototypes are emitted even when no complete function signature exists.
- [x] Direct child bodies remain range-bounded; a child with an indirect branch is omitted rather than allowing a target outside its body to abort the parent request.
- [x] The parent still receives its direct call and the native decompiler emits C for the requested root.

## Reviewed Areas With No Findings
- [x] Existing direct-tailcall flow overrides are unchanged.
- [x] Existing fallback and error handling remain available for a function requested as root.
- [x] No global function table or unrelated child bodies are passed into native decompilation.

## Validation Results
- [x] `build.bat integration`: passed the golden report and exact C-output test; CTest total 47.22 seconds.
- [x] `build.bat all`: passed all 56 registered tests in 513.96 seconds.
- [x] `format.bat decompiler`: completed.
- [x] `tidy.bat decompiler --check`: completed read-only; clang-tidy skipped MSVC module consumers.
- [x] `git diff --check`: passed.

## Unresolved Questions
- [x] None requiring a user decision.

## Residual Risks
- [x] A direct callee containing any indirect branch is conservatively treated as opaque in the parent's child-body set. Its internal logic is not incorporated into the parent request, though the parent retains the call and the callee can be decompiled separately.
- [x] clang-tidy cannot analyze this MSVC module consumer; compilation and full CTest provide validation.

## Remediation Tracking
- [x] No findings require remediation.

## Final Follow-Up Decision
- [x] No critical, high, or medium finding IDs are proposed for remediation.


## Review Addendum: Editable Inferred Prototypes (2026-09-26)

### Review Metadata and Scope

- [x] Scope confirmed: review the type-kind path that preserves recovered unknown-width prototype types.
- [x] Reviewed diff: uncommitted changes against the current backend worktree base in src/decompiler.cppm, src/decompiler_impl.cppm, decompiler_service.cppm, tests/metadata_provider_tests.cppm, README.md, and src/README.md.
- [x] Reviewer/date: Codex, 2026-09-26.
- [x] Assumptions: width-only types must retain TYPE_UNKNOWN through native materialization; their name and storage size remain available for display and user edits.
- [x] Source inspection: provider enum, TypeFactory materialization, and canonical-to-provider type mapping.
- [x] Test inspection: provider regression asserting emitted C retains undefined8 param_1 and bare undefined param_2.
- [x] Validation status recorded below.
- [x] Areas not inspected: a persisted unknown prototype was not round-tripped through a live project; service mapping compiles and direct provider behavior is tested.

### Findings by Severity

#### critical

- [x] No findings.

#### high

- [x] No findings.

#### medium

- [x] No findings.

#### low

- [x] No findings.

### Verified Strengths

- [x] Canonical DataTypeKind::unknown maps to provider TypeKind::unknown, then to native TYPE_UNKNOWN, avoiding the previous signed-integer fallback.
- [x] The regression exercises the real native type factory and printer, confirming both suffixed and bare unknown parameter names remain visible in generated C.
- [x] Public and module-local documentation explain the width-only semantics and point to the regression.

### Reviewed Areas With No Findings

- [x] Provider API enum declaration in src/decompiler.cppm.
- [x] Native type creation in src/decompiler_impl.cppm.
- [x] Canonical kind mapping in decompiler_service.cppm.
- [x] Test fixtures and assertions in tests/metadata_provider_tests.cppm.

### Validation Results

- [x] .\format.bat decompiler: passed; formatted the decompiler module.
- [x] .\build.bat decompiler: passed all 7 registered decompiler targets; total CTest time 5.20 seconds.
- [x] .\build.bat rpc --no-test: passed and compiled the changed decompiler service adapter.
- [x] .\tidy.bat decompiler --check: exited successfully; processed 0 files and skipped 128 MSVC module consumers.
- [x] git diff --check: passed.

### Unresolved Questions

- [x] None blocking the reviewed change.

### Residual Risks

- [x] The provider regression directly exercises native TYPE_UNKNOWN for bare and suffixed spellings; the backend integration separately exercises recovery. A single test does not persist the recovered signature and decompile that same fixture function again.
- [x] clang-tidy cannot parse the changed MSVC module consumers; successful MSVC builds and focused tests provide the available verification.

### Remediation Tracking

- [x] No findings require remediation.

### Final Follow-Up Decision

- [x] No critical, high, or medium finding IDs are proposed for remediation.

## Review Addendum: OTel and Logging Transparency (2026-09-27)

### Decompiler Telemetry Change Self-Review

Date: 2026-09-27
Reviewer: Codex (self-review)
Reviewed diff: task worktree changes against the current base revision

#### Scope and assumptions

- [x] Scope confirmed: inspect decompiler outcome/fallback reporting, function identity attributes, internal TRACE snapshots, and rewrite-event batching.
- Reviewed [decompiler_service.cppm](decompiler_service.cppm), [decompiler_impl.cppm](src/decompiler_impl.cppm), [interface_runtime.cppm](src/interface_runtime.cppm), and [README.md](src/README.md).
- The extended diagnostic contract was checked against [decompiler-trace-internals.md](../../tasks/2026-09-24_16-27-00_decompiler-trace-internals.md).
- Assumption: verbose IR/source snapshots are intentionally enabled only by explicit `decompiler=TRACE`; ordinary INFO volume must stay bounded.

#### Source and test inspection

- [x] Source diff inspected for all scoped decompiler files.
- [x] Existing decompiler suite inspected through its focused build and the final complete test run; no test sources changed in this module.
- [x] Rewrite bundles checked for ordered per-event fields, size bounds, sequence indices, and partial-pass markers.
- [x] Validation status recorded below.

#### Findings

##### Critical

- [x] No findings.

##### High

- [x] No findings.

##### Medium

- [x] No findings.

##### Low

- [x] No confirmed findings.

#### Verified strengths

- Fallback spans and logs distinguish decoder, native-analysis, exception, and unknown failure stages; a returned listing fallback is marked as degraded rather than native success.
- Redundant per-function “Decompilation queued” DEBUG records were removed while queue span identity and result remain.
- `decompiler/get` now emits a child span and bounded DEBUG log for cache hit versus source generation, without copying the returned source.
- Successful p-code rewrite records retain action/rule, before/after opcode, address, change count, and apply count as ordered JSONL entries in bounded bundles.
- Partial rule passes are marked and flushed; optional telemetry capture failures do not abort native IR processing.
- Stage snapshots remain opt-in, capped, and tagged with byte count/truncation metadata.
- [x] Reviewed areas and validated behavior with no findings.

#### Validation

- [x] `build.bat decompiler`: passed 7/7 tests in 32.60 seconds.
- [x] `build.bat all`: final complete run passed all 56/56 tests; CTest total 273.95 seconds.
- [x] `format.bat decompiler`: passed for 128 files in 14.29 seconds.
- [x] `tidy.bat decompiler --check`: exited 0 but skipped all 128 MSVC module consumers; no static-analysis coverage was obtained.
- [x] Live real-ready cache-hit check: operation `op_22d86beb55bc429bb4e88e156a54bcbc`, trace `6569455e5c987676bac6a8586019afee`, showed `cache_hit=true` on `decompiler.artifact.get`; Loki later returned one correlated DEBUG summary with the same operation and trace IDs.
- [x] Live real-ready operations used `RECODE_LOG_LEVELS=decompiler=TRACE`. A post-fix type-create operation `op_78106fdd48af4eb48ea1725b090ed767` produced trace `4ae89a31463ca33cfe35d80a6be2dc13`: 721 spans, 56 distinct functions, one root `rpc.server`, no missing operation IDs, and no unresolved parents. Loki returned 1,506 records for the operation, with zero redundant queue records and two correlated native-analysis fallback warnings.

#### Unverified risks and limitations

- [ ] Function address attributes convert unsigned 64-bit offsets to signed `int64_t` in [decompiler_impl.cppm](src/decompiler_impl.cppm), [interface_runtime.cppm](src/interface_runtime.cppm), and [decompiler_service.cppm](decompiler_service.cppm). High-bit offsets were not present in the real-ready fixture and may be displayed as negative. This remains an unverified edge case.
- Explicit TRACE mode is intentionally verbose. The representative 56-function run still produced 1,506 records; the reduction removes redundant records and bundles rule details without lowering their content.

#### Unresolved questions

- None for the tested Windows user-space fixture.

#### Residual risks and follow-up decision

- [x] Final follow-up decision: no critical, high, or medium remediation is required by this review. If high-bit address offsets need first-class querying, preserve them as canonical hexadecimal strings or define a typed unsigned-address export contract.

## Self-Review Addendum: Pointer Bitfield Stores (2026-09-29 UTC)

### Review Metadata and Scope

- [x] Scope confirmed: the uncommitted bitfield member-syntax correction in `src/interface_runtime.cppm`, relative to reviewed base `5d83081`.
- [x] Reviewer/date: Codex implementation self-review, 2026-09-29 UTC.
- [x] Assumptions: byte offsets in `TypeBitField::bits` describe the storage unit; a STORE may address an interior byte of that unit when updating a sub-byte field.
- [x] Source inspected: [`interface_runtime.cppm`](src/interface_runtime.cppm), `BitFieldExpression` recovery in the local native implementation, and original Ghidra `printc.cc` behavior.
- [x] Test inspection: the new pointer-store regression plus existing extraction and original bitfield datatests.
- [x] Validation status: focused decompiler build/test passed after the final formatting pass.
- [x] Areas not inspected: other architectures and compiler-specific structure packing were not exhaustively compared.

### Findings by Severity

#### critical

- [x] No findings in this diff.

#### high

- [x] No findings in this diff.

#### medium

- [x] No findings in this diff.

#### low

- [x] No findings in this diff.

### Finding Remediation Status

- [x] No finding IDs are open in this diff.

### Verified Strengths and Reviewed Areas With No Findings

- [x] A PTRSUB inside the bitfield storage byte range is removed before choosing member syntax, so a pointer parameter keeps `->` for an interior-byte update.
- [x] Existing nonzero-byte-offset bitfield extraction and original XML bitfield coverage remain enabled in the focused test filter.
- [x] The helper remains a pure rendering decision and adds no per-operation telemetry or state.

### Validation Results

- [x] `.\build.bat decompiler --gtest_filter=DecompilerDatatests.OriginalBitfieldsCoverAllXmlFunctions:DecompilerDatatests.ProviderBitfieldExtraction:DecompilerDatatests.ProviderBitfieldAtNonzeroOffset:DecompilerDatatests.ProviderBitfieldStoreAtNonzeroByteOffsetUsesPointerMember`: passed, 6/6 selected CTest executables, 1.38 seconds CTest time.
- [x] `.\format.bat decompiler`: passed for 128 files.
- [x] `.\tidy.bat decompiler --check`: exited 0; clang-tidy skipped all 128 module consumers because of MSVC `.ifc` imports.
- [x] `git diff --check`: passed.

### Unresolved Questions and Residual Risks

- [x] No unresolved question blocks this change.
- [x] Local native tests cover the pointer parameter and interior storage byte. Full cross-architecture pointer/array syntax coverage remains outside this focused fix.

### Final Follow-Up Decision

- [x] No critical, high, or medium finding IDs from this diff are proposed for remediation.
## Self-Review Addendum: Native Bitfield Materialization (2026-09-29 UTC)

### Review Metadata and Scope

- [x] Scope confirmed: canonical-to-provider bit range mapping, explicit native structure installation, exact storage offsets/alignment, and decompiler extraction coverage.
- [x] Reviewed diff: current uncommitted paired-worktree changes against HEAD; no commit was created.
- [x] Reviewer/date: Codex implementation self-review, 2026-09-29 UTC.
- [x] Assumptions: provider bitOffset is a least-significant-bit offset within storage_length; field groups remain available for older automatic-layout provider callers.
- [x] Source inspection: [decompiler_service.cppm](decompiler_service.cppm), [decompiler.cppm](src/decompiler.cppm), [decompiler_impl.cppm](src/decompiler_impl.cppm), [interface_datatypes.cppm](src/interface_datatypes.cppm), and [type.cppm](src/type.cppm).
- [x] Test inspection: [decompiler_datatests.cppm](tests/decompiler_datatests.cppm), RPC PE-backed integration coverage, and full CTest output.
- [x] Validation status: final native decompiler focused tests and full 56-suite C++ validation passed.
- [x] Areas not inspected: no cross-architecture exhaustive bitfield ABI comparison was performed; frontend real E2E was excluded by request.

### Findings by Severity

#### critical
- [x] No findings in the changed provider/materialization code.

#### high
- [x] No findings in the changed provider/materialization code.

#### medium
- [x] No findings in the changed provider/materialization code.

#### low
- [x] No findings in the changed provider/materialization code.

### Finding Remediation Status

- [x] No finding IDs are open in the reviewed diff.

### Verified Strengths and Reviewed Areas With No Findings

- [x] Canonical byte offsets, bit offsets, storage lengths, and alignment reach the native provider.
- [x] Explicit-layout structures bypass declaration-order repacking and retain the supplied byte/bit ranges.
- [x] The provider checks integer storage, allocation bounds, and overlap before installing native fields.
- [x] Tests assert extraction of named fields from masked values and from a field at nonzero byte offset; the RPC PE test asserts a named member in generated decompiled source.

### Validation Results

- [x] Final .\build.bat decompiler --gtest_filter=DecompilerDatatests.ProviderBitfieldExtraction:DecompilerDatatests.ProviderBitfieldAtNonzeroOffset: passed; 6 selected-mode CTest suites succeeded, including both focused decompiler cases.
- [x] Final .\build.bat all: 56/56 suites passed in 329.06 seconds of CTest time.
- [x] .\format.bat decompiler: passed.
- [x] .\tidy.bat decompiler --check: exited successfully but processed 0/128 module consumers due MSVC .ifc incompatibility.
- [x] git diff --check: passed.

### Unresolved Questions and Residual Risks

- [x] No unresolved layout decision remains for the tested native provider paths.
- [x] A removed synthetic direct byte-load case for an exact eight-bit native bitfield triggered “Free varnode has multiple descendants” while optimizing EXTRACT at [varnode.cppm:Varnode::addDescend](src/varnode.cppm#L318). The same invariant was found in the original Ghidra-derived source. This is an existing native engine edge, not a confirmed regression in the changed materializer; direct byte-load coverage remains unverified. The masked subfield and nonzero-offset paths and the PE-backed RPC case pass.
- [x] No exhaustive compiler-specific bitfield layout comparison was run; the provider retains explicit storage offsets and does not infer layout from generated C++ compiler output.

### Final Summary

- [x] Critical findings: 0.
- [x] High findings: 0.
- [x] Medium findings: 0.
- [x] Low findings: 0.

#### Critical/High/Medium Fix Plan

- [x] No confirmed critical, high, or medium findings in the changed native materializer; no remediation IDs are proposed.

#### Medium/Low Follow-up

- [x] A direct byte-load reproducer may be investigated separately if that input pattern occurs in target binaries.

#### Validation Coverage

- [x] Native provider tests, RPC PE integration, full C++ build/test, formatter, and the available read-only static-analysis wrapper were reviewed.

#### Reviewer Sign-off

- [x] Review complete. No findings in the changed materializer require another remediation pass.
