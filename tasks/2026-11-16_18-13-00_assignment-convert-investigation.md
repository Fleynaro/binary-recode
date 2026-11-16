# Investigate Materialized Assignment Conversion Wrappers

## Task Statement

Investigate why generated C++ wraps assignments in `recode_materialized_assignment_detail::convert`, identify the original motivation and current implementation path, explain why it appears on ordinary assignments, and report findings before making any change.

## Execution Timeline

- 2026-11-16 18:13 UTC: Started tracing the generated wrapper from the materialization pipeline to its source rewriter and original implementation commit.
- 18:14 UTC: Located the implementation, unconditional materialization call site, helper emitted into built-ins, and the regression test that defines the intended C-only conversion examples.
- 18:15 UTC: Compared the wrapper's actual target-selection logic with the screenshot's ordinary same-type assignments.

## Implementation Details

Investigation only; no source changes were made.

- `rewrite_c_assignment_conversions` is in `services/source_materialization/src/source_text_rewriter.cppm`. It scans every simple standalone `=` statement, parses the left side as a text expression, takes the complete right-side expression through `;`, then rewrites the RHS as `recode_materialized_assignment_detail::convert<remove_reference_t<decltype(lhs)>>(rhs)`. It does not inspect or compare the source and target types.
- `services/source_materialization/src/materialization_service.cppm` invokes this pass for every generated function definition. That is why wrappers appear throughout ordinary generated code, not only at conversions known to be illegal in C++.
- `services/source_materialization/src/text_builder.cppm` emits the large templated `convert` helper into the built-in header. It first uses `static_cast` for convertible operands; it also has fallback behavior for pointer/integer conversions and array expressions.
- The change was added in commit `eb00d1c9c` (“feat(source-materialization): improve generated artifact compileability”). The nearby test `AdaptsStandaloneCStylePointerAssignmentsForCpp` specifically uses `void_t* -> int1*` and pointer-to-`ulong64` as cases that the C++ compiler rejects without an explicit conversion.

## Problems and Resolutions

- The motivating cases are real C/C++ compatibility issues, but the chosen text rewrite is broader than those cases: it has no type information and therefore wraps all simple assignments as a conservative workaround. Same-type assignments and ordinary arithmetic results are wrapped too. The helper is also a large general conversion mechanism, so this approach obscures the recovered C and makes it harder to see which conversions were actually necessary.
- This confirms the user's concern. It is an overbroad compileability workaround rather than a precise fix. No cleanup was applied because the user asked to understand the rationale first.

## Validation

- Read the implementation and call site in `source_text_rewriter.cppm` and `materialization_service.cppm`.
- Read the generated helper in `text_builder.cppm` and the focused test in `source_text_rewriter_tests.cppm`.
- Inspected commit metadata and diff for `eb00d1c9c`.
- No build or tests were run; this was a read-only investigation.

## Performance and Process Reflection

- Investigation took about 2 minutes wall-clock (18:13–18:15 UTC). Most time was spent tracing the source rewrite, helper emission, tests, and commit history. No build was needed because the request was to explain behavior before changing code.
- A future implementation should use typed decompiler/source metadata to identify only C-to-C++-invalid assignments, or introduce a narrowly scoped cast during source generation where the actual type mismatch is known. Repeating an untyped text rewrite over every statement would keep the same readability problem.

## Final Outcome

The wrapper exists because an earlier compileability change tried to adapt C assignments that C++ rejects, especially pointer-to-pointer and pointer-to-integer assignments. It appears everywhere because the implementation does not identify those mismatches; it wraps every simple assignment unconditionally. This explains the screenshot. The wrappers remain in generated code pending the user's next instruction on whether to replace the approach.
