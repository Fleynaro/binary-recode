# Global DFG Integration Report: PackedDemandAcrossExactCopyBeforeSubpiece

One eight-byte LOAD reaches two independent SUBPIECE consumers only after a width-preserving COPY. The low lane feeds floating arithmetic, the high lane feeds integer arithmetic, and the physical memory access stays one word. The report traces both lanes and shows the exact COPY as a transparent value-flow step.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["packed_copy_chain_reader<br/>ram:0x82f000"])
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v24-86cc750697701fe800550a81916be5c5c510e9ca6d93b9c1261be7b144adbb04` (epoch 1) pinned to Global DFG target revision 1. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| packed_copy_chain_reader | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| packed_copy_chain_reader | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| packed_copy_chain_reader | ram:0x82f000 | 1 | 9 | 15 | 0 | 1 | yes |

## Query observations

No interprocedural query was required for this report.


## Function packed_copy_chain_reader

Entry: ram:0x82f000; local graph revision: 1; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct WidePair { unsigned char prefix[0x10]; unsigned int low; unsigned int high; };
void read_copied_lanes(WidePair *p) {
    unsigned long long loaded = *(unsigned long long *)((char *)p + 0x10);
    unsigned long long copied = loaded;
    float low = bit_cast<float>((unsigned int)copied) * 2.0f;
    unsigned int high = (unsigned int)(copied >> 32) + 1U;
    (void)low; (void)high;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x82f000 | 0 | INT_ADD | u_82f100:8 | RCX, 0x10:8 |
| ram:0x82f000 | 1 | LOAD | u_82f108:8 | 0x1:8, u_82f100:8 |
| ram:0x82f000 | 2 | COPY | u_82f110:8 | u_82f108:8 |
| ram:0x82f000 | 3 | SUBPIECE | u_82f118:4 | u_82f110:8, 0x0:4 |
| ram:0x82f000 | 4 | SUBPIECE | u_82f120:4 | u_82f110:8, 0x4:4 |
| ram:0x82f000 | 5 | FLOAT_MULT | u_82f128:4 | u_82f118:4, 0x40000000:4 |
| ram:0x82f000 | 6 | INT_ADD | u_82f130:4 | u_82f120:4, 0x1:4 |
| ram:0x82f000 | 7 | COPY | register:0x0:4 | u_82f130:4 |
| ram:0x82f000 | 8 | RETURN | — | register:0x0:4 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x82f000 … ram:0x82f000\nops=9"]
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
F0_V6["V6 SSA output\nu_82f128:4"]
F0_V9["V9 local entry\nRCX"]
class F0_V9 entryPoint;
F0_V10["V10 constant\n0x10:8\n0x10"]
class F0_V10 constantValue;
F0_V11["V11 constant\n0x1:8\n0x1"]
class F0_V11 constantValue;
F0_V12["V12 constant\n0x0:4\n0x0"]
class F0_V12 constantValue;
F0_V13["V13 constant\n0x4:4\n0x4"]
class F0_V13 constantValue;
F0_V14["V14 constant\n0x40000000:4\n0x40000000"]
class F0_V14 constantValue;
F0_V15["V15 constant\n0x1:4\n0x1"]
class F0_V15 constantValue;
F0_O1["O1 INT_ADD\nB1"]
F0_O2["O2 LOAD\nB1"]
class F0_O2 loadStoreOperation;
F0_O3["O3 COPY\nB1"]
F0_O4["O4 SUBPIECE\nB1"]
F0_O5["O5 SUBPIECE\nB1"]
F0_O6["O6 FLOAT_MULT\nB1"]
F0_O7["O7 INT_ADD\nB1"]
F0_O8["O8 COPY\nB1"]
F0_O9["O9 RETURN\nB1"]
F0_V9 -->|input 0| F0_O1
F0_V10 -->|input 1| F0_O1
F0_V11 -->|input 0| F0_O2
F0_O1 -->|writes u_82f100:8 / input 1| F0_O2
F0_O2 -->|writes u_82f108:8 / input 0| F0_O3
F0_O3 -->|writes u_82f110:8 / input 0| F0_O4
F0_V12 -->|input 1| F0_O4
F0_O3 -->|writes u_82f110:8 / input 0| F0_O5
F0_V13 -->|input 1| F0_O5
F0_O4 -->|writes u_82f118:4 / input 0| F0_O6
F0_V14 -->|input 1| F0_O6
F0_O6 -->|writes u_82f128:4| F0_V6
F0_O5 -->|writes u_82f120:4 / input 0| F0_O7
F0_V15 -->|input 1| F0_O7
F0_O7 -->|writes u_82f130:4 / input 0| F0_O8
F0_O8 -->|writes register:0x0:4 / input 0| F0_O9
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x82f000 + 0 | INT_ADD | V9, V10 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x82f000 + 1 | LOAD | V11, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x82f000 + 2 | COPY | V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x82f000 + 3 | SUBPIECE | V3, V12 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x82f000 + 4 | SUBPIECE | V3, V13 | V5 | true | exact under CFG |
| O6 | B1 | ram:0x82f000 + 5 | FLOAT_MULT | V4, V14 | V6 | true | exact under CFG |
| O7 | B1 | ram:0x82f000 + 6 | INT_ADD | V5, V15 | V7 | true | exact under CFG |
| O8 | B1 | ram:0x82f000 + 7 | COPY | V7 | V8 | true | exact under CFG |
| O9 | B1 | ram:0x82f000 + 8 | RETURN | V8 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_82f100:8 | O1 | — |  | yes |
| V2 | SSA output | u_82f108:8 | O2 | — |  | yes |
| V3 | SSA output | u_82f110:8 | O3 | — |  | yes |
| V4 | SSA output | u_82f118:4 | O4 | — |  | yes |
| V5 | SSA output | u_82f120:4 | O5 | — |  | yes |
| V6 | SSA output | u_82f128:4 | O6 | — |  | yes |
| V7 | SSA output | u_82f130:4 | O7 | — |  | yes |
| V8 | SSA output | register:0x0:4 | O8 | — |  | yes |
| V9 | local entry | RCX | — | — |  | yes |
| V10 | constant | 0x10:8 | — | 0x10 |  | yes |
| V11 | constant | 0x1:8 | — | 0x1 |  | yes |
| V12 | constant | 0x0:4 | — | 0x0 |  | yes |
| V13 | constant | 0x4:4 | — | 0x4 |  | yes |
| V14 | constant | 0x40000000:4 | — | 0x40000000 |  | yes |
| V15 | constant | 0x1:4 | — | 0x1 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V9 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_82f100:8 |
| RCX (register offset 0x8, 8 bytes) | O3 COPY input[0] | V2 | u_82f108:8 |
| RCX (register offset 0x8, 8 bytes) | O4 SUBPIECE input[0] | V3 | u_82f110:8 |
| RCX (register offset 0x8, 8 bytes) | O5 SUBPIECE input[0] | V3 | u_82f110:8 |
| RCX (register offset 0x8, 8 bytes) | O6 FLOAT_MULT input[0] | V4 | u_82f118:4 |
| RCX (register offset 0x8, 8 bytes) | O7 INT_ADD input[0] | V5 | u_82f120:4 |
| RCX (register offset 0x8, 8 bytes) | O8 COPY input[0] | V7 | u_82f130:4 |
| RCX (register offset 0x8, 8 bytes) | O9 RETURN input[0] | V8 | RAX slice at byte +0 (register offset 0x0, 4 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX slice at byte +0 (register offset 0x0, 4 bytes) | proven no | Exact range and 4 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 8 | none observed | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: packed_copy_chain_reader / V2 SSA output / u_82f108:8

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **8**; nodes: **7**; edges: **6**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["packed_copy_chain_reader / V1 SSA output<br/>u_82f100:8<br/>def O1"])
F0_V2(("packed_copy_chain_reader / V2 SSA output<br/>u_82f108:8<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F0_V2 traversalOrigin;
F0_V9(["packed_copy_chain_reader / V9 local entry<br/>RCX"])
class F0_V9 entryPoint;
F0_V10(["packed_copy_chain_reader / V10 constant<br/>0x10:8<br/>0x10"])
class F0_V10 constantValue;
F0_V11(["packed_copy_chain_reader / V11 constant<br/>0x1:8<br/>0x1"])
class F0_V11 constantValue;
F0_O1["packed_copy_chain_reader / O1 INT_ADD<br/>ram:0x82f000<br/>writes u_82f100:8<br/>inputs RCX, 0x10:8"]
F0_O2["packed_copy_chain_reader / O2 LOAD<br/>ram:0x82f000<br/>writes u_82f108:8<br/>inputs 0x1:8, u_82f100:8"]
class F0_O2 loadStoreOperation;
F0_O2 -->|address / must| F0_V1
F0_O1 -->|value / def-use / must| F0_V9
F0_O1 -->|value / def-use / must| F0_V10
F0_O2 -->|value / def-use / must| F0_V11
F0_V1 -->|value / def-use / must| F0_O1
F0_V2 -->|value / def-use / must| F0_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V2_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V2_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **14**; nodes: **14**; edges: **13**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V2(("packed_copy_chain_reader / V2 SSA output<br/>u_82f108:8<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F0_V2 traversalOrigin;
F0_V3(["packed_copy_chain_reader / V3 SSA output<br/>u_82f110:8<br/>def O3"])
F0_V4(["packed_copy_chain_reader / V4 SSA output<br/>u_82f118:4<br/>def O4"])
F0_V5(["packed_copy_chain_reader / V5 SSA output<br/>u_82f120:4<br/>def O5"])
F0_V6(["packed_copy_chain_reader / V6 SSA output<br/>u_82f128:4<br/>def O6"])
F0_V7(["packed_copy_chain_reader / V7 SSA output<br/>u_82f130:4<br/>def O7"])
F0_V8(["packed_copy_chain_reader / V8 SSA output<br/>register:0x0:4<br/>def O8"])
F0_O3["packed_copy_chain_reader / O3 COPY<br/>ram:0x82f000<br/>writes u_82f110:8<br/>inputs u_82f108:8"]
F0_O4["packed_copy_chain_reader / O4 SUBPIECE<br/>ram:0x82f000<br/>writes u_82f118:4<br/>inputs u_82f110:8, 0x0:4"]
F0_O5["packed_copy_chain_reader / O5 SUBPIECE<br/>ram:0x82f000<br/>writes u_82f120:4<br/>inputs u_82f110:8, 0x4:4"]
F0_O6["packed_copy_chain_reader / O6 FLOAT_MULT<br/>ram:0x82f000<br/>writes u_82f128:4<br/>inputs u_82f118:4, 0x40000000:4"]
F0_O7["packed_copy_chain_reader / O7 INT_ADD<br/>ram:0x82f000<br/>writes u_82f130:4<br/>inputs u_82f120:4, 0x1:4"]
F0_O8["packed_copy_chain_reader / O8 COPY<br/>ram:0x82f000<br/>writes register:0x0:4<br/>inputs u_82f130:4"]
F0_O9["packed_copy_chain_reader / O9 RETURN<br/>ram:0x82f000<br/>inputs register:0x0:4"]
F0_V2 -->|value / def-use / must| F0_O3
F0_V3 -->|value / def-use / must| F0_O4
F0_V3 -->|value / def-use / must| F0_O5
F0_V4 -->|value / def-use / must| F0_O6
F0_V5 -->|value / def-use / must| F0_O7
F0_V7 -->|value / def-use / must| F0_O8
F0_V8 -->|value / def-use / must| F0_O9
F0_O3 -->|value / def-use / must| F0_V3
F0_O4 -->|value / def-use / must| F0_V4
F0_O5 -->|value / def-use / must| F0_V5
F0_O6 -->|value / def-use / must| F0_V6
F0_O7 -->|value / def-use / must| F0_V7
F0_O8 -->|value / def-use / must| F0_V8
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 2: packed_copy_chain_reader / V4 SSA output / u_82f118:4

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **13**; nodes: **12**; edges: **11**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["packed_copy_chain_reader / V1 SSA output<br/>u_82f100:8<br/>def O1"])
F0_V2(["packed_copy_chain_reader / V2 SSA output<br/>u_82f108:8<br/>def O2"])
F0_V3(["packed_copy_chain_reader / V3 SSA output<br/>u_82f110:8<br/>def O3"])
F0_V4(("packed_copy_chain_reader / V4 SSA output<br/>u_82f118:4<br/>def O4<br/>[TRAVERSAL ORIGIN]"))
class F0_V4 traversalOrigin;
F0_V9(["packed_copy_chain_reader / V9 local entry<br/>RCX"])
class F0_V9 entryPoint;
F0_V10(["packed_copy_chain_reader / V10 constant<br/>0x10:8<br/>0x10"])
class F0_V10 constantValue;
F0_V11(["packed_copy_chain_reader / V11 constant<br/>0x1:8<br/>0x1"])
class F0_V11 constantValue;
F0_V12(["packed_copy_chain_reader / V12 constant<br/>0x0:4<br/>0x0"])
class F0_V12 constantValue;
F0_O1["packed_copy_chain_reader / O1 INT_ADD<br/>ram:0x82f000<br/>writes u_82f100:8<br/>inputs RCX, 0x10:8"]
F0_O2["packed_copy_chain_reader / O2 LOAD<br/>ram:0x82f000<br/>writes u_82f108:8<br/>inputs 0x1:8, u_82f100:8"]
class F0_O2 loadStoreOperation;
F0_O3["packed_copy_chain_reader / O3 COPY<br/>ram:0x82f000<br/>writes u_82f110:8<br/>inputs u_82f108:8"]
F0_O4["packed_copy_chain_reader / O4 SUBPIECE<br/>ram:0x82f000<br/>writes u_82f118:4<br/>inputs u_82f110:8, 0x0:4"]
F0_O2 -->|address / must| F0_V1
F0_O3 -->|value / def-use / must| F0_V2
F0_O4 -->|value / def-use / must| F0_V3
F0_O1 -->|value / def-use / must| F0_V9
F0_O1 -->|value / def-use / must| F0_V10
F0_O2 -->|value / def-use / must| F0_V11
F0_O4 -->|value / def-use / must| F0_V12
F0_V1 -->|value / def-use / must| F0_O1
F0_V2 -->|value / def-use / must| F0_O2
F0_V3 -->|value / def-use / must| F0_O3
F0_V4 -->|value / def-use / must| F0_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V4_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V4_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V4(("packed_copy_chain_reader / V4 SSA output<br/>u_82f118:4<br/>def O4<br/>[TRAVERSAL ORIGIN]"))
class F0_V4 traversalOrigin;
F0_V6(["packed_copy_chain_reader / V6 SSA output<br/>u_82f128:4<br/>def O6"])
F0_O6["packed_copy_chain_reader / O6 FLOAT_MULT<br/>ram:0x82f000<br/>writes u_82f128:4<br/>inputs u_82f118:4, 0x40000000:4"]
F0_V4 -->|value / def-use / must| F0_O6
F0_O6 -->|value / def-use / must| F0_V6
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 3: packed_copy_chain_reader / V5 SSA output / u_82f120:4

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **13**; nodes: **12**; edges: **11**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["packed_copy_chain_reader / V1 SSA output<br/>u_82f100:8<br/>def O1"])
F0_V2(["packed_copy_chain_reader / V2 SSA output<br/>u_82f108:8<br/>def O2"])
F0_V3(["packed_copy_chain_reader / V3 SSA output<br/>u_82f110:8<br/>def O3"])
F0_V5(("packed_copy_chain_reader / V5 SSA output<br/>u_82f120:4<br/>def O5<br/>[TRAVERSAL ORIGIN]"))
class F0_V5 traversalOrigin;
F0_V9(["packed_copy_chain_reader / V9 local entry<br/>RCX"])
class F0_V9 entryPoint;
F0_V10(["packed_copy_chain_reader / V10 constant<br/>0x10:8<br/>0x10"])
class F0_V10 constantValue;
F0_V11(["packed_copy_chain_reader / V11 constant<br/>0x1:8<br/>0x1"])
class F0_V11 constantValue;
F0_V13(["packed_copy_chain_reader / V13 constant<br/>0x4:4<br/>0x4"])
class F0_V13 constantValue;
F0_O1["packed_copy_chain_reader / O1 INT_ADD<br/>ram:0x82f000<br/>writes u_82f100:8<br/>inputs RCX, 0x10:8"]
F0_O2["packed_copy_chain_reader / O2 LOAD<br/>ram:0x82f000<br/>writes u_82f108:8<br/>inputs 0x1:8, u_82f100:8"]
class F0_O2 loadStoreOperation;
F0_O3["packed_copy_chain_reader / O3 COPY<br/>ram:0x82f000<br/>writes u_82f110:8<br/>inputs u_82f108:8"]
F0_O5["packed_copy_chain_reader / O5 SUBPIECE<br/>ram:0x82f000<br/>writes u_82f120:4<br/>inputs u_82f110:8, 0x4:4"]
F0_O2 -->|address / must| F0_V1
F0_O3 -->|value / def-use / must| F0_V2
F0_O5 -->|value / def-use / must| F0_V3
F0_O1 -->|value / def-use / must| F0_V9
F0_O1 -->|value / def-use / must| F0_V10
F0_O2 -->|value / def-use / must| F0_V11
F0_O5 -->|value / def-use / must| F0_V13
F0_V1 -->|value / def-use / must| F0_O1
F0_V2 -->|value / def-use / must| F0_O2
F0_V3 -->|value / def-use / must| F0_O3
F0_V5 -->|value / def-use / must| F0_O5
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V5_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V5_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **6**; nodes: **6**; edges: **5**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V5(("packed_copy_chain_reader / V5 SSA output<br/>u_82f120:4<br/>def O5<br/>[TRAVERSAL ORIGIN]"))
class F0_V5 traversalOrigin;
F0_V7(["packed_copy_chain_reader / V7 SSA output<br/>u_82f130:4<br/>def O7"])
F0_V8(["packed_copy_chain_reader / V8 SSA output<br/>register:0x0:4<br/>def O8"])
F0_O7["packed_copy_chain_reader / O7 INT_ADD<br/>ram:0x82f000<br/>writes u_82f130:4<br/>inputs u_82f120:4, 0x1:4"]
F0_O8["packed_copy_chain_reader / O8 COPY<br/>ram:0x82f000<br/>writes register:0x0:4<br/>inputs u_82f130:4"]
F0_O9["packed_copy_chain_reader / O9 RETURN<br/>ram:0x82f000<br/>inputs register:0x0:4"]
F0_V5 -->|value / def-use / must| F0_O7
F0_V7 -->|value / def-use / must| F0_O8
F0_V8 -->|value / def-use / must| F0_O9
F0_O7 -->|value / def-use / must| F0_V7
F0_O8 -->|value / def-use / must| F0_V8
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Transparent bit-range value flow

The service keeps every P-code operation in the canonical graph, then returns these compact routes with operation witnesses, guards, and dependency roles. Bit ranges are half-open and numbered from bit zero at the least significant end, so `[3,10)` selects bits 3 through 9. Edge labels keep canonical source-to-destination ranges even when backward arrows run toward the source. Constant fill edges state whether the selected destination bits are zero or one. When an operation splits the selected interval, each connected origin subrange is highlighted separately. `computed dependency` means the bits can influence a result; it never means that the source and destination bits are equal.

#### Value-flow selection 1: packed_copy_chain_reader / V2 / u_82f108:8 / selected bits [0,64)

#### Backward value-flow traversal

Completeness: **partial**; reason: `unresolved_memory_content_range`; visited states: **1**; transitions: **1**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_B_N0(["packed_copy_chain_reader / V2 SSA output<br/>u_82f108:8<br/>def O2<br/>selected bits [0,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF0_B_FRONTIER0(["External or unresolved source frontier"])
VF0_B_STOP0(["Traversal frontier<br/>reason: unresolved_memory_content_range<br/>node: packed_copy_chain_reader / V2 SSA output<br/>u_82f108:8<br/>def O2<br/>selected bits: [0,64&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF0_B_N0 -.->|unresolved dependency / source bits none to destination bits &#91;0,64&#41; / LOAD / role payload / LOAD is a memory-content frontier until a range-aware predecessor is proven / mapping unresolved / unknown / witnessed by packed_copy_chain_reader / O2 LOAD<br/>ram:0x82f000<br/>writes u_82f108:8<br/>inputs 0x1:8, u_82f100:8| VF0_B_FRONTIER0
VF0_B_N0 -.->|incomplete frontier / unresolved_memory_content_range / unknown| VF0_B_STOP0
class VF0_B_N0 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF0_B_FRONTIER0 flowFrontier;
class VF0_B_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **7**; transitions: **6**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_F_N1(["packed_copy_chain_reader / V2 SSA output<br/>u_82f108:8<br/>def O2<br/>selected bits [0,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF0_F_N3(["packed_copy_chain_reader / V3 SSA output<br/>u_82f110:8<br/>def O3<br/>selected bits [0,32&#41;"])
VF0_F_N0(["packed_copy_chain_reader / V3 SSA output<br/>u_82f110:8<br/>def O3<br/>selected bits [0,64&#41;"])
VF0_F_N5(["packed_copy_chain_reader / V3 SSA output<br/>u_82f110:8<br/>def O3<br/>selected bits [32,64&#41;"])
VF0_F_N2(["packed_copy_chain_reader / V4 SSA output<br/>u_82f118:4<br/>def O4<br/>selected bits [0,32&#41;"])
VF0_F_N4(["packed_copy_chain_reader / V5 SSA output<br/>u_82f120:4<br/>def O5<br/>selected bits [0,32&#41;"])
VF0_F_N6(["packed_copy_chain_reader / V6 SSA output<br/>u_82f128:4<br/>def O6<br/>selected bits [0,32&#41;"])
VF0_F_N7(["packed_copy_chain_reader / V7 SSA output<br/>u_82f130:4<br/>def O7<br/>selected bits [0,32&#41;"])
VF0_F_N8(["packed_copy_chain_reader / V8 SSA output<br/>register:0x0:4<br/>def O8<br/>selected bits [0,32&#41;"])
VF0_F_N1 -->|exact identity / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / COPY / role payload / COPY / witnessed by packed_copy_chain_reader / O3 COPY<br/>ram:0x82f000<br/>writes u_82f110:8<br/>inputs u_82f108:8| VF0_F_N0
VF0_F_N3 -->|extract/compose / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / SUBPIECE / role payload / SUBPIECE selects byte offset 0x0 / witnessed by packed_copy_chain_reader / O4 SUBPIECE<br/>ram:0x82f000<br/>writes u_82f118:4<br/>inputs u_82f110:8, 0x0:4| VF0_F_N2
VF0_F_N5 -->|extract/compose / source bits &#91;32,64&#41; to destination bits &#91;0,32&#41; / SUBPIECE / role payload / SUBPIECE selects byte offset 0x4 / witnessed by packed_copy_chain_reader / O5 SUBPIECE<br/>ram:0x82f000<br/>writes u_82f120:4<br/>inputs u_82f110:8, 0x4:4| VF0_F_N4
VF0_F_N2 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / FLOAT_MULT / role payload / FLOAT_MULT computes result bits from the selected input / conservative support / witnessed by packed_copy_chain_reader / O6 FLOAT_MULT<br/>ram:0x82f000<br/>writes u_82f128:4<br/>inputs u_82f118:4, 0x40000000:4| VF0_F_N6
VF0_F_N4 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / witnessed by packed_copy_chain_reader / O7 INT_ADD<br/>ram:0x82f000<br/>writes u_82f130:4<br/>inputs u_82f120:4, 0x1:4| VF0_F_N7
VF0_F_N7 -->|exact identity / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / COPY / role payload / COPY / witnessed by packed_copy_chain_reader / O8 COPY<br/>ram:0x82f000<br/>writes register:0x0:4<br/>inputs u_82f130:4| VF0_F_N8
class VF0_F_N1 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Value-flow selection 2: packed_copy_chain_reader / V3 / u_82f110:8 / selected bits [0,64)

#### Backward value-flow traversal

Completeness: **partial**; reason: `unresolved_memory_content_range`; visited states: **2**; transitions: **2**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF1_B_N1(["packed_copy_chain_reader / V2 SSA output<br/>u_82f108:8<br/>def O2<br/>selected bits [0,64&#41;"])
VF1_B_N0(["packed_copy_chain_reader / V3 SSA output<br/>u_82f110:8<br/>def O3<br/>selected bits [0,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF1_B_FRONTIER1(["External or unresolved source frontier"])
VF1_B_STOP0(["Traversal frontier<br/>reason: unresolved_memory_content_range<br/>node: packed_copy_chain_reader / V3 SSA output<br/>u_82f110:8<br/>def O3<br/>selected bits: [0,64&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF1_B_N0 -->|exact identity / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / COPY / role payload / COPY / witnessed by packed_copy_chain_reader / O3 COPY<br/>ram:0x82f000<br/>writes u_82f110:8<br/>inputs u_82f108:8| VF1_B_N1
VF1_B_N1 -.->|unresolved dependency / source bits none to destination bits &#91;0,64&#41; / LOAD / role payload / LOAD is a memory-content frontier until a range-aware predecessor is proven / mapping unresolved / unknown / witnessed by packed_copy_chain_reader / O2 LOAD<br/>ram:0x82f000<br/>writes u_82f108:8<br/>inputs 0x1:8, u_82f100:8| VF1_B_FRONTIER1
VF1_B_N0 -.->|incomplete frontier / unresolved_memory_content_range / unknown| VF1_B_STOP0
class VF1_B_N0 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF1_B_FRONTIER1 flowFrontier;
class VF1_B_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **6**; transitions: **5**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF1_F_N1(["packed_copy_chain_reader / V3 SSA output<br/>u_82f110:8<br/>def O3<br/>selected bits [0,32&#41;<br/>[TRAVERSAL ORIGIN RANGE]"])
VF1_F_N3(["packed_copy_chain_reader / V3 SSA output<br/>u_82f110:8<br/>def O3<br/>selected bits [32,64&#41;<br/>[TRAVERSAL ORIGIN RANGE]"])
VF1_F_N0(["packed_copy_chain_reader / V4 SSA output<br/>u_82f118:4<br/>def O4<br/>selected bits [0,32&#41;"])
VF1_F_N2(["packed_copy_chain_reader / V5 SSA output<br/>u_82f120:4<br/>def O5<br/>selected bits [0,32&#41;"])
VF1_F_N4(["packed_copy_chain_reader / V6 SSA output<br/>u_82f128:4<br/>def O6<br/>selected bits [0,32&#41;"])
VF1_F_N5(["packed_copy_chain_reader / V7 SSA output<br/>u_82f130:4<br/>def O7<br/>selected bits [0,32&#41;"])
VF1_F_N6(["packed_copy_chain_reader / V8 SSA output<br/>register:0x0:4<br/>def O8<br/>selected bits [0,32&#41;"])
VF1_F_N1 -->|extract/compose / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / SUBPIECE / role payload / SUBPIECE selects byte offset 0x0 / witnessed by packed_copy_chain_reader / O4 SUBPIECE<br/>ram:0x82f000<br/>writes u_82f118:4<br/>inputs u_82f110:8, 0x0:4| VF1_F_N0
VF1_F_N3 -->|extract/compose / source bits &#91;32,64&#41; to destination bits &#91;0,32&#41; / SUBPIECE / role payload / SUBPIECE selects byte offset 0x4 / witnessed by packed_copy_chain_reader / O5 SUBPIECE<br/>ram:0x82f000<br/>writes u_82f120:4<br/>inputs u_82f110:8, 0x4:4| VF1_F_N2
VF1_F_N0 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / FLOAT_MULT / role payload / FLOAT_MULT computes result bits from the selected input / conservative support / witnessed by packed_copy_chain_reader / O6 FLOAT_MULT<br/>ram:0x82f000<br/>writes u_82f128:4<br/>inputs u_82f118:4, 0x40000000:4| VF1_F_N4
VF1_F_N2 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / witnessed by packed_copy_chain_reader / O7 INT_ADD<br/>ram:0x82f000<br/>writes u_82f130:4<br/>inputs u_82f120:4, 0x1:4| VF1_F_N5
VF1_F_N5 -->|exact identity / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / COPY / role payload / COPY / witnessed by packed_copy_chain_reader / O8 COPY<br/>ram:0x82f000<br/>writes register:0x0:4<br/>inputs u_82f130:4| VF1_F_N6
class VF1_F_N1 valueFlowOrigin;
class VF1_F_N3 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Value-flow selection 3: packed_copy_chain_reader / V4 / u_82f118:4 / selected bits [0,32)

#### Backward value-flow traversal

Completeness: **partial**; reason: `unresolved_memory_content_range`; visited states: **3**; transitions: **3**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF2_B_N1(["packed_copy_chain_reader / V2 SSA output<br/>u_82f108:8<br/>def O2<br/>selected bits [0,32&#41;"])
VF2_B_N0(["packed_copy_chain_reader / V3 SSA output<br/>u_82f110:8<br/>def O3<br/>selected bits [0,32&#41;"])
VF2_B_N2(["packed_copy_chain_reader / V4 SSA output<br/>u_82f118:4<br/>def O4<br/>selected bits [0,32&#41;<br/>[TRAVERSAL ORIGIN]"])
VF2_B_FRONTIER2(["External or unresolved source frontier"])
VF2_B_STOP0(["Traversal frontier<br/>reason: unresolved_memory_content_range<br/>node: packed_copy_chain_reader / V4 SSA output<br/>u_82f118:4<br/>def O4<br/>selected bits: [0,32&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF2_B_N0 -->|exact identity / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / COPY / role payload / COPY / witnessed by packed_copy_chain_reader / O3 COPY<br/>ram:0x82f000<br/>writes u_82f110:8<br/>inputs u_82f108:8| VF2_B_N1
VF2_B_N2 -->|extract/compose / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / SUBPIECE / role payload / SUBPIECE selects byte offset 0x0 / witnessed by packed_copy_chain_reader / O4 SUBPIECE<br/>ram:0x82f000<br/>writes u_82f118:4<br/>inputs u_82f110:8, 0x0:4| VF2_B_N0
VF2_B_N1 -.->|unresolved dependency / source bits none to destination bits &#91;0,32&#41; / LOAD / role payload / LOAD is a memory-content frontier until a range-aware predecessor is proven / mapping unresolved / unknown / witnessed by packed_copy_chain_reader / O2 LOAD<br/>ram:0x82f000<br/>writes u_82f108:8<br/>inputs 0x1:8, u_82f100:8| VF2_B_FRONTIER2
VF2_B_N2 -.->|incomplete frontier / unresolved_memory_content_range / unknown| VF2_B_STOP0
class VF2_B_N2 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF2_B_FRONTIER2 flowFrontier;
class VF2_B_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **2**; transitions: **1**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF2_F_N1(["packed_copy_chain_reader / V4 SSA output<br/>u_82f118:4<br/>def O4<br/>selected bits [0,32&#41;<br/>[TRAVERSAL ORIGIN]"])
VF2_F_N0(["packed_copy_chain_reader / V6 SSA output<br/>u_82f128:4<br/>def O6<br/>selected bits [0,32&#41;"])
VF2_F_N1 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / FLOAT_MULT / role payload / FLOAT_MULT computes result bits from the selected input / conservative support / witnessed by packed_copy_chain_reader / O6 FLOAT_MULT<br/>ram:0x82f000<br/>writes u_82f128:4<br/>inputs u_82f118:4, 0x40000000:4| VF2_F_N0
class VF2_F_N1 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Value-flow selection 4: packed_copy_chain_reader / V5 / u_82f120:4 / selected bits [0,32)

#### Backward value-flow traversal

Completeness: **partial**; reason: `unresolved_memory_content_range`; visited states: **3**; transitions: **3**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF3_B_N1(["packed_copy_chain_reader / V2 SSA output<br/>u_82f108:8<br/>def O2<br/>selected bits [32,64&#41;"])
VF3_B_N0(["packed_copy_chain_reader / V3 SSA output<br/>u_82f110:8<br/>def O3<br/>selected bits [32,64&#41;"])
VF3_B_N2(["packed_copy_chain_reader / V5 SSA output<br/>u_82f120:4<br/>def O5<br/>selected bits [0,32&#41;<br/>[TRAVERSAL ORIGIN]"])
VF3_B_FRONTIER2(["External or unresolved source frontier"])
VF3_B_STOP0(["Traversal frontier<br/>reason: unresolved_memory_content_range<br/>node: packed_copy_chain_reader / V5 SSA output<br/>u_82f120:4<br/>def O5<br/>selected bits: [0,32&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF3_B_N0 -->|exact identity / source bits &#91;32,64&#41; to destination bits &#91;32,64&#41; / COPY / role payload / COPY / witnessed by packed_copy_chain_reader / O3 COPY<br/>ram:0x82f000<br/>writes u_82f110:8<br/>inputs u_82f108:8| VF3_B_N1
VF3_B_N2 -->|extract/compose / source bits &#91;32,64&#41; to destination bits &#91;0,32&#41; / SUBPIECE / role payload / SUBPIECE selects byte offset 0x4 / witnessed by packed_copy_chain_reader / O5 SUBPIECE<br/>ram:0x82f000<br/>writes u_82f120:4<br/>inputs u_82f110:8, 0x4:4| VF3_B_N0
VF3_B_N1 -.->|unresolved dependency / source bits none to destination bits &#91;32,64&#41; / LOAD / role payload / LOAD is a memory-content frontier until a range-aware predecessor is proven / mapping unresolved / unknown / witnessed by packed_copy_chain_reader / O2 LOAD<br/>ram:0x82f000<br/>writes u_82f108:8<br/>inputs 0x1:8, u_82f100:8| VF3_B_FRONTIER2
VF3_B_N2 -.->|incomplete frontier / unresolved_memory_content_range / unknown| VF3_B_STOP0
class VF3_B_N2 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF3_B_FRONTIER2 flowFrontier;
class VF3_B_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **3**; transitions: **2**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF3_F_N1(["packed_copy_chain_reader / V5 SSA output<br/>u_82f120:4<br/>def O5<br/>selected bits [0,32&#41;<br/>[TRAVERSAL ORIGIN]"])
VF3_F_N0(["packed_copy_chain_reader / V7 SSA output<br/>u_82f130:4<br/>def O7<br/>selected bits [0,32&#41;"])
VF3_F_N2(["packed_copy_chain_reader / V8 SSA output<br/>register:0x0:4<br/>def O8<br/>selected bits [0,32&#41;"])
VF3_F_N1 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / witnessed by packed_copy_chain_reader / O7 INT_ADD<br/>ram:0x82f000<br/>writes u_82f130:4<br/>inputs u_82f120:4, 0x1:4| VF3_F_N0
VF3_F_N0 -->|exact identity / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / COPY / role payload / COPY / witnessed by packed_copy_chain_reader / O8 COPY<br/>ram:0x82f000<br/>writes register:0x0:4<br/>inputs u_82f130:4| VF3_F_N2
class VF3_F_N1 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

