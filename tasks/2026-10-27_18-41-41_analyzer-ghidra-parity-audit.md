# Analyzer Port Audit and Parity Fixes Against Ghidra 12.3

## Task Statement

Audit and correct the C++23 port of the Ghidra 12.3 auto-analyzers so that the native analyzer pipeline behaves like
the original Java implementation.

- Work exclusively in the worktree `C:\RE\wt\analyzer-oracle-min\re`. The native analyzers live in
  [`services/analyzers`](../services/analyzers). The authoritative reference is the Ghidra 12.3 Java source tree at
  `C:\Users\Fleynaro\Desktop\GTA-5-Android\ghidra`, from which the analyzers were originally ported.
- Problem: the native results differ substantially from Ghidra: functions are missed, instructions are missing or
  decoded differently, function bodies differ, and references and other analysis results are missing or wrong. The goal
  is behavioral parity through correcting real implementation differences, not superficial fixes or workarounds.
- Analyzers in scope: `aggressive_instruction_finder`, `ascii_strings`, `call_fixup_installer`,
  `condense_filler_bytes`, `constant_propagation`, `create_address_tables`, `data_reference`,
  `decompiler_switch_analysis`, `demangler_microsoft`, `disassemble_entry_points`, `embedded_media`,
  `external_entry_references`, `function_id`, `function_start_search`, `non_returning_functions_known`,
  `non_returning_functions_discovered`, `reference`, `scalar_operand_references`, `shared_return_calls`, `stack`,
  `subroutine_references`, `windows_pe_x86_propagate_external_parameters`, `windows_resource_reference`, and
  `x86_constant_reference`.
- For every analyzer: locate and fully understand the original Java implementation, examine the C++ port, compare
  branches, conditions, edge cases, helpers, and side effects, identify missing, incorrect, or oversimplified logic,
  and implement the missing behavior in a way that integrates with the existing architecture. Pay attention to
  early returns, porting assumptions, instruction discovery/disassembly, function creation and body ranges,
  reference creation/propagation, address-set boundaries, control-flow traversal, scheduling and re-execution,
  state/mutation semantics, special cases, and supporting utilities. `GHIDRA_PORT.md` files are navigation aids only;
  the Java source is authoritative.
- Audit and correct the analyzer manager/orchestrator in [`services/analyzers/shared/src`](../services/analyzers/shared/src)
  against Ghidra's analysis management: registration and execution order, phases and priorities, scheduling and
  rescheduling, repeated execution, work queues, address sets passed to analyzers, incremental propagation of new
  information, analyzer interactions, re-trigger conditions, state transitions, and convergence.
- Architectural constraint: keep the native analyzers and manager a relatively self-contained module. Adapt Java
  behavior to the existing C++ abstractions, reuse infrastructure, add abstractions only when needed, avoid coupling to
  unrelated project parts, and do not reproduce Ghidra's whole core architecture. The goal is behavioral, not
  structural, equivalence.
- Implement the corrections in C++23 (not only an audit). Avoid speculative fixes, heuristics, and binary-specific
  workarounds; do not omit complex logic because it is hard to port; change shared infrastructure when required.
- Build and test with `.\build.bat analyzer --test`: the analyzer module must compile and all tests must pass. Add or
  update regression tests for discovered discrepancies; do not weaken assertions, disable tests, or change expected
  results merely to pass.
- Expected outcome: native results equivalent to Ghidra 12.3 under equivalent configurations (functions, entry
  points, bodies, instructions, strings, references, control flow, other analyzer results), without false positives.
  Compare against Ghidra reference outputs when available, and distinguish implementation bugs from configuration,
  initial-state, or unavailable-infrastructure differences.
- Maintain this English Markdown report throughout the task. For every discrepancy record the affected component, the
  original Java implementation, the C++ implementation, the discrepancy, its impact, the fix, and its verification,
  with source references. Distinguish confirmed discrepancies, implemented fixes, and unresolved issues; never claim a
  fix without the corresponding code change. Document architectural adaptations.

## Execution Timeline

- 2026-10-27 18:41:41 UTC - Task started in `C:\RE\wt\analyzer-oracle-min\re` on branch `re/analyzer-oracle-min`
  at commit `f9c6dbf4`. Worktree was clean.
- Initial audit phase (approximately 18:42-19:05 UTC; not measured per command) - Read recent task reports, the shared analyzer README, the native scheduler
  ([`analyzer_manager.cppm`](../services/analyzers/shared/src/analyzer_manager.cppm)), and Ghidra's
  `AutoAnalysisManager`, `AnalysisScheduler`, `AnalysisTaskList`, `DisassembleCommand`, `FunctionAnalyzer`,
  `CreateThunkAnalyzer`, `CallFixupAnalyzer`, `CallFixupChangeAnalyzer`, and `FunctionChangeRecord`. Extracted every
  in-scope analyzer's Java `AnalyzerType` and priority. Compared the ordered callback sequence of a saved Ghidra 12.3
  JSONL trace and the corresponding native trace for the integration executable.
- 19:14-19:20 UTC - Continued the task as a persistent goal. Delegated the six remaining audit groups
  (Microsoft demangler, Function ID, aggressive instruction finding, Windows pair, shared disassembly, shared bodies)
  and resumed three existing auditors for local fixes. Builds and shared edits are coordinator-owned to avoid
  parallel Ninja writes and shared-file conflicts. Added five narrow scheduler regressions before changing production
  scheduling; Java distinguishes alphabetical subscription-list insertion from FIFO execution of already queued work.
- Approximately 19:20-19:34 UTC - Ran the scheduler red/green cycle and implemented all three queue corrections.
  The first compile failed on test use of a private API; the next run confirmed three behavioral failures; after the
  production correction one fixture still included loader notifications. Isolating that fixture yielded 82/82 shared
  tests passing. Exact timed commands are recorded below.
- Approximately 19:34-19:43 UTC - Completed the initial per-analyzer report matrix. Independently checked string
  padding through Java's Listing factory and withdrew STR-002's explicit-undefined requirement. Ran the requested
  full analyzer build/test command: compilation succeeded and 32/33 registered analyzer tests passed. Three ASCII
  string-count assertions failed, with actual 18 rather than the old 16 or unverified 17 expected with the model.
  The ASCII implementer is investigating the precise header candidates rather than incrementing counts blindly.
- 19:52-22:03 UTC - Implemented header structures and loader export CStrings, checked actual Java charset/stub/header
  helper behavior and ran a fresh 12.3 oracle. Fixed macro-sensitive demangler code/test identifiers and corrected
  synthetic tests that had used newly protected header bytes as scratch storage. Local ASCII/CFB/FID fixes were
  integrated. The latest full analyzer run compiles but passes 29/33 executables, with six cases failing in four
  groups (five fixture collisions and one AUTO reanalysis assumption). No assertions were disabled.
- 22:03 onward - Delegated fixture corrections, independently rejected the demangler's proposed stricter-than-Java
  tagged-type rule, and implemented sparse string components with owner lifetime, explicit memory budget, checkpoint
  schema 9 and CLI inventory integration. Regression tests are written; compilation is the next milestone.
- 2026-10-28 00:07-00:26 UTC - Reproduced three WPEP failures using its actual caller instruction bytes. The code bytes
  were valid 32-bit x86, but the native decoder interpreted `PUSH imm32` at `0x401015` as length 3 and consequently
  lost the next PUSH boundary. Confirmed the Java x86 `.pspec` defaults `addrsize=1`, `opsize=1`; native only seeded
  those for AMD64. Added i386 processor defaults and regression for exact 5/5/2-byte PUSH decoding. The first test
  used nonexistent `x86.sla`; this worktree only preserves `x86-64.sla`, and `longMode=0` selects i386-compatible
  decoding there. Exact focused test and all three Windows PE parameter tests passed.
- 2026-10-28 00:26 UTC - Required full `.\build.bat analyzer --test` now passes all 33/33 executables (15.55 s CTest,
  build no-op). Confirmed existing complete GTA5 oracle is Ghidra 12.1.3, not acceptable as sole evidence for this
  Ghidra 12.3 task. Started setting up a fresh explicit-12.3 GTA5 oracle before the native full-profile run.
- 2026-10-28 approximately 00:26-00:36 UTC - Started a fresh full GTA5 oracle through the mandatory
  `scripts/run_ghidra_python.bat`, explicitly selecting the source tree's built 12.3 DEV runtime. Requested the 22
  analyzer names from the complete prior explicit inventory plus Aggressive Instruction Finder. Generic Basic Constant
  Propagation is not separately selected: `ConstantPropagationAnalyzer.canAnalyze` excludes processors claimed by
  `X86Analyzer`, so native's CP/x86 split is compared against one Java X86 analyzer. Output target is
  `build/analyzer_parity_audit_20261028/gta5_ghidra_123` with complete functions, strings, entity counts and instruction
  starts; per-function Markdown is disabled. It reached one 600-second process-monitor cap and later failed with
  `java.lang.OutOfMemoryError: Java heap space` during the PyGhidra project-close path. No output artifacts/counts
  were written, so this failed run is not oracle evidence. Windows reported 34.3 GB physical RAM, 6.5 GB free, and
  a 37.6 GB pagefile; a separate pre-existing Ghidra Java process was left untouched. The optional six-million-row
  instruction-address JSON was unnecessary and is removed from the retry; the retry will set process-local
  `JAVA_TOOL_OPTIONS=-Xmx12g` and keep full compact functions, strings and entity counts. The native GTA5 run remains
  serialized after a successful oracle to avoid heavy jobs contending for resources.
- 2026-10-28 approximately 01:02-01:12 UTC - Retried via the same mandated root wrapper and selected Ghidra 12.3 DEV,
  with process-local `JAVA_TOOL_OPTIONS=-Xmx12g`. The optional multi-million instruction-start inventory was omitted;
  full function JSON, string inventory and entity family totals remained enabled. This retry also ended with Java heap
  OOM and no output. Windows showed about 15.2 GiB physical RAM free after it stopped; the 37.6 GiB pagefile remains
  configured. This points to a >12 GiB Ghidra working-set requirement (allocation phase unknown because `project.close`
  masks earlier failure). A third attempt will use process-local `-Xmx18g` and remain serialized from native GTA5 work.
- 2026-10-28 approximately 01:30-01:40 UTC - Began the third oracle attempt with `JAVA_TOOL_OPTIONS=-Xmx18g`, keeping
  12.3 DEV, 23 applicable analyzers, functions/strings/entity counts, and no redundant instruction-start dump. It
  remains active after a second 600-second monitor cap; no result is yet reported. Process ID
  `bgp_18021d50d00147AkDPaXLR6rUy`.
- 2026-10-28 approximately 02:12 UTC - One scheduled status/log check shows the Ghidra 12.3 process still active,
  with no OOM message or final artifacts. Its Python/JVM host currently holds about 18.8 GiB private memory / 16.7 GiB
  working set, leaving about 1.3 GiB physical free. This is close to the configured heap cap, so the run is being
  allowed to complete or fail naturally; no native job is started in parallel.
- 2026-10-28 approximately 01:56 UTC - Checked the third oracle process and retained console tail once. It is still
  running; only the JVM heap-option pickup and standard JDK reflection warnings have appeared, and the output directory
  is still empty. This indicates analysis/export has not reached its final write phase; no counts have been inferred.
- 2026-10-28 approximately 02:22 UTC - The Ghidra 12.3 attempt remains CPU-active (Python/JVM host CPU time about
  3,666 seconds) after roughly 50 minutes wall time, with about 18.8 GiB working set/private allocation and only 0.5
  GiB physical memory free. No OOM is logged and the oracle directory is still empty. This is not yet classified as
  hung, but physical-pressure risk is high; native is not launched while this process holds the heap. A short final
  wait will determine whether it reaches report writing or exhausts resources.
- 2026-10-28 approximately 02:28 UTC - The 18 GiB attempt remained active but still had no output after another
  five minutes, at about 0.8 GiB physical free. Stopped only the tracked Python/JVM process to relieve memory pressure;
  free physical memory recovered to about 18 GiB. No code-analysis artifacts were produced. Safe reduced-scope strategy:
  retry Ghidra 12.3 with the exact 22 analyzers in its previously successful default comparison set (AIF explicitly
  omitted, matching Ghidra's default-disabled setting) and a 12 GiB heap; compare native with AIF disabled to this
  12.3 subset oracle and report AIF as unverified/full-profile native-only impact. This tests whether AIF is the memory
  driver without another heap escalation. The historical Ghidra 12.1.3 all-list remains a separate comparator, never
  represented as 12.3 evidence.
- 2026-10-28 approximately 02:56 UTC - The 22-analyzer (AIF disabled) 12 GiB 12.3 attempt also reached project-close
  failure `ghidra.util.exception.AssertException: Can't checkpoint with locked buffers (1 locks found)`, with empty
  output and only 2.4 GiB physical memory free before it was stopped. All three 12.3 GTA attempts therefore failed
  before producing a complete oracle: two heap exhaustion failures and one locked-buffer checkpoint failure. Stopped
  the tracked attempt and did not retry again to avoid prolonged resource pressure. Continue the user-requested native
  run now against the available *12.1.3-only* historical oracle and string inventory; every result will be clearly
  version-labelled and cannot support a 12.3 parity claim. Fresh 12.3 GTA counts remain a known validation blocker,
  despite the exact fresh 12.3 small-string oracle already matching 21/21.
- 2026-10-28 approximately 02:56-03:07 UTC - Rebuilt the current CLI target (53.298 s), created an isolated output
  directory, and launched the full native GTA5 pass using `gta5_default_without_aif.json` against the only complete
  historical function/string inventory in this worktree. Input size/hash match: 60,339,200 bytes and
  `9bd5e3e471900734d605aefbb0de3a931b021c16b1ea0a2dff7cdc44d6ed2f63`. Comparator is explicitly Ghidra **12.1.3**,
  22 analyzers, AIF off; no fresh Ghidra12.3 GTA inventory could be produced. This run is only an approximate older
  baseline and cannot demonstrate 12.3 parity. Native summary/progress go to
  `build/analyzer_parity_audit_20261028/gta5_native_ghidra1213`; first monitor reached 600 seconds while still active.
- 2026-10-28 approximately 03:19 UTC - One scheduled native-progress check: CLI is still active, currently in the
  Decompiler Switch Analysis phase `indexing indirect branch instructions`, with `completed=0` and `total=6,223,310`
  instructions. Disassemble Entry Points has already reported 6,187,555 decoded instructions, 3,107 functions, and
  2,360,810 references (provisional phase delta, not final totals). CLI process holds about 15.5 GiB private / 14.6
  GiB resident, ~1.5 GiB physical free, with ~21 minutes CPU time; it is active, not sleeping. The configured
  `maximum_analysis_time_milliseconds=3,000,000` is the hard analyzer-analysis bound; keep this single run isolated.
- 2026-10-28 approximately 03:30 UTC - Rechecked only native status/progress/summary after the scheduled 10-minute
  interval. No final `summary.json` exists and `progress.json` is still at `Decompiler Switch Analysis` / `indexing
  indirect branch instructions` / 0 of 6,223,310. This scan boundary is now a concrete scalability concern on the
  6.2-million-instruction GTA image; it has not exposed a partial oracle comparison yet. It remains below the 50-minute
  analysis limit, so one bounded final wait is allowed; stop/report timeout if the progress state still does not advance.
- 2026-10-28 approximately 02:28-02:56 UTC - Reduced 22-analyzer Ghidra 12.3 pass with AIF omitted and
  `JAVA_TOOL_OPTIONS=-Xmx12g` failed at project checkpoint close (`Can't checkpoint with locked buffers`), leaving no
  output. No further Ghidra GTA high-memory jobs were started.
- 2026-10-28 approximately 03:45 UTC - Stopped the native GTA5 comparison after about 38 minutes without progress
  from DSA's full-listing `indexing indirect branch instructions` phase; it had 6,223,310 instructions, 0 reported
  complete and used about 15.5 GiB private memory. No `summary.json` was written, so no current-native function match
  count exists yet. Source inspection isolated the exact O(N) branch-index rebuild.
- 2026-10-28 03:47-04:07 UTC - Replaced DSA's callback-time scan with a 2,000,000-entry bounded sparse BRANCHIND
  index in AnalysisContext, updated on instruction insertion/removal, queried by exact body ranges and persisted in
  context checkpoint schema 10. Added range and checkpoint tests. An initial focused failure was caused by emitting
  synthetic code after the required manager drain; moved setup before the callback boundary. Corrected focused shared
  cases, the complete DSA executable, and exact `build.bat analyzer --test` all pass. One current native GTA rerun is
  now required to measure completion and function match counts.
- 2026-10-28 approximately 04:08-04:24 UTC - A GTA5 retry using the sparse index but the *pre-DSA-001* CLI reached
  Function ID within its first progress sample; its progress recorded about 24,698 DSA function-event invocations,
  demonstrating the index removed the 6.2M scan phase but function-event ownership still caused redundant calls.
  Attempting to link the final CLI while this older executable was running failed with `LNK1168` (executable locked).
  Stopped only that tracked run; its output is preserved separately without claiming final match counts. The final
  instruction-event implementation now passes all DSA tests and the complete 33-executable analyzer suite. Rebuilding
  and rerunning with an isolated output directory will validate that current contract and avoid output mixing.
- 2026-10-28 approximately 03:47-03:55 UTC - Replaced DSA's full instruction scan with a two-million-entry bounded
  incremental BRANCHIND index in AnalysisContext. Added sparse range query and checkpoint schema-10 persistence;
  saturated/insertion-failed state uses exact Listing fallback. The first checkpoint test failed because its synthetic
  instruction was emitted after the manager drain; moving it before the drain fixed the fixture without weakening the
  pending-event checkpoint invariant. Shared index/checkpoint focused tests and all DSA tests pass.
- 2026-10-28 approximately 03:56-04:00 UTC - Required full `.\build.bat analyzer --test` rebuilt 94 tasks and passed
  all 33/33 test executables in 15.37 seconds CTest. The native GTA5 rerun after the DSA fix is now the next validation;
  any function match result must be explicitly compared against the old Ghidra 12.1.3 inventory, not described as 12.3.
- 2026-10-28 approximately 04:08-04:36 UTC - The DSA-indexed, function-trigger CLI progressed into Function ID but
  recorded 24,698 DSA function-event invocations. It was the CLI built before the DSA-001 instruction-event migration.
  Linking the new CLI failed with `LNK1168` while this process held the executable. Stopped only that tracked run,
  rebuilt successfully, then ran the instruction-trigger CLI with a separate output directory. After its first 600 s
  monitor, progress reported DSA `completed`, 21 invocations, 30 input events, 6,225,139 input addresses; the overall
  analysis had advanced to Function ID 48/48. Final summary/match counts are still being produced.
- 2026-10-28 approximately 04:36-05:06 UTC - A later native run with final DSA and one-time FID reached Function ID but
  showed Call-Fixup at 299,256 invocations from 299,262 input events; this is another non-Ghidra trigger explosion.
  Stopped that process (~0.8 GiB free), corrected native Call-Fixup priority 601->301 and removed `reference_added`
  subscription/processing. Updated CFI docs/review and added an exact descriptor test. Full tests after this edit are
  recorded below and pass 33/33 in 13.44 seconds CTest. Distinct FUNCTION/FUNCTION_MODIFIERS identities remain shared work.
- 2026-10-28 approximately 05:18-06:33 UTC - Added and wired `function_modifier_changed`, with cache scheduler schema
  6, from no-return, call-fixup, thunk, purge delta, and external no-return mutations. Call-Fixup now consumes
  function-added/modifier events and ignores generic name/body/signature changes and reference events. ASCII Strings
  and Microsoft Demangler are also one-time BYTE analyzers, removing full scans on every data/function-name mutation.
- First full validation exposed a dispatch-array bound still ending at the old `function_body_changed` event; this
  caused `unknown analysis event kind`, and was fixed to size through `function_modifier_changed`. Updated KnownNoReturn
  exact mutation assertions for its typed modifier event. The FID Call-Fixup test now asserts Java semantics: a late
  FID name change does not wake Call-Fixup. The initial full build/test was run while an old 15.6 GiB GTA CLI remained
  active: three links failed LNK1102, some tests could not start/crashed under pressure, and the command reached its
  600-second timeout. Stopped only the owned CLI and reran with CMake build parallelism 2 / CTest 1.
- 2026-10-28 06:33 UTC - Final exact `build.bat analyzer --test` completed in 49.81 s end-to-end / 41.52 s CTest;
  all 33/33 executable targets pass. No native GTA run was active during the test. A post-event-change analyzer_cli
  rebuild and final GTA5 run remain the next verification steps.

## Implementation Details

### Implemented Scheduler Corrections

- **MGR-001, priority-floor suppression:** Java `AnalysisScheduler.added/removed/schedule/runAnalyzer` accumulates work,
  resets the scheduled flag before callbacks, and requeues at the analyzer's own priority without checking the producer's
  priority. Native [`analyzer_manager.cppm`](../services/analyzers/shared/src/analyzer_manager.cppm) suppresses subscribed
  callbacks when their priority is below `minimum_analyzer_priority` unless a descriptor explicitly opts in. This can
  omit analysis of late-discovered code. Implemented correction: unconditional subscribed dispatch; retain serialized
  priority metadata temporarily, but do not use it as a queue gate. Regression covers both addition and removal.
- **MGR-002, queue tie-breaking:** Java `AnalysisTaskList.priorityComparator` sorts subscribers before notifications,
  but `ghidra.util.datastruct.PriorityQueue.add/getFirst` appends and removes FIFO at equal priorities. Native
  `TaskOrder` reordered every queued task by name. Implemented correction: sort notification lists once by priority/name,
  then execute by priority/insertion sequence. Regressions distinguish initial alphabetical dispatch from FIFO across
  different notifications.
- **MGR-003, command/analyzer ties:** Java schedules commands and analyzer tasks into the same FIFO priority queue.
  Native's separate command queue always won equal priorities, even if its command was inserted later. Implemented
  correction: compare the common insertion sequence when selecting between command and analyzer queue fronts.
  Regressions cover both insertion orders with actual fixture disassembly.

All three corrections are verified by five dedicated regressions and the full 82-case shared executable. Java
evidence: `AnalysisScheduler.added/removed/schedule/runAnalyzer`, `AnalysisTaskList.priorityComparator`, and
`ghidra.util.datastruct.PriorityQueue.add/getFirst`. Native changes are in
[`analyzer_manager.cppm`](../services/analyzers/shared/src/analyzer_manager.cppm), compatibility annotations in
[`analyzer_types.cppm`](../services/analyzers/shared/src/analyzer_types.cppm), and regressions in
[`function_body_tests.cppm`](../services/analyzers/shared/tests/function_body_tests.cppm).

Analyzer-type subscriptions and combined analyzer identities remain a separate migration step. Do not remove the
native extra subscriptions without adapting their algorithms (especially CP/x86 fact processing) in the same change.

### i386 Processor Context Correction

- **X86CTX-001, confirmed, implemented and tested:** Ghidra `Ghidra/Processors/x86/data/languages/x86.pspec` lines
  20-24 defines RAM defaults `addrsize=1`, `opsize=1`. Native [`analyzer_context.cppm`](../services/analyzers/shared/src/analyzer_context.cppm)
  initialized these variables only for AMD64, leaving i386 at zero. With opcode `0x68`, this changes the immediate
  operand width from 32 to 16 bits (instruction length 3 instead of 5) and corrupts all following sequential decode
  boundaries. The WPEP fixture demonstrated the mismatch at `0x401015` and missing next argument at `0x40101a`.
- Native now sets x86 address/operand size and zero `rexprefix`/`longMode` for i386. Added
  `AnalysisContextProcessorDefaultsTest.DecodesI386OperandsUsingProtectedMode32BitDefaults` for exact lengths 5, 5, 2.
  Strengthened `SelectsDirectCallArgumentsInFormalOrder` to require all four expected starts within its function body;
  repaired fixture-generated duplicate flow edges using `ensure_reference` instead of failing `add_reference` on an
  existing CodeManager relation. The three WPEP-focused cases and complete analyzer suite pass.
- This shared correction is especially relevant to binary lifting because a wrong context corrupts instruction
  boundaries, downstream flow, function bodies and references. It changes only two bounded processor defaults, uses
  no new memory/index, and applies to i386 PE contexts. Broader x86 fixture and non-PE context coverage remain open.

### Decompiler Switch Whole-Listing Scan Correction

- **DSA-010, confirmed, implemented and tested locally:** The native analyzer rebuilt its indirect-branch vector by
  scanning all `context.instructions()` on each callback. On GTA5 the CLI entered `indexing indirect branch instructions`
  with 6,223,310 records, remained at progress 0 for about 38 minutes, used approximately 15.5 GiB private memory,
  and wrote no final result before being stopped.
- Added an incremental `std::set<Address>` of only `FlowKind::indirect_branch` starts. It is maintained on instruction
  insertion/removal, persisted in context checkpoint schema 10, and queried with lower_bound over the current function's
  body ranges. Each newly decoded switch case updates the index immediately. The normal work no longer traverses the
  whole instruction map per function or table.
- Resource bound: at most 2,000,000 branch nodes (~160 MiB conservative tree-node charge). If allocation or capacity
  prevents insertion, the index is explicitly marked incomplete and DSA preserves exactness with a canonical Listing
  fallback; it does not silently truncate. Snapshot restore validates only sparse indexed records, not 6M unrelated
  instructions. Typical memory is proportional to branch count, not all instruction count.
- Added exact range and checkpoint round-trip assertions. First run exposed a pending `code_added` event because the
  synthetic branch was defined after the test's manager drain; moved the setup before the drain. Corrected focused
  shared cases, all DSA tests, and the full 33-executable suite now pass. A post-fix progress snapshot shows DSA
  completing in 21 instruction-owned invocations rather than 24,698 function-event invocations, but total DSA time,
  index cardinality and whole-pipeline GTA completion remain pending.
- DSA AnalyzerType/candidate mapping and other audited switch correctness gaps remain open. This index fix only removes
  the pathological global scan and does not establish Ghidra switch-result parity.

### One-Time BYTE Analyzer Lifecycle and Function ID Trigger Correction

- Added `AnalyzerDescriptor::one_time` and manager state that skips later subscribed events after one successful
  callback. Completion persists across repeated `AutoAnalysisManager::analyze()` calls; phase-cache restoration rebuilds
  the completed set from saved invocation counts and drops stale deferred duplicates. Cancelled/failing callbacks remain
  retryable. Function ID, ASCII Strings, and Microsoft Demangler now use this to match Ghidra's `BYTE_ANALYZER`/
  `setSupportsOneTimeAnalysis()` contract.
- FID uses priority 799 with `memory_added`/`external_added` triggers and no function-name/change
  triggers. Its former native configuration on GTA5 caused 100,580 invocations from 249,933 event addresses; the
  subsequent run was stopped when Call-Fixup's reference-trigger explosion was identified. The FID descriptor test,
  shared repeated-manager test, Function ID executable, and complete 33/33 analyzer suite pass.
- A following GTA progress snapshot after the FID fix showed only one `Non-Returning Functions - Known` startup event.
  It will be re-measured after the current Call-Fixup correction in the final native pass.
- **Known limit:** one-time completion is keyed by descriptor display name. This supports unique FID but cannot yet
  distinguish multiple same-display-name analyzer instances with independent lifecycles (Call-Fixup/Shared Return);
  the manager needs stable registration identities before those Ghidra variants can be split faithfully.
- Native FID still scans its current function map rather than explicitly intersecting the Java complete executable or
  loaded/initialized callback AddressSet; this remains in FID-PARITY-HIGH-001.

### Function Modifier Event and Call-Fixup Trigger Correction

- Added `EventKind::function_modifier_changed` (appended to preserve prior serialized enum values) and stable telemetry
  names in the manager, analyzer execution trace, and CLI progress serializer. The analysis-context phase-cache schema
  was advanced from 5 to 6 because this event can now appear in cached scheduler queues.
- Shared setters now emit this typed category alongside legacy `function_changed` for no-return, call-fixup, and thunk
  mutations; stack-pointer purge deltas emit it, frame-only changes do not; external no-return marks emit it too. This
  gives FUNCTION_MODIFIERS analyzers a non-name/non-signature channel while preserving existing generic consumers.
- Call-Fixup is now priority 301 (Ghidra `DISASSEMBLY.after()`), triggered by `function_added` and
  `function_modifier_changed`. Removed its native `reference_added` subscription and per-reference repair scan. Two
  earlier GTA progress snapshots recorded 275k/299k Call-Fixup invocations, approximately one per reference mutation;
  this is direct evidence of a non-Ghidra scheduling storm. The dedicated priority/trigger test, Call-Fixup suite,
  and latest full analyzer suite pass.
- **Remaining:** Ghidra registers two separate analyzers under the same display name: one-time FUNCTION and recurring
  FUNCTION_MODIFIERS. Native still has a single recurring descriptor for additions/modifier mutations; stable internal
  registration identities and a separate one-time primary phase are necessary to preserve same-name FIFO scheduling.
  Other generic `function_changed` consumers remain unmigrated.

### Shared Undefined-To-Alignment Mutation

CFB-001 originates in generic native `add_data()` rejecting even stored undefined overlaps while Java
`CondenseFillerBytesAnalyzer.replaceFillerBytes()` (220-230) calls `Listing.createData()` after `getUndefinedDataAt`
checks. Added `AnalysisContext::add_alignment_data()` with complete mapped/code/data preflight, undefined-only
replacement and retained prefix/suffix nodes. Generic insertion is unchanged. Three new shared regression scenarios
cover split preservation, rejection without partial clearing, implicit undefined memory, code and overflow boundaries.
API implementation compiles and passes all three focused regressions alongside the five scheduler cases; local CFB
integration also passes its initial seven focused cases. The helper traverses only touched
ordered-map entries, prepares at most three nodes, and has no extra persistent index or disk growth at the large-binary
baseline. It must not be confused with the withdrawn STR-002 explicit-record requirement.

### PE Header Initial-State Correction

- **HDR-001, confirmed and implemented, focused validation passed:** Native `AnalysisContext` previously seeded `.pdata`
  and CFG Listing data but no PE headers. Java `PeLoader.layoutHeaders` (235-281) defines DOS/Rich/NT/section data.
  Added `import_pe_header_listing()` to constructor initialization, using existing validated PE metadata and the
  existing ordered data map. No string-specific address/range heuristic is added.
- Java `DOSHeader.toDataType` (117-126) includes the stub, and `parse` (178-188) limits its read to `e_lfanew < 0x10000`.
  `PortableExecutable` (72-76) truncates the stub at Rich. Therefore **both** diagnostic header strings overlap
  defined Data, correcting the earlier tentative assumption that the DOS string was eligible. ASCII old totals may
  remain correct after equivalent loader state is restored; tests will verify this rather than trusting a guessed +1.
- NT structure size follows the actual `OptionalHeader.toDataType` prefix/directory count, with Java's sixteen-entry
  count clamp. Section table placement still uses the declared optional header size, preserving untyped padding.
  Failed mapped-space checks remain best-effort, with bounded created/rejected/section counters on a markup span.
- Added `AnalysisContextPeHeaderTest` cases for all top-level extents, DOS/Rich partition, typed-header protection and
  untyped header padding. Scheduler/alignment fixtures now use intentionally untyped entry-region bytes instead of
  accidentally relying on missing header definitions. Their behavioral assertions are unchanged.
- **Remaining scope:** Nested datatype components, automatic header IBO32/pointer references and comments are not yet
  represented. This is a partial shared correction, not a completed PE loader port. Header metadata work is bounded
  by COFF section count (16-bit), with O(sections log(data count)) insertion, one row per section plus at most three
  primary headers, no instruction/function scan or raw-byte copy. Estimated typical added state is a few KiB; at the
  maximum 65,535 sections a conservative 256-byte/node estimate is under 17 MiB. No disk index or new cache is added.

### Imported String Initial-State Correction

- **HDR-002 / EXP-STR-001:** Fresh authoritative 12.3 evidence contains 14 imported strings before ASCII analysis,
  21 afterward, and seven true additions. Imported state consists of MZ `char[2]`, PE `char[4]`, three section-name
  `char[8]` fields, and nine DLL/export `TerminatedCString` objects. Native previously began with no string records
  and created 16, including those nine names. The diagnostic `ascii_wide_text` name was padded to 19 bytes natively
  whereas Ghidra's imported name remains 16 bytes. Counts alone concealed this range discrepancy.
- Added `import_pe_export_string_listing()` to context initialization: named targets come from the validated raw
  name-pointer table, not an ordinal-selected symbol map; aliases are duplicate no-ops; reads are checked and limited
  by parser name bounds and interpreted-data conflicts; raw null extents are independent of analyzer options.
  Default ASCII decoding uses replacement glyphs without changing byte extent, following
  `TerminatedStringDataType`/`AbstractStringDataType`, and permits loader empty strings. Uses existing serialized
  String/Data fields, not a new persistent index. One aggregate telemetry stage records outcome counts.
- Added a fixture regression for all nine imported CStrings, DLL length and the exact unpadded 16-byte export name
  followed by three zero bytes. Implementation compiles and all three header/CString regressions pass.
- **Remaining:** The five nested header strings are now represented by owner-aware component storage/query/cache
  support. Export table cells, automatic references/primary state and comments remain pending; no full Java datatype
  architecture is duplicated. A standalone internal
  16-record count is not a complete Ghidra string inventory and will not be presented as parity evidence.

### Audit Coverage

### String Component Ownership And Inventory

- **SC-001/002/003/004, implemented; focused validation passed:** Added sparse parent-address to bounded sorted field-vector
  storage, `defined_string_at`, `string_components_of`, `set_string_components`, and an explicit full inventory visitor.
  No child shadows a top-level Listing row and no per-data-object vector/global address index is constructed. Providers
  own datatype interpretation; exact-start lookups reject interior bytes.
- Limits: 65,537 total fields (COFF maximum sections plus two signatures), 64 fields per owner, 4 KiB field extents,
  bounded type/decoded text, and 32 MiB conservative node/vector/string allocation charge. Caller excess capacities
  are compacted before retention. Only an owner's bounded fields are replaced/released; invalid sets leave them intact.
- Context snapshot schema changes from 8 to 10, including both the sparse string-component map and incremental branch
  index in snapshot ownership. Restore validates owners, ranges, cardinality, memory and indexed instruction entries
  before replacing live state. The manager key token is synchronized to 10;
  scheduler schema remains 5. Four shared tests cover exact MZ/PE lookup, import baseline 14, owner replacement,
  shape/capacity bounds, round trip and failed-write restoration. Old-schema rejection remains to be exercised.
- StringOracle now uses exact component-aware lookup and streams the full defined-string inventory; a bounded dossier
  inspects only local owner fields. Cache diagnostics include components, without inventing nested CODE_ADDED events.
  Fresh end-to-end comparison reaches 21 rows (14 imported + seven added): 21 matched, zero missing/native-only/field
  mismatches, and seven matched additions. Exact generated evidence is linked in the latest validation milestone.

### Audit Coverage

The initial source-comparison report exists for every requested analyzer. These record evidence and proposed fixes,
not verified equivalence; supporting Java helper interpretations are independently checked at implementation time.
Each linked directory contains `2026-10-27_18-41-41_ghidra-12.3-parity-audit.md` with discrepancy IDs and source lines.

| Analyzer | Review Directory | Current Correction State |
|---|---|---|
| Aggressive Instruction Finder | [Review](../services/analyzers/aggressive_instruction_finder/review/) | Pending |
| ASCII Strings | [Review](../services/analyzers/ascii_strings/review/) | Exact 21-row fixture; one-time descriptor/test added, latest build pending |
| Call-Fixup Installer | [Review](../services/analyzers/call_fixup_installer/review/) | Priority301/typed-modifier/no-reference correction; prior focused/full tests pass, latest typed-event rebuild pending |
| Condense Filler Bytes | [Review](../services/analyzers/condense_filler_bytes/review/) | Replacement tests pass; AUTO reselection contract under verification |
| Constant Propagation | [Review](../services/analyzers/constant_propagation/review/) | Pending |
| Create Address Tables | [Review](../services/analyzers/create_address_tables/review/) | Pending |
| Data Reference | [Review](../services/analyzers/data_reference/review/) | Pending |
| Decompiler Switch Analysis | [Review](../services/analyzers/decompiler_switch_analysis/review/) | DSA-010 whole-listing scan replaced by incremental checkpointed index; focused/DSA/full tests pass; GTA rerun pending |
| Microsoft Demangler | [Review](../services/analyzers/demangler_microsoft/review/) | Local parser/context fixes pass; one-time descriptor regression added, latest build pending |
| Disassemble Entry Points | [Review](../services/analyzers/disassemble_entry_points/review/) | Pending |
| Embedded Media | [Review](../services/analyzers/embedded_media/review/) | Pending |
| External Entry References | [Review](../services/analyzers/external_entry_references/review/) | Pending |
| Function ID | [Review](../services/analyzers/function_id/review/) | BYTE/one-time lifecycle passes tests; exact loaded-range filter, demangled conflict application and DB interruption remain |
| Function Start Search | [Review](../services/analyzers/function_start_search/review/) | Pending |
| Known Non-Returning Functions | [Review](../services/analyzers/non_returning_functions_known/review/) | Pending |
| Discovered Non-Returning Functions | [Review](../services/analyzers/non_returning_functions_discovered/review/) | Pending |
| Reference | [Review](../services/analyzers/reference/review/) | Pending |
| Scalar Operand References | [Review](../services/analyzers/scalar_operand_references/review/) | SOR-007 withdrawn; existing guard regression strengthened |
| Shared Return Calls | [Review](../services/analyzers/shared_return_calls/review/) | Pending |
| Stack | [Review](../services/analyzers/stack/review/) | Pending |
| Subroutine References | [Review](../services/analyzers/subroutine_references/review/) | Pending |
| Windows PE x86 External Parameters | [Review](../services/analyzers/windows_pe_x86_propagate_external_parameters/review/) | Pending |
| Windows Resource Reference | [Review](../services/analyzers/windows_resource_reference/review/) | Pending |
| x86 Constant Reference | [Review](../services/analyzers/x86_constant_reference/review/) | Pending |

Shared follow-on evidence: [disassembly/listing audit](../services/analyzers/shared/review/2026-10-27_18-41-41_disassembly-parity-audit.md)
and [function/body/thunk audit](../services/analyzers/shared/review/2026-10-27_18-41-41_function-body-parity-audit.md).

## Problems and Resolutions

Current unresolved integration issues supersede earlier resolved timeline notes below. Full-suite failures are fixture
ownership (EntryPoints one, Reference three, SharedReturn one) and repeated AUTO alignment selection (one global case).
The Java 12.3 runtime reproduces AUTO reselection when prior alignment data is defined; a fixed-filler stability test
paired with a separate AUTO-reselection regression preserves the valid contracts. Java also accepts tagged-type EOI
forms that a native test mislabeled invalid. That fixture is being corrected while retaining rejection of a truly
invalid enum encoding and adding explicit valid-EOI acceptance; no stricter algorithm will be kept merely to pass it.

- The initial new tests attempted to invoke private `AnalysisContext::emit` and failed compilation. Replaced those
  shortcuts with public instruction/data/function mutations, without widening production API access.
- The command-before-new-callback fixture initially included preexisting loader data notifications. Drained setup
  notifications so the test actually exercises a newly queued subscriber. Assertions were not weakened.
- SOR-007 was an audit false positive: native already guards any existing reference on an operand. The strengthened
  different-target regression remains. STR-002's proposed explicit undefined-padding requirement was also incorrect:
  `CodeManager.getCodeUnitContaining` (960-995) calls `instantiateUndefinedOrExternalData` (3290-3313), which constructs
  virtual default Data for mapped bytes without stored records. The string implementer is removing that erroneous
  change while retaining confirmed null-option, zero-alignment, and initialized-header fixes.
- One child created its own execution report in the main checkout by mistake; it was instructed to relocate only its
  generated artifact into this worktree, fix links, and remove the accidental copy. No main source edits authorized.
- Initial full-suite integration fails only the ASCII count expectations after enabling initialized-header search.
  Correct option/padding regressions all pass. The exact additional candidates and model/no-model expected outputs
  still require evidence before any assertion update; no tests are disabled and no snapshot baselines rewritten.
- Focused ASCII diagnostic identifies two header candidates: `0x14000004d` / 47 bytes / DOS-stub text and
  `0x1400001f7` / 9 bytes / backtick-plus-`.rdata`, both model-accepted. `PeLoader.layoutHeaders` (235-281) creates
  DOS/Rich/NT/section-header defined data. Native currently does not seed equivalent header Listing data, so the second
  candidate may be a false positive across section-header structures. This is an initial-state discrepancy to fix
  generically from decoded PE metadata, not by hardcoding a header-string filter or setting expected totals to 18.
  Exact DOS/Rich datatype extents are still being checked before implementation.
- The accidental main-checkout child report cleanup was independently verified: its old path no longer exists and
  the correct worktree report exists. No main source was modified.

## Validation

### Latest Verified State

- Component/header/CString tests: all seven focused cases pass. Checkpoint ownership and failed-write restoration
  preserve component rows; diagnostic replay does not enqueue virtual CODE_ADDED work.
- Component-aware CLI: build completed before interruption and was not repeated on resumption. Temporary profile
  configuration used an unsupported label (immediate 0.131 s failure); corrected to supported `default` plus an
  explicit ASCII-only analyzer list and the authoritative 12.3 model path.
- [Native string summary](../build/analyzer_parity_audit_20261027/ascii_native/summary.json):
  `comparison_complete=true`, both defined counts 21, `matched_rows=21`, zero missing/native-only/field mismatches,
  seven matched analyzer additions. The separate legacy StringRecord producer count is 16 and is not the complete
  defined inventory. [Fresh Ghidra reference](../build/analyzer_parity_audit_20261027/ascii_ghidra_123/strings.json)
  and [differentials](../build/analyzer_parity_audit_20261027/ascii_native/string-diff/) remain generated build artifacts.
- The next 32/33 suite isolated one ordinary nested-symbol demangler case, subsequently fixed against Java `demangle()`
  evidence and covered by the latest 33/33 passing analyzer suite below. This is distinct from standalone tagged-type
  EOI acceptance, and the original invalid-symbol rejection assertion is preserved.

| Latest Command | Duration | Result |
|---|---|---|
| `.\build.bat shared_function_body --test --gtest_filter=AnalysisContextStringComponentTest.*:AnalysisContextPeHeaderTest.*` | Initial compile 83.994 s; subsequent passing run completed before interruption | Private queue test shortcut replaced by public scheduler observer; all seven cases pass |
| `.\build.bat analyzer_cli` | Completed before interruption, not repeated | CLI compiles |
| `analyzer_cli.exe --exe services/analyzers/ascii_strings/tests/data/test_ascii_strings.exe --config build/analyzer_parity_audit_20261027/ascii_native_config.json --no-oracle --strings-oracle build/analyzer_parity_audit_20261027/ascii_ghidra_123/strings.json --progress-json .../ascii_native/progress.json --summary-json .../ascii_native/summary.json --strings-differential-report .../ascii_native/string-diff --no-dashboard --no-telemetry` | Configuration failure 0.131 s; successful run 1.101 s | 21/21 exact final inventory; ASCII callback 56.557 ms |
| `.\build.bat analyzer --test` | 64.591 s | Reference test helper assumed pointer-valued memory lookup; corrected its optional value use |
| `services/analyzers/reference/build.bat --test --gtest_filter=ReferenceAnalyzerTest.ReplacesUndefinedUnitsAroundReferencedString:ReferenceAnalyzerTest.DisassemblesValidatedAddressTargetsWithoutCreatingFunctions:ReferenceAnalyzerTest.DoesNotDisassembleReadAccessTargetsAsCode` | 34.375 s | Three corrected fixtures pass; no legitimate imported data cleared |
| `.\build.bat analyzer --test` | 64.435 s, CTest 15.72 s | 32/33 executables pass; only ordinary nested-template encoding case fails, now fixed but rerun pending |

Resumption at 23:34 UTC checked git, binaries, output files and background-process state first. It reused the completed
CLI build, left staged/unstaged contributor state untouched, and did not start any Agent Manager worktree/session.

### Subsequent Integration Checks

| Command | Runs/duration | Result |
|---|---|---|
| `shared_function_body --test` via `build.bat` | Three subsequent runs: 14.296 s, 45.353 s, 156.019 s | Optional-region API compile correction; parallel-owned enum/private-trait compile corrections; then 84/87 cases pass with three scratch-fixture collisions |
| `shared_function_body --test --gtest_filter=AnalyzerPipelineTest.StoresStringAndFunctionSignatureState:AnalyzerPipelineTest.EnforcesCodeDataExclusionAndMaximumAddress:AnalysisContextDataOverlapTest.UsesOrderedDataNeighborsForRangeChecks` | 15.457 s | All three corrected fixture cases pass |
| ASCII local `build.bat --test` | 10.724 s then 13.010 s | Initial three unverified count failures; later entire suite passes after typed importer state/model fixes |
| Required `scripts/run_ghidra_python.bat tests/ghidra_analysis_oracle/data/run_ghidra.py --input services/analyzers/ascii_strings/tests/data/test_ascii_strings.exe --analyzers "ASCII Strings" --output-dir build/analyzer_parity_audit_20261027/ascii_ghidra_123 --strings-json .../strings.json --listing-probe-addresses 0x14000004d,0x1400001f7 --listing-probes-json .../header-probes.json --max-functions 0 --skip-function-reports` | 17.058 s, explicit GHIDRA_INSTALL_DIR points to 12.3 DEV | [Oracle strings](../build/analyzer_parity_audit_20261027/ascii_ghidra_123/strings.json): before 14, after 21, added seven; [header probes](../build/analyzer_parity_audit_20261027/ascii_ghidra_123/header-probes.json) confirm typed conflicts |
| `shared_function_body --test --gtest_filter=AnalysisContextPeHeaderTest.*:AnalyzerPipelineTest.StoresStringAndFunctionSignatureState:AnalyzerPipelineTest.EnforcesCodeDataExclusionAndMaximumAddress:AnalysisContextDataOverlapTest.UsesOrderedDataNeighborsForRangeChecks` | 119.559 s | All header/CString cases pass; existing-string fixture cardinality then corrected to preserve import baseline |
| `analyzer --test --gtest_filter=*Demangl*.*:*FunctionId*.*:*CondenseFiller*.*:AnalysisContextPeHeaderTest.*:AnalyzerPipelineTest.StoresStringAndFunctionSignatureState` | 39.122 s then 78.301 s | Macro-safe test identifiers required; FID/CFB pass, three demangler cases investigated and subsequently fixed |
| `services/analyzers/ascii_strings/tests/data/build_model_candidates.bat` | 14.065 s | Regenerated deterministic punctuation regression executable; existing exported-entry warning only |
| `.\build.bat analyzer --test` | Subsequent full run, 41.860 s; CTest 14.55 s | Entire module compiles; 29/33 executables pass, six cases fail in four groups as recorded above |

All source builds remain coordinator-owned; no competing Ninja process was used. Fresh Java diagnostic comparisons
select the 12.3 build explicitly because the default installed runtime is 12.1.3 and is not authoritative here.

| Command | Runs/duration | Result |
|---|---|---|
| `.\build.bat shared_function_body --test --gtest_filter=AnalyzerManagerSchedulingTest.*` | Three runs: initial compile duration unmeasured (~1 minute), 54.885 s, 158.265 s | Initial test API compile failure, then 3/5 red cases, then 4/5 with one contaminated fixture |
| `.\build.bat shared_function_body --test` | One run, 70.698 s; CTest 9.40 s; GoogleTest 3.790 s | All 82 cases pass, including all five regressions |
| `.\build.bat analyzer --test` | One run, 135.227 s; CTest 16.24 s | Entire analyzer module compiles; 32/33 registered tests pass. ASCII has three count failures (18 actual vs 17/16 expected), under investigation |
| `.\build.bat shared_function_body --test --gtest_filter=AnalysisContextAlignmentDataTest.*:AnalyzerManagerSchedulingTest.*` | One run, 75.898 s; CTest 0.28 s; GoogleTest 0.148 s | All eight focused cases pass |
| `.\services\analyzers\ascii_strings\build.bat --test --gtest_filter=AsciiStringsAnalyzerTest.CreatesExpectedTerminatedStrings` | One diagnostic run, 12.384 s | Expected failure retained; exact header candidates recorded without relaxing assertions |
| `.\services\analyzers\windows_pe_x86_propagate_external_parameters\build.bat --test --gtest_filter=WindowsPeX86PropagateExternalParametersAnalyzerTest.SelectsDirectCallArgumentsInFormalOrder` | 12.005 s | Three argument indices wrong; diagnostic confirmed missing 0x40101a instruction and 16-bit decoding of immediate PUSH |
| Same local wrapper, added X86 default-context regression | 10.312 s | First compile attempt failed because nonexistent `x86.sla` was named; preserved build only has `x86-64.sla` |
| Same wrapper, targeted `SelectsDirectCallArgumentsInFormalOrder` | 10.4 s (approximate from tool output) | Confirmed 0x401015 is incorrectly length 3, 0x401018 INC, 0x401019 ADD, 0x40101c AND; raw bytes require protected-mode 32-bit PUSH length 5 |
| `.\build.bat analyzer --test --gtest_filter=AnalysisContextProcessorDefaultsTest.*:WindowsPeX86PropagateExternalParametersAnalyzerTest.*` | 141.816 s, 71 build steps | All x86-context and WPEP regressions pass after selecting x86-64 SLA with `longMode=0`; compile also rebuilt dependents |
| `.\build.bat analyzer --test` | No-op build; 15.55 s CTest | Final 33/33 executables pass |
| `git diff --check` | Two coordinator runs, under 1 s each | Pass; LF/CRLF conversion warnings only |
| Ghidra 12.3 full GTA5 oracle via `scripts/run_ghidra_python.bat` with 22 prior analyzer names + Aggressive Instruction Finder | Failed after about 33 minutes total wall time; second interval not separately timed | `OutOfMemoryError: Java heap space`; no inventory artifacts. Retry drops optional instruction-address rows and increases the process-local JVM heap |
| Retry: same explicit analyzers and inputs, `JAVA_TOOL_OPTIONS=-Xmx12g`, no full `instruction-addresses-json` | Failed after approximately 26 minutes total runtime; interval not separately timed | Same Java heap OOM, no artifacts. Third attempt increases maximum heap to 18 GiB |
| Third retry: same explicit analyzer list with `JAVA_TOOL_OPTIONS=-Xmx18g`; full compact function/string/entity exports, no full instruction list | Stopped after ~50 min, about 18.8 GiB private memory | No summary/inventory; stopped at <1 GiB free RAM after prolonged no output |
| Third attempt after additional wait | About 50 minutes total elapsed; second five-minute follow-up produced no files | Stopped at high memory pressure (0.8 GiB physical free, ~18.8 GiB working set); no oracle artifacts. Next attempt omits default-disabled AIF rather than raising heap |
| Reduced 22-analyzer Ghidra 12.3 attempt (AIF omitted, `-Xmx12g`) | Failed at project close after about 29 minutes; interval not separately timed | `AssertException: Can't checkpoint with locked buffers (1 locks found)`; no artifacts, free RAM 2.4 GiB before stopping. No further high-memory retries will be started |
| Reduced default 12.3 run: 22 Ghidra analyzers without AIF, 12 GiB heap, functions/strings/entities only | Failed after about 29 min, 2.4 GiB physical free before stop | `AssertException: Can't checkpoint with locked buffers`, no artifacts. No further Ghidra GTA retries are planned |
| `.\build.bat analyzer_cli` | 53.298 s | Current native comparison binary built successfully; existing warning set only |
| `analyzer_cli.exe --exe C:\Users\Fleynaro\Downloads\GTA5.exe --config services/analyzers/tests/cli/gta5_default_without_aif.json --oracle build/gta5_default_profile_oracle_20261024/ghidra/functions.json --strings-oracle build/gta5_default_profile_oracle_20261024/ghidra/strings.json --progress-json build/analyzer_parity_audit_20261028/gta5_native_ghidra1213/progress.json --summary-json build/analyzer_parity_audit_20261028/gta5_native_ghidra1213/summary.json --no-dashboard --no-telemetry` | Stopped after ~38 min; progress unchanged at DSA 0/6,223,310, peak private ~15.5 GiB | No summary/match count. This pre-fix run is retained only as performance evidence; comparator Ghidra 12.1.3 |
| Single status + progress snapshot after native monitor cap | About 10 minutes later | Still active at global switch-indexing step, 6,223,310 instructions total; current work not yet completed. 15.5 GiB private / 14.6 GiB working set, 1.5 GiB physical free; estimated 21 min process CPU |
| Subsequent scheduled progress snapshot | 10 minutes later | No progress/file delta: still `indexing indirect branch instructions`, 0/6,223,310; no summary. Within 50-minute run deadline; final bounded wait only |
| Single status/log check after scheduled wait | Approximately 15 min later | Still active, 18.8 GiB private / 16.7 GiB working set, 1.3 GiB physical free; output directory empty, no OOM reported |
| Second scheduled status check, `Win32_Process` CPU/memory snapshot | Approximately 10 min later | Python/JVM process remains CPU-active (~3,666 s CPU at report time), ~18.8 GiB working set, physical free ~0.5 GiB, still no inventory artifacts; classified resource-intensive, not hung |
| Shared index/cache focused filter: `.\build.bat shared_function_body --test --gtest_filter=AnalysisContextIndirectBranchIndexTest.*:AnalysisContextStringComponentTest.PreservesComponentsOnCheckpointAndFailedWrite` | First CTest 0.81 s failed due an undrained fixture event; corrected rerun 0.59 s | Sparse BRANCHIND range query and checkpoint restore pass |
| `.\services\analyzers\decompiler_switch_analysis\build.bat --test` | 4.68 s CTest | All DSA tests pass |
| Final `.\build.bat analyzer --test` after DSA sparse index | 15.37 s CTest; 94 incremental build steps | Compiles successfully and passes 33/33 registered analyzer test executables |
| Post-DSA-001 `.\build.bat analyzer_cli` while prior CLI held image | One failed link, LNK1168 | Lock holder was the tracked prior GTA5 process; after stopping it, the 23.782 s rebuild linked successfully |
| Pre-CFI-correction instruction-event native GTA5 run against 12.1.3 oracle | Stopped before summary | DSA completed 21 calls / 30 input events / 6,225,139 addresses; Call-Fixup reached 299,256 calls from 299,262 reference-heavy events |
| `.\services\analyzers\call_fixup_installer\build.bat --test` after priority/reference correction | 0.36 s CTest | All Call-Fixup tests including priority301/no-reference-trigger assertion pass |
| `.\build.bat analyzer --test` after CFI correction | 13.44 s CTest | All 33/33 analyzer test executables pass |
| Post-CFI-correction native GTA5 run | Not started | Requires final `analyzer_cli` relink and a unique output folder |
| Full analyzer suite after typed modifier events, with CMake jobs=2 and CTest jobs=1 | 49.81 s end-to-end; 41.52 s CTest | All 33/33 tests pass; this supersedes the concurrent native-memory run that previously caused LNK1102/SEH failures |
| Final GTA5 run after FID/Demangler/ASCII one-time and typed Call-Fixup events | 558.230 s; completed with tolerated errors | Full summary and differentials below, oracle version is historical Ghidra 12.1.3 |

### GTA5 Result (Historical 12.1.3 Oracle)

Input identity is consistent: `GTA5.exe`, 60,339,200 bytes, SHA-256
`9bd5e3e471900734d605aefbb0de3a931b021c16b1ea0a2dff7cdc44d6ed2f63`. Current C++ ran the AIF-disabled 22-analyzer
profile from [`gta5_default_without_aif.json`](../services/analyzers/tests/cli/gta5_default_without_aif.json),
against the complete historical oracle [`functions.json`](../build/gta5_default_profile_oracle_20261024/ghidra/functions.json)
and [`strings.json`](../build/gta5_default_profile_oracle_20261024/ghidra/strings.json). That oracle's
[`SUMMARY.md`](../build/gta5_default_profile_oracle_20261024/ghidra/SUMMARY.md) explicitly says **Ghidra 12.1.3 PUBLIC**,
not 12.3. See final native [summary](../build/analyzer_parity_audit_20261028/gta5_native_ghidra1213_final/summary.json)
and [progress](../build/analyzer_parity_audit_20261028/gta5_native_ghidra1213_final/progress.json).

| Metric | Ghidra 12.1.3 oracle | Native current | Difference/interpretation |
|---|---:|---:|---|
| Local functions | 157,185 | 148,794 | Native inventory is smaller |
| Exact function matches | - | 148,734 | 94.62% of the historical Ghidra function universe |
| Missing/pending expected functions | - | 8,395 | Counts reported by the native oracle comparator |
| Function body mismatches | - | 56 | Expected function entries whose bodies are not exact |
| Native-only functions | - | 60 | Derived as native total minus exact matches; inspect per-address report for classification |
| Analyzer errors detected | - | 8,457 | Completed with tolerated errors; not a clean parity pass |
| Call-fixup mismatch functions | - | 2 | Oracle comparison field |
| No-return mismatch functions | - | 0 | Oracle comparison field |
| Instructions | 6,381,692 | 6,310,828 | Native has 70,864 fewer (1.11%) |
| References (raw aggregate) | 2,907,893 | 4,577,866 | Native has 1,669,973 more (57.43%); types are not normalized (e.g. Ghidra READ/WRITE vs native STACK/SCALAR/FALL_THROUGH), so raw totals are diagnostic, not equality evidence |
| Data/code units (raw aggregate) | 545,539 | 296,496 | Not apples-to-apples: Ghidra count includes 145,815 undefined-star and other default code units; native count is top-level stored DataObjects |
| Stack variables | 418,218 | 409,052 | Native has 9,166 fewer in these two schemas |
| Strings | 24,972 | 24,920 | String oracle comparison found 24,265 matched rows, 53 missing native rows, 14 native-only rows and 654 field-mismatch rows (298 aggregate mismatch records) |
| Bookmarks | 22,110 | 18,262 | Raw totals differ by category/coverage |
| Symbols | 809,185 | 522 | Incomparable without normalization: Ghidra count includes 806,560 DEFAULT labels; native summary reports analyzer-owned symbols |

The run completed in **558.230 seconds (9:18.230)** with status `completed_with_tolerated_errors`; `require_all_functions=true`
and an unlimited tolerated error count were configured for evidence collection, not to claim pass. It used the option set
in `gta5_default_without_aif.json`; material differences from the Ghidra 12.1.3 oracle include AIF being explicitly off,
native decompiler timeout 30 s vs Ghidra 60 s, native address-table minimum entries 0/adaptive vs Ghidra minimum table
size 2, and native FID minimum instruction count 10 vs Ghidra's FID instruction-count threshold 14.6 (different units).
Native's generic+X86 constant propagation split also differs from Ghidra's single x86 analyzer. Thus **148,734 exact matches
is a useful historical comparison, not equivalent-configuration Ghidra 12.3 parity**. The fresh 12.3 small ASCII oracle
does independently match 21/21 strings, but no complete 12.3 GTA5 result is available due the recorded JVM/checkpoint
failures.

The scheduler FIFO/one-time lifecycle, typed modifier events, aligned strings, i386 context, and DSA sparse
instruction index/events have source-backed tests. The latest serial-resource full analyzer run passes 33/33. A full
native GTA5 comparison completed in 558.230 seconds against the available *Ghidra 12.1.3* oracle: 148,734 exact matches
of 157,185 expected functions (94.62%), 8,395 missing/pending, 56 body mismatches, 2 call-fixup mismatches, and 60
native-only entries. Raw instruction/reference/string results are detailed above. This is not Ghidra 12.3 parity:
three fresh GTA5 12.3 export attempts failed before producing complete inventories, and the historical oracle also has
material option differences. A separate full AIF-enabled native run is active because the user's 24-analyzer selection
enables AIF; it has no equivalent 12.3 oracle and will be labelled separately. Remaining analyzer and exact typed-phase
gaps prevent a claim of complete parity. No formatting, tidy, commits, or pushes were run.
Transient evidence: [`LastTest.log`](../build/Testing/Temporary/LastTest.log), overwritten by later test runs.

## Performance and Process Reflection

- The fresh native/reference comparison takes 1.101 s without another build. Exact indexed string lookup avoids
  materializing a new global address index; metadata remains 65,537 fields/64 per owner/32 MiB charged maximum.
- Latest complete analyzer run uses 15.72 s of CTest and 64.435 s end-to-end (chiefly relinking/configuration). No
  unrelated full-project suite ran. The optional-value/private-API test assumptions caused recorded compile retries;
  inspecting return types and public scheduler boundaries before edits would avoid them.
- JAVA runtime comparisons proved multiple old fixture classifications wrong (valid EOI forms and AUTO re-selection),
  so source-backed input/config corrections preserve rejection/stability assertions while adding the actual Java cases.
  Generic loop assumptions were not turned into stricter or more idempotent native heuristics merely to pass tests.

- Elapsed through 19:34 UTC: approximately 53 minutes from the task start. Early investigation/edit allocations were
  not instrumented separately. Measured focused command time totals 283.848 seconds plus the approximately one-minute
  unmeasured failed compile. Each repeat addressed a concrete failure; no full-project build was run.
- The first full analyzer milestone adds 135.227 seconds to command time (419.075 measured seconds in total,
  approximately seven minutes, plus the unmeasured initial compile). Only the explicitly requested analyzer suite was
  run, not unrelated project tests. Narrow validation will be used for the remaining ASCII failures before another
  full analyzer milestone.
- Through 19:52 UTC, approximately 70 minutes elapsed since the original task start. Alignment validation and the
  ASCII inventory diagnostic add 88.282 measured seconds, for 507.357 seconds (~8.5 minutes) of measured build/test
  time plus the unmeasured initial compile. Remaining time was primarily source investigation, report writing, and
  coordinating audits; no timer/sleep wait or parallel-build contention was introduced.
- Changes to shared module interfaces rebuild dependent analyzers even through the focused wrapper. Batch related
  shared changes and avoid comment-only source edits between builds to reduce this cost.
- Subscription sorting is bounded by a few dozen registered analyzers, with no listing-wide scan, additional cache,
  or disk growth. Existing event storage budgets are unchanged. Unconditional reentry may increase work; no
  large-binary speed/memory improvement is claimed before measuring convergence after subscription migration.
- All builds are coordinator-owned to avoid competing Ninja processes. Issues encountered: two false-positive audit
  conclusions, a private-test-API retry, a loader-fixture retry, and one misplaced child report. Trace Java helpers to
  their factories before coding and require absolute worktree report paths to prevent repetitions.

## Final Outcome

Task remains in progress. The previous code state passed 33/33 analyzer tests; Call-Fixup priority/reference-trigger
correction has just been applied and must be tested next. ASCII strings match the fresh Ghidra 12.3 fixture 21/21;
i386 operand-size defaults and DSA instruction events/incremental branch index are corrected. GTA5 progress showed DSA
completed in 21 calls, but Call-Fixup then generated 299k callbacks; its reference trigger is now removed, and a new
native run is pending. Fresh GTA5 Ghidra 12.3 export failed under JVM/checkpoint constraints. Only Ghidra 12.1.3 has a
complete GTA5 inventory, so comparison counts will be version-labelled and cannot demonstrate 12.3 parity. Exact
AnalyzerType splits and many remaining analyzer/loader/reference behaviors are still open.
