# TTD Function Snapshot Lifecycle

## Purpose

A function snapshot records one observed execution as a portable oracle for testing a replacement implementation. The runtime prepares the function's schema from decompiler High-Pcode and records the selected execution through the debugger contract. Windows Time Travel Debugging is the current replay provider.

The recorder is provider independent: it consumes prepared ENTER/LEAVE schemas, known call sites, and callee identities. Schema derivation and debugger replay are separate responsibilities.

## Capture flow

```mermaid
flowchart LR
    UI[ReCode: Create Snapshot] --> RPC[Snapshot RPC]
    RPC --> DEC[Decompiler: High-Pcode SSA]
    DEC --> PREP[High-Pcode schema preparation]
    PREP --> REC[Provider-independent snapshot recorder]
    REC --> DBG[Debugger execution contract]
    DBG --> TTD[Windows TTD replay provider]
    REC --> OUT[Snapshot JSON and recording-schema sidecar]
```

For a single function, `traceTestSnapshot/create` selects a recording schema in one of two ways:

- Without `schemaFile`, the backend decompiles the selected function, derives a schema from completed High-Pcode SSA and supplied ABI/image/callee facts, then records the snapshot.
- With `schemaFile`, the backend validates and uses the named JSON schema from that function's `build/tests/snapshots/schemas` directory.

Generated schemas use content-addressed names and are reused when the same schema is produced again. `traceTestSnapshot/createAll` prepares schemas automatically for functions that already have generated test projects.

The High-Pcode preparation adapter lives in [`high_pcode_schema.cppm`](../services/test_snapshots/high_pcode_schema.cppm). It identifies memory routes, read/write access, array extents, call sites, and return boundaries. The recorder itself does not decode instructions, analyze Low-Pcode, or infer memory access paths.

## Recording boundaries

1. At target entry, the recorder resolves schema roots and saves their concrete addresses for the invocation. It captures the declared base state, including memory reachable through arguments or module symbols.
2. Before a selected call, it captures changes to the target's declared state and the callee's ENTER bindings.
3. At the callee return boundary, it captures the callee's LEAVE bindings and recorded effects. Target state observed after the call is captured at its continuation.
4. At the target return, it captures target LEAVE bindings and final writable state.

A schema describes registers, module symbols, object routes, cells, element widths, strides, counts or bounded array windows, and read/write permissions. Entry-time roots are resolved once so later register changes do not redirect reads away from the original memory objects. Repeated state is represented by a base plus ordered deltas where the recording format permits it.

The prepared schema can describe direct and imported callees. Each call site identifies the instruction and continuation, and selects mock or pass-through behavior. Imported identities use a module and named symbol; persisted identities do not contain loaded process addresses.

## Artifacts

The runtime writes invocation snapshots beneath the generated function's `build/tests/snapshots` directory. Each portable snapshot links to its recording schema with a relative `schemas/<filename>` path, and schema documents live in the sibling `schemas` directory. Snapshot JSON keeps stable module/RVA and object identities; concrete process addresses are only used while the recorder is attached to the current execution.

The schema documents and their field constraints are listed in [`services/test_snapshots/schemas/README.md`](../services/test_snapshots/schemas/README.md). The snapshot service overview describes the recorder contract, modules, persistence, and limits in [`services/test_snapshots/README.md`](../services/test_snapshots/README.md).

## Components

- [Debugger contract](../core/contracts/debugger.cppm) defines provider-facing execution and state access.
- [Snapshot recorder contract](../core/contracts/test_snapshot_recorder.cppm) defines the prepared recording request and recorder result.
- [Prepared schema model](../core/domain/test_snapshot_schema.cppm) and [portable snapshot model](../core/domain/schema_function_snapshot.cppm) define the address-free records.
- [Provider-independent recorder](../services/test_snapshots/snapshot_recorder.cppm) binds entry state and records call/return boundaries.
- [High-Pcode schema preparation](../services/test_snapshots/high_pcode_schema.cppm) derives target and callee schemas before recording.
- [Windows TTD replay provider](../services/debugger/win_ttd/README.md) supplies the current debugger execution implementation.

## Validation

The provider-independent recorder tests use compiled fixture functions and a scripted debugger provider. They compare complete JSON output against reviewed snapshots and cover arrays, globals, pointer graphs, classes, nested calls, mock effects, and named Windows imports. The High-Pcode schema tests send hand-authored Low-Pcode through the production decompiler and compare the complete derived schema with checked-in JSON baselines. See [the service test guide](../services/test_snapshots/tests/README.md).

The runtime RPC snapshot golden tests are in [`backend_service_snapshot_tests.cppm`](../services/test_snapshots/tests/integration/backend_service_snapshot_tests.cppm). Native Windows TTD replay contract tests are maintained separately in [`replay_contract_tests.cppm`](../services/debugger/win_ttd/tests/replay_contract_tests.cppm).

Run the focused suites from the repository root:

- `build.bat test_snapshots --test`
- `build.bat ttd_replay --test`

The RPC inputs, outputs, schema selection, and relative schema links are documented in the [runtime RPC API](../runtime/rpc/API.md). A recorded snapshot is evidence for its observed invocation; passing recorded cases does not prove behavior for every possible input.
