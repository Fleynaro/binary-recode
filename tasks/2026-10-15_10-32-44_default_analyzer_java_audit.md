# Default Analyzer Java Compatibility Audit

## Task Statement

Investigate the oracle discrepancies produced by the current GTA5 `default` analysis. For every analyzer enabled by the default profile, carefully compare its C++ implementation under `services/analyzers` with the original Ghidra Java implementation available through `GHIDRA_SOURCE_DIR`. Read the corresponding README.md and GHIDRA_PORT.md, trace relevant original helpers, and document omitted, incomplete, or changed behavior. Produce a detailed English Markdown review explaining the evidence for each difference and how it could affect the current missing functions, unexpected entries, or body-range mismatches. Distinguish verified source differences from hypotheses about their effect on the recorded GTA5 results. This stage is an investigation and repair plan; do not change analyzer behavior merely to make it match an unverified hypothesis. Preserve unrelated working-tree edits.

## Execution Timeline

- 2026-10-15 10:32:44 UTC: started the audit; read repository instructions, current working-tree status, the explicit default profile, and the analyzer directory overview. Confirmed that `GHIDRA_SOURCE_DIR` identifies the original source checkout requested by the user.
- Created this execution report and the corresponding analyzer review at the beginning of the investigation.

## Implementation Details

- Detailed findings and per-analyzer comparisons will be maintained in [the analyzer review](../services/analyzers/review/2026-10-15_10-32-44_default_java_compatibility.md).
- Scope is derived from [default.json](../services/analyzers/tests/cli/default.json), including multiple registered phases that share a C++ module and shared function-body/scheduling infrastructure where those phases depend on it.

## Problems and Resolutions

- The working tree contains pre-existing domain/runtime changes from other work. This investigation will add documentation only and will preserve those changes.

## Validation

- Pending: source cross-reference checks, complete default-analyzer coverage, and documentation diff review.
- Builds, full tests, and a new GTA5 benchmark are not required for this source-only investigation; any later implementation must receive focused regression tests and the previously requested broader validation.

## Performance and Process Reflection

- Start: 2026-10-15 10:32:44 UTC. Duration and investigation/edit/check time will be recorded at completion.
- No build/test commands, agents, or additional worktrees have been used.

## Final Outcome

In progress.
