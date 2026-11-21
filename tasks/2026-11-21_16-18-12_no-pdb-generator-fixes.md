# No-PDB Source Generator Fixes

## Task Statement

Review the [compiler diagnostics](2026-11-21_13-50-05_test-analyzers-no-pdb-compiler-errors.md) and address as many independent error causes as possible in one pass. Fix the generator at the responsible layer. Keep each change general and narrowly scoped, and add regression tests. This pass is limited to code and test edits. Builds and profile launches are deferred.

## Execution Timeline

- 16:18:12 UTC: Reviewed the error report and began tracing the most frequent diagnostics to their source.
- Compared the previous compiler output against generated headers and definitions for `acrt::lock`, `acrt::unlock`, and `FUN_1400035E0`. Found generated storage initializers inside the function markers, before the true definition.
- Compared the imported `GetSystemTimeAsFileTime` call and the locale pointer output with the [Ghidra file-time report](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_1400014D0.md) and [Ghidra locale report](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140002F60.md). Checked Ghidra's `DefaultDataType` and the corresponding branch of `DataTypeManagerDB.getDataType` in the configured source checkout.
- Added provider, renderer, rewriter, and signature recovery regressions and implemented the corresponding fixes. Audited the resulting diff without starting a build.

## Implementation Details

| Diagnostic or defect | Change | Regression coverage |
| --- | --- | --- |
| C2660, C2440 and conflicting declarations caused by an invented `void f()` in a generated header | [Declaration rendering](../services/source_materialization/src/text_builder.cppm) skips the emitter's standalone storage initializers and leading diagnostic comments. This restores the real function declaration and pointer dependencies after the preamble. | [Header rendering tests](../services/source_materialization/tests/type_rendering_tests.cppm) exercise two initializers and a multiline diagnostic with braces. |
| Prototype recovery misses named types during source publication | [RPC signature recovery](../runtime/rpc/backend_source_rpc_mutations.cppm) uses the file-local cache first, lazily pins the query once on a miss, and resolves exact type IDs or names through the existing indexes. An unqualified name still needs a unique match. | [Artifact tests](../runtime/rpc/tests/unit/generated_function_artifact_tests.cppm) compare recovery with and without partial metadata, including ambiguity. |
| Prototype recovery loses nested pointer types | [Signature recovery](../services/source_materialization/src/function_signature_recovery.cppm) preserves up to 16 pointer levels over a successfully resolved base type and accepts absolute C++ qualification. | [Signature recovery tests](../services/source_materialization/tests/function_signature_recovery_tests.cppm) check pointer depth in the result and arguments, builtins, and rejection of an unknown base. |
| Recovered pointer-to-array signatures render as scalar fallbacks | [Type rendering](../services/source_materialization/src/type_rendering.cppm) preserves the extent and declarator precedence of the bounded transient type identity, including a pointer to an array of pointers. | [Type rendering tests](../services/source_materialization/tests/type_rendering_tests.cppm) cover abstract and named declarators, function return declarators, and unsupported identities. |
| C2664 at a direct import that explicitly erases a concrete argument to `void*` | [RPC import bindings](../runtime/rpc/backend_source_rpc_function_artifacts.cppm) classify the real parameter through the indexed type graph. The [rewriter](../services/source_materialization/src/source_text_rewriter.cppm) casts only a verified matching argument with an explicit erased pointer type. | [Rewriter tests](../services/source_materialization/tests/source_text_rewriter_tests.cppm) exercise typedef targets, existing qualification, unrelated callees and operands, const and comparison exclusions, and idempotence. |
| C2065 and its cascades from `ghidra.type.0` leaking into native source | [Decompiler input adapter](../services/decompiler/decompiler_service.cppm) maps the defined archive sentinel to the one-byte unknown type. Both direct and nested references consume that spelling. | [Provider tests](../services/decompiler/tests/decompiler_service_provider_tests.cppm) verify a nested pointee and distinguish an unrelated missing ID. |
| C2065 and C2146 from `unkbyteN` locals, and C2666 from subscript ambiguity | [Builtins rendering](../services/source_materialization/src/text_builder.cppm) supplies standard-width types or exact byte storage for native unknown values of up to eight bytes. Integral array subscripts get an exact overload and the existing pointer decay remains available. | [Builtin rendering tests](../services/source_materialization/tests/type_rendering_tests.cppm) assert all nonstandard widths and both const and mutable subscript forms. |
| C2059 and C2143 from reversed pointer-to-array spellings with multiple indirections | The [array rewriter](../services/source_materialization/src/source_text_rewriter.cppm) preserves all pointer modifiers in both declaration and cast forms. One-level array pointer operations still use the existing decay rules. | [Rewriter tests](../services/source_materialization/tests/source_text_rewriter_tests.cppm) check double indirection and the unchanged cast of the pointer variable itself. |

## Problems and Resolutions

The latest available compile snapshot contains 688 diagnostics after the previous changes. These counts include cascading compiler errors.

That snapshot contains 74 arity diagnostics across `lock`, `unlock`, and `FUN_1400035E0`. Each definition has a generated storage preamble that can trigger the same broken header extraction. The new count depends on regeneration and compilation. Missing globals without recovered storage, incompatible call arguments without type evidence, remaining ABI mismatches, and the generated `winnt` include cycle still require investigation. Defining `unkbyteN` represents the recovered width. It cannot recover the value of an uninitialized `extraout_RAX` by itself.

## Validation

`git diff --check` completed with no whitespace errors. Git reported its ordinary LF to CRLF conversion notices. Added seven regression tests and extended one existing RPC test. Builds, test execution, and profile launches are deferred as requested.

## Performance and Process Reflection

Elapsed time was approximately 14 minutes as measured from the recorded UTC start to final review. The first six minutes went primarily to tracing the most frequent errors through generated output and renderer paths. The remaining time went to implementation, regression tests, reviews, and documentation. Build, test and profile wait time was zero. The previous logs and existing generated artifacts made it possible to compare several independent symptoms in one pass.

## Final Outcome

Implemented the listed generator and decompiler input fixes with focused regression coverage. Compiler and runtime outcomes remain unverified for this patch. The last measured error count still belongs to the previous build.
