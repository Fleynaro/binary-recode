# Global DFG Integration Report: RegularTypeGraphComputedScalarIndexCallArgumentProjection

One helper computes `index + 1` before applying a 0x20-byte PTRADD. The callsite projection must normalize that expression to the exact caller actual plus a 0x20-byte element displacement, retaining the field's +0x08 offset and keeping the two independent callsite indexes separate.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["affine_scalar_index_two_callsite_caller<br/>ram:0x9e4000"])
CALL_F1(["affine_scalar_index_field_reader<br/>ram:0x9e5000"])
CALL_F0 -->|O7 at ram:0x9e4006 / direct| CALL_F1
CALL_F0 -->|O10 at ram:0x9e4009 / direct| CALL_F1
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v24-2c9f511879c108d2f6476614b009b0b388f0da7d6e83bdedf644589bd87470ca` (epoch 1) pinned to Global DFG target revision 1. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| affine_scalar_index_two_callsite_caller | none | no | none |
| affine_scalar_index_field_reader | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| affine_scalar_index_two_callsite_caller | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| affine_scalar_index_field_reader | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| affine_scalar_index_two_callsite_caller | ram:0x9e4000 | 3 | 11 | 16 | 2 | 1 | yes |
| affine_scalar_index_field_reader | ram:0x9e5000 | 1 | 6 | 10 | 0 | 1 | yes |

## Query observations

- Forward traversals start from the caller's two captured index values and show their distinct call paths through the helper's computed index and field LOAD.

### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| affine_scalar_index_two_callsite_caller@ram:10371072/g:1/call:10371078:0 | affine_scalar_index_field_reader | `register:0x10:4` | No direct callee LOAD supplied | affine_scalar_index_two_callsite_caller SSA output V7 (`register:0x10:4`): local SSA value | No exact caller STORE in query provenance | complete |
| affine_scalar_index_two_callsite_caller@ram:10371072/g:1/call:10371078:0 | affine_scalar_index_field_reader | `RCX` | No direct callee LOAD supplied | local entry (`register:0x8:8`): ImplicitEntryRef; no persistent local node | No exact caller STORE in query provenance | complete |
| affine_scalar_index_two_callsite_caller@ram:10371072/g:1/call:10371081:0 | affine_scalar_index_field_reader | `register:0x10:4` | No direct callee LOAD supplied | affine_scalar_index_two_callsite_caller SSA output V9 (`register:0x10:4`): local SSA value | No exact caller STORE in query provenance | complete |
| affine_scalar_index_two_callsite_caller@ram:10371072/g:1/call:10371081:0 | affine_scalar_index_field_reader | `RCX` | No direct callee LOAD supplied | affine_scalar_index_two_callsite_caller SSA output V8 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |

## Function affine_scalar_index_two_callsite_caller

Entry: ram:0x9e4000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct Element { unsigned int reserved; unsigned int marker; unsigned int value; unsigned char tail[0x14]; };
unsigned int use_elements(Element *base, unsigned int i, unsigned int j) {
    (void)base->marker;
    unsigned int first = read_next_element_value(base, i);
    unsigned int second = read_next_element_value(base, j);
    return first + second;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9e4000 | 0 | INT_ADD | u_9e4100:8 | RCX, 0x4:8 |
| ram:0x9e4001 | 0 | LOAD | u_9e4108:4 | 0x1:8, u_9e4100:8 |
| ram:0x9e4002 | 0 | COPY | RSI | RCX |
| ram:0x9e4003 | 0 | COPY | u_9e4118:4 | register:0x40:4 |
| ram:0x9e4004 | 0 | COPY | u_9e4110:4 | register:0x10:4 |
| ram:0x9e4005 | 0 | COPY | register:0x10:4 | u_9e4110:4 |
| ram:0x9e4006 | 0 | CALL | — | 0x9e5000:8 |
| ram:0x9e4007 | 0 | COPY | RCX | RSI |
| ram:0x9e4008 | 0 | COPY | register:0x10:4 | u_9e4118:4 |
| ram:0x9e4009 | 0 | CALL | — | 0x9e5000:8 |
| ram:0x9e400a | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x9e4000 … ram:0x9e4006\nops=7"]
F0_B2["B2\nram:0x9e4007 … ram:0x9e4009\nops=3"]
F0_B3["B3\nram:0x9e400a … ram:0x9e400a\nops=1"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 unconditional / in-slot 0| F0_B2
F0_B2 -->|e3 unconditional / in-slot 0| F0_B3
class F0_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B2 | 0 | unconditional | true | no |
| e3 | B2 | 0 | B3 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V1["V1 call effect\nRSI"]
F0_V3["V3 SSA output\nu_9e4108:4"]
F0_V4["V4 SSA output\nRSI"]
F0_V7["V7 SSA output\nregister:0x10:4"]
F0_V8["V8 SSA output\nRCX"]
F0_V9["V9 SSA output\nregister:0x10:4"]
F0_V10["V10 local entry\nRCX"]
class F0_V10 entryPoint;
F0_V11["V11 constant\n0x4:8\n0x4"]
class F0_V11 constantValue;
F0_V12["V12 constant\n0x1:8\n0x1"]
class F0_V12 constantValue;
F0_V13["V13 local entry\nregister:0x40:4"]
class F0_V13 entryPoint;
F0_V14["V14 local entry\nregister:0x10:4"]
class F0_V14 entryPoint;
F0_V15["V15 constant\n0x9e5000:8\n0x9e5000"]
class F0_V15 constantValue;
F0_V16["V16 constant\n0x0:8\n0x0"]
class F0_V16 constantValue;
F0_O1["O1 INT_ADD\nB1"]
F0_O2["O2 LOAD\nB1"]
class F0_O2 loadStoreOperation;
F0_O3["O3 COPY\nB1"]
F0_O4["O4 COPY\nB1"]
F0_O5["O5 COPY\nB1"]
F0_O6["O6 COPY\nB1"]
F0_O7["O7 CALL\nB1"]
F0_O8["O8 COPY\nB2"]
F0_O9["O9 COPY\nB2"]
F0_O10["O10 CALL\nB2"]
F0_O11["O11 RETURN\nB3"]
F0_V10 -->|input 0| F0_O1
F0_V11 -->|input 1| F0_O1
F0_V12 -->|input 0| F0_O2
F0_O1 -->|writes u_9e4100:8 / input 1| F0_O2
F0_O2 -->|writes u_9e4108:4| F0_V3
F0_V10 -->|input 0| F0_O3
F0_O3 -->|writes RSI| F0_V4
F0_V13 -->|input 0| F0_O4
F0_V14 -->|input 0| F0_O5
F0_O5 -->|writes u_9e4110:4 / input 0| F0_O6
F0_O6 -->|writes register:0x10:4| F0_V7
F0_V15 -->|input 0| F0_O7
F0_V1 -->|input 0| F0_O8
F0_O8 -->|writes RCX| F0_V8
F0_O4 -->|writes u_9e4118:4 / input 0| F0_O9
F0_O9 -->|writes register:0x10:4| F0_V9
F0_V15 -->|input 0| F0_O10
F0_V16 -->|input 0| F0_O11
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x9e4000 + 0 | INT_ADD | V10, V11 | V2 | true | exact under CFG |
| O2 | B1 | ram:0x9e4001 + 0 | LOAD | V12, V2 | V3 | true | exact under CFG |
| O3 | B1 | ram:0x9e4002 + 0 | COPY | V10 | V4 | true | exact under CFG |
| O4 | B1 | ram:0x9e4003 + 0 | COPY | V13 | V5 | true | exact under CFG |
| O5 | B1 | ram:0x9e4004 + 0 | COPY | V14 | V6 | true | exact under CFG |
| O6 | B1 | ram:0x9e4005 + 0 | COPY | V6 | V7 | true | exact under CFG |
| O7 | B1 | ram:0x9e4006 + 0 | CALL | V15 | — | true | exact under CFG |
| O8 | B2 | ram:0x9e4007 + 0 | COPY | V1 | V8 | true | exact under CFG |
| O9 | B2 | ram:0x9e4008 + 0 | COPY | V5 | V9 | true | exact under CFG |
| O10 | B2 | ram:0x9e4009 + 0 | CALL | V15 | — | true | exact under CFG |
| O11 | B3 | ram:0x9e400a + 0 | RETURN | V16 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RSI | O7 | — |  | yes |
| V2 | SSA output | u_9e4100:8 | O1 | — |  | yes |
| V3 | SSA output | u_9e4108:4 | O2 | — |  | yes |
| V4 | SSA output | RSI | O3 | — |  | yes |
| V5 | SSA output | u_9e4118:4 | O4 | — |  | yes |
| V6 | SSA output | u_9e4110:4 | O5 | — |  | yes |
| V7 | SSA output | register:0x10:4 | O6 | — |  | yes |
| V8 | SSA output | RCX | O8 | — |  | yes |
| V9 | SSA output | register:0x10:4 | O9 | — |  | yes |
| V10 | local entry | RCX | — | — |  | yes |
| V11 | constant | 0x4:8 | — | 0x4 |  | yes |
| V12 | constant | 0x1:8 | — | 0x1 |  | yes |
| V13 | local entry | register:0x40:4 | — | — |  | yes |
| V14 | local entry | register:0x10:4 | — | — |  | yes |
| V15 | constant | 0x9e5000:8 | — | 0x9e5000 |  | yes |
| V16 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V10 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V2 | u_9e4100:8 |
| RCX (register offset 0x8, 8 bytes) | O3 COPY input[0] | V10 | RCX (register offset 0x8, 8 bytes) |
| R8 slice at byte +0 (register offset 0x40, 4 bytes) | O4 COPY input[0] | V13 | R8 slice at byte +0 (register offset 0x40, 4 bytes) |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O5 COPY input[0] | V14 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O6 COPY input[0] | V6 | u_9e4110:4 |
| R8 slice at byte +0 (register offset 0x40, 4 bytes) | O9 COPY input[0] | V5 | u_9e4118:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | must read | Exact range and 4 byte facts agree |
| RSI (register offset 0x30, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| R8 slice at byte +0 (register offset 0x40, 4 bytes) | must read | Exact range and 4 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| affine_scalar_index_two_callsite_caller@ram:10371072/g:1/call:10371078:0 | 0 | O7 | V15 | 0x9e5000 | virtual target/effect relation resolved at query time |
| affine_scalar_index_two_callsite_caller@ram:10371072/g:1/call:10371081:0 | 0 | O10 | V15 | 0x9e5000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V2 | V3 | 4 | none observed | no |

## Function affine_scalar_index_field_reader

Entry: ram:0x9e5000; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
unsigned int read_next_element_value(Element *base, unsigned int index) {
    return base[(unsigned long long)index + 1].value;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9e5000 | 0 | INT_ZEXT | u_9e5100:8 | register:0x10:4 |
| ram:0x9e5001 | 0 | INT_ADD | u_9e5108:8 | u_9e5100:8, 0x1:8 |
| ram:0x9e5002 | 0 | PTRADD | u_9e5110:8 | RCX, u_9e5108:8, 0x20:8 |
| ram:0x9e5003 | 0 | INT_ADD | u_9e5118:8 | u_9e5110:8, 0x8:8 |
| ram:0x9e5004 | 0 | LOAD | u_9e5120:4 | 0x1:8, u_9e5118:8 |
| ram:0x9e5005 | 0 | RETURN | — | u_9e5120:4 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x9e5000 … ram:0x9e5005\nops=6"]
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
F1_V6["V6 local entry\nregister:0x10:4"]
class F1_V6 entryPoint;
F1_V7["V7 constant\n0x1:8\n0x1"]
class F1_V7 constantValue;
F1_V8["V8 local entry\nRCX"]
class F1_V8 entryPoint;
F1_V9["V9 constant\n0x20:8\n0x20"]
class F1_V9 constantValue;
F1_V10["V10 constant\n0x8:8\n0x8"]
class F1_V10 constantValue;
F1_O1["O1 INT_ZEXT\nB1"]
F1_O2["O2 INT_ADD\nB1"]
F1_O3["O3 PTRADD\nB1"]
F1_O4["O4 INT_ADD\nB1"]
F1_O5["O5 LOAD\nB1"]
class F1_O5 loadStoreOperation;
F1_O6["O6 RETURN\nB1"]
F1_V6 -->|input 0| F1_O1
F1_O1 -->|writes u_9e5100:8 / input 0| F1_O2
F1_V7 -->|input 1| F1_O2
F1_V8 -->|input 0| F1_O3
F1_O2 -->|writes u_9e5108:8 / input 1| F1_O3
F1_V9 -->|input 2| F1_O3
F1_O3 -->|writes u_9e5110:8 / input 0| F1_O4
F1_V10 -->|input 1| F1_O4
F1_V7 -->|input 0| F1_O5
F1_O4 -->|writes u_9e5118:8 / input 1| F1_O5
F1_O5 -->|writes u_9e5120:4 / input 0| F1_O6
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x9e5000 + 0 | INT_ZEXT | V6 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x9e5001 + 0 | INT_ADD | V1, V7 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x9e5002 + 0 | PTRADD | V8, V2, V9 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x9e5003 + 0 | INT_ADD | V3, V10 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x9e5004 + 0 | LOAD | V7, V4 | V5 | true | exact under CFG |
| O6 | B1 | ram:0x9e5005 + 0 | RETURN | V5 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_9e5100:8 | O1 | — |  | yes |
| V2 | SSA output | u_9e5108:8 | O2 | — |  | yes |
| V3 | SSA output | u_9e5110:8 | O3 | — |  | yes |
| V4 | SSA output | u_9e5118:8 | O4 | — |  | yes |
| V5 | SSA output | u_9e5120:4 | O5 | — |  | yes |
| V6 | local entry | register:0x10:4 | — | — |  | yes |
| V7 | constant | 0x1:8 | — | 0x1 |  | yes |
| V8 | local entry | RCX | — | — |  | yes |
| V9 | constant | 0x20:8 | — | 0x20 |  | yes |
| V10 | constant | 0x8:8 | — | 0x8 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O1 INT_ZEXT input[0] | V6 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O2 INT_ADD input[0] | V1 | u_9e5100:8 |
| RCX (register offset 0x8, 8 bytes) | O3 PTRADD input[0] | V8 | RCX (register offset 0x8, 8 bytes) |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O3 PTRADD input[1] | V2 | u_9e5108:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O4 INT_ADD input[0] | V3 | u_9e5110:8 |
| RCX (register offset 0x8, 8 bytes) | O4 INT_ADD input[0] | V3 | u_9e5110:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O5 LOAD input[1] | V4 | u_9e5118:8 |
| RCX (register offset 0x8, 8 bytes) | O5 LOAD input[1] | V4 | u_9e5118:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O6 RETURN input[0] | V5 | u_9e5120:4 |
| RCX (register offset 0x8, 8 bytes) | O6 RETURN input[0] | V5 | u_9e5120:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | must read | Exact range and 4 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O5 | LOAD | V4 | V5 | 4 | none observed | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: affine_scalar_index_two_callsite_caller / V6 SSA output / u_9e4110:4

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **4**; nodes: **3**; edges: **2**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V6(("affine_scalar_index_two_callsite_caller / V6 SSA output<br/>u_9e4110:4<br/>def O5<br/>[TRAVERSAL ORIGIN]"))
class F0_V6 traversalOrigin;
F0_V14(["affine_scalar_index_two_callsite_caller / V14 local entry<br/>register:0x10:4"])
class F0_V14 entryPoint;
F0_O5["affine_scalar_index_two_callsite_caller / O5 COPY<br/>ram:0x9e4004<br/>writes u_9e4110:4<br/>inputs register:0x10:4"]
F0_O5 -->|value / def-use / must| F0_V14
F0_V6 -->|value / def-use / must| F0_O5
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V6_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V6_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **16**; nodes: **15**; edges: **14**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V1(["affine_scalar_index_field_reader / V1 SSA output<br/>u_9e5100:8<br/>def O1"])
F1_V2(["affine_scalar_index_field_reader / V2 SSA output<br/>u_9e5108:8<br/>def O2"])
F1_V3(["affine_scalar_index_field_reader / V3 SSA output<br/>u_9e5110:8<br/>def O3"])
F1_V4(["affine_scalar_index_field_reader / V4 SSA output<br/>u_9e5118:8<br/>def O4"])
F1_V5(["affine_scalar_index_field_reader / V5 SSA output<br/>u_9e5120:4<br/>def O5"])
F1_V6(["affine_scalar_index_field_reader / V6 local entry<br/>register:0x10:4"])
class F1_V6 entryPoint;
F1_O1["affine_scalar_index_field_reader / O1 INT_ZEXT<br/>ram:0x9e5000<br/>writes u_9e5100:8<br/>inputs register:0x10:4"]
F1_O2["affine_scalar_index_field_reader / O2 INT_ADD<br/>ram:0x9e5001<br/>writes u_9e5108:8<br/>inputs u_9e5100:8, 0x1:8"]
F1_O3["affine_scalar_index_field_reader / O3 PTRADD<br/>ram:0x9e5002<br/>writes u_9e5110:8<br/>inputs RCX, u_9e5108:8, 0x20:8"]
F1_O4["affine_scalar_index_field_reader / O4 INT_ADD<br/>ram:0x9e5003<br/>writes u_9e5118:8<br/>inputs u_9e5110:8, 0x8:8"]
F1_O5["affine_scalar_index_field_reader / O5 LOAD<br/>ram:0x9e5004<br/>writes u_9e5120:4<br/>inputs 0x1:8, u_9e5118:8"]
class F1_O5 loadStoreOperation;
F1_O6["affine_scalar_index_field_reader / O6 RETURN<br/>ram:0x9e5005<br/>inputs u_9e5120:4"]
F0_V6(("affine_scalar_index_two_callsite_caller / V6 SSA output<br/>u_9e4110:4<br/>def O5<br/>[TRAVERSAL ORIGIN]"))
class F0_V6 traversalOrigin;
F0_V7(["affine_scalar_index_two_callsite_caller / V7 SSA output<br/>register:0x10:4<br/>def O6"])
F0_O6["affine_scalar_index_two_callsite_caller / O6 COPY<br/>ram:0x9e4005<br/>writes register:0x10:4<br/>inputs u_9e4110:4"]
F1_V1 -->|value / def-use / must / call chain affine_scalar_index_two_callsite_caller@ram:10371072/g:1/call:10371078:0| F1_O2
F1_V2 -->|value / def-use / must / call chain affine_scalar_index_two_callsite_caller@ram:10371072/g:1/call:10371078:0| F1_O3
F1_V3 -->|value / def-use / must / call chain affine_scalar_index_two_callsite_caller@ram:10371072/g:1/call:10371078:0| F1_O4
F1_V4 -->|address / must / call chain affine_scalar_index_two_callsite_caller@ram:10371072/g:1/call:10371078:0| F1_O5
F1_V5 -->|value / def-use / must / call chain affine_scalar_index_two_callsite_caller@ram:10371072/g:1/call:10371078:0| F1_O6
F1_V6 -->|value / def-use / must / call chain affine_scalar_index_two_callsite_caller@ram:10371072/g:1/call:10371078:0| F1_O1
F1_O1 -->|value / def-use / must / call chain affine_scalar_index_two_callsite_caller@ram:10371072/g:1/call:10371078:0| F1_V1
F1_O2 -->|value / def-use / must / call chain affine_scalar_index_two_callsite_caller@ram:10371072/g:1/call:10371078:0| F1_V2
F1_O3 -->|value / def-use / must / call chain affine_scalar_index_two_callsite_caller@ram:10371072/g:1/call:10371078:0| F1_V3
F1_O4 -->|value / def-use / must / call chain affine_scalar_index_two_callsite_caller@ram:10371072/g:1/call:10371078:0| F1_V4
F1_O5 -->|value / def-use / must / call chain affine_scalar_index_two_callsite_caller@ram:10371072/g:1/call:10371078:0| F1_V5
F0_V6 -->|value / def-use / must| F0_O6
F0_V7 -.->|call input / may / call chain affine_scalar_index_two_callsite_caller@ram:10371072/g:1/call:10371078:0| F1_V6
F0_O6 -->|value / def-use / must| F0_V7
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 2: affine_scalar_index_two_callsite_caller / V5 SSA output / u_9e4118:4

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **4**; nodes: **3**; edges: **2**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V5(("affine_scalar_index_two_callsite_caller / V5 SSA output<br/>u_9e4118:4<br/>def O4<br/>[TRAVERSAL ORIGIN]"))
class F0_V5 traversalOrigin;
F0_V13(["affine_scalar_index_two_callsite_caller / V13 local entry<br/>register:0x40:4"])
class F0_V13 entryPoint;
F0_O4["affine_scalar_index_two_callsite_caller / O4 COPY<br/>ram:0x9e4003<br/>writes u_9e4118:4<br/>inputs register:0x40:4"]
F0_O4 -->|value / def-use / must| F0_V13
F0_V5 -->|value / def-use / must| F0_O4
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V5_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V5_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **16**; nodes: **15**; edges: **14**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V1(["affine_scalar_index_field_reader / V1 SSA output<br/>u_9e5100:8<br/>def O1"])
F1_V2(["affine_scalar_index_field_reader / V2 SSA output<br/>u_9e5108:8<br/>def O2"])
F1_V3(["affine_scalar_index_field_reader / V3 SSA output<br/>u_9e5110:8<br/>def O3"])
F1_V4(["affine_scalar_index_field_reader / V4 SSA output<br/>u_9e5118:8<br/>def O4"])
F1_V5(["affine_scalar_index_field_reader / V5 SSA output<br/>u_9e5120:4<br/>def O5"])
F1_V6(["affine_scalar_index_field_reader / V6 local entry<br/>register:0x10:4"])
class F1_V6 entryPoint;
F1_O1["affine_scalar_index_field_reader / O1 INT_ZEXT<br/>ram:0x9e5000<br/>writes u_9e5100:8<br/>inputs register:0x10:4"]
F1_O2["affine_scalar_index_field_reader / O2 INT_ADD<br/>ram:0x9e5001<br/>writes u_9e5108:8<br/>inputs u_9e5100:8, 0x1:8"]
F1_O3["affine_scalar_index_field_reader / O3 PTRADD<br/>ram:0x9e5002<br/>writes u_9e5110:8<br/>inputs RCX, u_9e5108:8, 0x20:8"]
F1_O4["affine_scalar_index_field_reader / O4 INT_ADD<br/>ram:0x9e5003<br/>writes u_9e5118:8<br/>inputs u_9e5110:8, 0x8:8"]
F1_O5["affine_scalar_index_field_reader / O5 LOAD<br/>ram:0x9e5004<br/>writes u_9e5120:4<br/>inputs 0x1:8, u_9e5118:8"]
class F1_O5 loadStoreOperation;
F1_O6["affine_scalar_index_field_reader / O6 RETURN<br/>ram:0x9e5005<br/>inputs u_9e5120:4"]
F0_V5(("affine_scalar_index_two_callsite_caller / V5 SSA output<br/>u_9e4118:4<br/>def O4<br/>[TRAVERSAL ORIGIN]"))
class F0_V5 traversalOrigin;
F0_V9(["affine_scalar_index_two_callsite_caller / V9 SSA output<br/>register:0x10:4<br/>def O9"])
F0_O9["affine_scalar_index_two_callsite_caller / O9 COPY<br/>ram:0x9e4008<br/>writes register:0x10:4<br/>inputs u_9e4118:4"]
F1_V1 -->|value / def-use / must / call chain affine_scalar_index_two_callsite_caller@ram:10371072/g:1/call:10371081:0| F1_O2
F1_V2 -->|value / def-use / must / call chain affine_scalar_index_two_callsite_caller@ram:10371072/g:1/call:10371081:0| F1_O3
F1_V3 -->|value / def-use / must / call chain affine_scalar_index_two_callsite_caller@ram:10371072/g:1/call:10371081:0| F1_O4
F1_V4 -->|address / must / call chain affine_scalar_index_two_callsite_caller@ram:10371072/g:1/call:10371081:0| F1_O5
F1_V5 -->|value / def-use / must / call chain affine_scalar_index_two_callsite_caller@ram:10371072/g:1/call:10371081:0| F1_O6
F1_V6 -->|value / def-use / must / call chain affine_scalar_index_two_callsite_caller@ram:10371072/g:1/call:10371081:0| F1_O1
F1_O1 -->|value / def-use / must / call chain affine_scalar_index_two_callsite_caller@ram:10371072/g:1/call:10371081:0| F1_V1
F1_O2 -->|value / def-use / must / call chain affine_scalar_index_two_callsite_caller@ram:10371072/g:1/call:10371081:0| F1_V2
F1_O3 -->|value / def-use / must / call chain affine_scalar_index_two_callsite_caller@ram:10371072/g:1/call:10371081:0| F1_V3
F1_O4 -->|value / def-use / must / call chain affine_scalar_index_two_callsite_caller@ram:10371072/g:1/call:10371081:0| F1_V4
F1_O5 -->|value / def-use / must / call chain affine_scalar_index_two_callsite_caller@ram:10371072/g:1/call:10371081:0| F1_V5
F0_V5 -->|value / def-use / must| F0_O9
F0_V9 -.->|call input / may / call chain affine_scalar_index_two_callsite_caller@ram:10371072/g:1/call:10371081:0| F1_V6
F0_O9 -->|value / def-use / must| F0_V9
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

