# Source Language Support Analyzer Assessment

## Task Statement

Determine whether Ghidra's `Source Language Support` analyzer can be omitted from the native analyzer profile used for oracle-alignment testing, or whether it has effects that require a native implementation. Inspect the Ghidra 12.3 implementation and the integration-fixture traces, distinguish fixture-specific behavior from general behavior, and document the conclusion and profile implications.

## Execution Timeline

- 2026-10-25 20:20:19 UTC — Created this report in the active native worktree. Confirmed the native Ghidra 12.3 trace profile excludes SLS and identifies it as fixture-inert.
- 20:20–20:22 UTC — Read Ghidra's SLS analyzer, service, and language providers. The corrected isolated oracle trace has two SLS invocations, 11,076 µs and 221 µs, each with no output mutations and unchanged entity counts.
- 20:22–20:25 UTC — Added explicit analyzer and lifecycle filters to the JSONL comparator and documented that SLS can be excluded only for this fixture. Discovered and normalized the two runtimes' artifact snapshots to common counters; confirmed that the initial `data` counter differs, native 257 versus Ghidra 1,880.
- 20:25–20:30 UTC — Compared the actual Known callback inputs and outputs. Initial memory input ranges match exactly. Added diagnostic options for ignoring artifact snapshots and comparing progress rows only on request; normalized expected callback API labels. Known's four mutations then match, and comparison advances to PDB Universal.

## Implementation Details

Ghidra's [`SourceLanguageAnalyzer.java`](../../ghidra-12.3-jsonl/Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/SourceLanguageAnalyzer.java) is a default-enabled one-time byte analyzer. It calls [`SourceLanguageService.java`](../../ghidra-12.3-jsonl/Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/util/sourcelanguage/SourceLanguageService.java), stores detected source-language IDs in the program, and by default applies matching compiler-spec extensions when exclusive access is available. The loader already runs the same detector during import. The resulting IDs are also used by `Apply Data Archives` and language-specific analysis, so this feature is not globally disposable.

On the current MSVC PE fixture, no supported source-language provider matches. The PE Rust provider scans `.rdata` for signatures; the PE Swift provider requires `.sw5*` blocks; Objective-C detection is Mach-O-only. The binary inspection and signature checks documented in [`native-oracle-step-alignment.md`](2026-10-25_17-45-09_native-oracle-step-alignment.md) found none of those indicators. In the latest corrected Ghidra trace, both SLS calls have `output_event_count: 0`, `mutation_count: 0`, empty mutation maps, and identical before/after counts. `completed_with_changes` is a callback outcome label and does not mean the trace observed a mutation.

Therefore, SLS can be omitted from this fixture's native profile and callback parity comparison. Do not remove source-language support from the product; Rust, Swift, or Objective-C binaries can receive compiler-spec extensions and language data archives through it. No native analyzer implementation was added in this investigation.

The oracle comparator at [`compare_analyzer_jsonl.py`](../../ghidra-12.3-jsonl/Ghidra/Extensions/AnalyzerIntegrationReport/scripts/compare_analyzer_jsonl.py) now supports explicit `--ignore-analyzer NAME`, `--ignore-native-lifecycle`, `--ignore-artifact-counters`, and `--compare-progress` options. Runtime callback method labels (`analyze` versus `added`) are normalized by default. Work-progress rows remain in both trace files but are skipped by default because the runtimes report different progress models. Documentation is in [`AnalyzerIntegrationReport/README.md`](../../ghidra-12.3-jsonl/Ghidra/Extensions/AnalyzerIntegrationReport/README.md).

## Problems and Resolutions

- The first Ghidra source lookup ran from the native worktree and failed; the code is in the sibling Ghidra worktree. The next lookup used the correct root.
- PowerShell does not support Bash brace-expanded paths. Replaced that query with explicit provider paths.
- The initial comparator stopped on a native-only artifact field. It now compares only common artifact counters by default; an explicit diagnostic option can omit snapshots entirely.
- The trace API labels expected callbacks differently (`analyze` versus `added`). The comparator now omits these runtime-specific labels while still comparing analyzer names, event inputs, and mutations.
- Generic progress records are at different positions and describe different models: Ghidra emits TaskMonitor status and native reports analyzer-specific checkpoints. They remain in JSONL, but comparison skips them unless `--compare-progress` is supplied.
- The native self-comparison initially used CLI defaults `native`/`ghidra`, so the native-only lifecycle filter acted on just one side. A direct self-check with both labels set to native passed. A PowerShell `python -c` quoting attempt failed; the corrected here-string piped to `python -` passed.

## Validation

- Inspected source behavior in Ghidra 12.3 `SourceLanguageAnalyzer`, `SourceLanguageService`, PE Rust/Swift providers, and the Mach-O Objective-C provider.
- Inspected the corrected oracle trace `ghidra-12.3-jsonl/build/oracle_trace_classification_v3/run-1792959468789-0`. SLS calls took 11,076 µs and 221 µs, each with zero mutations and unchanged function/instruction/data/symbol counts.
- Inspected native trace `re/build/analyzer_jsonl_alignment_oracle_classifier_v1/run-1792959537188-0`. The first Known callback and Ghidra Known callback have identical priority, input event kind, 3 memory ranges, addresses, and `input_address_count` (4,295,087,104).
- With SLS and native lifecycle callbacks filtered, the default comparison stops at the loaded-state `data` count: native 257 versus Ghidra 1,880.
- With `--ignore-artifact-counters`, runtime callback labels normalized, and progress rows skipped, Known's four mutation records match: symbol removal/addition and function addition/change at external address `0x6`. The first remaining difference is PDB Universal detail record 2: native `pdb_type_added` versus Ghidra `symbol_added`, both at address `0x0`. This is an event-model difference still under investigation.
- `python -m py_compile .\Ghidra\Extensions\AnalyzerIntegrationReport\scripts\compare_analyzer_jsonl.py` passed (0.66 seconds). Comparator `--help` passed and lists all four options. `git diff --check` passed.
- Ghidra self-comparison excluding SLS passed for 121 remaining callbacks (two SLS callbacks skipped on each side); it also skipped 121 progress rows per side. The direct native self-check passed for 30 analyze calls after excluding 35 lifecycle records. Filtered native/Ghidra comparison correctly returned exit code 1 at the first PDB event mismatch; that nonzero result is expected while the broader alignment task is incomplete.
- No fresh Ghidra build/run or native analyzer build was needed for this focused question; the corrected isolated oracle trace already existed from the active alignment task. No C++ source or analyzer profile setting was changed.

## Performance and Process Reflection

- Wall-clock duration: about 10 minutes 24 seconds (20:20:19–20:30:43 UTC).
- Estimated time allocation: roughly 3 minutes for source/trace inspection, 3 minutes for comparator and documentation edits, under 1 minute for successful checks, and about 3 minutes for repository path and command quoting recovery.
- Validation ran one Python compile check, one help check, two self-comparisons, and two cross-trace comparisons. No full or focused C++ test suite ran because runtime analyzer behavior was unchanged. The prior isolated Ghidra Base build took 1 minute 48 seconds; its corrected analysis run took about 24.25 seconds.
- Failed commands were PowerShell or worktree-context mistakes, not code/test failures: wrong repository-relative paths, brace expansion, inline Python quoting, and using different runtime labels for a same-run CLI comparison. Corrected checks passed within seconds.
- No parallel agents, worktree conflicts, rebases, or duplicate edits. For similar work, confirm the repository root before source lookups and use a here-string for nontrivial inline Python in PowerShell.

## Final Outcome

For this MSVC PE fixture, ignore `Source Language Support` in the matched native callback profile. Its two oracle calls made no recorded changes, and Known's input/output match after normalizing runtime-specific progress and callback labels. Keep the feature for programs where Rust, Swift, or Objective-C is detected. The broader alignment task remains active: the loader baseline differs, and PDB Universal is the next invocation mismatch.