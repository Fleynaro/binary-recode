# Global DFG Integration Report: VbtableCanonicalPositiveRoutesConverge

The canonical image places the left and right vbptr slots at complete-object +0x08 and +0x20. Their signed table entries are +0x38 and +0x20, so both routes reach one shared base at +0x40 and read its +0x08 field. The right route appears first in Low P-code to verify discovery order does not choose the identity.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["canonical_vbtable_diamond_right_route_first<br/>ram:0xd32000"])
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v20-718a302b3d83030ac0c3b3eb5e48a8a0d36e9d1073e74bccd17b3d49d440f177` (epoch 1) pinned to Global DFG target revision 2. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| canonical_vbtable_diamond_right_route_first | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| canonical_vbtable_diamond_right_route_first | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| canonical_vbtable_diamond_right_route_first | ram:0xd32000 | 1 | 19 | 24 | 0 | 6 | yes |

## Query observations

- The raw bytes encode the positive displacements as little-endian 38 00 00 00 and 20 00 00 00.
- Backward raw-DFG traversal marks image-backed memory dependencies as unmodeled; exact relocation and table-byte evidence is shown separately in the machine-image and static-read sections.

## Function canonical_vbtable_diamond_right_route_first

Entry: ram:0xd32000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct fx_VBaseImage {
    void *vfptr;
    unsigned int shared_value;
};
struct fx_VLeftImage {
    void *vfptr;
    void *vbptr;
    unsigned long long left_value;
};
struct fx_VRightImage {
    void *vfptr;
    void *vbptr;
    unsigned long long right_value;
};
struct fx_VDiamondImage {
    fx_VLeftImage left;
    fx_VRightImage right;
    unsigned long long own_value;
    unsigned long long reserved;
    fx_VBaseImage shared;
};
void inspect_canonical_diamond(void) {
    fx_VDiamondImage *d = (fx_VDiamondImage *)0x880000;
    int right_delta = *(int *)((char *)*(void ***)((char *)d + 0x20) + 0x04);
    int left_delta = *(int *)((char *)*(void ***)((char *)d + 0x08) + 0x04);
    fx_VBaseImage *right = (fx_VBaseImage *)((char *)d + 0x20 + right_delta);
    fx_VBaseImage *left = (fx_VBaseImage *)((char *)d + 0x08 + left_delta);
    unsigned int right_value = right->shared_value;
    unsigned int left_value = left->shared_value;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd32000 | 0 | COPY | u_d32100:8 | 0x880000:8 |
| ram:0xd32000 | 1 | INT_ADD | u_d32108:8 | u_d32100:8, 0x18:8 |
| ram:0xd32000 | 2 | INT_ADD | u_d32110:8 | u_d32108:8, 0x8:8 |
| ram:0xd32000 | 3 | LOAD | u_d32118:8 | 0x1:8, u_d32110:8 |
| ram:0xd32000 | 4 | INT_ADD | u_d32120:8 | u_d32118:8, 0x4:8 |
| ram:0xd32000 | 5 | LOAD | u_d32128:4 | 0x1:8, u_d32120:8 |
| ram:0xd32000 | 6 | INT_SEXT | u_d32130:8 | u_d32128:4 |
| ram:0xd32000 | 7 | INT_ADD | u_d32138:8 | u_d32110:8, u_d32130:8 |
| ram:0xd32000 | 8 | INT_ADD | u_d32140:8 | u_d32138:8, 0x8:8 |
| ram:0xd32000 | 9 | LOAD | u_d32148:4 | 0x1:8, u_d32140:8 |
| ram:0xd32000 | 10 | INT_ADD | u_d32150:8 | u_d32100:8, 0x8:8 |
| ram:0xd32000 | 11 | LOAD | u_d32158:8 | 0x1:8, u_d32150:8 |
| ram:0xd32000 | 12 | INT_ADD | u_d32160:8 | u_d32158:8, 0x4:8 |
| ram:0xd32000 | 13 | LOAD | u_d32168:4 | 0x1:8, u_d32160:8 |
| ram:0xd32000 | 14 | INT_SEXT | u_d32170:8 | u_d32168:4 |
| ram:0xd32000 | 15 | INT_ADD | u_d32178:8 | u_d32150:8, u_d32170:8 |
| ram:0xd32000 | 16 | INT_ADD | u_d32180:8 | u_d32178:8, 0x8:8 |
| ram:0xd32000 | 17 | LOAD | u_d32188:4 | 0x1:8, u_d32180:8 |
| ram:0xd32000 | 18 | RETURN | — | 0x0:8 |

### Installed machine-image inputs

These exact bytes and relocation formulas were installed in the shared Global DFG image snapshot. They are machine evidence consumed by bounded LOAD evaluation; the source sketch does not supply their values.

| Start | Size | Bytes | Permissions | Byte order |
|---|---:|---|---|---|
| `ram:0x880000` | 80 | `0000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000` | read-only, non-executable | little-endian |
| `ram:0x8a0000` | 8 | `0000000038000000` | read-only, non-executable | little-endian |
| `ram:0x8a0100` | 8 | `0000000020000000` | read-only, non-executable | little-endian |

| Relocation place | Width | Formula | Target | Addend |
|---|---:|---|---|---:|
| `ram:0x880008` | 8 bytes | absolute | `ram:0x8a0000` | 0 |
| `ram:0x880020` | 8 bytes | absolute | `ram:0x8a0100` | 0 |


### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xd32000 … ram:0xd32000\nops=19"]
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
F0_V10["V10 SSA output\nu_d32148:4"]
F0_V18["V18 SSA output\nu_d32188:4"]
F0_V19["V19 constant\n0x880000:8\n0x880000"]
class F0_V19 constantValue;
F0_V20["V20 constant\n0x18:8\n0x18"]
class F0_V20 constantValue;
F0_V21["V21 constant\n0x8:8\n0x8"]
class F0_V21 constantValue;
F0_V22["V22 constant\n0x1:8\n0x1"]
class F0_V22 constantValue;
F0_V23["V23 constant\n0x4:8\n0x4"]
class F0_V23 constantValue;
F0_V24["V24 constant\n0x0:8\n0x0"]
class F0_V24 constantValue;
F0_O1["O1 COPY\nB1"]
F0_O2["O2 INT_ADD\nB1"]
F0_O3["O3 INT_ADD\nB1"]
F0_O4["O4 LOAD\nB1"]
class F0_O4 loadStoreOperation;
F0_O5["O5 INT_ADD\nB1"]
F0_O6["O6 LOAD\nB1"]
class F0_O6 loadStoreOperation;
F0_O7["O7 INT_SEXT\nB1"]
F0_O8["O8 INT_ADD\nB1"]
F0_O9["O9 INT_ADD\nB1"]
F0_O10["O10 LOAD\nB1"]
class F0_O10 loadStoreOperation;
F0_O11["O11 INT_ADD\nB1"]
F0_O12["O12 LOAD\nB1"]
class F0_O12 loadStoreOperation;
F0_O13["O13 INT_ADD\nB1"]
F0_O14["O14 LOAD\nB1"]
class F0_O14 loadStoreOperation;
F0_O15["O15 INT_SEXT\nB1"]
F0_O16["O16 INT_ADD\nB1"]
F0_O17["O17 INT_ADD\nB1"]
F0_O18["O18 LOAD\nB1"]
class F0_O18 loadStoreOperation;
F0_O19["O19 RETURN\nB1"]
F0_V19 -->|input 0| F0_O1
F0_O1 -->|writes u_d32100:8 / input 0| F0_O2
F0_V20 -->|input 1| F0_O2
F0_O2 -->|writes u_d32108:8 / input 0| F0_O3
F0_V21 -->|input 1| F0_O3
F0_V22 -->|input 0| F0_O4
F0_O3 -->|writes u_d32110:8 / input 1| F0_O4
F0_O4 -->|writes u_d32118:8 / input 0| F0_O5
F0_V23 -->|input 1| F0_O5
F0_V22 -->|input 0| F0_O6
F0_O5 -->|writes u_d32120:8 / input 1| F0_O6
F0_O6 -->|writes u_d32128:4 / input 0| F0_O7
F0_O3 -->|writes u_d32110:8 / input 0| F0_O8
F0_O7 -->|writes u_d32130:8 / input 1| F0_O8
F0_O8 -->|writes u_d32138:8 / input 0| F0_O9
F0_V21 -->|input 1| F0_O9
F0_V22 -->|input 0| F0_O10
F0_O9 -->|writes u_d32140:8 / input 1| F0_O10
F0_O10 -->|writes u_d32148:4| F0_V10
F0_O1 -->|writes u_d32100:8 / input 0| F0_O11
F0_V21 -->|input 1| F0_O11
F0_V22 -->|input 0| F0_O12
F0_O11 -->|writes u_d32150:8 / input 1| F0_O12
F0_O12 -->|writes u_d32158:8 / input 0| F0_O13
F0_V23 -->|input 1| F0_O13
F0_V22 -->|input 0| F0_O14
F0_O13 -->|writes u_d32160:8 / input 1| F0_O14
F0_O14 -->|writes u_d32168:4 / input 0| F0_O15
F0_O11 -->|writes u_d32150:8 / input 0| F0_O16
F0_O15 -->|writes u_d32170:8 / input 1| F0_O16
F0_O16 -->|writes u_d32178:8 / input 0| F0_O17
F0_V21 -->|input 1| F0_O17
F0_V22 -->|input 0| F0_O18
F0_O17 -->|writes u_d32180:8 / input 1| F0_O18
F0_O18 -->|writes u_d32188:4| F0_V18
F0_V24 -->|input 0| F0_O19
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xd32000 + 0 | COPY | V19 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xd32000 + 1 | INT_ADD | V1, V20 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xd32000 + 2 | INT_ADD | V2, V21 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xd32000 + 3 | LOAD | V22, V3 | V4 | true | exact under CFG |
| O5 | B1 | ram:0xd32000 + 4 | INT_ADD | V4, V23 | V5 | true | exact under CFG |
| O6 | B1 | ram:0xd32000 + 5 | LOAD | V22, V5 | V6 | true | exact under CFG |
| O7 | B1 | ram:0xd32000 + 6 | INT_SEXT | V6 | V7 | true | exact under CFG |
| O8 | B1 | ram:0xd32000 + 7 | INT_ADD | V3, V7 | V8 | true | exact under CFG |
| O9 | B1 | ram:0xd32000 + 8 | INT_ADD | V8, V21 | V9 | true | exact under CFG |
| O10 | B1 | ram:0xd32000 + 9 | LOAD | V22, V9 | V10 | true | exact under CFG |
| O11 | B1 | ram:0xd32000 + 10 | INT_ADD | V1, V21 | V11 | true | exact under CFG |
| O12 | B1 | ram:0xd32000 + 11 | LOAD | V22, V11 | V12 | true | exact under CFG |
| O13 | B1 | ram:0xd32000 + 12 | INT_ADD | V12, V23 | V13 | true | exact under CFG |
| O14 | B1 | ram:0xd32000 + 13 | LOAD | V22, V13 | V14 | true | exact under CFG |
| O15 | B1 | ram:0xd32000 + 14 | INT_SEXT | V14 | V15 | true | exact under CFG |
| O16 | B1 | ram:0xd32000 + 15 | INT_ADD | V11, V15 | V16 | true | exact under CFG |
| O17 | B1 | ram:0xd32000 + 16 | INT_ADD | V16, V21 | V17 | true | exact under CFG |
| O18 | B1 | ram:0xd32000 + 17 | LOAD | V22, V17 | V18 | true | exact under CFG |
| O19 | B1 | ram:0xd32000 + 18 | RETURN | V24 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_d32100:8 | O1 | — |  | yes |
| V2 | SSA output | u_d32108:8 | O2 | — |  | yes |
| V3 | SSA output | u_d32110:8 | O3 | — |  | yes |
| V4 | SSA output | u_d32118:8 | O4 | — |  | yes |
| V5 | SSA output | u_d32120:8 | O5 | — |  | yes |
| V6 | SSA output | u_d32128:4 | O6 | — |  | yes |
| V7 | SSA output | u_d32130:8 | O7 | — |  | yes |
| V8 | SSA output | u_d32138:8 | O8 | — |  | yes |
| V9 | SSA output | u_d32140:8 | O9 | — |  | yes |
| V10 | SSA output | u_d32148:4 | O10 | — |  | yes |
| V11 | SSA output | u_d32150:8 | O11 | — |  | yes |
| V12 | SSA output | u_d32158:8 | O12 | — |  | yes |
| V13 | SSA output | u_d32160:8 | O13 | — |  | yes |
| V14 | SSA output | u_d32168:4 | O14 | — |  | yes |
| V15 | SSA output | u_d32170:8 | O15 | — |  | yes |
| V16 | SSA output | u_d32178:8 | O16 | — |  | yes |
| V17 | SSA output | u_d32180:8 | O17 | — |  | yes |
| V18 | SSA output | u_d32188:4 | O18 | — |  | yes |
| V19 | constant | 0x880000:8 | — | 0x880000 |  | yes |
| V20 | constant | 0x18:8 | — | 0x18 |  | yes |
| V21 | constant | 0x8:8 | — | 0x8 |  | yes |
| V22 | constant | 0x1:8 | — | 0x1 |  | yes |
| V23 | constant | 0x4:8 | — | 0x4 |  | yes |
| V24 | constant | 0x0:8 | — | 0x0 |  | yes |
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
| M1 | O4 | LOAD | V3 | V4 | 8 | none observed | no |
| M2 | O6 | LOAD | V5 | V6 | 4 | M1 | no |
| M3 | O10 | LOAD | V9 | V10 | 4 | M2 | no |
| M4 | O12 | LOAD | V11 | V12 | 8 | M3 | no |
| M5 | O14 | LOAD | V13 | V14 | 4 | M4 | no |
| M6 | O18 | LOAD | V17 | V18 | 4 | M5 | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: canonical_vbtable_diamond_right_route_first / V8 SSA output / u_d32138:8

#### Backward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **21**; nodes: **21**; edges: **24**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["canonical_vbtable_diamond_right_route_first / V1 SSA output<br/>u_d32100:8<br/>def O1"])
F0_V2(["canonical_vbtable_diamond_right_route_first / V2 SSA output<br/>u_d32108:8<br/>def O2"])
F0_V3(["canonical_vbtable_diamond_right_route_first / V3 SSA output<br/>u_d32110:8<br/>def O3"])
F0_V4(["canonical_vbtable_diamond_right_route_first / V4 SSA output<br/>u_d32118:8<br/>def O4"])
F0_V5(["canonical_vbtable_diamond_right_route_first / V5 SSA output<br/>u_d32120:8<br/>def O5"])
F0_V6(["canonical_vbtable_diamond_right_route_first / V6 SSA output<br/>u_d32128:4<br/>def O6"])
F0_V7(["canonical_vbtable_diamond_right_route_first / V7 SSA output<br/>u_d32130:8<br/>def O7"])
F0_V8(("canonical_vbtable_diamond_right_route_first / V8 SSA output<br/>u_d32138:8<br/>def O8<br/>[TRAVERSAL ORIGIN]"))
class F0_V8 traversalOrigin;
F0_V19(["canonical_vbtable_diamond_right_route_first / V19 constant<br/>0x880000:8<br/>0x880000"])
class F0_V19 constantValue;
F0_V20(["canonical_vbtable_diamond_right_route_first / V20 constant<br/>0x18:8<br/>0x18"])
class F0_V20 constantValue;
F0_V21(["canonical_vbtable_diamond_right_route_first / V21 constant<br/>0x8:8<br/>0x8"])
class F0_V21 constantValue;
F0_V22(["canonical_vbtable_diamond_right_route_first / V22 constant<br/>0x1:8<br/>0x1"])
class F0_V22 constantValue;
F0_V23(["canonical_vbtable_diamond_right_route_first / V23 constant<br/>0x4:8<br/>0x4"])
class F0_V23 constantValue;
F0_O1["canonical_vbtable_diamond_right_route_first / O1 COPY<br/>ram:0xd32000<br/>writes u_d32100:8<br/>inputs 0x880000:8"]
F0_O2["canonical_vbtable_diamond_right_route_first / O2 INT_ADD<br/>ram:0xd32000<br/>writes u_d32108:8<br/>inputs u_d32100:8, 0x18:8"]
F0_O3["canonical_vbtable_diamond_right_route_first / O3 INT_ADD<br/>ram:0xd32000<br/>writes u_d32110:8<br/>inputs u_d32108:8, 0x8:8"]
F0_O4["canonical_vbtable_diamond_right_route_first / O4 LOAD<br/>ram:0xd32000<br/>writes u_d32118:8<br/>inputs 0x1:8, u_d32110:8"]
class F0_O4 loadStoreOperation;
F0_O5["canonical_vbtable_diamond_right_route_first / O5 INT_ADD<br/>ram:0xd32000<br/>writes u_d32120:8<br/>inputs u_d32118:8, 0x4:8"]
F0_O6["canonical_vbtable_diamond_right_route_first / O6 LOAD<br/>ram:0xd32000<br/>writes u_d32128:4<br/>inputs 0x1:8, u_d32120:8"]
class F0_O6 loadStoreOperation;
F0_O7["canonical_vbtable_diamond_right_route_first / O7 INT_SEXT<br/>ram:0xd32000<br/>writes u_d32130:8<br/>inputs u_d32128:4"]
F0_O8["canonical_vbtable_diamond_right_route_first / O8 INT_ADD<br/>ram:0xd32000<br/>writes u_d32138:8<br/>inputs u_d32110:8, u_d32130:8"]
F0_O2 -->|value / def-use / must| F0_V1
F0_O3 -->|value / def-use / must| F0_V2
F0_O4 -->|address / must| F0_V3
F0_O8 -->|value / def-use / must| F0_V3
F0_O5 -->|value / def-use / must| F0_V4
F0_O6 -->|address / must| F0_V5
F0_O7 -->|value / def-use / must| F0_V6
F0_O8 -->|value / def-use / must| F0_V7
F0_O1 -->|value / def-use / must| F0_V19
F0_O2 -->|value / def-use / must| F0_V20
F0_O3 -->|value / def-use / must| F0_V21
F0_O4 -->|value / def-use / must| F0_V22
F0_O6 -->|value / def-use / must| F0_V22
F0_O5 -->|value / def-use / must| F0_V23
F0_V1 -->|value / def-use / must| F0_O1
F0_O4 -.->|memory contents / unknown| F0_O1
F0_V2 -->|value / def-use / must| F0_O2
F0_V3 -->|value / def-use / must| F0_O3
F0_V4 -->|value / def-use / must| F0_O4
F0_O6 -.->|memory contents / unknown| F0_O4
F0_V5 -->|value / def-use / must| F0_O5
F0_V6 -->|value / def-use / must| F0_O6
F0_V7 -->|value / def-use / must| F0_O7
F0_V8 -->|value / def-use / must| F0_O8
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V8_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V8_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **5**; nodes: **5**; edges: **4**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V8(("canonical_vbtable_diamond_right_route_first / V8 SSA output<br/>u_d32138:8<br/>def O8<br/>[TRAVERSAL ORIGIN]"))
class F0_V8 traversalOrigin;
F0_V9(["canonical_vbtable_diamond_right_route_first / V9 SSA output<br/>u_d32140:8<br/>def O9"])
F0_V10(["canonical_vbtable_diamond_right_route_first / V10 SSA output<br/>u_d32148:4<br/>def O10"])
F0_O9["canonical_vbtable_diamond_right_route_first / O9 INT_ADD<br/>ram:0xd32000<br/>writes u_d32140:8<br/>inputs u_d32138:8, 0x8:8"]
F0_O10["canonical_vbtable_diamond_right_route_first / O10 LOAD<br/>ram:0xd32000<br/>writes u_d32148:4<br/>inputs 0x1:8, u_d32140:8"]
class F0_O10 loadStoreOperation;
F0_V8 -->|value / def-use / must| F0_O9
F0_V9 -->|address / must| F0_O10
F0_O9 -->|value / def-use / must| F0_V9
F0_O10 -->|value / def-use / must| F0_V10
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 2: canonical_vbtable_diamond_right_route_first / V16 SSA output / u_d32178:8

#### Backward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **18**; nodes: **18**; edges: **21**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["canonical_vbtable_diamond_right_route_first / V1 SSA output<br/>u_d32100:8<br/>def O1"])
F0_V11(["canonical_vbtable_diamond_right_route_first / V11 SSA output<br/>u_d32150:8<br/>def O11"])
F0_V12(["canonical_vbtable_diamond_right_route_first / V12 SSA output<br/>u_d32158:8<br/>def O12"])
F0_V13(["canonical_vbtable_diamond_right_route_first / V13 SSA output<br/>u_d32160:8<br/>def O13"])
F0_V14(["canonical_vbtable_diamond_right_route_first / V14 SSA output<br/>u_d32168:4<br/>def O14"])
F0_V15(["canonical_vbtable_diamond_right_route_first / V15 SSA output<br/>u_d32170:8<br/>def O15"])
F0_V16(("canonical_vbtable_diamond_right_route_first / V16 SSA output<br/>u_d32178:8<br/>def O16<br/>[TRAVERSAL ORIGIN]"))
class F0_V16 traversalOrigin;
F0_V19(["canonical_vbtable_diamond_right_route_first / V19 constant<br/>0x880000:8<br/>0x880000"])
class F0_V19 constantValue;
F0_V21(["canonical_vbtable_diamond_right_route_first / V21 constant<br/>0x8:8<br/>0x8"])
class F0_V21 constantValue;
F0_V22(["canonical_vbtable_diamond_right_route_first / V22 constant<br/>0x1:8<br/>0x1"])
class F0_V22 constantValue;
F0_V23(["canonical_vbtable_diamond_right_route_first / V23 constant<br/>0x4:8<br/>0x4"])
class F0_V23 constantValue;
F0_O1["canonical_vbtable_diamond_right_route_first / O1 COPY<br/>ram:0xd32000<br/>writes u_d32100:8<br/>inputs 0x880000:8"]
F0_O11["canonical_vbtable_diamond_right_route_first / O11 INT_ADD<br/>ram:0xd32000<br/>writes u_d32150:8<br/>inputs u_d32100:8, 0x8:8"]
F0_O12["canonical_vbtable_diamond_right_route_first / O12 LOAD<br/>ram:0xd32000<br/>writes u_d32158:8<br/>inputs 0x1:8, u_d32150:8"]
class F0_O12 loadStoreOperation;
F0_O13["canonical_vbtable_diamond_right_route_first / O13 INT_ADD<br/>ram:0xd32000<br/>writes u_d32160:8<br/>inputs u_d32158:8, 0x4:8"]
F0_O14["canonical_vbtable_diamond_right_route_first / O14 LOAD<br/>ram:0xd32000<br/>writes u_d32168:4<br/>inputs 0x1:8, u_d32160:8"]
class F0_O14 loadStoreOperation;
F0_O15["canonical_vbtable_diamond_right_route_first / O15 INT_SEXT<br/>ram:0xd32000<br/>writes u_d32170:8<br/>inputs u_d32168:4"]
F0_O16["canonical_vbtable_diamond_right_route_first / O16 INT_ADD<br/>ram:0xd32000<br/>writes u_d32178:8<br/>inputs u_d32150:8, u_d32170:8"]
F0_O11 -->|value / def-use / must| F0_V1
F0_O12 -->|address / must| F0_V11
F0_O16 -->|value / def-use / must| F0_V11
F0_O13 -->|value / def-use / must| F0_V12
F0_O14 -->|address / must| F0_V13
F0_O15 -->|value / def-use / must| F0_V14
F0_O16 -->|value / def-use / must| F0_V15
F0_O1 -->|value / def-use / must| F0_V19
F0_O11 -->|value / def-use / must| F0_V21
F0_O12 -->|value / def-use / must| F0_V22
F0_O14 -->|value / def-use / must| F0_V22
F0_O13 -->|value / def-use / must| F0_V23
F0_V1 -->|value / def-use / must| F0_O1
F0_O12 -.->|memory contents / unknown| F0_O1
F0_V11 -->|value / def-use / must| F0_O11
F0_V12 -->|value / def-use / must| F0_O12
F0_O14 -.->|memory contents / unknown| F0_O12
F0_V13 -->|value / def-use / must| F0_O13
F0_V14 -->|value / def-use / must| F0_O14
F0_V15 -->|value / def-use / must| F0_O15
F0_V16 -->|value / def-use / must| F0_O16
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V16_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V16_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **5**; nodes: **5**; edges: **4**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V16(("canonical_vbtable_diamond_right_route_first / V16 SSA output<br/>u_d32178:8<br/>def O16<br/>[TRAVERSAL ORIGIN]"))
class F0_V16 traversalOrigin;
F0_V17(["canonical_vbtable_diamond_right_route_first / V17 SSA output<br/>u_d32180:8<br/>def O17"])
F0_V18(["canonical_vbtable_diamond_right_route_first / V18 SSA output<br/>u_d32188:4<br/>def O18"])
F0_O17["canonical_vbtable_diamond_right_route_first / O17 INT_ADD<br/>ram:0xd32000<br/>writes u_d32180:8<br/>inputs u_d32178:8, 0x8:8"]
F0_O18["canonical_vbtable_diamond_right_route_first / O18 LOAD<br/>ram:0xd32000<br/>writes u_d32188:4<br/>inputs 0x1:8, u_d32180:8"]
class F0_O18 loadStoreOperation;
F0_V16 -->|value / def-use / must| F0_O17
F0_V17 -->|address / must| F0_O18
F0_O17 -->|value / def-use / must| F0_V17
F0_O18 -->|value / def-use / must| F0_V18
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

