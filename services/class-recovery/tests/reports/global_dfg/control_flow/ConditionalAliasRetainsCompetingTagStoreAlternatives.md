# Global DFG Integration Report: ConditionalAliasRetainsCompetingTagStoreAlternatives

An exact `p.kind = 1` write and historical equality branch precede a conditional `q = p`, then `q.kind = 2` and a read through p. Current memory resolution must retain the older value only as a possible route and attach q's STORE to an unresolved may-alias route rather than treating either write as a must-current discriminator.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["conditional_alias_tag<br/>ram:0xa20b00"])
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v12-c4ce1b06f540830bc9f45e0b6f621810c97d99892b7fe123766bcda075e90583` (epoch 1) pinned to Global DFG target revision 1. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| conditional_alias_tag | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| conditional_alias_tag | ram:0xa20b00 | 6 | 15 | 20 | 0 | 4 | yes |

## Query observations

No interprocedural query was required for this report.


## Function conditional_alias_tag

Entry: ram:0xa20b00; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct AliasTag { unsigned int kind; unsigned int pad; unsigned long long payload; };
void conditional_alias_tag(AliasTag *p, AliasTag *q, bool alias) {
    p->kind = 1;
    if (p->kind == 1) {
        if (alias) q = p;
        q->kind = 2;
        observe64(p->payload);
    }
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa20b00 | 0 | INT_ADD | u_a20c00:8 | RCX, 0x0:8 |
| ram:0xa20b00 | 1 | STORE | — | 0x1:8, u_a20c00:8, 0x1:4 |
| ram:0xa20b00 | 2 | LOAD | u_a20c08:4 | 0x1:8, u_a20c00:8 |
| ram:0xa20b00 | 3 | INT_EQUAL | u_a20c0c:1 | u_a20c08:4, 0x1:4 |
| ram:0xa20b00 | 4 | CBRANCH | — | 0xa20b03:8, u_a20c0c:1 |
| ram:0xa20b01 | 0 | RETURN | — | 0x0:8 |
| ram:0xa20b03 | 0 | CBRANCH | — | 0xa20b06:8, register:0x48:1 |
| ram:0xa20b04 | 0 | BRANCH | — | 0xa20b08:8 |
| ram:0xa20b06 | 0 | COPY | RDX | RCX |
| ram:0xa20b06 | 1 | BRANCH | — | 0xa20b08:8 |
| ram:0xa20b08 | 0 | INT_ADD | u_a20c20:8 | RDX, 0x0:8 |
| ram:0xa20b08 | 1 | STORE | — | 0x1:8, u_a20c20:8, 0x2:4 |
| ram:0xa20b08 | 2 | INT_ADD | u_a20c10:8 | RCX, 0x8:8 |
| ram:0xa20b08 | 3 | LOAD | u_a20c18:8 | 0x1:8, u_a20c10:8 |
| ram:0xa20b08 | 4 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xa20b00 … ram:0xa20b00\nops=5"]
F0_B2["B2\nram:0xa20b01 … ram:0xa20b01\nops=1"]
F0_B3["B3\nram:0xa20b03 … ram:0xa20b03\nops=1"]
F0_B4["B4\nram:0xa20b04 … ram:0xa20b04\nops=1"]
F0_B5["B5\nram:0xa20b06 … ram:0xa20b06\nops=2"]
F0_B6["B6\nram:0xa20b08 … ram:0xa20b08\nops=5"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 taken / in-slot 0| F0_B3
F0_B1 -->|e3 fallthrough / in-slot 0| F0_B2
F0_B3 -->|e4 taken / in-slot 0| F0_B5
F0_B3 -->|e5 fallthrough / in-slot 0| F0_B4
F0_B4 -->|e6 unconditional / in-slot 0| F0_B6
F0_B5 -->|e7 unconditional / in-slot 1| F0_B6
class F0_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | value:v2[u_a20c08:4] == 0x1:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v2[u_a20c08:4] != 0x1:4 | no |
| e4 | B3 | 0 | B5 | 0 | taken | register:72:1 != 0 | no |
| e5 | B3 | 1 | B4 | 0 | fallthrough | register:72:1 == 0 | no |
| e6 | B4 | 0 | B6 | 0 | unconditional | true | no |
| e7 | B5 | 0 | B6 | 1 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V7["V7 SSA output\nu_a20c18:8"]
F0_V8["V8 local entry\nRCX"]
class F0_V8 entryPoint;
F0_V9["V9 constant\n0x0:8\n0x0"]
class F0_V9 constantValue;
F0_V10["V10 constant\n0x1:8\n0x1"]
class F0_V10 constantValue;
F0_V11["V11 constant\n0x1:4\n0x1"]
class F0_V11 constantValue;
F0_V12["V12 constant\n0xa20b03:8\n0xa20b03"]
class F0_V12 constantValue;
F0_V13["V13 constant\n0xa20b06:8\n0xa20b06"]
class F0_V13 constantValue;
F0_V14["V14 local entry\nregister:0x48:1"]
class F0_V14 entryPoint;
F0_V15["V15 constant\n0xa20b08:8\n0xa20b08"]
class F0_V15 constantValue;
F0_V16["V16 PHI\nRDX"]
F0_V17["V17 local entry\nRDX"]
class F0_V17 entryPoint;
F0_V18["V18 constant\n0x2:4\n0x2"]
class F0_V18 constantValue;
F0_V19["V19 PHI\nRCX"]
F0_V20["V20 constant\n0x8:8\n0x8"]
class F0_V20 constantValue;
F0_O1["O1 INT_ADD\nB1"]
F0_O2["O2 STORE\nB1"]
class F0_O2 loadStoreOperation;
F0_O3["O3 LOAD\nB1"]
class F0_O3 loadStoreOperation;
F0_O4["O4 INT_EQUAL\nB1"]
F0_O5["O5 CBRANCH\nB1"]
F0_O6["O6 RETURN\nB2"]
F0_O7["O7 CBRANCH\nB3"]
F0_O8["O8 BRANCH\nB4"]
F0_O9["O9 COPY\nB5"]
F0_O10["O10 BRANCH\nB5"]
F0_O11["O11 INT_ADD\nB6"]
F0_O12["O12 STORE\nB6"]
class F0_O12 loadStoreOperation;
F0_O13["O13 INT_ADD\nB6"]
F0_O14["O14 LOAD\nB6"]
class F0_O14 loadStoreOperation;
F0_O15["O15 RETURN\nB6"]
F0_V8 -->|input 0| F0_O1
F0_V9 -->|input 1| F0_O1
F0_V10 -->|input 0| F0_O2
F0_O1 -->|writes u_a20c00:8 / input 1| F0_O2
F0_V11 -->|input 2| F0_O2
F0_V10 -->|input 0| F0_O3
F0_O1 -->|writes u_a20c00:8 / input 1| F0_O3
F0_O3 -->|writes u_a20c08:4 / input 0| F0_O4
F0_V11 -->|input 1| F0_O4
F0_V12 -->|input 0| F0_O5
F0_O4 -->|writes u_a20c0c:1 / input 1| F0_O5
F0_V9 -->|input 0| F0_O6
F0_V13 -->|input 0| F0_O7
F0_V14 -->|input 1| F0_O7
F0_V15 -->|input 0| F0_O8
F0_V8 -->|input 0| F0_O9
F0_V15 -->|input 0| F0_O10
F0_V16 -->|input 0| F0_O11
F0_V9 -->|input 1| F0_O11
F0_V10 -->|input 0| F0_O12
F0_O11 -->|writes u_a20c20:8 / input 1| F0_O12
F0_V18 -->|input 2| F0_O12
F0_V19 -->|input 0| F0_O13
F0_V20 -->|input 1| F0_O13
F0_V10 -->|input 0| F0_O14
F0_O13 -->|writes u_a20c10:8 / input 1| F0_O14
F0_O14 -->|writes u_a20c18:8| F0_V7
F0_V9 -->|input 0| F0_O15
F0_V17 -->|phi e6 slot 0| F0_V16
F0_O9 -->|writes RDX / phi e7 slot 1| F0_V16
F0_V8 -->|phi e6 slot 0| F0_V19
F0_V8 -->|phi e7 slot 1| F0_V19
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa20b00 + 0 | INT_ADD | V8, V9 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xa20b00 + 1 | STORE | V10, V1, V11 | — | true | exact under CFG |
| O3 | B1 | ram:0xa20b00 + 2 | LOAD | V10, V1 | V2 | true | exact under CFG |
| O4 | B1 | ram:0xa20b00 + 3 | INT_EQUAL | V2, V11 | V3 | true | exact under CFG |
| O5 | B1 | ram:0xa20b00 + 4 | CBRANCH | V12, V3 | — | true | exact under CFG |
| O6 | B2 | ram:0xa20b01 + 0 | RETURN | V9 | — | (true && value:v2[u_a20c08:4] != 0x1:4) | exact under CFG |
| O7 | B3 | ram:0xa20b03 + 0 | CBRANCH | V13, V14 | — | (true && value:v2[u_a20c08:4] == 0x1:4) | exact under CFG |
| O8 | B4 | ram:0xa20b04 + 0 | BRANCH | V15 | — | ((true && value:v2[u_a20c08:4] == 0x1:4) && register:72:1 == 0) | exact under CFG |
| O9 | B5 | ram:0xa20b06 + 0 | COPY | V8 | V4 | ((true && value:v2[u_a20c08:4] == 0x1:4) && register:72:1 != 0) | exact under CFG |
| O10 | B5 | ram:0xa20b06 + 1 | BRANCH | V15 | — | ((true && value:v2[u_a20c08:4] == 0x1:4) && register:72:1 != 0) | exact under CFG |
| O11 | B6 | ram:0xa20b08 + 0 | INT_ADD | V16, V9 | V5 | (((true && value:v2[u_a20c08:4] == 0x1:4) && register:72:1 != 0) \|\| ((true && value:v2[u_a20c08:4] == 0x1:4) && register:72:1 == 0)) | exact under CFG |
| O12 | B6 | ram:0xa20b08 + 1 | STORE | V10, V5, V18 | — | (((true && value:v2[u_a20c08:4] == 0x1:4) && register:72:1 != 0) \|\| ((true && value:v2[u_a20c08:4] == 0x1:4) && register:72:1 == 0)) | exact under CFG |
| O13 | B6 | ram:0xa20b08 + 2 | INT_ADD | V19, V20 | V6 | (((true && value:v2[u_a20c08:4] == 0x1:4) && register:72:1 != 0) \|\| ((true && value:v2[u_a20c08:4] == 0x1:4) && register:72:1 == 0)) | exact under CFG |
| O14 | B6 | ram:0xa20b08 + 3 | LOAD | V10, V6 | V7 | (((true && value:v2[u_a20c08:4] == 0x1:4) && register:72:1 != 0) \|\| ((true && value:v2[u_a20c08:4] == 0x1:4) && register:72:1 == 0)) | exact under CFG |
| O15 | B6 | ram:0xa20b08 + 4 | RETURN | V9 | — | (((true && value:v2[u_a20c08:4] == 0x1:4) && register:72:1 != 0) \|\| ((true && value:v2[u_a20c08:4] == 0x1:4) && register:72:1 == 0)) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_a20c00:8 | O1 | — |  | yes |
| V2 | SSA output | u_a20c08:4 | O3 | — |  | yes |
| V3 | SSA output | u_a20c0c:1 | O4 | — |  | yes |
| V4 | SSA output | RDX | O9 | — |  | yes |
| V5 | SSA output | u_a20c20:8 | O11 | — |  | yes |
| V6 | SSA output | u_a20c10:8 | O13 | — |  | yes |
| V7 | SSA output | u_a20c18:8 | O14 | — |  | yes |
| V8 | local entry | RCX | — | — |  | yes |
| V9 | constant | 0x0:8 | — | 0x0 |  | yes |
| V10 | constant | 0x1:8 | — | 0x1 |  | yes |
| V11 | constant | 0x1:4 | — | 0x1 |  | yes |
| V12 | constant | 0xa20b03:8 | — | 0xa20b03 |  | yes |
| V13 | constant | 0xa20b06:8 | — | 0xa20b06 |  | yes |
| V14 | local entry | register:0x48:1 | — | — |  | yes |
| V15 | constant | 0xa20b08:8 | — | 0xa20b08 |  | yes |
| V16 | PHI | RDX | — | — | V17 via e6[slot 0], V4 via e7[slot 1] | yes |
| V17 | local entry | RDX | — | — |  | yes |
| V18 | constant | 0x2:4 | — | 0x2 |  | yes |
| V19 | PHI | RCX | — | — | V8 via e6[slot 0], V8 via e7[slot 1] | yes |
| V20 | constant | 0x8:8 | — | 0x8 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V8 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 STORE input[1] | V1 | u_a20c00:8 |
| RCX (register offset 0x8, 8 bytes) | O3 LOAD input[1] | V1 | u_a20c00:8 |
| RCX (register offset 0x8, 8 bytes) | O4 INT_EQUAL input[0] | V2 | u_a20c08:4 |
| RCX (register offset 0x8, 8 bytes) | O5 CBRANCH input[1] | V3 | u_a20c0c:1 |
| R9 slice at byte +0 (register offset 0x48, 1 byte) | O7 CBRANCH input[1] | V14 | R9 slice at byte +0 (register offset 0x48, 1 byte) |
| RCX (register offset 0x8, 8 bytes) | O9 COPY input[0] | V8 | RCX (register offset 0x8, 8 bytes) |
| RDX (register offset 0x10, 8 bytes) | O11 INT_ADD input[0] | V16 | RDX (register offset 0x10, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O11 INT_ADD input[0] | V16 | RDX (register offset 0x10, 8 bytes) |
| RDX (register offset 0x10, 8 bytes) | O12 STORE input[1] | V5 | u_a20c20:8 |
| RCX (register offset 0x8, 8 bytes) | O12 STORE input[1] | V5 | u_a20c20:8 |
| RCX (register offset 0x8, 8 bytes) | O13 INT_ADD input[0] | V19 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O14 LOAD input[1] | V6 | u_a20c10:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RDX (register offset 0x10, 8 bytes) | may read | Exact range and 8 byte facts agree |
| R9 slice at byte +0 (register offset 0x48, 1 byte) | may read | Single byte-level fact |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | STORE | V1 | V11 | 4 | none observed | no |
| M2 | O3 | LOAD | V1 | V2 | 4 | M1 | no |
| M3 | O12 | STORE | V5 | V18 | 4 | M2 | no |
| M4 | O14 | LOAD | V6 | V7 | 8 | M3 | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: conditional_alias_tag / V16 PHI / RDX

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **7**; nodes: **5**; edges: **4**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V4(["conditional_alias_tag / V4 SSA output<br/>RDX<br/>def O9"])
F0_V8(["conditional_alias_tag / V8 local entry<br/>RCX"])
class F0_V8 entryPoint;
F0_V16(("conditional_alias_tag / V16 PHI<br/>RDX<br/>2 incoming alternatives<br/>[TRAVERSAL ORIGIN]"))
class F0_V16 traversalOrigin;
F0_V17(["conditional_alias_tag / V17 local entry<br/>RDX"])
class F0_V17 entryPoint;
F0_O9["conditional_alias_tag / O9 COPY<br/>ram:0xa20b06<br/>writes RDX<br/>inputs RCX"]
F0_V16 -.->|PHI alternative / may| F0_V4
F0_O9 -->|value / def-use / must| F0_V8
F0_V16 -.->|PHI alternative / may| F0_V17
F0_V4 -->|value / def-use / must| F0_O9
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V16_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: conditional_alias_tag / V17 local entry<br/>RDX<br/>guard: unknown<br/>certainty: unknown"}}
F0_V17 -.->|incomplete frontier| F0_V16_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V16_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **6**; nodes: **6**; edges: **5**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V5(["conditional_alias_tag / V5 SSA output<br/>u_a20c20:8<br/>def O11"])
F0_V7(["conditional_alias_tag / V7 SSA output<br/>u_a20c18:8<br/>def O14"])
F0_V16(("conditional_alias_tag / V16 PHI<br/>RDX<br/>2 incoming alternatives<br/>[TRAVERSAL ORIGIN]"))
class F0_V16 traversalOrigin;
F0_O11["conditional_alias_tag / O11 INT_ADD<br/>ram:0xa20b08<br/>writes u_a20c20:8<br/>inputs RDX, 0x0:8"]
F0_O12["conditional_alias_tag / O12 STORE<br/>ram:0xa20b08<br/>inputs 0x1:8, u_a20c20:8, 0x2:4"]
class F0_O12 loadStoreOperation;
F0_O14["conditional_alias_tag / O14 LOAD<br/>ram:0xa20b08<br/>writes u_a20c18:8<br/>inputs 0x1:8, u_a20c10:8"]
class F0_O14 loadStoreOperation;
F0_V5 -->|address / must| F0_O12
F0_V16 -->|value / def-use / must| F0_O11
F0_O11 -->|value / def-use / must| F0_V5
F0_O12 -.->|memory contents / may| F0_O14
F0_O14 -->|value / def-use / must| F0_V7
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V16_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>node: conditional_alias_tag / V7 SSA output<br/>u_a20c18:8<br/>def O14<br/>guard: unknown<br/>certainty: unknown"}}
F0_V7 -.->|incomplete frontier| F0_V16_FORWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V16_FORWARD_FRONTIER_0 traversalFrontier;
```

