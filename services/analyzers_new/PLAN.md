# Exact Ghidra Analyzer Port Plan

Verification strategy superseded on 2026-10-19 by [Oracle-First Analyzer Equivalence Workflow](ORACLE_VERIFICATION_PLAN.md). That document governs source/provenance, import-state, instrumentation, first-divergence and final acceptance gates. The historical implementation checkpoints below remain evidence, not a recommendation to continue result-driven patching or full GTA reruns before those gates pass.

Status: all ten analyzer source directories compile and the real PE/Sleigh CLI completed an unrestricted core-PE run with every selected analyzer dispatched (81 tasks, zero pending, 44 functions/460 instructions/477 references/106 data). HashMap tree bins, pattern resource selection, source parse-conflict classification, source transaction identity, unsigned clipping and provenance lifetime bugs were fixed from runtime evidence. Exact Ghidra equivalence and GTA validation remain pending; the manifest explicitly marks export omissions. Current evidence: [compile-and-run report](../../tasks/2026-10-19_16-50-20_compile-run-analyzers.md).

Current checkpoint (2026-10-19 20:02 UTC): five focused checks pass, including the real all-ten PE pipeline. GTA diagnostic runs have not completed; the latest has no final manifest and no live process, with telemetry ending during Disassemble. Function interval indexes and mutation-only event collection are validated on the fixture, but no GTA speedup or Java parity is claimed. Instrumented Java launch recovery has not produced a matched final export.

Current live-run checkpoint (2026-10-19 20:59 UTC): the uncapped GTA process is still active and advancing past2800tasks; interim telemetry shows31359functions,1924302instructions,2150data. No completed GTA export exists. A saved instrumented Ghidra12.3core-fixture oracle is now verified as completed, with the same fixture hash but differing import state and propagation-thread/resource provenance. The full entity comparator rejects native's missing category files; import/export source audits are underway and no equivalence is claimed. See [live run and comparison evidence](../../tasks/2026-10-19_20-21-49_gta5-native-run.md).

## Historical checkpoint (2026-10-19 15:52 UTC)

- The `analyzers_new` build mode currently targets `analyzers_new_shared` and `analyzers_new_cli`; it does not add any of the ten per-analyzer CMake directories. The passing `analyzers_new_contracts` test checks dependency/contract observations only.
- The shared target now includes `Analyzer.cppm`, `AbstractAnalyzer.cppm` and `Analyzers.cppm` in addition to its earlier model/semantics/contract modules. `NonThreadedXmlPullParserImpl` and the pattern helper graph compile in the default and Debug configurations after removing a redundant inherited-overload declaration that triggered MSVC 14.51 IFC C1001. The active dependency file set now has explicit local base directories and configures/builds successfully.
- `EntryPointAnalyzer` and `FunctionAnalyzer` currently import modules absent from the registered graph, including `analyzers_new.analysis`, `CreateFunctionCmd`, `Disassembler`, `PseudoDisassembler` and `CreateThunkFunctionCmd`. The exact missing closure is under audit; do not activate a target by substituting stubs or old analyzer algorithms. Their per-folder CMake file sets now use explicit `TYPE CXX_MODULES` and local base directories but remain inactive.
- `tests/cli/main.cpp` is a source-contract probe, not the requested PE runner. The model has reusable address sets and partial in-memory memory blocks/maps, but its Program/listing/function/symbol/reference managers remain abstract. PE loading (`PeLoaderService`/`PeImage`) and one-instruction decode (`SleighService::decode`) are reusable primitives; flow disassembly, entity managers, commands and scheduling must be new source-backed adapters, not calls through the old `AnalysisContext` algorithms.
- The wider import inventory confirms the same closure issue in simpler-looking analyzers: `StringsAnalyzer.cppm` is the only file in its current local CMake set but imports five helper modules not yet present (`NGramUtils`, `StringAndScores`, `FoundString`, `StringSearcher`, and `DataUtilities`). Other analyzer source sets likewise stop at missing commands or algorithms. Do not claim that fixing per-folder CMake syntax makes those targets buildable.
- The focused dependency port ledger and source README now reflect the two successful dependency builds. They explicitly distinguish buildability from the still-unverified XML token, pattern, selected-memory and GTA runtime differentials.
- `ghidra::util::Msg` now provides the three overloads called by selected analyzer source as correlated structured OTel logs. Its source inventory row is regenerated from the pinned Java checkout; only 3 of 18 `Msg.java` methods are currently transferred, GUI APIs are outside this call closure, and exception payload text is redacted. The helper compiles, but no telemetry-capture test exercises it yet.
- The Java inventory is now 177 source files / 3,722 declared methods after locking the direct raw-p-code `SequenceNumber` and `Varnode` dependencies. The focused contract CTest passes after the Msg addition, but still exercises only shared dependency contracts and not any analyzer callback.
- The Msg adapter now also retains the original private constructor, keeping the Java static-utility class non-instantiable. The focused RelWithDebInfo build and contract CTest pass after this final surface adjustment; OTel record contents have not yet been exercised or queried.
- Every analyzer/dependency CMake file set now has an explicit `CXX_MODULES` type, a unique file-set name and a local base directory. This prevents nested function-start/dependency source roots from sharing one file set; top-level CMake still excludes these folders, so actual analyzer compilation remains pending.
- A shared `analyzers_new_msg_telemetry` test captures the mandatory `Msg.error` record and verifies its stable attribution, category and redaction. The analyzer build wrapper now selects both this test and the source contract. The test exercises in-memory OTel capture only, not exported traces or actual analyzer stages.
- `Program.cppm` now declares the original address, address/size, and Varnode register lookup overloads required by the thunk candidate path; the focused build recompiles it successfully. They remain abstract contracts, so this is not a concrete Program implementation or analyzer execution.
- The raw `SequenceNumber`/`Varnode` model partitions are now included in the focused shared target and their original sources are locked. The source inventory is 177 Java files / 3,722 methods. `PcodeOp`, decoded-instruction population and runtime managers remain direct dependency gates.

## Objective and non-negotiable acceptance criteria

Implement a fresh C++23 translation of the selected Java Ghidra analyzers, preserving behavior on the actual configured execution path. Do not expand this into a general Ghidra Program/database/runtime port. Trace the methods each selected analyzer really calls, reuse existing project modules where their behavior satisfies that contract, and add only the smallest missing adapter or primitive. When a dependency has broader functionality than these analyzers exercise, document the boundary instead of copying the unused framework. Do not replace selected analyzer algorithms with heuristics, import oracle results, or hide unsupported behavior behind successful no-ops. Compile-only scaffolding is not a completed analyzer.

The ten requested analyzers are Disassemble Entry Points, Subroutine References, Function Start Search, Create Address Tables, Reference, Data Reference, Constant Propagation, ASCII Strings, Call-Fixup Installer, and Shared Return Calls. Each receives a separate directory with `src/`, CMake integration, a local build wrapper, `README.md`, and `GHIDRA_PORT.md`. Every ported method carries its original repository-relative Java source path in an additional documentation comment. Preserve original license notices and identify translated code.

Completion requires a finished GTA V run in both implementations with identical effective configuration, identical initial state, a drained analysis queue, and zero differences in canonical entities: function entry/body ranges and attributes, instruction boundaries and flow overrides, references including operand/type/source/primary identity, defined data and strings, symbols, context and relevant properties/bookmarks. Counts alone are insufficient. Runtime equivalence additionally requires equal semantic scheduler/mutation sequences and matching meaningful algorithm checkpoints. Timestamps, trace identifiers, allocation details and elapsed durations are compared as diagnostic metadata rather than semantic identity.

## 1. Freeze sources, input and executable configuration

- [x] Create the worktree pair using the repository script; keep changes and reports only here.
- [x] Create the task execution report before implementation.
- [x] Read the supplied oracle guide; locate the prior CLI and instrumented oracle.
- [ ] Finish reading the supplied deep dive and inspect all ten real Java sources, superclasses, nested classes and actual called dependencies.
- [ ] Rebuild the source/method ledger around the ten analyzers' exercised call paths. The preliminary broad scan (174 files; 3,653 methods) is discovery material only and does not define port scope.
- [ ] Record the instrumented oracle commit and complete the instrumentation-only audit of its changed sources before treating it as a trusted behavioral reference.
- [ ] Resolve the actual GTA V binary and SHA-256 without committing local paths. Freeze language/compiler/processor spec, pattern corpus, string model, loader options, executable memory blocks, external entries, import references and initial function/data/context state.
- [ ] Record the exact analyzer names, implementation subclasses, default options, early-thunk setting and enabled phase companions. Do not silently disable a default merely to reduce differences.

Confirmed dependency: `CreateThunkAnalyzer` inherits the same displayed name `Subroutine References`, registers separately at priority 202 and defaults `Create Thunks Early` to true. The ordinary `FunctionAnalyzer` runs at priority 399. An exact default run needs both registrations even though the UI/profile has one name. The older guide's `--no-create-thunks-early` comparison is a deliberately different configuration, not the acceptance default for this new port.

Gate: the source lock and run manifest identify one reproducible reference, not a moving upstream branch or an unrelated installed Ghidra.

## 2. Bound dependencies to the selected execution paths

- [ ] For each selected analyzer, record only methods reached from its registration and the chosen GTA V configuration, including relevant callbacks and deferred actions. Classify each dependency as existing-and-audited, a small adapter, a translated primitive, or a concrete blocker.
- [ ] Search the existing C++ project for compatible address, reference, symbol, listing, function, context, memory, monitor, option, command and scheduling APIs before adding new modules. Reuse those APIs when their observable behavior matches the analyzer's contract.
- [ ] If an existing API is close but differs, identify the specific invariant that affects the selected analyzer and bridge or fix only that boundary. Do not reproduce general database persistence, a full manager hierarchy, unused XML modes, unrelated concurrency APIs, or other unexercised Ghidra infrastructure.
- [ ] Keep Java semantics exact at the selected boundary: relevant address/range ordering, reference precedence, function body sets, iteration order, cancellation, scheduling, callbacks and command outcomes. Explicitly list unsupported behavior that can be reached by the chosen input/configuration.
- [ ] Add a dependency module only after its direct call site and smallest required surface are identified. Require a root review before adding another broad framework layer.

Gate: each analyzer has a bounded, source-backed call-path ledger and no reachable operation silently succeeds when unsupported. Do not port methods and classes that are outside those paths merely to increase source-count coverage.

## 3. Establish comparable entities and telemetry before expensive runs

- [ ] Define a lossless canonical entity inventory, separate from existing normalized application projections. Include full discontiguous function bodies and complete reference identity; preserve all distinctions that the analyzers read.
- [ ] Adapt the supplied CLI/report infrastructure under `tests/cli` with an independent target and the fresh in-memory program model. Keep it excluded from normal application persistence and default build targets.
- [ ] Add import-only snapshot comparison. Resolve the first loader/context mismatch before diagnosing analyzer output.
- [ ] Align semantic logs/spans with the actual instrumented Java helper and scheduler. Use the shared C++ telemetry API, with operation/trace correlation, phase/invocation identifiers, priority, input-set digest, entity deltas and bounded checkpoint attributes. Keep detailed canonical event streams in build-tree artifacts rather than unbounded indexed telemetry labels.
- [ ] Verify the installed oracle JARs contain the intended instrumentation. Use the existing read-only Grafana connection and infrastructure; do not restart or modify shared observability services.

Gate: initial state and instrumentation are independently verified; telemetry records real work and does not manufacture matching stages.

## 4. Translate and audit the analyzers method by method

Translate in dependency order; preserve the Java names rather than wrapping old analyzer algorithms. The following groups describe development order, not a replacement runtime schedule:

1. `EntryPointAnalyzer`, `FunctionAnalyzer`, and the required disassembly/function commands.
2. `FunctionStartAnalyzer`, all used nested actions, phase subclasses, pattern parser/matcher, protected-code and pending postconditions.
3. `AddressTableAnalyzer` and `AddressTable`, including rejected candidates, target checks and rescheduling the remainder.
4. `OperandReferenceAnalyzer` and `DataOperandReferenceAnalyzer`, including persistent state, pointer/string/table decisions, thunk correction and deferred code discovery.
5. `ConstantPropagationAnalyzer`, the processor-selected subclass, symbolic propagator/context and evaluation callbacks; preserve arithmetic widths and flow/context merges.
6. `StringsAnalyzer` and exact string-search/model/overlap/offcut/reference validation.
7. `CallFixupAnalyzer` and dependency commands for flow/body repairs and all manager feedback.
8. `SharedReturnAnalyzer` and `SharedReturnAnalysisCmd`, including computed-flow guards, contiguous-body assumptions and flow-override events.

For each class, compare every transferred method against the locked Java body after translation. Maintain a per-method ledger with source range/hash, C++ location, called dependencies and transfer status. Review numeric conversions, Java signed overflow/shift semantics, object identity/equality, iterator order, null/optional behavior and exception handling. Do not mark pending methods transferred merely because their signatures exist.

## 5. Compile and compare with fast feedback

- [ ] Extend the existing `analyzers_new` focused build mode to compile every translated analyzer target and provide runnable analyzer CLI behavior using MSVC, C++23 modules, `import std;`, CMake/Ninja and existing vcpkg dependencies. The current mode builds only shared contracts and a probe; preserve incremental output and do not add per-analyzer unit tests, as requested.
- [ ] Compile each translated dependency group and then all ten analyzers and the CLI. Record exact command, duration and failures in the task report. Do not run formatting/tidy or full-project builds.
- [ ] Exercise the existing integration PE through both CLIs to validate import, export, scheduler completion and OTel correlation before the first large run. This integration check is not a substitute for GTA V acceptance.
- [ ] Execute a fresh matched instrumented Java oracle on GTA V. Generate complete canonical inventories, effective configuration, progress, semantic event stream and telemetry correlation. Launch PyGhidra only through `scripts/run_ghidra_python.bat` if that route is used.
- [ ] Execute the fresh native port against the same bytes and configuration. Follow meaningful progress and failures through Grafana Loki/Tempo; retain operation and trace IDs. Avoid recurring shell polling when a synchronous bounded command suffices.
- [ ] Compare initial state, then earliest scheduler/checkpoint divergence, then the affected entity mutation. Repair the actual source/dependency discrepancy, rerun the narrow reproducer, and only then repeat the expensive GTA pass.
- [ ] Finish with a drained-queue GTA V comparison across every entity category. Verify complete inventories and raw range/reference identities rather than sampled dossiers or equal totals alone.

Gate: a run with timeout, cancellation, an error budget stop, missing inventory, unimplemented dependency, or unverified oracle installation cannot pass.

## 6. Finish and report evidence

- [ ] Synchronize every module README, source navigation link, per-method ledger and `GHIDRA_PORT.md`; record every intentional storage-only difference and any remaining limitation.
- [ ] Inspect the final diff for accidental existing-analyzer coupling, secrets, local paths, unrelated changes, English documentation and meaningful comments on every changed declaration/branch.
- [ ] Update the execution report with final build/run commands, durations, run counts, comparison results, Grafana evidence and measured process reflection.
- [ ] Report the actual completion state and links to plan, sources, run summaries and discrepancies. Never call a partial port equivalent.

## Speed strategy and risks

The shortest reliable path is a thin vertical slice per analyzer: verify the existing native boundary, port only the missing behavior directly exercised by the analyzer, compile it, and then compare its first meaningful entity mutations. Reuse the existing toolchain, telemetry transport, PE decoder and report tooling only after auditing their contracts. Preserve the selected analyzer algorithm structure so a Java/C++ side-by-side review stays practical. Use import and phase checkpoints to avoid repeated multi-hour full-binary experiments. Do not spend time rebuilding Ghidra modules whose verified installed artifacts already match or porting unused framework surface.

The largest risks are transitive engine dependencies (disassembler, function body computation and symbolic p-code), different loader-created state, processor-specific analyzer selection, deferred Function Start phases, and domain-event batching/queue tie ordering. These must be measured and closed explicitly; a syntactically direct Java translation alone does not establish equivalence.
