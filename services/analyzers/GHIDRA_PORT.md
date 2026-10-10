# Ghidra Port Evidence

[`entry_materialization.cppm`](entry_materialization.cppm) is a partial mapping of Ghidra's post-load materialization invariant to a read-only core analyzer service. It checks whether functions and instructions exist, reports empty state as a diagnostic, and never mutates a project directly. The implementation intentionally uses one-row project-model pages to read exact totals; it does not fingerprint or copy every row because this diagnostic produces no model output and must work above the 4,096-row currentness budget.

The project-load integration is intentionally different from Ghidra's automatic analysis manager: fresh onboarding sessions defer native delta checks until an explicit full profile succeeds, while persisted analyzed projects and explicit integration fixtures keep their load-triggered checks. This preserves ready-mode and runtime RPC integration coverage without analyzing a newly created user project before Analyze is selected. Complete Ghidra analyzer scheduling, project-wide reanalysis behavior, and per-analyzer currentness semantics are outside this diagnostic module's scope.

All analyzer algorithms and parity tests now live in the sibling directories under this service. Their runtime migration boundary is the canonical `AnalysisSnapshot`/`MutationCommand` contract, not a second mutable project model.
