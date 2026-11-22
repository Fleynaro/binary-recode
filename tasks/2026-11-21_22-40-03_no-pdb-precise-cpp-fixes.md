# No-PDB Precise C++ Fixes

## Task Statement

Continue fixing all current diagnostics in the [no-PDB compiler inventory](2026-11-21_13-50-05_test-analyzers-no-pdb-compiler-errors.md). Review recent commits and execution reports. Fix general decompiler, materializer, or analysis rules only where the necessary evidence exists, without changing already-valid expressions or hard-coding fixture functions. Add tests. Use the [no-PDB Ghidra oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration_no_pdb) as evidence about analyzed behavior, not as compilable C++. After each implementation batch, delegate the exact `dev:extension:test_analyzers_integration_no_pdb` launch, forced decompilation, artifact regeneration, manifest compilation using `materialized_sources.json.in`, and inventory update to GPT Luna. Delegate any Grafana/Tempo analysis.

## Execution Timeline

- 22:40 UTC: Started on clean `main` at `5e859f914`. Last manifest result: 187 errors across 89 function translation units, no header diagnostics.
- Compared stored exact-address ABI and RAM provenance with generated C++ and the oracle. The current projection and all 343 stored artifacts are at revision 4649. A forced task's persisted payload explicitly sets `forceNativeDecompilation`; ordinary artifact reads currently hide the previous result as soon as the successor is queued.
- 00:20 UTC: Delegated the exact profile verification to GPT Luna. Froze the build inputs until its backend executable was rebuilt.

## Implementation Details

- [ABI-only retention](../runtime/decompilation_index/dependency_index.cppm): the native-provider call path may consult a last-completed artifact only for the same fingerprint and revision while a forced, non-overlay rerun is active. Normal source and graph clients still receive a miss. The run watermark and digest are retained, and extra inflation is bounded to 1 MiB per field. The SQLite check uses two primary-key seeks; there is no schema change or new persistent index.
- [String address emission](../services/decompiler/src/interface_runtime.cppm): the C++ printer explicitly converts a recognized string literal only when its immediate consuming slot is a target-width integer and the existing printer did not already supply a conversion. Unchanged C mode is covered alongside C++ in the x64 test.

## Problems and Resolutions

- The previous guarded return repairs exposed caller-side type disagreements. The earlier IAT experiment is not part of the current baseline.
- For the remaining undeclared storage, native `DAT_` names can describe multiple slices of one mapped symbol (five 16-byte objects at the current failing site). File-scope `uintptr_t` cannot hold both slices. Separately, three label-only globals are renamed without a registered declaration owner. A prepared pointer-declaration request is not itself an end-to-end fix until native type evidence populates it.

## Validation

- The focused durable ABI tests passed, including exact prior ABI reuse, fingerprint mismatch, revision mismatch, overlay exclusion, and ordinary source invalidation. The native string printer and guarded-return tests passed. Exact delegated manifest compilation is in progress.

## Performance and Process Reflection

- Record elapsed times, focused checks and retries as measured.

## Final Outcome

- In progress.
