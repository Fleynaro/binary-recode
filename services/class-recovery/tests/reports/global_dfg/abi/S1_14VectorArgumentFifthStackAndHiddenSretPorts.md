# Global DFG Integration Report: S1_14VectorArgumentFifthStackAndHiddenSretPorts

A custom, explicit machine profile carries a whole XMM0 vector argument and its scalar lanes. The standard Win64 profile separately maps caller RSP+0x20 to callee entry RSP+0x28, while RCX hidden-result storage and RDX's explicit receiver remain distinct. A use of preserved R12 does not create a formal argument.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["s1_14_vector_argument_caller<br/>ram:0xa52000"])
CALL_F1(["s1_14_vector_argument_callee<br/>ram:0xa52100"])
CALL_F2(["s1_14_fifth_stack_caller<br/>ram:0xa52200"])
CALL_F3(["s1_14_fifth_stack_callee<br/>ram:0xa52300"])
CALL_F4(["s1_14_hidden_sret_and_receiver_caller<br/>ram:0xa52400"])
CALL_F5(["s1_14_hidden_sret_callee<br/>ram:0xa52500"])
CALL_F6(["s1_14_unassigned_register_caller<br/>ram:0xa52600"])
CALL_F7(["s1_14_unassigned_register_callee<br/>ram:0xa52700"])
CALL_F0 -->|O2 at ram:0xa52001 / direct| CALL_F1
CALL_F2 -->|O4 at ram:0xa52201 / direct| CALL_F3
CALL_F4 -->|O6 at ram:0xa52401 / direct| CALL_F5
CALL_F6 -->|O2 at ram:0xa52601 / direct| CALL_F7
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
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v20-dc7a6752c9d7a411608e8e8b1339fd8cf1f5c1ac0905341179acaf393598ecdf` (epoch 1) pinned to Global DFG target revision 8. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| s1_14_vector_argument_caller | none | no | none |
| s1_14_vector_argument_callee | none | no | none |
| s1_14_fifth_stack_caller | s1_14.stack-caller-frame.v1 | yes | none |
| s1_14_fifth_stack_callee | s1_14.stack-callee-frame.v1 | yes | none |
| s1_14_hidden_sret_and_receiver_caller | s1_14.sret-caller-frame.v1 | yes | none |
| s1_14_hidden_sret_callee | s1_14.sret-callee-frame.v1 | yes | none |
| s1_14_unassigned_register_caller | none | no | none |
| s1_14_unassigned_register_callee | s1_14.unassigned-register-frame.v1 | yes | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| s1_14_vector_argument_caller | function override | `fixture-windows-x64-explicit-xmm-vector.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes)<br/>#0 vector: XMM0_vector (register offset 0x100, 16 bytes)<br/>#1 vector: unnamed register slice (register offset 0x108, 16 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| s1_14_vector_argument_callee | function override | `fixture-windows-x64-explicit-xmm-vector.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes)<br/>#0 vector: XMM0_vector (register offset 0x100, 16 bytes)<br/>#1 vector: unnamed register slice (register offset 0x108, 16 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| s1_14_fifth_stack_caller | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| s1_14_fifth_stack_callee | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| s1_14_hidden_sret_and_receiver_caller | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| s1_14_hidden_sret_callee | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| s1_14_unassigned_register_caller | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| s1_14_unassigned_register_callee | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| s1_14_vector_argument_caller | ram:0xa52000 | 2 | 3 | 4 | 1 | 0 | yes |
| s1_14_vector_argument_callee | ram:0xa52100 | 1 | 6 | 11 | 0 | 0 | yes |
| s1_14_fifth_stack_caller | ram:0xa52200 | 2 | 5 | 8 | 1 | 1 | yes |
| s1_14_fifth_stack_callee | ram:0xa52300 | 1 | 5 | 9 | 0 | 2 | yes |
| s1_14_hidden_sret_and_receiver_caller | ram:0xa52400 | 2 | 8 | 13 | 1 | 0 | yes |
| s1_14_hidden_sret_callee | ram:0xa52500 | 1 | 6 | 11 | 0 | 2 | yes |
| s1_14_unassigned_register_caller | ram:0xa52600 | 2 | 3 | 4 | 1 | 0 | yes |
| s1_14_unassigned_register_callee | ram:0xa52700 | 1 | 3 | 6 | 0 | 1 | yes |

## Query observations


### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| s1_14_vector_argument_caller@ram:10821632/g:1/call:10821633:0 | s1_14_vector_argument_callee | `XMM0_vector` | No direct callee LOAD supplied | s1_14_vector_argument_caller SSA output V1 (`XMM0_vector`): local SSA value | No exact caller STORE in query provenance | complete |
| s1_14_fifth_stack_caller@ram:10822144/g:3/call:10822145:0 | s1_14_fifth_stack_callee | `stack:0x28:8` | M1 / s1_14_fifth_stack_callee O2 LOAD | s1_14_fifth_stack_caller SSA output V1 (`u_a52300:8`): local SSA value | s1_14_fifth_stack_caller O3 STORE at [RSP + 0x20] | complete |
| s1_14_hidden_sret_and_receiver_caller@ram:10822656/g:5/call:10822657:0 | s1_14_hidden_sret_callee | `RCX` | No direct callee LOAD supplied | s1_14_hidden_sret_and_receiver_caller SSA output V6 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |
| s1_14_hidden_sret_and_receiver_caller@ram:10822656/g:5/call:10822657:0 | s1_14_hidden_sret_callee | `RDX` | No direct callee LOAD supplied | s1_14_hidden_sret_and_receiver_caller SSA output V5 (`RDX`): local SSA value | No exact caller STORE in query provenance | complete |

## Function s1_14_vector_argument_caller

Entry: ram:0xa52000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void s1_14_vector_argument_caller(vector_bits_128 source) {
    s1_14_vector_argument_callee(source);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa52000 | 0 | COPY | XMM0_vector | register:0x108:16 |
| ram:0xa52001 | 0 | CALL | — | 0xa52100:8 |
| ram:0xa52002 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xa52000 … ram:0xa52001\nops=2"]
F0_B2["B2\nram:0xa52002 … ram:0xa52002\nops=1"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 unconditional / in-slot 0| F0_B2
class F0_ENTRY entryPoint;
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
F0_V1["V1 SSA output\nXMM0_vector"]
F0_V2["V2 local entry\nregister:0x108:16"]
class F0_V2 entryPoint;
F0_V3["V3 constant\n0xa52100:8\n0xa52100"]
class F0_V3 constantValue;
F0_V4["V4 constant\n0x0:8\n0x0"]
class F0_V4 constantValue;
F0_O1["O1 COPY\nB1"]
F0_O2["O2 CALL\nB1"]
F0_O3["O3 RETURN\nB2"]
F0_V2 -->|input 0| F0_O1
F0_O1 -->|writes XMM0_vector| F0_V1
F0_V3 -->|input 0| F0_O2
F0_V4 -->|input 0| F0_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa52000 + 0 | COPY | V2 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xa52001 + 0 | CALL | V3 | — | true | exact under CFG |
| O3 | B2 | ram:0xa52002 + 0 | RETURN | V4 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | XMM0_vector | O1 | — |  | yes |
| V2 | local entry | register:0x108:16 | — | — |  | yes |
| V3 | constant | 0xa52100:8 | — | 0xa52100 |  | yes |
| V4 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| unnamed register slice (register offset 0x108, 16 bytes) | O1 COPY input[0] | V2 | unnamed register slice (register offset 0x108, 16 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| XMM0 (register offset 0x100, 4 bytes) | proven no | 4 adjacent byte-level facts |
| XMM0_vector (register offset 0x100, 16 bytes) | must read | Exact tracked range |
| XMM0_Qa slice at byte +4 (register offset 0x104, 4 bytes) | proven no | 4 adjacent byte-level facts |
| XMM1 (register offset 0x108, 4 bytes) | must read | 4 adjacent byte-level facts |
| unnamed register slice (register offset 0x108, 16 bytes) | must read | Exact tracked range |
| XMM1_Qa slice at byte +4 (register offset 0x10c, 4 bytes) | must read | 4 adjacent byte-level facts |
| XMM2_Qa (register offset 0x110, 8 bytes) | must read | 8 adjacent byte-level facts |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| s1_14_vector_argument_caller@ram:10821632/g:1/call:10821633:0 | 0 | O2 | V3 | 0xa52100 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function s1_14_vector_argument_callee

Entry: ram:0xa52100; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void s1_14_vector_argument_callee(vector_bits_128 input) {
    float lane0 = bit_cast<float>(input.low32) * 2.0f;
    unsigned int lane1 = input.bits32_63 + 1;
    observe(lane0, lane1);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa52100 | 0 | COPY | u_a52200:16 | XMM0_vector |
| ram:0xa52100 | 1 | SUBPIECE | u_a52210:4 | u_a52200:16, 0x0:4 |
| ram:0xa52100 | 2 | SUBPIECE | u_a52218:4 | u_a52200:16, 0x4:4 |
| ram:0xa52100 | 3 | FLOAT_MULT | u_a52220:4 | u_a52210:4, 0x40000000:4 |
| ram:0xa52100 | 4 | INT_ADD | u_a52228:4 | u_a52218:4, 0x1:4 |
| ram:0xa52100 | 5 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0xa52100 … ram:0xa52100\nops=6"]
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
F1_V4["V4 SSA output\nu_a52220:4"]
F1_V5["V5 SSA output\nu_a52228:4"]
F1_V6["V6 local entry\nXMM0_vector"]
class F1_V6 entryPoint;
F1_V7["V7 constant\n0x0:4\n0x0"]
class F1_V7 constantValue;
F1_V8["V8 constant\n0x4:4\n0x4"]
class F1_V8 constantValue;
F1_V9["V9 constant\n0x40000000:4\n0x40000000"]
class F1_V9 constantValue;
F1_V10["V10 constant\n0x1:4\n0x1"]
class F1_V10 constantValue;
F1_V11["V11 constant\n0x0:8\n0x0"]
class F1_V11 constantValue;
F1_O1["O1 COPY\nB1"]
F1_O2["O2 SUBPIECE\nB1"]
F1_O3["O3 SUBPIECE\nB1"]
F1_O4["O4 FLOAT_MULT\nB1"]
F1_O5["O5 INT_ADD\nB1"]
F1_O6["O6 RETURN\nB1"]
F1_V6 -->|input 0| F1_O1
F1_O1 -->|writes u_a52200:16 / input 0| F1_O2
F1_V7 -->|input 1| F1_O2
F1_O1 -->|writes u_a52200:16 / input 0| F1_O3
F1_V8 -->|input 1| F1_O3
F1_O2 -->|writes u_a52210:4 / input 0| F1_O4
F1_V9 -->|input 1| F1_O4
F1_O4 -->|writes u_a52220:4| F1_V4
F1_O3 -->|writes u_a52218:4 / input 0| F1_O5
F1_V10 -->|input 1| F1_O5
F1_O5 -->|writes u_a52228:4| F1_V5
F1_V11 -->|input 0| F1_O6
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa52100 + 0 | COPY | V6 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xa52100 + 1 | SUBPIECE | V1, V7 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xa52100 + 2 | SUBPIECE | V1, V8 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xa52100 + 3 | FLOAT_MULT | V2, V9 | V4 | true | exact under CFG |
| O5 | B1 | ram:0xa52100 + 4 | INT_ADD | V3, V10 | V5 | true | exact under CFG |
| O6 | B1 | ram:0xa52100 + 5 | RETURN | V11 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_a52200:16 | O1 | — |  | yes |
| V2 | SSA output | u_a52210:4 | O2 | — |  | yes |
| V3 | SSA output | u_a52218:4 | O3 | — |  | yes |
| V4 | SSA output | u_a52220:4 | O4 | — |  | yes |
| V5 | SSA output | u_a52228:4 | O5 | — |  | yes |
| V6 | local entry | XMM0_vector | — | — |  | yes |
| V7 | constant | 0x0:4 | — | 0x0 |  | yes |
| V8 | constant | 0x4:4 | — | 0x4 |  | yes |
| V9 | constant | 0x40000000:4 | — | 0x40000000 |  | yes |
| V10 | constant | 0x1:4 | — | 0x1 |  | yes |
| V11 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| XMM0_vector (register offset 0x100, 16 bytes) | O1 COPY input[0] | V6 | XMM0_vector (register offset 0x100, 16 bytes) |
| XMM0_vector (register offset 0x100, 16 bytes) | O2 SUBPIECE input[0] | V1 | u_a52200:16 |
| XMM0_vector (register offset 0x100, 16 bytes) | O3 SUBPIECE input[0] | V1 | u_a52200:16 |
| XMM0_vector (register offset 0x100, 16 bytes) | O4 FLOAT_MULT input[0] | V2 | u_a52210:4 |
| XMM0_vector (register offset 0x100, 16 bytes) | O5 INT_ADD input[0] | V3 | u_a52218:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| XMM0 (register offset 0x100, 4 bytes) | must read | 4 adjacent byte-level facts |
| XMM0_vector (register offset 0x100, 16 bytes) | must read | Exact tracked range |
| XMM0_Qa slice at byte +4 (register offset 0x104, 4 bytes) | must read | 4 adjacent byte-level facts |
| XMM1 (register offset 0x108, 4 bytes) | must read | 4 adjacent byte-level facts |
| XMM1_Qa slice at byte +4 (register offset 0x10c, 4 bytes) | must read | 4 adjacent byte-level facts |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function s1_14_fifth_stack_caller

Entry: ram:0xa52200; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void s1_14_fifth_stack_caller(void) {
    Object *fifth = (Object *)0xA53000;
    s1_14_fifth_stack_callee(1, 2, 3, 4, fifth);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa52200 | 0 | COPY | u_a52300:8 | 0xa53000:8 |
| ram:0xa52200 | 1 | INT_ADD | u_a52308:8 | RSP, 0x20:8 |
| ram:0xa52200 | 2 | STORE | — | 0x1:8, u_a52308:8, u_a52300:8 |
| ram:0xa52201 | 0 | CALL | — | 0xa52300:8 |
| ram:0xa52202 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0xa52200 … ram:0xa52201\nops=4"]
F2_B2["B2\nram:0xa52202 … ram:0xa52202\nops=1"]
F2_ENTRY -->|entry e1| F2_B1
F2_B1 -->|e2 unconditional / in-slot 0| F2_B2
class F2_ENTRY entryPoint;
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
F2_V3["V3 constant\n0xa53000:8\n0xa53000"]
class F2_V3 constantValue;
F2_V4["V4 local entry\nRSP"]
class F2_V4 entryPoint;
F2_V5["V5 constant\n0x20:8\n0x20"]
class F2_V5 constantValue;
F2_V6["V6 constant\n0x1:8\n0x1"]
class F2_V6 constantValue;
F2_V7["V7 constant\n0xa52300:8\n0xa52300"]
class F2_V7 constantValue;
F2_V8["V8 constant\n0x0:8\n0x0"]
class F2_V8 constantValue;
F2_O1["O1 COPY\nB1"]
F2_O2["O2 INT_ADD\nB1"]
F2_O3["O3 STORE\nB1"]
class F2_O3 loadStoreOperation;
F2_O4["O4 CALL\nB1"]
F2_O5["O5 RETURN\nB2"]
F2_V3 -->|input 0| F2_O1
F2_V4 -->|input 0| F2_O2
F2_V5 -->|input 1| F2_O2
F2_V6 -->|input 0| F2_O3
F2_O2 -->|writes u_a52308:8 / input 1| F2_O3
F2_O1 -->|writes u_a52300:8 / input 2| F2_O3
F2_V7 -->|input 0| F2_O4
F2_V8 -->|input 0| F2_O5
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa52200 + 0 | COPY | V3 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xa52200 + 1 | INT_ADD | V4, V5 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xa52200 + 2 | STORE | V6, V2, V1 | — | true | exact under CFG |
| O4 | B1 | ram:0xa52201 + 0 | CALL | V7 | — | true | exact under CFG |
| O5 | B2 | ram:0xa52202 + 0 | RETURN | V8 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_a52300:8 | O1 | — |  | yes |
| V2 | SSA output | u_a52308:8 | O2 | — |  | yes |
| V3 | constant | 0xa53000:8 | — | 0xa53000 |  | yes |
| V4 | local entry | RSP | — | — |  | yes |
| V5 | constant | 0x20:8 | — | 0x20 |  | yes |
| V6 | constant | 0x1:8 | — | 0x1 |  | yes |
| V7 | constant | 0xa52300:8 | — | 0xa52300 |  | yes |
| V8 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RSP (register offset 0x20, 8 bytes) | O2 INT_ADD input[0] | V4 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O3 STORE input[1] | V2 | u_a52308:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RSP (register offset 0x20, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| s1_14_fifth_stack_caller@ram:10822144/g:3/call:10822145:0 | 0 | O4 | V7 | 0xa52300 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O3 | STORE | V2 | V1 | 8 | none observed | no |

## Function s1_14_fifth_stack_callee

Entry: ram:0xa52300; local graph revision: 4; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void s1_14_fifth_stack_callee(uint64_t a, uint64_t b, uint64_t c, uint64_t d, Object *fifth) {
    observe(fifth->payload);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa52300 | 0 | INT_ADD | u_a52400:8 | RSP, 0x28:8 |
| ram:0xa52300 | 1 | LOAD | u_a52408:8 | 0x1:8, u_a52400:8 |
| ram:0xa52300 | 2 | INT_ADD | u_a52410:8 | u_a52408:8, 0x10:8 |
| ram:0xa52300 | 3 | LOAD | u_a52418:4 | 0x1:8, u_a52410:8 |
| ram:0xa52300 | 4 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F3_ENTRY([function entry])
F3_B1["B1\nram:0xa52300 … ram:0xa52300\nops=5"]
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
F3_V4["V4 SSA output\nu_a52418:4"]
F3_V5["V5 local entry\nRSP"]
class F3_V5 entryPoint;
F3_V6["V6 constant\n0x28:8\n0x28"]
class F3_V6 constantValue;
F3_V7["V7 constant\n0x1:8\n0x1"]
class F3_V7 constantValue;
F3_V8["V8 constant\n0x10:8\n0x10"]
class F3_V8 constantValue;
F3_V9["V9 constant\n0x0:8\n0x0"]
class F3_V9 constantValue;
F3_O1["O1 INT_ADD\nB1"]
F3_O2["O2 LOAD\nB1"]
class F3_O2 loadStoreOperation;
F3_O3["O3 INT_ADD\nB1"]
F3_O4["O4 LOAD\nB1"]
class F3_O4 loadStoreOperation;
F3_O5["O5 RETURN\nB1"]
F3_V5 -->|input 0| F3_O1
F3_V6 -->|input 1| F3_O1
F3_V7 -->|input 0| F3_O2
F3_O1 -->|writes u_a52400:8 / input 1| F3_O2
F3_O2 -->|writes u_a52408:8 / input 0| F3_O3
F3_V8 -->|input 1| F3_O3
F3_V7 -->|input 0| F3_O4
F3_O3 -->|writes u_a52410:8 / input 1| F3_O4
F3_O4 -->|writes u_a52418:4| F3_V4
F3_V9 -->|input 0| F3_O5
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa52300 + 0 | INT_ADD | V5, V6 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xa52300 + 1 | LOAD | V7, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xa52300 + 2 | INT_ADD | V2, V8 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xa52300 + 3 | LOAD | V7, V3 | V4 | true | exact under CFG |
| O5 | B1 | ram:0xa52300 + 4 | RETURN | V9 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_a52400:8 | O1 | — |  | yes |
| V2 | SSA output | u_a52408:8 | O2 | — |  | yes |
| V3 | SSA output | u_a52410:8 | O3 | — |  | yes |
| V4 | SSA output | u_a52418:4 | O4 | — |  | yes |
| V5 | local entry | RSP | — | — |  | yes |
| V6 | constant | 0x28:8 | — | 0x28 |  | yes |
| V7 | constant | 0x1:8 | — | 0x1 |  | yes |
| V8 | constant | 0x10:8 | — | 0x10 |  | yes |
| V9 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RSP (register offset 0x20, 8 bytes) | O1 INT_ADD input[0] | V5 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O2 LOAD input[1] | V1 | u_a52400:8 |
| RSP (register offset 0x20, 8 bytes) | O3 INT_ADD input[0] | V2 | u_a52408:8 |
| RSP (register offset 0x20, 8 bytes) | O4 LOAD input[1] | V3 | u_a52410:8 |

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
| M1 | O2 | LOAD | V1 | V2 | 8 | none observed | no |
| M2 | O4 | LOAD | V3 | V4 | 4 | M1 | no |

## Function s1_14_hidden_sret_and_receiver_caller

Entry: ram:0xa52400; local graph revision: 5; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
Result s1_14_hidden_sret_and_receiver_caller(Owner *owner) {
    Result result;
    // RCX carries the hidden result buffer and RDX carries the explicit Owner receiver.
    s1_14_hidden_sret_callee(&result, owner);
    return result;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa52400 | 0 | INT_SUB | RSP | RSP, 0x40:8 |
| ram:0xa52400 | 1 | INT_ADD | u_a52500:8 | RSP, 0x20:8 |
| ram:0xa52400 | 2 | COPY | u_a52508:8 | RCX |
| ram:0xa52400 | 3 | COPY | RDX | u_a52508:8 |
| ram:0xa52400 | 4 | COPY | RCX | u_a52500:8 |
| ram:0xa52401 | 0 | CALL | — | 0xa52500:8 |
| ram:0xa52402 | 0 | INT_ADD | RSP | RSP, 0x40:8 |
| ram:0xa52402 | 1 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F4_ENTRY([function entry])
F4_B1["B1\nram:0xa52400 … ram:0xa52401\nops=6"]
F4_B2["B2\nram:0xa52402 … ram:0xa52402\nops=2"]
F4_ENTRY -->|entry e1| F4_B1
F4_B1 -->|e2 unconditional / in-slot 0| F4_B2
class F4_ENTRY entryPoint;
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
F4_V1["V1 call effect\nRSP"]
F4_V5["V5 SSA output\nRDX"]
F4_V6["V6 SSA output\nRCX"]
F4_V7["V7 SSA output\nRSP"]
F4_V8["V8 local entry\nRSP"]
class F4_V8 entryPoint;
F4_V9["V9 constant\n0x40:8\n0x40"]
class F4_V9 constantValue;
F4_V10["V10 constant\n0x20:8\n0x20"]
class F4_V10 constantValue;
F4_V11["V11 local entry\nRCX"]
class F4_V11 entryPoint;
F4_V12["V12 constant\n0xa52500:8\n0xa52500"]
class F4_V12 constantValue;
F4_V13["V13 constant\n0x0:8\n0x0"]
class F4_V13 constantValue;
F4_O1["O1 INT_SUB\nB1"]
F4_O2["O2 INT_ADD\nB1"]
F4_O3["O3 COPY\nB1"]
F4_O4["O4 COPY\nB1"]
F4_O5["O5 COPY\nB1"]
F4_O6["O6 CALL\nB1"]
F4_O7["O7 INT_ADD\nB2"]
F4_O8["O8 RETURN\nB2"]
F4_V8 -->|input 0| F4_O1
F4_V9 -->|input 1| F4_O1
F4_O1 -->|writes RSP / input 0| F4_O2
F4_V10 -->|input 1| F4_O2
F4_V11 -->|input 0| F4_O3
F4_O3 -->|writes u_a52508:8 / input 0| F4_O4
F4_O4 -->|writes RDX| F4_V5
F4_O2 -->|writes u_a52500:8 / input 0| F4_O5
F4_O5 -->|writes RCX| F4_V6
F4_V12 -->|input 0| F4_O6
F4_V1 -->|input 0| F4_O7
F4_V9 -->|input 1| F4_O7
F4_O7 -->|writes RSP| F4_V7
F4_V13 -->|input 0| F4_O8
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa52400 + 0 | INT_SUB | V8, V9 | V2 | true | exact under CFG |
| O2 | B1 | ram:0xa52400 + 1 | INT_ADD | V2, V10 | V3 | true | exact under CFG |
| O3 | B1 | ram:0xa52400 + 2 | COPY | V11 | V4 | true | exact under CFG |
| O4 | B1 | ram:0xa52400 + 3 | COPY | V4 | V5 | true | exact under CFG |
| O5 | B1 | ram:0xa52400 + 4 | COPY | V3 | V6 | true | exact under CFG |
| O6 | B1 | ram:0xa52401 + 0 | CALL | V12 | — | true | exact under CFG |
| O7 | B2 | ram:0xa52402 + 0 | INT_ADD | V1, V9 | V7 | true | exact under CFG |
| O8 | B2 | ram:0xa52402 + 1 | RETURN | V13 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RSP | O6 | — |  | yes |
| V2 | SSA output | RSP | O1 | — |  | yes |
| V3 | SSA output | u_a52500:8 | O2 | — |  | yes |
| V4 | SSA output | u_a52508:8 | O3 | — |  | yes |
| V5 | SSA output | RDX | O4 | — |  | yes |
| V6 | SSA output | RCX | O5 | — |  | yes |
| V7 | SSA output | RSP | O7 | — |  | yes |
| V8 | local entry | RSP | — | — |  | yes |
| V9 | constant | 0x40:8 | — | 0x40 |  | yes |
| V10 | constant | 0x20:8 | — | 0x20 |  | yes |
| V11 | local entry | RCX | — | — |  | yes |
| V12 | constant | 0xa52500:8 | — | 0xa52500 |  | yes |
| V13 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RSP (register offset 0x20, 8 bytes) | O1 INT_SUB input[0] | V8 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O2 INT_ADD input[0] | V2 | RSP (register offset 0x20, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O3 COPY input[0] | V11 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O4 COPY input[0] | V4 | u_a52508:8 |
| RSP (register offset 0x20, 8 bytes) | O5 COPY input[0] | V3 | u_a52500:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RDX (register offset 0x10, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RSP (register offset 0x20, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| s1_14_hidden_sret_and_receiver_caller@ram:10822656/g:5/call:10822657:0 | 0 | O6 | V12 | 0xa52500 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function s1_14_hidden_sret_callee

Entry: ram:0xa52500; local graph revision: 6; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
Result *s1_14_hidden_sret_callee(Result *hidden_result, Owner *owner) {
    hidden_result->payload = 0x2a;
    observe(owner->field_0x20);
    return hidden_result;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa52500 | 0 | INT_ADD | u_a52600:8 | RCX, 0x8:8 |
| ram:0xa52500 | 1 | STORE | — | 0x1:8, u_a52600:8, 0x2a:4 |
| ram:0xa52500 | 2 | INT_ADD | u_a52608:8 | RDX, 0x20:8 |
| ram:0xa52500 | 3 | LOAD | u_a52610:4 | 0x1:8, u_a52608:8 |
| ram:0xa52500 | 4 | COPY | RAX | RCX |
| ram:0xa52500 | 5 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F5_ENTRY([function entry])
F5_B1["B1\nram:0xa52500 … ram:0xa52500\nops=6"]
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
F5_V3["V3 SSA output\nu_a52610:4"]
F5_V4["V4 SSA output\nRAX"]
F5_V5["V5 local entry\nRCX"]
class F5_V5 entryPoint;
F5_V6["V6 constant\n0x8:8\n0x8"]
class F5_V6 constantValue;
F5_V7["V7 constant\n0x1:8\n0x1"]
class F5_V7 constantValue;
F5_V8["V8 constant\n0x2a:4\n0x2a"]
class F5_V8 constantValue;
F5_V9["V9 local entry\nRDX"]
class F5_V9 entryPoint;
F5_V10["V10 constant\n0x20:8\n0x20"]
class F5_V10 constantValue;
F5_V11["V11 constant\n0x0:8\n0x0"]
class F5_V11 constantValue;
F5_O1["O1 INT_ADD\nB1"]
F5_O2["O2 STORE\nB1"]
class F5_O2 loadStoreOperation;
F5_O3["O3 INT_ADD\nB1"]
F5_O4["O4 LOAD\nB1"]
class F5_O4 loadStoreOperation;
F5_O5["O5 COPY\nB1"]
F5_O6["O6 RETURN\nB1"]
F5_V5 -->|input 0| F5_O1
F5_V6 -->|input 1| F5_O1
F5_V7 -->|input 0| F5_O2
F5_O1 -->|writes u_a52600:8 / input 1| F5_O2
F5_V8 -->|input 2| F5_O2
F5_V9 -->|input 0| F5_O3
F5_V10 -->|input 1| F5_O3
F5_V7 -->|input 0| F5_O4
F5_O3 -->|writes u_a52608:8 / input 1| F5_O4
F5_O4 -->|writes u_a52610:4| F5_V3
F5_V5 -->|input 0| F5_O5
F5_O5 -->|writes RAX| F5_V4
F5_V11 -->|input 0| F5_O6
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa52500 + 0 | INT_ADD | V5, V6 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xa52500 + 1 | STORE | V7, V1, V8 | — | true | exact under CFG |
| O3 | B1 | ram:0xa52500 + 2 | INT_ADD | V9, V10 | V2 | true | exact under CFG |
| O4 | B1 | ram:0xa52500 + 3 | LOAD | V7, V2 | V3 | true | exact under CFG |
| O5 | B1 | ram:0xa52500 + 4 | COPY | V5 | V4 | true | exact under CFG |
| O6 | B1 | ram:0xa52500 + 5 | RETURN | V11 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_a52600:8 | O1 | — |  | yes |
| V2 | SSA output | u_a52608:8 | O3 | — |  | yes |
| V3 | SSA output | u_a52610:4 | O4 | — |  | yes |
| V4 | SSA output | RAX | O5 | — |  | yes |
| V5 | local entry | RCX | — | — |  | yes |
| V6 | constant | 0x8:8 | — | 0x8 |  | yes |
| V7 | constant | 0x1:8 | — | 0x1 |  | yes |
| V8 | constant | 0x2a:4 | — | 0x2a |  | yes |
| V9 | local entry | RDX | — | — |  | yes |
| V10 | constant | 0x20:8 | — | 0x20 |  | yes |
| V11 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V5 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 STORE input[1] | V1 | u_a52600:8 |
| RDX (register offset 0x10, 8 bytes) | O3 INT_ADD input[0] | V9 | RDX (register offset 0x10, 8 bytes) |
| RDX (register offset 0x10, 8 bytes) | O4 LOAD input[1] | V2 | u_a52608:8 |
| RCX (register offset 0x8, 8 bytes) | O5 COPY input[0] | V5 | RCX (register offset 0x8, 8 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RDX (register offset 0x10, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | STORE | V1 | V8 | 4 | none observed | no |
| M2 | O4 | LOAD | V2 | V3 | 4 | M1 | no |

## Function s1_14_unassigned_register_caller

Entry: ram:0xa52600; local graph revision: 7; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void s1_14_unassigned_register_caller(void) {
    // R12 is machine state here; the standard profile does not assign it as an argument port.
    R12 = 0xA54000; s1_14_unassigned_register_callee();
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa52600 | 0 | COPY | R12 | 0xa54000:8 |
| ram:0xa52601 | 0 | CALL | — | 0xa52700:8 |
| ram:0xa52602 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F6_ENTRY([function entry])
F6_B1["B1\nram:0xa52600 … ram:0xa52601\nops=2"]
F6_B2["B2\nram:0xa52602 … ram:0xa52602\nops=1"]
F6_ENTRY -->|entry e1| F6_B1
F6_B1 -->|e2 unconditional / in-slot 0| F6_B2
class F6_ENTRY entryPoint;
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
F6_V1["V1 SSA output\nR12"]
F6_V2["V2 constant\n0xa54000:8\n0xa54000"]
class F6_V2 constantValue;
F6_V3["V3 constant\n0xa52700:8\n0xa52700"]
class F6_V3 constantValue;
F6_V4["V4 constant\n0x0:8\n0x0"]
class F6_V4 constantValue;
F6_O1["O1 COPY\nB1"]
F6_O2["O2 CALL\nB1"]
F6_O3["O3 RETURN\nB2"]
F6_V2 -->|input 0| F6_O1
F6_O1 -->|writes R12| F6_V1
F6_V3 -->|input 0| F6_O2
F6_V4 -->|input 0| F6_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa52600 + 0 | COPY | V2 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xa52601 + 0 | CALL | V3 | — | true | exact under CFG |
| O3 | B2 | ram:0xa52602 + 0 | RETURN | V4 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | R12 | O1 | — |  | yes |
| V2 | constant | 0xa54000:8 | — | 0xa54000 |  | yes |
| V3 | constant | 0xa52700:8 | — | 0xa52700 |  | yes |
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
| R12 (register offset 0x60, 8 bytes) | proven no | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| s1_14_unassigned_register_caller@ram:10823168/g:7/call:10823169:0 | 0 | O2 | V3 | 0xa52700 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function s1_14_unassigned_register_callee

Entry: ram:0xa52700; local graph revision: 8; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void s1_14_unassigned_register_callee(void) {
    observe(*(uint32_t *)(R12 + 0x10));
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa52700 | 0 | INT_ADD | u_a52800:8 | R12, 0x10:8 |
| ram:0xa52700 | 1 | LOAD | u_a52808:4 | 0x1:8, u_a52800:8 |
| ram:0xa52700 | 2 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F7_ENTRY([function entry])
F7_B1["B1\nram:0xa52700 … ram:0xa52700\nops=3"]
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
F7_V2["V2 SSA output\nu_a52808:4"]
F7_V3["V3 local entry\nR12"]
class F7_V3 entryPoint;
F7_V4["V4 constant\n0x10:8\n0x10"]
class F7_V4 constantValue;
F7_V5["V5 constant\n0x1:8\n0x1"]
class F7_V5 constantValue;
F7_V6["V6 constant\n0x0:8\n0x0"]
class F7_V6 constantValue;
F7_O1["O1 INT_ADD\nB1"]
F7_O2["O2 LOAD\nB1"]
class F7_O2 loadStoreOperation;
F7_O3["O3 RETURN\nB1"]
F7_V3 -->|input 0| F7_O1
F7_V4 -->|input 1| F7_O1
F7_V5 -->|input 0| F7_O2
F7_O1 -->|writes u_a52800:8 / input 1| F7_O2
F7_O2 -->|writes u_a52808:4| F7_V2
F7_V6 -->|input 0| F7_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa52700 + 0 | INT_ADD | V3, V4 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xa52700 + 1 | LOAD | V5, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xa52700 + 2 | RETURN | V6 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_a52800:8 | O1 | — |  | yes |
| V2 | SSA output | u_a52808:4 | O2 | — |  | yes |
| V3 | local entry | R12 | — | — |  | yes |
| V4 | constant | 0x10:8 | — | 0x10 |  | yes |
| V5 | constant | 0x1:8 | — | 0x1 |  | yes |
| V6 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| R12 (register offset 0x60, 8 bytes) | O1 INT_ADD input[0] | V3 | R12 (register offset 0x60, 8 bytes) |
| R12 (register offset 0x60, 8 bytes) | O2 LOAD input[1] | V1 | u_a52800:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| R12 (register offset 0x60, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: s1_14_hidden_sret_callee / V5 local entry / RCX

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **12**; nodes: **10**; edges: **9**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F4_V2(["s1_14_hidden_sret_and_receiver_caller / V2 SSA output<br/>RSP<br/>def O1"])
F4_V3(["s1_14_hidden_sret_and_receiver_caller / V3 SSA output<br/>u_a52500:8<br/>def O2"])
F4_V6(["s1_14_hidden_sret_and_receiver_caller / V6 SSA output<br/>RCX<br/>def O5"])
F4_V8(["s1_14_hidden_sret_and_receiver_caller / V8 local entry<br/>RSP"])
class F4_V8 entryPoint;
F4_V9(["s1_14_hidden_sret_and_receiver_caller / V9 constant<br/>0x40:8<br/>0x40"])
class F4_V9 constantValue;
F4_V10(["s1_14_hidden_sret_and_receiver_caller / V10 constant<br/>0x20:8<br/>0x20"])
class F4_V10 constantValue;
F4_O1["s1_14_hidden_sret_and_receiver_caller / O1 INT_SUB<br/>ram:0xa52400<br/>writes RSP<br/>inputs RSP, 0x40:8"]
F4_O2["s1_14_hidden_sret_and_receiver_caller / O2 INT_ADD<br/>ram:0xa52400<br/>writes u_a52500:8<br/>inputs RSP, 0x20:8"]
F4_O5["s1_14_hidden_sret_and_receiver_caller / O5 COPY<br/>ram:0xa52400<br/>writes RCX<br/>inputs u_a52500:8"]
F5_V5(("s1_14_hidden_sret_callee / V5 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F5_V5 entryPointOrigin;
F4_O2 -->|value / def-use / must| F4_V2
F4_O5 -->|value / def-use / must| F4_V3
F5_V5 -.->|call input / may| F4_V6
F4_O1 -->|value / def-use / must| F4_V8
F4_O1 -->|value / def-use / must| F4_V9
F4_O2 -->|value / def-use / must| F4_V10
F4_V2 -->|value / def-use / must| F4_O1
F4_V3 -->|value / def-use / must| F4_O2
F4_V6 -->|value / def-use / must| F4_O5
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
F5_V5_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F5_V5_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **13**; nodes: **8**; edges: **7**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F5_V1(["s1_14_hidden_sret_callee / V1 SSA output<br/>u_a52600:8<br/>def O1"])
F5_V3(["s1_14_hidden_sret_callee / V3 SSA output<br/>u_a52610:4<br/>def O4"])
F5_V4(["s1_14_hidden_sret_callee / V4 SSA output<br/>RAX<br/>def O5"])
F5_V5(("s1_14_hidden_sret_callee / V5 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F5_V5 entryPointOrigin;
F5_O1["s1_14_hidden_sret_callee / O1 INT_ADD<br/>ram:0xa52500<br/>writes u_a52600:8<br/>inputs RCX, 0x8:8"]
F5_O2["s1_14_hidden_sret_callee / O2 STORE<br/>ram:0xa52500<br/>inputs 0x1:8, u_a52600:8, 0x2a:4"]
class F5_O2 loadStoreOperation;
F5_O4["s1_14_hidden_sret_callee / O4 LOAD<br/>ram:0xa52500<br/>writes u_a52610:4<br/>inputs 0x1:8, u_a52608:8"]
class F5_O4 loadStoreOperation;
F5_O5["s1_14_hidden_sret_callee / O5 COPY<br/>ram:0xa52500<br/>writes RAX<br/>inputs RCX"]
F5_V1 -->|address / must| F5_O2
F5_V5 -->|value / def-use / must| F5_O1
F5_V5 -->|value / def-use / must| F5_O5
F5_O1 -->|value / def-use / must| F5_V1
F5_O2 -.->|memory contents / may| F5_O4
F5_O4 -->|value / def-use / must| F5_V3
F5_O5 -->|value / def-use / must| F5_V4
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Transparent bit-range value flow

The service keeps every P-code operation in the canonical graph, then returns these compact routes with operation witnesses, guards, and dependency roles. Bit ranges are half-open and numbered from bit zero at the least significant end, so `[3,10)` selects bits 3 through 9. Edge labels keep canonical source-to-destination ranges even when backward arrows run toward the source. Constant fill edges state whether the selected destination bits are zero or one. When an operation splits the selected interval, each connected origin subrange is highlighted separately. `computed dependency` means the bits can influence a result; it never means that the source and destination bits are equal.

#### Value-flow selection 1: s1_14_vector_argument_callee / V6 / XMM0_vector / selected bits [0,128)

#### Backward value-flow traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; visited states: **3**; transitions: **3**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_B_N1(["s1_14_vector_argument_caller / V1 SSA output<br/>XMM0_vector<br/>def O1<br/>selected bits [0,128&#41;"])
VF0_B_N2(["s1_14_vector_argument_caller / V2 local entry<br/>register:0x108:16<br/>selected bits [0,128&#41;"])
VF0_B_N0(["s1_14_vector_argument_callee / V6 local entry<br/>XMM0_vector<br/>selected bits [0,128&#41;<br/>[TRAVERSAL ORIGIN]"])
VF0_B_FRONTIER2(["External or unresolved source frontier"])
VF0_B_STOP0(["Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: s1_14_vector_argument_caller / V2 local entry<br/>register:0x108:16<br/>selected bits: [0,128&#41;<br/>certainty: unknown"])
VF0_B_N0 -.->|exact identity / source bits &#91;0,128&#41; to destination bits &#91;0,128&#41; / role payload / Resolved interprocedural path carries selected value bits unchanged / may| VF0_B_N1
VF0_B_N1 -.->|exact identity / source bits &#91;0,128&#41; to destination bits &#91;0,128&#41; / COPY / role payload / COPY / may / witnessed by s1_14_vector_argument_caller / O1 COPY<br/>ram:0xa52000<br/>writes XMM0_vector<br/>inputs register:0x108:16| VF0_B_N2
VF0_B_N2 -.->|unresolved dependency / source bits none to destination bits &#91;0,128&#41; / role payload / Function-entry value has no matched caller binding in the installed graph set / mapping unresolved / unknown| VF0_B_FRONTIER2
VF0_B_N2 -.->|incomplete frontier / no_caller_for_implicit_entry / unknown| VF0_B_STOP0
class VF0_B_N0 entryPointOrigin;
class VF0_B_N2 entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF0_B_FRONTIER2 flowFrontier;
class VF0_B_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **6**; transitions: **5**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_F_N6(["s1_14_vector_argument_callee / V1 SSA output<br/>u_a52200:16<br/>def O1<br/>selected bits [0,128&#41;"])
VF0_F_N1(["s1_14_vector_argument_callee / V1 SSA output<br/>u_a52200:16<br/>def O1<br/>selected bits [0,32&#41;"])
VF0_F_N3(["s1_14_vector_argument_callee / V1 SSA output<br/>u_a52200:16<br/>def O1<br/>selected bits [32,64&#41;"])
VF0_F_N0(["s1_14_vector_argument_callee / V2 SSA output<br/>u_a52210:4<br/>def O2<br/>selected bits [0,32&#41;"])
VF0_F_N2(["s1_14_vector_argument_callee / V3 SSA output<br/>u_a52218:4<br/>def O3<br/>selected bits [0,32&#41;"])
VF0_F_N4(["s1_14_vector_argument_callee / V4 SSA output<br/>u_a52220:4<br/>def O4<br/>selected bits [0,32&#41;"])
VF0_F_N5(["s1_14_vector_argument_callee / V5 SSA output<br/>u_a52228:4<br/>def O5<br/>selected bits [0,32&#41;"])
VF0_F_N7(["s1_14_vector_argument_callee / V6 local entry<br/>XMM0_vector<br/>selected bits [0,128&#41;<br/>[TRAVERSAL ORIGIN]"])
VF0_F_N1 -->|extract/compose / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / SUBPIECE / role payload / SUBPIECE selects byte offset 0x0 / witnessed by s1_14_vector_argument_callee / O2 SUBPIECE<br/>ram:0xa52100<br/>writes u_a52210:4<br/>inputs u_a52200:16, 0x0:4| VF0_F_N0
VF0_F_N3 -->|extract/compose / source bits &#91;32,64&#41; to destination bits &#91;0,32&#41; / SUBPIECE / role payload / SUBPIECE selects byte offset 0x4 / witnessed by s1_14_vector_argument_callee / O3 SUBPIECE<br/>ram:0xa52100<br/>writes u_a52218:4<br/>inputs u_a52200:16, 0x4:4| VF0_F_N2
VF0_F_N0 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / FLOAT_MULT / role payload / FLOAT_MULT computes result bits from the selected input / conservative support / witnessed by s1_14_vector_argument_callee / O4 FLOAT_MULT<br/>ram:0xa52100<br/>writes u_a52220:4<br/>inputs u_a52210:4, 0x40000000:4| VF0_F_N4
VF0_F_N2 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / witnessed by s1_14_vector_argument_callee / O5 INT_ADD<br/>ram:0xa52100<br/>writes u_a52228:4<br/>inputs u_a52218:4, 0x1:4| VF0_F_N5
VF0_F_N7 -->|exact identity / source bits &#91;0,128&#41; to destination bits &#91;0,128&#41; / COPY / role payload / COPY / witnessed by s1_14_vector_argument_callee / O1 COPY<br/>ram:0xa52100<br/>writes u_a52200:16<br/>inputs XMM0_vector| VF0_F_N6
class VF0_F_N7 entryPointOrigin;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Value-flow selection 2: s1_14_vector_argument_caller / V1 / XMM0_vector / selected bits [0,128)

#### Backward value-flow traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; visited states: **2**; transitions: **2**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF1_B_N0(["s1_14_vector_argument_caller / V1 SSA output<br/>XMM0_vector<br/>def O1<br/>selected bits [0,128&#41;<br/>[TRAVERSAL ORIGIN]"])
VF1_B_N1(["s1_14_vector_argument_caller / V2 local entry<br/>register:0x108:16<br/>selected bits [0,128&#41;"])
VF1_B_FRONTIER1(["External or unresolved source frontier"])
VF1_B_STOP0(["Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: s1_14_vector_argument_caller / V2 local entry<br/>register:0x108:16<br/>selected bits: [0,128&#41;<br/>certainty: unknown"])
VF1_B_N0 -->|exact identity / source bits &#91;0,128&#41; to destination bits &#91;0,128&#41; / COPY / role payload / COPY / witnessed by s1_14_vector_argument_caller / O1 COPY<br/>ram:0xa52000<br/>writes XMM0_vector<br/>inputs register:0x108:16| VF1_B_N1
VF1_B_N1 -.->|unresolved dependency / source bits none to destination bits &#91;0,128&#41; / role payload / Function-entry value has no matched caller binding in the installed graph set / mapping unresolved / unknown| VF1_B_FRONTIER1
VF1_B_N1 -.->|incomplete frontier / no_caller_for_implicit_entry / unknown| VF1_B_STOP0
class VF1_B_N0 valueFlowOrigin;
class VF1_B_N1 entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF1_B_FRONTIER1 flowFrontier;
class VF1_B_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **7**; transitions: **6**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF1_F_N8(["s1_14_vector_argument_caller / V1 SSA output<br/>XMM0_vector<br/>def O1<br/>selected bits [0,128&#41;<br/>[TRAVERSAL ORIGIN]"])
VF1_F_N6(["s1_14_vector_argument_callee / V1 SSA output<br/>u_a52200:16<br/>def O1<br/>selected bits [0,128&#41;"])
VF1_F_N1(["s1_14_vector_argument_callee / V1 SSA output<br/>u_a52200:16<br/>def O1<br/>selected bits [0,32&#41;"])
VF1_F_N3(["s1_14_vector_argument_callee / V1 SSA output<br/>u_a52200:16<br/>def O1<br/>selected bits [32,64&#41;"])
VF1_F_N0(["s1_14_vector_argument_callee / V2 SSA output<br/>u_a52210:4<br/>def O2<br/>selected bits [0,32&#41;"])
VF1_F_N2(["s1_14_vector_argument_callee / V3 SSA output<br/>u_a52218:4<br/>def O3<br/>selected bits [0,32&#41;"])
VF1_F_N4(["s1_14_vector_argument_callee / V4 SSA output<br/>u_a52220:4<br/>def O4<br/>selected bits [0,32&#41;"])
VF1_F_N5(["s1_14_vector_argument_callee / V5 SSA output<br/>u_a52228:4<br/>def O5<br/>selected bits [0,32&#41;"])
VF1_F_N7(["s1_14_vector_argument_callee / V6 local entry<br/>XMM0_vector<br/>selected bits [0,128&#41;"])
VF1_F_N1 -.->|extract/compose / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / SUBPIECE / role payload / SUBPIECE selects byte offset 0x0 / may / calls s1_14_vector_argument_caller@ram:10821632/g:1/call:10821633:0 / witnessed by s1_14_vector_argument_callee / O2 SUBPIECE<br/>ram:0xa52100<br/>writes u_a52210:4<br/>inputs u_a52200:16, 0x0:4| VF1_F_N0
VF1_F_N3 -.->|extract/compose / source bits &#91;32,64&#41; to destination bits &#91;0,32&#41; / SUBPIECE / role payload / SUBPIECE selects byte offset 0x4 / may / calls s1_14_vector_argument_caller@ram:10821632/g:1/call:10821633:0 / witnessed by s1_14_vector_argument_callee / O3 SUBPIECE<br/>ram:0xa52100<br/>writes u_a52218:4<br/>inputs u_a52200:16, 0x4:4| VF1_F_N2
VF1_F_N0 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / FLOAT_MULT / role payload / FLOAT_MULT computes result bits from the selected input / conservative support / may / calls s1_14_vector_argument_caller@ram:10821632/g:1/call:10821633:0 / witnessed by s1_14_vector_argument_callee / O4 FLOAT_MULT<br/>ram:0xa52100<br/>writes u_a52220:4<br/>inputs u_a52210:4, 0x40000000:4| VF1_F_N4
VF1_F_N2 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / may / calls s1_14_vector_argument_caller@ram:10821632/g:1/call:10821633:0 / witnessed by s1_14_vector_argument_callee / O5 INT_ADD<br/>ram:0xa52100<br/>writes u_a52228:4<br/>inputs u_a52218:4, 0x1:4| VF1_F_N5
VF1_F_N7 -.->|exact identity / source bits &#91;0,128&#41; to destination bits &#91;0,128&#41; / COPY / role payload / COPY / may / calls s1_14_vector_argument_caller@ram:10821632/g:1/call:10821633:0 / witnessed by s1_14_vector_argument_callee / O1 COPY<br/>ram:0xa52100<br/>writes u_a52200:16<br/>inputs XMM0_vector| VF1_F_N6
VF1_F_N8 -.->|exact identity / source bits &#91;0,128&#41; to destination bits &#91;0,128&#41; / role payload / Resolved interprocedural path carries selected value bits unchanged / may / calls s1_14_vector_argument_caller@ram:10821632/g:1/call:10821633:0 / witnessed by s1_14_vector_argument_caller / O2 CALL<br/>ram:0xa52001<br/>inputs 0xa52100:8| VF1_F_N7
class VF1_F_N7 entryPoint;
class VF1_F_N8 valueFlowOrigin;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Value-flow selection 3: s1_14_fifth_stack_callee / V2 / u_a52408:8 / selected bits [0,64)

#### Backward value-flow traversal

Completeness: **partial**; reason: `unresolved_memory_content_range`; visited states: **1**; transitions: **1**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF2_B_N0(["s1_14_fifth_stack_callee / V2 SSA output<br/>u_a52408:8<br/>def O2<br/>selected bits [0,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF2_B_FRONTIER0(["External or unresolved source frontier"])
VF2_B_STOP0(["Traversal frontier<br/>reason: unresolved_memory_content_range<br/>node: s1_14_fifth_stack_callee / V2 SSA output<br/>u_a52408:8<br/>def O2<br/>selected bits: [0,64&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF2_B_N0 -.->|unresolved dependency / source bits none to destination bits &#91;0,64&#41; / LOAD / role payload / LOAD is a memory-content frontier until a range-aware predecessor is proven / mapping unresolved / unknown / witnessed by s1_14_fifth_stack_callee / O2 LOAD<br/>ram:0xa52300<br/>writes u_a52408:8<br/>inputs 0x1:8, u_a52400:8| VF2_B_FRONTIER0
VF2_B_N0 -.->|incomplete frontier / unresolved_memory_content_range / unknown| VF2_B_STOP0
class VF2_B_N0 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF2_B_FRONTIER0 flowFrontier;
class VF2_B_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **2**; transitions: **1**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF2_F_N1(["s1_14_fifth_stack_callee / V2 SSA output<br/>u_a52408:8<br/>def O2<br/>selected bits [0,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF2_F_N0(["s1_14_fifth_stack_callee / V3 SSA output<br/>u_a52410:8<br/>def O3<br/>selected bits [0,64&#41;"])
VF2_F_N1 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / witnessed by s1_14_fifth_stack_callee / O3 INT_ADD<br/>ram:0xa52300<br/>writes u_a52410:8<br/>inputs u_a52408:8, 0x10:8| VF2_F_N0
class VF2_F_N1 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Value-flow selection 4: s1_14_unassigned_register_callee / V3 / R12 / selected bits [0,64)

#### Backward value-flow traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; visited states: **1**; transitions: **1**; structured frontiers: **2**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF3_B_N0(["s1_14_unassigned_register_callee / V3 local entry<br/>R12<br/>selected bits [0,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF3_B_FRONTIER0(["External or unresolved source frontier"])
VF3_B_STOP0(["Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>selected bits: [0,64&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF3_B_STOP1(["Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: s1_14_unassigned_register_callee / V3 local entry<br/>R12<br/>selected bits: [0,64&#41;<br/>certainty: unknown"])
VF3_B_N0 -.->|unresolved dependency / source bits none to destination bits &#91;0,64&#41; / role payload / Function-entry value has no matched caller binding in the installed graph set / mapping unresolved / unknown| VF3_B_FRONTIER0
VF3_B_N0 -.->|incomplete frontier / no_caller_for_implicit_entry / unknown| VF3_B_STOP1
class VF3_B_N0 entryPointOrigin;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF3_B_FRONTIER0 flowFrontier;
class VF3_B_STOP0 flowFrontier;
class VF3_B_STOP1 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **2**; transitions: **1**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF3_F_N0(["s1_14_unassigned_register_callee / V1 SSA output<br/>u_a52800:8<br/>def O1<br/>selected bits [0,64&#41;"])
VF3_F_N1(["s1_14_unassigned_register_callee / V3 local entry<br/>R12<br/>selected bits [0,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF3_F_N1 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / witnessed by s1_14_unassigned_register_callee / O1 INT_ADD<br/>ram:0xa52700<br/>writes u_a52800:8<br/>inputs R12, 0x10:8| VF3_F_N0
class VF3_F_N1 entryPointOrigin;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

