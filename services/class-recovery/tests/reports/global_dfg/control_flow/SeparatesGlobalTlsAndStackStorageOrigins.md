# Global DFG Integration Report: SeparatesGlobalTlsAndStackStorageOrigins

The same numeric absolute address is accessed through process-wide memory and an explicit TLS address space; matching frame-relative slots are accessed by two independent stack activations, and another stack access follows a dynamically aligned temporary base. Exact nonrecursive frame coordinates permit a local stack query to resolve its STORE while cross-frame reuse and a same-function query across a nested call remain explicitly unresolved without a dynamic activation token. A direct call writes the TLS template before its caller reads a four-byte subrange through an exported synthetic region coordinate. Storage-space and frame evidence control aggregation; source sketches are explanatory oracles only.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["absolute_global_slot_reader<br/>ram:0xa20000"])
CALL_F1(["absolute_global_slot_writer<br/>ram:0xa20100"])
CALL_F2(["tls_slot_reader<br/>ram:0xa20200"])
CALL_F3(["tls_slot_writer<br/>ram:0xa20300"])
CALL_F4(["stack_frame_flags_writer<br/>ram:0xa20400"])
CALL_F5(["stack_frame_flags_reader<br/>ram:0xa20500"])
CALL_F6(["dynamically_realigned_stack_reader<br/>ram:0xa20600"])
CALL_F7(["tls_template_call_reader<br/>ram:0xa20700"])
CALL_F8(["stack_frame_call_boundary_reader<br/>ram:0xa20800"])
CALL_F7 -->|O1 at ram:0xa20700 / direct| CALL_F3
CALL_F8 -->|O4 at ram:0xa20803 / direct| CALL_F4
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
class CALL_F3 reportFunction;
class CALL_F4 reportFunction;
class CALL_F5 reportFunction;
class CALL_F6 reportFunction;
class CALL_F7 reportFunction;
class CALL_F8 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use an immutable analysis-owned view (epoch 1) pinned to Global DFG target revision 1. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| absolute_global_slot_reader | none | no | none |
| absolute_global_slot_writer | none | no | none |
| tls_slot_reader | none | no | none |
| tls_slot_writer | none | no | none |
| stack_frame_flags_writer | class-recovery-stack-origin-fixture | yes | none |
| stack_frame_flags_reader | class-recovery-stack-origin-fixture | yes | none |
| dynamically_realigned_stack_reader | class-recovery-stack-origin-fixture | yes | none |
| tls_template_call_reader | none | no | none |
| stack_frame_call_boundary_reader | class-recovery-stack-origin-fixture | yes | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| absolute_global_slot_reader | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| absolute_global_slot_writer | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| tls_slot_reader | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| tls_slot_writer | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| stack_frame_flags_writer | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| stack_frame_flags_reader | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| dynamically_realigned_stack_reader | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| tls_template_call_reader | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| stack_frame_call_boundary_reader | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| absolute_global_slot_reader | ram:0xa20000 | 1 | 2 | 4 | 0 | 1 | yes |
| absolute_global_slot_writer | ram:0xa20100 | 1 | 2 | 4 | 0 | 1 | yes |
| tls_slot_reader | ram:0xa20200 | 1 | 2 | 4 | 0 | 1 | yes |
| tls_slot_writer | ram:0xa20300 | 1 | 2 | 4 | 0 | 1 | yes |
| stack_frame_flags_writer | ram:0xa20400 | 1 | 5 | 9 | 0 | 1 | yes |
| stack_frame_flags_reader | ram:0xa20500 | 1 | 5 | 9 | 0 | 1 | yes |
| dynamically_realigned_stack_reader | ram:0xa20600 | 1 | 7 | 12 | 0 | 1 | yes |
| tls_template_call_reader | ram:0xa20700 | 1 | 3 | 5 | 1 | 1 | yes |
| stack_frame_call_boundary_reader | ram:0xa20800 | 2 | 7 | 12 | 1 | 2 | yes |

## Query observations

No interprocedural query was required for this report.


## Function absolute_global_slot_reader

Entry: ram:0xa20000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct GlobalSlot { unsigned long long bits; };
unsigned long long read_global_slot(void) { return global_slot.bits; }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa20000 | 0 | LOAD | u_a20108:8 | 0x1:8, 0xb00000:8 |
| ram:0xa20001 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xa20000 … ram:0xa20001\nops=2"]
F0_ENTRY -->|entry e1| F0_B1
class F0_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V1["V1 SSA output\nu_a20108:8"]
F0_V2["V2 constant\n0x1:8\n0x1"]
class F0_V2 constantValue;
F0_V3["V3 constant\n0xb00000:8\n0xb00000"]
class F0_V3 constantValue;
F0_V4["V4 constant\n0x0:8\n0x0"]
class F0_V4 constantValue;
F0_O1["O1 LOAD\nB1"]
class F0_O1 loadStoreOperation;
F0_O2["O2 RETURN\nB1"]
F0_V2 -->|input 0| F0_O1
F0_V3 -->|input 1| F0_O1
F0_O1 -->|writes u_a20108:8| F0_V1
F0_V4 -->|input 0| F0_O2
F0_GM_ram_11534336_8{{"GLOBAL ram [0xb00000, 0xb00008&#41;"}}
class F0_GM_ram_11534336_8 globalMemory;
F0_GM_ram_11534336_8 -->|LOAD reads ram:0xb00000 &#40;8 bytes&#41;| F0_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa20000 + 0 | LOAD | V2, V3 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xa20001 + 0 | RETURN | V4 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_a20108:8 | O1 | — |  | yes |
| V2 | constant | 0x1:8 | — | 0x1 |  | yes |
| V3 | constant | 0xb00000:8 | — | 0xb00000 |  | yes |
| V4 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O1 | LOAD | V3 | V1 | 8 | none observed | no |

## Function absolute_global_slot_writer

Entry: ram:0xa20100; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct GlobalSlot { unsigned long long bits; };
void write_global_slot(void) { global_slot.bits = 0x2a; }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa20100 | 0 | STORE | — | 0x1:8, 0xb00000:8, 0x2a:4 |
| ram:0xa20101 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0xa20100 … ram:0xa20101\nops=2"]
F1_ENTRY -->|entry e1| F1_B1
class F1_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F1_V1["V1 constant\n0x1:8\n0x1"]
class F1_V1 constantValue;
F1_V2["V2 constant\n0xb00000:8\n0xb00000"]
class F1_V2 constantValue;
F1_V3["V3 constant\n0x2a:4\n0x2a"]
class F1_V3 constantValue;
F1_V4["V4 constant\n0x0:8\n0x0"]
class F1_V4 constantValue;
F1_O1["O1 STORE\nB1"]
class F1_O1 loadStoreOperation;
F1_O2["O2 RETURN\nB1"]
F1_V1 -->|input 0| F1_O1
F1_V2 -->|input 1| F1_O1
F1_V3 -->|input 2| F1_O1
F1_V4 -->|input 0| F1_O2
F1_GM_ram_11534336_4{{"GLOBAL ram [0xb00000, 0xb00004&#41;"}}
class F1_GM_ram_11534336_4 globalMemory;
F1_O1 -->|STORE writes ram:0xb00000 &#40;4 bytes&#41;| F1_GM_ram_11534336_4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa20100 + 0 | STORE | V1, V2, V3 | — | true | exact under CFG |
| O2 | B1 | ram:0xa20101 + 0 | RETURN | V4 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | constant | 0x1:8 | — | 0x1 |  | yes |
| V2 | constant | 0xb00000:8 | — | 0xb00000 |  | yes |
| V3 | constant | 0x2a:4 | — | 0x2a |  | yes |
| V4 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O1 | STORE | V2 | V3 | 4 | none observed | no |

## Function tls_slot_reader

Entry: ram:0xa20200; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct ThreadSlot { unsigned long long bits; };
unsigned long long read_tls_slot(void) { return tls_slot.bits; }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa20200 | 0 | LOAD | u_a20308:8 | 0x1:8, 0xb00000:8 |
| ram:0xa20201 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0xa20200 … ram:0xa20201\nops=2"]
F2_ENTRY -->|entry e1| F2_B1
class F2_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F2_V1["V1 SSA output\nu_a20308:8"]
F2_V2["V2 constant\n0x1:8\n0x1"]
class F2_V2 constantValue;
F2_V3["V3 constant\n0xb00000:8\n0xb00000"]
class F2_V3 constantValue;
F2_V4["V4 constant\n0x0:8\n0x0"]
class F2_V4 constantValue;
F2_O1["O1 LOAD\nB1"]
class F2_O1 loadStoreOperation;
F2_O2["O2 RETURN\nB1"]
F2_V2 -->|input 0| F2_O1
F2_V3 -->|input 1| F2_O1
F2_O1 -->|writes u_a20308:8| F2_V1
F2_V4 -->|input 0| F2_O2
F2_GM_tls_11534336_8{{"GLOBAL tls [0xb00000, 0xb00008&#41;"}}
class F2_GM_tls_11534336_8 globalMemory;
F2_GM_tls_11534336_8 -->|LOAD reads tls:0xb00000 &#40;8 bytes&#41;| F2_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa20200 + 0 | LOAD | V2, V3 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xa20201 + 0 | RETURN | V4 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_a20308:8 | O1 | — |  | yes |
| V2 | constant | 0x1:8 | — | 0x1 |  | yes |
| V3 | constant | 0xb00000:8 | — | 0xb00000 |  | yes |
| V4 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O1 | LOAD | V3 | V1 | 8 | none observed | no |

## Function tls_slot_writer

Entry: ram:0xa20300; local graph revision: 4; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct ThreadSlot { unsigned long long bits; };
void write_tls_slot(void) { tls_slot.bits = 0x2a; }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa20300 | 0 | STORE | — | 0x1:8, 0xb00000:8, 0x2a:4 |
| ram:0xa20301 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F3_ENTRY([function entry])
F3_B1["B1\nram:0xa20300 … ram:0xa20301\nops=2"]
F3_ENTRY -->|entry e1| F3_B1
class F3_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F3_V1["V1 constant\n0x1:8\n0x1"]
class F3_V1 constantValue;
F3_V2["V2 constant\n0xb00000:8\n0xb00000"]
class F3_V2 constantValue;
F3_V3["V3 constant\n0x2a:4\n0x2a"]
class F3_V3 constantValue;
F3_V4["V4 constant\n0x0:8\n0x0"]
class F3_V4 constantValue;
F3_O1["O1 STORE\nB1"]
class F3_O1 loadStoreOperation;
F3_O2["O2 RETURN\nB1"]
F3_V1 -->|input 0| F3_O1
F3_V2 -->|input 1| F3_O1
F3_V3 -->|input 2| F3_O1
F3_V4 -->|input 0| F3_O2
F3_GM_tls_11534336_4{{"GLOBAL tls [0xb00000, 0xb00004&#41;"}}
class F3_GM_tls_11534336_4 globalMemory;
F3_O1 -->|STORE writes tls:0xb00000 &#40;4 bytes&#41;| F3_GM_tls_11534336_4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa20300 + 0 | STORE | V1, V2, V3 | — | true | exact under CFG |
| O2 | B1 | ram:0xa20301 + 0 | RETURN | V4 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | constant | 0x1:8 | — | 0x1 |  | yes |
| V2 | constant | 0xb00000:8 | — | 0xb00000 |  | yes |
| V3 | constant | 0x2a:4 | — | 0x2a |  | yes |
| V4 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O1 | STORE | V2 | V3 | 4 | none observed | no |

## Function stack_frame_flags_writer

Entry: ram:0xa20400; local graph revision: 5; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void write_stack_local(void) { unsigned int local_flags = 0x2a; }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa20400 | 0 | INT_SUB | RSP | RSP, 0x38:8 |
| ram:0xa20401 | 0 | INT_ADD | u_a20500:8 | RSP, 0x18:8 |
| ram:0xa20402 | 0 | STORE | — | 0x1:8, u_a20500:8, 0x2a:4 |
| ram:0xa20403 | 0 | INT_ADD | RSP | RSP, 0x38:8 |
| ram:0xa20404 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F4_ENTRY([function entry])
F4_B1["B1\nram:0xa20400 … ram:0xa20404\nops=5"]
F4_ENTRY -->|entry e1| F4_B1
class F4_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F4_V3["V3 SSA output\nRSP"]
F4_V4["V4 local entry\nRSP"]
class F4_V4 entryPoint;
F4_V5["V5 constant\n0x38:8\n0x38"]
class F4_V5 constantValue;
F4_V6["V6 constant\n0x18:8\n0x18"]
class F4_V6 constantValue;
F4_V7["V7 constant\n0x1:8\n0x1"]
class F4_V7 constantValue;
F4_V8["V8 constant\n0x2a:4\n0x2a"]
class F4_V8 constantValue;
F4_V9["V9 constant\n0x0:8\n0x0"]
class F4_V9 constantValue;
F4_O1["O1 INT_SUB\nB1"]
F4_O2["O2 INT_ADD\nB1"]
F4_O3["O3 STORE\nB1"]
class F4_O3 loadStoreOperation;
F4_O4["O4 INT_ADD\nB1"]
F4_O5["O5 RETURN\nB1"]
F4_V4 -->|input 0| F4_O1
F4_V5 -->|input 1| F4_O1
F4_O1 -->|writes RSP / input 0| F4_O2
F4_V6 -->|input 1| F4_O2
F4_V7 -->|input 0| F4_O3
F4_O2 -->|writes u_a20500:8 / input 1| F4_O3
F4_V8 -->|input 2| F4_O3
F4_O1 -->|writes RSP / input 0| F4_O4
F4_V5 -->|input 1| F4_O4
F4_O4 -->|writes RSP| F4_V3
F4_V9 -->|input 0| F4_O5
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa20400 + 0 | INT_SUB | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xa20401 + 0 | INT_ADD | V1, V6 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xa20402 + 0 | STORE | V7, V2, V8 | — | true | exact under CFG |
| O4 | B1 | ram:0xa20403 + 0 | INT_ADD | V1, V5 | V3 | true | exact under CFG |
| O5 | B1 | ram:0xa20404 + 0 | RETURN | V9 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | RSP | O1 | — |  | yes |
| V2 | SSA output | u_a20500:8 | O2 | — |  | yes |
| V3 | SSA output | RSP | O4 | — |  | yes |
| V4 | local entry | RSP | — | — |  | yes |
| V5 | constant | 0x38:8 | — | 0x38 |  | yes |
| V6 | constant | 0x18:8 | — | 0x18 |  | yes |
| V7 | constant | 0x1:8 | — | 0x1 |  | yes |
| V8 | constant | 0x2a:4 | — | 0x2a |  | yes |
| V9 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RSP (register offset 0x20, 8 bytes) | O1 INT_SUB input[0] | V4 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O2 INT_ADD input[0] | V1 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O3 STORE input[1] | V2 | u_a20500:8 |
| RSP (register offset 0x20, 8 bytes) | O4 INT_ADD input[0] | V1 | RSP (register offset 0x20, 8 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RSP (register offset 0x20, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O3 | STORE | V2 | V8 | 4 | none observed | no |

## Function stack_frame_flags_reader

Entry: ram:0xa20500; local graph revision: 6; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
unsigned int read_another_stack_activation(void) { unsigned int local_flags = 0; return local_flags; }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa20500 | 0 | INT_SUB | RSP | RSP, 0x38:8 |
| ram:0xa20501 | 0 | INT_ADD | u_a20600:8 | RSP, 0x18:8 |
| ram:0xa20502 | 0 | LOAD | u_a20608:4 | 0x1:8, u_a20600:8 |
| ram:0xa20503 | 0 | INT_ADD | RSP | RSP, 0x38:8 |
| ram:0xa20504 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F5_ENTRY([function entry])
F5_B1["B1\nram:0xa20500 … ram:0xa20504\nops=5"]
F5_ENTRY -->|entry e1| F5_B1
class F5_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F5_V3["V3 SSA output\nu_a20608:4"]
F5_V4["V4 SSA output\nRSP"]
F5_V5["V5 local entry\nRSP"]
class F5_V5 entryPoint;
F5_V6["V6 constant\n0x38:8\n0x38"]
class F5_V6 constantValue;
F5_V7["V7 constant\n0x18:8\n0x18"]
class F5_V7 constantValue;
F5_V8["V8 constant\n0x1:8\n0x1"]
class F5_V8 constantValue;
F5_V9["V9 constant\n0x0:8\n0x0"]
class F5_V9 constantValue;
F5_O1["O1 INT_SUB\nB1"]
F5_O2["O2 INT_ADD\nB1"]
F5_O3["O3 LOAD\nB1"]
class F5_O3 loadStoreOperation;
F5_O4["O4 INT_ADD\nB1"]
F5_O5["O5 RETURN\nB1"]
F5_V5 -->|input 0| F5_O1
F5_V6 -->|input 1| F5_O1
F5_O1 -->|writes RSP / input 0| F5_O2
F5_V7 -->|input 1| F5_O2
F5_V8 -->|input 0| F5_O3
F5_O2 -->|writes u_a20600:8 / input 1| F5_O3
F5_O3 -->|writes u_a20608:4| F5_V3
F5_O1 -->|writes RSP / input 0| F5_O4
F5_V6 -->|input 1| F5_O4
F5_O4 -->|writes RSP| F5_V4
F5_V9 -->|input 0| F5_O5
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa20500 + 0 | INT_SUB | V5, V6 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xa20501 + 0 | INT_ADD | V1, V7 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xa20502 + 0 | LOAD | V8, V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xa20503 + 0 | INT_ADD | V1, V6 | V4 | true | exact under CFG |
| O5 | B1 | ram:0xa20504 + 0 | RETURN | V9 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | RSP | O1 | — |  | yes |
| V2 | SSA output | u_a20600:8 | O2 | — |  | yes |
| V3 | SSA output | u_a20608:4 | O3 | — |  | yes |
| V4 | SSA output | RSP | O4 | — |  | yes |
| V5 | local entry | RSP | — | — |  | yes |
| V6 | constant | 0x38:8 | — | 0x38 |  | yes |
| V7 | constant | 0x18:8 | — | 0x18 |  | yes |
| V8 | constant | 0x1:8 | — | 0x1 |  | yes |
| V9 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RSP (register offset 0x20, 8 bytes) | O1 INT_SUB input[0] | V5 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O2 INT_ADD input[0] | V1 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O3 LOAD input[1] | V2 | u_a20600:8 |
| RSP (register offset 0x20, 8 bytes) | O4 INT_ADD input[0] | V1 | RSP (register offset 0x20, 8 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RSP (register offset 0x20, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O3 | LOAD | V2 | V3 | 4 | none observed | no |

## Function dynamically_realigned_stack_reader

Entry: ram:0xa20600; local graph revision: 7; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
unsigned int read_realigned_stack_field(void) { uintptr_t aligned = align_down(current_rsp - 0x38, 16); return *(unsigned int *)(aligned + 0x20); }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa20600 | 0 | COPY | u_a20700:8 | RSP |
| ram:0xa20601 | 0 | INT_SUB | u_a20708:8 | u_a20700:8, 0x38:8 |
| ram:0xa20602 | 0 | INT_AND | u_a20710:8 | u_a20708:8, 0xfffffffffffffff0:8 |
| ram:0xa20603 | 0 | INT_ADD | u_a20718:8 | u_a20710:8, 0x20:8 |
| ram:0xa20604 | 0 | LOAD | u_a20720:4 | 0x1:8, u_a20718:8 |
| ram:0xa20605 | 0 | COPY | RSP | u_a20700:8 |
| ram:0xa20606 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F6_ENTRY([function entry])
F6_B1["B1\nram:0xa20600 … ram:0xa20606\nops=7"]
F6_ENTRY -->|entry e1| F6_B1
class F6_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F6_V5["V5 SSA output\nu_a20720:4"]
F6_V6["V6 SSA output\nRSP"]
F6_V7["V7 local entry\nRSP"]
class F6_V7 entryPoint;
F6_V8["V8 constant\n0x38:8\n0x38"]
class F6_V8 constantValue;
F6_V9["V9 constant\n0xfffffffffffffff0:8\n0xfffffffffffffff0"]
class F6_V9 constantValue;
F6_V10["V10 constant\n0x20:8\n0x20"]
class F6_V10 constantValue;
F6_V11["V11 constant\n0x1:8\n0x1"]
class F6_V11 constantValue;
F6_V12["V12 constant\n0x0:8\n0x0"]
class F6_V12 constantValue;
F6_O1["O1 COPY\nB1"]
F6_O2["O2 INT_SUB\nB1"]
F6_O3["O3 INT_AND\nB1"]
F6_O4["O4 INT_ADD\nB1"]
F6_O5["O5 LOAD\nB1"]
class F6_O5 loadStoreOperation;
F6_O6["O6 COPY\nB1"]
F6_O7["O7 RETURN\nB1"]
F6_V7 -->|input 0| F6_O1
F6_O1 -->|writes u_a20700:8 / input 0| F6_O2
F6_V8 -->|input 1| F6_O2
F6_O2 -->|writes u_a20708:8 / input 0| F6_O3
F6_V9 -->|input 1| F6_O3
F6_O3 -->|writes u_a20710:8 / input 0| F6_O4
F6_V10 -->|input 1| F6_O4
F6_V11 -->|input 0| F6_O5
F6_O4 -->|writes u_a20718:8 / input 1| F6_O5
F6_O5 -->|writes u_a20720:4| F6_V5
F6_O1 -->|writes u_a20700:8 / input 0| F6_O6
F6_O6 -->|writes RSP| F6_V6
F6_V12 -->|input 0| F6_O7
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa20600 + 0 | COPY | V7 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xa20601 + 0 | INT_SUB | V1, V8 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xa20602 + 0 | INT_AND | V2, V9 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xa20603 + 0 | INT_ADD | V3, V10 | V4 | true | exact under CFG |
| O5 | B1 | ram:0xa20604 + 0 | LOAD | V11, V4 | V5 | true | exact under CFG |
| O6 | B1 | ram:0xa20605 + 0 | COPY | V1 | V6 | true | exact under CFG |
| O7 | B1 | ram:0xa20606 + 0 | RETURN | V12 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_a20700:8 | O1 | — |  | yes |
| V2 | SSA output | u_a20708:8 | O2 | — |  | yes |
| V3 | SSA output | u_a20710:8 | O3 | — |  | yes |
| V4 | SSA output | u_a20718:8 | O4 | — |  | yes |
| V5 | SSA output | u_a20720:4 | O5 | — |  | yes |
| V6 | SSA output | RSP | O6 | — |  | yes |
| V7 | local entry | RSP | — | — |  | yes |
| V8 | constant | 0x38:8 | — | 0x38 |  | yes |
| V9 | constant | 0xfffffffffffffff0:8 | — | 0xfffffffffffffff0 |  | yes |
| V10 | constant | 0x20:8 | — | 0x20 |  | yes |
| V11 | constant | 0x1:8 | — | 0x1 |  | yes |
| V12 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RSP (register offset 0x20, 8 bytes) | O1 COPY input[0] | V7 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O2 INT_SUB input[0] | V1 | u_a20700:8 |
| RSP (register offset 0x20, 8 bytes) | O3 INT_AND input[0] | V2 | u_a20708:8 |
| RSP (register offset 0x20, 8 bytes) | O4 INT_ADD input[0] | V3 | u_a20710:8 |
| RSP (register offset 0x20, 8 bytes) | O5 LOAD input[1] | V4 | u_a20718:8 |
| RSP (register offset 0x20, 8 bytes) | O6 COPY input[0] | V1 | u_a20700:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RSP (register offset 0x20, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O5 | LOAD | V4 | V5 | 4 | none observed | no |

## Function tls_template_call_reader

Entry: ram:0xa20700; local graph revision: 8; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct ThreadSlot { unsigned int bits; };
void tls_slot_writer(void) { tls_slot.bits = 0x2a; }
unsigned int tls_template_call_reader(void) {
    tls_slot_writer();
    return tls_slot.bits;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa20700 | 0 | CALL | — | 0xa20300:8 |
| ram:0xa20700 | 1 | LOAD | u_a20800:8 | 0x1:8, 0xb00000:8 |
| ram:0xa20700 | 2 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F7_ENTRY([function entry])
F7_B1["B1\nram:0xa20700 … ram:0xa20700\nops=3"]
F7_ENTRY -->|entry e1| F7_B1
class F7_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F7_V1["V1 SSA output\nu_a20800:8"]
F7_V2["V2 constant\n0xa20300:8\n0xa20300"]
class F7_V2 constantValue;
F7_V3["V3 constant\n0x1:8\n0x1"]
class F7_V3 constantValue;
F7_V4["V4 constant\n0xb00000:8\n0xb00000"]
class F7_V4 constantValue;
F7_V5["V5 constant\n0x0:8\n0x0"]
class F7_V5 constantValue;
F7_O1["O1 CALL\nB1"]
F7_O2["O2 LOAD\nB1"]
class F7_O2 loadStoreOperation;
F7_O3["O3 RETURN\nB1"]
F7_V2 -->|input 0| F7_O1
F7_V3 -->|input 0| F7_O2
F7_V4 -->|input 1| F7_O2
F7_O2 -->|writes u_a20800:8| F7_V1
F7_V5 -->|input 0| F7_O3
F7_GM_tls_11534336_8{{"GLOBAL tls [0xb00000, 0xb00008&#41;"}}
class F7_GM_tls_11534336_8 globalMemory;
F7_GM_tls_11534336_8 -->|LOAD reads tls:0xb00000 &#40;8 bytes&#41;| F7_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa20700 + 0 | CALL | V2 | — | true | exact under CFG |
| O2 | B1 | ram:0xa20700 + 1 | LOAD | V3, V4 | V1 | true | exact under CFG |
| O3 | B1 | ram:0xa20700 + 2 | RETURN | V5 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_a20800:8 | O2 | — |  | yes |
| V2 | constant | 0xa20300:8 | — | 0xa20300 |  | yes |
| V3 | constant | 0x1:8 | — | 0x1 |  | yes |
| V4 | constant | 0xb00000:8 | — | 0xb00000 |  | yes |
| V5 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| tls_template_call_reader@ram:10618624/g:8/call:10618624:0 | 0 | O1 | V2 | 0xa20300 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V4 | V1 | 8 | none observed | yes |

## Function stack_frame_call_boundary_reader

Entry: ram:0xa20800; local graph revision: 9; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
unsigned int stack_frame_call_boundary_reader(void) {
    unsigned int local_flags = 0x33;
    stack_frame_flags_writer();
    return local_flags; // The owner-local value remains unresolved across the call.
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa20800 | 0 | INT_SUB | RSP | RSP, 0x38:8 |
| ram:0xa20801 | 0 | INT_ADD | u_a20900:8 | RSP, 0x18:8 |
| ram:0xa20802 | 0 | STORE | — | 0x1:8, u_a20900:8, 0x33:4 |
| ram:0xa20803 | 0 | CALL | — | 0xa20400:8 |
| ram:0xa20804 | 0 | LOAD | u_a20908:4 | 0x1:8, u_a20900:8 |
| ram:0xa20805 | 0 | INT_ADD | RSP | RSP, 0x38:8 |
| ram:0xa20806 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F8_ENTRY([function entry])
F8_B1["B1\nram:0xa20800 … ram:0xa20803\nops=4"]
F8_B2["B2\nram:0xa20804 … ram:0xa20806\nops=3"]
F8_ENTRY -->|entry e1| F8_B1
F8_B1 -->|e2 unconditional / in-slot 0| F8_B2
class F8_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B2 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F8_V1["V1 call effect\nRSP"]
F8_V4["V4 SSA output\nu_a20908:4"]
F8_V5["V5 SSA output\nRSP"]
F8_V6["V6 local entry\nRSP"]
class F8_V6 entryPoint;
F8_V7["V7 constant\n0x38:8\n0x38"]
class F8_V7 constantValue;
F8_V8["V8 constant\n0x18:8\n0x18"]
class F8_V8 constantValue;
F8_V9["V9 constant\n0x1:8\n0x1"]
class F8_V9 constantValue;
F8_V10["V10 constant\n0x33:4\n0x33"]
class F8_V10 constantValue;
F8_V11["V11 constant\n0xa20400:8\n0xa20400"]
class F8_V11 constantValue;
F8_V12["V12 constant\n0x0:8\n0x0"]
class F8_V12 constantValue;
F8_O1["O1 INT_SUB\nB1"]
F8_O2["O2 INT_ADD\nB1"]
F8_O3["O3 STORE\nB1"]
class F8_O3 loadStoreOperation;
F8_O4["O4 CALL\nB1"]
F8_O5["O5 LOAD\nB2"]
class F8_O5 loadStoreOperation;
F8_O6["O6 INT_ADD\nB2"]
F8_O7["O7 RETURN\nB2"]
F8_V6 -->|input 0| F8_O1
F8_V7 -->|input 1| F8_O1
F8_O1 -->|writes RSP / input 0| F8_O2
F8_V8 -->|input 1| F8_O2
F8_V9 -->|input 0| F8_O3
F8_O2 -->|writes u_a20900:8 / input 1| F8_O3
F8_V10 -->|input 2| F8_O3
F8_V11 -->|input 0| F8_O4
F8_V9 -->|input 0| F8_O5
F8_O2 -->|writes u_a20900:8 / input 1| F8_O5
F8_O5 -->|writes u_a20908:4| F8_V4
F8_V1 -->|input 0| F8_O6
F8_V7 -->|input 1| F8_O6
F8_O6 -->|writes RSP| F8_V5
F8_V12 -->|input 0| F8_O7
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa20800 + 0 | INT_SUB | V6, V7 | V2 | true | exact under CFG |
| O2 | B1 | ram:0xa20801 + 0 | INT_ADD | V2, V8 | V3 | true | exact under CFG |
| O3 | B1 | ram:0xa20802 + 0 | STORE | V9, V3, V10 | — | true | exact under CFG |
| O4 | B1 | ram:0xa20803 + 0 | CALL | V11 | — | true | exact under CFG |
| O5 | B2 | ram:0xa20804 + 0 | LOAD | V9, V3 | V4 | true | exact under CFG |
| O6 | B2 | ram:0xa20805 + 0 | INT_ADD | V1, V7 | V5 | true | exact under CFG |
| O7 | B2 | ram:0xa20806 + 0 | RETURN | V12 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RSP | O4 | — |  | yes |
| V2 | SSA output | RSP | O1 | — |  | yes |
| V3 | SSA output | u_a20900:8 | O2 | — |  | yes |
| V4 | SSA output | u_a20908:4 | O5 | — |  | yes |
| V5 | SSA output | RSP | O6 | — |  | yes |
| V6 | local entry | RSP | — | — |  | yes |
| V7 | constant | 0x38:8 | — | 0x38 |  | yes |
| V8 | constant | 0x18:8 | — | 0x18 |  | yes |
| V9 | constant | 0x1:8 | — | 0x1 |  | yes |
| V10 | constant | 0x33:4 | — | 0x33 |  | yes |
| V11 | constant | 0xa20400:8 | — | 0xa20400 |  | yes |
| V12 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RSP (register offset 0x20, 8 bytes) | O1 INT_SUB input[0] | V6 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O2 INT_ADD input[0] | V2 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O3 STORE input[1] | V3 | u_a20900:8 |
| RSP (register offset 0x20, 8 bytes) | O5 LOAD input[1] | V3 | u_a20900:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RSP (register offset 0x20, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| stack_frame_call_boundary_reader@ram:10618880/g:9/call:10618883:0 | 0 | O4 | V11 | 0xa20400 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O3 | STORE | V3 | V10 | 4 | none observed | no |
| M2 | O5 | LOAD | V3 | V4 | 4 | M1 | yes |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: dynamically_realigned_stack_reader / V1 SSA output / u_a20700:8

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **4**; nodes: **3**; edges: **2**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F6_V1(("dynamically_realigned_stack_reader / V1 SSA output<br/>u_a20700:8<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F6_V1 traversalOrigin;
F6_V7(["dynamically_realigned_stack_reader / V7 local entry<br/>RSP"])
class F6_V7 entryPoint;
F6_O1["dynamically_realigned_stack_reader / O1 COPY<br/>ram:0xa20600<br/>writes u_a20700:8<br/>inputs RSP"]
F6_O1 -->|value / def-use / must| F6_V7
F6_V1 -->|value / def-use / must| F6_O1
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F6_V1_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F6_V1_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **11**; nodes: **11**; edges: **10**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F6_V1(("dynamically_realigned_stack_reader / V1 SSA output<br/>u_a20700:8<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F6_V1 traversalOrigin;
F6_V2(["dynamically_realigned_stack_reader / V2 SSA output<br/>u_a20708:8<br/>def O2"])
F6_V3(["dynamically_realigned_stack_reader / V3 SSA output<br/>u_a20710:8<br/>def O3"])
F6_V4(["dynamically_realigned_stack_reader / V4 SSA output<br/>u_a20718:8<br/>def O4"])
F6_V5(["dynamically_realigned_stack_reader / V5 SSA output<br/>u_a20720:4<br/>def O5"])
F6_V6(["dynamically_realigned_stack_reader / V6 SSA output<br/>RSP<br/>def O6"])
F6_O2["dynamically_realigned_stack_reader / O2 INT_SUB<br/>ram:0xa20601<br/>writes u_a20708:8<br/>inputs u_a20700:8, 0x38:8"]
F6_O3["dynamically_realigned_stack_reader / O3 INT_AND<br/>ram:0xa20602<br/>writes u_a20710:8<br/>inputs u_a20708:8, 0xfffffffffffffff0:8"]
F6_O4["dynamically_realigned_stack_reader / O4 INT_ADD<br/>ram:0xa20603<br/>writes u_a20718:8<br/>inputs u_a20710:8, 0x20:8"]
F6_O5["dynamically_realigned_stack_reader / O5 LOAD<br/>ram:0xa20604<br/>writes u_a20720:4<br/>inputs 0x1:8, u_a20718:8"]
class F6_O5 loadStoreOperation;
F6_O6["dynamically_realigned_stack_reader / O6 COPY<br/>ram:0xa20605<br/>writes RSP<br/>inputs u_a20700:8"]
F6_V1 -->|value / def-use / must| F6_O2
F6_V1 -->|value / def-use / must| F6_O6
F6_V2 -->|value / def-use / must| F6_O3
F6_V3 -->|value / def-use / must| F6_O4
F6_V4 -->|address / must| F6_O5
F6_O2 -->|value / def-use / must| F6_V2
F6_O3 -->|value / def-use / must| F6_V3
F6_O4 -->|value / def-use / must| F6_V4
F6_O5 -->|value / def-use / must| F6_V5
F6_O6 -->|value / def-use / must| F6_V6
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

