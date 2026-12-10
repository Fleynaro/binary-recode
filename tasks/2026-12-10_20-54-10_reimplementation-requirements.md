# Consolidated reimplementation requirements

## Task Statement

Transform PROJECT_DEVELOPMENT_HISTORY.md into one detailed English requirements document alongside docs/REIMPLEMENTATION_SPEC.md. Consolidate the historical tasks into durable, grouped product requirements rather than reproducing thousands of individual fixes. Make it useful to agents reimplementing ReCode in another language.

## Execution Timeline

- 20:54 UTC: Read the history header and corpus counts, pinned main at 0cd373f1726513cc72db9b428c5189c7bd1c13a6, and inspected the companion specification and current AGENTS.md. Local Git access failed due to unavailable DNS; created this initial report using the connected GitHub API.
- Surveyed the chronological task titles, goal excerpts and all 58 companion-document entries, using successive bounded views of the pinned history. Examined complete goal/change/outcome rows for consequential decisions and consulted selected original task statements for their exact requirements.
- Reconciled the hypothesis-system removal, migration authority, schema-driven snapshot recorder, manual bulk decompilation, shared task/file generation, overlapping aggregate model, imports/linkage, repeat analysis and MASM-only workflows. Separated workload-specific targets from achieved results and universal product constraints.
- Organized the requirements into 20 numbered sections with stable IDs, evidence links and acceptance criteria. Added ten cross-feature acceptance journeys, superseded decisions, explicit open gates and a traceability table.
- Published the document in commit 6f123e227f324c76a432c430f7b27cdeb02fb9ff. Read the published content back and checked the Git tree for referenced reports. One referenced original report was absent, so linked to its pinned history entry instead. Added clickable contents and two further diagrams in commit 9479a6fa8b87d6f298fac20c068a29488a31799f.
- Approximately 21:09 UTC: Read the final published document and repository tree back; completed structural and reference validation.

## Implementation Details

[REIMPLEMENTATION_REQUIREMENTS.md](../docs/REIMPLEMENTATION_REQUIREMENTS.md) specifies product intent, grouped functional and non-functional requirements, and expected observable behavior. It complements [REIMPLEMENTATION_SPEC.md](../docs/REIMPLEMENTATION_SPEC.md), which specifies technical implementation and reference contracts. The history itself is pinned at [0cd373f1](https://github.com/Fleynaro/binary-recode/blob/0cd373f1726513cc72db9b428c5189c7bd1c13a6/PROJECT_DEVELOPMENT_HISTORY.md). Explicit performance and engineering constraints were checked against [AGENTS.md](../AGENTS.md).

The document has 73 stable requirements, each with an acceptance scenario, across 20 sections. It also contains ten end-to-end acceptance journeys, three Mermaid flowcharts, five tables and 80 direct links to existing original reports, with additional pinned history-range references. It deliberately does not require reimplementing removed subsystems, abandoned experiments, obsolete data formats, transient worktree chores, or every historical bug as a separate feature.

The product scope includes editor workflows as represented in the backend history. It is not a new exhaustive source-level audit of the separate frontend repository, and does not assert full current implementation or parity of every requirement.

## Problems and Resolutions

- Local git ls-remote failed because the environment could not resolve github.com. The GitHub connector supported source retrieval, repository publication and verification without a local clone.
- The history exceeds 847,000 characters; used bounded chronological views of titles and goals, deeper complete rows for conflicting decisions, and selected original reports. An oversized parallel report-fetch batch exceeded the connector tool-call limit; retried in smaller batches.
- Two December 8 original-report reads returned 404; a further missing linked report was identified by the repository tree check. Retained their available history summaries as evidence and did not fabricate original-report details. The final document links to the pinned history where the original is unavailable.
- Historical requests sometimes contradict later decisions. Applied later explicit product decisions; preserved older throughput targets as scoped historical objectives where appropriate. Marked broader semantic graph, full reconstruction, platform coverage and equivalence gates as open rather than treating an isolated worktree or test pass as mainline completion.

## Validation

- Source inventory: the pinned history contains 1,364 summary rows, comprising 1,306 execution reports and 58 companion documents; period boundaries and totals match its header.
- Final published blob 82371179892f8d6e857df8951cb01b1cb76c0694 at commit 9479a6fa8b87d6f298fac20c068a29488a31799f: 171,412 characters, 16,433 whitespace-delimited words, 776 lines, 20 numbered sections, 73 unique requirement IDs, 73 acceptance paragraphs and ten acceptance journeys.
- Programmatic checks through the GitHub connector: all 20 contents anchors match the numbered headings; all 80 unique direct task-report links exist in the non-truncated tasks Git tree; five tables have consistent column counts; three Mermaid fenced blocks are present and fences balanced. No missing anchors, missing task links, duplicate IDs or malformed table widths remain. Mermaid diagrams were reviewed structurally but not rendered or parsed using a Mermaid runtime.
- Published document was fetched in full after the final update. No production source, tests, configuration, history, or companion technical specification changed. Windows/native builds and tests were not run because this is a documentation-only task; requirements are not claimed to have been newly verified by this task.

## Performance and Process Reflection

Approximately 15 minutes elapsed from the task start at 20:54 UTC to final document verification at 21:09 UTC. Most time was spent synthesizing the source material, resolving scope and writing the requirements; individual investigation/writing durations were not separately measured. The initial Git connection failed in less than the command's 10-second timeout. Multiple bounded connector reads covered the entire summary catalogue; selected detailed-report fetches were batched. One batch exceeded the call-count limit, and the first link check revealed one broken direct link. Two document publication/verification passes were performed. Build and native test time was zero; no expensive build or test suite was repeated. Future work would benefit from a reusable catalogue classifier and direct link checker, while retaining manual review for superseded decisions and conflicting requirements.

## Final Outcome

The requested English requirements baseline is published in [docs/REIMPLEMENTATION_REQUIREMENTS.md](../docs/REIMPLEMENTATION_REQUIREMENTS.md) on main. The existing technical specification is unchanged. The result is a thematic synthesis of the supplied history, not a per-ticket checklist or a new claim of complete reference implementation. The original history remains available for exact per-task details. Remaining verification gaps and withdrawn directions are explicitly recorded in section 20 of the requirements document.
