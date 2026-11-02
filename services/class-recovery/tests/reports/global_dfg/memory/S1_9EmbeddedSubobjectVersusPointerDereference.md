# Global DFG Integration Report: S1_9EmbeddedSubobjectVersusPointerDereference

The fixture reads an inline Transform field through (owner+0x08)+0x10+0x04, reads a pointer slot at owner+0x28 and then dereferences child+0x14, and passes owner+0x08 to a separate callee that reads +0x10. The report must preserve reversible address steps, separate owner/pointee views, and the exact callsite adjustment rather than treating every offset as one flat object layout.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["s1_9_embedded_pointer_reader<br/>ram:0x826000"])
CALL_F1(["s1_9_call_embedded_transform<br/>ram:0x826100"])
CALL_F2(["s1_9_transform_reader<br/>ram:0x826200"])
CALL_F1 -->|O3 at ram:0x826102 / direct| CALL_F2
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v24-1d4f6f8ca909f76e91ce744d992f2c12c8549abeee3f26898ba74a51a826d29b` (epoch 1) pinned to Global DFG target revision 3. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| s1_9_embedded_pointer_reader | none | no | none |
| s1_9_call_embedded_transform | none | no | none |
| s1_9_transform_reader | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| s1_9_embedded_pointer_reader | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| s1_9_call_embedded_transform | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| s1_9_transform_reader | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| s1_9_embedded_pointer_reader | ram:0x826000 | 1 | 11 | 17 | 0 | 3 | yes |
| s1_9_call_embedded_transform | ram:0x826100 | 2 | 4 | 6 | 1 | 0 | yes |
| s1_9_transform_reader | ram:0x826200 | 1 | 4 | 7 | 0 | 1 | yes |

## Query observations

- The owner reader's +0x28 pointer-slot LOAD feeds a distinct child+0x14 address calculation and LOAD.
- The wrapper's owner+0x08 adjustment feeds RCX at the direct call; the callee's +0x10 field projects to owner+0x18 only in that call context.

### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| s1_9_call_embedded_transform@ram:8544512/g:2/call:8544514:0 | s1_9_transform_reader | `RCX` | No direct callee LOAD supplied | s1_9_call_embedded_transform SSA output V2 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |

## Function s1_9_embedded_pointer_reader

Entry: ram:0x826000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct fx_Vec3 { float x, y, z, pad; };
struct fx_Transform { fx_Vec3 position, rotation; };
struct fx_TransformOwner { unsigned long long id; fx_Transform inline_tx; fx_Transform *heap_tx; };
void read_both(fx_TransformOwner *owner) {
    float inline_value = *(float *)((unsigned char *)owner + 0x1c);
    float pointer_value = *(float *)((unsigned char *)*(void **)((unsigned char *)owner + 0x28) + 0x14);
    (void)(inline_value + pointer_value);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x826000 | 0 | INT_ADD | u_826100:8 | RCX, 0x8:8 |
| ram:0x826000 | 1 | INT_ADD | u_826108:8 | u_826100:8, 0x10:8 |
| ram:0x826000 | 2 | INT_ADD | u_826110:8 | u_826108:8, 0x4:8 |
| ram:0x826000 | 3 | LOAD | u_826118:4 | 0x1:8, u_826110:8 |
| ram:0x826000 | 4 | INT_ADD | u_826120:8 | RCX, 0x28:8 |
| ram:0x826000 | 5 | LOAD | u_826128:8 | 0x1:8, u_826120:8 |
| ram:0x826000 | 6 | INT_ADD | u_826130:8 | u_826128:8, 0x10:8 |
| ram:0x826000 | 7 | INT_ADD | u_826138:8 | u_826130:8, 0x4:8 |
| ram:0x826000 | 8 | LOAD | u_826140:4 | 0x1:8, u_826138:8 |
| ram:0x826000 | 9 | FLOAT_ADD | u_826148:4 | u_826118:4, u_826140:4 |
| ram:0x826000 | 10 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x826000 … ram:0x826000\nops=11"]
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
F0_V10["V10 SSA output\nu_826148:4"]
F0_V11["V11 local entry\nRCX"]
class F0_V11 entryPoint;
F0_V12["V12 constant\n0x8:8\n0x8"]
class F0_V12 constantValue;
F0_V13["V13 constant\n0x10:8\n0x10"]
class F0_V13 constantValue;
F0_V14["V14 constant\n0x4:8\n0x4"]
class F0_V14 constantValue;
F0_V15["V15 constant\n0x1:8\n0x1"]
class F0_V15 constantValue;
F0_V16["V16 constant\n0x28:8\n0x28"]
class F0_V16 constantValue;
F0_V17["V17 constant\n0x0:8\n0x0"]
class F0_V17 constantValue;
F0_O1["O1 INT_ADD\nB1"]
F0_O2["O2 INT_ADD\nB1"]
F0_O3["O3 INT_ADD\nB1"]
F0_O4["O4 LOAD\nB1"]
class F0_O4 loadStoreOperation;
F0_O5["O5 INT_ADD\nB1"]
F0_O6["O6 LOAD\nB1"]
class F0_O6 loadStoreOperation;
F0_O7["O7 INT_ADD\nB1"]
F0_O8["O8 INT_ADD\nB1"]
F0_O9["O9 LOAD\nB1"]
class F0_O9 loadStoreOperation;
F0_O10["O10 FLOAT_ADD\nB1"]
F0_O11["O11 RETURN\nB1"]
F0_V11 -->|input 0| F0_O1
F0_V12 -->|input 1| F0_O1
F0_O1 -->|writes u_826100:8 / input 0| F0_O2
F0_V13 -->|input 1| F0_O2
F0_O2 -->|writes u_826108:8 / input 0| F0_O3
F0_V14 -->|input 1| F0_O3
F0_V15 -->|input 0| F0_O4
F0_O3 -->|writes u_826110:8 / input 1| F0_O4
F0_V11 -->|input 0| F0_O5
F0_V16 -->|input 1| F0_O5
F0_V15 -->|input 0| F0_O6
F0_O5 -->|writes u_826120:8 / input 1| F0_O6
F0_O6 -->|writes u_826128:8 / input 0| F0_O7
F0_V13 -->|input 1| F0_O7
F0_O7 -->|writes u_826130:8 / input 0| F0_O8
F0_V14 -->|input 1| F0_O8
F0_V15 -->|input 0| F0_O9
F0_O8 -->|writes u_826138:8 / input 1| F0_O9
F0_O4 -->|writes u_826118:4 / input 0| F0_O10
F0_O9 -->|writes u_826140:4 / input 1| F0_O10
F0_O10 -->|writes u_826148:4| F0_V10
F0_V17 -->|input 0| F0_O11
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x826000 + 0 | INT_ADD | V11, V12 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x826000 + 1 | INT_ADD | V1, V13 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x826000 + 2 | INT_ADD | V2, V14 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x826000 + 3 | LOAD | V15, V3 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x826000 + 4 | INT_ADD | V11, V16 | V5 | true | exact under CFG |
| O6 | B1 | ram:0x826000 + 5 | LOAD | V15, V5 | V6 | true | exact under CFG |
| O7 | B1 | ram:0x826000 + 6 | INT_ADD | V6, V13 | V7 | true | exact under CFG |
| O8 | B1 | ram:0x826000 + 7 | INT_ADD | V7, V14 | V8 | true | exact under CFG |
| O9 | B1 | ram:0x826000 + 8 | LOAD | V15, V8 | V9 | true | exact under CFG |
| O10 | B1 | ram:0x826000 + 9 | FLOAT_ADD | V4, V9 | V10 | true | exact under CFG |
| O11 | B1 | ram:0x826000 + 10 | RETURN | V17 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_826100:8 | O1 | — |  | yes |
| V2 | SSA output | u_826108:8 | O2 | — |  | yes |
| V3 | SSA output | u_826110:8 | O3 | — |  | yes |
| V4 | SSA output | u_826118:4 | O4 | — |  | yes |
| V5 | SSA output | u_826120:8 | O5 | — |  | yes |
| V6 | SSA output | u_826128:8 | O6 | — |  | yes |
| V7 | SSA output | u_826130:8 | O7 | — |  | yes |
| V8 | SSA output | u_826138:8 | O8 | — |  | yes |
| V9 | SSA output | u_826140:4 | O9 | — |  | yes |
| V10 | SSA output | u_826148:4 | O10 | — |  | yes |
| V11 | local entry | RCX | — | — |  | yes |
| V12 | constant | 0x8:8 | — | 0x8 |  | yes |
| V13 | constant | 0x10:8 | — | 0x10 |  | yes |
| V14 | constant | 0x4:8 | — | 0x4 |  | yes |
| V15 | constant | 0x1:8 | — | 0x1 |  | yes |
| V16 | constant | 0x28:8 | — | 0x28 |  | yes |
| V17 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V11 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 INT_ADD input[0] | V1 | u_826100:8 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_ADD input[0] | V2 | u_826108:8 |
| RCX (register offset 0x8, 8 bytes) | O4 LOAD input[1] | V3 | u_826110:8 |
| RCX (register offset 0x8, 8 bytes) | O5 INT_ADD input[0] | V11 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O6 LOAD input[1] | V5 | u_826120:8 |
| RCX (register offset 0x8, 8 bytes) | O7 INT_ADD input[0] | V6 | u_826128:8 |
| RCX (register offset 0x8, 8 bytes) | O8 INT_ADD input[0] | V7 | u_826130:8 |
| RCX (register offset 0x8, 8 bytes) | O9 LOAD input[1] | V8 | u_826138:8 |
| RCX (register offset 0x8, 8 bytes) | O10 FLOAT_ADD input[0] | V4 | u_826118:4 |
| RCX (register offset 0x8, 8 bytes) | O10 FLOAT_ADD input[1] | V9 | u_826140:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O4 | LOAD | V3 | V4 | 4 | none observed | no |
| M2 | O6 | LOAD | V5 | V6 | 8 | M1 | no |
| M3 | O9 | LOAD | V8 | V9 | 4 | M2 | no |

## Function s1_9_call_embedded_transform

Entry: ram:0x826100; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void call_on_embedded(fx_TransformOwner *owner) {
    fx_use_transform((fx_Transform *)((unsigned char *)owner + 0x08));
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x826100 | 0 | INT_ADD | u_826200:8 | RCX, 0x8:8 |
| ram:0x826101 | 0 | COPY | RCX | u_826200:8 |
| ram:0x826102 | 0 | CALL | — | 0x826200:8 |
| ram:0x826103 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x826100 … ram:0x826102\nops=3"]
F1_B2["B2\nram:0x826103 … ram:0x826103\nops=1"]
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
F1_V2["V2 SSA output\nRCX"]
F1_V3["V3 local entry\nRCX"]
class F1_V3 entryPoint;
F1_V4["V4 constant\n0x8:8\n0x8"]
class F1_V4 constantValue;
F1_V5["V5 constant\n0x826200:8\n0x826200"]
class F1_V5 constantValue;
F1_V6["V6 constant\n0x0:8\n0x0"]
class F1_V6 constantValue;
F1_O1["O1 INT_ADD\nB1"]
F1_O2["O2 COPY\nB1"]
F1_O3["O3 CALL\nB1"]
F1_O4["O4 RETURN\nB2"]
F1_V3 -->|input 0| F1_O1
F1_V4 -->|input 1| F1_O1
F1_O1 -->|writes u_826200:8 / input 0| F1_O2
F1_O2 -->|writes RCX| F1_V2
F1_V5 -->|input 0| F1_O3
F1_V6 -->|input 0| F1_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x826100 + 0 | INT_ADD | V3, V4 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x826101 + 0 | COPY | V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x826102 + 0 | CALL | V5 | — | true | exact under CFG |
| O4 | B2 | ram:0x826103 + 0 | RETURN | V6 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_826200:8 | O1 | — |  | yes |
| V2 | SSA output | RCX | O2 | — |  | yes |
| V3 | local entry | RCX | — | — |  | yes |
| V4 | constant | 0x8:8 | — | 0x8 |  | yes |
| V5 | constant | 0x826200:8 | — | 0x826200 |  | yes |
| V6 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V3 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 COPY input[0] | V1 | u_826200:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| s1_9_call_embedded_transform@ram:8544512/g:2/call:8544514:0 | 0 | O3 | V5 | 0x826200 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function s1_9_transform_reader

Entry: ram:0x826200; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void fx_use_transform(fx_Transform *transform) {
    float field_value = *(float *)((unsigned char *)transform + 0x10);
    (void)(field_value + field_value);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x826200 | 0 | INT_ADD | u_826300:8 | RCX, 0x10:8 |
| ram:0x826200 | 1 | LOAD | u_826308:4 | 0x1:8, u_826300:8 |
| ram:0x826200 | 2 | FLOAT_ADD | u_826310:4 | u_826308:4, u_826308:4 |
| ram:0x826200 | 3 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x826200 … ram:0x826200\nops=4"]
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
F2_V3["V3 SSA output\nu_826310:4"]
F2_V4["V4 local entry\nRCX"]
class F2_V4 entryPoint;
F2_V5["V5 constant\n0x10:8\n0x10"]
class F2_V5 constantValue;
F2_V6["V6 constant\n0x1:8\n0x1"]
class F2_V6 constantValue;
F2_V7["V7 constant\n0x0:8\n0x0"]
class F2_V7 constantValue;
F2_O1["O1 INT_ADD\nB1"]
F2_O2["O2 LOAD\nB1"]
class F2_O2 loadStoreOperation;
F2_O3["O3 FLOAT_ADD\nB1"]
F2_O4["O4 RETURN\nB1"]
F2_V4 -->|input 0| F2_O1
F2_V5 -->|input 1| F2_O1
F2_V6 -->|input 0| F2_O2
F2_O1 -->|writes u_826300:8 / input 1| F2_O2
F2_O2 -->|writes u_826308:4 / input 0| F2_O3
F2_O2 -->|writes u_826308:4 / input 1| F2_O3
F2_O3 -->|writes u_826310:4| F2_V3
F2_V7 -->|input 0| F2_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x826200 + 0 | INT_ADD | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x826200 + 1 | LOAD | V6, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x826200 + 2 | FLOAT_ADD | V2, V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x826200 + 3 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_826300:8 | O1 | — |  | yes |
| V2 | SSA output | u_826308:4 | O2 | — |  | yes |
| V3 | SSA output | u_826310:4 | O3 | — |  | yes |
| V4 | local entry | RCX | — | — |  | yes |
| V5 | constant | 0x10:8 | — | 0x10 |  | yes |
| V6 | constant | 0x1:8 | — | 0x1 |  | yes |
| V7 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V4 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_826300:8 |
| RCX (register offset 0x8, 8 bytes) | O3 FLOAT_ADD input[0] | V2 | u_826308:4 |
| RCX (register offset 0x8, 8 bytes) | O3 FLOAT_ADD input[1] | V2 | u_826308:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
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

### Traversal 1: s1_9_embedded_pointer_reader / V6 SSA output / u_826128:8

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **8**; nodes: **7**; edges: **6**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V5(["s1_9_embedded_pointer_reader / V5 SSA output<br/>u_826120:8<br/>def O5"])
F0_V6(("s1_9_embedded_pointer_reader / V6 SSA output<br/>u_826128:8<br/>def O6<br/>[TRAVERSAL ORIGIN]"))
class F0_V6 traversalOrigin;
F0_V11(["s1_9_embedded_pointer_reader / V11 local entry<br/>RCX"])
class F0_V11 entryPoint;
F0_V15(["s1_9_embedded_pointer_reader / V15 constant<br/>0x1:8<br/>0x1"])
class F0_V15 constantValue;
F0_V16(["s1_9_embedded_pointer_reader / V16 constant<br/>0x28:8<br/>0x28"])
class F0_V16 constantValue;
F0_O5["s1_9_embedded_pointer_reader / O5 INT_ADD<br/>ram:0x826000<br/>writes u_826120:8<br/>inputs RCX, 0x28:8"]
F0_O6["s1_9_embedded_pointer_reader / O6 LOAD<br/>ram:0x826000<br/>writes u_826128:8<br/>inputs 0x1:8, u_826120:8"]
class F0_O6 loadStoreOperation;
F0_O6 -->|address / must| F0_V5
F0_O5 -->|value / def-use / must| F0_V11
F0_O6 -->|value / def-use / must| F0_V15
F0_O5 -->|value / def-use / must| F0_V16
F0_V5 -->|value / def-use / must| F0_O5
F0_V6 -->|value / def-use / must| F0_O6
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V6_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V6_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **9**; nodes: **9**; edges: **8**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V6(("s1_9_embedded_pointer_reader / V6 SSA output<br/>u_826128:8<br/>def O6<br/>[TRAVERSAL ORIGIN]"))
class F0_V6 traversalOrigin;
F0_V7(["s1_9_embedded_pointer_reader / V7 SSA output<br/>u_826130:8<br/>def O7"])
F0_V8(["s1_9_embedded_pointer_reader / V8 SSA output<br/>u_826138:8<br/>def O8"])
F0_V9(["s1_9_embedded_pointer_reader / V9 SSA output<br/>u_826140:4<br/>def O9"])
F0_V10(["s1_9_embedded_pointer_reader / V10 SSA output<br/>u_826148:4<br/>def O10"])
F0_O7["s1_9_embedded_pointer_reader / O7 INT_ADD<br/>ram:0x826000<br/>writes u_826130:8<br/>inputs u_826128:8, 0x10:8"]
F0_O8["s1_9_embedded_pointer_reader / O8 INT_ADD<br/>ram:0x826000<br/>writes u_826138:8<br/>inputs u_826130:8, 0x4:8"]
F0_O9["s1_9_embedded_pointer_reader / O9 LOAD<br/>ram:0x826000<br/>writes u_826140:4<br/>inputs 0x1:8, u_826138:8"]
class F0_O9 loadStoreOperation;
F0_O10["s1_9_embedded_pointer_reader / O10 FLOAT_ADD<br/>ram:0x826000<br/>writes u_826148:4<br/>inputs u_826118:4, u_826140:4"]
F0_V6 -->|value / def-use / must| F0_O7
F0_V7 -->|value / def-use / must| F0_O8
F0_V8 -->|address / must| F0_O9
F0_V9 -->|value / def-use / must| F0_O10
F0_O7 -->|value / def-use / must| F0_V7
F0_O8 -->|value / def-use / must| F0_V8
F0_O9 -->|value / def-use / must| F0_V9
F0_O10 -->|value / def-use / must| F0_V10
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 2: s1_9_call_embedded_transform / V1 SSA output / u_826200:8

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **5**; nodes: **4**; edges: **3**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V1(("s1_9_call_embedded_transform / V1 SSA output<br/>u_826200:8<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F1_V1 traversalOrigin;
F1_V3(["s1_9_call_embedded_transform / V3 local entry<br/>RCX"])
class F1_V3 entryPoint;
F1_V4(["s1_9_call_embedded_transform / V4 constant<br/>0x8:8<br/>0x8"])
class F1_V4 constantValue;
F1_O1["s1_9_call_embedded_transform / O1 INT_ADD<br/>ram:0x826100<br/>writes u_826200:8<br/>inputs RCX, 0x8:8"]
F1_O1 -->|value / def-use / must| F1_V3
F1_O1 -->|value / def-use / must| F1_V4
F1_V1 -->|value / def-use / must| F1_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F1_V1_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V1_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **11**; nodes: **10**; edges: **9**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V1(("s1_9_call_embedded_transform / V1 SSA output<br/>u_826200:8<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F1_V1 traversalOrigin;
F1_V2(["s1_9_call_embedded_transform / V2 SSA output<br/>RCX<br/>def O2"])
F1_O2["s1_9_call_embedded_transform / O2 COPY<br/>ram:0x826101<br/>writes RCX<br/>inputs u_826200:8"]
F2_V1(["s1_9_transform_reader / V1 SSA output<br/>u_826300:8<br/>def O1"])
F2_V2(["s1_9_transform_reader / V2 SSA output<br/>u_826308:4<br/>def O2"])
F2_V3(["s1_9_transform_reader / V3 SSA output<br/>u_826310:4<br/>def O3"])
F2_V4(["s1_9_transform_reader / V4 local entry<br/>RCX"])
class F2_V4 entryPoint;
F2_O1["s1_9_transform_reader / O1 INT_ADD<br/>ram:0x826200<br/>writes u_826300:8<br/>inputs RCX, 0x10:8"]
F2_O2["s1_9_transform_reader / O2 LOAD<br/>ram:0x826200<br/>writes u_826308:4<br/>inputs 0x1:8, u_826300:8"]
class F2_O2 loadStoreOperation;
F2_O3["s1_9_transform_reader / O3 FLOAT_ADD<br/>ram:0x826200<br/>writes u_826310:4<br/>inputs u_826308:4, u_826308:4"]
F1_V1 -->|value / def-use / must| F1_O2
F1_V2 -.->|call input / may / call chain s1_9_call_embedded_transform@ram:8544512/g:2/call:8544514:0| F2_V4
F1_O2 -->|value / def-use / must| F1_V2
F2_V1 -->|address / must / call chain s1_9_call_embedded_transform@ram:8544512/g:2/call:8544514:0| F2_O2
F2_V2 -->|value / def-use / must / call chain s1_9_call_embedded_transform@ram:8544512/g:2/call:8544514:0| F2_O3
F2_V4 -->|value / def-use / must / call chain s1_9_call_embedded_transform@ram:8544512/g:2/call:8544514:0| F2_O1
F2_O1 -->|value / def-use / must / call chain s1_9_call_embedded_transform@ram:8544512/g:2/call:8544514:0| F2_V1
F2_O2 -->|value / def-use / must / call chain s1_9_call_embedded_transform@ram:8544512/g:2/call:8544514:0| F2_V2
F2_O3 -->|value / def-use / must / call chain s1_9_call_embedded_transform@ram:8544512/g:2/call:8544514:0| F2_V3
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

