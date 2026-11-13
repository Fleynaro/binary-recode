# P10 Increment: Application-Controlled Page Working Set

## Task Statement

Continue the active Program Semantic Model implementation by addressing P10's explicit unchecked requirement to spill authoritative fact, context, and proof tables under an application-controlled bounded page-working-set policy. Inspect the current fixed-row spill abstraction and its limits, then implement a concrete storage-level change that caps pages resident in application-managed memory without weakening snapshot/query semantics, copy-on-write isolation, cancellation, or existing disk/process quotas. Add focused unit and service-level coverage, OTel lifecycle/resource telemetry, module documentation, and design-plan progress. Measure the resource bound and record what remains unverified at the 200,000-function baseline. Do not mark P10 or the overall Program Semantic Model goal complete unless their remaining gates are demonstrated.

## Execution Timeline

- 2026-10-24 08:15:57 UTC: Created this report before beginning P10 page-residency work.
- 2026-10-24 08:16 UTC: Re-read the P10 checklist and existing spill notes; confirmed the remaining requirement is explicitly an application-controlled page working set, not just mapping-byte quotas.
- 2026-10-24 08:16 UTC: Inspected `SemanticRowTable`, the spill owner/binding path, and current text/slice accessors. Confirmed that the current contract exposes stable contiguous pointers and `std::span`/`std::string_view` slices, so evictable pages cannot be introduced only inside the mapping owner without invalidating references already returned to callers.
- 2026-10-24 08:17 UTC: Answered the user's terminology question by explaining that authoritative facts are compact, provenance-backed assertions extracted from Global DFG; authority describes the canonical evidence record, not certainty of every inference.

## Implementation Details

No implementation change was made in this clarification turn. The current spill records include fixed-layout authoritative rows for type/use evidence, field and interprocedural relations, memory state, contexts, node occurrences, points-to and escape facts, dispatch targets, abstract regions, CFG identities, tags, observed layouts, object groups, source-body ranges, and ABI virtual-table metadata. Their provenance is represented by compact occurrence handles, flat arenas, and shared backing segments rather than by duplicating complete P-code operations.

The storage boundary currently retains one contiguous external span: `SemanticRowTable::data()`, pointer iterators, `checked_slice()` spans, and text helpers that return `std::string_view` rely on it. A genuine bounded page cache therefore needs a row/page lease or value-access contract and migration of consumers that keep references or slices; limiting only the file mapping object's own cache would falsely claim a bound while callers still hold raw mapped addresses. Relevant code: [`semantic_table.cppm`](../core/contracts/semantic_table.cppm), [`semantic_virtual_table_metadata.cppm`](../core/contracts/semantic_virtual_table_metadata.cppm), and [`semantic_query_index_spill.cppm`](../services/class-recovery/src/semantic_query_index_spill.cppm).

The user-facing clarification is: examples of facts are “occurrence A copies value B,” “this load reads 4 bytes at offset +0x10 from a pointer,” “this store defines bits [3,10),” “under guard `type == 2`, this path reaches a call target,” and “these operations constrain a value to a 32-bit floating-point use.” Each record should retain its source occurrence/provenance and whether it is exact, guarded, possible, or unresolved. A derived class/type hypothesis is not itself promoted to an unconditional fact merely because it is stored in the index.

## Problems and Resolutions

- A hard page bound cannot be honestly implemented as a small change to the current mmap owner because the table API lets raw contiguous pointers and views escape. The safe resolution is an API-level migration to bounded page leases/copy-out access, followed by adapting flat text and slice consumers; this remains an open P10 implementation item rather than being papered over with OS-managed mmap residency.
- A broad source migration was not started in this user clarification turn. This avoided introducing an incomplete page cache that could evict data while existing references remain live.

## Validation

- `rg -n -C 2 "page-working-set|resident.page|mapped.page|application.controlled" todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md` — confirmed P10's unchecked hard working-set gate and existing distinction from OS-managed mmap; completed in under 1 second.
- `rg` inspection of `core/contracts/semantic_table.cppm`, `core/contracts/semantic_virtual_table_metadata.cppm`, and `services/class-recovery/src/semantic_query_index_spill.cppm` — confirmed contiguous pointer/span/string-view assumptions; each command completed in under 1 second.
- `git status --short` — verified the existing worktree already contains extensive in-progress changes; no files other than this new task report were changed in this clarification turn.
- No build or tests were run because this turn made no source change.

## Performance and Process Reflection

Elapsed wall time was approximately 1 minute 52 seconds (08:15:57–08:17:49 UTC). Investigation used short, focused PowerShell/`rg` reads; no builds or tests were run, and no command retries or waits were needed. The first broad parallel read produced truncated output, so subsequent reads were narrowed to specific declarations and call paths. A future implementation should first add the page-lease/value-access contract and focused contract tests, then migrate the fact tables and their consumers in bounded slices; trying to retain the current pointer/span API would create invalid lifetime semantics.

## Final Outcome

The meaning of “authoritative compact facts” was clarified and the P10 page-residency boundary was audited. P10 is not complete: current file-backed rows are still OS-paged mappings, and a bounded application-controlled cache requires a cross-cutting access-contract migration. No source implementation was changed in this turn; the active Program Semantic Model goal remains open.
