# Global DFG Integration Report: OutParameterWritesRespectKnownAndUnknownAliases

A pointer-based setter writes 42 through RCX+0x20. Three caller contexts establish same-address, known-disjoint, and unresolved pointer relationships to a field initialized to 10.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["boundary_pointer_setter<br/>ram:0x1c100"])
CALL_F1(["out_parameter_alias<br/>ram:0x1c200"])
CALL_F2(["out_parameter_disjoint<br/>ram:0x1c300"])
CALL_F3(["out_parameter_unknown_alias<br/>ram:0x1c400"])
CALL_F1 -->|O3 at ram:0x1c202 / direct| CALL_F0
CALL_F2 -->|O3 at ram:0x1c302 / direct| CALL_F0
CALL_F3 -->|O2 at ram:0x1c401 / direct| CALL_F0
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
class CALL_F3 reportFunction;
```

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| boundary_pointer_setter | none | no | none |
| out_parameter_alias | none | no | none |
| out_parameter_disjoint | none | no | none |
| out_parameter_unknown_alias | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| boundary_pointer_setter | ram:0x1c100 | 1 | 3 | 6 | 0 | 1 | yes |
| out_parameter_alias | ram:0x1c200 | 2 | 7 | 11 | 1 | 2 | yes |
| out_parameter_disjoint | ram:0x1c300 | 2 | 7 | 11 | 1 | 2 | yes |
| out_parameter_unknown_alias | ram:0x1c400 | 2 | 6 | 9 | 1 | 2 | yes |

## Query observations

- Same-address substitution returns the setter's value 42 for p+0x20.
- The disjoint control retains the caller value 10 and excludes the setter's store.
- The unresolved pointer control retains a bounded unknown alias effect.

## Function boundary_pointer_setter

Entry: ram:0x1c100; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void set_field(uint32_t *object) { object[8] = 42; }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x1c100 | 0 | INT_ADD | u_100:8 | RCX_receiver, 0x20:8 |
| ram:0x1c101 | 0 | STORE | — | 0x1:8, u_100:8, 0x2a:4 |
| ram:0x1c102 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x1c100 … ram:0x1c102\nops=3"]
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
F0_V2["V2 local entry\nRCX_receiver"]
class F0_V2 entryPoint;
F0_V3["V3 constant\n0x20:8\n0x20"]
class F0_V3 constantValue;
F0_V4["V4 constant\n0x1:8\n0x1"]
class F0_V4 constantValue;
F0_V5["V5 constant\n0x2a:4\n0x2a"]
class F0_V5 constantValue;
F0_V6["V6 constant\n0x0:8\n0x0"]
class F0_V6 constantValue;
F0_O1["O1 INT_ADD\nB1"]
F0_O2["O2 STORE\nB1"]
class F0_O2 loadStoreOperation;
F0_O3["O3 RETURN\nB1"]
F0_V2 -->|input 0| F0_O1
F0_V3 -->|input 1| F0_O1
F0_V4 -->|input 0| F0_O2
F0_O1 -->|writes u_100:8 / input 1| F0_O2
F0_V5 -->|input 2| F0_O2
F0_V6 -->|input 0| F0_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x1c100 + 0 | INT_ADD | V2, V3 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x1c101 + 0 | STORE | V4, V1, V5 | — | true | exact under CFG |
| O3 | B1 | ram:0x1c102 + 0 | RETURN | V6 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_100:8 | O1 | — |  | yes |
| V2 | local entry | RCX_receiver | — | — |  | yes |
| V3 | constant | 0x20:8 | — | 0x20 |  | yes |
| V4 | constant | 0x1:8 | — | 0x1 |  | yes |
| V5 | constant | 0x2a:4 | — | 0x2a |  | yes |
| V6 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX_receiver (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V2 | RCX_receiver (register offset 0x8, 8 bytes) |
| RCX_receiver (register offset 0x8, 8 bytes) | O2 STORE input[1] | V1 | u_100:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX_receiver (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | STORE | V1 | V5 | 4 | none observed | no |

## Function out_parameter_alias

Entry: ram:0x1c200; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint32_t out_parameter_alias(void) { uint32_t p = 10; set_field(&p); return p + 1; }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x1c200 | 0 | STORE | — | 0x1:8, 0xa020:8, 0xa:4 |
| ram:0x1c201 | 0 | COPY | RCX_pointer | 0xa000:8 |
| ram:0x1c202 | 0 | CALL | — | 0x1c100:8 |
| ram:0x1c203 | 0 | LOAD | u_20:4 | 0x1:8, 0xa020:8 |
| ram:0x1c204 | 0 | INT_ADD | u_28:4 | u_20:4, 0x1:4 |
| ram:0x1c205 | 0 | COPY | register:0x0:8 | u_28:4 |
| ram:0x1c206 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x1c200 … ram:0x1c202\nops=3"]
F1_B2["B2\nram:0x1c203 … ram:0x1c206\nops=4"]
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
F1_V1["V1 SSA output\nRCX_pointer"]
F1_V4["V4 SSA output\nregister:0x0:8"]
F1_V5["V5 constant\n0x1:8\n0x1"]
class F1_V5 constantValue;
F1_V6["V6 constant\n0xa020:8\n0xa020"]
class F1_V6 constantValue;
F1_V7["V7 constant\n0xa:4\n0xa"]
class F1_V7 constantValue;
F1_V8["V8 constant\n0xa000:8\n0xa000"]
class F1_V8 constantValue;
F1_V9["V9 constant\n0x1c100:8\n0x1c100"]
class F1_V9 constantValue;
F1_V10["V10 constant\n0x1:4\n0x1"]
class F1_V10 constantValue;
F1_V11["V11 constant\n0x0:8\n0x0"]
class F1_V11 constantValue;
F1_O1["O1 STORE\nB1"]
class F1_O1 loadStoreOperation;
F1_O2["O2 COPY\nB1"]
F1_O3["O3 CALL\nB1"]
F1_O4["O4 LOAD\nB2"]
class F1_O4 loadStoreOperation;
F1_O5["O5 INT_ADD\nB2"]
F1_O6["O6 COPY\nB2"]
F1_O7["O7 RETURN\nB2"]
F1_V5 -->|input 0| F1_O1
F1_V6 -->|input 1| F1_O1
F1_V7 -->|input 2| F1_O1
F1_V8 -->|input 0| F1_O2
F1_O2 -->|writes RCX_pointer| F1_V1
F1_V9 -->|input 0| F1_O3
F1_V5 -->|input 0| F1_O4
F1_V6 -->|input 1| F1_O4
F1_O4 -->|writes u_20:4 / input 0| F1_O5
F1_V10 -->|input 1| F1_O5
F1_O5 -->|writes u_28:4 / input 0| F1_O6
F1_O6 -->|writes register:0x0:8| F1_V4
F1_V11 -->|input 0| F1_O7
F1_GM_ram_40992_4{{"GLOBAL ram [0xa020, 0xa024&#41;"}}
class F1_GM_ram_40992_4 globalMemory;
F1_O1 -->|STORE writes ram:0xa020 &#40;4 bytes&#41;| F1_GM_ram_40992_4
F1_GM_ram_40992_4 -->|LOAD reads ram:0xa020 &#40;4 bytes&#41;| F1_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x1c200 + 0 | STORE | V5, V6, V7 | — | true | exact under CFG |
| O2 | B1 | ram:0x1c201 + 0 | COPY | V8 | V1 | true | exact under CFG |
| O3 | B1 | ram:0x1c202 + 0 | CALL | V9 | — | true | exact under CFG |
| O4 | B2 | ram:0x1c203 + 0 | LOAD | V5, V6 | V2 | true | exact under CFG |
| O5 | B2 | ram:0x1c204 + 0 | INT_ADD | V2, V10 | V3 | true | exact under CFG |
| O6 | B2 | ram:0x1c205 + 0 | COPY | V3 | V4 | true | exact under CFG |
| O7 | B2 | ram:0x1c206 + 0 | RETURN | V11 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | RCX_pointer | O2 | — |  | yes |
| V2 | SSA output | u_20:4 | O4 | — |  | yes |
| V3 | SSA output | u_28:4 | O5 | — |  | yes |
| V4 | SSA output | register:0x0:8 | O6 | — |  | yes |
| V5 | constant | 0x1:8 | — | 0x1 |  | yes |
| V6 | constant | 0xa020:8 | — | 0xa020 |  | yes |
| V7 | constant | 0xa:4 | — | 0xa |  | yes |
| V8 | constant | 0xa000:8 | — | 0xa000 |  | yes |
| V9 | constant | 0x1c100:8 | — | 0x1c100 |  | yes |
| V10 | constant | 0x1:4 | — | 0x1 |  | yes |
| V11 | constant | 0x0:8 | — | 0x0 |  | yes |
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
| unnamed register slice (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RCX_pointer (register offset 0x8, 8 bytes) | proven no | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| out_parameter_alias@ram:115200/g:2/call:115202:0 | 0 | O3 | V9 | 0x1c100 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O1 | STORE | V6 | V7 | 4 | none observed | no |
| M2 | O4 | LOAD | V6 | V2 | 4 | M1 | yes |

## Function out_parameter_disjoint

Entry: ram:0x1c300; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint32_t out_parameter_disjoint(void) { uint32_t p = 10; set_field(q); return p + 1; }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x1c300 | 0 | STORE | — | 0x1:8, 0xa120:8, 0xa:4 |
| ram:0x1c301 | 0 | COPY | RCX_pointer | 0xb000:8 |
| ram:0x1c302 | 0 | CALL | — | 0x1c100:8 |
| ram:0x1c303 | 0 | LOAD | u_20:4 | 0x1:8, 0xa120:8 |
| ram:0x1c304 | 0 | INT_ADD | u_28:4 | u_20:4, 0x1:4 |
| ram:0x1c305 | 0 | COPY | register:0x0:8 | u_28:4 |
| ram:0x1c306 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x1c300 … ram:0x1c302\nops=3"]
F2_B2["B2\nram:0x1c303 … ram:0x1c306\nops=4"]
F2_ENTRY -->|entry e1| F2_B1
F2_B1 -->|e2 unconditional / in-slot 0| F2_B2
class F2_ENTRY entryPoint;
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
F2_V1["V1 SSA output\nRCX_pointer"]
F2_V4["V4 SSA output\nregister:0x0:8"]
F2_V5["V5 constant\n0x1:8\n0x1"]
class F2_V5 constantValue;
F2_V6["V6 constant\n0xa120:8\n0xa120"]
class F2_V6 constantValue;
F2_V7["V7 constant\n0xa:4\n0xa"]
class F2_V7 constantValue;
F2_V8["V8 constant\n0xb000:8\n0xb000"]
class F2_V8 constantValue;
F2_V9["V9 constant\n0x1c100:8\n0x1c100"]
class F2_V9 constantValue;
F2_V10["V10 constant\n0x1:4\n0x1"]
class F2_V10 constantValue;
F2_V11["V11 constant\n0x0:8\n0x0"]
class F2_V11 constantValue;
F2_O1["O1 STORE\nB1"]
class F2_O1 loadStoreOperation;
F2_O2["O2 COPY\nB1"]
F2_O3["O3 CALL\nB1"]
F2_O4["O4 LOAD\nB2"]
class F2_O4 loadStoreOperation;
F2_O5["O5 INT_ADD\nB2"]
F2_O6["O6 COPY\nB2"]
F2_O7["O7 RETURN\nB2"]
F2_V5 -->|input 0| F2_O1
F2_V6 -->|input 1| F2_O1
F2_V7 -->|input 2| F2_O1
F2_V8 -->|input 0| F2_O2
F2_O2 -->|writes RCX_pointer| F2_V1
F2_V9 -->|input 0| F2_O3
F2_V5 -->|input 0| F2_O4
F2_V6 -->|input 1| F2_O4
F2_O4 -->|writes u_20:4 / input 0| F2_O5
F2_V10 -->|input 1| F2_O5
F2_O5 -->|writes u_28:4 / input 0| F2_O6
F2_O6 -->|writes register:0x0:8| F2_V4
F2_V11 -->|input 0| F2_O7
F2_GM_ram_41248_4{{"GLOBAL ram [0xa120, 0xa124&#41;"}}
class F2_GM_ram_41248_4 globalMemory;
F2_O1 -->|STORE writes ram:0xa120 &#40;4 bytes&#41;| F2_GM_ram_41248_4
F2_GM_ram_41248_4 -->|LOAD reads ram:0xa120 &#40;4 bytes&#41;| F2_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x1c300 + 0 | STORE | V5, V6, V7 | — | true | exact under CFG |
| O2 | B1 | ram:0x1c301 + 0 | COPY | V8 | V1 | true | exact under CFG |
| O3 | B1 | ram:0x1c302 + 0 | CALL | V9 | — | true | exact under CFG |
| O4 | B2 | ram:0x1c303 + 0 | LOAD | V5, V6 | V2 | true | exact under CFG |
| O5 | B2 | ram:0x1c304 + 0 | INT_ADD | V2, V10 | V3 | true | exact under CFG |
| O6 | B2 | ram:0x1c305 + 0 | COPY | V3 | V4 | true | exact under CFG |
| O7 | B2 | ram:0x1c306 + 0 | RETURN | V11 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | RCX_pointer | O2 | — |  | yes |
| V2 | SSA output | u_20:4 | O4 | — |  | yes |
| V3 | SSA output | u_28:4 | O5 | — |  | yes |
| V4 | SSA output | register:0x0:8 | O6 | — |  | yes |
| V5 | constant | 0x1:8 | — | 0x1 |  | yes |
| V6 | constant | 0xa120:8 | — | 0xa120 |  | yes |
| V7 | constant | 0xa:4 | — | 0xa |  | yes |
| V8 | constant | 0xb000:8 | — | 0xb000 |  | yes |
| V9 | constant | 0x1c100:8 | — | 0x1c100 |  | yes |
| V10 | constant | 0x1:4 | — | 0x1 |  | yes |
| V11 | constant | 0x0:8 | — | 0x0 |  | yes |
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
| unnamed register slice (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RCX_pointer (register offset 0x8, 8 bytes) | proven no | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| out_parameter_disjoint@ram:115456/g:3/call:115458:0 | 0 | O3 | V9 | 0x1c100 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O1 | STORE | V6 | V7 | 4 | none observed | no |
| M2 | O4 | LOAD | V6 | V2 | 4 | M1 | yes |

## Function out_parameter_unknown_alias

Entry: ram:0x1c400; local graph revision: 4; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint32_t out_parameter_unknown_alias(uint32_t *q) { uint32_t p = 10; set_field(q); return p + 1; }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x1c400 | 0 | STORE | — | 0x1:8, 0xa220:8, 0xa:4 |
| ram:0x1c401 | 0 | CALL | — | 0x1c100:8 |
| ram:0x1c402 | 0 | LOAD | u_20:4 | 0x1:8, 0xa220:8 |
| ram:0x1c403 | 0 | INT_ADD | u_28:4 | u_20:4, 0x1:4 |
| ram:0x1c404 | 0 | COPY | register:0x0:8 | u_28:4 |
| ram:0x1c405 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F3_ENTRY([function entry])
F3_B1["B1\nram:0x1c400 … ram:0x1c401\nops=2"]
F3_B2["B2\nram:0x1c402 … ram:0x1c405\nops=4"]
F3_ENTRY -->|entry e1| F3_B1
F3_B1 -->|e2 unconditional / in-slot 0| F3_B2
class F3_ENTRY entryPoint;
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
F3_V3["V3 SSA output\nregister:0x0:8"]
F3_V4["V4 constant\n0x1:8\n0x1"]
class F3_V4 constantValue;
F3_V5["V5 constant\n0xa220:8\n0xa220"]
class F3_V5 constantValue;
F3_V6["V6 constant\n0xa:4\n0xa"]
class F3_V6 constantValue;
F3_V7["V7 constant\n0x1c100:8\n0x1c100"]
class F3_V7 constantValue;
F3_V8["V8 constant\n0x1:4\n0x1"]
class F3_V8 constantValue;
F3_V9["V9 constant\n0x0:8\n0x0"]
class F3_V9 constantValue;
F3_O1["O1 STORE\nB1"]
class F3_O1 loadStoreOperation;
F3_O2["O2 CALL\nB1"]
F3_O3["O3 LOAD\nB2"]
class F3_O3 loadStoreOperation;
F3_O4["O4 INT_ADD\nB2"]
F3_O5["O5 COPY\nB2"]
F3_O6["O6 RETURN\nB2"]
F3_V4 -->|input 0| F3_O1
F3_V5 -->|input 1| F3_O1
F3_V6 -->|input 2| F3_O1
F3_V7 -->|input 0| F3_O2
F3_V4 -->|input 0| F3_O3
F3_V5 -->|input 1| F3_O3
F3_O3 -->|writes u_20:4 / input 0| F3_O4
F3_V8 -->|input 1| F3_O4
F3_O4 -->|writes u_28:4 / input 0| F3_O5
F3_O5 -->|writes register:0x0:8| F3_V3
F3_V9 -->|input 0| F3_O6
F3_GM_ram_41504_4{{"GLOBAL ram [0xa220, 0xa224&#41;"}}
class F3_GM_ram_41504_4 globalMemory;
F3_O1 -->|STORE writes ram:0xa220 &#40;4 bytes&#41;| F3_GM_ram_41504_4
F3_GM_ram_41504_4 -->|LOAD reads ram:0xa220 &#40;4 bytes&#41;| F3_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x1c400 + 0 | STORE | V4, V5, V6 | — | true | exact under CFG |
| O2 | B1 | ram:0x1c401 + 0 | CALL | V7 | — | true | exact under CFG |
| O3 | B2 | ram:0x1c402 + 0 | LOAD | V4, V5 | V1 | true | exact under CFG |
| O4 | B2 | ram:0x1c403 + 0 | INT_ADD | V1, V8 | V2 | true | exact under CFG |
| O5 | B2 | ram:0x1c404 + 0 | COPY | V2 | V3 | true | exact under CFG |
| O6 | B2 | ram:0x1c405 + 0 | RETURN | V9 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_20:4 | O3 | — |  | yes |
| V2 | SSA output | u_28:4 | O4 | — |  | yes |
| V3 | SSA output | register:0x0:8 | O5 | — |  | yes |
| V4 | constant | 0x1:8 | — | 0x1 |  | yes |
| V5 | constant | 0xa220:8 | — | 0xa220 |  | yes |
| V6 | constant | 0xa:4 | — | 0xa |  | yes |
| V7 | constant | 0x1c100:8 | — | 0x1c100 |  | yes |
| V8 | constant | 0x1:4 | — | 0x1 |  | yes |
| V9 | constant | 0x0:8 | — | 0x0 |  | yes |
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
| unnamed register slice (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| out_parameter_unknown_alias@ram:115712/g:4/call:115713:0 | 0 | O2 | V7 | 0x1c100 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O1 | STORE | V5 | V6 | 4 | none observed | no |
| M2 | O3 | LOAD | V5 | V1 | 4 | M1 | yes |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: out_parameter_alias / V3 SSA output / u_28:4

#### Backward traversal

Completeness: **partial**; reason: `unknown_memory_effect`; traversed states: **9**; nodes: **9**; edges: **8**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V2(["out_parameter_alias / V2 SSA output<br/>u_20:4<br/>def O4"])
F1_V3(("out_parameter_alias / V3 SSA output<br/>u_28:4<br/>def O5<br/>[TRAVERSAL ORIGIN]"))
class F1_V3 traversalOrigin;
F1_V5(["out_parameter_alias / V5 constant<br/>0x1:8<br/>0x1"])
class F1_V5 constantValue;
F1_V6(["out_parameter_alias / V6 constant<br/>0xa020:8<br/>0xa020"])
class F1_V6 constantValue;
F1_V9(["out_parameter_alias / V9 constant<br/>0x1c100:8<br/>0x1c100"])
class F1_V9 constantValue;
F1_V10(["out_parameter_alias / V10 constant<br/>0x1:4<br/>0x1"])
class F1_V10 constantValue;
F1_O3["out_parameter_alias / O3 CALL<br/>ram:0x1c202<br/>inputs 0x1c100:8"]
F1_O4["out_parameter_alias / O4 LOAD<br/>ram:0x1c203<br/>writes u_20:4<br/>inputs 0x1:8, 0xa020:8"]
class F1_O4 loadStoreOperation;
F1_O5["out_parameter_alias / O5 INT_ADD<br/>ram:0x1c204<br/>writes u_28:4<br/>inputs u_20:4, 0x1:4"]
F1_O5 -->|value / def-use / must| F1_V2
F1_O4 -->|value / def-use / must| F1_V5
F1_O4 -->|address / must| F1_V6
F1_O3 -->|value / def-use / must| F1_V9
F1_O5 -->|value / def-use / must| F1_V10
F1_O4 -.->|memory contents / may| F1_O3
F1_V2 -->|value / def-use / must| F1_O4
F1_V3 -->|value / def-use / must| F1_O5
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F1_V3_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unknown_memory_effect<br/>node: out_parameter_alias / V9 constant<br/>0x1c100:8<br/>0x1c100<br/>guard: unknown<br/>certainty: unknown"}}
F1_V9 -.->|incomplete frontier| F1_V3_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V3_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V3(("out_parameter_alias / V3 SSA output<br/>u_28:4<br/>def O5<br/>[TRAVERSAL ORIGIN]"))
class F1_V3 traversalOrigin;
F1_V4(["out_parameter_alias / V4 SSA output<br/>register:0x0:8<br/>def O6"])
F1_O6["out_parameter_alias / O6 COPY<br/>ram:0x1c205<br/>writes register:0x0:8<br/>inputs u_28:4"]
F1_V3 -->|value / def-use / must| F1_O6
F1_O6 -->|value / def-use / must| F1_V4
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 2: out_parameter_disjoint / V3 SSA output / u_28:4

#### Backward traversal

Completeness: **partial**; reason: `unknown_memory_effect`; traversed states: **11**; nodes: **11**; edges: **12**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V2(["out_parameter_disjoint / V2 SSA output<br/>u_20:4<br/>def O4"])
F2_V3(("out_parameter_disjoint / V3 SSA output<br/>u_28:4<br/>def O5<br/>[TRAVERSAL ORIGIN]"))
class F2_V3 traversalOrigin;
F2_V5(["out_parameter_disjoint / V5 constant<br/>0x1:8<br/>0x1"])
class F2_V5 constantValue;
F2_V6(["out_parameter_disjoint / V6 constant<br/>0xa120:8<br/>0xa120"])
class F2_V6 constantValue;
F2_V7(["out_parameter_disjoint / V7 constant<br/>0xa:4<br/>0xa"])
class F2_V7 constantValue;
F2_V9(["out_parameter_disjoint / V9 constant<br/>0x1c100:8<br/>0x1c100"])
class F2_V9 constantValue;
F2_V10(["out_parameter_disjoint / V10 constant<br/>0x1:4<br/>0x1"])
class F2_V10 constantValue;
F2_O1["out_parameter_disjoint / O1 STORE<br/>ram:0x1c300<br/>inputs 0x1:8, 0xa120:8, 0xa:4"]
class F2_O1 loadStoreOperation;
F2_O3["out_parameter_disjoint / O3 CALL<br/>ram:0x1c302<br/>inputs 0x1c100:8"]
F2_O4["out_parameter_disjoint / O4 LOAD<br/>ram:0x1c303<br/>writes u_20:4<br/>inputs 0x1:8, 0xa120:8"]
class F2_O4 loadStoreOperation;
F2_O5["out_parameter_disjoint / O5 INT_ADD<br/>ram:0x1c304<br/>writes u_28:4<br/>inputs u_20:4, 0x1:4"]
F2_O5 -->|value / def-use / must| F2_V2
F2_O1 -->|value / def-use / must| F2_V5
F2_O4 -->|value / def-use / must| F2_V5
F2_O1 -->|address / must| F2_V6
F2_O4 -->|address / must| F2_V6
F2_O1 -->|value / def-use / must| F2_V7
F2_O3 -->|value / def-use / must| F2_V9
F2_O5 -->|value / def-use / must| F2_V10
F2_O4 -.->|memory contents / may| F2_O1
F2_O4 -.->|memory contents / may| F2_O3
F2_V2 -->|value / def-use / must| F2_O4
F2_V3 -->|value / def-use / must| F2_O5
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F2_V3_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unknown_memory_effect<br/>node: out_parameter_disjoint / V7 constant<br/>0xa:4<br/>0xa<br/>guard: unknown<br/>certainty: unknown"}}
F2_V7 -.->|incomplete frontier| F2_V3_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F2_V3_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V3(("out_parameter_disjoint / V3 SSA output<br/>u_28:4<br/>def O5<br/>[TRAVERSAL ORIGIN]"))
class F2_V3 traversalOrigin;
F2_V4(["out_parameter_disjoint / V4 SSA output<br/>register:0x0:8<br/>def O6"])
F2_O6["out_parameter_disjoint / O6 COPY<br/>ram:0x1c305<br/>writes register:0x0:8<br/>inputs u_28:4"]
F2_V3 -->|value / def-use / must| F2_O6
F2_O6 -->|value / def-use / must| F2_V4
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

