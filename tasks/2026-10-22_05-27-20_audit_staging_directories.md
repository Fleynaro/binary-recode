# PSM Continuation: Audit Remaining Build-Local Directories

## Task Statement

Continue the Program Semantic Model / Class Recovery work after checkpoint `430e94c1`. Audit the remaining large build-local maps, sets, and vectors in the model builder, identify their complete consumer ranges and ownership overlap, then implement the next safe residency reduction without changing model facts, ordering, determinism, cancellation, or work-budget behavior. Add focused semantic and lifecycle telemetry coverage, update Class Recovery documentation and the PSM design ledger, run focused and complete Class Recovery VERIFY checks, commit the checkpoint, and continue toward the full PSM objective.

## Execution Timeline

- 2026-10-22 05:27:20 UTC - Started a broader staged-directory inventory after releasing pointer-formal and interprocedural-root directories.
- 2026-10-22 05:28 UTC - Selected semantic value-group construction: two occurrence-sized union-find parent vectors remain after the partition pass, and exact/domain member maps copy each group vector into the durable model before the temporary maps go out of scope. The group row ordering is inherited from the existing ordered-map traversal and can be preserved by moving the same vectors.
- 2026-10-22 05:29–05:31 UTC - Released both parent vectors immediately after member partitioning, moved ordered exact/domain member buffers into durable groups, and released the temporary maps after assigning occurrence back-references and copying semantic rule strings. Added scoped spans, structured logs, and zero-remainder telemetry. Extended the existing arithmetic integration fixture to check group memberships and release telemetry.
- 2026-10-22 05:31–05:32 UTC - Updated the service, source-module, test, and PSM design documentation. Static review found the new log assertions compared iterators against separate temporary log snapshots; changed the test to hold one captured log vector. Made all newly added aggregate row counters saturating.
- 2026-10-22 05:32–05:35 UTC - Ran focused Class Recovery VERIFY (incremental rebuild plus selected gtest and Mermaid validator), then the complete Class Recovery VERIFY suite. Both passed.

## Implementation Details

[`class_recovery_service.cppm`](../services/class-recovery/src/class_recovery_service.cppm) showed a concrete peak-memory overlap in value grouping. The `exact_parent`/`domain_parent` union-find vectors had no readers after `exact_members` and `domain_members` were populated. Each multi-member map vector had been copied into its durable `SemanticExactValueGroup` or `SemanticDomain`, so both full member payloads coexisted until the temporary map died. The implementation now releases parent vectors after partitioning, transfers the existing member vectors with move semantics during ordered group creation, and releases partition/rule maps immediately after their last consumer. `ClassRecoveryValueIntegration.DiscoversExactAndComputedRelationsWithoutASelectedRoot` checks output memberships and lifecycle telemetry. Capacity estimates distinguish vector payload transferred into the model from temporary map payload actually reclaimed; map/set node and allocator overhead remain excluded.

## Problems and Resolutions

One read-only `rg` command included a PowerShell wildcard path, which `rg` treated as a literal invalid filename; the subsequent directory search returned the relevant test references. The first documentation patch also had a malformed test README path and was rejected before making changes; the corrected patch applied cleanly. Both issues were tooling/path mistakes with no repository impact. During test review, iterator comparisons against different temporary log snapshots were identified and corrected before validation. There were no build or test failures.

## Validation

Validation completed:

- `git diff --check` - passed twice; each invocation completed in under 0.6 seconds.
- `services/class-recovery/build.bat --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryValueIntegration.DiscoversExactAndComputedRelationsWithoutASelectedRoot` - passed. The C++ module dependency graph rebuilt 54 Ninja targets after the service and test module changed; the command took about 180 seconds due to the Windows command runner's 30-second maximum wait per invocation. The selected GoogleTest executable passed (0.07 seconds) and the registered Mermaid validator passed (20.88 seconds); CTest reported 2/2 and 21.09 seconds.
- `services/class-recovery/build.bat --test --snapshot-mode=VERIFY` - passed incrementally with no build work; both the full Class Recovery executable (13.41 seconds) and Mermaid validator (20.87 seconds) passed, 2/2 CTest tests in 34.31 seconds (about 34.9 seconds wrapper wall time).
- No whole-project build, formatting, or static-analysis command was run; validation stayed on the affected Class Recovery target as required.

## Performance and Process Reflection

Task start time was 2026-10-22 05:27:20 UTC. At the 05:36:27 UTC final report update, elapsed wall time was 9 minutes 7 seconds. Investigation and source review took roughly 2 minutes; implementation, test, and documentation edits took roughly 2 minutes; focused rebuild/test took roughly 3 minutes; full VERIFY took roughly 35 seconds; commit and final review took under 1 minute. The focused wrapper required six runner interactions because Windows command calls yield after at most 30 seconds, but this was one build/test invocation rather than repeated validation. The full VERIFY needed one initial 30-second yield and one final 4.9-second wait. Three small tooling/path errors (wildcard search and two rejected patch attempts) cost under two seconds total and made no repository changes. No agent, worktree, rebase, or file-lock conflict occurred. A similar pass would be faster if the module build cache were warm and the wrapper exposed a longer synchronous timeout; code review and validation scope were otherwise focused.

## Final Outcome

The value-group staging reduction is implemented, validated, and committed as a preservation checkpoint. Exact and semantic group row membership and ordering remain stable; COPY identity remains separate from computed quantity-domain membership; telemetry verifies the parent and partition directories reach zero after their last consumer. The service/test documentation and PSM ledger describe the release boundaries and estimate scope. Continue auditing other build-local staging allocations. Broader whole-build residency bounds, persistent-model size, and P10 spill/persistence remain open.
