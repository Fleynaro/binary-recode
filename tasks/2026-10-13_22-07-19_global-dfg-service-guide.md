# Global DFG Service Guide

## Task Statement

Create a detailed Markdown guide explaining how the current Global DFG service works. Cover graph traversal, how function-local DFG isolation is maintained, how values and memory are resolved across function boundaries, and other important behavior and limitations. Describe the service's capabilities and API and explain how another component can use it. Include concrete examples, Mermaid diagrams, and references to the relevant source code.

## Execution Timeline

- **2026-10-13 22:07:19 UTC** - Started in the main checkout, confirmed it did not contain the Global DFG worktree, located branch `re/global-isolated-dfg`, and moved this execution report into that worktree so there is one task report in the active checkout.
- **22:08-22:11 UTC (approx.)** - Read the public contract, builder pipeline, target overlay, call input/output resolvers, stack mapping, traversal worklist, summaries, telemetry paths, test inventory, and existing service documentation.
- **22:11-22:13 UTC (approx.)** - Wrote the service guide and linked it from the module README. Added diagrams for graph isolation, CFG/PHI identity, call target fan-out, call input/return flow, stack mapping, and traversal semantics.
- **22:13-22:14 UTC (approx.)** - Reviewed source line anchors and report claims; checked all relative Markdown targets, code-fence balance, and whitespace diff.

## Implementation Details

Added [the Global DFG service guide](../services/global_dfg/GLOBAL_DFG_GUIDE.md), a detailed English reference organized around the current implementation. It explains:

- The Low P-code input and ordered local graph construction phases, including distinct CFG edge occurrences, sparse SSA, PHIs, call effects, memory indexing, guards, and local input summaries.
- The isolation invariant: immutable, revision-scoped per-function node identities, with target links and reverse caller indexes maintained separately.
- Direct, indirect, externally supplied, multi-target, and tail-transfer target discovery, including the meaning of an exhaustive versus residual target set.
- `resolve_call_input` and `resolve_call_output`, their pre-call/post-call state semantics, transit-only entries, caller continuations, guarded alternatives, and Unknown results.
- The difference between ABI argument/return profiles and machine-effect profiles, with a Microsoft x64 stack-offset derivation.
- Local/global-memory queries, byte fragments, may-alias boundaries, bounded forward/backward slices, matched call frames, loops, guards, May/Must/Unknown summaries, contexts, discriminator evidence, revisions, snapshots, and telemetry.
- A service-usage sketch, an 18-method API summary, Mermaid diagrams, integration-test/report examples, and relative source links.

Added a module-map entry in [services/global_dfg/README.md](../services/global_dfg/README.md). No service implementation or test code changed.

## Problems and Resolutions

- The initial checkout was `C:\RE\re`, whose current branch has no `services/global_dfg` directory. `git worktree list --porcelain` identified `C:\RE\wt\global-isolated-dfg\re` as the owning branch/worktree. Continued there and moved the initially created execution report instead of keeping a duplicate.
- The PowerShell version does not support `Get-Date -AsUTC`; used the clock tool for UTC timestamps.
- Four malformed JavaScript command-wrapper attempts failed before shell execution because of quoting/parenthesis syntax. Retried the reads with template-string arguments. Two patch attempts also missed exact surrounding text; searched for the current lines and applied narrow patches. No source or test command failed.
- Git reports its existing line-ending notice (`LF will be replaced by CRLF`) for the edited README, and a missing commit-graph warning during status/diff. These are checkout/tooling notices; `git diff --check` reported no whitespace errors.

## Validation

- Checked **104 relative Markdown links** in `services/global_dfg/GLOBAL_DFG_GUIDE.md` by resolving each destination from the guide directory; all targets exist.
- Checked the destination range of every source `#L...` anchor; all are within their target file. Checked Markdown triple-backtick count: **22**, an even count, including the C++ example and Mermaid blocks.
- Ran the link/fence validation and `git diff --check` **three times** during authoring; no whitespace errors. Existing Git line-ending warning noted above.
- Reviewed line-number references against declarations and implementations in `core/contracts/global_dfg.cppm`, `core/domain/abi_calling_convention.cppm`, `services/global_dfg/src/global_dfg_builder.cppm`, and `services/global_dfg/src/global_dfg_service.cppm`.
- No build or tests were run. This change is documentation-only, and the user asked for a service explanation rather than implementation validation. Build/test duration and run count: **0 seconds / 0 runs**.

## Performance and Process Reflection

The task took approximately **7 minutes wall-clock** from 22:07:19 UTC to the final review at about 22:14 UTC. Estimated time split: **3.5 minutes investigation**, **2.5 minutes writing/reviewing**, and **1 minute validation and worktree/report bookkeeping**; no build or test waiting time. Source reads and searches were mostly focused commands taking approximately 0.2-0.7 seconds each; the final relative-link, line-anchor, and fence check took approximately 1.2 seconds. The link/fence validation and `git diff --check` each ran three times. No expensive build was repeated or skipped after a failure because the artifact and README link are documentation-only. One checkout mismatch, four command-wrapper syntax retries, and two patch-context retries added roughly 30-45 seconds. No agent, worktree merge, rebase, or parallel-edit conflict occurred. For a similar documentation task, discovering the owning worktree before creating the report and using template literals for PowerShell command text would remove most setup and retry time.

## Final Outcome

Completed. The guide is available at [services/global_dfg/GLOBAL_DFG_GUIDE.md](../services/global_dfg/GLOBAL_DFG_GUIDE.md), and the module README links to it. It documents current behavior and explicitly records precision limits; no unresolved documentation or validation issue remains. Runtime/RPC integration is outside this guide and was not changed.
