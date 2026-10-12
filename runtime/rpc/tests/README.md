# Runtime RPC Tests

`BackendServiceIntegrationTest.NativeOperationIdentityUsesDurablePdbSelectedFunction` repeats a retained PDB-selected candidate after earlier source, project, and PDB RPC traffic. It compares the stable CFG/DFG proposition IDs, export fingerprint, and every paged DFG section, including complete value and operation rows. The adjacent core graph regression covers the distinction between live `iop` links and unreferenced native temporaries, and confirms provider traversal order cannot change durable identity.

The real function/decompiler facts case requests the typed `abiCallBoundaries` and `abiRegisterSlots` pages from its retained DFG, checks their counts against the serialized graph payload, verifies the exact Microsoft x64 profile and validates each call/entry slot row. Nonempty and legacy-empty call-boundary/profile encoding, exact raw-operation validation, positional GP/SIMD alternatives, and pre-clobber path precision are tested in [`../../../core/tests/high_pcode_graph_tests.cppm`](../../../core/tests/high_pcode_graph_tests.cppm).

CandidateGet reports counts of durable direct `CallTargetHypothesis.v1`, argument `AbiCallEndpointBindingHypothesis.v1`, and return `AbiCallReturnEndpointBindingHypothesis.v1` rows, plus incomplete graph-pair state; the real function/decompiler integration checks the counts against `hypothesis/dependencies` ownership paging from the DFG. Generic hypothesis payload and dependency endpoints expose each typed record. Endpoint rows require exact captured caller/callee DFGs and complete matching ABI evidence; publishing a target graph later revisits supported call-target dependents without forcing decompilation. The project regressions cover incomplete ABI evidence and exact argument/return endpoints. Return rows bind only the CALL output and callee RETURN operand selected by the complete ABI return slot; they do not model matched invocation context or return types. A zero count does not establish that a source parameter or return value is absent. Indirect/computed calls are not counted as resolved body relations.

These GoogleTest cases validate the real process adapter independently from
the VS Code extension. They cover standards-compliant JSON values,
`Content-Length` framing, response correlation, malformed input errors,
stdout/stderr separation, and an executable-level request exchange that
exercises PE loading and analyzer state through `recode-backend`. The process
input is redirected from a finite file so the server receives EOF and exits
deterministically. The real PE query tests also verify that `abort_path_three`
splits its conditional `JZ` into target and fallthrough blocks, reports both
edges, and maps each returned instruction to its owning block.

Recorded-trace RPC session coverage uses the checked-in `debugger_debuggee.run` under [`../../../services/debugger/win_ttd/tests/data`](../../../services/debugger/win_ttd/tests/data). Function-snapshot RPC coverage uses `test_analyzers_integration.run` paired with the expanded `test_analyzers_integration.exe` under [`../../../services/analyzers/tests/data`](../../../services/analyzers/tests/data); broad RPC, analyzer, project, and architecture checks use the compact `_core` image to avoid scanning static CRT implementation code. Each trace matches its recorded executable, and the RPC fixture selects the expanded image only for `SnapshotCreation*` cases. Regenerate the analyzer fixture trace with the project's TTD recorder when the paired PE changes. The additional snapshot case creates all selected fixture directories first, then submits its targets through one `traceTestSnapshot/create` batch so the costly TTD replay observes scalar and pointer-output Kernel32 imports, an external terminal tail call, statically linked `qsort`, nested control flow, direct helpers, two distinct callback destinations within one nested path, PDB-only virtual member targets, a global pointer-edge retarget, two fresh `LocalAlloc` objects linked and traversed through a final pointer edge, and an output-only callee global write that its caller never reloads. The separate per-invocation callback test exercises all recorded callback-table positions. The virtual-call assertion requires verified receiver and integer arguments; backend ABI candidates come from a sibling PDB only after its RSDS GUID and age match the PE. TTD-specific Step Over/Step Out behavior is validated directly in [`../../../services/debugger/win_ttd/tests/replay_contract_tests.cppm`](../../../services/debugger/win_ttd/tests/replay_contract_tests.cppm).

`BackendServiceIntegrationTest.SnapshotCreationSupportsDirectTailJmpAfterAnEarlyReturn` applies matching source-derived Windows x64 prototypes to `update_entity_pointer` and `update_entity` before replay, then verifies the direct tail JMP after the early-return block preserves both positional arguments, the transformed `tick + 1` value, the exact callee identity, and the four-byte `int` result. The prototype guard restores the original type and storage fields with valid parameter names so fixture-specific ABI evidence cannot leak into other tests or send a non-identifier back through the RPC validator.

`BackendServiceIntegrationTest.SnapshotCreationCapturesAdditionalAnalyzerFunctionExamples` supplies the compiled `update_entity(Entity&, int)` source ABI and verifies both relocated virtual slots, the observed pointer-width register plus exact `tick`, the ordered dynamic callees, the returned string-byte effect, the `engine_state` transition, the four-byte return, and per-position `argumentVerification` metadata. Every emitted callee position must have a validated ABI value; snapshots that cannot prove the indirect call's positional contract are rejected instead of replaying recorded effects unchecked.

[`trace_recording_tests.cppm`](trace_recording_tests.cppm) uses a controlled asynchronous recorder to verify coordinator-owned duration stops, user stops, idempotent stop races, provider startup failures, and shutdown while provider startup is blocked. The shutdown case waits for the coordinator to publish a rejected pre-start stop before releasing the provider, keeping its retry assertion deterministic under concurrent test load.

The tests are built by the `rpc` mode of [`../../../build.bat`](../../../build.bat).
The checked-in compact and expanded analyzer PEs and their paired PDB files are
link dependencies of the RPC test executable, so rebuilding either input
reruns the post-build copy and keeps both runtime fixtures fresh.
`BackendServiceIntegrationTest.PdbUniversalResolvesFixtureFunctionAndGlobalNames`
opens the fixture with the complete ready-mode profile and checks that PDB-only
function and global names resolve to their preferred-image addresses.

`BackendServiceIntegrationTest.GeneratedSourceMapsResolveFunctionsAndTypes` exercises non-blocking `source/tree` generation: the first response and a concurrent backend request must return within two seconds, the physical `recode/functions` directory exists immediately, and a lightweight status endpoint tracks the low-priority worker. The initial inventory lists pending function paths as unmaterialized; a selected listing function can be materialized through `source/refreshEntity` at interactive priority, writing only its implementation/header and immediately producing instruction mappings while the project-wide worker continues. File notifications expose each completed artifact without a full-tree request. The test waits for completion and verifies every source/header exists and is marked materialized; an identical subsequent tree request reuses the versioned manifest without repeating decompilation. A graph hypothesis publication error after successful native C decompilation is non-fatal, so one strict graph-record validation failure cannot prevent function files from being created.

`BackendServiceIntegrationTest.GeneratedLocalArrayMapsDimensionsAndAcceptsMultidimensionalPointerType` uses the expanded fixture's static `qsort` stack array to verify the declaration name resolves as a local, the extent resolves as `editTarget: type`, and changing `uint8[62]` to `int8[62]` updates indexed `STORE` casts in regenerated C. It then applies a same-size three-dimensional pointer-element type through `source/setSymbolType`, preserving the stack storage identity while checking all declarator dimensions and source-map resolution.

`BackendServiceHypothesisListIntegrationTest.FunctionScopeIncludesUnownedFieldAndSupportsUserNomination` builds the no-PDB F01/F10 executable, decompiles two distinct function bodies, and pages their production `hypothesis/list` results until it finds the unowned `+0x18` fields. It verifies each source proposition remains type-unknown, evidence-linked to its exact DFG, and independently selectable. It nominates F01's field, checks same-action retry and stale-revision rejection, then nominates F10's unconditional field under the same user name. Subject browsing must show one stable `+0x18` conclusion ID with two exact source-field proof recipes, alongside F10's separate `+0x20` field. The F10 call-context field is deliberately excluded from nomination. The original list response contract remains compared with [`reports/function-list-field-evidence.md`](reports/function-list-field-evidence.md). This covers sequential RPC actions of the kind issued by the Hypothesis List and proves multi-source convergence without treating equal offsets as automatic type evidence.

That integration case also decompiles the exported uncalled
`hypothesis_f10_union_fields` function, whose no-PDB body reads four and eight
bytes from the same `+0x50` address. The test first verifies the source list
preserves both field alternatives, then submits an ungrouped selected request
and checks it fails without advancing project revision. An explicit one-slot
union group succeeds through `hypothesis/aggregate/build`, remains partial in
the currentness endpoint, and replays idempotently. Its deterministic Markdown
contract is compared with [`reports/explicit-union-rpc.md`](reports/explicit-union-rpc.md).

The same production test exercises `hypothesis/aggregate/build` validation on the nominated root: the current F01/F10 evidence has overlapping observations, so collect-all must return the overlap diagnostic and keep the project revision unchanged. It also checks missing `expectedRevision`, unsupported completeness mode, an unknown aggregate ID for `hypothesis/aggregate/currentness`, and rejects a union group that references an unselected field or is combined with complete mode. The same real F01/F10 fixture covers successful partial publication when the caller selects one exact field alternative, idempotent replay, empty-subset rejection, and rejection of subsets on complete claims. It does not contain a valid same-offset pair for an end-to-end RPC union success case; the project publisher test covers successful explicit grouping. The frontend viewer test checks selected IDs and sends `unionMemberGroups` only after the user enables the explicit union control; malformed RPC feedback is displayed to the user.

The RPC executable runs its native backend/source-generation cases serially inside one CTest entry. A complete run exceeded the previous 15-minute bound while actively progressing through a large generated-header case, after completing 98 cases and roughly 693 seconds of GoogleTest time. Its finite timeout is now 30 minutes; use a focused `--gtest_filter` for iteration and the complete `build.bat all --test` command for final validation.

[`debugger_pcode_tests.cppm`](debugger_pcode_tests.cppm) owns standalone debugger
wire-contract and High P-Code simplifier graph tests. It keeps those unit cases
separate from the real-project setup and generated-source integration fixture;
the existing GoogleTest executable and test names are preserved.

[`project_endpoint_tests.cppm`](project_endpoint_tests.cppm) checks project status
and workspace response mapping plus lifecycle callback validation independently
of PE loading. End-to-end open/close behavior remains covered by the integration
fixture.

The real-backend fixture also covers the extracted function, listing, type, and
search endpoint groups, including CFG and instruction DTOs, High P-Code and
decompiler responses, body-candidate enumeration, candidate-pinned decompilation,
optimistic durable body selection and stale-revision rejection, bookmarks and
breakpoints, settings normalization, type/file mutations, stable global-search
paging, function dependencies, and generated-source symbol references. It also
retrieves immutable hypothesis metadata and reconstructs large canonical graph
payloads through revision-bound, byte-bounded Base64 RPC pages. Snapshot leases
let returned cursors and explicit `snapshotId` values continue reads from their
original epoch across a later commit, while unknown/expired and conflicting
leases are rejected. Structured graph-page tests
walk value and derived use/definition/phi-edge sections and reject cursors reused for another graph or section. The
same real-backend test explains a candidate DFG with distinct mandatory owners, AND-premises, and active support tags,
checks direct recipe bounds and foreign/malformed cursors plus legacy stale-cursor rejection, then walks its recursive proof tree through one-item
depth-first pages. It verifies explicit depth truncation, response-wide byte limits, and malformed, foreign, depth-mismatched,
and malformed/foreign expansion cursors. The test also lists body/CFG/DFG alternatives by their shared semantic subject and pages
ownership, recipe, and reverse evidence links through distinct mode-bound cursors. The runtime
registry tests verify filtered stable candidate summaries, grounded support/owner fields, and bounded direct-reference
pages across multiple alternate recipes and their shared evidence premise.
The real function/decompiler query additionally pages raw Low-Pcode and
prototype-provider outcomes from the candidate DFG. It checks that native
storage, opcode/effect metadata, the root provider query, and its possible
result survive the service adapter. These rows preserve inputs to analysis;
they do not classify register storage as a parameter or call argument. Typed
frontend validation is covered by [`../../../re-vscode/extension/tests/backendClient.test.ts`](../../../re-vscode/extension/tests/backendClient.test.ts).

The suite also inspects the generated `.cpp` and `.h` for the real
`mutual_beta` caller and `mutual_alpha` callee to ensure an unspecified calling convention is not emitted
and the direct recursive call remains present. Their existing contract assertions remain in
[`backend_service_integration_tests.cppm`](backend_service_integration_tests.cppm)
so the refactor does not change the GoogleTest target or test invocation.

The Windows runtime-patch fixtures also include
[`runtime_patch_analyzer_test_dll.cppm`](runtime_patch_analyzer_test_dll.cppm),
which resolves the analyzer PE's exported `filler_engine_a` name during explicit
initialization, registers a hook at its current RVA, and writes a marker into the
launched target's working directory.
`RuntimePatchLaunchInjectsAnalyzerHookAndWritesMarker` exercises
`debug/launch` with `runtimePatchPath`, checks initializer status `1`, continues
the analyzer fixture, and verifies the marker contents.

The runtime-patch debuggee and injected test DLL are built with PDBs only for
their fixture targets. `RuntimePatchPdbDebuggingCrossesTheInjectedModuleBoundary`
resolves a DLL source breakpoint, verifies the DLL and executable coexist in
the native stack, reads arguments and locals, steps into the original EXE
function, expands a nested PDB value, and evaluates a frame expression.

The production aggregate RPC integration also covers explicit same-offset union groups for partial and complete known-field candidates, rejecting ungrouped overlap without revision growth and checking currentness plus idempotent retries. The deterministic result is [`reports/explicit-union-rpc.md`](reports/explicit-union-rpc.md).

The real candidate graph integration checks both `memoryAccesses` and `memoryFlow` against exact retained operation counts, including valid empty pages. Synthetic serializer tests retain full-width IDs, graph scope, optional address expressions, candidate writer IDs, certainty, effect-barrier reasons, and the `memory-flow.v1` analysis version. The portable affine and same-block may/must cases are owned by [`../../../core/tests/memory_expression_tests.cppm`](../../../core/tests/memory_expression_tests.cppm); RPC projection coverage is in [`rpc_tests.cppm`](rpc_tests.cppm) and the real backend contract remains in [`backend_service_integration_tests.cppm`](backend_service_integration_tests.cppm).

The real function/decompiler facts case also requests `abiHighValueCandidates`, checks its count against both `candidateGet.graphHypotheses` and the serialized DFG summary, and validates every row's source slot and exact High-use fields. Core tests exercise ambiguity, exact split-byte intersections, call-target exclusion, malformed candidate rejection, legacy absence, no-match uncertainty, and budget rollback. `RuntimeRpcHighPcode.AbiHighValueCandidateSerializerPreservesExactUseIdentity` covers decimal-safe operation IDs and byte-piece serialization.

The shared real-PE facts profile omits `pdb-msdia` because it depends on machine-level DIA COM registration; dedicated `PdbMsdia` provider cases exercise that boundary and skip only when registration is unavailable. The same PE case requests `abiHighCallTargets` and cross-checks its rows against the DFG and CandidateGet summary. `RuntimeRpcHighPcode.AbiHighCallTargetSerializerPreservesTargetOperandIdentity` verifies raw operation indices, decimal-safe High operation IDs, target value IDs, exact storage pieces, no-prototype fspec rows, and decimal-safe resolved constants for computed `CALLIND` rows. The integration assertion checks the disjoint payload required by each evidence kind; the core target-binding tests verify direct/indirect call-kind separation, exact target operand zero, legacy compatibility, mutation rejection, no-match status, and all-or-nothing budgets.

Endpoint-rooted field-access transport has a focused serializer case in [`rpc_tests.cppm`](rpc_tests.cppm) and invalid-identity, malformed-cursor, and page-bound route checks in the real `FunctionAndDecompilerQueriesExposeNativeFacts` service integration. The project F10 test supplies the positive no-PDB query result. DTO serialization keeps 64-bit IDs and signed displacements as decimal text and preserves ambiguous affine terms without labeling them as source fields or types; the VS Code contract and malformed-response tests live in [`../../../re-vscode/contracts/src/index.ts`](../../../re-vscode/contracts/src/index.ts) and [`../../../re-vscode/extension/tests/backendClient.test.ts`](../../../re-vscode/extension/tests/backendClient.test.ts).

The same real service integration now starts `hypothesis/graph/neighborhood` from a durable DFG hypothesis, verifies the bundled supports/dependents/ownership pages share one snapshot, distinguishes derivation vertices and conclusion/premise edge direction, explicitly expands one derivation into premises, and rejects a cursor reused with another focus. The read-only method classification is covered by `RuntimeRpcServer.ClassifiesAllWriteMethods`.

The service integration rejects invalid `hypothesis/endpoint/array-fields`
identities and page bounds, and `BackendServiceHypothesisListIntegrationTest.FunctionScopeIncludesUnownedFieldAndSupportsUserNomination`
also reads a positive page containing the persisted array candidate produced
from a source-built no-PDB caller/callee pair. It checks two exact endpoint
LOAD/STORE observations, a residual SSA index scaled by four, the persisted
candidate's pointer/access widths, unknown extent, support count, and exact
candidate identity. Core and project tests additionally cover forged-record
rejection, support withdrawal, context separation, and replay. Frontend
navigation/viewer tests cover same-snapshot paging, candidate rendering,
truncation, and exact support-graph navigation.

The same positive service case decompiles the uncalled F04 entry-array export
and pages its exact function-body hypothesis scope. It requires one eligible
entry-context `ArrayFieldHypothesis.v1` row with stride four, unknown extent,
and separate LOAD/STORE support recipes, proving function-list visibility does
not depend on a caller endpoint. Frontend focused tests verify the payload
summary and graph links recovered from the exact body/DFG support recipes.

The same RPC case now decompiles the uncalled F04 phi-field export and pages
the function-scoped `hypothesis/list` response. It checks both `+0x20`,
four-byte, type-unknown `StructFieldHypothesis.v1` rows retain distinct ABI
subjects, exact guard IDs, and the exact DFG-scoped context, with no mandatory
owner reference. The project report [`../project/tests/reports/f04-native-phi-field-origins.md`](../../project/tests/reports/f04-native-phi-field-origins.md)
records the exact CFG/DFG route correspondence; the Hypothesis List renders the
guard and context IDs and labels their applicability as an exact branch path.

The same native case also calls `hypothesis/struct-fields` against each exact
type occurrence and the list's snapshot lease. It proves contextual reads
return the field with its active recipe and route, while omitting the context
excludes that guarded identity. Frontend contract tests validate nested active
support and route alignment, and the viewer exposes an explicit paged query
for fields on the selected stable type subject.

The same production integration now proves opt-in context composition across
the F05 root→middle→leaf chain. Starting from the exact root-to-middle ABI
endpoint, strict mode omits the leaf's field; `allowContextComposition=true`
returns it on the same snapshot with four ordered relation IDs and two
distinct static-call contexts. The fixture search follows published native
endpoint edges because the workspace projection currently labels two exported
F05 bodies as `FUN_*` rather than their PE export names.

That query is also paged with pageSize=1 over its persisted candidates. The
test requires every offset to retain the same snapshot ID, read-set
fingerprint, and enumeration fingerprint, with no duplicate field IDs. A
separate `RuntimeRpcHypothesis.StructFieldPageRejectsEncodedResponseAboveOneMiB`
test seeds 256 supported persisted rows with a valid near-bound type subject
and verifies the production handler rejects the encoded response with code
`-32002` before returning an oversized page.
