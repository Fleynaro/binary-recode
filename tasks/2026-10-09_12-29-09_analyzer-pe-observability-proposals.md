# Observability Proposal: Analyzer Pipeline and PE Loader

## Purpose and scope

This source-based proposal identifies where to add OpenTelemetry spans, readable attributes, and structured logs throughout services/analyzers and the PE loader. The goal is operational transparency: an analysis run should show which analyzer ran, why it acted or did not act, how much input it examined, what it changed, where it stopped, and whether its result was complete.

The audit covers 29 analyzer implementation modules that register 34 legacy analyzer classes, the shared legacy analyzer framework, the separate EntryMaterializationAnalyzer, built-in registration, and the PE loader service and parser. The two CMake directories non_returning_functions_known and non_returning_functions_discovered contain build/test wrappers but no production src; their implementations are the two classes in non_returning_functions/src/non_returning_functions.cppm.

These recommendations are proposals, not implementation claims. Scores measure expected diagnostic value (10/10 means an early work item), not implementation effort or code risk.

## Current implementation

- Runtime observability already supplies analysis-operation spans, result categories, analyzer-set and option identities, artifact/decoder identities, and analysis scheduler counts. See [the runtime implementation report](2026-10-08_00-48-41_runtime-observability-implementation.md), [runtime analysis scheduler](../runtime/analysis/analysis_scheduler.cppm), [legacy analysis adapter](../runtime/project/analysis/legacy_analysis_adapter.cppm), and [observability policy](../docs/OBSERVABILITY.md). New spans should be children of this operation context; do not create unrelated roots or repeat parent identities.
- The legacy [analyzer manager](../services/analyzers/shared/src/analyzer_manager.cppm) already creates analysis.legacy_profile and one analysis.legacy_analyzer span per invoked analyzer. Each child records analyzer ID, input event count, added/removed event counts, and ok; caught std::exception adds error status and an error log. This cannot explain candidate filtering, no-op results, mutation counts, internal stages, budget exits, or why a candidate was rejected.
- Internal algorithm telemetry exists in [Call Convention ID](../services/analyzers/call_convention_id/src/call_convention_id.cppm), [Decompiler Parameter ID](../services/analyzers/decompiler_parameter_id/src/decompiler_parameter_id.cppm), and [PDB Universal](../services/analyzers/pdb_universal/src/pdb_universal.cppm). The first two have aggregate spans; Parameter ID also logs per-function exceptions. PDB Universal separates parse and apply and records symbol/promotion counts. Enrich these instead of duplicating them.
- [The PE loader service](../services/pe_loader/pe_loader_service.cppm) already creates pe_loader.load, pe_loader.open_image, and pe_loader.parse spans with basic image/region/import/export/relocation counts and a parse error log. The parser in [src/pe_loader.cppm](../services/pe_loader/src/pe_loader.cppm) has no telemetry import. Its CMake target depends only on ReCode::Std; the service target separately depends on ReCode::RuntimeTelemetry.
- The runtime [legacy analyzer adapter](../runtime/project/analysis/legacy_analysis_adapter.cppm) calls pe::PeLoader::load_file directly while preparing legacy analysis. That call is covered by the enclosing analysis operation but bypasses the PE service's pe_loader.parse span. Instrumenting only PeLoaderService leaves this parser call path opaque.
- The parser already records stable ParseErrorCode, offset, human-readable message, and complete/partial status. Relaxed mode may retain an image after COFF or directory errors. These are strong telemetry inputs: expose bounded categories and stage/offset context without logging input bytes.

## Shared instrumentation rules

1. Keep one invocation span per analyzer. Enrich the existing analysis.legacy_analyzer span. Add child spans only for expensive or independently failing stages such as scanning, database loading, decompilation, PDB parsing, or heuristic traversal.
2. Use readable, bounded values. Prefer named categories such as pe32_plus, function, rva_to_va, pattern_boundary_rejected, or iteration_limit. Render addresses as ram:0x401000 and retain address space and hexadecimal offset separately where filtering needs them. Use the PE machine_name() and directory_name() mappings; render section permissions as r-x. Keep sizes and counts numeric.
3. Make no-op distinct from failure. Use a bounded result set such as ok_with_changes, no_candidates, no_match, disabled, not_applicable_architecture, partial, cancelled, limit_reached, and error. Do not collapse disabled, no match, cancellation, a budget stop, and parser failure into generic success.
4. Summarize loops; sample decisions. Record input totals, accepted/rejected counts by stable reason, and output deltas. Do not emit one span/log per instruction, p-code operation, byte, symbol, resource, or table cell. Put a capped address sample on TRACE records and include suppressed-item counts.
5. Keep payloads out of telemetry. Do not emit PE/PDB bytes, full file paths, serialized records, full assembly/decompiler text, format-string contents, arbitrary constants, or unbounded mangled names. Include bounded normalized display names only where appropriate; keep hashes and lengths for raw decorated names.
6. Use logs for outcomes and failures. Emit one run summary at INFO when an analyzer changes state or returns a meaningful partial result; use DEBUG for routine no-op/skip summaries; WARN for recoverable degradation, unsupported cases, and capped exception summaries; ERROR when a run cannot complete. Carry operation ID, analyzer ID, component, result, and error stage/category where applicable.
7. Keep high-cardinality fields out of index labels. Addresses, IDs, names, hashes, and per-function values belong in span attributes or structured log metadata. Limit index labels to bounded component, result, severity, machine family, and stage categories.

## Cross-cutting proposals

### Shared analyzer framework

- **SH-01 — Complete the existing per-analyzer span contract (10/10).** In AutoAnalysisManager::analyze(seeds), enrich analysis.legacy_analyzer with descriptor priority, normalized scope/phase, trigger event-kind counts, input address count, and bounded input state sizes. Add per-output-family mutation deltas: instructions, functions, references, data, symbols, stack facts, constants, bookmarks, address tables, embedded media, PDB records/types, and archives. Prefer counters updated at mutation sites over a full map diff after each analyzer. Record explicit results for disabled/no-candidate runs. **Why:** the existing span identifies which analyzer ran and its duration, but zero output cannot distinguish normal no-match from an early gate or a lost mutation.
- **SH-02 — Trace dispatch, coalescing, limits, and lifecycle (9/10).** Add a profile-level dispatch stage or bounded events on analysis.legacy_profile with registered/triggered/scheduled/coalesced/executed/skipped/cancelled counts, max queue depth, processed/dispatched event totals, and whether maximum_events stopped the run. Count prerequisite failures and analysis_ended exceptions by lifecycle stage. Log an actionable WARN when setup is rejected or a work limit is reached. **Why:** a missing prerequisite, coalesced event, budget exit, and normal empty queue currently converge on sparse status.
- **SH-03 — Attribute mutations to their producer (10/10).** Instrument canonical AnalysisContext mutation boundaries in [analyzer_context.cppm](../services/analyzers/shared/src/analyzer_context.cppm): attempted, applied, duplicate/no-op, superseded-by-priority, overlap-rejected, and other typed outcomes by mutation family. Include the active analyzer ID already set by the manager. Preserve producer and promotion/discard counts when runtime adapters publish proposals. **Why:** overlap and source-priority normalization can reject discoveries after an analyzer reports them.
- **SH-04 — Make failure and cancellation self-describing (9/10).** At the manager boundary, record exception category, analyzer ID, stage, cancellation state, and a sanitized bounded diagnostic. Handle standard and unknown exceptions consistently; distinguish analyzer failure from analysis_ended failure. **Why:** the current catch handles std::exception but its error log contains only the analyzer name, and end callbacks can fail separately.
- **SH-05 — Report registry identity once (8/10).** At profile start, record registered analyzer count, selected profile type, and a stable analyzer-set digest only when the caller has not supplied one. Keep option-set digest, artifact digest, and decoder identity on the enclosing runtime analysis span as today. **Why:** operators need to know which pipeline ran, without repeating identities on all 34 children.

### Separate runtime entry analyzer and registration

- **ENTRY-01 — Observe entry materialization validation (8/10).** For [EntryMaterializationAnalyzer](../services/analyzers/entry_materialization.cppm), record snapshot revision, query-present state, function/instruction counts, cancellation, and diagnostic count on its runtime analyzer span. Use materialized, empty_functions, empty_instructions, query_unavailable, and cancelled outcomes; log an empty-materialization warning with counts and remediation. **Why:** the analyzer emits a diagnostic but has no telemetry explaining whether the query was absent or returned empty state.
- **ENTRY-02 — Record built-in registration coverage (7/10).** In [analyzer_builtin.cpp](../services/analyzers/analyzer_builtin.cpp), expose the registered class count and bounded profile/category counts at the aggregate registration boundary. Compare with the expected count already checked by the legacy adapter. **Why:** a build may contain an analyzer module that the aggregate executable forgot to register.
- **ENTRY-03 — Distinguish validation inputs from outputs (7/10).** Record whether snapshot.query exists separately from empty function/instruction results, along with the warning diagnostic code and revision. Do not echo unchanged query rows as analyzer output. **Why:** this analyzer is intentionally read-only and should not imply that validation itself produced entities.

## Recommendations for each legacy analyzer

Every class already receives the shared invocation span above. Recommendations below add algorithm-specific stages, counters, readable attributes, and logs.

### Aggressive Instruction Finder

Source: [aggressive_instruction_finder.cppm](../services/analyzers/aggressive_instruction_finder/src/aggressive_instruction_finder.cppm).

- **AGF-01 — Explain entry gates (9/10).** Record option state, function/instruction counts, effective minimum function threshold, eligible executable-region count, and gate result: disabled, too_few_functions, no_instructions, or no_shape_frequency. **Why:** this opt-in analyzer exits before scanning under several conditions; a silent no-op otherwise looks like broken registration.
- **AGF-02 — Expose the candidate proof funnel (10/10).** Add analyzer.aggressive_instruction_finder.scan with executable bytes considered, defined addresses, decodable shape candidates, frequency rejects, pseudo-flow proofs attempted/valid, short-body rejects, data-overlap rejects, and flow-disassembly success. Record the four-hit threshold and 4000-instruction proof bound; do not record masked bytes or shape hashes. **Why:** several filters precede acceptance and the dominant work is a byte-by-byte scan.
- **AGF-03 — Make early termination visible (9/10).** Set result candidate_found, no_candidate, cancelled, or disassembly_rejected. Log one INFO summary for an accepted candidate and DEBUG otherwise; cap TRACE address samples. **Why:** after the first accepted candidate the implementation intentionally returns for a later pass.

### Apply Data Archives

Source: [apply_data_archives.cppm](../services/analyzers/apply_data_archives/src/apply_data_archives.cppm).

- **ADA-01 — Show effective archive configuration (8/10).** Record enabled state, configured archive count, source-language identity, and whether configuration was empty. Categorize each validation as accepted, missing, not_regular_file, unsupported_language, or duplicate; do not log full paths. **Why:** archive selection and path validation are option-driven.
- **ADA-02 — Separate validation from application (8/10).** Add analyzer.apply_data_archives.validate and counts for validated, rejected, and added records. Include a stable archive identity or bounded filename only when allowed. Count no-op additions. **Why:** the current loop ignores add_data_archive's return value.
- **ADA-03 — Log actionable empty/partial outcomes (7/10).** Emit DEBUG for disabled/no paths/no valid archives, INFO for successful additions, WARN for validation failures with category and language, and record cancellation stage. **Why:** current early returns do not explain the outcome.

### ASCII Strings

Source: [ascii_strings.cppm](../services/analyzers/ascii_strings/src/ascii_strings.cppm).

- **ASC-01 — Record effective scan policy (8/10).** Add a scan span with initialized/non-header region counts, searchable bytes, minimum length, start/end alignment, accessible-memory policy, and null-termination requirement. Do not log string contents. **Why:** region eligibility and configured limits determine most results.
- **ASC-02 — Count rejection and acceptance reasons (9/10).** Aggregate too-short, missing-terminator, non-text, instruction overlap, existing-data overlap, middle-reference, metadata spelling, read failure, and accepted candidates. For accepted strings, record length, termination, alignment, and address only. **Why:** a low hit count otherwise does not explain whether bytes were unavailable or conservatively rejected.
- **ASC-03 — Summarize, do not log each string (8/10).** Emit one INFO summary when strings are added, DEBUG for no matches, and capped TRACE address/length samples with samples_suppressed. **Why:** binaries can contain many strings and per-hit logs would bury other evidence.

### Call Convention ID

Source: [call_convention_id.cppm](../services/analyzers/call_convention_id/src/call_convention_id.cppm).

- **CC-01 — Enrich the existing span with eligibility (9/10).** Keep candidate/updated/failed counts; add exclusions by external, thunk, call-fixup, standard-library namespace, known convention, and no meaningful typed signature. Include machine family and decompiler provider. **Why:** several signature and function properties decide eligibility.
- **CC-02 — Explain decompile and commit outcomes (9/10).** Add a decompile stage with attempted, unavailable result, default/unknown convention, valid convention, commit accepted, and commit no-op counts. Sample per-function spans only for slow calls or failures; include readable address and convention category, not C text. **Why:** current code silently continues for missing/default prototypes.
- **CC-03 — Preserve swallowed failures as bounded diagnostics (8/10).** Keep later functions running, but emit a capped WARN summary with exception category, stage, failed count, and sampled addresses. **Why:** catch-all currently isolates a bad function but discards identifying evidence.

### Call Fixup Installer

Source: [call_fixup_installer.cppm](../services/analyzers/call_fixup_installer/src/call_fixup_installer.cppm).

- **CFI-01 — Identify the active rule set (8/10).** Record option state, rule count, rule-set digest, and whether it is empty; omit absolute compiler-spec paths. **Why:** no match may mean either no rules or no matching function.
- **CFI-02 — Count match and mutation outcomes (9/10).** Add a rule-match stage with functions scanned/matched, fixup metadata applied, no-return flags set, and no-op/overridden writes. Record fallthrough and no_return plus bounded fixup ID. **Why:** downstream no-return logic treats these facts differently.
- **CFI-03 — Trace caller repair (8/10).** Count callers, call-return overrides accepted/rejected, and body repairs. Emit INFO when matched rules change callers and WARN if a matched fixup cannot be represented. **Why:** the main effect may be on repaired callers rather than the target.

### Condense Filler Bytes

Source: [condense_filler_bytes.cppm](../services/analyzers/condense_filler_bytes/src/condense_filler_bytes.cppm).

- **CFB-01 — Explain filler selection (8/10).** Record auto-detect versus configured mode, function samples, unusable samples, chosen byte as hex (for example 0x90), and its count. Include only the top few alternatives. **Why:** the selected filler depends on a frequency calculation and deterministic tie handling.
- **CFB-02 — Report run recognition and output (8/10).** Count matching samples, undefined runs, runs below minimum, alignment objects added, and no-op additions; record effective minimum length. **Why:** the second pass can silently reject most functions.
- **CFB-03 — Explain empty/cancelled passes (7/10).** Log DEBUG for no observations/no run and INFO for additions; record cancellation stage and processed function count. **Why:** current early returns have no result reason.

### Constant Propagation

Source: [constant_propagation.cppm](../services/analyzers/constant_propagation/src/constant_propagation.cppm).

- **CP-01 — Add a function-level dataflow summary (10/10).** Record eligible/empty functions, instruction and block totals, processed functions, and cancellation. Do not create spans per block. **Why:** the analyzer runs a worklist separately for each function and may return mid-traversal.
- **CP-02 — Expose convergence and its bound (10/10).** Aggregate worklist iterations, blocks dequeued, p-code operations evaluated, successor joins, changed joins, and functions reaching the 4096-iteration cap. Record converged versus iteration_limit and cap function-address samples. **Why:** without convergence evidence an incomplete fact set looks complete.
- **CP-03 — Explain facts and invalidation (9/10).** Count facts created/updated, path-stable/unstable facts, writes invalidated by unsupported or unresolved operations, calls skipped, and unsupported opcode categories. Do not record constant values. WARN on iteration limit and INFO when facts were produced. **Why:** unknown writes deliberately erase stale facts, a correctness decision currently invisible.

### Create Address Tables

Source: [create_address_tables.cppm](../services/analyzers/create_address_tables/src/create_address_tables.cppm).

- **CAT-01 — Describe scan scope and heuristics (9/10).** Record PE32/PE32+ pointer width, alignment, configured/effective minimum entries, initialized mapped bytes, relocation evidence, event kinds, and scan ranges. Render thresholds as numbers and addresses as hex. **Why:** a memory-block-start event can scan a whole region while other events restrict the range.
- **CAT-02 — Count cell/run rejections (10/10).** Add an aggregate scan span with cells checked, unaligned, listing conflict, invalid/unmapped target, offcut, too-distant target, relocation rejection, fall-through predecessor, and candidate runs below minimum. **Why:** many conservative checks currently collapse into a zero-table result.
- **CAT-03 — Show table materialization and disassembly (10/10).** Record tables/cells, data units, references, labels/bookmarks, targets accepted/rejected, functions/instructions created, and candidates whose destinations were not all executable. INFO for tables, WARN for partial materialization, capped TRACE samples. **Why:** table discovery and target disassembly are separate outcomes.

### Data Reference

Source: [data_reference.cppm](../services/analyzers/data_reference/src/data_reference.cppm).

- **DR-01 — Separate relocation evidence from defined-data scanning (9/10).** Create two stage spans; record relocations inspected, absolute/unsupported entries ignored, non-executable cells retained, explicit data objects scanned, and pointer width. **Why:** arbitrary section bytes are intentionally not treated as pointer data.
- **DR-02 — Report pointer resolution path (9/10).** Count reads attempted/failed, direct VA targets, translated RVA targets, unmapped targets, relocation-chain evidence, and references/data units attempted/applied. Record direction and source samples, not pointer contents. **Why:** direct VA and RVA translation are different mapping paths.
- **DR-03 — Make evidence boundaries explicit (8/10).** DEBUG-summarize relocation cells that do not point into mapped regions and data objects smaller than pointer width. **Why:** these are conservative filters, not parser failures.

### Decompiler Parameter ID

Source: [decompiler_parameter_id.cppm](../services/analyzers/decompiler_parameter_id/src/decompiler_parameter_id.cppm).

- **DPI-01 — Expand candidate summary (9/10).** Keep current candidate/committed/failed fields; count exclusions by external/thunk, stronger signature source, complete, and attempted. Record architecture/provider and body-size distribution. **Why:** these rules determine which functions reach the decompiler.
- **DPI-02 — Explain each decompile outcome (10/10).** Add decompile_and_measure with usable body, empty source/prototype, zero measurements with old signature, type-only recovery, storage recovery, commit accepted/no-op. For candidates record address, instruction count, measured parameter count, convention category, and type/storage completeness, never rendered C. **Why:** safety checks may complete an attempt without committing facts.
- **DPI-03 — Improve per-function failure evidence (9/10).** Keep WARNs capped; use readable recode.function.address ram:0x... and error stage/category. Route exception text through bounded sanitization rather than manual truncation. **Why:** current warning uses a raw integer entry and truncated what() text.

### Decompiler Switch Analysis

Source: [decompiler_switch_analysis.cppm](../services/analyzers/decompiler_switch_analysis/src/decompiler_switch_analysis.cppm).

- **DSA-01 — Report selection/deduplication (8/10).** Record event kinds, function candidates, external/already-recovered exclusions, deduplicated entries, and cancellation. **Why:** only function-added/changed events trigger work.
- **DSA-02 — Explain switch/target recovery (10/10).** Add a decompile stage with attempts/failures, source classified switch/no_switch, indirect branches, inferred case counts, resolved targets, references created, and functions marked recovered. Record case count and branch address, never rendered C. **Why:** source text is searched for switch before branch/target validation.
- **DSA-03 — Surface best-effort failures (8/10).** Convert catch-all into bounded failed-candidate counts and sampled WARN/DEBUG with function address and stage while continuing later candidates. **Why:** the current catch hides every decompiler failure.

### Microsoft Demangler

Source: [demangler_microsoft.cppm](../services/analyzers/demangler_microsoft/src/demangler_microsoft.cppm).

- **DM-01 — Trace symbol sources and options (9/10).** Record counts from existing symbols, named exports, forwarded exports skipped, and external imports; include namespace, UDT-tag, anonymous-namespace, and trailing-input options plus a bounded option digest. **Why:** the same parser processes multiple sources under configurable rules.
- **DM-02 — Make parse/apply decisions visible (10/10).** Aggregate parse attempts, accepted functions/data, invalid grammar, empty short names, duplicates, priority-protected signatures, existing namespaces, unsupported data layouts, function creation/disassembly, and name/signature/data commits. Add stable parse-failure categories if parser results expose only valid; do not log raw mangled input. **Why:** a parsed symbol can take different downstream paths according to kind and source priority.
- **DM-03 — Provide readable bounded samples (8/10).** TRACE-sample source class, outcome, symbol kind, namespace depth, capped normalized short name, and address; track suppressed count. WARN repeated parser/system failures, not each unsupported decorated name. **Why:** short names help diagnose success while raw names and per-symbol logs leak payload and flood telemetry.

### Disassemble Entry Points

Source: [disassemble_entry_points.cppm](../services/analyzers/disassemble_entry_points/src/disassemble_entry_points.cppm).

- **DEP-01 — Preserve seed provenance (9/10).** Record event count, unique seeds, executable/decodable counts, and seed origins (entry, export, TLS callback, runtime-function start, caller seed, region start) when available from the runtime seed provider. **Why:** the analyzer receives memory events, not the reason an address was scheduled.
- **DEP-02 — Measure decode results (9/10).** Count can_disassemble rejects, flow attempts, attempts yielding no instructions, instructions/references added, and already-decoded seeds. Include machine and output totals. **Why:** valid PE metadata may still fail to produce code.
- **DEP-03 — Keep per-seed detail on TRACE (7/10).** Emit one run summary and a capped address/outcome sample with suppressed count. **Why:** exports and callbacks can generate many seeds.

### Embedded Media

Source: [embedded_media.cppm](../services/analyzers/embedded_media/src/embedded_media.cppm).

- **EM-01 — Describe scan cost (10/10).** Record initialized bytes/regions, addresses visited, recognizer attempts by media family, read calls, bytes copied, and duration. Do not record payload bytes. **Why:** the current loop requests a copied suffix at each byte offset, so read/copy totals could reveal unexpectedly high scan amplification.
- **EM-02 — Distinguish signature from validation (9/10).** Count candidates by GIF/PNG/JPEG/WAVE/MIDI/AU/AIFF family, malformed/truncated lengths, region-boundary rejection, already-defined address, duplicate record, and accepted media. Record type, size, and address only. **Why:** a signature hit may still fail container and size validation.
- **EM-03 — Report cancellation/materialization (8/10).** Record media records, data objects, bookmarks, and cancellation address. INFO aggregate additions; WARN only repeated validation failures. **Why:** records and bookmarks are separate side effects.

### External Entry References

Source: [external_entry_references.cppm](../services/analyzers/external_entry_references/src/external_entry_references.cppm).

- **EER-01 — Explain event scope (8/10).** Record external entries total, scope source (full invocation, explicit seed, memory block), scope matches, and executable candidates. **Why:** only entries in event scope are eligible.
- **EER-02 — Count function-start guards (9/10).** Aggregate forwarded export, undecoded instruction, existing function, fall-through predecessor, and non-executable rejections. **Why:** this analyzer deliberately does not disassemble entries.
- **EER-03 — Show function creation (8/10).** Count named/unnamed exports created and no-op creation attempts; sample readable addresses on TRACE. **Why:** loader supplies entry facts and this analyzer only materializes functions from existing code.

### Function ID

Source: [function_id.cppm](../services/analyzers/function_id/src/function_id.cppm).

- **FID-01 — Observe database discovery/cache (10/10).** Add database_discovery and database_load stages with configured path count, valid/missing/unreadable/rejected databases, loaded/cached/reloaded counts, format/version, and stable database-set digest. Never record absolute paths. **Why:** missing or stale databases prevent matching.
- **FID-02 — Explain candidate filtering and match strength (10/10).** Record functions scanned, external/thunk exclusions, minimum-instruction exclusions, incomplete bodies, queries attempted, no matches, and best/accepted score distribution. Include instruction threshold and program language. **Why:** matching requires complete instruction extraction and a usable database.
- **FID-03 — Report name attribution (9/10).** Count names proposed/applied/protected by imported or user priority, bookmarks added, and competing database matches. INFO accepted matches with function address and bounded normalized name; keep query bytes/hash material private. **Why:** a match may not replace an authoritative name.

### Function Start Search

Source: [function_start_search.cppm](../services/analyzers/function_start_search/src/function_start_search.cppm). This module registers five separate analyzer classes; each phase needs its own span name and result.

- **FSS-PRE-01 - Identify the pre-function phase (9/10).** For FunctionStartPreAnalyzer record memory events, option state, eligible regions, and patterns considered. **Why:** it stores candidates before ordinary function materialization.
- **FSS-PRE-02 - Explain pre-function candidates (9/10).** Count pattern matches, candidate property updates, possible/valid-code states, duplicates, and candidates rejected by prerequisites. **Why:** the phase's main output is delayed candidate state, not functions.
- **FSS-PRE-03 - Report pre-function outcomes (8/10).** Summarize candidates retained, cancellation, and empty/no-pattern outcomes; TRACE-sample candidate addresses. **Why:** a successful invocation can legitimately create no function yet.
- **FSS-MEM-01 - Measure the primary memory search (10/10).** For FunctionStartAnalyzer record event scope, initialized executable bytes, patterns attempted, boundaries tested, and duration. **Why:** this is the broad byte-pattern scan.
- **FSS-MEM-02 - Count the primary search funnel (10/10).** Separate byte matches, invalid boundaries, undecodable candidates, existing functions, duplicates, and candidates accepted for materialization. Do not emit pattern bytes. **Why:** these checks decide whether a pattern hit becomes a candidate.
- **FSS-MEM-03 - Report disassembly/function creation (9/10).** Count disassembly attempts, decoded candidates, functions created, bookmarks, and rejects by reason; cap address samples. **Why:** matching and creating a function are separate outcomes.
- **FSS-FUNC-01 - Identify the function-added phase (9/10).** For FunctionStartFunctionAnalyzer record triggering function count, retained candidate count, and candidates marked valid only inside a function. **Why:** it runs after function discovery and revisits deferred candidates.
- **FSS-FUNC-02 - Explain function-constrained filtering (9/10).** Count possible-only candidates skipped, existing-function prerequisite matches, candidates already owned by another function, and executable/body checks. **Why:** only specific delayed actions become eligible in this phase.
- **FSS-FUNC-03 - Report function-phase changes (8/10).** Record candidates materialized, body/instruction changes, bookmarks, and no-op outcomes. **Why:** a phase run may validate old candidates without creating new functions.
- **FSS-CODE-01 - Identify the post-code pass (8/10).** For FunctionStartPostAnalyzer record code-added events, uncovered search ranges, and the after-code option. **Why:** this optional pass can discover starts only after disassembly changes the listing.
- **FSS-CODE-02 - Explain post-code validation (9/10).** Count post-code pattern matches, boundary/instruction validation, data/in-function conflicts, and candidates accepted/rejected. **Why:** new code changes which prior byte candidates remain possible.
- **FSS-CODE-03 - Report post-code materialization (8/10).** Record disassembly, function, and bookmark additions plus cancellation and no-match result. **Why:** operators need to see whether this optional phase produced any follow-up work.
- **FSS-DATA-01 - Identify the post-data pass (8/10).** For FunctionStartDataPostAnalyzer record data-added events/ranges, after-data option, and candidates reconsidered. **Why:** data changes can expose or eliminate code-start candidates.
- **FSS-DATA-02 - Explain post-data conflicts (9/10).** Count candidates unblocked by data changes, candidates still overlapping defined data, pattern/boundary rejections, and pending candidates. **Why:** the pass specifically reacts to listing data state.
- **FSS-DATA-03 - Report post-data materialization (8/10).** Record functions/instructions/bookmarks added and cancellation/result category. **Why:** this closes the delayed data-driven path.
- **FSS-CATALOG-01 - Identify the pattern catalogue (9/10).** Record pattern count, stable catalogue digest, load/parse failures, and enabled actions; never emit pattern bytes. **Why:** changed pattern inputs can explain different candidate behavior across builds.
- **FSS-LIFECYCLE-01 - Track candidates across phases (10/10).** Count pending candidates entering/leaving each phase and classify final state as materialized, rejected, still_pending, or cancelled. **Why:** candidate discovery and materialization are deliberately decoupled.

### Known Non-Returning Functions

Implementation: KnownNoReturnFunctionsAnalyzer in [non_returning_functions.cppm](../services/analyzers/non_returning_functions/src/non_returning_functions.cppm). The separate non_returning_functions_known directory has no production source.

- **NRK-01 — Identify the name catalogue (9/10).** Record enabled state, configured/fallback source category, loaded and normalized name counts, and load error category; omit the full path. **Why:** an empty/unavailable list changes the analyzer into a silent no-op.
- **NRK-02 — Count matches by PE symbol source (9/10).** Record exports, COFF symbols, and external symbols checked; forwarded/unmapped skips; names matched; function/external flags set; and no-op writes. **Why:** the implementation recognizes several PE symbol sources.
- **NRK-03 — Trace caller repair (8/10).** Count call sites, call-return overrides/body repairs accepted or rejected; INFO for changes and WARN for catalogue failures. Use capped target samples. **Why:** downstream flow can change even if only a callee was identified.

### Discovered Non-Returning Functions

Implementation: NonReturningFunctionsAnalyzer in [non_returning_functions.cppm](../services/analyzers/non_returning_functions/src/non_returning_functions.cppm). The separate non_returning_functions_discovered directory has no production source.

- **NRD-01 — Explain evidence inputs/threshold (10/10).** Record call references inspected, calls with fall-through, call-fixup exclusions, candidate targets, configured independent-caller threshold, and evidence source categories. **Why:** inference uses repeated caller evidence, not a single guess.
- **NRD-02 — Record fall-through stop reasons (10/10).** Aggregate addresses followed, data/function boundary stops, missing instructions, inconsistent-reference indicators, explicit non-return indicators, and loop/overflow guards. For each target, record distinct callers and whether threshold was met. **Why:** the heuristic walk can stop for several structurally different reasons.
- **NRD-03 — Make fixed-point and repair work visible (9/10).** Record target-only-calls-no-return pass count, functions marked per pass, convergence pass, caller repairs/body rebuilds, and cancellation. WARN unexpected failures and INFO the inferred-target total. **Why:** monotonic no-return discovery may need multiple passes to stabilize.

### PDB MSDIA

Source: [pdb_msdia.cppm](../services/analyzers/pdb_msdia/src/pdb_msdia.cppm).

- **PDBM-01 — Decompose DIA initialization (10/10).** Add stages for COM initialization, DIA source creation, PDB load, session open, and global-scope acquisition. Record platform, apartment outcome, provider availability, and stable HRESULT category/code; omit path. **Why:** one open failure currently hides several Windows/MSDIA failure points.
- **PDBM-02 — Report enumeration/mapping (9/10).** Record symbols enumerated by function/data kind, invalid/unmapped addresses, zero-length data, and PDB records accepted. **Why:** opening a session does not mean symbols map into the PE.
- **PDBM-03 — Distinguish import from materialization (9/10).** Count function disassemblies, functions created, names applied, data objects applied, and bookmarks; record counts retained before cancellation. **Why:** symbols can partially populate context before a later failure.

### PDB Universal

Source: [pdb_universal.cppm](../services/analyzers/pdb_universal/src/pdb_universal.cppm).

- **PDBU-01 — Enrich existing parse/apply spans (9/10).** Keep current enabled/path-configured/CodeView and identity-unverified fields plus symbol/promotion counts. Add functionRvas filter count, parse result category, partial/cancelled outcome, and apply skip reasons; omit path. **Why:** existing telemetry gives the top-level stages but not why valid symbols were omitted.
- **PDBU-02 — Instrument raw-reader sub-stages (10/10).** In PdbReader::parse add stages for file I/O, MSF superblock/block map/stream directory, PDB Info identity, DBI/module streams, TPI nodes, symbol-record decoding, and normalization. Record stream count/bytes, block/record counts, symbol kinds, unsupported record families, and error offset/category; no per-record spans. **Why:** the Universal reader is a large parser; its current parse span is aggregate only.
- **PDBU-03 — Separate parse validity, identity, and apply policy (9/10).** Log parsed_identity_unverified explicitly; record PE CodeView presence, GUID/age comparison status (not_checked until implemented), mapped/unmapped symbols, promotions, and cancellation. WARN only actual degradation. **Why:** successful parsing does not prove a PDB matches the image.

### Reference

Source: [reference.cppm](../services/analyzers/reference/src/reference.cppm).

- **REF-01 — Describe event-rescan scope (8/10).** Record instruction count, event kinds, scoped code addresses, and whether constant/external changes triggered a broad scan. **Why:** some events intentionally expand beyond their addresses.
- **REF-02 — Count operand and p-code resolution (9/10).** Separate operand-memory from p-code LOAD/STORE; count concrete p-code, printed-operand fallback, VA/RVA mapping, unmapped target, external call, and read/write direction. **Why:** two extractors can produce the same reference.
- **REF-03 — Show relation outcomes (8/10).** Record references attempted/applied/merged/duplicate by kind and direction; sample source/target addresses on TRACE. **Why:** stronger existing provenance can make add_reference a no-op.

### Scalar Operand References

Source: [scalar_operand_references.cppm](../services/analyzers/scalar_operand_references/src/scalar_operand_references.cppm).

- **SOR-01 — Record architecture and scan input (8/10).** Record supported machine, instructions and scalar operands inspected, relocation count, and pointer width. Use not_applicable_architecture where appropriate. **Why:** this analyzer depends on architecture and relocation evidence.
- **SOR-02 — Expose the rejection funnel (10/10).** Count missing/non-scalar operand, sentinel, small value without relocation, unmapped VA/RVA, instruction/function offcut, duplicate, and accepted reference. Do not emit raw immediates. **Why:** many false-positive guards are deliberately conservative.
- **SOR-03 — Describe output references (8/10).** Record operand-indexed references/data objects created, source/target samples, and cancellation point. **Why:** a reference can be accepted even when other operands are rejected.

### Shared Return Calls

Source: [shared_return_calls.cppm](../services/analyzers/shared_return_calls/src/shared_return_calls.cppm).

- **SRC-01 — Report candidate inputs/options (8/10).** Record jump-reference count, direct/conditional/computed kinds, contiguous-function option, and functions considered. **Why:** direct target handling and contiguous-target discovery are distinct paths.
- **SRC-02 — Count eligibility rejections (9/10).** Aggregate conditional/not-direct jump, target missing/not function, target entry/internal, multi-flow, body conflict, and missing contiguous boundary. **Why:** acceptance depends on conservative flow/function checks.
- **SRC-03 — Show control-flow mutations (9/10).** Count CALL_RETURN overrides, body repairs, contiguous targets, and no-op attempts; TRACE-sample jump and target addresses. **Why:** the principal effect is changed caller flow/body state.

### Stack

Source: [stack.cppm](../services/analyzers/stack/src/stack.cppm).

- **STA-01 — Summarize frame inference (9/10).** Record eligible functions/instructions, machine, stack-parameter option, prologue operations recognized, and frame-pointer detection. **Why:** frame size and deltas accumulate through instruction-text recognition.
- **STA-02 — Explain recovered/rejected slots (9/10).** Count operand/assembly fallbacks, parsed slots, out-of-range offsets, duplicates, parameters/locals, and widths. Record signed SP/FP deltas and allowed bounds. **Why:** a decoded stack operand may still fail range or naming rules.
- **STA-03 — Report frame writes without assembly dumps (8/10).** Count frame updates and stack references; TRACE-sample address, register, signed offset, and width. DEBUG when no stack storage was found. **Why:** raw assembly is unnecessary to understand recovery.

### Subroutine References

Source: [subroutine_references.cppm](../services/analyzers/subroutine_references/src/subroutine_references.cppm).

- **SUB-01 — Explain changed-source filtering (8/10).** Record event kinds, changed sources, call references inspected, and whether all references were scanned. **Why:** unrelated events cause an immediate no-op.
- **SUB-02 — Trace target eligibility and repair (9/10).** Count non-call/indirect/fall-through cases, existing real functions, placeholders repaired, create-only-thunks exclusions, undecoded/non-executable targets, and functions created. **Why:** an existing placeholder differs from a missing target.
- **SUB-03 — Summarize body side effects (8/10).** Record disassembly/body rebuild attempts and resulting changes, with capped target addresses. **Why:** repair can change an existing function without adding a new one.

### Variadic Function Signature Override

Source: [v.cppm](../services/analyzers/variadic_function_signature_override/src/v.cppm).

- **VFS-01 — Count function/call selection (8/10).** Record recognized printf/scanf-like functions, incoming calls, resolved literal arguments, and calls with no recoverable constants. **Why:** both target recognition and constant recovery are required.
- **VFS-02 — Summarize parser semantics (9/10).** Record printf/scanf grammar, conversions, modifiers, inferred parameter types, malformed/unsupported directive categories, and parsed-empty results. Do not record format contents. **Why:** grammar and direction determine inferred types.
- **VFS-03 — Make the model limitation explicit (9/10).** Record call_site_override=bookmark_only, bookmarks written, and callee signatures intentionally unchanged. Log grammar error category/address, not format string. **Why:** a bookmark is evidence, not an applied signature override.

### Windows PE x86 External Parameters

Source: [params.cppm](../services/analyzers/windows_pe_x86_propagate_external_parameters/src/params.cppm).

- **WXP-01 — Report architecture gate (8/10).** Record machine enum/display name and accepted state; current code accepts i386 and AMD64 despite x86 in the module name. **Why:** this exposes the actual support boundary.
- **WXP-02 — Trace bounded PUSH recovery (9/10).** Record external targets with signatures, matching calls, caller body availability, PUSH instructions examined, use of the 64-instruction window, and parameters with PUSH evidence. Include caller address/parameter index, not argument contents. **Why:** the backward scan bounds evidence associated with a call.
- **WXP-03 — Separate absent evidence from success (8/10).** Count missing external function, empty signature, no matching call, too few pushes, and evidence recorded. DEBUG no evidence; INFO new provenance. **Why:** current early continues hide these states.

### Windows Resource Reference

Source: [windows_resource_reference.cppm](../services/analyzers/windows_resource_reference/src/windows_resource_reference.cppm).

- **WRR-01 — Show resource/API eligibility (9/10).** Record resource tree presence, external calls, recognized API family, and supported machine/ABI. **Why:** no resource tree or unrecognized import stops all further work.
- **WRR-02 — Explain argument recovery (10/10).** Add a stage with immediate, register-copy, add/sub, and LEA cases; steps followed; stop reasons branch, call, scaled/indexed expression, unsupported opcode, unknown base, and ABI mismatch. **Why:** the analyzer intentionally stops instead of guessing.
- **WRR-03 — Report lookup and links (9/10).** Count recovered IDs, matches/misses/ambiguities, data refs, symbols, and bookmarks. Record family, readable numeric ID, and call/target addresses; never payload bytes. **Why:** argument recovery and resource lookup are separate failure boundaries.

### x86 Constant Reference

Source: [x86_constant_reference.cppm](../services/analyzers/x86_constant_reference/src/x86_constant_reference.cppm).

- **XCR-01 — Make machine/LEA gates explicit (8/10).** Record machine, support state, instructions, LEAs, and concrete versus printed operands. **Why:** unsupported machines return before scanning.
- **XCR-02 — Explain constant resolution (9/10).** Count values rejected at <= 0x1000, propagated facts, direct VA targets, translated RVA targets, unmapped targets, and existing refs. Do not emit arbitrary values. **Why:** printed operand and propagated register facts are alternative sources.
- **XCR-03 — Summarize reference production (8/10).** Record DATA refs applied/no-op with address samples, cancellation stage, and instructions scanned. **Why:** a recognized LEA can still fail mapping or deduplicate downstream.

## PE loader parser and service

The service boundary is already instrumented, but the parser is a multi-stage implementation in one C++ module. It validates headers, maps the image, optionally parses COFF symbols and fifteen directory families, and can return a partial image in non-strict mode. Internal spans should be children of pe_loader.parse or the primary binary load span.

**Dependency recommendation:** keep the checked parser usable without an OpenTelemetry dependency. Add a small synchronous optional parse observer/event sink at PeLoader::load, load_file, and Parser::run, with typed stage begin/end/result and bounded counters. The telemetry-aware service and legacy adapter translate those events into spans/logs. This covers both PeLoaderService and the direct load_file call in legacy analysis. If direct instrumentation inside pe_loader.cppm is preferred instead, link ReCode::RuntimeTelemetry into the parser target and preserve telemetry's no-throw/export-failure behavior. Do not create spans for individual field reads or mapped bytes.

- **PE-01 — Observe common parser lifecycle and direct callers (10/10).** Record route (bytes/file), input size, strictness, directory/Rich-header options, image/entry/depth limits, and complete/partial/failed/limit_exceeded result. Never record path or bytes. Attach observer at both public load paths and bind it in service and legacy adapter. **Why:** the current service span does not see direct parser invocations.
- **PE-02 — Separate file I/O from parsing (9/10).** Add pe.parse.file_read stages for open, size query, allocation, and complete read; record requested/read bytes and I/O versus allocation category. Distinguish input_file_size from SizeOfImage. **Why:** file errors are folded into one category and image size differs from file size.
- **PE-03 — Decompose header validation (10/10).** Add stages for DOS/e_lfanew, Rich header, NT/COFF, PE32 versus PE32+ optional header, section table, and directories. Record machine enum/display, section/directory counts, alignments, image base, entry RVA as hex, and ParseErrorCode plus file offset on failure. **Why:** malformed headers gate every later stage.
- **PE-04 — Explain COFF parsing and image mapping (9/10).** Split parse_coff_symbols and map_image. Record primary/auxiliary symbols, string-table presence, sections, mapped regions, file-backed/zero-fill bytes, permissions, ignored zero-size sections, allocation size, and maximum. **Why:** a valid PE can fail during symbol traversal or large image allocation; virtual tails may be zero-filled.
- **PE-05 — Instrument directory dispatch and strict/partial behavior (10/10).** Add one child span/event per present directory using directory_name(), with RVA/size, stage, duration, count, and outcome. On strict error fail; on relaxed error increment diagnostics and continue. Distinguish absent/empty/present/out-of-image. **Why:** relaxed parsing may return a usable image with skipped metadata.
- **PE-06 — Expose export-table structure (8/10).** For parse_exports record functions/names/ordinals, unnamed exports, zero RVAs, forwarders, executable exports, data exports, and invalid targets; do not emit every name. **Why:** service classifies functions, data, and forwarders differently.
- **PE-07 — Expose import descriptor/thunk progress (9/10).** For parse_imports record DLL descriptors, named/ordinal imports, thunks, ILT/IAT fallback, pointer width, and terminator/name failures. Keep module names out of default logs; optionally cap normalized samples on TRACE. **Why:** malformed thunks can stop a partially parsed directory.
- **PE-08 — Separate IAT, bound, and delay imports (8/10).** Give each stage its own result and slot/descriptor counts, pointer width, delay RVA/VA form, forwarder references, and terminator/limit outcomes. **Why:** these are independent tables currently hidden under aggregate import counts.
- **PE-09 — Report relocation coverage (8/10).** Record blocks, bytes consumed, entries by named relocation type, ABSOLUTE padding, unknown types, invalid targets, and accepted target count. Render target samples as addresses; never emit memory contents. **Why:** analyzers use relocation evidence for data pointers and scalar operands.
- **PE-10 — Explain debug/CodeView discovery (9/10).** Record debug types, entries without payload, CodeView signatures, GUID/age presence, and PDB-path-present state without the path. Identify raw file offset versus RVA source. **Why:** PDB analysis depends on metadata discovered here.
- **PE-11 — Expose exception/TLS seed metadata (9/10).** Record exception row count, architecture/CHPE mode, invalid unwind/range counts, TLS callback count, terminator, pointer width, and capped readable callback addresses. **Why:** these values seed later function analysis.
- **PE-12 — Summarize load-config, architecture, global-pointer (8/10).** Record declared/decoded structure size/version, CFG/guard table presence/count, CHPE metadata presence, architecture directory result, and global pointer presence. Keep raw field values out of logs. **Why:** versioned decoding depends on fields available within the declared size.
- **PE-13 — Observe resources, certificates, CLR (9/10).** For resources, record nodes/leaves, maximum depth, named/numeric IDs, cycle/depth stops, and total payload size—not bytes. For security, certificate count/bytes and malformed extents; for CLR, header/version/flags and metadata-range validity. **Why:** these have recursive, file-offset, and version-dependent validation.
- **PE-14 — Add service materialization stage (8/10).** Split PeLoaderService::make_result into region, import/export, relocation, and architecture conversion. Record code/data/forwarder exports, imports, region permissions, selected Sleigh language, pointer width, parse status, and duration. **Why:** service conversion and architecture selection affect downstream behavior even after parsing succeeds.
- **PE-15 — Make partial diagnostics readable (10/10).** Group errors by ParseErrorCode; record first failing stage/directory, offset kind (file_offset or RVA), hex offset, strictness, and retained diagnostic count. Emit one WARN for partial results and one ERROR for fatal parsing with top categories. **Why:** typed errors already exist and relaxed mode must not look complete.
- **PE-16 — Attribute memory-provider failures safely (7/10).** Do not span every PeImage::read/read_memory/mapped-byte call. Count on consuming operations or emit sampled DEBUG/WARN only on failures, with outside_image/unmapped/overflow, readable address, and size. **Why:** successful reads are hot; per-read spans would add volume and overhead.

## Suggested implementation order

1. Establish shared-manager completeness with SH-01 through SH-04. This immediately answers which of the 34 registered analyzers ran, whether it changed state, and why a run ended.
2. Instrument opaque/high-cost algorithms next: Constant Propagation, Create Address Tables, Decompiler Parameter ID, Decompiler Switch, Function ID, Function Start Search, Embedded Media, both Non-Returning analyzers, Windows Resource Reference, and both PDB analyzers.
3. Expose PE parser stages through the observer seam, covering direct parser calls as well as the service.
4. Add aggregate reason counters and bounded outcome logs to remaining analyzers. Avoid per-item spans unless a sampled slow/failure path justifies one.
5. Validate with focused real PE/PDB operations and malformed/partial PE cases. Confirm operation ID and trace context across runtime load, PE stages, legacy profile, and analyzer children; inspect complete and partial outcomes separately.

## Source coverage checklist

- [x] All 29 analyzer implementation modules under services/analyzers inspected at source/README level.
- [x] All 34 registered legacy analyzer classes represented, including five Function Start phases and two Non-Returning phases.
- [x] non_returning_functions_known and non_returning_functions_discovered checked; each has build/tests but no separate production source.
- [x] Shared manager, registry/registration, mutation context, and separate runtime entry materialization included.
- [x] PE service wrapper, parser entry points, strict/partial behavior, mapping, COFF symbols, and all fifteen directory parsers reviewed.
- [x] Runtime observability conventions and previous implementation report cross-checked.





