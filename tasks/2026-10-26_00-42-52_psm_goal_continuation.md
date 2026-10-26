# Program Semantic Model Goal Continuation

## Task Statement

Continue implementing the complete Program Semantic Model and class-recovery service described in `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`. The full objective includes required Global DFG extensions, public contracts, the service, observability, automatic whole-program analysis, durable compact indexing, and all planned unit, integration, and stress tests using `RECODE_CLASS_RECOVERY_STRESS_FIXTURE_PLAN.md`. Keep the full objective active, inspect current repository state before relying on previous reports, and make concrete progress toward all remaining requirements. Run focused validation for changes and do not declare completion while any planned gate remains open.

## Execution Timeline

- 2026-10-26 00:42:52 UTC - Created this report before inspecting current plan status and selecting the next implementation increment.
- 2026-10-26 00:43-00:48 UTC - Re-audited the design checklist and the page-spill policy. Clarified that “authoritative facts” means source evidence records, not final recovered type/class conclusions. Confirmed 27 independently configurable page-backed families are currently enabled by default; the machine-image data manifest remains an owning-vector payload and the plan's P10 gate is still open.

## Implementation Details

- The relevant authoritative evidence families include: stable function/operation/value identities; exact or computed value relations and their bit-range mappings; field reads/writes with operation provenance; points-to and escape constraints; memory-state alternatives with guards and certainty; call/return/PHI bindings; indirect-call candidate targets and proof support; unresolved frontiers; source-body and CFG-edge identities; global-storage identities; ABI/effect profiles; observed object groups/layout shapes; semantic tag assignments; virtual-table metadata; and source-image regions, relocation equations, and module-coverage digests.
- These records are “authoritative” because they retain what the analyzer directly observed or proved, with provenance and certainty. Class names, hierarchy selection, and nominal field types are interpretations layered over that evidence and can be recomputed when evidence changes.
- [semantic_query_index_spill.cppm](../services/class-recovery/src/semantic_query_index_spill.cppm) currently enables 27 independently configurable row/payload family policies by default. Page backing moves selected records to bounded cache pages; it does not imply every nested string, source manifest, builder staging vector, or page-file mapping is already within the same resident-memory bound.
- [class_recovery.cppm](../core/contracts/class_recovery.cppm) still represents `SemanticProgramDataManifest.regions`, `.relocations`, and `.modules` as owning vectors. Those rows preserve digest-only image evidence and relocation formulas, but are not covered by the query-index page spill. The P10 design checklist also explicitly leaves complete authoritative fact/context/proof paging open.
- No source or test code was changed in this clarification turn. The full implementation goal remains active.

## Problems and Resolutions

- The phrase “authoritative fact storage” was ambiguous because it could sound like a new class-recovery result store. Clarified the distinction: it means compact storage for evidence/provenance records already derived from Global DFG; inferred types/classes remain derived projections.
- The checked plan contains both completed page-backed families and an open P10 aggregate gate. A family being page-backed does not prove whole-build RAM is bounded: source/build staging, some mapped text and manifests, and graph-body ownership have separate constraints.

## Validation

- Read-only audit commands: `rg -n '^###? .*P[0-9]|^- \[ \]' todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`; inspected the P2/P4/P5/P8/P10 checklist sections and recent progress notes.
- Read-only storage inventory: listed `page_back_*` defaults in `services/class-recovery/src/semantic_query_index_spill.cppm`; inspected the `SemanticProgramDataManifest` declarations and current data-manifest consumers.
- No build or tests were run because this turn made no code changes.
- Existing verification from the previous implementation increment remains recorded in [the prior P10 report](2026-10-26_00-32-14_p10_authoritative_fact_store_increment.md): `.\\build.bat class_recovery_loader_identity --test` passed twice. That verification does not validate unpaged manifest rows or close P10.

## Performance and Process Reflection

- Wall-clock duration at report completion is about 5 minutes 17 seconds, from 00:42:52 to 00:48:09 UTC. This was an investigation/clarification turn; no source edits, builds, or tests occurred.
- Investigation used five batched read-only command calls plus one clock read. Several outputs were initially too broad and truncated; subsequent commands narrowed the excerpts. No failed build/test retries, worktree conflicts, agent coordination, or duplicated implementation occurred.
- A similar status clarification would be faster if the P10 page-policy list and explicitly unpaged families were summarized in one maintained plan table instead of being reconstructed from code and progress notes.

## Final Outcome

Completed the requested terminology clarification and documented the current storage boundary. “Facts” are provenance-bearing analyzer evidence such as field accesses, value relations, guards, memory/call effects, candidate targets, and source-image identities; they are distinct from derived class/type answers. No implementation gate was closed in this turn. The machine-data manifest remains vector-backed, P10/P2 resource gates remain open, and the complete PSM objective remains active.
