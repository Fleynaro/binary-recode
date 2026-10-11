# Symbol Rename RPC Failure

## Task Statement

Investigate why symbol rename requests began failing after the local-variable type and cast changes. The user reports that no symbol can be renamed and supplied four operation IDs: `op_23274109-b313-48ba-9f80-15a275d1b0bf`, `op_31ede55f-bb66-4d50-9797-0daeb1d0b107`, `op_9ff3924a-cf20-44cf-b163-1ee64087545d`, and `op_32882c2d-f484-420a-9d10-248285b88426`. Correlate those operations with runtime logs and traces, identify and fix the failure, and add focused regression coverage. Keep validation scoped; do not run the full end-to-end suite.

## Execution Timeline

- 2026-10-11 22:04:02 UTC — Started correlating the four operation IDs with Grafana Loki and Tempo.
- Trace mapping: `op_23274109-b313-48ba-9f80-15a275d1b0bf` -> `94207af8f53d6b7a7e0593c29837a5e9`; `op_31ede55f-bb66-4d50-9797-0daeb1d0b107` -> `85b05204b508022c6331966710fbc4bd`; `op_9ff3924a-cf20-44cf-b163-1ee64087545d` -> `6a34a0477c2239d09b3dff1c068951d2`; `op_32882c2d-f484-420a-9d10-248285b88426` -> `3223e9907156cf10b8032b091b68fe56`. The first three were `source/setSymbolType`; the last was `source/renameSymbol`.
- Investigation — All four operations failed while a source mutation regenerated the generated source tree. The shared failure stage was `project.decompile.batch` / `global_header`; the trace attributes did not include the underlying C++ exception text.
- Investigation — Traced local type override identity reconstruction and native decompilation inputs. Found that widened mapped storage could match a different stack local when first-use scope was ignored, while local type locking could also change an inferred function ABI on a subsequent decompilation.
- Implementation — Added current-symbol re-keying and first-use-aware storage matching, preserved the inferred ABI before a local type lock, and added RPC plus builder regression coverage.
- Validation — Rebuilt the focused RPC test target and iterated only the two relevant GoogleTest cases. A test sequencing issue and an incorrect initial fixture expectation were corrected before the final passing run.
- 2026-10-11 22:32:30 UTC — Final code diff review and whitespace check passed; total elapsed time from task start was approximately 28 minutes 28 seconds at this checkpoint.
- 2026-10-11 22:33:46 UTC — Finalized the report and confirmed all required sections, relative source links, and whitespace checks.

## Implementation Details

- [`runtime/rpc/service/source/function_artifact_builder.cppm`](../runtime/rpc/service/source/function_artifact_builder.cppm) now reconstructs effective local type overrides from current native symbols. Mapped storage matches also require the binding's `first_use_address` to equal the varnode's first-use address when available. For legacy bindings without that scope, only an exact storage base can recover the identity. This prevents a widened struct override from claiming an overlapping stack slot reused by another local. Re-keying avoids retaining stale symbol IDs after a native `HighSymbol` changes size.
- [`runtime/rpc/service/source/mutations.cppm`](../runtime/rpc/service/source/mutations.cppm) captures the current generated function signature before applying the first local type lock when the project has no canonical signature. This signature snapshot protects the visible ABI while the local override is applied and records whether it was preserved as a bounded telemetry attribute.
- [`runtime/rpc/backend_service.cppm`](../runtime/rpc/backend_service.cppm), [`runtime/project/project_session.cppm`](../runtime/project/project_session.cppm), and [`runtime/api/project_facade.cppm`](../runtime/api/project_facade.cppm) carry the saved signature into native decompilation. A later explicit project signature takes precedence. When the saved inferred signature is used to render source, current parameter rename overlays are applied to its parameter names. The session state is cleared with the rest of source overrides.
- [`runtime/rpc/tests/backend_service_integration_tests.cppm`](../runtime/rpc/tests/backend_service_integration_tests.cppm) extends `GeneratedLocalSymbolRenameAndTypeAssignmentUsesStableIdentity` to assign a local `uint64_t` type, rename a parameter afterward through `source/renameSymbol`, and verify source regeneration succeeds. It checks that the pre-lock inferred ABI is retained, then applies the fixture's explicit `int4` return prototype and checks that generated C contains the narrowing cast. The original prototype is restored at the end.
- The same test module adds `MappedLocalTypeOverrideRespectsFirstUseScope`, a synthetic generated-artifact case with two overlapping stack locals and different first-use addresses. It asserts that the selected local becomes `Ped` while the neighboring `other` remains `int4`.

## Problems and Resolutions

- The supplied RPC traces showed the same broad failure for three `source/setSymbolType` operations and one `source/renameSymbol` operation. Each source mutation rebuilt generated artifacts; the batch failed at `global_header` before the new source tree was published, so even a rename unrelated to the typed local could fail. The traces identified the affected function as `engine::Vehicle::update` and showed a scope-bound local type binding, but did not export the raw exception. Source inspection and focused regressions isolated unsafe storage-range matching and stale override identities in the artifact builder. Matching by first-use scope and re-keying from current native symbols resolves the identity collision; the RPC regression confirms a subsequent rename can complete.
- The focused RPC test also showed that applying a local type could change the native decompiler's inferred return type on the next source rebuild. The fixture initially emitted `undefined8`, so an early expectation of `int4` was invalid for that fixture. The test now asserts the original inferred signature is preserved and then explicitly sets `int4` to exercise the user's narrowing-cast scenario. The implementation passes the preserved signature to native decompilation only while there is no canonical project signature, allowing later explicit prototypes to win.
- `function/prototype/set` intentionally reconciles parameter spelling from the new prototype, which reset a parameter rename performed earlier in the test. The test now renames the parameter again after setting the prototype so each assertion checks the current canonical declaration.
- CMake/Ninja emitted non-fatal module dependency location disagreements for `analyzer_pdb_universal` and `analyzer_demangler_microsoft` during incremental RPC builds. The build continued and the focused tests passed; no clean rebuild was run because the warning did not block this target.
- A temporary diagnostic source print was used to establish the fixture's baseline inferred prototype and then removed. No temporary diagnostic output remains in the source.

## Validation

- Passed focused build and selected tests with:

  ```powershell
  .\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.GeneratedLocalSymbolRenameAndTypeAssignmentUsesStableIdentity:GeneratedFunctionArtifactBuilderTests.MappedLocalTypeOverrideRespectsFirstUseScope
  ```

  Final run exited successfully. The selected RPC integration case passed, as did the mapped-storage scope case; the RPC build mode's three registered CTest entries reported 100% passing. The runtime RPC CTest entry took 9.62 seconds in the final run. No full E2E suite was run.
- The focused build/test command was run seven times during iteration. Earlier runs exposed an incorrect cast expectation for the fixture's original `undefined8` ABI and a test ordering issue where setting the prototype reset a previous rename. Both were corrected; the final run passed.
- `git diff --check` passed after implementation review.
- `rg -n "Pre-type|std::clog|local_type_signature_overrides|MappedLocalTypeOverrideRespectsFirstUseScope|GeneratedLocalSymbolRenameAndTypeAssignmentUsesStableIdentity" runtime` confirmed the temporary diagnostic print was absent and the intended implementation and regression cases were present.
- No live `rpc-agent` request was made. The four supplied operations already had correlated Loki/Tempo traces, and no active backend with verified TRACE startup configuration was available for a safe live reproduction.

## Performance and Process Reflection

- Total elapsed wall time was approximately 29 minutes 44 seconds through final report validation at 2026-10-11 22:33:46 UTC.
- Investigation and trace/source analysis took an estimated 10 minutes; implementation and test edits took an estimated 6 minutes; final review and report work took an estimated 3 minutes. Approximately 10 minutes 15 seconds were spent in the seven synchronous focused build/test invocations, including build and test wait time. These phase estimates are rounded and sum to the measured overall duration within roughly one minute.
- Focused build/test command durations, measured approximately from command-runner wall time: 94 seconds (failed cast assertion), 112 seconds (failed cast assertion), 53.5 seconds (baseline diagnosis; stale assertion still failed), 52.1 seconds (passed), 119.5 seconds (passed after adding the builder regression), 92 seconds (failed because prototype setting reset the earlier rename), and 92 seconds (final pass). Each invocation included an incremental native build; the integration binary took about 7.4–9.6 seconds to execute when that timing was separately reported.
- The command was repeated because each iteration changed behavior or a test expectation, not for broad validation. Adding a direct builder-module import caused CMake to regenerate and rebuild a wider portion of the RPC module graph once. No full project build, full E2E run, formatting, or static-analysis command was run.
- One non-fatal CMake module-location warning recurred during those builds. No separate setup retry or parallel-worktree conflict occurred; no agents were used.
- A similar investigation would be faster with the exception text attached to the `global_header` failure span and a narrower test-target dependency graph for tests importing builder modules directly.

## Final Outcome

The four RPC failures were traced to generated-source rebuilds after source mutations. Local type override resolution now protects first-use identity and re-keys overrides against current native symbols; local type locking also retains the inferred function ABI until an explicit prototype is supplied. Focused RPC and synthetic overlapping-stack regressions pass, including renaming a parameter after a local type assignment and checking the explicit `int4` return cast. The full E2E suite was intentionally not run. The remaining diagnostic limitation is that the original Grafana traces reported the failing stage but did not include the underlying exception text.
