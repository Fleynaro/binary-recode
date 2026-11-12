# Task Statement

Inspect the code paths behind the two source-file labels shown in the attached Entity Dependents screenshot: “Type file” and “Generated file.” Determine whether these represent separate file kinds in backend/domain logic or only different frontend presentation. The intended model is one source-file type that can contain entities of any kind, including functions, globals, and types. Identify relevant code and recommend what should be unified, but do not modify code or documentation.

The screenshot shows `types/` paths labeled “Type file” and `classes/`/`functions/` paths labeled “Generated file.”

## Execution Timeline

- 2026-11-11: Created report and searched backend and frontend for labels, file identity models, persistence, and dependency UI.

## Implementation Details

- No implementation changes. Findings: the split is both a frontend label and a backend/domain/persistence distinction. The UI maps source identity kinds to labels in `DependentFunctionsViewer.tsx` (around lines 829–835). The backend identity model has `SourceFileIdentityKind::{generated_layout,data_type_binding,global_shard,function_layout}` in `core/domain/source_materialization.cppm`; `runtime/decompilation_index/dependency_index.cppm` indexes/serializes these kinds for dependency results. SQLite also maintains separate `data_type_files` and generated-source tables (`runtime/storage/sqlite_entity_query.cppm`, generated-source projection methods in `runtime/projections/software_model_projection.cppm`).
- Nearby integration evidence: `runtime/rpc/service/source/tree.cppm` explicitly processes type files separately, but detects non-type members on generated layouts; `runtime/rpc/backend_source_rpc_file_operations.cppm` and `runtime/rpc/service/types.cppm` retain type-file-specific operations. The generic source-file APIs coexist with this separate type binding subsystem. Thus this is not just cosmetic; there is historical/specialized type-file identity and ownership still present.
- The general generated file model (`core/domain/generated_source.cppm`) uses `GeneratedSourceFileKind` for header vs implementation, which is a physical file extension/role distinction and should not be confused with semantic entity categories. User request implies one physical file identity/record, while functions/globals/types are memberships.
- Frontend labels specifically: [DependentFunctionsViewer.tsx](../re-vscode/webview/src/components/DependentFunctionsViewer.tsx#L829). Need unify this UI to a neutral “Source file” label or omit kind.

## Problems and Resolutions

- An initial search used an incorrect frontend directory relative to the backend checkout; corrected to `C:\RE\re-vscode`.

## Validation

- Read-only ripgrep code searches; no tests run or files modified.

## Performance and Process Reflection

- Approximate duration: under 2 minutes. Investigation used several targeted searches; the first broad search produced excessive output, then narrower searches located the relevant UI and model symbols. No builds/tests were needed for an investigation-only task.

## Final Outcome

- Investigation complete. Main distinction appears in UI plus domain identity and SQLite ownership/projection, not only presentation. No changes made as requested. A follow-up implementation would need to unify type bindings with the common source-file identity and membership model while preserving header/implementation as physical file roles.
