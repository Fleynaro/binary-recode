# PSM P10 Whole-Gate Storage Audit

## Task Statement

Review the complete P10 requirements, its 200,000-function memory assumptions, the final graph-eviction/query-equivalence gate, and current mapped payloads against their contracts and tests. Avoid choosing another isolated per-family byte-accounting edit before this audit. Record the evidence, identify the next coherent whole-program storage milestone, update the canonical design plan, and leave the overall Program Semantic Model goal active.

## Execution Timeline

- 2026-10-24 12:58:48 UTC: Created this report before auditing P10.
- Read P10's explicit checklist/gate and section 14's source-repository, semantic-representation, sizing, budget, persistence, and query-cost requirements.
- Compared the primary-mapping segment slots and page-backed family switches in `semantic_query_index_spill.cppm` with table contracts, service documentation, and spill/query tests.
- Located the production spill call after semantic facts, model identity, and query postings have been built. Traced the vector threshold, mapping limits, and shared fact-page cache.
- Inspected graph-eviction and snapshot tests. Found a three-function zero-body-cache field/provenance check, but no representative 200,000-function resource test.
- Appended a whole-gate audit and a broad next-milestone definition to the canonical design plan without changing P10's checkbox.
- 2026-10-24 13:03:37 UTC: Completed the audit. Total elapsed wall time: 4m49s.

## Implementation Details

P10's first unchecked bullet remains: spill all authoritative fact/context/proof data under an application-controlled bounded working set. Twelve selected families currently use the explicit page cache, but numerous payloads still live in the primary OS-managed mapping: field bit/affine/text arrays; relation support and proof bundles; context caller/guard arrays; identity and machine-read text; frontier rows/text; abstract-region and global-storage tables; CFG identity and tag tables; observed-layout/object-group tables; source-body ranges; and virtual-table metadata. The side page cache is therefore not a whole-model bound.

The plan estimates 100 million relevant value occurrences for 200,000 functions at 500 occurrences each. Its illustrative 4-byte group column, 8-byte binding, and 16–32 additional bytes per occurrence sum to approximately 2.8–4.4 GiB before contexts, fields, and proofs. Current defaults permit a 2 GiB model mapping and 4 GiB across process mappings. Actual density is unmeasured, so this is a risk to test rather than evidence that every real model exceeds the cap.

`spill_semantic_model_tables` checks the 64 MiB vector-capacity threshold after fact derivation, compaction, identity refresh, and query-index rebuild. It migrates completed vectors and does not cap peak `FunctionWork`, solver, or intermediate fact construction. The source vectors and mapped/page-file output overlap during migration. Service telemetry reports table and mapping capacities but is not an end-to-end peak-RSS measurement.

The final graph-eviction evidence is meaningful but narrow. `ReloadedQueriesAndProvenanceSurviveZeroBodyCache` loads three functions into a zero-byte Global DFG body cache, builds and snapshots the model, re-queries one field per function, and resolves content-qualified node provenance after semantic snapshot reload. Other spill tests cover page-cache eviction, budget/cancellation handling, and storage-independent query/snapshot behavior. This does not establish the 200,000-function density/working-set/throughput tier or exhaustive query-family parity after eviction.

The next coherent milestone is a **whole-program bounded-fact-store gate**, not another isolated row-family migration:

1. Measure per-stage and per-table density at representative occurrence, context, and proof rates.
2. Budget graph bodies, detached projections, active solver state, fact pages, snapshots, and disk separately.
3. Stage all authoritative and nested segments without first materializing a corpus-sized duplicate; every large queryable segment must be page-backed or have an explicit bound.
4. Prove cross-family query/provenance parity, graph eviction, snapshot reload, cancellation, and disk-limit rollback, then run the measured 200,000-function tier.

Relevant sources: [P10 and scale design](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md), [semantic_query_index_spill.cppm](../services/class-recovery/src/semantic_query_index_spill.cppm), [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm), [Class Recovery storage notes](../services/class-recovery/README.md), [spill tests](../services/class-recovery/tests/class_recovery_tests.cppm), and [zero-body-cache provenance test](../services/class-recovery/tests/class_recovery_stress_tests.cppm).

## Problems and Resolutions

- The primary mapping is OS-managed, while only selected segments use the explicit shared page cache. Treating mmap backing as an application-controlled page working set would overstate P10 completion; the design-plan audit now states the distinction.
- The spill threshold applies after model construction and migration overlaps source/destination storage. The next scope must address staging as well as published page residency.
- Actual occurrence/context/proof density at the 200,000-function baseline is unknown. The 2.8–4.4 GiB arithmetic comes from the plan's illustrative column sizing, not a benchmark; cap changes require measured density.

## Validation

- `Get-Content todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md | Select-Object -Skip 840 -First 52` and `... | Select-Object -Skip 2138 -First 35` — reviewed the sizing assumptions and P10 checklist/final gate.
- Reviewed `semantic_query_index_spill.cppm` option defaults, threshold selection, table-slot planning, and page-cache metrics. The source confirms a 64 MiB resident-vector threshold, 2 GiB default per-model mapping, 4 GiB process mapping reservation, and 4 MiB/model plus 64 MiB/process page-cache budgets.
- `Get-Content services/class-recovery/src/class_recovery_service.cppm | Select-Object -Skip 19378 -First 60` — confirmed the build invokes spill after completeness, compaction, identity refresh, and query-index rebuild.
- `rg -n "^TEST\(ClassRecoveryQueryIndexSpillTest" services/class-recovery/tests/class_recovery_tests.cppm` and `rg -n "ReloadedQueriesAndProvenanceSurviveZeroBodyCache" services/class-recovery/tests/class_recovery_stress_tests.cppm` — inspected current focused coverage; the latter is a three-function field/provenance fixture, not a scale test.
- `rg -n "^\s*- \[ \]" todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md` — confirmed P10's full fact/proof spill bullet and other PSM gates remain open.
- No build or tests were run: this turn was a requirements/evidence review, not a runtime-code change. Existing test sources were inspected, not rerun or treated as scale evidence.

## Performance and Process Reflection

Total wall-clock time was 4m49s. Approximately 4m20s went to reading the design, spill implementation, service call sites, storage documentation, and test bodies; roughly 30 seconds went to recording conclusions in this report and the canonical plan. These activity splits are estimates from the session timeline. No tests/builds were run. One broad test-source search produced a large result set and took about 8 seconds; narrower searches then located exact cases. No agents, worktree conflicts, or rebases occurred.

The audit was more useful after the user's direction to inspect the full P10 gate before choosing another storage family. The next implementation pass should measure the whole path and change shared staging/storage in a cross-family slice; repeated tiny migrations would incur compile cost without proving the scale objective.

## Final Outcome

The P10 audit is complete and recorded here and in the design plan. P10 remains open: only a subset of the primary-mapping segments uses the explicit cache budget, spill is post-build, the model-size defaults are not calibrated against measured density, and the existing zero-body-cache test covers three functions and one query family rather than the scale tier. The next implementation target is the whole-program bounded-fact-store milestone described above. Other PSM gates also remain open; the complete Program Semantic Model objective is active and incomplete.
