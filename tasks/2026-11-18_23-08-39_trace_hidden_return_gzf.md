# Trace Hidden Return Parameters from GZF into ReCode

## Task Statement

Determine whether the hidden aggregate-return pointer shown as the first parameter in Ghidra's `FUN_140006550` report is present in the GZF migration data, and trace where it is lost before C++ materialization. Identify the correct general layer for replacing the current source-text workaround and document the evidence and focused validation needed for that fix.

## Execution Timeline

- 2026-11-18 23:08:39 UTC: Began tracing the parameter across the GZF archive, migration extractor, persisted function signature, and generated C++.
- 2026-11-18 23:11 UTC (approx.): Compared the GZF extraction paths for function-definition parameters and function-record parameters with the migrated `function/get` result for `FUN_140006550`.
- 2026-11-18 23:14 UTC (approx.): Traced native decompiler recovery of hidden-return parameters through `RecoveredPrototypeDescription` and the conversion into `core::Decompilation`.
- 2026-11-18 23:17 UTC: Identified the loss boundary and the structured metadata path that should replace body-text detection.

## Implementation Details

- GZF migration stores saved parameters from its `Function Parameters` table. The function-definition normalization initializes the parameter list from that table and sets return storage empty in [gzf_entity_extractor.cppm](../services/migrators/ghidra/gzf/gzf_entity_extractor.cppm). GZF does not store the ABI-inserted hidden result pointer as an ordinary saved argument in this case.
- The migrated project confirms the result: `rpc-agent.bat call ... function/get` returned `parameterCount: 5` with `param_1` through `param_5`, and the signature returned the aggregate by value. Ghidra's oracle for the same entry shows a first `__return_storage_ptr__` argument plus those five explicit parameters.
- This is ABI-derived information, not a missing saved GZF argument. Ghidra's Windows x64 compiler specification applies `<hidden_return/>` for aggregate return cases, and ReCode's native decompiler result has `RecoveredPrototypeDescription.parameters` with a `hidden_return` flag. The native capture sets that flag from `ProtoParameter::isHiddenReturn()` in [decompiler_impl.cppm](../services/decompiler/src/decompiler_impl.cppm).
- The metadata is then dropped while `DecompilerService` constructs the portable `core::Decompilation`: that path copies `c_source` and supplied `prototype_assumptions`, but not `result.recovered_prototype`, in [decompiler_service.cppm](../services/decompiler/decompiler_service.cppm). The canonical migrated `FunctionSnapshot.signature` consequently remains unaware of the hidden parameter.
- The earlier workaround compensates for this dropped metadata by matching `rethidden->` and `return rethidden;` in source text, renaming the token, and altering the rendered declaration in [function_artifact_builder.cppm](../runtime/rpc/service/source/function_artifact_builder.cppm) and [source_text_rewriter.cppm](../services/source_materialization/src/source_text_rewriter.cppm). This is the wrong source of truth and can miss or misclassify functions based on spelling/body shape.
- Correct direction: carry the native recovered prototype (or at least its hidden-return parameter metadata and storage) across the `DecompilerService` to `core::Decompilation` boundary. Use that structured ABI fact when creating the durable generated-function presentation and its header, and remove the `rethidden` source-text heuristic. Preserve the ordinary saved function signature as the explicit source parameters; the ABI-derived hidden pointer belongs in the recovered/materialized ABI view.

## Problems and Resolutions

- Pending investigation.

## Validation

- Read the Ghidra oracle report [FUN_140006550.md](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140006550.md); it declares the hidden return pointer first.
- Queried the fresh migration with `rpc-agent.bat call-base64 <instance> function/get <base64-json>`; `FUN_140006550` has exactly five persisted parameters (`param_1` through `param_5`) and an aggregate value return. This confirms the hidden pointer is absent from the migrated function signature.
- Inspected the GZF extractor's function-definition path and per-function parameter-record path; both populate parameters from saved `Function Parameters` records and do not add an ABI hidden-result parameter.
- Inspected `RecoveredPrototypeDescription`, native capture via `ProtoParameter::isHiddenReturn()`, and the `DecompilerService` conversion into `core::Decompilation`; native recovered metadata is captured at the decompiler boundary but not copied to the portable result consumed by source generation.
- No implementation or backend tests were run in this investigation-only task. The fresh migration artifact from the preceding task was used read-only.

## Performance and Process Reflection

- Wall time was approximately 8 minutes 35 seconds. Most time was spent tracing the GZF extractor and native decompiler result pipeline; no builds or test suites were run.
- The most useful targeted validation was the bounded `function/get` RPC for one function, which confirmed the imported signature count without a project-wide scan. Code-path inspection then distinguished absent saved ABI arguments from recovered ABI metadata.
- A similar investigation can be faster by beginning with the generated `function/get` signature and tracing the specific structured field from the native decompiler result through the service adapter before examining materialization code.

## Final Outcome

- Root cause established: the implicit pointer is not a saved GZF function parameter. The x64 ABI/decompiler derives it, captures it as a recovered hidden-return parameter, and ReCode drops that recovered metadata when converting the native decompiler result into `core::Decompilation`.
- The current materialization-time string heuristic is therefore a workaround for a data-flow omission, not the right fix. The next implementation should propagate the recovered ABI metadata into the durable source artifact and header generation, then remove the `rethidden` body-text detector and declaration patch.
- No code behavior changed in this investigation. The previous workaround remains in the working tree until the structured-metadata path is implemented and validated; removing it before then would restore the broken generated signature.
