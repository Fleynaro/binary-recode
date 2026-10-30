# Global DFG Integration Report: ExternalMemoryNoWriteContractPreservesCurrentState

A function stores 0x5a6b7c8d to receiver field +0x10, calls an unavailable exact direct target, and reads the field again. The default semantic generation keeps the call as an open writer; an explicit provider-owned contract proves only that target performs no program-memory writes and lets the prior STORE remain current.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["external_memory_no_write_reader<br/>ram:0x82a000"])
CALL_OUTSIDE_F0_C0["Direct target outside this report<br/>0x82b000"]
CALL_F0 -->|O3 at ram:0x82a002 / direct| CALL_OUTSIDE_F0_C0
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_OUTSIDE_F0_C0 externalTarget;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v24-d650c5253f0f6ed67642febbdea238a3b50ef8b286a589cdea68e175f638b5e2` (epoch 1) pinned to Global DFG target revision 1. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| external_memory_no_write_reader | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| external_memory_no_write_reader | ram:0x82a000 | 2 | 6 | 8 | 1 | 2 | yes |

## Query observations

- The raw post-call point query resolves 0x5a6b7c8d as one MUST value after the exported overlay is applied.

## Function external_memory_no_write_reader

Entry: ram:0x82a000; local graph revision: 1; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint32_t read_after_no_memory_write(uint8_t *receiver) {
    *(uint32_t *)(receiver + 0x10) = 0x5a6b7c8d;
    vendor_helper();
    return *(uint32_t *)(receiver + 0x10);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x82a000 | 0 | INT_ADD | u_82a100:8 | RCX, 0x10:8 |
| ram:0x82a001 | 0 | STORE | — | 0x1:8, u_82a100:8, 0x5a6b7c8d:4 |
| ram:0x82a002 | 0 | CALL | — | 0x82b000:8 |
| ram:0x82a003 | 0 | LOAD | u_20:4 | 0x1:8, u_82a100:8 |
| ram:0x82a004 | 0 | COPY | register:0x0:4 | u_20:4 |
| ram:0x82a005 | 0 | RETURN | — | register:0x0:4 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x82a000 … ram:0x82a002\nops=3"]
F0_B2["B2\nram:0x82a003 … ram:0x82a005\nops=3"]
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
F0_V4["V4 local entry\nRCX"]
class F0_V4 entryPoint;
F0_V5["V5 constant\n0x10:8\n0x10"]
class F0_V5 constantValue;
F0_V6["V6 constant\n0x1:8\n0x1"]
class F0_V6 constantValue;
F0_V7["V7 constant\n0x5a6b7c8d:4\n0x5a6b7c8d"]
class F0_V7 constantValue;
F0_V8["V8 constant\n0x82b000:8\n0x82b000"]
class F0_V8 constantValue;
F0_O1["O1 INT_ADD\nB1"]
F0_O2["O2 STORE\nB1"]
class F0_O2 loadStoreOperation;
F0_O3["O3 CALL\nB1"]
F0_O4["O4 LOAD\nB2"]
class F0_O4 loadStoreOperation;
F0_O5["O5 COPY\nB2"]
F0_O6["O6 RETURN\nB2"]
F0_V4 -->|input 0| F0_O1
F0_V5 -->|input 1| F0_O1
F0_V6 -->|input 0| F0_O2
F0_O1 -->|writes u_82a100:8 / input 1| F0_O2
F0_V7 -->|input 2| F0_O2
F0_V8 -->|input 0| F0_O3
F0_V6 -->|input 0| F0_O4
F0_O1 -->|writes u_82a100:8 / input 1| F0_O4
F0_O4 -->|writes u_20:4 / input 0| F0_O5
F0_O5 -->|writes register:0x0:4 / input 0| F0_O6
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x82a000 + 0 | INT_ADD | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x82a001 + 0 | STORE | V6, V1, V7 | — | true | exact under CFG |
| O3 | B1 | ram:0x82a002 + 0 | CALL | V8 | — | true | exact under CFG |
| O4 | B2 | ram:0x82a003 + 0 | LOAD | V6, V1 | V2 | true | exact under CFG |
| O5 | B2 | ram:0x82a004 + 0 | COPY | V2 | V3 | true | exact under CFG |
| O6 | B2 | ram:0x82a005 + 0 | RETURN | V3 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_82a100:8 | O1 | — |  | yes |
| V2 | SSA output | u_20:4 | O4 | — |  | yes |
| V3 | SSA output | register:0x0:4 | O5 | — |  | yes |
| V4 | local entry | RCX | — | — |  | yes |
| V5 | constant | 0x10:8 | — | 0x10 |  | yes |
| V6 | constant | 0x1:8 | — | 0x1 |  | yes |
| V7 | constant | 0x5a6b7c8d:4 | — | 0x5a6b7c8d |  | yes |
| V8 | constant | 0x82b000:8 | — | 0x82b000 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V4 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 STORE input[1] | V1 | u_82a100:8 |
| RCX (register offset 0x8, 8 bytes) | O4 LOAD input[1] | V1 | u_82a100:8 |
| RCX (register offset 0x8, 8 bytes) | O5 COPY input[0] | V2 | u_20:4 |
| RCX (register offset 0x8, 8 bytes) | O6 RETURN input[0] | V3 | RAX slice at byte +0 (register offset 0x0, 4 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX slice at byte +0 (register offset 0x0, 4 bytes) | proven no | Exact range and 4 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| external_memory_no_write_reader@ram:8560640/g:1/call:8560642:0 | 0 | O3 | V8 | 0x82b000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | STORE | V1 | V7 | 4 | none observed | no |
| M2 | O4 | LOAD | V1 | V2 | 4 | M1 | yes |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: external_memory_no_write_reader / V2 SSA output / u_20:4

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **10**; nodes: **9**; edges: **10**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["external_memory_no_write_reader / V1 SSA output<br/>u_82a100:8<br/>def O1"])
F0_V2(("external_memory_no_write_reader / V2 SSA output<br/>u_20:4<br/>def O4<br/>[TRAVERSAL ORIGIN]"))
class F0_V2 traversalOrigin;
F0_V4(["external_memory_no_write_reader / V4 local entry<br/>RCX"])
class F0_V4 entryPoint;
F0_V5(["external_memory_no_write_reader / V5 constant<br/>0x10:8<br/>0x10"])
class F0_V5 constantValue;
F0_V6(["external_memory_no_write_reader / V6 constant<br/>0x1:8<br/>0x1"])
class F0_V6 constantValue;
F0_V7(["external_memory_no_write_reader / V7 constant<br/>0x5a6b7c8d:4<br/>0x5a6b7c8d"])
class F0_V7 constantValue;
F0_O1["external_memory_no_write_reader / O1 INT_ADD<br/>ram:0x82a000<br/>writes u_82a100:8<br/>inputs RCX, 0x10:8"]
F0_O2["external_memory_no_write_reader / O2 STORE<br/>ram:0x82a001<br/>inputs 0x1:8, u_82a100:8, 0x5a6b7c8d:4"]
class F0_O2 loadStoreOperation;
F0_O4["external_memory_no_write_reader / O4 LOAD<br/>ram:0x82a003<br/>writes u_20:4<br/>inputs 0x1:8, u_82a100:8"]
class F0_O4 loadStoreOperation;
F0_O2 -->|address / must| F0_V1
F0_O4 -->|address / must| F0_V1
F0_O1 -->|value / def-use / must| F0_V4
F0_O1 -->|value / def-use / must| F0_V5
F0_O2 -->|value / def-use / must| F0_V6
F0_O4 -->|value / def-use / must| F0_V6
F0_O2 -->|value / def-use / must| F0_V7
F0_V1 -->|value / def-use / must| F0_O1
F0_O4 -->|memory contents / must| F0_O2
F0_V2 -->|value / def-use / must| F0_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V2_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V2_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **4**; nodes: **4**; edges: **3**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V2(("external_memory_no_write_reader / V2 SSA output<br/>u_20:4<br/>def O4<br/>[TRAVERSAL ORIGIN]"))
class F0_V2 traversalOrigin;
F0_V3(["external_memory_no_write_reader / V3 SSA output<br/>register:0x0:4<br/>def O5"])
F0_O5["external_memory_no_write_reader / O5 COPY<br/>ram:0x82a004<br/>writes register:0x0:4<br/>inputs u_20:4"]
F0_O6["external_memory_no_write_reader / O6 RETURN<br/>ram:0x82a005<br/>inputs register:0x0:4"]
F0_V2 -->|value / def-use / must| F0_O5
F0_V3 -->|value / def-use / must| F0_O6
F0_O5 -->|value / def-use / must| F0_V3
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```
