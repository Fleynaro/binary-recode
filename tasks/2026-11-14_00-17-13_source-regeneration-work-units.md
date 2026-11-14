# Design Variable Work Budgets for Source-Regeneration Batches

## Task Statement

Inspect the existing task-queue batching and work-unit mechanisms, especially source-file regeneration. Determine whether regeneration work can be estimated quickly and scheduled by a target budget of approximately 50 work units instead of a fixed batch size of 50 tasks. Develop and evaluate a design, including its data access and performance costs, but do not implement it.

## Execution Timeline

- 2026-11-14 00:17:13 UTC: Began source inspection and recorded the design-only task.
- 2026-11-14 00:18-00:21 UTC (approx.): Read queue request, claim, and dispatcher code plus its focused claim test. Confirmed that weighted selection already exists but every regeneration request takes the default weight of 1.
- 2026-11-14 00:21-00:24 UTC (approx.): Traced source refresh page creation, source-file layout/materialization telemetry, and current SQLite indexes. Confirmed claim candidates are capped at 50 and source regeneration pages contain up to 500 file identities.
- 2026-11-14 00:26 UTC: Completed design assessment, including fixed-point units, cost-stat options, candidate limits, query bounds, and compatibility implications. No product code was changed.
- 2026-11-14 00:27 UTC (approx.): Incorporated the user's clarification that 50 is a hard maximum task count as well as the target unit budget. Revised the recommendation to use integer entity counts and retain the existing 50-candidate cap.
- 2026-11-14 00:37 UTC: The user selected output file size as the work proxy instead of entity count; this report's member-count proposal was superseded by implementation recorded in [the size-estimate task report](2026-11-14_00-37-25_source-file-size-work-estimates.md).

## Implementation Details

No product code was changed. The weighted scheduler already sums `TaskRequest.estimated_work_units` from each current run and stops at the regeneration budget of 50. However, `make_regenerate_source_file_task_request` leaves that field at its default value of one, so current behavior is 50 files per claim. The queue also fetches at most 50 candidates, making 50 an independent count cap even after estimates become variable.

Recommended design, incorporating the user's clarification that 50 is also a hard maximum number of tasks in one claim:

1. Use the physical file's generated entity/member count as the initial integer work estimate, with a minimum weight of one for empty or cleanup tasks. This avoids the fixed-point scale proposed in the initial investigation. A single file can still exceed the 50-unit target; the existing claim selection admits one oversized first task so that it does not starve, while the task-count limit remains 50.
2. The count itself is almost free once `GeneratedSourceFile` is loaded: the file's member collection is already read and `members.size()` is O(1). The regeneration path already records `file.members.size()` for telemetry. However, the worker claim happens before this load. If the count is first observed during rendering, it can only improve the next run's estimate, not the current claim.
3. For first/current-run scheduling, maintain the latest member count as compact per-file metadata when a generated-source layout changes, then fetch counts for only the coordinator's current file page (up to 500 IDs) in one set-oriented indexed query. Reuse an existing file summary if practical; otherwise add a small indexed summary and update it incrementally with the layout/member projection writes. Do not call the full member hydration API or scan the whole project just to estimate work. For old files lacking a cached count, compute it lazily for only the requested page or use weight 1 once and store the observed count when regeneration loads the file.
4. Put the count in `TaskRequest.estimated_work_units`; it is already persisted per run, read during queue claim, and refreshed for a pending non-active task. The current regenerate request factory omits the field, which is why it defaults to 1 today. No fixed-point unit scale is needed when the count is integral and task count is capped at 50. Keep task identity independent of the estimate.
5. Retain the candidate query cap of 50. It is already the maximum task count and the current serial start/settlement code processes groups of 50. The selector already sums weights to the kind-specific budget, stops before adding a task that would exceed it, and admits one oversized task when it is first. The per-file target remains approximate; very different function body lengths or type complexity can make equal entity counts cost different CPU/I/O time. Existing telemetry can validate how well count predicts actual handler duration and can inform later refinement.

There is no critical architecture blocker. The implementation question is how to make counts available before claim without querying/hydrating full file layouts. Maintaining one count beside the file layout is the low-overhead option; lazy page-only counting is a fallback for records that predate the summary. Any persistent summary should stay incremental and project-open work bounded. User clarification supersedes the earlier suggestion to allow more than 50 candidates and use fractional fixed-point weights.

## Problems and Resolutions

No blockers. Main design choices still requiring implementation-time measurement are the relative weights for member counts versus output bytes and how to seed estimates for files with no prior publication/runtime history. Keep a conservative fallback of one baseline unit, bounded min/max weights, and no full-project scan.

## Validation

No build or tests were run, per the request to inspect and design without implementing. Read-only source inspection included `rg` searches and narrow `Get-Content` excerpts across queue, project, storage, RPC/source materialization, contracts, and queue tests. No changes beyond this execution report were made.

## Performance and Process Reflection

Total wall-clock time was approximately 8m47s (00:17:13-00:26:00 UTC). Investigation and source tracing took about 8m40s; report setup/final editing took under one minute. No build, tests, external service queries, agent delegation, or worktree changes were done. Read-only searches were fast; the broad first `rg` search produced a truncated response, so follow-up inspection narrowed to the relevant methods and line ranges. A similar review can be faster by starting from `claim_next_batch`, then following the request factory and one representative publisher before checking call sites and constraints.

## Final Outcome

The design investigation is complete. Its initial implementation recommendation was to use entity/member count, but the user later selected output file size because members can vary substantially in size. See [the implementation report](2026-11-14_00-37-25_source-file-size-work-estimates.md) for the selected byte-based estimate, 50-task cap, build outcome, and remaining calibration question.
