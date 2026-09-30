# Debugger Domain Review

## Review Metadata

- **Date:** 2026-09-16
- **Reviewer:** Kilo, independent review pass
- **Scope:** [`debugger.cppm`](debugger.cppm) and its fit with the generic debugger contract.
- **Reviewed state:** Current working-tree implementation; no source or test implementation changes were made.
- **Assumptions:** Domain values must remain backend-neutral and support non-Windows, remote, multi-architecture targets.

## Review Status

### Post-review implementation update

Register values now carry explicit byte order and refuse numeric interpretation when it is unknown; memory reads carry requested/transferred sizes and completeness. Process/thread ownership and richer region/exit metadata remain open.

- [x] Scope confirmed for debugger value/domain types.
- [x] All identity, state, register, memory, stack, module, breakpoint, watchpoint, exception, event, and request values inspected.
- [x] Generic-contract consumers and the DbgEng mapping were compared.
- [x] No implementation changes made during review.

## critical

No findings.

## high

### HIGH-DOMAIN-001: Register value conversion hard-codes little-endian interpretation

- **Status:** [x] Remediated for numeric interpretation; non-little-endian values now return no numeric helper result instead of being reversed
- **Source:** [`debugger.cppm:129-145`](debugger.cppm#L129-L145), especially `RegisterValue::unsigned_value()`.
- **Component:** Generic register value domain.
- **Technical evidence:** `unsigned_value()` shifts byte `index` by `index * 8`, explicitly treating every register as little-endian. No endianness field exists in the domain.
- **Expected behavior:** A cross-platform debugger value must either carry target endianness/architecture or avoid interpreting opaque bytes as an integer in the generic domain.
- **Actual behavior:** A big-endian backend can return correct raw bytes but the provided integer helper returns a reversed value.
- **Impact:** Register comparisons and consumers can make incorrect decisions on big-endian targets; this violates the stated cross-platform contract.
- **Reproduction/failure scenario:** Return bytes `{0x01, 0x02}` for a big-endian 16-bit register. The helper returns `0x0201` instead of `0x0102`.
- **Root cause:** The helper encoded the current x64/Windows assumption directly into a reusable domain type.
- **Recommended fix:** Add target byte order to architecture/session metadata and require it for numeric conversion, or remove the numeric helper from the backend-neutral value type.
- **Regression risks:** Existing x64 callers should preserve little-endian behavior through explicit target metadata.
- **Relevant tests/validation:** No test covers endianness or non-x64 register values.

## medium

### MEDIUM-DOMAIN-001: Thread and module values cannot express process ownership

- **Status:** [ ] Remediation required
- **Source:** [`debugger.cppm:104-114`](debugger.cppm#L104-L114) and [`debugger.cppm:148-158`](debugger.cppm#L148-L158).
- **Component:** `Thread` and `Module` snapshots.
- **Technical evidence:** `Thread` has only `ThreadId`, name, state, current flag, and optional IP. `Module` has name/path/base/size/symbol flag. Neither carries `ProcessId`.
- **Expected behavior:** In a session capable of multiple processes, every thread and module snapshot should identify its owning process or be returned from a request whose process scope is immutable and explicit.
- **Actual behavior:** The values cannot be safely correlated with the process list if a backend exposes more than one process.
- **Impact:** Consumers can associate a thread/module with the wrong process and remote/multi-process backends cannot provide complete snapshots.
- **Reproduction/failure scenario:** Enumerate two inferiors with identical module names and thread IDs scoped per inferior; the returned values have no process association.
- **Root cause:** Domain values assume the session's implicit current process.
- **Recommended fix:** Add process ownership to `Thread`/`Module` or enforce a typed process-scoped snapshot wrapper in the contract.
- **Regression risks:** Existing single-process initialization can default the process field to the current process.
- **Relevant tests/validation:** Current tests only use one local process and do not compare ownership metadata.

### MEDIUM-DOMAIN-002: Memory-region model loses important target mapping state

- **Status:** [ ] Remediation recommended
- **Source:** [`debugger.cppm:160-173`](debugger.cppm#L160-L173).
- **Component:** `MemoryRegion`.
- **Technical evidence:** The value contains booleans for readable/writable/executable and a free-form name, but no committed/free/reserved state, guard/copy-on-write flags, allocation base, source/module association, or partial-query status.
- **Expected behavior:** A generic memory map should preserve enough semantic state for a debugger UI or remote consumer to distinguish mapped, reserved, inaccessible, guarded, and file-backed regions.
- **Actual behavior:** Backends must collapse those states into booleans or strings.
- **Impact:** Memory inspection and breakpoint placement decisions lose information, especially on Windows virtual memory and remote sparse maps.
- **Reproduction/failure scenario:** Query a guarded or reserved region and observe that the model cannot represent the distinction from an ordinary inaccessible region.
- **Root cause:** The model was reduced to permissions and a label.
- **Recommended fix:** Add a generic region state/protection enum and optional allocation/module metadata without exposing OS flags.
- **Regression risks:** Existing boolean consumers can derive their values from the richer state.
- **Relevant tests/validation:** No test calls `memory_regions()`.

### MEDIUM-DOMAIN-003: Snapshot exit and symbol metadata are too weak for diagnosis

- **Status:** [ ] Remediation recommended
- **Source:** [`debugger.cppm:91-101`](debugger.cppm#L91-L101), [`debugger.cppm:148-158`](debugger.cppm#L148-L158), and [`debugger.cppm:216-222`](debugger.cppm#L216-L222).
- **Component:** `Process`, `Module`, and `DebugException` values.
- **Technical evidence:** `Process.exit_code` is only an optional signed integer; there is no termination/signal description. `Module.symbols_loaded` is one boolean with no symbol state/error. `DebugException` has one numeric code and description but no exception parameters or access type.
- **Expected behavior:** A backend-neutral snapshot should preserve common diagnostic distinctions while allowing backend-specific detail to remain opaque.
- **Actual behavior:** Signals, termination reasons, unresolved-symbol states, exception parameters, and memory access faults cannot be represented.
- **Impact:** Exit/exception reporting is lossy for POSIX and remote backends and weak for Windows first/second chance analysis.
- **Reproduction/failure scenario:** A SIGSEGV with fault address and access type or a process terminated by signal 9 must be flattened into a signed integer/description.
- **Root cause:** The domain model only captured the fields used by the initial DbgEng fixture.
- **Recommended fix:** Add generic optional exit/exception detail structures with capability-safe fields and preserve unknown values explicitly.
- **Regression risks:** Consumers should handle absent optional detail.
- **Relevant tests/validation:** The exception test checks only numeric code and first-chance; no exit detail test exists.

## low

### LOW-DOMAIN-001: `EventPayload` permits kind/payload mismatches

- **Status:** [ ] Remediation recommended
- **Source:** [`debugger.cppm:248-333`](debugger.cppm#L248-L333).
- **Component:** `DebugEvent` representation.
- **Technical evidence:** `DebugEvent` stores an independent `EventKind` and `std::variant` payload, including `std::monostate`, with no constructor invariant or validator ensuring the kind matches the variant alternative.
- **Expected behavior:** A translated event should be impossible or difficult to construct with contradictory kind and payload.
- **Actual behavior:** Any code can create `EventKind::exception` with a `ModuleLoadedEvent`, and consumers must defensively inspect both fields.
- **Impact:** Low-level event consumers can misinterpret notifications.
- **Reproduction/failure scenario:** Construct the mismatched aggregate directly; it compiles and is accepted by the type system.
- **Root cause:** The event kind was duplicated beside a flexible variant for convenience.
- **Recommended fix:** Derive kind from the variant or provide validated event constructors.
- **Regression risks:** Existing aggregate initialization may need migration.
- **Relevant tests/validation:** No event payload invariant test exists.

## Verified Strengths

- [x] Native handles, HRESULTs, Windows structs, and DbgEng constants are absent from the domain module.
- [x] Process and thread identities are opaque strings rather than direct OS/DbgEng index types.
- [x] Address values retain named address spaces through the existing core `Address` type.
- [x] Watchpoint access includes execute/read/write/read-write semantics, with backend limitations documented separately.

## Validation Results

- [x] Domain source and all contract consumers were inspected.
- [x] Existing focused debugger tests/build evidence was reviewed.
- [ ] No non-Windows, big-endian, or multi-process backend was available for runtime validation.

## Unresolved Questions and Residual Risks

- [ ] Decide whether register architecture metadata belongs in the debugger domain or an existing architecture domain.
- [ ] Decide whether heap/allocation values should be a first-class domain concept or an optional memory-provider capability.

## Final Follow-up Decision

- [ ] Domain changes should be authorized before claiming full cross-platform register/memory compatibility.

## Self-Review Addendum: Debug Source Anchor Domain Record (2026-09-27 UTC)

### Review Metadata and Scope

- [x] Scope confirmed: reviewed the current uncommitted task diff in [`decompilation.cppm`](decompilation.cppm) and [`README.md`](README.md) on `re/debugger`.
- [x] Reviewer/date: Codex implementation self-review, 2026-09-27 UTC.
- [x] Source and test inspection: checked the separate semantic/data-flow/coverage enum, address/length/source-anchor fields, and their use by decompiler tests.
- [x] Assumption: debugger coverage remains distinct from exact Clang provenance; statement-free functions may use their function node as a source anchor.
- [x] Areas not inspected: unrelated domain types and architecture-specific debugger capabilities.

### Findings by Severity

#### critical

- [x] No new findings in this task diff.

#### high

- [x] No new findings in this task diff.

#### medium

- [x] No new findings in this task diff.

#### low

- [x] No new findings in this task diff.

### Finding Remediation Status

- [x] No new findings require remediation; historical domain findings above retain their prior status.

### Verified Strengths

- [x] The new record keeps exact instruction provenance separate from inferred and coverage mappings.
- [x] The source anchor can identify a statement or, for statement-free output, a function declaration.

### Reviewed Areas With No Findings

- [x] Domain record names, fields, comments, and README description.

### Validation

- [x] `build.bat decompiler`: all seven CTest targets passed.
- [x] `build.bat rpc`: final run passed 1/1 CTest target in 263.56 seconds.
- [x] `tidy.bat core --check` exited 0 but processed no source files; MSVC `.ifc` module consumers were skipped.
- [x] `git diff --check` passed.

### Unresolved Questions and Residual Risks

- [x] No new domain-level question blocks this task. Existing cross-platform architecture questions in the historical report remain unchanged.

### Final Follow-Up Decision

- [x] No new critical, high, or medium finding IDs are proposed for remediation.

## Self-Review Addendum: Persisted CFG and Conditional Branches (2026-09-29 UTC)

### Review Metadata and Scope

- [x] Scope confirmed: Reviewed [`function.cppm`](function.cppm) and the regression in [`domain_tests.cppm`](../tests/domain_tests.cppm): deterministic leader discovery, branch/fallthrough edges, and body-range recovery.
- [x] Reviewed diff: working-tree changes against HEAD 4352aeb on branch main.
- [x] Reviewer and date: Codex implementation self-review, 2026-09-29 UTC.
- [x] Assumptions: direct decoded branch targets, valid fallthrough addresses, and persisted instruction facts define the CFG available to the viewer.
- [x] Source and regression-test inspection completed for the scope stated above.
- [x] Validation status recorded below.
- [x] Not inspected: no live user runtime RPC instance was discoverable, so the active VS Code process could not be queried; the checked-in PE fixture exercises the same backend path.

### Findings by Severity

#### critical
- [x] No findings in this task diff.

#### high
- [x] No findings in this task diff.

#### medium
- [x] No findings in this task diff.

#### low
- [x] No findings in this task diff.

### Verified Strengths

- [x] The fixture function at 0x1400013A0 is split at the conditional branch fallthrough 0x1400013AF and taken target 0x1400013C3.
- [x] Function-state events retain block ownership and topology; projection replay and RPC return those facts.
- [x] The RPC response distinguishes taken and fallthrough edges and reports each instruction's actual owning block.

### Reviewed Areas With No Findings

- [x] Compatibility with older blockless function events is covered by canonical-flow reconstruction.
- [x] CFG facts are available before the optional legacy analysis pass and remain present after projection replay.
- [x] The generated Markdown changes only reflect newly visible block counts and CFG event fields.

### Validation Results

- [x] `RECODE_BUILD_DIR=C:\RE\re\build-cfg-verification .\build.bat all`: full build completed and all 56/56 CTest suites passed (CTest elapsed 349.07 seconds).
- [x] Focused core CFG/event tests passed 2/2; the RPC conditional-branch test passed 1/1; both focused integration scenarios passed 1/1 each.
- [x] `format.bat core`, `format.bat runtime`, `format.bat tests` and read-only `tidy.bat core --check`, `tidy.bat runtime --check`, `tidy.bat tests --check` completed. Clang-tidy skipped MSVC module consumers because it cannot read their `.ifc` imports.
- [x] `git diff --check` passed.

### Unresolved Questions

- [x] None blocking for the checked-in fixture and current event/runtime contracts.
- [x] Live-instance behavior remains unverified because runtime RPC discovery returned no live process.

### Residual Risks

- [x] A legacy event can be reconstructed only when its canonical instruction-flow records remain available; absence of both block facts and instructions leaves no graph to infer.

### Final Follow-up Decision

- [x] No critical, high, or medium finding from this diff requires remediation; unrelated historical findings already recorded elsewhere in this report were not reassessed.


---

# Task-Specific Review: Core Data Type Domain (2026-09-30)

- Reviewer: Codex agent (/root).
- Scope: uncommitted redesign diff on branch re/type-editors-redesign-20260930, reviewed against its base; paired frontend branch re-vscode/type-editors-redesign-20260930.
- Assumptions: existing model, projection, revision, event and RPC ownership remain canonical; C++ projection is validated against configured MSVC x64 only.

## Review Checklist

- [x] Scope confirmed for this module.
- [x] Source inspection completed: [data_type.cppm](data_type.cppm), [function_signature.cppm](function_signature.cppm), [data type tests](../tests/data_type_tests.cppm)
- [x] Relevant tests inspected: Core focused CoreDataTypeTest.* tests and the full native build were inspected.
- [x] Validation status reviewed and recorded below.
- [x] Finding remediation status recorded; no confirmed defect found in this module's task diff.
- [x] Final follow-up decision recorded.

## Findings

### critical

No findings.

### high

No findings.

### medium

No findings.

### low

No findings.

## Verified Strengths

- [x] Composite validation rejects duplicate identifiers, invalid alignment, invalid field ranges, incompatible overlap, and invalid union offsets.
- [x] Enum validation checks storage width, signedness/range and duplicate member names before mutation.
- [x] Parameter IDs are additive so existing aggregate initializers remain source-compatible.

## Reviewed Areas with No Findings

Core focused CoreDataTypeTest.* tests and the full native build were inspected.

## Validation Results

cmd /c build.bat core --gtest_filter=CoreDataTypeTest.* passed; final cmd /c build.bat all passed 56/56 CTest targets; cmd /c tidy.bat core --check exited 0 but clang-tidy skipped all 144 module consumers because it cannot parse MSVC IFC module consumers.

## Unresolved Questions

- None blocking the reviewed scope. The persisted enum value representation remains signed 64-bit and does not encode the upper half of unsigned 64-bit values.

## Areas Not Inspected

- No modified file within the listed module scope was deferred; unrelated files and behavior outside this task diff were not reviewed.

## Residual Risks

- Only Windows MSVC x64 was available for generated layout compile/runtime validation.
- Enum storage remains signed 64-bit; unsigned 64-bit values above INT64_MAX are outside the existing persisted model.

## Remediation Tracking and Final Follow-up Decision

- [x] No critical, high, medium, or low finding IDs are open from this task diff.
- [x] No source remediation is proposed for this review.

## Follow-up Review: Existing Type Layout Invariants (2026-09-30 UTC)

### Review Record

- [x] Scope confirmed: inspected the existing `validate_data_type_layout` contract to decide whether the editor UX task needed additional backend consistency checks.
- [x] Reviewer: Codex implementation self-review.
- [x] Reviewed diff: read-only inspection of [`data_type.cppm`](data_type.cppm); no backend source change was made.
- [x] Assumptions: RPC descriptor parsing supplies resolved field storage lengths and the validator owns cross-field and declared-size consistency checks.
- [x] Source inspection: alignment, enum ranges, union restrictions, duplicate names, field lengths, declared-size bounds, overlaps, and bitfield range validation were inspected in `data_type.cppm:138-220`.
- [x] Test inspection: behavior is covered in [`data_type_tests.cppm`](../tests/data_type_tests.cppm).
- [x] Validation status: no C++ source changed; existing implementation and tests were inspected without rerunning native tests.
- [x] Areas not inspected: datatype serialization, generated header compilation, and non-layout type behavior.

### Findings By Severity

#### critical

- [x] No findings.

#### high

- [x] No findings.

#### medium

- [x] No findings.

#### low

- [x] No findings.

### Verified Strengths

- [x] The shared validator rejects declared-size overflow, invalid alignment, duplicate member names, unsupported union bitfields, and invalid bit ranges before a descriptor can be accepted by the RPC layer.
- [x] Structure overlaps are permitted only for compatible storage units with disjoint bit ranges.
- [x] Diagnostics identify the invalid relationship and are written in English.

### Reviewed Areas With No Findings

- [x] Type alignment, enumeration width/range, and function parameter identifier invariants in [`validate_data_type_layout`](data_type.cppm#L138).
- [x] Composite field bounds and overlap logic in [`validate_data_type_layout`](data_type.cppm#L176).
- [x] Corresponding core test cases in [`data_type_tests.cppm`](../tests/data_type_tests.cppm#L84).

### Validation Results

- [x] Source/test inspection confirmed the backend consistency checks already requested by this UX task.
- [x] A C++ build/test run was not performed because no backend code changed.

### Unresolved Questions

- [x] No layout-validation question blocks this task.

### Residual Risks

- [x] This review is limited to layout consistency and does not assess other datatype persistence or compilation behavior.

### Remediation Tracking and Final Follow-up Decision

- [x] No critical, high, or medium finding IDs are open from this review.
- [x] No low finding requires remediation.
- [x] No source remediation is proposed for this task.
