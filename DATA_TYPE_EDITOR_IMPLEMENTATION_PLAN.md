# Data Type Editor Implementation Plan

**Status:** Stage 1 complete; Stage 2 implementation in progress. The checked
worktree now contains a partial vertical slice. No implementation described
below is considered complete until the verification gates in this document
pass.

**Scope:**

- Backend: this repository (`core/`, `runtime/`, `services/`, `bindings/`,
  `tests/`).
- Frontend and mock: `../binary-recode-vscode` (`contracts/`, `extension/`,
  `webview/`, `backend-mock/`, `e2e/`).
- Original behavior reference: `GHIDRA_SOURCE_DIR`, primarily
  `Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/`
  and the source/editor actions under `Ghidra/Features/Base/`.
- Existing integration contract: [`BACKEND_FRONTEND_INTEGRATION_PLAN.md`](BACKEND_FRONTEND_INTEGRATION_PLAN.md)
  and `../binary-recode-vscode/BACKEND_INTEGRATION.md`.

This plan intentionally describes the full vertical slice requested by the
user: discover and materialize data types under `ghidra/types`, preserve the
type-to-file binding, edit all supported type families through GUI dialogs,
regenerate affected readonly headers atomically, synchronize events and
projections, keep function signatures/type assignments consistent, and keep
the mock backend and frontend E2E behavior synchronized.

## 1. Verified Current State

### 1.1 Backend facts

- [`core/domain/data_type.cppm`](core/domain/data_type.cppm) currently has
  `DataTypeKind`, a minimal `DataTypeField`, and `DataTypeDescriptor`. It has
  no enum-entry comments/IDs, function-definition parameters, typedef target
  metadata beyond `element_type`, bitfield details, packing/alignment policy,
  file binding, revision, or source/provenance fields.
- [`core/events/type_events.cppm`](core/events/type_events.cppm) emits
  `TypeStateChanged` version 1 but serializes only `id`, `name`, and `size`.
  Its payload cannot replay a complete type graph or distinguish a deleted
  field/enum member.
- [`core/contracts/project_query.cppm`](core/contracts/project_query.cppm)
  has no type query methods. The current
  [`runtime/projections/software_model_projection.cppm`](runtime/projections/software_model_projection.cppm)
  does not store type rows and `data_objects()` is empty.
- [`runtime/project/project_session.cppm`](runtime/project/project_session.cppm)
  owns the durable event/projection lifecycle, but its command variant in
  [`core/contracts/command.cppm`](core/contracts/command.cppm) has no type
  mutation commands. Generic command handling currently rejects unsupported
  command payloads.
- [`runtime/api/project_facade.cppm`](runtime/api/project_facade.cppm) exposes
  only load/analyze/query/decompile/command operations. A type service must be
  added without leaking JSON or mutable projection internals.
- [`runtime/rpc/backend_service.cppm`](runtime/rpc/backend_service.cppm)
  currently returns an empty array from `types_get()`. Its source generator
  creates function files but no native `ghidra/types` files, source maps are
  function-oriented, `source_mutation()` only handles function/entity rename
  presentation state, and no source-change notification is published by the
  native RPC process after type mutation.
- The native backend's type event path is therefore not a usable data-type
  manager. The implementation must not claim that the existing descriptor is
  complete.

### 1.2 Frontend contract and host facts

- [`../binary-recode-vscode/contracts/src/index.ts`](../binary-recode-vscode/contracts/src/index.ts)
  has `TypeSummary` with only `id`, `name`, `kind`, and simple `fields`. It
  has `type-header` files in `GeneratedSourceFile`, but no type detail DTO,
  enum member DTO, typedef/function-signature DTO, file binding, type patch,
  or type-specific RPC method.
- Existing RPC methods include `types/get`, source tree/map/resolve, rename,
  set-symbol-type, and refresh. They are insufficient for atomic complete
  type edits and cannot express add/delete/reorder/field-offset changes.
- [`extension/src/generatedSource.ts`](../binary-recode-vscode/extension/src/generatedSource.ts)
  already marks `ghidra/types/**/*.h` readonly and serializes source refreshes,
  but its context keys resolve only function/parameter/local/field entities.
- [`extension/src/extension.ts`](../binary-recode-vscode/extension/src/extension.ts)
  provides native InputBox/Quick Pick commands for rename and assignment, not
  type editor dialogs. [`extension/package.json`](../binary-recode-vscode/extension/package.json)
  contributes no type context commands or type-file/folder menus.
- The WebView has reusable Radix context-menu and modal patterns in
  `webview/src/components/ui/`, but the current dedicated panels are CFG,
  listing, search, and onboarding. There is no type editor surface or shared
  form model.

### 1.3 Mock facts

- [`../binary-recode-vscode/backend-mock/include/model.hpp`](../binary-recode-vscode/backend-mock/include/model.hpp)
  already models `Type` and `Field`, renders type headers, tracks generated
  files/source maps, and exposes `types_get()`.
- [`../binary-recode-vscode/backend-mock/src/model.cpp`](../binary-recode-vscode/backend-mock/src/model.cpp)
  already regenerates type headers for a narrow set of changes and changes
  function/field/type names or assigned types. Its enum output is hardcoded,
  typedef output is hardcoded, type files are one file per type, and no
  function-signature type or structured enum/member edit exists.
- [`../binary-recode-vscode/backend-mock/src/main.cpp`](../binary-recode-vscode/backend-mock/src/main.cpp)
  dispatches the current contract and emits `source/changed` for mutation
  results. New methods must be registered here and covered by mock protocol
  tests; mock remains the default deterministic backend and must not be
  replaced by the real backend in existing E2E.

### 1.4 Original Ghidra behavior used as the compatibility reference

The following files are the porting evidence for behavior, not runtime
dependencies:

- `Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/DataType.java`:
  stable name/category/description, length/alignment, dependency and parent
  relationships, and replacement semantics.
- `Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/Structure.java`
  and `Composite.java`:
  ordered components, explicit offsets, insert/replace/clear/delete behavior,
  zero-length/bitfield edge cases, packed versus unpacked layout, and cyclic
  dependency rejection.
- `Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/Enum.java`:
  named values, duplicate numeric values, comments, signed state, and
  deterministic value/name ordering.
- `Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/TypedefDataType.java`:
  named alias target replacement and length propagation.
- `Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/FunctionDefinition.java`,
  `Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/FunctionSignature.java`,
  and `Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/ParameterDefinition.java`:
  return type, ordered named parameters, varargs, no-return, calling
  convention, comments, and parameter replacement.
- `Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/DataTypeManager.java`
  and `DataTypeManagerChangeListener.java`:
  stable manager identity, category/path lookup, all-type queries, add/remove,
  replacement/dependency behavior, and change-listener semantics.
- `Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/data/CreateStructureDialog.java`
  and the structure editor actions around the Base data plugin:
  user-facing structure creation/layout controls. The new UI will preserve
  the relevant editing behavior while using the extension's React dialog
  system rather than copying Swing UI.

### 1.5 Current implementation evidence and remaining blockers

The following implementation is now present and has passed the indicated
compile gates: expanded core descriptors and v2 snapshot/file events,
projection type/file maps with v1 replay handling, SQLite opaque type/file
payload tables, native type RPC/source generation/read-only publication,
mock type CRUD/wire additions, frontend runtime validators, and a WebView
type editor panel with structure drag reorder and family-specific forms.
Native `build.bat rpc --no-test` and frontend `pnpm typecheck` pass after
rebuilding the contracts package.

The implementation is still **partial**, not equivalent to Ghidra. Explicit
follow-up blockers before final gates are: normalized child SQLite indexes,
typed command-dispatch integration, analyzer/PDB provider promotion rather
than deterministic seed-only fallback, complete dependency-aware source
ordering/forward declarations and exact source ranges, type assignment to
function/data objects, host owner-type routing for field/enum cursors,
accessible browser/file-binding/impact/undo-redo UI, mock persistence/reopen,
framed native/mock transport tests, and focused/full E2E. These are tracked in
the ordered gates below and must not be silently marked complete.

## 2. Target Domain Model

The backend canonical model is a serializable descriptor graph. It is not a
giant mutable `DataTypeManager`; each mutation replaces one immutable snapshot
through a command/event boundary. IDs are opaque and stable across renames.

### 2.1 Type descriptor shape

Extend `core/domain/data_type.cppm` (or split independent declarations into
dedicated modules according to the repository's C++23 module rule) with:

- `DataTypeKind`: preserve existing primitive/pointer/array/structure/union/
  typedef/enumeration values and add `function_definition` (and explicit
  `bitfield` only if the source contract needs a standalone bitfield node).
- `DataTypeField`: stable field ID, name, `type_id`, byte offset, byte length,
  bit offset/size, ordinal, comment, and source/provenance. A field's identity
  must survive reorder and rename.
- `DataTypeEnumValue`: stable member ID, identifier, signed 64-bit value,
  comment, and ordinal. Multiple names may legally share a value.
- `DataTypeParameter`: stable parameter ID, name, `type_id`, ordinal,
  comment, optional storage descriptor, and source/provenance.
- `DataTypeFunctionSignature`: return type ID, ordered parameters, calling
  convention, varargs, no-return, inline/this-call metadata where supported,
  comment, and return storage if available.
- `DataTypeFileBinding`: stable generated file ID/path, header language,
  include guard policy, and ordered type IDs. Multiple types in one file are
  rendered in that order; moving a type between files is a mutation.
- `DataTypeDescriptor`: path/category, display name, kind, size, alignment,
  signedness, element/target type and count, fields, enum values, optional
  function signature, optional source archive/universal identity, file binding,
  declaration/comment, source priority, and current revision.
- `DataTypeGraphValidation`: identifier/path validation, missing-reference
  detection, duplicate IDs/names, cyclic-by-value dependency detection,
  offset/length/bit-range validation, enum range validation, and function
  signature validation. Pointer recursion remains legal; by-value cycles are
  rejected with a structured diagnostic.

All fields must have English documentation comments before declarations and
the module must retain relative original-Ghidra references.

### 2.2 Function snapshots and assignments

Use one canonical `DataTypeId` in function signatures, parameters, locals,
data objects, and fields. Extend `core/domain/function_signature.cppm` and
`core/domain/variable.cppm` only where the existing value cannot carry the
new data. Type rename/replacement must update display/source generation by
stable ID, never by text search. A type mutation must identify all affected
function signatures, local/parameter assignments, data objects, and dependent
types before generating files.

## 3. Wire Contract

The TypeScript contract in
`../binary-recode-vscode/contracts/src/index.ts` remains authoritative for
field names, JSON address/string rules, nullable values, and error semantics.
Add the following once, then implement exactly in native backend and mock.

### 3.1 Read DTOs

- `DataTypeKindWire` with `primitive`, `pointer`, `array`, `struct`, `union`,
  `enum`, `typedef`, and `function-signature`.
- `TypeFieldDetail`: `id`, `name`, `typeId`, `typeName`, `offset`, `length`,
  optional `bitOffset`, `bitSize`, `ordinal`, `comment`.
- `TypeEnumValue`: `id`, `name`, `value` as a JSON-safe signed string,
  `ordinal`, and optional `comment`.
- `TypeParameter`: `id`, `name`, `typeId`, `displayType`, `ordinal`, optional
  storage/comment.
- `FunctionSignatureTypeDetail`: return type, parameters, calling convention,
  varargs, no-return, inline, comment, and optional return storage.
- `TypeFileBinding`: `fileId`, `relativePath`, `absolutePath`, `headerName`,
  ordered `typeIds`, and `readonly: true`.
- `TypeDetail`: complete descriptor plus `dependents`, `fileBinding`, and
  `revision`.
- `TypeSummary`: retain the current fields for compatibility and add kind,
  path/file/revision metadata and counts without removing existing fields.
- `TypeReference`: source type/field/function/data entity and source location,
  used for dependency and impact previews.

### 3.2 Requests and mutations

Add typed requests/results:

- `types/list` or extend `types/get` with an optional detail/filter request;
  the chosen contract must keep `types/get {}` backward compatible.
- `type/get` with `typeId` and optional revision.
- `type/file/list` or `types/files` to enumerate file bindings and the type
  order in each file.
- `type/create` for `struct`, `union`, `enum`, `typedef`, or
  `function-signature`, including initial name/path/file binding and complete
  initial payload.
- `type/update` for an atomic complete descriptor patch. The patch includes
  optional name/path/comment/layout/target/signature and ordered replacement
  arrays for fields/enum values/parameters. This single mutation is the commit
  boundary used by drag reorder and multi-row edits.
- `type/delete` with an explicit dependency policy (`reject` by default,
  `replace-with-undefined` only when requested and supported).
- `type/file/create`, `type/file/update`, and `type/file/delete` for new
  `ghidra/types/*.h` files and type ordering/binding. Deleting a non-empty file
  must require reassignment or an explicit confirmation policy.
- `type/impact` to preview affected types/functions/files before commit.
- `type/resolveAtSource` or extend `source/resolveSymbol` so a cursor on a
  type header returns `type`, `field`, or `enum-value` with exact ranges and
  file binding.
- `type/assign` or extend `source/setSymbolType` with the stable target kind;
  use the existing method only if its result can express full mutation
  invalidation. No client-side type text replacement is allowed.

Every mutating result returns `entityId`, `changedFiles`, `removedFiles`,
`invalidatedFiles`, `sourceVersion`, `revision`, and an optional impact summary.
The only notification remains `source/changed`; it is emitted only after all
affected readonly files are complete and readable.

### 3.3 Error and concurrency contract

- Invalid identifiers, duplicate names, bad file paths, missing type IDs,
  unsupported kind/field combinations, dependency cycles, invalid offsets,
  invalid enum values, and stale revisions map to `-32602` with structured
  `data` identifying the field/entity.
- Storage, event, projection, and generator failures map to `-32001` and never
  leave a partially published file set or a falsely advanced source version.
- Mutations accept an optional expected revision and reject stale optimistic
  writes deterministically. The UI must reload the type detail after a conflict.
- Request/response DTOs use strings for IDs and enum numeric values where the
  TypeScript number range is safe; arbitrary signed enum values are strings.

## 4. Backend Work Packages

### 4.1 Domain, validation, and commands

**Files:**

- `core/domain/data_type.cppm` and any new one-class modules for enum values,
  function-signature types, file bindings, and validation diagnostics.
- `core/domain/function_signature.cppm`, `core/domain/variable.cppm`,
  `core/domain/data_object.cppm` as required by the canonical IDs.
- `core/contracts/command.cppm`.
- New `core/contracts/type_commands.cppm` and `core/contracts/type_query.cppm`
  if the existing command/query modules would violate one-primary-class-per-
  module layout.
- `core/README.md`, `core/domain/README.md`, and a type-specific `GHIDRA_PORT.md`
  in the owning C++ module directory.

**Implementation:**

1. Define complete immutable values and named validation helpers.
2. Add `CreateDataType`, `UpdateDataType`, `DeleteDataType`,
   `CreateDataTypeFile`, `UpdateDataTypeFile`, `DeleteDataTypeFile`,
   `AssignDataType`, and `PreviewDataTypeImpact` command payloads.
3. Add command results that return the committed revision and affected IDs.
4. Validate the full proposed graph before any event is appended.
5. Add tests for every type family, recursive pointer versus by-value cycles,
   duplicate names/IDs, gaps/overlaps, bitfields, negative enum values,
   varargs/no-return, and stale revisions.

### 4.2 Durable events and replay

**Files:**

- `core/events/type_events.cppm`.
- `core/events/event.cppm` only if state header/version metadata needs a shared
  extension.
- `runtime/project/project_session.cppm` command handlers.
- `runtime/projections/projection_coordinator.cppm` and
  `runtime/event_store/` only for verified transaction/replay changes.

**Implementation:**

- Replace the incomplete payload with a versioned canonical snapshot encoding
  containing every descriptor child and file-binding field. Prefer a dedicated
  deterministic serializer module over a fragile delimiter payload; retain a
  decoder for existing `TypeStateChanged` version 1 records.
- Emit `TypeStateChanged` upserts/replacements and explicit removal/invalidation
  records for deleted types, fields, enum members, and files. Stable IDs and
  idempotency keys must be deterministic.
- Commit a complete mutation batch atomically: validate all drafts, append the
  event batch, apply memory projection, write SQLite projection, regenerate
  files, then publish the source notification. If file publication fails,
  return an error and do not expose the new source version.
- Add replay, duplicate-event, mixed-validity rollback, checksum/truncated
  payload, event-version migration, restart, and optimistic-conflict tests.

### 4.3 Projection, query, and impact index

**Files:**

- `runtime/projections/software_model_projection.cppm`.
- `core/contracts/project_query.cppm`.
- `runtime/storage/sqlite_projection_store.cppm` and its schema/migration
  helpers.
- `runtime/projections/projection_coordinator.cppm`.

**Implementation:**

- Store `types`, `type_fields`, `type_enum_values`, `type_parameters`,
  `type_files`, `type_file_members`, and dependency/reference rows in memory
  and SQLite with the same revision.
- Add narrow query methods: `data_types()`, `data_type(id)`, `data_type_files()`,
  `type_dependents(id)`, `type_references(id)`, and assignment queries.
- Rebuild all type indexes from event history and compare in-memory and SQLite
  results after every replay test.
- Keep type identity stable on rename and file moves. A field/enum/parameter
  ID is never derived from ordinal or display text.
- Make all source and search impact queries consume this projection, not a
  second mutable map in the RPC layer.

### 4.4 Native type acquisition and function integration

**Files:**

- `runtime/project/project_session.cppm` load/analyze promotion path.
- `services/analyzers/shared/src/analyzer_context.cppm` and PDB type adapters.
- `services/analyzers/pdb_universal/src/pdb_universal.cppm` and
  `services/analyzers/pdb_msdia/` where current type records are available.
- `services/decompiler/` provider conversion modules where function-definition
  and field metadata can be mapped.

**Implementation:**

- Convert discovered/PDB/decompiler type records into canonical descriptors
  before emitting `TypeStateChanged`; never expose analyzer-private records to
  JSON.
- Preserve source archive/universal identity and source priority. User edits
  must not be overwritten by a lower-priority analysis rerun.
- Promote function signatures, parameter/local type IDs, data objects, and
  field references into the same graph. A type update regenerates all dependent
  function headers/sources and invalidates decompiler text where applicable.
- Add fixture tests proving that a real loaded/analyzed project returns
  non-empty canonical types and signature assignments, then survives reopen.

### 4.5 Generated source and file binding

**Files:**

- New backend source modules under `runtime/source/` (generator, file-binding
  index, atomic publisher, readonly policy, source-map builder).
- `runtime/rpc/backend_service.cppm` or a dedicated backend source adapter.
- `runtime/api/project_facade.cppm`.
- Native CMake/README files for the new module.

**Implementation:**

- Materialize `ghidra/types` as a backend-owned tree. A type file contains
  multiple bound types in deterministic `typeIds` order, separated by stable
  generated markers. Primitive aliases may share a common header but must have
  explicit binding metadata.
- New file creation creates a `.h` file with an empty generated declaration
  region and a source-tree entry of `kind: type-header`; it must be readonly
  immediately after publication.
- Generate valid C++ for structs/unions (field offsets/comments/bitfields),
  enums (all names/values/comments), typedefs (target type), arrays/pointers,
  and function-signature types (return/calling convention/parameters/varargs).
  Include dependencies using stable relative paths and deterministic cycle-safe
  forward declarations.
- Build exact source maps for each type, field, enum value, typedef target,
  signature parameter, and file-level insertion slot. Source map entities use
  `type`, `field`, `enum-value`, `type-parameter`, and `type-file`.
- Write each affected file through a temp file in the same directory, flush
  and close it, replace atomically, restore readonly attributes, and remove
  stale files only when the projection no longer owns them. Publish one
  notification after the complete set succeeds.
- Keep generated source content read-only. Add/rename/edit actions always call
  RPC and never use `WorkspaceEdit` on generated files.

**Backend source tests:** file binding order, multiple types per file, create/
move/delete file, stale cleanup, readonly attributes, include paths, complete
source maps, source-version monotonicity, failed atomic publish, and notification
ordering.

### 4.6 RPC adapter

**Files:**

- `runtime/rpc/backend_service.cppm` (or split type handlers into
  `runtime/rpc/type_service.cppm`).
- `runtime/rpc/json.cppm`, `runtime/rpc/server.cppm` only for shared DTO/error
  helpers.
- Native RPC executable tests under `tests/` or `runtime/rpc/tests/`.

**Implementation:**

- Add strict parsing/serialization for every new DTO and method.
- Expose read methods before mutation methods so failures are diagnosable from
  the frontend.
- For each mutation, call the typed facade/command path, refresh process-local
  indexes only after commit, regenerate files, return the complete mutation
  result, and emit `source/changed` after publication.
- Remove the current empty `types_get()` implementation and stop storing a
  second authoritative native type vector in `BackendService`.
- Add executable-level framed JSON-RPC tests for create/update/delete/file
  binding, invalid payloads, stale revisions, source notifications, and
  restart/replay.

## 5. Frontend Work Packages

### 5.1 Contract and RPC client

**Files:**

- `../binary-recode-vscode/contracts/src/index.ts`.
- `../binary-recode-vscode/contracts/README.md` or the existing contract docs.
- `../binary-recode-vscode/extension/src/backendClient.ts` only if typed
  request helpers/validators need extension-host coverage.

**Implementation:** add all DTOs and `RpcMethods` entries from section 3,
including notification and mutation results. Keep old `types/get` callers
working. Add compile-time contract tests and runtime malformed-response tests.

### 5.2 Native source host commands and context menus

**Files:**

- `extension/src/generatedSource.ts`: type-file/type/field/enum-value
  context resolution, insertion-slot resolution, and context keys.
- `extension/src/extension.ts`: commands that open dialogs, execute mutation
  RPCs, report conflicts/errors, and refresh source context.
- `extension/package.json`: commands and `editor/context`, `view/item/context`,
  `resource`, and `explorer/context` menu contributions. Required actions
  include `Add Type` on the `ghidra/types` folder, `Edit Type`, `Add Field`,
  `Edit Field`, `Delete Field`, `Move Field`, `Add Enum Value`, `Edit Enum
  Value`, `Delete Enum Value`, `Edit Typedef`, and `Edit Function Signature`.
- `extension/src/analysisPanels.ts` and `globalSearchView.ts`: type editor
  panel lifecycle and source navigation routing.
- `extension/src/sourceMapping.ts`, `testHooks.ts`, and host tests for context
  keys and source-change reconciliation.

**Implementation:**

- Add a type-aware native editor command path. Right-clicking a generated type,
  field, enum value, or the `ghidra/types` folder invokes a typed WebView
  dialog; it never writes generated content directly.
- Add an inline source affordance above each type declaration and above the
  closing brace/enum list where `Add field`/`Add enum value` is valid. The
  affordance is a WebView/editor decoration or CodeLens command, not literal
  editable source text, and is hidden for unsupported locations.
- Keep function source actions intact. Type source files remain readonly and
  user-owned C++ outside `ghidra/functions`/`ghidra/types` keeps all Ghidra
  actions disabled.

### 5.3 React type browser and dialogs

**Files:**

- New `webview/src/types/` modules for type state, validation, impact display,
  and drag/reorder utilities.
- New components under `webview/src/components/`, for example
  `TypeEditorDialog.tsx`, `StructureEditor.tsx`, `EnumEditor.tsx`,
  `TypedefEditor.tsx`, `FunctionSignatureEditor.tsx`, `TypeFileEditor.tsx`,
  and `TypeFieldRow.tsx`.
- `webview/src/components/App.tsx`, `GlobalEntitySearch.tsx`, and shared
  `webview/src/components/ui/` controls as needed.
- `webview/src/state/store.ts` for type detail/cache, file bindings, mutation
  state, conflict recovery, and source-version refresh.

**Dialog behavior:**

- **Structure/union:** editable name/path/comment/size/alignment/packing;
  ordered rows for field name, offset, byte length, type, bit range, comment;
  add/duplicate/delete/replace field; drag rows to reorder; explicit offset
  editing; cycle/overlap/layout diagnostics; impact preview; Save/Cancel.
- **Enum:** editable name/path/underlying size/signedness/comment; add/edit/
  delete/reorder value rows with name, signed value, and comment; duplicate
  names rejected, duplicate numeric values allowed; source map opens the exact
  member.
- **Typedef:** editable alias name/path/comment/target type and optional
  pointer/array shape; show resolved size and dependents; reject missing/cyclic
  target.
- **Function signature:** editable name/path/comment/return type/calling
  convention/varargs/no-return/inline; ordered parameter rows with drag/drop,
  names/types/storage/comments; add/delete/duplicate/reorder; validate ABI and
  return type.
- **Type file:** create/rename/delete file, choose ordered type membership,
  drag types between files, show readonly path and generated status. A file
  with multiple types renders them sequentially.
- All dialogs show backend validation errors inline, disable Save during a
  mutation, use an expected revision, and reload authoritative detail after a
  conflict or source notification.

Use accessible native buttons/labels, keyboard reorder alternatives to drag,
and responsive layouts for narrow WebView panels. Do not add a second state
store or client-side authoritative type graph.

### 5.4 Frontend tests

- Contract/type guards: DTO acceptance, signed enum string values, malformed
  patches, missing optional fields, and backward-compatible summaries.
- WebView unit tests: each dialog's validation and Save payload, structure drag
  reorder, explicit offset edits, enum duplicate numeric values, typedef target
  changes, function-signature parameter reorder, file-binding reorder, inline
  add affordance visibility, mutation busy/conflict/error states, source refresh
  race handling, and readonly messaging.
- Extension host tests: command enablement for type/field/file contexts,
  routing to the correct dialog, mutation result handling, source/changed
  reconciliation, and generated `.h` readonly configuration.

## 6. Mock Synchronization

**Files:**

- `../binary-recode-vscode/backend-mock/include/model.hpp`.
- `../binary-recode-vscode/backend-mock/src/model.cpp`.
- `../binary-recode-vscode/backend-mock/src/main.cpp`.
- `../binary-recode-vscode/backend-mock/tests/` and its CMake files.

The mock must implement the same wire contract and observable lifecycle, while
remaining synthetic and deterministic. It must:

- model complete type families, enum members, function signatures, comments,
  stable child IDs, revisions, dependency impacts, and type-file bindings;
- render all bound types sequentially in readonly `.h` files with exact source
  maps and insertion slots;
- implement every type read/create/update/delete/file/impact method and emit
  `source/changed` only after successful publication;
- update function signatures, fields, search records, source references, and
  generated files from the same mock graph;
- preserve all existing fixture IDs and existing mock E2E semantics unless a
  contract addition requires an explicitly tested compatible field;
- test malformed requests, stale revisions, invalid layout/cycles, atomic
  failures, notification payloads, and mock restart/reopen behavior.

Do not copy the mock model into the native backend. The two implementations
must converge at the TypeScript wire contract, not share mutable code/state.

## 7. E2E Scenarios

Add a separate type-focused suite while keeping current mock suites intact.

### 7.1 Mock E2E

Create/open the deterministic project, verify `ghidra/types` contains readonly
headers and multiple type kinds, then:

1. Right-click the types folder and create a new struct header/type.
2. Open the structure dialog, add fields, edit names/types/offsets, drag rows,
   save, and verify regenerated source plus source map.
3. Open the struct `.h`, use the inline Add Field affordance, save another
   field, and verify the header remains readonly.
4. Edit enum values, typedef target, and function-signature parameters through
   their dedicated dialogs, including reorder and validation failure paths.
5. Move two types into one file and verify sequential declarations and stable
   navigation/search results.
6. Rename a dependent type and verify affected function headers/sources and
   all changed/invalidated paths.
7. Reopen/reload the project and verify edits survive mock persistence.

### 7.2 Real backend E2E

Extend the opt-in real runner from
`e2e/real-backend-smoke.test.ts` or add
`e2e/real-type-editor.test.ts`. It must validate environment variables and the
fixture through `BINARY_RECODE_BACKEND_PATH`, build the prescribed backend target,
create an isolated project, run native analysis, and assert that canonical
types/file bindings exist before editing. Then run at least one complete
struct edit, one enum or typedef edit, one signature edit, file binding with
multiple types, source notification, readonly attributes, search/source-map
navigation, and restart/replay. If a native source cannot produce a type for a
fixture, the backend must return a documented unsupported diagnostic and the
test must mark that capability explicitly rather than silently using mock data.

Existing `native.test.ts`, `listing-flow.test.ts`, `global-search.test.ts`, and
`project-onboarding.test.ts` remain unchanged in meaning and continue to run
against the mock.

## 8. Documentation and Build Integration

- Add/update `README.md` and `GHIDRA_PORT.md` for every new C++ module or
  subdirectory, with links to all source/tests/configuration and the original
  Java contracts listed in section 1.4.
- Update `core/README.md`, `runtime/README.md`, relevant `CMakeLists.txt`,
  root `README.md`, and `BACKEND_FRONTEND_INTEGRATION_PLAN.md` only where the
  actual integration boundary changes. Keep `/docs` for the Java Ghidra
  project; document the C++ type editor beside its C++ module.
- Add GoogleTest targets and CTest registration for domain validation, event
  serialization/replay, projection/query, source generation, RPC, and mock
  parity as appropriate. Every feature module has its required `tests`
  directory and comments.
- Use vcpkg for any dependency; no manual third-party parser or GUI package.
- Run C++ formatting and `tidy.bat <module> --check` through repository
  wrappers. Use `build.bat` focused modes, then `NEW\build.bat all` for the
  final integration check. For frontend use the repository's `pnpm` build,
  unit, integration, and focused E2E scripts.
- Verify `GHIDRA_INSTALL_DIR`, `GHIDRA_SOURCE_DIR`, `BINARY_RECODE_BACKEND_PATH`, and
  `BINARY_RECODE_VSCODE_DIR` before builds/tests; never commit their values.

## 9. Ordered Implementation Gates

1. **Plan gate:** this document is reviewed against all referenced source
   paths; no implementation changes are made before this gate.
2. **Domain gate:** complete values, validation, stable IDs, and commands pass
   focused backend tests for all five editable families plus pointer/array and
   union layouts.
3. **Event/replay gate:** complete type snapshots, removal/invalidation,
   atomic batches, revision conflicts, restart, and migration tests pass.
4. **Projection gate:** in-memory/SQLite type queries and impact/dependency
   indexes agree after load, mutation, replay, and analysis.
5. **Source gate:** type file creation, multi-type binding, deterministic
   generation, complete source maps, readonly attributes, stale cleanup, and
   notification ordering pass.
6. **RPC gate:** every contract method works against the native executable;
   malformed/stale/unsupported requests have exact documented errors.
7. **Mock parity gate:** mock implements every new method and existing mock
   tests remain green; contract probes compare meaningful native/mock shapes.
8. **Frontend gate:** typecheck/build, WebView/extension tests, dialog tests,
   host context/menu tests, and source-refresh race tests pass.
9. **Mock E2E gate:** the complete type editor flow passes with readonly files,
   drag/reorder, inline actions, dependent regeneration, and reopen.
10. **Real E2E gate:** opt-in real fixture flow passes or reports explicit
    unsupported native capabilities with preserved artifacts; it must not fall
    back to mock data.
11. **Final gate:** focused C++ build/test, formatting/tidy checks, frontend
    validation, full `NEW\build.bat all`, final diff review, and documentation
    link verification are recorded as `PASS`, `FAIL`, or `NOT RUN`.

## 10. Verification Checklist Before Implementation Starts

- [x] Existing integration plan and backend/frontend/mock source paths were
  inspected.
- [x] Existing native type domain/event/query gaps were confirmed in source.
- [x] Existing mock type rendering and mutation limitations were confirmed.
- [x] Existing frontend readonly, source-map, context-menu, dialog, and E2E
  infrastructure were confirmed.
- [x] Original Ghidra `DataType`, `Structure`, `Enum`, `TypedefDataType`,
  `FunctionDefinition`, and `DataTypeManager` contracts were inspected.
- [x] The implementation order separates domain/event/projection/source/RPC,
  mock parity, frontend dialogs, and E2E gates.
- [x] Every user-visible requirement has a planned backend and frontend owner:
  `ghidra/types` generation, readonly headers, type-file binding, right-click
  actions, inline add affordances, structure/enum/typedef/signature dialogs,
  events/projections/synchronization, and tests.
- [x] No hard-coded local environment values are included in the plan.

After this checklist, implementation may begin at gate 2. If implementation
reveals a contract or native-runtime constraint not visible in the analysis,
update this document with source evidence and revise the relevant gate before
continuing.

## 11. Implementation Verification Log

- [x] Native `build.bat core` and focused core tests pass, including complete
  type snapshot/file event codec tests.
- [x] Native `build.bat rpc --no-test` passes with type routes, projection
  queries, source generation, atomic type/file create batch, and response-after-
  publication source notifications.
- [x] Native `build.bat all` passes: 57 CTest tests passed, including
  `core_domain_tests`, `recode_runtime_rpc_tests`, `ghidra_backend_smoke`, and
  project/integration tests.
- [x] Native framed smoke against `recode-backend.exe` creates
  `ghidra/types/player.h` and `primitives.h`, returns file-level `fileId` and
  ordered `typeIds`, and exits cleanly.
- [x] Native read-only clang-tidy checks ran through `tidy.bat core --check`
  and `tidy.bat rpc --check`; all module consumers were skipped by the
  repository's documented MSVC `.ifc` limitation, with no reported failures.
- [x] Mock CMake build and CTest pass; mock type methods, revision rejection,
  multi-type rendering, source maps, and notifications are covered.
- [x] Frontend contracts build, full typecheck, lint, unit suite (87 tests),
  and focused data editor tests pass.
- [x] Mock VS Code E2E type flow passes: create a new type in a new header,
  add a field, then reopen and edit existing struct, enum, typedef, and
  function-signature declarations from their generated source. The suite
  verifies RPC saves, repeated panel targeting, and generated-source
  synchronization.
- [ ] Real-backend type editor E2E is not yet run; current real smoke does not
  build/drive the complete type lifecycle.
- [ ] Native/mock persistence-after-new-process, normalized child SQLite
  indexes, analyzer/PDB type promotion, undo/redo, and complete owner-type
  search navigation remain partial and are intentionally not marked complete.
