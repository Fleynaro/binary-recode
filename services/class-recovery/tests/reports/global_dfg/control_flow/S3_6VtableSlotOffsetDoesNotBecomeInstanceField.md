# Global DFG Integration Report: S3_6VtableSlotOffsetDoesNotBecomeInstanceField

The indirect dispatcher reads an instance vptr, follows its table pointer to a code slot at +0x20, and calls the resolved method. The method separately reads the instance payload at +0x20. Equal numeric displacements must retain different physical owners and data-versus-code pointer roles.

## Call graph

Each function appears once. Solid edges identify direct targets or externally listed candidates; dotted edges retain residual unknown alternatives. Targets outside this report are shown as address nodes.

```mermaid
flowchart TD
CALL_F0(["table_slot_offset_collision_dispatcher<br/>ram:0xd50000"])
CALL_F1(["table_slot_offset_collision_method<br/>ram:0xd50100"])
CALL_F0 -->|O5 at ram:0xd50004 / listed candidate| CALL_F1
CALL_UNKNOWN_F0_C0{{"Residual target/effect unknown"}}
CALL_F0 -.->|O5 at ram:0xd50004 / residual unknown| CALL_UNKNOWN_F0_C0
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_UNKNOWN_F0_C0 unresolvedTarget;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v24-c2c6509314dced0055d765c0863d7d253b638f8b59e5fddf1a98472804193919` (epoch 1) pinned to Global DFG target revision 2. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| table_slot_offset_collision_dispatcher | none | no | none |
| table_slot_offset_collision_method | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| table_slot_offset_collision_dispatcher | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| table_slot_offset_collision_method | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| table_slot_offset_collision_dispatcher | ram:0xd50000 | 2 | 6 | 8 | 1 | 2 | yes |
| table_slot_offset_collision_method | ram:0xd50100 | 1 | 5 | 8 | 0 | 1 | yes |

## Query observations

- The table slot and instance payload deliberately share the same numeric +0x20 displacement but have different machine address roots and object groups.
- Raw traversals start at the vptr value, table-slot address, code-slot value, and method payload so each route can be reviewed independently.

### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| table_slot_offset_collision_dispatcher@ram:13959168/g:1/call:13959172:0 | table_slot_offset_collision_method | `RCX` | No direct callee LOAD supplied | table_slot_offset_collision_dispatcher SSA output V4 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |

## Function table_slot_offset_collision_dispatcher

Entry: ram:0xd50000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct InstanceImage { void **vptr; unsigned char reserved[0x18]; unsigned int payload_0x20; };
struct TableImage { unsigned long long unused[4]; unsigned int (*method_0x20)(struct InstanceImage *); };
void dispatch(struct InstanceImage *instance) {
    ((TableImage *)instance->vptr)->method_0x20(instance);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd50000 | 0 | LOAD | u_d50100:8 | 0x1:8, 0xd52000:8 |
| ram:0xd50001 | 0 | INT_ADD | u_d50108:8 | u_d50100:8, 0x20:8 |
| ram:0xd50002 | 0 | LOAD | u_d50110:8 | 0x1:8, u_d50108:8 |
| ram:0xd50003 | 0 | COPY | RCX | 0xd52000:8 |
| ram:0xd50004 | 0 | CALLIND | — | u_d50110:8 |
| ram:0xd50005 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xd50000 … ram:0xd50004\nops=5"]
F0_B2["B2\nram:0xd50005 … ram:0xd50005\nops=1"]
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
F0_V4["V4 SSA output\nRCX"]
F0_V5["V5 constant\n0x1:8\n0x1"]
class F0_V5 constantValue;
F0_V6["V6 constant\n0xd52000:8\n0xd52000"]
class F0_V6 constantValue;
F0_V7["V7 constant\n0x20:8\n0x20"]
class F0_V7 constantValue;
F0_V8["V8 constant\n0x0:8\n0x0"]
class F0_V8 constantValue;
F0_O1["O1 LOAD\nB1"]
class F0_O1 loadStoreOperation;
F0_O2["O2 INT_ADD\nB1"]
F0_O3["O3 LOAD\nB1"]
class F0_O3 loadStoreOperation;
F0_O4["O4 COPY\nB1"]
F0_O5["O5 CALLIND\nB1"]
F0_O6["O6 RETURN\nB2"]
F0_V5 -->|input 0| F0_O1
F0_V6 -->|input 1| F0_O1
F0_O1 -->|writes u_d50100:8 / input 0| F0_O2
F0_V7 -->|input 1| F0_O2
F0_V5 -->|input 0| F0_O3
F0_O2 -->|writes u_d50108:8 / input 1| F0_O3
F0_V6 -->|input 0| F0_O4
F0_O4 -->|writes RCX| F0_V4
F0_O3 -->|writes u_d50110:8 / input 0| F0_O5
F0_V8 -->|input 0| F0_O6
F0_GM_ram_13967360_8{{"GLOBAL ram [0xd52000, 0xd52008&#41;"}}
class F0_GM_ram_13967360_8 globalMemory;
F0_GM_ram_13967360_8 -->|LOAD reads ram:0xd52000 &#40;8 bytes&#41;| F0_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xd50000 + 0 | LOAD | V5, V6 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xd50001 + 0 | INT_ADD | V1, V7 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xd50002 + 0 | LOAD | V5, V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xd50003 + 0 | COPY | V6 | V4 | true | exact under CFG |
| O5 | B1 | ram:0xd50004 + 0 | CALLIND | V3 | — | true | exact under CFG |
| O6 | B2 | ram:0xd50005 + 0 | RETURN | V8 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_d50100:8 | O1 | — |  | yes |
| V2 | SSA output | u_d50108:8 | O2 | — |  | yes |
| V3 | SSA output | u_d50110:8 | O3 | — |  | yes |
| V4 | SSA output | RCX | O4 | — |  | yes |
| V5 | constant | 0x1:8 | — | 0x1 |  | yes |
| V6 | constant | 0xd52000:8 | — | 0xd52000 |  | yes |
| V7 | constant | 0x20:8 | — | 0x20 |  | yes |
| V8 | constant | 0x0:8 | — | 0x0 |  | yes |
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
| RCX (register offset 0x8, 8 bytes) | proven no | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| table_slot_offset_collision_dispatcher@ram:13959168/g:1/call:13959172:0 | 1 | O5 | V3 | unresolved | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O1 | LOAD | V6 | V1 | 8 | none observed | no |
| M2 | O3 | LOAD | V2 | V3 | 8 | M1 | no |

## Function table_slot_offset_collision_method

Entry: ram:0xd50100; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
unsigned int read_payload(struct InstanceImage *instance) {
    return instance->payload_0x20;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd50100 | 0 | INT_ADD | u_d50200:8 | RCX, 0x20:8 |
| ram:0xd50101 | 0 | LOAD | u_d50208:4 | 0x1:8, u_d50200:8 |
| ram:0xd50102 | 0 | INT_ZEXT | u_d50210:8 | u_d50208:4 |
| ram:0xd50103 | 0 | COPY | RAX | u_d50210:8 |
| ram:0xd50104 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0xd50100 … ram:0xd50104\nops=5"]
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
F1_V4["V4 SSA output\nRAX"]
F1_V5["V5 local entry\nRCX"]
class F1_V5 entryPoint;
F1_V6["V6 constant\n0x20:8\n0x20"]
class F1_V6 constantValue;
F1_V7["V7 constant\n0x1:8\n0x1"]
class F1_V7 constantValue;
F1_V8["V8 constant\n0x0:8\n0x0"]
class F1_V8 constantValue;
F1_O1["O1 INT_ADD\nB1"]
F1_O2["O2 LOAD\nB1"]
class F1_O2 loadStoreOperation;
F1_O3["O3 INT_ZEXT\nB1"]
F1_O4["O4 COPY\nB1"]
F1_O5["O5 RETURN\nB1"]
F1_V5 -->|input 0| F1_O1
F1_V6 -->|input 1| F1_O1
F1_V7 -->|input 0| F1_O2
F1_O1 -->|writes u_d50200:8 / input 1| F1_O2
F1_O2 -->|writes u_d50208:4 / input 0| F1_O3
F1_O3 -->|writes u_d50210:8 / input 0| F1_O4
F1_O4 -->|writes RAX| F1_V4
F1_V8 -->|input 0| F1_O5
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xd50100 + 0 | INT_ADD | V5, V6 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xd50101 + 0 | LOAD | V7, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xd50102 + 0 | INT_ZEXT | V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xd50103 + 0 | COPY | V3 | V4 | true | exact under CFG |
| O5 | B1 | ram:0xd50104 + 0 | RETURN | V8 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_d50200:8 | O1 | — |  | yes |
| V2 | SSA output | u_d50208:4 | O2 | — |  | yes |
| V3 | SSA output | u_d50210:8 | O3 | — |  | yes |
| V4 | SSA output | RAX | O4 | — |  | yes |
| V5 | local entry | RCX | — | — |  | yes |
| V6 | constant | 0x20:8 | — | 0x20 |  | yes |
| V7 | constant | 0x1:8 | — | 0x1 |  | yes |
| V8 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V5 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_d50200:8 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_ZEXT input[0] | V2 | u_d50208:4 |
| RCX (register offset 0x8, 8 bytes) | O4 COPY input[0] | V3 | u_d50210:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: table_slot_offset_collision_dispatcher / V1 SSA output / u_d50100:8

#### Backward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **4**; nodes: **4**; edges: **3**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("table_slot_offset_collision_dispatcher / V1 SSA output<br/>u_d50100:8<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V5(["table_slot_offset_collision_dispatcher / V5 constant<br/>0x1:8<br/>0x1"])
class F0_V5 constantValue;
F0_V6(["table_slot_offset_collision_dispatcher / V6 constant<br/>0xd52000:8<br/>0xd52000"])
class F0_V6 constantValue;
F0_O1["table_slot_offset_collision_dispatcher / O1 LOAD<br/>ram:0xd50000<br/>writes u_d50100:8<br/>inputs 0x1:8, 0xd52000:8"]
class F0_O1 loadStoreOperation;
F0_O1 -->|value / def-use / must| F0_V5
F0_O1 -->|address / must| F0_V6
F0_V1 -->|value / def-use / must| F0_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V1_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V1_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **15**; nodes: **15**; edges: **14**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("table_slot_offset_collision_dispatcher / V1 SSA output<br/>u_d50100:8<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V2(["table_slot_offset_collision_dispatcher / V2 SSA output<br/>u_d50108:8<br/>def O2"])
F0_V3(["table_slot_offset_collision_dispatcher / V3 SSA output<br/>u_d50110:8<br/>def O3"])
F0_O2["table_slot_offset_collision_dispatcher / O2 INT_ADD<br/>ram:0xd50001<br/>writes u_d50108:8<br/>inputs u_d50100:8, 0x20:8"]
F0_O3["table_slot_offset_collision_dispatcher / O3 LOAD<br/>ram:0xd50002<br/>writes u_d50110:8<br/>inputs 0x1:8, u_d50108:8"]
class F0_O3 loadStoreOperation;
F0_O5["table_slot_offset_collision_dispatcher / O5 CALLIND<br/>ram:0xd50004<br/>inputs u_d50110:8"]
F1_V1(["table_slot_offset_collision_method / V1 SSA output<br/>u_d50200:8<br/>def O1"])
F1_V2(["table_slot_offset_collision_method / V2 SSA output<br/>u_d50208:4<br/>def O2"])
F1_V3(["table_slot_offset_collision_method / V3 SSA output<br/>u_d50210:8<br/>def O3"])
F1_V4(["table_slot_offset_collision_method / V4 SSA output<br/>RAX<br/>def O4"])
F1_V5(["table_slot_offset_collision_method / V5 local entry<br/>RCX"])
class F1_V5 entryPoint;
F1_O1["table_slot_offset_collision_method / O1 INT_ADD<br/>ram:0xd50100<br/>writes u_d50200:8<br/>inputs RCX, 0x20:8"]
F1_O2["table_slot_offset_collision_method / O2 LOAD<br/>ram:0xd50101<br/>writes u_d50208:4<br/>inputs 0x1:8, u_d50200:8"]
class F1_O2 loadStoreOperation;
F1_O3["table_slot_offset_collision_method / O3 INT_ZEXT<br/>ram:0xd50102<br/>writes u_d50210:8<br/>inputs u_d50208:4"]
F1_O4["table_slot_offset_collision_method / O4 COPY<br/>ram:0xd50103<br/>writes RAX<br/>inputs u_d50210:8"]
F0_V1 -->|value / def-use / must| F0_O2
F0_V2 -->|address / must| F0_O3
F0_V3 -->|value / def-use / must| F0_O5
F0_O2 -->|value / def-use / must| F0_V2
F0_O3 -->|value / def-use / must| F0_V3
F0_O5 -.->|call input / may / call chain table_slot_offset_collision_dispatcher@ram:13959168/g:1/call:13959172:0| F1_V5
F1_V1 -->|address / must / call chain table_slot_offset_collision_dispatcher@ram:13959168/g:1/call:13959172:0| F1_O2
F1_V2 -->|value / def-use / must / call chain table_slot_offset_collision_dispatcher@ram:13959168/g:1/call:13959172:0| F1_O3
F1_V3 -->|value / def-use / must / call chain table_slot_offset_collision_dispatcher@ram:13959168/g:1/call:13959172:0| F1_O4
F1_V5 -->|value / def-use / must / call chain table_slot_offset_collision_dispatcher@ram:13959168/g:1/call:13959172:0| F1_O1
F1_O1 -->|value / def-use / must / call chain table_slot_offset_collision_dispatcher@ram:13959168/g:1/call:13959172:0| F1_V1
F1_O2 -->|value / def-use / must / call chain table_slot_offset_collision_dispatcher@ram:13959168/g:1/call:13959172:0| F1_V2
F1_O3 -->|value / def-use / must / call chain table_slot_offset_collision_dispatcher@ram:13959168/g:1/call:13959172:0| F1_V3
F1_O4 -->|value / def-use / must / call chain table_slot_offset_collision_dispatcher@ram:13959168/g:1/call:13959172:0| F1_V4
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V1_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V1_FORWARD_FRONTIER_0 traversalFrontier;
```

### Traversal 2: table_slot_offset_collision_dispatcher / V2 SSA output / u_d50108:8

#### Backward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **7**; nodes: **7**; edges: **6**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["table_slot_offset_collision_dispatcher / V1 SSA output<br/>u_d50100:8<br/>def O1"])
F0_V2(("table_slot_offset_collision_dispatcher / V2 SSA output<br/>u_d50108:8<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F0_V2 traversalOrigin;
F0_V5(["table_slot_offset_collision_dispatcher / V5 constant<br/>0x1:8<br/>0x1"])
class F0_V5 constantValue;
F0_V6(["table_slot_offset_collision_dispatcher / V6 constant<br/>0xd52000:8<br/>0xd52000"])
class F0_V6 constantValue;
F0_V7(["table_slot_offset_collision_dispatcher / V7 constant<br/>0x20:8<br/>0x20"])
class F0_V7 constantValue;
F0_O1["table_slot_offset_collision_dispatcher / O1 LOAD<br/>ram:0xd50000<br/>writes u_d50100:8<br/>inputs 0x1:8, 0xd52000:8"]
class F0_O1 loadStoreOperation;
F0_O2["table_slot_offset_collision_dispatcher / O2 INT_ADD<br/>ram:0xd50001<br/>writes u_d50108:8<br/>inputs u_d50100:8, 0x20:8"]
F0_O2 -->|value / def-use / must| F0_V1
F0_O1 -->|value / def-use / must| F0_V5
F0_O1 -->|address / must| F0_V6
F0_O2 -->|value / def-use / must| F0_V7
F0_V1 -->|value / def-use / must| F0_O1
F0_V2 -->|value / def-use / must| F0_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V2_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V2_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **13**; nodes: **13**; edges: **12**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V2(("table_slot_offset_collision_dispatcher / V2 SSA output<br/>u_d50108:8<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F0_V2 traversalOrigin;
F0_V3(["table_slot_offset_collision_dispatcher / V3 SSA output<br/>u_d50110:8<br/>def O3"])
F0_O3["table_slot_offset_collision_dispatcher / O3 LOAD<br/>ram:0xd50002<br/>writes u_d50110:8<br/>inputs 0x1:8, u_d50108:8"]
class F0_O3 loadStoreOperation;
F0_O5["table_slot_offset_collision_dispatcher / O5 CALLIND<br/>ram:0xd50004<br/>inputs u_d50110:8"]
F1_V1(["table_slot_offset_collision_method / V1 SSA output<br/>u_d50200:8<br/>def O1"])
F1_V2(["table_slot_offset_collision_method / V2 SSA output<br/>u_d50208:4<br/>def O2"])
F1_V3(["table_slot_offset_collision_method / V3 SSA output<br/>u_d50210:8<br/>def O3"])
F1_V4(["table_slot_offset_collision_method / V4 SSA output<br/>RAX<br/>def O4"])
F1_V5(["table_slot_offset_collision_method / V5 local entry<br/>RCX"])
class F1_V5 entryPoint;
F1_O1["table_slot_offset_collision_method / O1 INT_ADD<br/>ram:0xd50100<br/>writes u_d50200:8<br/>inputs RCX, 0x20:8"]
F1_O2["table_slot_offset_collision_method / O2 LOAD<br/>ram:0xd50101<br/>writes u_d50208:4<br/>inputs 0x1:8, u_d50200:8"]
class F1_O2 loadStoreOperation;
F1_O3["table_slot_offset_collision_method / O3 INT_ZEXT<br/>ram:0xd50102<br/>writes u_d50210:8<br/>inputs u_d50208:4"]
F1_O4["table_slot_offset_collision_method / O4 COPY<br/>ram:0xd50103<br/>writes RAX<br/>inputs u_d50210:8"]
F0_V2 -->|address / must| F0_O3
F0_V3 -->|value / def-use / must| F0_O5
F0_O3 -->|value / def-use / must| F0_V3
F0_O5 -.->|call input / may / call chain table_slot_offset_collision_dispatcher@ram:13959168/g:1/call:13959172:0| F1_V5
F1_V1 -->|address / must / call chain table_slot_offset_collision_dispatcher@ram:13959168/g:1/call:13959172:0| F1_O2
F1_V2 -->|value / def-use / must / call chain table_slot_offset_collision_dispatcher@ram:13959168/g:1/call:13959172:0| F1_O3
F1_V3 -->|value / def-use / must / call chain table_slot_offset_collision_dispatcher@ram:13959168/g:1/call:13959172:0| F1_O4
F1_V5 -->|value / def-use / must / call chain table_slot_offset_collision_dispatcher@ram:13959168/g:1/call:13959172:0| F1_O1
F1_O1 -->|value / def-use / must / call chain table_slot_offset_collision_dispatcher@ram:13959168/g:1/call:13959172:0| F1_V1
F1_O2 -->|value / def-use / must / call chain table_slot_offset_collision_dispatcher@ram:13959168/g:1/call:13959172:0| F1_V2
F1_O3 -->|value / def-use / must / call chain table_slot_offset_collision_dispatcher@ram:13959168/g:1/call:13959172:0| F1_V3
F1_O4 -->|value / def-use / must / call chain table_slot_offset_collision_dispatcher@ram:13959168/g:1/call:13959172:0| F1_V4
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V2_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V2_FORWARD_FRONTIER_0 traversalFrontier;
```

### Traversal 3: table_slot_offset_collision_dispatcher / V3 SSA output / u_d50110:8

#### Backward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **9**; nodes: **9**; edges: **10**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["table_slot_offset_collision_dispatcher / V1 SSA output<br/>u_d50100:8<br/>def O1"])
F0_V2(["table_slot_offset_collision_dispatcher / V2 SSA output<br/>u_d50108:8<br/>def O2"])
F0_V3(("table_slot_offset_collision_dispatcher / V3 SSA output<br/>u_d50110:8<br/>def O3<br/>[TRAVERSAL ORIGIN]"))
class F0_V3 traversalOrigin;
F0_V5(["table_slot_offset_collision_dispatcher / V5 constant<br/>0x1:8<br/>0x1"])
class F0_V5 constantValue;
F0_V6(["table_slot_offset_collision_dispatcher / V6 constant<br/>0xd52000:8<br/>0xd52000"])
class F0_V6 constantValue;
F0_V7(["table_slot_offset_collision_dispatcher / V7 constant<br/>0x20:8<br/>0x20"])
class F0_V7 constantValue;
F0_O1["table_slot_offset_collision_dispatcher / O1 LOAD<br/>ram:0xd50000<br/>writes u_d50100:8<br/>inputs 0x1:8, 0xd52000:8"]
class F0_O1 loadStoreOperation;
F0_O2["table_slot_offset_collision_dispatcher / O2 INT_ADD<br/>ram:0xd50001<br/>writes u_d50108:8<br/>inputs u_d50100:8, 0x20:8"]
F0_O3["table_slot_offset_collision_dispatcher / O3 LOAD<br/>ram:0xd50002<br/>writes u_d50110:8<br/>inputs 0x1:8, u_d50108:8"]
class F0_O3 loadStoreOperation;
F0_O2 -->|value / def-use / must| F0_V1
F0_O3 -->|address / must| F0_V2
F0_O1 -->|value / def-use / must| F0_V5
F0_O3 -->|value / def-use / must| F0_V5
F0_O1 -->|address / must| F0_V6
F0_O2 -->|value / def-use / must| F0_V7
F0_V1 -->|value / def-use / must| F0_O1
F0_O3 -.->|memory contents / unknown| F0_O1
F0_V2 -->|value / def-use / must| F0_O2
F0_V3 -->|value / def-use / must| F0_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V3_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V3_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **11**; nodes: **11**; edges: **10**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V3(("table_slot_offset_collision_dispatcher / V3 SSA output<br/>u_d50110:8<br/>def O3<br/>[TRAVERSAL ORIGIN]"))
class F0_V3 traversalOrigin;
F0_O5["table_slot_offset_collision_dispatcher / O5 CALLIND<br/>ram:0xd50004<br/>inputs u_d50110:8"]
F1_V1(["table_slot_offset_collision_method / V1 SSA output<br/>u_d50200:8<br/>def O1"])
F1_V2(["table_slot_offset_collision_method / V2 SSA output<br/>u_d50208:4<br/>def O2"])
F1_V3(["table_slot_offset_collision_method / V3 SSA output<br/>u_d50210:8<br/>def O3"])
F1_V4(["table_slot_offset_collision_method / V4 SSA output<br/>RAX<br/>def O4"])
F1_V5(["table_slot_offset_collision_method / V5 local entry<br/>RCX"])
class F1_V5 entryPoint;
F1_O1["table_slot_offset_collision_method / O1 INT_ADD<br/>ram:0xd50100<br/>writes u_d50200:8<br/>inputs RCX, 0x20:8"]
F1_O2["table_slot_offset_collision_method / O2 LOAD<br/>ram:0xd50101<br/>writes u_d50208:4<br/>inputs 0x1:8, u_d50200:8"]
class F1_O2 loadStoreOperation;
F1_O3["table_slot_offset_collision_method / O3 INT_ZEXT<br/>ram:0xd50102<br/>writes u_d50210:8<br/>inputs u_d50208:4"]
F1_O4["table_slot_offset_collision_method / O4 COPY<br/>ram:0xd50103<br/>writes RAX<br/>inputs u_d50210:8"]
F0_V3 -->|value / def-use / must| F0_O5
F0_O5 -.->|call input / may / call chain table_slot_offset_collision_dispatcher@ram:13959168/g:1/call:13959172:0| F1_V5
F1_V1 -->|address / must / call chain table_slot_offset_collision_dispatcher@ram:13959168/g:1/call:13959172:0| F1_O2
F1_V2 -->|value / def-use / must / call chain table_slot_offset_collision_dispatcher@ram:13959168/g:1/call:13959172:0| F1_O3
F1_V3 -->|value / def-use / must / call chain table_slot_offset_collision_dispatcher@ram:13959168/g:1/call:13959172:0| F1_O4
F1_V5 -->|value / def-use / must / call chain table_slot_offset_collision_dispatcher@ram:13959168/g:1/call:13959172:0| F1_O1
F1_O1 -->|value / def-use / must / call chain table_slot_offset_collision_dispatcher@ram:13959168/g:1/call:13959172:0| F1_V1
F1_O2 -->|value / def-use / must / call chain table_slot_offset_collision_dispatcher@ram:13959168/g:1/call:13959172:0| F1_V2
F1_O3 -->|value / def-use / must / call chain table_slot_offset_collision_dispatcher@ram:13959168/g:1/call:13959172:0| F1_V3
F1_O4 -->|value / def-use / must / call chain table_slot_offset_collision_dispatcher@ram:13959168/g:1/call:13959172:0| F1_V4
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V3_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V3_FORWARD_FRONTIER_0 traversalFrontier;
```

### Traversal 4: table_slot_offset_collision_method / V2 SSA output / u_d50208:4

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **8**; nodes: **7**; edges: **6**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V1(["table_slot_offset_collision_method / V1 SSA output<br/>u_d50200:8<br/>def O1"])
F1_V2(("table_slot_offset_collision_method / V2 SSA output<br/>u_d50208:4<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F1_V2 traversalOrigin;
F1_V5(["table_slot_offset_collision_method / V5 local entry<br/>RCX"])
class F1_V5 entryPoint;
F1_V6(["table_slot_offset_collision_method / V6 constant<br/>0x20:8<br/>0x20"])
class F1_V6 constantValue;
F1_V7(["table_slot_offset_collision_method / V7 constant<br/>0x1:8<br/>0x1"])
class F1_V7 constantValue;
F1_O1["table_slot_offset_collision_method / O1 INT_ADD<br/>ram:0xd50100<br/>writes u_d50200:8<br/>inputs RCX, 0x20:8"]
F1_O2["table_slot_offset_collision_method / O2 LOAD<br/>ram:0xd50101<br/>writes u_d50208:4<br/>inputs 0x1:8, u_d50200:8"]
class F1_O2 loadStoreOperation;
F1_O2 -->|address / must| F1_V1
F1_O1 -->|value / def-use / must| F1_V5
F1_O1 -->|value / def-use / must| F1_V6
F1_O2 -->|value / def-use / must| F1_V7
F1_V1 -->|value / def-use / must| F1_O1
F1_V2 -->|value / def-use / must| F1_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F1_V2_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V2_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **5**; nodes: **5**; edges: **4**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V2(("table_slot_offset_collision_method / V2 SSA output<br/>u_d50208:4<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F1_V2 traversalOrigin;
F1_V3(["table_slot_offset_collision_method / V3 SSA output<br/>u_d50210:8<br/>def O3"])
F1_V4(["table_slot_offset_collision_method / V4 SSA output<br/>RAX<br/>def O4"])
F1_O3["table_slot_offset_collision_method / O3 INT_ZEXT<br/>ram:0xd50102<br/>writes u_d50210:8<br/>inputs u_d50208:4"]
F1_O4["table_slot_offset_collision_method / O4 COPY<br/>ram:0xd50103<br/>writes RAX<br/>inputs u_d50210:8"]
F1_V2 -->|value / def-use / must| F1_O3
F1_V3 -->|value / def-use / must| F1_O4
F1_O3 -->|value / def-use / must| F1_V3
F1_O4 -->|value / def-use / must| F1_V4
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

