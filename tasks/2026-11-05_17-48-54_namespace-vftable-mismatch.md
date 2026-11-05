# Namespace and Vtable Qualification Mismatch

## Task Statement

Investigate why the materialized decompilation for `FUN_140001E90` uses `engine::Asset_1::Asset` for the constructor while its body refers to `engine::Asset::vftable`. Trace the generated names back to their source declarations and namespace collision handling, determine whether the pair is internally consistent or a renderer bug, and report the root cause with relevant source references. If the mismatch comes from a narrow, well-understood generation defect, correct it and validate the affected source generation and tests without expanding into decompiled function-body compilation.

The user attached a screenshot showing `FUN_140001E90.md`, section “Decompiled C”. The displayed signature is `engine::Asset* __thiscall engine::Asset_1::Asset(engine::Asset* this_, uint4 param_1)`, while the function body assigns `engine::Asset::vftable` to the object. Red arrows point at `Asset_1` in the constructor qualification and `Asset` in the vtable reference.

## Execution Timeline

- 2026-11-05 17:48:54 UTC: Started the investigation and created this report before inspecting implementation details.
- 2026-11-05 17:49–17:52 UTC: Traced the `Asset_1` suffix through namespace collision rendering and traced the vtable spelling through function-markup rewriting.
- 2026-11-05 17:52–17:54 UTC: Compared the generated function report, recovered type report, global-header rendering path, and existing regression expectations. Confirmed the two paths use different namespace handling.
- 2026-11-05 17:54 UTC: Finished the read-only diagnosis. No source or test changes were made.

## Implementation Details

The suffix is produced by `TypeRendering::source_namespace_name` in [`type_rendering.cppm`](../services/source_materialization/src/type_rendering.cppm#L576). Its collision resolver checks whether each namespace component is already a type in its parent scope and adds `_1`, `_2`, and so on. The fixture contains a PDB type named `Asset` in namespace `engine`, shown in [`types/asset.md`](../tests/integration/reports/native-function-report-generation/types/asset.md#L79). Therefore the stored namespace path `engine::Asset` is emitted as `engine::Asset_1` when it is treated as a namespace.

The function artifact builder supplies that collision-aware namespace callback when rendering function names in [`backend_source_rpc.cppm`](../runtime/rpc/service/backend_source_rpc.cppm#L8885) and [`function_artifact_builder.cppm`](../runtime/rpc/service/function_artifact_builder.cppm#L1241). The report metadata retains the canonical namespace `engine::Asset`; the generated source spells its function in the collision-safe namespace `engine::Asset_1`.

The vtable takes a separate path. The raw decompiler spelling is MSVC's `engine::Asset::`vftable'`. [`source_text_rewriter.cppm`](../services/source_materialization/src/source_text_rewriter.cppm#L931) strips the quoted-name syntax by applying `source_qualified_name` without the runtime namespace-collision callback. The bounded path does the same at line 978, invoked by [`materialization_service.cppm`](../services/source_materialization/src/materialization_service.cppm#L152). As a result, that reference remains `engine::Asset::vftable`. In contrast, generated global declarations use the collision-aware callback in [`text_builder.cppm`](../services/source_materialization/src/text_builder.cppm#L1222). If the corresponding `vftable` is emitted as a generated global with namespace `engine::Asset`, its declaration is placed under `engine::Asset_1`, so the raw body reference will not name that declaration.

The generated report [`FUN_140001E90.md`](../tests/integration/reports/native-function-report-generation/FUN_140001E90.md#L90) confirms both spellings. Existing tests currently encode the legacy vtable spelling in [`generated_function_artifact_tests.cppm`](../runtime/rpc/tests/unit/generated_function_artifact_tests.cppm#L1034) and [`backend_service_report_tests.cppm`](../runtime/rpc/tests/integration/backend_service_report_tests.cppm#L339); they do not assert that the reference matches its generated global declaration.

This is a namespace-rendering inconsistency, not evidence that the recovered canonical namespace itself changed. The common cause is that collision resolution was applied to function/global declarations but omitted from the sanitizer for raw scoped MSVC names. The read-only investigation did not modify function bodies; aligning that body reference is follow-up work for the separately deferred function-body materialization stage.

## Problems and Resolutions

The repository does not retain the generated `globals/default.h` corresponding to this checked-in report, so the precise emitted declaration for this fixture could not be inspected directly. The declaration path in the renderer confirms that globals with this namespace are collision-rendered; the conclusion that this specific reference is unresolved is therefore conditional on the vtable being present in that generated global set. The report's function body alone does not include the global declaration.

One inspection command also attempted to read `function_artifact_builder.cppm` from the parent `runtime/rpc/service` directory; the module is under `runtime/rpc/service/source`. The path was corrected immediately, with no workspace changes from the failed read.

## Validation

- Read-only inspection of `FUN_140001E90.md` and the `Asset` type report confirmed the canonical metadata namespace and generated spellings.
- Read-only source tracing covered namespace collision rendering, function-name rendering, raw scoped-MSVC-name sanitization, and generated global declaration rendering.
- No build or tests were run: this task was a root-cause investigation, and the identified mismatch is in decompiled function-body text, which the user previously deferred as a separate stage.
- No code/test/report artifacts other than this execution report were changed for this investigation.

## Performance and Process Reflection

Total wall-clock time was approximately 5 minutes 35 seconds (17:48:54–17:54:29 UTC). Nearly all time was spent reading and cross-checking source/report files; editing time was limited to this report. Each PowerShell source lookup completed in under about 1.2 seconds. No build or test command was run, so there were no build/test durations or retries. The first inspection command contained one incorrect source path and failed quickly; correcting it took one additional lookup. No parallel agents or worktrees were used. For a similar diagnosis, searching from the symbol's materialized report into both declaration and reference render paths up front would reduce repeated file reads.

## Final Outcome

Root cause identified: namespace collision rendering changes a stored `engine::Asset` namespace component to `engine::Asset_1`, while the raw scoped-MSVC vtable sanitizer only removes backtick quoting and preserves `engine::Asset`. Existing tests assert the latter spelling but do not check it against the generated global declaration. No implementation changes were made because the mismatch is in function-body materialization, an explicitly deferred stage. Follow-up for that stage is to resolve raw scoped global references through the same collision-aware symbol/namespace mapping used to emit their declarations, then add a regression check that compares the reference and declaration spellings.
