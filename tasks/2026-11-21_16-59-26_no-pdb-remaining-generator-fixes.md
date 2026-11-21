# Remaining No-PDB Generation Errors

## Task Statement

Use the current no-PDB compiler error inventory to address as many remaining errors as possible in one batch, aiming to eliminate all of them. Fix general causes in the decompiler or materializer with narrowly scoped changes and regression tests. Compare with the no-PDB Ghidra reports where useful. Use them as evidence about recovered types and behavior, since their C output can contain inconsistencies and does not establish C++ compilability. Do not run the build or launch the profile during this task.

## Execution Timeline

- 16:59 UTC: Identified the current 417-diagnostic inventory and the previous implementation commit.
- Compared generated function bodies and headers against representative diagnostics. Added coverage for legacy and current variadic prototypes, compiler type IDs, fixed byte-array pointers, and typedef header dependencies.
- Used the no-PDB oracle once it became available. Inspected persisted projection rows with SQLite opened in read-only mode to distinguish dropped arguments, weak prototype evidence, and migrated imports with external data references.
- Added prototype provider and imported-call resolution changes. Reviewed the resulting diff with `git diff --check`.

## Implementation Details

The [compiler error inventory](2026-11-21_13-50-05_test-analyzers-no-pdb-compiler-errors.md) is the baseline.

| Observed symptom | Change |
| --- | --- |
| `FUN_14000B400` emitted `void...` as a parameter list. | [PrintC](../services/decompiler/src/interface_runtime.cppm) emits an ellipsis-only parameter list in C++ mode. [Signature recovery](../services/source_materialization/src/function_signature_recovery.cppm) preserves variadic metadata and accepts the old native spelling when republishing artifacts. |
| The `FUN_140006690` header exposed a compiler type ID as C++ syntax. | [Type rendering](../services/source_materialization/src/type_rendering.cppm) resolves the intrinsic void-pointer ID without needing a catalog entry. [Declaration rendering](../services/source_materialization/src/text_builder.cppm) applies [token-aware normalization](../services/source_materialization/src/source_text_rewriter.cppm) to native signatures lacking recovered metadata. |
| `FUN_140005C80` combined native pointers to arrays with the generated `re::array` representation. | [Signature recovery](../services/source_materialization/src/function_signature_recovery.cppm) retains the nested return declarator. Internal declarations, definitions, and body rewrites share the same representation and size bound for fixed `undefined1` byte-array pointers. |
| Two generated headers depended on one another through an alias of an aggregate and a function signature. | [Header planning and emission](../services/source_materialization/src/text_builder.cppm) treat the alias's tag as a forward declaration. A field that needs the complete layout retains its stronger dependency and still includes the defining header. |
| Calls to `FUN_1400035E0` in `FUN_1400049F0` had no argument. | The [prototype provider](../services/decompiler/decompiler_service.cppm) keeps concrete parameters from an exact durable callee artifact when the canonical prototype is missing or provisional. This gives the decompiler an ABI model for recovering arguments. Unknown scalar parameter classes still permit input inference. |
| Some callers consumed return values while weak descriptors advertised `void`. | The same provider allows the native root pass to infer the return where a non-authoritative partial prototype specifies neither a recognized convention nor return storage. Explicit user and PDB declarations and known no-return functions retain their contracts. |
| Calls to `LoadStringW` and `ExitProcess` had no corresponding import binding. | [Call-target discovery](../runtime/rpc/backend_source_rpc_project_catalog.cppm) resolves Ghidra-key external references marked as data at decoded indirect calls or their exact imported address slots. Normal project prototype lookups verify the external target before binding. |

## Problems and Resolutions

- The [no-PDB `FUN_1400049F0` oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration_no_pdb/FUN_1400049F0.md) shows concrete pointer loads as call arguments. Its [callee report](../tests/ghidra_analysis_oracle/data/report/analyzers_integration_no_pdb/FUN_1400035E0.md) shows a matching parameter. This ruled out filling in default arguments as a semantic fix.
- The [no-PDB `FUN_1400070E8` oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration_no_pdb/FUN_1400070E8.md) prints a void definition, while its [caller](../tests/ghidra_analysis_oracle/data/report/analyzers_integration_no_pdb/FUN_140006794.md) consumes the return register. The successful PDB recovery is additional context. Neither result alone establishes the right inferred return for this profile. The new provider rule applies only to demonstrably weak root prototypes.
- The persisted references at the `LoadStringW` and `ExitProcess` slots use external Ghidra keys with data-reference kind. Their keys identify indexed external function snapshots. The new fallback uses that relationship and leaves ordinary data references out of call discovery.
- Named label-only globals without generated ownership, unmodeled DAT storage, and conversions or ABI mismatches that lack enough type or storage evidence remain open. In particular, the read-only projection has the heap and output labels but lacks generated membership and typed data records for the sampled addresses.

## Validation

- `git diff --check` passed. Git reported its standard LF to CRLF working-copy notices.
- Added or extended regression cases in [signature recovery](../services/source_materialization/tests/function_signature_recovery_tests.cppm), [type rendering](../services/source_materialization/tests/type_rendering_tests.cppm), [native type token rewriting](../services/source_materialization/tests/source_text_rewriter_tests.cppm), [decompiler output](../services/decompiler/tests/decompiler_datatests.cppm), [prototype providers](../services/decompiler/tests/decompiler_service_provider_tests.cppm), and [external call-target resolution](../runtime/rpc/tests/integration/backend_service_project_tests.cppm).
- Build, test execution, source regeneration, and profile launch were deferred as requested. The 417-diagnostic inventory remains the latest measured build.

## Performance and Process Reflection

Approximately 29 minutes elapsed, including the follow-up with the new oracle. Most of the time went to comparing stored artifacts, tracing their generation paths, and narrowing changes before editing. There were no build or test waits. The additional import lookup is scoped to decoded sites in the selected function, deduplicates source addresses, and uses existing indexed reference pages. It retains no project-wide index and writes no additional persistent data. Future comparisons should start from the no-PDB oracle and the current persisted reference records to avoid repeating the earlier PDB-based comparison.

## Final Outcome

Implemented fixes and added regression coverage for multiple remaining error classes. A build with regenerated artifacts is still needed to measure the impact and determine which of the current 417 diagnostics remain.
