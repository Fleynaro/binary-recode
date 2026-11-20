# Critical compileability review fixes

## Task Statement

Address the critical findings in the [compileability generalization review](2026-11-19_21-30-09_compileability-generalization-review.md) together. Add important regression tests and verify a fresh migration and complete artifact compilation.

## Execution Timeline

- 2026-11-20 12:21 UTC. Read the review and started comparing its findings against current HEAD.
- Compared the native printer with the local Ghidra C printer and inspected module and dependency boundaries. Applied the printer, materializer, and target changes before the first migration run.
- The first migration regenerated the full fixture. Its compiler output exposed a newly introduced argument ordering error in the pending expression stack and invalid parentheses around enum names. Addressed both before the second profile rebuild.
- 12:41–12:43 UTC. Regenerated every eligible function in a fresh migration project and started the full MSVC build. Validated the strict target separately with an explicit entry point and two negative builds.
- 12:44–12:46 UTC. The broad decompiler run exposed a stale expectation for the inferred call marker and two tail-flow failures. Updated the opaque-call regression assertion and started a baseline reproduction of the tail-flow failures.
- 12:48–12:51 UTC. Confirmed both tail-flow failures with the original printer from `HEAD`, restored the modified printer, and passed the focused Low-Pcode run. The complete migration artifact build finished with zero errors. A strict-target probe additionally confirmed that a too-small alignment specifier is a compilation error.

## Implementation Details

- [Native printer](../services/decompiler/src/interface_runtime.cppm). Shares emission of required pointer conversions for ordinary values and call outputs, keeps array source types before decay, preserves fixed-parameter null types, and qualifies square roots and enumerators using the P-Code opcode or native type.
- [Source publication](../services/source_materialization/src/materialization_service.cppm). Removes unconditional rules for fixture enum names, `sqrt`, and `wcsncmp`. Uses bounded recovered types to locate the owner of a member used in a scoped-enum assignment or a potential byte slice.
- [Source rewrites](../services/source_materialization/src/source_text_rewriter.cppm). Avoids arity guesses for template-like argument syntax, preserves case for ordinary C++ identifiers, matches qualified callees, and preserves the complete type when adding a hidden return buffer to simple declarators. Existing unknown or mismatched call adapters are marked as compile-only. Does not substitute cdecl for vectorcall.
- [CMake targets](../sdk/patch/recode_materialized_sources.cmake). Keeps the full source and header compile check. An opt-in runnable target requires an explicit entry translation unit and rejects inferred call ABI adapters, unsupported SLEIGH operations, and byte storage with unresolved member layout. It uses strict linkage and enables errors for invalid alignment specifiers, uninitialized locals, and missing returns.
- The type walk stays within the selected function's existing bounded descriptor closure. A member path can traverse at most 32 selectors and alias resolution is bounded to 32 links. No global per-project index or new persistent cache is needed.

| Critical finding | Coverage in this change |
| --- | --- |
| Pointer cast emitters | Fixed the conflicting forms for unrelated pointer results and ordinary expressions. The C++ conversion selector still passes a target type through some paths. |
| Qualifiers and base adjustment | Incomplete. The canonical importer and native descriptors still need per-layer qualifiers and evidence that a conversion adjusts to a base subobject. |
| Typed null | Fixed fixed-prototype call arguments and preserved argument ordering by using the pending expression queue. |
| Inferred call ABI | Fixed the tested case and namespace matches, template argument ambiguity, and vectorcall downgrade. The strict target rejects marked compile-only adapters. A durable typed call-site model remains incomplete. |
| Hidden return | Fixed declarator lookup and full return spelling, including template return types and void parameter lists. Per-call hidden-storage detection and receiver order still need explicit recovered roles. |
| Fixture names | Removed unconditional enum, math and wide-string call rewrites and replaced the locale rule with typed field resolution. Narrowed the two host declaration suppressions and exception rewrite to global scope. Explicit SDK binding provenance remains incomplete. |
| Storage and byte slices | Unified slice reads and writes and preserved declared members when receiver type is known. The strict target rejects unresolved by-value field layouts. |
| Runnable build | Added a separate target with an explicit entry, strict linkage and compile-time rejection of known compile-only constructs. A small runtime probe verified byte-level behavior. Full program equivalence and initialization remain outside the proven result. |

## Problems and Resolutions

- The initial C++ printer pushed cast operators and atoms directly into the output stack during reverse-order argument traversal. That forced previously queued operands to emit early. The typed null and indirect call marker now emit when the relevant queued operand is consumed.
- The initial enum implementation reused the cast type printer, which introduced parentheses. The revised output emits the qualified enum constant as one atom, taken from the native enum and its exact member.
- The broad decompiler suite reported failures in `PreservesExactChildCallAcrossTailStubs` and `AppliesSmallIndirectTailOverrideToRecoveredChildFunction`. Both reproduced with the checked-in printer. The opaque-pointer call test initially expected the previous expression spelling and was updated to check that the call retains its cast and carries the new strict-mode guard.
- Qualifier facts lost by the CodeView importer and class/base adjustment intent remain absent from the native type graph. Rendering changes cannot reconstruct those inputs. Canonical host CRT binding and a durable ABI role record for every call remain incomplete.

## Validation

- `pnpm run dev:extension:migration` was run twice. The first full artifact build reached C++, then failed with 212 diagnostics. The second profile reported 356 indexed eligible functions. RPC task `decompile_all_functions` completed 355 scheduled decompilation jobs with no failed or pending work. The generated tree contained 356 function `.cpp` files.
- `recode/build/build_materialized_sources.bat` ran in `all` mode with zero path exclusions. It selected 356 `.cpp` files and 953 `.h` files. MSVC compiled and linked with exit code 0 and zero compiler or linker errors, producing `recode/build/bin/ReCodeMaterializedSources.exe` (37,888 bytes). The log contains 39 C4700, one C4715, and six linker warnings, including duplicate CRT symbols and the compile-validation target's `/FORCE` warning. Local log: `%TEMP%/recode-critical-review-artifacts-second.log`.
- `build.bat source_materialization --test` passed the complete registered source materialization executable. `build.bat decompiler --test --snapshot-mode=verify --gtest_filter=DecompilerLowPcode.*` passed all six selected CTest entries, with the requested Low-Pcode cases in `decompiler_tests`.
- `ctest --test-dir build -R '^decompiler_tests$' --timeout 125 --output-on-failure` initially passed 416 of 419 GoogleTest cases. It reported the two existing tail-flow failures and the changed opaque-call assertion. The baseline check temporarily restored the printer from `HEAD` and reproduced both tail-flow failures. The baseline wrapper used the wrong filter spelling and also ran cases that intentionally require the new printer. The modified printer was restored before the focused recheck. The final broad run passed 417 of 419 cases in 22.64 seconds, with the same two tail-flow failures.
- `cmake --build <probe-config> --config Release --target ReCodeRunnableSources` built a small fixture with an explicit entry and generated builtins. It wrote one byte and verified the neighboring bytes and separate word at runtime. Negative builds verified C2280 for an inferred call target, C2338 for an unsupported SLEIGH operation, and C4359 for an insufficient alignment specifier. The alignment probe's first attempt reused its previous negative SLEIGH source and was rerun after restoring the positive source. Local logs: `%TEMP%/recode-critical-review-strict*.log`.

## Performance and Process Reflection

- About 30 minutes elapsed. Investigation and initial implementation took approximately 9 minutes before the first launch. The remainder covered two migrations, corrections from the first compiler pass, baseline isolation, and overlapping validation. Timing estimates use the UTC report start and local log timestamps.
- Two profile launches took approximately 255 and 147 seconds. Two full artifact commands took 27 seconds for the failed first build and 358 seconds for the successful second build. Artifact compilation ran concurrently with focused or diagnostic test checks where possible. Available disk space remained above 32 GB around the full build.
- The first focused native build/test took approximately 60 seconds. The second focused plus complete materialization checks took 87 seconds, including a 0.10-second CTest run for materialization. The first broad decompiler run took 23.5 seconds. The original-printer isolation took 108 seconds including rebuild, with 23 seconds in CTest. The final Low-Pcode run took 89 seconds including rebuild, with 6.57 seconds in CTest. Strict-target builds and probes took approximately 11 seconds across the initial and follow-up checks.
- The first `ctest` command for the final broad check was misquoted through `cmd.exe` and selected zero tests. It was immediately rerun directly. No sub-agents or extra worktrees were used. A full backend-wide run and report regeneration were outside this verification pass. A focused compile of decompiler-generated typed call and enum fixtures before starting the first migration would have caught both initial printer regressions earlier.

## Final Outcome

- The freshly migrated project's 1,309 selected function and header artifacts compile and link successfully. This validation artifact still has compiler and linker warnings and is intended for compile checking. The separate strict target passed a small runtime probe and rejected three invalid examples.
- Added eight focused regression tests and updated assertions affected by the new call guard. The remaining failures in the broad decompiler suite were reproduced with the original printer.
- The review is partially resolved. Full per-layer qualifiers and verified base adjustments, explicit call and return-storage roles through publication, complete host SDK symbol ownership, and treatment of arbitrary unresolved typed storage require additional work. The implemented strict gate surfaces several such limitations without asserting behavior equivalence for the migration fixture.
