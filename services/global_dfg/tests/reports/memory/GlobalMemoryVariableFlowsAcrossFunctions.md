# Global DFG Integration Report: GlobalMemoryVariableFlowsAcrossFunctions

One function reads the eight-byte global at ram:0x600000. Two unrelated functions write overlapping ranges: writer A covers all eight bytes and writer B covers the upper four. A fourth function writes a disjoint global as a negative control, and an unreachable writer contains a dead STORE at the matching address. All overlapping accesses meet at one shared absolute-address DFG vertex; traversal can start from that vertex and continue into writer or reader function graphs. Routes are May edges because function order is not modeled.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["global_reader<br/>ram:0x18000"])
CALL_F1(["global_writer_A<br/>ram:0x18100"])
CALL_F2(["global_writer_B<br/>ram:0x18200"])
CALL_F3(["unrelated_global_writer<br/>ram:0x18300"])
CALL_F4(["unreachable_global_writer<br/>ram:0x18400"])
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
class CALL_F3 reportFunction;
class CALL_F4 reportFunction;
```

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| global_reader | none | no | none |
| global_writer_A | none | no | none |
| global_writer_B | none | no | none |
| unrelated_global_writer | none | no | none |
| unreachable_global_writer | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| global_reader | ram:0x18000 | 1 | 3 | 5 | 0 | 1 | yes |
| global_writer_A | ram:0x18100 | 1 | 3 | 5 | 0 | 1 | yes |
| global_writer_B | ram:0x18200 | 1 | 3 | 5 | 0 | 1 | yes |
| unrelated_global_writer | ram:0x18300 | 1 | 3 | 5 | 0 | 1 | yes |
| unreachable_global_writer | ram:0x18400 | 3 | 4 | 5 | 0 | 1 | yes |

## Query observations

- Backward traversal from global_reader's LOAD reaches both writer STORE operations through the shared global-memory vertex.
- Global writer A overlaps the full eight-byte read; global writer B overlaps only bytes [4,8).
- A disjoint constant-address STORE does not enter the reader's global-memory slice.
- A disconnected STORE remains visible in its local graph but does not enter the global-memory slice.
- Forward traversal from either writer's stored value passes through the shared node to the global reader LOAD.
- Starting traversal at the shared global-memory node reaches both writer DFGs backward and the reader DFG forward.
- Each access edge carries the exact intersecting byte range and reports global_memory_order_unknown.

## Function global_reader

Entry: ram:0x18000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
extern uint64_t shared_state;

uint64_t global_reader(void) {
    return shared_state;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x18000 | 0 | LOAD | u_18020:8 | 0x1:8, 0x600000:8 |
| ram:0x18001 | 0 | COPY | RAX | u_18020:8 |
| ram:0x18002 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x18000 … ram:0x18002\nops=3"]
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
F0_V2["V2 SSA output\nRAX"]
F0_V3["V3 constant\n0x1:8\n0x1"]
class F0_V3 constantValue;
F0_V4["V4 constant\n0x600000:8\n0x600000"]
class F0_V4 constantValue;
F0_V5["V5 constant\n0x0:8\n0x0"]
class F0_V5 constantValue;
F0_O1["O1 LOAD\nB1"]
class F0_O1 loadStoreOperation;
F0_O2["O2 COPY\nB1"]
F0_O3["O3 RETURN\nB1"]
F0_V3 -->|input 0| F0_O1
F0_V4 -->|input 1| F0_O1
F0_O1 -->|writes u_18020:8 / input 0| F0_O2
F0_O2 -->|writes RAX| F0_V2
F0_V5 -->|input 0| F0_O3
F0_GM_ram_6291456_8{{"GLOBAL ram [0x600000, 0x600008&#41;"}}
class F0_GM_ram_6291456_8 globalMemory;
F0_GM_ram_6291456_8 -->|LOAD reads ram:0x600000 &#40;8 bytes&#41;| F0_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x18000 + 0 | LOAD | V3, V4 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x18001 + 0 | COPY | V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x18002 + 0 | RETURN | V5 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_18020:8 | O1 | — |  | yes |
| V2 | SSA output | RAX | O2 | — |  | yes |
| V3 | constant | 0x1:8 | — | 0x1 |  | yes |
| V4 | constant | 0x600000:8 | — | 0x600000 |  | yes |
| V5 | constant | 0x0:8 | — | 0x0 |  | yes |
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
| RAX (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O1 | LOAD | V4 | V1 | 8 | none observed | no |

## Function global_writer_A

Entry: ram:0x18100; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
extern uint64_t shared_state;

void global_writer_A(void) {
    shared_state = UINT64_C(0x1122334455667788);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x18100 | 0 | COPY | u_18120:8 | 0x1122334455667788:8 |
| ram:0x18101 | 0 | STORE | — | 0x1:8, 0x600000:8, u_18120:8 |
| ram:0x18102 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x18100 … ram:0x18102\nops=3"]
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
F1_V2["V2 constant\n0x1122334455667788:8\n0x1122334455667788"]
class F1_V2 constantValue;
F1_V3["V3 constant\n0x1:8\n0x1"]
class F1_V3 constantValue;
F1_V4["V4 constant\n0x600000:8\n0x600000"]
class F1_V4 constantValue;
F1_V5["V5 constant\n0x0:8\n0x0"]
class F1_V5 constantValue;
F1_O1["O1 COPY\nB1"]
F1_O2["O2 STORE\nB1"]
class F1_O2 loadStoreOperation;
F1_O3["O3 RETURN\nB1"]
F1_V2 -->|input 0| F1_O1
F1_V3 -->|input 0| F1_O2
F1_V4 -->|input 1| F1_O2
F1_O1 -->|writes u_18120:8 / input 2| F1_O2
F1_V5 -->|input 0| F1_O3
F1_GM_ram_6291456_8{{"GLOBAL ram [0x600000, 0x600008&#41;"}}
class F1_GM_ram_6291456_8 globalMemory;
F1_O2 -->|STORE writes ram:0x600000 &#40;8 bytes&#41;| F1_GM_ram_6291456_8
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x18100 + 0 | COPY | V2 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x18101 + 0 | STORE | V3, V4, V1 | — | true | exact under CFG |
| O3 | B1 | ram:0x18102 + 0 | RETURN | V5 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_18120:8 | O1 | — |  | yes |
| V2 | constant | 0x1122334455667788:8 | — | 0x1122334455667788 |  | yes |
| V3 | constant | 0x1:8 | — | 0x1 |  | yes |
| V4 | constant | 0x600000:8 | — | 0x600000 |  | yes |
| V5 | constant | 0x0:8 | — | 0x0 |  | yes |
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
| M1 | O2 | STORE | V4 | V1 | 8 | none observed | no |

## Function global_writer_B

Entry: ram:0x18200; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
extern uint64_t shared_state;

void global_writer_B(void) {
    ((uint32_t *)&shared_state)[1] = UINT32_C(0xaabbccdd);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x18200 | 0 | COPY | u_18220:4 | 0xaabbccdd:4 |
| ram:0x18201 | 0 | STORE | — | 0x1:8, 0x600004:8, u_18220:4 |
| ram:0x18202 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x18200 … ram:0x18202\nops=3"]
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
F2_V2["V2 constant\n0xaabbccdd:4\n0xaabbccdd"]
class F2_V2 constantValue;
F2_V3["V3 constant\n0x1:8\n0x1"]
class F2_V3 constantValue;
F2_V4["V4 constant\n0x600004:8\n0x600004"]
class F2_V4 constantValue;
F2_V5["V5 constant\n0x0:8\n0x0"]
class F2_V5 constantValue;
F2_O1["O1 COPY\nB1"]
F2_O2["O2 STORE\nB1"]
class F2_O2 loadStoreOperation;
F2_O3["O3 RETURN\nB1"]
F2_V2 -->|input 0| F2_O1
F2_V3 -->|input 0| F2_O2
F2_V4 -->|input 1| F2_O2
F2_O1 -->|writes u_18220:4 / input 2| F2_O2
F2_V5 -->|input 0| F2_O3
F2_GM_ram_6291460_4{{"GLOBAL ram [0x600004, 0x600008&#41;"}}
class F2_GM_ram_6291460_4 globalMemory;
F2_O2 -->|STORE writes ram:0x600004 &#40;4 bytes&#41;| F2_GM_ram_6291460_4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x18200 + 0 | COPY | V2 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x18201 + 0 | STORE | V3, V4, V1 | — | true | exact under CFG |
| O3 | B1 | ram:0x18202 + 0 | RETURN | V5 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_18220:4 | O1 | — |  | yes |
| V2 | constant | 0xaabbccdd:4 | — | 0xaabbccdd |  | yes |
| V3 | constant | 0x1:8 | — | 0x1 |  | yes |
| V4 | constant | 0x600004:8 | — | 0x600004 |  | yes |
| V5 | constant | 0x0:8 | — | 0x0 |  | yes |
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
| M1 | O2 | STORE | V4 | V1 | 4 | none observed | no |

## Function unrelated_global_writer

Entry: ram:0x18300; local graph revision: 4; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
extern uint64_t unrelated_state;

void unrelated_global_writer(void) {
    unrelated_state = UINT64_C(0x8877665544332211);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x18300 | 0 | COPY | u_18320:8 | 0x8877665544332211:8 |
| ram:0x18301 | 0 | STORE | — | 0x1:8, 0x600040:8, u_18320:8 |
| ram:0x18302 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F3_ENTRY([function entry])
F3_B1["B1\nram:0x18300 … ram:0x18302\nops=3"]
F3_ENTRY -->|entry e1| F3_B1
class F3_ENTRY entryPoint;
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
F3_V2["V2 constant\n0x8877665544332211:8\n0x8877665544332211"]
class F3_V2 constantValue;
F3_V3["V3 constant\n0x1:8\n0x1"]
class F3_V3 constantValue;
F3_V4["V4 constant\n0x600040:8\n0x600040"]
class F3_V4 constantValue;
F3_V5["V5 constant\n0x0:8\n0x0"]
class F3_V5 constantValue;
F3_O1["O1 COPY\nB1"]
F3_O2["O2 STORE\nB1"]
class F3_O2 loadStoreOperation;
F3_O3["O3 RETURN\nB1"]
F3_V2 -->|input 0| F3_O1
F3_V3 -->|input 0| F3_O2
F3_V4 -->|input 1| F3_O2
F3_O1 -->|writes u_18320:8 / input 2| F3_O2
F3_V5 -->|input 0| F3_O3
F3_GM_ram_6291520_8{{"GLOBAL ram [0x600040, 0x600048&#41;"}}
class F3_GM_ram_6291520_8 globalMemory;
F3_O2 -->|STORE writes ram:0x600040 &#40;8 bytes&#41;| F3_GM_ram_6291520_8
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x18300 + 0 | COPY | V2 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x18301 + 0 | STORE | V3, V4, V1 | — | true | exact under CFG |
| O3 | B1 | ram:0x18302 + 0 | RETURN | V5 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_18320:8 | O1 | — |  | yes |
| V2 | constant | 0x8877665544332211:8 | — | 0x8877665544332211 |  | yes |
| V3 | constant | 0x1:8 | — | 0x1 |  | yes |
| V4 | constant | 0x600040:8 | — | 0x600040 |  | yes |
| V5 | constant | 0x0:8 | — | 0x0 |  | yes |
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
| M1 | O2 | STORE | V4 | V1 | 8 | none observed | no |

## Function unreachable_global_writer

Entry: ram:0x18400; local graph revision: 5; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
extern uint64_t shared_state;

void unreachable_global_writer(void) {
    goto live;
dead:
    shared_state = UINT64_C(0xdead);
live:
    return;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x18400 | 0 | BRANCH | — | 0x18403:8 |
| ram:0x18401 | 0 | STORE | — | 0x1:8, 0x600000:8, 0xdead:8 |
| ram:0x18402 | 0 | RETURN | — | 0x0:8 |
| ram:0x18403 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F4_ENTRY([function entry])
F4_B1["B1\nram:0x18400 … ram:0x18400\nops=1"]
F4_B2["B2\nram:0x18401 … ram:0x18402\nops=2"]
F4_B3["B3\nram:0x18403 … ram:0x18403\nops=1"]
F4_ENTRY -->|entry e1| F4_B1
F4_B1 -->|e2 unconditional / in-slot 0| F4_B3
class F4_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F4_V1["V1 constant\n0x18403:8\n0x18403"]
class F4_V1 constantValue;
F4_V2["V2 constant\n0x1:8\n0x1"]
class F4_V2 constantValue;
F4_V3["V3 constant\n0x600000:8\n0x600000"]
class F4_V3 constantValue;
F4_V4["V4 constant\n0xdead:8\n0xdead"]
class F4_V4 constantValue;
F4_V5["V5 constant\n0x0:8\n0x0"]
class F4_V5 constantValue;
F4_O1["O1 BRANCH\nB1"]
F4_O2["O2 STORE\nB2"]
class F4_O2 loadStoreOperation;
F4_O3["O3 RETURN\nB2"]
F4_O4["O4 RETURN\nB3"]
F4_V1 -->|input 0| F4_O1
F4_V2 -->|input 0| F4_O2
F4_V3 -->|input 1| F4_O2
F4_V4 -->|input 2| F4_O2
F4_V5 -->|input 0| F4_O3
F4_V5 -->|input 0| F4_O4
F4_GM_ram_6291456_8{{"GLOBAL ram [0x600000, 0x600008&#41;"}}
class F4_GM_ram_6291456_8 globalMemory;
F4_O2 -->|STORE writes ram:0x600000 &#40;8 bytes&#41;| F4_GM_ram_6291456_8
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x18400 + 0 | BRANCH | V1 | — | true | exact under CFG |
| O2 | B2 | ram:0x18401 + 0 | STORE | V2, V3, V4 | — | unreachable | exact under CFG |
| O3 | B2 | ram:0x18402 + 0 | RETURN | V5 | — | unreachable | exact under CFG |
| O4 | B3 | ram:0x18403 + 0 | RETURN | V5 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | constant | 0x18403:8 | — | 0x18403 |  | yes |
| V2 | constant | 0x1:8 | — | 0x1 |  | yes |
| V3 | constant | 0x600000:8 | — | 0x600000 |  | yes |
| V4 | constant | 0xdead:8 | — | 0xdead |  | yes |
| V5 | constant | 0x0:8 | — | 0x0 |  | yes |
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
| M1 | O2 | STORE | V3 | V4 | 8 | none observed | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: global_reader / V1 SSA output / u_18020:8

#### Backward traversal

Completeness: **partial**; reason: `global_memory_order_unknown`; traversed states: **17**; nodes: **17**; edges: **16**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
GlobalMemory_ram_6291456_8{{"GLOBAL MEMORY / ram [0x600000, 0x600008&#41; / 8 bytes"}}
class GlobalMemory_ram_6291456_8 globalMemory;
F0_V1(("global_reader / V1 SSA output<br/>u_18020:8<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V3(["global_reader / V3 constant<br/>0x1:8<br/>0x1"])
class F0_V3 constantValue;
F0_V4(["global_reader / V4 constant<br/>0x600000:8<br/>0x600000"])
class F0_V4 constantValue;
F0_O1["global_reader / O1 LOAD<br/>ram:0x18000<br/>writes u_18020:8<br/>inputs 0x1:8, 0x600000:8"]
class F0_O1 loadStoreOperation;
F1_V1(["global_writer_A / V1 SSA output<br/>u_18120:8<br/>def O1"])
F1_V2(["global_writer_A / V2 constant<br/>0x1122334455667788:8<br/>0x1122334455667788"])
class F1_V2 constantValue;
F1_V3(["global_writer_A / V3 constant<br/>0x1:8<br/>0x1"])
class F1_V3 constantValue;
F1_V4(["global_writer_A / V4 constant<br/>0x600000:8<br/>0x600000"])
class F1_V4 constantValue;
F1_O1["global_writer_A / O1 COPY<br/>ram:0x18100<br/>writes u_18120:8<br/>inputs 0x1122334455667788:8"]
F1_O2["global_writer_A / O2 STORE<br/>ram:0x18101<br/>inputs 0x1:8, 0x600000:8, u_18120:8"]
class F1_O2 loadStoreOperation;
F2_V1(["global_writer_B / V1 SSA output<br/>u_18220:4<br/>def O1"])
F2_V2(["global_writer_B / V2 constant<br/>0xaabbccdd:4<br/>0xaabbccdd"])
class F2_V2 constantValue;
F2_V3(["global_writer_B / V3 constant<br/>0x1:8<br/>0x1"])
class F2_V3 constantValue;
F2_V4(["global_writer_B / V4 constant<br/>0x600004:8<br/>0x600004"])
class F2_V4 constantValue;
F2_O1["global_writer_B / O1 COPY<br/>ram:0x18200<br/>writes u_18220:4<br/>inputs 0xaabbccdd:4"]
F2_O2["global_writer_B / O2 STORE<br/>ram:0x18201<br/>inputs 0x1:8, 0x600004:8, u_18220:4"]
class F2_O2 loadStoreOperation;
F0_O1 -.->|global memory contents / may / unknown&#40;global_memory_execution_context&#41; / ram:0x600000 &#40;8 bytes&#41;| GlobalMemory_ram_6291456_8
F0_O1 -->|value / def-use / must| F0_V3
F0_O1 -->|address / must| F0_V4
F0_V1 -->|value / def-use / must| F0_O1
F1_O2 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F1_V1
F1_O1 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F1_V2
F1_O2 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F1_V3
F1_O2 -->|address / must / unknown&#40;global_memory_execution_context&#41;| F1_V4
F1_V1 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F1_O1
GlobalMemory_ram_6291456_8 -.->|global memory contents / may / unknown&#40;global_memory_execution_context&#41; / ram:0x600000 &#40;8 bytes&#41;| F1_O2
F2_O2 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F2_V1
F2_O1 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F2_V2
F2_O2 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F2_V3
F2_O2 -->|address / must / unknown&#40;global_memory_execution_context&#41;| F2_V4
F2_V1 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F2_O1
GlobalMemory_ram_6291456_8 -.->|global memory contents / may / unknown&#40;global_memory_execution_context&#41; / ram:0x600004 &#40;4 bytes&#41;| F2_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V1_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: global_memory_order_unknown<br/>node: global_writer_A / V3 constant<br/>0x1:8<br/>0x1<br/>guard: unknown<br/>certainty: unknown"}}
F1_V3 -.->|incomplete frontier| F0_V1_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V1_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("global_reader / V1 SSA output<br/>u_18020:8<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V2(["global_reader / V2 SSA output<br/>RAX<br/>def O2"])
F0_O2["global_reader / O2 COPY<br/>ram:0x18001<br/>writes RAX<br/>inputs u_18020:8"]
F0_V1 -->|value / def-use / must| F0_O2
F0_O2 -->|value / def-use / must| F0_V2
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 2: global_writer_A / V1 SSA output / u_18120:8

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V1(("global_writer_A / V1 SSA output<br/>u_18120:8<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F1_V1 traversalOrigin;
F1_V2(["global_writer_A / V2 constant<br/>0x1122334455667788:8<br/>0x1122334455667788"])
class F1_V2 constantValue;
F1_O1["global_writer_A / O1 COPY<br/>ram:0x18100<br/>writes u_18120:8<br/>inputs 0x1122334455667788:8"]
F1_O1 -->|value / def-use / must| F1_V2
F1_V1 -->|value / def-use / must| F1_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward traversal

Completeness: **partial**; reason: `global_memory_order_unknown`; traversed states: **7**; nodes: **7**; edges: **6**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
GlobalMemory_ram_6291456_8{{"GLOBAL MEMORY / ram [0x600000, 0x600008&#41; / 8 bytes"}}
class GlobalMemory_ram_6291456_8 globalMemory;
F0_V1(["global_reader / V1 SSA output<br/>u_18020:8<br/>def O1"])
F0_V2(["global_reader / V2 SSA output<br/>RAX<br/>def O2"])
F0_O1["global_reader / O1 LOAD<br/>ram:0x18000<br/>writes u_18020:8<br/>inputs 0x1:8, 0x600000:8"]
class F0_O1 loadStoreOperation;
F0_O2["global_reader / O2 COPY<br/>ram:0x18001<br/>writes RAX<br/>inputs u_18020:8"]
F1_V1(("global_writer_A / V1 SSA output<br/>u_18120:8<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F1_V1 traversalOrigin;
F1_O2["global_writer_A / O2 STORE<br/>ram:0x18101<br/>inputs 0x1:8, 0x600000:8, u_18120:8"]
class F1_O2 loadStoreOperation;
GlobalMemory_ram_6291456_8 -.->|global memory contents / may / unknown&#40;global_memory_execution_context&#41; / ram:0x600000 &#40;8 bytes&#41;| F0_O1
F0_V1 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F0_O2
F0_O1 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F0_V1
F0_O2 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F0_V2
F1_V1 -->|value / def-use / must| F1_O2
F1_O2 -.->|global memory contents / may / unknown&#40;global_memory_execution_context&#41; / ram:0x600000 &#40;8 bytes&#41;| GlobalMemory_ram_6291456_8
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F1_V1_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: global_memory_order_unknown<br/>node: global_reader / V2 SSA output<br/>RAX<br/>def O2<br/>guard: unknown<br/>certainty: unknown"}}
F0_V2 -.->|incomplete frontier| F1_V1_FORWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V1_FORWARD_FRONTIER_0 traversalFrontier;
```

### Traversal 3: global_writer_B / V1 SSA output / u_18220:4

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V1(("global_writer_B / V1 SSA output<br/>u_18220:4<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F2_V1 traversalOrigin;
F2_V2(["global_writer_B / V2 constant<br/>0xaabbccdd:4<br/>0xaabbccdd"])
class F2_V2 constantValue;
F2_O1["global_writer_B / O1 COPY<br/>ram:0x18200<br/>writes u_18220:4<br/>inputs 0xaabbccdd:4"]
F2_O1 -->|value / def-use / must| F2_V2
F2_V1 -->|value / def-use / must| F2_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward traversal

Completeness: **partial**; reason: `global_memory_order_unknown`; traversed states: **7**; nodes: **7**; edges: **6**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
GlobalMemory_ram_6291456_8{{"GLOBAL MEMORY / ram [0x600000, 0x600008&#41; / 8 bytes"}}
class GlobalMemory_ram_6291456_8 globalMemory;
F0_V1(["global_reader / V1 SSA output<br/>u_18020:8<br/>def O1"])
F0_V2(["global_reader / V2 SSA output<br/>RAX<br/>def O2"])
F0_O1["global_reader / O1 LOAD<br/>ram:0x18000<br/>writes u_18020:8<br/>inputs 0x1:8, 0x600000:8"]
class F0_O1 loadStoreOperation;
F0_O2["global_reader / O2 COPY<br/>ram:0x18001<br/>writes RAX<br/>inputs u_18020:8"]
F2_V1(("global_writer_B / V1 SSA output<br/>u_18220:4<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F2_V1 traversalOrigin;
F2_O2["global_writer_B / O2 STORE<br/>ram:0x18201<br/>inputs 0x1:8, 0x600004:8, u_18220:4"]
class F2_O2 loadStoreOperation;
GlobalMemory_ram_6291456_8 -.->|global memory contents / may / unknown&#40;global_memory_execution_context&#41; / ram:0x600000 &#40;8 bytes&#41;| F0_O1
F0_V1 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F0_O2
F0_O1 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F0_V1
F0_O2 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F0_V2
F2_V1 -->|value / def-use / must| F2_O2
F2_O2 -.->|global memory contents / may / unknown&#40;global_memory_execution_context&#41; / ram:0x600004 &#40;4 bytes&#41;| GlobalMemory_ram_6291456_8
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F2_V1_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: global_memory_order_unknown<br/>node: global_reader / V2 SSA output<br/>RAX<br/>def O2<br/>guard: unknown<br/>certainty: unknown"}}
F0_V2 -.->|incomplete frontier| F2_V1_FORWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F2_V1_FORWARD_FRONTIER_0 traversalFrontier;
```

### Traversal 4: GLOBAL MEMORY / ram:0x600000 / 8 bytes

#### Backward traversal

Completeness: **partial**; reason: `global_memory_order_unknown`; traversed states: **13**; nodes: **13**; edges: **12**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
GlobalMemory_ram_6291456_8(("GLOBAL MEMORY / ram [0x600000, 0x600008&#41; / 8 bytes<br/>[TRAVERSAL ORIGIN]"))
class GlobalMemory_ram_6291456_8 globalMemoryOrigin;
F1_V1(["global_writer_A / V1 SSA output<br/>u_18120:8<br/>def O1"])
F1_V2(["global_writer_A / V2 constant<br/>0x1122334455667788:8<br/>0x1122334455667788"])
class F1_V2 constantValue;
F1_V3(["global_writer_A / V3 constant<br/>0x1:8<br/>0x1"])
class F1_V3 constantValue;
F1_V4(["global_writer_A / V4 constant<br/>0x600000:8<br/>0x600000"])
class F1_V4 constantValue;
F1_O1["global_writer_A / O1 COPY<br/>ram:0x18100<br/>writes u_18120:8<br/>inputs 0x1122334455667788:8"]
F1_O2["global_writer_A / O2 STORE<br/>ram:0x18101<br/>inputs 0x1:8, 0x600000:8, u_18120:8"]
class F1_O2 loadStoreOperation;
F2_V1(["global_writer_B / V1 SSA output<br/>u_18220:4<br/>def O1"])
F2_V2(["global_writer_B / V2 constant<br/>0xaabbccdd:4<br/>0xaabbccdd"])
class F2_V2 constantValue;
F2_V3(["global_writer_B / V3 constant<br/>0x1:8<br/>0x1"])
class F2_V3 constantValue;
F2_V4(["global_writer_B / V4 constant<br/>0x600004:8<br/>0x600004"])
class F2_V4 constantValue;
F2_O1["global_writer_B / O1 COPY<br/>ram:0x18200<br/>writes u_18220:4<br/>inputs 0xaabbccdd:4"]
F2_O2["global_writer_B / O2 STORE<br/>ram:0x18201<br/>inputs 0x1:8, 0x600004:8, u_18220:4"]
class F2_O2 loadStoreOperation;
F1_O2 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F1_V1
F1_O1 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F1_V2
F1_O2 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F1_V3
F1_O2 -->|address / must / unknown&#40;global_memory_execution_context&#41;| F1_V4
F1_V1 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F1_O1
GlobalMemory_ram_6291456_8 -.->|global memory contents / may / unknown&#40;global_memory_execution_context&#41; / ram:0x600000 &#40;8 bytes&#41;| F1_O2
F2_O2 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F2_V1
F2_O1 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F2_V2
F2_O2 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F2_V3
F2_O2 -->|address / must / unknown&#40;global_memory_execution_context&#41;| F2_V4
F2_V1 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F2_O1
GlobalMemory_ram_6291456_8 -.->|global memory contents / may / unknown&#40;global_memory_execution_context&#41; / ram:0x600004 &#40;4 bytes&#41;| F2_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef globalMemoryOrigin fill:#cfe2f3,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
GlobalMemory_ram_6291456_8_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: global_memory_order_unknown<br/>node: global_writer_A / V3 constant<br/>0x1:8<br/>0x1<br/>guard: unknown<br/>certainty: unknown"}}
F1_V3 -.->|incomplete frontier| GlobalMemory_ram_6291456_8_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class GlobalMemory_ram_6291456_8_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `global_memory_order_unknown`; traversed states: **5**; nodes: **5**; edges: **4**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
GlobalMemory_ram_6291456_8(("GLOBAL MEMORY / ram [0x600000, 0x600008&#41; / 8 bytes<br/>[TRAVERSAL ORIGIN]"))
class GlobalMemory_ram_6291456_8 globalMemoryOrigin;
F0_V1(["global_reader / V1 SSA output<br/>u_18020:8<br/>def O1"])
F0_V2(["global_reader / V2 SSA output<br/>RAX<br/>def O2"])
F0_O1["global_reader / O1 LOAD<br/>ram:0x18000<br/>writes u_18020:8<br/>inputs 0x1:8, 0x600000:8"]
class F0_O1 loadStoreOperation;
F0_O2["global_reader / O2 COPY<br/>ram:0x18001<br/>writes RAX<br/>inputs u_18020:8"]
GlobalMemory_ram_6291456_8 -.->|global memory contents / may / unknown&#40;global_memory_execution_context&#41; / ram:0x600000 &#40;8 bytes&#41;| F0_O1
F0_V1 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F0_O2
F0_O1 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F0_V1
F0_O2 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F0_V2
classDef globalMemoryOrigin fill:#cfe2f3,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
GlobalMemory_ram_6291456_8_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: global_memory_order_unknown<br/>node: global_reader / V2 SSA output<br/>RAX<br/>def O2<br/>guard: unknown<br/>certainty: unknown"}}
F0_V2 -.->|incomplete frontier| GlobalMemory_ram_6291456_8_FORWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class GlobalMemory_ram_6291456_8_FORWARD_FRONTIER_0 traversalFrontier;
```

