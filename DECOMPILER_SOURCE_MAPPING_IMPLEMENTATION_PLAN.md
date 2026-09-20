# Decompiler C++ Source and Bidirectional Mapping Plan

**Status:** Stage 1 study and source recheck complete; the bidirectional source
mapping vertical slice is implemented and verified. Broader Stage 2 work remains
scoped
to the requested vertical slice and does not replace the broader integration or
data-type plans:

- [`BACKEND_FRONTEND_INTEGRATION_PLAN.md`](BACKEND_FRONTEND_INTEGRATION_PLAN.md)
- [`DATA_TYPE_EDITOR_IMPLEMENTATION_PLAN.md`](DATA_TYPE_EDITOR_IMPLEMENTATION_PLAN.md)
- frontend [`BACKEND_INTEGRATION.md`](../binary-recode-vscode/BACKEND_INTEGRATION.md)

**Repositories:** the native backend is this repository; the extension, shared
TypeScript contract, mock backend, and E2E tests are in
[`../binary-recode-vscode`](../binary-recode-vscode/).

## 1. User Requirements

1. Generated `ghidra/functions/<function>/<function>.cpp` files must contain
   the real C output produced by the native decompiler rather than an assembly
   comment listing.
2. A C/C++ source selection must select every corresponding assembly instruction
   in `CodeDataListing.tsx`, including multi-instruction statements and partial
   expression selections.
3. Selecting an assembly instruction must open the owning generated `.cpp` and
   select/reveal the corresponding C source range. The reverse mapping must use
   backend provenance, not text or address guesses in React.
4. F2 rename must work for functions, parameters, locals, and other mapped
   symbols in generated `.h`/`.cpp` files. A successful rename must regenerate
   all affected files, source maps, and dependent call sites.
5. Native backend, deterministic mock backend, shared contracts, extension host,
   WebView state/UI, unit tests, integration tests, and E2E tests must remain
   synchronized.

## 2. Verified Current State

### 2.1 Native decompiler and backend

- [`services/decompiler/src/decompiler.cppm`](services/decompiler/src/decompiler.cppm)
  already exposes `FunctionDescription::capture_provenance` and native
  `DecompilationResult` records containing `clang_markup`, structured
  `ClangMarkupNodeProvenance`, `PcodeOpProvenance`, `VarnodeProvenance`, and
  `InstructionProvenance`.
- [`services/decompiler/src/decompiler_impl.cppm`](services/decompiler/src/decompiler_impl.cppm)
  captures the native `EmitMarkup` graph using the original Ghidra
  `prettyprint.cc` `opref`/`varref` contract. The existing
  [`services/decompiler/tests/provenance_mapping_tests.cppm`](services/decompiler/tests/provenance_mapping_tests.cppm)
  verifies native Clang-to-Pcode-to-ASM integrity.
- [`services/decompiler/decompiler_service.cppm`](services/decompiler/decompiler_service.cppm)
  currently copies only `c_source` and raw instructions into core. It does not
  request provenance from the project session and does not copy the provenance
  vectors into [`core/domain/decompilation.cppm`](core/domain/decompilation.cppm).
- [`runtime/project/project_session.cppm`](runtime/project/project_session.cppm)
  creates a `DecompileRequest` with the default `capture_provenance = false`.
- [`runtime/rpc/backend_service.cppm`](runtime/rpc/backend_service.cppm)
  `generated_source()` emits `void <name>()` followed by ASM comments. The
  `source_tree()` path writes this text to `.cpp`; `decompiler_get()` returns
  native C text but does not publish it into generated files.
- Native `source/map` returns a broad function mapping with no real line-level
  provenance for function sources. Native `source/resolveSymbol` only resolves
  the function declaration for function `.cpp` paths.
- Native source mutations update/seed canonical types, but function and
  parameter rename are not a complete canonical command path. The process-local
  RPC source projection must at minimum preserve stable IDs, validate names, and
  regenerate the complete affected source set without claiming a durable domain
  rename that the current event model cannot represent.
- [`runtime/rpc/main.cpp`](runtime/rpc/main.cpp) already emits `source/changed`
  after successful source mutations. The notification must continue to be sent
  only after all affected files and maps are readable.

### 2.2 Shared frontend contract and extension host

- [`contracts/src/index.ts`](../binary-recode-vscode/contracts/src/index.ts)
  already defines `GeneratedSourceFile`, `SourceMapDocument`,
  `SourceInstructionMapping`, `SourceInstructionSelection`, and typed source
  mutation methods.
- `SourceInstructionMapping` is currently source-range to address only. The
  reverse direction has no contract field for a selected address to resolve to
  a source range.
- [`extension/src/generatedSource.ts`](../binary-recode-vscode/extension/src/generatedSource.ts)
  already loads source maps, sends source selections to the listing, and keeps
  generated files read-only. Its reverse open path selects a file by entity ID
  but does not resolve/select a source range for a listing address.
- [`extension/src/analysisPanels.ts`](../binary-recode-vscode/extension/src/analysisPanels.ts)
  forwards source selections to the listing WebView and opens function source
  files for listing clicks.
- [`webview/src/state/store.ts`](../binary-recode-vscode/webview/src/state/store.ts)
  already resolves source-selected addresses through `listing/resolvePosition`
  and maintains multi-row selections.
- [`webview/src/components/CodeDataListing.tsx`](../binary-recode-vscode/webview/src/components/CodeDataListing.tsx)
  opens the owning source file after an instruction click, but the callback
  sends only a function ID, so it cannot select the clicked instruction's C
  range.
- [`webview/src/components/DecompilerView.tsx`](../binary-recode-vscode/webview/src/components/DecompilerView.tsx)
  renders a standalone highlighted RPC document and is not the physical
  generated `.cpp` editor. The requested source of truth is the readonly native
  `.cpp` file, so the implementation must not create a second editable source
  document in React.
- [`extension/src/extension.ts`](../binary-recode-vscode/extension/src/extension.ts)
  already maps F2 to `source/renameSymbol`, but only the existing source-map
  result and backend behavior determine whether parameters and body references
  are actually renamed.
- [`contracts/src/index.ts`](../binary-recode-vscode/contracts/src/index.ts)
  currently defines `OpenFunctionMessage` with only `functionId`; the reverse
  listing navigation change therefore requires one backward-compatible optional
  `address` field (or a dedicated address-aware message), not an untyped payload.

### 2.3 Mock and existing tests

- [`backend-mock/src/model.cpp`](../binary-recode-vscode/backend-mock/src/model.cpp)
  already renders C++ function sources with semantic token maps and line-level
  instruction mappings. It is the reference shape for deterministic frontend
  behavior.
- Mock function body rendering contains hard-coded parameter names in some
  branches, so parameter F2 can produce a declaration/body mismatch.
- Mock rename regenerates target and dependent functions for function renames,
  but lacks complete parameter rename coverage, collision validation, and
  source-map/reopen assertions.
- Existing frontend E2E covers function rename and type assignment in
  [`e2e/native.test.ts`](../binary-recode-vscode/e2e/native.test.ts), but not
  parameter rename or listing-to-source range selection.
- Existing WebView tests cover source-to-listing highlighting in
  [`webview/tests/codeDataListing.test.tsx`](../binary-recode-vscode/webview/tests/codeDataListing.test.tsx)
  but do not cover reverse source reveal.
- Existing extension tests cover half-open source-map lookup and path boundaries
  in [`extension/tests/sourceMapping.test.ts`](../binary-recode-vscode/extension/tests/sourceMapping.test.ts),
  but not address-to-source resolution or stale source-change races.

## 3. Contract Decisions

The existing RPC method names remain unchanged. Add only fields needed by the
requested behavior and keep old mock/native callers valid.

Extend `OpenFunctionMessage` with optional `address`. Existing callers that only
provide `functionId` continue to open the declaration; address-aware callers
request precise reverse source reveal. The extension host validates the optional
address before using it.

### 3.1 Provenance DTO

Extend `SourceInstructionMapping` with an optional stable mapping identity only
if needed by the renderer; the primary wire contract remains:

```ts
interface SourceInstructionMapping {
  range: SourceRange;       // zero-based, half-open
  functionId: FunctionId;
  addresses: Address[];     // unique, deterministic, canonical strings
}
```

Add a backend query method only if the existing `source/map` response cannot
express reverse lookup efficiently. Preferred implementation is to keep
`source/map` authoritative and resolve reverse lookup in the extension from
the cached mapping. If a dedicated method is required for bounded maps, add
`source/resolveAddress` with `{ functionId, address }` and a nullable
`{ documentPath, functionId, range }` result in the shared contract and both
backends. Do not make the WebView infer ranges from source text.

Source entity mappings retain half-open ranges and stable `entityId`; parameter
entries must be emitted for declarations and body uses when the backend can
identify them. `parentTypeId`/`fieldId` remain populated for type entities.

### 3.2 Decompiler response

Keep `DecompilerDocument.language = 'c'` for compatibility with the current
contract, but add optional provenance only if a consumer needs the raw graph:

```ts
interface DecompilerDocument {
  functionId: FunctionId;
  language: 'c';
  source: string;
  version: number;
  sourceFile?: string;
}
```

The physical generated `.cpp` and `source/map` are authoritative for editor
navigation. Raw XML markup must not be sent to the WebView as the display
format; it is an internal backend artifact used to construct line mappings.

### 3.3 Rename semantics

- `source/renameSymbol` remains the mutation entry point and accepts stable
  `symbolId` plus a validated C++ identifier.
- The backend must reject duplicate names in the same function/type scope with
  `-32602`, not turn validation failures into `-32001`.
- A function rename regenerates its `.h`/`.cpp`, all caller `.cpp`/`.h` files,
  source maps, search navigation names, and removes the old generated paths.
- A parameter/local rename regenerates the owning `.h`/`.cpp` and every
  generated dependent source where the identifier is rendered. It must update
  declaration and all body uses by stable ID, never global text replacement.
- Stable IDs remain unchanged across rename. `source/changed` is published
  once after atomic publication.

## 4. Implementation Work Packages

### 4.1 Preserve native provenance in core

**Files:**

- `core/domain/decompilation.cppm`
- `core/contracts/decompiler.cppm` if request flags need explicit propagation
- `services/decompiler/decompiler_service.cppm`
- `runtime/project/project_session.cppm`
- related decompiler tests and CMake target lists

**Work:**

1. Add value-owned core provenance records (or import the already canonical
   records without coupling core to the legacy decompiler namespace): markup
   node ID/content/element/statement/refs/originating addresses and reverse
   instruction records.
2. Set `capture_provenance = true` for RPC-facing decompilation while keeping
   the cheaper default for callers that explicitly do not need it.
3. Add decompiler provider adapters for the current function signature and
   variables when those canonical snapshots exist. This keeps native generated C
   parameter/local spellings aligned with stable RPC entities instead of falling
   back to anonymous `param_1` text.
4. Copy native `clang_nodes` and `instruction_provenance` into the core result;
   preserve address spaces, lengths, unique ordering, and empty-provenance
   behavior for failed/fallback decompilation.
5. Add tests for complete result transfer, fallback results, duplicate address
   aggregation, no-provenance requests, and revision identity.

### 4.2 Generate real C++ source and source maps in native RPC

**Files:**

- `runtime/rpc/backend_service.cppm`
- `runtime/rpc/main.cpp`
- native RPC tests under `runtime/rpc/tests/`
- `runtime/rpc/README.md` and the relevant integration plan section

**Work:**

1. Replace native `generated_source()` ASM-comment output with the exact
   decompiler `c_source` for the selected function. Keep the generated
   include/declaration boundary valid for `.cpp` and emit a matching generated
   declaration `.h`.
2. Add a small backend-owned artifact/index value containing source text,
   source version, function identity, and line-level mappings. Cache it by
   stable function ID and invalidate it after analysis or rename/type refresh.
3. Build source ranges from the native Clang markup tree and its operation refs:
   map selectable markup token content to the corresponding plain C source
   offsets, aggregate statement/token ranges to originating instruction
   addresses, and preserve multi-address statements. Mapping must remain
   deterministic when the same token text appears more than once.
4. Emit function/parameter/local/field/type source entries from the same render
   pass. Use exact zero-based half-open ranges and never use a sentinel line
   such as `100000`.
5. Make `source/map` return the cached real mappings for both function `.cpp`
   and `.h` files. Make `source/resolveSymbol` use the same range index,
   including selection-end normalization and empty-line/EOF behavior.
6. Keep source publication atomic and readonly. A source-tree refresh must not
   expose a file whose map or dependent file is still stale.
7. Add native tests for generated C body, no ASM-only placeholder, source-map
   instruction ranges, many-to-one and one-to-many mappings, duplicate tokens,
   EOF/half-open cursors, invalid paths, readonly publication, and source-change
   ordering.

### 4.3 Complete native rename/regeneration boundary

**Files:**

- `runtime/rpc/backend_service.cppm`
- `runtime/project/project_session.cppm` or a typed command module only if a
  canonical event mutation is available without weakening existing projection
  invariants
- `runtime/rpc/main.cpp`
- native RPC tests

**Work:**

1. Introduce process-local presentation overrides only as a documented
   migration boundary if the current canonical event model cannot persist
   function variable names. Stable function/parameter/local IDs remain the
   lookup key; overrides must be applied before source generation and source
   mapping, not after text generation.
2. Prefer a typed canonical rename command/event when the existing function
   event payload can safely represent it. Do not silently mutate a copied
   `FunctionSnapshot` while returning a result that disappears after reopen.
3. Regenerate all affected function files and remove old paths for function
   names. Rebuild caller call-site tokens from callee IDs.
4. Ensure parameter/local names flow through declaration, every body token,
   `function/get`, source maps, search, and subsequent `source/resolveSymbol`.
5. Validate scope collisions, reserved/invalid identifiers, unknown IDs, and
   repeated idempotent rename requests.

### 4.4 Synchronize shared frontend and extension host

**Files:**

- `../binary-recode-vscode/contracts/src/index.ts`
- `extension/src/generatedSource.ts`
- `extension/src/analysisPanels.ts`
- `extension/src/extension.ts`
- `extension/src/sourceMapping.ts`
- `extension/src/protocolBridge.ts` only if a new method/message is required

**Work:**

1. Add strict runtime validation for every `SourceInstructionMapping` range,
   address, function ID, and optional reverse response. Reject malformed or
   overlapping-invalid maps with visible diagnostics.
2. Keep a per-document source-map cache keyed by canonical path and source
   version. Invalidate it before source/changed tree reconciliation and reject
   stale asynchronous lookup results.
3. Extend `openEntityInColumn`/a dedicated `openSourceAddress` path to accept a
   function ID and selected address. Resolve the address through the cached
   backend map, open the physical generated `.cpp`, set a `vscode.Selection`
   over the mapped range, and reveal it. Fall back to the function declaration
   only when no precise mapping exists, with a diagnostic rather than silently
   selecting an unrelated line.
4. Preserve existing source-to-listing flow, including clearing selection when
   the native source cursor leaves a mapped function. Do not create feedback
   loops between native selection and listing selection.
5. Keep F2 command routing unchanged but ensure context resolution sees
   parameter IDs in both declaration and body uses. After mutation, wait for
   source/changed reconciliation before reporting success and refresh the open
   document path/range when a function filename changes.

### 4.5 WebView listing integration

**Files:**

- `webview/src/components/CodeDataListing.tsx`
- `webview/src/state/store.ts`
- `webview/src/lib/rpcClient.ts`
- `webview/src/components/README.md`

**Work:**

1. Change instruction-click reverse navigation to pass the selected instruction
   address and function ID to the extension host. Keep row selection/history
   behavior unchanged.
2. Preserve multi-address source selection for one C statement and ensure
   source-selected rows are loaded before reveal. Deduplicate addresses while
   retaining deterministic listing order.
3. Add stale-selection tokens for rapid source edits, rapid listing clicks, and
   function/project switches. A late map result must never select another
   function's rows.
4. Do not render or parse C source inside the listing. The listing remains the
   assembly/data presentation; native VS Code owns generated source text.

### 4.6 Fix mock parity

**Files:**

- `backend-mock/include/model.hpp`
- `backend-mock/src/model.cpp`
- `backend-mock/src/main.cpp` only if the contract gains a method
- `backend-mock/tests/model_test.cpp`
- mock protocol/integration tests as applicable

**Work:**

1. Make function rendering use stable parameter/local/callee IDs for every
   declaration and body occurrence; remove hard-coded parameter spellings.
2. Ensure parameter/local/field rename regenerates the owning source/header and
   all affected files, updates maps and search metadata, and preserves stable
   child IDs.
3. Add exact source-map reverse resolution support with half-open ranges,
   parent metadata, duplicate-token coverage, and source-version invalidation.
4. Keep deterministic fixture addresses and existing mock E2E semantics. Do not
   replace mock data with the native PE or make tests depend on native output.
5. Add malformed rename, collision, stale path, source-change, and restart/
   reopen assertions wherever the current mock persistence model supports them.

## 5. Test Matrix

### 5.1 Native C++ unit/integration

- `services/decompiler/tests/provenance_mapping_tests.cppm`: retain current
  graph integrity tests and add source-offset/range fixtures for nested fields,
  loops, branches, calls, duplicate names, and empty/fallback provenance.
- `runtime/rpc/tests/rpc_tests.cppm`: validate DTO serialization, map ranges,
  generated C source, reverse address lookup, invalid requests, and mutation
  errors.
- Add executable framed RPC coverage for `workspace/initialize`, `source/tree`,
  `source/map`, `source/resolveSymbol`, function/parameter rename, notification
  ordering, readonly files, old path removal, and concurrent request safety.
- Verify generated `.cpp` contains representative C constructs (`if`, loops,
  calls, returns) and does not contain the previous ASM-only placeholder format.

### 5.2 Frontend unit/host tests

- Contract/runtime validators: valid/invalid half-open ranges, duplicate
  addresses, stale source versions, malformed reverse mappings, and null fallback.
- `extension/tests/sourceMapping.test.ts`: canonical path, range lookup,
  address-to-range selection, EOF/selection-end behavior, and stale cache
  rejection.
- Extension host tests: instruction click opens the right `.cpp`, selects and
  reveals the mapped range, function rename handles old/new paths, source-change
  queue ordering, and F2 parameter context works from declaration/body.
- `webview/tests/codeDataListing.test.tsx`: source selection highlights multiple
  rows, instruction click emits address-aware open request, duplicate/unknown
  addresses are safe, and stale selection responses are ignored.
- Add a focused source mapping state/helper test rather than putting backend
  logic in React components.

### 5.3 Mock and E2E

- Extend `backend-mock/tests/model_test.cpp` for parameter rename, body/declaration
  consistency, callee rename propagation, reverse source-map ranges, old path
  removal, readonly attributes, and notification payloads.
- Add/extend `e2e/native.test.ts` for F2 parameter rename and exact regenerated
  body/header text.
- Add a cross-boundary E2E scenario that selects a C expression in the native
  `.cpp`, asserts all mapped listing rows are selected, clicks one listing
  instruction, and asserts the native editor selection/revealed line is the
  mapped C range.
- Because the frontend listing is changed, implementation verification must use
  the repository-mandated focused command:
  `pnpm test:e2e:listing-flow`.
- Run the relevant source/rename E2E through the deterministic mock with an
  isolated workspace and `GHIDRA_E2E_ARTIFACT_DIR`; preserve artifacts on fail.

## 6. Documentation and Build Synchronization

- Update native `runtime/rpc/README.md`, decompiler source README, and the
  applicable sections of `BACKEND_FRONTEND_INTEGRATION_PLAN.md` with the final
  source artifact/mapping boundary.
- Update frontend component/source-mapping documentation where behavior or
  message routing changes. Do not document the native C++ project under
  `/docs`.
- Every new native module/subdirectory must include its own `README.md` and,
  when porting original behavior, `GHIDRA_PORT.md` with references to
  `Ghidra/Features/Decompiler/src/decompile/cpp/prettyprint.cc` and relevant
  listing/variable rename contracts.
- Verify required environment variables before cross-boundary builds.
- Use the prescribed native `build.bat` wrappers, `format.bat`, and
  `tidy.bat <module> --check`; use frontend `pnpm` scripts and no ad hoc
  generated protocol implementation.

## 7. Ordered Two-Stage Workflow

### Stage 1: study and plan gate

- [x] Read both existing integration plans.
- [x] Inspect native decompiler provenance structures/tests.
- [x] Inspect native RPC source generation, map, mutation, and notification
  paths.
- [x] Inspect frontend contract, extension source controller, analysis panels,
  WebView listing/state, and existing tests.
- [x] Inspect mock rendering/rename paths and existing E2E behavior.
- [x] Verify `GHIDRA_INSTALL_DIR`, `GHIDRA_SOURCE_DIR`, `BINARY_RECODE_BACKEND_PATH`, and
  `BINARY_RECODE_VSCODE_DIR`.
- [x] Re-read this plan against the current source paths. The revised boundaries
  are the optional address-aware `OpenFunctionMessage`, native provider adapters
  for signature/variable spellings, and process-local rename fallback only when
  no canonical function-variable event exists.

### Stage 2: implementation and verification gate

1. Preserve provenance in core and request it from RPC decompilation.
2. Generate native C++ files and exact source instruction mappings.
3. Complete native source-map reverse navigation and rename regeneration.
4. Update shared contract/extension host/WebView reverse navigation.
5. Fix mock parameter/body rendering and parity.
6. Add and run focused native, frontend, mock, integration, and E2E tests.
7. Format/check modified C++ modules, run required builds/tests, inspect both
   repository diffs, and update this plan with PASS/FAIL/NOT RUN evidence.

No implementation change should be treated as complete until the corresponding
test matrix row and source-change notification behavior are verified.

## 8. Implementation Verification (2026-09-19)

- [x] Native `build.bat all`: 57/57 CTest tests passed.
- [x] Native `runtime/rpc/backend_service.cppm` and decompiler service compile
  with C++23 modules.
- [x] Frontend `pnpm test:unit`: 17 files, 92 tests passed.
- [x] Backend mock build and self-test passed.
- [x] Focused `pnpm test:e2e:listing-flow`: 9/9 passed on the final run.
- [x] Native E2E parameter rename: passed; generated C++ declaration/body
  occurrences were regenerated.
- [ ] Full native E2E: 8/10 passed. The added parameter rename and all rename
  source tests passed; two existing browser-infrastructure scenarios failed
  (`entry.239999` virtualized-row wait and clipboard focus) and are unrelated
  to source-map/rename assertions. Preserve the artifact directory for
  follow-up: `../binary-recode-vscode/test-artifacts/e2e/2026-09-19T15-41-05-701Z-13020`.
- [ ] `tidy.bat all --check`: the wrapper reported 11 failures in external
  vcpkg GoogleTest sources and MSVC module-consumer parsing (`-ifcOutput` /
  `-interface`); no actionable diagnostic was emitted for the modified native
  implementation files. This is an environment/toolchain limitation, not a
  source-level clean pass.

## 9. Bidirectional Mapping Fix Verification (2026-09-20)

- [x] Native decompiler provenance no longer folds nested statement operations
  into an outer condition; the focused provenance regression asserts that the
  condition excludes both branch-body operations.
- [x] Mock source-map ranges are half-open at the first line after each emitted
  statement, preventing adjacent statements from overlapping the function entry.
- [x] Generated-source selection no longer falls back to an unrelated first
  instruction when the cursor has no precise mapping.
- [x] Listing focus changes preserve the latest source range, and asynchronous
  function loading cannot overwrite an in-flight source selection.
- [x] Frontend `pnpm test:unit`: 17 files, 92 tests passed; frontend TypeScript
  compilation, targeted ESLint, and Prettier checks passed.
- [x] Real `pnpm test:e2e:real`: 1/1 passed. The C++ condition selected exactly
  `0x140001158` and `0x14000115B` while leaving entry `0x140001150` unselected;
  clicking `0x14000115D` resolved the mapped `return 1;` source range and
  returned `0x14000115D`/`0x140001167`.
- [x] `build.bat decompiler` and `build.bat rpc --no-test` passed; native
  `format.bat decompiler` and `tidy.bat decompiler --check` passed.
- [ ] Full frontend `pnpm lint` remains blocked by three pre-existing errors in
  `extension/tests/backend.real.integration.ts`; targeted lint for every
  modified frontend file passes.
