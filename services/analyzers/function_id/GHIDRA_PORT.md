# Ghidra Port Evidence

- Original analyzer: [`Ghidra/Features/FunctionID/src/main/java/ghidra/feature/fid/analyzer/FidAnalyzer.java`](../../../../Ghidra/Features/FunctionID/src/main/java/ghidra/feature/fid/analyzer/FidAnalyzer.java).
- Original application command: [`Ghidra/Features/FunctionID/src/main/java/ghidra/feature/fid/cmd/ApplyFidEntriesCommand.java`](../../../../Ghidra/Features/FunctionID/src/main/java/ghidra/feature/fid/cmd/ApplyFidEntriesCommand.java).
- Existing native infrastructure: [`../../function_id/src/function_id.cppm`](../../function_id/src/function_id.cppm), [`../../function_id/src/hasher.cppm`](../../function_id/src/hasher.cppm), and [`../../function_id/src/database.cppm`](../../function_id/src/database.cppm).
- Native analyzer: [`src/function_id.cppm`](src/function_id.cppm).
- Native test: [`tests/function_id_analyzer_tests.cppm`](tests/function_id_analyzer_tests.cppm).

## Preserved Behavior

The native module retains priority `799`, packed `.fidb` opening, x86 language filtering,
Sleigh-derived instruction hashing, PE relocation masking for HIGH/LOW/HIGHLOW/HIGHADJ/DIR64 fields, the four-unit
hasher minimum, and the 14.6 default score threshold. If multiple best-score names remain ambiguous, a score below 30
now suppresses all native labels, name changes, and bookmarks, matching the early return in
`ApplyFidEntriesCommand.processMatches()`. The current gate compares exact names, leading-underscore variants, and
balanced template-stripped MSVC-decorated names. A Ghidra 12.3 fixture verifies that two unrelated names scoring 25.4
do not receive markup. Name analysis remains partial: Java uses the program demangler, common-base handling, and
demangled base-name strategies to choose labels and bookmark wording. The native approximation can still classify or
name some tied matches differently. Function ID bookmark category/comment shape is retained for handled cases.
The analyzer constructs the same call-family evidence used by `FidProgramSeeker`: unique
child hashes from calls in a function body, unique parent hashes from calls to a function entry and its direct thunk
entries, and thunk following for child hashes. Matches from all loaded databases are culled together at the global
best score, as `FidProgramSeeker.lookupFamily()` does across the combined query service. External and thunk functions
are skipped for markup, matching the explicit thunk guard in `ApplyFidEntriesCommand`; tests use the real fixture
database to verify thunk exclusion and imported-name/primary-symbol retention. Database paths may be files or
directories and are processed in deterministic order.

The native analyzer builds one immutable sorted [`RelocationIndex`](../../../services/function_id/src/types.cppm)
per pass and shares it across function hashes. This replaces repeated full relocation-table scans while retaining
the original half-open operand-overlap test; focused tests compare indexed queries against the previous linear
predicate, and the analyzer fixture continues to exercise the real packed database path.

## Native Event-Scoped Reuse

The Java command applies FID entries from the program's current function selection. The native analyzer additionally
caches each considered function's ordered instruction-start signature and merged database result. Its first callback
scans the current function map; later callbacks use `function_added` and `function_changed` event addresses when the
analysis context, options, and database generation remain stable. A matching signature lets the analyzer reapply the
cached answer through the same symbol/name APIs without rebuilding the instruction vector or querying the database.
This is a native scheduling optimization, not a new Ghidra-visible matching rule. Context/database/option changes,
removal events, absent event coverage, or cancellation force a full scan so stale answers cannot survive invalidation.
The real-database regression tests verify that a metadata-only event inspects zero instruction records and preserves
a higher-priority user-defined name. The cache also retains neighbor hashes and relation signatures; an affected
function rechecks its direct callers and callees so a changed relation score cannot leave a stale cached match.

## Public API Boundaries

`AnalysisOptions.function_id_always_apply_labels` maps Ghidra's `Always Apply FID Labels` option and defaults to
false. With the default, any imported or user-defined symbol at the exact function entry suppresses all FID labels
and bookmarks, as `ApplyFidEntriesCommand.hasUserOrImportedSymbols()` does; the override test covers the opt-in path.
`AnalysisOptions.function_id_ignore_database_filters` maps Ghidra's default-off filter override. By default, matching
uses the PE's `windows` compiler specification and the configured source-language ID set, as `FidProgramID` does.
`function_id_minimum_instructions` defaults to four to avoid the previous native-only ten-instruction prefilter.
Score-threshold and multiple-name-threshold values remain the Ghidra service defaults rather than user-configurable
native options. `AnalysisContext` has no plate-comment or source-type mutation, so Java's detailed function comments
are not represented. The function name, aliases, and bookmark remain the native markup forms. No alternate parser,
hasher, or FID database is introduced.
