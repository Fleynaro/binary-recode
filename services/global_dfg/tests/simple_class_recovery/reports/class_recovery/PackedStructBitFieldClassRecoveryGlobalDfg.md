# Global DFG Integration Report: PackedStructBitFieldClassRecoveryGlobalDfg

One 16-bit packed container is loaded from object offset 0x20, split into three adjacent fields of three, seven, and six bits, updated through mask/shift/composition operations, and stored back as a full two-byte value. Transparent value-flow routes expose exact extraction and computed update semantics.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["packed_flags_update<br/>ram:0x60000"])
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
```

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| packed_flags_update | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| packed_flags_update | ram:0x60000 | 1 | 20 | 28 | 0 | 2 | yes |

## Query observations

- The memory fact is a two-byte LOAD/STORE at object offset 0x20; the analyzer does not invent narrow byte accesses.
- The low field occupies loaded bits [0,3); the following field occupies unaligned bits [3,10).
- The upper generation field occupies bits [10,16), so the three recovered fields partition the full word.
- Computed increment dependencies for mode and generation remain conservative and are never labeled exact copies.

## Function packed_flags_update

Entry: ram:0x60000; local graph revision: 1; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct PackedFlags {
    unsigned short enabled : 3;
    unsigned short mode : 7;
    unsigned short generation : 6;
};

unsigned short packed_flags_update(PackedFlags *p) {
    unsigned short raw = load_2_bytes((char *)p + 0x20);
    unsigned short enabled = raw & 0x7;
    unsigned short mode = (raw >> 3) & 0x7f;
    unsigned short generation = (raw >> 10) & 0x3f;
    unsigned short next_mode = (mode + 1) & 0x7f;
    unsigned short next_generation = (generation + 1) & 0x3f;
    unsigned short updated = enabled | (next_mode << 3) | (next_generation << 10);
    store_2_bytes((char *)p + 0x20, updated);
    return enabled;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x60000 | 0 | INT_ADD | u_60010:8 | RCX, 0x20:8 |
| ram:0x60001 | 0 | LOAD | u_60018:2 | 0x1:8, u_60010:8 |
| ram:0x60002 | 0 | INT_AND | u_60030:2 | u_60018:2, 0x7:2 |
| ram:0x60003 | 0 | INT_RIGHT | u_60032:2 | u_60018:2, 0x3:2 |
| ram:0x60004 | 0 | INT_AND | u_60034:2 | u_60032:2, 0x7f:2 |
| ram:0x60005 | 0 | INT_ADD | u_60036:2 | u_60034:2, 0x1:2 |
| ram:0x60006 | 0 | INT_AND | u_60038:2 | u_60036:2, 0x7f:2 |
| ram:0x60007 | 0 | INT_LEFT | u_6003a:2 | u_60038:2, 0x3:2 |
| ram:0x60008 | 0 | INT_RIGHT | u_60040:2 | u_60018:2, 0xa:2 |
| ram:0x60009 | 0 | INT_AND | u_60042:2 | u_60040:2, 0x3f:2 |
| ram:0x6000a | 0 | INT_ADD | u_60044:2 | u_60042:2, 0x1:2 |
| ram:0x6000b | 0 | INT_AND | u_60046:2 | u_60044:2, 0x3f:2 |
| ram:0x6000c | 0 | INT_LEFT | u_60050:2 | u_60046:2, 0xa:2 |
| ram:0x6000d | 0 | INT_AND | u_6003c:2 | u_60018:2, 0x7:2 |
| ram:0x6000e | 0 | INT_OR | u_60052:2 | u_6003c:2, u_6003a:2 |
| ram:0x6000f | 0 | INT_OR | u_60054:2 | u_60052:2, u_60050:2 |
| ram:0x60010 | 0 | INT_ADD | u_60060:8 | RCX, 0x20:8 |
| ram:0x60011 | 0 | STORE | — | 0x1:8, u_60060:8, u_60054:2 |
| ram:0x60012 | 0 | COPY | register:0x0:2 | u_60030:2 |
| ram:0x60013 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x60000 … ram:0x60013\nops=20"]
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
F0_V18["V18 SSA output\nregister:0x0:2"]
F0_V19["V19 local entry\nRCX"]
class F0_V19 entryPoint;
F0_V20["V20 constant\n0x20:8\n0x20"]
class F0_V20 constantValue;
F0_V21["V21 constant\n0x1:8\n0x1"]
class F0_V21 constantValue;
F0_V22["V22 constant\n0x7:2\n0x7"]
class F0_V22 constantValue;
F0_V23["V23 constant\n0x3:2\n0x3"]
class F0_V23 constantValue;
F0_V24["V24 constant\n0x7f:2\n0x7f"]
class F0_V24 constantValue;
F0_V25["V25 constant\n0x1:2\n0x1"]
class F0_V25 constantValue;
F0_V26["V26 constant\n0xa:2\n0xa"]
class F0_V26 constantValue;
F0_V27["V27 constant\n0x3f:2\n0x3f"]
class F0_V27 constantValue;
F0_V28["V28 constant\n0x0:8\n0x0"]
class F0_V28 constantValue;
F0_O1["O1 INT_ADD\nB1"]
F0_O2["O2 LOAD\nB1"]
class F0_O2 loadStoreOperation;
F0_O3["O3 INT_AND\nB1"]
F0_O4["O4 INT_RIGHT\nB1"]
F0_O5["O5 INT_AND\nB1"]
F0_O6["O6 INT_ADD\nB1"]
F0_O7["O7 INT_AND\nB1"]
F0_O8["O8 INT_LEFT\nB1"]
F0_O9["O9 INT_RIGHT\nB1"]
F0_O10["O10 INT_AND\nB1"]
F0_O11["O11 INT_ADD\nB1"]
F0_O12["O12 INT_AND\nB1"]
F0_O13["O13 INT_LEFT\nB1"]
F0_O14["O14 INT_AND\nB1"]
F0_O15["O15 INT_OR\nB1"]
F0_O16["O16 INT_OR\nB1"]
F0_O17["O17 INT_ADD\nB1"]
F0_O18["O18 STORE\nB1"]
class F0_O18 loadStoreOperation;
F0_O19["O19 COPY\nB1"]
F0_O20["O20 RETURN\nB1"]
F0_V19 -->|input 0| F0_O1
F0_V20 -->|input 1| F0_O1
F0_V21 -->|input 0| F0_O2
F0_O1 -->|writes u_60010:8 / input 1| F0_O2
F0_O2 -->|writes u_60018:2 / input 0| F0_O3
F0_V22 -->|input 1| F0_O3
F0_O2 -->|writes u_60018:2 / input 0| F0_O4
F0_V23 -->|input 1| F0_O4
F0_O4 -->|writes u_60032:2 / input 0| F0_O5
F0_V24 -->|input 1| F0_O5
F0_O5 -->|writes u_60034:2 / input 0| F0_O6
F0_V25 -->|input 1| F0_O6
F0_O6 -->|writes u_60036:2 / input 0| F0_O7
F0_V24 -->|input 1| F0_O7
F0_O7 -->|writes u_60038:2 / input 0| F0_O8
F0_V23 -->|input 1| F0_O8
F0_O2 -->|writes u_60018:2 / input 0| F0_O9
F0_V26 -->|input 1| F0_O9
F0_O9 -->|writes u_60040:2 / input 0| F0_O10
F0_V27 -->|input 1| F0_O10
F0_O10 -->|writes u_60042:2 / input 0| F0_O11
F0_V25 -->|input 1| F0_O11
F0_O11 -->|writes u_60044:2 / input 0| F0_O12
F0_V27 -->|input 1| F0_O12
F0_O12 -->|writes u_60046:2 / input 0| F0_O13
F0_V26 -->|input 1| F0_O13
F0_O2 -->|writes u_60018:2 / input 0| F0_O14
F0_V22 -->|input 1| F0_O14
F0_O14 -->|writes u_6003c:2 / input 0| F0_O15
F0_O8 -->|writes u_6003a:2 / input 1| F0_O15
F0_O15 -->|writes u_60052:2 / input 0| F0_O16
F0_O13 -->|writes u_60050:2 / input 1| F0_O16
F0_V19 -->|input 0| F0_O17
F0_V20 -->|input 1| F0_O17
F0_V21 -->|input 0| F0_O18
F0_O17 -->|writes u_60060:8 / input 1| F0_O18
F0_O16 -->|writes u_60054:2 / input 2| F0_O18
F0_O3 -->|writes u_60030:2 / input 0| F0_O19
F0_O19 -->|writes register:0x0:2| F0_V18
F0_V28 -->|input 0| F0_O20
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x60000 + 0 | INT_ADD | V19, V20 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x60001 + 0 | LOAD | V21, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x60002 + 0 | INT_AND | V2, V22 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x60003 + 0 | INT_RIGHT | V2, V23 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x60004 + 0 | INT_AND | V4, V24 | V5 | true | exact under CFG |
| O6 | B1 | ram:0x60005 + 0 | INT_ADD | V5, V25 | V6 | true | exact under CFG |
| O7 | B1 | ram:0x60006 + 0 | INT_AND | V6, V24 | V7 | true | exact under CFG |
| O8 | B1 | ram:0x60007 + 0 | INT_LEFT | V7, V23 | V8 | true | exact under CFG |
| O9 | B1 | ram:0x60008 + 0 | INT_RIGHT | V2, V26 | V9 | true | exact under CFG |
| O10 | B1 | ram:0x60009 + 0 | INT_AND | V9, V27 | V10 | true | exact under CFG |
| O11 | B1 | ram:0x6000a + 0 | INT_ADD | V10, V25 | V11 | true | exact under CFG |
| O12 | B1 | ram:0x6000b + 0 | INT_AND | V11, V27 | V12 | true | exact under CFG |
| O13 | B1 | ram:0x6000c + 0 | INT_LEFT | V12, V26 | V13 | true | exact under CFG |
| O14 | B1 | ram:0x6000d + 0 | INT_AND | V2, V22 | V14 | true | exact under CFG |
| O15 | B1 | ram:0x6000e + 0 | INT_OR | V14, V8 | V15 | true | exact under CFG |
| O16 | B1 | ram:0x6000f + 0 | INT_OR | V15, V13 | V16 | true | exact under CFG |
| O17 | B1 | ram:0x60010 + 0 | INT_ADD | V19, V20 | V17 | true | exact under CFG |
| O18 | B1 | ram:0x60011 + 0 | STORE | V21, V17, V16 | — | true | exact under CFG |
| O19 | B1 | ram:0x60012 + 0 | COPY | V3 | V18 | true | exact under CFG |
| O20 | B1 | ram:0x60013 + 0 | RETURN | V28 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_60010:8 | O1 | — |  | yes |
| V2 | SSA output | u_60018:2 | O2 | — |  | yes |
| V3 | SSA output | u_60030:2 | O3 | — |  | yes |
| V4 | SSA output | u_60032:2 | O4 | — |  | yes |
| V5 | SSA output | u_60034:2 | O5 | — |  | yes |
| V6 | SSA output | u_60036:2 | O6 | — |  | yes |
| V7 | SSA output | u_60038:2 | O7 | — |  | yes |
| V8 | SSA output | u_6003a:2 | O8 | — |  | yes |
| V9 | SSA output | u_60040:2 | O9 | — |  | yes |
| V10 | SSA output | u_60042:2 | O10 | — |  | yes |
| V11 | SSA output | u_60044:2 | O11 | — |  | yes |
| V12 | SSA output | u_60046:2 | O12 | — |  | yes |
| V13 | SSA output | u_60050:2 | O13 | — |  | yes |
| V14 | SSA output | u_6003c:2 | O14 | — |  | yes |
| V15 | SSA output | u_60052:2 | O15 | — |  | yes |
| V16 | SSA output | u_60054:2 | O16 | — |  | yes |
| V17 | SSA output | u_60060:8 | O17 | — |  | yes |
| V18 | SSA output | register:0x0:2 | O19 | — |  | yes |
| V19 | local entry | RCX | — | — |  | yes |
| V20 | constant | 0x20:8 | — | 0x20 |  | yes |
| V21 | constant | 0x1:8 | — | 0x1 |  | yes |
| V22 | constant | 0x7:2 | — | 0x7 |  | yes |
| V23 | constant | 0x3:2 | — | 0x3 |  | yes |
| V24 | constant | 0x7f:2 | — | 0x7f |  | yes |
| V25 | constant | 0x1:2 | — | 0x1 |  | yes |
| V26 | constant | 0xa:2 | — | 0xa |  | yes |
| V27 | constant | 0x3f:2 | — | 0x3f |  | yes |
| V28 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V19 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_60010:8 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_AND input[0] | V2 | u_60018:2 |
| RCX (register offset 0x8, 8 bytes) | O4 INT_RIGHT input[0] | V2 | u_60018:2 |
| RCX (register offset 0x8, 8 bytes) | O5 INT_AND input[0] | V4 | u_60032:2 |
| RCX (register offset 0x8, 8 bytes) | O6 INT_ADD input[0] | V5 | u_60034:2 |
| RCX (register offset 0x8, 8 bytes) | O7 INT_AND input[0] | V6 | u_60036:2 |
| RCX (register offset 0x8, 8 bytes) | O8 INT_LEFT input[0] | V7 | u_60038:2 |
| RCX (register offset 0x8, 8 bytes) | O9 INT_RIGHT input[0] | V2 | u_60018:2 |
| RCX (register offset 0x8, 8 bytes) | O10 INT_AND input[0] | V9 | u_60040:2 |
| RCX (register offset 0x8, 8 bytes) | O11 INT_ADD input[0] | V10 | u_60042:2 |
| RCX (register offset 0x8, 8 bytes) | O12 INT_AND input[0] | V11 | u_60044:2 |
| RCX (register offset 0x8, 8 bytes) | O13 INT_LEFT input[0] | V12 | u_60046:2 |
| RCX (register offset 0x8, 8 bytes) | O14 INT_AND input[0] | V2 | u_60018:2 |
| RCX (register offset 0x8, 8 bytes) | O15 INT_OR input[0] | V14 | u_6003c:2 |
| RCX (register offset 0x8, 8 bytes) | O15 INT_OR input[1] | V8 | u_6003a:2 |
| RCX (register offset 0x8, 8 bytes) | O16 INT_OR input[0] | V15 | u_60052:2 |
| RCX (register offset 0x8, 8 bytes) | O16 INT_OR input[1] | V13 | u_60050:2 |
| RCX (register offset 0x8, 8 bytes) | O17 INT_ADD input[0] | V19 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O18 STORE input[1] | V17 | u_60060:8 |
| RCX (register offset 0x8, 8 bytes) | O18 STORE input[2] | V16 | u_60054:2 |
| RCX (register offset 0x8, 8 bytes) | O19 COPY input[0] | V3 | u_60030:2 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| unnamed register slice (register offset 0x0, 2 bytes) | proven no | Exact range and 2 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 2 | none observed | no |
| M2 | O18 | STORE | V17 | V16 | 2 | M1 | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: packed_flags_update / V2 SSA output / u_60018:2

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **8**; nodes: **7**; edges: **6**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["packed_flags_update / V1 SSA output<br/>u_60010:8<br/>def O1"])
F0_V2(("packed_flags_update / V2 SSA output<br/>u_60018:2<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F0_V2 traversalOrigin;
F0_V19(["packed_flags_update / V19 local entry<br/>RCX"])
class F0_V19 entryPoint;
F0_V20(["packed_flags_update / V20 constant<br/>0x20:8<br/>0x20"])
class F0_V20 constantValue;
F0_V21(["packed_flags_update / V21 constant<br/>0x1:8<br/>0x1"])
class F0_V21 constantValue;
F0_O1["packed_flags_update / O1 INT_ADD<br/>ram:0x60000<br/>writes u_60010:8<br/>inputs RCX, 0x20:8"]
F0_O2["packed_flags_update / O2 LOAD<br/>ram:0x60001<br/>writes u_60018:2<br/>inputs 0x1:8, u_60010:8"]
class F0_O2 loadStoreOperation;
F0_O2 -->|address / must| F0_V1
F0_O1 -->|value / def-use / must| F0_V19
F0_O1 -->|value / def-use / must| F0_V20
F0_O2 -->|value / def-use / must| F0_V21
F0_V1 -->|value / def-use / must| F0_O1
F0_V2 -->|value / def-use / must| F0_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V2_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: packed_flags_update / V21 constant<br/>0x1:8<br/>0x1<br/>guard: unknown<br/>certainty: unknown"}}
F0_V21 -.->|incomplete frontier| F0_V2_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V2_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **32**; nodes: **32**; edges: **33**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V2(("packed_flags_update / V2 SSA output<br/>u_60018:2<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F0_V2 traversalOrigin;
F0_V3(["packed_flags_update / V3 SSA output<br/>u_60030:2<br/>def O3"])
F0_V4(["packed_flags_update / V4 SSA output<br/>u_60032:2<br/>def O4"])
F0_V5(["packed_flags_update / V5 SSA output<br/>u_60034:2<br/>def O5"])
F0_V6(["packed_flags_update / V6 SSA output<br/>u_60036:2<br/>def O6"])
F0_V7(["packed_flags_update / V7 SSA output<br/>u_60038:2<br/>def O7"])
F0_V8(["packed_flags_update / V8 SSA output<br/>u_6003a:2<br/>def O8"])
F0_V9(["packed_flags_update / V9 SSA output<br/>u_60040:2<br/>def O9"])
F0_V10(["packed_flags_update / V10 SSA output<br/>u_60042:2<br/>def O10"])
F0_V11(["packed_flags_update / V11 SSA output<br/>u_60044:2<br/>def O11"])
F0_V12(["packed_flags_update / V12 SSA output<br/>u_60046:2<br/>def O12"])
F0_V13(["packed_flags_update / V13 SSA output<br/>u_60050:2<br/>def O13"])
F0_V14(["packed_flags_update / V14 SSA output<br/>u_6003c:2<br/>def O14"])
F0_V15(["packed_flags_update / V15 SSA output<br/>u_60052:2<br/>def O15"])
F0_V16(["packed_flags_update / V16 SSA output<br/>u_60054:2<br/>def O16"])
F0_V18(["packed_flags_update / V18 SSA output<br/>register:0x0:2<br/>def O19"])
F0_O3["packed_flags_update / O3 INT_AND<br/>ram:0x60002<br/>writes u_60030:2<br/>inputs u_60018:2, 0x7:2"]
F0_O4["packed_flags_update / O4 INT_RIGHT<br/>ram:0x60003<br/>writes u_60032:2<br/>inputs u_60018:2, 0x3:2"]
F0_O5["packed_flags_update / O5 INT_AND<br/>ram:0x60004<br/>writes u_60034:2<br/>inputs u_60032:2, 0x7f:2"]
F0_O6["packed_flags_update / O6 INT_ADD<br/>ram:0x60005<br/>writes u_60036:2<br/>inputs u_60034:2, 0x1:2"]
F0_O7["packed_flags_update / O7 INT_AND<br/>ram:0x60006<br/>writes u_60038:2<br/>inputs u_60036:2, 0x7f:2"]
F0_O8["packed_flags_update / O8 INT_LEFT<br/>ram:0x60007<br/>writes u_6003a:2<br/>inputs u_60038:2, 0x3:2"]
F0_O9["packed_flags_update / O9 INT_RIGHT<br/>ram:0x60008<br/>writes u_60040:2<br/>inputs u_60018:2, 0xa:2"]
F0_O10["packed_flags_update / O10 INT_AND<br/>ram:0x60009<br/>writes u_60042:2<br/>inputs u_60040:2, 0x3f:2"]
F0_O11["packed_flags_update / O11 INT_ADD<br/>ram:0x6000a<br/>writes u_60044:2<br/>inputs u_60042:2, 0x1:2"]
F0_O12["packed_flags_update / O12 INT_AND<br/>ram:0x6000b<br/>writes u_60046:2<br/>inputs u_60044:2, 0x3f:2"]
F0_O13["packed_flags_update / O13 INT_LEFT<br/>ram:0x6000c<br/>writes u_60050:2<br/>inputs u_60046:2, 0xa:2"]
F0_O14["packed_flags_update / O14 INT_AND<br/>ram:0x6000d<br/>writes u_6003c:2<br/>inputs u_60018:2, 0x7:2"]
F0_O15["packed_flags_update / O15 INT_OR<br/>ram:0x6000e<br/>writes u_60052:2<br/>inputs u_6003c:2, u_6003a:2"]
F0_O16["packed_flags_update / O16 INT_OR<br/>ram:0x6000f<br/>writes u_60054:2<br/>inputs u_60052:2, u_60050:2"]
F0_O18["packed_flags_update / O18 STORE<br/>ram:0x60011<br/>inputs 0x1:8, u_60060:8, u_60054:2"]
class F0_O18 loadStoreOperation;
F0_O19["packed_flags_update / O19 COPY<br/>ram:0x60012<br/>writes register:0x0:2<br/>inputs u_60030:2"]
F0_V2 -->|value / def-use / must| F0_O3
F0_V2 -->|value / def-use / must| F0_O4
F0_V2 -->|value / def-use / must| F0_O9
F0_V2 -->|value / def-use / must| F0_O14
F0_V3 -->|value / def-use / must| F0_O19
F0_V4 -->|value / def-use / must| F0_O5
F0_V5 -->|value / def-use / must| F0_O6
F0_V6 -->|value / def-use / must| F0_O7
F0_V7 -->|value / def-use / must| F0_O8
F0_V8 -->|value / def-use / must| F0_O15
F0_V9 -->|value / def-use / must| F0_O10
F0_V10 -->|value / def-use / must| F0_O11
F0_V11 -->|value / def-use / must| F0_O12
F0_V12 -->|value / def-use / must| F0_O13
F0_V13 -->|value / def-use / must| F0_O16
F0_V14 -->|value / def-use / must| F0_O15
F0_V15 -->|value / def-use / must| F0_O16
F0_V16 -->|value / def-use / must| F0_O18
F0_O3 -->|value / def-use / must| F0_V3
F0_O4 -->|value / def-use / must| F0_V4
F0_O5 -->|value / def-use / must| F0_V5
F0_O6 -->|value / def-use / must| F0_V6
F0_O7 -->|value / def-use / must| F0_V7
F0_O8 -->|value / def-use / must| F0_V8
F0_O9 -->|value / def-use / must| F0_V9
F0_O10 -->|value / def-use / must| F0_V10
F0_O11 -->|value / def-use / must| F0_V11
F0_O12 -->|value / def-use / must| F0_V12
F0_O13 -->|value / def-use / must| F0_V13
F0_O14 -->|value / def-use / must| F0_V14
F0_O15 -->|value / def-use / must| F0_V15
F0_O16 -->|value / def-use / must| F0_V16
F0_O19 -->|value / def-use / must| F0_V18
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V2_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>node: packed_flags_update / V18 SSA output<br/>register:0x0:2<br/>def O19<br/>guard: unknown<br/>certainty: unknown"}}
F0_V18 -.->|incomplete frontier| F0_V2_FORWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V2_FORWARD_FRONTIER_0 traversalFrontier;
```

### Transparent bit-range value flow

The service keeps every P-code operation in the canonical graph, then returns these compact routes with operation witnesses, guards, and dependency roles. Bit ranges are half-open and numbered from bit zero at the least significant end, so `[3,10)` selects bits 3 through 9. Edge labels keep canonical source-to-destination ranges even when backward arrows run toward the source. Constant fill edges state whether the selected destination bits are zero or one. When an operation splits the selected interval, each connected origin subrange is highlighted separately. `computed dependency` means the bits can influence a result; it never means that the source and destination bits are equal.

#### Value-flow selection 1: packed_flags_update / V2 / u_60018:2 / selected bits [0,16)

#### Backward value-flow traversal

Completeness: **partial**; reason: `unresolved_memory_content_range`; visited states: **1**; transitions: **1**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_N0(["packed_flags_update / V2 SSA output<br/>u_60018:2<br/>def O2<br/>selected bits [0,16&#41;<br/>[TRAVERSAL ORIGIN]"])
VF0_FRONTIER0(["External or unresolved source frontier"])
VF0_STOP0(["Traversal frontier<br/>reason: unresolved_memory_content_range<br/>node: packed_flags_update / V2 SSA output<br/>u_60018:2<br/>def O2<br/>selected bits: [0,16&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF0_N0 -.->|unresolved dependency / source bits none to destination bits &#91;0,16&#41; / LOAD / role payload / LOAD is a memory-content frontier until a range-aware predecessor is proven / mapping unresolved / unknown / witnessed by packed_flags_update / O2 LOAD<br/>ram:0x60001<br/>writes u_60018:2<br/>inputs 0x1:8, u_60010:8| VF0_FRONTIER0
VF0_N0 -.->|incomplete frontier / unresolved_memory_content_range / unknown| VF0_STOP0
class VF0_N0 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF0_FRONTIER0 flowFrontier;
class VF0_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; visited states: **19**; transitions: **21**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_N24(["packed_flags_update / O18 STORE<br/>ram:0x60011<br/>inputs 0x1:8, u_60060:8, u_60054:2<br/>selected bits [0,3&#41;"])
VF0_N25(["packed_flags_update / O18 STORE<br/>ram:0x60011<br/>inputs 0x1:8, u_60060:8, u_60054:2<br/>selected bits [10,16&#41;"])
VF0_N26(["packed_flags_update / O18 STORE<br/>ram:0x60011<br/>inputs 0x1:8, u_60060:8, u_60054:2<br/>selected bits [3,10&#41;"])
VF0_N15(["packed_flags_update / V10 SSA output<br/>u_60042:2<br/>def O10<br/>selected bits [0,6&#41;"])
VF0_N16(["packed_flags_update / V11 SSA output<br/>u_60044:2<br/>def O11<br/>selected bits [0,16&#41;"])
VF0_N18(["packed_flags_update / V11 SSA output<br/>u_60044:2<br/>def O11<br/>selected bits [0,6&#41;"])
VF0_N17(["packed_flags_update / V12 SSA output<br/>u_60046:2<br/>def O12<br/>selected bits [0,6&#41;"])
VF0_N19(["packed_flags_update / V13 SSA output<br/>u_60050:2<br/>def O13<br/>selected bits [10,16&#41;"])
VF0_N6(["packed_flags_update / V14 SSA output<br/>u_6003c:2<br/>def O14<br/>selected bits [0,3&#41;"])
VF0_N21(["packed_flags_update / V15 SSA output<br/>u_60052:2<br/>def O15<br/>selected bits [0,3&#41;"])
VF0_N14(["packed_flags_update / V15 SSA output<br/>u_60052:2<br/>def O15<br/>selected bits [3,10&#41;"])
VF0_N22(["packed_flags_update / V16 SSA output<br/>u_60054:2<br/>def O16<br/>selected bits [0,3&#41;"])
VF0_N20(["packed_flags_update / V16 SSA output<br/>u_60054:2<br/>def O16<br/>selected bits [10,16&#41;"])
VF0_N23(["packed_flags_update / V16 SSA output<br/>u_60054:2<br/>def O16<br/>selected bits [3,10&#41;"])
VF0_N28(["packed_flags_update / V18 SSA output<br/>register:0x0:2<br/>def O19<br/>selected bits [0,16&#41;"])
VF0_N7(["packed_flags_update / V18 SSA output<br/>register:0x0:2<br/>def O19<br/>selected bits [0,3&#41;"])
VF0_N1(["packed_flags_update / V2 SSA output<br/>u_60018:2<br/>def O2<br/>selected bits [0,3&#41;<br/>[TRAVERSAL ORIGIN RANGE]"])
VF0_N5(["packed_flags_update / V2 SSA output<br/>u_60018:2<br/>def O2<br/>selected bits [10,16&#41;<br/>[TRAVERSAL ORIGIN RANGE]"])
VF0_N3(["packed_flags_update / V2 SSA output<br/>u_60018:2<br/>def O2<br/>selected bits [3,16&#41;<br/>[TRAVERSAL ORIGIN RANGE]"])
VF0_N0(["packed_flags_update / V3 SSA output<br/>u_60030:2<br/>def O3<br/>selected bits [0,3&#41;"])
VF0_N2(["packed_flags_update / V4 SSA output<br/>u_60032:2<br/>def O4<br/>selected bits [0,13&#41;"])
VF0_N9(["packed_flags_update / V4 SSA output<br/>u_60032:2<br/>def O4<br/>selected bits [0,7&#41;"])
VF0_N8(["packed_flags_update / V5 SSA output<br/>u_60034:2<br/>def O5<br/>selected bits [0,7&#41;"])
VF0_N10(["packed_flags_update / V6 SSA output<br/>u_60036:2<br/>def O6<br/>selected bits [0,16&#41;"])
VF0_N12(["packed_flags_update / V6 SSA output<br/>u_60036:2<br/>def O6<br/>selected bits [0,7&#41;"])
VF0_N11(["packed_flags_update / V7 SSA output<br/>u_60038:2<br/>def O7<br/>selected bits [0,7&#41;"])
VF0_N13(["packed_flags_update / V8 SSA output<br/>u_6003a:2<br/>def O8<br/>selected bits [3,10&#41;"])
VF0_N4(["packed_flags_update / V9 SSA output<br/>u_60040:2<br/>def O9<br/>selected bits [0,6&#41;"])
VF0_STOP0(["Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>node: packed_flags_update / V18 SSA output<br/>register:0x0:2<br/>def O19<br/>selected bits: [0,16&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF0_N1 -->|exact identity / source bits &#91;0,3&#41; to destination bits &#91;0,3&#41; / INT_AND / role payload / INT_AND constant-bit mapping / witnessed by packed_flags_update / O3 INT_AND<br/>ram:0x60002<br/>writes u_60030:2<br/>inputs u_60018:2, 0x7:2| VF0_N0
VF0_N3 -->|extract/compose / source bits &#91;3,16&#41; to destination bits &#91;0,13&#41; / INT_RIGHT / role payload / INT_RIGHT selects the source bit positions / witnessed by packed_flags_update / O4 INT_RIGHT<br/>ram:0x60003<br/>writes u_60032:2<br/>inputs u_60018:2, 0x3:2| VF0_N2
VF0_N5 -->|extract/compose / source bits &#91;10,16&#41; to destination bits &#91;0,6&#41; / INT_RIGHT / role payload / INT_RIGHT selects the source bit positions / witnessed by packed_flags_update / O9 INT_RIGHT<br/>ram:0x60008<br/>writes u_60040:2<br/>inputs u_60018:2, 0xa:2| VF0_N4
VF0_N1 -->|exact identity / source bits &#91;0,3&#41; to destination bits &#91;0,3&#41; / INT_AND / role payload / INT_AND constant-bit mapping / witnessed by packed_flags_update / O14 INT_AND<br/>ram:0x6000d<br/>writes u_6003c:2<br/>inputs u_60018:2, 0x7:2| VF0_N6
VF0_N0 -->|exact identity / source bits &#91;0,3&#41; to destination bits &#91;0,3&#41; / COPY / role payload / COPY / witnessed by packed_flags_update / O19 COPY<br/>ram:0x60012<br/>writes register:0x0:2<br/>inputs u_60030:2| VF0_N7
VF0_N9 -->|exact identity / source bits &#91;0,7&#41; to destination bits &#91;0,7&#41; / INT_AND / role payload / INT_AND constant-bit mapping / witnessed by packed_flags_update / O5 INT_AND<br/>ram:0x60004<br/>writes u_60034:2<br/>inputs u_60032:2, 0x7f:2| VF0_N8
VF0_N8 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,7&#41; to destination bits &#91;0,16&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / witnessed by packed_flags_update / O6 INT_ADD<br/>ram:0x60005<br/>writes u_60036:2<br/>inputs u_60034:2, 0x1:2| VF0_N10
VF0_N12 -->|exact identity / source bits &#91;0,7&#41; to destination bits &#91;0,7&#41; / INT_AND / role payload / INT_AND constant-bit mapping / witnessed by packed_flags_update / O7 INT_AND<br/>ram:0x60006<br/>writes u_60038:2<br/>inputs u_60036:2, 0x7f:2| VF0_N11
VF0_N11 -->|extract/compose / source bits &#91;0,7&#41; to destination bits &#91;3,10&#41; / INT_LEFT / role payload / INT_LEFT moves bits toward more significant positions / witnessed by packed_flags_update / O8 INT_LEFT<br/>ram:0x60007<br/>writes u_6003a:2<br/>inputs u_60038:2, 0x3:2| VF0_N13
VF0_N13 -->|exact identity / source bits &#91;3,10&#41; to destination bits &#91;3,10&#41; / INT_OR / role payload / INT_OR constant-bit mapping / witnessed by packed_flags_update / O15 INT_OR<br/>ram:0x6000e<br/>writes u_60052:2<br/>inputs u_6003c:2, u_6003a:2| VF0_N14
VF0_N4 -->|exact identity / source bits &#91;0,6&#41; to destination bits &#91;0,6&#41; / INT_AND / role payload / INT_AND constant-bit mapping / witnessed by packed_flags_update / O10 INT_AND<br/>ram:0x60009<br/>writes u_60042:2<br/>inputs u_60040:2, 0x3f:2| VF0_N15
VF0_N15 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,6&#41; to destination bits &#91;0,16&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / witnessed by packed_flags_update / O11 INT_ADD<br/>ram:0x6000a<br/>writes u_60044:2<br/>inputs u_60042:2, 0x1:2| VF0_N16
VF0_N18 -->|exact identity / source bits &#91;0,6&#41; to destination bits &#91;0,6&#41; / INT_AND / role payload / INT_AND constant-bit mapping / witnessed by packed_flags_update / O12 INT_AND<br/>ram:0x6000b<br/>writes u_60046:2<br/>inputs u_60044:2, 0x3f:2| VF0_N17
VF0_N17 -->|extract/compose / source bits &#91;0,6&#41; to destination bits &#91;10,16&#41; / INT_LEFT / role payload / INT_LEFT moves bits toward more significant positions / witnessed by packed_flags_update / O13 INT_LEFT<br/>ram:0x6000c<br/>writes u_60050:2<br/>inputs u_60046:2, 0xa:2| VF0_N19
VF0_N19 -->|exact identity / source bits &#91;10,16&#41; to destination bits &#91;10,16&#41; / INT_OR / role payload / INT_OR constant-bit mapping / witnessed by packed_flags_update / O16 INT_OR<br/>ram:0x6000f<br/>writes u_60054:2<br/>inputs u_60052:2, u_60050:2| VF0_N20
VF0_N6 -->|exact identity / source bits &#91;0,3&#41; to destination bits &#91;0,3&#41; / INT_OR / role payload / INT_OR constant-bit mapping / witnessed by packed_flags_update / O15 INT_OR<br/>ram:0x6000e<br/>writes u_60052:2<br/>inputs u_6003c:2, u_6003a:2| VF0_N21
VF0_N21 -->|exact identity / source bits &#91;0,3&#41; to destination bits &#91;0,3&#41; / INT_OR / role payload / INT_OR constant-bit mapping / witnessed by packed_flags_update / O16 INT_OR<br/>ram:0x6000f<br/>writes u_60054:2<br/>inputs u_60052:2, u_60050:2| VF0_N22
VF0_N14 -->|exact identity / source bits &#91;3,10&#41; to destination bits &#91;3,10&#41; / INT_OR / role payload / INT_OR constant-bit mapping / witnessed by packed_flags_update / O16 INT_OR<br/>ram:0x6000f<br/>writes u_60054:2<br/>inputs u_60052:2, u_60050:2| VF0_N23
VF0_N22 -->|exact identity / source bits &#91;0,3&#41; to destination bits &#91;0,3&#41; / STORE / role payload / STORE consumes these payload bits; the address is a separate role / witnessed by packed_flags_update / O18 STORE<br/>ram:0x60011<br/>inputs 0x1:8, u_60060:8, u_60054:2| VF0_N24
VF0_N20 -->|exact identity / source bits &#91;10,16&#41; to destination bits &#91;10,16&#41; / STORE / role payload / STORE consumes these payload bits; the address is a separate role / witnessed by packed_flags_update / O18 STORE<br/>ram:0x60011<br/>inputs 0x1:8, u_60060:8, u_60054:2| VF0_N25
VF0_N23 -->|exact identity / source bits &#91;3,10&#41; to destination bits &#91;3,10&#41; / STORE / role payload / STORE consumes these payload bits; the address is a separate role / witnessed by packed_flags_update / O18 STORE<br/>ram:0x60011<br/>inputs 0x1:8, u_60060:8, u_60054:2| VF0_N26
VF0_N28 -.->|incomplete frontier / unmodeled_dependency_relation / unknown| VF0_STOP0
class VF0_N1 valueFlowOrigin;
class VF0_N24 loadStoreOperation;
class VF0_N25 loadStoreOperation;
class VF0_N26 loadStoreOperation;
class VF0_N3 valueFlowOrigin;
class VF0_N5 valueFlowOrigin;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF0_STOP0 flowFrontier;
```

#### Value-flow selection 2: packed_flags_update / V16 / u_60054:2 / selected bits [3,10)

#### Backward value-flow traversal

Completeness: **partial**; reason: `unresolved_memory_content_range`; visited states: **9**; transitions: **9**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF1_N6(["packed_flags_update / V15 SSA output<br/>u_60052:2<br/>def O15<br/>selected bits [3,10&#41;"])
VF1_N7(["packed_flags_update / V16 SSA output<br/>u_60054:2<br/>def O16<br/>selected bits [3,10&#41;<br/>[TRAVERSAL ORIGIN]"])
VF1_N1(["packed_flags_update / V2 SSA output<br/>u_60018:2<br/>def O2<br/>selected bits [3,10&#41;"])
VF1_N8(["packed_flags_update / V25 constant<br/>0x1:2<br/>0x1<br/>selected bits [0,7&#41;"])
VF1_N0(["packed_flags_update / V4 SSA output<br/>u_60032:2<br/>def O4<br/>selected bits [0,7&#41;"])
VF1_N2(["packed_flags_update / V5 SSA output<br/>u_60034:2<br/>def O5<br/>selected bits [0,7&#41;"])
VF1_N3(["packed_flags_update / V6 SSA output<br/>u_60036:2<br/>def O6<br/>selected bits [0,7&#41;"])
VF1_N4(["packed_flags_update / V7 SSA output<br/>u_60038:2<br/>def O7<br/>selected bits [0,7&#41;"])
VF1_N5(["packed_flags_update / V8 SSA output<br/>u_6003a:2<br/>def O8<br/>selected bits [3,10&#41;"])
VF1_FRONTIER8(["External or unresolved source frontier"])
VF1_STOP0(["Traversal frontier<br/>reason: unresolved_memory_content_range<br/>node: packed_flags_update / V16 SSA output<br/>u_60054:2<br/>def O16<br/>selected bits: [3,10&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF1_N0 -->|extract/compose / source bits &#91;3,10&#41; to destination bits &#91;0,7&#41; / INT_RIGHT / role payload / INT_RIGHT selects the source bit positions / witnessed by packed_flags_update / O4 INT_RIGHT<br/>ram:0x60003<br/>writes u_60032:2<br/>inputs u_60018:2, 0x3:2| VF1_N1
VF1_N2 -->|exact identity / source bits &#91;0,7&#41; to destination bits &#91;0,7&#41; / INT_AND / role payload / INT_AND constant-bit mapping / witnessed by packed_flags_update / O5 INT_AND<br/>ram:0x60004<br/>writes u_60034:2<br/>inputs u_60032:2, 0x7f:2| VF1_N0
VF1_N3 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,7&#41; to destination bits &#91;0,7&#41; / INT_ADD / role payload / INT_ADD output may depend on all lower input bits / conservative support / witnessed by packed_flags_update / O6 INT_ADD<br/>ram:0x60005<br/>writes u_60036:2<br/>inputs u_60034:2, 0x1:2| VF1_N2
VF1_N4 -->|exact identity / source bits &#91;0,7&#41; to destination bits &#91;0,7&#41; / INT_AND / role payload / INT_AND constant-bit mapping / witnessed by packed_flags_update / O7 INT_AND<br/>ram:0x60006<br/>writes u_60038:2<br/>inputs u_60036:2, 0x7f:2| VF1_N3
VF1_N5 -->|extract/compose / source bits &#91;0,7&#41; to destination bits &#91;3,10&#41; / INT_LEFT / role payload / INT_LEFT preimage / witnessed by packed_flags_update / O8 INT_LEFT<br/>ram:0x60007<br/>writes u_6003a:2<br/>inputs u_60038:2, 0x3:2| VF1_N4
VF1_N6 -->|exact identity / source bits &#91;3,10&#41; to destination bits &#91;3,10&#41; / INT_OR / role payload / INT_OR constant-bit mapping / witnessed by packed_flags_update / O15 INT_OR<br/>ram:0x6000e<br/>writes u_60052:2<br/>inputs u_6003c:2, u_6003a:2| VF1_N5
VF1_N7 -->|exact identity / source bits &#91;3,10&#41; to destination bits &#91;3,10&#41; / INT_OR / role payload / INT_OR constant-bit mapping / witnessed by packed_flags_update / O16 INT_OR<br/>ram:0x6000f<br/>writes u_60054:2<br/>inputs u_60052:2, u_60050:2| VF1_N6
VF1_N3 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,7&#41; to destination bits &#91;0,7&#41; / INT_ADD / role payload / INT_ADD output may depend on all lower input bits / conservative support / witnessed by packed_flags_update / O6 INT_ADD<br/>ram:0x60005<br/>writes u_60036:2<br/>inputs u_60034:2, 0x1:2| VF1_N8
VF1_N1 -.->|unresolved dependency / source bits none to destination bits &#91;3,10&#41; / LOAD / role payload / LOAD is a memory-content frontier until a range-aware predecessor is proven / mapping unresolved / unknown / witnessed by packed_flags_update / O2 LOAD<br/>ram:0x60001<br/>writes u_60018:2<br/>inputs 0x1:8, u_60010:8| VF1_FRONTIER8
VF1_N7 -.->|incomplete frontier / unresolved_memory_content_range / unknown| VF1_STOP0
class VF1_N7 valueFlowOrigin;
class VF1_N8 constantValue;
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF1_FRONTIER8 flowFrontier;
class VF1_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; visited states: **1**; transitions: **1**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF1_N0(["packed_flags_update / O18 STORE<br/>ram:0x60011<br/>inputs 0x1:8, u_60060:8, u_60054:2<br/>selected bits [3,10&#41;"])
VF1_N1(["packed_flags_update / V16 SSA output<br/>u_60054:2<br/>def O16<br/>selected bits [3,10&#41;<br/>[TRAVERSAL ORIGIN]"])
VF1_STOP0(["Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>node: packed_flags_update / O18 STORE<br/>ram:0x60011<br/>inputs 0x1:8, u_60060:8, u_60054:2<br/>selected bits: [3,10&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF1_N1 -->|exact identity / source bits &#91;3,10&#41; to destination bits &#91;3,10&#41; / STORE / role payload / STORE consumes these payload bits; the address is a separate role / witnessed by packed_flags_update / O18 STORE<br/>ram:0x60011<br/>inputs 0x1:8, u_60060:8, u_60054:2| VF1_N0
VF1_N0 -.->|incomplete frontier / unmodeled_dependency_relation / unknown| VF1_STOP0
class VF1_N0 loadStoreOperation;
class VF1_N1 valueFlowOrigin;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF1_STOP0 flowFrontier;
```

#### Value-flow selection 3: packed_flags_update / V16 / u_60054:2 / selected bits [10,16)

#### Backward value-flow traversal

Completeness: **partial**; reason: `unresolved_memory_content_range`; visited states: **8**; transitions: **8**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF2_N2(["packed_flags_update / V10 SSA output<br/>u_60042:2<br/>def O10<br/>selected bits [0,6&#41;"])
VF2_N3(["packed_flags_update / V11 SSA output<br/>u_60044:2<br/>def O11<br/>selected bits [0,6&#41;"])
VF2_N4(["packed_flags_update / V12 SSA output<br/>u_60046:2<br/>def O12<br/>selected bits [0,6&#41;"])
VF2_N5(["packed_flags_update / V13 SSA output<br/>u_60050:2<br/>def O13<br/>selected bits [10,16&#41;"])
VF2_N6(["packed_flags_update / V16 SSA output<br/>u_60054:2<br/>def O16<br/>selected bits [10,16&#41;<br/>[TRAVERSAL ORIGIN]"])
VF2_N1(["packed_flags_update / V2 SSA output<br/>u_60018:2<br/>def O2<br/>selected bits [10,16&#41;"])
VF2_N7(["packed_flags_update / V25 constant<br/>0x1:2<br/>0x1<br/>selected bits [0,6&#41;"])
VF2_N0(["packed_flags_update / V9 SSA output<br/>u_60040:2<br/>def O9<br/>selected bits [0,6&#41;"])
VF2_FRONTIER7(["External or unresolved source frontier"])
VF2_STOP0(["Traversal frontier<br/>reason: unresolved_memory_content_range<br/>node: packed_flags_update / V16 SSA output<br/>u_60054:2<br/>def O16<br/>selected bits: [10,16&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF2_N0 -->|extract/compose / source bits &#91;10,16&#41; to destination bits &#91;0,6&#41; / INT_RIGHT / role payload / INT_RIGHT selects the source bit positions / witnessed by packed_flags_update / O9 INT_RIGHT<br/>ram:0x60008<br/>writes u_60040:2<br/>inputs u_60018:2, 0xa:2| VF2_N1
VF2_N2 -->|exact identity / source bits &#91;0,6&#41; to destination bits &#91;0,6&#41; / INT_AND / role payload / INT_AND constant-bit mapping / witnessed by packed_flags_update / O10 INT_AND<br/>ram:0x60009<br/>writes u_60042:2<br/>inputs u_60040:2, 0x3f:2| VF2_N0
VF2_N3 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,6&#41; to destination bits &#91;0,6&#41; / INT_ADD / role payload / INT_ADD output may depend on all lower input bits / conservative support / witnessed by packed_flags_update / O11 INT_ADD<br/>ram:0x6000a<br/>writes u_60044:2<br/>inputs u_60042:2, 0x1:2| VF2_N2
VF2_N4 -->|exact identity / source bits &#91;0,6&#41; to destination bits &#91;0,6&#41; / INT_AND / role payload / INT_AND constant-bit mapping / witnessed by packed_flags_update / O12 INT_AND<br/>ram:0x6000b<br/>writes u_60046:2<br/>inputs u_60044:2, 0x3f:2| VF2_N3
VF2_N5 -->|extract/compose / source bits &#91;0,6&#41; to destination bits &#91;10,16&#41; / INT_LEFT / role payload / INT_LEFT preimage / witnessed by packed_flags_update / O13 INT_LEFT<br/>ram:0x6000c<br/>writes u_60050:2<br/>inputs u_60046:2, 0xa:2| VF2_N4
VF2_N6 -->|exact identity / source bits &#91;10,16&#41; to destination bits &#91;10,16&#41; / INT_OR / role payload / INT_OR constant-bit mapping / witnessed by packed_flags_update / O16 INT_OR<br/>ram:0x6000f<br/>writes u_60054:2<br/>inputs u_60052:2, u_60050:2| VF2_N5
VF2_N3 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,6&#41; to destination bits &#91;0,6&#41; / INT_ADD / role payload / INT_ADD output may depend on all lower input bits / conservative support / witnessed by packed_flags_update / O11 INT_ADD<br/>ram:0x6000a<br/>writes u_60044:2<br/>inputs u_60042:2, 0x1:2| VF2_N7
VF2_N1 -.->|unresolved dependency / source bits none to destination bits &#91;10,16&#41; / LOAD / role payload / LOAD is a memory-content frontier until a range-aware predecessor is proven / mapping unresolved / unknown / witnessed by packed_flags_update / O2 LOAD<br/>ram:0x60001<br/>writes u_60018:2<br/>inputs 0x1:8, u_60010:8| VF2_FRONTIER7
VF2_N6 -.->|incomplete frontier / unresolved_memory_content_range / unknown| VF2_STOP0
class VF2_N6 valueFlowOrigin;
class VF2_N7 constantValue;
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF2_FRONTIER7 flowFrontier;
class VF2_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; visited states: **1**; transitions: **1**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF2_N0(["packed_flags_update / O18 STORE<br/>ram:0x60011<br/>inputs 0x1:8, u_60060:8, u_60054:2<br/>selected bits [10,16&#41;"])
VF2_N1(["packed_flags_update / V16 SSA output<br/>u_60054:2<br/>def O16<br/>selected bits [10,16&#41;<br/>[TRAVERSAL ORIGIN]"])
VF2_STOP0(["Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>node: packed_flags_update / O18 STORE<br/>ram:0x60011<br/>inputs 0x1:8, u_60060:8, u_60054:2<br/>selected bits: [10,16&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF2_N1 -->|exact identity / source bits &#91;10,16&#41; to destination bits &#91;10,16&#41; / STORE / role payload / STORE consumes these payload bits; the address is a separate role / witnessed by packed_flags_update / O18 STORE<br/>ram:0x60011<br/>inputs 0x1:8, u_60060:8, u_60054:2| VF2_N0
VF2_N0 -.->|incomplete frontier / unmodeled_dependency_relation / unknown| VF2_STOP0
class VF2_N0 loadStoreOperation;
class VF2_N1 valueFlowOrigin;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF2_STOP0 flowFrontier;
```
