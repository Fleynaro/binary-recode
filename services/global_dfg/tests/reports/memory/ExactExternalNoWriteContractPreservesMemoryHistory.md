# Global DFG Integration Report: ExactExternalNoWriteContractPreservesMemoryHistory

A caller stores 0x42 to one absolute memory range, calls an unavailable exact direct target, and reloads the range. The default query keeps an unknown call-effect remainder; a pinned query-session contract proves that this target cannot write memory, so the earlier STORE remains the complete MUST value. The contract does not resolve the callee's return, register, exception, or lifetime effects and does not mutate the shared graph.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["external_no_write_memory_caller<br/>ram:0x91a000"])
CALL_OUTSIDE_F0_C0["Direct target outside this report<br/>0x91b000"]
CALL_F0 -->|O2 at ram:0x91a001 / direct| CALL_OUTSIDE_F0_C0
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_OUTSIDE_F0_C0 externalTarget;
```

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| external_no_write_memory_caller | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| external_no_write_memory_caller | ram:0x91a000 | 2 | 5 | 6 | 1 | 2 | yes |

## Query observations

- Without a query-scoped contract, the absent direct callee keeps an explicit Unknown memory effect.
- The exact target contract preserves the prior STORE as one complete MUST value with STORE provenance.
- An unnamed target address space is rejected, and an installed body remains authoritative over a no-write target fact.
- The query-session memory effect does not alter the installed Low P-code graph or default target registry.

## Function external_no_write_memory_caller

Entry: ram:0x91a000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint32_t external_no_write_memory_caller(void) {
    *(uint32_t *)0xa500 = 0x42;
    exact_external_no_write();
    return *(uint32_t *)0xa500;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x91a000 | 0 | STORE | — | 0x1:8, 0xa500:8, 0x42:4 |
| ram:0x91a001 | 0 | CALL | — | 0x91b000:8 |
| ram:0x91a002 | 0 | LOAD | loaded value | 0x1:8, 0xa500:8 |
| ram:0x91a003 | 0 | COPY | return value | loaded value |
| ram:0x91a004 | 0 | RETURN | — | return value |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x91a000 … ram:0x91a001\nops=2"]
F0_B2["B2\nram:0x91a002 … ram:0x91a004\nops=3"]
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
F0_V3["V3 constant\n0x1:8\n0x1"]
class F0_V3 constantValue;
F0_V4["V4 constant\n0xa500:8\n0xa500"]
class F0_V4 constantValue;
F0_V5["V5 constant\n0x42:4\n0x42"]
class F0_V5 constantValue;
F0_V6["V6 constant\n0x91b000:8\n0x91b000"]
class F0_V6 constantValue;
F0_O1["O1 STORE\nB1"]
class F0_O1 loadStoreOperation;
F0_O2["O2 CALL\nB1"]
F0_O3["O3 LOAD\nB2"]
class F0_O3 loadStoreOperation;
F0_O4["O4 COPY\nB2"]
F0_O5["O5 RETURN\nB2"]
F0_V3 -->|input 0| F0_O1
F0_V4 -->|input 1| F0_O1
F0_V5 -->|input 2| F0_O1
F0_V6 -->|input 0| F0_O2
F0_V3 -->|input 0| F0_O3
F0_V4 -->|input 1| F0_O3
F0_O3 -->|writes loaded value / input 0| F0_O4
F0_O4 -->|writes return value / input 0| F0_O5
F0_GM_ram_42240_4{{"GLOBAL ram [0xa500, 0xa504&#41;"}}
class F0_GM_ram_42240_4 globalMemory;
F0_O1 -->|STORE writes ram:0xa500 &#40;4 bytes&#41;| F0_GM_ram_42240_4
F0_GM_ram_42240_4 -->|LOAD reads ram:0xa500 &#40;4 bytes&#41;| F0_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x91a000 + 0 | STORE | V3, V4, V5 | — | true | exact under CFG |
| O2 | B1 | ram:0x91a001 + 0 | CALL | V6 | — | true | exact under CFG |
| O3 | B2 | ram:0x91a002 + 0 | LOAD | V3, V4 | V1 | true | exact under CFG |
| O4 | B2 | ram:0x91a003 + 0 | COPY | V1 | V2 | true | exact under CFG |
| O5 | B2 | ram:0x91a004 + 0 | RETURN | V2 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | loaded value | O3 | — |  | yes |
| V2 | SSA output | return value | O4 | — |  | yes |
| V3 | constant | 0x1:8 | — | 0x1 |  | yes |
| V4 | constant | 0xa500:8 | — | 0xa500 |  | yes |
| V5 | constant | 0x42:4 | — | 0x42 |  | yes |
| V6 | constant | 0x91b000:8 | — | 0x91b000 |  | yes |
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
| return value (register offset 0x0, 4 bytes) | proven no | Exact range and 4 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| external_no_write_memory_caller@ram:9543680/g:1/call:9543681:0 | 0 | O2 | V6 | 0x91b000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O1 | STORE | V4 | V5 | 4 | none observed | no |
| M2 | O3 | LOAD | V4 | V1 | 4 | M1 | yes |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: external_no_write_memory_caller / V2 SSA output / return value

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **8**; nodes: **8**; edges: **9**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["external_no_write_memory_caller / V1 SSA output<br/>loaded value<br/>def O3"])
F0_V2(("external_no_write_memory_caller / V2 SSA output<br/>return value<br/>def O4<br/>[TRAVERSAL ORIGIN]"))
class F0_V2 traversalOrigin;
F0_V3(["external_no_write_memory_caller / V3 constant<br/>0x1:8<br/>0x1"])
class F0_V3 constantValue;
F0_V4(["external_no_write_memory_caller / V4 constant<br/>0xa500:8<br/>0xa500"])
class F0_V4 constantValue;
F0_V5(["external_no_write_memory_caller / V5 constant<br/>0x42:4<br/>0x42"])
class F0_V5 constantValue;
F0_O1["external_no_write_memory_caller / O1 STORE<br/>ram:0x91a000<br/>inputs 0x1:8, 0xa500:8, 0x42:4"]
class F0_O1 loadStoreOperation;
F0_O3["external_no_write_memory_caller / O3 LOAD<br/>ram:0x91a002<br/>writes loaded value<br/>inputs 0x1:8, 0xa500:8"]
class F0_O3 loadStoreOperation;
F0_O4["external_no_write_memory_caller / O4 COPY<br/>ram:0x91a003<br/>writes return value<br/>inputs loaded value"]
F0_O4 -->|value / def-use / must| F0_V1
F0_O1 -->|value / def-use / must| F0_V3
F0_O3 -->|value / def-use / must| F0_V3
F0_O1 -->|address / must| F0_V4
F0_O3 -->|address / must| F0_V4
F0_O1 -->|value / def-use / must| F0_V5
F0_O3 -->|memory contents / must| F0_O1
F0_V1 -->|value / def-use / must| F0_O3
F0_V2 -->|value / def-use / must| F0_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **2**; nodes: **2**; edges: **1**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V2(("external_no_write_memory_caller / V2 SSA output<br/>return value<br/>def O4<br/>[TRAVERSAL ORIGIN]"))
class F0_V2 traversalOrigin;
F0_O5["external_no_write_memory_caller / O5 RETURN<br/>ram:0x91a004<br/>inputs return value"]
F0_V2 -->|value / def-use / must| F0_O5
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```
