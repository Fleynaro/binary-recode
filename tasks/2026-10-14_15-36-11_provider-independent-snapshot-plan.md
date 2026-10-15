# Provider-Independent Function Test Snapshots: Implementation Plan

## User intent and requirements (English)

In the same worktree, prepare a detailed Markdown plan only. Do not write implementation code yet.

We want a second implementation of function test snapshot creation that is simpler and more efficient. Create a new snapshot service under services and a new core contract analogous to core/contracts/trace_test_snapshot.cppm. The service must use core/contracts/debugger.cppm to observe execution and read state. This is a central architectural change: snapshot recording must not depend on TTD or a specific debugger implementation. Any provider that implements the required debugger capabilities should be usable. Extend the portable debugger contract if necessary.

For a function X, the complete structure of the state to capture is determined beforehand by other analysis services, such as DFG analysis. The snapshot service receives this structure in finished form and performs no Low P-code analysis, Sleigh decoding, proof construction, or data-flow analysis. A schema can describe a path such as RCX -> add 0x8 -> load an eight-byte pointer -> add 0x10 -> load four bytes. Schemas must also support arrays. If an array has no known length, capture a configurable number of elements, for example 10 or 20.

At the first instruction of X, read the state described by its ENTER schema and create a BASE snapshot. Resolve and retain the concrete memory addresses reached by the schema. Later register values and pointer paths may change, so subsequent checkpoints must reread these saved addresses rather than traverse the original paths again.

The caller supplies the addresses of CALL instructions in advance. Before each relevant CALL, reread X's tracked memory and save only the values that changed since the preceding checkpoint. Also capture the callee's own ENTER schema before executing the call. After the callee returns, capture its LEAVE schema, including return registers such as RAX or XMM0, and reread X's tracked memory again. Store this second target-state change as the callee effect. Callees without a supplied capture specification may simply be stepped over.

These snapshots are for testing replacement implementations of the original functions. Tests reconstruct X's entry state and execute the compiled replacement. Selected callees are mocked rather than executed. At a mock boundary, verify that X's current memory matches its recorded pre-call state, verify the callee's own inputs and identify the expected mock, apply the state changes recorded immediately after that callee, and return its recorded result. A mismatch must fail the test.

At X's return boundary, capture its LEAVE schema. It is usually small and includes the return value in RAX or XMM0. ENTER and LEAVE are separate because values that exist only at function completion do not belong in the entry snapshot. X's ENTER schema is also reused for the intermediate target checkpoints.

ENTER state is not limited to formal parameters. It covers all memory read or written by X, including object fields, pointer chains, writable buffers, and globals. The schemas must distinguish read and write access. ENTER/LEAVE terminology is preferable to input/output when that makes these responsibilities clearer.

Design the schemas accepted by the service and the JSON format of the recorded snapshots. Plan 15 varied fixture/test scenarios, progressing from simple to demanding, including independently implemented strlen and qsort, arrays, and class-object operations. Put fixture functions in a cppm module and compile them into an executable. Tests should locate the selected function by name, supply explicit ENTER/LEAVE and callee schemas, record JSON, and compare the complete generated JSON text with the expected text rather than checking only selected fields. The same scenarios should exercise isolated replay and mocks.

Investigate the current implementation under services/debugger/win_ttd/analysis and docs/TTD_FUNCTION_SNAPSHOT_LIFECYCLE.md. Account for relevant lifecycle and correctness requirements not explicitly mentioned above. This document is a design and implementation plan; implementation is a subsequent task.

## 1. Design outcome and scope

The new service will be a schema interpreter and an execution-boundary coordinator. Its work is: validate the supplied schema, bind addresses at declared boundaries, read bytes and registers through a debugger session, calculate deltas, and return a portable record.

There will be no dependency on a decompiler, DFG engine, Sleigh decoder, Low P-code, native TTD interfaces, or the old proof pipeline in the new service target. An upstream producer owns the accuracy and completeness of the supplied memory/call schemas. The recorder checks their structural validity and the observed boundaries; it cannot establish that a schema describes every access made by arbitrary machine code.

The initial executable test adapter will target the repository's existing Windows x64 C++ ABI. That is an adapter scope, not a restriction imposed on the provider-independent capture model. A different architecture can provide different register names, pointer width, byte order, and argument/return bindings without changing the recorder algorithm.

The current TTD implementation remains available as a separate implementation. The new JSON format has its own discriminator and version so the existing schema-v1 records and SDK runner remain unambiguous.

This plan deliberately distinguishes:

- **Capture schema:** externally supplied recipes for where and how to read state.
- **Bound capture plan:** transient concrete addresses, extents, and read jobs for one invocation.
- **Recorded snapshot:** portable entry state, ordered call checkpoints/effects, and final expectations.
- **Test adapter:** maps recorded arguments, objects, globals, callbacks, and results to compiled C++.

## 2. Findings from the current implementation

| Existing source | Relevant behavior and design consequence |
|---|---|
| [debugger contract](../core/contracts/debugger.cppm) | IBaseDebugSession already reads registers, memory, modules, symbols, and thread identity. Live and replay execution methods are separate; the new recorder needs a common, precisely specified execution capability. |
| [debugger values](../core/domain/debugger.cppm) | RegisterValue preserves raw bytes and byte order. MemoryReadResult preserves short-read information. A successful Result alone does not mean a complete read. |
| [replay values](../core/domain/replay.cppm) | Positions are opaque. Never synthesize a replay position by adding one to its numeric components. |
| [TTD session](../services/debugger/win_ttd/win_ttd.cppm) | Step Over already tracks selected-thread call/return depth; Step Out likewise handles nesting. Continue-to-breakpoint remembers the last stop to avoid reporting the same instruction repeatedly. The adapter currently has no asynchronous event sink. |
| [current lifecycle document](../docs/TTD_FUNCTION_SNAPSHOT_LIFECYCLE.md) | Preserve entry/exit pairing, ordered mocks, normalized pointers and aliases, bounded reads, failure on incomplete execution, deterministic serialization, and isolated test execution. Replace its proof-derived memory selection with supplied schemas. |
| [current snapshot model](../core/domain/function_test_snapshot.cppm) | Useful vocabulary for normalized object/code identities and validation; the new delta timeline should not be forced into the old effect-only format. |
| [existing SDK context](../sdk/patch/snapshot_test_context.cppm) and [runtime](../sdk/patch/snapshot_test_runtime.cppm) | Compiled replacements run directly; original module addresses are metadata, not callable targets. Reuse scoped routing, aligned arenas, typed dispatch, and callback trampolines where their contracts fit. |
| [current replay](../services/debugger/win_ttd/analysis/trace_test_snapshot_replay.cppm) | Concrete process addresses, call-frame ownership, and memory queries have different lifetimes from portable snapshots. The new bound-address cache must remain invocation-local. |
| [shared text snapshot helper](../tests/report_snapshots.cppm) | Compares full text but is documented for Markdown and creates a missing baseline in VERIFY mode. JSON acceptance tests must require an existing expected file or literal; missing expectations must fail. |

The lifecycle document contains stale statements about callback arguments, imported calls, and skipped argument checks. Current source supports callback identities and selected Kernel32/KernelBase signatures; the SDK rejects unverified omitted arguments. The new design follows current source behavior for these points. Updating that document is an implementation documentation step, not a prerequisite for this planning artifact.

## 3. Proposed modules and responsibilities

All paths below are planned additions unless explicitly identified as existing.

~~~text
core/
  domain/test_snapshot_schema.cppm       Supplied paths, ABI bindings, extents, call-site descriptions
  domain/schema_function_snapshot.cppm   Portable BASE/delta/call/LEAVE values and invariants
  domain/debugger_execution.cppm         Portable stop/frame/lease/capability values
  contracts/test_snapshot_recorder.cppm  ITestSnapshotRecorder
  contracts/debugger_execution.cppm      Optional IDebugExecutionControl facet
  contracts/debugger.cppm                Exposes the optional facet from IBaseDebugSession

services/test_snapshots/
  README.md
  CMakeLists.txt
  build.bat
  snapshot_recorder.cppm                 Boundary state machine; one primary recorder class
  schema_binder.cppm                     Validates recipes and creates bounded read jobs
  state_capture.cppm                     Exact reads and normalized object/reference values
  state_delta.cppm                       Exact byte/reference differences
  snapshot_json.cppm                     Strict parser/validator and canonical serializer
  factory.cppm                          Provider-independent construction
  schemas/
    README.md
    capture-schema.schema.json
    function-snapshot.schema.json
  tests/
    README.md
    CMakeLists.txt
    snapshot_recorder_tests.cppm
    snapshot_json_tests.cppm
    snapshot_provider_tests.cppm
    snapshot_fixture_functions.cppm
    snapshot_fixture_main.cpp
    fixture_manifest_builder.*          MSVC/PDB/listing preparation outside the recorder
    expected/
      README.md
      01_scalar.json ... 15_qsort.json

sdk/patch/
  schema_snapshot_test_runtime.cppm      New-format loader/checkpoint dispatcher
  tests/...                             New-format replay and negative regressions
~~~

Use existing core Result, Task, OperationContext, Address, Bytes, and debugger values. Re-export the new modules through the existing core aggregates and register them in core/services CMake. Use the existing vcpkg nlohmann-json and GoogleTest packages. No new dependency is currently justified.

Each newly created C++ directory gets its own English README with parent/child/source/build/test references. Classes follow the repository's one-primary-class-per-module rule. This is a new native feature, not a Ghidra port.

ITestSnapshotRecorder will accept an already opened, exclusively controlled IBaseDebugSession plus a prepared request and OperationContext. Its result contains an immutable snapshot or a structured failure. It does not launch a specific recorder, open a TTD trace by itself, inspect a project model, or choose memory schemas.

Runtime composition selects/opens the provider, obtains the session lease, schedules work, and persists the serialized result through an atomic artifact writer. Tests can serialize and write directly under the build tree. The new service does not write event-store or database state.

## 4. Terminology and observation phases

| Term | Meaning |
|---|---|
| TARGET_ENTER | X is stopped before its first instruction. Capture entry ABI bindings and bind its tracked memory. |
| BASE | Values of the target's tracked memory at TARGET_ENTER. Includes both read and write regions named by the schema. |
| BEFORE_CALL | X is stopped before executing one supplied CALL instruction, in the selected target activation. |
| CALLEE_ENTER | Callee input observation at BEFORE_CALL, using the declared caller-before-call ABI coordinates. |
| AFTER_CALL | The exact dynamic callee activation has returned, and no instruction in X's continuation has executed. |
| CALLEE_LEAVE | Callee outputs observed at AFTER_CALL. Memory output recipes normally refer to bindings saved at CALLEE_ENTER; return registers are fresh reads. |
| TARGET_LEAVE | X is stopped before its selected RET. Read its declared LEAVE values and its final tracked memory, then confirm normal frame exit. |
| callerDelta | Target memory changes from the preceding target checkpoint to BEFORE_CALL. The replacement must produce these changes. |
| effect | Target memory changes from BEFORE_CALL to AFTER_CALL. The mock applies these changes. |
| finalDelta | Target changes from the last AFTER_CALL checkpoint (or BASE) to TARGET_LEAVE. The replacement must produce these changes. |

Entry scalar/register argument values are frozen argument bindings. They are not reread as target-state checkpoints: X's RCX/RDX/etc. may legitimately hold unrelated values later, and compiled C++ does not preserve its original register allocation. Only bound memory participates in X's intermediate memory deltas.

## 5. Input request and capture schemas

### 5.1 Request envelope

The request contains these typed fields:

| Field | Contract |
|---|---|
| target | Stable logical function key, entry selector, ENTER/LEAVE schema IDs, explicit RET site descriptors, and schema revision/fingerprint. |
| abi | Architecture, pointerBytes, byteOrder, callingConvention, and explicitly typed argument/result bindings. No prototype inference. |
| schemas | Named CaptureSchema definitions, including X and every modeled callee. |
| callees | Stable function keys, supplied symbol/module-RVA selectors, and callee schema IDs. |
| callSites | Stable site key, exact CALL selector, exact continuation selector, mode, and either a known callee or a supplied target-address expression/candidate table. |
| selection | Selected process/thread and which invocation to record. Thread identity is session-local, not a portable pointer or mock key. |
| assurance | The upstream declaration of schema completeness and the provider/caller concurrency policy. |
| limits | Configurable fallback array count and hard caps for elements, memory, paths, objects, calls, execution work, and duration. |

Selectors are either module key plus symbol, or module key plus RVA. Absolute debug addresses are resolved into the bound plan and are not written into the portable snapshot. Modules are resolved again for each invocation/load lifetime, so unloading/reloading an image invalidates old bindings.

The additional explicit RET/continuation metadata is intentional. A list of CALL addresses alone cannot identify every exit of X or guarantee an AFTER_CALL stop. Upstream metadata supplies RET sites, continuation addresses, and any later tail-transfer descriptors. The snapshot service does not decode them with Sleigh.

A missing callee specification defaults to mode passthrough. It executes the real call during recording through provider Step Over and emits no mock entry. Such calls need an explicitly permitted deterministic replacement/helper in isolated tests, or the invocation cannot claim fully isolated replay. The recorder never skips a CALL by moving IP past it without executing its original behavior.

### 5.2 CaptureSchema vocabulary

Each CaptureSchema has a stable ID and three collections:

- **objects:** bounded allocations/regions, their address recipes, extent, alignment, and null policy;
- **bindings:** named scalar, object-pointer, or function-pointer ABI values, with explicit type and location;
- **cells:** memory fields or repeated array elements, with an object, offset, width, encoding, stride/count, and read/write roles.

An AddressExpression consists of a root and ordered steps. Roots are a register, a module symbol/RVA, or an object already bound at a named earlier boundary. A step adds a checked signed offset or reads a pointer of exactly pointerBytes bytes and uses it as the next address. A final scalar read is a cell, not an ambiguous pointer dereference.

For the user's example:

~~~text
RCX -> +0x8 -> pointer_load:8 -> +0x10 -> value_load:4

object outer: base = register(RCX), extent >= 16
object child: base = register(RCX) + 8, dereference(pointerBytes=8), extent >= 20
cell child_link: outer + 8, pointer encoding
cell child_value: child + 16, width 4, declared read/write roles
~~~

The pointer field child_link is also captured as a normalized reference. Capturing only child_value would give the test no way to reconstruct outer -> child. The schema producer must supply this pointer scaffold; the recorder does not infer it from an eight-byte load.

Register locations specify register name, byte offset, and width. Stack argument bindings specify an offset relative to the declared observation boundary's stack pointer. Bound-object locations explicitly refer to saved earlier objects and remain valid if volatile registers change.

### 5.3 Arrays and extents

An array is a cell with element width, count expression, and stride. Contiguous raw arrays can be read/serialized as one packed byte sequence; strided fields read only each selected element, excluding gaps/padding. Pointer arrays use normalized reference elements.

Supported count expressions are deliberately small:

1. fixed count, including zero;
2. an unsigned scalar binding captured at a specified boundary, with a declared maximum;
3. configuration default_array_elements, with default 20 and a hard cap.

An object extent is a fixed byte count or a checked count-times-stride product. No general expression evaluator or symbolic index analysis is needed. Explicit counts are authoritative; the fallback is used only where the producer explicitly selects it. Overflow, negative scalar counts, and an exact count over the cap fail rather than silently truncate.

An unknown-length array captured with N elements is a bounded observation window. The file records that assurance; N does not prove that the original function stayed in the window. The strlen fixture supplies a terminator inside its configured window and deterministic trailing bytes. An upstream producer may certify a complete bound for other invocations.

### 5.4 Access roles and initialization

Every cell declares read and write booleans, and at least one must be true. Mixed-role fields are split into cells. Roles describe the supplied observable contract for X's invocation, including declared callee changes.

BASE captures all declared target cells, including write-only ones, because the user requires the full entry state and pre-call checkpoints. Replay initializes them with their recorded entry values. It never initializes them with finalDelta, LEAVE values, or post-call effects.

This differs from the current recorder's read-before-write selection. Fixtures initialize write-only fields to deterministic sentinels. Equality of entry/final bytes cannot prove that a transient write happened; this boundary recorder checks values, not every instruction's write history.

### 5.5 Nulls, aliases, pointer retargeting, and object lifetime

- A null pointer is a distinct normalized value. onNull=absent can omit an optional object's cells; required paths fail on null.
- Shared roots and interior pointers normalize to one allocation identity plus offset. Allocation extents/containing roots are supplied. Do not merge unrelated adjacent regions by guessing.
- Identical views caused by aliases are canonicalized once, and overlapping physical reads are shared. Scoped target/callee views may have different widths or read/write roles, such as a writable array and a read-only comparator element. Their bytes/references must agree at the same observation boundary. Contradictory encodings or partially overlapping undeclared allocations are rejected.
- Bind X's memory addresses once at TARGET_ENTER. If a pointer field later changes, record that field's normalized reference change while continuing to sample the original bound objects.
- To observe two possible referents, declare both objects and their extents in advance. A pointer retarget does not silently rewalk the entry path and replace the observation set.
- Callee schemas bind their own pointers at BEFORE_CALL. Callee memory outputs refer to those saved bindings unless explicitly declared as fresh result observations.
- Call-local memory can be declared in a callee schema even if it is not target entry memory. The test adapter binds such an object to the actual mock pointer argument, verifies its entry bytes, and applies only declared callee writes. It does not prepopulate a caller-created stack local with its expected contents.
- A pointer to a newly allocated object needs an explicit late-binding/allocation recipe in the supplied schema. Automatic heap/object discovery is out of scope. The first implementation rejects an unknown escaped reference; a later explicit mock-return allocation extension can add it without analysis.

### 5.6 Call descriptors and externally prepared metadata

Each CallSiteDescriptor contains key, address, continuation, and mode. In mode mock it also contains a callee key or targetExpression plus candidate callee keys. Each CalleeDescriptor contains key, address selector, enterSchemaId, leaveSchemaId, and typed adapter identity. Repeated executions of one static site reuse the descriptor and create new ordered call records.

The observation phase belongs to the schema binding: target entry, caller_before_call, or caller_after_call. A memory LEAVE schema normally uses a bound_object root referring to the corresponding ENTER schema. Fresh roots from RAX/XMM0 are explicit result bindings; they do not replace the saved ENTER pointers.

Supply returnSites as stable site keys plus exact address selectors. Function exit/frame ownership is still validated by the provider; hitting another activation's RET address is not target completion. Tail transfers require separate descriptors and are not disguised as ordinary returns.

The binding manifest is prepared outside the recorder. It maps stable function/site/global keys to the selected build's symbol or RVA selectors and describes the actual argument/return ABI. It is not serialized as loaded addresses in the snapshot. This contract avoids deriving any CALL/RET address, function prototype, field route, or dynamic data-flow fact inside the recording service.

Here are complete callee schemas for the mutate_helper in section 8.4. The saved bound_object root in LEAVE is the essential point: output memory still belongs to the pre-call object, even if RCX was clobbered. A reference to helper.enter selects the current dynamic call instance of that schema, not an earlier execution of the same site.

~~~json
[
  {
    "id": "helper.enter",
    "objects": [
      {
        "id": "state",
        "base": { "root": { "kind": "register", "name": "rcx" }, "steps": [] },
        "extent": { "kind": "fixed", "byteSize": 8 },
        "alignment": 4,
        "onNull": "error"
      }
    ],
    "bindings": [
      {
        "id": "arg.state", "role": "argument", "argumentIndex": 0, "typeId": "State*",
        "encoding": "data_pointer",
        "location": { "kind": "register", "name": "rcx", "byteOffset": 0, "width": 8 }
      },
      {
        "id": "arg.delta", "role": "argument", "argumentIndex": 1, "typeId": "i32",
        "encoding": "bytes",
        "location": { "kind": "register", "name": "rdx", "byteOffset": 0, "width": 4 }
      }
    ],
    "cells": [
      {
        "id": "value", "objectId": "state", "offset": 0, "elementWidth": 4,
        "encoding": "bytes",
        "repeat": { "count": { "kind": "fixed", "value": 1 }, "stride": 4 },
        "read": true, "write": true
      }
    ]
  },
  {
    "id": "helper.leave",
    "objects": [
      {
        "id": "state",
        "base": {
          "root": { "kind": "bound_object", "schemaId": "helper.enter", "objectId": "state", "offset": 0 },
          "steps": []
        },
        "extent": { "kind": "fixed", "byteSize": 8 },
        "alignment": 4,
        "onNull": "error"
      }
    ],
    "bindings": [
      {
        "id": "return", "role": "result", "typeId": "i32", "encoding": "bytes",
        "location": { "kind": "register", "name": "rax", "byteOffset": 0, "width": 4 }
      }
    ],
    "cells": [
      {
        "id": "value", "objectId": "state", "offset": 0, "elementWidth": 4,
        "encoding": "bytes",
        "repeat": { "count": { "kind": "fixed", "value": 1 }, "stride": 4 },
        "read": false, "write": true
      }
    ]
  }
]
~~~

## 6. Portable debugger execution contract

### 6.1 Existing operations that can be reused

Use IBaseDebugSession register/memory/module/symbol inspection. Existing live breakpoints/continue/Step Over and replay continue_to_breakpoint/step_over/step_out provide most provider machinery. Their different result types and incompletely shared phase/ownership semantics should be normalized by the debugger layer.

Do not rely on poll_events/set_event_sink for correctness: the current standalone TTD adapter explicitly reports those operations unsupported.

### 6.2 Optional common execution-control facet

Add a portable optional IDebugExecutionControl facet to the debugger contracts, exposed by IBaseDebugSession through an accessor with a default unsupported result. This avoids RTTI/provider-name branches in the recorder and avoids making every existing debugger implementation immediately promise unsupported capabilities.

| Proposed operation/value | Required semantics |
|---|---|
| capabilities | Explicit support for pre-instruction stops, selected-thread call completion, owner-frame tracking, normal return confirmation, coherent inspection, cancellation, and optional batch reads. |
| execution lease | Exclusive cursor/control ownership for capture; RAII release and cleanup. Inspection/control refer to the same session identity. |
| StopToken | Opaque session/epoch/thread/frame token and boundary kind. Invalid after any execution/seek; no provider-native position arithmetic. |
| continue_to_boundary | Run to a supplied entry/CALL/RET address in the requested thread/activation, or return a typed exceptional/end/cancel stop. |
| step_over_call | From BEFORE_CALL, execute the exact call activation and stop at its supplied continuation after return, before a caller instruction executes. Nested same-address returns cannot complete it early. |
| finish_frame | Execute the stopped RET and confirm normal exit from the selected target activation without executing caller code. |
| read_state | Read requested register slices and memory ranges at one valid StopToken, with explicit partial-read results and one coherent provider state. |

Keep normal inspection methods source-compatible. The new facet delegates to the existing provider control/inspection APIs and supplies stronger stop/lease checks. Batch memory reads are an optional optimization; a coherent stopped-session fallback can perform the existing exact read_memory calls.

For live providers, isolate temporary breakpoints from user breakpoints and restore them on every exit. For replay providers, preserve replay ordering and selected-thread identity. A session lease prevents unrelated RPC/UI actions from seeking or resuming during a capture.

Existing mutating session methods, including legacy seek/resume/thread selection, must honor the lease too; protecting only the new facet would still allow the cursor to move underneath a coherent read. Provider adapters enforce this at their shared control boundary.

Before claiming a provider supports this facet, add conformance cases for entry phase, re-hitting a looped CALL, exact call-return phase, recursive return PCs, selected-thread stops, partial reads, cancellation, and cleanup. A generic stack_trace frame level or a return PC alone is not a sufficient dynamic activation identity.

### 6.3 ABI phase rules

CALLEE_ENTER is observed before CALL in the caller. For Windows x64, the fifth argument is ordinarily at caller RSP+0x20 there, while the old TTD callee-entry callback sees it at RSP+0x28 after the return-address push. The schema explicitly names its phase and offsets; the recorder must not copy old callback offsets into the new before-CALL model.

Register slices are explicit: a 32-bit return uses the low four bytes of RAX, a float uses four bytes of XMM0, and a double uses eight. The recorder stores bits. The C++ test adapter materializes typed values and returns them through its own compiler ABI.

Direct/indirect callee identity comes from supplied metadata. For indirect calls, the producer supplies a target-address expression and allowed callee table; the recorder evaluates that expression at BEFORE_CALL. Vtable/code-pointer cells and callback arguments have explicit code encoding. Raw eight-byte fields are never guessed to be executable pointers.

An external-module callee uses the same declared schemas and identity table as a same-image callee. The new recorder has no hard-coded Kernel32 API allowlist. Upstream/provider binding resolves imports, forwarded symbols, and current module load addresses; opaque OS resources or hidden TLS/global effects still need explicit schemas/adapter semantics if isolated replay depends on them.

## 7. Recording algorithm

~~~text
validate prepared schemas and execution capabilities
acquire exclusive session control and bounded operation budget
resolve current module/symbol selectors
stop at TARGET_ENTER on the selected thread
create the dynamic target-frame token
capture entry argument bindings
bind object graph and tracked leaf addresses
read BASE; previous_target_state = BASE

repeat:
    run to next supplied CALL or RET in this target activation
    if modeled CALL:
        pre = reread target's pinned memory jobs
        callerDelta = diff(previous_target_state, pre)
        bind/capture callee ENTER at BEFORE_CALL
        execute original call with exact Step Over
        verify returned activation, thread, continuation, and valid stop phase
        capture callee LEAVE; reread target pinned memory as post
        effect = diff(pre, post)
        append ordered call record
        previous_target_state = post
    if passthrough CALL:
        Step Over normally; do not emit a mock record
    if target RET:
        final = reread target pinned memory
        finalDelta = diff(previous_target_state, final)
        capture target LEAVE
        execute/confirm normal frame exit
        validate complete portable record
        return record

always restore owned session resources and release the lease
~~~

Capture each boundary's needed registers once. Bind pointer dependencies in topological order; cycle, overflow, null, width, and extent checks are schema interpretation, not program analysis. Coalesce only adjacent requested read intervals without spanning unmapped gaps. Reuse shared reads between target and callee observations at the same stop.

For an exact read, requested size, transferred size, and returned byte-buffer size must all equal the declared range. Do not trust a nominally successful provider result with a short payload.

No instruction-by-instruction loop is required in the service. Breakpoint/native execution advances between supplied boundaries. A provider may internally traverse a recorded timeline, but it does not send every instruction or memory access into the snapshot algorithm.

Errors return typed diagnostics containing phase, schema/cell/site ID, and bounded remediation. Required partial memory reads, exceptions, trace end, missing RET, timeouts, unexpected module lifetime changes, and a wrong selected frame produce no runnable JSON file. Failed artifacts can be diagnostic reports under the build tree, never successful snapshots with invented zeros.

The guarantee is boundary-value correctness for the supplied observation scope. It cannot detect an unlisted memory access, a transient change reverted between checkpoints, or a shared-thread write that is not independently excluded/audited. Record schemaCoverage=declared_complete or bounded_window and concurrency=isolated or unchecked_shared; do not automatically assert hermetic=true from a successful read.

## 8. Portable snapshot format and delta rules

### 8.1 Top-level record

The new format discriminator is recode.schema_function_snapshot, initially version 1. Its normative JSON Schema is in Appendix B.

| JSON field | Meaning |
|---|---|
| targetKey, schemaId, schemaFingerprint | Stable logical target and supplied contract identity. The fingerprint covers ABI/schema semantics, not ASLR addresses or recording timestamps. |
| abi | Architecture, byte order, pointer width, and explicit calling-convention identity. |
| assurance | Declared schema coverage and concurrency assurance; no fabricated general hermeticity proof. |
| arguments | Target entry bindings, including scalar bits and normalized object/code references. |
| layout.objects | Bounded allocations, sizes, alignment, and arena versus actual-call-argument ownership. |
| layout.aliases | Named schema/global views mapping to one object ID plus offset. |
| layout.cells | Address-free memory coordinates, array count/stride/width, encoding, and read/write roles. |
| layout.targetCells | The exact memory set frozen for X at TARGET_ENTER. |
| base | Initial values of those target cells. |
| calls | Ordered mock records, each with callerDelta, calleeEnter, calleeLeave, and effect. |
| finalDelta | The target's own changes after the last recorded mock until TARGET_LEAVE. |
| leave | Target LEAVE bindings and any explicit LEAVE memory observations. |
| completion | normal_return for a successfully confirmed runnable record. |

Snapshot JSON contains no loaded process pointers, absolute instruction addresses, process IDs, operation/trace IDs, wall-clock timestamps, debugger-specific positions, or host paths. Transient recording provenance is returned separately and may be written into an optional diagnostic sidecar. This makes complete canonical JSON comparison meaningful across providers and ASLR runs without stripping fields from the comparison.

Production resolution still validates the request's source module/build identity and schema revision against the selected session. Stable target/callee/site keys map to concrete original addresses only in the runtime/provider binding manifest. The SDK maps those keys to typed local replacement/mock/global adapters; it never loads the original executable to run a snapshot.

### 8.2 Bytes and references

Use lowercase hexadecimal strings for exact raw values. Integer/float values are stored as bytes, not JSON floating-point numbers. All memory and register encodings respect abi.byteOrder. Large addresses/RVAs in input selectors use hexadecimal strings to avoid JSON number precision problems.

A byte-encoded array cell stores count * elementWidth packed bytes. Stride gaps are excluded. Packed byte offset p maps to:

~~~text
objectBase + cell.offset
           + floor(p / elementWidth) * stride
           + (p modulo elementWidth)
~~~

An object-pointer cell/argument uses objectId plus offset, or explicit null. A code-pointer cell/argument uses functionKey, or explicit null. Pointer fields never enter raw byte deltas: they are compared and patched by normalized identity. An ordinary eight-byte integer remains bytes unless the supplied encoding explicitly marks it as a pointer.

Object IDs and aliases are assigned in deterministic schema/first-observation order, not sorted by original addresses. Interior offsets and actual alias relationships can change the record when program behavior changes, but ASLR cannot.

### 8.3 Minimal deltas

Delta contains byteChanges and referenceChanges. An unchanged checkpoint uses both empty arrays. Each byte change stores a cell ID, packed byte offset, and the new bytes; no copy of the old bytes or full target state is needed. Reference changes store cell ID, element index, and the new normalized reference.

Differences are exact comparisons. Coalesce adjacent changed byte runs, sort patches deterministically, and reject contradictory overlapping changes. Validate that each patch remains within its declared cell. Read/write roles constrain application of recorded callee outputs/effects; a forbidden observed change is a schema/assurance diagnostic rather than an inferred permission.

The state sequence is unambiguous:

~~~text
S0       = BASE
Pre(i)   = apply(Post(i-1), callerDelta(i))   with Post(-1) = S0
Post(i)  = apply(Pre(i), effect(i))
Sfinal   = apply(Post(last), finalDelta)      or apply(S0, finalDelta) when calls is empty
~~~

State reconstruction here updates the **expected state in the harness**. It is not permission to patch the replacement's actual memory.

calleeEnter/Leave contain the callee's declared binding and memory observations. Each boundary state also carries writeCells, the explicit subset of its observed memory that its own schema marks writable. This role is scoped to the callee, not inferred from X's broader layout permissions. If callee LEAVE writes memory outside layout.targetCells, the mock applies those explicitly declared writable callee observations as well. If they overlap the target effect, both representations must agree and the adapter writes the bytes once. This avoids losing a callee's output merely because X's pinned set has a narrower view or accidentally applying a read-only callee observation.

### 8.4 Full illustrative record

This fixture starts with state.value=10 and state.audit=0. X increments value to 11 before its helper. The helper adds 5, making value=16, and returns 32. X then writes audit=17 and returns 33. The illustrative fingerprint below is a descriptive placeholder; implementation tests use the exact deterministic compiler-produced fingerprint.

~~~json
{
  "format": "recode.schema_function_snapshot",
  "version": 1,
  "targetKey": "fixture::before_after",
  "schemaId": "fixture.before_after.v1",
  "schemaFingerprint": "example-before-after-v1",
  "abi": {
    "architecture": "x86_64",
    "pointerBytes": 8,
    "byteOrder": "little",
    "callingConvention": "windows-x64"
  },
  "assurance": {
    "schemaCoverage": "declared_complete",
    "concurrency": "isolated"
  },
  "arguments": [
    {
      "id": "arg.state",
      "typeId": "State*",
      "value": { "kind": "object_reference", "objectId": "o0", "offset": 0 }
    }
  ],
  "layout": {
    "objects": [
      { "id": "o0", "byteSize": 8, "alignment": 4, "ownership": "arena" }
    ],
    "aliases": [
      { "id": "target.enter/state", "objectId": "o0", "offset": 0 }
    ],
    "cells": [
      {
        "id": "value", "objectId": "o0", "offset": 0, "elementWidth": 4,
        "count": 1, "stride": 4, "encoding": "bytes", "read": true, "write": true
      },
      {
        "id": "audit", "objectId": "o0", "offset": 4, "elementWidth": 4,
        "count": 1, "stride": 4, "encoding": "bytes", "read": true, "write": true
      }
    ],
    "targetCells": ["value", "audit"]
  },
  "base": [
    { "cellId": "value", "hex": "0a000000" },
    { "cellId": "audit", "hex": "00000000" }
  ],
  "calls": [
    {
      "ordinal": 0,
      "siteKey": "before_after.helper",
      "calleeKey": "fixture::mutate_helper",
      "callerDelta": {
        "byteChanges": [{ "cellId": "value", "offset": 0, "hex": "0b" }],
        "referenceChanges": []
      },
      "calleeEnter": {
        "bindings": [
          {
            "id": "arg.state", "typeId": "State*",
            "value": { "kind": "object_reference", "objectId": "o0", "offset": 0 }
          },
          { "id": "arg.delta", "typeId": "i32", "value": { "kind": "bytes", "hex": "05000000" } }
        ],
        "values": [{ "cellId": "value", "hex": "0b000000" }],
        "writeCells": ["value"]
      },
      "calleeLeave": {
        "bindings": [
          { "id": "return", "typeId": "i32", "value": { "kind": "bytes", "hex": "20000000" } }
        ],
        "values": [{ "cellId": "value", "hex": "10000000" }],
        "writeCells": ["value"]
      },
      "effect": {
        "byteChanges": [{ "cellId": "value", "offset": 0, "hex": "10" }],
        "referenceChanges": []
      }
    }
  ],
  "finalDelta": {
    "byteChanges": [{ "cellId": "audit", "offset": 0, "hex": "11" }],
    "referenceChanges": []
  },
  "leave": {
    "bindings": [
      { "id": "return", "typeId": "i32", "value": { "kind": "bytes", "hex": "21000000" } }
    ],
    "values": [],
    "writeCells": []
  },
  "completion": "normal_return"
}
~~~

The important distinctions are visible in the complete text: callerDelta contains 11, effect contains 16, and finalDelta contains 17. The mock must not repair a replacement that forgot the increment to 11 or the final audit write.

## 9. Isolated test execution and mocks

The new-format runner uses a separate entry point/loader under SDK patch support. It can reuse the existing scoped SnapshotTestContext/reference routing and trampoline allocation, but it has its own format validator and expected-state timeline.

1. Validate format/version, schema/prototype identity, typed argument/result bindings, object bounds, aliases, delta ranges, and the requested assurance policy before running replacement code.
2. Allocate aligned arena-owned objects. Resolve globals through registered local aliases. Bind pointer/code scaffolding and inject BASE entry values only.
3. Materialize target C++ arguments from named entry bindings and call the replacement function pointer directly.
4. When a mock is reached, select the next ordered record. Match calleeKey and supplied siteKey where the compiled adapter can carry it. Arguments alone do not identify a mock: equal arguments can occur at several sites or loop iterations.
5. Reconstruct expected Pre(i) using callerDelta in the harness. Read the replacement's current target cells using its saved arena/bound addresses and compare the whole declared checkpoint.
6. Verify callee input arity, scalar bits, normalized object/code identity, and all callee ENTER memory. Bind any explicitly call-local object to the actual pointer argument instead of allocating or injecting its expected input.
7. After every check succeeds, apply effect and only the callee LEAVE memory listed in writeCells. Reconstruct object/code pointers using the arena/trampoline maps. Return the typed value from callee LEAVE.
8. Advance expected state to Post(i). Preserve the first failure; do not apply effects or return success for a mismatched call.
9. At replacement return, require every recorded mock to be consumed. Reconstruct Sfinal using finalDelta in the harness and compare actual target tracked memory, including unchanged guard/read-only cells, plus target LEAVE values.

An empty target LEAVE memory schema does not disable final memory verification. finalDelta and unchanged BASE/checkpoint values still define X's final tracked-memory expectation.

Direct typed mocks can fail through the normal test exception path. The existing raw callback trampoline cannot safely unwind an arbitrary C++ exception through hand-emitted code; preserve its first error in the scoped context and fail at the safe harness boundary, without applying further mock effects. Prefer typed fixture callbacks wherever possible.

Native replacement execution also needs a bounded test-process timeout. An incorrect replacement can fault or loop forever after receiving a failure result; cooperative recorder cancellation cannot control arbitrary compiled C++. Use the generated test executable/process boundary for those negative cases.

Internal CPU registers are not re-created by the SDK. For example, RAX/XMM0 output records are compared with the typed return of compiled C++; they are not assigned to a register emulator. Hidden receiver and stack argument positions are explicitly provided in the recording schema and matched to the compiled adapter's receiver/argument order.

For nontrivial class receivers, the test adapter registers typed construction/destruction and receiver invocation; it must not assume that memcpy into untyped storage creates an arbitrary valid C++ object. Native vtable/code-slot reconstruction remains in the Windows x64 SDK adapter, with explicit layout checks, constructed object lifetime, bounded table slots, and no dispatch to an original address. A typed fixture mock proxy can carry siteKey/calleeKey directly. Existing function_reference only supplies target identity, so multi-site cases need the new typed site-aware adapter; one-site callbacks can use the cached identity trampoline and recorded order.

## 10. Canonical serialization and full-text expectations

Use one canonical serializer for native capture, scripted-provider tests, expected snapshot tools, and the SDK parser's round-trip checks:

- UTF-8, two-space indentation, LF, one final newline;
- fixed property order; IDs/layout in deterministic order, calls in execution order;
- lowercase hex, exact byte width, explicit empty arrays and explicit null references;
- no timestamps, loaded addresses, trace IDs, operation IDs, process/thread IDs, or arbitrary runtime paths in the record;
- no hashing of values as a substitute for equality and no partial-field assertions as the acceptance oracle.

Store complete generated JSON under build/test_snapshots/generated. Small tests may embed the complete expected JSON literal in their cppm test case. Larger cases, particularly qsort, load a named checked-in expected JSON file whose full content is the expectation.

Missing expected JSON fails in VERIFY mode. Deliberate REWRITE remains an explicit review action using the existing snapshot-mode configuration; do not silently create a baseline and treat it as a passed behavioral check. If the shared text helper is generalized, preserve its existing Markdown behavior and add a strict JSON wrapper/policy.

Do not normalize away differing arguments, deltas, effects, code targets, object aliases, access roles, or returns. Canonicalization removes representational instability at the writer, not evidence of an implementation error after generation.

## 11. Fifteen fixture scenarios

Each row defines a native original fixture, an explicit capture contract in its owning test, a complete expected JSON literal/file, a correct replacement, and at least one deliberately wrong replacement or mock interaction. Positive fixtures are deterministic and single-threaded. The table describes salient expectations; assertions compare the complete record text.

| # | Fixture and supplied schema | Original behavior and expected record | Isolated replay regression |
|---|---|---|---|
| 1 | fixture_add_i32: RCX/RDX low four-byte argument bindings; no memory; LEAVE RAX low four bytes. | 7 + (-2) = 5. Empty BASE, call list, and final delta; exact two scalar inputs and return. | Return 6 fails. |
| 2 | fixture_mix_fp: int seed in RCX, double in XMM1, float in XMM2; LEAVE eight bytes of XMM0. | seed=3, x=1.5, y=2.0; result 6.5, bytes 0000000000001a40. No float-to-JSON decimal conversion. | Wrong float/double width or changed return bits fails. |
| 3 | fixture_global_add: argument 2, module-symbol global counter cell read/write; LEAVE RAX. | BASE counter=40; finalDelta changes it to 42; return 42. | Correct return with missing global update fails final memory comparison. |
| 4 | fixture_write_fields: object input=3 read-only, output=-99 write-only, guard=0x55 unchanged; scalar add=4. | BASE includes all three fields; output becomes 7; guard/input stay unchanged. | Wrong field write or omitted output write fails; no final answer is injected. |
| 5 | fixture_nested_before_call: RCX -> +8 -> pointer:8 -> +16 -> bytes:4; explicit outer/child pointer scaffold and scalar echo callee schema. | Child starts 10, X writes 11 before CALL, helper returns 22, X returns 23. RCX changes before CALL; child address remains the entry-bound address. | Forgotten target increment fails before the mock effect; changed root register does not move the tracked memory. |
| 6 | fixture_strlen: own byte-scanning implementation; buffer array uses configured N=20, read-only; LEAVE RAX width 8. | Buffer contains abc followed by NUL and deterministic zero trailing bytes; result 3. BASE retains exactly the declared 20-byte window, no mock calls, no memory delta. Assurance explicitly records the selected bound. | Return 2, unintended buffer mutation, or a test vector lacking a bounded terminator fails. |
| 7 | fixture_transform_u32: RCX array, count from frozen RDX scalar, width/stride 4; read/write; LEAVE RAX. | [2,5,8] becomes [2,6,10]; return 18. Also count=0 variant: no zero-length memory request. | Wrong exact-count handling fails the complete record/oracle; out-of-range declared reads/deltas are rejected. An additional declared guard can detect a neighboring mutation, but arbitrary writes outside the schema are not automatically audited. |
| 8 | fixture_update_object_array: array of class/record objects, stride 16; selected four-byte fields at offsets 0 and 8, padding excluded. | Values [1,2], limits [10,20] produce [11,22], return 33. Packed cells do not contain stride gaps. | Updating the wrong object's field fails; padding is not mistaken for a pointer or observable field. |
| 9 | fixture_alias_update: first pointer to [4,9], second pointer into the same object at +4, third optional pointer null; explicit containing extent. | One allocation, references at offsets 0 and 4, explicit null; final array [4,13], return 13. | Rebuilding two independent copies or losing the interior alias fails. |
| 10 | fixture_call_twice: two scale calls with distinct supplied site keys and scalar callee schemas; one deterministic passthrough add_one call. | scale(3)=6, passthrough add_one(3)=4, scale(4)=8; result 14. Exactly two mock records; passthrough executes normally during capture. | Wrong site/arguments/order, extra/missing mock, or wrong passthrough implementation fails. |
| 11 | fixture_before_after: the complete record shown in section 8.4; helper has pointer/input scalar, writable field, and RAX return. | BASE value=10/audit=0; callerDelta value=11; effect value=16; helper return 32; finalDelta audit=17; target return 33. | Pre-call caller changes are verified, never repaired; helper effects are applied; missing final target write fails. |
| 12 | fixture_virtual_counter_update: class receiver, declared vptr/vtable object and code-pointer slot, selected data fields; virtual callee ENTER includes explicit receiver and delta. | Counter value 5 becomes 7 through the modeled virtual callee; wrapper returns 8. Vtable/code identity is portable; recorded effect changes only declared data. | Wrong receiver, wrong virtual target, incorrect effect, or lost callback relocation fails. |
| 13 | fixture_retarget_and_return: holder, old child A and predeclared child B, pointer field encoding, and object-pointer LEAVE. | A.value 1 becomes 2; holder is retargeted to B.value=9; return is B's normalized object reference. All original pinned objects remain tracked. | Rewalking holder after the change would miss A's update; the test checks that the saved A address remains in the record and final comparison. |
| 14 | fixture_recursive8: eight explicit integer argument bindings, including stack positions; one recursive CALL site; selected dynamic root frame. | n=3 and seven values 1..7; base result=28, outer callee n=2 returns 31, root returns 34. Record the outer call, not its nested activations. | Incorrect caller-before-call stack offsets or matching an inner repeated return PC fails. |
| 15 | fixture_qsort: own generic comparator-driven sort, values/count/size/callback bindings, complete array read/write schema, explicit comparator call site and callee schemas; target LEAVE has no return value. | [41,7,23,9,18] becomes [7,9,18,23,41]. Deterministic adjacent bubble-sort passes produce ten comparisons. Comparator effects are empty; swaps appear in callerDelta/finalDelta. | A broken swap, wrong compared element, wrong comparator identity/order, or missing final mutation fails even though target LEAVE is empty. |

For cases 12/13, concrete member offsets and object sizes come from fixture build metadata/test definitions for the chosen ABI; do not assume all C++ class layouts are standard-layout or safely use offsetof on polymorphic classes.

The own strlen implementation scans bytes and stops at NUL; it never calls the CRT strlen. The own qsort implementation uses nested adjacent-comparison loops and an explicit byte-swap loop, avoiding a hidden CRT qsort/memcpy dependency. The comparator returns negative/zero/positive i32 as normal C++.

The qsort test's ENTER contract will look like this CaptureSchema:

~~~json
{
  "id": "qsort.enter",
  "objects": [
    {
      "id": "values",
      "base": { "root": { "kind": "register", "name": "rcx" }, "steps": [] },
      "extent": {
        "kind": "array",
        "count": { "kind": "binding", "schemaId": "qsort.enter", "bindingId": "arg.count", "maximum": 20 },
        "stride": 4
      },
      "alignment": 4,
      "onNull": "error"
    }
  ],
  "bindings": [
    {
      "id": "arg.values", "role": "argument", "argumentIndex": 0, "typeId": "void*",
      "encoding": "data_pointer",
      "location": { "kind": "register", "name": "rcx", "byteOffset": 0, "width": 8 }
    },
    {
      "id": "arg.count", "role": "argument", "argumentIndex": 1, "typeId": "u64",
      "encoding": "bytes",
      "location": { "kind": "register", "name": "rdx", "byteOffset": 0, "width": 8 }
    },
    {
      "id": "arg.element_size", "role": "argument", "argumentIndex": 2, "typeId": "u64",
      "encoding": "bytes",
      "location": { "kind": "register", "name": "r8", "byteOffset": 0, "width": 8 }
    },
    {
      "id": "arg.compare", "role": "argument", "argumentIndex": 3, "typeId": "compare_i32*",
      "encoding": "code_pointer",
      "location": { "kind": "register", "name": "r9", "byteOffset": 0, "width": 8 }
    }
  ],
  "cells": [
    {
      "id": "values", "objectId": "values", "offset": 0, "elementWidth": 4,
      "encoding": "bytes",
      "repeat": {
        "count": { "kind": "binding", "schemaId": "qsort.enter", "bindingId": "arg.count", "maximum": 20 },
        "stride": 4
      },
      "read": true,
      "write": true
    }
  ]
}
~~~

This specific fixture uses and golden-verifies element_size=4; generic qsort itself can support other sizes, but the recorder does not infer a cell type from that scalar. An upstream producer supplies the matching schema for a different size. Comparator ENTER binds its actual left/right pointers at BEFORE_CALL, normalizes them to offsets in values, and captures each pointed-to four-byte i32. Comparator LEAVE reads four bytes from RAX; qsort LEAVE is empty.

### 11.1 Fixture compilation and function/call discovery

Compile snapshot_fixture_functions.cppm plus a small main that imports it and runs the chosen deterministic case. Use MSVC/C++23 modules, full PDBs, stable unique external names for exported free functions, and qualified PDB names for selected methods. Apply noinline and an appropriate fixture optimization policy to retain the intended calls; validate the produced manifest instead of assuming the compiler's final call layout.

Tests locate the target by its supplied name through debugger.resolve_symbol with module qualification. If a provider lacks symbol lookup, an upstream fixture/PDB/PE-export resolver provides the equivalent module/RVA selector through the same request contract.

Function name lookup does not locate individual CALL/RET instructions. Prepare their exact addresses/continuations in a separate fixture manifest using compiler-produced listing/PDB information and bounded MSVC disassembly inspection during fixture build preparation. Validate that each named site maps to the intended CALL/RET and continuation. This is test input preparation outside the new service and uses no Sleigh/P-code/proof dependency in that service. Bind the manifest to the actual fixture build identity so stale offsets fail before capture.

Select TTD replay or live DbgEng sessions in the test harness; the same prepared capture schema and the same expected JSON must work with both. Recording a replay trace remains a separate, explicit fixture preparation operation. Runtime recording tests should not re-record traces on every unit-test run.

### 11.2 Required negative and provider-contract tests

These supplement the fifteen positive fixture families; they are not fifteen more original functions.

- Structural: duplicate IDs, missing references, path dependency cycles, bad register slices, stride below element width, extent overflow, exact count over a cap, and incomplete pointer scaffolding.
- Reads: null required path, absent optional object, short/failed memory read, unavailable XMM register, unmapped array tail, zero-element array.
- Boundaries: looped same CALL stop without progress, wrong thread/frame, recursive same continuation, breakpoint hit before/after execution mismatch, exception, non-returning call, trace/process end, cancel/timeout.
- Deltas: contradictory overlapping patches, pointer slot encoded as raw bytes, broken reference identity, invalid packed array offset, unchanged checkpoint, and disjoint changed-byte runs.
- Replay: mismatch before a mock must apply no effect; missing/extra/out-of-order calls; wrong scalar or normalized pointer input; omitted callee output application; wrong final memory despite a correct return; unchanged read-only guard mutation; wrong result width/type.
- Unknown lifetime: escaped pointer/new allocation without a declared recipe, freed pinned object, unknown virtual/callback target.
- Session cleanup: preserve user breakpoint ownership, restore temporary control resources, reject concurrent cursor movement, preserve first failure.
- Shared-memory policy: a provider unable to promise isolation/coherent capture must report the limited assurance or be rejected by the requested runnable policy.

A scripted provider implements only the portable debugger contracts for deterministic unit/failure tests. Native provider runs of the fifteen fixtures supply the actual recording and execution evidence; scripted state should not be the only proof that the recorder works.

## 12. Implementation sequence and gates

| Phase | Deliverable | Acceptance gate |
|---|---|---|
| 1. Portable values | Finalize capture/snapshot JSON Schemas, C++ typed models, relational invariants, and version identities. | Valid/invalid schema and full canonical JSON round-trip tests. |
| 2. Debugger boundaries | Add the optional generic execution facet and adapt TTD/DbgEng behind it. | Native phase/thread/frame/recursion/partial-read/cleanup conformance tests; no recorder-specific native API exposure. |
| 3. Schema binding | Resolve module/register/bound-object roots, pointer scaffold, extents, arrays, and exact reads. | Scripted tests prove address pinning, nulls, aliasing, count limits, and no Low P-code/Sleigh imports. |
| 4. Delta recorder | Entry/CALL/RET state machine, exact callerDelta/effect/finalDelta, serialization result. | First scalar/global/nested/helper native full-text goldens, including case 11. |
| 5. Isolated adapter | New-format loader, arena/globals, typed arguments, checkpoint verification, mock effects/returns, final comparisons. | Correct replacements pass; wrong replacements fail without expected caller-state repair. |
| 6. Full fixture set | Implement all fifteen native cases and expected JSON; own strlen/qsort; class/virtual/alias/stack/recursion cases. | Fifteen complete canonical JSON comparisons and replay pairs; both real providers produce the same portable records for equivalent execution. |
| 7. Runtime integration | Compose provider/session/schema input and atomic artifact writing; add a separately identifiable schema-recorder RPC entry point. | Direct runtime RPC/native smoke test with explicit prepared schema, operation/trace correlation, path/cancellation checks. |
| 8. Efficiency and docs | Measure boundary reads/deltas, add safe batching only where evidence supports it, update all affected READMEs/API/lifecycle documentation. | New focused suite plus directly affected existing debugger/SDK/snapshot suites pass; performance report separates provider execution wait from recorder overhead. |

Each phase begins with the narrowest relevant build/test command. Add a proposed root/module-local build mode named test_snapshots for the new service, its fixture, schema/unit tests, and selected native integration tests. This mode does not exist yet.

Planned validation commands after implementation:

~~~text
build.bat test_snapshots --test
build.bat test_snapshots --test --gtest_filter=SchemaSnapshotNativeTests.*Qsort*
build.bat test_snapshots --test --gtest_filter=SchemaSnapshotNativeTests.*Strlen*
build.bat patch --test
build.bat debugger --test
build.bat ttd_replay --test
build.bat rpc --test --gtest_filter=*SchemaSnapshot*:*Snapshot*
~~~

The existing wrapper modes patch, debugger, and ttd_replay were verified against the current build.bat. The new test_snapshots mode is proposed. The current TTD analysis mode is ttd_analysis, and the new recorder's tests should not require that old analysis target. Use CMake/Ninja through build.bat, preserved build trees, vcpkg, and MSVC. Reconfigure after target graph changes; avoid routine clean builds.

Golden updates require reviewing the generated-versus-expected full text. Do not rewrite expectations automatically after a failure. Once focused checks pass, run the complete new snapshot suite and relevant existing debugger/SDK/snapshot regressions. Do not use an unrelated full-project test sweep as the regular development loop.

No formatter or clang-tidy run is part of this plan unless requested separately. Every new module/class/method/test and consequential branch requires the repository's English purpose/parameter/invariant documentation.

## 13. Efficiency, telemetry, and limits

### 13.1 Expected work

For M tracked target bytes, K captured calls, and callee input/output sizes C(i), service work is approximately:

~~~text
entry binding and BASE read
+ (2*K + 1) target checkpoint reads of the bound ranges
+ sum(callee input/output reads)
+ O((2*K + 1)*M) exact comparisons
+ serialization of BASE + changed values + callee observations
~~~

The first BASE and final LEAVE can share reads with other observations at their respective stops. There is no service-side scan over every instruction, memory access, or P-code operation. Provider execution/replay cost remains separate and may depend on the number of original instructions.

Cache compiled schema topology and named module selectors across compatible requests. Rebind actual roots per invocation. Read only declared bytes; avoid whole-object dumps and coalescing across inaccessible holes. Group register requests and shared/adjacent memory ranges. Keep the previous expected state in memory and persist one validated record atomically, rather than writing a file per checkpoint.

Defaults will live in typed options/configuration, with request overrides, not hard-coded machine paths or a new collection of environment variables. Initial candidate defaults: unknown array count 20, max array elements 4096, max object 1 MiB, max captured memory 64 MiB, max calls 100,000, max path depth 32, and an explicit bounded operation duration. Review these defaults against measured fixtures rather than treating them as correctness guarantees.

### 13.2 Telemetry

Use the shared OpenTelemetry API and OperationContext across runtime scheduling and provider operations. Instrument schema validation/binding, entry capture, aggregate checkpoint capture, provider execution, delta generation, serialization, and publication. Avoid one log/span per array element or instruction.

Record bounded attributes: provider capability category, result/phase, object/cell/range count, calls captured/passed through, requested/transferred bytes, debugger operation count, BASE bytes, changed bytes, serialized bytes, and stage durations. Log schema/site IDs and sanitized errors only where useful. Do not emit memory payloads, register values, complete request/response bodies, or secrets.

### 13.3 Performance evidence

Measure own strlen, qsort, a nested object, a looped-call case, and a larger sparse array. Record cold session setup separately from warmed capture. Compare new and old implementations only when observing equivalent invocation/state boundaries.

Collect median/p95 capture duration, provider execution wait, memory read count/bytes, delta/serialization time, output size, and peak bound-state memory. Use a small bounded repetition count after warm-up; increase it only when variance requires it. The earlier qsort and 50-function timings are historical context, not a performance promise for this new architecture.

An unchanged target checkpoint should serialize an empty delta. For an array changing one element, stored target changes should scale with the changed bytes, not the whole array length. Performance gates should assert operation/read/storage counts and absence of analysis work; use wall-clock measurements for evidence, not brittle machine-dependent unit-test limits.

## 14. Decisions and support boundaries

| Issue | Planned decision |
|---|---|
| Entry paths become stale | Freeze X's concrete object/leaf addresses at entry. Do not re-evaluate them at CALL checkpoints. |
| Tiny LEAVE schema misses stores | Always verify reconstructed final target tracked memory as well as LEAVE values. |
| Caller writes versus mock effects | callerDelta/finalDelta are expectations; only post-callee effect and declared callee outputs are applied. |
| Unknown callee | Passthrough executes original behavior during capture; deterministic local passthrough support is explicit in isolated tests. |
| New callee-written memory outside X's set | Use the declared callee LEAVE memory with saved callee-input bindings; require agreement with overlapping X effects. |
| Pointer/code relocation | Explicit encodings and logical identities; original addresses remain in the transient bound plan. |
| Retargeted pointer | Track old bound leaves and the changed pointer field; any other tracked referent must be predeclared. |
| Heap allocation after entry | Require an explicit future late-binding/allocation recipe; reject unsupported escapes in the first version. |
| Future/internal stack-local state | Entry observation requires a valid entry lifetime and a test-side binding. Caller-created locals passed to a callee use explicit call-local views; arbitrary original compiler stack storage is not automatically injectable into different compiled C++. Its lifetime/binding must be supplied rather than inferred. |
| Exceptions, non-return, trace gaps | Structured failed/unsupported capture, no normal_return JSON. Exception replay is a separately specified extension. |
| Tail JMP exits | Require supplied tail-boundary/result metadata and provider capability; do not recognize them through program analysis in the service. Initial fixtures retain ordinary CALL/RET. |
| Dynamic frame ambiguity | Thread plus opaque activation token and exact continuation/RET phase; return PC alone is insufficient. |
| Shared state | Coherent checkpoints and separately declared/audited isolation. No automatic general hermeticity claim. |
| ABI portability | Recorder has explicit byte/register recipes; native test adapters advertise narrower ABI support. |
| Bad or incomplete upstream schema | Validate shape, extents, reads, phases, and observable contradictions. Do not claim to detect every omitted program access. |
| Full-text JSON tests | Portable canonical format, no volatile provenance fields, complete expectations, strict missing-baseline failure. |

## 15. Completion criteria for the implementation task

- New service and contract are under services/core; the service's dependency graph contains no concrete debugger, TTD, Sleigh, P-code, proof, or DFG engine.
- Both scripted and real debugger providers can supply the required portable execution/inspection contract. Native TTD and DbgEng conformance is demonstrated on available Windows infrastructure.
- Schemas express typed ABI bindings, globals, nested pointers, read/write fields, nulls, aliases, exact/configurable arrays, and explicitly modeled call inputs/outputs.
- X's entry addresses remain pinned; caller and effect deltas have the specified reference points and are stored separately.
- Mock replay verifies target/callee input before effects, applies only declared callee changes, returns recorded results, and rejects mismatches and unused/extra mocks.
- Final tracked memory is checked even when X's LEAVE schema is empty.
- All fifteen native fixture families, including own strlen/qsort and class cases, pass complete JSON comparisons and isolated correct/wrong replacement checks.
- Canonical JSON is stable across equivalent provider/ASLR executions and complies with the normative format plus semantic invariants.
- Relevant existing snapshot/debugger/SDK tests pass after implementation; efficiency and telemetry evidence are recorded.
- All new module documentation, JSON Schema files, runtime API documentation, and the execution report are complete.

## Appendix A. CaptureSchema JSON Schema

The following Draft 2020-12 schema specifies one named capture schema inside the typed request described in section 5.1. The future JSON-RPC envelope additionally validates target/callee/schema references, site/continuation/RET selectors, selection, assurance, and limits. Keeping this definition reusable allows the same type to describe target ENTER/LEAVE and callee ENTER/LEAVE.

~~~json
{
  "$schema": "https://json-schema.org/draft/2020-12/schema",
  "$id": "urn:recode:capture-schema:1",
  "title": "ReCode supplied function-state capture schema",
  "type": "object",
  "additionalProperties": false,
  "required": ["id", "objects", "bindings", "cells"],
  "properties": {
    "id": { "$ref": "#/$defs/id" },
    "objects": { "type": "array", "items": { "$ref": "#/$defs/object" } },
    "bindings": { "type": "array", "items": { "$ref": "#/$defs/binding" } },
    "cells": { "type": "array", "items": { "$ref": "#/$defs/cell" } }
  },
  "$defs": {
    "id": { "type": "string", "minLength": 1, "maxLength": 256 },
    "uint": { "type": "integer", "minimum": 0, "maximum": 9007199254740991 },
    "signedOffset": { "type": "string", "pattern": "^-?0x[0-9a-f]+$" },
    "selector": {
      "oneOf": [
        {
          "type": "object", "additionalProperties": false,
          "required": ["moduleKey", "symbol"],
          "properties": {
            "moduleKey": { "$ref": "#/$defs/id" },
            "symbol": { "$ref": "#/$defs/id" }
          }
        },
        {
          "type": "object", "additionalProperties": false,
          "required": ["moduleKey", "rva"],
          "properties": {
            "moduleKey": { "$ref": "#/$defs/id" },
            "rva": { "type": "string", "pattern": "^0x[0-9a-f]+$" }
          }
        }
      ]
    },
    "root": {
      "oneOf": [
        {
          "type": "object", "additionalProperties": false,
          "required": ["kind", "name"],
          "properties": {
            "kind": { "const": "register" },
            "name": { "$ref": "#/$defs/id" }
          }
        },
        {
          "type": "object", "additionalProperties": false,
          "required": ["kind", "selector"],
          "properties": {
            "kind": { "const": "module" },
            "selector": { "$ref": "#/$defs/selector" }
          }
        },
        {
          "type": "object", "additionalProperties": false,
          "required": ["kind", "schemaId", "objectId", "offset"],
          "properties": {
            "kind": { "const": "bound_object" },
            "schemaId": { "$ref": "#/$defs/id" },
            "objectId": { "$ref": "#/$defs/id" },
            "offset": { "$ref": "#/$defs/uint" }
          }
        }
      ]
    },
    "step": {
      "oneOf": [
        {
          "type": "object", "additionalProperties": false,
          "required": ["kind", "offset"],
          "properties": {
            "kind": { "const": "add" },
            "offset": { "$ref": "#/$defs/signedOffset" }
          }
        },
        {
          "type": "object", "additionalProperties": false,
          "required": ["kind", "pointerBytes"],
          "properties": {
            "kind": { "const": "dereference" },
            "pointerBytes": { "enum": [4, 8] }
          }
        }
      ]
    },
    "address": {
      "type": "object", "additionalProperties": false,
      "required": ["root", "steps"],
      "properties": {
        "root": { "$ref": "#/$defs/root" },
        "steps": { "type": "array", "maxItems": 32, "items": { "$ref": "#/$defs/step" } }
      }
    },
    "count": {
      "oneOf": [
        {
          "type": "object", "additionalProperties": false,
          "required": ["kind", "value"],
          "properties": {
            "kind": { "const": "fixed" },
            "value": { "$ref": "#/$defs/uint" }
          }
        },
        {
          "type": "object", "additionalProperties": false,
          "required": ["kind", "schemaId", "bindingId", "maximum"],
          "properties": {
            "kind": { "const": "binding" },
            "schemaId": { "$ref": "#/$defs/id" },
            "bindingId": { "$ref": "#/$defs/id" },
            "maximum": { "$ref": "#/$defs/uint" }
          }
        },
        {
          "type": "object", "additionalProperties": false,
          "required": ["kind", "key"],
          "properties": {
            "kind": { "const": "config" },
            "key": { "const": "default_array_elements" }
          }
        }
      ]
    },
    "extent": {
      "oneOf": [
        {
          "type": "object", "additionalProperties": false,
          "required": ["kind", "byteSize"],
          "properties": {
            "kind": { "const": "fixed" },
            "byteSize": { "$ref": "#/$defs/uint" }
          }
        },
        {
          "type": "object", "additionalProperties": false,
          "required": ["kind", "count", "stride"],
          "properties": {
            "kind": { "const": "array" },
            "count": { "$ref": "#/$defs/count" },
            "stride": { "type": "integer", "minimum": 1 }
          }
        }
      ]
    },
    "object": {
      "type": "object", "additionalProperties": false,
      "required": ["id", "base", "extent", "alignment", "onNull"],
      "properties": {
        "id": { "$ref": "#/$defs/id" },
        "base": { "$ref": "#/$defs/address" },
        "extent": { "$ref": "#/$defs/extent" },
        "alignment": { "type": "integer", "minimum": 1 },
        "onNull": { "enum": ["error", "absent"] }
      }
    },
    "location": {
      "oneOf": [
        {
          "type": "object", "additionalProperties": false,
          "required": ["kind", "name", "byteOffset", "width"],
          "properties": {
            "kind": { "const": "register" },
            "name": { "$ref": "#/$defs/id" },
            "byteOffset": { "$ref": "#/$defs/uint" },
            "width": { "type": "integer", "minimum": 1 }
          }
        },
        {
          "type": "object", "additionalProperties": false,
          "required": ["kind", "offset", "width"],
          "properties": {
            "kind": { "const": "stack" },
            "offset": { "$ref": "#/$defs/signedOffset" },
            "width": { "type": "integer", "minimum": 1 }
          }
        },
        {
          "type": "object", "additionalProperties": false,
          "required": ["kind", "schemaId", "objectId", "offset", "width"],
          "properties": {
            "kind": { "const": "object_memory" },
            "schemaId": { "$ref": "#/$defs/id" },
            "objectId": { "$ref": "#/$defs/id" },
            "offset": { "$ref": "#/$defs/uint" },
            "width": { "type": "integer", "minimum": 1 }
          }
        }
      ]
    },
    "encoding": { "enum": ["bytes", "data_pointer", "code_pointer"] },
    "binding": {
      "type": "object", "additionalProperties": false,
      "required": ["id", "role", "typeId", "encoding", "location"],
      "properties": {
        "id": { "$ref": "#/$defs/id" },
        "role": { "enum": ["argument", "receiver", "result", "auxiliary"] },
        "argumentIndex": { "$ref": "#/$defs/uint" },
        "typeId": { "$ref": "#/$defs/id" },
        "encoding": { "$ref": "#/$defs/encoding" },
        "location": { "$ref": "#/$defs/location" }
      }
    },
    "repeat": {
      "type": "object", "additionalProperties": false,
      "required": ["count", "stride"],
      "properties": {
        "count": { "$ref": "#/$defs/count" },
        "stride": { "type": "integer", "minimum": 1 }
      }
    },
    "cell": {
      "type": "object", "additionalProperties": false,
      "required": ["id", "objectId", "offset", "elementWidth", "encoding", "repeat", "read", "write"],
      "properties": {
        "id": { "$ref": "#/$defs/id" },
        "objectId": { "$ref": "#/$defs/id" },
        "offset": { "$ref": "#/$defs/uint" },
        "elementWidth": { "type": "integer", "minimum": 1 },
        "encoding": { "$ref": "#/$defs/encoding" },
        "repeat": { "$ref": "#/$defs/repeat" },
        "read": { "type": "boolean" },
        "write": { "type": "boolean" }
      },
      "anyOf": [
        { "properties": { "read": { "const": true } } },
        { "properties": { "write": { "const": true } } }
      ]
    }
  }
}
~~~

Beyond JSON shape, the typed schema validator must check unique IDs, cross-schema references and boundary lifetimes, acyclic binding dependencies, valid argument order/type/width, existing register widths, pointerBytes equality, power-of-two alignment, checked signed address arithmetic, count limits, exact memory coverage, and pointer scaffold/alias consistency. For count zero, perform no zero-length read. For a nonzero strided cell, offset + (count-1)*stride + elementWidth must fit the supplied object extent.

This JSON Schema does not authorize the producer to omit a necessary pointer scaffold or call site. Completeness is an upstream contract declaration.

## Appendix B. Recorded snapshot JSON Schema

This is the complete structural schema for the first portable record format. It is independent of provider positions and the input address recipes.

~~~json
{
  "$schema": "https://json-schema.org/draft/2020-12/schema",
  "$id": "urn:recode:schema-function-snapshot:1",
  "title": "ReCode schema-driven function test snapshot",
  "type": "object",
  "additionalProperties": false,
  "required": [
    "format", "version", "targetKey", "schemaId", "schemaFingerprint", "abi", "assurance",
    "arguments", "layout", "base", "calls", "finalDelta", "leave", "completion"
  ],
  "properties": {
    "format": { "const": "recode.schema_function_snapshot" },
    "version": { "const": 1 },
    "targetKey": { "$ref": "#/$defs/id" },
    "schemaId": { "$ref": "#/$defs/id" },
    "schemaFingerprint": { "$ref": "#/$defs/id" },
    "abi": { "$ref": "#/$defs/abi" },
    "assurance": { "$ref": "#/$defs/assurance" },
    "arguments": { "type": "array", "items": { "$ref": "#/$defs/namedValue" } },
    "layout": { "$ref": "#/$defs/layout" },
    "base": { "type": "array", "items": { "$ref": "#/$defs/cellValue" } },
    "calls": { "type": "array", "items": { "$ref": "#/$defs/call" } },
    "finalDelta": { "$ref": "#/$defs/delta" },
    "leave": { "$ref": "#/$defs/boundaryState" },
    "completion": { "const": "normal_return" }
  },
  "$defs": {
    "id": { "type": "string", "minLength": 1, "maxLength": 256 },
    "uint": { "type": "integer", "minimum": 0, "maximum": 9007199254740991 },
    "hex": { "type": "string", "pattern": "^(?:[0-9a-f]{2})*$" },
    "nonemptyHex": { "type": "string", "pattern": "^(?:[0-9a-f]{2})+$" },
    "abi": {
      "type": "object", "additionalProperties": false,
      "required": ["architecture", "pointerBytes", "byteOrder", "callingConvention"],
      "properties": {
        "architecture": { "$ref": "#/$defs/id" },
        "pointerBytes": { "enum": [4, 8] },
        "byteOrder": { "enum": ["little", "big"] },
        "callingConvention": { "$ref": "#/$defs/id" }
      }
    },
    "assurance": {
      "type": "object", "additionalProperties": false,
      "required": ["schemaCoverage", "concurrency"],
      "properties": {
        "schemaCoverage": { "enum": ["declared_complete", "bounded_window"] },
        "concurrency": { "enum": ["isolated", "unchecked_shared"] }
      }
    },
    "reference": {
      "oneOf": [
        {
          "type": "object", "additionalProperties": false,
          "required": ["kind"],
          "properties": { "kind": { "const": "null_reference" } }
        },
        {
          "type": "object", "additionalProperties": false,
          "required": ["kind", "objectId", "offset"],
          "properties": {
            "kind": { "const": "object_reference" },
            "objectId": { "$ref": "#/$defs/id" },
            "offset": { "$ref": "#/$defs/uint" }
          }
        },
        {
          "type": "object", "additionalProperties": false,
          "required": ["kind", "functionKey"],
          "properties": {
            "kind": { "const": "function_reference" },
            "functionKey": { "$ref": "#/$defs/id" }
          }
        }
      ]
    },
    "value": {
      "oneOf": [
        {
          "type": "object", "additionalProperties": false,
          "required": ["kind", "hex"],
          "properties": {
            "kind": { "const": "bytes" },
            "hex": { "$ref": "#/$defs/nonemptyHex" }
          }
        },
        { "$ref": "#/$defs/reference" }
      ]
    },
    "namedValue": {
      "type": "object", "additionalProperties": false,
      "required": ["id", "typeId", "value"],
      "properties": {
        "id": { "$ref": "#/$defs/id" },
        "typeId": { "$ref": "#/$defs/id" },
        "value": { "$ref": "#/$defs/value" }
      }
    },
    "object": {
      "type": "object", "additionalProperties": false,
      "required": ["id", "byteSize", "alignment", "ownership"],
      "properties": {
        "id": { "$ref": "#/$defs/id" },
        "byteSize": { "$ref": "#/$defs/uint" },
        "alignment": { "type": "integer", "minimum": 1 },
        "ownership": { "enum": ["arena", "call_argument"] },
        "callOrdinal": { "$ref": "#/$defs/uint" }
      },
      "allOf": [
        {
          "if": { "properties": { "ownership": { "const": "call_argument" } } },
          "then": { "required": ["callOrdinal"] },
          "else": { "not": { "required": ["callOrdinal"] } }
        }
      ]
    },
    "alias": {
      "type": "object", "additionalProperties": false,
      "required": ["id", "objectId", "offset"],
      "properties": {
        "id": { "$ref": "#/$defs/id" },
        "objectId": { "$ref": "#/$defs/id" },
        "offset": { "$ref": "#/$defs/uint" }
      }
    },
    "cell": {
      "type": "object", "additionalProperties": false,
      "required": ["id", "objectId", "offset", "elementWidth", "count", "stride", "encoding", "read", "write"],
      "properties": {
        "id": { "$ref": "#/$defs/id" },
        "objectId": { "$ref": "#/$defs/id" },
        "offset": { "$ref": "#/$defs/uint" },
        "elementWidth": { "type": "integer", "minimum": 1 },
        "count": { "$ref": "#/$defs/uint" },
        "stride": { "type": "integer", "minimum": 1 },
        "encoding": { "enum": ["bytes", "data_pointer", "code_pointer"] },
        "read": { "type": "boolean" },
        "write": { "type": "boolean" }
      },
      "anyOf": [
        { "properties": { "read": { "const": true } } },
        { "properties": { "write": { "const": true } } }
      ]
    },
    "layout": {
      "type": "object", "additionalProperties": false,
      "required": ["objects", "aliases", "cells", "targetCells"],
      "properties": {
        "objects": { "type": "array", "items": { "$ref": "#/$defs/object" } },
        "aliases": { "type": "array", "items": { "$ref": "#/$defs/alias" } },
        "cells": { "type": "array", "items": { "$ref": "#/$defs/cell" } },
        "targetCells": { "type": "array", "uniqueItems": true, "items": { "$ref": "#/$defs/id" } }
      }
    },
    "cellValue": {
      "oneOf": [
        {
          "type": "object", "additionalProperties": false,
          "required": ["cellId", "hex"],
          "properties": {
            "cellId": { "$ref": "#/$defs/id" },
            "hex": { "$ref": "#/$defs/hex" }
          }
        },
        {
          "type": "object", "additionalProperties": false,
          "required": ["cellId", "references"],
          "properties": {
            "cellId": { "$ref": "#/$defs/id" },
            "references": { "type": "array", "items": { "$ref": "#/$defs/reference" } }
          }
        }
      ]
    },
    "boundaryState": {
      "type": "object", "additionalProperties": false,
      "required": ["bindings", "values", "writeCells"],
      "properties": {
        "bindings": { "type": "array", "items": { "$ref": "#/$defs/namedValue" } },
        "values": { "type": "array", "items": { "$ref": "#/$defs/cellValue" } },
        "writeCells": { "type": "array", "uniqueItems": true, "items": { "$ref": "#/$defs/id" } }
      }
    },
    "byteChange": {
      "type": "object", "additionalProperties": false,
      "required": ["cellId", "offset", "hex"],
      "properties": {
        "cellId": { "$ref": "#/$defs/id" },
        "offset": { "$ref": "#/$defs/uint" },
        "hex": { "$ref": "#/$defs/nonemptyHex" }
      }
    },
    "referenceChange": {
      "type": "object", "additionalProperties": false,
      "required": ["cellId", "index", "value"],
      "properties": {
        "cellId": { "$ref": "#/$defs/id" },
        "index": { "$ref": "#/$defs/uint" },
        "value": { "$ref": "#/$defs/reference" }
      }
    },
    "delta": {
      "type": "object", "additionalProperties": false,
      "required": ["byteChanges", "referenceChanges"],
      "properties": {
        "byteChanges": { "type": "array", "items": { "$ref": "#/$defs/byteChange" } },
        "referenceChanges": { "type": "array", "items": { "$ref": "#/$defs/referenceChange" } }
      }
    },
    "call": {
      "type": "object", "additionalProperties": false,
      "required": ["ordinal", "siteKey", "calleeKey", "callerDelta", "calleeEnter", "calleeLeave", "effect"],
      "properties": {
        "ordinal": { "$ref": "#/$defs/uint" },
        "siteKey": { "$ref": "#/$defs/id" },
        "calleeKey": { "$ref": "#/$defs/id" },
        "callerDelta": { "$ref": "#/$defs/delta" },
        "calleeEnter": { "$ref": "#/$defs/boundaryState" },
        "calleeLeave": { "$ref": "#/$defs/boundaryState" },
        "effect": { "$ref": "#/$defs/delta" }
      }
    }
  }
}
~~~

### B.1 Semantic validation beyond JSON Schema

JSON Schema specifies shape, not all relationships. Before persistence and again before test execution, enforce:

1. Unique target/object/cell/alias/binding IDs; every referenced identity exists.
2. Object extents and total allocation obey limits; alignment is valid; aliases/interior pointers are within allocation bounds. A one-past pointer may be represented for comparison, but cannot authorize a memory read.
3. Cell count/width/stride arithmetic is checked; repeated ranges fit the object; byte lengths equal count * elementWidth; reference counts equal count; pointer widths match the ABI.
4. BASE covers every active target cell exactly once and no target cell depends on a call_argument object not yet alive at entry.
5. Deltas reference only targetCells; byte patches are for byte cells; reference patches use the correct pointer category, valid element index, and existing target identity. All overlaps agree.
6. Callee boundary observations match the supplied schema/binding types and ordinal; writeCells is a subset of observed cells and matches that boundary's schema roles. Writable output observations and target effects agree on overlap. Layout aliases for repeated call schemas are qualified by call ordinal where needed.
7. Calls have consecutive ordinals starting at zero, known site/callee keys, compatible signatures, and valid normal completion.
8. Every call_argument object has an explicit actual-argument binding for its owning call. It is not allocated or initialized with expected input at TARGET_ENTER, and it cannot escape its permitted lifetime.
9. Unknown pointers, code targets, or unsupported adapter return shapes are rejected; no original target address is synthesized from bytes.
10. Final reconstruction is total for targetCells. Missing LEAVE memory does not remove this oracle; LEAVE result bindings obey their supplied types.
11. Schema/prototype fingerprint and requested assurance policy match the compiled adapter. A structurally valid record with unchecked shared state is not automatically an isolated runnable test.
12. Required reads and execution boundary completion were successful; no diagnostics are hidden in a nominal normal_return file.

The C++ validators implement these checks directly over strongly typed values and nlohmann JSON. A new general JSON Schema engine dependency is unnecessary unless later tooling requirements justify it.
