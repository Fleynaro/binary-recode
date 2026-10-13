# Global DFG Class Recovery Guide

## Task Statement

Write a detailed Markdown document explaining how the current Global DFG class-recovery implementation works. The document must include concrete examples, Mermaid diagrams, and references to the relevant source code.

## Execution Timeline

- **2026-10-13 21:43:39 UTC** - Started tracing the class-recovery analyzer, its inputs and query dependencies, integration fixtures, and generated evidence reports.
- **2026-10-13 21:44 UTC** - Traced candidate validation, discriminator prepass, bounded address interpretation, tag propagation, field aggregation, nested-pointer identity, self-pointer handling, telemetry, and the current integration/boundary reports.
- **2026-10-13 21:45 UTC** - Wrote the service guide with a recovery-flow diagram, concrete field/guard examples, source links, fixture walkthrough, limits, and report reading guidance; linked it from the service README.
- **2026-10-13 21:47 UTC** - Added the nested-target example and documented the contextual comparison-kind limitation after checking the discriminator contract against its implementation.
- **2026-10-13 21:47 UTC** - Validated local links, whitespace, and three Mermaid blocks; reviewed the README diff. The first whitespace-check script had a checker-expression bug, which was corrected and rerun successfully.
- **2026-10-13 21:48 UTC** - Repeated the documentation checks after the final execution-report update; all local links resolved, trailing whitespace was absent, all three Mermaid blocks were complete, and `git diff --check` passed.

## Implementation Details

- Added [services/global_dfg/CLASS_RECOVERY.md](../services/global_dfg/CLASS_RECOVERY.md), a source-grounded explanation of the current implementation and its contract boundary.
- Added a navigation link from [services/global_dfg/README.md](../services/global_dfg/README.md).
- The guide explains caller-owned candidate selection, graph and target revisions, discriminator/context evidence, supported address shapes, field aggregation, variants, array strides, constructor-backed nested identity, self pointers, evidence budgets, telemetry, and both generated report views.
- Mermaid diagrams illustrate the analysis phases, a generic two-tag family, and constructor-linked nested targets. Examples are tied to the checked-in fixture report and do not imply source names are inferred.

## Problems and Resolutions

- No implementation or environment problems occurred. The source report contains a source-model oracle, so the guide explicitly distinguishes its explanatory C declarations from analyzer inputs to avoid presenting oracle names as recovered names.
- Current interprocedural discriminator evidence supports only the service's implemented guard/object-binding subset. The guide records this boundary and does not describe the query as a general predicate solver.
- The first comprehensive whitespace-check command failed because its PowerShell regular expression used `[ `t]`, where `t` was interpreted as a literal character and matched Markdown headings and code fences. The repository files had no trailing whitespace. The checker was corrected to use `[ \t]`; the final link, whitespace, Mermaid, and `git diff --check` validation passed.

## Validation

- **Build/tests:** Not run. The change only adds Markdown documentation and a README navigation link; no executable behavior changed, and the user did not request a test run.
- **Documentation checks:** The final PowerShell validation found no broken local links in the guide, service README, or this execution report; no trailing whitespace; and six Mermaid fence lines forming three complete Mermaid blocks. `git diff --check` exited successfully; Git emitted only its line-ending normalization warning for the README.
- The last validation command took about 0.26 seconds according to the command runner. The link/fence check ran four times: an initial two-diagram check passed, a later version failed due to the checker-expression bug, and the corrected final check passed twice (including after updating this report). The whitespace validator ran three times: one false-positive failure followed by two corrected passes; a diagnostic scan identified why the first pattern matched ordinary `t` characters. `git diff --check` ran four times and passed each time it was reached. Builds and tests were each run zero times because this change only adds documentation and a README link.

## Performance and Process Reflection

The task took 4 minutes 51 seconds wall-clock through the final validation at 21:48:30 UTC. Source inspection took roughly 1 minute 20 seconds across eight primary read-only PowerShell/`rg` batches (runner durations: 0.3, 0.3, 0.4, 0.2, 0.4, 0.4, 0.4, and 0.5 seconds; most elapsed time was reading and cross-checking returned source and report content), followed by four short source/status scans. Guide and README editing took about 2 minutes; validation and review took about 1 minute 30 seconds. Validation scripts themselves took under 2 seconds total. Build and test durations were zero and each command was run zero times because executable behavior did not change. Waiting and setup time were zero. One checker-script retry cost less than one second of tool time and did not require a repository change. No parallel agents or worktree conflicts occurred. A narrow documentation check was appropriate; rendering Mermaid in a preview would be the only additional useful visual check, but no Mermaid renderer was available in the focused workflow. A similar guide would be faster with a short source map and already-collected test-oracle examples; reading the analyzer, query implementation, test fixture, and golden report together prevented unsupported claims.

## Final Outcome

Completed the detailed current-state guide, source and report references, three Mermaid diagrams, concrete variant and nested-pointer examples, known precision caveats, and a service README link. No executable behavior changed. The only remaining limitation is that the Mermaid source was checked structurally but not rendered in a Mermaid-capable preview.
