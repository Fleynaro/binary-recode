# Global DFG Integration Report: TransitRegisterAcrossThreeFunctions

A defines RCX, B neither consumes nor writes RCX locally, and C consumes RCX to address a four-byte field load.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["transit_A<br/>ram:0x9000"])
CALL_F1(["transit_B<br/>ram:0xa000"])
CALL_F2(["transit_C<br/>ram:0xb000"])
CALL_F0 -->|O2 at ram:0x9001 / direct| CALL_F1
CALL_F1 -->|O1 at ram:0xa000 / direct| CALL_F2
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
```

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| transit_A | none | no | none |
| transit_B | none | no | none |
| transit_C | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| transit_A | ram:0x9000 | 2 | 3 | 4 | 1 | 0 | yes |
| transit_B | ram:0xa000 | 2 | 2 | 2 | 1 | 0 | yes |
| transit_C | ram:0xb000 | 1 | 4 | 7 | 0 | 1 | yes |

## Query observations

- A -> B call input RCX resolves to A's COPY output, whose raw Low P-code input is constant 0x123400.
- B -> C call input RCX is an implicit B entry; B stores no persistent RCX entry value.
- C's real RCX address use materializes one local entry value.
- B's effective MayReadInput(RCX) is may because C consumes the transit value.
- Backward slicing from C's local RCX entry crosses both call boundaries and reaches function transit_A.
- Forward slicing from A's RCX definition reaches C's RCX use and completes because a fully resolved caller exit proves the value is not returned onward.
- The load remains a local memory-access fact; its contents are not claimed to resolve to a concrete store.

## Function transit_A

Entry: ram:0x9000; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
extern uint64_t RCX;
void transit_B(void);

void transit_A(void) {
    // Establish a transit-only register value that the next function forwards implicitly.
    RCX = UINT64_C(0x123400);
    transit_B();
    return;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9000 | 0 | COPY | RCX | 0x123400:8 |
| ram:0x9001 | 0 | CALL | — | 0xa000:8 |
| ram:0x9002 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x9000 … ram:0x9001\nops=2"]
F0_B2["B2\nram:0x9002 … ram:0x9002\nops=1"]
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
F0_V1["V1 SSA output\nRCX"]
F0_V2["V2 constant\n0x123400:8\n0x123400"]
class F0_V2 constantValue;
F0_V3["V3 constant\n0xa000:8\n0xa000"]
class F0_V3 constantValue;
F0_V4["V4 constant\n0x0:8\n0x0"]
class F0_V4 constantValue;
F0_O1["O1 COPY\nB1"]
F0_O2["O2 CALL\nB1"]
F0_O3["O3 RETURN\nB2"]
F0_V2 -->|input 0| F0_O1
F0_O1 -->|writes RCX| F0_V1
F0_V3 -->|input 0| F0_O2
F0_V4 -->|input 0| F0_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x9000 + 0 | COPY | V2 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x9001 + 0 | CALL | V3 | — | true | exact under CFG |
| O3 | B2 | ram:0x9002 + 0 | RETURN | V4 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | RCX | O1 | — |  | yes |
| V2 | constant | 0x123400:8 | — | 0x123400 |  | yes |
| V3 | constant | 0xa000:8 | — | 0xa000 |  | yes |
| V4 | constant | 0x0:8 | — | 0x0 |  | yes |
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
| transit_A@ram:36864/g:3/call:36865:0 | 0 | O2 | V3 | 0xa000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function transit_B

Entry: ram:0xa000; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void transit_C(void);

void transit_B(void) {
    // B does not read or write RCX; its only effect is to forward control to C.
    transit_C();
    return;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa000 | 0 | CALL | — | 0xb000:8 |
| ram:0xa001 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0xa000 … ram:0xa000\nops=1"]
F1_B2["B2\nram:0xa001 … ram:0xa001\nops=1"]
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
F1_V1["V1 constant\n0xb000:8\n0xb000"]
class F1_V1 constantValue;
F1_V2["V2 constant\n0x0:8\n0x0"]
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
| O1 | B1 | ram:0xa000 + 0 | CALL | V1 | — | true | exact under CFG |
| O2 | B2 | ram:0xa001 + 0 | RETURN | V2 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | constant | 0xb000:8 | — | 0xb000 |  | yes |
| V2 | constant | 0x0:8 | — | 0x0 |  | yes |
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
| transit_B@ram:40960/g:2/call:40960:0 | 0 | O1 | V1 | 0xb000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function transit_C

Entry: ram:0xb000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
extern uint64_t RCX;

uint32_t transit_C(void) {
    // Consume the value that A placed in RCX to compute the address of a four-byte field.
    uintptr_t address = (uintptr_t)RCX + 0x30U;
    uint32_t loaded = *(const uint32_t *)address;

    // Return the loaded field; the graph records this as a local memory read.
    return loaded;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xb000 | 0 | INT_ADD | u_20:8 | RCX, 0x30:8 |
| ram:0xb001 | 0 | LOAD | u_28:4 | 0x1:8, u_20:8 |
| ram:0xb002 | 0 | COPY | return_value | u_28:4 |
| ram:0xb003 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0xb000 … ram:0xb003\nops=4"]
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
F2_V3["V3 SSA output\nreturn_value"]
F2_V4["V4 local entry\nRCX"]
class F2_V4 entryPoint;
F2_V5["V5 constant\n0x30:8\n0x30"]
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
F2_O1 -->|writes u_20:8 / input 1| F2_O2
F2_O2 -->|writes u_28:4 / input 0| F2_O3
F2_O3 -->|writes return_value| F2_V3
F2_V7 -->|input 0| F2_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xb000 + 0 | INT_ADD | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xb001 + 0 | LOAD | V6, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xb002 + 0 | COPY | V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xb003 + 0 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_20:8 | O1 | — |  | yes |
| V2 | SSA output | u_28:4 | O2 | — |  | yes |
| V3 | SSA output | return_value | O3 | — |  | yes |
| V4 | local entry | RCX | — | — |  | yes |
| V5 | constant | 0x30:8 | — | 0x30 |  | yes |
| V6 | constant | 0x1:8 | — | 0x1 |  | yes |
| V7 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V4 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_20:8 |
| RCX (register offset 0x8, 8 bytes) | O3 COPY input[0] | V2 | u_28:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| return_value (register offset 0x0, 4 bytes) | proven no | Exact range and 4 byte facts agree |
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

### Traversal 1: transit_A / V1 SSA output / RCX

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("transit_A / V1 SSA output<br/>RCX<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V2(["transit_A / V2 constant<br/>0x123400:8<br/>0x123400"])
class F0_V2 constantValue;
F0_O1["transit_A / O1 COPY<br/>ram:0x9000<br/>writes RCX<br/>inputs 0x123400:8"]
F0_O1 -->|value / def-use / must| F0_V2
F0_V1 -->|value / def-use / must| F0_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **29**; nodes: **9**; edges: **8**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("transit_A / V1 SSA output<br/>RCX<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F1_O1["transit_B / O1 CALL<br/>ram:0xa000<br/>inputs 0xb000:8"]
F2_V1(["transit_C / V1 SSA output<br/>u_20:8<br/>def O1"])
F2_V2(["transit_C / V2 SSA output<br/>u_28:4<br/>def O2"])
F2_V3(["transit_C / V3 SSA output<br/>return_value<br/>def O3"])
F2_V4(["transit_C / V4 local entry<br/>RCX"])
class F2_V4 entryPoint;
F2_O1["transit_C / O1 INT_ADD<br/>ram:0xb000<br/>writes u_20:8<br/>inputs RCX, 0x30:8"]
F2_O2["transit_C / O2 LOAD<br/>ram:0xb001<br/>writes u_28:4<br/>inputs 0x1:8, u_20:8"]
class F2_O2 loadStoreOperation;
F2_O3["transit_C / O3 COPY<br/>ram:0xb002<br/>writes return_value<br/>inputs u_28:4"]
F0_V1 -.->|call input / may / call chain transit_A@ram:36864/g:3/call:36865:0| F1_O1
F1_O1 -.->|call input / may / call chain transit_A@ram:36864/g:3/call:36865:0 -&gt; transit_B@ram:40960/g:2/call:40960:0| F2_V4
F2_V1 -->|address / must / call chain transit_A@ram:36864/g:3/call:36865:0 -&gt; transit_B@ram:40960/g:2/call:40960:0| F2_O2
F2_V2 -->|value / def-use / must / call chain transit_A@ram:36864/g:3/call:36865:0 -&gt; transit_B@ram:40960/g:2/call:40960:0| F2_O3
F2_V4 -->|value / def-use / must / call chain transit_A@ram:36864/g:3/call:36865:0 -&gt; transit_B@ram:40960/g:2/call:40960:0| F2_O1
F2_O1 -->|value / def-use / must / call chain transit_A@ram:36864/g:3/call:36865:0 -&gt; transit_B@ram:40960/g:2/call:40960:0| F2_V1
F2_O2 -->|value / def-use / must / call chain transit_A@ram:36864/g:3/call:36865:0 -&gt; transit_B@ram:40960/g:2/call:40960:0| F2_V2
F2_O3 -->|value / def-use / must / call chain transit_A@ram:36864/g:3/call:36865:0 -&gt; transit_B@ram:40960/g:2/call:40960:0| F2_V3
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 2: transit_C / V4 local entry / RCX

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **6**; nodes: **5**; edges: **4**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["transit_A / V1 SSA output<br/>RCX<br/>def O1"])
F0_V2(["transit_A / V2 constant<br/>0x123400:8<br/>0x123400"])
class F0_V2 constantValue;
F0_O1["transit_A / O1 COPY<br/>ram:0x9000<br/>writes RCX<br/>inputs 0x123400:8"]
F1_O1["transit_B / O1 CALL<br/>ram:0xa000<br/>inputs 0xb000:8"]
F2_V4(("transit_C / V4 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F2_V4 entryPointOrigin;
F1_O1 -.->|call input / may| F0_V1
F0_O1 -->|value / def-use / must| F0_V2
F0_V1 -->|value / def-use / must| F0_O1
F2_V4 -.->|call input / may| F1_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **22**; nodes: **7**; edges: **6**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V1(["transit_C / V1 SSA output<br/>u_20:8<br/>def O1"])
F2_V2(["transit_C / V2 SSA output<br/>u_28:4<br/>def O2"])
F2_V3(["transit_C / V3 SSA output<br/>return_value<br/>def O3"])
F2_V4(("transit_C / V4 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F2_V4 entryPointOrigin;
F2_O1["transit_C / O1 INT_ADD<br/>ram:0xb000<br/>writes u_20:8<br/>inputs RCX, 0x30:8"]
F2_O2["transit_C / O2 LOAD<br/>ram:0xb001<br/>writes u_28:4<br/>inputs 0x1:8, u_20:8"]
class F2_O2 loadStoreOperation;
F2_O3["transit_C / O3 COPY<br/>ram:0xb002<br/>writes return_value<br/>inputs u_28:4"]
F2_V1 -->|address / must| F2_O2
F2_V2 -->|value / def-use / must| F2_O3
F2_V4 -->|value / def-use / must| F2_O1
F2_O1 -->|value / def-use / must| F2_V1
F2_O2 -->|value / def-use / must| F2_V2
F2_O3 -->|value / def-use / must| F2_V3
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

