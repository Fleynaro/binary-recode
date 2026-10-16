# Global DFG Integration Report: UnmappedVbtableEntryRemainsUnresolved

An exact vbptr relocation points to an external address, but no bytes for its signed vbtable entry are installed. The service must preserve the address dependency and mark the derived field owner unresolved.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["unmapped_vbtable_entry_stays_symbolic<br/>ram:0xd40000"])
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v12-c7ab2d9aa90626a9de39f04a674564d9694deb865315afa8ec86c08ddeebf7ed` (epoch 1) pinned to Global DFG target revision 2. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| unmapped_vbtable_entry_stays_symbolic | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| unmapped_vbtable_entry_stays_symbolic | ram:0xd40000 | 1 | 10 | 14 | 0 | 3 | yes |

## Query observations

- The image section lists the known object relocation and leaves the external table unmapped; traversal ends at the table-entry dependency frontier rather than a guessed constant.

## Function unmapped_vbtable_entry_stays_symbolic

Entry: ram:0xd40000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct fx_VirtualBase { unsigned long long identity; unsigned int shared_value; };
struct fx_Derived : virtual fx_VirtualBase { unsigned int own_value; };
void inspect_unknown_table(void) {
    fx_Derived *object = (fx_Derived *)0x830000;
    void **vbtable = *(void ***)((char *)object + 0x08);
    int signed_delta = *(int *)((char *)vbtable + 0x04); // The table is outside the captured image.
    fx_VirtualBase *base = (fx_VirtualBase *)((char *)object + 0x08 + signed_delta);
    unsigned int value = base->shared_value;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd40000 | 0 | COPY | u_d40100:8 | 0x830000:8 |
| ram:0xd40000 | 1 | INT_ADD | u_d40108:8 | u_d40100:8, 0x8:8 |
| ram:0xd40000 | 2 | LOAD | u_d40110:8 | 0x1:8, u_d40108:8 |
| ram:0xd40000 | 3 | INT_ADD | u_d40118:8 | u_d40110:8, 0x4:8 |
| ram:0xd40000 | 4 | LOAD | u_d40120:4 | 0x1:8, u_d40118:8 |
| ram:0xd40000 | 5 | INT_SEXT | u_d40128:8 | u_d40120:4 |
| ram:0xd40000 | 6 | INT_ADD | u_d40130:8 | u_d40108:8, u_d40128:8 |
| ram:0xd40000 | 7 | INT_ADD | u_d40138:8 | u_d40130:8, 0x8:8 |
| ram:0xd40000 | 8 | LOAD | u_d40140:4 | 0x1:8, u_d40138:8 |
| ram:0xd40000 | 9 | RETURN | — | 0x0:8 |

### Installed machine-image inputs

These exact bytes and relocation formulas were installed in the shared Global DFG image snapshot. They are machine evidence consumed by bounded LOAD evaluation; the source sketch does not supply their values.

| Start | Size | Bytes | Permissions | Byte order |
|---|---:|---|---|---|
| `ram:0x830000` | 16 | `00000000000000000000000000000000` | read-only, non-executable | little-endian |

| Relocation place | Width | Formula | Target | Addend |
|---|---:|---|---|---:|
| `ram:0x830008` | 8 bytes | absolute | `ram:0x870000` | 0 |


### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xd40000 … ram:0xd40000\nops=10"]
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
F0_V9["V9 SSA output\nu_d40140:4"]
F0_V10["V10 constant\n0x830000:8\n0x830000"]
class F0_V10 constantValue;
F0_V11["V11 constant\n0x8:8\n0x8"]
class F0_V11 constantValue;
F0_V12["V12 constant\n0x1:8\n0x1"]
class F0_V12 constantValue;
F0_V13["V13 constant\n0x4:8\n0x4"]
class F0_V13 constantValue;
F0_V14["V14 constant\n0x0:8\n0x0"]
class F0_V14 constantValue;
F0_O1["O1 COPY\nB1"]
F0_O2["O2 INT_ADD\nB1"]
F0_O3["O3 LOAD\nB1"]
class F0_O3 loadStoreOperation;
F0_O4["O4 INT_ADD\nB1"]
F0_O5["O5 LOAD\nB1"]
class F0_O5 loadStoreOperation;
F0_O6["O6 INT_SEXT\nB1"]
F0_O7["O7 INT_ADD\nB1"]
F0_O8["O8 INT_ADD\nB1"]
F0_O9["O9 LOAD\nB1"]
class F0_O9 loadStoreOperation;
F0_O10["O10 RETURN\nB1"]
F0_V10 -->|input 0| F0_O1
F0_O1 -->|writes u_d40100:8 / input 0| F0_O2
F0_V11 -->|input 1| F0_O2
F0_V12 -->|input 0| F0_O3
F0_O2 -->|writes u_d40108:8 / input 1| F0_O3
F0_O3 -->|writes u_d40110:8 / input 0| F0_O4
F0_V13 -->|input 1| F0_O4
F0_V12 -->|input 0| F0_O5
F0_O4 -->|writes u_d40118:8 / input 1| F0_O5
F0_O5 -->|writes u_d40120:4 / input 0| F0_O6
F0_O2 -->|writes u_d40108:8 / input 0| F0_O7
F0_O6 -->|writes u_d40128:8 / input 1| F0_O7
F0_O7 -->|writes u_d40130:8 / input 0| F0_O8
F0_V11 -->|input 1| F0_O8
F0_V12 -->|input 0| F0_O9
F0_O8 -->|writes u_d40138:8 / input 1| F0_O9
F0_O9 -->|writes u_d40140:4| F0_V9
F0_V14 -->|input 0| F0_O10
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xd40000 + 0 | COPY | V10 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xd40000 + 1 | INT_ADD | V1, V11 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xd40000 + 2 | LOAD | V12, V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xd40000 + 3 | INT_ADD | V3, V13 | V4 | true | exact under CFG |
| O5 | B1 | ram:0xd40000 + 4 | LOAD | V12, V4 | V5 | true | exact under CFG |
| O6 | B1 | ram:0xd40000 + 5 | INT_SEXT | V5 | V6 | true | exact under CFG |
| O7 | B1 | ram:0xd40000 + 6 | INT_ADD | V2, V6 | V7 | true | exact under CFG |
| O8 | B1 | ram:0xd40000 + 7 | INT_ADD | V7, V11 | V8 | true | exact under CFG |
| O9 | B1 | ram:0xd40000 + 8 | LOAD | V12, V8 | V9 | true | exact under CFG |
| O10 | B1 | ram:0xd40000 + 9 | RETURN | V14 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_d40100:8 | O1 | — |  | yes |
| V2 | SSA output | u_d40108:8 | O2 | — |  | yes |
| V3 | SSA output | u_d40110:8 | O3 | — |  | yes |
| V4 | SSA output | u_d40118:8 | O4 | — |  | yes |
| V5 | SSA output | u_d40120:4 | O5 | — |  | yes |
| V6 | SSA output | u_d40128:8 | O6 | — |  | yes |
| V7 | SSA output | u_d40130:8 | O7 | — |  | yes |
| V8 | SSA output | u_d40138:8 | O8 | — |  | yes |
| V9 | SSA output | u_d40140:4 | O9 | — |  | yes |
| V10 | constant | 0x830000:8 | — | 0x830000 |  | yes |
| V11 | constant | 0x8:8 | — | 0x8 |  | yes |
| V12 | constant | 0x1:8 | — | 0x1 |  | yes |
| V13 | constant | 0x4:8 | — | 0x4 |  | yes |
| V14 | constant | 0x0:8 | — | 0x0 |  | yes |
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
| M1 | O3 | LOAD | V2 | V3 | 8 | none observed | no |
| M2 | O5 | LOAD | V4 | V5 | 4 | M1 | no |
| M3 | O9 | LOAD | V8 | V9 | 4 | M2 | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: unmapped_vbtable_entry_stays_symbolic / V7 SSA output / u_d40130:8

#### Backward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **18**; nodes: **18**; edges: **21**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["unmapped_vbtable_entry_stays_symbolic / V1 SSA output<br/>u_d40100:8<br/>def O1"])
F0_V2(["unmapped_vbtable_entry_stays_symbolic / V2 SSA output<br/>u_d40108:8<br/>def O2"])
F0_V3(["unmapped_vbtable_entry_stays_symbolic / V3 SSA output<br/>u_d40110:8<br/>def O3"])
F0_V4(["unmapped_vbtable_entry_stays_symbolic / V4 SSA output<br/>u_d40118:8<br/>def O4"])
F0_V5(["unmapped_vbtable_entry_stays_symbolic / V5 SSA output<br/>u_d40120:4<br/>def O5"])
F0_V6(["unmapped_vbtable_entry_stays_symbolic / V6 SSA output<br/>u_d40128:8<br/>def O6"])
F0_V7(("unmapped_vbtable_entry_stays_symbolic / V7 SSA output<br/>u_d40130:8<br/>def O7<br/>[TRAVERSAL ORIGIN]"))
class F0_V7 traversalOrigin;
F0_V10(["unmapped_vbtable_entry_stays_symbolic / V10 constant<br/>0x830000:8<br/>0x830000"])
class F0_V10 constantValue;
F0_V11(["unmapped_vbtable_entry_stays_symbolic / V11 constant<br/>0x8:8<br/>0x8"])
class F0_V11 constantValue;
F0_V12(["unmapped_vbtable_entry_stays_symbolic / V12 constant<br/>0x1:8<br/>0x1"])
class F0_V12 constantValue;
F0_V13(["unmapped_vbtable_entry_stays_symbolic / V13 constant<br/>0x4:8<br/>0x4"])
class F0_V13 constantValue;
F0_O1["unmapped_vbtable_entry_stays_symbolic / O1 COPY<br/>ram:0xd40000<br/>writes u_d40100:8<br/>inputs 0x830000:8"]
F0_O2["unmapped_vbtable_entry_stays_symbolic / O2 INT_ADD<br/>ram:0xd40000<br/>writes u_d40108:8<br/>inputs u_d40100:8, 0x8:8"]
F0_O3["unmapped_vbtable_entry_stays_symbolic / O3 LOAD<br/>ram:0xd40000<br/>writes u_d40110:8<br/>inputs 0x1:8, u_d40108:8"]
class F0_O3 loadStoreOperation;
F0_O4["unmapped_vbtable_entry_stays_symbolic / O4 INT_ADD<br/>ram:0xd40000<br/>writes u_d40118:8<br/>inputs u_d40110:8, 0x4:8"]
F0_O5["unmapped_vbtable_entry_stays_symbolic / O5 LOAD<br/>ram:0xd40000<br/>writes u_d40120:4<br/>inputs 0x1:8, u_d40118:8"]
class F0_O5 loadStoreOperation;
F0_O6["unmapped_vbtable_entry_stays_symbolic / O6 INT_SEXT<br/>ram:0xd40000<br/>writes u_d40128:8<br/>inputs u_d40120:4"]
F0_O7["unmapped_vbtable_entry_stays_symbolic / O7 INT_ADD<br/>ram:0xd40000<br/>writes u_d40130:8<br/>inputs u_d40108:8, u_d40128:8"]
F0_O2 -->|value / def-use / must| F0_V1
F0_O3 -->|address / must| F0_V2
F0_O7 -->|value / def-use / must| F0_V2
F0_O4 -->|value / def-use / must| F0_V3
F0_O5 -->|address / must| F0_V4
F0_O6 -->|value / def-use / must| F0_V5
F0_O7 -->|value / def-use / must| F0_V6
F0_O1 -->|value / def-use / must| F0_V10
F0_O2 -->|value / def-use / must| F0_V11
F0_O3 -->|value / def-use / must| F0_V12
F0_O5 -->|value / def-use / must| F0_V12
F0_O4 -->|value / def-use / must| F0_V13
F0_V1 -->|value / def-use / must| F0_O1
F0_O3 -.->|memory contents / unknown| F0_O1
F0_V2 -->|value / def-use / must| F0_O2
F0_V3 -->|value / def-use / must| F0_O3
F0_O5 -.->|memory contents / unknown| F0_O3
F0_V4 -->|value / def-use / must| F0_O4
F0_V5 -->|value / def-use / must| F0_O5
F0_V6 -->|value / def-use / must| F0_O6
F0_V7 -->|value / def-use / must| F0_O7
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V7_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>node: unmapped_vbtable_entry_stays_symbolic / V12 constant<br/>0x1:8<br/>0x1<br/>guard: unknown<br/>certainty: unknown"}}
F0_V12 -.->|incomplete frontier| F0_V7_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V7_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **5**; nodes: **5**; edges: **4**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V7(("unmapped_vbtable_entry_stays_symbolic / V7 SSA output<br/>u_d40130:8<br/>def O7<br/>[TRAVERSAL ORIGIN]"))
class F0_V7 traversalOrigin;
F0_V8(["unmapped_vbtable_entry_stays_symbolic / V8 SSA output<br/>u_d40138:8<br/>def O8"])
F0_V9(["unmapped_vbtable_entry_stays_symbolic / V9 SSA output<br/>u_d40140:4<br/>def O9"])
F0_O8["unmapped_vbtable_entry_stays_symbolic / O8 INT_ADD<br/>ram:0xd40000<br/>writes u_d40138:8<br/>inputs u_d40130:8, 0x8:8"]
F0_O9["unmapped_vbtable_entry_stays_symbolic / O9 LOAD<br/>ram:0xd40000<br/>writes u_d40140:4<br/>inputs 0x1:8, u_d40138:8"]
class F0_O9 loadStoreOperation;
F0_V7 -->|value / def-use / must| F0_O8
F0_V8 -->|address / must| F0_O9
F0_O8 -->|value / def-use / must| F0_V8
F0_O9 -->|value / def-use / must| F0_V9
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

