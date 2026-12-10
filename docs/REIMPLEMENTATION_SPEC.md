# Binary ReCode · Technical specification for reimplementation

**Source baseline** [Fleynaro/binary-recode at 494d7177](https://github.com/Fleynaro/binary-recode/tree/494d71774e462b731121abb3412d4d7468e793b9) on `main`. This document describes the backend, its tools, its local client contracts and the project data they exchange. The separately maintained VS Code extension is an external client. All paths in the diagrams and examples are logical or project-relative unless explicitly described as machine addresses.

A developer opens a Windows executable or a Ghidra archive, navigates the resulting program, corrects inferred facts, asks for source and checks the result against machine execution. ReCode has to remember the corrections, keep unrelated files stable and explain how an expression in a regenerated file relates to a particular instruction. This is why a decoder, a versioned project model, a source generator and a debugger belong in the same product.

Read the chapters in order for an implementation walkthrough. The reference sections at the end let a port author look up field types, operation names and versions without a checkout. Links identify implementation evidence. **Current behavior** describes the selected revision, **port checks** describe observable acceptance criteria, and **targets** denote requirements that still need measurement. A complete native decompiler, external processor specifications, debug engines and compiler toolchains remain dependencies or independent implementation projects. The text specifies behavior and integration boundaries. Exact equivalence of every optimization, malformed input response, emitted token or third-party file reader needs differential tests.

## Contents

1. [The system from three perspectives](#the-system-from-three-perspectives)
1. [Canonical program model](#canonical-program-model)
1. [Session lifecycle and command semantics](#session-lifecycle-and-command-semantics)
1. [Durable history and the projection](#durable-history-and-the-projection)
1. [Concurrency, durable work and resource limits](#concurrency-durable-work-and-resource-limits)
1. [Loading an executable and producing the first listing](#loading-an-executable-and-producing-the-first-listing)
1. [Sleigh translation from bytes to Low P-code](#sleigh-translation-from-bytes-to-low-p-code)
1. [Importing a saved Ghidra Program](#importing-a-saved-ghidra-program)
1. [How analysis converges and publishes results](#how-analysis-converges-and-publishes-results)
1. [Function ID recognition](#function-id-recognition)
1. [BSim graph fingerprints and weighted similarity](#bsim-graph-fingerprints-and-weighted-similarity)
1. [Native decompilation from bytes or Low P-code](#native-decompilation-from-bytes-or-low-p-code)
1. [Durable decompilation, impact analysis and file publication](#durable-decompilation-impact-analysis-and-file-publication)
1. [Reconstructing a C++ source tree](#reconstructing-a-c-source-tree)
1. [Navigation and semantic edits](#navigation-and-semantic-edits)
1. [MASM companions, PE data and executable construction](#masm-companions-pe-data-and-executable-construction)
1. [Process API and interactive workflows](#process-api-and-interactive-workflows)
1. [Debugger sessions and program observation](#debugger-sessions-and-program-observation)
1. [Trace recording and comparative execution statistics](#trace-recording-and-comparative-execution-statistics)
1. [Turning a trace into a function test](#turning-a-trace-into-a-function-test)
1. [Executing Low P-code in a bounded virtual machine](#executing-low-p-code-in-a-bounded-virtual-machine)
1. [Editable replacements, native replay tests and the Patch SDK](#editable-replacements-native-replay-tests-and-the-patch-sdk)
1. [Build, deployment and observability](#build-deployment-and-observability)
1. [Conformance examples and implementation order](#conformance-examples-and-implementation-order)
1. [Native record dictionary](#native-record-dictionary)
1. [SQLite record dictionary](#sqlite-record-dictionary)
1. [RPC method and payload dictionary](#rpc-method-and-payload-dictionary)

## The system from three perspectives

### What a user can do

| User intent | Operation and visible result | State to preserve |
|---|---|---|
| Start or recover a workspace | Initialize/load workspace metadata, create/open a project, inspect status or migrate a GZF archive | Project ID, pinned input, language/compiler metadata, last recoverable sequence |
| Understand bytes | Inspect a bounded listing, operands, masks, references, strings, typed data, symbols, bookmarks or function bodies | Address space, original bytes, candidate identities and provenance |
| Improve analysis | Choose analyzer settings, start work, track progress, inspect changes or revise an instruction, type, function or global | Distinguish transient findings from accepted project changes |
| Understand a function | Ask for CFG, decompilation, p-code, dependency and caller information | Exact ranges and revision, source locations and supporting facts |
| Produce a build | Arrange file membership, emit headers, C++ translation units, MASM and build metadata, refresh affected outputs | File and entity ownership, input generations, diagnostics and published versions |
| Check behavior | Compare live, recorded and emulated execution with source and saved test inputs | Per-session state, module mappings, time positions, snapshots and run results |
| Automate the same work | Use the native facade, framed process protocol, local HTTP endpoint or Python client | Typed failures, pagination, task identity and notification cursors |

### What calls what

Arrows below mean **uses**. The project package is the composition boundary between infrastructure and concrete services. The runtime subdirectories have different dependency budgets.

```mermaid
flowchart TD
    Editor["VS Code or automation"] --> RPC["recode-backend"]
    Native["C++ client"] --> Facade["Bindings and ProjectFacade"]
    RPC --> Session["ProjectSession"]
    Facade --> Session
    RPC --> Debug["Debug sessions and workers"]
    Session --> Runtime["Workers, queues, log and projections"]
    Session --> Engines["Load, decode, analyze, lift and emit"]
    Runtime --> Core["Portable values, contracts and events"]
    Engines --> Core
    Debug --> Core
    Engines --> Specs["SLA, compiler specs and databases"]
```

| Package | Ownership and constraints for a port |
|---|---|
| [core/domain](../core/domain), [contracts](../core/contracts), [events](../core/events) | Copyable values, typed interfaces, schema registry and deterministic event encoders. Keep native handles, database cursors and session locks outside these types. |
| [services](../services) | Binary algorithms, analyzers, archive readers, materialization, emulation and debugger implementations. Each service owns its parsers, diagnostics, fixtures and any native integration. |
| [runtime](../runtime) | Execution, persistence, resource management and query support. [project](../runtime/project) chooses services, holds session state, accepts changes and drives recovery. [api](../runtime/api) gives native clients a narrower entry. |
| [bindings/cpp](../bindings/cpp) | Process and project handles, typed command and result values, query views and backend-independent debugger wrapper. |
| [runtime/rpc](../runtime/rpc) | A stateful JSON-RPC server, local discovery, per-feature adapters, debugger worker protocol, automation scripts and [Python client](../runtime/rpc/python). |
| [sdk/patch](../sdk/patch) | Independent Windows library and generated patch project support. The backend controls its lifecycle across a process boundary. |
| [src](../src), [scripts](../scripts) and [observability](../observability) | Smoke/demo main, workspace and profiling helpers, telemetry implementation and optional local collector stack. |
| [tests](../tests) and suite directories inside the packages | Integration and replay cases, differential oracles, scaling fixtures, generated reports, GoogleTest and client contract checks. |
| [docs](.), [tasks](../tasks), [review](../review) and [todo](../todo) | Architecture material, historical execution evidence, review findings and proposals. A design in one of these folders can predate or exceed shipped behavior. |

### What actually survives a restart

A **fact** is a value such as a function body or symbol name. A **command** requests an operation. A **draft** proposes durable content. An **envelope** fixes its identity and order. A **projection** answers questions about the accepted prefix. An **artifact** is a derivation that has its own input identity and publication state. A **task run** gives long-running work its own lifecycle. A **notification** lets a client catch up. Mixing these concepts creates bugs such as replaying a debugger stop as an edit or treating an old file as a current analysis result.

```mermaid
flowchart TD
    Inputs["PE or GZF, specs, analyst edits"] --> Facts["Validated changes"]
    Facts --> History["events.log and immutable objects"]
    History --> Model["projection.sqlite and current view"]
    Model --> Query["Listing, search, types and functions"]
    Model --> Tasks["runtime.sqlite work and dependency index"]
    Tasks --> Source["Managed files and address maps"]
    Source --> Compare["Compile, debug or compare snapshots"]
    Compare -. "analyst commits a correction" .-> Facts
```

A first pass can follow one function at `ram:0x140001000`. Load the containing image, decode only the necessary window, propose a function with entity `FUN_140001000`, collect its control flow, publish its snapshot and query the function by entry. Rename its display name to `update_counter` while keeping its entity. Ask for decompilation and a source artifact. Resolve the generated expression back to its addresses. Close, reopen, and verify that the same entity still owns the edited name. Later chapters explain what happens if the input is missing, the name conflicts, the function has multiple ranges, an output is stale or a write stops partway through.

## Canonical program model

### Identity, coordinates and knowledge

Treat each [identifier](../core/domain/identifiers.cppm) as a different opaque string type. Project, artifact, entity, namespace, data type, command, event, correlation, causation, operation and analysis run identifiers cannot be exchanged merely because their text matches. Ordinal IDs concatenate a prefix, a hyphen and decimal digits. The canonical address-derived function spelling uses uppercase hex without a prefix after `FUN_`. A revision is an unsigned sequence cursor. Zero denotes the empty history. An object digest names content. File paths, current names and symbol addresses are mutable or non-unique.

An [address](../core/domain/address.cppm) is an interned space name and an unsigned 64-bit offset. Compare names lexically and then offsets. A portable implementation can intern common names and dynamically register others. Space descriptors also give kind, address width, addressable unit size, pointer size, endianness, signed-offset semantics and physical status. Constants, registers, stack slots, temporaries, external entries and image memory at the same numeric offset are different locations. Use a signed displacement where the domain explicitly calls for one. Address addition and subtraction report overflow or underflow.

[Ranges](../core/domain/address_range.cppm) include **both endpoints**. Reject a zero length before computing `last = first + length - 1`. The range set ignores reversed or cross-space insertions, sorts by start and merges adjacent or overlapping intervals only within a space. Test adjacency by a difference after ordering to avoid wrapping past the largest offset. `[10,12]` and `[13,15]` merge. Adding `[20,21]` leaves a gap at 16–19. Converting these into a single containing interval would give the function ownership of four unrelated bytes. PE runtime end RVAs and various file spans use different endpoint conventions. Convert once at their boundary.

[FactState](../core/domain/fact_state.cppm) is an independent tag on each assessed property.

| Tag | Interpretation | Example |
|---|---|---|
| `unknown` | No assessment has established presence | Variables have never been recovered |
| `unavailable` | An assessment lacked enough input | A required type archive was absent |
| `empty` | Deliberate absence is known | The analyst committed an empty variable list |
| `present` | A value exists, including false or zero where valid | A function is known to be non-external |

`CandidateSelectionState` separates `candidate` and `selected`. An analyst may encounter overlapping data interpretations or multiple function candidates at an entry. This is a specific property of those records. The implementation has no universal graph of competing hypotheses or branch-merge conflict interpreter. Preserve the actual resolution rules below.

### Entities and relationships

Arrows identify logical references. Several are optional, ordered or many-valued. This diagram does not prescribe SQL foreign keys.

```mermaid
flowchart TD
    Artifact["Binary artifact"] --> Region["Memory region and bytes"]
    Region --> Listing["Instruction at a qualified address"]
    Listing --> Ref["Reference with origin and operand"]
    Function["Function entity and entry"] --> Blocks["Body ranges and basic blocks"]
    Blocks --> Listing
    Function --> Signature["Prototype and storage"]
    Function --> Locals["Committed variables and live ranges"]
    Signature --> Type["Data type descriptor"]
    Locals --> Type
    Object["Data candidate at a range"] --> Type
    Type --> Field["Fields, elements or parameters"]
    Field --> Type
    Symbol["Symbol"] --> Region
    Symbol --> Namespace["Stable namespace"]
    Function --> Namespace
    Type --> Namespace
```

- A binary artifact identifies the original input by ID, display name, format, locator, byte length and digest. Architecture and resource identities select an instruction language, processor context, compiler model and databases. Memory regions retain permissions and provenance, initialization, backed portions and mapping facts. A zero-filled tail, absent page and zero-valued initialized byte give different evidence.
- An [instruction](../core/domain/instruction.cppm) couples a key and qualified address with length, bytes, mnemonic, assembly text, masks, architecture, provenance, structured operands, flow and derived p-code. Sleigh conversion uses `instruction-<space>-<decimal offset>`. Each operand can carry scalar and location interpretations, relocation status, a value mask and ordered objects. Never reparse display text to recover these values.
- A [reference](../core/domain/reference.cppm) has its own ID, source, optional destination address and/or target entity, optional operand index, kind, origin, location kind, access, flags and provenance. Distinguish direct, conditional, computed and overridden flows, indirection, scalar, stack, external, parameter, reads and writes. Preserve optional shift, offset, stack displacement, location name, primary status and entry-point flags. Keep both endpoint indexes. A cursor can additionally need order sequence and index to break ties.
- A [symbol](../core/domain/symbol.cppm) records the named interpretation of a location or entity. It has kind and origin, including imported, PDB, analyzer, user and Function ID origins. A bookmark is independent of the symbol. It binds its own identity to a listing entry, address, name, category, color, comment, source and modification time. Removing a bookmark leaves code and symbols intact.
- A [data object](../core/domain/data_object.cppm) binds an ID to a range, type and value facts, display, selection, read-only, alignment and string flags plus provenance. Keep its ID even if another candidate occupies the same range. `DefineData` validates the range and enum states, requires a nonempty identity and nonempty present facts, forces selection and schedules work for the old and new affected locations.
- A [function](../core/domain/function.cppm) has a composite key, current and imported names, namespace, discontiguous body, instruction starts, CFG, optional thunk destination, external/no-return flags, stack frame, prototype, variables, provenance and analysis status. Keep listing staleness and undefined status. Address lookup yields candidates. A mutation must still resolve the requested logical target. A decompiler guess becomes a committed variable only through the corresponding state update.

### Reconstructing the listing CFG

1. Restrict instructions to the entry space. If the function names instruction starts, use those offsets. Otherwise include starts inside its body. With sorted input, lower-bound each range and walk to its inclusive end. Sort owned records and remove duplicate addresses.
2. For nonempty input mark the first record as a leader. Mark an owned target of a branch, conditional branch or indirect branch. Mark the next record after each such transfer, return, terminal operation or discontinuity. Test contiguity using checked addition of at least one byte. An ordinary continuing call alone does not split this graph.
3. Name blocks `<entity>.block.<zero-based ordinal>`. Give each its ordered starts and an inclusive interval up to the last instruction's final byte, saturating at the maximum offset. Make a start-to-block table.
4. Add a target successor for an owned branch destination. Add fallthrough only for positive length, a reported fallthrough and an exact contiguous next start. This builder suppresses same-block successors and duplicates. Derive predecessors by inversion. Mark the block containing the entry, defaulting to the first, then mark non-entry sinks as exits. Empty input gives no blocks.

For a conditional branch at `0x1000` of length two targeting `0x1005`, followed by a three-byte straight-line operation at `0x1002` and a return at `0x1005`, block zero has successors 2 and 1, in that insertion order. Block 1 falls through to 2. Remove `0x1002` and the fallthrough from 0 disappears. The decompiler builds its own richer graph later, so a collapsed edge here cannot prove a machine loop is absent.

### Prototypes, composite types and namespaces

A function prototype has a return type and return storage pieces, ordered parameters with persistent IDs, ordinal, type, storage, indirect flag and comment, calling convention/compiler spec, source, comment and variadic, no-return, inline and this-call flags. A variable carries an ID, assessed name, type, possibly split storage and live ranges, provenance, isolated and committed flags and optional first-use address. A replacement list requires unique nonempty IDs, consistent present facts and ordered same-space endpoints in each live range. Supplied pieces and values upgrade their states. An empty replacement explicitly clears the list.

A [type](../core/domain/data_type.cppm) is a graph node. Keep ID, path, source name, canonical spelling, namespace ID and path, kind, size, alignment, signedness, element ID and count, fields, enum members, optional prototype and archive, dynamic handler ID, declaration, comment, priority and revision. Allocate identities first and resolve edges in another pass. This permits a pointer to its containing structure. Pointer edges and complete by-value dependencies have different declaration requirements.

| Validation | Required behavior |
|---|---|
| Layout | Nonzero alignment must be a power of two. Nonzero size must be a multiple of nonzero alignment. Widen before computing ends. |
| Struct and union fields | Retain ID, ordinal, offset, byte length, bit offset and size, type ID, name and comment. Require positive storage, zero bit offset for regular fields, bits within storage, ends within known size and unique names. This validator alone does not forbid every overlap. |
| Duplicate imported field names | Visit fields in stable ordinal order. Keep the first spelling, then try a trailing underscore, then `_2`, `_3` and so on until unused. Preserve the original vector order. |
| Enumeration | Width is 1, 2, 4 or 8 bytes. Reject duplicate names and out-of-range values. The signed 64-bit member carrier caps even unsigned 8-byte enum values at `INT64_MAX`. Distinct names may share a value. |
| Function definition type | Preserve textual parameter and return storage, return type and call flags. Parameter names in a supplied signature must be unique. |

Keep the original human name separate from the compilable spelling. A namespace has a stable identity and a current path. Creation reserves the path. A rename checks the expected path, computes descendant paths and rejects collisions. Resolve current paths by ID so old snapshots remain interpretable. Renaming a namespace can affect dependent text, filenames and include paths without changing the meaning of an old event. Preserve imported provenance during normalization. Consult the [namespace identity rules](../core/domain/namespace_identity.cppm) and [inference helper](../core/domain/entity_namespace_inference.cppm) when calibrating an importer.

Namespace inference uses evidence from eligible entities. Collect candidate prefixes from underscore boundaries and supported camel-case boundaries, skipping leading underscores. Count a candidate once per contributing entity. Require at least six distinct supporters and valid identifier components of at least two characters. On a name, prefer the supported leading camel-case candidate, then a supported two-component underscore prefix with a remaining suffix, then the first component. Limit the move to two leading name components. Traverse at most eight existing namespace components for this inference, leaving deeper ones intact. Keep the support calculation separate from application so that input order does not give the last few symbols a different policy.

## Session lifecycle and command semantics

### From process start to a usable project

[RuntimeCore](../runtime/project/runtime_core.cppm) owns a worker pool, an event bus and a [ProjectManager](../runtime/project/project_manager.cppm). The manager serializes opens and returns its existing session for an already open project ID. One process can hold several native sessions. The RPC backend holds a selected project and associated request state. Remove a session from the manager under lock, then close it outside that lock. Runtime shutdown closes sessions before joining the worker pool and is repeat-safe.

The native handle sequence is `Runtime.create → open(config) → Project.load → analyze → view/decompile/execute → close → shutdown`. The bindings wrap a [ProjectFacade](../runtime/api/project_facade.cppm). A native view exposes revision, function and instruction collections. Convenient bulk native access may copy the whole collection. Use a bounded query for an interactive viewport.

| Workspace location | Purpose and restart rule |
|---|---|
| `.recode/project.json` | RPC project descriptor with ID, name, root, input path, architecture, compiler and analysis/migration metadata. Keep paths and metadata paired with the correct project. |
| `.recode/runtime/input-manifest.v1` and `inputs/<digest>.bin` beneath the runtime directory | Portable PE identity and local materialization of captured bytes. The manifest and referenced object pin the input. The local binary copy can be restored after verification. |
| `.recode/runtime/events.log` and `event-blobs/` beneath that directory | Ordered authoritative envelopes and retained payloads. Preserve both. |
| `.recode/runtime/objects/` | Immutable packs for input, memory, instruction chunks and other published objects. A valid log can still reference a missing object. |
| `.recode/runtime/projection.sqlite` | Replaceable indexed query projection. Rebuild from history when its checkpoint cannot be trusted. |
| `.recode/runtime/runtime.sqlite` | Durable queue, runs, dependency and artifact records. Treat it as operational state with its own identity and component versions. Replaying the event log alone cannot recreate all of this state. |
| `recode/` below the workspace | User-visible source tree, build integration and generated assets. Preserve manual content, project outputs, traces and tests when closing. |

A native caller supplies the runtime directory directly. The paths above describe the RPC arrangement. A consistent backup must include the project descriptor, retained inputs and objects, history, sidecar, source tree and any locally required resources. Quiesce writers and checkpoint SQLite journals or take a coordinated online backup. Copying just the main database filenames while WAL is active can omit committed changes.

```mermaid
flowchart TD
    Open["Open project ID"] --> Found{"Already managed?"}
    Found -->|Yes| Reuse["Return existing session"]
    Found -->|No| Init["Open objects and projection, then log"]
    Init --> Sidecar["Verify runtime database and prepare dispatchers"]
    Sidecar --> Recover["Recover projection and reclaim work"]
    Recover --> Empty{"Revision zero?"}
    Empty -->|Yes| First["Append ProjectCreated"]
    First --> Ready["Subscribe and start maintenance"]
    Empty -->|No| Ready
    Ready --> Source{"Source of facts"}
    Source -->|PE| Load["Resolve pinned input and seed image"]
    Source -->|Archive| Import["Use normalized archive facts"]
    Load --> Serve["Serve requests and admit work"]
    Import --> Serve
```

[ProjectSession](../runtime/project/project_session.cppm) creates its directory, opens objects, selects SQLite mode and opens the projection before the log so the latter can consult its indexes. Attach the log to the query store. Probe an existing sidecar read-only for the application identity (`0x52454344` is the ReCode ID) before opening it for writes. Open queue and dependency components, create the software model, register a session ID and start dispatchers with dispatch gated. Install the core entry analyzer. Recover the model, finish the rank index after a full rebuild, release recovered batch gates, reclaim expired and abandoned leases and promote due retries.

The session is now open at the projection revision. A fresh one commits `ProjectCreated` once with key `project-created`. A reopened one increases its operation counter using time and revision to avoid reusing recent operation IDs. Subscribe to automatic triggers, enable appropriate dispatchers when service callbacks are ready and start background dependency and listing-rank backfill. A native configuration can request early dispatch. RPC defers it so a recovered task cannot publish through an uninitialized callback.

Opening the session, loading an image and completing a profile are separate milestones. Native defaults include automatic analysis enabled and legacy promotion disabled. The [RPC configuration](../runtime/rpc/backend_service.cppm) requests strict PE parsing, directory decoding and legacy promotion. A new ordinary RPC project waits for Analyze. An analyzed PE or explicit fixture can enable automatic work. A migrated project uses imported listing publications. Restore the source revision overlay as `max(0, max(latestFileRevision, latestFileGeneration) − canonicalRevision)`. An old process's durable publications must never appear newer than every subsequent edit.

The [portable input path](../runtime/project/input_manifest.cppm) records the artifact, source length and SHA-256, object namespace `binary-input` schema 1, loader identity `recode-pe-loader-mapping.v1` and mapped-image facts. The text starts with `RECODE_INPUT_MANIFEST` and version 1. Validate the portable flag, identity, lengths, mapping, section facts and hashes. During initial capture stream the original into the object store. When checking an existing original, a changed digest is an error. A missing original can be satisfied by the pinned object. Restore an absent or invalid local cache through a temporary file, hash it and publish only on agreement. Preserve the distinction between an external locator and the file actually used by the loader. A usable projection enables a fast model open. Specific PE loading paths can still verify bytes or reconstruct the decoder and bounded seeds.

On close, stop rank and dependency maintenance and durable dispatchers, mark the session closing, clear decoder and memory read handles, cancel an active analysis, prevent further automatic scheduling and unsubscribe. Wait for analysis to leave its commit path. Close the log and the queue session and mark the project closed. Release process-local caches and debugger state. A client receiving `project_closed` should abandon its old handles.

### Commands that actually execute

[CommandRequest](../core/contracts/command.cppm) carries an ID, project, correlation, optional causation and revision precondition alongside a typed payload. Dispatch directly or submit through the worker pool. The session visits the payload and returns a typed result or error. A response carries command ID, status, optional result, appended IDs when supplied, optional committed revision and diagnostics. A successful outer transport can carry a rejected command. A completed worker can carry a domain failure.

| Session handlers | Behavior |
|---|---|
| `LoadPrimaryBinary`, `StartAnalysis`, `DecompileFunction` and `CloseProject` | Delegate to lifecycle or operation paths. The decompile command waits for a result. RPC analysis admission has its own asynchronous response contract. |
| `CreateFunction`, `RenameFunction`, `AssignFunctionSignature` and `AssignFunctionVariables` | Commit an entire new function snapshot. Normalize the source name, mark assessed facts and seed function dependency refresh where applicable. Preserve unrelated fields on edits. |
| `AssignSymbolComment` and `RenameSymbol` | Update the symbol snapshot. Global renames require an address-backed global, a name of 1–4,096 bytes and a check for conflicting global names. |
| `DefineData` and `RemoveDataObject` | Select or remove the identified data interpretation and propagate affected dependency keys. |
| `SetInstructionOverride` | Fence an address edit against its active base or apply an undo/redo event. The default expectation is the current checkpoint. |
| `CreateProject`, `DecodeInstruction`, `DecodeInstructionBatch`, `IdentifyFunction`, `AddReference` and `SetFlowOverride` | These are declared payload alternatives. The generic handler in this session returns `rejected` with an `unsupported` warning. Use the actual manager, analysis, decoder or edit surface for the supported operations. |

A typed failure has a code, explanatory message and, where available, remediation and subordinate diagnostics. Distinguish a malformed argument from an unavailable resource, wrong resource identity, conflict, exhausted capacity, cancellation, corrupt history, failed projection and failed generation. In particular, inspect whether a failed operation already crossed the append boundary.

## Durable history and the projection

### One serialized commitment

The [coordinator](../runtime/projections/projection_coordinator.cppm) serializes project commits. Before appending, compare an optional expected revision with the current head. Only proceed across a mismatch when the supplied rebase check proves the change safe. Legitimate retries must respect both this check and the event-key test. Commit hooks can hold related durable work behind a gate so an asynchronous worker cannot observe half a change.

```mermaid
sequenceDiagram
    participant P as Session
    participant C as Coordinator
    participant L as Log
    participant Q as SQLite
    participant V as Model and bus
    P->>C: Drafts, expected revision, hooks
    C->>C: Check head and preconditions
    C->>L: Validate and append new members
    L-->>C: Batch with assigned identities
    C->>Q: Persist reducers and checkpoint together
    alt Projection fails
        C-->>P: committed_projection_pending
    else Projection commits
        C->>V: Advance or apply live model
        V->>V: Deliver to subscribers
        alt Subscriber fails
            C-->>P: committed_notification_pending
        else Delivery succeeds
            C-->>P: Committed revision
        end
    end
```

1. For a nonempty key, check both committed and staged entries in the same project. A candidate hash match still requires the full key and content check. Compare project, aggregate kind, aggregate ID, event type, schema and exact payload. Correlation, causation and producer metadata do not enter that content comparison. Return the original envelope on equality. Reject changed content with `conflict`. Duplicate result entries can therefore name the same physical event.
2. Assign consecutive sequence numbers and `event-<sequence>` IDs to new entries, capture epoch milliseconds and attach lineage. Check exhaustion. Retain large payloads before making their references visible. Encode only new members into one frame, write and flush it, then publish append bookkeeping. A failed write attempts to restore the original length. A failed rollback requires recovery.
3. In one SQLite transaction apply event identity and searchable history metadata, subject reducers and the completed checkpoint. Preserve monotonically advancing current records on a duplicate. An append followed by a persistence or live-apply failure yields `committed_projection_pending`. An event already exists even if the current view still appears old. Recover before submitting a distinct edit. Caller cancellation after persistence may not interrupt live catch-up.
4. Apply the in-memory reducers or advance a verified SQLite-backed read head where supported. Publish to the [event bus](../runtime/event_bus/event_bus.cppm) last. Subscriber delivery can repeat. Deduplicate downstream effects by event identity. `committed_notification_pending` means the facts are already visible. This is distinct from a lost HTTP notification.
5. A multi-chunk operation can expose earlier valid chunks after a later failure. The initial revision guard applies to the first chunk. Retry preserving producer keys and verify the resulting prefix. Do not promise transactional visibility over a whole migration or analysis run.

A useful fault test starts with revision 40. Append A, a duplicate of A and B under distinct A/B keys. Only two new members reach disk, at 41 and 42. Fail the SQLite transaction. After repair the query head must be 42, with one record for each effect. Retry the same payloads against a valid head and expect no additional sequence. Reuse A's key with a different byte in its payload and expect a conflict.

### Physical event encoding

[AppendOnlyLog](../runtime/event_store/append_only_log.cppm), [EventCodec](../runtime/event_store/event_codec.cppm) and [event values](../core/events/event.cppm) define the wire. Use little-endian unsigned integers. In this grammar `str` is a `u64` byte count followed by exactly that many bytes. Parentheses mean concatenation and brackets mean repetition as counted on the left.

```text
frame       = "NGHEVT01" u32(2) u64(bodyLength) u32(checksum(body)) body
body        = u64(count) [u64(memberLength) member]
member      = inline | retained
common      = str(eventId) u64(sequence) str(project) str(aggregateKind)
              str(aggregateId) str(eventType) u32(schema) u64(createdAtMs)
              str(correlation) str(causationOrEmpty) str(source) str(idempotencyKey)
inline      = common str(payload)
retained    = "EVT2" common u64(originalLength) str(sha256Hex)
```

Compute the frame checksum as FNV-1a over the body. Start at 2,166,136,261, XOR each unsigned byte and multiply by 16,777,619 modulo 2³². The envelope checksum covers its encoded member. The header is 24 bytes. Reject empty physical batches, trailing bytes, impossible lengths, unsupported versions and invalid ordering. The append contract permits up to 16,384 entries, 64 MiB input and 128 MiB encoded batch. Normal chunk targets are 1,024 events or 8 MiB input, with at most 4,096 events in a read batch. A coarse physical frame sanity bound is 1 TiB. It is never an allocation instruction.

Default inline threshold is 1 MiB. Above it, publish the exact serialized bytes under their SHA-256 in [event-blobs](../runtime/storage/retained_blob_store.cppm), up to 64 MiB per payload. Verify length and digest on hydration. The digest belongs to the original bytes, independently of the envelope. Standalone log opens default to eager retained-object verification. Project opens defer this work. A missing cold blob can therefore surface on a later detail read.

Most payloads concatenate `key=value;` fields. Prefix a literal backslash, equals sign or semicolon in a value with a backslash. Encode booleans and decimal fields as required by their schemas. The ordered-map encoder visits key order, the initializer-list encoder preserves the supplied order. Nested values use counts and indexed field prefixes. A decoder tracks escape and value modes, inserts completed nonempty keys, and resets on each unescaped terminator. The first duplicate key wins in this map decoder. Family-specific validation must still check required keys, numeric syntax, ranges and consistency. For example `project=demo;` is the complete creation payload for project `demo`. A literal value `a=b;c` serializes as `value=a\=b\;c;`.

### Event families and reducers

These are the 27 active writer schemas from the [registry](../core/events/schema_registry.cppm). It also admits `MemoryStateChanged` version 2 and `FunctionStateChanged` version 3 at registry validation. Other old versions cannot be inferred from helper functions that still exist in an individual decoder. Preserve schema checks at both the envelope and payload boundaries.

| Event | Version | Content and reduction |
|---|---:|---|
| `ProjectCreated` | 1 | Project identity. Establish history once. Metadata setup also takes place outside the reducer. |
| `ProjectInputsChanged` | 1 | Artifact ID, name, format, locator, digest, size. The `inputs-v2-` key hashes the whole payload, including the locator. |
| `MemoryStateChanged` | 3 | Region, permissions, mapping, artifact facts and content-object identity. Replace the current region. |
| `DataObjectStateChanged` | 1 | Range, assessed type/value, selection, flags and provenance. Update typed data and string search. |
| `DataObjectRemoved` | 1 | Tombstone the specific data entity. Release its current entry and derived postings. |
| `ListingStateChanged` | 2 | Complete typed instruction snapshot with operand and flow data. Maintain address and direct-flow lookup. |
| `ListingChunkPublished` | 1 | Activate one immutable scope with owner, source, fingerprint and object reference. Replace affected derived flow and rank data. |
| `ListingChunkUnpublished` | 1 | Clear that producer's scope and derived flow. Preserve history and unrelated producers. |
| `InstructionOverrideChanged` | 1 | Overlay identity, operation, base or target identity, address and operation-specific data. Apply or toggle the effective instruction. |
| `BookmarkStateChanged` | 1 | Complete bookmark snapshot. Upsert by project and ID and update search text. |
| `BookmarkRemoved` | 1 | Delete the current bookmark and its index posting. |
| `AnalyzerReferenceSetStateChanged` | 2 | Complete replacement for one producer/resource scope, including an authoritative empty result. |
| `AnalyzerReferenceSetPart` | 1 | Stage one bounded part under a set ID. Keep it invisible to current queries. |
| `AnalyzerReferenceSetManifest` | 1 | Validate ordered part metadata, counts and digests. Switch the active set and remove old rows transactionally. |
| `FunctionStateChanged` | 6 | Store identity, original/current spelling, namespace, exact ranges, CFG, flags including undefined status, assessed signature, thunk, frame and committed locals. Refresh lookup, type edges and current event pointer. |
| `SymbolStateChanged` | 5 | Upsert symbol identity, source and canonical names, namespace, class, address or external identity and type/comment metadata. Update search and global ownership. |
| `SymbolRemoved` | 1 | Remove that symbol, its current pointer and postings. |
| `TypeStateChanged` | 7 | Replace a type node, layout and children, namespace and provenance. Reindex current type references and search. |
| `TypeRemoved` | 1 | Drop the current type and applicable derived rows. Historical definitions remain addressable. |
| `NamespaceCreated` | 1 | Reserve stable namespace ID and current path. |
| `NamespaceRenamed` | 1 | Compare the old path, rename the subtree by ID and enforce unique current paths. |
| `GeneratedSourceFileStateChanged` | 2 | Persist file identity, layout and membership information. A file record is separate from rendered bytes. |
| `GeneratedSourceFileRemoved` | 1 | Remove the identified current file record. Track corresponding physical removals at publication. |
| `GeneratedSourceMemberStateChanged` | 1 | Assign or reorder a member in a managed file. Preserve role and order. |
| `GeneratedSourceMemberRemoved` | 1 | Remove the targeted assignment. The underlying function or type can still exist. |
| `AnalysisRunStateChanged` | 1 | Record a run lifecycle transition. Fine-grained progress belongs to the progress channel. |
| `ProjectMigrationImported` | 1 | Describe a completed migration and its immutable snapshot reference. Imported normal entities also have their own events. |

A function snapshot is compact. Keep its structural facts, recover instructions from the listing and rederive p-code when needed. The function encoder sorts keys and fingerprints the signature fields. Its content-derived key also covers changes to topology and termination. A user command may supply its own key. Reference sets implement a different publication protocol. A single replacement is bounded to 100,000 rows and 32 MiB. Staging permits 1,024 rows or 4 MiB per part and up to 32,768 parts. Stage all slices before activation. If the second slice of three fails, a query still sees the old complete set. Never merge an incomplete rerun into the new active scope.

### Field names for nested records

The [function writer](../core/events/function_events.cppm) and [type writer](../core/events/type_events.cppm) illustrate how to reconstruct an entire subtree from a flat payload. In this notation `i` and `j` are zero-based decimal positions. A group `p.{a,b}` expands to keys `p.a` and `p.b`. A piece expands to `space,offset,size` and an interval to `start_space,start,end_space,end`. Use the declared count to enumerate a collection. A lexical ordering will place `10` ahead of `2`. Indexed positions and declared ordinals have separate roles. Encode flag values as `1` or `0` and fact states as their underlying decimal integers.

**FunctionStateChanged v6** uses the function entity ID as its aggregate ID. The writer stores the canonical spelling in `name` and the original display form in `source_name`. Preserve the optional thunk target, stack pieces, disjoint owned ranges and both directions of the CFG. Only committed variables are included.

```text
id space entry name source_name namespace namespace_id end status no_return external
is_undefined external_state thunk_target_state stack_frame_state stack_frame_piece_count
signature_state has_signature variables_state variable_count body_range_count block_count signature_id
[thunk_target_id thunk_target_space thunk_target_entry]
stack_frame.piece.i.{space,offset,size}
body_range.i.{start_space,start,end_space,end}
variable.i.{id,name_state,name,type_state,type,storage_state,storage_count,live_ranges_state,
            live_range_count,source,isolated,committed,first_use_state,first_use}
variable.i.storage.j.{space,offset,size}
variable.i.live_range.j.{start_space,start,end_space,end}
block.i.{id,kind,range_count,successor_count,predecessor_count}
block.i.range.j.{start_space,start,end_space,end}
block.i.successor.j
block.i.predecessor.j
signature.{comment,return_type,calling_convention,compiler_spec_id,variadic,no_return,inline,
           this_call,source,parameter_count,return_storage_count}
signature.return_storage.i.{space,offset,size}
signature.parameter.i.{name,type,id,ordinal,indirect,comment,storage_count}
signature.parameter.i.storage.j.{space,offset,size}
```

If the signature exists and the assessed state is present, filter the sorted fields to names starting with `signature.`, encode each complete escaped field with its terminator and take the hexadecimal SHA-256 of the concatenation. Otherwise use the empty string. Substitute the result into `signature_id` before encoding the whole sorted map. The underscore prevents this placeholder from hashing itself. For example, changing a block successor changes the snapshot digest but leaves the signature digest intact.

**TypeStateChanged v7** has a separate convention for an inline function signature. Here storage is a serialized field at each position. Fields of a composite type have byte and bit coordinates, explicit lengths and stable child IDs. The declared element link and count describe derived types. The dynamic type field is conditional.

```text
id path name source_name namespace namespace_id kind size alignment signed element_type
element_count source_archive [dynamic_type_id] declaration comment source_priority revision
field_count enum_count has_signature
field.i.{id,name,type_id,offset,length,bit_offset,bit_size,ordinal,comment}
enum.i.{id,name,value,ordinal,comment}
signature.{return_type,calling_convention,variadic,no_return,inline,this_call,
           return_storage,parameter_count}
signature.parameter.i.{id,name,type_id,ordinal,storage,comment}
```

A useful round trip contains two fields with overlapping byte offsets and distinct bit offsets, a name containing `;`, one parameter split over two pieces in a function record and two disjoint body ranges. Compare restored child IDs, layout, piece order, fact states and signature identity. A comparison of pretty-printed declarations alone will miss most of these losses.

### Checkpoints, integrity and crash recovery

Use SHA-256 hex and define `F(s)` as decimal byte length, a literal colon, the bytes and a vertical bar. Start the history prefix at `SHA256("recode-event-history-prefix-v1:empty")`. For each new event hash the concatenated `F` encodings of the following items in order.

```text
"recode-event-history-prefix-v1", previousPrefix, project, eventId,
decimal(sequence), decimal(createdAt), aggregateKind, aggregateId,
eventType, decimal(schema), correlation, causationOrEmpty, source,
idempotencyKey, decimal(payloadLength), sha256Hex(payload)
```

For a retained member reuse its verified digest. Compute the branch identifier as `SHA256("recode-projection-branch-v1" + F(project) + F(prefix))`. The literal initial tag in this second expression is unframed. Equal revisions alone cannot distinguish two histories with different payloads.

```mermaid
flowchart TD
    C["Read checkpoint and log head"] --> Check{"Project, event, prefix, branch, schema and objects valid?"}
    Check -->|No| Reset["Reset disposable projection"]
    Reset --> Full["Replay checked history"]
    Check -->|Yes| Same{"At log head?"}
    Same -->|Yes| Reuse["Restore verified head where supported"]
    Same -->|Behind| Tail["Persist missing suffix"]
    Full --> Verify["Compare final durable and live revisions"]
    Tail --> Verify
    Reuse --> Verify
    Verify -->|Mismatch| Fail["Report recovery failure"]
    Verify -->|Equal| Serve["Admit project work"]
```

- On a compatible indexed open, compare the SQLite checkpoint with its latest history member and check frame headers and counts. Keep up to 65,536 frame locations. Skip cold member bodies, resolve IDs and keys via SQLite and verify selected frames on demand. A small verified-frame cache and coalesced cold reads are tied to file identity. Explicit eager checks and invalid index conditions lead to checked scanning.
- A physically incomplete final frame can be truncated to the preceding good boundary. A complete corrupt frame, bad digest, incompatible schema or impossible reference is a diagnostic. Silently skipping it would fabricate a different program.
- The [format constants](../runtime/storage/format_versions.cppm) select projection `user_version=24` and resolver 14. Check the exact event boundary, project, event ID, prefix, branch, schema, resolver and object-manifest validity. A verified current projection can supply the read head directly. A valid older checkpoint permits tail persistence. Recovery can still walk earlier history to reconstruct the in-memory view. An invalid checkpoint or explicit rebuild resets the projection and reapplies history in bounded batches. Replay uses committed data without invoking the original analyzers.
- A change to one mutable sidecar component has its own upgrade or rejection behavior. Never equate the version of an event family, log frame, object, projection, dependency index and queue. Back up before examining an incompatible project. Missing original facts cannot be repaired by dropping a database.

### Immutable packs and the instruction index

[ObjectStore](../runtime/storage/objects/object_store.cppm) identifies canonical uncompressed bytes by SHA-256. Validate namespace, payload schema and length as well. Write a temporary pack, verify it and publish by atomic rename. An already present verified object can be reused. A failure after rename but before event append can leave an unreferenced object. A pack reachable from an older event is still needed for replay.

| Pack area | Ordered representation |
|---|---|
| Header | `REOBJPK1`, u16 major 1, u16 minor 0, u32 header length, u16 namespace length, u8 codec, u8 codec revision 1, u32 payload schema, u32 segment size, u64 plaintext length, u64 segment count, u64 index offset, namespace bytes, 32 raw digest bytes, u32 CRC-32 of preceding header bytes. Total length is 88 plus namespace length. |
| Segments | Independently encoded plaintext spans using raw 0, LZ4 block 1 or Zstandard frame 2. Defaults in the general store are 1 MiB segments and a 64 MiB maximum read range. The project session selects Zstandard and a 32 GiB object ceiling. |
| Index | Each entry is u64 plaintext offset, u64 file offset, u32 encoded length, u32 plaintext length, u32 plaintext CRC-32 and reserved u32 zero. A u32 CRC-32 follows the serialized index. |

Check bounds before allocation or seeking. For a range read, find intersecting segments, decompress independently, verify length and CRC and copy the requested portions. Full verification also recomputes the object SHA-256. Logical listing scopes are independent of the physical codec segment size.

[Instruction chunks](../runtime/storage/listing/instruction_chunk.cppm) use payload schema 2, magic `RELIST02` and version 2.1. The reader also recognizes minor 0 with no feature bits. Align a start address down to 16 KiB, ending at `start + 16383`. Assign a straddling instruction to its start scope. An overlap lookup can require a preceding scope. Validate unique starts, positive lengths, owner identity, digest, decoder fingerprint and sorted context intervals before publication.

The fixed fields after magic are major/minor, byte order and layout (both 1), feature bits, scope size and inclusive bounds, record, context and dictionary counts and body length. Six bounded strings identify space, module, producer, candidate, input digest and decoder. Feature bit `0x0001` describes compact flow projection. Reject unknown required features. Encode the dictionary and context intervals, then address deltas from scope start or previous start, length, flags, context index, candidate, ambiguity and provenance indexes, optional mask and tagged extensions. Use unsigned variable-length integers for deltas, lengths and indexes, and preserve typed listing extensions. Reject unknown required tags, invalid indexes and trailing data. Bound records to 16,384 per scope, instruction length to 1 MiB, serialized data to 64 MiB and dictionary and owned text to 16 MiB each.

[Publication](../runtime/storage/listing/instruction_chunk_publisher.cppm) stages and verifies the immutable object first. A publication event then replaces its scope. On replay cross-check object metadata against the event. The instruction at a start address has one active identity. A user overlay retains the module, base producer, candidate and optional publication identity. Reject an edit against a republished base. A replacement needs matching address, nonzero length and exactly that many bytes. A mask has to match the current length. A context edit requires values. Undefinition hides the base. Revert and restore target an earlier override by identity, preserving both history and the original bytes. Override and target IDs are bounded to 256 bytes. Recompute affected flow, rank and dependencies.

A useful boundary case is a four-byte instruction beginning at `0x3ffe` followed by an instruction at `0x4002`. Query `0x4000` as an interior byte. The answer must still be attributed to the first instruction. A mask-only edit must preserve its bytes. Undo the edit, replace the publication and replay a stale edit against the original publication. Expect a conflict instead of silently applying it to a different decode.

## Concurrency, durable work and resource limits

### Three kinds of scheduling

1. [WorkerPool](../runtime/workers/worker_pool.cppm) schedules process-local callables. Default threads are `max(1, hardware_concurrency − 1)` with a safe fallback on zero. Default queue capacity is 256. Reject zero capacity. Priorities are interactive 0, analysis 100 and background 200, then enqueue sequence. A project label on a task is insufficient evidence of per-project round-robin fairness.
2. [CommandDispatcher](../runtime/dispatcher/command_dispatcher.cppm) executes an application command inline or retains its session and request in a pool submission. An operation owns cancellation, completion and progress. The core sees a read-only cancellation query. A callable can return a failed domain result while its operation is `completed`. Exceptions produce a failed task. The default progress channel retains the newest 64 updates and drains them in publication order.
3. [SqliteTaskQueue](../runtime/task_queue/sqlite_task_queue.cppm) persists logical work, generations, claims and outcomes. The [dispatcher](../runtime/task_queue/dispatcher.cppm) runs handlers through lane-specific callbacks. The database contains bounded, serializable request metadata. Native engines, thread handles and callbacks are reconstructed on demand.

Pool submission can reject immediately, wait for capacity, or use the bounded deferred lane for nonblocking callbacks. That second lane holds at most another queue's worth of pending work. Promote deferred submissions by priority and sequence when capacity opens. Never wait indefinitely for a task whose publication needs a lock owned by the waiter. Propagate telemetry and operation identity across submission, execution, cancellation and settlement.

| Durable lane | Capacity and role |
|---|---|
| `decompilation` | With `N ≥ 1` shared workers, reserve `min(N−1, N≥15 ? 1 : 3)`. Use at least one and at most 14 of the remainder. Function artifacts, source owners and coordinators use this lane. |
| `analysis` | One slot. Execute an analysis run or automatic delta through the session. |
| `masm_generation` | Integer quarter of the shared pool clamped to 1–4 slots for section inventory and section work. |
| `masm_companion_generation` | Eight slots for function companions. Lane limits do not create an additional pool of native decompiler workers. |

### What a queue identity means

A logical task remains stable across reruns. Key it by queue, task kind and canonical parameters, retaining full parameters to check a hash match. Track a deduplication key, resource/function ID, request and restart payloads, requested revision, input fingerprint, priority, parent when relevant, progress, attempts, run IDs, operation context and lease. An admission reports `taskId`, whether a logical row was reused and whether a **new run** was created. Both booleans can be true.

```mermaid
stateDiagram-v2
    [*] --> Pending
    Pending --> Running: eligible and claimed
    Pending --> Paused: pause
    Paused --> Pending: resume
    Running --> RetryWait: transient failure
    RetryWait --> Pending: due
    Running --> Completed: publish under lease
    Running --> Failed: terminal error
    Running --> Superseded: newer input
    Running --> Cancelled: stop observed
    Failed --> Pending: restart as new run
    Completed --> Pending: explicitly restart
    Superseded --> [*]
    Cancelled --> [*]
```

The diagram summarizes visible states across logical task runs. A running worker can still hold an old lease while the row's newest generation is waiting. Never infer permission to publish from a task ID alone.

- Coalesce identical active submissions and allow priority escalation. Changed input can supersede unfinished work. A retry policy may create a fresh run from a failed row without redoing a completed one. Keep `active_run_id` separate from `current_run_id`. Check lease owner, run and input generation at publication. An old worker finishing after a replacement must leave the new result intact.
- A pre-append admission can be associated with a closed batch gate. Claims exclude unreleased batches. Complete the mutation protocol before making its children executable. Reconcile residual gates and abandoned sessions at startup. Two different databases and a log do not form one implicit distributed transaction.
- Claim atomically by lane in ascending priority, update time, attempt count and task ID order. A homogeneous group reserves one worker slot. Limit a group to 50 members and account for work units. A first oversized item can run alone. Process members serially, retaining individual durable outcomes. The current budgets are **100** for `decompile_function`, **4** for `regenerate_source_file`, **4** for `regenerate_masm_companion` and **1** otherwise. The function estimate uses prior source lines with minimum one, or ten when missing. The source estimate rounds prior output up in 64 KiB units with minimum one.
- Heartbeat sessions and grouped claims roughly every second, renewing grouped leases by an hour, and revisit abandoned leases every ten seconds. Requeue unfinished work and avoid charging an attempt for a grouped member that never started. A stopped or paused coordinator must not cancel unrelated consumers of shared parentless `decompile_function` tasks.
- A retryable failure uses `250 ms × 2^min(max(attempt−1,0),8)`. Ordinary failures get up to five attempts. `source_refresh` permits up to 1,000 while coordinating bounded work. Invalid input, unsupported capability and `generation_failed` bypass this retry path. Distinguish cooperative yielding from a permanent generation error. Control actions are pause, resume, stop and restart.
- Counters maintained transactionally distinguish pending, running, retry wait, paused, completed, failed, cancelled and superseded. Active worker groups can be fewer than running rows. A yielded source-refresh coordinator waiting for index coverage must not itself block reconciliation. It still counts against final readiness. A history page joins the newest run. Cleanup targets the latest 20 detailed runs per task and protects current, active and unfinished records. Logical task rows have their own lifetime.

For a race test, hold worker A after native rendering, submit unchanged work and confirm coalescing. Change a type and admit new input for the same function, then release A. The original run cannot mark the new one complete. Settle the new worker, reopen the project and compare the visible artifact, its input identity, dependency edges and current run. A newer source file must never be overwritten by a stale publication.

### Memory, resource and latency policy

The [resource manager](../runtime/resources/resource_manager.cppm) builds a set ID from the decimal event checksum of ordered `kind:logical_id:sha256:byte_size;` strings. Its generic `require` accepts an unmanaged identity and checks availability and byte length at a managed location. A stored digest is distinct from a freshly recomputed digest. Specialized input and object verification performs stronger checks. The resource leases and SLA/compiler/FID identity holders keep the chosen resources stable for an operation.

[CacheBudgetManager](../runtime/storage/cache_budget.cppm) charges allocations through leases, including growth, with independent resident, compressed and mapped accounting. Release the charge on eviction or final lease release. Shared defaults are 512 MiB resident, 128 MiB compressed and 512 MiB mapped with 64 MiB interactive and 32 MiB bounded transient reserves. Sequential scans should leave interactive capacity available. These are accounting limits on participating caches. They do not bound all private allocations by SQLite, native engines, tools and OS mappings.

| Cache category | Default resident ceiling in MiB |
|---|---:|
| Listing chunks | 512 |
| Listing view rows and function summaries, each | 32 |
| Decoded instructions and reference pages, each | 16 |
| Generated artifacts | 96 |
| Generated global symbols, source bytes and graph artifacts, each | 64 |
| Transient generated artifacts | 128 |

SQLite uses independent connections, bounded busy handling and scoped prepared statements. The [connection wrapper](../runtime/storage/sqlite_connection.cppm) retains at most 64 cached statements, clears unsafe entries after schema-affecting operations and checks effective settings. The default file projection uses WAL, with foreign keys enabled and full synchronous mode in the default connection options. `RECODE_SQLITE_RAM_MODE` selects a memory projection. `RECODE_SQLITE_MMAP_ENABLED` defaults to on for file-backed use and is irrelevant to that RAM mode. The mmap request remains subject to SQLite's own ceiling.

The repository's [performance requirements](../AGENTS.md) use roughly 200,000 functions, ten million instructions and 500,000 references as a planning workload. Target existing-project readiness within ten seconds, average server-side interactive request time under one second and no such request over three seconds. Measure cold-open time to the initial usable view, peak memory, index growth and tail latency. These are acceptance targets. Synchronous paths that materialize broad collections, including some native queries and edit paths, deserve explicit measurement. No measurement for this baseline is implied here.

## Loading an executable and producing the first listing

### Parse once for facts and once for a retained image

The [PE parser](../services/pe_loader/src/pe_loader.cppm) owns raw file storage, an image laid out at virtual offsets, header and directory records, diagnostics and a region index. [PeLoaderService](../services/pe_loader/pe_loader_service.cppm) exposes two independent operations. `load` projects the parser result into portable facts. `open` retains a readable `PeImage`. The [primary loader](../runtime/project/loading/primary_binary_loader.cppm) compares byte length and SHA-256 across both opens of the prepared input, and also checks supplied nonempty digests and nonzero sizes. A changed file is a conflict. Preserve the user's locator separately from the digest-verified input path. Record the input mapping before committing dependent facts.

1. Read files below 16 MiB into owned storage. For larger inputs retain a read-only file mapping. A metadata-only preferred-base query needs the DOS, COFF and optional-header prefix only and rejects NT header offsets above 16 MiB.
2. Read little-endian fields with bounds checks. Validate DOS signature, `e_lfanew`, PE signature, COFF section count, optional-header length and PE32 or PE32+ layout. Derive pointer width from the latter. Check image and header extents, directory count and section-table bounds before allocating. Defaults enable strict parsing and directories, cap the image at 1 GiB and use a native directory-entry budget of 2²⁰.
3. For each section, round the RVA up to SectionAlignment. Compute the overlap extent by rounding up VirtualSize, substituting raw size when VirtualSize is zero. Separately compute the readable extent as `max(VirtualSize, SizeOfRawData)`. Reject conflicting raw or rounded virtual intervals and mapped content outside SizeOfImage. Unused final alignment padding may lie outside the image. Clamp file-backed data to available bytes at the raw offset, copy headers and section bytes into a zero-initialized image and leave missing tails zero-filled. Skip empty regions. Derive read, write and execute bits from section characteristics. Mapped initialized bytes can include synthesized zeroes.
4. Maintain header/section presentation order plus an address-sorted lookup index. A range requires a mapped owner. A read window may shorten at a region boundary and can require execute permission. Return borrowed bytes for parser-backed windows, owned bytes when an external reader supplies them. With a project reader, release the duplicate image buffer and obey the supplied region catalog even outside PE extents. File-offset translation still requires physical backing.
5. Decode Rich and COFF metadata, exports, imports, IAT, resources, exception records, certificates, relocations, debug records, architecture/global pointer, TLS, load configuration, bound and delay imports and CLR metadata when present. The security directory uses a file offset. Follow import lookup thunks with IAT fallback, respecting pointer width and ordinal flags. On AMD64 retain chained unwind parent triples so fragments can extend their root. Relaxed parsing records recoverable failures and returns a partial image. Header and image bounds remain mandatory.

For a section at RVA `0x2000` with raw offset `0x600`, raw size `0x200`, virtual size `0x350` and alignment `0x1000`, RVA `0x2134` reads file offset `0x734`. RVA `0x2240` is zero-filled, while `0x2400` is outside that region despite falling inside the overlap extent. At base `0x140000000` the last address of the region is `ram:0x14000234f`.

| Portable field | Projection rule |
|---|---|
| Architecture | COFF AMD64 → `x86:LE:64:default`, i386 → `x86:LE:32:default`, otherwise `unknown:LE:default`. Keep the machine display name independently. Use `windows` compiler spec and byte-addressed `ram` for code and data. |
| Memory | Assign nonempty regions ordinal identities and inclusive ends at `start + size − 1`. Preserve permissions, initialization, headers and loader provenance. |
| Imports | Emit primary external symbols at IAT **slot** VAs with DLL namespace, name or `ordinal-N` fallback and import source. Preserve qualified spelling. |
| Exports | Promote named entries keyed by ordinal. A forwarder or executable target gets function kind. Other named targets are data. This classification alone creates no body. |
| Relocations | Project block entries at target VA with pointer-width size, `IMAGE_REL_BASED_<number>`, addend zero and loader provenance. Retain parser-specific records for more precise consumers. |

### Decode and publish initial seeds

```mermaid
flowchart TD
    A["Verify matching parses"] --> B["Commit region objects and facts"]
    B --> C["Publish import and export symbols"]
    C --> D["Collect executable entry and exports"]
    D --> E["Decode sorted seed windows"]
    E --> F["Commit listing chunks"]
    F --> G["Decode accepted seeds again"]
    G --> H["Commit function snapshots and CFGs"]
    D --> I["No usable seeds"]
    I --> J["Ready with empty initial function set"]
    H --> K["Ready with decompiler provider"]
```

Existing imported regions may already represent a PE section. Reuse a matching mapping or an exact adjacent fragment cover after comparing address metadata, permissions and bytes in bounded windows. Conflicting overlaps fail. Publish symbols and later functions in batches of at most 128 each. Use the entry name `entry` unless a matching export supplies a name. Keep the first seed at each address, reject non-executable seeds and use the next higher boundary as an exclusive bound for instruction starts.

The [session's](../runtime/project/project_session.cppm) `decode_entry` performs a deliberately small traversal. Use the x86-64 context below, an ordered pending set, visited addresses and a cap of 256 decoded instructions per seed. Pop the smallest address, skip duplicates and out-of-bounds starts, request 16 bytes and skip a failed read or decode. Include a terminal instruction but stop that path **before** scheduling successors. This ordering matters for unconditional jumps. Otherwise add permitted fallthrough and direct branch targets within the window, excluding targets below the entry. Calls do not enqueue their callees here. Sort the result by address. During promotion reject zero or overflowing lengths, retain instruction starts and extents and derive blocks. Skip empty results. The entry path hardcodes x86-64 context even though the parser recognizes other machines.

Pass one publishes aligned listing scopes under `sleigh` and `primary-binary`. A preserve-existing policy protects prior scopes, while replacement mode can retire obsolete scopes from the same owner. Pass two reconstructs functions from the successful seeds after listing publication. Preserve encounter identity across address sorting. Re-decoding bounds working storage to a seed body and current scope. An empty function set can still yield a ready project. Broader discovery belongs to analysis. [PE tests](../services/pe_loader/tests) exercise short ranges, alignments, architecture and conflicting identities.

## Sleigh translation from bytes to Low P-code

The shared [translation target](../services/translation_engine/native/native_translation.cppm) reuses core architecture metadata. The decoder and decompiler own distinct native engines. Keep all parser contexts and native pointers behind the [Sleigh adapter](../services/sleigh/sleigh_runtime_adapter.cppm). A different language may bind a compatible translator if it reproduces the following observable values.

- Load a compiled processor specification. Bundled [specifications](../services/sleigh/specifications) include `x86-64.sla` and `ARM8_le.sla`. Expect `sla` plus version byte 4, inflate the packed representation, restore spaces, symbols, registers, context fields, constructors, decision trees, semantic templates and indexed user operations. The translator selects a constructor by matching instruction bits and context, recursively resolves subtables, computes operand offsets, sizes and addresses, then expands the selected templates to concrete operations.
- Cache the runtime by normalized path **and exact byte digest**. Serialize access to the shared mutable translator. Isolated mode gives each worker a translator and lock. The service fingerprints adapter semantics as `sleigh-decoder-config-sha256-v1-` plus SHA-256 of `sleigh-service-adapter.v1`, LF and the loaded specification fingerprint. A same-length resource replacement must invalidate the key.
- For each decode require 1–16 bytes. Bind the byte window at the requested code-space offset, reset context and translator and apply every named default. The x86-64 profile sets `addrsize=2`, `opsize=1`, `rexprefix=0` and `longMode=1`. A generic decoder uses the caller's context. Empty defaults can select a different mode. Reject lengths outside the supplied window. Own just the consumed prefix.
- Render mnemonic and assembly body, split and classify operands, then recover constructor-fixed bit masks and per-operand value masks and hash objects. Memoize fixed decision paths by constructor and nested byte offset. A varying immediate can reuse the same masks. Preserve register names and byte storage bidirectionally. Emit ordered P-code with optional output and ordered input triples of space, offset and byte size. Resolve the special first LOAD/STORE input to a memory-space name before releasing native state. An instruction such as ENDBR64 can legitimately emit no operations.
- `decode_shape` omits assembly and P-code. `decode_flow` keeps only control operations, first inputs and original indices for adjacency checks. The [service batch](../services/sleigh/sleigh_service.cppm) loops synchronously over requests, checks cancellation before each item, fails on the first error and sorts successes by address. Any worker submission belongs to its caller.

### Control flow is a separate result

```mermaid
flowchart TD
    A["Matched constructor and children"] --> B["Collect conditional template roles"]
    B --> C{"Roles match emitted branches?"}
    C -->|Yes| D["Exclude internal start and end skips"]
    C -->|No| E["Use emitted operations alone"]
    D --> F["Scan control effects in order"]
    E --> F
    F --> G["Select destination and kind"]
    G --> H["Set fallthrough and terminal independently"]
```

Walk BUILD children to depth 32. Unsupported CROSSBUILD or DELAY_SLOT, malformed child indices or differing conditional counts force the P-code fallback. A template `CBRANCH` to `J_START` is internal. A skip to `J_NEXT` can conditionalize a later call, branch or return. Suppress a following back edge to the current address in the REP string pattern. Remember a genuine conditional target until another transfer or the end. A conditional call uses the call destination. A conditional branch prefers the saved conditional target. Ordinary calls and conditional transfers allow fallthrough. Direct and indirect unconditional branches and unguarded returns terminate. `CALLIND` immediately followed by `RETURN` is a terminal computed call. Use original operation positions even when filtering. A target in register or temporary storage does not establish a direct machine address.

[Decoder test vectors](../services/sleigh/tests/sleigh_runtime_tests.cppm) for the above x86-64 context give a first differential test without a project or PE file.

| VA and hex bytes | Expected observation |
|---|---|
| `0x140000000`, `48 8b d9` | MOV RBX, RCX of length three. One COPY from register offset `0x08` to `0x18` with width eight. |
| `0x140333262`, `eb 20` | JMP of length two, BRANCH target `ram:0x140333284`. The printed operand can be classified as an immediate. |
| `0x140333229`, `e8 c6 84 ff ff` | INT_SUB, STORE of return address `0x14033322e` through register offset `0x20`, then CALL `ram:0x14032b6f4`. Keep all three effects. |

The `sleigh_runtime_decode` utility accepts `--sla` and `--hex`, optional `--address` and repeated `--context name=value`. It advances by each decoded length and prints consumed bytes, assembly, flow and numbered operations. The independent [hello smoke test](../services/hello/src) accepts any non-null nonempty language string and returns the fixed message `Hello from C++23 modules`, otherwise `Invalid language`. Its demo maps a zero `puts` result to zero and any other return to one.

## Importing a saved Ghidra Program

A second route to the same project model accepts the file provider `ghidra.gzf`. [Migration contracts](../core/contracts/migration.cppm) support file and directory providers. The [GZF provider](../services/migrators/ghidra/gzf/gzf_project_migrator.cppm) supports one packed Program, with no Java process, PDB lookup or new PE analysis required. Project folders, standalone datatype archives, arbitrary third-party Java resolvers and general ZIP64 variants are outside this implementation. Keep three byte domains apart throughout import. Original File Bytes reconstruct an optional primary artifact, mapped bytes include saved changes, and instruction prototypes can supply generic fallback bytes.

```mermaid
sequenceDiagram
    participant R as RPC project owner
    participant X as GZF extractor
    participant Q as Bounded pipe
    participant P as Project session
    participant D as Derived work queue
    R->>X: Inspect format and snapshot identity
    R->>X: Start extraction with progress sink
    X->>X: Expand database and build temporary joins
    X->>Q: Plan, program, optional file bytes
    Q->>R: Establish descriptor and primary input
    R->>P: Seed builtins and begin stream import
    loop Ordered batches
        X->>Q: Entities with source IDs
        Q->>P: Normalize and commit ordinary records
    end
    X->>Q: Final manifest
    Q->>R: Verify identity and latest family totals
    R->>P: Finalize type search
    R->>D: Admit header generation and enable processing
```

### Container and database reader

1. [Inspect](../services/migrators/ghidra/gzf/gzf_archive_reader.cppm) a regular file. Require ObjectStream prefix `AC ED 00 05`. Concatenate positive primitive blocks up to 64 KiB. `77` carries a one-byte length and `7A` a four-byte big-endian length. Stop before ZIP. Parse big-endian u64 magic `2E30212634E92C20`, u32 version 1, two Java modified-UTF strings for item and content type, i32 file type and u64 size. Require a nonempty name, `Program`, exact header consumption, size from one byte to 16 GiB and declared size divided by remaining compressed region at most 8192 using integer division.
2. [Expand](../services/migrators/ghidra/gzf/gzf_packed_item_reader.cppm) the little-endian ZIP local entry `FOLDER_ITEM`. Accept unencrypted method 8 and raw DEFLATE. Stream through 64 KiB buffers to a fresh temporary `.gbf`. Check source bounds, inflated length, CRC and descriptor when flag 8 is set. Remove partial output on failure. The version-one LocalBufferFile starts with big-endian u64 magic `2F30312C34292C2A`, u64 file ID, u32 version, u32 block size, i32 first free and u32 parameter count. Require whole blocks of 128 bytes to 16 MiB. Validate free-list bounds and cycles. Logical buffer `i` starts at `(i+1) × blockSize` with allocation byte and big-endian ID. Reserved buffer zero contains node 9, declared length, version byte 1 and parameters beginning with signed MasterTable root, optionally database ID halves.
3. [Traverse](../services/migrators/ghidra/gzf/gzf_database_reader.cppm) the MasterTable by increasing signed long key. Its fields are name, version, root, key type, type bytes, packed names including key, indexed column, maximum key and row count. Read primary tables only (indexed column −1). Check declared row totals. Nodes 0/1/2 are long-key interior, variable-record leaf and fixed-record leaf. Nodes 3/4 are variable-key interior/leaf with key type before count. Nodes 5/6/7 are fixed-key interior, variable-record leaf and fixed-record leaf. Enforce page and slot bounds. Decode field type low nibbles 0–3 as signed 1/2/4/8-byte integers, 4/5 as text/binary with signed four-byte length and negative for null, 6 as boolean, 7 as ten-byte field. A `FF 01` schema extension lists sparse columns. Read dense fields first, then the sparse count byte and unique declared column indices with values. Leave missing sparse values null.
4. Resolve indirect rows through the [chained buffer](../services/migrators/ghidra/gzf/gzf_chained_buffer_reader.cppm) as each record is consumed. Node 9 stores data after type and encoded u32 length. Node 8 stores length, successor ID and data-page IDs starting at offset 9. Indexed pages carry data after their type byte. Check page count from logical size and capacity and require the final successor −1. A −1 data slot inherits the corresponding original bytes for an overlay, otherwise zeroes. Length uses 31 low bits. If the high bit is set, XOR allocated payloads with the following repeating bytes, restarting at each data node.

```text
59ea6723dab800b8c348dd8b21d69478 35ab2b7eb24f824e0e16c457128e7ee6
b6bd56915772e691dc522ef21ab7d66f dadee848b1bb506ff4dd11eef267fe48
8dae691ae0268c248e177651e260d7e6 8365d5f07ff2a0d64bbd24d8abea9ea6
48943e7b2cf4cedc6911f83ca73f5d77 943fe48e4820db5632c187012ee37f40
```

### Restoring identities, relationships and layouts

Use a temporary disk-backed SQLite index to join source records. The [extractor](../services/migrators/ghidra/gzf/gzf_entity_extractor.cppm) stages large joins with a 64 MiB page cache, no memory mapping and disk sorting. AddressMapDB keys split into a four-bit tag, 28-bit base index or namespace and low 32-bit offset.

| Tag | Conversion |
|---|---|
| 1, 2 | Add the low offset to the indexed base. Add Program Image Offset for tag 2 in `ram`. Prefix deleted spaces with `Deleted_`. |
| 3, 4, 5 | Register, stack or external. Append `_namespace_<lowercase hex>` for nonzero namespaces. Sign-extend stack offsets from 32 bits. |
| 6, 7 | Variable uses the low 32 bits. Hash uses the low 60 bits. |
| Unknown or missing base | Preserve the full key in `ghidra-key` space. |

Join Function Data with FUNCTION symbols, namespaces, saved body ranges and Thunk Functions links. Resolve a linked function ID to the target entry. Preserve Library path elements and one-byte bodies. Treat default return type ID zero as absent. Resolve a `__thiscall` receiver through matching composite and pointer descriptors where available. Map an imported function to its RAM IAT slot via external DATA reference type 100 in FROM REFS or a matching `__imp_<name>` symbol. Create a searchable global there if missing. Reject a missing association. In the [integration fixture](../tests/data/test_analyzers_integration.exe.gzf) external `KERNEL32.DLL` function `WriteFile` and `__imp_WriteFile` must agree on the slot address.

Join named label/global addresses to Data before emitting typed symbols. Use one data root per saved instance. String-family rows get their own decoding route and ultimately become data objects. Fixed types give inclusive extents, with a one-byte root when bounded size lookup fails. Match signedness and ABI width before merging primitive aliases into `type.intN`, `type.uintN`, `type.float4`, `type.float8` or matching void/undefined types. Preserve wide-character types. Keep struct versus union identity, real field offsets and full size after dropping `_padding_` components. A table-9 bitfield type ID packs base index in bits 24–55, base kind in bits 21–22, bit offset in bits 8–15 and width in bits 0–7. Kinds 1/2/3 map to typedef/enum/integer tables 5/8/0. Leave kind zero or index `FFFFFFFF` unresolved.

Group headers by full category path, normally `Namespace/Namespace.h`, with `part_###.h` shards above 512 members. Limit relative paths including filename to 220 bytes, preserve namespaces independently, avoid case-insensitive path collisions and preserve manual order. Place a function-definition type immediately before its sole aggregate user. Shared signatures keep namespace ownership. If the million-edge owner budget overflows, discard that partial classification. The grouping prepass rejects more than 131,072 source type keys.

Dynamic records store implementation identity. The [17 resolvers](../services/migrators/ghidra/gzf/gzf_dynamic_data_types.cppm) cover bitmap, icon, icon mask, dialog, menu, repeated string, WEVT, RTTI0–4, MUI, group icon, PE Rich, x64 unwind and Android packed relocations. Resolve against the exact saved address with architecture, endian and bounded byte access. Validate extents, unique IDs, bit ranges, depth 16 and at most 512 component nodes. By default lower each instance to `<type>_<uppercase-address>` in `types/dynamic_types/<type>.h`. Factor fixed array prefixes into `Header`. Intern supporting nested layouts bottom-up within the family by structure, ignoring roles and source IDs. Distinct layouts sharing a name acquire `_layout2` and subsequent ordinals. Fall back to per-address supporting types near the 65,536-layout limit. `preserve_dynamic_data_types` retains dynamic descriptors explicitly.

For instructions require a valid prototype. Prefer exact initialized-memory bytes, falling back to prototype bytes with length limited by both sources. Start with `UNKNOWN` and fallthrough. Attempt RAM decode for `x86:LE:64:default` or `ARM:LE:32:*` with the appropriate bundled SLA. On success rebuild text and flow kind. The typed import derives termination from branch, indirect branch or return kind. Attach concrete RAM targets only when exact saved bytes supplied the address-dependent operand. Missing translator or failed decode retains the fallback.

### Stream publication and failure handling

The [RPC owner](../runtime/rpc/backend_service.cppm) rejects destinations with existing metadata or generated trees. The extraction plan requires one Program first and at most one `memory_file_bytes` record next. When present, unpack `original_bytes_hex` to a temporary executable, verify nonempty size and materialize the primary input. The inspection token `file:<physical size>:<last-write ticks>` is a change indicator with zero timestamp fallback. It offers weaker identity than a content digest. Verify final format, token and latest family totals including synthesized rows.

Each envelope has kind, source ID and JSON object or typed memory, instruction or reference data. Bound typed batches to 8,192 instructions or 2,048 references. The pipe applies backpressure at 8,192 envelopes or 64 MiB accounted storage, admitting one oversized envelope into an empty queue. Preserve source order across parallel work. The session targets 8,192 records or 16 MiB per normalization batch with at most 16 workers. Commit batches target 16,384 events or 48 MiB payload, splitting an unappended batch on supported frame-limit failures. Use ordinary model events, memory objects, immutable listing scopes and reference-set parts. Count unsupported auxiliary records such as comments without persisting shadow tables. A failure stops consumption and triggers cleanup of the fresh import. Remove the temporary database and join index. Success finalizes type search before scheduling asynchronous header generation. [Migration tests](../services/migrators/ghidra/gzf/tests/gzf_migrator_tests.cppm) cover malformed descriptors, indirect records, signed stack keys, dynamic resolution, saved bodies, IAT ownership and progress.

## How analysis converges and publishes results

There are two schedulers with different semantics. The [runtime scheduler](../runtime/analysis/analysis_scheduler.cppm) evaluates registered `IAnalyzer` implementations against immutable inputs. The [compatibility manager](../services/analyzers/shared/src/analyzer_manager.cppm) runs the 38 built-in callbacks on a mutable, temporary PE model. The [coordinator](../runtime/project/analysis/analysis_coordinator.cppm) combines their results. A change inside the temporary model can immediately trigger another callback. Only publication through the project commit lane makes a change visible to persistent queries.

```mermaid
sequenceDiagram
    participant S as Project session
    participant C as Coordinator
    participant N as Native scheduler
    participant L as Compatibility manager
    participant P as Projection
    S->>C: Full run or committed trigger batch
    C->>S: Commit started marker
    C->>P: Pin current query and resource identities
    C->>N: Release lane and evaluate descriptors
    N-->>C: Commands, diagnostics, read sets
    C->>P: Reacquire lane and validate currentness
    opt PE profile requested
        C->>L: Run temporary model outside lane
        L->>L: Deliver local events until queues drain
        L-->>C: Promoted mutations and optional reference set
        C->>P: Check intervening revisions and input identities
    end
    alt Current
        C->>S: Release readers and commit bounded batches
        C->>S: Commit completed marker
    else Stale compatibility inputs
        C->>S: Mark superseded and restart within budget
    end
```

### Runtime scheduling and currentness

Register a nonempty unique stable ID, priority, triggers, prerequisites, scope, run policy, execution class, mutability, version, target key and declared input partitions. Reject missing prerequisites and cycles. Use Kahn's algorithm with a ready set ordered by ascending priority and stable ID. An empty trigger batch runs project-scoped descriptors. Otherwise match event types. A full run uses the current projection directly. Coalescing preserves the first committed envelope for each event ID. The stock [entry check](../services/analyzers/entry_materialization.cppm) listens for `MemoryStateChanged`, `ListingStateChanged` and `FunctionStateChanged`. It probes totals with one-row queries, preferring chunk-backed listing counts, and emits a warning for missing functions or instructions. It never creates the entry function itself.

When automatic analysis is active, deduplicate committed events by increasing global sequence and collect matching triggers in a mailbox capped at 4,096 events and 32 MiB of payload. Overflow requests a full native refresh. The serial analysis queue stores `analysis_delta` payload version 1 with `fullRefresh`, `throughSequence` and `eventIds`. A full refresh has no IDs. Otherwise re-read the exact envelopes from history, check project, strictly increasing order, trigger applicability and final sequence equality. The automatic path skips the PE compatibility profile. Keep pending changes that arrive while another job is active.

[Partition reads](../runtime/analysis/read_set_currentness.cppm) cover model rows or complete enumerations, artifact content and decoder configuration. Never certify a partial enumeration. For fingerprinted collections respect the 4,096-candidate, 4 MiB total and 256 KiB component budgets. The [read-set digest](../core/contracts/analyzer.cppm) requires 1–4,096 distinct complete partitions, keys up to 4,096 bytes and fingerprints up to 256 bytes. Sort by textual kind (`project-model`, `artifact-content`, `decoder-configuration`) and key. Use the following framing with byte lengths and a maximum 4 MiB canonical read set.

```text
frame(x) = decimal(byteLength(x)) + ":" + x
R = "analyzer-input-readset.v1" + concatenate(frame(kind) + frame(key) + frame(token))
readId = "analyzer-readset-sha256-v1-" + sha256hex(R)
W = "analyzer-work-key.v2" + frame(analyzerId) + frame(version) + frame(scope)
    + frame(scopeKey) + frame(projectId) + frame(readId)
workId = "analyzer-work-key-sha256-v2-" + sha256hex(W)
```

Only opt-in, versioned, prerequisite-free, pure read-only work with declared inputs and an exact scope can share execution. Allow up to 256 in-flight keys and retain 256 completed keys in FIFO order. A reusable result is complete, has exactly the keyed reads and contains no commands, diagnostics or affected entities. Merge declared reads into all results and reject conflicting fingerprints or a different input revision. Discard proposals from partial or budget-incomplete results, preserving diagnostics and adding a warning. Propagate cancellation or failures.

A pinned revision must match lifecycle state at capture. Recheck dependencies after releasing the lane for computation. Permit two native stale retries with fresh reads and refreshed trigger deltas. Stale compatibility work requires a fresh whole-profile run, with at most two restarts. A verified intervening sequence of exclusively generated-source events allows a rebase. Do not mix old native proposals with newly computed compatibility output. The terminal guard attempts a failed or cancelled marker on early exit and logs a failed fallback write. Verify these races with [coordinator retry tests](../runtime/project/tests/analysis_coordinator_retry_tests.cppm).

### Local analysis model and event order

The [legacy adapter](../runtime/project/analysis/legacy_analysis_adapter.cppm) retains one PE metadata cache per session. Rebind mapped reads and region permissions to a revision-pinned project provider for each run and clear callbacks on release. Keep local discoveries separate from the pinned model. Query existing ownership, entry presence, references and listing flow in batches. This avoids pretending a newly initialized compatibility map contains all previous results. Keep normalized body ranges, instruction starts and proposal fingerprints in this mode. Standalone oracle runs can retain full byte sets and pre-carving candidate evidence.

Seed one `memory_added` event from initialized, merged ranges, including non-executable data. For scheduler coverage use the section's rounded virtual extent where available while reads remain bounded by actual regions. Validate prerequisite priorities. Sort each subscription list by priority then name. Queue callbacks and deferred disassembly/function commands in ascending numeric priority, using a common insertion sequence for ties. Merge compatible pending notifications without losing first-seen address order, ranges or add/remove distinctions. Dispatch subscribed earlier priorities again even when a later pass produced the change. One-time descriptors finish only after a successful invocation and retain that state across manager calls. Permit nested yields to ready callbacks with smaller numeric priority, leaving deferred commands to the outer loop. Honor cancellation and event budgets, drain the queue and run finalizers.

`RECODE_ANALYZER_PHASE_CACHE=1` optionally drains selected callbacks ahead of ordinary work and checkpoints context and deferred work using BEVE. Bind the cache to bytes, active profile, selected analyzer and scheduler/context/codec identities. Subsequent events can still requeue work. `RECODE_ANALYZER_JSONL_TRACE_DIR` enables per-run invocation, deferred function-creation and detail streams. Capture event order, decisions, counts and nested invocation IDs to diagnose divergence.

Distinguish [raw options](../services/analyzers/shared/src/analyzer_types.cppm), the complete project profile and [explicit RPC selection](../runtime/rpc/service/analysis.cppm). The project profile enables broad discovery including aggressive, decompiler, stack parameter and undefined coverage passes. It raises the disassembly limit from 100,000 to 200,000, selects four address-table entries, eight-byte table alignment and labels, and enables PDB Universal if the same-stem sibling PDB exists. A sidecar inspection error alone is nonfatal. Explicit selection validates catalog IDs, resets selectable flags and applies requested settings. When both PDB providers are requested they must share a path. Registered callbacks may deliberately do no work when their options are off.

### Built-in callback catalog

The [registration unit](../services/analyzers/analyzer_builtin.cpp) links all callbacks. The event column abbreviates additions by entity name. “Changed” means a distinct change notification. These priorities determine queue order among ready callbacks, so the following table is also useful for debugging why a pass ran twice.

| Priority | Callback | Subscriptions | Operation and acceptance rule |
|---:|---|---|---|
| 97 | Non-Returning Functions - Known | Memory | Check primary function and import names against the PE no-return catalog. A later rename alone does not rerun this pass. |
| 101 | PDB Universal | Memory | Read MSF 7.0, identity, TPI, DBI modules and CodeView procedures, data, publics and COFF groups. Check PE identity before applying supported types and names. Optional nonzero procedure RVAs restrict selection. |
| 199 | Function Start Pre Search | Memory | Run the processor-specific pre-pattern corpus when available independently of ordinary search. |
| 200 | Disassemble Entry Points | Memory | Decode PE entry, then missing placeholder entries in bulk ranges, then remaining seeds including TLS and exports. Promote decoded export candidates in address order and repair placeholders. |
| 200 | Embedded Media | Memory | Parse candidate lengths for GIF87a/89a, PNG, JPEG/JFIF, WAVE, MIDI, AU and AIFF/AIFC. Add media data and optional bookmarks. JPEG fidelity is partial. |
| 202 | Create Thunks Early | Code, flow changed | Restrict call-target creation to already decoded thunk candidates. |
| 301 | Call-Fixup Installer | Function, modifier changed | Match supplied compiler-spec mappings exactly, then try underscore variants. Preserve installed fixups. Terminal payloads can repair callers independently of a no-return flag. Payload injection is separate. |
| 302 | Non-Returning Functions - Discovered | Code, flow changed | Gather repeated post-call evidence, suppress fallthrough and repair damaged flow. Reconcile previous heuristic decisions. |
| 398 | External Entry References | Memory, code | Promote eligible scoped external entry starts already decoded. Exclude fallthrough, existing and data-only cases. |
| 398 | Shared Return Calls - Function | Function, body changed | Inspect jumps into destination functions and adjoining contiguous ranges. |
| 398 | Shared Return Calls - Instruction | Code, flow changed | Revisit changed jump sources. Convert eligible single outgoing jumps to existing functions to CALL_RETURN, rejecting internal and entry jumps. Conditional jumps default off. |
| 399 | Subroutine References | Memory, code, flow changed | Create missing decoded call targets including resolved computed calls, excluding calls to their own fallthrough. Repair precise placeholders. |
| 400 | Decompiler Switch Analysis | Code, flow changed | Use jump-table results for the exact indirect branch. Reject a table with executable targets outside the owning body envelope. Add computed edges and rebuild the owner. |
| 402 | Function Start Search | Memory | Scan masked XML byte patterns, pairs and marked offsets. Check fixed-bit thresholds, alignment and temporary nonmutating decode constraints inside an executable region. |
| 498 | Function Start Search In Functions | Function, body changed | Recheck pending matches requiring existing function evidence. |
| 596 | Constant Propagation | Code, function | Solve register and memory values on the CFG and derive pointer and computed-flow facts. |
| 596 | x86 Constant Reference Analyzer | Code, constant, function | Resolve LEA addresses. Prefer literal absolute targets over older register facts. Revisit affected register-relative sites. |
| 598 | Scalar Operand References | Code | Filter scalar widths, mapping, relocation and offcuts. Record speculative operand-indexed SCALAR edges. |
| 600 | Reference | Code, table, constant, external, reference | Probe mapped operands for DATA, ASCII, UTF-16, pointer cells and possible executable targets. |
| 602 | Data Reference | Data, memory | Interpret eligible pointer-sized cells and relocation evidence. Emit data edges, probe strings and validate target code. Leave function creation to other callbacks. |
| 799 | Function ID | Memory, external | One-time relocation-aware body and call-neighborhood match against packed databases. |
| 801 | Apply Data Archives | Memory | Validate archive settings and paths, record selections and diagnostics. Full datatype-manager application remains unavailable. |
| 897 | Demangler Microsoft | Memory, external | Parse supported decorated names once, including nested scopes, special functions, selected operators, templates and calling conventions. Reject truncated productions, preserve unsupported names. |
| 898 | Function Start Search After Code | Code | Optional delayed recheck against newly available code. |
| 898 | Function Start Search After Data | Data | Optional delayed recheck after data boundaries become known. |
| 899 | Create Address Tables | Memory, data, code | Find aligned pointer runs, create per-cell pointer data and edges, optionally labels and bookmarks. |
| 899 | Data Referenced Function Discovery | Memory, code, reference | Promote qualifying data edges into executable, unowned targets via shared creation with undefined status. |
| 899 | PDB MSDIA | Memory | On Windows validate RSDS GUID or NB10 signature and age through DIA, then enumerate function/data symbols. Other platforms report unavailable. |
| 900 | Call Convention ID | Function, changed function | Read explicit structured prototype conventions, including x64 default `__fastcall` when the printer elides it. |
| 900 | WindowsResourceReference | Code, constant, external | Trace resource API argument registers through bounded x64 copies, immediates, add/sub and simple base-plus-offset LEA. Stop at unknown operations and transfer boundaries. |
| 901 | Aggressive Instruction Finder | Memory, code, function, data | Learn masked first-two-instruction signatures from known starts, default minimum 20 functions. Search residual executable gaps in waves of up to 128 candidates. Refresh frequencies after over 10% growth. |
| 901 | Decompiler Parameter ID | Function, changed function | Merge structured ParamID input and prototype evidence. Preserve stronger typed storage when only widths are known. Commit signature and completion together. |
| 903 | Stack | Function, changed function | Track stack aliases, frame changes, memory accesses and variables. |
| 905 | ASCII Strings | Memory, external | One-time model-backed printable string discovery independent of reference probes. |
| 905 | Condense Filler Bytes | Memory, external | Sample the first undefined byte after functions, choose the mode or configured value and turn still-free matching runs into alignment data. |
| 905 | WindowsPE x86 Propagate External Parameters | Code, external, changed function | Walk backward through PUSH instructions for imported calls and thunk callers. Account for nested calls. Assignments remain transient without a comment or typed-data edit API. |
| 1000 | Variadic Function Signature Override | Memory | Recover literal printf/scanf arguments from P-code. Preserve supported call-site evidence as bookmarks, leaving the callee signature intact. |
| 2147483647 | Undefined Function Coverage | Code, reference | Defer to finalization and assign low-confidence bodies subject to entry evidence. |

### Flow, ownership and late repairs

```mermaid
flowchart TD
    A["Entry, call or pattern evidence"] --> B["Decode and commit instruction starts"]
    B --> C["Walk reachable body and record proposal"]
    C --> D{"Entry already owned?"}
    D -->|Placeholder| E["Rebuild body"]
    D -->|Concrete duplicate| F["Keep existing function"]
    D -->|New| G["Plan directional overlap edits"]
    E --> G
    G --> H["Validate surviving whole instructions"]
    H --> I["Apply body edits and rebuild CFGs"]
    I --> J["Emit symbol and function notifications"]
    J --> K["New targets or flow overrides"]
    K --> E
```

[AnalysisContext](../services/analyzers/shared/src/analyzer_context.cppm) owns the ordered listing, incoming/outgoing reference indexes, data units, symbol and signature priorities, function map, block graphs, constants and candidate evidence. Separate seed execute policy (default on) from the global execute-only disassembly restriction (default off). A direct path can reach initialized non-executable bytes. Exclude IAT slots even inside executable regions. Reject starts inside a preceding instruction and ranges consuming a later start. Stage up to 2,048 prototypes, commit fallthrough-first with address-ordered branches and defer callee starts to later batches. Distinguish decode order from reference insertion order. Mark completed expansions only after a successful walk.

A function follows local control flow and call continuations. Exact function entries delimit walks. A provider unwind row starts as a one-byte placeholder without instruction evidence. Its advertised span does not confer ownership of every enclosed instruction. Chained AMD64 fragments attach to the root. Revisit unresolved branch and fallthrough boundaries when more code is decoded. Form blocks from surviving instruction starts, splitting on targets, control transfers and gaps. Restrict local edges to the retained body.

Before duplicate rejection and overlap repair, retain the claim or compact evidence. For ordinary nonshared ownership inspect intersecting owners in entry order. Given candidate entry `E`, original maximum body end `Z` and owner entry `O`, the candidate's protected interval is `[E,Z]` if `O < E`, otherwise `[E,O−1]` for a distinct higher owner. Remove overlap outside the protected interval from the candidate. Retain only whole owner instructions outside the carved interval. Recheck the shrinking proposal against each subsequent owner. Apply all planned owner edits only when the candidate succeeds. For example, a new entry at `0x1020` can reclaim its forward range from an older owner at `0x1000` while a shared backward target at `0x1010` remains with that older function.

Resolve thunks from direct jumps, recognized import slots or established pointer data. A clean unresolved register-indirect terminal can justify early creation but carries no resolved thunk target. Reject memory STORE or COPY side effects for thunk recognition. Keep explicit wrapper names. Record an IAT operand of CALLIND as READ and of BRANCHIND as INDIRECTION. An imported no-return name on its own therefore does not truncate an indirect caller.

For discovered no-return behavior, follow pure linear fallthrough after calls, collecting indicators such as x86 INT3, inconsistent references or function/data boundaries. Do not treat a temporary executable decode gap as proof. The default threshold is three distinct caller evidence sites. A suspicious callee may also qualify through a graph proof with at least one known terminal destination and no returning or unexplained reachable exit. Rebuild callers in incoming-reference order, yielding to earlier callbacks around repair. Clear newly unreachable paths, requeue surviving incoming reference sources and retain enough evidence to undo a revoked inference.

[Data-referenced discovery](../services/analyzers/data_referenced_function_discovery) batches up to 512 candidate targets of data references from mapped non-executable storage and can initiate decoding. [Undefined coverage](../services/analyzers/undefined_function) instead works with decoded executable instructions. Traverse candidate graphs through unowned and undefined-owned code, stopping at concrete owners. Calls indicate potential entries without extending the body. First seek a source-less block via reverse predecessors excluding calls and indirect edges. Otherwise separate a multiple-entry component by source-less and call-target starts. Require a computed jump/call or an independent non-executable, non-instruction data reference to the **selected entry** by default. A reference to an interior candidate alone cannot justify an earlier entry. Allow shared undefined tails. Residual consecutive fallthrough groups stop at owner, gap, terminator or 64 KiB. The same entry gate applies, so padding can remain uncovered.


### From P-code and bytes to facts

Constant propagation uses a bounded CFG worklist. Keep concrete register and temporary values, stack-relative locations and local memory writes. At joins lose conflicting constants. Propagate COPY, CAST, extension, integer arithmetic, comparisons, shifts and LOAD/STORE. Respect signedness and truncate to each output width. Division by zero loses the result. Read unmodified RAM only from initialized bytes. A CALLOTHER without an output preserves state. At a returning Windows x64 CALL restore the caller's RSP while retaining the transient return-address store below it. Resolve computed CALLIND/BRANCHIND to already mapped executable addresses. Adding the image base to arbitrary small integers would produce false edges. Create DATA evidence from stores and recognized returned pointers in EAX/RAX, PARAM evidence from Windows x64 integer argument registers.

Stack analysis has its own fallthrough-first depth-first traversal. Track aliases of the entry stack pointer across copies, arithmetic and calls. Invalidate ABI volatile registers while preserving Windows x64 RSI/RDI aliases. Merge equal values and allow a later concrete input to replace provisional state before a block is visited. Preserve the first path through visited joins. For eligible cyclic components replay the loop header once before following exits, with a 65,536-block bound. Keep the first result for repeated static references. Narrow displacements to signed 32 bits before classification. Infer widths from LOAD/STORE in reverse P-code order, using one byte for address-only LEA. Equal-width overlaps keep the first variable and both references. Other overlaps can merge. The first ordinary stack argument is at entry RSP + `0x28` on Windows x64 or ESP + `4` on x86. Optional variable creation uses `local_<hex>` for negative locals, `local_res<hex>` for nonnegative reserved space and `param_<hex>` for parameters.

Address tables require aligned pointer runs, valid relocations when relocation guidance applies, a minimum target of `0x1024` and maximum distance `0xffffff`. Split runs at referenced interior cells. Only request disassembly if all targets are clean executable instruction starts or decodable there. Function discovery proceeds separately.

The ASCII analyzer defaults to five characters with a floor of four, NUL termination and nonconflicting mapped zero padding through four-byte alignment. An unavailable `StringModel.sng` yields `model_unavailable` without mutation. For scoring, lowercase when requested, trim characters through ASCII space and collapse repeated spaces/tabs. Model counts cover two 128² boundary-pair tables and one 128³ trigram table. Give each missing cell one count, adding the number of missing cells to the denominator. For normalized length `n` below three reject. Sum base-10 log probabilities of the initial pair, trigrams **starting at index 1** through `n−3` and the final pair. Divide by `n` and require a strict improvement over the indexed threshold. Here are the thresholds in index order from zero, saturating at 100.

```text
10     10     10     10    -2.71 -3.26 -3.52 -3.84 -4.23 -4.49
-4.55 -4.74 -4.88 -5.03 -5.06 -5.20 -5.24 -5.29 -5.29 -5.42
-5.51 -5.52 -5.53 -5.60 -5.60 -5.62 -5.70 -5.70 -5.78 -5.79
-5.81 -5.81 -5.84 -5.85 -5.86 -5.88 -5.92 -5.92 -5.93 -5.95
-5.99 -6.00 -6.00 -6.00 -6.02 -6.02 -6.02 -6.05 -6.06 -6.07
-6.08 -6.10 -6.12 -6.12 -6.13 -6.13 -6.13 -6.13 -6.13 -6.13
-6.13 -6.15 -6.15 -6.16 -6.16 -6.16 -6.17 -6.19 -6.19 -6.21
-6.21 -6.21 -6.21 -6.21 -6.25 -6.25 -6.25 -6.25 -6.25 -6.25
-6.25 -6.26 -6.26 -6.26 -6.26 -6.26 -6.26 -6.26 -6.26 -6.26
-6.26 -6.29 -6.29 -6.30 -6.30 -6.30 -6.30 -6.30 -6.30 -6.30
-6.30
```

Reference-driven string probes have separate ASCII and UTF-16 minima of five and four. PDB Universal looks beside the image using the CodeView basename and then a same-stem fallback. Split qualified names into namespace and basename. Keep higher-priority user prototypes and use the default storage convention where required.

### Reconciling the working model

The [legacy adapter](../runtime/project/analysis/legacy_analysis_adapter.cppm) compares the result with the pinned project. Sort listing scopes by 16 KiB windows, chunk flow rows at 512 and use canonical `sleigh` and `primary-binary` ownership. A complete profile can retire absent same-owner instructions and legacy analyzer/profile scopes. An explicit selection preserves omitted scopes. Skip empty listing publication. Reconcile data and strings using producer provenance. Symbol additions use content-based IDs and omission leaves earlier symbols intact. A profile with `function_start_search` can shrink a body. A partial PDB pass retains richer existing bodies. Preserve user variables and prototypes. For blue analysis bookmarks deduplicate using `bookmark.analysis.` followed by SHA-256 of decimal address, LF, category, LF and comment.

Publish native commands before promoted legacy results. A complete profile can then replace the analyzer-owned reference set. Write parts of at most 1,024 references, flushing at most four parts per batch. Hash each payload with SHA-256 and publish the ordered manifest after its parts. An incomplete replacement cannot retire the previous set. General automatic publication batches up to 128 events per commit and records completion separately. A later failure does not roll back earlier commits. Exercise body repair with the [shared function tests](../services/analyzers/shared/tests/function_body_tests.cppm).


## Function ID recognition

[Function ID](../services/function_id/src) answers a discrete identification question. Which known library records share this function's normalized instructions, and which of those have supporting call relationships? BSim below answers a different question about similarity between functions.

```mermaid
flowchart TD
    A["Decoded body and references"] --> B["Normalize operands"]
    R["PE relocation intervals"] --> B
    B --> C["Compute full and specific hashes"]
    C --> D["Find full-hash candidates"]
    E["Database metadata"] --> F["Filter library and flags"]
    D --> F
    C --> G["Hash callers and callees"]
    F --> H["Score eligible records"]
    G --> H
    H --> I["Preserve all highest ties"]
    I --> J{"Trusted or ambiguous?"}
    J -->|Suppressed| K["Retain existing names"]
    J -->|Accepted| L["Apply labels and optional bookmark"]
```

### Packed database and selection

The [reader](../services/function_id/src/database.cppm) accepts a raw Ghidra buffer file or a packed `.fidb` containing a Function ID Database. Read master root parameter zero, walk long-key trees and verify five schema version 6 descriptors. Require these exact layouts. A long key holds the record ID, independent of the payload.

| Table | Payload after key |
|---|---|
| Strings Table | One string, used for function names and domain paths. |
| Libraries Table | Family, version, variant, Ghidra version and language ID strings, two 32-bit language version numbers, metadata string. |
| Functions Table | Fixed 52 bytes, big endian. Signed unit count at 0 (2 bytes), full hash at 2 (8), signed additional count at 10 (1), specific hash at 11 (8), library ID at 19 (8), name ID at 27 (8), entry point at 35 (8), path ID at 43 (8), flags at 51 (1). |
| Superior Table and Inferior Table | Keys only. Store each as an unsigned 64-bit relation key. |

Index by full hash retaining all collisions. Cache immutable parsed storage by normalized path, file size and modification time, checking for changes during load. The [analyzer](../services/analyzers/function_id/src/function_id.cppm) sorts and deduplicates configured files and directory results or searches its compiled data directory. It opens databases concurrently and tolerates partial success. With no usable database it leaves names unchanged. A database generation or context change invalidates prior matches. Its normal one-time callback scans the then-current functions. A narrower recheck path for explicit function events expands affected entries to include neighbors. Cache hashes by instruction starts and identifications with their call families. Never cache cancellation as a negative answer.

### Constructing the hash quad

Exclude external, thunk, incomplete and undersized bodies. The raw analyzer requires at least four starts. Selecting Function ID explicitly through RPC defaults to ten. Work in body order. A listing reference with an operand index marks a whole scalar at that index as an address. A nested scalar such as the displacement in `LEA [R8 + 1]` remains a value. Index PE relocation types 1/2 as two bytes, 3/4 as four and 10 as eight. Ignore other types. Treat the half-open span from the first nonzero operand-mask byte through just after the last one as relocated if any indexed range overlaps it. Preserve explicit relocation flags.

1. The [hasher](../services/function_id/src/hasher.cppm) checks at least four instructions both before and after skips by default. Stop after 32,766 effective instructions. Require byte count equal to decoded length, equal-sized nonempty instruction masks when supplied, and one operand mask per operand object list. The abstract input permits at most 110,000 bytes per instruction.
2. For x86 skip only exact byte sequences. These are `90`, `66 90`, `8b` followed by one of `c0 c9 d2 db e4 ed f6 ff`, `0f 1f 00`, `0f 1f 40 00`, `0f 1f 80 00 00 00 00`, and either `0f 1f 44 00 00` or `0f 1f 84 00 00 00 00 00` with or without a leading `66`.
3. Start two 64-bit FNV-1a states at `14695981039346656037`. For every input byte XOR it into the corresponding state and multiply by `1099511628211` modulo 2⁶⁴. All operand arithmetic below wraps at 32 bits.
4. For each operand at zero-based index `i` with a nonempty mask, initialize two sums to `(i + 1) × 7777`. For each register object add `(value + 7654321) × 98777` to both. For a scalar or address add `P = 0xfeeddead` to the full sum and `(v + 1234567) × 67999` to the specific sum. Use `v = P` for an address, relocated scalar, address-marked scalar or non-whole scalar whose signed low 32 bits fall outside [−255, 255]. Otherwise use the scalar and increment the additional count. Feed each sum to its own state as four big-endian bytes.
5. After all operands feed both states the instruction bytes ANDed bytewise with the fixed mask. An absent mask substitutes one `a5` byte per instruction byte. Count direct, conditional and indirect calls. Return effective count minus calls, full state, additional count capped at 127, specific state.

A [regression fixture](../services/function_id/tests/function_id_tests.cpp) decodes the following contiguous x86-64 bytes at `0x14000299c` without relocation overrides. The expected quad is `(12, 0xe74e9d39535b07a9, 9, 0x467db7a8ced04cf5)`. Marking a scalar relocated can change the specific count and digest while preserving the full digest.

```text
48 83 ec 28 b9 17 00 00 00 ff 15 dd 96 00 00 85 c0 74 07 b9 05 00 00 00 cd 29
41 b8 01 00 00 00 ba 17 04 00 c0 41 8d 48 01 e8 ee fc ff ff ff 15 a8 96 00 00
48 8b c8 ba 17 04 00 c0 48 83 c4 28 48 ff 25 9d 96 00 00
```

### Scoring and markup

For each full-hash candidate require a known library and, when supplied, a matching language after removing the final variant component. Unless `ignore_database_filters` is set, require matching compiler and intersecting source-language sets for present filters. A supplied empty source set fails a nonempty restriction. Flag `0x01` marks a terminator, `0x02` raises candidate units to at least 24, `0x04` rejects, `0x08` requires an exact specific hash and `0x10` requires nonzero matched child units.

Resolve call targets through thunks and include callers through known thunk entries. Deduplicate parents and children separately by full hash. Probe `(candidateID × 1099511628211) XOR neighborFullHash` modulo 2⁶⁴ in Superior for each child and Inferior for each parent. Add each matched neighbor's code-unit count, omitting the entire parent contribution for 500 or more distinct parents. Add candidate units and, for a specific match only, `0.67 × candidateAdditionalCount`. Use single precision and discard scores below 14.6. Stable sort descending across databases and retain every exact highest tie.

Deduplicate raw names and leading-underscore-insensitive equivalents. A single base selects the lexicographically first raw spelling. When several bases collapse some duplicates, use the base set. Otherwise keep the raw set. Imported or user-defined entry symbols suppress all markup unless always-apply is enabled. Remaining ambiguity below score 30 also suppresses markup. Apply up to three labels by default. Only a unique answer becomes primary and updates the function name under event priority floor 601. Optionally add a single/multiple match bookmark.

The [standalone core matcher](../services/function_id/function_id_service.cppm) has narrower behavior. It checks cancellation on entry, collects body instructions at or above the entry and copies operands without filling their mask list. Operand-bearing instructions can consequently fail validation as unsupported. A successful full-hash lookup returns packed candidates with zero scores, selects the first and checks its label threshold. Reproduce the analyzer path for relation scoring. The `function_id_cli` utility supports independent checks with `--hex`, `--sla`, repeated `--context name=value`, `--language`, `--compiler` and `--fidb` inputs.


## BSim graph fingerprints and weighted similarity

This subsystem computes signatures, vectors and pairwise scores locally. It supplies no remote similarity server or corpus index. [Native signature generation](../services/decompiler/src/signature.cppm) consumes the decompiler's function graph. The [adapter](../services/bsim/bsim_decompiler_adapter.cppm) copies the function key, sorted duplicate-preserving 32-bit feature hashes, direct call addresses, unimplemented and bad-data flags and overall hash. The [service](../services/bsim/bsim_service.cppm) validates this existing feature set. Reject unsigned out-of-order hashes and nonzero settings different from configured settings. Zero selects the configured value, normally `0x49`.

```mermaid
flowchart TD
    V["Varnodes by creation index"] --> N["Collapse shadows and seed hashes"]
    N --> T["Two data-flow rounds"]
    C["Block predecessor graph"] --> B["One control-flow round"]
    T --> E["Collect expression and copy features"]
    B --> E
    T --> F["Third data-flow round"]
    E --> S["Sort unsigned low words with duplicates"]
    F --> S
    S --> H["Overall hash"]
    S --> W["Coalesce identical terms"]
    R["Weight resource or fallback"] --> W
    W --> M["Sparse vector and unique hash"]
```

### Native graph computation

Use unsigned 64-bit arithmetic. Define `mix(a,b)` by splitting `a` into high and low 32-bit CRC registers. For each of eight bytes of `b` from least to most significant update high with that byte and low with the **previous** high register's least significant byte. Rejoin the two registers. The one-byte CRC step is `table[(reg XOR byte) AND 255] XOR (reg >> 8)`. Generate each table slot by shifting its index right eight times, XORing `0xedb88320` after each shift with an outgoing one bit. Apply no final complement.

Use [native opcode numbers](../services/decompiler/src/interface_foundation.cppm) for hashes. Within each row assign consecutive integers in the stated order, prepending the prefix where supplied. Slot 45 is unused.

| Range | Prefix | Ordered names |
|---|---|---|
| 1–10 | | COPY LOAD STORE BRANCH CBRANCH BRANCHIND CALL CALLIND CALLOTHER RETURN |
| 11–24 | `INT_` | EQUAL NOTEQUAL SLESS SLESSEQUAL LESS LESSEQUAL ZEXT SEXT ADD SUB CARRY SCARRY SBORROW 2COMP |
| 25–36 | `INT_` | NEGATE XOR AND OR LEFT RIGHT SRIGHT MULT DIV SDIV REM SREM |
| 37–40 | `BOOL_` | NEGATE XOR AND OR |
| 41–44 | `FLOAT_` | EQUAL NOTEQUAL LESS LESSEQUAL |
| 46–59 | `FLOAT_` | NAN ADD DIV MULT SUB NEG ABS SQRT INT2FLOAT FLOAT2FLOAT TRUNC CEIL FLOOR ROUND |
| 60–74 | | MULTIEQUAL INDIRECT PIECE SUBPIECE CAST PTRADD PTRSUB SEGMENTOP CPOOLREF NEW INSERT ZPULL POPCOUNT LZCOUNT SPULL |

1. Shift the settings right two to obtain modifiers. The default `0x12` collapses indirect noise and suppresses literal values. Build a graph of COPY and marker operations with virtual root edges to inputs, constants and non-marker non-COPY definitions. Compute dominators in reverse postorder. Collapse chains to the first base directly dominated by the virtual root, using it when reading a shadow. With noise collapse off follow COPY, INDIRECT and CAST inputs instead.
2. Seed each non-shadow node with `s XOR (s << 7) XOR (s << 14) XOR (s << 21)` for byte size `s`, clamped at four only under modifier 1. XOR in `0xa0a0a0a0` for constants under default settings, `0x10101` for inputs, `0x55055055` for persistent inputs and `expand(op) = op XOR (op << 9) XOR (op << 18)` for a definition. CPOOLREF replaces the opcode by `(op + 0xfeedface) XOR lastInputOffset`. Annotations use `0xb7b7b7b7`. Annotations, unwritten values and shadows supply inputs or specialized copy features but emit no ordinary varnode feature.
3. Update emitted nonterminal nodes simultaneously using the previous round. Skip input zero of calls, LOAD and STORE, the last INDIRECT input, constant shift or SUBPIECE amounts, and all CPOOLREF inputs. For ordered inputs repeatedly mix the current value with each neighbor. For commutative operations and MULTIEQUAL use `mix(current, sum(mix(current, neighbor)))`. Perform two rounds before block processing and one afterward.
4. Seed each block with `c = (inDegree << 8) OR outDegree`. For each incoming predecessor compute `mix(c, predecessorSeed)` and, for a two-way predecessor, mix again with `0x777 XOR 0x7abc7abc` on outgoing slot zero or `0x777` otherwise. The block hash is `mix(c, 0xbafabaca + sum(contributions))`.
5. Walk each block in operation order. Take calls, STORE, CBRANCH, BRANCHIND, RETURN and otherwise unused expression outputs as roots, treating COPY and INDIRECT separately. For an emitted output use its current hash. With no output use `expand(op)` XOR the sum of mixing that expansion with each relevant input. Use all inputs after slot zero for calls, STORE and RETURN, only slot one for CBRANCH and slot zero for BRANCHIND. Emit `mix(root, previousRoot)` with block hash standing in for the first predecessor. Accumulate a separate call value starting at zero by adding 100001 for CALL or 123451 for CALLIND and multiplying by `0x78abbf` each time. Emit `mix(blockHash, 0x9b1c5f)` further mixed with this call value when nonzero.
6. Standalone copies move an unwritten source to a different address with no effective subsequent read. Allow an unused trailing COPY/INDIRECT and persistent INDIRECT exceptions. For a standalone shadow use the size seed XOR `0xaf29e23b`, optionally XOR `0x55055055` for persistent destination and `0xa0a0a0a0` for a constant input or `0xd7651ec3` for a persistent input under defaults. Sum standalone hashes per block and emit `mix(sum, 0xa2de3c)` when nonzero.
7. Include final emitted varnode hashes. Truncate each feature to 32 bits and sort unsigned. Compute the overall hash by folding `mix` over this list from `0x12349876abacab`.

### Weighting and comparison

Choose `lshweights_<suffix>.xml` using `cpool` for Dalvik/JVM, `32` for a 32-bit language, `64_32` for 64 bits with `-32` in the language ID, `64` for other 64-bit inputs and `nosize` otherwise. [Load the XML](../services/bsim/bsim_vector_factory.cppm) atomically. Multiply the 512 IDF weights by the square root of scale. Keep 64 TF weights and normalize both flip and both difference penalties by multiplying by scale. An unavailable resource reports a warning, exposes the fallback error and selects IDF slot zero weight 1, TF weight `sqrt(1 + log2(count))`, weight norm 13, scale 1, addend 0 and both penalty pairs (0.2, 20).

Group adjacent equal hashes. Internal TF slot is `min(count − 1, 63)`, public TF is that slot plus one. Look up document count by hash, default zero, capped at 511. Coefficient is the product of these two table entries. Length is the square root of the sum of squared coefficients. Hash count sums public TF. Equality uses hash and TF alone. For the [vector's unique hash](../services/bsim/bsim_cosine_vector.cppm) start CRC registers A and B at `0x12cf93ab` and `0xee39b2d6`. Per term update A with TF, hash byte zero and old B's highest byte. Update B with old A's highest byte followed by hash bytes one, two and three, numbering from the least significant end. Concatenate A above B.

Compare by unsigned merge, rebuilding length and multiplicity from entries. At each equal hash add the **square of the coefficient with smaller TF**, choosing the second vector on a tie, and add minimum TF to intersection `I`. Return cosine `dot / (lengthA × lengthB)` or zero if either list is empty. For smaller and larger counts `m` and `M`, flips are `m − I`, differences `M − m`. Significance equals `dot − flips × (flip0 + flip1 / M) − differences × (diff0 + diff1 / M) + addend`. The self shortcut uses length squared plus addend. Both lists empty leave `M = 0` unguarded in the general significance formula, allowing nonfinite results.

With fallback weights, `[7,7]` versus `[7]` gives lengths √2 and 1, intersection 1, dot 1 and cosine 1/√2. The [PE integration oracle](../services/bsim/tests/bsim_similarity_integration_tests.cppm) expects `0.468167012437` for insertion versus selection sort and `0.068833330995` for insertion sort versus population count with fixture-specific binaries, native features and matching resources, within `10⁻⁹` absolute tolerance.

## Native decompilation from bytes or Low P-code

An instruction listing, an analyzed graph, the printer's C document and a published C++ translation unit have different lifetimes and different identities. A function can have a useful listing after a native failure, a current graph while its header is pending, or compilable output with missing behavior. Preserve each stage's status.

```mermaid
flowchart TD
    Q["One pinned revision and root function"] --> P["Memory, listing, types, symbols, prototypes and flow"]
    D["Sleigh or supplied P-code"] --> V["Validate bounded instruction records"]
    P --> V
    V --> F["Follow flow per body and form raw basic blocks"]
    F --> A["Heritage, actions, rewrite pools and structuring"]
    F --> R["Raw instruction and pre-action reports"]
    A --> C["Print C with structured markup"]
    A --> G["Capture High P-code and final basic CFG"]
    C --> X["Portable function artifact"]
    G --> X
    X --> E["Editor graph, text and navigation"]
    X --> M["File materialization from current owners"]
```

### Provider boundary and preflight

[DecompilerService](../services/decompiler/decompiler_service.cppm) implements the synchronous [core contract](../core/contracts/decompiler.cppm). Runtime admits work, supplies a consistent query and takes responsibility for persistence. The [standalone frontend](../services/decompiler/src/decompiler.cppm) can run on explicit providers without a project. Its [implementation](../services/decompiler/src/decompiler_impl.cppm) builds the native architecture, translator, type factory, scopes, compiler specification and action database. Allocate independent mutable function state per body. Never expose those objects through the service boundary.

1. Resolve code and data spaces, endianness, address widths, word sizes, register storage, stack pointer, entry defaults, volatile/read-only intervals and calling conventions. Seed entry defaults before the function's own operations. For x86-64, `DF = 0` at entry can be overwritten by the program. Unspecified standalone options leave read-only propagation, C++ features and cast suppression off, preserve native NaN handling and allow the printer to choose integer format. The project and PE integration enable C++ features.
2. Capture root body intervals, entry, display name, namespace, optional ordered instruction starts and bounded child bodies. Convert the core inclusive end to an exclusive end by checked addition of one. Reject overflow. Without explicit intervals use `[entry,end)`. Require ordered, nonoverlapping intervals. Decode the listed starts if provided, otherwise decode sequentially within each range. Verify starts do not overlap and no instruction straddles the end. An invalid preflight decode may fail even when no execution path reaches it.
3. Serve instruction requests repeatedly from a consistent snapshot. Native flow calls the decoder again and may request in-range starts absent from preflight. Exact persisted operations can supply Low P-code. A listing record containing just an operation count needs actual decoding. The request shares up to 1 MiB of listing instruction DTOs. A bounded candidate search for legacy operations can remember negative results across up to 64 body scopes, 256 ranges and 16,384 addresses. A capped or unavailable search falls back to exact probes. A newer immutable listing chunk can supersede an older record.
4. Validate requested address, positive length, arithmetic bounds, opcode and arity before touching the native emitter. Each storage needs a known space, positive byte width and representable extent. In constant space the offset is a value. `COPY` has one input, `CBRANCH` two, `PIECE` and `SUBPIECE` two each. Canonical `LOAD(ptr)` and `STORE(ptr,value)` carry a separate memory space. Prepend its native constant selector exactly once. A supplied leading selector must agree with any separate metadata. Reject disagreement. In the call normalization path, remove the synthetic return-PC store only when the instruction has a call and the stored constant equals the next instruction address. Keep other stores.
5. Resolve exact targets and types before committing to names. Install named aggregates and recursive function types as incomplete nodes, fill their dependencies, then complete them. This lets a vtable parameter refer back to its own class. The imported reserved default datatype means one unknown byte in a nested reference. Keep signedness unknown when only the width is known. The provider can prefetch 512 distinct dependent types in batches of 64, then fall back to lazy lookup. Shared descriptors are scoped by the type-family watermark, with an 8 MiB and 4,096-descriptor budget and a 4,096-entry size cache. Discard the query pin at request end.
6. Install mapped symbols, parameters, globals, locals, use-point restrictions and overrides. A direct immutable memory access without a symbol can acquire a request-local `DAT_<address>` name. When an independently selected string interrupts a function-pointer array, limit that array's native view only at a whole element boundary. Keep the project's type intact.

The [CLI](../services/decompiler/cli/README.md) provides a small reproducible fixture. With a compiled x86-64 specification, run `recode_decompiler.exe --sla x86-64.sla --address 0x140000000 --hex "b8 2a 00 00 00 c3" --name answer`. Expect five bytes for the move, one for the return, and a recovered constant return of 42. Compare the decoded and raw records before comparing the final expression. `--data`, `--context`, `--symbol`, `--type`, `--type-field`, `--prototype`, `--param`, `--variable`, `--function` and `--jump-table` supply extra evidence. `--only` selects comma-separated `summary,assembly,raw-pcode,high-pcode,data-flow,control-flow,ast,c`. For a language port, also supply a deterministic table-backed decoder keyed by instruction address to test transformations independently from machine decoding.

### Flow recovery and operation identity

[Funcdata and FlowInfo](../services/decompiler/src/interface_runtime.cppm) own the graph and the temporary traversal respectively. For each owner, precompute which supplied child intervals are admissible by finding direct or conditional flow evidence to exact child entries in the preflight records. Seed the owner's entry and every owner interval start. Child bodies only enter this graph through reachable transfers. Treat inter-interval gaps as unmapped for this traversal. The same child can have a separate graph in its own right.

Walk fallthrough until a boundary or terminator, scheduling new target addresses. Decode to ordered operations and inspect control transfers inside the instruction. A direct space address gives a machine destination. A constant-space branch offset selects an operation by relative sequence time within the instruction, including the boundary case that reaches the next instruction. Mark internal targets as block starts. An unconditional branch can discard unreachable trailing operations once internal targets are accounted for. A conditional retains fallthrough. A normal call gets a call-site summary and can return to the next instruction. Nonreturning calls terminate the path. Revisit indirect transfers as jump tables, injections or additional targets become known. An unresolved indirect jump can have no identified successors.

Construct blocks in four steps. Fill missing target stubs with flagged artificial halts, collect operation-to-operation edges, split at marked starts, then connect each pair through its new owning blocks. Conditional collection initially records fallthrough before the explicit target. One indirect table can collapse repeated destinations during collection. Preserve every edge occurrence that remains, including parallel edges. If the entry has predecessors, insert an empty synthetic entry. A missing destination, bad instruction, unsupported instruction and nonreturning call need distinguishable termination reasons.

A native operation has an originating address and function-local sequence time, an opcode, ordered value inputs, zero or one output, optional parent block and flags. A value (Varnode) has a creation index, space, offset, width, at most one definition, all uses, type and analysis flags. Keep two indexes for different questions. Storage lookup finds versions that share bytes, while creation index finds one value. A definitionless value can be a constant, input, unresolved storage read or annotation. Memory stores and transfers still matter without an output. Sequence time survives moves, so use the current block's order for execution. The original address cover remains useful for provenance.

### Heritage and variable recovery

Heritage is the port's incremental conversion from storage reads into static single assignment (SSA). It operates over affected byte intervals. Arbitrary heap accesses retain explicit load and store operations. Track per-space eligibility and delay, the ranges already processed and new overlap or join work. Split ABI joins into pieces as needed, coalesce intersecting ranges, refine holes and normalize partial accesses with extraction and reconstruction. Respect endianness when mapping a byte offset to the low part. A two-byte write inside a four-byte live value must preserve the other two bytes unless the instruction itself defines them.

Calls, uncertain stores, address-tied storage and indexed stack access need explicit guards. An `INDIRECT(old,iop)` describes a potential effect on a value with an operation reference in the second slot. An indirect creation describes fresh storage. Resolve the internal operation pointer to a graph-local ID on export. The effect and its cause are simultaneous. When renaming the cause's own operands, skip a top-of-stack version just defined by its effect marker or the call would consume its own result.

```mermaid
flowchart TD
    E["Entry version x0 and condition c"] --> B{"Branch on c"}
    B -->|fallthrough| L["Left defines x1"]
    B -->|taken| R["Right keeps x0"]
    L -->|"out 0 to in 1"| J["Join defines x2 = MULTIEQUAL(x0, x1)"]
    R -->|"out 0 to in 0"| J
    J --> U["Use x2"]
```

The intentionally reversed incoming order illustrates why sorting predecessors by block ID breaks the result. Implement the renamer as follows.

```text
for each eligible normalized interval:
    W = blocks containing its writes, including guarded writes
    for each block B in the iterated dominance frontier of W:
        insert MULTIEQUAL at B's head with one slot per incoming edge
rename(B):
    for op in B in execution order:
        if op is not a phi:
            replace each active free read with its current version or entry input
        push each active definition after rewriting its reads
    for edge in B.outgoing:
        for phi in the successor's leading phis:
            phi.inputs[edge.reverseIncomingSlot] = currentOrEntry(phi.storage)
    for child in dominatorTree.children(B):
        rename(child)
    restore the stacks to their state on entry to B
```

Compute dominators over the actual basic graph and include loops and irreducible joins in frontier placement. Update both use lists and definitions on rewrites. Repeat as stack analysis discovers storage. Late discovery after dead-code elimination may require a restart. An entry input alone proves no source-level parameter.

### Native actions, ABI and printing

The [action database](../services/decompiler/src/interface_actions.cppm) constructs a restartable universal group. The adapter captures raw P-code after explicit flow recovery. Initial processing recognizes the already-translated graph. Preserve the ordering constraints below when substituting a different optimizer.

| Phase | Required work and ordering |
|---|---|
| Setup | Set the constant base, normalization mode, default parameters, stack extra-pop and prototype constraints. Associate direct and indirect calls with per-site specifications. |
| Repeated main loop | Remove unreachable blocks, derive value properties, run Heritage, recover parameters, segments and internal storage, impose branch overrides, then analyze direct writes, arguments and returns. Restrict locals before dropping dead definitions. |
| Type and local analysis | Install dynamic mappings and space bases before nonzero masks and inference. Apply type recommendations and bind isolated `unique` symbols before propagating through [opcode-specific type rules](../services/decompiler/src/typeop.cppm), returns and stack references. After seven changing passes the next attempt reports `type.propagation_unsettled`. |
| Iterated rule pools | Revisit affected operations after copy and constant folding, mask/shift and boolean rewrites, expression reuse, arithmetic, floating-point, lane and subvariable transforms. Resolve indirect calls, stack-pointer flow and redundant branches. Infer pointers, recover scaled indexing and field offsets, fold determined branches and reconsider unreachable paths. |
| Outer loop and cleanup | Remove likely trash, revisit direct writes and dead values, normalize switches, split returns, reconsider parameters and return evidence. Synchronize locals and finish bitfield, piece, load/store and pointer rewrites. Prefer simpler complements and allow the first structure transform to modify branches. |
| High variables | Assign eligible values to groups. Satisfy tied-storage and marker merges, mark explicit and implied values, then handle multi-entry symbols, copies, dominant copies and dynamic symbols. Try adjacent and same-type merges only after required merges. |
| Finalization | Hide shadows, mark copies, rebuild structure without further branch modification, finalize prototypes, map globals, establish names, add casts, finish structure and emit prototype warnings. |

A logical source variable groups SSA versions. Use [live covers](../services/decompiler/src/cover.cppm) across blocks to detect conflicts. Required marker merges may need extra copies. Reject speculative merges with conflicting lifetimes, symbols, storage constraints or types. A scoped symbol has one or more entries linking storage, offset, size and applicable use ranges. A mapped local can use storage plus first use, while a dynamic entry uses its PC and [DynamicHash](../services/decompiler/src/dynamic.cppm). Address-tie an explicitly mapped stack array without a first-use PC so its element type reaches indexed stores. Inferred reused stack storage needs weaker recommendations. Select a representative for display independently from each SSA ID.

At a call, combine [compiler-model assignments](../services/decompiler/src/fspec.cppm) with explicit return and ordered argument locations, split pieces, indirect storage, receiver status, convention, variadic status, nonreturn, inlining and fixups. Account for preserved and killed locations. Evaluate input and output trials against actual data flow. A width-only unknown result without return storage leaves room for recovery. A declared void result constrains it. A specific C++ recovery rule accepts a typed call result in return storage checked against zero and passed unchanged to the only normal exit when the other arm cannot return. A width-preserving self-AND can express the check. A lossy mask or a different returned value fails that proof.

Distinguish a one-instruction imported indirect thunk, a direct entry jump and a wrapper computing arguments before its tail transfer. Require exact IAT or unambiguous archived external-key evidence for the first. A saved nonempty imported thunk prototype can remain locked with convention `unknown`, whereas ordinary partial signatures may leave inputs open. A direct jump with exact one-instruction body evidence can admit the target body as branch flow. A wrapper preparing outgoing arguments can inherit a verified result alone. Bound local wrapper traversal to 16 exact functions. Do not erase unknown indirect arguments by treating `FARPROC` as a known zero-parameter prototype.

[Jump-table analysis](../services/decompiler/src/jumptable.cppm) traces the selector and load computation, constrains possible indices, evaluates targets and recovers case labels. At a join, pull each predecessor's guard back to its corresponding phi input. Accept the combined bound only if every path is understood and the union fits a single modular range. Keep the default 1,024-entry ceiling. [Control structuring](../services/decompiler/src/blockaction.cppm) uses a copy of the basic graph. Identify loops, exits, switches and reducible conditions, collapse sequences, short-circuit tests, conditional regions, loops and switches, then isolate obstructing edges as explicit transfers when reduction stalls. Preserve labels for necessary gotos. The basic blocks continue to own operations.

[PrintC](../services/decompiler/src/printc.cppm) uses precedence-aware expressions and declarators with explicit temporaries where required. Track symbol types separately from propagated high types. With C++ enabled, a pointer-to-integer conversion preserves address bits through `reinterpret_cast` before an optional narrower `static_cast`. Ordinary compatible pointer conversions need no extra cast. The later source renderer can adjust these expressions to the actual emitted declarations. Print structured markup alongside text when requested. Native warnings retain scope, origin, diagnostic code, address when present, visible comment and telemetry correlation. Compare recorded, captured, deduplicated and rendered warning counts.

### Failure boundaries and graph reuse

The native default flow cap is 100,000 instructions. An override of zero deliberately stops traversal at entry. Instruction exhaustion is fatal by default and can be made recoverable. The cooperative action deadline defaults to 120,000 ms. `RECODE_DECOMPILER_ACTION_TIMEOUT_MS` is read once and accepts decimal values from 1,000 through 600,000. This budget applies to the native pipeline inside a worker, independently of RPC response deadlines.

A first result containing `halt_missing()` can trigger a bounded search for out-of-body continuations. Try at most 16 roots including failures, 512 blocks and 512 instructions and 64 KiB per candidate, 256 KiB overall. Follow both conditional successors. Respect exact function-entry boundaries and recorded ranges. Reject an unresolved indirect transfer, decode failure, overlap or budget overrun. Preserve incomplete-flow evidence if recovery fails. A native exception can return a degraded `failed` document with listing comments and a diagnostic, using only the affected ranges. A bodyless imported function takes a separate early path with a `complete` compile-only empty body and an `unsupported` warning. A queue-level `no_code` disposition has yet another meaning, described below.

The optional native High P-code cache supports reprinting with compatible prototype changes. Check ABI fields, storage and type widths before bypassing flow and actions. A full native decompilation invalidates the live handle for that function. The portable cache uses `recode.decompiler.high_pcode_cache` version 4 containing `recode.decompiler.high_pcode_graph` version 8, capped at 64 MiB of JSON. Encode named spaces, decimal offsets, canonical opcode names, graph-local IDs, semantic flags, full masks, stable call targets and reconstructable types. Verify digest, architecture, references and bounds before rebuilding fresh objects. Reject unsupported structured switches and anonymous types without portable descriptors. Never serialize native handles or diagnostic listings containing process addresses. This cache is separate from runtime's portable editor artifact.

### High P-code and editor projections

[Core provenance](../core/domain/decompilation.cppm) records operation IDs, ordered operand IDs, optional outputs, memory space, parent block, original addresses, Varnode creation indices, storage, defining operations, names, stable symbol evidence and markup links. Walk the full retained banks. Some operations lack a live parent. A printed tree of definitions alone loses stores, control operations and unattached records. Capture block IDs and both edge ordinals, loop/back/goto/default/irreducibility flags and the predicate value. Only distinguish true and false when both successors are distinct and known. Keep boolean inversion and true-fallthrough flags separately. A single ordinary successor can have no condition, while an indirect dispatch remains unknown. Check the reciprocal slots before attaching predecessor metadata to phi operands.

```mermaid
flowchart TD
    I["Instruction address and length"] --> O["op.17 with ordered inputs"]
    V["vn.3 and vn.4"] --> O
    O --> W["vn.9 with defining op.17"]
    O --> B["Current basic block and edge slots"]
    O --> N["Markup node with statement and parent IDs"]
    W --> N
    N --> S["Selectable span in a generated document"]
    W --> H["Storage identity in function scope"]
    H --> S
```

`cfg/get` exposes the function CFG, potentially derived from listing flow. `highPcode/get` exposes the transformed graph with `highControlFlowBlocks`, `highControlFlowEdges`, `phiInputs`, locals and instruction links. The [projector](../services/source_materialization/src/cpp/high_pcode_projector.cppm) preserves native order and builds contiguous reverse-use slices by counting operands, prefix-summing counts and filling the slices. Defaults allow 250,000 values, 500,000 operations, one million operands and 64 MiB of display output. Use `vn.<createIndex>` and `op.<sequence>` within one result. Constants display in hexadecimal, named definitions add a creation-index suffix and unnamed temporaries use `tmp_<index>`. Register aliases depend on exact processor storage and width.

The default mode is `full`. The [simplifier](../runtime/rpc/high_pcode_simplifier.cppm) counts input occurrences, indexes consumers and considers only unary equal-width copies with an unnamed register or unique temporary result consumed exactly once. Reject memory, call, branch, merge and cast boundaries, allowing a transparent copy into a return. Exclude cycles and paths feeding them. Replace inputs with ultimate sources, preserve bypassed operation IDs, addresses and original value IDs on edges, rewrite reverse uses and retarget instruction links to surviving consumers. Independently mark unnamed temporaries or registers as `edgeOnlyValueIds` if the producer points back to them and declared and observed consumer sets agree. These values still exist. A useful compatibility detail is that the current projector classifies `COPY` as `cast`, so those copies survive this pass. It also checks the `INT_` prefix before individual equality opcodes, placing them in arithmetic. A graph can legitimately keep its original node arrays in simplified mode.

## Durable decompilation, impact analysis and file publication

### What survives a process restart

The [snapshot extractor](../runtime/decompilation_index/decompilation_snapshot.cppm) consumes a pinned function and decompilation. The [dependency index](../runtime/decompilation_index/dependency_index.cppm) owns component schema **20** in `runtime.sqlite`. Preserve four separate clocks. The project revision identifies observed canonical state. A function input fingerprint detects changes in selected native inputs. A task run identifies one attempt generation of stable logical work. A physical file generation identifies the bytes to which its ranges and edges belong. A newer project event about a distant function does not by itself change this function's fingerprint.

| Durable record | Key and content |
|---|---|
| `function_artifacts` | Function identity, local fingerprint, read revision, task and run IDs, schema 1, artifact, CFG, DFG and inferred-prototype JSON, digest, compact global evidence and update time. The artifact contains `source`, `highPcode`, `controlFlowText`, `recoveredSignature`, `markup` and `rpcBuildInput`. Retain enough native facts to rebuild an editor presentation after restart. |
| `function_dependencies` and `dependency_coverage` | Per project and function, associate fingerprint with kind, ID, facet, relation and site identity. Store coverage even for an empty dependency set. Preserve ordered access-site segments. |
| `function_artifact_work_metrics` | Latest native source line count per project/function. The bulk function estimator uses ten units when prior line counts are unavailable and at least one when known. |
| `source_file_state` | Per project and physical source ID, retain relative path, generation, revision, digest, coverage, `pending` or `current`, timestamp and optional section owner, range and part metadata. |
| `source_file_dependencies` | One deduplicated edge per semantic entity/facet used by this file or typed file directly included by it. Index both directions and keep include edges distinct from semantic edges. |
| `source_file_function_linkages` and `source_file_global_linkages` | Bind emitted qualified and linker names or diagnostics to the corresponding ID and file generation. Preserve C language linkage for functions. |
| Map tables | Persist physical-file typed ranges separately from per-function instruction, coverage and High P-code presentation arrays. Each has its own generation check. |

For compatibility with the existing function fingerprint, concatenate the following bytes, with decimal offsets and the stored range end as-is, then take SHA-256 hex. Angle-bracket words denote substitutions. Append a signature only when present. Use compact JSON with keys in order `returnType, callingConvention, noReturn, variadic, inline, thisCall, source, parameters`. Each parameter uses keys `id, name, type, ordinal, indirect` in that order. Use lowercase JSON booleans, numeric ordinals and escaped strings. Variables and ranges follow their stored order.

```text
prefix     decompilation-input-v2;<function ID>;<entry space>;<entry offset>;<name>;
per range  <space>:<start>:<end>;
optional   <signature JSON>
per local  <variable ID>:<name>:<type ID>;
```

This deliberately small key does not hash all referenced declarations or machine bytes. Keep mutation invalidation and the dependency graph even if the key matches. For artifact integrity, initialize the digest input with `recode-runtime-artifact-v1;` and append `<byte length>:<raw bytes>;` for each of artifact, CFG, DFG and inferred prototype, in that order. Hash before compression. Fields of at least 4,096 bytes can use Zstandard level 1 plus Base64 when smaller, prefixed by byte `0x1e`, `RCDZ1:`, original decimal byte count and a colon. Bound decoded fields at 512 MiB and verify the digest on read. Recompute it when attaching a new RPC presentation. Reject updates against a superseded native generation.

### Extracting dependencies and admitting work

Collect function, parameter, return, call-target, type, field, enum value, global, memory-region and namespace evidence. Match structured uses and direct references, then supplement missing cross-references from named RAM Varnodes. Retain address-based global keys so a later symbol assignment can still find prior users. Resolve a source chain such as `p->payload.items[23].kind` starting from the stable typed variable, unwrapping aliases, traversing a pointer, looking up fields by the current aggregate and projecting array elements. Record ordered dereference, field and index segments, intermediate type edges and site identity. Two fields called `kind` in unrelated owners must remain separate. An ambiguous root, enum constant or unresolved member marks the result partial. Return known users with `complete`, `partial` or `unknown` coverage. For example, a lookup of `global.ram.0x140017AB4` can also address the unresolved memory key `ram:0x140017ab4`. An empty page is conclusive only with complete coverage and no continuation.

The [project session](../runtime/project/project_session.cppm) runs a resumable background inventory. Save extractor version, lease, projection revision, last-modified timestamp plus function-ID cursor and eligible-function registry. Reconcile counts with the current revision. Version 2 can extract additional RAM symbol edges from old artifacts in pages of 64. Inventory alone admits zero decompilations. Keep extraction completeness and artifact readiness separate. An imported body without a complete instruction can reach a fingerprint-scoped terminal `no_code` state. Count it as resolved for that input, return an unsupported diagnostic for direct source requests and reconsider it when inputs change. A narrow recovery for a truncated one-byte x86 entry can use the adjacent exact function's single range up to 4 KiB in the same region without changing the saved body.

```mermaid
sequenceDiagram
    participant Client
    participant Session
    participant Queue
    participant Index
    participant Disk
    Client->>Session: Refresh entity or start bulk work
    Session->>Queue: Admit or join source_refresh run
    Session-->>Client: Task or pending change response
    loop Bounded function pages
        Queue->>Session: Run shared decompile_function
        Session->>Index: Commit native artifact, edges and completion
    end
    Session->>Index: Stage unique owners, semantic users and direct includers
    loop Bounded physical file pages
        Queue->>Session: Regenerate one file from current members
        Session->>Index: Check generation and mark prior state pending
        Session->>Disk: Replace bytes atomically
        Session->>Index: Commit generation, maps, edges and linkage
        Session->>Queue: Admit eligible assembly companion
    end
    Client->>Session: Read status and current maps
```

A `decompile_function` task only publishes the native artifact, metrics and dependencies. Its terminal transition shares the SQLite transaction. A later task run wins the publication fence even if an older worker finishes last. The `source_refresh` coordinator stages physical work in a deduplicated worklist. Its children are reusable across requests. Stopping discovery must leave a shared, parentless function task available to its other consumers.

| Request | Side effects and completion |
|---|---|
| `decompiler/get` on a missing result | Admit interactive function work and return queued status. A source read can be retried once the artifact is ready. |
| `source/refreshEntity` | For a function, admit an interactive `impact` run for the artifact and its owners. `ensureOnly` checks the implementation and its assigned header if any. A present pair avoids requeueing even though paths can still be listed for editor invalidation. |
| `source/tree` and `source/tree/status` | Reconcile inventory and shared headers, optionally in background. During migration's `project_headers` phase return a deferred tree. Process shared headers in pages of 100 and write currentness manifests after successful publication. Bulk native work requires a separate request. |
| `taskQueue/startDecompileAll` | Start or join the stable `all_functions` coordinator. Page missing or stale functions in groups of at most 2,000. Settle their work before regenerating unique owners in pages of at most 1,000 files. Retry failed identities without repeating completed generations. |
| `taskQueue/regenerateAllSources` | Use `all_source_artifacts` for source-only regeneration from saved artifacts. `masmOnly` narrows the operation. An explicit assembly selection accepts 1–128 normalized source paths. Keep unavailable native input visible. |
| `taskQueue/regenerateAllFunctionAssembly` | Walk the function registry, prepare ownership and generate assembly using analyzed records even where a C++ body has yet to be rendered. |
| Semantic mutation | Plan typed seeds and known owners. A directly known file can proceed before broad dependency discovery when it needs no preceding native work. Merge owner, entity, include and explicit-file hits. Return partial completion if coverage or required child work is incomplete. |

Page reverse file lookups by exclusive file identity, up to 500 rows. Stage up to 1,000 IDs in 200-row inserts. Do not hold database transactions while native analysis or file rendering runs. For an existing file, serialize access to its path, reject stale work, mark its old index pending, write a sibling temporary and atomically replace the target. Then commit the new indexed snapshot. A first publication skips the preliminary pending transaction because no old graph exists. A crash at the disk/database boundary requires pending-row recovery or a retry of the durable first publication. Readers may trust only a current generation. Restore maximum indexed project revision and generation on reopen. Remove old managed paths only after checking remaining owners. See the [providers](../runtime/source_materialization/providers.cppm) and [file publisher](../runtime/source_materialization/file_publisher.cppm).

Successful eligible implementation tasks can launch assembly companions before the whole C++ page finishes. Impact refresh settles companions for the page. Bulk refresh can defer the wait until the final assembly phase. The separate companion lane allows up to eight workers, subject to the shared pool. Section inventory and part work use a separate one-to-four-slot lane.

## Reconstructing a C++ source tree

### File membership, paths and identity

Use one [generated file catalog](../core/domain/generated_source.cppm) for types, functions and globals. Each file carries an ordered collection of `(entity kind, stable ID, declaration or definition)`, an extension-derived file kind, automatic or manual order, namespace grouping and optional assembly policy. The ordinary ID helper produces `generated-source:<normalized relative path>`. A role can move without changing the semantic entity. A type has a declaration, a function and a global can have separate declaration and definition owners. An empty function declaration destination removes that role while keeping the definition.

```mermaid
flowchart TD
    T["Type and field IDs"] --> H["Mixed header"]
    F["Function ID"] --> H
    G["Global ID"] --> H
    F --> C["Grouped implementation"]
    G --> D["Default adjacent definition or chosen implementation"]
    H --> C
    D --> Gm["Generation-specific maps and linkage"]
    H --> Gm
    C --> Gm
    C -->|eligible membership| A["Independent MASM companion"]
```

* Root generated paths under `recode/`. Default function names are `FUN_` plus uppercase entry hex without padding. A global-scope function at `0x140001500` in a small project starts at `functions/_global/FUN_140001500/FUN_140001500.cpp` beside the matching `.h`. For more than 1,000 functions insert the proper even-length address prefixes `FUN_14/FUN_1400/FUN_140001/FUN_14000150/` before the final directory. Undefined functions use `functions/undefined`. Namespaces split on `::`. Existing explicit membership determines current paths after moves.
* Keep ASCII letters, digits, dots, underscores and hyphens in path components. Replace unsafe bytes, trim trailing dots, protect Windows device names and cap components at 48 bytes. For altered, reserved or long components append `__` and up to the last eight lowercase hex digits of 64-bit FNV-1a over the original bytes. If the whole namespaced path exceeds 150 bytes, substitute `_nested_<hex hash of stable namespace identity>` for its namespace folders, preserving root and suffix. Reject a suffix that still cannot fit. Use a separate C++ identifier policy in declarations.
* Group ordinary globals by PE section and namespace, then assign new declarations in space, address, name, ID order to the latest shard. Keep existing assignments fixed. A shard admits 1,000 declarations. Use `default.h`, `default_0001.h` and subsequent numbered headers with adjacent implementation files unless explicitly reassigned. Include the declaration owner from each consumer.
* `source/file/layout/set` changes order and grouping for one known file. Manual ordering needs a complete membership permutation. `source/entity/location/set` updates both old and new owners and refreshes affected references. A populated globals-only implementation gets no MASM companion. A function implementation defaults to enabled unless `generateMasm` disables it.
* [Structure-method collection](../services/source_materialization/src/cpp/structure_method_planner.cppm) queries indexed type users and selects signatures whose first parameter is a pointer directly to the chosen structure. Sort by stable function ID. Place the type and function declarations in the requested header or `functions/structures/<namespace>/<Structure>.h`, with definitions in the paired implementation. Limits are 10,000 candidates, 9,000 functions and 256 file mutations. Check relative header paths, bounded components, traversal and physical containment including symlinks. This operation groups files without proving C++ class semantics.

### Type closure and exact storage

The [materialization contract](../core/contracts/source_materialization.cppm) separates query access and pure rendering. A runtime provider enriches selected implementation inputs in batches of 500 functions with up to 16,384 unique addresses. Build a bounded closure from signature, local and file-member roots, following aliases, pointers, array elements, fields and callback signatures. Implementation composition admits 8,192 direct roots and up to 50,000 transitive identities. Recheck cancellation and revisions. [Render](../services/source_materialization/src/cpp/text_builder.cppm) declarations from stable types and the same resolved namespace paths used by the source map.

Resolve pointer and array declarators recursively around the name. Parenthesize a pointer to an array or function before applying the trailing extent or parameter list. `T (*a)[4]` names one pointer, whereas `T *a[4]` reserves four pointers. Preserve dimensions, calling convention and return shape. Imported callback aliases can already include pointer indirection. Keep aliases and forward-declarable tags distinct. An owner-local callback alias can break a dependency on another generated header. Topologically order required definitions and same-file aliases. For cycles across headers retain deterministic acyclic include edges, forward declare what can be named incompletely and reserve bytes for by-value fields whose definitions are unavailable.

The canonical aggregate uses field byte ranges, including imported unions. Sort ranges by start, merge transitively overlapping intervals and separate adjacent intervals. For each overlapping component color intervals into alternatives whose fields do not overlap, insert padding for holes and equalize branch extents. Emit a union of the alternatives. A shared bitfield allocation unit uses named bitfields if compatible. Preserve gaps before and after components. Generate padding without inventing editable fields. For example, a 12-byte structure with `a[0,4)`, `b[0,2)`, `c[2,4)` and `d[8,12)` has a four-byte union of `a` and the pair `b,c`, then four padding bytes and `d`. A zero-length flexible array gets a typed accessor at its recovered offset and an MSVC zero-storage property when available. Unrepresentable fields need sized storage and a diagnostic where applicable. Emit packed fields under `#pragma pack(push, 1)` and restore prior packing afterwards. Apply `alignas` where supported and reserve exact `sizeof`, `alignof` and `offsetof` assertions for dependable layouts.

`types/builtins.h` supplies width aliases, unknown-byte wrappers, the unprototyped `code` type, concatenation helpers, assignable subpiece and array wrappers and processor-specific operation declarations. Fixed native `undefined1` arrays up to 64 elements can use `re::array` in internal pointer signatures. Keep external ABI declarators intact. Preserve native built-in spelling such as Windows `wchar_t`. The square-root helper calls `std::sqrt`. Generic user-operation fallbacks provide compilation support without establishing instruction semantics.

### Globals, storage evidence and static initialization

1. [Merge](../services/source_materialization/src/cpp/global_symbol_merger.cppm) data symbols with artifact discoveries. The project supplies identity, name, namespace and address. An exact-ID, same-address artifact can fill a missing type or a width for a matching type. A selected typed DataObject at the exact root can provide missing evidence. An interior object or candidate cannot. Avoid redeclaring exact local function entries as ordinary global data.
2. Group by space and address. Prefer typed project symbols, then primary status, then larger source priority, then lexicographically smaller ID. Without a project candidate choose greatest width then smallest ID. Keep aliases for lookup. Apply valid session overrides by canonical ID first, then aliases. Rename overrides require a current name equal to the old or new spelling.
3. Declare `extern` in the assigned header and define once in the implementation. [Infer storage and enumerate pointer slots](../services/source_materialization/src/cpp/global_initializer_planner.cppm) by following typedefs, aggregate byte offsets and array strides under checked arithmetic. Stop at pointer storage. Keep slot offsets distinct and bounded, with 65,536 slots by default. Capture bounded bytes, byte order, pointer size, address evidence and referenced declarations.
4. Use value initialization for zero fill. Interpret integers with the selected width and signedness, represent finite floats from their bytes, recurse through supported arrays and structures, and supply empty clauses for synthetic padding. Escape strings byte-accurately, including fixed-width octal for nonprintable bytes. Match array bounds between declaration and definition using literal size or element count. Mark ambiguous layouts or insufficient bytes partial.
5. A native pointer slot requires null or a verified target. Validate address plus signed addend without overflow and account for image-relative encodings when evidenced. Record target dependencies. Distinguish array decay from taking the array object's address, preserve interior offsets through byte views, and select an overloaded function by its exact signature before a conversion. A four-byte RVA in an eight-byte pointer architecture remains integral storage. Use width-specific unsigned types for nonnative widths 1, 2, 4 or 8 and `re::unknown_bytes<N>` otherwise. Unresolved nonzero native pointers need diagnostics even when the fallback compiles.

### Turning native text into separately compiled definitions

[Function composition](../services/source_materialization/src/cpp/materialization_service.cppm) starts from native source and provenance, current declaration facts, resolved imports, type closure, address-backed globals and ordered edits. Reuse typed ABI metadata where present. [Signature recovery](../services/source_materialization/src/cpp/function_signature_recovery.cppm) is a bounded fallback for native text. Find an unambiguous definition, skip generated storage initializers, balance nested argument lists, distinguish callable aliases and strip language linkage from the return type. Never derive the normal generated linker identity by reparsing output text.

The [text rewriter](../services/source_materialization/src/cpp/source_text_rewriter.cppm) operates on code tokens and balanced declarators. Preserve comments, quoted literals, initializers, shadowed names and unrelated namespaces. Batch independent edits and preserve sequential order for cascades. Default budgets are 64 MiB input, 72 MiB output, 32,768 edits, 8 MiB of edit text and 512 MiB of rewrite work. Return the failing stage on budget exhaustion.

| Evidence | Rewrite and negative case |
|---|---|
| Stable name or mapped variable | Qualify resolved names, align declarations with their definitions, replace an entire local declarator including all trailing dimensions while retaining its initializer. A field or unrelated namespace sharing a leaf spelling is a different symbol. |
| Receiver or hidden result | Lower method-like calls to free functions with an explicit receiver, adding a missing `__thiscall` receiver only when necessary. Use `this_` for the reserved receiver. Recover hidden aggregate-result storage from ABI evidence. A by-value emitted result can use a local result object. Body spelling alone cannot prove a hidden parameter. |
| Known call, store or return types | Convert the proven incompatible operand while preserving pointer bits, argument order, null constants and legal pointer conversions. Cast the value in an assignment, keeping its target assignable. Qualify a verified imported call in the body without rewriting the wrapper declaration. Leave ambiguous targets unresolved. |
| Indexed opaque pointer | A unique three-input pointer-add stride supports indexed arithmetic. Uniform direct load/store width supports dereference. Keep conflicting widths, arrays of pointers and unsupported pointer depths unresolved. |
| Native aggregate or vector syntax | Lower `v._1_1_` to a byte-range proxy supporting reads and writes. Map raw offset fields to actual fields when unique, otherwise use bounded byte views. Recover nested fields through cut aggregate definitions only with type evidence. Preserve ordinary declared fields that resemble raw offsets. |
| Scoped enum and numeric literals | Qualify unambiguous enum constants, convert a bare scoped-enum array index to its underlying type and preserve floating-point bit patterns through typed bit casts. |
| Synthetic data label | Find code identifiers `DAT_<hex>` or `PTR_DAT_<hex>`, batch exact address resolution and use current declarations. Verified read-only storage can use one byte-addressable file-scope object with shared slices. |
| Weak prototype | The compatibility path can adapt mismatched direct-call arity where the expression is unambiguous. Strict materialized execution disables the call-arity adapter. A successful compatibility build alone cannot validate the ABI. |

Compose includes against concrete owner paths. Group adjacent common namespace prefixes. Generated blocks have paired comment markers such as `// <recode-function id="F">` and `// </recode-function>`, with analogous type and global markers. Validate IDs, complete pairs and uniqueness before reusing blocks. Replace only selected blocks and restore declared order. Deduplicate preamble declarations. Rebase all maps after inserting includes or moving blocks. When merging global definitions with functions, require matching file identity, path, kind and project revision, combine dependencies and linkage facts and recompute the final digest. Shared global composition permits up to 65,536 selected globals and 144 MiB of output, subject to the smaller limits of later consumers.

## Navigation and semantic edits

The [artifact builder](../runtime/rpc/service/source/function_artifact_builder.cppm) binds one native result to current names, effective declarations and type overlays. The [generated presentation](../runtime/rpc/service/source/generated_function_artifact.cppm) has its own schema version **39**. Retain the signature including ABI storage separately from its text, plus source, typed entries, graph, instruction/coverage maps and High P-code nodes. The [generated-source repository](../runtime/rpc/service/source/generated_source_repository.cppm) caches immutable handles with budget leases. Its schema-1 `.function-generation.json` reuse check compares the source revision and ordered IDs and paths for nonempty bodies, verifies regular files and rejects manifests over 16 MiB. Removing an LRU reference cannot release the accounting for bytes still held by a reader. A local presentation overlay can change without advancing the native fingerprint. Verify source version and applicable canonical declaration data before serving a cached view.

### Mapping the exact published text

[Function mapping](../services/source_materialization/src/cpp/function_source_map_builder.cppm) aligns markup tokens to the emitted text, aggregates ranges by statement, resolves parent chains for missing spans and preserves source nodes with operation, value, address and selectability evidence. Sequence identity disambiguates repeated text. For primary operations at one address, rank calls above ordinary data above control flow. Ordinary equal-priority operations favor earlier sequence time. When one address mixes branch and data operations, prefer the final data assignment among data candidates. Debug statement anchors can take precedence for branches and their comparisons. A conditional move can map the comparison to condition coverage and the move to the assignment. Widen call spans to the call expression. Keep debugger-only coverage separate from semantic instruction ranges. `source/resolveAddress` tries semantic matches first and uses the preferred-image VA.

[Entity ranges](../core/domain/source_map_entry.cppm) use zero-based half-open coordinates. Preserve the column encoding, especially when UTF-8 bytes and editor UTF-16 code units differ. The identifier in a local declaration is a rename target. Its type, pointer tokens and array dimensions are type targets. Attach a field to the correct containing type by following markup and typed values. Map contiguous qualified type names as one use. Record each definition's exact final body range so a line in a grouped implementation can select one function. A matching token string alone gives insufficient evidence.

The physical map payload starts with `RCSM1:`. Encode the decimal entry count and each field as `<decimal byte count>:<bytes>`. For each entry, concatenate these 19 fields in order. Encode numbers as decimal text and absent optional numbers as empty fields.

```text
entityId, kind, role, ownerId, relatedEntityId, referencedTypeId,
editTarget, commentValue, name, namespacePath, namespaceId, numericValue,
startLine, startColumn, endLine, endColumn, columnEncoding, addressSpace, addressOffset
```

Kind ordinals starting at zero are function, function parameter, datatype, global, field, enum value, type parameter, local and namespace. Role ordinals are declaration, definition, use, field name, field type, enum value, local name and instruction. Encoding 0 means UTF-8 bytes and 1 means UTF-16 units. Supply file ID, path and generation from the owning row. Limit the payload to 64 MiB, each field to 16 MiB and each map to 250,000 entries. Index byte slices by ordinal, range, identity and owner. A cursor search decodes at most 64 candidates.

[Source map requests](../runtime/rpc/backend_source_rpc_mapping.cppm) support distinct bounded reads.

* Select a physical file using `documentPath`. With `entryLimit` of 1–256, use the exclusive decimal-string `entryAfterOrdinal` cursor. An optional `entryEntityFilter` accepts up to 128 typed IDs. Keep this mode independent of single-function and global selectors.
* For a single function use `functionMapKind` of `instruction`, `coverage` or `highPcode` plus `functionMapLimit` of 1–256. Continue with `functionMapAfterOrdinal`. Require the same input fingerprint and task run across pages. Persist the array entries by kind and ordinal when the presentation is attached.
* With `mappingLines` supply 1–128 unique lines. Resolve implementation owners through persisted body ranges and load selected function snapshots in batches of 64. Request a refresh when a needed current indexed map is absent. A High P-code selection on one implementation function prefers narrow containing ranges, then selectable nodes, and returns up to 256.

### How to apply an edit

```mermaid
flowchart TD
    A["Resolve cursor in current file generation"] --> B["Validate entity, owner, facet and revision"]
    B --> C{"What changes?"}
    C -->|canonical| D["Commit event through facade"]
    C -->|global type overlay| E["Update current session and source revision"]
    D --> F["Invalidate affected presentations"]
    E --> F
    F --> G["Refresh indexed users and owner files"]
    G --> H["Rebind navigation to new generation"]
```

Use [symbol resolution](../runtime/rpc/service/source/resolution.cppm) and the [mutation coordinator](../runtime/rpc/service/source/mutations.cppm) as the contract. Resolve a cursor to a stable ID, owner and edit facet. Recheck membership and type before writing. Name changes to globals, functions or types accept recovered spellings that are cleaned for C++. Field, local, enum and parameter names must be valid identifiers. A child edit supplies `ownerTypeId`. Enum literals are signed 64-bit decimal strings. Bitfield widths must fit the underlying integer and layout. Empty comments clear the selected comment. Signature changes preserve compatible parameter IDs and storage and invalidate incompatible locations.

For example, select a stack array declaration in a grouped file. Resolve `<function ID>.local.<symbol identity>`. Require one mapped storage piece for a type edit, preserve first use, widen the mapped storage size to at least the selected type width, set the isolated and committed flags, record the user variable and update the session binding. Redecompilation then sees the selected element type in both declaration and stores. A local with the same printed name at another use point retains its own identity. By contrast, `source/setSymbolType` with `targetKind=global` installs a **session override** for a concrete object type, increments the source revision and refreshes the owner and indexed users. Global renames persist through a canonical symbol-state update.

A [namespace rename](../runtime/rpc/backend_source_rpc_mutations.cppm) validates the selected header and stable namespace, changes only the leaf and obtains up to 4,096 affected namespace identities from the current-path index. Commit the event with the planned revision and seeds. A conflicting revision requires rechecking the namespace and file and replanning against fresh evidence. Descendants keep their identities. A later namespace can reuse the old spelling. Return changed, removed and invalidated paths, source version and any pending publication. A client should reread invalidated paths after publication completes.

## MASM companions, PE data and executable construction

### Independent assembly inputs

[Runtime capture](../runtime/rpc/backend_source_rpc_masm.cppm) uses implementation membership, function snapshots, instruction bytes, listing flow, reference pages, mapped memory and type information. The [function renderer](../services/source_materialization/src/masm/masm_materialization.cppm) works independently of C++ text. An assembly-only workflow can resolve names from structured facts without consuming previously published C++ linkage rows. Keep each file within 9,000 functions, 25,000 instructions, 2 MiB of instruction bytes, 8,192 references, 16,384 types and 16 MiB of copied data with a 64 KiB range ceiling.

```mermaid
flowchart TD
    F["Ordered function definitions"] --> C["Capture instructions and missing intervals"]
    L["Listing and exact address owners"] --> C
    C --> S["Validate switch tables and capture target closure"]
    S -->|new case blocks| S
    S --> R["Bind local labels and COFF names"]
    T["Typed ABI facts"] --> R
    T --> D["Overlay labels on original PE data"]
    P["PE metadata and checked references"] --> D
    P --> C
    R --> A["Relax branches and enforce unwind constraints"]
    A --> O["Function assembly objects"]
    D --> H["Section root and included parts"]
    H --> O2["Data assembly objects"]
    O --> K["MSVC linker"]
    O2 --> K
```

Fill uncovered executable gaps within one owned range by bounded decode, up to 4 KiB and 4,096 instructions per gap. A selected data object inside a runtime interval occupies its exact original extent as data. Follow address-taken code and unmaterialized direct transfers to terminal boundaries within 512 instructions and 4 KiB per supporting body. Verify overlapping listing prefixes against original bytes. Reject `UNKNOWN` text. An operandless instruction may use its mnemonic. A missing body can produce a diagnostic and trap in permissive output.

Resolve exact local instructions to labels, using file-scope labels for cross-procedure references. Use a checked generated function, import slot, containing global or mapped section anchor plus a byte addend for nonlocal targets. A preceding global must actually cover an interior address. Keep IAT indirection and `__imp_` identities. Declare only used externals because even an unused assembler `EXTERN` can create a linker obligation. A proven image-base register can support repeated indexed accesses until a clobber or call invalidates it.

For image-relative x64 dispatch, match the indexed DWORD load, base add and register jump. Validate RVAs against computed destinations or independently proven local cases. A separate selector-byte guard does not bound the resulting DWORD index. The capture path admits at most 256 DWORD slots, distinct from the native decompiler's table limit. Repeated destinations are legal. Capture previously absent cases, re-sort and reindex, then process newly exposed dispatches until no unseen candidate remains. Redirect table and interior references to the verified local table with exact offsets. Preserve private read-only bytes only within verified extents. Avoid inferring a string merely from zero bytes.

### Linkage, branch growth and unwind information

The [x64 name mangler](../services/source_materialization/src/masm/msvc_name_mangler.cppm) starts an ordinary C++ function with `?`, its leaf, reversed scopes prefixed by `@` and `@@YA`. Encode return and ordered parameter types with separate name and compound-type back-references. End an empty fixed parameter list with `XZ`, a populated fixed list with `@Z` and a variadic list with `ZZ`. Thus `int alpha()` becomes `?alpha@@YAHXZ` and an unprototyped `ns::beta` uses the provisional empty void spelling `?beta@ns@@YAXXZ`. Honor C linkage separately. Global objects use `@@3`, the type and qualification suffix. Distinguish pointer depth, every inner array extent, qualifiers, aggregates, wrapped unknown-byte types and wide characters. If ABI facts lack a supported encoding, surface a diagnostic. MASM identifiers longer than 240 bytes use `recode_masm_` plus 16 uppercase FNV-1a hex digits for assembly-to-assembly consistency. An external consumer expecting the full original name still needs the correct external ABI.

For a two-byte local relative jump in the same instruction run, start with `SHORT` only if the displacement from its end lies in −128 through 127. Use `NEAR PTR` for separately linked targets. Recompute cumulative emitted offsets, assigning five bytes to a widened unconditional jump and six to a widened conditional. Widen every remaining short branch now outside range. Repeat until no change. For example, a forward displacement of 126 becomes 130 when a two-byte conditional between source and target grows to six. Record the widening. Preserve captured NOP encodings. Ordinary length checks pad shortened instructions with one-byte NOPs and reject excess length. Relocatable branches and unwind-protected instructions need dedicated treatment.

Read the AMD64 exception directory as 12-byte begin, exclusive end and unwind RVA records. Track whole interval ownership separately from exact prolog offsets. Bind emitted start and end boundaries to their actual labels. When one function ends where another starts, an end field belongs to the preceding interval, while an ordinary code pointer can name the next entry. A stale original byte count added to a relocated function address cannot represent a changed end.

Follow aligned unwind RVAs across sections, including merged read-only storage. For versions 1 and 2 compute the optional tail at `rva + 4 + 2 * roundUpToEven(CountOfCodes)`. A handler contributes one RVA, a chained record contributes three. Reject conflicting flags, out-of-range tails and cyclic chains. For version 1 skip operand slots when recovering operation ends. Opcodes 0, 2, 3 and 10 occupy one slot, 4 and 8 occupy two, 5 and 9 occupy three, and 1 uses two or three according to its info nibble. Check offsets against prolog size and instruction boundaries. Version 2 conservatively protects the whole range. Emit original bytes for protected instructions only when relocation-free. Otherwise retain symbolic operands with exact length checks. A missing protected instruction or changed protected branch width is a hard error. This covers the recognized unwind metadata and layout constraints. Arbitrary handler-specific language payloads require separate semantics.

### Data sections and relocation proof

[Section capture](../runtime/rpc/backend_source_rpc_masm_data_sections.cppm) combines initialized readable non-executable regions, including headers and eligible virtual tails, with project globals, selected objects, imported slots, indexed references and PE evidence. Validate relocation blocks, resource directory leaves, exception records and TLS extents. A valid TLS directory must fit in one initialized file-backed region and part. Expose `_tls_used` at its exact location. Preserve all original bytes except fields deliberately represented by relocations.

The [resolver](../services/source_materialization/src/masm/reference_resolver.cppm) checks actual little-endian storage. For image base `0x140000000` and target `0x140002000`, the eight bytes `00 20 00 40 01 00 00 00` encode the VA and can become `DQ OFFSET target`. The four bytes `00 20 00 00` encode the RVA and can become `DD IMAGEREL target`. Preserve a neighboring size DWORD. Respect any mandatory PE encoding. A copied section-relative field additionally needs explicit offset evidence and a matching section for `DD SECTIONREL`. Unproven scalars keep their bytes. Unresolved proven address fields receive diagnostics. Interior comments cannot split a proven relocation, while a real interior linker label prevents representing the field as one relocation.

The [section renderer](../services/source_materialization/src/masm/data_section_materialization.cppm) accepts up to 64 MiB per region, 131,072 symbols, 131,072 objects, 262,144 relocation candidates and 256 MiB of output. Stream bytes through a 64 KiB window. Overlay named `PUBLIC` labels and anonymous typed comments. Emit raw runs with `DB` or `DUP`, original-address comments and `CHECK_OFFSET` at meaningful boundaries. A section such as `.rdata` exports `recode_rdata_start`. An initialized virtual tail gets a distinct `_virtual_start` anchor.

Plan contiguous half-open parts. Protect storage extents, linker-visible roots, objects, import slots, reference fields and relocations. Merge strictly overlapping extents, then target 4,096 bytes from the current cursor. If the cut lies inside a protected interval, choose the closer endpoint, preferring the later one on ties or when the earlier one would stall. An object covering offsets 4,080–4,112 therefore moves the first cut to 4,112. Oversized objects stay intact. Part IDs are `masm-data-section-part-v1:<SHA-256 hex of owner ID>:<one-based index>` with a maximum index of 16,384.

The first `asm/<stem>.asm` contains part one, defines the macro, closes its segment and directly includes `<stem>_part_2.inc` and all further parts in order. Each continuation supplies its own declarations. Only the root emits `END`. The stable section coordinator records the plan, selected parts and ranges before running children. Gate publication on the current plan, regenerate shifted ranges and finalize the root after verifying required children. Stale work cannot delete parts of a newer plan. By default ordinary `.ERR` directives are commented. `RECODE_MASM_NON_STRICT_ERRORS=0` activates them. Keep layout assertions active, and distinguish a published file from a compile-ready result.

### Recovered executable build and verification

Group verified named imports in `libs/<library>.h` with `extern "C"` and `__declspec(dllimport)`. The [DEF formatter](../services/source_materialization/src/cpp/import_definition_files.cppm) lowercases DLL basenames, converts `_dll` to `.dll`, sorts unique exact exports and writes adjacent `.def` files with `LIBRARY` and `EXPORTS`. It rejects unsafe names and does not represent ordinal-only imports.

The [read-only build wrapper](../sdk/patch/build_materialized_sources.bat.in) stages and verifies the MASM fallback entry, configures Visual Studio 18 2026 x64 with `RECODE_BUILD_READONLY_SOURCES_ONLY=ON` and builds `ReCodeMaterializedSources` in Release with four parallel jobs. The [CMake selection rules](../sdk/patch/recode_materialized_sources.cmake) read `materialized_sources.json` from the generated build project.

* Support `all`, `types` and `selected`, a boolean `includeAllHeaders`, optional linker `entryPoint` and ordered include/exclude `pathRules` with optional extension filters. Require safe relative paths. The deepest matching component prefix wins, then the last equal-depth rule. Types-only selects type headers. Assembly roots need explicit inclusion even in all mode.
* The [shipped manifest](../sdk/patch/materialized_sources.json.in) includes section assembly and continuation files, C++ functions, types and libraries and excludes the globals folder. This differs from the missing-manifest fallback. Selecting a function assembly companion removes its matching function `.cpp`. Continuations are dependencies only. Track transitive includes and use a hash of the relative assembly path for flat unique object names. Exclude editable function copies under `build/`.
* Compile separate C++23 units and standalone header checks with the generated root as an include directory. Build import libraries from each DEF for the target machine and link the normal executable with them, `user32` and `ntdll`. MASM-only builds must explicitly select the staged fallback entry. The fallback supplies a zero-returning alternate `main` when needed. The ordinary non-assembly-only link uses `/FORCE:MULTIPLE`. A successful link can conceal duplicate definitions or a missing real entry point.
* The optional `ReCodeRunnableSources` target requires an explicit `RECODE_RUNNABLE_ENTRY_SOURCE`, defines `RECODE_STRICT_MATERIALIZED_EXECUTION` and promotes selected compiler warnings to errors. Check the actual target's linkage separately. For behavioral acceptance, compare outputs, changed memory, relevant call effects and branch paths against original executions. Compilation, linking, navigation and execution are independent checks.

High-value regression fixtures include [provider boundaries](../services/decompiler/tests/decompiler_service_provider_tests.cppm), [native graph round trips](../services/decompiler/tests/decompiler_integration_tests.cppm), [field dependency extraction](../runtime/tests/decompilation_snapshot_runtime_tests.cppm), [artifact and generation fencing](../runtime/tests/decompilation_index_runtime_tests.cppm), [typed text rewrites](../services/source_materialization/tests/source_text_rewriter_tests.cppm), [global initialization](../services/source_materialization/tests/global_initializer_planner_tests.cppm), [branch growth and switches](../services/source_materialization/tests/masm/masm_materialization_tests.cppm), [PE layout](../services/source_materialization/tests/masm/data_section_materialization_tests.cppm) and [editor mappings](../runtime/rpc/tests/integration/backend_service_source_map_tests.cppm).

## Process API and interactive workflows

### Framing, admission and dispatch

The [process entry](../runtime/rpc/main.cpp) initializes telemetry and configuration, sets binary stdio, constructs one service in managed debugger-worker mode and connects the server, HTTP adapter and outbound publishers. Use one domain dispatcher behind both transports. Dedicated service modules borrow state through narrow contexts. Keep one selected project consistent across the lifetime of a request.

| Path | Behavior to reproduce |
|---|---|
| [Standard streams](../runtime/rpc/transport.cppm) | Write `Content-Length: N`, two CRLF line breaks and exactly N UTF-8 body bytes, then flush. The reader also accepts LF-only separators. Bound headers around 8 KiB and bodies to 64 MiB. Treat a clean empty EOF differently from a malformed length or truncated body. Keep diagnostics off protocol stdout. |
| [HTTP](../runtime/rpc/http_server.cppm) | Bind loopback `127.0.0.1` on an OS-selected port by default. `GET /health` checks liveness and instance identity. Authenticate `POST /rpc` with the instance bearer token. Accept a single JSON-RPC object. HTTP 200 can carry an RPC error, and an ID-less notification receives 204. The HTTP parser bounds headers to 8,192 bytes and bodies to 64 MiB and rejects duplicate headers and transfer encoding. |
| Discovery | Publish a manifest atomically per instance including protocol, process identity, endpoint, workspace and private authentication token. Defaults are `%LOCALAPPDATA%\ReCode\runtime-rpc` or `$XDG_STATE_HOME/recode/runtime-rpc` with fallback to `$HOME/.local/state/recode/runtime-rpc`. Validate the instance via health before selecting. Respect `RECODE_RPC_DISCOVERY_DIR`, `RECODE_RPC_WORKSPACE`, `RECODE_RPC_HTTP_HOST` and `RECODE_RPC_HTTP_PORT`. Never log a bearer token. |

The [JSON layer](../runtime/rpc/json.cppm) preserves signed 64-bit integers and produces compact sorted objects. Floating output uses the existing `std::to_string` convention. Integer conversion truncates finite in-range floating values. Reject invalid UTF-8, non-JSON whitespace and trailing data. The [server](../runtime/rpc/server.cppm) requires `jsonrpc` equal to `"2.0"` and a string method, defaults absent params to an empty object and echoes an existing ID. Malformed JSON produces −32700, bad envelope −32600, unknown method −32601, bad parameters −32602 and many backend failures −32001. Method errors can carry structured `data`. An ID-less invocation can still perform work.

Reserve `params.__recode` for `operation_id`, W3C `traceparent` and `tracestate`, and a client send time in Unix milliseconds. Ignore malformed, future or older-than-one-day timing samples. Return `recode.trace_id` and `recode.operation_id` alongside the result or handled error where available. An ID, operation ID, durable task ID, event sequence, project revision and client request token have different lifetimes.

```json
{"jsonrpc":"2.0","id":"q1","method":"project/status","params":{}}
```

```json
{"jsonrpc":"2.0","id":"q1","result":{"state":"closed","analysisStatus":"not-analyzed"},"recode":{"trace_id":"00000000000000000000000000000000","operation_id":"example-1"}}
```

The response illustrates the shape with example correlation values. The HTTP worker bound is eight. Only explicitly audited reads can take shared dispatch and project gates. Mutating or unknown methods retain exclusive access. Polling bypasses ordinary dispatch when a poller is installed. Connection, commit and cache locks still apply under a shared gate. Pin one revision for related subqueries. A queued worker sometimes needs the same state to publish its result. Keep the [waiter guard and borrowed state rules](../runtime/rpc/service/backend_state.cppm) in mind if replacing locks with an actor or async executor.

The core address format is `space:0xhex`. The main RPC address helper accepts decimal or `0x`/`0X` hexadecimal text, strips a prefix through a lowercase `:0x` marker when present and returns a **RAM** address. Thus a qualified spelling going through this helper does not preserve arbitrary processor spaces. Use storage descriptors for registers and explicit space-bearing APIs where available. Large unsigned fields such as event sequences use decimal strings on the wire.

### Opening, navigating and editing

```mermaid
sequenceDiagram
    participant U as Client
    participant B as Backend
    participant Q as Query view
    participant D as Durable work
    U->>B: project/create with descriptor
    B-->>U: Open and analysis status
    U->>B: analysis/catalog, then analysis/start
    B->>D: Admit profile
    B-->>U: Task ID and analysis ID
    D-->>U: Progress through backend
    U->>B: workspace/load and listing/info
    B->>Q: Pin current view and page summaries
    Q-->>U: Image, functions, counts and segments
    U->>B: decompiler/get for one entity
    alt Fresh document available
        B-->>U: Source and version
    else Artifact missing
        B->>D: Enqueue interactive work
        B-->>U: Queued with empty source
        U->>B: Read again after progress
        B-->>U: Source or diagnostic
    end
```

1. Read `project/status`. `project/create` takes a descriptor with ID, name, root path, binary path, architecture, compiler and optional analysis or fixture metadata. `project/migrationFormats` and `project/migrate` expose import. `workspace/initialize` sets up a root and optional descriptor with shared source support. It does not itself decompile the project. Close with `project/close`.
2. Inspect `analysis/catalog` for the current names, descriptions, defaults and typed setting choices. Submit analyzer IDs and a nested settings object to `analysis/start`. The admission result includes analysis and task IDs, status and an initially empty event list. Inspect the durable analysis lane and coarse progress. Do not infer profile completion from a successful admission.
3. `workspace/load` reads a bounded page with nonnegative offset and limit 0–4,096, default 512. Retain total count, returned offset, completion flag and optional first body-backed function. A zero limit is useful when only image metadata matters. `function/resolveAddress` reports ownership or null. `function/get` reads metadata and any available prototype and locals without launching a decompiler.
4. Use `instructions/get` for an address interval with up to 512 instructions. Preserve ownership and block-entry flags. `cfg/get` can construct missing block data. `highPcode/get` selects full or simplified SSA. `decompiler/get` can report a queued document with no source. An empty pending document must never overwrite previously reviewed text as a completed file.
5. Prototype search returns at most 50 ranked function or function-type matches. For `function/prototype/set` validate the complete prototype, nonempty calling convention, referenced types, unique valid parameter names and stable IDs. Retain compatible ABI storage only across a matching calling convention, ordinal and type. An omitted function comment preserves the old one. An explicit empty string clears it. Missing storage cannot be inferred solely from a parameter's ordinal.
6. For source navigation, use a file ID and version to select physical text and its maps. `global/get` returns editable identity and owner paths. `symbol/references` distinguishes declaration and use sites, including the earliest confirmed local/parameter token. A global's type token is a type reference. Resolve by semantic ID even when several entities share a label.

### Listing rank, address lookup and data rendering

The listing is an ordered presentation of an image. **Position is a row rank**. It can change while the VA and instruction identity stay fixed. Section headers, function headers, decoded instructions, selected data roots and unknown gaps contribute differently. [SQLite rank maintenance](../runtime/storage/sqlite_projection_store.cppm) stores counts per 16 KiB scope and rolls them into blocks, superblocks, megablocks, gigablocks and a project total. A block groups 1,024 scopes. Maintain expanded, compact and candidate counts. Expanded gaps count uncovered bytes. Compact gaps count runs. Dirty scope records support bounded repair and backfill.

```mermaid
flowchart TD
    A["Address or row rank"] --> I["Select space, image and listing settings"]
    I --> R["Seek rank summaries and scope prefix"]
    R --> C["Decode only intersecting chunks"]
    C --> O["Apply active instruction edits"]
    O --> D["Merge headers, data roots and gaps"]
    D --> E["Batch owners, symbols, bookmarks and edges"]
    E --> P["Return versioned page"]
    P -. "same pin" .-> T["Resolve address back to row"]
```

To find a position, sum preceding rank buckets and count visible entries preceding the address within its scope. To find an address by position, descend through counts by subtracting complete preceding children. Seek the corresponding immutable records, apply overlays, reconstruct visible rows and expand enough adjacent scopes to fill the page. Preserve continuation coverage when a preceding instruction or datum extends into the first requested row. Avoid loading all instructions into RAM to build a second global address table.

| Request | Rendering or paging contract |
|---|---|
| `listing/info` | Return identity, bounds, row count, version, settings and segment catalog with section header positions and inclusive last rows. |
| `listing/range` | Start from the requested position and cap at 512 rows. Honor optional request token, debug session and p-code flag. Use set lookups for function ranges, symbols, selected data and bookmark markers. Keep a bounded synchronized p-code cache. |
| `listing/resolvePosition` and `listing/resolvePositions` | Resolve a point or up to 512 inputs. Preserve batch order and missing positions. Share rank and distinct-scope reads. |
| `listing/xrefs` | Seek the target index. Return typed incoming references with total, continuation offset and listing version. Cap a page to 64. |
| `listing/edges` | Restrict the flow indexes to visible endpoints. Bound the flow scan to 8,192 rows and the result to 512 edges. Data references alone must not become control-flow arrows. |
| `listing/settings/get` and `set` | Keep visibility, p-code limits and column widths. Unknown bytes default to visible. Position caches must account for settings that change ranks. |

For `listing/data/setType` resolve a concrete layout at a mapped, non-executable address. Check that its full range fits, derive alignment and read-only facts and commit the selected object. Display a selected root even without a known descriptor. In that case omit the type ID and report unknown kind and an undefined or string display name. A variable-size root can use its inclusive stored extent. A [dynamic type provider](../runtime/rpc/service/dynamic_data_type_listing.cppm) can compute named components from the bytes and address context. Check component spans before slicing.

For strings, prefer bounded byte decoding to the stored value, omitting a synthetic global label in the text. The byte preview can look ahead up to 16 bytes. A C string stops at the first zero and UTF-16LE at the first aligned zero code unit. A larger preview must not consume subsequent rows. Test a page beginning in the middle of an array, a string rooted at a region boundary and an instruction hidden by an override with visible bookmarks.

Bookmarks support create, update, get, delete and recent-first pages of 1–512 using the exclusive pair `lastModified, id`. A create validates the entry and address with color blue, green, yellow, red or purple and a comment. A breakpoint additionally has enablement, optional 1–128 character name and one-shot behavior. Listing breakpoints need synchronization with debugger addresses. Their lifecycle differs from the event-backed bookmarks.

### Search, type impact and reports

[Global search](../runtime/rpc/service/search.cppm) echoes the request ID. Bucket results by functions, globals, types, fields, strings, bookmarks, breakpoints and namespaces. With a specific type/function filter, subgroup further by category. Initial group size is five. A category continuation uses up to 30. Keep exact category counts and completeness distinct from the returned slice. Order by modification time descending then ID ascending. Namespace candidates use name then ID. A cursor needs an explicit page category. A new query resets cursors.

Split qualified names at the final `::`. Resolve **current** paths by namespace ID and consider both a matching leaf in the parent and entities under the named scope. A rename followed by reuse of the old path must not reroute historical members. For supported queries of at least three ASCII characters, seek FTS5 trigram candidates before detail joins. Short type-picker queries use name and namespace prefixes. Picker mode requires a nonempty type-only request, excludes fields and category paging and returns a single bounded page. `search/delete` handles removable bookmarks and breakpoints, including session watchpoints. Native analysis entities are rejected there.

For [type editing](../runtime/rpc/service/types.cppm), page `types/get` by stable ID with limit 1–64, default 64, or request up to 128 specific IDs without paging. Resolve one descriptor with `type/get`. `type/impact` walks reverse references with separate type and function cursors, default 200 and maximum 1,000 per kind, plus affected declaration files. Consider proposed field, target or prototype changes at the expected revision. A preview is a read.

- Creating a type establishes an identity, normalized name and layout. Updating reparses supplied fields over the existing value and validates layout when relevant fields change. An expected type revision guards the selected descriptor. File ownership changes go through `source/entity/location/set`. Header regeneration may finish later.
- Deletion checks for another referring type, disregarding the self-edge. On success it removes the type, invalidates dependent work and reconciles its declaration owner, including empty-file removal. **Compatibility caveat.** The client shape offers `dependencyPolicy = "replace-with-undefined"`. The actual `type_delete` handler checks up to two type owners, rejects another owner and does not implement such substitution. A port matching this revision must reject that case.
- `function/reports/generate` takes an explicit set of up to 64 IDs or an exclusive entry-address/function-ID cursor, default page 16 and maximum 64. Bound the worker fan-out to 16 and in-flight instruction allowance to 16,384. `types/reports/generate` pages the descriptor catalog up to 64. Advance using the catalog cursor even when some records do not yield a report. Escape embedded code fences in generated Markdown.

### History and live delivery

`events/list` pins a `snapshotSequence` and returns descending summaries. Continue with the same snapshot and exclusive `beforeSequence`. Page size is 1–100, default 50. Support a literal query up to 256 UTF-8 bytes, exact kind, source, target kind/ID, operation ID and a half-open millisecond interval. Sequences and timestamps use unsigned decimal strings. `events/facets` supplies available filters. `events/get` resolves the selected ID against its snapshot and loads the authoritative payload, bounded decoded fields, checksum and provenance. Interpret `payloadComplete` and the transfer encoding. Text fields use UTF-8, opaque bytes use Base64. A selected event outside the snapshot is stale.

The process also publishes five **live** notification families. `rpc/writeCompleted` carries the method and operation/trace IDs. A successful source-changing method then invokes the hook for `source/changed` with changed, removed and invalidated files and a source version. Publishing failure is logged without converting a successful write into a failed mutation. The remaining streams are `debug/event`, `analysis/progress` and `project/migrationProgress`.

```mermaid
sequenceDiagram
    participant C as HTTP client
    participant H as Instance ring
    participant S as Service
    C->>H: notifications/next without cursor
    H-->>C: Tail sequence
    C->>S: Edit
    S->>H: Append live notifications
    C->>H: Poll after previous sequence
    alt Retained
        H-->>C: Events and next sequence
    else Dropped or evicted
        H-->>C: Gap
        C->>S: Reread authoritative state
    end
```

Poll with `afterSequence`, `waitMs` from 0 to 500, and `limit` from 1 to 64. Defaults are zero wait and 64. The ring is local to one process, limited to 2,048 events and 8 MiB. A single event is capped at 512 KiB and a result at 1 MiB. Sequence gaps signal loss. Reset the subscription on instance changes. The durable history, debugger-session events and these notifications each have separate cursors.

### Automation surface

The [PowerShell wrapper](../runtime/rpc/rpc-agent.ps1) supports discovery, direct calls, UTF-8 files and Base64 parameters. Choose a live instance explicitly before writing. The [Python package](../runtime/rpc/python) is an async HTTP client using Python 3.12+, HTTPX and Pydantic. Its generated `client.rpc` layer maps to the method dictionary below. The resource layer exposes explicit synchronization such as pull and push, scoped project filesystem paths, exact lookup, source waits, structure grouping, tasks, debugging and tracing.

Standalone code can use `async with await ReCodeClient.discover() as client`. A hosted script can receive an already selected client through `async def main(client)`. Resolve ambiguous instances explicitly. Exact function and structure lookup pages substring matches and retains only exact qualified names. Refuse incomplete coverage and nonadvancing cursors. Do not silently overwrite dirty client state.

The HTTP transport issues increasing string IDs and checks ID and version on each reply. Default timeout is three seconds. A timed-out mutation may have committed. Re-read before retrying. One notification poller fans out to bounded 128-item subscriber queues. A gap raises `EventGapError` and transient read failures reconnect from the previous cursor. Close the last subscription to stop polling and close the client to release the transport.

## Debugger sessions and program observation

Three execution models share the same inspection vocabulary. DbgEng controls a Windows process. TTD reads a recorded timeline. The P-code VM runs a bounded local model initialized from a function snapshot. A debug session can exist without an analyzed project. Mapping a stop to recovered source, capturing a test, and starting a snapshot VM require the corresponding project information.

The [debugger contracts](../core/contracts/debugger.cppm) expose copied values across providers. The [registry](../runtime/rpc/debugger_sessions.cppm) owns the RPC session identity, lifetime, continuation, event queue, breakpoint owner sets, watchpoint labels and telemetry context. Process and thread identifiers are strings. Keep the client session ID opaque even when the engine has a numeric ID. Two launches of the same file have independent lifetimes, selected threads and breakpoint tables.

```mermaid
flowchart TD
    Client["Editor or automation"] --> Registry["Backend session registry"]
    Registry -->|Native launch or attach| Proxy["One private worker per session"]
    Proxy --> Engine["DbgEng engine thread"]
    Engine --> Process["Windows process"]
    Registry -->|Open trace| Replay["Replay engine and cursor"]
    Replay --> Run["Finalized .run file"]
    Registry -->|Adopt VM| Virtual["P-code live adapter"]
    Virtual --> VM["Guest memory and thread cursors"]
    Engine -->|Copied events| Proxy
    Proxy -->|Framed notifications| Registry
    Registry -->|Session events| Client
```

| Contract | Required state and operations |
|---|---|
| `IBaseDebugSession` | Identity, lifecycle, current and available processes and threads, selection, registers and raw bytes, instruction pointer, memory reads and regions, stack, modules, symbol resolution, polling and an optional push sink. Inspect optional VM stepping and snapshot execution facets separately. |
| `ILiveDebugSession` | Launch or attach, continue, pause, step into/over/out, source stepping, PDB source and frame operations, detach or terminate, writes, code and data breakpoints, runtime library loading. Providers can reject unsupported native operations. |
| `IReplayDebugSession` | Open/close a trace, report trace information, seek, move forward/backward, step over/out, continue to enabled addresses and search for memory access. The cursor moves while recorded data remains immutable. |
| `IDebugSnapshotExecutionControl` | Hold a lease, start an activation, advance to selected boundaries, step over a call and confirm frame completion. A plain memory reader cannot provide this guarantee. |

At the debugger RPC boundary, parse an address as one to sixteen hexadecimal digits, optionally prefixed with `ram:` and then `0x`. Return read data as `0x` followed by lowercase hexadecimal byte pairs. Stack requests default to 64 frames and allow up to 1,024. A register has a name, width in bits, role flags and a byte order attached to its value. Convert to an unsigned scalar only for little-endian values of one to eight bytes. Keep vector data intact. Memory regions carry start, size and read/write/execute flags. A read includes requested size, transferred size and returned bytes, with `complete` determined by equality of sizes. A partial memory view can be displayed. A recorder must reject a short read. Each stack frame contains a zero-based level, instruction, optional stack and frame pointers, function, module and optional native source coordinates.

### Live isolation and stop protocol

The backend checks the live factory and the adjacent `recode-debugger-worker.exe` before reporting availability. It retains at most 128 sessions and advertises a 1 MiB memory read limit. The process picker bounds enumeration at 16,384. A launch accepts UTF-8 program, working directory, arguments and environment overrides with inheritance enabled by default. The arrays/maps allow up to 4,096 entries with a 32,768-byte bound on each string. Attach uses a decimal process ID. The first-chance exception policy defaults to stop. The native operation timeout defaults to 30,000 ms and accepts 1 through 300,000 ms.

1. Allocate a parent record and start a [private worker](../runtime/rpc/debugger_worker.cppm) without a public endpoint. Use JSON-RPC over `Content-Length` framed pipes, a serialized writer, monotonically allocated `worker-N` request IDs and an independent reader matching replies to pending promises. Bound headers around 8 KiB and bodies at 64 MiB. Translate parent and worker session IDs on requests, responses and notifications. The parent ordinarily allows the configured engine timeout plus five seconds. Propagate typed worker errors and fail outstanding calls on transport loss.
2. In the worker, [the native adapter](../services/debugger/win_dbg_eng/win_dbg_eng.cppm) serializes DbgEng commands on its engine thread. Retain client, control, registers, data spaces, symbols and system objects there. Use wide process creation with the requested environment and working directory. Route launched stdin to NUL and independently decode stdout and stderr into ordered `processOutput` events with stream and text. Keep that text out of telemetry.
3. Model creation, launching or attaching, running, stopped, exiting, exited, detached and failure distinctly. An execution request sets an expected reason and a wait generation before publishing running state. Translate native callbacks to copied events. Defer stop completion until the engine returns from `WaitForEvent`. A pause, timeout or shutdown must interrupt a blocked native wait. The helper retries the interrupt only while the same generation is active. This handles a pause arriving immediately before the engine begins waiting.
4. Return `running: true` promptly for an accepted `debug/session/continue`. An atomic per-session guard rejects a concurrent continuation. The eventual `operationCompleted` event contains the stop or error, including a diagnostic code on failure. A pause waits for the resulting stop. Release the active guard and route events only to that session. Closing without an action detaches an attached process, terminates a launched target or closes the trace. Shutdown clears publishers, completes outstanding work and joins waiters.

```mermaid
sequenceDiagram
    participant C as Client
    participant B as Backend
    participant W as Private worker
    participant E as DbgEng
    C->>B: Continue session A
    B->>W: Forward with private identity
    W-->>B: Accepted
    B-->>C: Running
    W->>E: Resume and wait
    opt User requests pause
        C->>B: Pause session A
        B->>W: Interrupt active wait
        W->>E: Interrupt for this generation
    end
    E-->>W: Callback data and wait completion
    W-->>B: Stop event and continuation result
    B-->>C: Session A events
```

The event vocabulary includes process creation, output and exit, thread creation and exit, module load/unload, breakpoint and watchpoint hits, exceptions and execution stops. Preserve event order and distinguish an engine stop from completion of an asynchronous RPC operation. Stop reasons may identify the affected thread, breakpoint, watchpoint or exception. A bounded queue retains 1,024 events, evicting older entries. `debug/session/events` consumes up to 256 by default and 1,024 at most. Treat this stream as a view of recent activity. Read current state after a gap. The stdio notification method is `debug/event`.

### Breakpoints, stepping and source identity

A session maps `groupId → set of addresses`, `address → set of owners` and `breakpointId → record`. Replace one complete group with exactly one of `addresses` or `breakpoints` containing address and optional `oneShot`. Cap the list at 4,096. Deduplicate addresses before mutation and reject inconsistent duplicate settings. Reuse an existing engine breakpoint at a shared address. A sole owner can change the one-shot flag. An existing `listing:` owner may change it even when other groups share the same address. Other conflicts fail. On replacement failures attempt to restore displaced breakpoints. Retain failed removals for retry. Removing the last owner removes the underlying entry. A one-shot hit retires the address from every group. A logical replay breakpoint must use a nonzero RAM address.

Live data watchpoints are distinct objects with an ID, address, size, access mode, optional display name, enabled state and hit count. The RPC accepts 1–8 bytes, defaulting to one byte and write access. DbgEng supports read, write and read/write subject to native limitations. It rejects execute-only data watchpoints. Use a code breakpoint for that case.

| Operation | Stopping rule |
|---|---|
| Native instruction step | Into and over select native execution modes. Out asks for two frames and sets a temporary one-shot breakpoint on the caller instruction. No caller yields an unsupported result. Preserve real breakpoints, exceptions, pauses and exits as such. |
| Native source step | `sourceLevel: true` with into or over asks DbgEng to use PDB lines. The [symbol adapter](../services/debugger/win_dbg_eng/pdb_symbols.cppm) also resolves a path and one-based line, optionally restricted by module base, to all matching runtime instructions. An empty list allows a pending breakpoint. Sample locals, arguments, children or an expression in a specified thread and frame. Never retain a native symbol-group handle in the client. |
| Recovered line step | `debug/session/stepLine` takes 1–65,536 runtime VA strings for the current generated line and an instruction bound of 1–256, default 32. Reject overlapping line batches. If the initial IP is already outside the set, return zero steps and `lineChanged=true`. Otherwise step over, increment the count, stop immediately on any non-step reason, or re-read the IP and stop when it leaves the set. Suppress intermediate step-complete notifications. A loop within the set can exhaust the batch with `lineChanged=false`. |
| VM step | The optional VM control accepts `operation`, `instruction` or `sourceLine`. Explicit granularity removes ambiguity. In this revision an unqualified live VM `into` calls operation stepping, while `over` and `out` request instruction stepping. Native live sessions reject explicit VM granularity. |

To map a live stop, establish that the normalized loaded module path belongs to the analyzed image. A basename-only main executable can be qualified by the process image path when the two agree. Require `runtimeIP >= moduleBase` and `runtimeIP - moduleBase < moduleSize`. The preferred address is `preferredImageBase + (runtimeIP - moduleBase)`, with checked arithmetic. For example, runtime IP `0x7ff600001230` in a module loaded at `0x7ff600000000` corresponds to `0x140001230` at preferred base `0x140000000`. Look up the exact preferred instruction in the generated source map. Its line is zero-based. The listing's first row can have a different address from the PE preferred base. Leave mismatched modules unmapped.

### Time Travel Debugging replay

The [Windows replay adapter](../services/debugger/win_ttd/win_ttd.cppm) uses the optional Microsoft TimeTravelDebugging APIs 0.9.5 and replay DLLs. Builds without the provider expose an unsupported diagnostic. Opening a finalized trace creates an engine and a cursor at the first position. Release the cursor before its engine. Serialize access to mutable cursor state. A trace reports first/last positions, process ID, PEB, thread, module, exception and keyframe counts. Represent a position as an ordered pair of unsigned 64-bit `sequence` and `steps`, both transported as decimal strings. Validate seeks against the trace lifetime. A move returns previous and current positions, reason, steps executed and instructions executed.

Directional step accepts 1–1,000,000 steps. For directional continue install temporary execute watches for enabled logical breakpoints on a private cursor. Advance past a repeated hit at the starting position to avoid reporting it forever. Move the session cursor to the resulting breakpoint, exception or boundary and account for any logical hit. A one-off trace watch searches forward or backward for execute/read/write/readWrite over a nonzero RAM address range of 1 byte through 1 MiB. Neither operation changes the recorded process.

Step Over and Out use selected-thread call/return callbacks and a private cursor with a search ceiling of 1,000,000 replay steps. Ignore other threads when counting call depth. Over completes after the first selected-thread non-call instruction or after the dynamic call that began at the starting point returns. Track nested calls until the original depth unwinds. Out waits for the current activation's return, skipping nested calls, and checks the resulting PC. Report a trace stop or a search-limit error if the activation cannot finish. Recursion can reuse a return PC, so address equality alone would finish too early.

For display, walk the stack through DbgHelp using cursor registers and trace-backed memory reads. If the walk yields only the current frame, scan up to 64 KiB of stack for candidate return addresses inside loaded modules and require a recorded CALL ending at each candidate. This heuristic can miss tail calls and distant saved PCs. Stepping does not rely on it. Verify mutual recursion, repeated PCs, trace boundaries and concurrent threads with the [replay integration fixture](../services/debugger/win_ttd/tests/replay_contract_tests.cppm). The [live contract tests](../services/debugger/win_dbg_eng/tests/debugger_contract_tests.cppm) exercise real process stops, output capture and a noinline caller/callee pair.

## Trace recording and comparative execution statistics

### Recording an observed execution

Recording has its own [coordinator](../runtime/rpc/trace_recording.cppm) and [provider contract](../core/contracts/trace_recorder.cppm). One active recording can coexist with separate replay and debugging sessions. Request provider health and capabilities before building a form. A capability describes native, emulated or unsupported behavior and an input such as a toggle, number, choice, path or token list. Health distinguishes ready, missing, elevation needed, invalid configuration and unsupported environments.

```mermaid
stateDiagram-v2
    [*] --> Idle
    Idle --> Preparing: Accepted start
    Preparing --> Launching: Executable
    Preparing --> Attaching: Process ID
    Launching --> Initializing
    Attaching --> Initializing
    Initializing --> Recording: Provider ready
    Recording --> Stopping: Stop or deadline
    Recording --> Finalizing: Provider finishes
    Stopping --> Finalizing
    Initializing --> Finalizing: Provider error
    Finalizing --> Completed
    Finalizing --> Failed
    Finalizing --> Cancelled
```

The diagram shows the common paths. Stop can also arrive during startup. With the `traceRecorder/` prefix, `providers`, `targets` and `processes` populate choices. Both `validate` and `start` accept a `request` containing the following data.

| Field | Meaning and validation |
|---|---|
| `target` | `kind=launch` uses an existing executable, arguments, optional working directory, inheritance and environment overrides. `kind=attach` uses a positive 32-bit integer process ID. |
| `outputDirectory`, `traceName`, `namingStrategy` | Require an accessible directory and a simple name of at most 120 bytes. Reject separators, reserved characters and device names, control bytes, trailing space/dot and traversal components. Reserve availability of the primary file and its diagnostic companion. `explicit` fails on collision. `numeric` begins at suffix `_001`. `timestamp` uses UTC with a numeric fallback. |
| `retentionMode`, `maximumFileSizeBytes`, `maximumDurationMs` | Choose `full` or `rolling`. TTD sizes must be whole MiB, at least one. Rolling requires a size up to 32,768 MiB. A positive duration activates backend timing, zero at the RPC boundary omits the timer. |
| `recordChildren`, `moduleFilters`, `keepDiagnosticLog`, `providerConfiguration` | Children produce separate traces. Filters must be nonempty single-line names. Default to removing the primary diagnostic log after exit. Windows accepts `executablePath`, `replayCpuSupport` and `numVCpu`. |

Validation selects a candidate output without starting capture. Serialize starts, check for an active session, validate again, initialize the status and hand recording off to a worker. The [Windows recorder](../services/debugger/win_ttd/recorder/win_ttd.cppm) resolves a configured executable, then the legacy `TTD_EXE` override or `TTD.exe` on PATH. A bad explicit override is an error. The recorder executable is separate from the Replay SDK.

Use a quoted UTF-16 argument vector beginning with `-noUI -out <file.run>`, then optional `-ring`, `-maxFile` in MiB, `-children`, repeated `-module`, CPU options, and `-onInitCompleteEvent` with a unique event name. Finish with `-attach <pid>` or `-launch <exe> <args...>`. Start noninteractively with bounded output capture. Do not auto-accept the external license. Check the initialization signal, process exit and the 30-second initialization deadline.

The coordinator starts its duration clock on the recording event and checks elapsed time and file size at approximately 250 ms intervals. `status` samples a named or current session. `stop` requires a matching ID, preserves the first completion reason, coalesces repeated requests and can retry a rejected provider stop. TTD stop targets the process by PID and allows ten seconds for the stop command. It leaves the target alive and may leave recorder components loaded. Join the worker before shutdown. Report completion, cancellation or failure, reason, elapsed time, file size, child paths and bounded diagnostics. Treat a missing primary trace as failure even after recorder exit.

### Counting function and block entries

`traceAnalysis/collect` takes a finalized project-owned `.run` within `recode/traces` plus `granularity` equal to `function` or `bb`. Require an analyzed project, image SHA-256 and preferred base. `traceAnalysis/executePlan` runs independently on a `.trace-ast.json` path. [The RPC task queue](../runtime/rpc/service/trace_analysis_rpc.cppm) serializes work on one worker, limits pending work to 16 and retains 256 task records. Query `traceAnalysis/task` by ID for queued, running, completed, failed or cancelled state, output path and entry count or a diagnostic. Project closure cancels associated collections. Shutdown cancels both kinds. Statistics files do not change the project projection.

```mermaid
flowchart TD
    Model["Pinned project query"] --> Catalog["Executable ranges and sorted entry RVAs"]
    Trace["TTD trace"] --> Provider["Resolve image and scan execution ranges"]
    Catalog --> Provider
    Provider -->|Bounded VA batches| Count["Count exact matches"]
    Catalog --> Count
    Count --> Functions["Function rows"]
    Count --> Blocks["Leader rows"]
    Functions --> Sets["Versioned statistics files"]
    Blocks --> Sets
    Sets --> Algebra["Set expression evaluator"]
    Algebra --> Result["Published result file"]
```

1. [Page regions and functions](../services/trace_analysis/trace_analysis_service.cppm) through a stable query. Check family, offset, totals and progress, and cancellation between pages. Convert executable RAM ranges to checked half-open RVA intervals. Skip external functions and entries outside executable RAM. For each block use the first instruction start, falling back to its first range start only if the instruction list is empty.
2. The [TTD analysis provider](../services/debugger/win_ttd/trace_analysis_provider.cppm) checks modules at the first replay position. Prefer a normalized exact path and accept a unique filename fallback. Ambiguous bases or a missing image fail. Reuse this open replay engine for the scan. This fallback is specific to offline statistics. The SHA-256 in the output identifies the project image supplied to analysis.
3. Sort and deduplicate each entry catalog, reject out-of-range requested entries and allocate one zeroed 64-bit counter per address in each catalog. Free the input vectors. Build a compact index of populated 4 KiB runtime pages only if it fits 32 MiB. Otherwise binary-search each complete sorted catalog. Stream execution addresses using bounded batches, normally 16,384 addresses or 128 KiB per producer. The TTD provider installs execution watches over the requested intervals, buffers addresses separately per callback worker, observes continuity breaks and flushes remaining batches at the end. Concurrent callbacks increment matching counters using relaxed atomic operations. Reject overflow of either the aggregate event count or a per-address count. Empty target catalogs bypass replay. Discard zero-count rows after scanning.
4. Count visits to the exact instruction regardless of how control arrived. For entries `[16]`, leaders `[16,24]` and executed RVAs `[16,20,24,24,16]`, the function rows are `[[16,2]]` and block rows are `[[16,2],[24,2]]`. The same address legitimately occurs in both collections. Retained state scales with catalog and index size, independent of the number of executed instructions.

[The streaming codec](../services/trace_analysis/trace_analysis_json.cppm) reads in 64 KiB blocks. Encode unsigned decimal integer pairs with strictly increasing unique RVAs and positive counts. A complete document has shape `{"v":1,"i":"<64 lowercase hex digits>","f":[[16,2]],"b":[[16,2],[24,2]]}`. Collection publishes the requested subset as `{"v":1,"i":"<64 lowercase hex digits>","r":[[16,2]]}` next to the trace in `stats-<granularity>-<trace-stem>.json`. Preserve full integer precision in ports with floating-point JSON defaults.

### Comparing runs

[The plan interpreter](../services/trace_analysis/trace_analysis_operations.cppm) evaluates an expression over standalone sets. The following plan keeps blocks specific to the action, excluding any block also visited in a baseline run.

```json
{
  "v": 1,
  "expr": {
    "op": "diff",
    "args": [
      {"file": "stats-bb-action.json"},
      {"op": "union", "files": {"dir": "baseline", "pattern": "stats-bb-*.json"}}
    ]
  },
  "out": "action-only.json"
}
```

Resolve paths against the plan directory. A group takes either a directory with a relative pattern (default `*.json`) and optional recursion, or a glob supporting `**`. Skip symlinks in group traversal, sort results deterministically, fail empty expansions and limit groups to 100,000 matches. Cap plan bytes at 1 MiB, paths at 32 KiB, expression depth at 128 and nodes at 10,000. A bare group reduces by union. `diff` takes two arguments, `intersect` at least two, and the parser permits any nonempty `union` argument list. Intersection and union also reduce groups. All sets require matching image identities. Granularity is absent from the row contract, so mixed comparisons are possible.

Merge two sorted lists with advancing cursors in linear time. For `A=[[16,2],[24,7]]` and `B=[[16,9],[32,1]]`, difference gives `[[24,7]]`, intersection gives `[[16,2]]`, and union gives `[[16,9],[24,7],[32,1]]`. Difference and intersection preserve left counts. Union takes the maximum. Write and flush a sibling temporary file, then rename to `out` or `stats-result-<plan-stem>.json`. If replacement by rename fails on Windows, preserve a restorable sibling during the swap.

## Turning a trace into a function test

A function test captures one observed activation as normalized inputs, an ordered sequence of child-call observations and expected outputs. Keep three artifacts distinct. A `.run` file contains a machine timeline. A recording schema specifies what to read and at which boundaries. A portable function snapshot contains the resulting invocation. Multiple snapshots can share a schema. Both the isolated native test runtime and the P-code VM can consume snapshots, with different checks.

```mermaid
flowchart TD
    Function["Function ID and prototype"] --> Prepare["Prepare ABI and High P-code routes"]
    Evidence["Durable graph and callee evidence"] --> Prepare
    Prepare --> Recipe["Validated recording schema"]
    Custom["User-selected schema file"] --> Recipe
    Recipe --> Record["Acquire activation lease and record"]
    Replay["TTD cursor"] --> Record
    Record --> Snapshot["Invocation JSON with schema link"]
    Snapshot --> VM["Run original Low P-code"]
    Snapshot --> Native["Test editable implementation"]
```

### Request, target selection and replay ownership

[Snapshot RPC](../runtime/rpc/service/trace_test_snapshot_rpc.cppm) validates a project trace and accepts `traceTestSnapshot/create` with exactly one `functionId` or a nonempty array of unique `functionIds`. The optional per-target `limit` ranges from 0 to 100,000. Zero or omission uses the 100,000 ceiling. A single ID can specify `schemaFile`, a direct-child JSON filename of at most 255 bytes inside `build/tests/snapshots/schemas`. Reject separators, colons, symlinks, escapes, mismatched ownership and custom files above 4 MiB.

Resolve the generated definition's owning file by entity kind, ID and role, falling back to the function path convention. Use its parent for `build/tests/snapshots`. There are two significant implementation details for a port.

- Explicit `create` passes permission to create missing test directories for both forms of selection. `createAll` walks the available function collection and skips targets without a test folder. This check concerns directory existence. A separate command generates the test adapter source.
- One request shares a PE/PDB catalog and lazily opens one replay engine. Before each subsequent prepared target, seek back to the first position and reselect the current or first active thread. Each target therefore has its own forward scan. A batch can therefore cost nearly one full replay per target.

Pin the project query while reading types and preparing evidence. Release that read transaction before a potentially long replay. A matching sibling PDB can supplement ABI types or recover omitted returns locally. A missing durable target artifact initiates asynchronous decompilation. Missing required direct-callee graphs can be queued together and reported for retry. Direct P-code target lookup is bounded to 4,096 distinct entries with batches of 64.

Resolve the static entry RVA against the loaded trace image. Handle an imported image's staging name by binding matching selectors to the module proven to contain the resolved entry. If already at the entry, use it. Otherwise continue to an execution hit and select a thread actually stopped there. Save the invocation position. Automatic capture can discover same-image functions passed in typed callback arguments. If re-preparation identifies additional mock sites, rewind to that position, reselect the thread and record again. Each target reports `created`, `no_invocations`, `unsupported` or `failed`, with counts, filenames and diagnostics. A failure can stop that target after earlier snapshots were already published. Inspect each target even on RPC success.

### Recording schema and derivation from High P-code

The [version-one schema](../services/test_snapshots/schemas/recording-schema.schema.json) uses `format="recode.snapshot_recording_schema"`. A selector contains `module` and exactly one of `symbol` or unsigned `relativeAddress`. The latter is a module-relative byte offset. Match the module and check the offset against its size before adding the loaded base. Keep the resulting process address inside the capture.

| Member | Data and invariants |
|---|---|
| `target`, `callees[]` | Each has a stable `key`, selector `identity`, `enterSchemaId` and `leaveSchemaId`. Target phases are `target_enter` and `target_leave`. Callee phases are `before_call` and `after_call`. |
| `abi`, `limits` | Architecture, pointer bytes, byte order, calling convention and stack pointer register. Automatic defaults are 20 array elements, 1 MiB of memory reads, 256 objects, 4,096 calls and 64 path steps. Require positive limits. |
| `schemas[]` | Each schema has a unique ID, fingerprint, phase, objects, bindings and cells. Every referenced schema must exist with the correct phase. |
| `bindings[]` | Each binding supplies ID, role, optional argument index, type ID, width, encoding and exactly one location. A register location gives register and byte offset. A stack location gives signed displacement from the current stack pointer. Width is 1–64 bytes with pointer-size checks. |
| `objects[]` | ID, base expression, extent, alignment and null policy. A base starts at a register, module symbol/RVA or already bound schema/object pair. Apply signed `add_offset` and `dereference_pointer` steps in order. Extent is fixed bytes, count binding times stride or a configured window with a maximum element count. Alignment is zero or a power of two. A null base with positive extent raises an error or marks the object absent according to `onNull`. |
| `cells[]` | ID, object ID, offset, element width, stride, repetition, encoding, read/write flags. A repetition uses a fixed count, a named count binding or a bounded configured count. Require nonzero width, stride at least width, valid object and count references, at least one access permission and a complete in-range last element. Data and code pointer cells use the ABI pointer width. |
| `callSites[]`, `returnSites[]` | Each call specifies ID, instruction selector, exact continuation selector, mode `mock` or `passthrough`, callee key and optional `postCallSchemaId`. A mock needs a known callee. Supply at least one return selector. |

[Automatic preparation](../services/test_snapshots/high_pcode_schema.cppm) requires a completed decompilation with operation and varnode provenance. The portable ABI allows 4- or 8-byte pointers and known byte order. Automatic preparation currently implements little-endian 64-bit Windows argument placement. Allocate positions zero through three in RCX, RDX, R8, R9 or XMM0–XMM3 according to the argument at that position. Integer and floating arguments share the ordinal sequence. For ordinal `i >= 4`, the stack displacement is `0x28 + 8*(i-4)` at target entry and `0x20 + 8*(i-4)` immediately before a child CALL. The difference is the saved return address. Use the appropriate scalar return register for results.

1. Iterate operations and capture both explicit LOAD/STORE routes and direct RAM varnodes representing promoted global reads or writes. Resolve a memory address recursively by SSA identity with a cycle guard. Input zero of LOAD/STORE selects the space and input one supplies the address. Recognize constants in mapped globals, stack offsets relative to the entry stack pointer, parameter registers and supported preserved registers.
2. Propagate compatible copies, casts and pointer arithmetic. Accumulate constant displacements with overflow checks. A nested pointer load commits any pending displacement and adds a dereference step. A scaled index carries stride and, where available, a count parameter. Merge matching routes through a phi. Two incompatible roots cannot be collapsed into a single route. A fallback may identify one unambiguous pointer parameter. Otherwise report unsupported provenance.
3. Group accesses by route, covering the observed field offsets and widths. Use a count binding when dynamic accesses agree on the bound and stride. Otherwise capture the bounded window. Include supported callee global accesses. Widen target write permissions across calls and across an object containing a writable field to accommodate aliases and promoted writes. The recorder still emits only changes. Leave views refer to saved entry objects so clobbered argument registers cannot redirect them.
4. Sort calls and returns by instruction address and operation sequence, deduplicating instruction addresses. Require an in-image return and a checked continuation computed from original instruction length. A call key uses `call.` followed by the decimal byte displacement from function entry. Match known direct, import or supported indirect targets. Reuse one callee schema pair across repeated sites. Unknown calls normally pass through. A pointer first available as a call result gets a supplemental after-call schema with bounded access.

### Recording one activation

```mermaid
sequenceDiagram
    participant R as Recorder
    participant D as Execution provider
    participant M as Bound memory
    R->>D: Lease thread and pin target activation
    R->>M: Resolve ENTER roots and read BASE
    loop Declared mock calls
        R->>D: Continue to call instruction
        R->>M: Read caller delta and callee ENTER
        R->>D: Step over this activation
        D-->>R: Exact continuation and new token
        R->>M: Read callee LEAVE and caller effect
        R->>M: Activate any call-result objects
    end
    R->>D: Reach target return
    R->>M: Read final delta and target LEAVE
    R->>D: Verify frame completion
    D-->>R: Frame complete
```

[The recorder](../services/test_snapshots/snapshot_recorder.cppm) consumes the prepared request through the optional execution facet. Its lease protects the entire cursor/read sequence. Each stop token carries session identity, epoch, thread and activation identity. Reject stale tokens, an unexpected owner, incorrect boundary or incomplete read. TTD saves entry RSP and the nonzero eight-byte return address at that slot. Search supplied CALL/RET addresses for up to 100,000 boundary attempts. A RET at the right PC with the wrong RSP belongs to another activation. Normal completion requires the saved return PC and `RSP = entryRSP + 8`. A tail jump misclassified as a call or return can follow the reused frame to confirmed completion. A failed continuation check alone cannot certify a tail return.

[Binding and capture](../services/test_snapshots/state_capture.cppm) read raw bindings before evaluating count-dependent objects. Pin each root and extent once for its lifetime. A configured window uses the smaller of the configured default and the declared maximum. A count binding above its declared maximum is an error. A later bound view with no additional steps inherits the source size. Cache exact reads within a boundary and clear the cache on movement. Track total transferred bytes. Represent overlapping views of the same allocation by a canonical object and offsets. A callee may reveal a longer suffix or a prefix preceding the old canonical origin. Extend the allocation, shift prior aliases and rebase already captured references before computing changes.

Normalize a declared null pointer as `null_reference`, a data pointer as `object_reference` with object ID and offset, and a code pointer as `function_reference` with a key such as `fixture.exe!0x800` or `library.dll!Export`. Allow a one-past data pointer as a value. Reject typed references outside the declared objects or modules. An uncertain `address_or_bytes` binding can recognize a known nonzero object pointer and otherwise retain the raw bytes. Explicit byte values use lowercase pairs in target byte order without a hexadecimal prefix.

[Delta calculation](../services/test_snapshots/state_delta.cppm) requires stable cell identities, layout, counts, access flags and encodings across observations. Compare each element and reject changes to read-only cells. Sort patches by cell ID and element index. For each mock, `callerDelta` spans the last saved caller state to pre-CALL, while `effect` spans the call itself. A passthrough validates observed changes without consuming a mock ordinal. Its changes can be included in the next caller or final delta. For supported call-result captures, allocate per-occurrence cell identities and retain their first visible values in `postCalls`. Extend the layout and subsequent comparisons. At the target return, capture `finalDelta` and `leave`, then require confirmed completion.

### Portable records and a worked oracle

The [record format](../services/test_snapshots/schemas/function-snapshot.schema.json) has `format="recode.schema_function_snapshot"`, `version=1`, `targetKey`, `schemaId`, `schemaFingerprint`, ABI, assurance, arguments, layout, base, calls, postCalls, finalDelta, leave and `completion="normal_return"`. Assurance distinguishes declared coverage from a bounded window and isolated execution from unchecked shared state. Layout lists objects, aliases, cell descriptors and target cell IDs. A named value has ID, type ID and a tagged value. A boundary state contains bindings, cell values and writable cell IDs. Each call has a contiguous zero-based ordinal, site and callee keys, caller delta, callee enter/leave states and effect. A delta contains `byteChanges` and `referenceChanges`. A byte change uses the packed cell offset `index * elementWidth`. Recover the physical element address using the cell stride. A reference change uses an element index and a normalized value.

The [callee-effect fixture](../services/test_snapshots/tests/unit/snapshots/callee_effect.json) captures an eight-byte object with two little-endian 32-bit fields. All three views alias the same object.

| Boundary | Value at +0 | Audit at +4 | Required evidence |
|---|---:|---:|---|
| Target entry | 10 | 0 | Base encodes `0a000000` and `00000000`. |
| Before child call | 11 | 0 | Caller changed value. Child receives the same pointer and delta 5. |
| After child call | 16 | 0 | Child wrote 16 and returned 32. Record the effect separately from caller work. |
| Target return | 16 | 17 | Final delta changes audit to `11000000`. Target returns 33, encoded `21000000`. |

The [serializer](../services/test_snapshots/snapshot_json.cppm) validates relational invariants in addition to structural schema checks. Persist a relative `schemaPath` of `schemas/<file>`. Automatic schema filenames use `recording-schema-<16 lowercase hex digits>.schema.json` from FNV-1a over the serialized schema bytes, including indentation and trailing newline. For each byte XOR the unsigned byte into a 64-bit accumulator initially 14695981039346656037 and multiply by 1099511628211 modulo 2^64. Reuse the name only for identical bytes. The invocation's `schemaFingerprint` uses a separate FNV-1a calculation. Mix the bytes of each component followed by byte 255, including the last component. Use decimal numbers and selectors spelled `module!rva:number` or `module!symbol:name`. Emit 16 lowercase hexadecimal digits. The component order matters.

1. Mix target key, target selector, architecture, calling convention, pointer bytes, byte-order code (little 1, big 2), coverage code (declared 0, bounded 1), concurrency code (isolated 0, unchecked 1) and default array count individually.
2. Sort schema pairs by ID and fingerprint. Mix each as `id:fingerprint`.
3. Sort and mix the strings `siteKey:calleeKey:mode:instructionSelector:continuationSelector:postCallSchemaId`, where mock is 0 and passthrough is 1. Preserve the trailing separator for an absent post-call ID.
4. Sort and mix `calleeKey:selector:enterSchemaId:leaveSchemaId` strings, then sort and mix return selectors. The digest depends on the supplied schema fingerprints. It cannot replace checking actual schema contents.

For a portable fingerprint check, split the following line on spaces. Feed each component followed by one byte of value 255. The expected fingerprint is `3826a96f3b17b344`.

```text
fixture_add_i32 fixture.exe!symbol:fixture_add_i32 x86_64 windows_x64 8 1 0 0 8 target.enter:fixture-schema-v1 target.leave:fixture-schema-v1 fixture.exe!symbol:target.ret
```

Name an invocation `snapshot-<sanitized operation>-<six-digit ordinal>.json` beginning at one. Bound the operation portion to 64 bytes and add an eight-digit collision suffix if necessary. Write complete temporary files and publish the schema before its referencing invocation. This order can leave an unused schema if the second rename fails. These are filesystem artifacts, separate from project event history.

## Executing Low P-code in a bounded virtual machine

The [translation engine module](../services/translation_engine/native/native_translation.cppm) is a private metadata boundary. `NativeTranslationEngine` aliases the canonical `ArchitectureDescription`. Actual decode and decompilation remain with their owning services. The [VM contract](../core/contracts/virtual_machine.cppm) defines the executable model independently of the debugger, RPC and snapshot formats. The emulator uses imported decompiler scalar operation behaviors with its own concrete storage, control flow, hooks and observation rules.

### Program and storage

[The program adapter](../services/pcode_emulator/pcode_machine.cppm) converts decoded instructions in input order to groups carrying an original RAM address, machine bytes, mnemonic or assembly, optional source location and ordered operations. An optional location list must match instruction count. Require a nonempty program, unique instruction addresses and at least one operation per group. Preserve the numeric opcode as decimal text. Map each nonzero-width storage operand as follows.

| Original space | VM representation |
|---|---|
| `const` or `constant` | Encode the offset little-endian into exactly the specified width, up to eight bytes. |
| `register` | Byte range in a thread's register bank. A read selects the smallest register fully containing the range. Write to every register containing the complete range. |
| `unique`, `temp`, `temporary` | Temporary keyed by process, thread, space, offset and width. An absent temporary reads as zero. |
| Other space | Addressed memory. A direct control-flow target uses the location itself. An indirect target reads the stored value. |

For LOAD/STORE, carry the decoded memory space on the operation and drop the leading space selector from the VM input list. LOAD reads output-width bytes through its single pointer operand. STORE takes a pointer followed by the value bytes. This differs from the unadapted High P-code schema analysis convention.

[Session creation](../services/pcode_emulator/pcode_session.cppm) validates process IDs and per-process thread IDs for uniqueness and requires at least one process and a thread in each. Select the first process and its first thread. A process owns ordered mappings with start, byte array, initialized mask, permissions and name. Reject overflow and mismatched masks. An omitted mask indicates initialized bytes. Resolve the first matching mapping per byte so specific overlays take precedence. An unmapped or uninitialized byte reads as zero with an execution warning. An unreadable mapping fails. Validate an entire write before modifying bytes, then mark them initialized. Each thread has registers, stack metadata, explicit call frames and a cursor consisting of group index, operation index and completion flag.

### Execution loop and limitations

```mermaid
flowchart TD
    Start["Select process and thread"] --> Check{"Stop requested or budget spent?"}
    Check -->|Yes| Stop["Return stop or diagnostic"]
    Check -->|No| Break{"Instruction breakpoint?"}
    Break -->|Yes| Stop
    Break -->|No| Op["Execute one operation"]
    Op -->|Transfer| Target["Select group or hook continuation"]
    Op -->|Sequential| Next["Advance operation then group"]
    Op -->|Failure| Stop
    Target --> Boundary{"Watch hit, complete or step boundary?"}
    Next --> Boundary
    Boundary -->|Yes| Stop
    Boundary -->|No| Check
```

- Default limits are 10 million operations per run, call depth 4,096, 256 MiB of mapped data and 4,096 diagnostics. Observe termination, cancellation and pause between operations. Deliver operation, memory, branch, call-hook, completion and warning events. An observer exception is isolated from execution. A failed hook produces an execution error.
- Ordinary scalar operations require a result and one or two supported inputs. Evaluate with explicit input/output widths and truncate to output width. Require equal binary input widths except for the independent byte offset of SUBPIECE. PTRADD computes `base + index * scale`. The evaluator is limited to 64-bit scalars. Floating-point, unsupported user operations and special operations including MULTIEQUAL, INDIRECT, CAST, INSERT, ZPULL, SPULL, SEGMENTOP, CPOOLREF and NEW cannot be assumed executable.
- BRANCH and BRANCHIND select a group at the target address. CBRANCH transfers only on a nonzero condition. A transfer to the exact last group end completes the program. Other out-of-program branches fail. CALL/CALLIND resolve the destination and select the first matching site-specific or catch-all hook in registration order. Reject duplicate hook names at the same site. Validate its memory/register writes and return width, apply effects, then resume at its continuation or advance. Without a hook, the destination must be loaded. Push an explicit frame returning to the next original group. RETURN pops that frame or completes the outer invocation.
- Continue checks the breakpoint set before operations. Stepping ignores the initial breakpoint once. Step by one operation, a change of original instruction, or a change of source location with instruction fallback when unmapped. Over suppresses ordinary step completion while deeper in a guest call. Out rejects a top-level request. The current loop also checks ordinary granularity after its depth test, so a multi-instruction callee can produce an intermediate stop during Out. In this revision the VM latches watchpoint stops after matching writes. Reads emit observations without latching that stop.

### Snapshot execution and interpretation

[The RPC adapter](../runtime/rpc/service/pcode_snapshot_rpc.cppm) takes `functionId` and `snapshotPath`. Resolve a relative path against the project root. The capture RPC returns filenames, so callers must include the owning function’s directory when passing one on. Validate the direct-child JSON file, safe linked schema, target, entry schema ID, little-endian ABI and matching pointer widths. Bound each artifact to 4 MiB. Read the function's instructions from available indexes or a pinned query over its body. Reuse existing operations or decode original bytes with the architecture context. Reject absent semantics. Resolve required register storage through Sleigh and initialize the register banks, schema arguments and stack pointer.

Create an 8 MiB initially undefined image view at the preferred base when present. Mark actual code bytes initialized and use separate coalesced overlays for code outside that view. Put captured objects ahead of code and image mappings. Direct module objects retain their image VAs. Allocate other objects from `0x50000000` with alignment and 16-byte gaps. Reject objects larger than 32 MiB, alignments above 65,536 and overlap with the synthetic stack. The stack begins at `0x70000000`, spans 64 KiB and initially points one pointer width below its upper end. Restore base cells and relocate object references before executing.

Build expected memory separately from base, ordered caller deltas, callee LEAVE values, effects and matching post-call states, then final delta and target LEAVE values. Prepare mock outcomes per site. An outcome writes recorded caller delta, child and effect bytes, supported return registers and post-call cells. Exhausted site outcomes fall through to the continuation. The adapter also inserts continuation-only hooks for unmodeled immediate calls outside the selected program. Such a hook supplies no host behavior and writes no return register. Other unhooked external calls fail. These approximations can conceal incorrect intermediate state or extra calls. A passing VM comparison has weaker evidence about mock ordering than the native strict test runtime.

`pcodeSnapshot/test` compares object bytes and supported result bindings. Report `passed`, `mismatchCount`, `mismatches`, `operationsExecuted` and `warningCount`. A non-completion stop is a mismatch. Schema and execution errors propagate separately. `debug/pcodeSnapshot/launch` adopts the same prepared state as a live session with an operation cursor. [The adapter](../services/pcode_emulator/pcode_debug_session.cppm) emits warnings and a terminal mismatch summary as process output. Native attach, library loading, PDB evaluation and reverse execution are unavailable. Cover the distinction with [VM tests](../services/pcode_emulator/tests/pcode_emulator_tests.cppm) and [snapshot RPC integration](../runtime/rpc/tests/integration/backend_service_pcode_snapshot_tests.cppm).

## Editable replacements, native replay tests and the Patch SDK

### Deriving an editable function

[Runtime patch generation](../runtime/rpc/service/runtime_patch.cppm) creates a separate function-sized working copy. Resolve the selected definition and declaration by ID even if their canonical files contain several members. Compute the target RVA from the analyzed entry and preferred base. Keep existing canonical and user files separate. Reject unsafe paths, symbolic-link components and non-regular destinations. Copy missing SDK assets under `recode/sdk/patch`, verify `VERSION` and prepare `recode/build` with CMake metadata, selection file and build helper.

```mermaid
flowchart TD
    Canonical["Selected canonical member and source map"] --> Edit{"Existing editable pair?"}
    Edit -->|Yes| Keep["Preserve implementation and header"]
    Edit -->|No| Choice{"Implementation choice"}
    Choice -->|Replacement| Rewrite["Replace mapped references"]
    Choice -->|Hook only| Original["Call original trampoline"]
    Rewrite --> Pair["Create missing files"]
    Original --> Pair
    Keep --> Build["Editable sources"]
    Pair --> Build
    Build --> DLL["ReCodePatch DLL"]
    Build --> Test["Standalone snapshot tests"]
    Schema["Snapshots and sidecars"] --> Test
```

`runtimePatch/editFunction` returns `existing` when both files exist and `implementation-required` when the pair needs creation and the caller omitted its choice. Write missing files only. Report actual created flags and both canonical and editable paths. A newly published source returns `created`. Existing edits survive repeat calls.

- `replacement` starts with recovered code. Validate that each mapped substring still matches the expected expression and spans a complete, optionally qualified identifier inside the selected definition. Reject conflicting identities claiming the same range. Group aliases by reference kind, entity ID, RVA and whether a call discards its result. Allocate collision-free identifiers such as `name_reference`. Function references use the known typed pointer or a recovered declaration, adapting discarded calls where needed. Data references resolve an lvalue lazily through `.get()`, with destination-type handling for array assignments. Apply substitutions by source range so an unrelated identifier with the same spelling remains intact.
- `hook-only` keeps the prototype and replaces the body with a call through `original_reference` using the recovered parameter names. Preserve void or return the captured result. Both paths add registration using `RECODE_REGISTER_HOOK_OFFSET` or an exactly typed pointer to the qualified replacement. The latter disambiguates overloads.

The [generated CMake project](../sdk/patch/runtime_patch_project.cmake.in) discovers `functions/**/build/*.cpp`, requires editable sources for patch builds, and links the SDK plus the separate DLL entry point into `ReCodePatch.dll`. The independent SDK uses MSVC, Windows x64 and MinHook. Its entry point stays out of the backend. A read-only materialized-source build has a separate selection mode. Preparing an editable pair neither compiles nor activates the replacement.

### Native test isolation

`runtimePatch/createTests` creates a replacement if needed, an adapter `<stem>_snapshot_tests.cppm`, a separate runner `<stem>_snapshot_runner.cppm` and a snapshots directory. The runner selects an exact function pointer and supplies module name, RVA, prototype fingerprint and validation mode. Isolating the GoogleTest include avoids collisions with recovered CRT declarations. The generated test requires at least one executed case. With `RECODE_BUILD_RUNTIME_PATCH_TESTS` enabled, [the test target](../sdk/patch/runtime_patch_test_targets.cmake) links edited functions, PatchSDK, PatchTestRuntime and GoogleTest into `ReCodePatchSnapshotTests`, excluding the DLL entry point.

1. Discover regular JSON invocations deterministically. [The schema adapter](../sdk/patch/snapshot_schema_adapter.cppm) and [test runtime](../sdk/patch/snapshot_test_runtime.cppm) validate the linked schema path and interpret captured objects, aliases, typed bindings and call identities. Allocate the isolated object graph, install pointer edges, restore input bytes and relocate indirect function slots. A runtime instance executes once. Check the compiled argument count for portable records.
2. Enter a thread-local test context restored in LIFO order. Function references dispatch to ordered mocks, and data references resolve inside the arena. A process-wide scope count prevents an unbound worker from falling through to the real executable. Direct target resolution and original trampoline access are unavailable while tests are active. An asynchronous implementation requires explicit context support.
3. Use the same ordered dispatcher for typed calls, cached Windows x64 indirect-call trampolines and supported named import slots. Preserve positional integer, floating-point and stack arguments. Identify indirect targets by module and RVA and imports by qualified symbol. Restore original import slots even on exceptions. Ordinal-only and delay-only imports are outside the supported named import path.
4. Both portable modes require the correct callee identity and order and consumption of every expected call. The generated runner defaults to `non_strict`. In `strict` mode also compare call arguments, caller changes, callee inputs and pointer edges before installing that child's recorded effects and result. Historical records retain strict argument matching. Compare the actual edited function's return, final writable state and pointer relationships. Never repair its result with the expected output. In the worked example, omitting the initial increment can escape a final-value check when the mock overwrites the field. Strict mode catches the incorrect 10 at child entry.

### Live load and initialization

A live launch or attach can opt into `runtimePatchPath`. A named stopped session also accepts `debug/session/library/load` with a path and optional initializer symbol. Serialize load attempts per session. The [portable loader model](../core/domain/runtime_library.cppm) distinguishes automatic initialization, explicit export and load-only policy. RPC chooses the first two, with `ReCodePatchInitialize` as the default.

The native adapter checks the target and library architecture. During launch it waits for the PE entry point and keeps the entry thread suspended through initialization. On attach it lets the OS loader serialize target threads to avoid suspending a loader-lock owner. Resolve the loader through the corresponding system module and RVA, pass a Unicode path, and wait for loading to complete before resolving and invoking the initializer. An already loaded module can still require initialization. A timeout must preserve resources still needed by pending work. Detach and termination have different cleanup obligations.

[Static registration](../sdk/patch/hook_registration.cppm) links descriptors without installing hooks under the loader lock. Each descriptor identifies a main-image or named-module RVA, replacement, original trampoline and lifecycle flags. The [registry](../sdk/patch/hook_registry.cppm) serializes initialization. Resolve targets against loaded module bases with checked addition and reject duplicate runtime addresses before initializing MinHook. Create and enable each hook. On failure disable and remove owned hooks, clear trampolines and release MinHook only if initialized by this module. Explicit in-process shutdown uses the same cleanup.

| Initializer status | Interpretation |
|---|---|
| 1, 2 | Installed, already initialized |
| 1001, 1002, 1003 | MinHook initialization failed, unresolved target, duplicate target |
| 1004, 1005, 1006 | Creation failed, enabling failed, internal failure |

The debugger accepts statuses 1 and 2 and returns module base, `alreadyLoaded`, `initialized` and initializer status. A load or initialization failure carries a domain failure code and remediation. [The native integration tests](../runtime/rpc/tests/integration/backend_service_runtime_patch_tests.cppm) establish a concrete regression oracle. The unmodified fixture exits with 10. A successful launch or attach patch yields 42. A repeat load reports an existing module and status 2. The suite also covers missing initializer recovery, redirected output and PDB inspection across the module boundary.

## Build, deployment and observability

### Executables and resources

The [root build graph](../CMakeLists.txt), [dependency manifest](../vcpkg.json) and [driver](../build.bat) describe the reference implementation. It uses a Windows x64 MSVC toolchain, CMake 3.28 or later, Ninja, vcpkg, C++23 with extensions disabled, module dependency scanning and the standard library module. A language port can replace the module system. Keep the same ownership boundaries, the width and signedness of exchanged values, the order of binary fields, and the lifetime of borrowed buffers. Locally built debug helpers and SDK consumers still need a mutually compatible platform ABI.

| Dependency group | Capability a port needs |
|---|---|
| Glaze and nlohmann-json | JSON conversion, including checked handling of opaque IDs, explicit nulls and numeric bounds |
| SQLite with FTS5 and dbstat | Transactions, indexed lookup, full-text search and space inspection |
| OpenSSL, LZ4, zlib and Zstandard | Digests and the specific compression formats required by each producer or reader |
| pugixml | XML input for supported processor and data descriptions |
| OpenTelemetry C++ with OTLP HTTP | Correlated structured logs and spans exported independently of project persistence |
| MinHook on Windows | Native function redirection in supported patch workflows |
| GoogleTest | Unit and integration assertions, filtered runs and checked report snapshots |

The production process starts in the [RPC host](../runtime/rpc/main.cpp). A second executable, [recode_app](../src/main.cpp), provides a convenient way to test one layer at a time. With exactly two user arguments it opens a PE and an SLA specification, executes analysis in a temporary context and prints instruction, function and reference counts. Its success, failure and cancelled analysis exit codes are 0, 1 and 2 respectively. Other argument counts take the hello and provider smoke path. The TTD and patch helpers have different process and lifetime requirements, described in their own chapters.

The standard driver defaults to `RelWithDebInfo`. A typical progression for a changed subsystem is to build its own library and tests, exercise one consumer, then run an affected integration case. These examples are independent entry points.

```bat
build.bat core --test
build.bat replay --test
build.bat integration --test --gtest_filter=ArchitectureIntegrationTest.DecompilesKnownFixtureFunctionsToC
build_rpc.bat --test
```

Other selections include `runtime`, `project`, `sleigh`, `pe`, `analyzer`, `function_id`, `bsim`, `decompiler`, `patch`, `trace_recorder`, `ttd_replay` and `ttd_all`. Use `--config=Debug` or `--config=Release` to select a different build configuration. A clean build is useful after a toolchain or build-graph change. `--profile` selects the VTune profiling workflow. `RECODE_DISABLE_PDB` controls debug and incremental metadata in the backend build. Reading symbols in an input PE is a separate capability. [Workspace scripts](../scripts) set up the paired backend and editor checkouts and create or remove isolated pairs for parallel development.

The local deployment can copy the ignored root `.env` beside the built executable. Process environment values take precedence. A running instance keeps its initialized configuration. Processor descriptions, input bytes, optional recognition databases, debugger dependencies, compiler tools and the mounted project each have independent availability and identity. A usable decoder does not establish that a particular FID database, trace replay engine or generated-target linker is installed. Report the missing capability at the operation boundary and preserve usable results from independent phases.

### Correlating one operation across threads

Use the [instrumentation layer](../observability/cpp/telemetry.cppm), [service configuration](../observability/compose.yaml), [collector](../observability/collector/config.yaml) and [operating guide](OBSERVABILITY.md) as reference points. The practical debugging question is often why a successful editing request is followed by an old file. Record the request correlation, committed revision, affected function and task identity, then inspect the claiming worker, revision guard and publication outcome. A request span can end before the worker begins. Capture its context when handing off work and restore the intended parent when entering an instrumented worker. Concurrent operations can reuse an OS thread.

```mermaid
flowchart TD
    RPC["Request or project operation"] --> C["Capture parent span and operation identity"]
    C --> Q["Enqueue work"]
    Q --> W["Worker restores context"]
    RPC --> L["Structured log with trace identity"]
    W --> L
    RPC --> S["Timed spans and result status"]
    W --> S
    L --> H["OTLP HTTP receiver"]
    S --> H
    H --> B["Memory limiter and batches"]
    B -->|Logs| LK["Loki"]
    B -->|Traces| TP["Tempo"]
    LK --> G["Grafana investigation"]
    TP --> G
```

- Select the service name and resource attributes through `OTEL_SERVICE_NAME` and `OTEL_RESOURCE_ATTRIBUTES`. Control global and per-component verbosity with `RECODE_LOG_LEVEL` and `RECODE_LOG_LEVELS`. `RECODE_SQLITE_QUERY_SPANS` controls fine-grained query tracing. `RECODE_DISABLE_TELEMETRY` allows telemetry to be disabled.
- The supplied collector accepts OTLP HTTP on port 4318 and exposes a health check on 13133. Its memory limiter checks every five seconds, with a 256 MiB limit and a 64 MiB spike allowance. Batches have a one-second timeout and a 512-item send trigger. Both exporters enable retries and a queue size of 1,024. Traces go to Tempo and logs to Loki's OTLP endpoint. This configuration declares no metrics pipeline.
- Keep event recovery independent from telemetry, which can be sampled, delayed or lost. A trace ID cannot serve as an idempotency key. Avoid exporting credentials, entire request bodies, raw process memory or full source files. Use identities, sizes, bounded summaries, cache outcomes and elapsed times. Keep analyzer JSONL evidence separate when an investigation requires per-callback detail.
- For an open-time regression, separate input verification, log access, checkpoint verification, any replay, model attachment, first bounded query and response serialization. Report cold and warm results separately. For queue latency distinguish admission, waiting for a slot, useful computation, commit and publication. A short request can start hours of background work.

## Conformance examples and implementation order

The following checks are a suggested acceptance suite. Some have direct counterparts in the repository. Others combine invariants from several components or give calculated examples for a clean implementation. They describe expected observations. They do not report that a particular build passed.

### A deterministic provider without an executable

Create a little-endian 64-bit architecture called `recode-smoke-x86-64` with byte-addressed `ram` and `register` spaces, IDs 2 and 3, and calling convention `__cdecl`. Define eight-byte registers RAX, RCX, RDX, RSP, R8 and R9 at offsets `0, 8, 0x10, 0x20, 0x80, 0x88` respectively. The provider succeeds only at address zero, with a one-byte instruction labelled `mov rax, 7`. Its two operations are `COPY register[0]:8 <- const[7]:8` followed by `RETURN const[0]:8`. Use the function named `app_smoke` at zero with length one.

The exact string checked by the demonstration, in JSON string notation, is

```json
"\nundefined8 __cdecl app_smoke(void)\n\n{\n  return 7;\n}\n"
```

This case separates decoding from propagation of a known return-register value. Check the constant and storage semantics first. Only demand the exact whitespace when implementing the same printer. A wrong result with a correct Low P-code stream points to architecture setup, heritage, return-value recovery or printing.

### One complete journal frame

Use the inline grammar given earlier. This example fixes the clock and all producer fields, so it can be reproduced without a project directory. All text uses ASCII, with no terminating NUL. The payload is exactly 13 bytes including its final semicolon.

```json
{
  "eventId": "event-1",
  "sequence": 1,
  "project": "demo",
  "aggregateKind": "project",
  "aggregateId": "demo",
  "eventType": "ProjectCreated",
  "schema": 1,
  "createdAtMs": 0,
  "correlation": "open-1",
  "causationOrEmpty": "",
  "source": "runtime",
  "idempotencyKey": "project-created",
  "payload": "project=demo;"
}
```

The JSON above labels the inputs to a binary encoder. The first 24 bytes are the physical header. The next 16 bytes contain the member count and length. Begin the member with the length of `event-1`.

```text
member bytes      177
body bytes        193
frame bytes       217
body FNV-1a       bd9200e2
header hex        4e4748455654303102000000c100000000000000e20092bd
frame SHA-256     8fee6a4dcb260519b730206e210cd81581ab241d26da3b4c72024e2583b20223
history prefix    36671eb0198b5df20007a60c347226e03aee9dbcaeca5be177bc03c4398d15d0
branch identity   8f67e33478db5baa6d0191979a4300da46dfc7870cfa70eb7104d70ccfefa905
```

Run an eager scan on the complete frame. Next append a valid second header and only part of its declared body. A repair of this incomplete tail should retain exactly the first 217 bytes. In a fresh copy flip a payload byte inside the complete first frame, keeping its stored checksum. The checked scan must report corruption. In another copy leave the frame intact and alter only the SQLite checkpoint prefix. Recovery should reconstruct the projection from the valid log. These tests distinguish failures in framing, integrity and derivation.

### A real PE from bytes through persistent control flow

The [core executable](../services/analyzers/tests/data/test_analyzers_integration_core.exe) used by the [focused integration case](../tests/integration/end_to_end_tests.cppm) has 10,752 bytes. Its preferred image base is `0x140000000`, entry RVA `0x1850` and image size `0x7000`. The larger similarly named PE and the Ghidra archive are separate fixtures. These SHA-256 digests identify the inputs at this revision.

```text
test_analyzers_integration_core.exe
dbb9cbae03d68d0f87cc0d451e6c16b1a8710eb0e8bc61c21f9f37c5085458de
x86-64.sla
931a74423b13771edef8f79eae4191313c1ca8cc201a42e9adde2f25134b4c4c
test_analyzers_integration.exe.gzf
3f33960a453a3a67d3ce5ffcf9b6babc0d80fa1adec9e487d56c6d9d8f5037d8
```

| Export in the core PE | Preferred VA | File offset | First 16 bytes in memory order |
|---|---:|---:|---|
| `engine_abort` | `0x140001340` | `0x740` | `66908b05e41c000035efbeadde8905d9` |
| `abort_path_one` | `0x140001360` | `0x760` | `4883ec288b05961c000083f8ff74138b` |
| `abort_path_three` | `0x1400013c0` | `0x7c0` | `4883ec288b05361c000083f8fd74148b` |
| `engine_tick` | `0x1400014d0` | `0x8d0` | `48895c2410894c240855565741544155` |
| `update_packet_control_flags` | `0x140001760` | `0xb60` | `4c8bd14885c9750333c0c3448b098bc2` |

The following bytes start at `0x140001360` and stop immediately after the call. They can also be used as a standalone branch-decoding fixture with a mapped memory window. A test without the full executable must supply the two data locations and the no-return fact separately if it wants to reason about their effects.

```text
48 83 ec 28  8b 05 96 1c 00 00  83 f8 ff  74 13
8b 05 b7 1c 00 00  ff c0  89 05 af 1c 00 00  48 83 c4 28  c3
e8 b9 ff ff ff
```

```mermaid
flowchart TD
    A["1360 • Reserve 40 stack bytes"] --> B["1364 • Read a 32-bit value at RVA 3000"]
    B --> C{"136a–136d • Equal to 0xffffffff?"}
    C -->|Fallthrough| D["136f • Read, increment and store the value at RVA 302c"]
    D --> E["137d • Release 40 bytes and return at 1381"]
    C -->|Taken| F["1382 • Call engine_abort at RVA 1340"]
    F --> G["No normal continuation after no-return promotion"]
```

The diagram uses hexadecimal RVAs. The branch destination is `0x136f + 0x13 = 0x1382`. The call target is `0x1387 − 0x47 = 0x1340`. The first load uses `0x136a + 0x1c96 = 0x3000`. Every displacement starts from the next instruction. The normal return path updates memory modulo 2³². The call target belongs to another function. Treating it as an additional block of the caller corrupts body ownership.

1. Load the core PE with the [x86-64 language](../services/sleigh/specifications/x86-64.sla). Wait for automatic analysis to settle, resolve the exported name to a symbol address and find the projected function at that entry. Keep the test independent of a generated `FUN_` spelling.
2. Before explicit analysis, `abort_path_one` has three blocks. Every block owns at least one durable range. The first starts at the entry and has two successors. Reconstruct this from the ranges even when the instruction-start cache is absent.
3. Run the analysis profile and wait for follow-up work. `engine_abort` must be marked no-return. The projected `abort_path_three` has three blocks and the first names both remaining blocks as successors.
4. Decompile `abort_path_three`, `engine_tick` and `update_packet_control_flags`. Each result must be complete with nonempty C, a statement terminator and raw instructions. The packet function also contains a return. Preserve diagnostics and the failing body's ranges on failure.
5. For the broader [pipeline report](../tests/integration/report_generator.cppm), capture a consistent query, compare records and checkpoint against persisted SQLite state and verify the generated report. For a port also close and reopen, clear only the disposable projection in a separate test copy, replay and compare again. Reopening must not depend on cached pointers or an earlier analyzer process.

### Cross-component acceptance tests

The following matrix gives failure cases to add alongside successful examples. Capture the input bytes and resource versions, the prior checkpoint, command or method with parameters, returned diagnostics, newly durable identities, affected query rows and changed artifact digests. A language runtime can generate different thread schedules and timestamps. Normalize only those dimensions a test explicitly treats as variable.

| Case | Stimulus | Observable check |
|---|---|---|
| Fact states | Give a function an unassessed variable set, assess an empty set, then commit two same-named locals with separate IDs and ranges | Absence and an explicit clear remain distinguishable. Locals retain their own storage and lifetime. |
| Version conflict | Two edits based on the same head affect the same instruction | The losing precondition produces a conflict unless a valid rebase check succeeds. No half-applied overlay appears. |
| Late notification failure | Throw from a subscriber after the event and current view commit | Report pending delivery, read the new state, then retry with the same key. Count unique persisted members and external effects separately. |
| Analyzer replacement | Stage a part twice, omit a required part, then provide the correct manifest and complete set | The previous active scope remains readable until valid activation. An intentional empty replacement removes its old references. |
| Work recovery | Crash after claiming a task, reopen, then arrange for the input identity to change during recomputation | Resume eligible work. Prevent stale output from superseding the newer generation. Verify unrelated published files by digest. |
| Typed navigation | Resolve a nested member through an array and a pointer, change only its declaring type and request navigation against the old source | Check child ID, source coordinates and owning file revision. A stale binding cannot authorize a write against another declaration. |
| Layout and ABI | Exercise a recursive pointer type, an indirect return and split parameter storage | Preserve forward declarations, size and offsets, calling convention, physical argument locations and parameter IDs. Inspect both compilation and runtime observations. |
| Separate translation units | Compile a caller, relocated global data and a callee independently, then link | A declaration resolves to its intended definition exactly once. Check mapped offsets, reference kinds, imports, unwind coverage and diagnostics for unavailable bytes. |
| API pressure | Page through ties at one address while a background job updates a different scope, then disconnect a notification reader | Verify continuation keys, bounded response size, ordering at the chosen revision and the client's refresh behavior. Exercise the same method over each supported transport. |
| Replay and tracing | Record two nested activations, replay one, then omit a memory region that it reads | Pair the right entry and exit. Distinguish a test with missing evidence from a return or write mismatch. |
| Emulator boundary | Exhaust a step budget, then trigger an unsupported operation in a fresh run | Report the correct stop reason and location. A bounded stop cannot be interpreted as a successful return. |
| Scale | Open cold and warm projects, seek the final listing page and rename one symbol at the planning scale | Record time to usable view, response latency, peak memory, bytes read and changed row count. Inspect the relevant query plan and invalidation set. |

Useful reference suites include [domain tests](../core/tests), [log tests](../runtime/tests/event_store_runtime_tests.cppm), [durable queue tests](../runtime/tests/task_queue_runtime_tests.cppm), [replay](../tests/replay/replay_tests.cppm), [RPC integration](../runtime/rpc/tests/integration), [Python client tests](../runtime/rpc/python/tests) and [storage scaling](../tests/storage_scaling). For large inputs, separate synthetic stress coverage from real-program measurements. A small deterministic fixture establishes correctness only for its own cases.

The [shared snapshot helper](../tests/report_snapshots.cppm) compares canonicalized Markdown after line-ending normalization. Default `VERIFY` mode can seed a missing baseline. A first green run with a newly created file still needs review. `REWRITE` explicitly replaces a baseline. Keep generated reports in the build tree and reviewed reports beside the owning tests. On a mismatch compare the first divergent input or intermediate fact before accepting a textual change.

The [Ghidra analysis oracle](../tests/ghidra_analysis_oracle/data) contains a Java exporter, a Python runner and comparison utilities for decompilation and analyzer JSONL. Match input digests, language, compiler model, address mapping and enabled analysis settings before comparing. Localize mismatches in increasing order of derivation, from bytes and boundaries through references, ownership and prototypes to lifted graphs and printed C. Equivalent-looking C can hide an incorrect memory width, calling convention or exit edge.

### Suggested implementation sequence

```mermaid
flowchart TD
    V["Checked value types, identities and field codecs"] --> H["Journal, replay and persistent read model"]
    V --> D["Image loader, architecture and decoder"]
    V --> I["Archive reader and identity mapping"]
    H --> P["Session, commands and durable work"]
    D --> A["Listing, flow and analyzers"]
    P --> Q["Bounded queries and RPC"]
    I --> P
    A --> P
    D --> N["Native decompiler or compatible provider"]
    N --> F["Function artifacts and dependency index"]
    P --> F
    F --> T["Source, mappings, assembly and builds"]
    Q --> X["Debugger, traces and snapshots"]
    T --> X
    X --> E["Emulation and native comparison"]
```

These arrows describe useful milestones. They do not impose a specific module import graph. A team can start the provider smoke case in parallel with persistence and start a simulated debugger against the wire schema. Connect the first complete path as soon as one function can be found, changed, projected, reopened and read by a client. Check an actual generated definition against the corresponding source binding before scaling up bulk generation.

For each boundary record the compatibility goal. A clean project store can reproduce logical behavior with a different schema. Interchanging existing projects requires exact frame, pack, digest, manifest and checkpoint compatibility. A drop-in client requires exact method names, payload types, error semantics and notification ordering. A compatible native component also requires ABI and lifetime agreement. A claim of behavioral equivalence for a recovered function needs observations on defined inputs, including writes, calls, control flow and termination. A successful compile only answers the build question.

## Native record dictionary

The next sections describe value shapes at service boundaries. They are independent from the JSON spellings used by a client and the compact event encodings used on disk. Repeated values preserve order. An ID type is opaque. A size or index written `size` is a nonnegative host count, subject to wire bounds. `uN` and `iN` are fixed-width integers, `[T]` a sequence, `T?` an optional value, and `bytes` an owned byte collection. Other named types denote records, enum choices, tagged alternatives or provider handles. Nontrivial defaults are shown where declared. Constructor logic, callbacks and helper methods are outside this field map. Enum choices are in declaration order. Preserve explicit numbers, in particular the gap at opcode 45.

The field map keeps a few ownership annotations from the original language. A view or span borrows its contents for the call. A star denotes a pointer that can be absent where allowed, an ampersand a required reference and a shared pointer retained ownership. A pointer to an optional value has two separate levels of presence. A variant holds one tagged alternative. Read unsigned suffixes such as `U` and `ULL` and digit separators in defaults as ordinary integer notation. These are in-process shapes. Never persist host addresses or native padding.

Names are scoped to the subsystem in each subsection. In particular, a debugger memory region describes a live range with access flags and has a different identity from an image region. The debugger stop reason carries event details. The replay stop reason is an enumeration of replay outcomes.

### Identity and instruction values

```text
Revision { value: u64 }
Severity = info, warning, error, fatal
DiagnosticCode = unknown, invalid_argument, io_failure, parse_failure, resource_unavailable, resource_mismatch,
    conflict, cancelled, timeout, project_closed, queue_full, event_corrupt, projection_failure, unsupported,
    committed_projection_pending, committed_notification_pending, generation_failed
SourceLocation { resource: string?, offset: u64? }
Diagnostic { severity: Severity = info, code: DiagnosticCode = unknown, message: string, location:
    SourceLocation?, remediation: string }
Error { code: DiagnosticCode = unknown, message: string, remediation: string, location: SourceLocation? }
ArchitectureDescription { language_id: string, compiler_spec_id: string, architecture_id: string, big_endian:
    bool, pointer_size: u32 = 8, spaces: [AddressSpaceDescriptor], registers: [RegisterDescriptor], code_space:
    AddressSpaceId = "ram", data_space: AddressSpaceId = "ram", instruction_alignment: u32 = 1,
    calling_conventions: [string], feature_flags: [string] }
AddressSpaceKind = ram, code, reg, stack, constant, unique, join, external, variable, other
AddressSpaceDescriptor { id: AddressSpaceId, kind: AddressSpaceKind = other, address_bits: u32 = 64,
    addressable_unit_size: u32 = 1, pointer_size: u32 = 8, big_endian: bool, signed_offsets: bool, physical:
    bool }
Address { space: AddressSpaceId, offset: u64 }
AddressRange { start: Address, end: Address }
StorageLocation { space: AddressSpaceId, offset: u64, size: u32 }
RegisterDescriptor { name: string, storage: StorageLocation, display_name: string, parent: string?, bit_offset:
    u32, bit_size: u32 }
ProcessorContext { values: vector<pair<string, u64>> }
Scalar { value: u64, bit_width: u32, signed_value: bool, address_value: bool, relocated: bool }
OperandKind = unknown, register_value, immediate, memory, address
OperandObject.Kind = scalar, register_value, address
OperandObject { kind: OperandObject.Kind = scalar, value: i64, whole_scalar: bool, address_scalar: bool, relocated: bool }
InstructionOperand { text: string, kind: OperandKind = unknown, scalar: Scalar?, address: Address?,
    register_value: RegisterDescriptor?, value_mask: [u8], objects: [OperandObject] }
FlowKind = none, branch, conditional_branch, conditional_call, call, indirect_branch, indirect_call, return_op
FlowInfo { kind: FlowKind = none, target: Address?, indirect_target: StorageLocation?, has_fallthrough: bool =
    true, terminal: bool }
FlowOverride { address: Address, kind: string, target: Address? }
PcodeOpcode = unknown=0, copy=1, load=2, store=3, branch=4, cbranch=5, branch_ind=6, call=7, call_ind=8,
    call_other=9, return_op=10, int_equal=11, int_not_equal=12, int_sless=13, int_sless_equal=14, int_less=15,
    int_less_equal=16, int_zext=17, int_sext=18, int_add=19, int_sub=20, int_carry=21, int_scarry=22,
    int_sborrow=23, int_two_comp=24, int_negate=25, int_xor=26, int_and=27, int_or=28, int_left=29,
    int_right=30, int_sright=31, int_mult=32, int_div=33, int_sdiv=34, int_rem=35, int_srem=36, bool_negate=37,
    bool_xor=38, bool_and=39, bool_or=40, float_equal=41, float_not_equal=42, float_less=43,
    float_less_equal=44, float_nan=46, float_add=47, float_div=48, float_mult=49, float_sub=50, float_neg=51,
    float_abs=52, float_sqrt=53, float_int_to_float=54, float_float_to_float=55, float_trunc=56, float_ceil=57,
    float_floor=58, float_round=59, multiequal=60, indirect=61, piece=62, subpiece=63, cast=64, ptradd=65,
    ptrsub=66, segment_op=67, cpool_ref=68, new_op=69, insert=70, zpull=71, popcount=72, lzcount=73, spull=74
PcodeSemanticKind = copy, memory_read, memory_write, integer_arithmetic, floating_arithmetic, comparison,
    boolean_logic, conversion, bit_slice, pointer_arithmetic, merge, control_flow, direct_call, indirect_call,
    return_value, effect_barrier, opaque
PcodeComparisonDomain = none, integer_bits, unsigned_integer, signed_integer, floating_point
PcodeEffectSummary { reads_memory: bool, writes_memory: bool, may_call: bool, changes_control_flow: bool,
    may_trap: bool, unknown_effect: bool }
PcodeOperationSemantics { kind: PcodeSemanticKind = opaque, comparison_domain: PcodeComparisonDomain = none,
    effects: PcodeEffectSummary = (false, false, false, false, false, true) }
PcodeOp { opcode: PcodeOpcode = unknown, output: StorageLocation?, inputs: [StorageLocation], memory_space:
    AddressSpaceId?, sequence_index: size, source_operand: size? }
PcodeSequence { instruction: Address, operations: [PcodeOp] }
DecodedOperand { text: string, kind: OperandKind = unknown, value: u64?, value_mask: [u8], objects:
    [OperandObject] }
DecodedFlowInfo { kind: FlowKind = none, target: StorageLocation?, has_fallthrough: bool = true, terminal: bool
    }
DecodeError { message: string }
DecodedInstruction { address: u64, length: size, bytes: [u8], mnemonic: string, assembly: string, operands:
    [DecodedOperand], instruction_mask: [u8], is_x86: bool, flow: DecodedFlowInfo, pcode: [PcodeOp] }
InstructionKey { entity: EntityId, address: Address }
Instruction { key: InstructionKey, length: size, bytes: bytes, mnemonic: string, assembly: string, operands:
    [InstructionOperand], instruction_mask: [u8], architecture: string, flow: FlowInfo, pcode: PcodeSequence,
    provenance: string }
InstructionReference { source: Address, target: Address?, operand_index: u32?, reference_class: string,
    original_flow: FlowKind = none, fallthrough: bool, source_classification: string }
Relocation { target: Address, width: u32, type: string, addend: i64, source_loader: string }
```

### Program and source entities

```text
FactState = unknown, unavailable, empty, present
CandidateSelectionState = candidate, selected
ResourceIdentity { kind: string, logical_id: string, sha256: string, byte_size: u64, format_version: string,
    producer_version: string, required: bool, managed_location: string? }
ResourceSetIdentity { digest: string, resources: [ResourceIdentity] }
BinaryArtifact { id: ArtifactId, display_name: string, format: string, locator: string, byte_size: u64, sha256:
    string, architecture_hint: string, primary: bool }
MemoryPermissions { readable: bool, writable: bool, executable: bool }
MemoryRegion { id: EntityId, range: AddressRange, name: string, permissions: MemoryPermissions, initialized:
    bool, headers: bool, file_backed: bool, artifact_range: optional<pair<u64, u64>>, provenance: string,
    artifact_range_state: FactState = unknown, content_object_id: string, content_object_namespace: string,
    content_object_schema_version: u32, content_object_byte_length: u64 }
BasicBlockKind = normal, entry, exit, thunk, external, unknown
BasicBlock { id: EntityId, ranges: AddressRangeSet, instruction_starts: [u64], successors: [EntityId],
    predecessors: [EntityId], kind: BasicBlockKind = normal }
FunctionParameter { name: string, type: DataTypeId, storage: [StorageLocation], ordinal: u32, indirect: bool,
    comment: string, id: string }
CallingConvention { name: string, compiler_spec_id: string }
FunctionSignature { parameters: [FunctionParameter], comment: string, return_type: DataTypeId, return_storage:
    [StorageLocation], calling_convention: CallingConvention, variadic: bool, no_return: bool, inline_hint:
    bool, this_call: bool, source: string }
VariableStorage { pieces: [StorageLocation] }
VariableDescription { id: EntityId, name_state: FactState = unknown, name: string, type_state: FactState =
    unknown, type: DataTypeId, storage_state: FactState = unknown, storage: VariableStorage, live_ranges_state:
    FactState = unknown, live_ranges: [AddressRange], source: string, isolated: bool, committed: bool,
    first_use_address: u64? }
FunctionKey { entity: EntityId, entry: Address }
FunctionInstructionEvidence { start: u64, bytes: [u8] }
FunctionSnapshot { key: FunctionKey, name: string, source_name: string, namespace_name: string, body:
    AddressRangeSet, instruction_starts: [u64], blocks: [BasicBlock], thunk_target: FunctionKey?,
    thunk_target_state: FactState = unknown, external: bool, external_state: FactState = unknown, no_return:
    bool, stack_frame: VariableStorage?, stack_frame_state: FactState = unknown, signature: FunctionSignature?,
    signature_state: FactState = unknown, variables: [VariableDescription], variables_state: FactState =
    unknown, source: string, analysis_status: string, listing_state_stale: bool, namespace_id: NamespaceId,
    undefined: bool }
SymbolSource = default_name, import, pdb, analysis, user, fid
SymbolKind = function, data, label, external, namespace_scope, unknown
Symbol { id: EntityId, address: Address?, external_identity: string, name: string, namespace_name: string, kind:
    SymbolKind = unknown, primary: bool, source: SymbolSource = analysis, source_priority: i32,
    supersedes_symbol_id: EntityId?, data_type: DataTypeId?, comment: string, source_name: string,
    source_name_base: string, source_name_suffix: u32, namespace_id: NamespaceId }
DataObject { id: EntityId, range: AddressRange, type_state: FactState = unknown, type: DataTypeId, display:
    string, value_state: FactState = unknown, value: string, selection: CandidateSelectionState = candidate,
    read_only: bool, aligned: bool, string_value: bool, provenance: string }
DataTypeKind = void_type, boolean, signed_integer, unsigned_integer, floating_point, pointer, array, structure,
    typedef_type, enumeration, function_definition, unknown, union_type
DataTypeField { id: string, name: string, type_id: string, offset: u32, length: u32, bit_offset: u32, bit_size:
    u32, ordinal: u32, comment: string }
DataTypeEnumValue { id: string, name: string, value: i64, ordinal: u32, comment: string }
DataTypeParameter { id: string, name: string, type_id: string, ordinal: u32, storage: string, comment: string }
DataTypeFunctionSignature { return_type: string, parameters: [DataTypeParameter], calling_convention: string,
    variadic: bool, no_return: bool, inline_hint: bool, this_call: bool, return_storage: string }
DataTypeDescriptor { id: string, path: string, name: string, source_name: string, namespace_name: string, kind:
    DataTypeKind = unknown, size: u32, alignment: u32, signed_value: bool, element_type: string, element_count:
    u32, fields: [DataTypeField], enum_values: [DataTypeEnumValue], function_signature:
    DataTypeFunctionSignature?, source_archive: string?, dynamic_type_id: string, declaration: string, comment:
    string, source_priority: i32, revision: u64, namespace_id: NamespaceId }
NamespaceSnapshot { id: NamespaceId, parent_id: NamespaceId, name: string, revision: u64 }
ReferenceKind = fallthrough, conditional_jump, unconditional_jump, conditional_call, unconditional_call,
    computed_jump, computed_call, data, scalar, stack, external, read, write, read_write, read_indirect,
    write_indirect, read_write_indirect, parameter, indirection, call_override_unconditional,
    jump_override_unconditional, callother_override_call, callother_override_jump, thunk, external_reference,
    conditional_computed_jump, conditional_computed_call, data_indirect
ReferenceOrigin = default_origin, analysis, imported, user_defined, ai
ReferenceLocationKind = memory, offset_memory, shifted_memory, stack, register_location, external, parameter
ReferenceAccess = unspecified, read, write, read_write
Reference { id: EntityId, source: Address, target: Address?, target_entity: EntityId?, operand_index: u32?,
    kind: ReferenceKind = data, origin: ReferenceOrigin = analysis, location_kind: ReferenceLocationKind =
    memory, primary: bool, source_reference: bool, flow_override: FlowOverride?, offset: i64?, shift: u32?,
    stack_offset: i64?, location_name: string, external: bool, entry_point: bool, provenance: string, access:
    ReferenceAccess = unspecified }
ReferencePage { offset: size, total_count: size, references: [Reference], total_count_is_exact: bool = true }
ReferenceRangeCursor { source: Address, order_sequence: u64, order_index: u64, entity_id: EntityId }
ReferenceRangePage { references: [Reference], next_cursor: ReferenceRangeCursor? }
ListingBookmark { id: string, entry_id: string, address: Address, color: string = "blue", comment: string, name:
    string, category: string, last_modified: u64, source: string = "user" }
ListingBookmarkPage { items: [ListingBookmark], has_more: bool, next_cursor: optional<pair<u64, string>> }
ListingBookmarkSearchPage { total_count: u64, items: [ListingBookmark] }
AnalysisEvidence { source_service: string, confidence: double, revision: Revision, evidence_entities:
    [EntityId], explanation: string }
ConstantFact { id: EntityId, instruction: Address, location: StorageLocation, value: u64, evidence:
    AnalysisEvidence }
FunctionIdMatch { id: EntityId, function: EntityId, library: string, name: string, score: double, evidence:
    AnalysisEvidence }
SwitchFact { id: EntityId, branch: Address, targets: [Address], evidence: AnalysisEvidence }
StackVariable { id: EntityId, function: EntityId, offset: i64, size: u32, name: string, evidence:
    AnalysisEvidence }
GeneratedSourceEntityKind = data_type, global, function
GeneratedSourceEntityRole = declaration, definition
GeneratedSourceFileKind = header, implementation
GeneratedSourceOrderMode = automatic, manual
GeneratedSourceFileMember { entity_kind: GeneratedSourceEntityKind = function, entity_id: string, role:
    GeneratedSourceEntityRole = definition }
GeneratedSourceFile { id: string, relative_path: string, kind: GeneratedSourceFileKind = header, order_mode:
    GeneratedSourceOrderMode = automatic, sort_key: string = "name", group_by_namespace: bool, generate_masm:
    bool?, namespace_order: [string], members: [GeneratedSourceFileMember], revision: u64 }
GeneratedTypeFunctionOwner { owner_type_id: string, function_type_id: string }
FunctionHashFamily { full_hash: string, specific_hash: string, child_hashes: [string], parent_hashes: [string] }
FunctionIdCandidate { library: string, name: string, score: double, database: string, trusted: bool }
FunctionIdOptions { label_threshold: double = 0.0, bookmark_threshold: double = 0.0, force_relations: bool,
    language_filters: [string], database_filters: [string] }
FunctionIdResult { function: FunctionKey, hashes: FunctionHashFamily, candidates: [FunctionIdCandidate],
    selected: FunctionIdCandidate?, label_threshold_met: bool, evidence: AnalysisEvidence }
DynamicDataTypeComponent { id: string, name: string, type_id: string, type_name: string, offset: u32, length:
    u32, bit_offset: u32, bit_size: u32, comment: string, display_value: string, children:
    [DynamicDataTypeComponent], children_truncated: bool }
DynamicDataTypeLayout { display_name: string, byte_length: u32, alignment: u32 = 1U, components:
    [DynamicDataTypeComponent], components_truncated: bool }
DynamicDataTypeContext { data_type_id: string_view, address_offset: u64, architecture: string_view, big_endian:
    bool, maximum_component_nodes: size = 128U }
```

### Decompiler and source maps

```text
DecompilationStatus = complete, timeout, cancelled, failed
DecompilationMarkupNode { id: u64, element: string, content: string, selectable: bool, parent_id: u64?,
    statement_id: u64?, varnode_ref: u32?, field_offset: i64?, primary_operation_ref: u64?, operation_refs:
    [u64], originating_addresses: [u64] }
DecompilationVarnodeProvenance { create_index: u32, space: string, offset: u64, size: u32, defining_op: u64?,
    high_variable_name: string, clang_node_ids: [u64], referenced_operation: u64?, stable_symbol_identity:
    string, symbol_first_use_address: u64? }
DecompilationInstructionProvenance { address_space: string, address: u64, length: u32, pcode_operations: [u64],
    clang_node_ids: [u64] }
DecompilationPrototypeParameter { name: string, type_name: string, storage: StorageLocation?, storage_pieces:
    [StorageLocation], indirect_storage: bool, this_pointer: bool }
DecompilationPrototype { calling_convention: string = "default", return_type: string = "void", return_storage:
    StorageLocation?, return_storage_pieces: [StorageLocation], parameters: [DecompilationPrototypeParameter],
    no_return: bool, inline_function: bool, variadic: bool, infer_inputs: bool, call_fixup: string?,
    hidden_return_storage: StorageLocation? }
DecompilationPrototypeQuery { function_address: Address, prototype: DecompilationPrototype? }
DecompilationDebugMappingKind = semantic, data_flow, coverage
DecompilationDebugInstructionMapping { address: u64, length: u32, source_anchor_id: u64, kind:
    DecompilationDebugMappingKind = semantic }
DecompilationPhiInputProvenance { operand_ordinal: u32, predecessor_block: u32?, predecessor_outgoing_ordinal:
    u32?, incoming_ordinal: u32? }
DecompilationHighControlFlowBlock { id: u32, address_space: string, entry_address: u64? }
DecompilationHighControlFlowConditionState = unknown, no_condition, cbranch
DecompilationHighControlFlowEdge { source_block: u32, target_block: u32, outgoing_ordinal: u32,
    incoming_ordinal: u32, back_edge: bool, loop_edge: bool, irreducible: bool, goto_edge: bool, loop_exit:
    bool, default_switch: bool, condition_state: DecompilationHighControlFlowConditionState = unknown,
    branch_condition_value: u32?, native_true_edge: bool?, condition_boolean_flip: bool?, fallthrough_when_true:
    bool? }
DecompilationPcodeOperationProvenance { sequence: u64, opcode: string, opcode_value: u32, address_space: string,
    address: u64, output_varnode: u32?, input_varnodes: [u32], clang_node_ids: [u64], parent_block: u32?,
    phi_inputs: [DecompilationPhiInputProvenance], memory_space: string?, call_target_space: string?,
    call_target_address: u64? }
Decompilation { function: FunctionKey, read_revision: Revision, status: DecompilationStatus = failed, c_source:
    string, high_pcode: string, control_flow_text: string, raw_instructions: [Instruction],
    prototype_assumptions: [DecompilationPrototypeQuery], markup_nodes: [DecompilationMarkupNode],
    varnode_provenance: [DecompilationVarnodeProvenance], pcode_provenance:
    [DecompilationPcodeOperationProvenance], instruction_provenance: [DecompilationInstructionProvenance],
    debug_instruction_mappings: [DecompilationDebugInstructionMapping], recovered_signature: FunctionSignature?,
    has_hidden_return_parameter: bool, hidden_return_parameter_name: string, recovered_variables:
    [VariableDescription], switches: [SwitchFact], evidence: [AnalysisEvidence], diagnostics: [Diagnostic],
    output_warning_record_count: u64, output_warning_comment_count: u64, output_error_count: u64,
    warning_capture_failure_count: u64, duplicate_warning_comment_count: u64, rendered_warning_comment_count:
    u64, diagnostic_reconciliation_mismatch_count: u64, cache_identity: string, high_control_flow_blocks:
    [DecompilationHighControlFlowBlock], high_control_flow_edges: [DecompilationHighControlFlowEdge] }
DecompileArtifact { kind: string, content: string, revision: Revision }
SourceMaterializationSourceMapEntity { entity_kind: SourceMaterializationEntityKind = function, entity_id:
    string, owner_id: string }
SourceMaterializationSourceMapContext { file_id: string, relative_path: string, file_generation: u64,
    maximum_source_bytes: size = 16U * 1024U * 1024U, maximum_entries: size = 250000U }
SourceMapEntry { file_id: string, relative_path: string, entity_id: string, entity_kind:
    SourceMaterializationEntityKind = function, role: SourceMaterializationRangeRole = use, owner_id: string,
    related_entity_id: string, referenced_type_id: string, edit_target: string, comment_value: string, name:
    string, namespace_path: string, namespace_id: NamespaceId, numeric_value: i64?, start_line: u32,
    start_column: u32, end_line: u32, end_column: u32, column_encoding: SourceMaterializationColumnEncoding =
    utf8_byte, file_generation: u64, address_space: string, address_offset: u64? }
SourceMaterializationSourceMapSnapshot { relative_path: string, file_generation: u64, project_revision: u64,
    content_digest: string, entries: [SourceMapEntry] }
SourceMaterializationSourceMapOwnerEntries { snapshot: SourceMaterializationSourceMapSnapshot, page_count: size,
    total_file_entries: u64 }
SourceMaterializationSourceMapPage { relative_path: string, file_generation: u64, project_revision: u64,
    content_digest: string, total_entries: u64, entries: [SourceMapEntry], next_cursor: u64? }
SourceMaterializationFunctionMapKind = instruction, instruction_coverage, high_pcode
SourceMaterializationFunctionMapPage { function_identity: string, input_fingerprint: string, source_task_run_id:
    u64, map_kind: SourceMaterializationFunctionMapKind = instruction, total_entries: u64, entries_json:
    [string], next_cursor: u64? }
SourceMaterializationSourceMapCursor { relative_path: string, file_generation: u64, project_revision: u64,
    content_digest: string, entry: SourceMapEntry? }
SourceMaterializationSelectionRange { start_line: u32, start_column: u32, end_line: u32, end_column: u32 }
SourceMaterializationRangeCandidate { range: SourceMaterializationSelectionRange, selectable: bool }
SourceMaterializationRangeSelection { candidate_indexes: [size], matching_count: size, truncated: bool }
SourceMaterializedFile { file_id: string, source_identity: SourceFileIdentity, relative_path: string, file_kind:
    GeneratedSourceFileKind = header, generation: u64, project_revision: u64, content: string, content_digest:
    string, readiness: SourceMaterializationReadiness = current, dependency_coverage: SourceDependencyCoverage =
    unknown, dependencies: [SourceEntityDependency], included_source_files: [SourceFileIdentity], source_map:
    [SourceMapEntry], function_linkages: [SourceMaterializationFunctionLinkage], global_linkages:
    [SourceMaterializationGlobalLinkage], artifact_metadata: SourceFileArtifactMetadata? }
SourceMaterializationHighPcodeValueProjection { label: string, kind: string, uses_offset: size, uses_count: size
    }
SourceMaterializationHighPcodeOperationProjection { category: string, display: string }
SourceMaterializationHighPcodeProjectionRequest { decompilation: const Decompilation&,
    maximum_varnodes: size = 250000U, maximum_operations: size =
    500000U, maximum_operand_references: size = 1000000U, maximum_output_bytes: size = 64U * 1024U * 1024U }
SourceMaterializationHighPcodeProjection { values: [SourceMaterializationHighPcodeValueProjection], operations:
    [SourceMaterializationHighPcodeOperationProjection], uses: [u64] }
```

### Trace and snapshot values

```text
SnapshotFunctionIdentity { module: string, relative_entry: u64 }
TraceImageRange { start_rva: u64, end_rva: u64 }
TraceInvocationCount { address: u64, call_count: u64 }
TraceInvocationStatistics { image_sha256: string, entries: [TraceInvocationCount] }
TraceAnalysisStatistics { functions: TraceInvocationStatistics, basic_blocks: TraceInvocationStatistics }
TraceAnalysisTimings { trace_open: nanoseconds, replay: nanoseconds, aggregation: nanoseconds }
TraceAnalysisSummary { executed_instructions: u64, analyzed_segments: u64, timings: TraceAnalysisTimings }
TraceAnalysisResult { statistics: TraceAnalysisStatistics, summary: TraceAnalysisSummary }
TraceAnalysisRequest { trace: path, image_path: path, image_sha256: string, preferred_image_base: u64,
    executable_ranges: [TraceImageRange], function_entry_rvas: [u64], basic_block_entry_rvas: [u64] }
LaunchTarget { executable: path, arguments: [string], working_directory: path, environment: map<string, string>,
    inherit_environment: bool = true }
AttachTarget { process_id: u32 }
RetentionMode = full, rolling
OutputNamingStrategy = explicit_name, numeric_sequence, timestamp
CompletionReason = unspecified, manual_stop, duration_limit_reached, trace_size_limit_reached, target_exited,
    recorder_failed, cancelled, backend_shutdown
RecordingState = idle, preparing, launching, attaching, initializing, recording, stopping, finalizing,
    completed, failed, cancelled
CapabilitySupport = native, emulated, unsupported
CapabilityInputKind = none, toggle, number, choice, path, token_list
ProviderHealth = ready, not_found, requires_elevation, invalid_configuration, unsupported
CapabilityChoice { value: string, label: string, description: string }
ProviderCapability { id: string, group: string, label: string, description: string, support: CapabilitySupport =
    unsupported, advanced: bool, minimum: i64?, maximum: i64?, choices: [CapabilityChoice], input_kind:
    CapabilityInputKind = none }
ProviderMetadata { id: string, label: string, description: string, artifact_extension: string,
    diagnostic_log_extension: string, health: ProviderHealth = unsupported, health_message: string,
    capabilities: [ProviderCapability] }
ProcessDescriptor { process_id: u32, name: string, executable: path, architecture: string, elevated: bool? }
RecordingRequest { target: RecordingTarget, output_directory: path, trace_name: string, naming_strategy:
    OutputNamingStrategy = numeric_sequence, output_trace: path, keep_diagnostic_log: bool, maximum_duration:
    milliseconds?, maximum_file_size_bytes: u64?, retention_mode: RetentionMode = full, record_children: bool,
    module_filters: [string], provider_configuration: ProviderConfiguration }
RecordingResult { trace: path, child_traces: [path], target_process_id: u32, exit_code: i64, size_bytes: u64,
    elapsed: milliseconds, completion_reason: CompletionReason = unspecified, completed: bool, cancelled: bool,
    diagnostic: string }
RecorderEvent { state: RecordingState = initializing, target_process_id: u32?, diagnostic: string }
RecordingSnapshot { session_id: string, provider_id: string, target: RecordingTarget, state: RecordingState =
    idle, output_trace: path, started_at: time_point, target_process_id: u32?, elapsed: milliseconds,
    size_bytes: u64, maximum_duration: milliseconds?, maximum_file_size_bytes: u64?, retention_mode:
    RetentionMode = full, completion_reason: CompletionReason = unspecified, child_traces: [path], diagnostic:
    string }
SnapshotObservationPhase = target_enter, before_call, after_call, target_leave
SnapshotAddressRootKind = register_value, module_symbol, bound_object
SnapshotAddressStepKind = add_offset, dereference_pointer
SnapshotExtentKind = fixed, count_binding, configured_window
SnapshotNullPolicy = error, absent
SnapshotCellEncoding = bytes, data_pointer, code_pointer, address_or_bytes
SnapshotCountKind = fixed, binding, configured
SnapshotCallMode = mock, passthrough
SnapshotCoverage = declared_complete, bounded_window
SnapshotConcurrency = isolated, unchecked_shared
SnapshotAddressRoot { kind: SnapshotAddressRootKind = register_value, register_name: string, module: string,
    symbol: string, relative_address: u64?, schema_id: string, object_id: string }
SnapshotAddressStep { kind: SnapshotAddressStepKind = add_offset, offset: i64 }
SnapshotAddressExpression { root: SnapshotAddressRoot, steps: [SnapshotAddressStep] }
SnapshotObjectSchema { object_id: string, base: SnapshotAddressExpression, extent_kind: SnapshotExtentKind =
    fixed, fixed_bytes: u64, count_binding_id: string, element_stride: u32 = 1U, maximum_elements: u32 = 1U,
    alignment: u32, on_null: SnapshotNullPolicy = error }
SnapshotBindingSchema { binding_id: string, role: string, argument_index: u32?, type_id: string, register_name:
    string, register_byte_offset: u32, stack_pointer_offset: i64?, width: u32, encoding: SnapshotCellEncoding =
    bytes }
SnapshotCellSchema { cell_id: string, object_id: string, offset: u64, element_width: u32, count_kind:
    SnapshotCountKind = fixed, fixed_count: u32 = 1U, count_binding_id: string, maximum_count: u32, stride: u32,
    read: bool, write: bool, encoding: SnapshotCellEncoding = bytes }
SnapshotCaptureSchema { schema_id: string, fingerprint: string, phase: SnapshotObservationPhase = target_enter,
    objects: [SnapshotObjectSchema], bindings: [SnapshotBindingSchema], cells: [SnapshotCellSchema] }
SnapshotAddressSelector { module: string, symbol: string, relative_address: u64? }
SnapshotAbiSchema { architecture: string, pointer_bytes: u8 = 8U, byte_order: ByteOrder = little,
    calling_convention: string, stack_pointer_register: string = "rsp" }
SnapshotCallSiteSchema { site_key: string, instruction: SnapshotAddressSelector, continuation:
    SnapshotAddressSelector, callee_key: string, mode: SnapshotCallMode = passthrough, post_call_schema_id:
    string }
SnapshotCalleeSchema { callee_key: string, identity: SnapshotAddressSelector, enter_schema_id: string,
    leave_schema_id: string }
SnapshotRecorderLimits { default_array_elements: u32 = 20U, maximum_memory_bytes: u64 = 1024U * 1024U,
    maximum_objects: u32 = 256U, maximum_calls: u32 = 4096U, maximum_path_steps: u32 = 64U }
SnapshotRecordingRequest { operation_id: OperationId, target_key: string, target: SnapshotAddressSelector,
    enter_schema_id: string, leave_schema_id: string, return_sites: [SnapshotAddressSelector], call_sites:
    [SnapshotCallSiteSchema], callees: [SnapshotCalleeSchema], schemas: [SnapshotCaptureSchema], abi:
    SnapshotAbiSchema, thread: ThreadId?, coverage: SnapshotCoverage = declared_complete, concurrency:
    SnapshotConcurrency = isolated, limits: SnapshotRecorderLimits }
SchemaSnapshotValueKind = bytes, null_pointer, object_reference, function_reference
SchemaSnapshotValue { kind: SchemaSnapshotValueKind = bytes, bytes: string, object_id: string, object_offset:
    u64, function: SnapshotAddressSelector }
SchemaSnapshotBinding { binding_id: string, role: string, type_id: string, argument_index: u32?, value:
    SchemaSnapshotValue }
SchemaSnapshotCell { cell_id: string, object_id: string, offset: u64, element_width: u32, stride: u32, read:
    bool, write: bool, encoding: SnapshotCellEncoding = bytes, values: [SchemaSnapshotValue] }
SchemaSnapshotObject { object_id: string, byte_size: u64, alignment: u32 }
SchemaSnapshotAlias { alias_key: string, object_id: string, object_offset: u64 }
SchemaSnapshotPatch { cell_id: string, element_index: u32, value: SchemaSnapshotValue }
SchemaSnapshotBoundaryState { bindings: [SchemaSnapshotBinding], cells: [SchemaSnapshotCell], write_cells:
    [string] }
SchemaSnapshotCall { ordinal: u32, site_key: string, callee_key: string, caller_delta: [SchemaSnapshotPatch],
    callee_enter: SchemaSnapshotBoundaryState, callee_leave: SchemaSnapshotBoundaryState, effect:
    [SchemaSnapshotPatch] }
SchemaSnapshotPostCall { ordinal: u32, site_key: string, schema_id: string, instance_id: string, state:
    SchemaSnapshotBoundaryState }
SnapshotCompletion = normal_return
SchemaFunctionSnapshot { format: string = "recode.schema_function_snapshot", version: u32 = 1U, target_key:
    string, schema_id: string, schema_fingerprint: string, abi: SnapshotAbiSchema, coverage: SnapshotCoverage =
    declared_complete, concurrency: SnapshotConcurrency = isolated, arguments: [SchemaSnapshotBinding], objects:
    [SchemaSnapshotObject], aliases: [SchemaSnapshotAlias], layout: [SchemaSnapshotCell], base:
    [SchemaSnapshotCell], calls: [SchemaSnapshotCall], post_calls: [SchemaSnapshotPostCall], final_delta:
    [SchemaSnapshotPatch], leave: SchemaSnapshotBoundaryState, completion: SnapshotCompletion = normal_return }
```

### Service requests and results

```text
CreateProject { project: ProjectId, directory: path, artifact: BinaryArtifact }
LoadPrimaryBinary { artifact: BinaryArtifact, options: LoadOptions }
DecodeInstruction { request: DecodeRequest, materialize: bool }
DecodeInstructionBatch { request: DecodeBatchRequest, materialize: bool }
DecompileFunction { function: FunctionKey }
IdentifyFunction { function: FunctionKey, options: FunctionIdOptions }
StartAnalysis { run: AnalysisRunId? }
RenameFunction { function: FunctionKey, name: string, source: string = "user", namespace_name: string? }
AssignFunctionSignature { function: FunctionKey, signature: FunctionSignature }
AssignSymbolComment { symbol: EntityId, comment: string }
RenameSymbol { symbol: EntityId, name: string, namespace_name: string? }
DefineData { data: DataObject }
AssignFunctionVariables { function: FunctionKey, variables: [VariableDescription] }
RemoveDataObject { data_object: EntityId }
CreateFunction { function: FunctionSnapshot }
AddReference { reference: Reference }
SetFlowOverride { override_value: FlowOverride }
SetInstructionOverride { override_value: InstructionOverride }
CloseProject { }
CommandPayload = one of the preceding requests from CreateProject through CloseProject
CommandResult = empty | Revision | Instruction | DataObject | DecodeBatchResult | PeLoadResult
    | FunctionSnapshot | Decompilation | FunctionIdResult | string
CommandRequest { id: CommandId, project: ProjectId, correlation: CorrelationId, causation: CausationId?,
    expected_revision: Revision?, payload: CommandPayload }
CommandStatus = completed, queued, cancelled, rejected, failed
CommandResponse { command: CommandId, status: CommandStatus = failed, result: CommandResult?, appended_events:
    [EventId], committed_revision: Revision?, diagnostics: [Diagnostic] }
LoadOptions { strict: bool = true, parse_directories: bool = true, maximum_image_size: u64 = 1ULL << 30 }
PeLoadDetails { machine: string, image_base: u64, entry_point_rva: u32, image_size: u32, imports: [string],
    exports: [string], directory_diagnostics: [string] }
PeParseStatus = complete, partial
PeLoadResult { artifact: BinaryArtifact, architecture: ArchitectureDescription, memory_regions: [MemoryRegion],
    imported_symbols: [Symbol], exported_symbols: [Symbol], relocations: [Relocation], details: PeLoadDetails,
    status: PeParseStatus = complete }
DecodeRequest { address: Address, bytes: bytes, context: ProcessorContext }
DecodeBatchRequest { requests: [DecodeRequest] }
DecodeBatchResult { instructions: [DecodedInstruction] }
ProviderContext { pcode: shared_ptr<const IPCodeDecoder>, memory: shared_ptr<const IMemoryProvider>, project:
    shared_ptr<const IProjectQuery>, architecture: shared_ptr<const ArchitectureDescription>,
    artifact_source_run_id_exclusive_ceiling: u64 }
DecompileRequest { function: FunctionSnapshot, read_revision: Revision, providers: ProviderContext,
    include_text: bool = true, include_control_flow: bool = true }
AnalysisScope = entity, range, project
RunPolicy = incremental, one_time, repeatable
ExecutionClass = serial_mutating, read_only
AnalyzerCompletionStatus = complete, partial, budget_incomplete
AnalyzerPartitionKind = project_model, artifact_content, decoder_configuration
AnalyzerPartitionRead { kind: AnalyzerPartitionKind = project_model, stable_key: string, content_fingerprint:
    string, complete: bool = true }
AnalyzerReadSet { partitions: [AnalyzerPartitionRead] }
AnalyzerPartitionSpec { kind: AnalyzerPartitionKind = project_model, stable_key: string }
AnalyzerDescriptor { stable_id: string, display_name: string, priority: i32, triggers: EventTriggerSet,
    prerequisites: [string], scope: AnalysisScope = project, policy: RunPolicy = incremental, execution_class:
    ExecutionClass = serial_mutating, supports_removals: bool, mutates_project: bool = true, input_partitions:
    [AnalyzerPartitionSpec], semantic_version: string, target_scope_key: string, reusable_read_only: bool }
AnalysisSnapshot { project: ProjectId, revision: Revision, scope: AnalysisScope = project, resources:
    ResourceSetIdentity, architecture: shared_ptr<const ArchitectureDescription>, query: shared_ptr<const
    IProjectQuery>, memory: shared_ptr<const IMemoryProvider>, decoder: shared_ptr<const IPCodeDecoder> }
AnalyzerInputPartition { read: AnalyzerPartitionRead, project_model_enumeration_pages:
    [ProjectModelEnumerationPage] }
AnalyzerInput { snapshot: AnalysisSnapshot, events: shared_ptr<const EventBatch>, scope: AnalysisScope =
    project, target_scope_key: string, partitions: [AnalyzerInputPartition], work_key: string }
MutationCommand { event_type: string, aggregate_kind: string, aggregate_id: string, source_service: string,
    payload: string }
AnalyzerResult { read_revision: Revision, commands: [MutationCommand], diagnostics: [Diagnostic],
    affected_entities: [EntityId], input_read_set: AnalyzerReadSet, completion_status: AnalyzerCompletionStatus
    = complete }
SimilarityVectorEntry { hash: u32, term_frequency: u16, idf: u16, coefficient: double }
SimilarityVector { entries: [SimilarityVectorEntry], length: double, hash_count: u64, unique_hash: u64 }
FunctionSimilarityFeatures { function: FunctionKey?, hashes: [u32], direct_call_addresses: [u64],
    has_unimplemented: bool, has_bad_data: bool, settings: u32, overall_hash: u64 }
SimilarityComparison { cosine: double, dot_product: double, first_hash_count: u64, second_hash_count: u64,
    intersect_count: u64, minimum_count: u64, maximum_count: u64, flipped_count: u64, difference_count: u64,
    significance: double }
FunctionSimilarityResult { features: FunctionSimilarityFeatures, vector: SimilarityVector }
SimilarityOptions { settings: u32 = 0x49U, language_id: string = "x86:LE:64:default", resource_directory: path }
MigrationSourceKind = file, directory
MigrationSource { path: path }
MigrationFormat { id: string, display_name: string, source_kinds: [MigrationSourceKind], extension_hints:
    [string] }
MigrationSourceInspection { format: MigrationFormat, path: path, source_kind: MigrationSourceKind = file,
    source_name: string, source_size_bytes: u64, source_snapshot_id: string, metadata_json: string = "{}" }
MigrationMemoryRegion { region: MemoryRegion, bytes: [u8] }
MigrationEntity { kind: string, source_id: string, payload_json: string, reference_batch: [Reference],
    instruction_batch: [Instruction], memory_region: MigrationMemoryRegion? }
MigrationEntityProgress { kind: string, display_name: string, completed: u64, total: u64, complete: bool }
MigrationProgressSnapshot { phase: string, message: string, active_kind: string, completed_work: u64,
    total_work: u64, entities: [MigrationEntityProgress], projection_entities: [MigrationEntityProgress] }
MigrationManifest { format_id: string, source_path: path, source_snapshot_id: string, metadata_json: string =
    "{}", entities: [MigrationEntityProgress] }
VmOperandKind = register_value, temporary, memory, immediate
VmOperand { kind: VmOperandKind = immediate, space: string, offset: u64, size: u32, immediate: [u8] }
VmOperation { opcode: string, address_space: string?, output: VmOperand?, inputs: [VmOperand] }
VmSourceLocation { path: string, line: u32, column: u32 }
VmInstructionGroup { address: Address, bytes: [u8], mnemonic: string, operations: [VmOperation], source:
    VmSourceLocation? }
VmProgram { name: string, instructions: [VmInstructionGroup] }
VmMemoryMapping { start: Address, bytes: [u8], initialized: [bool], readable: bool = true, writable: bool =
    true, executable: bool, name: string }
VmRegisterValue { name: string, storage_space: string, storage_offset: u64, bytes: [u8], general_purpose: bool =
    true, instruction_pointer: bool, stack_pointer: bool, frame_pointer: bool }
VmCallFrame { return_address: Address, function_address: Address, stack_pointer: u64, frame_pointer: u64?,
    function_name: string }
VmThreadState { id: string, name: string, registers: [VmRegisterValue], stack_base: u64, stack_size: u64,
    stack_pointer: u64, call_stack: [VmCallFrame] }
VmProcessState { id: string, image: string, memory: [VmMemoryMapping], threads: [VmThreadState] }
VmInitialState { processes: [VmProcessState] }
VmStepGranularity = operation, instruction, source_line
VmStepAction = into, over, out
VmExecutionPosition { process_id: string, thread_id: string, instruction: Address, operation_index: size,
    source: VmSourceLocation?, completed: bool }
VmMemoryInspection { start: Address, bytes: [u8], initialized: [bool], mapped_size: size }
VmExecutionEventKind = operation_started, operation_completed, memory_read, memory_written, branch, call_hook,
    warning, completed
VmExecutionEvent { kind: VmExecutionEventKind = operation_started, position: VmExecutionPosition, address:
    Address?, size: size, message: string }
VmExecutionLimits { maximum_operations: u64 = 10'000'000U, maximum_call_depth: size = 4096U,
    maximum_memory_bytes: size = 256U * 1024U * 1024U, maximum_diagnostics: size = 4096U }
VmMemoryWrite { address: Address, bytes: [u8] }
VmRegisterWrite { name: string, bytes: [u8], location: VmOperand? }
VmHookResult { continuation: Address?, return_value: [u8], register_writes: [VmRegisterWrite], memory_writes:
    [VmMemoryWrite] }
VmCallHook { call_site: Address?, name: string }
VmStopKind = step_complete, breakpoint, watchpoint, completed, budget_exhausted, paused
VmWatchpointAccess = read, write, read_write
VmWatchpoint { start: Address, size: size, access: VmWatchpointAccess = write }
VmStopReason { kind: VmStopKind = step_complete, position: VmExecutionPosition, operations_executed: u64,
    description: string }
```

### Event envelopes, persistence and operation context

```text
StateOperation = upsert, replace_scope, remove, invalidate
RetainedPayloadRef { sha256: string, byte_length: u64 }
StateChangeHeader { scope: string, producer: string, source_priority: i32, analysis_run_id: AnalysisRunId?,
    generation: u64, idempotency_key: string, operation: StateOperation = upsert }
EventDraft { project: ProjectId, aggregate_kind: string, aggregate_id: string, event_type: string,
    schema_version: u32 = 1, correlation: CorrelationId, causation: CausationId?, source_service: string,
    idempotency_key: string, payload: string }
EventEnvelope { event_id: EventId, global_sequence: u64, project: ProjectId, aggregate_kind: string,
    aggregate_id: string, event_type: string, schema_version: u32 = 1, created_at: u64, correlation:
    CorrelationId, causation: CausationId?, source_service: string, idempotency_key: string, payload_length:
    u64, checksum: u32, payload: string, payload_reference: RetainedPayloadRef? }
EventHistorySummary { event_id: string, global_sequence: u64, created_at: u64, aggregate_kind: string,
    aggregate_id: string, event_type: string, schema_version: u32 = 1, correlation_id: string, causation_id:
    string?, source_service: string, idempotency_key: string, payload_length: u64, checksum: u32, search_text:
    string, title: string, summary: string, description: string, operation_id: string? }
EventHistoryField { key: string, value: string }
EventHistoryDetail { summary: EventHistorySummary, payload: string, payload_encoding: string, fields:
    [EventHistoryField], details_availability: string }
EventHistoryFacets { kinds: [string], sources: [string], target_kinds: [string] }
EventHistoryFilter { query: string, kind: string, source_service: string, target_kind: string, target_id:
    string, from_milliseconds: u64?, to_milliseconds: u64?, operation_id: string, snapshot_sequence: u64?,
    before_sequence: u64?, page_size: u32 = 50 }
EventHistoryPage { snapshot_sequence: u64, items: [EventHistorySummary], next_sequence: u64? }
EventBatch { events: [EventEnvelope] }
ListingChunkReplacementSemantics = replace_producer_scope
InstructionOverrideOperation = replace, undefine, set_mask, set_context, revert, restore
InstructionOverride { override_identity: string, operation: InstructionOverrideOperation = replace, address:
    Address, module_identity: string, base_producer_identity: string, base_candidate_identity: string,
    candidate_identity: string, base_publication_identity: string, instruction: Instruction?, instruction_mask:
    [u8], processor_context: ProcessorContext, target_override_identity: string }
AnalyzerReferenceSet { scope: string, producer_id: string, producer_version: string, read_set_fingerprint:
    string, references: [Reference] }
AnalyzerReferenceSetPart { set_id: string, part_index: size, part_count: size, rows: AnalyzerReferenceSet }
AnalyzerReferenceSetManifest { set_id: string, scope: string, producer_id: string, producer_version: string,
    read_set_fingerprint: string, reference_count: u64, part_payload_sha256: [string] }
AppendResult { previous_revision: Revision, committed_revision: Revision, batch: EventBatch }
ChunkedCommitSummary { previous_revision: Revision, committed_revision: Revision, committed_event_count: size,
    chunk_count: size }
EventStream { events: [EventEnvelope] }
EventHistoryPosition { project: ProjectId, revision: Revision, last_event_id: EventId?, prefix_identity: string
    }
EventIdempotencyMatch { idempotency_key: string, event_id: EventId, revision: Revision }
ProjectionCheckpoint { project: ProjectId, revision: Revision, last_event_id: EventId?, branch_identity: string,
    log_prefix_identity: string, schema_version: u32, resolver_version: u32, object_manifest_identity: string }
OperationContext { project: ProjectId, read_revision: Revision, cancellation: CancellationQuery, operation_id:
    OperationId }
```

### Project queries, pages and cursors

```text
FunctionIdentityMetadata { identity: EntityId, name: string, entry: Address, external: bool, namespace_name:
    string, namespace_id: NamespaceId }
FunctionPrototypeMetadata { identity: EntityId, entry: Address, name: string, namespace_name: string, external:
    bool, no_return: bool, signature: FunctionSignature?, thunk_target: FunctionKey?, namespace_id: NamespaceId
    }
ProjectModelDataTypeSize { type_id: string, size: u64 }
ProjectModelDataTypeName { type_id: string, name: string, namespace_name: string, kind: string }
ProjectModelDataTypeNameOwner { name: string, namespace_name: string, type_id: string }
ProjectModelDataTypeNameOwnerCandidate { name: string, namespace_name: string }
ProjectModelTypeReferenceOwner { owner_kind: string, owner_id: string }
ProjectModelSymbolName { symbol_id: string, name: string }
ProjectModelSymbolCollisionCandidate { source_name_base: string, source_name: string }
ProjectModelSymbolCollisionMember { source_name_base: string, namespace_name: string, symbol_id: string, name:
    string, source_name: string, stored_source_name_base: string, source_name_suffix: u32, address_space:
    string, address: string }
ProjectModelSymbolNameOwner { name: string, namespace_name: string, symbol_id: string }
ProjectModelSymbolNameOwnerCandidate { name: string, namespace_name: string }
ProjectModelEntityNameKind = function, data_type, global_symbol
ProjectModelEntityNameOwnerCandidate { name: string, namespace_id: NamespaceId }
ProjectModelEntityNameOwner { name: string, namespace_id: NamespaceId, kind: ProjectModelEntityNameKind =
    function, entity_id: string, source_name_base: string, source_name_suffix: u32 }
ProjectModelPartitionKind = function_entry, instruction_address, instruction_range, references_from
ProjectModelPartition { kind: ProjectModelPartitionKind = function_entry, address: Address, ranges:
    [AddressRange] }
ProjectModelEnumerationKind = functions, instructions, data_objects, symbols, memory_regions, data_types
ProjectModelEnumeration { kind: ProjectModelEnumerationKind = functions }
ProjectModelFamily = symbols, types
ProjectModelNameSearchKind = functions, symbols, global_symbols
ProjectModelNameSearch { kind: ProjectModelNameSearchKind = functions, name: string, namespace_name: string,
    all_namespaces: bool }
ProjectModelNameSearchPage { kind: ProjectModelNameSearchKind = functions, offset: size, total_count: size,
    rows: variant<[FunctionSnapshot], [Symbol]> = [FunctionSnapshot]{} }
ProjectModelAddressPageKind = instruction_events, function_entries, symbols
ProjectModelAddressPageRequest { kind: ProjectModelAddressPageKind = function_entries, range: AddressRange,
    offset: size, limit: size }
ProjectModelAddressPage { kind: ProjectModelAddressPageKind = function_entries, range: AddressRange, offset:
    size, total_count: size, rows: variant<[Instruction], [FunctionSnapshot], [Symbol]> = [Instruction]{} }
ProjectModelAddressCursor { address: Address, entity_id: string }
ProjectModelDataObjectRangePage { objects: [DataObject], next_cursor: Address?, has_more: bool }
ProjectModelAddressCursorPageRequest { kind: ProjectModelAddressPageKind = function_entries, start_address:
    Address?, cursor: ProjectModelAddressCursor?, limit: size }
ProjectModelAddressCursorPage { kind: ProjectModelAddressPageKind = function_entries, rows:
    variant<[Instruction], [FunctionSnapshot], [Symbol]> = [Instruction]{}, row_sequences: [u64], next_cursor:
    ProjectModelAddressCursor?, has_more: bool }
ProjectModelInstructionCursorPageRequest { cursor: ProjectModelAddressCursor?, limit: size }
ProjectModelInstructionCursorPage { instructions: [Instruction], row_sequences: [u64], next_cursor:
    ProjectModelAddressCursor?, has_more: bool }
ProjectModelFunctionCursor { address_space: string, entry_offset: u64, function_id: string }
ProjectModelFunctionCursorPageRequest { cursor: ProjectModelFunctionCursor?, limit: size }
ProjectModelFunctionCursorPage { functions: [FunctionSnapshot], row_sequences: [u64], next_cursor:
    ProjectModelFunctionCursor?, has_more: bool }
ProjectModelFunctionContainmentMatch { address_index: size, function: FunctionSnapshot }
ProjectModelFunctionTextSearchRequest { query: string, cursor_last_modified_at: u64?, cursor_entity_id: string,
    limit: size, exclude_external: bool, category_filter: string }
ProjectModelFunctionTextSearchRow { function: FunctionSnapshot, last_modified_at: u64 }
ProjectModelFunctionTextSearchPage { total_count: size, rows: [ProjectModelFunctionTextSearchRow] }
ProjectModelSymbolTextSearchRequest { query: string, filter: string, category_filter: string, page_category:
    string, cursor_last_modified_at: u64?, cursor_entity_id: string, limit: size }
ProjectModelSymbolTextSearchMatch { entity_id: string, name: string, namespace_name: string, namespace_id:
    string, comment: string, address: Address?, category: string, function_entity_id: string?, function_address:
    Address?, page_category: string, last_modified_at: u64 }
ProjectModelSymbolTextSearchPage { category_counts: map<string, size>, rows: [ProjectModelSymbolTextSearchMatch]
    }
ProjectModelTypeTextSearchRequest { query: string, filter: string, category_filter: string,
    count_only_selected_category: bool, type_candidates_only: bool, page_category: string,
    cursor_last_modified_at: u64?, cursor_entity_id: string, limit: size }
ProjectModelTypeTextSearchMatch { entity_id: string, type_id: string, category: string, relative_path: string,
    last_modified_at: u64 }
ProjectModelTypeTextSearchPage { category_counts: map<string, size>, matches: [ProjectModelTypeTextSearchMatch],
    types: [DataTypeDescriptor] }
ProjectModelStringTextSearchRequest { query: string, cursor_last_modified_at: u64?, cursor_entity_id: string,
    limit: size }
ProjectModelStringTextSearchMatch { entity_id: string, name: string, address_space: string, address: u64,
    last_modified_at: u64 }
ProjectModelStringTextSearchPage { total_count: size, matches: [ProjectModelStringTextSearchMatch] }
ProjectModelNamespaceTextSearchRequest { query: string, cursor_namespace_id: string, limit: size }
ProjectModelNamespaceTextSearchMatch { namespace_id: NamespaceId, current_path: string }
ProjectModelNamespaceTextSearchPage { total_count: size, rows: [ProjectModelNamespaceTextSearchMatch] }
GeneratedSourceFileSummary { id: string, relative_path: string, kind: GeneratedSourceFileKind = header,
    group_by_namespace: bool }
GeneratedSourceFilePageRequest { path_prefix: string, after_path: string?, limit: size = 50U, kind:
    GeneratedSourceFileKind? }
GeneratedSourceFilePage { files: [GeneratedSourceFileSummary], has_more: bool, next_after_path: string? }
GeneratedSourceMemberOwner { member: GeneratedSourceFileMember, file_id: string, relative_path: string }
ListingQueryDirection = forward, reverse
QueryAccessPattern = interactive, bounded_transient, sequential_scan
ListingQueryRecord { instruction: Instruction, module_id: string, producer_id: string, candidate_identity:
    string, publication_identity: string, publication_sequence: u64, base_candidate_identity: string,
    base_publication_identity: string, override_identity: string, base_producer_identity: string,
    processor_context: ProcessorContext }
ListingInstructionFlowFact { address: u64, length: u32, kind: FlowKind, has_fallthrough: bool }
ListingViewRowKind = instruction, function_header, data_symbol, segment_header, unknown_bytes
ListingViewRow { kind: ListingViewRowKind = instruction, address: Address, byte_length: u64, payload:
    variant<monostate, ListingQueryRecord, FunctionSnapshot, Symbol, MemoryRegion> }
ListingViewPage { offset: size, total_count: size, rows: [ListingViewRow] }
ListingViewResolvedPosition { position: size, kind: ListingViewRowKind = instruction, entity_id: string,
    address: Address }
ListingViewSegment { id: EntityId, start: Address, end: Address, name: string, position: size, end_position:
    size, end_row_address: Address }
ListingQueryPage { offset: size, total_count: size, direction: ListingQueryDirection = forward, records:
    [ListingQueryRecord], has_more: bool }
ListingQueryCursor { address: Address }
ListingQueryCursorPage { direction: ListingQueryDirection = forward, records: [ListingQueryRecord], next_cursor:
    ListingQueryCursor?, has_more: bool }
ListingAddressLookup { address: Address, instruction: ListingQueryRecord?, undecoded_gap: AddressRange? }
ListingQueryRange { address_space: AddressSpaceId, start_offset: u64, end_offset_inclusive: u64, offset: size,
    limit: size, direction: ListingQueryDirection = forward, include_instructions_overlapping_start: bool = true
    }
ProjectModelPartitionPage { kind: ProjectModelPartitionKind = instruction_range, offset: size, total_count:
    size, rows: variant<[Instruction], [Reference]> = [Instruction]{} }
Rows = [FunctionSnapshot] | [Instruction] | [DataObject] | [Symbol] | [MemoryRegion] | [DataTypeDescriptor]
ProjectModelEnumerationPage { kind: ProjectModelEnumerationKind = functions, offset: size, total_count: size,
    rows: Rows = [FunctionSnapshot]{} }
```

### Source generation inputs

```text
EntityNamespaceInferenceObservation { name: string_view, namespace_name: string_view, namespace_entity: bool,
    eligible_entity: bool = true }
EntityNamespaceInferenceCandidates { values: array<string_view,
    4>, count: size }
InferredEntityNamespace { name: string, namespace_name: string }
GeneratedGlobalSymbol { id: string, name: string, type_id: string, space: string, address: u64, size: u32,
    namespace_name: string, namespace_id: NamespaceId }
SourceFileIdentity { id: string }
SourceMaterializationFunctionLinkage { function_id: string, qualified_name: string, link_name: string,
    c_linkage: bool, diagnostic: string }
SourceMaterializationGlobalLinkage { global_id: string, qualified_name: string, link_name: string, diagnostic:
    string }
SourceFileArtifactMetadata { kind: string, owner_id: string, artifact_name: string, address_space: string,
    owner_start_offset: u64, range_begin_offset: u64, range_end_offset: u64, part_index: u32, part_count: u32 }
SourceDependencyEntityKind = function, global_symbol, data_type, structure_field, enum_value,
    function_parameter, function_return, memory_region, call_target, other, namespace_id
SourceDependencyCoverage = complete, partial, unknown
SourceMaterializationTypeRefreshContext { type_exists: bool, generated_header_owner: SourceFileIdentity?,
    dependency_coverage: SourceDependencyCoverage = unknown }
SourceMaterializationNamespaceRefreshContext { namespace_exists: bool, current_path: string,
    affected_namespace_ids: [NamespaceId], project_revision: u64, dependency_coverage: SourceDependencyCoverage
    = unknown }
SourceEntityDependency { entity_kind: SourceDependencyEntityKind = other, entity_id: string, facet: string }
SourceFunctionDependencySnapshot { function_id: string, coverage: SourceDependencyCoverage = unknown,
    dependencies: [SourceEntityDependency] }
NamespacePathMapping { original_path: string, current_path: string, namespace_id: NamespaceId }
NamespacePathMappingIndex { current_by_original: unordered_map<string, string>, original_by_current:
    unordered_map<string, string>, current_by_id: unordered_map<NamespaceId, string, NamespaceIdentityHash>,
    current_paths: unordered_set<string> }
SourceMaterializationEntityKind = function, function_parameter, data_type, global, field, enum_value,
    type_parameter, local, name_space
SourceMaterializationRangeRole = declaration, definition, use, field_name, field_type, enum_value, local_name,
    instruction
SourceMaterializationColumnEncoding = utf8_byte, utf16_code_unit
SourceMaterializationReadiness = current, pending, partial, native_refresh_required, failed, superseded
SourceMaterializationByteOrder = little, big
SourceMaterializationPointerTarget { slot_offset: u32, target_id: string, target_function_signature_type:
    string, target_kind: GeneratedSourceEntityKind = global, target_expression: string, declaration_header_path:
    string, target_space: string, target_address: u64, image_relative_base: u64?, interior_offset: i64,
    target_is_array: bool, target_pointer_to_array: bool, target_is_string_storage: bool,
    target_is_imported_function: bool, type_compatible: bool }
SourceMaterializationUnresolvedPointer { slot_offset: u32, comment: string }
SourceMaterializationGlobalInitializer { global_id: string, bytes: [u8], byte_order:
    SourceMaterializationByteOrder = little, pointer_size: u32, bytes_complete: bool, zero_fill: bool,
    pointer_targets: [SourceMaterializationPointerTarget], unresolved_pointer_targets:
    [SourceMaterializationUnresolvedPointer], diagnostics: [string] }
SourceMaterializationPointerSlot { offset: u32, pointer_type_id: string, storage_width: u32 }
SourceMaterializationImportedFunctionCall { imported_symbol_name: string, call_name: string, library_name:
    string, library_header_path: string, parameter_type_spellings: [string], typed_object_pointer_parameters:
    [bool], pointer_parameters: [bool], pointer_pointee_type_spellings: [string], void_pointer_parameters:
    [bool], pointer_return: bool, integral_union_member_names: [string], exact_direct_call: bool,
    return_pointer_type: string, return_type_id: string, pointer_width_scalar_parameters: [bool] }
SourceMaterializationFunctionPointerFallback { name: string, type_spelling: string }
SourceMaterializationFunctionByteStorage { name: string, bytes: bytes }
SourceMaterializationFunctionArtifact { function_id: string, source: string, signature: FunctionSignature?,
    imported_function_calls: [SourceMaterializationImportedFunctionCall], imported_library_header_paths:
    [string], resolved_namespace: string, has_hidden_return_parameter: bool, emitted_qualified_name: string,
    c_linkage: bool }
SourceMaterializationFunctionLinkageRequest { function_id: string, qualified_name: string, c_linkage: bool,
    signature: const FunctionSignature* }
SourceMaterializationGlobalLinkageRequest { global_id: string, qualified_name: string, type_id: string,
    emitted_base_type: string, array_extents: [u64], base_const: bool, pointer_depth: size, storage_size: u32? }
SourceMaterializationFunctionTextEditKind = identifier, namespace_qualified_names, local_declaration,
    function_declaration, source_identifier, function_identifier, scoped_msvc_global_names, global_reference
SourceMaterializationFunctionTextEdit { kind: SourceMaterializationFunctionTextEditKind = identifier, target:
    string, replacement: string, function_name: string }
SourceMaterializationFunctionTextRewriteRequest { source: string, typed_function_pointer_parameters: [string],
    imported_function_calls: [SourceMaterializationImportedFunctionCall], edits:
    [SourceMaterializationFunctionTextEdit], namespace_path_mappings: shared_ptr<const
    NamespacePathMappingIndex>, maximum_source_bytes: size = 64U * 1024U * 1024U, maximum_output_bytes: size =
    72U * 1024U * 1024U, maximum_edits: size = 32768U, maximum_edit_text_bytes: size = 8U * 1024U * 1024U,
    maximum_rewrite_work_bytes: size = 512U * 1024U * 1024U }
SourceMaterializationExpressionRoot { name: string, type_id: string, global_declaration: bool }
SourceMaterializationOpaquePointerFact { name: string, pointer_stride: u32, direct_access_width: u32 }
SourceMaterializationFunctionSourceRequest { source: string, function_name: string, target_pointer_size: u32,
    function_namespace: string, member_function: bool, signature: const FunctionSignature*,
    typed_function_pointer_parameters: [string], own_header_path: string, imported_function_calls:
    [SourceMaterializationImportedFunctionCall], expression_roots: [SourceMaterializationExpressionRoot],
    opaque_pointer_facts: [SourceMaterializationOpaquePointerFact], function_type_header_paths: [string],
    callee_header_paths: [string], global_header_paths: [string], imported_library_header_paths: [string],
    implicit_global_integer_names: [string], verified_global_pointer_fallbacks:
    [SourceMaterializationFunctionPointerFallback], verified_global_byte_storage:
    [SourceMaterializationFunctionByteStorage], maximum_source_bytes: size = 64U * 1024U * 1024U,
    maximum_output_bytes: size = 72U * 1024U * 1024U, maximum_include_count: size = 32768U,
    maximum_include_text_bytes: size = 8U * 1024U * 1024U, function_return_pointer_type: string }
SourceMaterializationStringAddress { space: string, offset: u64 }
SourceMaterializationFunctionMarkupText { node_id: u64, element: string_view, emitted_text: string_view,
    statement_id: u64?, originating_addresses: span<const u64>, selectable: bool, parent_id: u64?, varnode_ref:
    u32?, primary_operation_ref: u64?, operation_refs: span<const u64> }
SourceMaterializationFunctionMarkupRequest { source: string_view, search_start: size, statement_search_start:
    size, declaration_search_start: size, function: const FunctionSnapshot*, function_instructions: span<const
    Instruction>, nodes: span<const SourceMaterializationFunctionMarkupText>, instruction_provenance: span<const
    DecompilationInstructionProvenance>, debug_instruction_mappings: span<const
    DecompilationDebugInstructionMapping>, pcode_provenance: span<const DecompilationPcodeOperationProvenance>,
    maximum_source_bytes: size = 16U * 1024U * 1024U, maximum_nodes: size = 250000U,
    maximum_function_instructions: size = 1000000U, maximum_navigation_entries: size = 250000U,
    maximum_output_entries: size = 250000U, maximum_search_work_bytes: size = 512U * 1024U * 1024U }
SourceMaterializationFunctionSymbolCandidate { token: string, entity_id: string, entity_kind:
    SourceMaterializationEntityKind = local, name: string, map_local_declaration: bool, type_id: string? }
SourceMaterializationFunctionSymbolMapRequest { source: string_view, function_name: string_view, candidates:
    span<const SourceMaterializationFunctionSymbolCandidate>, maximum_source_bytes: size = 64U * 1024U * 1024U,
    maximum_candidates: size = 16384U, maximum_candidate_bytes: size = 64U * 1024U, maximum_output_entries: size
    = 250000U, maximum_output_bytes: size = 16U * 1024U * 1024U }
SourceMaterializationFunctionVariableTypeCandidate { token: string, type_id: string }
SourceMaterializationFunctionVarnodeTypeCandidate { create_index: u32, type_id: string }
SourceMaterializationFunctionFieldTokenCandidate { markup_node_id: u64, start_offset: size, end_offset: size,
    name: string, root_type_id: string, field_offset: i64? }
SourceMaterializationFunctionMemberAccessMapRequest { source: string_view, search_start: size, variables:
    span<const SourceMaterializationFunctionVariableTypeCandidate>, markup_nodes: span<const
    DecompilationMarkupNode>, varnode_types: span<const SourceMaterializationFunctionVarnodeTypeCandidate>,
    markup_fields: span<const SourceMaterializationFunctionFieldTokenCandidate>, maximum_source_bytes: size =
    64U * 1024U * 1024U, maximum_candidates: size = 16384U, maximum_candidate_bytes: size = 64U * 1024U,
    maximum_markup_nodes: size = 250000U, maximum_varnode_types: size = 250000U, maximum_type_depth: size =
    128U, maximum_output_entries: size = 250000U, maximum_output_bytes: size = 16U * 1024U * 1024U }
SourceMaterializationTypeDeclarationMapRequest { source: string_view, types: span<const DataTypeDescriptor>,
    context: SourceMaterializationSourceMapContext }
SourceMaterializationNamespaceMapRequest { source: string_view, current_namespace_path: string,
    emitted_namespace_path: string, context: SourceMaterializationSourceMapContext }
SourceMaterializationNamespaceMapTarget { current_namespace_path: string, emitted_namespace_path: string,
    namespace_id: NamespaceId }
SourceMaterializationNamespaceBatchMapRequest { source: string_view, targets: span<const
    SourceMaterializationNamespaceMapTarget>, context: SourceMaterializationSourceMapContext }
SourceMaterializationFunctionDeclarationMapRequest { source: string_view, function: const FunctionSnapshot*,
    signature: const FunctionSignature?*, types: span<const DataTypeDescriptor>, context:
    SourceMaterializationSourceMapContext, search_start: size, comment_signature: const FunctionSignature*,
    include_prototype: bool = true, include_comments: bool = true }
SourceMaterializationComposedMemberLineMapRequest { source: string_view, header: bool, strip_namespace: bool,
    name_space: string_view, maximum_source_bytes: size = 64U * 1024U * 1024U, maximum_lines: size = 1000000U }
SourceMaterializationStructureMethodSelectionRequest { structure_type_id: string_view, candidate_functions:
    span<const FunctionSnapshot>, candidate_parameter_types: span<const DataTypeDescriptor>, maximum_candidates:
    size = 10000U }
SourceMaterializationStructureMethodMemberRequest { structure_type_id: string_view, functions: span<const
    FunctionSnapshot>, maximum_function_count: size = 9000U }
SourceMaterializationGeneratedSourceMemberOwner { member: GeneratedSourceFileMember, file_id: string,
    relative_path: string }
SourceMaterializationStructureMethodFilePlanRequest { structure_type_id: string_view, selected_members:
    span<const GeneratedSourceFileMember>, selected_function_count: size, target_header: GeneratedSourceFile,
    target_implementation: GeneratedSourceFile, member_owners: span<const
    SourceMaterializationGeneratedSourceMemberOwner>, existing_files: span<const GeneratedSourceFile>,
    current_type_header_path: string_view, target_implementation_existed: bool, maximum_function_count: size =
    9000U, maximum_file_mutations: size = 256U }
SourceMaterializationInput { project_id: string, project_revision: u64, target_pointer_size: u32,
    target_wchar_size: u32, builtin_user_operation_names: [string], file_generation: u64, file:
    GeneratedSourceFile, source_identity: SourceFileIdentity, paired_header_relative_path: string,
    include_paired_header: bool = true, dependency_files: [GeneratedSourceFile], types: [DataTypeDescriptor],
    generated_source_files: [GeneratedSourceFile], source_type_names_by_id: unordered_map<string, string>,
    omitted_header_dependencies: unordered_map<string, unordered_set<string>>, globals: [GeneratedGlobalSymbol],
    global_initializers: [SourceMaterializationGlobalInitializer], require_global_initializers: bool, functions:
    [FunctionSnapshot], function_dependencies: [SourceFunctionDependencySnapshot], decompilations:
    [Decompilation], function_artifacts: [SourceMaterializationFunctionArtifact], string_data_addresses:
    [SourceMaterializationStringAddress], additional_include_file_ids: [string], replacement_member:
    GeneratedSourceFileMember?, replacement_source: string, overlay_revision: u64, renderer_version: u32 = 1U,
    include_source_map: bool = true, maximum_input_bytes: u64 = 64U * 1024U * 1024U, maximum_output_bytes: u64 =
    64U * 1024U * 1024U, maximum_map_entries: u64 = 250000U }
SourceMaterializationFunctionSignatureRecoveryRequest { source: string_view, function_name: string_view,
    maximum_source_bytes: size = 64U * 1024U * 1024U }
SourceMaterializationGlobalSymbolMergeRequest { artifact_symbols: map<string, GeneratedGlobalSymbol>,
    project_symbols: span<const Symbol>, maximum_candidates: size = 1000000U }
SourceMaterializationGlobalSymbolIdentityResolutionRequest { requested_ids: span<const string>,
    maximum_requested_ids: size = 4096U, maximum_address_ranges_per_batch: size = 128U,
    maximum_type_ids_per_batch: size = 4096U }
SourceMaterializationGlobalCanonicalIdentityRequest { requested_id: string_view, known_canonical_id:
    string_view, artifact_symbol: GeneratedGlobalSymbol? }
SourceMaterializationGlobalSymbolOverlayRequest { symbol: GeneratedGlobalSymbol& }
SourceMaterializationGlobalShardOwnershipRequest { files_by_shard: map<size, GeneratedSourceFile>,
    maximum_files: size = 200000U, maximum_members: size = 1000000U }
SourceMaterializationGlobalShardPlanRequest { candidate_count: size, existing_member_counts: map<size, size>,
    maximum_candidates: size = 1000000U, maximum_members_per_shard: size = 1000U }
SourceMaterializationAggregatePointerArgument { parameter_index: size, aggregate_type_spelling: string,
    member_pointer_type_spelling: string }
```

### Source generation outputs and refresh plans

```text
SourceMaterializationGlobalInitializerPlan { global_id: string, expression: string, declaration_header_paths:
    [string], dependency_entity_ids: [string], dependency_members: [GeneratedSourceFileMember], comments:
    [string], complete: bool, diagnostics: [string] }
SourceMaterializationFunctionTextRewrite { source: string, has_scoped_msvc_global_names: bool }
SourceMaterializationFunctionSource { source: string, source_body_offset: size,
    function_declaration_search_start: size }
SourceMaterializationFunctionDeclarationRewrite { source: string, changed: bool }
SourceMaterializationFunctionSourceNode { node_id: u64, element: string, range: SourceMaterializationTextRange,
    selectable: bool, parent_id: u64?, operation_refs: [u64], primary_operation_ref: u64?, varnode_ref: u32? }
SourceMaterializationFunctionInstructionMapping { range: SourceMaterializationTextRange, whole_source_extent:
    bool, addresses: [u64] }
SourceMaterializationFunctionCoverageMapping { range: SourceMaterializationTextRange, address: u64 }
SourceMaterializationFunctionMarkupMap { node_locations: map<u64, SourceMaterializationTextRange>,
    address_locations: map<u64, SourceMaterializationTextRange>, statement_locations: map<u64,
    SourceMaterializationTextRange>, function_declaration: SourceMaterializationTextRange?,
    branch_condition_addresses: map<u64, u64>, source_nodes: [SourceMaterializationFunctionSourceNode],
    instruction_mappings: [SourceMaterializationFunctionInstructionMapping], instruction_coverage_mappings:
    [SourceMaterializationFunctionCoverageMapping] }
SourceMaterializationFunctionSymbolMapping { range: SourceMaterializationTextRange, entity_id: string,
    entity_kind: SourceMaterializationEntityKind = local, name: string, edit_target: string, type_id: string? }
SourceMaterializationFunctionFieldMapping { range: SourceMaterializationTextRange, entity_id: string, name:
    string, type_id: string, owner_type_id: string }
SourceMaterializationOutput { files: [SourceMaterializedFile], readiness: SourceMaterializationReadiness =
    current, native_refresh_entities: [string], diagnostics: [string], global_initializers:
    [SourceMaterializationGlobalInitializerPlan] }
SourceMaterializationDependentFunctionPage { function_identities: [string], next_cursor: string?,
    indexed_revision: u64, coverage: SourceDependencyCoverage = unknown }
SourceMaterializationRefreshPlan { function_seeds: [string], dependency_seeds: [SourceEntityDependency],
    physical_file_seeds: [SourceFileIdentity], coverage: SourceDependencyCoverage = unknown }
SourceMaterializationFunctionRefreshRequest { function_id: string }
SourceMaterializationGlobalRefreshRequest { requested_global_id: string, canonical_global_id: string,
    declaration_file: SourceFileIdentity?, dependency_coverage: SourceDependencyCoverage = unknown }
SourceMaterializationFunctionSourcePaths { implementation_relative_path: string, declaration_relative_path:
    string }
SourceMaterializationNamespaceRenamePlan { current_path: string, updated_path: string, unchanged: bool }
SourceMaterializationNamespaceRenameRequest { namespace_id: NamespaceId, current_path: string, requested_name:
    string, selected_header: SourceFileIdentity? }
SourceMaterializationNamespaceRenameRefreshPlan { namespace_id: NamespaceId, rename:
    SourceMaterializationNamespaceRenamePlan, refresh: SourceMaterializationRefreshPlan, project_revision: u64 }
SourceMaterializationImplementationCompositionRequest { function_output: SourceMaterializedFile, global_output:
    SourceMaterializedFile, maximum_output_bytes: size = 144U * 1024U * 1024U, maximum_map_entries: size =
    500'000U, maximum_dependency_entries: size = 500'000U, maximum_included_file_entries: size = 65'536U,
    maximum_preamble_include_count: size = 16'384U, maximum_preamble_include_bytes: size = 8U * 1024U * 1024U }
SourceMaterializationGlobalDefinitionBlock { global_id: string, source: string, namespace_path: string,
    source_start_line: u32, source_map: [SourceMapEntry] }
SourceMaterializationGlobalDefinitionFragments { blocks: [SourceMaterializationGlobalDefinitionBlock],
    include_directives: [string], dependencies: [SourceEntityDependency], included_source_files:
    [SourceFileIdentity], global_linkages: [SourceMaterializationGlobalLinkage], declaration_file:
    SourceFileIdentity, project_revision: u64, readiness: SourceMaterializationReadiness = current,
    dependency_coverage: SourceDependencyCoverage = unknown }
SourceMaterializationGlobalDefinitionCompositionRequest { file: GeneratedSourceFile, fragments:
    [SourceMaterializationGlobalDefinitionFragments], symbol_names: map<string, string, less<>>,
    file_generation: u64, project_revision: u64 }
SourceMaterializationStructureMethodFilePaths { header_relative_path: string, implementation_relative_path:
    string }
SourceMaterializationStructureMethodFilePlan { preflight_header: GeneratedSourceFile, files_to_upsert:
    [GeneratedSourceFile], file_ids_to_remove: [string], superseded_function_header_paths:
    unordered_set<string>, publish_implementation: bool }
SourceMaterializationFunctionSignatureRecovery { signature: FunctionSignature, declaration_name_offset: size,
    declaration_name: string, c_linkage: bool }
SourceMaterializationGlobalSymbolMerge { symbols: map<string, GeneratedGlobalSymbol>, aliases: map<string,
    string> }
SourceMaterializationGlobalSymbolIdentityResolution { symbols: map<string, GeneratedGlobalSymbol> }
SourceMaterializationGlobalShardAssignment { symbol: const GeneratedGlobalSymbol*, shard_index: size }
SourceMaterializationGlobalShardPlan { assignments: [SourceMaterializationGlobalShardAssignment] }
SourceMaterializationGlobalShardOwnership { files_by_shard: map<size, GeneratedSourceFile>, changed_shards:
    set<size> }
```

### Debugger and native library records

```text
SessionId { value: u64 }
ProcessId { value: string }
ThreadId { value: string }
BreakpointId { value: u64 }
WatchpointId { value: u64 }
SessionState = created, launching, attaching, running, stopped, exiting, exited, detached, failed
ExecutionState = unknown, running, stopped, exited
ProcessState = unknown, created, running, stopped, exited, detached
ThreadState = unknown, running, stopped, blocked, exited
Process { id: ProcessId, image: string, command_line: string, state: ProcessState = unknown, exit_code: i64?,
    target_description: string }
Thread { id: ThreadId, name: string, state: ThreadState = unknown, current: bool, instruction_pointer: Address?
    }
ByteOrder = unknown, little, big
Register { name: string, bit_width: u32, general_purpose: bool, instruction_pointer: bool, stack_pointer: bool,
    frame_pointer: bool, flags: bool, vector: bool }
RegisterValue { register_info: Register, raw_value: bytes, byte_order: ByteOrder = unknown }
Module { name: string, path: string, base: Address, size: u64, symbols_loaded: bool }
NativeSourceProvider = pdb
NativeSourceLocation { provider: NativeSourceProvider = pdb, path: string, line: u32, column: u32 }
NativeSourceAddress { instruction: Address, module_base: Address, module_path: string }
NativeVariableScope = locals, arguments, children
NativeVariable { name: string, type: string, value: string, expression: string, child_count: u32, address:
    Address? }
MemoryRegion { start: Address, size: u64, readable: bool, writable: bool, executable: bool, name: string }
MemoryReadResult { start: Address, requested_size: size, bytes: bytes, transferred_size: size }
StackFrame { level: u32, instruction: Address, stack_pointer: Address?, frame_pointer: Address?, function:
    string, module: string, source: string, native_source: NativeSourceLocation?, module_base: Address?,
    module_path: string? }
BreakpointKind = software, hardware, temporary
Breakpoint { id: BreakpointId, kind: BreakpointKind = software, location: Address, enabled: bool, one_shot:
    bool, hit_count: u64, symbol: string }
WatchpointAccess = execute, read, write, read_write
Watchpoint { id: WatchpointId, location: Address, size: u64, access: WatchpointAccess = write, enabled: bool,
    hit_count: u64 }
DebugException { code: u64, location: Address, first_chance: bool, description: string }
StopReasonKind = initial_stop, breakpoint, watchpoint, exception, pause, step_complete, thread_event,
    process_exit, module_event, unknown
StopReason { kind: StopReasonKind = unknown, breakpoint: BreakpointId?, watchpoint: WatchpointId?, thread:
    ThreadId?, exception: DebugException?, description: string }
EventKind = process_output, process_created, process_exited, thread_created, thread_exited, module_loaded,
    module_unloaded, breakpoint_hit, watchpoint_hit, exception, execution_stopped
OutputStream = stdout_stream, stderr_stream
ProcessOutputEvent { stream: OutputStream = stdout_stream, text: string }
ProcessCreatedEvent { process: Process }
ProcessExitedEvent { process: ProcessId, exit_code: i64 }
ThreadCreatedEvent { process: ProcessId, thread: Thread }
ThreadExitedEvent { process: ProcessId, thread: ThreadId, exit_code: i64 }
ModuleLoadedEvent { process: ProcessId, module: Module }
ModuleUnloadedEvent { process: ProcessId, base: Address, name: string }
BreakpointHitEvent { breakpoint: Breakpoint, thread: ThreadId }
WatchpointHitEvent { watchpoint: Watchpoint, thread: ThreadId }
ExceptionEvent { process: ProcessId, thread: ThreadId, exception: DebugException }
ExecutionStoppedEvent { reason: StopReason, state: ExecutionState = stopped }
EventPayload = empty | ProcessOutputEvent | ProcessCreatedEvent | ProcessExitedEvent | ThreadCreatedEvent
    | ThreadExitedEvent | ModuleLoadedEvent | ModuleUnloadedEvent | BreakpointHitEvent | WatchpointHitEvent
    | ExceptionEvent | ExecutionStoppedEvent
DebugEvent { sequence: u64, kind: EventKind = execution_stopped, payload: EventPayload }
LaunchRequest { program: path, arguments: [string], working_directory: path, environment: map<string, string>,
    inherit_environment: bool = true }
AttachRequest { process: ProcessId }
SessionOptions { target_description: string, stop_on_shared_library_events: bool,
    stop_on_first_chance_exceptions: bool = true, stop_on_thread_events: bool, operation_timeout: milliseconds =
    seconds(30) }
SnapshotExecutionBoundaryKind = target_entry, call_instruction, call_return, target_return, frame_complete
SnapshotExecutionStopToken { session_identity: string, epoch: u64, thread: ThreadId, activation_identity: string
    }
SnapshotExecutionStop { token: SnapshotExecutionStopToken, kind: SnapshotExecutionBoundaryKind = target_entry,
    instruction: Address }
RuntimeLibraryInitializationPolicy = automatic, exported_symbol, load_only
RuntimeLibraryLoadErrorCode = invalid_request, library_not_found, access_denied, architecture_mismatch,
    process_unavailable, loader_unavailable, load_failed, initializer_missing, initializer_failed,
    hook_installation_failed, duplicate_conflict, timed_out, process_terminated, debugger_detached, unsupported
RuntimeLibraryLoadFailure { code: RuntimeLibraryLoadErrorCode = unsupported, message: string, remediation:
    string }
RuntimeLibraryLoadRequest { session_id: SessionId, process_id: ProcessId, library_path: path, initialization:
    RuntimeLibraryInitializationPolicy = load_only, initializer_symbol: string? }
RuntimeLibraryLoadResult { session_id: SessionId, process_id: ProcessId, module_base: u64, already_loaded: bool,
    initialized: bool, initializer_status: i32? }
```

### Replay positions and trace scans

```text
Position { sequence: u64, steps: u64 }
PositionRange { first: Position, last: Position }
StopReason = completed, boundary, watchpoint, exception, thread_event, error, unknown
StepResult { position: Position, previous_position: Position, reason: StopReason = unknown, steps_executed: u64,
    instructions_executed: u64 }
TraceInfo { lifetime: PositionRange, process_id: u32, peb_address: u64, thread_count: size, module_count: size,
    exception_count: size, keyframe_count: size }
TraceInstructionRange { start_address: u64, end_address: u64 }
TraceInstructionScanRequest { trace: path, ranges: [TraceInstructionRange], maximum_batch_instructions: u32 =
    16'384U }
TraceInstructionScanSummary { executed_instructions: u64, analyzed_segments: u64, trace_open: nanoseconds,
    replay: nanoseconds }
TraceImageResolutionRequest { trace: path, image_path: path, preferred_image_base: u64 }
```

## SQLite record dictionary

Use this as a logical field map for a new implementation. It summarizes the declared persistent tables, excluding internal SQLite shadow tables, temporary worksets, SQL triggers and secondary indexes. The query chapters describe the access paths that must stay efficient. Equivalent stores may use different physical layouts. A row with a reference to an event or an object often contains only a searchable subset of the domain value.

Each line lists the table, primary key in key order inside parentheses and its remaining columns. A missing primary key list means no explicit primary key in that definition. An FTS row names the indexed text columns. `T` means text, `I` integer, `B` blob and `R` real. Respect text encodings for IDs and unsigned values even in languages with an unsigned SQL driver.

### Program projection

```text
projection_checkpoint (project_id:T)  sequence:I, last_event_id:T, branch_identity:T, log_prefix_identity:T,
    schema_version:I, resolver_version:I, object_manifest_identity:T, symbol_revision_key:T, type_revision_key:T
applied_events (event_id:T)  sequence:I, event_type:T
event_history (project_id:T, event_id:T)  sequence_key:T, created_key:T, aggregate_kind:T, aggregate_id:T,
    event_type:T, schema_version:T, correlation_id:T, causation_id:T, source_service:T, idempotency_key:T,
    payload_length:T, checksum:T, search_text:T, title:T, summary:T, description:T, operation_id:T
event_history_fts_v2 FTS  project_id, event_id, search_text
event_history_fts_v2_keys (project_id:T, event_id:T)
project_metadata (project_id:T)  state:T
projection_runtime_metadata (key:T)  value:T
instructions (entity_id:T)  space:T, address:I, length:I, mnemonic:T, assembly:T, bytes:T, instruction_mask:T,
    flow_kind:I, flow_fallthrough:I, flow_terminal:I, flow_target:I, pcode_count:I, source_service:T
listing_chunk_scopes (project_id:T, space:T, module_id:T, producer_id:T, candidate_id:T, scope_start:T)
    scope_end:T, input_digest:T, decoder_fingerprint:T, object_id:T, object_namespace:T, object_schema:I,
    object_byte_length:T, entry_count:I, publication_id:T
listing_scopes (project_id:T, space:T, module_id:T, producer_id:T, scope_start:T)  scope_start_key:T,
    scope_end:T, scope_version:T, visible:I, provenance:T
listing_chunks (project_id:T, publication_id:T)  candidate_id:T, object_id:T, object_namespace:T,
    object_schema:I, object_byte_length:T, entry_count:I, publication_sequence:T
listing_active_publications (project_id:T, space:T, module_id:T, producer_id:T, candidate_id:T, scope_start:T)
    scope_start_key:T, publication_id:T
listing_instruction_overlays (project_id:T, override_id:T)  space:T, module_id:T, address:T, address_key:T,
    candidate_id:T, base_producer_id:T, base_candidate_id:T, base_publication_id:T, operation:T, active:I,
    is_alternative:I, event_sequence:T, payload:T
listing_scope_row_counts (project_id:T, space:T, scope_start:T)  scope_start_key:T, expanded_rows:I,
    compact_rows:I, candidate_rows:I, instruction_rows:I, function_header_rows:I, data_rows:I, unknown_bytes:I,
    unknown_runs:I, segment_headers:I
listing_rank_dirty_scopes  project_id:T, space:T, scope_start:T, scope_start_key:T
listing_rank_blocks (project_id:T, space:T, block_index:I)  superblock_index:I, expanded_rows:I, compact_rows:I,
    candidate_rows:I
listing_rank_superblocks (project_id:T, space:T, superblock_index:I)  megablock_index:I, expanded_rows:I,
    compact_rows:I, candidate_rows:I
listing_rank_megablocks (project_id:T, space:T, megablock_index:I)  expanded_rows:I, compact_rows:I,
    candidate_rows:I
listing_rank_gigablocks (project_id:T, space:T, gigablock_index:I)  expanded_rows:I, compact_rows:I,
    candidate_rows:I
listing_rank_totals (project_id:T)  expanded_rows:I, compact_rows:I, candidate_rows:I
listing_rank_schema_state (project_id:T)  version:I
listing_rank_backfill_state (project_id:T)  ready:I, queue_initialized:I, completed_scopes:I, total_scopes:I
listing_rank_backfill_scopes (project_id:T, space:T, scope_start:T)  scope_start_key:T
listing_rank_dirty_blocks  project_id:T, space:T, block_index:I
listing_rank_dirty_superblocks  project_id:T, space:T, superblock_index:I
listing_rank_dirty_megablocks  project_id:T, space:T, megablock_index:I
listing_rank_dirty_gigablocks  project_id:T, space:T, gigablock_index:I
functions (entity_id:T)  space:T, entry_address:I, end_address:I, name:T, status:T, source_service:T,
    undefined:I
memory_regions (entity_id:T)  space:T, start_address:I, end_address:I, name:T, readable:I, writable:I,
    executable:I, initialized:I, headers:I, file_backed:I, artifact_range_state:I, artifact_range_start:T,
    artifact_range_length:T, provenance:T, content_object_id:T, content_object_namespace:T,
    content_object_schema_version:I, content_object_byte_length:T
symbols (entity_id:T)  space:T, address:I, name:T, namespace:T, namespace_id:T, priority:I, kind:T, source:T,
    global_search_text:T, comment:T, source_name:T, source_name_base:T, source_name_suffix:I
global_symbol_names (entity_id:T)  name:T, source_name:T, source_name_base:T, source_name_suffix:I, space:T,
    address:I
listing_bookmarks (project_id:T, bookmark_id:T)  entry_id:T, address_space:T, address:T, color:T, comment:T,
    name:T, category:T, last_modified:I, source:T, search_text:T
listing_bookmark_search_fts FTS  project_id, bookmark_id, search_text
symbol_search_fts FTS  name, global_text
analysis_runs (run_id:T)  status:T, sequence:I
data_objects (entity_id:T)  space:T, start_address:T, start_key:T, end_address:T, end_key:T, type_state:I,
    type:T, display:T, value_state:I, value:T, read_only:I, aligned:I, string_value:I, selection:I, provenance:T
data_object_string_search_fts FTS  display, value
data_types (entity_id:T)  name:T, kind:T, size:I, payload:T, revision:I
project_namespaces (project_id:T, namespace_id:T)  original_path:T, current_path:T, leaf_name:T, source_path:T,
    revision:I
generated_source_files (project_id:T, file_id:T)  relative_path:T, kind:T, order_mode:T, sort_key:T,
    group_by_namespace:I, revision:I, payload:T, event_id:T, sequence_key:T
current_generated_source_members (project_id:T, entity_kind:T, entity_id:T, role:T)  file_id:T, ordinal:I
data_type_search_documents (project_id:T, result_id:T)  type_id:T, event_id:T, category:T, name:T, namespace:T,
    namespace_id:T, parent_name:T, type_path:T, field_type_id:T, search_text:T
data_type_search_page_documents (project_id:T, result_id:T)  type_id:T, category:T, created_key:T
data_type_search_category_counts (project_id:T, category:T)  document_count:I
data_type_search_page_state (project_id:T)  version:I
data_type_search_fts FTS  search_text
current_entity_events (project_id:T, aggregate_kind:T, entity_id:T)  event_id:T, sequence_key:T, created_key:T
function_current_by_entry (project_id:T, space:T, entry_key:T, entity_id:T)  end_key:T, event_id:T,
    sequence_key:T
function_current_by_range (project_id:T, entity_id:T, range_ordinal:I)  space:T, start_key:T, end_key:T,
    event_id:T, sequence_key:T
function_current_prototypes (project_id:T, entity_id:T)  signature_id:T, event_id:T, sequence_key:T
current_type_references (project_id:T, owner_kind:T, owner_id:T, type_id:T)
function_current_by_name (project_id:T, entity_id:T)  name:T, namespace:T, namespace_id:T, external:I,
    is_undefined:I, event_id:T, sequence_key:T
instruction_current_by_address (project_id:T, space:T, address_key:T)  entity_id:T, event_id:T, sequence_key:T
reference_address_spaces (space_id:I)  name:T
references_projection  set_id:T, entity_id:T, producer_id:T, resource_scope:T, producer_version:T,
    read_set_fingerprint:T, source_space_id:I, source_address:T, source_address_key:B, target_space_id:I,
    target_address:T, target_address_key:B, target_entity:T, operand_index:T, kind:T, primary_reference:I,
    source_reference:I, flow_override_present:I, flow_override_space:T, flow_override_address:T,
    flow_override_kind:T, flow_override_target_present:I, flow_override_target_space:T,
    flow_override_target_address:T, stack_offset:T, external:I, entry_point:I, access:T, provenance:T, origin:T,
    location_kind:T, offset_present:I, reference_offset:T, shift_present:I, reference_shift:T, location_name:T,
    order_sequence:I, order_index:I
reference_scope_heads (producer_id:T, resource_scope:T)  active_set_id:T
reference_set_parts (set_id:T, part_index:I)  producer_id:T, resource_scope:T, producer_version:T,
    read_set_fingerprint:T, part_count:I, row_count:I, payload_sha256:T
```

### Durable queues

```text
runtime_schema_versions (component:T)  version:I
runtime_queues (queue_name:T)  concurrency_limit:I, enabled:I, revision:I
queue_batches (batch_id:I)  session_id:T, target_revision:I, state:T, created_at_ms:I, released_at_ms:I
queue_sessions (session_id:T)  heartbeat_at_ms:I, active:I
runtime_task_claim_batches (batch_id:I)  queue_name:T, task_kind:T, session_id:T, lease_owner:T, worker_slot:I,
    work_unit_budget:I, work_units:I, lease_expires_at_ms:I, created_at_ms:I
runtime_tasks (task_id:I)  queue_name:T, task_kind:T, deduplication_key:T, function_identity:T, task_name:T,
    payload_json:T, input_fingerprint:T, requested_revision:I, status:T, priority:I, gate_batch_id:I,
    attempt_count:I, lease_owner:T, lease_expires_at_ms:I, retry_at_ms:I, created_at_ms:I, updated_at_ms:I,
    started_at_ms:I, completed_at_ms:I, result_key:T, last_error:T, operation_id:T, traceparent:T,
    parameters_hash:T, parameters_json:T, initial_payload_json:T, restart_payload_json:T, current_run_id:I,
    active_run_id:I, parent_task_id:I, persistent:I, paused:I, pause_requested:I, progress_completed:I,
    progress_total:I
runtime_task_claim_batch_members (task_id:I)  batch_id:I, started_at_ms:I
runtime_task_runs (run_id:I)  task_id:I, function_identity:T, parameters_hash:T, input_fingerprint:T,
    requested_revision:I, status:T, attempt_count:I, estimated_work_units:I, retry_at_ms:I, created_at_ms:I,
    updated_at_ms:I, started_at_ms:I, completed_at_ms:I, result_key:T, last_error:T, operation_id:T,
    traceparent:T
runtime_task_search_fts FTS  search_text
runtime_task_queue_counts (queue_name:T)  pending_count:I, running_count:I, retry_wait_count:I,
    completed_count:I, failed_count:I, cancelled_count:I, superseded_count:I, paused_count:I,
    source_refresh_retry_wait_count:I
```

### Artifact and dependency records

```text
function_artifacts (function_identity:T)  input_fingerprint:T, project_revision:I, source_task_id:I,
    source_task_run_id:I, schema_version:I, artifact_json:T, cfg_json:T, dfg_json:T, inferred_prototype_json:T,
    digest:T, global_dependency_inputs_json:T, updated_at_ms:I
function_artifact_source_map_kinds (function_identity:T, map_kind:I)  entry_count:I
function_artifact_source_map_entries (function_identity:T, map_kind:I, entry_ordinal:I)  payload_json:T
function_artifact_work_metrics (project_id:T, function_identity:T)  source_line_count:I, updated_at_ms:I
dependency_coverage (project_id:T, function_identity:T)  input_fingerprint:T, project_revision:I, coverage:T
function_dependencies (project_id:T, function_identity:T, entity_kind:T, entity_id:T, facet:T, relation:T,
    site_identity:T)  input_fingerprint:T
source_file_state (project_id:T, source_id:T)  relative_path:T, generation:I, project_revision:I,
    content_digest:T, dependency_coverage:T, publication_state:T, updated_at_ms:I, artifact_metadata_json:T,
    artifact_owner_id:T, artifact_part_index:I
source_file_maps (project_id:T, source_id:T, generation:I)  entry_count:I, payload:T
source_file_map_entry_offsets (project_id:T, source_id:T, generation:I, entry_ordinal:I)  payload_offset:I,
    payload_length:I, entity_kind:I, range_role:I, entity_id:T, owner_id:T, start_line:I, start_column:I,
    end_line:I, end_column:I, has_edit_target:I
source_file_function_linkages (project_id:T, source_id:T, function_id:T)  generation:I, qualified_name:T,
    link_name:T, c_linkage:I, diagnostic:T
source_file_global_linkages (project_id:T, source_id:T, global_id:T)  generation:I, qualified_name:T,
    link_name:T, diagnostic:T
source_file_dependencies (project_id:T, source_id:T, edge_kind:T, entity_kind:T, entity_id:T, facet:T,
    target_source_id:T)
source_file_index_summary (project_id:T)  pending_files:I, incomplete_files:I
dependency_access_sites (project_id:T, function_identity:T, site_identity:T)  root_identity:T,
    resolved_leaf_type_identity:T, source_ordinal:I
dependency_path_segments (project_id:T, function_identity:T, site_identity:T, ordinal:I)  segment_kind:T,
    field_identity:T, array_index:T, resolved_type_identity:T
dependency_project_coverage (singleton:I)  indexed_revision:I, total_functions:I, complete_functions:I,
    status:T, updated_at_ms:I, artifact_ready_functions:I
dependency_backfill_functions (project_id:T, function_identity:T)  input_fingerprint:T, status:T,
    updated_at_ms:I, last_seen_project_revision:I, artifact_fingerprint:T
dependency_backfill_state (project_id:T)  extractor_version:I, project_revision:I, cursor_last_modified_at:I,
    cursor_function_identity:T, total_functions:I, automatic_admission_count:I, enumeration_complete:I,
    registry_initialized:I, lease_owner:T, lease_expires_at_ms:I, updated_at_ms:I
dependency_global_symbol_migration (project_id:T)  cursor_function_identity:T, complete:I, updated_at_ms:I
source_refresh_worklist (project_id:T, task_id:I, run_id:I, item_kind:T, function_identity:T, source_id:T)
```

## RPC method and payload dictionary

This is a compact transcription of the checked-in [Python wire schema](../runtime/rpc/python/schema/rpc_contract.json) paired with the server's [dispatch metadata](../runtime/rpc/protocol/methods.cppm). It specifies client-side shapes for this snapshot. It is possible for an implementation to return additional diagnostics, require narrower limits, or accept alternate input forms. Use the behavior chapters for operational constraints. Record names here are local type aliases. Only field names and method strings go on the wire. Structurally identical records share one alias. For example, the empty parameter object appears under `debug_capabilities_params` even on unrelated calls. This implies no dependency on debugger state.

Each line gives the method, gate, parameter shape and result shape. **R** permits a shared read lock. **X** is an exclusive handler with no automatic project-write notification. **W** emits write completion on success. **W+** also invokes the generated-source hook. **D** uses debugger prefix dispatch outside the direct catalog. **P** is the separate notification poll. These letters describe dispatch policy only. For example an X handler can enqueue work.

```text
analysis/catalog  R  debug_capabilities_params -> [analysis_catalog_result_item]
analysis/start  W  analysis_start_params -> analysis_start_result

cfg/get  X  cfg_get_params -> cfg_get_result

debug/attach  X  debug_attach_params -> debug_launch_result
debug/capabilities  D  debug_capabilities_params -> debug_capabilities_result
debug/launch  X  debug_launch_params -> debug_launch_result
debug/pcodeSnapshot/launch  X  debug_pcode_snapshot_launch_params -> debug_launch_result
debug/processes  D  debug_capabilities_params -> [debug_processes_result_item]
debug/session/breakpoint/enable  D  debug_session_breakpoint_enable_params ->
    debug_session_breakpoint_enable_result
debug/session/breakpoint/remove  D  debug_session_breakpoint_remove_params ->
    debug_session_breakpoint_remove_result
debug/session/breakpoints  D  debug_session_breakpoints_params -> [debug_session_breakpoints_result_item]
debug/session/breakpoints/set  D  ({ addresses: [string], breakpoints?: null, groupId: string, sessionId: string
    } | { addresses?: null, breakpoints: [debug_session_breakpoints_set_params_variant_2_breakpoints_item],
    groupId: string, sessionId: string }) -> [debug_session_breakpoints_set_result_item]
debug/session/close  D  debug_session_close_params -> debug_session_close_result
debug/session/continue  D  debug_session_continue_params -> debug_session_close_result
debug/session/events  D  debug_session_events_params ->
    [(notifications_next_result_events_item_variant_3_params_variant_3_event |
    debug_session_events_result_item_variant_2)]
debug/session/frame/evaluate  D  debug_session_frame_evaluate_params ->
    debug_session_frame_variables_result_item
debug/session/frame/variables  D  debug_session_frame_variables_params ->
    [debug_session_frame_variables_result_item]
debug/session/library/load  D  debug_session_library_load_params -> debug_launch_result_runtime_library
debug/session/memory/read  D  debug_session_memory_read_params -> debug_session_memory_read_result
debug/session/memory/regions  D  debug_session_memory_regions_params ->
    [debug_session_memory_regions_result_item]
debug/session/memory/write  D  debug_session_memory_write_params -> debug_session_close_result
debug/session/modules  D  debug_session_modules_params -> [debug_session_modules_result_item]
debug/session/pause  D  debug_session_pause_params ->
    notifications_next_result_events_item_variant_3_params_variant_1_stop_reason
debug/session/registers  D  { sessionId: string, threadId?: string } -> [debug_session_registers_result_item]
debug/session/source/resolve  D  debug_session_source_resolve_params ->
    [debug_session_source_resolve_result_item]
debug/session/stackTrace  D  { maximumFrames?: integer, sessionId: string, threadId?: string } ->
    [debug_session_stack_trace_result_item]
debug/session/state  D  debug_session_state_params -> debug_session_state_result
debug/session/step  D  debug_session_step_params ->
    (notifications_next_result_events_item_variant_3_params_variant_1_stop_reason |
    debug_session_step_result_variant_2)
debug/session/stepLine  D  debug_session_step_line_params -> debug_session_step_line_result
debug/session/symbol/resolve  D  debug_session_symbol_resolve_params -> debug_session_symbol_resolve_result
debug/session/thread/select  D  debug_session_thread_select_params -> debug_session_thread_select_result
debug/session/threads  D  debug_session_threads_params -> [debug_session_threads_result_item]
debug/session/trace/continue  D  debug_session_trace_continue_params -> debug_session_step_result_variant_2
debug/session/trace/info  D  debug_session_trace_info_params -> debug_trace_open_result_trace
debug/session/trace/position  D  debug_session_trace_position_params ->
    debug_trace_open_result_trace_first_position
debug/session/trace/seek  D  debug_session_trace_seek_params -> debug_trace_open_result_trace_first_position
debug/session/trace/step  D  debug_session_trace_step_params -> debug_session_step_result_variant_2
debug/session/trace/watchpoint  D  debug_session_trace_watchpoint_params -> debug_session_step_result_variant_2
debug/session/watchpoint/add  D  debug_session_watchpoint_add_params -> debug_session_watchpoints_result_item
debug/session/watchpoint/enable  D  debug_session_watchpoint_enable_params ->
    debug_session_watchpoint_enable_result
debug/session/watchpoint/remove  D  debug_session_watchpoint_remove_params ->
    debug_session_watchpoint_remove_result
debug/session/watchpoints  D  debug_session_watchpoints_params -> [debug_session_watchpoints_result_item]
debug/sessions  D  debug_capabilities_params -> [debug_sessions_result_item]
debug/trace/open  D  debug_trace_open_params -> debug_trace_open_result

decompiler/get  X  decompiler_get_params -> decompiler_get_result

events/facets  R  debug_capabilities_params -> events_facets_result
events/get  R  events_get_params -> (null | events_get_result_variant_2)
events/list  R  events_list_params -> events_list_result

function/dependencies  X  function_dependencies_params -> [string]
function/dependents  R  function_dependents_params -> function_dependents_result
function/get  X  function_get_params -> function_get_result
function/prototype/search  X  function_prototype_search_params -> function_prototype_search_result
function/prototype/set  W+  function_prototype_set_params -> function_prototype_set_result
function/reports/generate  X  function_reports_generate_params -> function_reports_generate_result_2
function/resolveAddress  R  function_resolve_address_params -> (null | workspace_load_result_functions_item)

global/get  R  global_get_params -> global_get_result

highPcode/get  X  high_pcode_get_params -> high_pcode_get_result

instruction/delete  W  instruction_delete_params -> instruction_delete_result
instruction/override  W+  instruction_override_params -> instruction_override_result

instructions/get  X  instructions_get_params -> instructions_get_result

listing/bookmark/create  W  listing_bookmark_create_params ->
    listing_range_result_entries_item_variant_1_bookmark
listing/bookmark/delete  W  listing_bookmark_delete_params -> listing_bookmark_delete_result
listing/bookmark/get  R  listing_bookmark_get_params -> listing_range_result_entries_item_variant_1_bookmark
listing/bookmark/update  W  listing_bookmark_update_params ->
    listing_range_result_entries_item_variant_1_bookmark
listing/bookmarks  R  listing_bookmarks_params -> listing_bookmarks_result
listing/breakpoint/set  W  listing_breakpoint_set_params -> (null |
    listing_range_result_entries_item_variant_1_breakpoint)
listing/breakpoints  R  debug_capabilities_params -> [listing_range_result_entries_item_variant_1_breakpoint]
listing/data/setType  W  listing_data_set_type_params -> function_prototype_set_result
listing/edges  R  listing_edges_params -> listing_edges_result
listing/info  R  listing_info_params -> listing_info_result
listing/range  R  listing_range_params -> listing_range_result
listing/resolvePosition  R  listing_resolve_position_params -> listing_resolve_position_result
listing/resolvePositions  R  listing_resolve_positions_params -> listing_resolve_positions_result
listing/settings/get  R  debug_capabilities_params -> listing_info_result_settings
listing/settings/set  W  listing_info_result_settings -> listing_info_result_settings
listing/xrefs  R  listing_xrefs_params -> listing_xrefs_result

notifications/next  P  notifications_next_params -> notifications_next_result

pcodeSnapshot/test  X  pcode_snapshot_test_params -> pcode_snapshot_test_result_2

project/close  W  debug_capabilities_params -> workspace_load_result_project
project/create  W  project_create_params -> workspace_load_result_project
project/migrate  W  project_migrate_params -> project_migrate_result
project/migrationFormats  R  debug_capabilities_params -> project_migration_formats_result_2
project/status  R  debug_capabilities_params -> workspace_load_result_project

runtimePatch/createTests  W  runtime_patch_create_tests_params -> runtime_patch_create_tests_result_2
runtimePatch/editFunction  W  runtime_patch_edit_function_params -> runtime_patch_edit_function_result_2

search/delete  W  search_delete_params -> search_delete_result
search/global  X  search_global_params -> search_global_result

source/collectStructureMethods  W+  source_collect_structure_methods_params -> { candidateFunctionCount:
    integer, changedFiles: [string], entityId: string, functionCount: integer, indexCoverage: "unknown" |
    "partial" | "complete", invalidatedFiles: [string], publicationPending?: bool, removedFiles: [string],
    skippedFunctionCount: integer, sourceVersion: integer }
source/dependents  R  source_dependents_params -> source_dependents_result
source/entity/location/set  W+  source_entity_location_set_params -> { changedFiles: [string], entityId: string,
    fileId?: string, invalidatedFiles: [string], publicationPending?: bool, removedFiles: [string],
    sourceVersion: integer }
source/file/get  R  source_file_get_params -> source_file_get_result
source/file/layout/set  W+  source_file_layout_set_params -> { changedFiles: [string], entityId: string, fileId:
    string, invalidatedFiles: [string], publicationPending?: bool, removedFiles: [string], revision: integer,
    sourceVersion: integer }
source/file/search  R  source_file_search_params -> source_file_search_result
source/map  R  source_map_params -> source_map_result
source/refreshEntity  W+  source_refresh_entity_params -> function_prototype_set_result
source/renameNamespace  W+  source_rename_namespace_params -> function_prototype_set_result
source/renameSymbol  W+  source_rename_symbol_params -> function_prototype_set_result
source/resolveAddress  R  source_resolve_address_params -> (null | source_resolve_address_result_variant_2)
source/resolveSymbol  R  source_resolve_symbol_params -> (null | source_resolve_symbol_result_variant_2)
source/setBitFieldSize  W+  source_set_bit_field_size_params -> function_prototype_set_result
source/setComment  W+  source_set_comment_params -> function_prototype_set_result
source/setEnumValue  W+  source_set_enum_value_params -> function_prototype_set_result
source/setSymbolType  W+  source_set_symbol_type_params -> function_prototype_set_result
source/tree  X  source_tree_params -> workspace_initialize_result
source/tree/status  X  debug_capabilities_params -> workspace_initialize_result_generation

symbol/references  X  symbol_references_params -> [symbol_references_result_item]

taskQueue/control  W  task_queue_control_params -> task_queue_control_result
taskQueue/enqueueFunctions  W  task_queue_enqueue_functions_params -> task_queue_enqueue_functions_result
taskQueue/enqueueSourceFilePage  W  task_queue_enqueue_source_file_page_params ->
    task_queue_enqueue_source_file_page_result
taskQueue/list  R  task_queue_list_params -> task_queue_list_result
taskQueue/regenerateAllFunctionAssembly  W+  debug_capabilities_params ->
    task_queue_regenerate_all_function_assembly_result
taskQueue/regenerateAllSources  W  debug_capabilities_params -> task_queue_regenerate_all_sources_result
taskQueue/runs  R  task_queue_runs_params -> task_queue_runs_result
taskQueue/startDecompileAll  W  debug_capabilities_params -> task_queue_start_decompile_all_result
taskQueue/status  R  debug_capabilities_params -> task_queue_status_result

traceAnalysis/collect  X  trace_analysis_collect_params -> trace_analysis_collect_result
traceAnalysis/executePlan  X  trace_analysis_execute_plan_params -> trace_analysis_collect_result
traceAnalysis/task  X  trace_analysis_task_params -> trace_analysis_collect_result

traceRecorder/processes  X  debug_capabilities_params -> trace_recorder_processes_result
traceRecorder/providers  X  trace_recorder_providers_params -> trace_recorder_providers_result
traceRecorder/start  X  trace_recorder_start_params -> trace_recorder_start_result
traceRecorder/status  X  trace_recorder_status_params -> trace_recorder_start_result
traceRecorder/stop  X  trace_recorder_stop_params -> trace_recorder_start_result
traceRecorder/targets  X  debug_capabilities_params -> trace_recorder_targets_result
traceRecorder/validate  X  trace_recorder_validate_params -> trace_recorder_validate_result

traceTestSnapshot/create  W  trace_test_snapshot_create_params -> trace_test_snapshot_create_result
traceTestSnapshot/createAll  W  trace_test_snapshot_create_all_params -> trace_test_snapshot_create_result

type/create  W+  type_create_params -> type_create_result
type/delete  W+  type_delete_params -> type_create_result
type/get  R  type_get_params -> type_get_result
type/impact  R  type_impact_params -> type_create_result_impact
type/update  W+  type_update_params -> type_create_result

types/get  R  types_get_params -> [types_get_result_item]
types/reports/generate  X  types_reports_generate_params -> types_reports_generate_result

workspace/initialize  W  workspace_initialize_params -> workspace_initialize_result
workspace/load  X  workspace_load_params -> workspace_load_result
```

### Notification parameters

```text
source/changed  notifications_next_result_events_item_variant_1_params
rpc/writeCompleted  notifications_next_result_events_item_variant_2_params
debug/event  (notifications_next_result_events_item_variant_3_params_variant_1 | notifications_next_result_events_item_variant_3_params_variant_2 | notifications_next_result_events_item_variant_3_params_variant_3)
analysis/progress  notifications_next_result_events_item_variant_4_params
project/migrationProgress  notifications_next_result_events_item_variant_5_params
```

### Record notation and definitions

A question mark after a field name means the member can be absent. A literal `null` is a value. Square brackets enclose the array element shape. A vertical bar separates alternatives. Quoted strings are literal choices. `*` permits extra keys with the given value shape. Otherwise a record is closed in the client schema. `integer` preserves a whole number, `number` permits a fractional value and `bool` stands for a JSON boolean. Keep numeric strings as strings. The dictionary expands aliases and retains every record reachable from the calls and notifications. The built-in `anyJSON` permits any JSON value.

#### Analysis, control flow and addresses

```text
analysis_catalog_result_item = { defaultEnabled: bool, description: string, detail: string, id: string, name:
    string, settings: [analysis_catalog_result_item_settings_item] }
analysis_catalog_result_item_settings_item = { defaultValue: (string | integer | bool), description: string, id:
    string, kind: "number" | "checkbox" | "select" | "text", label: string, options?: [string] }
analysis_start_params = { analyzerIds: [string], settings: analysis_start_params_settings }
analysis_start_params_settings = { *: analysis_start_params_settings_additional_value }
analysis_start_params_settings_additional_value = { *: (string | integer | bool) }
analysis_start_result = { analysisId: string, events: [analysis_start_result_events_item], status: "queued" |
    "running", taskId: integer }
analysis_start_result_events_item = { analyzerId: string, message: string, phase: "started" | "progress" |
    "completed" | "skipped" | "disabled" | "failed" }
cfg_get_params = { functionId: string }
cfg_get_result = { blocks: [cfg_get_result_blocks_item], edges: [cfg_get_result_edges_item], entryBlockId:
    string, functionId: string, version: integer }
cfg_get_result_blocks_item = { end: string, functionId: string, id: string, instructionCount: integer, isEntry:
    bool, start: string }
cfg_get_result_edges_item = { from: string, id: string, kind: "call" | "unconditional" | "return" |
    "conditional-true" | "conditional-false", label?: string, to: string }
```

#### Debugging and decompilation

```text
debug_attach_params = { operationTimeoutMs?: integer, processId: string, runtimePatchPath?: string,
    stopOnFirstChanceExceptions?: bool, targetDescription?: string }
debug_capabilities_params = {  }
debug_capabilities_result = { liveAvailable: bool, liveDiagnostic: string, maximumMemoryRead: integer,
    sessionLimit: integer, traceAvailable: bool, traceDiagnostic: string }
debug_launch_params = { arguments?: [string], environment?: debug_launch_params_environment,
    inheritEnvironment?: bool, operationTimeoutMs?: integer, program: string, runtimePatchPath?: string,
    stopOnFirstChanceExceptions?: bool, targetDescription?: string, workingDirectory?: string }
debug_launch_params_environment = { *: string }
debug_launch_result = { process: debug_processes_result_item, runtimeLibrary?:
    debug_launch_result_runtime_library, session: debug_sessions_result_item }
debug_launch_result_runtime_library = { alreadyLoaded: bool, initialized: bool, initializerStatus?: integer,
    moduleBase: string, processId: string, sessionId: string }
debug_pcode_snapshot_launch_params = { functionId: string, snapshotPath: string }
debug_processes_result_item = { commandLine: string, exitCode?: integer, id: string, image: string, state:
    "unknown" | "running" | "created" | "stopped" | "exited" | "detached", targetDescription: string }
debug_session_breakpoint_enable_params = { breakpointId: integer, enabled: bool, sessionId: string }
debug_session_breakpoint_enable_result = { breakpointId: integer, enabled: bool }
debug_session_breakpoint_remove_params = { breakpointId: integer, sessionId: string }
debug_session_breakpoint_remove_result = { breakpointId: integer, removed: bool }
debug_session_breakpoints_params = { sessionId: string }
debug_session_breakpoints_result_item = { address: string, enabled: bool, hitCount: integer, id: integer,
    oneShot: bool, owners: [string] }
debug_session_breakpoints_set_params_variant_2_breakpoints_item = { address: string, oneShot?: bool }
debug_session_breakpoints_set_result_item = { address: string, groupId: string, id: integer, oneShot?: bool,
    verified: bool }
debug_session_close_params = { action?: "detach" | "terminate" | "close", sessionId: string }
debug_session_close_result = { action?: string, closed?: bool, enabled?: bool, removed?: bool, running?: bool,
    selected?: bool, sessionId: string, threadId?: string, writtenSize?: integer }
debug_session_continue_params = { sessionId: string }
debug_session_events_params = { maximumEvents?: integer, sessionId: string }
debug_session_events_result_item_variant_2 = { kind: string, result:
    (notifications_next_result_events_item_variant_3_params_variant_1 |
    notifications_next_result_events_item_variant_3_params_variant_2) }
debug_session_frame_evaluate_params = { expression: string, frameLevel: integer, sessionId: string, threadId:
    string }
debug_session_frame_variables_params = { expression?: string, frameLevel: integer, scope?: "locals" |
    "arguments" | "children", sessionId: string, threadId: string }
debug_session_frame_variables_result_item = { address?: string, childCount: integer, expression: string, name:
    string, type: string, value: string }
debug_session_library_load_params = { initializerSymbol?: string, libraryPath: string, sessionId: string }
debug_session_memory_read_params = { address: string, sessionId: string, size: integer }
debug_session_memory_read_result = { address: string, complete: bool, hexBytes: string, requestedSize: integer,
    transferredSize: integer }
debug_session_memory_regions_params = { sessionId: string }
debug_session_memory_regions_result_item = { executable: bool, name: string, readable: bool, size: integer,
    start: string, writable: bool }
debug_session_memory_write_params = { address: string, hexBytes: string, sessionId: string }
debug_session_modules_params = { sessionId: string }
debug_session_modules_result_item = { base: string, name: string, path: string, size: integer, symbolsLoaded:
    bool }
debug_session_pause_params = { sessionId: string }
debug_session_registers_result_item = { bitWidth: integer, byteOrder?: "unknown" | "little" | "big", flags:
    bool, framePointer: bool, generalPurpose: bool, hexBytes?: string, instructionPointer: bool, name: string,
    stackPointer: bool, vector: bool }
debug_session_source_resolve_params = { line: integer, moduleBase?: string, path: string, sessionId: string }
debug_session_source_resolve_result_item = { instruction: string, moduleBase: string, modulePath: string }
debug_session_stack_trace_result_item = { framePointer?: string, function: string, instruction: string, level:
    integer, module: string, moduleBase?: string, modulePath?: string, nativeSource?:
    debug_session_stack_trace_result_item_native_source, source: string, stackPointer?: string }
debug_session_stack_trace_result_item_native_source = { column: integer, line: integer, path: string, provider:
    string }
debug_session_state_params = { sessionId: string }
debug_session_state_result = { continuationActive?: bool, currentThreadId?: string, instructionPointer?: string,
    pcodeInstructionAddress?: string, pcodeOperationIndex?: integer, pcodeSourceLine?: integer,
    pcodeSourcePath?: string, process?: debug_processes_result_item, session: debug_sessions_result_item,
    tracePosition?: debug_trace_open_result_trace_first_position }
debug_session_step_line_params = { addresses: [string], maximumInstructions?: integer, sessionId: string }
debug_session_step_line_result = { instructionsExecuted: integer, lineChanged: bool, reason:
    notifications_next_result_events_item_variant_3_params_variant_1_stop_reason }
debug_session_step_params = { action?: "into" | "over" | "out" | "forward" | "back", count?: integer,
    granularity?: "instruction" | "operation" | "sourceLine", sessionId: string, sourceLevel?: bool }
debug_session_step_result_variant_2 = { instructionsExecuted: integer, position:
    debug_trace_open_result_trace_first_position, previousPosition:
    debug_trace_open_result_trace_first_position, reason: "unknown" | "error" | "completed" | "watchpoint" |
    "exception" | "threadEvent" | "boundary", stepsExecuted: integer }
debug_session_symbol_resolve_params = { name: string, sessionId: string }
debug_session_symbol_resolve_result = { address: string, name: string }
debug_session_thread_select_params = { sessionId: string, threadId: string }
debug_session_thread_select_result = { selected: bool, threadId: string }
debug_session_threads_params = { sessionId: string }
debug_session_threads_result_item = { current: bool, id: string, instructionPointer?: string, name: string,
    state: "unknown" | "running" | "stopped" | "exited" | "blocked" }
debug_session_trace_continue_params = { direction?: "forward" | "backward", sessionId: string }
debug_session_trace_info_params = { sessionId: string }
debug_session_trace_position_params = { sessionId: string }
debug_session_trace_seek_params = { sequence: string, sessionId: string, steps: string }
debug_session_trace_step_params = { count?: integer, direction?: "forward" | "backward", sessionId: string }
debug_session_trace_watchpoint_params = { access?: "read" | "write" | "execute" | "readWrite", address: string,
    direction?: "forward" | "backward", sessionId: string, size?: integer }
debug_session_watchpoint_add_params = { access?: "read" | "write" | "execute" | "readWrite", address: string,
    name?: string, sessionId: string, size?: integer }
debug_session_watchpoint_enable_params = { enabled: bool, sessionId: string, watchpointId: integer }
debug_session_watchpoint_enable_result = { enabled: bool, watchpointId: integer }
debug_session_watchpoint_remove_params = { sessionId: string, watchpointId: integer }
debug_session_watchpoint_remove_result = { removed: bool, watchpointId: integer }
debug_session_watchpoints_params = { sessionId: string }
debug_session_watchpoints_result_item = { access: "read" | "write" | "execute" | "readWrite", address: string,
    enabled: bool, hitCount?: integer, id: integer, name?: string, size: integer }
debug_sessions_result_item = { kind: "live" | "trace", sessionId: string, state: "failed" | "running" |
    "created" | "launching" | "attaching" | "stopped" | "exiting" | "exited" | "detached" }
debug_trace_open_params = { tracePath: string }
debug_trace_open_result = { session: debug_sessions_result_item, trace: debug_trace_open_result_trace }
debug_trace_open_result_trace = { exceptionCount: integer, firstPosition:
    debug_trace_open_result_trace_first_position, keyframeCount: integer, lastPosition:
    debug_trace_open_result_trace_first_position, moduleCount: integer, pebAddress: string, processId: integer,
    threadCount: integer }
debug_trace_open_result_trace_first_position = { sequence: string, steps: string }
decompiler_get_params = { functionId: string }
decompiler_get_result = { functionId: string, language: string, source: string, status?: "queued", version:
    integer }
```

#### Events and functions

```text
events_facets_result = { kinds: [string], sources: [string], targetKinds: [string] }
events_get_params = { eventId: string, snapshotSequence: string }
events_get_result_variant_2 = { aggregateId: string, aggregateKind: string, causationId: (null | string),
    checksum: integer, correlationId: string, detailsAvailability: "unsupported" | "available" | "partial",
    eventId: string, eventType: string, fields: [events_get_result_variant_2_fields_item], idempotencyKey:
    string, occurredAtMilliseconds: string, payloadBytes: string, payloadComplete: bool, payloadEncoding:
    "recode-fields-v1" | "opaque", payloadTransferEncoding: "utf8" | "base64", rawPayload: string,
    schemaVersion: integer, sequence: string, source: string, summary: events_list_result_items_item }
events_get_result_variant_2_fields_item = { key: string, value: string }
events_list_params = { beforeSequence?: string, fromMilliseconds?: string, kind?: string, operationId?: string,
    pageSize?: integer, query?: string, snapshotSequence?: string, source?: string, targetId?: string,
    targetKind?: string, toMilliseconds?: string }
events_list_result = { items: [events_list_result_items_item], nextSequence: (null | string), pageSize: integer,
    snapshotSequence: string }
events_list_result_items_item = { aggregateKind: string, description: string, eventId: string, kind: string,
    occurredAtMilliseconds: string, operationId: (null | string), payloadBytes: string, sequence: string,
    source: string, summary: string, title: string }
function_dependencies_params = { functionId: string }
function_dependents_params = { afterFunctionId?: string, entityId?: string, entityKind: "function" | "other" |
    "globalSymbol" | "dataType" | "structureField" | "enumValue" | "functionParameter" | "functionReturn" |
    "memoryRegion" | "callTarget" | "namespaceId", entityName?: string, facet?: string, limit?: integer }
function_dependents_result = { complete: bool, coverage: "unknown" | "partial" | "complete", entityId: string,
    entityKind: "function" | "other" | "globalSymbol" | "dataType" | "structureField" | "enumValue" |
    "functionParameter" | "functionReturn" | "memoryRegion" | "callTarget" | "namespaceId", functionDetails?:
    function_dependents_result_function_details, functions: [string], indexedRevision: integer, nextCursor:
    (null | string) }
function_dependents_result_function_details = { *: function_dependents_result_function_details_additional_value
    }
function_dependents_result_function_details_additional_value = { name: string, namespaceName?: string }
function_get_params = { functionId: string }
function_get_result = { architecture?: string, blockCount: integer, callingConvention: string, end: string,
    entry: string, hasHiddenReturnParameter?: bool, id: string, imageId: string, listingStateStale?: bool,
    locals: [function_get_result_locals_item], module?: string, name: string, namespace: string, parameterCount:
    integer, parameters: [function_get_result_parameters_item], pointerWidth?: integer, prototype?:
    function_get_result_prototype, prototypeFingerprint?: string, relativeEntry?: string, returnType: string,
    signature: string, sourceFiles?: function_get_result_source_files }
function_get_result_locals_item = { displayType: string, id: string, name: string, typeId: string }
function_get_result_parameters_item = { displayType: string, id: string, name: string, typeId?: string }
function_get_result_prototype = { callingConvention: string, comment?: string, compilerSpecId?: string, inline:
    bool, noReturn: bool, parameters: [function_get_result_prototype_parameters_item], returnStorage?:
    function_get_result_prototype_parameters_item_storage, returnTypeId: string, returnTypeName: string,
    thisCall?: bool, varargs: bool }
function_get_result_prototype_parameters_item = { comment?: string, displayType: string, id: string, name:
    string, ordinal: integer, storage?: function_get_result_prototype_parameters_item_storage, typeId: string }
function_get_result_prototype_parameters_item_storage = { kind: "register" | "memory" | "stack", name: string,
    value: string }
function_get_result_source_files = { declarationFileId?: (null | string), declarationPath: string,
    definitionFileId?: (null | string), definitionPath: string }
function_prototype_search_params = { limit?: integer, query: string }
function_prototype_search_result = { hasMore: bool, results: [function_prototype_search_result_results_item] }
function_prototype_search_result_results_item = { entry?: string, id: string, kind: "function" | "type", name:
    string, path?: string }
function_prototype_set_params = { functionId: string, prototype: function_get_result_prototype }
function_prototype_set_result = { changedFiles: [string], entityId: string, invalidatedFiles: [string],
    publicationPending?: bool, removedFiles: [string], sourceVersion: integer }
function_reports_generate_params = { cursor?: function_reports_generate_params_cursor, functionIds?: [string],
    limit?: integer }
function_reports_generate_params_cursor = { entryAddress: string, functionId: string }
function_reports_generate_result_2 = { functionOrder: string, generatedFunctionCount: integer, hasMore: bool,
    imageId: string, limit: (null | integer), nextCursor: (null |
    function_reports_generate_result_2_next_cursor_variant_2), reports:
    [function_reports_generate_result_2_reports_item], totalFunctionCount: integer, totalLocalFunctionCount:
    (null | integer) }
function_reports_generate_result_2_next_cursor_variant_2 = { entryAddress: string, functionId: string }
function_reports_generate_result_2_reports_item = { entryAddress: string, functionId: string, markdown: string,
    name: string, originalInstructionCount: integer, pcodeOperationCount: integer }
function_resolve_address_params = { address: string, imageId: string }
```

#### Global data, graphs and listing

```text
global_get_params = { globalId: string }
global_get_result = { definitionPath: string, id: string, name: string, namespaceName: string, relativePath:
    string, typeId: string }
high_pcode_get_params = { functionId: string, mode?: "full" | "simplified" }
high_pcode_get_result = { edgeOnlyValueIds?: [string], functionId: string, highControlFlowBlocks?:
    [high_pcode_get_result_high_control_flow_blocks_item], highControlFlowEdges?:
    [high_pcode_get_result_high_control_flow_edges_item], instructions:
    [high_pcode_get_result_instructions_item], localVariables?: [high_pcode_get_result_local_variables_item],
    mode?: "full" | "simplified", operations: [high_pcode_get_result_operations_item], text: string, values:
    [high_pcode_get_result_values_item], version: integer }
high_pcode_get_result_high_control_flow_blocks_item = { addressSpace: string, entryAddress: (null | string), id:
    integer }
high_pcode_get_result_high_control_flow_edges_item = { backEdge: bool, branchConditionValue?: (null | integer),
    conditionBooleanFlip?: (null | bool), conditionState?: "unknown" | "noCondition" | "cbranch", defaultSwitch:
    bool, fallthroughWhenTrue?: (null | bool), gotoEdge: bool, incomingOrdinal: integer, irreducible: bool,
    loopEdge: bool, loopExit: bool, nativeTrueEdge?: (null | bool), outgoingOrdinal: integer, sourceBlock:
    integer, targetBlock: integer }
high_pcode_get_result_instructions_item = { address: string, length: integer, mnemonic?: string, operations:
    [string] }
high_pcode_get_result_local_variables_item = { displayType: string, firstUseAddress?: string, id: string, name:
    string, storage: [high_pcode_get_result_local_variables_item_storage_item], typeId: string }
high_pcode_get_result_local_variables_item_storage_item = { offset: string, registerName?: string, size:
    integer, space: string }
high_pcode_get_result_operations_item = { address: string, addressSpace: string, category: "memory" | "other" |
    "call" | "branch" | "arithmetic" | "comparison" | "merge" | "cast", clangNodeIds: [integer], display:
    string, id: string, inputProvenance?: [high_pcode_get_result_operations_item_input_provenance_item], inputs:
    [string], memorySpace?: (null | string), opcode: string, opcodeValue: integer, output: (null | string),
    parentBlock?: (null | integer), phiInputs?: [high_pcode_get_result_operations_item_phi_inputs_item],
    provenance?: high_pcode_get_result_operations_item_provenance }
high_pcode_get_result_operations_item_input_provenance_item = { bypassedOperationAddresses: [string],
    bypassedOperationIds: [string], originalValueIds: [string], sourceValueId: string }
high_pcode_get_result_operations_item_phi_inputs_item = { incomingOrdinal: (null | integer), operandOrdinal:
    integer, predecessorBlock: (null | integer), predecessorOutgoingOrdinal: (null | integer) }
high_pcode_get_result_operations_item_provenance = { originalOperationIds: [string], originalValueIds: [string]
    }
high_pcode_get_result_values_item = { definingOperationId?: string, displayType?: string, firstUseAddress?:
    string, highVariable?: string, id: string, kind: "unknown" | "parameter" | "register" | "constant" |
    "memory" | "stack" | "temporary", label: string, offset: string, provenance?:
    high_pcode_get_result_operations_item_provenance, referencedOperationId?: string, registerName?: string,
    size: integer, space: string, symbolId?: string, symbolName?: string, uses: [string] }
instruction_delete_params = { address: string, functionId: string, imageId: string }
instruction_delete_result = { cfg: cfg_get_result, deletedAddress: string, function: function_get_result,
    instructionVersion: integer }
instruction_override_params = { address?: string, baseProducerId?: string, basePublicationId?: string, bytes?:
    string, context?: project_migrate_result_manifest_entity_counts, expectedRevision?: integer, imageId:
    string, instructionMask?: string, moduleId?: string, operation: "replace" | "undefine" | "set_mask" |
    "set_context" | "revert" | "restore", overrideId?: string, targetOverrideId?: string }
instruction_override_result = { address?: string, operation: "replace" | "undefine" | "set_mask" | "set_context"
    | "revert" | "restore", overrideId: string, revision: integer }
instructions_get_params = { endAddress: string, imageId: string, maxInstructions?: integer, startAddress: string
    }
instructions_get_result = { endAddress: string, hasMoreAfter: bool, hasMoreBefore: bool, imageId: string,
    instructions: [instructions_get_result_instructions_item], startAddress: string, version: integer }
instructions_get_result_instructions_item = { address: string, blockId: string, bytes: string, isBlockEntry:
    bool, isDeleted: bool, label?: string, mnemonic: string, operands: string, pcode?:
    [instructions_get_result_instructions_item_pcode_item] }
instructions_get_result_instructions_item_pcode_item = { id: string, registers:
    [instructions_get_result_instructions_item_pcode_item_registers_item], text: string, varnodes?:
    [instructions_get_result_instructions_item_pcode_item_varnodes_item] }
instructions_get_result_instructions_item_pcode_item_registers_item = { description: string, name: string,
    width: integer }
instructions_get_result_instructions_item_pcode_item_varnodes_item = { kind: "register" | "unique" | "constant"
    | "memory" | "stack" | "other", offset: string, size: integer, space: string, token: string }
listing_bookmark_create_params = { address: string, color: "blue" | "green" | "yellow" | "red" | "purple",
    comment: string, entryId: string }
listing_bookmark_delete_params = { bookmarkId: string }
listing_bookmark_delete_result = { bookmarkId: string }
listing_bookmark_get_params = { bookmarkId: string }
listing_bookmark_update_params = { bookmarkId: string, color: "blue" | "green" | "yellow" | "red" | "purple",
    comment: string }
listing_bookmarks_params = { cursor?: listing_bookmarks_params_cursor, limit: integer }
listing_bookmarks_params_cursor = { id: string, lastModified: integer }
listing_bookmarks_result = { hasMore: bool, items: [listing_range_result_entries_item_variant_1_bookmark],
    nextCursor: (null | listing_bookmarks_params_cursor) }
listing_breakpoint_set_params = { address: string, enabled: bool, entryId: string, name?: string, oneShot?: bool
    }
listing_data_set_type_params = { address: string, imageId: string, typeId: string }
listing_edges_params = { endPosition: integer, imageId: string, startPosition: integer }
listing_edges_result = { edges: [listing_edges_result_edges_item], imageId: string, version: integer }
listing_edges_result_edges_item = { id: string, kind: "call" | "fallthrough" | "conditional" | "unconditional" |
    "return", label?: string, referenceType: "call" | "fallthrough" | "return" | "jump", sourceAddress: string,
    sourceId: string, sourceInstructionKind: "call" | "return" | "conditional-branch" | "unconditional-branch",
    sourceMnemonic?: string, sourcePosition: integer, targetAddress: string, targetId: string, targetPosition:
    integer }
listing_info_params = { imageId: string }
listing_info_result = { entryCount: integer, firstAddress: string, imageId: string, lastAddress: string,
    segments: [listing_info_result_segments_item], settings: listing_info_result_settings, version: integer }
listing_info_result_segments_item = { address: string, endAddress: string, id: string, position: integer,
    segmentEndPosition: integer, segmentName: string }
listing_info_result_settings = { columnWidths: listing_info_result_settings_column_widths, maxPCodeLines:
    integer, showAddresses: bool, showBookmarks: bool, showBreakpoints: bool, showDataTypes: bool,
    showEolComments: bool, showFunctionHeaders: bool, showHexBytes: bool, showJumpArrows: bool, showPCode: bool,
    showUnknownBytes: bool, showXRefs: bool }
listing_info_result_settings_column_widths = { address: integer, bytes: integer, code: integer }
listing_range_params = { count: integer, debugSessionId?: string, imageId: string, includePCode?: bool,
    requestToken?: string, startPosition: integer }
listing_range_result = { debugSessionId?: string, endPosition: integer, entries:
    [(listing_range_result_entries_item_variant_1 | listing_range_result_entries_item_variant_2 |
    listing_range_result_entries_item_variant_3 | listing_range_result_entries_item_variant_4 |
    listing_range_result_entries_item_variant_5)], imageId: string, startPosition: integer, version: integer }
listing_range_result_entries_item_variant_1 = { address: string, bookmark?:
    listing_range_result_entries_item_variant_1_bookmark, breakpoint?:
    listing_range_result_entries_item_variant_1_breakpoint, byteLength: integer, bytes: string,
    coveredByDataType?: bool, eolComment?: string, function:
    listing_range_result_entries_item_variant_1_function, id: string, kind: string, position: integer, region:
    "CODE" | "DATA" | "RODATA" | "PADDING", runtimeOverlay?: bool, xrefCount?: integer, xrefCountIsLowerBound?:
    bool, xrefs: [listing_range_result_entries_item_variant_1_function_xrefs_item], xrefsTruncated?: bool,
    zeroMemoryFallback?: bool }
listing_range_result_entries_item_variant_1_bookmark = { address: string, category?: string, color: "blue" |
    "green" | "yellow" | "red" | "purple", comment: string, entryId: string, id: string, lastModified?: integer,
    name?: string, source?: string }
listing_range_result_entries_item_variant_1_breakpoint = { address: string, enabled: bool, entryId: string, id:
    string, lastModified?: integer, name?: string, oneShot?: bool }
listing_range_result_entries_item_variant_1_function = { callingConvention: string, functionId: string,
    isImport: bool, isUndefined: bool, locals:
    [listing_range_result_entries_item_variant_1_function_locals_item], name: string, parameters:
    [listing_range_result_entries_item_variant_1_function_parameters_item], returnType: string, signature:
    string, xrefCount?: integer, xrefCountIsLowerBound?: bool, xrefs:
    [listing_range_result_entries_item_variant_1_function_xrefs_item] }
listing_range_result_entries_item_variant_1_function_locals_item = { displayType: string, id: string, name:
    string, storage: function_get_result_prototype_parameters_item_storage }
listing_range_result_entries_item_variant_1_function_parameters_item = { displayType: string, id: string, name:
    string, storage: function_get_result_prototype_parameters_item_storage }
listing_range_result_entries_item_variant_1_function_xrefs_item = { access?: "read" | "write" | "read_write" |
    "unspecified", id: string, kind: "parameter" | "data" | "stack" | "call" | "read" | "write" | "branch" |
    "read_write" | "scalar" | "external" | "indirection", label: string, locationKind?: "register" | "memory" |
    "stack" | "external" | "offset_memory" | "shifted_memory", locationName?: string, offset?: string,
    operandIndex?: integer, primary?: bool, referenceKind?: "parameter" | "data" | "stack" | "read" | "write" |
    "read_write" | "scalar" | "external" | "indirection" | "fallthrough" | "conditional_jump" |
    "unconditional_jump" | "conditional_call" | "unconditional_call" | "computed_jump" | "computed_call" |
    "read_indirect" | "write_indirect" | "read_write_indirect" | "call_override_unconditional" |
    "jump_override_unconditional" | "callother_override_call" | "callother_override_jump" | "thunk" |
    "external_reference" | "conditional_computed_jump" | "conditional_computed_call" | "data_indirect", shift?:
    integer, sourceAddress: string, sourceId: string, sourceType?: "default" | "analysis" | "imported" |
    "user_defined" | "ai", targetAddress: string, targetId: string }
listing_range_result_entries_item_variant_2 = { address: string, bookmark?:
    listing_range_result_entries_item_variant_1_bookmark, breakpoint?:
    listing_range_result_entries_item_variant_1_breakpoint, byteLength: integer, bytes: string,
    coveredByDataType?: bool, endAddress: string, eolComment?: string, id: string, kind: string, position:
    integer, region: "CODE" | "DATA" | "RODATA" | "PADDING", runtimeOverlay?: bool, segmentEndPosition: integer,
    segmentName: string, xrefCount?: integer, xrefCountIsLowerBound?: bool, xrefs:
    [listing_range_result_entries_item_variant_1_function_xrefs_item], xrefsTruncated?: bool,
    zeroMemoryFallback?: bool }
listing_range_result_entries_item_variant_3 = { address: string, blockId: string, bookmark?:
    listing_range_result_entries_item_variant_1_bookmark, branchKind?: "call" | "fallthrough" | "conditional" |
    "unconditional" | "return", branchTarget?: string, breakpoint?:
    listing_range_result_entries_item_variant_1_breakpoint, byteLength: integer, bytes: string,
    coveredByDataType?: bool, eolComment?: string, functionId: string, id: string, isBlockEntry: bool, kind:
    string, mnemonic: string, operands: string, pcode: [instructions_get_result_instructions_item_pcode_item],
    position: integer, region: "CODE" | "DATA" | "RODATA" | "PADDING", registers:
    [instructions_get_result_instructions_item_pcode_item_registers_item], runtimeOverlay?: bool, xrefCount?:
    integer, xrefCountIsLowerBound?: bool, xrefs:
    [listing_range_result_entries_item_variant_1_function_xrefs_item], xrefsTruncated?: bool,
    zeroMemoryFallback?: bool }
listing_range_result_entries_item_variant_4 = { address: string, bookmark?:
    listing_range_result_entries_item_variant_1_bookmark, breakpoint?:
    listing_range_result_entries_item_variant_1_breakpoint, byteLength: integer, bytes: string, children:
    [listing_range_result_entries_item_variant_4_children_item], childrenTruncated?: bool, coveredByDataType?:
    bool, dataReferenceTarget?: listing_range_result_entries_item_variant_4_data_reference_target,
    dataTypeElementCount?: integer, dataTypeId?: string, dataTypeKind: "string" | "unknown" | "primitive" |
    "struct" | "enum" | "typedef" | "pointer" | "array" | "function-signature" | "dynamic", dataTypeName:
    string, eolComment?: string, expandable: bool, globalId?: string, id: string, kind: string, position:
    integer, region: "CODE" | "DATA" | "RODATA" | "PADDING", runtimeOverlay?: bool, runtimeValue?: string,
    symbolName?: string, value: string, xrefCount?: integer, xrefCountIsLowerBound?: bool, xrefs:
    [listing_range_result_entries_item_variant_1_function_xrefs_item], xrefsTruncated?: bool,
    zeroMemoryFallback?: bool }
listing_range_result_entries_item_variant_4_children_item = { bytes: string, children:
    [listing_range_result_entries_item_variant_4_children_item], childrenTruncated?: bool, comment?: string,
    dataReferenceTarget?: listing_range_result_entries_item_variant_4_children_item_data_reference_target, id:
    string, name: string, offset: integer, runtimeValue?: string, typeId: string, typeName: string, value:
    string }
listing_range_result_entries_item_variant_4_children_item_data_reference_target = { address: string, kind:
    "function" | "global" | "reference", name: string }
listing_range_result_entries_item_variant_4_data_reference_target = { address: string, kind: "function" |
    "global" | "reference", name: string }
listing_range_result_entries_item_variant_5 = { address: string, bookmark?:
    listing_range_result_entries_item_variant_1_bookmark, breakpoint?:
    listing_range_result_entries_item_variant_1_breakpoint, byteLength: integer, bytes: string,
    coveredByDataType?: bool, eolComment?: string, id: string, kind: string, position: integer, region: "CODE" |
    "DATA" | "RODATA" | "PADDING", runtimeOverlay?: bool, value: string, xrefCount?: integer,
    xrefCountIsLowerBound?: bool, xrefs: [listing_range_result_entries_item_variant_1_function_xrefs_item],
    xrefsTruncated?: bool, zeroMemoryFallback?: bool }
listing_resolve_position_params = { address: string, imageId: string }
listing_resolve_position_result = { address: string, entryId: string, imageId: string, position: integer }
listing_resolve_positions_params = { addresses: [string], imageId: string }
listing_resolve_positions_result = { imageId: string, positions:
    [listing_resolve_positions_result_positions_item] }
listing_resolve_positions_result_positions_item = { address: string, position: (null | integer) }
listing_xrefs_params = { address: string, imageId: string, limit: integer, offset: integer }
listing_xrefs_result = { address: string, hasMore: bool, imageId: string, nextOffset: integer, offset: integer,
    references: [listing_range_result_entries_item_variant_1_function_xrefs_item], totalCount: integer, version:
    integer }
```

#### Messages, projects and runtime

```text
notifications_next_params = { afterSequence?: string, limit?: integer, waitMs?: integer }
notifications_next_result = { events: [(notifications_next_result_events_item_variant_1 |
    notifications_next_result_events_item_variant_2 | notifications_next_result_events_item_variant_3 |
    notifications_next_result_events_item_variant_4 | notifications_next_result_events_item_variant_5)], gap:
    bool, nextSequence: string, oldestAvailableSequence: string, timedOut: bool }
notifications_next_result_events_item_variant_1 = { method: string, params:
    notifications_next_result_events_item_variant_1_params, sequence: string }
notifications_next_result_events_item_variant_1_params = { changedFiles: [string], invalidatedFiles: [string],
    publicationPending?: bool, removedFiles: [string], sourceVersion: integer }
notifications_next_result_events_item_variant_2 = { method: string, params:
    notifications_next_result_events_item_variant_2_params, sequence: string }
notifications_next_result_events_item_variant_2_params = { method: "notifications/next" | "debug/capabilities" |
    "debug/processes" | "debug/sessions" | "debug/launch" | "debug/pcodeSnapshot/launch" | "pcodeSnapshot/test"
    | "debug/attach" | "debug/trace/open" | "debug/session/close" | "debug/session/library/load" |
    "debug/session/state" | "debug/session/threads" | "debug/session/thread/select" | "debug/session/registers"
    | "debug/session/stackTrace" | "debug/session/source/resolve" | "debug/session/frame/variables" |
    "debug/session/frame/evaluate" | "debug/session/memory/regions" | "debug/session/memory/read" |
    "debug/session/memory/write" | "debug/session/modules" | "debug/session/symbol/resolve" |
    "debug/session/events" | "debug/session/continue" | "debug/session/pause" | "debug/session/step" |
    "debug/session/stepLine" | "debug/session/breakpoints" | "debug/session/breakpoints/set" |
    "debug/session/breakpoint/enable" | "debug/session/breakpoint/remove" | "debug/session/watchpoints" |
    "debug/session/watchpoint/add" | "debug/session/watchpoint/enable" | "debug/session/watchpoint/remove" |
    "debug/session/trace/info" | "debug/session/trace/position" | "debug/session/trace/seek" |
    "debug/session/trace/step" | "debug/session/trace/continue" | "debug/session/trace/watchpoint" |
    "workspace/initialize" | "workspace/load" | "project/status" | "project/create" | "project/migrationFormats"
    | "project/migrate" | "project/close" | "analysis/catalog" | "analysis/start" | "events/facets" |
    "events/list" | "events/get" | "function/get" | "function/reports/generate" | "function/prototype/set" |
    "function/prototype/search" | "function/resolveAddress" | "cfg/get" | "highPcode/get" | "instructions/get" |
    "decompiler/get" | "instruction/delete" | "instruction/override" | "listing/info" | "listing/range" |
    "listing/data/setType" | "listing/resolvePosition" | "listing/resolvePositions" | "listing/edges" |
    "listing/xrefs" | "listing/bookmarks" | "listing/bookmark/get" | "listing/bookmark/create" |
    "listing/bookmark/update" | "listing/bookmark/delete" | "listing/breakpoints" | "listing/breakpoint/set" |
    "listing/settings/get" | "listing/settings/set" | "source/tree" | "source/tree/status" |
    "source/file/search" | "source/file/get" | "source/file/layout/set" | "source/entity/location/set" |
    "source/collectStructureMethods" | "global/get" | "source/map" | "source/resolveAddress" |
    "source/resolveSymbol" | "source/renameSymbol" | "source/renameNamespace" | "source/setSymbolType" |
    "source/setEnumValue" | "source/setBitFieldSize" | "source/setComment" | "source/refreshEntity" |
    "types/get" | "types/reports/generate" | "type/get" | "type/create" | "type/update" | "type/delete" |
    "type/impact" | "search/global" | "search/delete" | "function/dependencies" | "function/dependents" |
    "source/dependents" | "taskQueue/status" | "taskQueue/startDecompileAll" | "taskQueue/regenerateAllSources"
    | "taskQueue/regenerateAllFunctionAssembly" | "taskQueue/control" | "taskQueue/runs" |
    "taskQueue/enqueueFunctions" | "taskQueue/enqueueSourceFilePage" | "taskQueue/list" | "symbol/references" |
    "traceRecorder/providers" | "traceRecorder/targets" | "traceRecorder/processes" | "traceRecorder/validate" |
    "traceRecorder/start" | "traceRecorder/stop" | "traceRecorder/status" | "traceAnalysis/collect" |
    "traceAnalysis/executePlan" | "traceAnalysis/task" | "traceTestSnapshot/create" |
    "traceTestSnapshot/createAll" | "runtimePatch/editFunction" | "runtimePatch/createTests", operationId:
    string, traceId?: string }
notifications_next_result_events_item_variant_3 = { method: string, params:
    (notifications_next_result_events_item_variant_3_params_variant_1 |
    notifications_next_result_events_item_variant_3_params_variant_2 |
    notifications_next_result_events_item_variant_3_params_variant_3), sequence: string }
notifications_next_result_events_item_variant_3_params_variant_1 = { operation: string, sessionId: string,
    stopReason: notifications_next_result_events_item_variant_3_params_variant_1_stop_reason, success: bool }
notifications_next_result_events_item_variant_3_params_variant_1_stop_reason = { breakpointId?: integer,
    description: string, exception?:
    notifications_next_result_events_item_variant_3_params_variant_1_stop_reason_exception, kind: "unknown" |
    "initialStop" | "breakpoint" | "watchpoint" | "exception" | "pause" | "stepComplete" | "threadEvent" |
    "processExit" | "moduleEvent", threadId?: string, watchpointId?: integer }
notifications_next_result_events_item_variant_3_params_variant_1_stop_reason_exception = { code: integer,
    description: string, firstChance: bool, location: string }
notifications_next_result_events_item_variant_3_params_variant_2 = { diagnosticCode: 0 | 2 | 8 | 10 | 4 | 1 | 3
    | 5 | 6 | 7 | 9 | 11 | 12 | 13 | 14 | 15, message: string, operation: string, sessionId: string, success:
    bool }
notifications_next_result_events_item_variant_3_params_variant_3 = { event:
    notifications_next_result_events_item_variant_3_params_variant_3_event, sessionId: string }
notifications_next_result_events_item_variant_3_params_variant_3_event = { kind: "exception" | "processOutput" |
    "processCreated" | "processExited" | "threadCreated" | "threadExited" | "moduleLoaded" | "moduleUnloaded" |
    "breakpointHit" | "watchpointHit" | "executionStopped", sequence: string, stream?: "stdout" | "stderr",
    text?: string, *: anyJSON }
notifications_next_result_events_item_variant_4 = { method: string, params:
    notifications_next_result_events_item_variant_4_params, sequence: string }
notifications_next_result_events_item_variant_4_params = { activeAnalyzerId?: string, analyzers:
    [notifications_next_result_events_item_variant_4_params_analyzers_item], completedAnalyzerCount: integer,
    elapsedMicroseconds: integer, lastCompletedAnalyzerId?: string, message: string, operationId: string, phase:
    "completed" | "failed" | "running" | "preparing" | "finalizing", sequence: integer, stage: string,
    totalAnalyzerCount: integer }
notifications_next_result_events_item_variant_4_params_analyzers_item = { detail?: string, elapsedMicroseconds:
    integer, emittedEventCount: integer, entityDelta:
    notifications_next_result_events_item_variant_4_params_analyzers_item_entity_delta, id: string,
    inputAddressCount: integer, inputEventCount: integer, invocationCount: integer, name: string, state:
    "completed" | "skipped" | "disabled" | "failed" | "running" | "pending" }
notifications_next_result_events_item_variant_4_params_analyzers_item_entity_delta = { addressTables?: integer,
    bookmarks?: integer, constants?: integer, dataArchives?: integer, dataItems?: integer, embeddedMedia?:
    integer, externalEntries?: integer, functionStartCandidates?: integer, functions?: integer, instructions?:
    integer, pdbSymbols?: integer, pdbTypes?: integer, references?: integer, stackVariables?: integer, strings?:
    integer, symbols?: integer }
notifications_next_result_events_item_variant_5 = { method: string, params:
    notifications_next_result_events_item_variant_5_params, sequence: string }
notifications_next_result_events_item_variant_5_params = { activeKind: string, completedWork: integer, entities:
    [notifications_next_result_events_item_variant_5_params_entities_item], message: string, operationId:
    string, percent: (null | integer), phase: string, projectionEntities:
    [notifications_next_result_events_item_variant_5_params_entities_item], sequence: integer, totalWork:
    integer }
notifications_next_result_events_item_variant_5_params_entities_item = { complete: bool, completed: integer,
    displayName: string, kind: string, total: integer }
pcode_snapshot_test_params = { functionId: string, snapshotPath: string }
pcode_snapshot_test_result_2 = { mismatchCount: integer, mismatches: [string], operationsExecuted: integer,
    passed: bool, warningCount: integer }
project_create_params = { project: workspace_initialize_params_project }
project_migrate_params = { destinationPath: string, formatId: string, projectName?: string, sourcePath: string }
project_migrate_result = { manifest: project_migrate_result_manifest, project:
    workspace_initialize_params_project, storage: project_migrate_result_storage }
project_migrate_result_manifest = { entities:
    [notifications_next_result_events_item_variant_5_params_entities_item], entityCounts:
    project_migrate_result_manifest_entity_counts, formatId: string, metadata:
    project_migrate_result_manifest_metadata, sourceName: string, sourceSnapshotId: string }
project_migrate_result_manifest_entity_counts = { *: integer }
project_migrate_result_manifest_metadata = { *: anyJSON }
project_migrate_result_storage = { eventsLogBytes: integer, objectStoreBytes: integer, projectBytes: integer,
    projectionBytes: integer, snapshotBytes: integer, snapshotStoredBytes: integer }
project_migration_formats_result_2 = { formats: [project_migration_formats_result_2_formats_item] }
project_migration_formats_result_2_formats_item = { displayName: string, extensions: [string], id: string,
    sourceKinds: ["file" | "directory"] }
runtime_patch_create_tests_params = { functionId: string }
runtime_patch_create_tests_result_2 = { adapterPath: string, createdAdapter: bool, createdSource: bool,
    sourcePath: string }
runtime_patch_edit_function_params = { functionId: string, implementation?: "replacement" | "hook-only" }
runtime_patch_edit_function_result_2 = { canonicalHeaderPath: string, canonicalSourcePath: string,
    createdHeader: bool, createdSource: bool, headerPath: string, sourcePath: string, status:
    "implementation-required" | "existing" | "created" }
```

#### Search, source and symbols

```text
search_delete_params = { id: string, kind: "functions" | "globals" | "types" | "fields" | "strings" |
    "bookmarks" | "breakpoints" | "namespaces" }
search_delete_result = { deletedId: string }
search_global_params = { categoryFilter?: "undefined" | "all" | "functions" | "globals" | "types" | "fields" |
    "strings" | "bookmarks" | "breakpoints" | "namespaces" | "export" | "import" | "internal" | "primitive" |
    "struct" | "enum" | "typedef" | "pointer" | "array" | "function-signature" | "field", cursor?:
    search_global_params_cursor, filter: "all" | "functions" | "globals" | "types" | "fields" | "strings" |
    "bookmarks" | "breakpoints" | "namespaces", limit?: integer, pageCategory?: "undefined" | "functions" |
    "globals" | "types" | "fields" | "strings" | "bookmarks" | "breakpoints" | "namespaces" | "export" |
    "import" | "internal" | "primitive" | "struct" | "enum" | "typedef" | "pointer" | "array" |
    "function-signature" | "field", query: string, requestId: string, typePicker?: bool }
search_global_params_cursor = { id: string, lastModified: integer }
search_global_result = { categoryCounts: project_migrate_result_manifest_entity_counts, isComplete: bool,
    requestId: string, results: [search_global_result_results_item], totalCount: integer }
search_global_result_results_item = { category?: "undefined" | "export" | "import" | "internal" | "primitive" |
    "struct" | "enum" | "typedef" | "pointer" | "array" | "function-signature" | "field", comment?: string,
    dependencyEntityId?: string, detail: string, elementCount?: integer, elementTypeId?: string, entityKind:
    "functions" | "globals" | "types" | "fields" | "strings" | "bookmarks" | "breakpoints" | "namespaces", id:
    string, kind: "functions" | "globals" | "types" | "fields" | "strings" | "bookmarks" | "breakpoints" |
    "namespaces", lastModified?: integer, name: string, navigation:
    (search_global_result_results_item_navigation_variant_1 |
    search_global_result_results_item_navigation_variant_2 |
    search_global_result_results_item_navigation_variant_3), parentName?: string, readOnly?: bool }
search_global_result_results_item_navigation_variant_1 = { address: string, functionId?: string, imageId:
    string, kind: string, searchCorrelationId?: string }
search_global_result_results_item_navigation_variant_2 = { column: integer, entityId?: string, entityType?:
    "field" | "type", file: string, generatedFileRelativePath?: string, kind: string, line: integer }
search_global_result_results_item_navigation_variant_3 = { kind: string, namespaceId: string }
source_collect_structure_methods_params = { relativePath?: string, typeId: string }
source_dependents_params = { afterSourceFile?: source_dependents_params_after_source_file, entityId?: string,
    entityKind: "function" | "other" | "globalSymbol" | "dataType" | "structureField" | "enumValue" |
    "functionParameter" | "functionReturn" | "memoryRegion" | "callTarget" | "namespaceId" | "includeFile",
    entityName?: string, facet?: string, limit?: integer }
source_dependents_params_after_source_file = { fileId: string }
source_dependents_result = { entityId: string, entityKind: "function" | "other" | "globalSymbol" | "dataType" |
    "structureField" | "enumValue" | "functionParameter" | "functionReturn" | "memoryRegion" | "callTarget" |
    "namespaceId" | "includeFile", incompleteSourceFiles: integer, nextCursor: (null |
    source_dependents_params_after_source_file), pendingSourceFiles: integer, sourceFiles:
    [source_dependents_result_source_files_item] }
source_dependents_result_source_files_item = { fileId: string, relativePath: string }
source_entity_location_set_params = { entityId: string, entityKind: "function" | "type" | "global",
    relativePath: string, role: "declaration" | "definition" }
source_file_get_params = { fileId?: string, relativePath?: string }
source_file_get_result = { absolutePath: string, fileId: string, generateMasm: bool, groupByNamespace: bool,
    kind: "header" | "implementation", members: [workspace_initialize_result_files_item_members_item],
    namespaceOrder: [string], orderMode: "automatic" | "manual", readonly: bool, relativePath: string, revision:
    integer, sortKey: string }
source_file_layout_set_params = { expectedRevision?: integer, fileId: string, generateMasm?: bool,
    groupByNamespace?: bool, memberOrder?: [source_file_layout_set_params_member_order_item], namespaceOrder?:
    [string], orderMode?: "automatic" | "manual", sortKey?: "name" }
source_file_layout_set_params_member_order_item = { entityId: string, entityKind: "function" | "type" |
    "global", role: "declaration" | "definition" }
source_file_search_params = { afterPath?: string, kind?: "header" | "implementation", limit?: integer,
    pathPrefix?: string }
source_file_search_result = { files: [source_file_search_result_files_item], hasMore: bool, nextAfterPath: (null
    | string) }
source_file_search_result_files_item = { fileId: string, kind: "header" | "implementation", relativePath: string
    }
source_map_params = { documentPath: string, entryAfterOrdinal?: string, entryEntityFilter?:
    [source_map_params_entry_entity_filter_item], entryLimit?: integer, functionEntryAddressesOnly?: bool,
    functionId?: string, functionIds?: [string], functionMapAfterOrdinal?: string, functionMapKind?:
    "instruction" | "coverage" | "highPcode", functionMapLimit?: integer, functionSourceMapEntriesOnly?: bool,
    generatedFileRelativePath?: string, globalDeclarationText?: string, globalId?: string, globalLine?: integer,
    highPcodeSelectionRange?: source_map_params_high_pcode_selection_range, includeGlobalEntries?: bool,
    includeHighPcodeSourceNodes?: bool, mappingLines?: [integer] }
source_map_params_entry_entity_filter_item = { entityId: string, entityType: "function" | "field" | "type" |
    "namespace" | "global" | "parameter" | "local" | "type-parameter" | "enum-value" }
source_map_params_high_pcode_selection_range = { endCharacter: integer, endLine: integer, startCharacter:
    integer, startLine: integer }
source_map_result = { documentPath: string, entries: [source_map_result_entries_item], functionEntryAddresses?:
    [source_map_result_function_entry_addresses_item], functionMapPage?: source_map_result_function_map_page,
    highPcodeSourceNodes?: [source_map_result_high_pcode_source_nodes_item], instructionCoverageMappings?:
    [source_map_result_instruction_coverage_mappings_item], instructionMappings:
    [source_map_result_instruction_mappings_item], mapPage?: source_map_result_map_page, sourceVersion: integer
    }
source_map_result_entries_item = { bitSize?: integer, comment?: string, definitionTypeId?: string,
    definitionTypePath?: string, editTarget?: "type" | "name" | "comment" | "value" | "bit-size" | "prototype" |
    "calling-convention", entityId: string, entityType: "function" | "field" | "type" | "namespace" | "global" |
    "parameter" | "local" | "type-parameter" | "enum-value", fieldId?: string, name: string, namespaceId?:
    string, namespacePath?: string, ownerTypeId?: string, parentTypeId?: string, range:
    source_map_params_high_pcode_selection_range, typeId?: string, typeKind?: string, value?: string }
source_map_result_function_entry_addresses_item = { address: string, functionId: string }
source_map_result_function_map_page = { inputFingerprint: string, mapKind: "instruction" | "coverage" |
    "highPcode", nextCursor?: string, sourceTaskRunId: string, totalEntries: string }
source_map_result_high_pcode_source_nodes_item = { element: string, id: integer, operationIds: [string],
    parentId?: integer, primaryOperationId?: string, range: source_map_params_high_pcode_selection_range,
    selectable: bool, valueId?: string }
source_map_result_instruction_coverage_mappings_item = { address: string, functionId: string, range:
    source_map_params_high_pcode_selection_range }
source_map_result_instruction_mappings_item = { addresses: [string], functionId: string, range:
    source_map_params_high_pcode_selection_range }
source_map_result_map_page = { contentDigest: string, fileGeneration: string, nextCursor?: string,
    projectRevision: string }
source_refresh_entity_params = { ensureOnly?: bool, entityId: string }
source_rename_namespace_params = { documentPath: string, functionId?: string, namespaceId: string, newName:
    string }
source_rename_symbol_params = { newName: string, ownerTypeId?: string, symbolId: string }
source_resolve_address_params = { address: string }
source_resolve_address_result_variant_2 = { address: string, documentPath: string, functionId: string, line:
    integer, range: source_map_params_high_pcode_selection_range }
source_resolve_symbol_params = { character: integer, documentPath: string, globalDeclarationText?: string,
    globalId?: string, line: integer }
source_resolve_symbol_result_variant_2 = { bitSize?: integer, comment?: string, definitionTypeId?: string,
    definitionTypePath?: string, documentPath: string, editTarget?: "type" | "name" | "comment" | "value" |
    "bit-size" | "prototype" | "calling-convention", entityId: string, entityType: "function" | "field" | "type"
    | "namespace" | "global" | "parameter" | "local" | "type-parameter" | "enum-value", fieldId?: string, name:
    string, namespaceId?: string, namespacePath?: string, ownerTypeId?: string, parentTypeId?: string, range:
    source_map_params_high_pcode_selection_range, typeId?: string, typeKind?: "string" | "unknown" | "primitive"
    | "struct" | "enum" | "typedef" | "pointer" | "array" | "function-signature" | "dynamic", value?: string }
source_set_bit_field_size_params = { bitSize: integer, ownerTypeId?: string, symbolId: string }
source_set_comment_params = { comment: string, ownerTypeId?: string, symbolId: string }
source_set_enum_value_params = { ownerTypeId?: string, symbolId: string, value: string }
source_set_symbol_type_params = { ownerTypeId?: string, symbolId: string, targetKind?: "typedef" | "field" |
    "global" | "parameter" | "local" | "return-type", typeId: string }
source_tree_params = { backgroundGeneration?: bool, generateAll?: bool }
symbol_references_params = { symbolId: string }
symbol_references_result_item = { documentPath: string, entityId: string, entityType: "function" | "field" |
    "type" | "namespace" | "global" | "parameter" | "local" | "type-parameter" | "enum-value", isDeclaration:
    bool, name: string, range: source_map_params_high_pcode_selection_range }
```

#### Tasks, traces, types and workspace

```text
task_queue_control_params = { action: "pause" | "resume" | "stop" | "restart", taskId: integer }
task_queue_control_result = { activeRunId: integer, currentRunId: integer, paused: bool, progressCompleted:
    integer, progressTotal: integer, status: string, taskId: integer }
task_queue_enqueue_functions_params = { forceNativeDecompilation?: bool, functionIds: [string],
    republishGeneratedSource?: bool }
task_queue_enqueue_functions_result = { acceptedCount: integer, queue: string, skippedExternalCount: integer,
    unknownFunctionCount: integer }
task_queue_enqueue_source_file_page_params = { afterPath?: string, limit?: integer }
task_queue_enqueue_source_file_page_result = { acceptedCount: integer, hasMore: bool, nextAfterPath: (null |
    string), projectRevision: integer, queue: string }
task_queue_list_params = { afterTaskId?: integer, functionIdPrefix?: string, limit?: integer, query?: string,
    queue?: "analysis" | "decompilation" | "masm_generation" | "masm_companion_generation", status?: "cancelled"
    | "all" | "completed" | "failed" | "running" | "pending" | "retry_wait" | "superseded", taskKind?:
    "analysis_run" | "decompile_function" | "source_refresh" | "regenerate_source_file" |
    "regenerate_masm_companion" | "regenerate_masm_data_section" | "regenerate_masm_data_section_part" }
task_queue_list_result = { nextCursor: (null | integer), queue: string, tasks:
    [task_queue_list_result_tasks_item] }
task_queue_list_result_tasks_item = { attemptCount: integer, completedAtMs: integer, createdAtMs: integer,
    entryAddress?: string, functionId: string, functionName?: string, inputFingerprint?: string, kind: string,
    lastError?: string, lastRunCompletedAtMs: integer, lastRunStartedAtMs: integer, lastRunStatus: string,
    leaseExpiresAtMs: integer, operationId?: string, parentTaskId?: integer, paused?: bool, persistent?: bool,
    progressCompleted?: integer, progressTotal?: integer, queue: string, requestedRevision: integer, resultKey:
    string, stage: string, startedAtMs: integer, status: string, taskId: integer, taskName: string, updatedAtMs:
    integer, workerLane: string }
task_queue_regenerate_all_function_assembly_result = { coalesced: bool, newRun: bool, queue: string, taskId:
    integer }
task_queue_regenerate_all_sources_result = { coalesced: bool, newRun: bool, queue: string, taskId: integer }
task_queue_runs_params = { limit?: integer, taskId: integer }
task_queue_runs_result = { runs: [task_queue_runs_result_runs_item], taskId: integer }
task_queue_runs_result_runs_item = { attemptCount: integer, completedAtMs: integer, createdAtMs: integer,
    inputFingerprint: string, lastError?: string, operationId?: string, requestedRevision: integer, resultKey:
    string, runId: integer, startedAtMs: integer, status: string, taskId: integer }
task_queue_start_decompile_all_result = { coalesced: bool, newRun: bool, queue: string, taskId: integer }
task_queue_status_result = { activeWorkers: integer, backfill?: task_queue_status_result_backfill,
    concurrencyLimit: integer, counts: task_queue_status_result_counts, decompilationWork?:
    task_queue_status_result_decompilation_work, enabled: bool, projectDecompilationTask?: (null |
    task_queue_status_result_project_decompilation_task_variant_2), queue: string, queueRevision: integer }
task_queue_status_result_backfill = { cursorFunctionId: string, enumerationComplete: bool, leaseActive: bool,
    projectRevision: integer, registryInitialized: bool, totalFunctions: integer }
task_queue_status_result_counts = { cancelled: integer, completed: integer, failed: integer, paused?: integer,
    pending: integer, retryWait: integer, running: integer, superseded: integer }
task_queue_status_result_decompilation_work = { eligibleFunctions: integer, indexedRevision: integer,
    pendingFunctions: integer, projectRevision: integer, ready: bool }
task_queue_status_result_project_decompilation_task_variant_2 = { activeRunId: integer, currentRunId: integer,
    paused: bool, progressCompleted: integer, progressTotal: integer, status: string, taskId: integer }
trace_analysis_collect_params = { granularity: "function" | "bb", tracePath: string }
trace_analysis_collect_result = { entryCount?: integer, kind: "collect" | "execute_plan", message?: string,
    outputPath?: string, state: "cancelled" | "queued" | "completed" | "failed" | "running", taskId: string }
trace_analysis_execute_plan_params = { planPath: string }
trace_analysis_task_params = { taskId: string }
trace_recorder_processes_result = { processes: [trace_recorder_processes_result_processes_item] }
trace_recorder_processes_result_processes_item = { architecture: string, elevated?: (null | bool), executable:
    string, name: string, processId: integer }
trace_recorder_providers_params = { providerConfiguration?: debug_launch_params_environment }
trace_recorder_providers_result = { provider: trace_recorder_providers_result_provider }
trace_recorder_providers_result_provider = { artifactExtension: string, capabilities:
    [trace_recorder_providers_result_provider_capabilities_item], description: string, diagnosticLogExtension?:
    string, health: "unsupported" | "ready" | "notFound" | "requiresElevation" | "invalidConfiguration",
    healthMessage: string, id: string, label: string }
trace_recorder_providers_result_provider_capabilities_item = { advanced: bool, choices:
    [trace_recorder_providers_result_provider_capabilities_item_choices_item], description: string, group:
    string, id: string, inputKind: "number" | "path" | "none" | "toggle" | "choice" | "tokenList", label:
    string, maximum?: integer, minimum?: integer, support: "unsupported" | "native" | "emulated" }
trace_recorder_providers_result_provider_capabilities_item_choices_item = { description: string, label: string,
    value: string }
trace_recorder_start_params = { request: trace_recorder_validate_params_request }
trace_recorder_start_result = { childTraces: [string], completionReason: "cancelled" | "unspecified" |
    "manualStop" | "durationLimitReached" | "traceSizeLimitReached" | "targetExited" | "recorderFailed" |
    "backendShutdown", diagnostic: string, elapsedMs: integer, maximumDurationMs?: (null | integer),
    maximumFileSizeBytes?: (null | string), outputTrace: string, providerId: string, retentionMode: "full" |
    "rolling", sessionId: string, sizeBytes: string, startedAtUnixMs: integer, state: "cancelled" | "completed"
    | "failed" | "preparing" | "finalizing" | "idle" | "launching" | "attaching" | "initializing" | "recording"
    | "stopping", target: (trace_recorder_validate_params_request_target_variant_1 |
    trace_recorder_validate_params_request_target_variant_2) }
trace_recorder_status_params = { sessionId?: string }
trace_recorder_stop_params = { sessionId: string }
trace_recorder_targets_result = { defaultOutputDirectory?: string, targets:
    [trace_recorder_targets_result_targets_item] }
trace_recorder_targets_result_targets_item = { architecture: string, name: string, path: string, source:
    "project" | "artifact" }
trace_recorder_validate_params = { request: trace_recorder_validate_params_request }
trace_recorder_validate_params_request = { keepDiagnosticLog: bool, maximumDurationMs?: (null | integer),
    maximumFileSizeBytes?: (null | string), moduleFilters: [string], namingStrategy: "explicit" | "numeric" |
    "timestamp", outputDirectory: string, providerConfiguration: debug_launch_params_environment,
    recordChildren: bool, retentionMode: "full" | "rolling", target:
    (trace_recorder_validate_params_request_target_variant_1 |
    trace_recorder_validate_params_request_target_variant_2), traceName: string }
trace_recorder_validate_params_request_target_variant_1 = { arguments: [string], environment?:
    debug_launch_params_environment, executable: string, inheritEnvironment?: bool, kind: string,
    workingDirectory?: string }
trace_recorder_validate_params_request_target_variant_2 = { kind: string, processId: integer }
trace_recorder_validate_result = { outputTrace: string, valid: bool }
trace_test_snapshot_create_all_params = { limit?: integer, tracePath: string }
trace_test_snapshot_create_params = { functionId: string, limit?: integer, schemaFile?: string, tracePath:
    string }
trace_test_snapshot_create_result = { elapsedMs?: integer, invocationsScanned: integer, invocationsUnsupported:
    integer, snapshotsCreated: integer, targetFailures: integer, targets:
    [trace_test_snapshot_create_result_targets_item], targetsCreated: integer, targetsProcessed: integer,
    targetsScanned: integer, targetsWithTests: integer, traceFile: string }
trace_test_snapshot_create_result_targets_item = { diagnostics:
    [trace_test_snapshot_create_result_targets_item_diagnostics_item], functionId: string, invocationsScanned:
    integer, module: string, name: string, relativeEntry: string, snapshotFiles: [string], snapshotsCreated:
    integer, status: "unsupported" | "failed" | "created" | "no_invocations" }
trace_test_snapshot_create_result_targets_item_diagnostics_item = { code: integer, message: string, remediation:
    string }
type_create_params = { alignment?: integer, category?: string, comment?: string, declaration?: string,
    elementCount?: integer, elementTypeId?: string, enumValues?: [type_get_result_enum_values_item], fields?:
    [type_get_result_fields_item], functionSignature?: type_get_result_function_signature_variant_2, kind:
    "string" | "unknown" | "primitive" | "struct" | "enum" | "typedef" | "pointer" | "array" |
    "function-signature" | "dynamic", name: string, namespaceName?: string, path?: string, signed?: bool, size?:
    integer, sourceArchive?: string, sourcePriority?: integer, targetTypeId?: string, typeId?: string,
    universalId?: string }
type_create_result = { changedFiles: [string], entityId: string, impact?: type_create_result_impact,
    invalidatedFiles: [string], publicationPending?: bool, removedFiles: [string], revision: integer,
    sourceFile?: types_get_result_item_source_file, sourceVersion: integer, type?: type_get_result }
type_create_result_impact = { affectedFileIds: [string], affectedFiles: [string], affectedFunctionIds: [string],
    affectedTypeIds: [string], hasMoreAffectedFunctions: bool, hasMoreAffectedTypes: bool, limit: integer,
    nextFunctionCursor: (null | string), nextTypeCursor: (null | string), references:
    [type_get_result_dependents_item], typeId: string }
type_delete_params = { dependencyPolicy?: "reject" | "replace-with-undefined", expectedRevision?: integer,
    typeId: string }
type_get_params = { revision?: integer, typeId: string }
type_get_result = { alignment: integer, category: string, comment?: string, computedSize?: integer,
    declaration?: string, dependents: [type_get_result_dependents_item], elementCount?: integer, elementTypeId?:
    (null | string), enumValues: [type_get_result_enum_values_item], fields: [type_get_result_fields_item],
    functionSignature?: (null | type_get_result_function_signature_variant_2), id: string, kind: "string" |
    "unknown" | "primitive" | "struct" | "enum" | "typedef" | "pointer" | "array" | "function-signature" |
    "dynamic", lastModified?: integer, name: string, namespaceName?: string, path: string, revision: integer,
    signed?: bool, size: integer, sourceArchive?: string, sourceFile: (null |
    types_get_result_item_source_file), sourcePriority?: integer, targetTypeId?: (null | string), universalId?:
    string }
type_get_result_dependents_item = { dataId?: string, documentPath?: string, entityId: string, entityType:
    "function" | "field" | "type" | "data", fieldId?: string, functionId?: string, name: string, range?:
    source_map_params_high_pcode_selection_range, typeId?: string }
type_get_result_enum_values_item = { comment?: string, id: string, name: string, ordinal: integer, value: string
    }
type_get_result_fields_item = { bitOffset?: integer, bitSize?: integer, comment?: string, id: string, length:
    integer, name: string, offset: integer, ordinal?: integer, typeId: string, typeName: string }
type_get_result_function_signature_variant_2 = { callingConvention: string, comment?: string, inline: bool,
    noReturn: bool, parameters: [function_get_result_prototype_parameters_item], returnStorage?:
    function_get_result_prototype_parameters_item_storage, returnTypeId: string, returnTypeName: string,
    thisCall?: bool, varargs: bool }
type_impact_params = { change?: type_update_params, expectedRevision?: integer, functionCursor?: string, limit?:
    integer, typeCursor?: string, typeId: string }
type_update_params = { alignment?: integer, category?: string, comment?: string, declaration?: string,
    elementCount?: integer, elementTypeId?: string, enumValues?: [type_get_result_enum_values_item],
    expectedRevision?: integer, fields?: [type_get_result_fields_item], functionSignature?:
    type_get_result_function_signature_variant_2, kind?: "string" | "unknown" | "primitive" | "struct" | "enum"
    | "typedef" | "pointer" | "array" | "function-signature" | "dynamic", name?: string, namespaceName?: string,
    path?: string, signed?: bool, size?: integer, sourceArchive?: string, sourcePriority?: integer,
    targetTypeId?: string, typeId: string, universalId?: string }
types_get_params = { limit?: integer, offset?: integer, typeIds?: [string] }
types_get_result_item = { alignment?: integer, comment?: string, elementCount?: integer, elementTypeId?: string,
    enumValueCount?: integer, fieldCount?: integer, fields: [types_get_result_item_fields_item], id: string,
    kind: "string" | "unknown" | "primitive" | "struct" | "enum" | "typedef" | "pointer" | "array" |
    "function-signature" | "dynamic", lastModified?: integer, name: string, namespaceName?: string,
    parameterCount?: integer, path?: string, revision?: integer, size?: integer, sourceFile?:
    types_get_result_item_source_file, targetTypeId?: string }
types_get_result_item_fields_item = { id: string, name: string, offset: integer, typeId: string }
types_get_result_item_source_file = { fileId: string, relativePath: string }
types_reports_generate_params = { limit?: integer, offset?: integer }
types_reports_generate_result = { generatedTypeCount: integer, hasMore: bool, limit: integer, nextOffset:
    integer, offset: integer, reports: [types_reports_generate_result_reports_item], totalTypeCount: integer }
types_reports_generate_result_reports_item = { filename: string, kind: "string" | "unknown" | "primitive" |
    "struct" | "enum" | "typedef" | "pointer" | "array" | "function-signature" | "dynamic", markdown: string,
    name: string, typeId: string }
workspace_initialize_params = { project?: workspace_initialize_params_project, rootPath: string }
workspace_initialize_params_project = { analysisComplete?: bool, architecture: string, binaryPath: string,
    compiler: string, fixtureProfile?: "test-analyzers-integration", id: string, migrationFormat?: string,
    migrationSourcePath?: string, name: string, rootPath: string }
workspace_initialize_result = { files: [workspace_initialize_result_files_item], generation?:
    workspace_initialize_result_generation, generationPending?: bool, rootPath: string, rootRelativePath:
    string, sourceVersion: integer }
workspace_initialize_result_files_item = { absolutePath: string, fileId: string, generateMasm: bool, kind:
    "header" | "implementation", language: string, materialized?: bool, members:
    [workspace_initialize_result_files_item_members_item], relativePath: string }
workspace_initialize_result_files_item_members_item = { displayName?: string, entityId: string, entityKind:
    "function" | "type" | "global", hasSourceDeclaration?: bool, ordinal: integer, role: "declaration" |
    "definition" }
workspace_initialize_result_generation = { completedFunctions: integer, errors:
    [workspace_initialize_result_generation_errors_item], state: "queued" | "partial" | "running" | "idle" |
    "complete", totalFunctions: integer }
workspace_initialize_result_generation_errors_item = { functionId: string, message: string }
workspace_load_params = { functionLimit?: integer, functionOffset?: integer }
workspace_load_result = { backendBuildTimestamp?: string, backendVersion: string, functionCount?: integer,
    functionOffset?: integer, functions: [workspace_load_result_functions_item], functionsComplete?: bool,
    generatedSource?: workspace_initialize_result, image: workspace_load_result_image, initialFunction?: (null |
    workspace_load_result_functions_item), project?: workspace_load_result_project }
workspace_load_result_functions_item = { blockCount: integer, callingConvention: string, end: string, entry:
    string, id: string, imageId: string, listingStateStale?: bool, name: string, parameterCount: integer }
workspace_load_result_image = { architecture: string, imageBase: string, imageEnd: string, imageId: string,
    name: string, preferredImageBase?: string }
workspace_load_result_project = { analysisStatus: "not-analyzed" | "ready", project?:
    workspace_initialize_params_project, state: "closed" | "open" }
```
