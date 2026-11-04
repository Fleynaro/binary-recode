# Global DFG Integration Report: ScalarGuardUnsignedRangeRebasesAcrossCallOnlyRelay

The reader uses the unsigned selector range [0,7) to qualify a field load. A caller with selector < 6 passes selector + 1 through a call-only relay, so its range proves the leaf guard without modular wrap. A stronger selector <= 4 caller also proves the leaf range selector + 1 < 7 by interval inclusion. A weaker selector < 7 caller passing selector + 2 and a near-UINT32_MAX caller passing selector + 1 remain unresolved. Proven routes receive MAY field type relations, with both call hops and the INT_ADD retained as provenance.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["range_guard_reader<br/>ram:0x848100"])
CALL_F1(["range_guard_relay<br/>ram:0x848200"])
CALL_F2(["range_bounded_affine_caller<br/>ram:0x848300"])
CALL_F3(["range_weak_affine_caller<br/>ram:0x848400"])
CALL_F4(["range_wrapping_affine_caller<br/>ram:0x848500"])
CALL_F5(["range_stronger_affine_caller<br/>ram:0x848600"])
CALL_F1 -->|O1 at ram:0x848200 / direct| CALL_F0
CALL_F2 -->|O12 at ram:0x848304 / direct| CALL_F1
CALL_F3 -->|O12 at ram:0x848404 / direct| CALL_F1
CALL_F4 -->|O12 at ram:0x848504 / direct| CALL_F1
CALL_F5 -->|O12 at ram:0x848604 / direct| CALL_F1
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
class CALL_F3 reportFunction;
class CALL_F4 reportFunction;
class CALL_F5 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use an immutable analysis-owned view (epoch 1) pinned to Global DFG target revision 1. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| range_guard_reader | none | no | none |
| range_guard_relay | none | no | none |
| range_bounded_affine_caller | none | no | none |
| range_weak_affine_caller | none | no | none |
| range_wrapping_affine_caller | none | no | none |
| range_stronger_affine_caller | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| range_guard_reader | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| range_guard_relay | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| range_bounded_affine_caller | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| range_weak_affine_caller | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| range_wrapping_affine_caller | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| range_stronger_affine_caller | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| range_guard_reader | ram:0x848100 | 5 | 11 | 16 | 0 | 2 | yes |
| range_guard_relay | ram:0x848200 | 2 | 2 | 2 | 1 | 0 | yes |
| range_bounded_affine_caller | ram:0x848300 | 6 | 13 | 17 | 1 | 2 | yes |
| range_weak_affine_caller | ram:0x848400 | 6 | 13 | 18 | 1 | 2 | yes |
| range_wrapping_affine_caller | ram:0x848500 | 6 | 13 | 17 | 1 | 2 | yes |
| range_stronger_affine_caller | ram:0x848600 | 6 | 13 | 17 | 1 | 2 | yes |

## Query observations


### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| range_guard_relay@ram:8684032/g:2/call:8684032:0 | range_guard_reader | `RCX` | No direct callee LOAD supplied | local entry (`register:0x8:8`): ImplicitEntryRef; no persistent local node | No exact caller STORE in query provenance | complete |
| range_guard_relay@ram:8684032/g:2/call:8684032:0 | range_guard_reader | `register:0x10:4` | No direct callee LOAD supplied | local entry (`register:0x10:4`): ImplicitEntryRef; no persistent local node | No exact caller STORE in query provenance | complete |

## Function range_guard_reader

Entry: ram:0x848100; local graph revision: 1; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct RangeRecord { unsigned long long id; unsigned int tag; unsigned int reserved_0c; unsigned int reserved_10; unsigned int range_value_14; };
unsigned int range_reader(RangeRecord *p, unsigned int selector) {
    if (p->tag == 1 && selector < 7) return p->range_value_14;
    return 0;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x848100 | 0 | INT_ADD | u_848200:8 | RCX, 0x8:8 |
| ram:0x848100 | 1 | LOAD | u_848208:4 | 0x1:8, u_848200:8 |
| ram:0x848100 | 2 | INT_EQUAL | u_848210:1 | u_848208:4, 0x1:4 |
| ram:0x848100 | 3 | CBRANCH | — | 0x848102:8, u_848210:1 |
| ram:0x848101 | 0 | RETURN | — | 0x0:4 |
| ram:0x848102 | 0 | INT_LESS | u_848218:1 | register:0x10:4, 0x7:4 |
| ram:0x848102 | 1 | CBRANCH | — | 0x848104:8, u_848218:1 |
| ram:0x848103 | 0 | RETURN | — | 0x0:4 |
| ram:0x848104 | 0 | INT_ADD | u_848220:8 | RCX, 0x14:8 |
| ram:0x848104 | 1 | LOAD | u_848228:4 | 0x1:8, u_848220:8 |
| ram:0x848104 | 2 | RETURN | — | u_848228:4 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x848100 … ram:0x848100\nops=4"]
F0_B2["B2\nram:0x848101 … ram:0x848101\nops=1"]
F0_B3["B3\nram:0x848102 … ram:0x848102\nops=2"]
F0_B4["B4\nram:0x848103 … ram:0x848103\nops=1"]
F0_B5["B5\nram:0x848104 … ram:0x848104\nops=3"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 taken / in-slot 0| F0_B3
F0_B1 -->|e3 fallthrough / in-slot 0| F0_B2
F0_B3 -->|e4 taken / in-slot 0| F0_B5
F0_B3 -->|e5 fallthrough / in-slot 0| F0_B4
class F0_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | value:v2[u_848208:4] == 0x1:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v2[u_848208:4] != 0x1:4 | no |
| e4 | B3 | 0 | B5 | 0 | taken | register:16:4 <u 0x7:4 | no |
| e5 | B3 | 1 | B4 | 0 | fallthrough | register:16:4 >=u 0x7:4 | no |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V7["V7 local entry\nRCX"]
class F0_V7 entryPoint;
F0_V8["V8 constant\n0x8:8\n0x8"]
class F0_V8 constantValue;
F0_V9["V9 constant\n0x1:8\n0x1"]
class F0_V9 constantValue;
F0_V10["V10 constant\n0x1:4\n0x1"]
class F0_V10 constantValue;
F0_V11["V11 constant\n0x848102:8\n0x848102"]
class F0_V11 constantValue;
F0_V12["V12 constant\n0x0:4\n0x0"]
class F0_V12 constantValue;
F0_V13["V13 local entry\nregister:0x10:4"]
class F0_V13 entryPoint;
F0_V14["V14 constant\n0x7:4\n0x7"]
class F0_V14 constantValue;
F0_V15["V15 constant\n0x848104:8\n0x848104"]
class F0_V15 constantValue;
F0_V16["V16 constant\n0x14:8\n0x14"]
class F0_V16 constantValue;
F0_O1["O1 INT_ADD\nB1"]
F0_O2["O2 LOAD\nB1"]
class F0_O2 loadStoreOperation;
F0_O3["O3 INT_EQUAL\nB1"]
F0_O4["O4 CBRANCH\nB1"]
F0_O5["O5 RETURN\nB2"]
F0_O6["O6 INT_LESS\nB3"]
F0_O7["O7 CBRANCH\nB3"]
F0_O8["O8 RETURN\nB4"]
F0_O9["O9 INT_ADD\nB5"]
F0_O10["O10 LOAD\nB5"]
class F0_O10 loadStoreOperation;
F0_O11["O11 RETURN\nB5"]
F0_V7 -->|input 0| F0_O1
F0_V8 -->|input 1| F0_O1
F0_V9 -->|input 0| F0_O2
F0_O1 -->|writes u_848200:8 / input 1| F0_O2
F0_O2 -->|writes u_848208:4 / input 0| F0_O3
F0_V10 -->|input 1| F0_O3
F0_V11 -->|input 0| F0_O4
F0_O3 -->|writes u_848210:1 / input 1| F0_O4
F0_V12 -->|input 0| F0_O5
F0_V13 -->|input 0| F0_O6
F0_V14 -->|input 1| F0_O6
F0_V15 -->|input 0| F0_O7
F0_O6 -->|writes u_848218:1 / input 1| F0_O7
F0_V12 -->|input 0| F0_O8
F0_V7 -->|input 0| F0_O9
F0_V16 -->|input 1| F0_O9
F0_V9 -->|input 0| F0_O10
F0_O9 -->|writes u_848220:8 / input 1| F0_O10
F0_O10 -->|writes u_848228:4 / input 0| F0_O11
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x848100 + 0 | INT_ADD | V7, V8 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x848100 + 1 | LOAD | V9, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x848100 + 2 | INT_EQUAL | V2, V10 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x848100 + 3 | CBRANCH | V11, V3 | — | true | exact under CFG |
| O5 | B2 | ram:0x848101 + 0 | RETURN | V12 | — | (true && value:v2[u_848208:4] != 0x1:4) | exact under CFG |
| O6 | B3 | ram:0x848102 + 0 | INT_LESS | V13, V14 | V4 | (true && value:v2[u_848208:4] == 0x1:4) | exact under CFG |
| O7 | B3 | ram:0x848102 + 1 | CBRANCH | V15, V4 | — | (true && value:v2[u_848208:4] == 0x1:4) | exact under CFG |
| O8 | B4 | ram:0x848103 + 0 | RETURN | V12 | — | ((true && value:v2[u_848208:4] == 0x1:4) && register:16:4 >=u 0x7:4) | exact under CFG |
| O9 | B5 | ram:0x848104 + 0 | INT_ADD | V7, V16 | V5 | ((true && value:v2[u_848208:4] == 0x1:4) && register:16:4 <u 0x7:4) | exact under CFG |
| O10 | B5 | ram:0x848104 + 1 | LOAD | V9, V5 | V6 | ((true && value:v2[u_848208:4] == 0x1:4) && register:16:4 <u 0x7:4) | exact under CFG |
| O11 | B5 | ram:0x848104 + 2 | RETURN | V6 | — | ((true && value:v2[u_848208:4] == 0x1:4) && register:16:4 <u 0x7:4) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_848200:8 | O1 | — |  | yes |
| V2 | SSA output | u_848208:4 | O2 | — |  | yes |
| V3 | SSA output | u_848210:1 | O3 | — |  | yes |
| V4 | SSA output | u_848218:1 | O6 | — |  | yes |
| V5 | SSA output | u_848220:8 | O9 | — |  | yes |
| V6 | SSA output | u_848228:4 | O10 | — |  | yes |
| V7 | local entry | RCX | — | — |  | yes |
| V8 | constant | 0x8:8 | — | 0x8 |  | yes |
| V9 | constant | 0x1:8 | — | 0x1 |  | yes |
| V10 | constant | 0x1:4 | — | 0x1 |  | yes |
| V11 | constant | 0x848102:8 | — | 0x848102 |  | yes |
| V12 | constant | 0x0:4 | — | 0x0 |  | yes |
| V13 | local entry | register:0x10:4 | — | — |  | yes |
| V14 | constant | 0x7:4 | — | 0x7 |  | yes |
| V15 | constant | 0x848104:8 | — | 0x848104 |  | yes |
| V16 | constant | 0x14:8 | — | 0x14 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V7 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_848200:8 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_EQUAL input[0] | V2 | u_848208:4 |
| RCX (register offset 0x8, 8 bytes) | O4 CBRANCH input[1] | V3 | u_848210:1 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O6 INT_LESS input[0] | V13 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O7 CBRANCH input[1] | V4 | u_848218:1 |
| RCX (register offset 0x8, 8 bytes) | O9 INT_ADD input[0] | V7 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O10 LOAD input[1] | V5 | u_848220:8 |
| RCX (register offset 0x8, 8 bytes) | O11 RETURN input[0] | V6 | u_848228:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | may read | Exact range and 4 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |
| M2 | O10 | LOAD | V5 | V6 | 4 | M1 | no |

## Function range_guard_relay

Entry: ram:0x848200; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
unsigned int range_reader(RangeRecord *, unsigned int);
unsigned int range_relay(RangeRecord *p, unsigned int selector) {
    return range_reader(p, selector);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x848200 | 0 | CALL | — | 0x848100:8 |
| ram:0x848201 | 0 | RETURN | — | 0x0:4 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x848200 … ram:0x848200\nops=1"]
F1_B2["B2\nram:0x848201 … ram:0x848201\nops=1"]
F1_ENTRY -->|entry e1| F1_B1
F1_B1 -->|e2 unconditional / in-slot 0| F1_B2
class F1_ENTRY entryPoint;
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
F1_V1["V1 constant\n0x848100:8\n0x848100"]
class F1_V1 constantValue;
F1_V2["V2 constant\n0x0:4\n0x0"]
class F1_V2 constantValue;
F1_O1["O1 CALL\nB1"]
F1_O2["O2 RETURN\nB2"]
F1_V1 -->|input 0| F1_O1
F1_V2 -->|input 0| F1_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x848200 + 0 | CALL | V1 | — | true | exact under CFG |
| O2 | B2 | ram:0x848201 + 0 | RETURN | V2 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | constant | 0x848100:8 | — | 0x848100 |  | yes |
| V2 | constant | 0x0:4 | — | 0x0 |  | yes |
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
| range_guard_relay@ram:8684032/g:2/call:8684032:0 | 0 | O1 | V1 | 0x848100 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function range_bounded_affine_caller

Entry: ram:0x848300; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void bounded_range_caller(RangeRecord *p, unsigned int selector) {
    if (p->tag == 1 && selector < 6) {
        p->range_value_14 = selector;
        range_relay(p, selector + 1);
    }
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x848300 | 0 | INT_ADD | u_848400:8 | RCX, 0x8:8 |
| ram:0x848300 | 1 | LOAD | u_848408:4 | 0x1:8, u_848400:8 |
| ram:0x848300 | 2 | INT_EQUAL | u_848410:1 | u_848408:4, 0x1:4 |
| ram:0x848300 | 3 | CBRANCH | — | 0x848302:8, u_848410:1 |
| ram:0x848301 | 0 | RETURN | — | 0x0:4 |
| ram:0x848302 | 0 | INT_LESS | u_848418:1 | register:0x10:4, 0x6:4 |
| ram:0x848302 | 1 | CBRANCH | — | 0x848304:8, u_848418:1 |
| ram:0x848303 | 0 | RETURN | — | 0x0:4 |
| ram:0x848304 | 0 | INT_ADD | u_848420:8 | RCX, 0x14:8 |
| ram:0x848304 | 1 | STORE | — | 0x1:8, u_848420:8, register:0x10:4 |
| ram:0x848304 | 2 | INT_ADD | register:0x10:4 | register:0x10:4, 0x1:4 |
| ram:0x848304 | 3 | CALL | — | 0x848200:8 |
| ram:0x848305 | 0 | RETURN | — | 0x0:4 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x848300 … ram:0x848300\nops=4"]
F2_B2["B2\nram:0x848301 … ram:0x848301\nops=1"]
F2_B3["B3\nram:0x848302 … ram:0x848302\nops=2"]
F2_B4["B4\nram:0x848303 … ram:0x848303\nops=1"]
F2_B5["B5\nram:0x848304 … ram:0x848304\nops=4"]
F2_B6["B6\nram:0x848305 … ram:0x848305\nops=1"]
F2_ENTRY -->|entry e1| F2_B1
F2_B1 -->|e2 taken / in-slot 0| F2_B3
F2_B1 -->|e3 fallthrough / in-slot 0| F2_B2
F2_B3 -->|e4 taken / in-slot 0| F2_B5
F2_B3 -->|e5 fallthrough / in-slot 0| F2_B4
F2_B5 -->|e6 unconditional / in-slot 0| F2_B6
class F2_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | value:v2[u_848408:4] == 0x1:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v2[u_848408:4] != 0x1:4 | no |
| e4 | B3 | 0 | B5 | 0 | taken | register:16:4 <u 0x6:4 | no |
| e5 | B3 | 1 | B4 | 0 | fallthrough | register:16:4 >=u 0x6:4 | no |
| e6 | B5 | 0 | B6 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F2_V6["V6 SSA output\nregister:0x10:4"]
F2_V7["V7 local entry\nRCX"]
class F2_V7 entryPoint;
F2_V8["V8 constant\n0x8:8\n0x8"]
class F2_V8 constantValue;
F2_V9["V9 constant\n0x1:8\n0x1"]
class F2_V9 constantValue;
F2_V10["V10 constant\n0x1:4\n0x1"]
class F2_V10 constantValue;
F2_V11["V11 constant\n0x848302:8\n0x848302"]
class F2_V11 constantValue;
F2_V12["V12 constant\n0x0:4\n0x0"]
class F2_V12 constantValue;
F2_V13["V13 local entry\nregister:0x10:4"]
class F2_V13 entryPoint;
F2_V14["V14 constant\n0x6:4\n0x6"]
class F2_V14 constantValue;
F2_V15["V15 constant\n0x848304:8\n0x848304"]
class F2_V15 constantValue;
F2_V16["V16 constant\n0x14:8\n0x14"]
class F2_V16 constantValue;
F2_V17["V17 constant\n0x848200:8\n0x848200"]
class F2_V17 constantValue;
F2_O1["O1 INT_ADD\nB1"]
F2_O2["O2 LOAD\nB1"]
class F2_O2 loadStoreOperation;
F2_O3["O3 INT_EQUAL\nB1"]
F2_O4["O4 CBRANCH\nB1"]
F2_O5["O5 RETURN\nB2"]
F2_O6["O6 INT_LESS\nB3"]
F2_O7["O7 CBRANCH\nB3"]
F2_O8["O8 RETURN\nB4"]
F2_O9["O9 INT_ADD\nB5"]
F2_O10["O10 STORE\nB5"]
class F2_O10 loadStoreOperation;
F2_O11["O11 INT_ADD\nB5"]
F2_O12["O12 CALL\nB5"]
F2_O13["O13 RETURN\nB6"]
F2_V7 -->|input 0| F2_O1
F2_V8 -->|input 1| F2_O1
F2_V9 -->|input 0| F2_O2
F2_O1 -->|writes u_848400:8 / input 1| F2_O2
F2_O2 -->|writes u_848408:4 / input 0| F2_O3
F2_V10 -->|input 1| F2_O3
F2_V11 -->|input 0| F2_O4
F2_O3 -->|writes u_848410:1 / input 1| F2_O4
F2_V12 -->|input 0| F2_O5
F2_V13 -->|input 0| F2_O6
F2_V14 -->|input 1| F2_O6
F2_V15 -->|input 0| F2_O7
F2_O6 -->|writes u_848418:1 / input 1| F2_O7
F2_V12 -->|input 0| F2_O8
F2_V7 -->|input 0| F2_O9
F2_V16 -->|input 1| F2_O9
F2_V9 -->|input 0| F2_O10
F2_O9 -->|writes u_848420:8 / input 1| F2_O10
F2_V13 -->|input 2| F2_O10
F2_V13 -->|input 0| F2_O11
F2_V10 -->|input 1| F2_O11
F2_O11 -->|writes register:0x10:4| F2_V6
F2_V17 -->|input 0| F2_O12
F2_V12 -->|input 0| F2_O13
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x848300 + 0 | INT_ADD | V7, V8 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x848300 + 1 | LOAD | V9, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x848300 + 2 | INT_EQUAL | V2, V10 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x848300 + 3 | CBRANCH | V11, V3 | — | true | exact under CFG |
| O5 | B2 | ram:0x848301 + 0 | RETURN | V12 | — | (true && value:v2[u_848408:4] != 0x1:4) | exact under CFG |
| O6 | B3 | ram:0x848302 + 0 | INT_LESS | V13, V14 | V4 | (true && value:v2[u_848408:4] == 0x1:4) | exact under CFG |
| O7 | B3 | ram:0x848302 + 1 | CBRANCH | V15, V4 | — | (true && value:v2[u_848408:4] == 0x1:4) | exact under CFG |
| O8 | B4 | ram:0x848303 + 0 | RETURN | V12 | — | ((true && value:v2[u_848408:4] == 0x1:4) && register:16:4 >=u 0x6:4) | exact under CFG |
| O9 | B5 | ram:0x848304 + 0 | INT_ADD | V7, V16 | V5 | ((true && value:v2[u_848408:4] == 0x1:4) && register:16:4 <u 0x6:4) | exact under CFG |
| O10 | B5 | ram:0x848304 + 1 | STORE | V9, V5, V13 | — | ((true && value:v2[u_848408:4] == 0x1:4) && register:16:4 <u 0x6:4) | exact under CFG |
| O11 | B5 | ram:0x848304 + 2 | INT_ADD | V13, V10 | V6 | ((true && value:v2[u_848408:4] == 0x1:4) && register:16:4 <u 0x6:4) | exact under CFG |
| O12 | B5 | ram:0x848304 + 3 | CALL | V17 | — | ((true && value:v2[u_848408:4] == 0x1:4) && register:16:4 <u 0x6:4) | exact under CFG |
| O13 | B6 | ram:0x848305 + 0 | RETURN | V12 | — | ((true && value:v2[u_848408:4] == 0x1:4) && register:16:4 <u 0x6:4) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_848400:8 | O1 | — |  | yes |
| V2 | SSA output | u_848408:4 | O2 | — |  | yes |
| V3 | SSA output | u_848410:1 | O3 | — |  | yes |
| V4 | SSA output | u_848418:1 | O6 | — |  | yes |
| V5 | SSA output | u_848420:8 | O9 | — |  | yes |
| V6 | SSA output | register:0x10:4 | O11 | — |  | yes |
| V7 | local entry | RCX | — | — |  | yes |
| V8 | constant | 0x8:8 | — | 0x8 |  | yes |
| V9 | constant | 0x1:8 | — | 0x1 |  | yes |
| V10 | constant | 0x1:4 | — | 0x1 |  | yes |
| V11 | constant | 0x848302:8 | — | 0x848302 |  | yes |
| V12 | constant | 0x0:4 | — | 0x0 |  | yes |
| V13 | local entry | register:0x10:4 | — | — |  | yes |
| V14 | constant | 0x6:4 | — | 0x6 |  | yes |
| V15 | constant | 0x848304:8 | — | 0x848304 |  | yes |
| V16 | constant | 0x14:8 | — | 0x14 |  | yes |
| V17 | constant | 0x848200:8 | — | 0x848200 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V7 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_848400:8 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_EQUAL input[0] | V2 | u_848408:4 |
| RCX (register offset 0x8, 8 bytes) | O4 CBRANCH input[1] | V3 | u_848410:1 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O6 INT_LESS input[0] | V13 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O7 CBRANCH input[1] | V4 | u_848418:1 |
| RCX (register offset 0x8, 8 bytes) | O9 INT_ADD input[0] | V7 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O10 STORE input[1] | V5 | u_848420:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O10 STORE input[2] | V13 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O11 INT_ADD input[0] | V13 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | may read | Exact range and 4 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| range_bounded_affine_caller@ram:8684288/g:3/call:8684292:3 | 0 | O12 | V17 | 0x848200 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |
| M2 | O10 | STORE | V5 | V13 | 4 | M1 | no |

## Function range_weak_affine_caller

Entry: ram:0x848400; local graph revision: 4; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void weak_bound_range_caller(RangeRecord *p, unsigned int selector) {
    if (p->tag == 1 && selector < 7) {
        p->range_value_14 = selector;
        range_relay(p, selector + 2);
    }
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x848400 | 0 | INT_ADD | u_848500:8 | RCX, 0x8:8 |
| ram:0x848400 | 1 | LOAD | u_848508:4 | 0x1:8, u_848500:8 |
| ram:0x848400 | 2 | INT_EQUAL | u_848510:1 | u_848508:4, 0x1:4 |
| ram:0x848400 | 3 | CBRANCH | — | 0x848402:8, u_848510:1 |
| ram:0x848401 | 0 | RETURN | — | 0x0:4 |
| ram:0x848402 | 0 | INT_LESS | u_848518:1 | register:0x10:4, 0x7:4 |
| ram:0x848402 | 1 | CBRANCH | — | 0x848404:8, u_848518:1 |
| ram:0x848403 | 0 | RETURN | — | 0x0:4 |
| ram:0x848404 | 0 | INT_ADD | u_848520:8 | RCX, 0x14:8 |
| ram:0x848404 | 1 | STORE | — | 0x1:8, u_848520:8, register:0x10:4 |
| ram:0x848404 | 2 | INT_ADD | register:0x10:4 | register:0x10:4, 0x2:4 |
| ram:0x848404 | 3 | CALL | — | 0x848200:8 |
| ram:0x848405 | 0 | RETURN | — | 0x0:4 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F3_ENTRY([function entry])
F3_B1["B1\nram:0x848400 … ram:0x848400\nops=4"]
F3_B2["B2\nram:0x848401 … ram:0x848401\nops=1"]
F3_B3["B3\nram:0x848402 … ram:0x848402\nops=2"]
F3_B4["B4\nram:0x848403 … ram:0x848403\nops=1"]
F3_B5["B5\nram:0x848404 … ram:0x848404\nops=4"]
F3_B6["B6\nram:0x848405 … ram:0x848405\nops=1"]
F3_ENTRY -->|entry e1| F3_B1
F3_B1 -->|e2 taken / in-slot 0| F3_B3
F3_B1 -->|e3 fallthrough / in-slot 0| F3_B2
F3_B3 -->|e4 taken / in-slot 0| F3_B5
F3_B3 -->|e5 fallthrough / in-slot 0| F3_B4
F3_B5 -->|e6 unconditional / in-slot 0| F3_B6
class F3_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | value:v2[u_848508:4] == 0x1:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v2[u_848508:4] != 0x1:4 | no |
| e4 | B3 | 0 | B5 | 0 | taken | register:16:4 <u 0x7:4 | no |
| e5 | B3 | 1 | B4 | 0 | fallthrough | register:16:4 >=u 0x7:4 | no |
| e6 | B5 | 0 | B6 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F3_V6["V6 SSA output\nregister:0x10:4"]
F3_V7["V7 local entry\nRCX"]
class F3_V7 entryPoint;
F3_V8["V8 constant\n0x8:8\n0x8"]
class F3_V8 constantValue;
F3_V9["V9 constant\n0x1:8\n0x1"]
class F3_V9 constantValue;
F3_V10["V10 constant\n0x1:4\n0x1"]
class F3_V10 constantValue;
F3_V11["V11 constant\n0x848402:8\n0x848402"]
class F3_V11 constantValue;
F3_V12["V12 constant\n0x0:4\n0x0"]
class F3_V12 constantValue;
F3_V13["V13 local entry\nregister:0x10:4"]
class F3_V13 entryPoint;
F3_V14["V14 constant\n0x7:4\n0x7"]
class F3_V14 constantValue;
F3_V15["V15 constant\n0x848404:8\n0x848404"]
class F3_V15 constantValue;
F3_V16["V16 constant\n0x14:8\n0x14"]
class F3_V16 constantValue;
F3_V17["V17 constant\n0x2:4\n0x2"]
class F3_V17 constantValue;
F3_V18["V18 constant\n0x848200:8\n0x848200"]
class F3_V18 constantValue;
F3_O1["O1 INT_ADD\nB1"]
F3_O2["O2 LOAD\nB1"]
class F3_O2 loadStoreOperation;
F3_O3["O3 INT_EQUAL\nB1"]
F3_O4["O4 CBRANCH\nB1"]
F3_O5["O5 RETURN\nB2"]
F3_O6["O6 INT_LESS\nB3"]
F3_O7["O7 CBRANCH\nB3"]
F3_O8["O8 RETURN\nB4"]
F3_O9["O9 INT_ADD\nB5"]
F3_O10["O10 STORE\nB5"]
class F3_O10 loadStoreOperation;
F3_O11["O11 INT_ADD\nB5"]
F3_O12["O12 CALL\nB5"]
F3_O13["O13 RETURN\nB6"]
F3_V7 -->|input 0| F3_O1
F3_V8 -->|input 1| F3_O1
F3_V9 -->|input 0| F3_O2
F3_O1 -->|writes u_848500:8 / input 1| F3_O2
F3_O2 -->|writes u_848508:4 / input 0| F3_O3
F3_V10 -->|input 1| F3_O3
F3_V11 -->|input 0| F3_O4
F3_O3 -->|writes u_848510:1 / input 1| F3_O4
F3_V12 -->|input 0| F3_O5
F3_V13 -->|input 0| F3_O6
F3_V14 -->|input 1| F3_O6
F3_V15 -->|input 0| F3_O7
F3_O6 -->|writes u_848518:1 / input 1| F3_O7
F3_V12 -->|input 0| F3_O8
F3_V7 -->|input 0| F3_O9
F3_V16 -->|input 1| F3_O9
F3_V9 -->|input 0| F3_O10
F3_O9 -->|writes u_848520:8 / input 1| F3_O10
F3_V13 -->|input 2| F3_O10
F3_V13 -->|input 0| F3_O11
F3_V17 -->|input 1| F3_O11
F3_O11 -->|writes register:0x10:4| F3_V6
F3_V18 -->|input 0| F3_O12
F3_V12 -->|input 0| F3_O13
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x848400 + 0 | INT_ADD | V7, V8 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x848400 + 1 | LOAD | V9, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x848400 + 2 | INT_EQUAL | V2, V10 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x848400 + 3 | CBRANCH | V11, V3 | — | true | exact under CFG |
| O5 | B2 | ram:0x848401 + 0 | RETURN | V12 | — | (true && value:v2[u_848508:4] != 0x1:4) | exact under CFG |
| O6 | B3 | ram:0x848402 + 0 | INT_LESS | V13, V14 | V4 | (true && value:v2[u_848508:4] == 0x1:4) | exact under CFG |
| O7 | B3 | ram:0x848402 + 1 | CBRANCH | V15, V4 | — | (true && value:v2[u_848508:4] == 0x1:4) | exact under CFG |
| O8 | B4 | ram:0x848403 + 0 | RETURN | V12 | — | ((true && value:v2[u_848508:4] == 0x1:4) && register:16:4 >=u 0x7:4) | exact under CFG |
| O9 | B5 | ram:0x848404 + 0 | INT_ADD | V7, V16 | V5 | ((true && value:v2[u_848508:4] == 0x1:4) && register:16:4 <u 0x7:4) | exact under CFG |
| O10 | B5 | ram:0x848404 + 1 | STORE | V9, V5, V13 | — | ((true && value:v2[u_848508:4] == 0x1:4) && register:16:4 <u 0x7:4) | exact under CFG |
| O11 | B5 | ram:0x848404 + 2 | INT_ADD | V13, V17 | V6 | ((true && value:v2[u_848508:4] == 0x1:4) && register:16:4 <u 0x7:4) | exact under CFG |
| O12 | B5 | ram:0x848404 + 3 | CALL | V18 | — | ((true && value:v2[u_848508:4] == 0x1:4) && register:16:4 <u 0x7:4) | exact under CFG |
| O13 | B6 | ram:0x848405 + 0 | RETURN | V12 | — | ((true && value:v2[u_848508:4] == 0x1:4) && register:16:4 <u 0x7:4) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_848500:8 | O1 | — |  | yes |
| V2 | SSA output | u_848508:4 | O2 | — |  | yes |
| V3 | SSA output | u_848510:1 | O3 | — |  | yes |
| V4 | SSA output | u_848518:1 | O6 | — |  | yes |
| V5 | SSA output | u_848520:8 | O9 | — |  | yes |
| V6 | SSA output | register:0x10:4 | O11 | — |  | yes |
| V7 | local entry | RCX | — | — |  | yes |
| V8 | constant | 0x8:8 | — | 0x8 |  | yes |
| V9 | constant | 0x1:8 | — | 0x1 |  | yes |
| V10 | constant | 0x1:4 | — | 0x1 |  | yes |
| V11 | constant | 0x848402:8 | — | 0x848402 |  | yes |
| V12 | constant | 0x0:4 | — | 0x0 |  | yes |
| V13 | local entry | register:0x10:4 | — | — |  | yes |
| V14 | constant | 0x7:4 | — | 0x7 |  | yes |
| V15 | constant | 0x848404:8 | — | 0x848404 |  | yes |
| V16 | constant | 0x14:8 | — | 0x14 |  | yes |
| V17 | constant | 0x2:4 | — | 0x2 |  | yes |
| V18 | constant | 0x848200:8 | — | 0x848200 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V7 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_848500:8 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_EQUAL input[0] | V2 | u_848508:4 |
| RCX (register offset 0x8, 8 bytes) | O4 CBRANCH input[1] | V3 | u_848510:1 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O6 INT_LESS input[0] | V13 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O7 CBRANCH input[1] | V4 | u_848518:1 |
| RCX (register offset 0x8, 8 bytes) | O9 INT_ADD input[0] | V7 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O10 STORE input[1] | V5 | u_848520:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O10 STORE input[2] | V13 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O11 INT_ADD input[0] | V13 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | may read | Exact range and 4 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| range_weak_affine_caller@ram:8684544/g:4/call:8684548:3 | 0 | O12 | V18 | 0x848200 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |
| M2 | O10 | STORE | V5 | V13 | 4 | M1 | no |

## Function range_wrapping_affine_caller

Entry: ram:0x848500; local graph revision: 5; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void wrapping_range_caller(RangeRecord *p, unsigned int selector) {
    if (p->tag == 1 && selector > 0xfffffffdu) {
        p->range_value_14 = selector;
        range_relay(p, selector + 1);
    }
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x848500 | 0 | INT_ADD | u_848600:8 | RCX, 0x8:8 |
| ram:0x848500 | 1 | LOAD | u_848608:4 | 0x1:8, u_848600:8 |
| ram:0x848500 | 2 | INT_EQUAL | u_848610:1 | u_848608:4, 0x1:4 |
| ram:0x848500 | 3 | CBRANCH | — | 0x848502:8, u_848610:1 |
| ram:0x848501 | 0 | RETURN | — | 0x0:4 |
| ram:0x848502 | 0 | INT_LESS | u_848618:1 | 0xfffffffd:4, register:0x10:4 |
| ram:0x848502 | 1 | CBRANCH | — | 0x848504:8, u_848618:1 |
| ram:0x848503 | 0 | RETURN | — | 0x0:4 |
| ram:0x848504 | 0 | INT_ADD | u_848620:8 | RCX, 0x14:8 |
| ram:0x848504 | 1 | STORE | — | 0x1:8, u_848620:8, register:0x10:4 |
| ram:0x848504 | 2 | INT_ADD | register:0x10:4 | register:0x10:4, 0x1:4 |
| ram:0x848504 | 3 | CALL | — | 0x848200:8 |
| ram:0x848505 | 0 | RETURN | — | 0x0:4 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F4_ENTRY([function entry])
F4_B1["B1\nram:0x848500 … ram:0x848500\nops=4"]
F4_B2["B2\nram:0x848501 … ram:0x848501\nops=1"]
F4_B3["B3\nram:0x848502 … ram:0x848502\nops=2"]
F4_B4["B4\nram:0x848503 … ram:0x848503\nops=1"]
F4_B5["B5\nram:0x848504 … ram:0x848504\nops=4"]
F4_B6["B6\nram:0x848505 … ram:0x848505\nops=1"]
F4_ENTRY -->|entry e1| F4_B1
F4_B1 -->|e2 taken / in-slot 0| F4_B3
F4_B1 -->|e3 fallthrough / in-slot 0| F4_B2
F4_B3 -->|e4 taken / in-slot 0| F4_B5
F4_B3 -->|e5 fallthrough / in-slot 0| F4_B4
F4_B5 -->|e6 unconditional / in-slot 0| F4_B6
class F4_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | value:v2[u_848608:4] == 0x1:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v2[u_848608:4] != 0x1:4 | no |
| e4 | B3 | 0 | B5 | 0 | taken | 0xfffffffd:4 <u register:16:4 | no |
| e5 | B3 | 1 | B4 | 0 | fallthrough | 0xfffffffd:4 >=u register:16:4 | no |
| e6 | B5 | 0 | B6 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F4_V6["V6 SSA output\nregister:0x10:4"]
F4_V7["V7 local entry\nRCX"]
class F4_V7 entryPoint;
F4_V8["V8 constant\n0x8:8\n0x8"]
class F4_V8 constantValue;
F4_V9["V9 constant\n0x1:8\n0x1"]
class F4_V9 constantValue;
F4_V10["V10 constant\n0x1:4\n0x1"]
class F4_V10 constantValue;
F4_V11["V11 constant\n0x848502:8\n0x848502"]
class F4_V11 constantValue;
F4_V12["V12 constant\n0x0:4\n0x0"]
class F4_V12 constantValue;
F4_V13["V13 constant\n0xfffffffd:4\n0xfffffffd"]
class F4_V13 constantValue;
F4_V14["V14 local entry\nregister:0x10:4"]
class F4_V14 entryPoint;
F4_V15["V15 constant\n0x848504:8\n0x848504"]
class F4_V15 constantValue;
F4_V16["V16 constant\n0x14:8\n0x14"]
class F4_V16 constantValue;
F4_V17["V17 constant\n0x848200:8\n0x848200"]
class F4_V17 constantValue;
F4_O1["O1 INT_ADD\nB1"]
F4_O2["O2 LOAD\nB1"]
class F4_O2 loadStoreOperation;
F4_O3["O3 INT_EQUAL\nB1"]
F4_O4["O4 CBRANCH\nB1"]
F4_O5["O5 RETURN\nB2"]
F4_O6["O6 INT_LESS\nB3"]
F4_O7["O7 CBRANCH\nB3"]
F4_O8["O8 RETURN\nB4"]
F4_O9["O9 INT_ADD\nB5"]
F4_O10["O10 STORE\nB5"]
class F4_O10 loadStoreOperation;
F4_O11["O11 INT_ADD\nB5"]
F4_O12["O12 CALL\nB5"]
F4_O13["O13 RETURN\nB6"]
F4_V7 -->|input 0| F4_O1
F4_V8 -->|input 1| F4_O1
F4_V9 -->|input 0| F4_O2
F4_O1 -->|writes u_848600:8 / input 1| F4_O2
F4_O2 -->|writes u_848608:4 / input 0| F4_O3
F4_V10 -->|input 1| F4_O3
F4_V11 -->|input 0| F4_O4
F4_O3 -->|writes u_848610:1 / input 1| F4_O4
F4_V12 -->|input 0| F4_O5
F4_V13 -->|input 0| F4_O6
F4_V14 -->|input 1| F4_O6
F4_V15 -->|input 0| F4_O7
F4_O6 -->|writes u_848618:1 / input 1| F4_O7
F4_V12 -->|input 0| F4_O8
F4_V7 -->|input 0| F4_O9
F4_V16 -->|input 1| F4_O9
F4_V9 -->|input 0| F4_O10
F4_O9 -->|writes u_848620:8 / input 1| F4_O10
F4_V14 -->|input 2| F4_O10
F4_V14 -->|input 0| F4_O11
F4_V10 -->|input 1| F4_O11
F4_O11 -->|writes register:0x10:4| F4_V6
F4_V17 -->|input 0| F4_O12
F4_V12 -->|input 0| F4_O13
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x848500 + 0 | INT_ADD | V7, V8 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x848500 + 1 | LOAD | V9, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x848500 + 2 | INT_EQUAL | V2, V10 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x848500 + 3 | CBRANCH | V11, V3 | — | true | exact under CFG |
| O5 | B2 | ram:0x848501 + 0 | RETURN | V12 | — | (true && value:v2[u_848608:4] != 0x1:4) | exact under CFG |
| O6 | B3 | ram:0x848502 + 0 | INT_LESS | V13, V14 | V4 | (true && value:v2[u_848608:4] == 0x1:4) | exact under CFG |
| O7 | B3 | ram:0x848502 + 1 | CBRANCH | V15, V4 | — | (true && value:v2[u_848608:4] == 0x1:4) | exact under CFG |
| O8 | B4 | ram:0x848503 + 0 | RETURN | V12 | — | ((true && value:v2[u_848608:4] == 0x1:4) && 0xfffffffd:4 >=u register:16:4) | exact under CFG |
| O9 | B5 | ram:0x848504 + 0 | INT_ADD | V7, V16 | V5 | ((true && value:v2[u_848608:4] == 0x1:4) && 0xfffffffd:4 <u register:16:4) | exact under CFG |
| O10 | B5 | ram:0x848504 + 1 | STORE | V9, V5, V14 | — | ((true && value:v2[u_848608:4] == 0x1:4) && 0xfffffffd:4 <u register:16:4) | exact under CFG |
| O11 | B5 | ram:0x848504 + 2 | INT_ADD | V14, V10 | V6 | ((true && value:v2[u_848608:4] == 0x1:4) && 0xfffffffd:4 <u register:16:4) | exact under CFG |
| O12 | B5 | ram:0x848504 + 3 | CALL | V17 | — | ((true && value:v2[u_848608:4] == 0x1:4) && 0xfffffffd:4 <u register:16:4) | exact under CFG |
| O13 | B6 | ram:0x848505 + 0 | RETURN | V12 | — | ((true && value:v2[u_848608:4] == 0x1:4) && 0xfffffffd:4 <u register:16:4) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_848600:8 | O1 | — |  | yes |
| V2 | SSA output | u_848608:4 | O2 | — |  | yes |
| V3 | SSA output | u_848610:1 | O3 | — |  | yes |
| V4 | SSA output | u_848618:1 | O6 | — |  | yes |
| V5 | SSA output | u_848620:8 | O9 | — |  | yes |
| V6 | SSA output | register:0x10:4 | O11 | — |  | yes |
| V7 | local entry | RCX | — | — |  | yes |
| V8 | constant | 0x8:8 | — | 0x8 |  | yes |
| V9 | constant | 0x1:8 | — | 0x1 |  | yes |
| V10 | constant | 0x1:4 | — | 0x1 |  | yes |
| V11 | constant | 0x848502:8 | — | 0x848502 |  | yes |
| V12 | constant | 0x0:4 | — | 0x0 |  | yes |
| V13 | constant | 0xfffffffd:4 | — | 0xfffffffd |  | yes |
| V14 | local entry | register:0x10:4 | — | — |  | yes |
| V15 | constant | 0x848504:8 | — | 0x848504 |  | yes |
| V16 | constant | 0x14:8 | — | 0x14 |  | yes |
| V17 | constant | 0x848200:8 | — | 0x848200 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V7 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_848600:8 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_EQUAL input[0] | V2 | u_848608:4 |
| RCX (register offset 0x8, 8 bytes) | O4 CBRANCH input[1] | V3 | u_848610:1 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O6 INT_LESS input[1] | V14 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O7 CBRANCH input[1] | V4 | u_848618:1 |
| RCX (register offset 0x8, 8 bytes) | O9 INT_ADD input[0] | V7 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O10 STORE input[1] | V5 | u_848620:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O10 STORE input[2] | V14 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O11 INT_ADD input[0] | V14 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | may read | Exact range and 4 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| range_wrapping_affine_caller@ram:8684800/g:5/call:8684804:3 | 0 | O12 | V17 | 0x848200 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |
| M2 | O10 | STORE | V5 | V14 | 4 | M1 | no |

## Function range_stronger_affine_caller

Entry: ram:0x848600; local graph revision: 6; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void range_stronger_affine_caller(RangeRecord *p, unsigned int selector) {
    if (p->tag == 1 && selector <= 4) {
        p->range_value_14 = selector;
        range_relay(p, selector + 1);
    }
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x848600 | 0 | INT_ADD | u_848700:8 | RCX, 0x8:8 |
| ram:0x848600 | 1 | LOAD | u_848708:4 | 0x1:8, u_848700:8 |
| ram:0x848600 | 2 | INT_EQUAL | u_848710:1 | u_848708:4, 0x1:4 |
| ram:0x848600 | 3 | CBRANCH | — | 0x848602:8, u_848710:1 |
| ram:0x848601 | 0 | RETURN | — | 0x0:4 |
| ram:0x848602 | 0 | INT_LESSEQUAL | u_848718:1 | register:0x10:4, 0x4:4 |
| ram:0x848602 | 1 | CBRANCH | — | 0x848604:8, u_848718:1 |
| ram:0x848603 | 0 | RETURN | — | 0x0:4 |
| ram:0x848604 | 0 | INT_ADD | u_848720:8 | RCX, 0x14:8 |
| ram:0x848604 | 1 | STORE | — | 0x1:8, u_848720:8, register:0x10:4 |
| ram:0x848604 | 2 | INT_ADD | register:0x10:4 | register:0x10:4, 0x1:4 |
| ram:0x848604 | 3 | CALL | — | 0x848200:8 |
| ram:0x848605 | 0 | RETURN | — | 0x0:4 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F5_ENTRY([function entry])
F5_B1["B1\nram:0x848600 … ram:0x848600\nops=4"]
F5_B2["B2\nram:0x848601 … ram:0x848601\nops=1"]
F5_B3["B3\nram:0x848602 … ram:0x848602\nops=2"]
F5_B4["B4\nram:0x848603 … ram:0x848603\nops=1"]
F5_B5["B5\nram:0x848604 … ram:0x848604\nops=4"]
F5_B6["B6\nram:0x848605 … ram:0x848605\nops=1"]
F5_ENTRY -->|entry e1| F5_B1
F5_B1 -->|e2 taken / in-slot 0| F5_B3
F5_B1 -->|e3 fallthrough / in-slot 0| F5_B2
F5_B3 -->|e4 taken / in-slot 0| F5_B5
F5_B3 -->|e5 fallthrough / in-slot 0| F5_B4
F5_B5 -->|e6 unconditional / in-slot 0| F5_B6
class F5_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | value:v2[u_848708:4] == 0x1:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v2[u_848708:4] != 0x1:4 | no |
| e4 | B3 | 0 | B5 | 0 | taken | register:16:4 <=u 0x4:4 | no |
| e5 | B3 | 1 | B4 | 0 | fallthrough | register:16:4 >u 0x4:4 | no |
| e6 | B5 | 0 | B6 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F5_V6["V6 SSA output\nregister:0x10:4"]
F5_V7["V7 local entry\nRCX"]
class F5_V7 entryPoint;
F5_V8["V8 constant\n0x8:8\n0x8"]
class F5_V8 constantValue;
F5_V9["V9 constant\n0x1:8\n0x1"]
class F5_V9 constantValue;
F5_V10["V10 constant\n0x1:4\n0x1"]
class F5_V10 constantValue;
F5_V11["V11 constant\n0x848602:8\n0x848602"]
class F5_V11 constantValue;
F5_V12["V12 constant\n0x0:4\n0x0"]
class F5_V12 constantValue;
F5_V13["V13 local entry\nregister:0x10:4"]
class F5_V13 entryPoint;
F5_V14["V14 constant\n0x4:4\n0x4"]
class F5_V14 constantValue;
F5_V15["V15 constant\n0x848604:8\n0x848604"]
class F5_V15 constantValue;
F5_V16["V16 constant\n0x14:8\n0x14"]
class F5_V16 constantValue;
F5_V17["V17 constant\n0x848200:8\n0x848200"]
class F5_V17 constantValue;
F5_O1["O1 INT_ADD\nB1"]
F5_O2["O2 LOAD\nB1"]
class F5_O2 loadStoreOperation;
F5_O3["O3 INT_EQUAL\nB1"]
F5_O4["O4 CBRANCH\nB1"]
F5_O5["O5 RETURN\nB2"]
F5_O6["O6 INT_LESSEQUAL\nB3"]
F5_O7["O7 CBRANCH\nB3"]
F5_O8["O8 RETURN\nB4"]
F5_O9["O9 INT_ADD\nB5"]
F5_O10["O10 STORE\nB5"]
class F5_O10 loadStoreOperation;
F5_O11["O11 INT_ADD\nB5"]
F5_O12["O12 CALL\nB5"]
F5_O13["O13 RETURN\nB6"]
F5_V7 -->|input 0| F5_O1
F5_V8 -->|input 1| F5_O1
F5_V9 -->|input 0| F5_O2
F5_O1 -->|writes u_848700:8 / input 1| F5_O2
F5_O2 -->|writes u_848708:4 / input 0| F5_O3
F5_V10 -->|input 1| F5_O3
F5_V11 -->|input 0| F5_O4
F5_O3 -->|writes u_848710:1 / input 1| F5_O4
F5_V12 -->|input 0| F5_O5
F5_V13 -->|input 0| F5_O6
F5_V14 -->|input 1| F5_O6
F5_V15 -->|input 0| F5_O7
F5_O6 -->|writes u_848718:1 / input 1| F5_O7
F5_V12 -->|input 0| F5_O8
F5_V7 -->|input 0| F5_O9
F5_V16 -->|input 1| F5_O9
F5_V9 -->|input 0| F5_O10
F5_O9 -->|writes u_848720:8 / input 1| F5_O10
F5_V13 -->|input 2| F5_O10
F5_V13 -->|input 0| F5_O11
F5_V10 -->|input 1| F5_O11
F5_O11 -->|writes register:0x10:4| F5_V6
F5_V17 -->|input 0| F5_O12
F5_V12 -->|input 0| F5_O13
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x848600 + 0 | INT_ADD | V7, V8 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x848600 + 1 | LOAD | V9, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x848600 + 2 | INT_EQUAL | V2, V10 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x848600 + 3 | CBRANCH | V11, V3 | — | true | exact under CFG |
| O5 | B2 | ram:0x848601 + 0 | RETURN | V12 | — | (true && value:v2[u_848708:4] != 0x1:4) | exact under CFG |
| O6 | B3 | ram:0x848602 + 0 | INT_LESSEQUAL | V13, V14 | V4 | (true && value:v2[u_848708:4] == 0x1:4) | exact under CFG |
| O7 | B3 | ram:0x848602 + 1 | CBRANCH | V15, V4 | — | (true && value:v2[u_848708:4] == 0x1:4) | exact under CFG |
| O8 | B4 | ram:0x848603 + 0 | RETURN | V12 | — | ((true && value:v2[u_848708:4] == 0x1:4) && register:16:4 >u 0x4:4) | exact under CFG |
| O9 | B5 | ram:0x848604 + 0 | INT_ADD | V7, V16 | V5 | ((true && value:v2[u_848708:4] == 0x1:4) && register:16:4 <=u 0x4:4) | exact under CFG |
| O10 | B5 | ram:0x848604 + 1 | STORE | V9, V5, V13 | — | ((true && value:v2[u_848708:4] == 0x1:4) && register:16:4 <=u 0x4:4) | exact under CFG |
| O11 | B5 | ram:0x848604 + 2 | INT_ADD | V13, V10 | V6 | ((true && value:v2[u_848708:4] == 0x1:4) && register:16:4 <=u 0x4:4) | exact under CFG |
| O12 | B5 | ram:0x848604 + 3 | CALL | V17 | — | ((true && value:v2[u_848708:4] == 0x1:4) && register:16:4 <=u 0x4:4) | exact under CFG |
| O13 | B6 | ram:0x848605 + 0 | RETURN | V12 | — | ((true && value:v2[u_848708:4] == 0x1:4) && register:16:4 <=u 0x4:4) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_848700:8 | O1 | — |  | yes |
| V2 | SSA output | u_848708:4 | O2 | — |  | yes |
| V3 | SSA output | u_848710:1 | O3 | — |  | yes |
| V4 | SSA output | u_848718:1 | O6 | — |  | yes |
| V5 | SSA output | u_848720:8 | O9 | — |  | yes |
| V6 | SSA output | register:0x10:4 | O11 | — |  | yes |
| V7 | local entry | RCX | — | — |  | yes |
| V8 | constant | 0x8:8 | — | 0x8 |  | yes |
| V9 | constant | 0x1:8 | — | 0x1 |  | yes |
| V10 | constant | 0x1:4 | — | 0x1 |  | yes |
| V11 | constant | 0x848602:8 | — | 0x848602 |  | yes |
| V12 | constant | 0x0:4 | — | 0x0 |  | yes |
| V13 | local entry | register:0x10:4 | — | — |  | yes |
| V14 | constant | 0x4:4 | — | 0x4 |  | yes |
| V15 | constant | 0x848604:8 | — | 0x848604 |  | yes |
| V16 | constant | 0x14:8 | — | 0x14 |  | yes |
| V17 | constant | 0x848200:8 | — | 0x848200 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V7 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_848700:8 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_EQUAL input[0] | V2 | u_848708:4 |
| RCX (register offset 0x8, 8 bytes) | O4 CBRANCH input[1] | V3 | u_848710:1 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O6 INT_LESSEQUAL input[0] | V13 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O7 CBRANCH input[1] | V4 | u_848718:1 |
| RCX (register offset 0x8, 8 bytes) | O9 INT_ADD input[0] | V7 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O10 STORE input[1] | V5 | u_848720:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O10 STORE input[2] | V13 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O11 INT_ADD input[0] | V13 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | may read | Exact range and 4 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| range_stronger_affine_caller@ram:8685056/g:6/call:8685060:3 | 0 | O12 | V17 | 0x848200 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |
| M2 | O10 | STORE | V5 | V13 | 4 | M1 | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: range_guard_reader / V13 local entry / register:0x10:4

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **23**; nodes: **18**; edges: **17**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V6(["range_bounded_affine_caller / V6 SSA output<br/>register:0x10:4<br/>def O11"])
F2_V10(["range_bounded_affine_caller / V10 constant<br/>0x1:4<br/>0x1"])
class F2_V10 constantValue;
F2_V13(["range_bounded_affine_caller / V13 local entry<br/>register:0x10:4"])
class F2_V13 entryPoint;
F2_O11["range_bounded_affine_caller / O11 INT_ADD<br/>ram:0x848304<br/>writes register:0x10:4<br/>inputs register:0x10:4, 0x1:4"]
F0_V13(("range_guard_reader / V13 local entry<br/>register:0x10:4<br/>[TRAVERSAL ORIGIN]"))
class F0_V13 entryPointOrigin;
F1_O1["range_guard_relay / O1 CALL<br/>ram:0x848200<br/>inputs 0x848100:8"]
F5_V6(["range_stronger_affine_caller / V6 SSA output<br/>register:0x10:4<br/>def O11"])
F5_V10(["range_stronger_affine_caller / V10 constant<br/>0x1:4<br/>0x1"])
class F5_V10 constantValue;
F5_V13(["range_stronger_affine_caller / V13 local entry<br/>register:0x10:4"])
class F5_V13 entryPoint;
F5_O11["range_stronger_affine_caller / O11 INT_ADD<br/>ram:0x848604<br/>writes register:0x10:4<br/>inputs register:0x10:4, 0x1:4"]
F3_V6(["range_weak_affine_caller / V6 SSA output<br/>register:0x10:4<br/>def O11"])
F3_V13(["range_weak_affine_caller / V13 local entry<br/>register:0x10:4"])
class F3_V13 entryPoint;
F3_V17(["range_weak_affine_caller / V17 constant<br/>0x2:4<br/>0x2"])
class F3_V17 constantValue;
F3_O11["range_weak_affine_caller / O11 INT_ADD<br/>ram:0x848404<br/>writes register:0x10:4<br/>inputs register:0x10:4, 0x2:4"]
F4_V6(["range_wrapping_affine_caller / V6 SSA output<br/>register:0x10:4<br/>def O11"])
F4_V10(["range_wrapping_affine_caller / V10 constant<br/>0x1:4<br/>0x1"])
class F4_V10 constantValue;
F4_V14(["range_wrapping_affine_caller / V14 local entry<br/>register:0x10:4"])
class F4_V14 entryPoint;
F4_O11["range_wrapping_affine_caller / O11 INT_ADD<br/>ram:0x848504<br/>writes register:0x10:4<br/>inputs register:0x10:4, 0x1:4"]
F1_O1 -.->|call input / may / &#40;&#40;true &amp;&amp; value:v2&#91;u_848408:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;u 0x6:4&#41;| F2_V6
F2_O11 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848408:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;u 0x6:4&#41;| F2_V10
F2_O11 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848408:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;u 0x6:4&#41;| F2_V13
F2_V6 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848408:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;u 0x6:4&#41;| F2_O11
F0_V13 -.->|call input / may| F1_O1
F1_O1 -.->|call input / may / &#40;&#40;true &amp;&amp; value:v2&#91;u_848708:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;=u 0x4:4&#41;| F5_V6
F5_O11 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848708:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;=u 0x4:4&#41;| F5_V10
F5_O11 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848708:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;=u 0x4:4&#41;| F5_V13
F5_V6 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848708:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;=u 0x4:4&#41;| F5_O11
F1_O1 -.->|call input / may / &#40;&#40;true &amp;&amp; value:v2&#91;u_848508:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;u 0x7:4&#41;| F3_V6
F3_O11 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848508:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;u 0x7:4&#41;| F3_V13
F3_O11 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848508:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;u 0x7:4&#41;| F3_V17
F3_V6 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848508:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;u 0x7:4&#41;| F3_O11
F1_O1 -.->|call input / may / &#40;&#40;true &amp;&amp; value:v2&#91;u_848608:4&#93; == 0x1:4&#41; &amp;&amp; 0xfffffffd:4 &lt;u register:16:4&#41;| F4_V6
F4_O11 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848608:4&#93; == 0x1:4&#41; &amp;&amp; 0xfffffffd:4 &lt;u register:16:4&#41;| F4_V10
F4_O11 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848608:4&#93; == 0x1:4&#41; &amp;&amp; 0xfffffffd:4 &lt;u register:16:4&#41;| F4_V14
F4_V6 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848608:4&#93; == 0x1:4&#41; &amp;&amp; 0xfffffffd:4 &lt;u register:16:4&#41;| F4_O11
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V13_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V13_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **4**; nodes: **4**; edges: **3**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V4(["range_guard_reader / V4 SSA output<br/>u_848218:1<br/>def O6"])
F0_V13(("range_guard_reader / V13 local entry<br/>register:0x10:4<br/>[TRAVERSAL ORIGIN]"))
class F0_V13 entryPointOrigin;
F0_O6["range_guard_reader / O6 INT_LESS<br/>ram:0x848102<br/>writes u_848218:1<br/>inputs register:0x10:4, 0x7:4"]
F0_O7["range_guard_reader / O7 CBRANCH<br/>ram:0x848102<br/>inputs 0x848104:8, u_848218:1"]
F0_V4 -->|control / must| F0_O7
F0_V13 -->|value / def-use / must| F0_O6
F0_O6 -->|value / def-use / must| F0_V4
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 2: range_bounded_affine_caller / V13 local entry / register:0x10:4

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **2**; nodes: **1**; edges: **0**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V13(("range_bounded_affine_caller / V13 local entry<br/>register:0x10:4<br/>[TRAVERSAL ORIGIN]"))
class F2_V13 entryPointOrigin;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
F2_V13_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F2_V13_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **30**; nodes: **25**; edges: **24**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V4(["range_bounded_affine_caller / V4 SSA output<br/>u_848418:1<br/>def O6"])
F2_V6(["range_bounded_affine_caller / V6 SSA output<br/>register:0x10:4<br/>def O11"])
F2_V13(("range_bounded_affine_caller / V13 local entry<br/>register:0x10:4<br/>[TRAVERSAL ORIGIN]"))
class F2_V13 entryPointOrigin;
F2_O6["range_bounded_affine_caller / O6 INT_LESS<br/>ram:0x848302<br/>writes u_848418:1<br/>inputs register:0x10:4, 0x6:4"]
F2_O7["range_bounded_affine_caller / O7 CBRANCH<br/>ram:0x848302<br/>inputs 0x848304:8, u_848418:1"]
F2_O10["range_bounded_affine_caller / O10 STORE<br/>ram:0x848304<br/>inputs 0x1:8, u_848420:8, register:0x10:4"]
class F2_O10 loadStoreOperation;
F2_O11["range_bounded_affine_caller / O11 INT_ADD<br/>ram:0x848304<br/>writes register:0x10:4<br/>inputs register:0x10:4, 0x1:4"]
F0_V1(["range_guard_reader / V1 SSA output<br/>u_848200:8<br/>def O1"])
F0_V2(["range_guard_reader / V2 SSA output<br/>u_848208:4<br/>def O2"])
F0_V3(["range_guard_reader / V3 SSA output<br/>u_848210:1<br/>def O3"])
F0_V4(["range_guard_reader / V4 SSA output<br/>u_848218:1<br/>def O6"])
F0_V5(["range_guard_reader / V5 SSA output<br/>u_848220:8<br/>def O9"])
F0_V6(["range_guard_reader / V6 SSA output<br/>u_848228:4<br/>def O10"])
F0_V7(["range_guard_reader / V7 local entry<br/>RCX"])
class F0_V7 entryPoint;
F0_V13(["range_guard_reader / V13 local entry<br/>register:0x10:4"])
class F0_V13 entryPoint;
F0_O1["range_guard_reader / O1 INT_ADD<br/>ram:0x848100<br/>writes u_848200:8<br/>inputs RCX, 0x8:8"]
F0_O2["range_guard_reader / O2 LOAD<br/>ram:0x848100<br/>writes u_848208:4<br/>inputs 0x1:8, u_848200:8"]
class F0_O2 loadStoreOperation;
F0_O3["range_guard_reader / O3 INT_EQUAL<br/>ram:0x848100<br/>writes u_848210:1<br/>inputs u_848208:4, 0x1:4"]
F0_O4["range_guard_reader / O4 CBRANCH<br/>ram:0x848100<br/>inputs 0x848102:8, u_848210:1"]
F0_O6["range_guard_reader / O6 INT_LESS<br/>ram:0x848102<br/>writes u_848218:1<br/>inputs register:0x10:4, 0x7:4"]
F0_O7["range_guard_reader / O7 CBRANCH<br/>ram:0x848102<br/>inputs 0x848104:8, u_848218:1"]
F0_O9["range_guard_reader / O9 INT_ADD<br/>ram:0x848104<br/>writes u_848220:8<br/>inputs RCX, 0x14:8"]
F0_O10["range_guard_reader / O10 LOAD<br/>ram:0x848104<br/>writes u_848228:4<br/>inputs 0x1:8, u_848220:8"]
class F0_O10 loadStoreOperation;
F0_O11["range_guard_reader / O11 RETURN<br/>ram:0x848104<br/>inputs u_848228:4"]
F1_O1["range_guard_relay / O1 CALL<br/>ram:0x848200<br/>inputs 0x848100:8"]
F2_V4 -->|control / must| F2_O7
F2_V6 -.->|call input / may / &#40;&#40;true &amp;&amp; value:v2&#91;u_848408:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;u 0x6:4&#41; / call chain range_bounded_affine_caller@ram:8684288/g:3/call:8684292:3| F1_O1
F2_V13 -->|value / def-use / must| F2_O6
F2_V13 -->|value / def-use / must| F2_O10
F2_V13 -->|value / def-use / must| F2_O11
F2_O6 -->|value / def-use / must| F2_V4
F2_O11 -->|value / def-use / must| F2_V6
F0_V1 -->|address / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848408:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;u 0x6:4&#41; / call chain range_bounded_affine_caller@ram:8684288/g:3/call:8684292:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_O2
F0_V2 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848408:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;u 0x6:4&#41; / call chain range_bounded_affine_caller@ram:8684288/g:3/call:8684292:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_O3
F0_V3 -->|control / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848408:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;u 0x6:4&#41; / call chain range_bounded_affine_caller@ram:8684288/g:3/call:8684292:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_O4
F0_V4 -->|control / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848408:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;u 0x6:4&#41; / call chain range_bounded_affine_caller@ram:8684288/g:3/call:8684292:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_O7
F0_V5 -->|address / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848408:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;u 0x6:4&#41; / call chain range_bounded_affine_caller@ram:8684288/g:3/call:8684292:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_O10
F0_V6 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848408:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;u 0x6:4&#41; / call chain range_bounded_affine_caller@ram:8684288/g:3/call:8684292:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_O11
F0_V7 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848408:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;u 0x6:4&#41; / call chain range_bounded_affine_caller@ram:8684288/g:3/call:8684292:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_O1
F0_V7 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848408:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;u 0x6:4&#41; / call chain range_bounded_affine_caller@ram:8684288/g:3/call:8684292:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_O9
F0_V13 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848408:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;u 0x6:4&#41; / call chain range_bounded_affine_caller@ram:8684288/g:3/call:8684292:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_O6
F0_O1 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848408:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;u 0x6:4&#41; / call chain range_bounded_affine_caller@ram:8684288/g:3/call:8684292:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_V1
F0_O2 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848408:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;u 0x6:4&#41; / call chain range_bounded_affine_caller@ram:8684288/g:3/call:8684292:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_V2
F0_O3 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848408:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;u 0x6:4&#41; / call chain range_bounded_affine_caller@ram:8684288/g:3/call:8684292:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_V3
F0_O6 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848408:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;u 0x6:4&#41; / call chain range_bounded_affine_caller@ram:8684288/g:3/call:8684292:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_V4
F0_O9 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848408:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;u 0x6:4&#41; / call chain range_bounded_affine_caller@ram:8684288/g:3/call:8684292:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_V5
F0_O10 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848408:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;u 0x6:4&#41; / call chain range_bounded_affine_caller@ram:8684288/g:3/call:8684292:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_V6
F1_O1 -.->|call input / may / &#40;&#40;true &amp;&amp; value:v2&#91;u_848408:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;u 0x6:4&#41; / call chain range_bounded_affine_caller@ram:8684288/g:3/call:8684292:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_V7
F1_O1 -.->|call input / may / &#40;&#40;true &amp;&amp; value:v2&#91;u_848408:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;u 0x6:4&#41; / call chain range_bounded_affine_caller@ram:8684288/g:3/call:8684292:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_V13
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 3: range_weak_affine_caller / V13 local entry / register:0x10:4

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **2**; nodes: **1**; edges: **0**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F3_V13(("range_weak_affine_caller / V13 local entry<br/>register:0x10:4<br/>[TRAVERSAL ORIGIN]"))
class F3_V13 entryPointOrigin;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
F3_V13_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F3_V13_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **30**; nodes: **25**; edges: **24**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["range_guard_reader / V1 SSA output<br/>u_848200:8<br/>def O1"])
F0_V2(["range_guard_reader / V2 SSA output<br/>u_848208:4<br/>def O2"])
F0_V3(["range_guard_reader / V3 SSA output<br/>u_848210:1<br/>def O3"])
F0_V4(["range_guard_reader / V4 SSA output<br/>u_848218:1<br/>def O6"])
F0_V5(["range_guard_reader / V5 SSA output<br/>u_848220:8<br/>def O9"])
F0_V6(["range_guard_reader / V6 SSA output<br/>u_848228:4<br/>def O10"])
F0_V7(["range_guard_reader / V7 local entry<br/>RCX"])
class F0_V7 entryPoint;
F0_V13(["range_guard_reader / V13 local entry<br/>register:0x10:4"])
class F0_V13 entryPoint;
F0_O1["range_guard_reader / O1 INT_ADD<br/>ram:0x848100<br/>writes u_848200:8<br/>inputs RCX, 0x8:8"]
F0_O2["range_guard_reader / O2 LOAD<br/>ram:0x848100<br/>writes u_848208:4<br/>inputs 0x1:8, u_848200:8"]
class F0_O2 loadStoreOperation;
F0_O3["range_guard_reader / O3 INT_EQUAL<br/>ram:0x848100<br/>writes u_848210:1<br/>inputs u_848208:4, 0x1:4"]
F0_O4["range_guard_reader / O4 CBRANCH<br/>ram:0x848100<br/>inputs 0x848102:8, u_848210:1"]
F0_O6["range_guard_reader / O6 INT_LESS<br/>ram:0x848102<br/>writes u_848218:1<br/>inputs register:0x10:4, 0x7:4"]
F0_O7["range_guard_reader / O7 CBRANCH<br/>ram:0x848102<br/>inputs 0x848104:8, u_848218:1"]
F0_O9["range_guard_reader / O9 INT_ADD<br/>ram:0x848104<br/>writes u_848220:8<br/>inputs RCX, 0x14:8"]
F0_O10["range_guard_reader / O10 LOAD<br/>ram:0x848104<br/>writes u_848228:4<br/>inputs 0x1:8, u_848220:8"]
class F0_O10 loadStoreOperation;
F0_O11["range_guard_reader / O11 RETURN<br/>ram:0x848104<br/>inputs u_848228:4"]
F1_O1["range_guard_relay / O1 CALL<br/>ram:0x848200<br/>inputs 0x848100:8"]
F3_V4(["range_weak_affine_caller / V4 SSA output<br/>u_848518:1<br/>def O6"])
F3_V6(["range_weak_affine_caller / V6 SSA output<br/>register:0x10:4<br/>def O11"])
F3_V13(("range_weak_affine_caller / V13 local entry<br/>register:0x10:4<br/>[TRAVERSAL ORIGIN]"))
class F3_V13 entryPointOrigin;
F3_O6["range_weak_affine_caller / O6 INT_LESS<br/>ram:0x848402<br/>writes u_848518:1<br/>inputs register:0x10:4, 0x7:4"]
F3_O7["range_weak_affine_caller / O7 CBRANCH<br/>ram:0x848402<br/>inputs 0x848404:8, u_848518:1"]
F3_O10["range_weak_affine_caller / O10 STORE<br/>ram:0x848404<br/>inputs 0x1:8, u_848520:8, register:0x10:4"]
class F3_O10 loadStoreOperation;
F3_O11["range_weak_affine_caller / O11 INT_ADD<br/>ram:0x848404<br/>writes register:0x10:4<br/>inputs register:0x10:4, 0x2:4"]
F0_V1 -->|address / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848508:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;u 0x7:4&#41; / call chain range_weak_affine_caller@ram:8684544/g:4/call:8684548:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_O2
F0_V2 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848508:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;u 0x7:4&#41; / call chain range_weak_affine_caller@ram:8684544/g:4/call:8684548:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_O3
F0_V3 -->|control / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848508:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;u 0x7:4&#41; / call chain range_weak_affine_caller@ram:8684544/g:4/call:8684548:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_O4
F0_V4 -->|control / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848508:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;u 0x7:4&#41; / call chain range_weak_affine_caller@ram:8684544/g:4/call:8684548:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_O7
F0_V5 -->|address / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848508:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;u 0x7:4&#41; / call chain range_weak_affine_caller@ram:8684544/g:4/call:8684548:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_O10
F0_V6 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848508:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;u 0x7:4&#41; / call chain range_weak_affine_caller@ram:8684544/g:4/call:8684548:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_O11
F0_V7 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848508:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;u 0x7:4&#41; / call chain range_weak_affine_caller@ram:8684544/g:4/call:8684548:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_O1
F0_V7 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848508:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;u 0x7:4&#41; / call chain range_weak_affine_caller@ram:8684544/g:4/call:8684548:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_O9
F0_V13 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848508:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;u 0x7:4&#41; / call chain range_weak_affine_caller@ram:8684544/g:4/call:8684548:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_O6
F0_O1 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848508:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;u 0x7:4&#41; / call chain range_weak_affine_caller@ram:8684544/g:4/call:8684548:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_V1
F0_O2 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848508:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;u 0x7:4&#41; / call chain range_weak_affine_caller@ram:8684544/g:4/call:8684548:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_V2
F0_O3 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848508:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;u 0x7:4&#41; / call chain range_weak_affine_caller@ram:8684544/g:4/call:8684548:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_V3
F0_O6 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848508:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;u 0x7:4&#41; / call chain range_weak_affine_caller@ram:8684544/g:4/call:8684548:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_V4
F0_O9 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848508:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;u 0x7:4&#41; / call chain range_weak_affine_caller@ram:8684544/g:4/call:8684548:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_V5
F0_O10 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848508:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;u 0x7:4&#41; / call chain range_weak_affine_caller@ram:8684544/g:4/call:8684548:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_V6
F1_O1 -.->|call input / may / &#40;&#40;true &amp;&amp; value:v2&#91;u_848508:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;u 0x7:4&#41; / call chain range_weak_affine_caller@ram:8684544/g:4/call:8684548:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_V7
F1_O1 -.->|call input / may / &#40;&#40;true &amp;&amp; value:v2&#91;u_848508:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;u 0x7:4&#41; / call chain range_weak_affine_caller@ram:8684544/g:4/call:8684548:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_V13
F3_V4 -->|control / must| F3_O7
F3_V6 -.->|call input / may / &#40;&#40;true &amp;&amp; value:v2&#91;u_848508:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;u 0x7:4&#41; / call chain range_weak_affine_caller@ram:8684544/g:4/call:8684548:3| F1_O1
F3_V13 -->|value / def-use / must| F3_O6
F3_V13 -->|value / def-use / must| F3_O10
F3_V13 -->|value / def-use / must| F3_O11
F3_O6 -->|value / def-use / must| F3_V4
F3_O11 -->|value / def-use / must| F3_V6
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 4: range_wrapping_affine_caller / V14 local entry / register:0x10:4

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **2**; nodes: **1**; edges: **0**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F4_V14(("range_wrapping_affine_caller / V14 local entry<br/>register:0x10:4<br/>[TRAVERSAL ORIGIN]"))
class F4_V14 entryPointOrigin;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
F4_V14_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F4_V14_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **30**; nodes: **25**; edges: **24**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["range_guard_reader / V1 SSA output<br/>u_848200:8<br/>def O1"])
F0_V2(["range_guard_reader / V2 SSA output<br/>u_848208:4<br/>def O2"])
F0_V3(["range_guard_reader / V3 SSA output<br/>u_848210:1<br/>def O3"])
F0_V4(["range_guard_reader / V4 SSA output<br/>u_848218:1<br/>def O6"])
F0_V5(["range_guard_reader / V5 SSA output<br/>u_848220:8<br/>def O9"])
F0_V6(["range_guard_reader / V6 SSA output<br/>u_848228:4<br/>def O10"])
F0_V7(["range_guard_reader / V7 local entry<br/>RCX"])
class F0_V7 entryPoint;
F0_V13(["range_guard_reader / V13 local entry<br/>register:0x10:4"])
class F0_V13 entryPoint;
F0_O1["range_guard_reader / O1 INT_ADD<br/>ram:0x848100<br/>writes u_848200:8<br/>inputs RCX, 0x8:8"]
F0_O2["range_guard_reader / O2 LOAD<br/>ram:0x848100<br/>writes u_848208:4<br/>inputs 0x1:8, u_848200:8"]
class F0_O2 loadStoreOperation;
F0_O3["range_guard_reader / O3 INT_EQUAL<br/>ram:0x848100<br/>writes u_848210:1<br/>inputs u_848208:4, 0x1:4"]
F0_O4["range_guard_reader / O4 CBRANCH<br/>ram:0x848100<br/>inputs 0x848102:8, u_848210:1"]
F0_O6["range_guard_reader / O6 INT_LESS<br/>ram:0x848102<br/>writes u_848218:1<br/>inputs register:0x10:4, 0x7:4"]
F0_O7["range_guard_reader / O7 CBRANCH<br/>ram:0x848102<br/>inputs 0x848104:8, u_848218:1"]
F0_O9["range_guard_reader / O9 INT_ADD<br/>ram:0x848104<br/>writes u_848220:8<br/>inputs RCX, 0x14:8"]
F0_O10["range_guard_reader / O10 LOAD<br/>ram:0x848104<br/>writes u_848228:4<br/>inputs 0x1:8, u_848220:8"]
class F0_O10 loadStoreOperation;
F0_O11["range_guard_reader / O11 RETURN<br/>ram:0x848104<br/>inputs u_848228:4"]
F1_O1["range_guard_relay / O1 CALL<br/>ram:0x848200<br/>inputs 0x848100:8"]
F4_V4(["range_wrapping_affine_caller / V4 SSA output<br/>u_848618:1<br/>def O6"])
F4_V6(["range_wrapping_affine_caller / V6 SSA output<br/>register:0x10:4<br/>def O11"])
F4_V14(("range_wrapping_affine_caller / V14 local entry<br/>register:0x10:4<br/>[TRAVERSAL ORIGIN]"))
class F4_V14 entryPointOrigin;
F4_O6["range_wrapping_affine_caller / O6 INT_LESS<br/>ram:0x848502<br/>writes u_848618:1<br/>inputs 0xfffffffd:4, register:0x10:4"]
F4_O7["range_wrapping_affine_caller / O7 CBRANCH<br/>ram:0x848502<br/>inputs 0x848504:8, u_848618:1"]
F4_O10["range_wrapping_affine_caller / O10 STORE<br/>ram:0x848504<br/>inputs 0x1:8, u_848620:8, register:0x10:4"]
class F4_O10 loadStoreOperation;
F4_O11["range_wrapping_affine_caller / O11 INT_ADD<br/>ram:0x848504<br/>writes register:0x10:4<br/>inputs register:0x10:4, 0x1:4"]
F0_V1 -->|address / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848608:4&#93; == 0x1:4&#41; &amp;&amp; 0xfffffffd:4 &lt;u register:16:4&#41; / call chain range_wrapping_affine_caller@ram:8684800/g:5/call:8684804:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_O2
F0_V2 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848608:4&#93; == 0x1:4&#41; &amp;&amp; 0xfffffffd:4 &lt;u register:16:4&#41; / call chain range_wrapping_affine_caller@ram:8684800/g:5/call:8684804:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_O3
F0_V3 -->|control / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848608:4&#93; == 0x1:4&#41; &amp;&amp; 0xfffffffd:4 &lt;u register:16:4&#41; / call chain range_wrapping_affine_caller@ram:8684800/g:5/call:8684804:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_O4
F0_V4 -->|control / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848608:4&#93; == 0x1:4&#41; &amp;&amp; 0xfffffffd:4 &lt;u register:16:4&#41; / call chain range_wrapping_affine_caller@ram:8684800/g:5/call:8684804:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_O7
F0_V5 -->|address / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848608:4&#93; == 0x1:4&#41; &amp;&amp; 0xfffffffd:4 &lt;u register:16:4&#41; / call chain range_wrapping_affine_caller@ram:8684800/g:5/call:8684804:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_O10
F0_V6 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848608:4&#93; == 0x1:4&#41; &amp;&amp; 0xfffffffd:4 &lt;u register:16:4&#41; / call chain range_wrapping_affine_caller@ram:8684800/g:5/call:8684804:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_O11
F0_V7 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848608:4&#93; == 0x1:4&#41; &amp;&amp; 0xfffffffd:4 &lt;u register:16:4&#41; / call chain range_wrapping_affine_caller@ram:8684800/g:5/call:8684804:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_O1
F0_V7 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848608:4&#93; == 0x1:4&#41; &amp;&amp; 0xfffffffd:4 &lt;u register:16:4&#41; / call chain range_wrapping_affine_caller@ram:8684800/g:5/call:8684804:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_O9
F0_V13 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848608:4&#93; == 0x1:4&#41; &amp;&amp; 0xfffffffd:4 &lt;u register:16:4&#41; / call chain range_wrapping_affine_caller@ram:8684800/g:5/call:8684804:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_O6
F0_O1 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848608:4&#93; == 0x1:4&#41; &amp;&amp; 0xfffffffd:4 &lt;u register:16:4&#41; / call chain range_wrapping_affine_caller@ram:8684800/g:5/call:8684804:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_V1
F0_O2 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848608:4&#93; == 0x1:4&#41; &amp;&amp; 0xfffffffd:4 &lt;u register:16:4&#41; / call chain range_wrapping_affine_caller@ram:8684800/g:5/call:8684804:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_V2
F0_O3 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848608:4&#93; == 0x1:4&#41; &amp;&amp; 0xfffffffd:4 &lt;u register:16:4&#41; / call chain range_wrapping_affine_caller@ram:8684800/g:5/call:8684804:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_V3
F0_O6 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848608:4&#93; == 0x1:4&#41; &amp;&amp; 0xfffffffd:4 &lt;u register:16:4&#41; / call chain range_wrapping_affine_caller@ram:8684800/g:5/call:8684804:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_V4
F0_O9 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848608:4&#93; == 0x1:4&#41; &amp;&amp; 0xfffffffd:4 &lt;u register:16:4&#41; / call chain range_wrapping_affine_caller@ram:8684800/g:5/call:8684804:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_V5
F0_O10 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848608:4&#93; == 0x1:4&#41; &amp;&amp; 0xfffffffd:4 &lt;u register:16:4&#41; / call chain range_wrapping_affine_caller@ram:8684800/g:5/call:8684804:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_V6
F1_O1 -.->|call input / may / &#40;&#40;true &amp;&amp; value:v2&#91;u_848608:4&#93; == 0x1:4&#41; &amp;&amp; 0xfffffffd:4 &lt;u register:16:4&#41; / call chain range_wrapping_affine_caller@ram:8684800/g:5/call:8684804:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_V7
F1_O1 -.->|call input / may / &#40;&#40;true &amp;&amp; value:v2&#91;u_848608:4&#93; == 0x1:4&#41; &amp;&amp; 0xfffffffd:4 &lt;u register:16:4&#41; / call chain range_wrapping_affine_caller@ram:8684800/g:5/call:8684804:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_V13
F4_V4 -->|control / must| F4_O7
F4_V6 -.->|call input / may / &#40;&#40;true &amp;&amp; value:v2&#91;u_848608:4&#93; == 0x1:4&#41; &amp;&amp; 0xfffffffd:4 &lt;u register:16:4&#41; / call chain range_wrapping_affine_caller@ram:8684800/g:5/call:8684804:3| F1_O1
F4_V14 -->|value / def-use / must| F4_O6
F4_V14 -->|value / def-use / must| F4_O10
F4_V14 -->|value / def-use / must| F4_O11
F4_O6 -->|value / def-use / must| F4_V4
F4_O11 -->|value / def-use / must| F4_V6
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 5: range_stronger_affine_caller / V13 local entry / register:0x10:4

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **2**; nodes: **1**; edges: **0**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F5_V13(("range_stronger_affine_caller / V13 local entry<br/>register:0x10:4<br/>[TRAVERSAL ORIGIN]"))
class F5_V13 entryPointOrigin;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
F5_V13_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F5_V13_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **30**; nodes: **25**; edges: **24**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["range_guard_reader / V1 SSA output<br/>u_848200:8<br/>def O1"])
F0_V2(["range_guard_reader / V2 SSA output<br/>u_848208:4<br/>def O2"])
F0_V3(["range_guard_reader / V3 SSA output<br/>u_848210:1<br/>def O3"])
F0_V4(["range_guard_reader / V4 SSA output<br/>u_848218:1<br/>def O6"])
F0_V5(["range_guard_reader / V5 SSA output<br/>u_848220:8<br/>def O9"])
F0_V6(["range_guard_reader / V6 SSA output<br/>u_848228:4<br/>def O10"])
F0_V7(["range_guard_reader / V7 local entry<br/>RCX"])
class F0_V7 entryPoint;
F0_V13(["range_guard_reader / V13 local entry<br/>register:0x10:4"])
class F0_V13 entryPoint;
F0_O1["range_guard_reader / O1 INT_ADD<br/>ram:0x848100<br/>writes u_848200:8<br/>inputs RCX, 0x8:8"]
F0_O2["range_guard_reader / O2 LOAD<br/>ram:0x848100<br/>writes u_848208:4<br/>inputs 0x1:8, u_848200:8"]
class F0_O2 loadStoreOperation;
F0_O3["range_guard_reader / O3 INT_EQUAL<br/>ram:0x848100<br/>writes u_848210:1<br/>inputs u_848208:4, 0x1:4"]
F0_O4["range_guard_reader / O4 CBRANCH<br/>ram:0x848100<br/>inputs 0x848102:8, u_848210:1"]
F0_O6["range_guard_reader / O6 INT_LESS<br/>ram:0x848102<br/>writes u_848218:1<br/>inputs register:0x10:4, 0x7:4"]
F0_O7["range_guard_reader / O7 CBRANCH<br/>ram:0x848102<br/>inputs 0x848104:8, u_848218:1"]
F0_O9["range_guard_reader / O9 INT_ADD<br/>ram:0x848104<br/>writes u_848220:8<br/>inputs RCX, 0x14:8"]
F0_O10["range_guard_reader / O10 LOAD<br/>ram:0x848104<br/>writes u_848228:4<br/>inputs 0x1:8, u_848220:8"]
class F0_O10 loadStoreOperation;
F0_O11["range_guard_reader / O11 RETURN<br/>ram:0x848104<br/>inputs u_848228:4"]
F1_O1["range_guard_relay / O1 CALL<br/>ram:0x848200<br/>inputs 0x848100:8"]
F5_V4(["range_stronger_affine_caller / V4 SSA output<br/>u_848718:1<br/>def O6"])
F5_V6(["range_stronger_affine_caller / V6 SSA output<br/>register:0x10:4<br/>def O11"])
F5_V13(("range_stronger_affine_caller / V13 local entry<br/>register:0x10:4<br/>[TRAVERSAL ORIGIN]"))
class F5_V13 entryPointOrigin;
F5_O6["range_stronger_affine_caller / O6 INT_LESSEQUAL<br/>ram:0x848602<br/>writes u_848718:1<br/>inputs register:0x10:4, 0x4:4"]
F5_O7["range_stronger_affine_caller / O7 CBRANCH<br/>ram:0x848602<br/>inputs 0x848604:8, u_848718:1"]
F5_O10["range_stronger_affine_caller / O10 STORE<br/>ram:0x848604<br/>inputs 0x1:8, u_848720:8, register:0x10:4"]
class F5_O10 loadStoreOperation;
F5_O11["range_stronger_affine_caller / O11 INT_ADD<br/>ram:0x848604<br/>writes register:0x10:4<br/>inputs register:0x10:4, 0x1:4"]
F0_V1 -->|address / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848708:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;=u 0x4:4&#41; / call chain range_stronger_affine_caller@ram:8685056/g:6/call:8685060:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_O2
F0_V2 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848708:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;=u 0x4:4&#41; / call chain range_stronger_affine_caller@ram:8685056/g:6/call:8685060:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_O3
F0_V3 -->|control / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848708:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;=u 0x4:4&#41; / call chain range_stronger_affine_caller@ram:8685056/g:6/call:8685060:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_O4
F0_V4 -->|control / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848708:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;=u 0x4:4&#41; / call chain range_stronger_affine_caller@ram:8685056/g:6/call:8685060:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_O7
F0_V5 -->|address / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848708:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;=u 0x4:4&#41; / call chain range_stronger_affine_caller@ram:8685056/g:6/call:8685060:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_O10
F0_V6 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848708:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;=u 0x4:4&#41; / call chain range_stronger_affine_caller@ram:8685056/g:6/call:8685060:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_O11
F0_V7 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848708:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;=u 0x4:4&#41; / call chain range_stronger_affine_caller@ram:8685056/g:6/call:8685060:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_O1
F0_V7 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848708:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;=u 0x4:4&#41; / call chain range_stronger_affine_caller@ram:8685056/g:6/call:8685060:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_O9
F0_V13 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848708:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;=u 0x4:4&#41; / call chain range_stronger_affine_caller@ram:8685056/g:6/call:8685060:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_O6
F0_O1 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848708:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;=u 0x4:4&#41; / call chain range_stronger_affine_caller@ram:8685056/g:6/call:8685060:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_V1
F0_O2 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848708:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;=u 0x4:4&#41; / call chain range_stronger_affine_caller@ram:8685056/g:6/call:8685060:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_V2
F0_O3 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848708:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;=u 0x4:4&#41; / call chain range_stronger_affine_caller@ram:8685056/g:6/call:8685060:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_V3
F0_O6 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848708:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;=u 0x4:4&#41; / call chain range_stronger_affine_caller@ram:8685056/g:6/call:8685060:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_V4
F0_O9 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848708:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;=u 0x4:4&#41; / call chain range_stronger_affine_caller@ram:8685056/g:6/call:8685060:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_V5
F0_O10 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_848708:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;=u 0x4:4&#41; / call chain range_stronger_affine_caller@ram:8685056/g:6/call:8685060:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_V6
F1_O1 -.->|call input / may / &#40;&#40;true &amp;&amp; value:v2&#91;u_848708:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;=u 0x4:4&#41; / call chain range_stronger_affine_caller@ram:8685056/g:6/call:8685060:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_V7
F1_O1 -.->|call input / may / &#40;&#40;true &amp;&amp; value:v2&#91;u_848708:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;=u 0x4:4&#41; / call chain range_stronger_affine_caller@ram:8685056/g:6/call:8685060:3 -&gt; range_guard_relay@ram:8684032/g:2/call:8684032:0| F0_V13
F5_V4 -->|control / must| F5_O7
F5_V6 -.->|call input / may / &#40;&#40;true &amp;&amp; value:v2&#91;u_848708:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 &lt;=u 0x4:4&#41; / call chain range_stronger_affine_caller@ram:8685056/g:6/call:8685060:3| F1_O1
F5_V13 -->|value / def-use / must| F5_O6
F5_V13 -->|value / def-use / must| F5_O10
F5_V13 -->|value / def-use / must| F5_O11
F5_O6 -->|value / def-use / must| F5_V4
F5_O11 -->|value / def-use / must| F5_V6
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```
