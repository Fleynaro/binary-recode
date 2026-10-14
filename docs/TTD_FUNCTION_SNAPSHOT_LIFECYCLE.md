# TTD Function Snapshots: Current High-Pcode Flow and Legacy Notes

## Purpose

A snapshot turns one observed execution of a function into a repeatable record for testing a replacement implementation.

The current runtime decompiles the selected function, passes its completed High-Pcode SSA provenance to the provider-independent snapshot service, derives ENTER/LEAVE and callee schemas, and records through the selected debugger provider. Win TTD replay is the current provider. A snapshot stores the observed input, call, effect, and output state in the new schema JSON format.

This supports binary lifting and reimplementation. Each snapshot is one example drawn from observed behavior. Agreement for recorded invocations does not prove behavior for every possible input.

## Current implementation

- `traceTestSnapshot/create` and `traceTestSnapshot/createAll` decompile each selected target before preparing snapshot schemas. The runtime supplies ABI, image, and known-callee facts that High-Pcode does not carry.
- `services/test_snapshots` consumes completed High-Pcode SSA/provenance and caller-supplied facts. It does not decode Low-Pcode, prove machine instructions, or depend on TTD.
- The recorder binds entry-time memory routes to absolute addresses. It captures target ENTER state, changed target state before each selected call, callee ENTER state, callee LEAVE state, caller-visible callee effects, and target LEAVE state. Repeated snapshots use deltas where the recording contract allows it.
- The debugger contract owns execution control and exact state reads. Win TTD replay implements that optional facet; another provider can implement the same contract.
- The runtime writes complete schema JSON files below the selected function's snapshot directory. The frontend's snapshot command no longer creates an SDK test adapter as a side effect.
- [The service README](../services/test_snapshots/README.md) documents the recorder and schema modules. [The service test README](../services/test_snapshots/tests/README.md) describes the production Low-Pcode → High-Pcode → schema golden tests. [The RPC API](../runtime/rpc/API.md) documents the runtime entry points.

The SDK test runtime and its consumer for this new schema format are not part of this implementation. The older SDK-specific behavior below is retained as archived design reference and must not be read as a description of the current recorder.

## Archived: previous TTD-analysis recorder and SDK test path

The remaining sections describe the previous extractor/proof architecture and its legacy SDK record format. That path has been replaced for runtime snapshot creation by the High-Pcode flow above.

## Terms used below

- **Tested function** or **target**: the function being reimplemented and tested.
- **Callee**: a function called by the tested function.
- **Invocation**: one particular entry into the tested function and its matching return in the trace.
- **Mock call**: an analyzed same-image callee whose recorded result and selected memory effects stand in for running that callee in the isolated test. Its entry can be reached by a direct CALL, a supported indirect CALL with a TTD-resolved destination, or a proven direct tail JMP.
- **Object**: a bounded region of memory reachable through a supported function argument, nested pointer, or direct module global.
- **Arena**: the SDK test runtime's private allocations that replace original process memory.
- **Root**: a stable way to name memory, such as tested-function argument 0 or a module global RVA.
- **RVA**: an image-relative address. Unlike a loaded virtual address, it does not change when ASLR places an image at a different base.

## Quick visual map

The diagram shows the two stages. TTD provides observed state for extraction. The SDK test runs the edited implementation in its own process.

~~~mermaid
flowchart LR
  subgraph Create["Stage 1: create from TTD"]
    App["Original application"] --> Trace["Recorded TTD trace"]
    Trace --> Proof["ABI and memory-path proof"]
    Proof --> Replay["Replay entries, calls, and returns"]
    Replay --> Json["One JSON snapshot per invocation"]
  end
  subgraph Test["Stage 2: test edited code"]
    Json --> Validate["Validate identity and ABI"]
    Validate --> Arena["Build isolated object arena"]
    Arena --> Edited["Call compiled edited function"]
    Edited --> Dispatch{"Recorded function_reference call?"}
    Dispatch -->|yes| Mock["Apply effects and return mock value"]
    Mock --> Edited
    Dispatch -->|no: function returned| Compare["Compare return and final memory"]
  end
~~~

The JSON fields have different jobs. Separating them prevents the test from accidentally using an expected answer as an input.

| Snapshot data | When the SDK uses it | Example |
|---|---|---|
| **arguments** and **inputs** | Before the edited function starts | Set argument 0 to 3 and copy recorded entry bytes into the arena |
| **pointerEdges** and **objects** | While building the arena | Recreate that two pointers refer to the same object |
| **mockCalls[].result** and **mockCalls[].effects** | At that call boundary | Return the recorded scalar and apply caller-visible bytes |
| **expectedReturn** and **expectedOutputs** | After the edited function returns | Compare the computed return and final observable memory |

## Stage 1: Creating snapshots from a TTD trace

### 1. Select the trace and analyzed function

Snapshot generation uses a finalized trace and function metadata already known to the open project. The backend derives the target's module, RVA, prototype, instruction/p-code data, and generated test snapshot directory. The RPC caller selects the trace and function; it does not supply arbitrary instruction data or an output directory.

The trace must contain an invocation of the selected function. A per-target invocation limit can reduce the number of records; zero means there is no configured limit. Each accepted invocation becomes its own JSON file. If there is no invocation, the result is **no_invocations**. If invocations exist but none can be represented safely, the result is **unsupported**. A target can also be **failed** because of an operational error. One batch may create snapshots for some targets while reporting others as unsupported.

The trace identity written to a snapshot is a deterministic, path-free identifier derived from the normalized trace path. It is provenance, not a hash of trace contents and not a memory address. The snapshot stores the target's module basename and RVA, so the test does not depend on the process's loaded image base.

### 2. Prove a supported ABI and memory model before replay

The extractor first makes a conservative static plan from the analyzed function prototype, decoded instructions, and Sleigh Low P-code. The plan answers questions such as:

- Where are the function's parameters and return value stored under the ABI?
- Does a value passed in a register actually flow into a memory address?
- Which pointer and global paths can be named without storing a process-specific address?
- Which direct CALLs and proven terminal tail JMPs can be represented as ordered mocks?
- Which byte ranges are inputs, outputs, or mock effects?

TTD supplies the concrete instruction order and machine state for each invocation. For a body with a conditional branch or loop, the extractor observes the instruction addresses that actually execute, then visits the corresponding Sleigh Low-P-code operations in that order. At each observed instruction, a bounded instruction-local interpreter reads the callback's GPR/XMM values and evaluates the Low-P-code needed to compute concrete LOAD/STORE addresses and bytes. The provenance pass separately explains which argument, nested object, or direct module global owns those addresses. Replay compares each successfully interpreted access with those proven ranges; a missing or out-of-range route rejects the invocation with the instruction RVA and p-code operation index. The interpreter does not carry symbolic provenance across the whole function, build High P-code, construct a decompiler CFG, or execute the decompiler's C output. It cannot invent an object root from a raw address. An eight-byte value is not assumed to be a pointer just because its width is eight bytes or its displayed type is **undefined8**, **int8**, or **uint8**. A pointer-like root must be proven to reach a memory address in a supported form.

The production snapshot adapter currently targets little-endian Windows x64 with a 64-bit pointer width. It supports positional integer, Boolean, enum, modeled pointer, opaque unknown-type scalar, binary32, and binary64 arguments beyond the first four slots. Slots zero through three use RCX/RDX/R8/R9 or the matching XMM0-XMM3 register; later slots use eight-byte stack locations. Target and direct-mock TTD callbacks are verified to expose the callee-entry stack shape, so argument five is at RSP+0x28. Scalar returns use RAX and floating-point returns use XMM0. A proven pointer return must point into an object represented by the snapshot. Known and unknown scalar values up to eight bytes can be recorded as bit patterns. The compiled trace fixtures exercise mixed six-position calls, an eight-integer call that validates positions one through eight for both target and mock arguments, and an eight-position pointer graph with a null fifth argument, a stack pointer aliasing a register root, two stack aliases to one nested object, and a nested path reached through a stack parameter. A separate fifth-position stack pointer mock records a caller-observed memory effect. These cases verify that portable identities use argument ordinals and object IDs, not original stack addresses.

When a recovered prototype omits storage annotations or marks the convention unknown, the proof can derive the normal positional Windows x64 storage from type and parameter order. Explicit storage is authoritative and must agree with the ABI. Some unknown or integer-typed parameters become object roots only when p-code proves that their positional value is used as an address. The SDK can then pass an arena address as integer bits while retaining the edited source's integer type.

For memory-bearing functions, branches and loops no longer cause rejection merely because the static CFG has several paths or a back edge. Each accepted invocation builds its memory plan from only the instructions TTD observed for that invocation; another invocation can produce a different plan for another branch or iteration count. Fixed field offsets, nested pointer paths, direct module-global addresses, and supported bounded affine offsets can be represented when current p-code provenance proves them. The concrete interpreter checks the effective address on each observed memory instruction against those ranges. An index must be nonnegative and stay inside the bounded object. Dynamic values that cannot be related to a captured argument or a stable root, dynamically indexed pointer tables, failed memory operations, and unbounded address arithmetic remain unsupported. The interpreter is instruction-local: it obtains concrete values from TTD at each step and evaluates that instruction's Low P-code, while the separate provenance pass tracks supported address origins through the observed instruction path. A compiled virtual-dispatch fixture also proves one memory-bearing path through an indirect mock: the receiver is captured as an object, the vtable dispatch pointer is excluded, the callee's observed state change is recorded as a caller-visible mock effect, and the caller's later field read contributes to its return. This remains bounded path-guided analysis rather than a general symbolic executor; unproven paths and effects remain unsupported.

### 3. Find each invocation and pair its entry with the right return

The replay pass walks the TTD trace in order. At target entry it captures the current thread identity and trace position, ABI argument values, and memory needed for the planned roots. It keeps active invocation frames per thread until their matching return.

Ordinary direct calls have a decoded CALL boundary and a return address at the CALL fallthrough. A normal indirect CALL is eligible when the same-image candidate functions and their scalar ABIs are known: TTD supplies the actual destination on each invocation, so one reused callsite can resolve to different callees. The snapshot stores both pieces needed for isolated execution: stable target module/RVA identity, plus the location of the function-pointer slot as a captured object ID and byte offset. It does not serialize the process address. This lets the test runtime redirect the actual pointer in the reconstructed object before the edited function runs.

```mermaid
flowchart LR
  A[Captured vtable or function-pointer slot] -->|saved slot -> target RVA| B[Snapshot JSON]
  B --> C[Rebuild object/global memory]
  C -->|patch slot| D[Cached executable trampoline]
  D -->|target identity + original ABI arguments| E[Ordered mock dispatcher]
  E -->|effects and recorded return| F[Edited function resumes]
```

Generated C++ retains the original indirect-call expression. The trampoline captures the Windows x64 argument registers, XMM registers, and stack arguments, passes the stable original target identity to the same dispatcher used for ordinary mocks, applies recorded effects, and returns the recorded value in the correct return register. One trampoline is cached per original module/RVA, so multiple slots for the same target reuse it. A compiled regression verifies preserved call syntax, relocation, executable page protection, target-identity checking, mock effects, and return propagation. This supports captured slots in bounded objects or direct module globals and supported same-image ABIs; unresolved/external targets or unsupported calling conventions remain non-hermetic. Optimized code can also enter a function through an indirect tail jump instead of a CALL. For the supported Windows x64 tail-call shape, the original caller return address is read from the stack pointer at that indirect-jump entry. If the return boundary cannot be established, the invocation cannot be safely delimited.

A return address alone is not a unique frame identifier. Recursive calls can use the same static CALL instruction, and therefore the same return address, at multiple depths. Replay also tracks nested CALL/RET depth for each open invocation and mock. It closes a frame only when both return address and dynamic nesting depth match. This prevents an inner recursive return from being mistaken for an outer return. For example, in **FUN_140001180(3) -> FUN_1400011B0(2) -> FUN_140001180(1) -> ...**, the inner **FUN_1400011B0(0)** returning 3 must not be recorded as the outer **FUN_1400011B0(2)** result, which is 6. The outer **FUN_140001180(3)** then returns 7. Snapshot pairing is separate from the debugger's Step Over command, even though both must handle recursive frames.

Callbacks are thread-specific. The extractor also uses a separate process-wide memory view at relevant callback positions to query committed process memory; a callback's thread-local view can omit memory owned by another thread. This view is for reading bytes and does not change TTD scheduler order.

### 4. Capture entry values and only the memory the function needs

At function entry, the extractor captures scalar argument bits from ABI locations. For a pointer or a p-code-proven address-like argument, it creates a stable object identity and records only the bounded memory ranges required by the proof. Original process pointer values are used while extracting the trace but are not written as replay pointers.

For each proven memory path, the extractor distinguishes:

- **Input bytes**: bytes the tested function reads before it writes them. These must be present when the edited function starts.
- **Final observable bytes**: bytes written by the tested function or a modeled callee, plus captured input bytes whose unchanged final values must remain part of the oracle. They are sampled at target return and checked after the edited function runs.
- **Pointer edges**: pointer fields that connect objects, including explicit null pointers and shared aliases.

A write before the first read of a byte does not make the old byte an input. That byte is part of the target's computation. It can still be included as an expected final output. This prevents setup from pre-populating output with the answer.

Objects are bounded and sparse in meaning: they describe only ranges and pointer relationships needed by this invocation, not a full process-memory dump. The current per-object extent is limited to 64 KiB; individual scalar accesses are at most eight bytes. Nested pointer fields are followed only when the proof establishes that the loaded value is used as a later address. A normal 64-bit scalar field is not automatically treated as a pointer.

Duplicate roots and aliases are preserved as the same object identity. A pointer into the middle of an object is represented by object ID plus offset. Null pointers are represented explicitly. Ambiguous partial overlaps, unreadable memory, overflowing paths, negative or oversized indexes, and paths outside an object fail closed.

Direct module globals can be roots when an instruction's address directly resolves into the selected image. The trace-time absolute address is normalized to module name and RVA. The SDK later resolves the global to its arena allocation. Indirect global pointers, TLS roots, and stack locals are not supported as roots by the current production extractor.

### 5. Turn supported same-image callees into ordered mocks

The tested function's own logic remains the function that will run in the SDK test. A direct CALL from that function to another analyzed function in the same image is treated as an external boundary: the original callee is not called in the test. A supported indirect CALL is treated the same way after TTD reports its concrete destination and the destination matches an analyzed same-image candidate. A proven terminal direct tail JMP to an analyzed same-image function also uses the same mock record, even though TTD reports no call event for the JMP. Instead, the trace records:

- the callee's stable module/RVA identity;
- the call ordinal within the tested invocation and its occurrence among calls to that callee;
- the callee arguments observed at the call boundary. For a terminal direct tail JMP, static proof requires these arguments to occupy unchanged Windows x64 positional registers from the tested function entry; replay captures them before the target body runs;
- the immediate return value;
- memory bytes that the caller later observes as effects of that call. For a terminal tail JMP, the target's proven output ranges are recorded at the shared return boundary as the tail mock effects.

For an indirect CALL, the candidate signature must describe the actual Windows x64 positional ABI used at that site. TTD resolves the original target for each invocation, and the extractor links that identity to the observed pointer slot. At runtime, the selected trampoline carries the slot's recorded target identity, so dispatch checks both call order and the original callee identity even though the source expression remains indirect. If one instruction selects different analyzed same-image functions in separate invocations, each snapshot records and relocates the target it actually reached. For a modeled pointer argument, the extractor can also record a bounded caller-visible memory change made by the selected indirect callee when the caller reads that change after return. This does not authorize copying arbitrary callee memory into the snapshot.

An edited direct call through **function_reference** supplies a stable expected identity and the recorded result is dispatched only when that identity and call order match. An indirect function-pointer call reaches the shared dispatcher through the trampoline installed in its saved slot; there is no `invoke_indirect_call` helper or source transform. The trampoline makes the selected target explicit to the dispatcher and reuses the normal ordered mock/effect logic. A callsite address can appear as diagnostic provenance, but it is not the replay key.

A direct-CALL mock effect is not a dump of every byte the callee happened to write. It contains only bytes the caller later reads, and only when the extractor can prove that those bytes belong to a pointer argument or supported global at that call boundary. A terminal tail-JMP has no separate caller instructions after the callee, so its mock effects cover the target's already-proven output ranges and carry the final bytes observed at the shared target/callee return. The test applies those bytes when the edited function reaches its function_reference call. The caller then sees the same state it saw after the real callee returned.

The trace may show ABI arguments to a callee even when the edited C++ call has no explicit arguments, for example because the decompiler omitted a callee prototype. In that case:

- **mockCalls[n].arguments** are the callee's recorded arguments. They are not the tested function's top-level arguments.
- A memory effect rooted at **mock_argument** identifies the mock call ordinal and the callee argument index that owns the memory.
- If the edited call provides no arguments, the runtime may use the recorded normalized pointer argument to locate the same object in the arena and apply the effect.
- If both edited call and snapshot have arguments, the runtime checks their count and recorded scalar or normalized object values. If either side has no arguments, that argument comparison is skipped; stable callee identity/order, result, effects, and final target return/output checks still apply.

For example, **FUN_140001B00(param_1)** may call **FUN_140001AF0()** in edited source even though the trace's recovered prototype says **FUN_140001AF0** received **param_1**. The mock's argument 0 is still the callee argument captured from the trace. If the effect refers to the same object as **FUN_140001B00** argument 0, both records point to the same object ID. The effect root still means “callee argument,” not “tested function argument.”

If the callee writes an unmodeled location, has an unsupported ABI, belongs to another module, or its return boundary is ambiguous, the extractor does not guess. Reads after a call that cannot be attributed to a proven mock effect or to the tested function's own writes can make the invocation unsupported. Indirect-call candidates with hidden-`this` metadata are currently unsupported, so this describes a remaining limit for virtual dispatch even though ordinary indirect scalar CALLs are supported.

### 6. Capture the result and check hermeticity

At the target's matching normal return, the extractor captures the target's return value and final output ranges. Pointer returns are normalized to null or to an object ID and offset in the captured graph. A pointer outside the graph cannot be replayed safely.

Before accepting the snapshot, the extractor re-reads input and mock-effect paths at the target's return boundary. If an input changed without an explained target/mock write, or a recorded mock effect no longer matches what the caller later observed, the trace does not provide a consistent isolated oracle and the invocation is marked unsupported/non-hermetic.

A second TTD pass audits captured object ranges for writes by another trace thread during the invocation. A concurrent write to reachable memory can mean that the result depended on state outside the target and modeled mocks. The extractor rejects that invocation rather than claiming it is hermetic. This is conservative: a concurrent change to a captured range can reject an invocation even if that changed byte did not affect the return value.

Only completed, validated, hermetic invocations are written as runnable snapshots. Missing returns, incomplete nested calls, unsupported termination, trace gaps, unresolved memory, and unsupported exceptions do not become valid tests. The schema has completion values for exceptions and unsupported termination, but the current SDK adapter accepts only **normal_return**.

### 7. Write one JSON file per accepted invocation

The portable model and JSON serializer validate a record before writing it. JSON field order and formatting are deterministic. The filename includes trace identity, invocation index, and thread identity. The writer uses a temporary file followed by a final rename and does not overwrite a colliding snapshot file.

The service reports counts and per-target status, including diagnostics. A completed RPC operation can have an **unsupported** target result: the request was processed, but no safe runnable snapshot could be made. Structured telemetry covers scheduling, replay outcome, aggregate counts, and bounded diagnostic context. It excludes raw memory, argument values, source text, and full trace paths.

## Stage 2: Using snapshots in SDK tests

### 1. The generated test calls the edited implementation

A generated test includes the edited function's header and passes that compiled function directly to **run_all_snapshots**, for example the address of **FUN_140001000**. The generated executable is the test project compiled from the edited C++ sources and SDK runtime.

It does not call the original function by using its trace address or by resolving **TargetAddress::main_executable(...)**. The **targetFunction** module/RVA and prototype fingerprint are metadata for confirming that a JSON record belongs to the edited function. During the scoped test, **function_reference** and **data_reference** references inside edited code are routed by the SDK test context to mock dispatch and arena globals. Outside the test scope, those references retain normal runtime-patch behavior.

The runner enumerates regular JSON files in the function's snapshot directory in filename order and runs each as one invocation test. It rejects a missing directory, an empty snapshot directory, JSON symbolic links, and unsafe/unreadable inputs. Each JSON file is bounded to 64 MiB. The per-invocation arena is bounded to 256 MiB total.

### 2. Validate before running user code

Before calling the edited function, the adapter checks:

- schema major version;
- target module basename and RVA;
- the edited function's prototype fingerprint;
- Windows x64, 64-bit pointer width, and little-endian encoding;
- normal completion, hermetic status, and absence of diagnostics;
- required arrays and object graph consistency.

A stale prototype or snapshot for another function is rejected before the function runs. Module identity is compared case-insensitively by basename and RVA is exact. The original executable is not loaded for this check.

### 3. Build a private arena and reconstruct entry state

The test runtime allocates each listed object using its recorded size and alignment. It fills new bytes with a recognizable poison value first, so data not explicitly injected is less likely to look accidentally initialized.

It then reconstructs the pointer graph. Pointer edges write either an arena pointer to the correct object and offset or a null pointer into each recorded pointer field. Shared aliases resolve to the same allocation. Finally, the runtime copies **inputs** into their resolved paths. It never copies **expectedOutputs** into memory.

Top-level function arguments are materialized from their recorded values:

- scalar and opaque values are copied from exact recorded bytes;
- pointer and reference arguments are mapped to arena addresses;
- null pointers remain null;
- an integer-typed argument that p-code proved is an object pointer receives the arena address as integer bits, preserving the edited function's declared type;
- function-pointer arguments and unsupported reference forms require a specific adapter and are rejected by the current workflow.

Because the test function is compiled by the local C++ compiler, it receives ordinary C++ arguments. The SDK does not emulate the original CPU register file. ABI register locations were needed to extract trace values; the test executable's own calling convention delivers reconstructed values to the edited function.

### 4. Route globals into the arena

A generated **data_reference** in edited code carries stable module/RVA identity. During a snapshot test, the context resolves that identity to the matching global alias in the snapshot object graph and returns the corresponding arena address.

Edited code can therefore read and update modeled global state without loading the original executable's global memory. Global input bytes are injected through **inputs**; global final values are compared through **expectedOutputs**. A global that was not captured or cannot be matched to a normalized alias is not resolved by reaching into the original image.

### 5. Dispatch mock calls and apply effects at the right moment

When edited code reaches a generated **function_reference**, the active test context consumes the next recorded mock call. It checks callee module/RVA and order. If both argument lists are present, it checks their count and recorded scalar or normalized object values. Extra, missing, reordered, or different calls fail the test.

The runtime applies that mock's caller-visible **effects** at this point, then supplies the recorded result. Scalar results come from recorded bytes; pointer results are reconstructed as null or an arena pointer. The test does not run the original callee.

After the edited function returns, every recorded mock must have been consumed. Returning early before an expected call or making an extra call fails the test.

#### Important meaning of mock_argument

The JSON root kind **mock_argument** names memory through an argument to one recorded callee. Its meaningful selectors are **callOrdinal** and **callArgumentIndex**. The latter is zero-based in that callee's ABI argument list. It does not mean “argument 0 of the tested function.”

A **mock_argument** path can still resolve to the same underlying object as a tested-function argument. Object IDs preserve that alias. In the example below, the effect writes four bytes at offset 16 in object 1. The mock argument says how the real callee received the object; the object ID says which isolated allocation the test updates.

    {
      "root": {
        "kind": "mock_argument",
        "callOrdinal": 0,
        "callArgumentIndex": 0
      },
      "steps": [],
      "byteOffset": 16
    }

Suppose the effect bytes are **[0, 16, 0, 0]**. In little-endian order, that is the 32-bit value **0x00001000** (4096). At mock return, the runtime writes it into the arena object at offset 16. If the tested function then reads that field and adds the recorded mock result 2, the tested function's expected return can be **0x1002**. The mock effect is state visible after the callee; it is not another top-level test argument.

### 6. Compare without repairing the result

After the compiled edited function returns, the runtime confirms that it consumed all recorded mock calls, then compares:

- scalar return values by exact bytes;
- pointer returns by nullness or normalized object ID and offset;
- each **expectedOutputs** range by exact bytes at its normalized path.

The runtime does not preload the expected return or expected output bytes. The edited function must compute and write the right result itself. A wrong return, omitted write, write to the wrong field, or incorrect global update remains visible as a test failure.

## Reading the schema-v1 JSON

Each file describes exactly one target invocation. Schema version 1.3 is the current writer version. This is a simplified view of the top-level structure:

    {
      "schemaVersion": { "major": 1, "minor": 0 },
      "traceIdentity": "ttd-...",
      "targetFunction": { "module": "app.exe", "relativeEntry": 4480 },
      "abi": {
        "architecture": "x86:LE:64:default",
        "pointerWidth": 64,
        "byteOrder": "little_endian",
        "callingConvention": "windows-x64",
        "prototypeFingerprint": "fnv1a64:..."
      },
      "invocation": {
        "index": 0,
        "threadIdentity": 2,
        "entryPosition": { "sequence": 150, "step": 497 },
        "completionPosition": { "sequence": 150, "step": 527 },
        "completion": "normal_return",
        "hermetic": true,
        "exceptionType": ""
      },
      "arguments": [],
      "objects": [],
      "pointerEdges": [],
      "inputs": [],
      "mockCalls": [],
      "expectedOutputs": [],
      "expectedReturn": null,
      "diagnostics": []
    }

| Field | Meaning |
|---|---|
| **schemaVersion** | JSON contract version. A different major version is incompatible; a compatible optional extension can use a later minor version. |
| **traceIdentity** | Path-free trace provenance identifier. It is not an instruction address or a content hash. |
| **targetFunction** | Tested module basename and image-relative entry RVA. It is stable across ASLR. |
| **abi** | Architecture, pointer width, byte order, calling convention, and analyzed prototype fingerprint. The SDK rejects incompatible or stale records. |
| **invocation** | Invocation ordinal, TTD thread and sequence/step positions, completion, hermetic flag, and exception metadata. Positions explain where the sample came from; they are not replay addresses. |
| **arguments** | The tested function's entry arguments, in prototype order. These differ from callee arguments in **mockCalls**. |
| **objects** | Arena allocation descriptions: invocation-local object ID, byte size, alignment, and stable aliases. |
| **pointerEdges** | Data-pointer fields connecting objects, including explicit null edges. They preserve shared aliases without saving original pointer bits. |
| **functionPointers** | Executable function-pointer slots: source object ID and byte offset, plus stable original target module/RVA. During SDK setup, each slot is replaced with the cached target trampoline address. |
| **inputs** | Read-before-write bytes that must be present at function entry. Each item is a normalized path plus bytes. |
| **mockCalls** | Ordered same-image direct CALLs, TTD-resolved indirect CALLs, and proven terminal tail JMPs to replace. Each has stable callee identity, call order, captured callee arguments, result, completion, and any modeled effects. |
| **mockCalls[].argumentVerification** | One boolean per recorded callee ABI position. Runnable snapshots require every position to be verified; a missing or false position is unsupported because its value may be stale volatile-register state. The legacy **verifyArguments** field remains true for schema-v1 compatibility, and a false value is rejected. |
| **expectedOutputs** | Final observable memory bytes, including caller writes, modeled callee writes, and preserved captured inputs. They are compared after execution and are never injected at entry. |
| **expectedReturn** | Expected scalar, null pointer, or normalized object pointer. It is null for a void return. |
| **diagnostics** | Stable error code, message, and remediation for unsupported or non-hermetic records. Runnable records have no diagnostics. |

### Values

A value contains **kind**, **typeFingerprint**, **bytes**, and **object**.

- **scalar** stores exact bytes for an integer, Boolean, enum, floating-point value, or other supported scalar.
- **opaque_bytes** stores bytes whose meaning is not interpreted by this adapter.
- **null_pointer** explicitly represents null.
- **object_pointer** refers to **{ objectId, offset }** in the invocation's object graph. Its pointer is rebuilt inside the arena; original address bits are not used as the test pointer.

For example, four bytes **[7, 0, 0, 0]** are little-endian integer 7. The type fingerprint distinguishes how the bytes were analyzed. A type such as **undefined8** alone does not prove that its value is an address.

### Roots and paths

A memory path has a root, zero or more relative steps, and a final **byteOffset**.

The schema vocabulary includes these root kinds:

- **function_argument**: **argumentIndex** selects an argument of the tested function.
- **this_pointer**: reserved for an implicit object pointer. The current production ABI proof rejects implicit **this**.
- **module_global**: **module** and **relativeAddress** select a direct image global.
- **thread_local_storage**: a stable TLS key. It exists in the portable model, but production extraction and SDK replay do not support TLS.
- **mock_argument**: **callOrdinal** and **callArgumentIndex** select an argument of one mock callee. Here the argument index belongs to the callee.

Some root JSON objects contain selector fields that do not apply to that root kind. Interpret fields according to **kind**. In particular, never interpret the **argumentIndex** field of a **mock_argument** root as the tested function's parameter index.

Path steps can add a field displacement, select an array element by index and stride, or follow a pointer field. The schema can describe more forms than the current extractor emits: production code accepts only memory shapes its p-code proof and bounds can establish.

Module globals and functions use module basenames plus RVAs. Object IDs are local to one snapshot. They only have meaning inside that JSON file and are not process addresses or stable IDs across invocations.

## Concrete walkthroughs

These small examples connect source code to observed TTD values and then to the SDK test. Names such as **helper_** and **counter_** stand for aliases generated for edited source. Snapshot module names and RVAs below are illustrative.

The code blocks focus on function implementations. A generated C++ module also has its module declaration, imports, type declarations, and aliases around these excerpts.

### 1. Scalar call: record a result, run the edited caller

The trace shows the helper receiving 3 and returning 6. The tested function adds 1 and returns 7.

~~~cpp
std::int32_t traced_helper(std::int32_t value)
{
    return value * 2;
}

std::int32_t edited_target(std::int32_t value)
{
    return helper_(value) + 1; // In snapshot tests, helper_ returns the recorded mock result.
}
~~~

The top-level **arguments** belong to **edited_target**. The arguments under **mockCalls[0]** belong to **traced_helper**.

~~~json
{
  "arguments": [
    { "kind": "scalar", "typeFingerprint": "type.int4", "bytes": [3, 0, 0, 0], "object": null }
  ],
  "mockCalls": [
    {
      "callee": { "module": "app.exe", "relativeEntry": 4096 },
      "callOrdinal": 0,
      "arguments": [
        { "kind": "scalar", "typeFingerprint": "type.int4", "bytes": [3, 0, 0, 0], "object": null }
      ],
      "result": { "kind": "scalar", "typeFingerprint": "type.int4", "bytes": [6, 0, 0, 0], "object": null },
      "effects": []
    }
  ],
  "expectedReturn": {
    "kind": "scalar", "typeFingerprint": "type.int4", "bytes": [7, 0, 0, 0], "object": null
  }
}
~~~

The SDK does not execute **traced_helper**. It sees **helper_(3)**, matches the next mock by callee identity and call order, returns 6, and verifies that the compiled **edited_target** returns 7.

A generated GoogleTest follows this pattern; the project generator supplies the identity and fingerprint values:

~~~cpp
TEST(EditedTarget, ReplaysObservedInvocation)
{
    const auto count = recode::patch::test::run_all_snapshots<&edited_target>(
        snapshot_directory, target_identity, prototype_fingerprint);
    EXPECT_EQ(count, 1U);
}
~~~

### 2. Mock memory effect: the caller reads bytes changed by a callee

In the real execution, a helper receives an object pointer, writes a 32-bit field at offset 16, and returns 2. The edited caller's recovered call has no explicit argument, but it reads the same object after the call.

~~~cpp
struct SampleObject
{
    std::uint32_t reserved[4]; // Four words place observed at byte offset 16.
    std::int32_t observed;
};

std::int32_t traced_helper(SampleObject* object)
{
    object->observed = 0x1000;
    return 2;
}

std::int32_t edited_caller(SampleObject* object)
{
    const auto result = helper_(); // The lifted call omits the unrecovered argument.
    return result + object->observed;
}
~~~

Both the tested function argument and the callee argument name the same captured object. The mock-effect path is rooted at the callee argument, then uses that shared object identity to find the arena allocation.

~~~mermaid
flowchart LR
  TargetArg["edited_caller argument 0"] --> Object["objectId 1"]
  MockArg["mockCalls[0] argument 0"] --> Object
  Object --> Field["byte offset 16"]
  Field -->|effect writes 0x1000| Read["edited caller reads observed"]
  MockResult["mock returns 2"] --> Add["caller adds result and field"]
  Read --> Add
  Add --> Return["expectedReturn = 0x1002"]
~~~

A simplified fragment of the snapshot is:

~~~json
{
  "arguments": [
    { "kind": "object_pointer", "typeFingerprint": "type.SampleObject*", "bytes": [],
      "object": { "objectId": 1, "offset": 0 } }
  ],
  "objects": [
    {
      "objectId": 1, "byteSize": 20, "alignment": 4,
      "aliases": [
        {
          "root": { "kind": "function_argument", "argumentIndex": 0, "module": "", "relativeAddress": 0, "threadLocalKey": "", "callOrdinal": 0, "callArgumentIndex": 0 },
          "steps": [], "byteOffset": 0
        },
        {
          "root": { "kind": "mock_argument", "argumentIndex": 0, "module": "", "relativeAddress": 0, "threadLocalKey": "", "callOrdinal": 0, "callArgumentIndex": 0 },
          "steps": [], "byteOffset": 0
        }
      ]
    }
  ],
  "inputs": [],
  "mockCalls": [
    {
      "callee": { "module": "app.exe", "relativeEntry": 4080 },
      "callOrdinal": 0,
      "arguments": [
        { "kind": "object_pointer", "typeFingerprint": "type.SampleObject*", "bytes": [],
          "object": { "objectId": 1, "offset": 0 } }
      ],
      "result": { "kind": "scalar", "typeFingerprint": "type.int4", "bytes": [2, 0, 0, 0],
        "object": null },
      "effects": [
        {
          "path": {
            "root": { "kind": "mock_argument", "callOrdinal": 0, "callArgumentIndex": 0 },
            "steps": [],
            "byteOffset": 16
          },
          "bytes": [0, 16, 0, 0]
        }
      ]
    }
  ],
  "expectedOutputs": [],
  "expectedReturn": { "kind": "scalar", "typeFingerprint": "type.int4",
    "bytes": [2, 16, 0, 0], "object": null }
}
~~~

There are no entry inputs for offset 16 because this invocation first reads the field after the mock boundary. The SDK writes the effect before returning 2 from the mock. Little-endian bytes **[0, 16, 0, 0]** mean **0x1000**; adding 2 gives **0x1002**. **mock_argument** means callee argument 0, not tested-function argument 0, even though both point to object 1.

### 3. Global variable: inject old value, compare new value

Suppose the trace starts with global **counter** equal to 40, the function receives 2, and the function adds it to the global and returns the new value.

~~~cpp
std::int32_t edited_add_to_counter(std::int32_t amount)
{
    counter_ += amount; // Generated data_reference alias for the module global.
    return counter_;
}
~~~

The snapshot identifies the global by module and RVA. The test injects 40 before execution, then checks that both the final global bytes and return value are 42.

~~~mermaid
flowchart LR
  Input["module global input = 40"] --> Arena["arena-backed counter"]
  Argument["function argument = 2"] --> Add["edited function adds"]
  Arena --> Add
  Add --> Value["counter becomes 42"]
  Value --> Output["expectedOutputs = 42"]
  Value --> Return["expectedReturn = 42"]
~~~

The test never reads or writes the original executable's global address.

The corresponding snapshot records the old global bytes as an input and the new bytes as an output. This fragment shows the module-relative path; the object alias makes that global resolvable in the arena.

~~~json
{
  "objects": [
    {
      "objectId": 1, "byteSize": 4, "alignment": 4,
      "aliases": [
        {
          "root": {
            "kind": "module_global", "argumentIndex": 0, "module": "app.exe",
            "relativeAddress": 12288, "threadLocalKey": "", "callOrdinal": 0, "callArgumentIndex": 0
          },
          "steps": [], "byteOffset": 0
        }
      ]
    }
  ],
  "inputs": [
    {
      "path": {
        "root": {
          "kind": "module_global", "argumentIndex": 0, "module": "app.exe",
          "relativeAddress": 12288, "threadLocalKey": "", "callOrdinal": 0, "callArgumentIndex": 0
        },
        "steps": [], "byteOffset": 0
      },
      "bytes": [40, 0, 0, 0]
    }
  ],
  "expectedOutputs": [
    {
      "path": {
        "root": {
          "kind": "module_global", "argumentIndex": 0, "module": "app.exe",
          "relativeAddress": 12288, "threadLocalKey": "", "callOrdinal": 0, "callArgumentIndex": 0
        },
        "steps": [], "byteOffset": 0
      },
      "bytes": [42, 0, 0, 0]
    }
  ],
  "expectedReturn": {
    "kind": "scalar", "typeFingerprint": "type.int4",
    "bytes": [42, 0, 0, 0], "object": null
  }
}
~~~


### 4. Mutual recursion: match a return to the correct frame

~~~cpp
std::int32_t FUN_140001180(std::int32_t value)
{
    if (value < 1)
        return 2;
    return FUN_1400011B0(value - 1) + 1;
}

std::int32_t FUN_1400011B0(std::int32_t value)
{
    if (value < 1)
        return 3;
    return FUN_140001180(value - 1) + 2;
}
~~~

For **FUN_140001180(3)**, the trace's nested calls return as follows:

~~~mermaid
sequenceDiagram
  participant A as FUN_140001180(3)
  participant B as FUN_1400011B0(2)
  participant C as FUN_140001180(1)
  participant D as FUN_1400011B0(0)
  participant Host as Test harness
  A->>B: call with 2
  B->>C: call with 1
  C->>D: call with 0
  D-->>C: return 3
  C-->>B: return 4
  B-->>A: return 6
  A-->>Host: final return 7
~~~

The inner 3 belongs to **FUN_1400011B0(0)**; the outer callee returns 6, and the original target returns 7. Static return addresses can repeat in recursion, so the extractor also tracks dynamic nested CALL/RET depth before closing a frame.

## Interesting cases and support boundaries

### Recursion and repeated return addresses

A static return PC can occur at several recursive depths. Matching only by address can attach an inner callee result to an outer call. Replay tracks dynamic nesting as well as return PC, per thread, for target invocations and mocks. The snapshot must contain the result belonging to the exact call frame.

### Optimized indirect tail calls

An indirect tail jump may enter a selected function without an ordinary CALL event. On the supported Windows x64 stack shape, the extractor uses the return PC already on the stack. If the slot cannot be read or does not identify a valid boundary, the extractor rejects the invocation instead of fabricating an interval.

### Terminal direct tail JMPs

A function can finish with a direct JMP to another same-image function. TTD reports callbacks for CALL, RET, and indirect jumps, but a direct JMP is not a call event. The extractor therefore cannot wait for a dynamic call-entry callback to learn the tail callee arguments.

For the narrow supported case, the proof establishes that the function is a straight-line body ending in one unconditional direct JMP, the destination has an analyzed same-image prototype, the target and callee return ABIs match, and every callee argument uses the same positional register as an unchanged target-entry argument. The extractor opens a pending tail mock when the tested function is entered, before those arguments can be overwritten. The callee RET reaches the original caller return PC, which closes both the mock and the tested function interval.

~~~mermaid
sequenceDiagram
    participant Caller as Original caller
    participant Target as Tested function
    participant Callee as Tail-JMP callee
    participant TTD as Snapshot replay
    Caller->>Target: CALL (ordinary entry boundary)
    TTD->>TTD: Capture target inputs and prepare tail mock
    Target->>Target: Run proven straight-line prefix
    Target->>Callee: JMP (no TTD call callback)
    Callee->>Callee: Run original callee in the recorded trace
    Callee-->>Caller: RET to original caller's return PC
    TTD->>TTD: Capture mock result/effects and finish target outputs
~~~

Because there is no code in the caller after a terminal tail transfer, the tail mock effect plan uses the target's statically proven output ranges and captures their final trace bytes at the shared return boundary. The SDK still dispatches the edited source's function_reference and applies those effects in isolation. Conditional branches, indirect terminal jumps, self tail-recursion, a changed or computed callee argument register, mismatched return ABIs, and bodies with ambiguous control-flow exits remain unsupported.
### Unknown and integer-shaped pointers

Decompiler output can use **undefined8**, **int8**, **uint8**, or an unresolved **indirect** marker for an address. Width and name do not establish pointer identity. Fixed-offset p-code must show that the exact positional value reaches an effective address. If it does, the JSON can store an object reference and the test substitutes an arena address without changing the edited signature. If the value is used only as an integer, it remains scalar bytes.

### Callee prototype omits arguments in edited source

A callee's real trace ABI can contain arguments even when the edited call expression is empty. Those values alone do not prove the edited call supplied them: volatile registers may hold unrelated residual bits. The current SDK therefore rejects such a snapshot unless the edited call and recovered callee ABI have matching, verifiable positions. A genuine zero-argument callee remains supported with an empty **arguments** array. A pointer effect cannot use a saved pointer from an omitted source argument as a substitute for observing the edited call's boundary. This keeps **mockCalls[].arguments** distinct from top-level **arguments** while preventing stale values from silently authorizing effects.

### Callee changes memory that the caller later reads

The extractor attaches only proven caller-visible bytes to the relevant mock boundary. The SDK writes those bytes immediately before returning the mock result. The edited caller then reads the same state transition. Unobserved callee writes are omitted because reproducing them is unnecessary for the caller's observed behavior and could claim more than the trace proves.

If the caller wrote the same bytes before the call, the latest proven boundary may supply the value when the caller subsequently reads it. If the caller writes those bytes again after the call, that later target write takes precedence. If a read cannot be attributed to the target's own prior write or a modeled call effect, extraction fails rather than guessing.

### Direct-call return evidence and register saves

A direct callee's recovered return type can be incomplete. The extractor accepts an unknown return only in a narrow case: its width is one to four bytes, and the caller's immediately following p-code uses the low RAX/EAX result as an integer. For example, a one-byte return can be zero-extended into EAX and added to another value. This evidence establishes an opaque scalar result; it does not establish a pointer. Unknown pointer-sized results, or results with no immediate integer-use evidence, remain unsupported unless the return's object origin is independently proven.

For a memory-bearing caller, an address origin is allowed to survive a validated Windows x64 CALL only in a full-width nonvolatile integer register, such as RBX, RBP, RSI, RDI, or R12-R15. Volatile register values are invalidated across the call. Exact matching register-save PUSH/POP pairs are normalized as value preservation so their stack bookkeeping does not look like an application object access. This does not make stack locals valid snapshot roots; unmatched stack operations and ordinary stack-local memory remain unsupported.
### Direct globals, nested pointers, nulls, and aliases

A direct global can be input or output like an argument-backed object. Nested pointer edges build a graph of allocations, and repeated pointers to the same object preserve aliasing. Null edges are preserved explicitly. The test rebuilds these relationships with arena addresses, so edited code observes the same object relationships without using original process addresses.

### Floating-point values and pointer returns

Binary32 and binary64 values are captured from and returned through Windows x64 XMM locations, with exact bytes compared. Supported pointer returns are normalized to null or to an object ID and offset. Returning an address outside the captured graph is unsupported because the isolated test cannot safely recreate that process object.

### Concurrent writes and hermeticity

A trace may contain other threads. A write to an object reachable by the tested function during its invocation can influence the result. A second audit checks captured ranges and rejects concurrent mutation that cannot be isolated. This conservative check may reject some executions that appear harmless, but avoids publishing a misleading deterministic test.

### Fail-closed cases

Current production extraction/runtime does not claim general symbolic execution. Important unsupported cases include:

- non-Windows-x64 or big-endian test ABI, variadic functions, implicit **this**, or by-value aggregates;
- function-pointer arguments, unsupported return shapes, non-returning functions, exceptions, or incomplete/ambiguous trace intervals;
- indirect or external-module calls, unsupported callee ABI, and unmodeled call side effects;
- stack locals, TLS, indirect global pointers, arbitrary escaping pointers, or memory not rooted in a proven argument/object or direct module global;
- dynamic memory accesses whose concrete instruction path is not observed, whose p-code address provenance cannot be rooted, or whose index is overflowing, negative, or outside the bounded object; dynamically indexed pointer tables and recursive memory effects;
- trace gaps, unreadable bytes, ambiguous object overlaps, or unexplained cross-thread mutation.

These are limits of the current portable snapshot contract and adapter, not claims that the source function itself is invalid. A diagnostic means the extractor cannot yet prove a faithful isolated record for that invocation.

## Implementation and test references

The main implementation and contracts are:

- [TTD analysis overview](../services/debugger/win_ttd/analysis/README.md)
- [Snapshot extraction service](../services/debugger/win_ttd/analysis/trace_test_snapshot_extractor.cppm)
- [Snapshot planning and replay model](../services/debugger/win_ttd/analysis/trace_test_snapshot_model.cppm)
- [Sleigh Low-P-code proof](../services/debugger/win_ttd/analysis/trace_test_snapshot_proof.cppm)
- [TTD replay, call pairing, effects, audit, and persistence](../services/debugger/win_ttd/analysis/trace_test_snapshot_replay.cppm)
- [JSON serialization](../services/debugger/win_ttd/analysis/trace_test_snapshot_json.cppm)
- [Portable JSON model](../core/domain/function_test_snapshot.cppm)
- [Portable extraction service contract](../core/contracts/trace_test_snapshot.cppm)
- [SDK patch module overview](../sdk/patch/README.md)
- [Scoped snapshot context and reference routing](../sdk/patch/snapshot_test_context.cppm)
- [SDK snapshot test runtime](../sdk/patch/snapshot_test_runtime.cppm)
- [Runtime RPC snapshot request documentation](../runtime/rpc/API.md)

Prior task reports explain why important boundaries exist and how they were fixed:

- [Initial TTD snapshot design and plan](../tasks/2026-10-03_22-18-18_ttd-snapshot-testing.md)
- [Snapshot edge-case plan](../tasks/2026-10-03_22-18-18_ttd-snapshot-plan.md)
- [Initial extraction failure investigation](../tasks/2026-10-04_17-52-49_function-snapshot-failures.md)
- [Callback and tail-jump snapshot fix](../tasks/2026-10-04_19-23-24_callback-tailjump-snapshot-fix.md)
- [Opaque object and pointer normalization case](../tasks/2026-10-04_20-13-57_fun-1400018b0-snapshot.md)
- [Recursive callee return correlation fix](../tasks/2026-10-04_23-58-39_recursive-callee-return-correlation.md)
- [Unrooted memory and post-call effects](../tasks/2026-10-05_00-50-26_snapshot-unrooted-memory-after-callee.md)
- [Zero-argument edited call and callee return case](../tasks/2026-10-05_08-33-01_fun-140001b00-snapshot-return.md)

## Summary

A snapshot is a compact, portable description of one real invocation. Stage 1 uses TTD for actual values and call boundaries, plus a conservative p-code proof for safe memory identities. Stage 2 rebuilds only the recorded state in a private arena, runs the edited function compiled by the local test project, replaces selected callees with ordered recorded mocks, and compares the function's own return and final memory. The original executable supplies observations; it is not part of the isolated test run.
