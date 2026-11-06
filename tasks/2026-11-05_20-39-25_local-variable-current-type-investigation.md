# Local Variable Current Type Investigation

## Task Statement

Investigate why the Change Type menu reports a local variable's current type as unavailable before the user assigns a type, even though generated C++ already prints a type. Determine how the extension resolves the current type, why assignment makes it appear afterward, and whether an existing symbol is incorrectly required. The user explicitly requested investigation only; do not fix or otherwise change product code yet.

The user attached a screenshot of the VS Code Change Type menu for `uVar3`. The menu reads "Current type unavailable" and "The source mapping has no current type identity." The visible generated function is `fixture_entry`; it declares `uint uVar3;` and then uses and assigns that variable.

## Execution Timeline

- 2026-11-05 20:39:25 UTC - Began a read-only investigation and confirmed the backend/frontend checkouts.
- About 20:43 UTC - Reproduced the same `fixture_entry` state through the live real-migration RPC backend.
- About 20:44-20:49 UTC - Compared `function/get`, `highPcode/get`, `source/map`, and `source/resolveSymbol`; inspected the local-type mutation path and correlated RPC spans.
- About 20:53 UTC - Completed the diagnosis and this report. Total wall-clock duration was approximately 14 minutes.

## Implementation Details

No product code was changed by this investigation. Only this required task report was created. The initial source checkouts were clean; by the final status check, eight product files had become modified while this read-only investigation was in progress. Their origin is not established, and they were left untouched.

The frontend resolver first reads `typeId` or `definitionTypeId` from the cursor mapping. For a local without either, it calls `function/get` and searches `metadata.locals` for an exact ID match. If no matching local exists, it falls back to the mapping, which produces the screenshot's unavailable state when the mapping also lacks a type ID. See [nativeTypePickerCurrentType.ts](../../re-vscode/extension/src/nativeTypePickerCurrentType.ts#L123) and the exact local lookup at line 159. The command passes the active generated function ID into this resolver from [extension.ts](../../re-vscode/extension/src/extension.ts#L4118).

The backend's `function/get` metadata builds `locals` only by iterating `function.variables` in the project function snapshot. It does not enumerate native decompiler-recovered locals. See [backend_service.cppm](../runtime/rpc/backend_service.cppm#L1547), especially line 1618.

The generated function artifact separately has native recovered local descriptions. It uses `result->recovered_variables` to populate High-Pcode local metadata, including type and stable local ID, in [function_artifact_builder.cppm](../runtime/rpc/service/source/function_artifact_builder.cppm#L899) and line 969. But the source-map candidates acquire `type_id` only from an explicit local override or a matching `function.variables` entry (lines 1947-1960); the materialized source-map entry contains `typeId` only when the candidate has one (lines 1988-1989). This is the propagation gap.

The live migration project reproduced the screenshot exactly for `FUN_140001C30` (`fixture_entry`):

- `source/resolveSymbol` at `uVar3` returned entity type `local`, name `uVar3`, and ID `FUN_140001C30.local.35.mapped.register.24.4.ram.5368716451.`.
- The declaration's `source/map` entry had `editTarget: type` but no `typeId`.
- `function/get` listed only `lol` and `pol`; both had empty type IDs, and it did not list `uVar3`.
- `highPcode/get` returned eight recovered local variables and included `uVar3` under the exact same ID with `typeId: "uint"` and `displayType: "uint"`.
- `type/get` with `typeId: "uint"` returned `Unknown data type: uint`. So the recovered spelling is useful evidence of the current declaration but is not itself a canonical, resolvable project type identity.

This explains the observed before/after behavior. Before assignment, the decompiler knows the local and its type, but the selected source-map record omits the type identity and `function/get` cannot supply this unpersisted local. `source/setSymbolType` persists a `VariableDescription`, refreshes the function snapshot, and invalidates that function's generated artifact; after that, `function/get` can expose the local record. The persistence/refresh sequence is in [mutations.cppm](../runtime/rpc/service/source/mutations.cppm#L367).

The most direct future fix point is the backend local source-map/artifact path: carry the recovered local's type to the source-map entry and canonicalize its emitted spelling to a project type ID. The picker should not fetch the full `highPcode/get` graph merely to resolve one local. In the observed fixture that one-function full graph contained 236 operations, returned 226,718 bytes, and took 50.9 ms server-side. A bounded selected-local lookup or enriching the already-built source map avoids that response cost. No such fix was made in this task.

## Problems and Resolutions

- The previously referenced `C:\RE\wt\fast-type-search\re` path does not exist in the current environment. Repository/worktree inspection showed `C:\RE\re` as the active backend checkout and `C:\RE\re-vscode` as the paired frontend; investigation continued read-only in those checkouts.
- A first `rpc-agent call` passed a JSON string through Windows command quoting and failed with `Invalid JSON primitive: FUN_140001C30`. The documented `call-base64` form succeeded.
- `rpc-agent.bat help` is not a supported command; the script printed its supported command list. This did not affect the investigation.
- Some exploratory `rg` calls used shell glob/quote forms PowerShell does not accept. They were narrowed to explicit repository paths and exact patterns.
- The first full `highPcode/get` output was clipped by the tool because it was large. The same one-function request was repeated once with PowerShell filtering to print only `localVariables`; no response file or other temporary artifact was created.
- A Loki query for the `function/get` operation ID returned no matching log lines in the available hour. Tempo spans for the exact `function/get` and `highPcode/get` trace IDs were available and provided handler timing and query evidence. The broader Loki stream had 14,888 entries, but none matched that read operation ID.
- A `search/global` probe without `requestId` was rejected; a later probe asking for a page limit of 100 was rejected because this endpoint caps the page at 30. These catalog probes were not needed to identify the propagation gap. The definitive canonical-ID check was `type/get("uint")`, which explicitly returned unknown type.
- Product files appeared modified between the initial and final status checks: seven backend files (`backend_source_rpc.cppm`, `function_artifact_builder.cppm`, four integration-test modules, and one unit-test module) plus `extension/src/generatedSource.ts` in the frontend checkout. None was written by this investigation; their origin is unverified and they were preserved.

## Validation

No build or tests were run because the user requested investigation only and no product code changed.

Read-only live-backend checks:

- `runtime\rpc\rpc-agent.bat discover` identified one live backend for `C:\RE\re`.
- `runtime\rpc\rpc-agent.bat call <instance> project/status '{}'` confirmed the active project was ready and was the real migration fixture `test_analyzers_integration.exe`.
- `function/get` for `FUN_140001C30` showed two snapshot locals (`lol`, `pol`) with empty `typeId` values and no `uVar3` record.
- `highPcode/get` for the same function showed eight recovered locals, including `uVar3` with the exact source-map ID and raw type spelling `uint`.
- `source/map` for that function showed the `uVar3` type range with `editTarget: type` and no `typeId`; `source/resolveSymbol` on the name returned the same local ID.
- `type/get` for `uint` failed with JSON-RPC `-32602`, `Unknown data type: uint`.
- Tempo trace `ed731a6d01f8d7352184f75a8134514d` showed `function/get` completed in 4.296 ms total server time. Trace `33eff1be66f7862fde855023eff9e2ec` showed `highPcode/get` took 50.907 ms server-side and returned a 226,718-byte HTTP body; it contained 236 High-Pcode operations and eight local variables.
- Loki query for operation `op_dd48e18c98d7416598a68a713f29265f` returned zero matching log lines; Tempo remained the source of correlated timing evidence.
- Initial `git status --short --branch` showed no modified product source files in either checkout. The last status check showed the eight modified paths listed above: `runtime/rpc/service/backend_source_rpc.cppm`, `runtime/rpc/service/source/function_artifact_builder.cppm`, `runtime/rpc/tests/integration/backend_service_integration_tests.cppm`, `runtime/rpc/tests/integration/backend_service_query_tests.cppm`, `runtime/rpc/tests/integration/backend_service_source_map_tests.cppm`, `runtime/rpc/tests/integration/backend_service_source_mutation_tests.cppm`, `runtime/rpc/tests/unit/generated_function_artifact_tests.cppm`, and `extension/src/generatedSource.ts`. The investigation issued no source-edit command, so they are external/unattributed concurrent workspace changes. The only file this task created is this report.

## Performance and Process Reflection

- Total elapsed wall-clock time: approximately 14 minutes, from 20:39:25 to about 20:53 UTC.
- Product-code editing: 0 minutes. Report creation and final update: about 2 minutes, estimated. Investigation and cross-checking source/RPC evidence: about 12 minutes. Build/test wait: 0 minutes. Tool waiting was under 30 seconds in total, estimated from the short synchronous command completions.
- No build or test commands were run. A focused code-path inspection plus one live function-level RPC comparison was sufficient; running the migration launcher or project-wide tests would not have added evidence for this data-flow failure.
- The full `highPcode/get` request was repeated once to filter its response after the first output was clipped. Each request was scoped to one function, and the traced full response completed in about 51 ms server-side. Filtering the first response before printing would have avoided one repeated request and reduced tool output.
- A stale worktree path, unsupported `help` subcommand, Windows JSON quoting, and PowerShell glob/quote syntax caused brief retries. Eight product paths became modified during the task, but no source-edit command was issued and their origin could not be attributed; they were preserved. No parallel-agent conflicts occurred. No large files, builds, or temporary files were created.
- For a similar issue, start with the exact cursor mapping and owning-entity GET, then compare the backend's already-recovered native local record before considering a broader graph endpoint.

## Final Outcome

The issue is diagnosed: the picker requires a current type identity, but the source map drops the native local's recovered type and `function/get` only reports variables in the project snapshot. Assigning a type persists the local into that snapshot, which is why it then appears. The live decompiler has a type spelling for `uVar3`, but its value `uint` is not a resolvable project type ID, so a future implementation must also resolve it to a canonical type identity.

No fix was made, as requested. The exact propagation points and a bounded direction for a later fix are recorded above. Remaining uncertainty: the appropriate canonical type ID for the recovered spelling `uint` must be established per active project/type catalog before implementation. Eight product files were modified in the shared checkouts during this task by an unknown source; this investigation left them unchanged.
