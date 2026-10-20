# Global DFG Integration Report: S1_16GenericHelperAndPhiKeepOriginsSeparate

Distinct same-shaped Account and Car origins each have a typed +0x10 read and also reach one untyped helper through two callsites and a separate PHI-selected call. The model retains separate owner views with one deduplicated observed layout shape, while all traversal routes preserve their caller and invocation contexts. Compatible layout does not prove SameType or SameObject.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["s1_16_generic_field_reader<br/>ram:0xa43000"])
CALL_F1(["s1_16_account_use<br/>ram:0xa43040"])
CALL_F2(["s1_16_car_use<br/>ram:0xa43080"])
CALL_F3(["s1_16_two_object_helper_dispatch<br/>ram:0xa43100"])
CALL_F4(["s1_16_phi_object_helper_dispatch<br/>ram:0xa43200"])
CALL_F3 -->|O3 at ram:0xa43101 / direct| CALL_F1
CALL_F3 -->|O5 at ram:0xa43103 / direct| CALL_F2
CALL_F3 -->|O7 at ram:0xa43105 / direct| CALL_F0
CALL_F3 -->|O9 at ram:0xa43107 / direct| CALL_F0
CALL_F4 -->|O8 at ram:0xa43221 / direct| CALL_F0
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
class CALL_F3 reportFunction;
class CALL_F4 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v20-7665a832c99bbaef1d5f7d0111b5263334313c1711cfb2a8b624271f593864a1` (epoch 1) pinned to Global DFG target revision 1. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| s1_16_generic_field_reader | none | no | none |
| s1_16_account_use | none | no | none |
| s1_16_car_use | none | no | none |
| s1_16_two_object_helper_dispatch | none | no | none |
| s1_16_phi_object_helper_dispatch | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| s1_16_generic_field_reader | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| s1_16_account_use | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| s1_16_car_use | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| s1_16_two_object_helper_dispatch | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| s1_16_phi_object_helper_dispatch | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| s1_16_generic_field_reader | ram:0xa43000 | 1 | 4 | 7 | 0 | 1 | yes |
| s1_16_account_use | ram:0xa43040 | 1 | 4 | 7 | 0 | 1 | yes |
| s1_16_car_use | ram:0xa43080 | 1 | 4 | 7 | 0 | 1 | yes |
| s1_16_two_object_helper_dispatch | ram:0xa43100 | 5 | 10 | 11 | 4 | 0 | yes |
| s1_16_phi_object_helper_dispatch | ram:0xa43200 | 5 | 9 | 13 | 1 | 0 | yes |

## Query observations

- The call-input resolver binds the pair dispatch's first call to RCX and its second call to the exact COPY of RDX; the helper entry itself is reused rather than cloned.
- The PHI fixture retains two distinct incoming CFG edges and a callsite-specific helper traversal.

### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| s1_16_two_object_helper_dispatch@ram:10760448/g:4/call:10760449:0 | s1_16_account_use | `RCX` | No direct callee LOAD supplied | local entry (`register:0x8:8`): ImplicitEntryRef; no persistent local node | No exact caller STORE in query provenance | complete |
| s1_16_two_object_helper_dispatch@ram:10760448/g:4/call:10760451:0 | s1_16_car_use | `RCX` | No direct callee LOAD supplied | s1_16_two_object_helper_dispatch SSA output V3 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |
| s1_16_two_object_helper_dispatch@ram:10760448/g:4/call:10760453:0 | s1_16_generic_field_reader | `RCX` | No direct callee LOAD supplied | s1_16_two_object_helper_dispatch SSA output V4 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |
| s1_16_two_object_helper_dispatch@ram:10760448/g:4/call:10760455:0 | s1_16_generic_field_reader | `RCX` | No direct callee LOAD supplied | s1_16_two_object_helper_dispatch SSA output V5 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |
| s1_16_phi_object_helper_dispatch@ram:10760704/g:5/call:10760737:0 | s1_16_generic_field_reader | `RCX` | No direct callee LOAD supplied | s1_16_phi_object_helper_dispatch SSA output V4 (`RCX`): local SSA value when `((true && register:64:8 != const:1:8) \|\| (true && register:64:8 == const:1:8))` | No exact caller STORE in query provenance | complete |

## Function s1_16_generic_field_reader

Entry: ram:0xa43000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct fx_DecoyAccount { unsigned long long id; unsigned int state; unsigned int pad; unsigned long long balance; };
struct fx_DecoyCar { unsigned long long id; unsigned int state; unsigned int pad; unsigned long long mileage; };
unsigned long long fx_generic_print(void *p) {
    return *(unsigned long long *)((unsigned char *)p + 0x10);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa43000 | 0 | INT_ADD | u_a43100:8 | RCX, 0x10:8 |
| ram:0xa43001 | 0 | LOAD | u_a43108:8 | 0x1:8, u_a43100:8 |
| ram:0xa43002 | 0 | COPY | RAX | u_a43108:8 |
| ram:0xa43003 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xa43000 … ram:0xa43003\nops=4"]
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
F0_V3["V3 SSA output\nRAX"]
F0_V4["V4 local entry\nRCX"]
class F0_V4 entryPoint;
F0_V5["V5 constant\n0x10:8\n0x10"]
class F0_V5 constantValue;
F0_V6["V6 constant\n0x1:8\n0x1"]
class F0_V6 constantValue;
F0_V7["V7 constant\n0x0:8\n0x0"]
class F0_V7 constantValue;
F0_O1["O1 INT_ADD\nB1"]
F0_O2["O2 LOAD\nB1"]
class F0_O2 loadStoreOperation;
F0_O3["O3 COPY\nB1"]
F0_O4["O4 RETURN\nB1"]
F0_V4 -->|input 0| F0_O1
F0_V5 -->|input 1| F0_O1
F0_V6 -->|input 0| F0_O2
F0_O1 -->|writes u_a43100:8 / input 1| F0_O2
F0_O2 -->|writes u_a43108:8 / input 0| F0_O3
F0_O3 -->|writes RAX| F0_V3
F0_V7 -->|input 0| F0_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa43000 + 0 | INT_ADD | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xa43001 + 0 | LOAD | V6, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xa43002 + 0 | COPY | V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xa43003 + 0 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_a43100:8 | O1 | — |  | yes |
| V2 | SSA output | u_a43108:8 | O2 | — |  | yes |
| V3 | SSA output | RAX | O3 | — |  | yes |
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
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_a43100:8 |
| RCX (register offset 0x8, 8 bytes) | O3 COPY input[0] | V2 | u_a43108:8 |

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
| M1 | O2 | LOAD | V1 | V2 | 8 | none observed | no |

## Function s1_16_account_use

Entry: ram:0xa43040; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct fx_DecoyAccount { unsigned long long id; unsigned int state; unsigned int pad; unsigned long long balance; };
unsigned long long fx_account_use(struct fx_DecoyAccount *a) {
    return a->balance;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa43040 | 0 | INT_ADD | u_a43140:8 | RCX, 0x10:8 |
| ram:0xa43041 | 0 | LOAD | u_a43148:8 | 0x1:8, u_a43140:8 |
| ram:0xa43042 | 0 | COPY | RAX | u_a43148:8 |
| ram:0xa43043 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0xa43040 … ram:0xa43043\nops=4"]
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
F1_V3["V3 SSA output\nRAX"]
F1_V4["V4 local entry\nRCX"]
class F1_V4 entryPoint;
F1_V5["V5 constant\n0x10:8\n0x10"]
class F1_V5 constantValue;
F1_V6["V6 constant\n0x1:8\n0x1"]
class F1_V6 constantValue;
F1_V7["V7 constant\n0x0:8\n0x0"]
class F1_V7 constantValue;
F1_O1["O1 INT_ADD\nB1"]
F1_O2["O2 LOAD\nB1"]
class F1_O2 loadStoreOperation;
F1_O3["O3 COPY\nB1"]
F1_O4["O4 RETURN\nB1"]
F1_V4 -->|input 0| F1_O1
F1_V5 -->|input 1| F1_O1
F1_V6 -->|input 0| F1_O2
F1_O1 -->|writes u_a43140:8 / input 1| F1_O2
F1_O2 -->|writes u_a43148:8 / input 0| F1_O3
F1_O3 -->|writes RAX| F1_V3
F1_V7 -->|input 0| F1_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa43040 + 0 | INT_ADD | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xa43041 + 0 | LOAD | V6, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xa43042 + 0 | COPY | V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xa43043 + 0 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_a43140:8 | O1 | — |  | yes |
| V2 | SSA output | u_a43148:8 | O2 | — |  | yes |
| V3 | SSA output | RAX | O3 | — |  | yes |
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
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_a43140:8 |
| RCX (register offset 0x8, 8 bytes) | O3 COPY input[0] | V2 | u_a43148:8 |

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
| M1 | O2 | LOAD | V1 | V2 | 8 | none observed | no |

## Function s1_16_car_use

Entry: ram:0xa43080; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct fx_DecoyCar { unsigned long long id; unsigned int state; unsigned int pad; unsigned long long mileage; };
unsigned long long fx_car_use(struct fx_DecoyCar *c) {
    return c->mileage;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa43080 | 0 | INT_ADD | u_a43180:8 | RCX, 0x10:8 |
| ram:0xa43081 | 0 | LOAD | u_a43188:8 | 0x1:8, u_a43180:8 |
| ram:0xa43082 | 0 | COPY | RAX | u_a43188:8 |
| ram:0xa43083 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0xa43080 … ram:0xa43083\nops=4"]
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
F2_V3["V3 SSA output\nRAX"]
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
F2_O3["O3 COPY\nB1"]
F2_O4["O4 RETURN\nB1"]
F2_V4 -->|input 0| F2_O1
F2_V5 -->|input 1| F2_O1
F2_V6 -->|input 0| F2_O2
F2_O1 -->|writes u_a43180:8 / input 1| F2_O2
F2_O2 -->|writes u_a43188:8 / input 0| F2_O3
F2_O3 -->|writes RAX| F2_V3
F2_V7 -->|input 0| F2_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa43080 + 0 | INT_ADD | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xa43081 + 0 | LOAD | V6, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xa43082 + 0 | COPY | V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xa43083 + 0 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_a43180:8 | O1 | — |  | yes |
| V2 | SSA output | u_a43188:8 | O2 | — |  | yes |
| V3 | SSA output | RAX | O3 | — |  | yes |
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
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_a43180:8 |
| RCX (register offset 0x8, 8 bytes) | O3 COPY input[0] | V2 | u_a43188:8 |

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
| M1 | O2 | LOAD | V1 | V2 | 8 | none observed | no |

## Function s1_16_two_object_helper_dispatch

Entry: ram:0xa43100; local graph revision: 4; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct fx_DecoyAccount { unsigned long long id; unsigned int state; unsigned int pad; unsigned long long balance; };
struct fx_DecoyCar { unsigned long long id; unsigned int state; unsigned int pad; unsigned long long mileage; };
unsigned long long fx_account_use(struct fx_DecoyAccount *a);
unsigned long long fx_car_use(struct fx_DecoyCar *c);
unsigned long long fx_generic_print(void *p);
void fx_decoy_dispatch(struct fx_DecoyAccount *a, struct fx_DecoyCar *c) {
    fx_account_use(a);
    fx_car_use(c);
    fx_generic_print(a);
    fx_generic_print(c);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa43100 | 0 | COPY | u_a43200:8 | RCX |
| ram:0xa43100 | 1 | COPY | u_a43208:8 | RDX |
| ram:0xa43101 | 0 | CALL | — | 0xa43040:8 |
| ram:0xa43102 | 0 | COPY | RCX | u_a43208:8 |
| ram:0xa43103 | 0 | CALL | — | 0xa43080:8 |
| ram:0xa43104 | 0 | COPY | RCX | u_a43200:8 |
| ram:0xa43105 | 0 | CALL | — | 0xa43000:8 |
| ram:0xa43106 | 0 | COPY | RCX | u_a43208:8 |
| ram:0xa43107 | 0 | CALL | — | 0xa43000:8 |
| ram:0xa43108 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F3_ENTRY([function entry])
F3_B1["B1\nram:0xa43100 … ram:0xa43101\nops=3"]
F3_B2["B2\nram:0xa43102 … ram:0xa43103\nops=2"]
F3_B3["B3\nram:0xa43104 … ram:0xa43105\nops=2"]
F3_B4["B4\nram:0xa43106 … ram:0xa43107\nops=2"]
F3_B5["B5\nram:0xa43108 … ram:0xa43108\nops=1"]
F3_ENTRY -->|entry e1| F3_B1
F3_B1 -->|e2 unconditional / in-slot 0| F3_B2
F3_B2 -->|e3 unconditional / in-slot 0| F3_B3
F3_B3 -->|e4 unconditional / in-slot 0| F3_B4
F3_B4 -->|e5 unconditional / in-slot 0| F3_B5
class F3_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B2 | 0 | unconditional | true | no |
| e3 | B2 | 0 | B3 | 0 | unconditional | true | no |
| e4 | B3 | 0 | B4 | 0 | unconditional | true | no |
| e5 | B4 | 0 | B5 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F3_V3["V3 SSA output\nRCX"]
F3_V4["V4 SSA output\nRCX"]
F3_V5["V5 SSA output\nRCX"]
F3_V6["V6 local entry\nRCX"]
class F3_V6 entryPoint;
F3_V7["V7 local entry\nRDX"]
class F3_V7 entryPoint;
F3_V8["V8 constant\n0xa43040:8\n0xa43040"]
class F3_V8 constantValue;
F3_V9["V9 constant\n0xa43080:8\n0xa43080"]
class F3_V9 constantValue;
F3_V10["V10 constant\n0xa43000:8\n0xa43000"]
class F3_V10 constantValue;
F3_V11["V11 constant\n0x0:8\n0x0"]
class F3_V11 constantValue;
F3_O1["O1 COPY\nB1"]
F3_O2["O2 COPY\nB1"]
F3_O3["O3 CALL\nB1"]
F3_O4["O4 COPY\nB2"]
F3_O5["O5 CALL\nB2"]
F3_O6["O6 COPY\nB3"]
F3_O7["O7 CALL\nB3"]
F3_O8["O8 COPY\nB4"]
F3_O9["O9 CALL\nB4"]
F3_O10["O10 RETURN\nB5"]
F3_V6 -->|input 0| F3_O1
F3_V7 -->|input 0| F3_O2
F3_V8 -->|input 0| F3_O3
F3_O2 -->|writes u_a43208:8 / input 0| F3_O4
F3_O4 -->|writes RCX| F3_V3
F3_V9 -->|input 0| F3_O5
F3_O1 -->|writes u_a43200:8 / input 0| F3_O6
F3_O6 -->|writes RCX| F3_V4
F3_V10 -->|input 0| F3_O7
F3_O2 -->|writes u_a43208:8 / input 0| F3_O8
F3_O8 -->|writes RCX| F3_V5
F3_V10 -->|input 0| F3_O9
F3_V11 -->|input 0| F3_O10
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa43100 + 0 | COPY | V6 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xa43100 + 1 | COPY | V7 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xa43101 + 0 | CALL | V8 | — | true | exact under CFG |
| O4 | B2 | ram:0xa43102 + 0 | COPY | V2 | V3 | true | exact under CFG |
| O5 | B2 | ram:0xa43103 + 0 | CALL | V9 | — | true | exact under CFG |
| O6 | B3 | ram:0xa43104 + 0 | COPY | V1 | V4 | true | exact under CFG |
| O7 | B3 | ram:0xa43105 + 0 | CALL | V10 | — | true | exact under CFG |
| O8 | B4 | ram:0xa43106 + 0 | COPY | V2 | V5 | true | exact under CFG |
| O9 | B4 | ram:0xa43107 + 0 | CALL | V10 | — | true | exact under CFG |
| O10 | B5 | ram:0xa43108 + 0 | RETURN | V11 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_a43200:8 | O1 | — |  | yes |
| V2 | SSA output | u_a43208:8 | O2 | — |  | yes |
| V3 | SSA output | RCX | O4 | — |  | yes |
| V4 | SSA output | RCX | O6 | — |  | yes |
| V5 | SSA output | RCX | O8 | — |  | yes |
| V6 | local entry | RCX | — | — |  | yes |
| V7 | local entry | RDX | — | — |  | yes |
| V8 | constant | 0xa43040:8 | — | 0xa43040 |  | yes |
| V9 | constant | 0xa43080:8 | — | 0xa43080 |  | yes |
| V10 | constant | 0xa43000:8 | — | 0xa43000 |  | yes |
| V11 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 COPY input[0] | V6 | RCX (register offset 0x8, 8 bytes) |
| RDX (register offset 0x10, 8 bytes) | O2 COPY input[0] | V7 | RDX (register offset 0x10, 8 bytes) |
| RDX (register offset 0x10, 8 bytes) | O4 COPY input[0] | V2 | u_a43208:8 |
| RCX (register offset 0x8, 8 bytes) | O6 COPY input[0] | V1 | u_a43200:8 |
| RDX (register offset 0x10, 8 bytes) | O8 COPY input[0] | V2 | u_a43208:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RDX (register offset 0x10, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| s1_16_two_object_helper_dispatch@ram:10760448/g:4/call:10760449:0 | 0 | O3 | V8 | 0xa43040 | virtual target/effect relation resolved at query time |
| s1_16_two_object_helper_dispatch@ram:10760448/g:4/call:10760451:0 | 0 | O5 | V9 | 0xa43080 | virtual target/effect relation resolved at query time |
| s1_16_two_object_helper_dispatch@ram:10760448/g:4/call:10760453:0 | 0 | O7 | V10 | 0xa43000 | virtual target/effect relation resolved at query time |
| s1_16_two_object_helper_dispatch@ram:10760448/g:4/call:10760455:0 | 0 | O9 | V10 | 0xa43000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function s1_16_phi_object_helper_dispatch

Entry: ram:0xa43200; local graph revision: 5; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct fx_DecoyAccount;
struct fx_DecoyCar;
unsigned long long fx_generic_print(void *p);
void fx_decoy_phi_dispatch(struct fx_DecoyAccount *a, struct fx_DecoyCar *c, bool select_car) {
    void *selected = select_car ? (void *)c : (void *)a;
    fx_generic_print(selected);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa43200 | 0 | INT_EQUAL | u_a43300:1 | R8, 0x1:8 |
| ram:0xa43200 | 1 | CBRANCH | — | 0xa43210:8, u_a43300:1 |
| ram:0xa43201 | 0 | COPY | u_a43308:8 | RCX |
| ram:0xa43201 | 1 | BRANCH | — | 0xa43220:8 |
| ram:0xa43210 | 0 | COPY | u_a43308:8 | RDX |
| ram:0xa43210 | 1 | BRANCH | — | 0xa43220:8 |
| ram:0xa43220 | 0 | COPY | RCX | u_a43308:8 |
| ram:0xa43221 | 0 | CALL | — | 0xa43000:8 |
| ram:0xa43222 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F4_ENTRY([function entry])
F4_B1["B1\nram:0xa43200 … ram:0xa43200\nops=2"]
F4_B2["B2\nram:0xa43201 … ram:0xa43201\nops=2"]
F4_B3["B3\nram:0xa43210 … ram:0xa43210\nops=2"]
F4_B4["B4\nram:0xa43220 … ram:0xa43221\nops=2"]
F4_B5["B5\nram:0xa43222 … ram:0xa43222\nops=1"]
F4_ENTRY -->|entry e1| F4_B1
F4_B1 -->|e2 taken / in-slot 0| F4_B3
F4_B1 -->|e3 fallthrough / in-slot 0| F4_B2
F4_B2 -->|e4 unconditional / in-slot 0| F4_B4
F4_B3 -->|e5 unconditional / in-slot 1| F4_B4
F4_B4 -->|e6 unconditional / in-slot 0| F4_B5
class F4_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | R8 == 0x1:8 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | R8 != 0x1:8 | no |
| e4 | B2 | 0 | B4 | 0 | unconditional | true | no |
| e5 | B3 | 0 | B4 | 1 | unconditional | true | no |
| e6 | B4 | 0 | B5 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F4_V4["V4 SSA output\nRCX"]
F4_V5["V5 local entry\nR8"]
class F4_V5 entryPoint;
F4_V6["V6 constant\n0x1:8\n0x1"]
class F4_V6 constantValue;
F4_V7["V7 constant\n0xa43210:8\n0xa43210"]
class F4_V7 constantValue;
F4_V8["V8 local entry\nRCX"]
class F4_V8 entryPoint;
F4_V9["V9 constant\n0xa43220:8\n0xa43220"]
class F4_V9 constantValue;
F4_V10["V10 local entry\nRDX"]
class F4_V10 entryPoint;
F4_V11["V11 PHI\nu_a43308:8"]
F4_V12["V12 constant\n0xa43000:8\n0xa43000"]
class F4_V12 constantValue;
F4_V13["V13 constant\n0x0:8\n0x0"]
class F4_V13 constantValue;
F4_O1["O1 INT_EQUAL\nB1"]
F4_O2["O2 CBRANCH\nB1"]
F4_O3["O3 COPY\nB2"]
F4_O4["O4 BRANCH\nB2"]
F4_O5["O5 COPY\nB3"]
F4_O6["O6 BRANCH\nB3"]
F4_O7["O7 COPY\nB4"]
F4_O8["O8 CALL\nB4"]
F4_O9["O9 RETURN\nB5"]
F4_V5 -->|input 0| F4_O1
F4_V6 -->|input 1| F4_O1
F4_V7 -->|input 0| F4_O2
F4_O1 -->|writes u_a43300:1 / input 1| F4_O2
F4_V8 -->|input 0| F4_O3
F4_V9 -->|input 0| F4_O4
F4_V10 -->|input 0| F4_O5
F4_V9 -->|input 0| F4_O6
F4_V11 -->|input 0| F4_O7
F4_O7 -->|writes RCX| F4_V4
F4_V12 -->|input 0| F4_O8
F4_V13 -->|input 0| F4_O9
F4_O3 -->|writes u_a43308:8 / phi e4 slot 0| F4_V11
F4_O5 -->|writes u_a43308:8 / phi e5 slot 1| F4_V11
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa43200 + 0 | INT_EQUAL | V5, V6 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xa43200 + 1 | CBRANCH | V7, V1 | — | true | exact under CFG |
| O3 | B2 | ram:0xa43201 + 0 | COPY | V8 | V2 | (true && R8 != 0x1:8) | exact under CFG |
| O4 | B2 | ram:0xa43201 + 1 | BRANCH | V9 | — | (true && R8 != 0x1:8) | exact under CFG |
| O5 | B3 | ram:0xa43210 + 0 | COPY | V10 | V3 | (true && R8 == 0x1:8) | exact under CFG |
| O6 | B3 | ram:0xa43210 + 1 | BRANCH | V9 | — | (true && R8 == 0x1:8) | exact under CFG |
| O7 | B4 | ram:0xa43220 + 0 | COPY | V11 | V4 | ((true && R8 != 0x1:8) \|\| (true && R8 == 0x1:8)) | exact under CFG |
| O8 | B4 | ram:0xa43221 + 0 | CALL | V12 | — | ((true && R8 != 0x1:8) \|\| (true && R8 == 0x1:8)) | exact under CFG |
| O9 | B5 | ram:0xa43222 + 0 | RETURN | V13 | — | ((true && R8 != 0x1:8) \|\| (true && R8 == 0x1:8)) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_a43300:1 | O1 | — |  | yes |
| V2 | SSA output | u_a43308:8 | O3 | — |  | yes |
| V3 | SSA output | u_a43308:8 | O5 | — |  | yes |
| V4 | SSA output | RCX | O7 | — |  | yes |
| V5 | local entry | R8 | — | — |  | yes |
| V6 | constant | 0x1:8 | — | 0x1 |  | yes |
| V7 | constant | 0xa43210:8 | — | 0xa43210 |  | yes |
| V8 | local entry | RCX | — | — |  | yes |
| V9 | constant | 0xa43220:8 | — | 0xa43220 |  | yes |
| V10 | local entry | RDX | — | — |  | yes |
| V11 | PHI | u_a43308:8 | — | — | V2 via e4[slot 0], V3 via e5[slot 1] | yes |
| V12 | constant | 0xa43000:8 | — | 0xa43000 |  | yes |
| V13 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| R8 (register offset 0x40, 8 bytes) | O1 INT_EQUAL input[0] | V5 | R8 (register offset 0x40, 8 bytes) |
| R8 (register offset 0x40, 8 bytes) | O2 CBRANCH input[1] | V1 | u_a43300:1 |
| RCX (register offset 0x8, 8 bytes) | O3 COPY input[0] | V8 | RCX (register offset 0x8, 8 bytes) |
| RDX (register offset 0x10, 8 bytes) | O5 COPY input[0] | V10 | RDX (register offset 0x10, 8 bytes) |
| RDX (register offset 0x10, 8 bytes) | O7 COPY input[0] | V11 | u_a43308:8 |
| RCX (register offset 0x8, 8 bytes) | O7 COPY input[0] | V11 | u_a43308:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RDX (register offset 0x10, 8 bytes) | must read | Exact range and 8 byte facts agree |
| R8 (register offset 0x40, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| s1_16_phi_object_helper_dispatch@ram:10760704/g:5/call:10760737:0 | 0 | O8 | V12 | 0xa43000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: s1_16_two_object_helper_dispatch / V6 local entry / RCX

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **2**; nodes: **1**; edges: **0**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F3_V6(("s1_16_two_object_helper_dispatch / V6 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F3_V6 entryPointOrigin;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
F3_V6_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F3_V6_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **31**; nodes: **19**; edges: **18**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V1(["s1_16_account_use / V1 SSA output<br/>u_a43140:8<br/>def O1"])
F1_V2(["s1_16_account_use / V2 SSA output<br/>u_a43148:8<br/>def O2"])
F1_V3(["s1_16_account_use / V3 SSA output<br/>RAX<br/>def O3"])
F1_V4(["s1_16_account_use / V4 local entry<br/>RCX"])
class F1_V4 entryPoint;
F1_O1["s1_16_account_use / O1 INT_ADD<br/>ram:0xa43040<br/>writes u_a43140:8<br/>inputs RCX, 0x10:8"]
F1_O2["s1_16_account_use / O2 LOAD<br/>ram:0xa43041<br/>writes u_a43148:8<br/>inputs 0x1:8, u_a43140:8"]
class F1_O2 loadStoreOperation;
F1_O3["s1_16_account_use / O3 COPY<br/>ram:0xa43042<br/>writes RAX<br/>inputs u_a43148:8"]
F0_V1(["s1_16_generic_field_reader / V1 SSA output<br/>u_a43100:8<br/>def O1"])
F0_V2(["s1_16_generic_field_reader / V2 SSA output<br/>u_a43108:8<br/>def O2"])
F0_V3(["s1_16_generic_field_reader / V3 SSA output<br/>RAX<br/>def O3"])
F0_V4(["s1_16_generic_field_reader / V4 local entry<br/>RCX"])
class F0_V4 entryPoint;
F0_O1["s1_16_generic_field_reader / O1 INT_ADD<br/>ram:0xa43000<br/>writes u_a43100:8<br/>inputs RCX, 0x10:8"]
F0_O2["s1_16_generic_field_reader / O2 LOAD<br/>ram:0xa43001<br/>writes u_a43108:8<br/>inputs 0x1:8, u_a43100:8"]
class F0_O2 loadStoreOperation;
F0_O3["s1_16_generic_field_reader / O3 COPY<br/>ram:0xa43002<br/>writes RAX<br/>inputs u_a43108:8"]
F3_V1(["s1_16_two_object_helper_dispatch / V1 SSA output<br/>u_a43200:8<br/>def O1"])
F3_V4(["s1_16_two_object_helper_dispatch / V4 SSA output<br/>RCX<br/>def O6"])
F3_V6(("s1_16_two_object_helper_dispatch / V6 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F3_V6 entryPointOrigin;
F3_O1["s1_16_two_object_helper_dispatch / O1 COPY<br/>ram:0xa43100<br/>writes u_a43200:8<br/>inputs RCX"]
F3_O6["s1_16_two_object_helper_dispatch / O6 COPY<br/>ram:0xa43104<br/>writes RCX<br/>inputs u_a43200:8"]
F1_V1 -->|address / must / call chain s1_16_two_object_helper_dispatch@ram:10760448/g:4/call:10760449:0| F1_O2
F1_V2 -->|value / def-use / must / call chain s1_16_two_object_helper_dispatch@ram:10760448/g:4/call:10760449:0| F1_O3
F1_V4 -->|value / def-use / must / call chain s1_16_two_object_helper_dispatch@ram:10760448/g:4/call:10760449:0| F1_O1
F1_O1 -->|value / def-use / must / call chain s1_16_two_object_helper_dispatch@ram:10760448/g:4/call:10760449:0| F1_V1
F1_O2 -->|value / def-use / must / call chain s1_16_two_object_helper_dispatch@ram:10760448/g:4/call:10760449:0| F1_V2
F1_O3 -->|value / def-use / must / call chain s1_16_two_object_helper_dispatch@ram:10760448/g:4/call:10760449:0| F1_V3
F0_V1 -->|address / must / call chain s1_16_two_object_helper_dispatch@ram:10760448/g:4/call:10760453:0| F0_O2
F0_V2 -->|value / def-use / must / call chain s1_16_two_object_helper_dispatch@ram:10760448/g:4/call:10760453:0| F0_O3
F0_V4 -->|value / def-use / must / call chain s1_16_two_object_helper_dispatch@ram:10760448/g:4/call:10760453:0| F0_O1
F0_O1 -->|value / def-use / must / call chain s1_16_two_object_helper_dispatch@ram:10760448/g:4/call:10760453:0| F0_V1
F0_O2 -->|value / def-use / must / call chain s1_16_two_object_helper_dispatch@ram:10760448/g:4/call:10760453:0| F0_V2
F0_O3 -->|value / def-use / must / call chain s1_16_two_object_helper_dispatch@ram:10760448/g:4/call:10760453:0| F0_V3
F3_V1 -->|value / def-use / must| F3_O6
F3_V4 -.->|call input / may / call chain s1_16_two_object_helper_dispatch@ram:10760448/g:4/call:10760453:0| F0_V4
F3_V6 -.->|call input / may / call chain s1_16_two_object_helper_dispatch@ram:10760448/g:4/call:10760449:0| F1_V4
F3_V6 -->|value / def-use / must| F3_O1
F3_O1 -->|value / def-use / must| F3_V1
F3_O6 -->|value / def-use / must| F3_V4
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 2: s1_16_two_object_helper_dispatch / V7 local entry / RDX

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **2**; nodes: **1**; edges: **0**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F3_V7(("s1_16_two_object_helper_dispatch / V7 local entry<br/>RDX<br/>[TRAVERSAL ORIGIN]"))
class F3_V7 entryPointOrigin;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
F3_V7_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F3_V7_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **36**; nodes: **21**; edges: **20**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V1(["s1_16_car_use / V1 SSA output<br/>u_a43180:8<br/>def O1"])
F2_V2(["s1_16_car_use / V2 SSA output<br/>u_a43188:8<br/>def O2"])
F2_V3(["s1_16_car_use / V3 SSA output<br/>RAX<br/>def O3"])
F2_V4(["s1_16_car_use / V4 local entry<br/>RCX"])
class F2_V4 entryPoint;
F2_O1["s1_16_car_use / O1 INT_ADD<br/>ram:0xa43080<br/>writes u_a43180:8<br/>inputs RCX, 0x10:8"]
F2_O2["s1_16_car_use / O2 LOAD<br/>ram:0xa43081<br/>writes u_a43188:8<br/>inputs 0x1:8, u_a43180:8"]
class F2_O2 loadStoreOperation;
F2_O3["s1_16_car_use / O3 COPY<br/>ram:0xa43082<br/>writes RAX<br/>inputs u_a43188:8"]
F0_V1(["s1_16_generic_field_reader / V1 SSA output<br/>u_a43100:8<br/>def O1"])
F0_V2(["s1_16_generic_field_reader / V2 SSA output<br/>u_a43108:8<br/>def O2"])
F0_V3(["s1_16_generic_field_reader / V3 SSA output<br/>RAX<br/>def O3"])
F0_V4(["s1_16_generic_field_reader / V4 local entry<br/>RCX"])
class F0_V4 entryPoint;
F0_O1["s1_16_generic_field_reader / O1 INT_ADD<br/>ram:0xa43000<br/>writes u_a43100:8<br/>inputs RCX, 0x10:8"]
F0_O2["s1_16_generic_field_reader / O2 LOAD<br/>ram:0xa43001<br/>writes u_a43108:8<br/>inputs 0x1:8, u_a43100:8"]
class F0_O2 loadStoreOperation;
F0_O3["s1_16_generic_field_reader / O3 COPY<br/>ram:0xa43002<br/>writes RAX<br/>inputs u_a43108:8"]
F3_V2(["s1_16_two_object_helper_dispatch / V2 SSA output<br/>u_a43208:8<br/>def O2"])
F3_V3(["s1_16_two_object_helper_dispatch / V3 SSA output<br/>RCX<br/>def O4"])
F3_V5(["s1_16_two_object_helper_dispatch / V5 SSA output<br/>RCX<br/>def O8"])
F3_V7(("s1_16_two_object_helper_dispatch / V7 local entry<br/>RDX<br/>[TRAVERSAL ORIGIN]"))
class F3_V7 entryPointOrigin;
F3_O2["s1_16_two_object_helper_dispatch / O2 COPY<br/>ram:0xa43100<br/>writes u_a43208:8<br/>inputs RDX"]
F3_O4["s1_16_two_object_helper_dispatch / O4 COPY<br/>ram:0xa43102<br/>writes RCX<br/>inputs u_a43208:8"]
F3_O8["s1_16_two_object_helper_dispatch / O8 COPY<br/>ram:0xa43106<br/>writes RCX<br/>inputs u_a43208:8"]
F2_V1 -->|address / must / call chain s1_16_two_object_helper_dispatch@ram:10760448/g:4/call:10760451:0| F2_O2
F2_V2 -->|value / def-use / must / call chain s1_16_two_object_helper_dispatch@ram:10760448/g:4/call:10760451:0| F2_O3
F2_V4 -->|value / def-use / must / call chain s1_16_two_object_helper_dispatch@ram:10760448/g:4/call:10760451:0| F2_O1
F2_O1 -->|value / def-use / must / call chain s1_16_two_object_helper_dispatch@ram:10760448/g:4/call:10760451:0| F2_V1
F2_O2 -->|value / def-use / must / call chain s1_16_two_object_helper_dispatch@ram:10760448/g:4/call:10760451:0| F2_V2
F2_O3 -->|value / def-use / must / call chain s1_16_two_object_helper_dispatch@ram:10760448/g:4/call:10760451:0| F2_V3
F0_V1 -->|address / must / call chain s1_16_two_object_helper_dispatch@ram:10760448/g:4/call:10760455:0| F0_O2
F0_V2 -->|value / def-use / must / call chain s1_16_two_object_helper_dispatch@ram:10760448/g:4/call:10760455:0| F0_O3
F0_V4 -->|value / def-use / must / call chain s1_16_two_object_helper_dispatch@ram:10760448/g:4/call:10760455:0| F0_O1
F0_O1 -->|value / def-use / must / call chain s1_16_two_object_helper_dispatch@ram:10760448/g:4/call:10760455:0| F0_V1
F0_O2 -->|value / def-use / must / call chain s1_16_two_object_helper_dispatch@ram:10760448/g:4/call:10760455:0| F0_V2
F0_O3 -->|value / def-use / must / call chain s1_16_two_object_helper_dispatch@ram:10760448/g:4/call:10760455:0| F0_V3
F3_V2 -->|value / def-use / must| F3_O4
F3_V2 -->|value / def-use / must| F3_O8
F3_V3 -.->|call input / may / call chain s1_16_two_object_helper_dispatch@ram:10760448/g:4/call:10760451:0| F2_V4
F3_V5 -.->|call input / may / call chain s1_16_two_object_helper_dispatch@ram:10760448/g:4/call:10760455:0| F0_V4
F3_V7 -->|value / def-use / must| F3_O2
F3_O2 -->|value / def-use / must| F3_V2
F3_O4 -->|value / def-use / must| F3_V3
F3_O8 -->|value / def-use / must| F3_V5
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 3: s1_16_phi_object_helper_dispatch / V8 local entry / RCX

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **2**; nodes: **1**; edges: **0**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F4_V8(("s1_16_phi_object_helper_dispatch / V8 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F4_V8 entryPointOrigin;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
F4_V8_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F4_V8_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **19**; nodes: **13**; edges: **12**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["s1_16_generic_field_reader / V1 SSA output<br/>u_a43100:8<br/>def O1"])
F0_V2(["s1_16_generic_field_reader / V2 SSA output<br/>u_a43108:8<br/>def O2"])
F0_V3(["s1_16_generic_field_reader / V3 SSA output<br/>RAX<br/>def O3"])
F0_V4(["s1_16_generic_field_reader / V4 local entry<br/>RCX"])
class F0_V4 entryPoint;
F0_O1["s1_16_generic_field_reader / O1 INT_ADD<br/>ram:0xa43000<br/>writes u_a43100:8<br/>inputs RCX, 0x10:8"]
F0_O2["s1_16_generic_field_reader / O2 LOAD<br/>ram:0xa43001<br/>writes u_a43108:8<br/>inputs 0x1:8, u_a43100:8"]
class F0_O2 loadStoreOperation;
F0_O3["s1_16_generic_field_reader / O3 COPY<br/>ram:0xa43002<br/>writes RAX<br/>inputs u_a43108:8"]
F4_V2(["s1_16_phi_object_helper_dispatch / V2 SSA output<br/>u_a43308:8<br/>def O3"])
F4_V4(["s1_16_phi_object_helper_dispatch / V4 SSA output<br/>RCX<br/>def O7"])
F4_V8(("s1_16_phi_object_helper_dispatch / V8 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F4_V8 entryPointOrigin;
F4_V11(["s1_16_phi_object_helper_dispatch / V11 PHI<br/>u_a43308:8<br/>2 incoming alternatives"])
F4_O3["s1_16_phi_object_helper_dispatch / O3 COPY<br/>ram:0xa43201<br/>writes u_a43308:8<br/>inputs RCX"]
F4_O7["s1_16_phi_object_helper_dispatch / O7 COPY<br/>ram:0xa43220<br/>writes RCX<br/>inputs u_a43308:8"]
F0_V1 -->|address / must / &#40;&#40;true &amp;&amp; register:64:8 != 0x1:8&#41; &#124;&#124; &#40;true &amp;&amp; register:64:8 == 0x1:8&#41;&#41; / call chain s1_16_phi_object_helper_dispatch@ram:10760704/g:5/call:10760737:0| F0_O2
F0_V2 -->|value / def-use / must / &#40;&#40;true &amp;&amp; register:64:8 != 0x1:8&#41; &#124;&#124; &#40;true &amp;&amp; register:64:8 == 0x1:8&#41;&#41; / call chain s1_16_phi_object_helper_dispatch@ram:10760704/g:5/call:10760737:0| F0_O3
F0_V4 -->|value / def-use / must / &#40;&#40;true &amp;&amp; register:64:8 != 0x1:8&#41; &#124;&#124; &#40;true &amp;&amp; register:64:8 == 0x1:8&#41;&#41; / call chain s1_16_phi_object_helper_dispatch@ram:10760704/g:5/call:10760737:0| F0_O1
F0_O1 -->|value / def-use / must / &#40;&#40;true &amp;&amp; register:64:8 != 0x1:8&#41; &#124;&#124; &#40;true &amp;&amp; register:64:8 == 0x1:8&#41;&#41; / call chain s1_16_phi_object_helper_dispatch@ram:10760704/g:5/call:10760737:0| F0_V1
F0_O2 -->|value / def-use / must / &#40;&#40;true &amp;&amp; register:64:8 != 0x1:8&#41; &#124;&#124; &#40;true &amp;&amp; register:64:8 == 0x1:8&#41;&#41; / call chain s1_16_phi_object_helper_dispatch@ram:10760704/g:5/call:10760737:0| F0_V2
F0_O3 -->|value / def-use / must / &#40;&#40;true &amp;&amp; register:64:8 != 0x1:8&#41; &#124;&#124; &#40;true &amp;&amp; register:64:8 == 0x1:8&#41;&#41; / call chain s1_16_phi_object_helper_dispatch@ram:10760704/g:5/call:10760737:0| F0_V3
F4_V2 -.->|PHI alternative / may| F4_V11
F4_V4 -.->|call input / may / &#40;&#40;true &amp;&amp; register:64:8 != 0x1:8&#41; &#124;&#124; &#40;true &amp;&amp; register:64:8 == 0x1:8&#41;&#41; / call chain s1_16_phi_object_helper_dispatch@ram:10760704/g:5/call:10760737:0| F0_V4
F4_V8 -->|value / def-use / must| F4_O3
F4_V11 -->|value / def-use / must| F4_O7
F4_O3 -->|value / def-use / must| F4_V2
F4_O7 -->|value / def-use / must| F4_V4
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 4: s1_16_phi_object_helper_dispatch / V10 local entry / RDX

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **2**; nodes: **1**; edges: **0**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F4_V10(("s1_16_phi_object_helper_dispatch / V10 local entry<br/>RDX<br/>[TRAVERSAL ORIGIN]"))
class F4_V10 entryPointOrigin;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
F4_V10_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F4_V10_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **20**; nodes: **13**; edges: **12**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["s1_16_generic_field_reader / V1 SSA output<br/>u_a43100:8<br/>def O1"])
F0_V2(["s1_16_generic_field_reader / V2 SSA output<br/>u_a43108:8<br/>def O2"])
F0_V3(["s1_16_generic_field_reader / V3 SSA output<br/>RAX<br/>def O3"])
F0_V4(["s1_16_generic_field_reader / V4 local entry<br/>RCX"])
class F0_V4 entryPoint;
F0_O1["s1_16_generic_field_reader / O1 INT_ADD<br/>ram:0xa43000<br/>writes u_a43100:8<br/>inputs RCX, 0x10:8"]
F0_O2["s1_16_generic_field_reader / O2 LOAD<br/>ram:0xa43001<br/>writes u_a43108:8<br/>inputs 0x1:8, u_a43100:8"]
class F0_O2 loadStoreOperation;
F0_O3["s1_16_generic_field_reader / O3 COPY<br/>ram:0xa43002<br/>writes RAX<br/>inputs u_a43108:8"]
F4_V3(["s1_16_phi_object_helper_dispatch / V3 SSA output<br/>u_a43308:8<br/>def O5"])
F4_V4(["s1_16_phi_object_helper_dispatch / V4 SSA output<br/>RCX<br/>def O7"])
F4_V10(("s1_16_phi_object_helper_dispatch / V10 local entry<br/>RDX<br/>[TRAVERSAL ORIGIN]"))
class F4_V10 entryPointOrigin;
F4_V11(["s1_16_phi_object_helper_dispatch / V11 PHI<br/>u_a43308:8<br/>2 incoming alternatives"])
F4_O5["s1_16_phi_object_helper_dispatch / O5 COPY<br/>ram:0xa43210<br/>writes u_a43308:8<br/>inputs RDX"]
F4_O7["s1_16_phi_object_helper_dispatch / O7 COPY<br/>ram:0xa43220<br/>writes RCX<br/>inputs u_a43308:8"]
F0_V1 -->|address / must / &#40;&#40;true &amp;&amp; register:64:8 != 0x1:8&#41; &#124;&#124; &#40;true &amp;&amp; register:64:8 == 0x1:8&#41;&#41; / call chain s1_16_phi_object_helper_dispatch@ram:10760704/g:5/call:10760737:0| F0_O2
F0_V2 -->|value / def-use / must / &#40;&#40;true &amp;&amp; register:64:8 != 0x1:8&#41; &#124;&#124; &#40;true &amp;&amp; register:64:8 == 0x1:8&#41;&#41; / call chain s1_16_phi_object_helper_dispatch@ram:10760704/g:5/call:10760737:0| F0_O3
F0_V4 -->|value / def-use / must / &#40;&#40;true &amp;&amp; register:64:8 != 0x1:8&#41; &#124;&#124; &#40;true &amp;&amp; register:64:8 == 0x1:8&#41;&#41; / call chain s1_16_phi_object_helper_dispatch@ram:10760704/g:5/call:10760737:0| F0_O1
F0_O1 -->|value / def-use / must / &#40;&#40;true &amp;&amp; register:64:8 != 0x1:8&#41; &#124;&#124; &#40;true &amp;&amp; register:64:8 == 0x1:8&#41;&#41; / call chain s1_16_phi_object_helper_dispatch@ram:10760704/g:5/call:10760737:0| F0_V1
F0_O2 -->|value / def-use / must / &#40;&#40;true &amp;&amp; register:64:8 != 0x1:8&#41; &#124;&#124; &#40;true &amp;&amp; register:64:8 == 0x1:8&#41;&#41; / call chain s1_16_phi_object_helper_dispatch@ram:10760704/g:5/call:10760737:0| F0_V2
F0_O3 -->|value / def-use / must / &#40;&#40;true &amp;&amp; register:64:8 != 0x1:8&#41; &#124;&#124; &#40;true &amp;&amp; register:64:8 == 0x1:8&#41;&#41; / call chain s1_16_phi_object_helper_dispatch@ram:10760704/g:5/call:10760737:0| F0_V3
F4_V3 -.->|PHI alternative / may| F4_V11
F4_V4 -.->|call input / may / &#40;&#40;true &amp;&amp; register:64:8 != 0x1:8&#41; &#124;&#124; &#40;true &amp;&amp; register:64:8 == 0x1:8&#41;&#41; / call chain s1_16_phi_object_helper_dispatch@ram:10760704/g:5/call:10760737:0| F0_V4
F4_V10 -->|value / def-use / must| F4_O5
F4_V11 -->|value / def-use / must| F4_O7
F4_O5 -->|value / def-use / must| F4_V3
F4_O7 -->|value / def-use / must| F4_V4
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 5: s1_16_phi_object_helper_dispatch / V11 PHI / u_a43308:8

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **9**; nodes: **7**; edges: **6**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F4_V2(["s1_16_phi_object_helper_dispatch / V2 SSA output<br/>u_a43308:8<br/>def O3"])
F4_V3(["s1_16_phi_object_helper_dispatch / V3 SSA output<br/>u_a43308:8<br/>def O5"])
F4_V8(["s1_16_phi_object_helper_dispatch / V8 local entry<br/>RCX"])
class F4_V8 entryPoint;
F4_V10(["s1_16_phi_object_helper_dispatch / V10 local entry<br/>RDX"])
class F4_V10 entryPoint;
F4_V11(("s1_16_phi_object_helper_dispatch / V11 PHI<br/>u_a43308:8<br/>2 incoming alternatives<br/>[TRAVERSAL ORIGIN]"))
class F4_V11 traversalOrigin;
F4_O3["s1_16_phi_object_helper_dispatch / O3 COPY<br/>ram:0xa43201<br/>writes u_a43308:8<br/>inputs RCX"]
F4_O5["s1_16_phi_object_helper_dispatch / O5 COPY<br/>ram:0xa43210<br/>writes u_a43308:8<br/>inputs RDX"]
F4_V11 -.->|PHI alternative / may| F4_V2
F4_V11 -.->|PHI alternative / may| F4_V3
F4_O3 -->|value / def-use / must| F4_V8
F4_O5 -->|value / def-use / must| F4_V10
F4_V2 -->|value / def-use / must| F4_O3
F4_V3 -->|value / def-use / must| F4_O5
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F4_V11_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F4_V11_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **16**; nodes: **10**; edges: **9**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["s1_16_generic_field_reader / V1 SSA output<br/>u_a43100:8<br/>def O1"])
F0_V2(["s1_16_generic_field_reader / V2 SSA output<br/>u_a43108:8<br/>def O2"])
F0_V3(["s1_16_generic_field_reader / V3 SSA output<br/>RAX<br/>def O3"])
F0_V4(["s1_16_generic_field_reader / V4 local entry<br/>RCX"])
class F0_V4 entryPoint;
F0_O1["s1_16_generic_field_reader / O1 INT_ADD<br/>ram:0xa43000<br/>writes u_a43100:8<br/>inputs RCX, 0x10:8"]
F0_O2["s1_16_generic_field_reader / O2 LOAD<br/>ram:0xa43001<br/>writes u_a43108:8<br/>inputs 0x1:8, u_a43100:8"]
class F0_O2 loadStoreOperation;
F0_O3["s1_16_generic_field_reader / O3 COPY<br/>ram:0xa43002<br/>writes RAX<br/>inputs u_a43108:8"]
F4_V4(["s1_16_phi_object_helper_dispatch / V4 SSA output<br/>RCX<br/>def O7"])
F4_V11(("s1_16_phi_object_helper_dispatch / V11 PHI<br/>u_a43308:8<br/>2 incoming alternatives<br/>[TRAVERSAL ORIGIN]"))
class F4_V11 traversalOrigin;
F4_O7["s1_16_phi_object_helper_dispatch / O7 COPY<br/>ram:0xa43220<br/>writes RCX<br/>inputs u_a43308:8"]
F0_V1 -->|address / must / &#40;&#40;true &amp;&amp; register:64:8 != 0x1:8&#41; &#124;&#124; &#40;true &amp;&amp; register:64:8 == 0x1:8&#41;&#41; / call chain s1_16_phi_object_helper_dispatch@ram:10760704/g:5/call:10760737:0| F0_O2
F0_V2 -->|value / def-use / must / &#40;&#40;true &amp;&amp; register:64:8 != 0x1:8&#41; &#124;&#124; &#40;true &amp;&amp; register:64:8 == 0x1:8&#41;&#41; / call chain s1_16_phi_object_helper_dispatch@ram:10760704/g:5/call:10760737:0| F0_O3
F0_V4 -->|value / def-use / must / &#40;&#40;true &amp;&amp; register:64:8 != 0x1:8&#41; &#124;&#124; &#40;true &amp;&amp; register:64:8 == 0x1:8&#41;&#41; / call chain s1_16_phi_object_helper_dispatch@ram:10760704/g:5/call:10760737:0| F0_O1
F0_O1 -->|value / def-use / must / &#40;&#40;true &amp;&amp; register:64:8 != 0x1:8&#41; &#124;&#124; &#40;true &amp;&amp; register:64:8 == 0x1:8&#41;&#41; / call chain s1_16_phi_object_helper_dispatch@ram:10760704/g:5/call:10760737:0| F0_V1
F0_O2 -->|value / def-use / must / &#40;&#40;true &amp;&amp; register:64:8 != 0x1:8&#41; &#124;&#124; &#40;true &amp;&amp; register:64:8 == 0x1:8&#41;&#41; / call chain s1_16_phi_object_helper_dispatch@ram:10760704/g:5/call:10760737:0| F0_V2
F0_O3 -->|value / def-use / must / &#40;&#40;true &amp;&amp; register:64:8 != 0x1:8&#41; &#124;&#124; &#40;true &amp;&amp; register:64:8 == 0x1:8&#41;&#41; / call chain s1_16_phi_object_helper_dispatch@ram:10760704/g:5/call:10760737:0| F0_V3
F4_V4 -.->|call input / may / &#40;&#40;true &amp;&amp; register:64:8 != 0x1:8&#41; &#124;&#124; &#40;true &amp;&amp; register:64:8 == 0x1:8&#41;&#41; / call chain s1_16_phi_object_helper_dispatch@ram:10760704/g:5/call:10760737:0| F0_V4
F4_V11 -->|value / def-use / must| F4_O7
F4_O7 -->|value / def-use / must| F4_V4
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

