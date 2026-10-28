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
suppresses all native labels, name changes, and bookmarks, matching the early return in
`ApplyFidEntriesCommand.processMatches()`. Name selection follows `MatchNameAnalysis`'s exact-name and
leading-underscore ordered-set stages: it deduplicates identical raw names, chooses the lexically first raw spelling
when all names share an underscore-insensitive base, and otherwise returns the reduced underscore-insensitive set
when that set is smaller. Distinct names that remain after these stages are labeled as non-primary alternatives,
without renaming the function to an arbitrary first candidate. A Ghidra 12.3 fixture verifies that two unrelated names
scoring 25.4 do not receive markup; this assertion was not weakened.

Name analysis remains partial. This analyzer target does not link the program demangler, so Java's demangled-no-template
and demangled-base-name stages are not approximated by decorated-name syntax stripping. Multiple-name application also
remains incomplete: the native configurable alias cap defaults to 3 rather than Ghidra's loop limit of 11, and the
shared context currently exposes no symbol/bookmark removal or symbol-type query with which to faithfully implement
cross-function duplicate filtering, conflict ownership cleanup, and the `FID_conflict:` primary-label/bookmark
lifecycle. These are follow-up requirements, not claimed parity. Accepted results still use native generic bookmark
text; Ghidra's same/different-name and library-detail wording remains missing.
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

The Java command applies FID entries from the program's current function selection. Native caches each considered
function's ordered instruction-start signature and merged database result within the one-time pass. Its initial BYTE
callback scans the current function map after loaded memory events at priority 799; the `AnalyzerDescriptor::one_time`
contract prevents FID's own name/symbol updates from scheduling another full identification pass. This now mirrors
Ghidra's `BYTE_ANALYZER` and `setSupportsOneTimeAnalysis()`. The native adapter still scans its current function map
rather than explicitly intersecting it with the callback's full execute/load AddressSet; this is a remaining selection
scope difference. The local cache retains neighbor hashes and relation signatures during the pass. The normalized
source-language filter set participates in cache settings because it changes candidate database eligibility.

Cancellation is checked at function boundaries, every 256 body instructions, throughout call-reference traversal, and
before/after each database query. The individual hasher operation, immutable database parser, and
`Database::identify()` candidate/relation scoring call are not interruptible because those APIs are outside this
analyzer module; a stop requested during one such call is observed after it returns. Full cancellation parity requires
a stop-token/predicate in the shared Function ID service API.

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
