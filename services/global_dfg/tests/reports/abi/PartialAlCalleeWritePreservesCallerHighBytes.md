# Global DFG Integration Report: PartialAlCalleeWritePreservesCallerHighBytes

The caller seeds RAX with a recognizable 64-bit value. One callee writes only AL and declares the preserve-unwritten-bits rule; a second callee omits the rule and must remain explicitly uncertain.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["al_call_output_caller<br/>ram:0x1e000"])
CALL_F1(["al_preserving_callee<br/>ram:0x1e100"])
CALL_F2(["al_unmodeled_callee<br/>ram:0x1e200"])
CALL_F0 -->|O2 at ram:0x1e001 / direct| CALL_F1
CALL_F0 -->|O4 at ram:0x1e003 / direct| CALL_F2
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
| al_call_output_caller | none | no | none |
| al_preserving_callee | fixture-al-preserves-high-rax | no | AL -> RAX (preserve other bits) |
| al_unmodeled_callee | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| al_call_output_caller | ram:0x1e000 | 3 | 7 | 10 | 2 | 0 | yes |
| al_preserving_callee | ram:0x1e100 | 1 | 2 | 5 | 0 | 0 | yes |
| al_unmodeled_callee | ram:0x1e200 | 1 | 2 | 3 | 0 | 0 | yes |

## Query observations

- The exact callee result is a preserve-unwritten-bits composition, with the caller's high seven bytes retained.
- The no-rule control carries an Unknown remainder and is never treated as a full-width constant 0xaa.

## Function al_call_output_caller

Entry: ram:0x1e000; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t al_call_output_caller(void) {
    uint64_t value = 0x1122334455667788;
    value = al_preserving_callee();
    value = al_unmodeled_callee();
    return value;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x1e000 | 0 | COPY | RAX | 0x1122334455667788:8 |
| ram:0x1e001 | 0 | CALL | — | 0x1e100:8 |
| ram:0x1e002 | 0 | COPY | u_20:8 | RAX |
| ram:0x1e003 | 0 | CALL | — | 0x1e200:8 |
| ram:0x1e004 | 0 | INT_ADD | u_28:8 | u_20:8, RAX |
| ram:0x1e005 | 0 | COPY | RAX | u_28:8 |
| ram:0x1e006 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x1e000 … ram:0x1e001\nops=2"]
F0_B2["B2\nram:0x1e002 … ram:0x1e003\nops=2"]
F0_B3["B3\nram:0x1e004 … ram:0x1e006\nops=3"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 unconditional / in-slot 0| F0_B2
F0_B2 -->|e3 unconditional / in-slot 0| F0_B3
class F0_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B2 | 0 | unconditional | true | no |
| e3 | B2 | 0 | B3 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V1["V1 call effect\nRAX"]
F0_V2["V2 call effect\nRAX"]
F0_V3["V3 SSA output\nRAX"]
F0_V6["V6 SSA output\nRAX"]
F0_V7["V7 constant\n0x1122334455667788:8\n0x1122334455667788"]
class F0_V7 constantValue;
F0_V8["V8 constant\n0x1e100:8\n0x1e100"]
class F0_V8 constantValue;
F0_V9["V9 constant\n0x1e200:8\n0x1e200"]
class F0_V9 constantValue;
F0_V10["V10 constant\n0x0:8\n0x0"]
class F0_V10 constantValue;
F0_O1["O1 COPY\nB1"]
F0_O2["O2 CALL\nB1"]
F0_O3["O3 COPY\nB2"]
F0_O4["O4 CALL\nB2"]
F0_O5["O5 INT_ADD\nB3"]
F0_O6["O6 COPY\nB3"]
F0_O7["O7 RETURN\nB3"]
F0_V7 -->|input 0| F0_O1
F0_O1 -->|writes RAX| F0_V3
F0_V8 -->|input 0| F0_O2
F0_V1 -->|input 0| F0_O3
F0_V9 -->|input 0| F0_O4
F0_O3 -->|writes u_20:8 / input 0| F0_O5
F0_V2 -->|input 1| F0_O5
F0_O5 -->|writes u_28:8 / input 0| F0_O6
F0_O6 -->|writes RAX| F0_V6
F0_V10 -->|input 0| F0_O7
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x1e000 + 0 | COPY | V7 | V3 | true | exact under CFG |
| O2 | B1 | ram:0x1e001 + 0 | CALL | V8 | — | true | exact under CFG |
| O3 | B2 | ram:0x1e002 + 0 | COPY | V1 | V4 | true | exact under CFG |
| O4 | B2 | ram:0x1e003 + 0 | CALL | V9 | — | true | exact under CFG |
| O5 | B3 | ram:0x1e004 + 0 | INT_ADD | V4, V2 | V5 | true | exact under CFG |
| O6 | B3 | ram:0x1e005 + 0 | COPY | V5 | V6 | true | exact under CFG |
| O7 | B3 | ram:0x1e006 + 0 | RETURN | V10 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O2 | — |  | yes |
| V2 | call effect | RAX | O4 | — |  | yes |
| V3 | SSA output | RAX | O1 | — |  | yes |
| V4 | SSA output | u_20:8 | O3 | — |  | yes |
| V5 | SSA output | u_28:8 | O5 | — |  | yes |
| V6 | SSA output | RAX | O6 | — |  | yes |
| V7 | constant | 0x1122334455667788:8 | — | 0x1122334455667788 |  | yes |
| V8 | constant | 0x1e100:8 | — | 0x1e100 |  | yes |
| V9 | constant | 0x1e200:8 | — | 0x1e200 |  | yes |
| V10 | constant | 0x0:8 | — | 0x0 |  | yes |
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
| al_call_output_caller@ram:122880/g:3/call:122881:0 | 0 | O2 | V8 | 0x1e100 | virtual target/effect relation resolved at query time |
| al_call_output_caller@ram:122880/g:3/call:122883:0 | 0 | O4 | V9 | 0x1e200 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function al_preserving_callee

Entry: ram:0x1e100; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t al_preserving_callee(void) { return (old_rax & ~0xff) | 0xaa; }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x1e100 | 0 | COPY | AL | 0xaa:1 |
| ram:0x1e101 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x1e100 … ram:0x1e101\nops=2"]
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
F1_V2["V2 constant\n0xaa:1\n0xaa"]
class F1_V2 constantValue;
F1_V3["V3 constant\n0x0:8\n0x0"]
class F1_V3 constantValue;
F1_V4["V4 register composition\nRAX"]
F1_V5["V5 local entry\nRAX"]
class F1_V5 entryPoint;
F1_O1["O1 COPY\nB1"]
F1_O2["O2 RETURN\nB1"]
F1_V2 -->|input 0| F1_O1
F1_V3 -->|input 0| F1_O2
F1_V5 -->|preserved prior bits| F1_V4
F1_O1 -->|writes AL / newly written bits| F1_V4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x1e100 + 0 | COPY | V2 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x1e101 + 0 | RETURN | V3 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | AL | O1 | — |  | yes |
| V2 | constant | 0xaa:1 | — | 0xaa |  | yes |
| V3 | constant | 0x0:8 | — | 0x0 |  | yes |
| V4 | register composition | RAX | O1 | — | V5, V1; write AL; preserve other bits | yes |
| V5 | local entry | RAX | — | — |  | yes |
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
| AL (register offset 0x0, 1 byte) | proven no | Single byte-level fact |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function al_unmodeled_callee

Entry: ram:0x1e200; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t al_unmodeled_callee(void) { AL = 0xaa; return unknown; }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x1e200 | 0 | COPY | AL | 0xaa:1 |
| ram:0x1e201 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x1e200 … ram:0x1e201\nops=2"]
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
F2_V1["V1 SSA output\nAL"]
F2_V2["V2 constant\n0xaa:1\n0xaa"]
class F2_V2 constantValue;
F2_V3["V3 constant\n0x0:8\n0x0"]
class F2_V3 constantValue;
F2_O1["O1 COPY\nB1"]
F2_O2["O2 RETURN\nB1"]
F2_V2 -->|input 0| F2_O1
F2_O1 -->|writes AL| F2_V1
F2_V3 -->|input 0| F2_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x1e200 + 0 | COPY | V2 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x1e201 + 0 | RETURN | V3 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | AL | O1 | — |  | yes |
| V2 | constant | 0xaa:1 | — | 0xaa |  | yes |
| V3 | constant | 0x0:8 | — | 0x0 |  | yes |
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
| AL (register offset 0x0, 1 byte) | proven no | Single byte-level fact |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: al_call_output_caller / V4 SSA output / u_20:8

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **12**; nodes: **11**; edges: **10**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["al_call_output_caller / V1 call effect<br/>RAX<br/>def O2"])
F0_V3(["al_call_output_caller / V3 SSA output<br/>RAX<br/>def O1"])
F0_V4(("al_call_output_caller / V4 SSA output<br/>u_20:8<br/>def O3<br/>[TRAVERSAL ORIGIN]"))
class F0_V4 traversalOrigin;
F0_V7(["al_call_output_caller / V7 constant<br/>0x1122334455667788:8<br/>0x1122334455667788"])
class F0_V7 constantValue;
F0_O1["al_call_output_caller / O1 COPY<br/>ram:0x1e000<br/>writes RAX<br/>inputs 0x1122334455667788:8"]
F0_O3["al_call_output_caller / O3 COPY<br/>ram:0x1e002<br/>writes u_20:8<br/>inputs RAX"]
F1_V1(["al_preserving_callee / V1 SSA output<br/>AL<br/>def O1"])
F1_V2(["al_preserving_callee / V2 constant<br/>0xaa:1<br/>0xaa"])
class F1_V2 constantValue;
F1_V4(["al_preserving_callee / V4 register composition<br/>RAX<br/>def O1"])
F1_V5(["al_preserving_callee / V5 local entry<br/>RAX"])
class F1_V5 entryPoint;
F1_O1["al_preserving_callee / O1 COPY<br/>ram:0x1e100<br/>writes AL<br/>inputs 0xaa:1"]
F0_O3 -->|value / def-use / must| F0_V1
F1_V5 -.->|call input / may / target&#40;al_preserving_callee@ram:123136&#41;| F0_V3
F0_O1 -->|value / def-use / must / target&#40;al_preserving_callee@ram:123136&#41;| F0_V7
F0_V3 -->|value / def-use / must / target&#40;al_preserving_callee@ram:123136&#41;| F0_O1
F0_V4 -->|value / def-use / must| F0_O3
F1_V4 -->|value / def-use / must / target&#40;al_preserving_callee@ram:123136&#41; / call chain al_call_output_caller@ram:122880/g:3/call:122881:0| F1_V1
F1_O1 -->|value / def-use / must / target&#40;al_preserving_callee@ram:123136&#41; / call chain al_call_output_caller@ram:122880/g:3/call:122881:0| F1_V2
F0_V1 -.->|call effect / return state / may / target&#40;al_preserving_callee@ram:123136&#41; / call chain al_call_output_caller@ram:122880/g:3/call:122881:0| F1_V4
F1_V4 -->|value / def-use / must / target&#40;al_preserving_callee@ram:123136&#41; / call chain al_call_output_caller@ram:122880/g:3/call:122881:0| F1_V5
F1_V1 -->|value / def-use / must / target&#40;al_preserving_callee@ram:123136&#41; / call chain al_call_output_caller@ram:122880/g:3/call:122881:0| F1_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **5**; nodes: **5**; edges: **4**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V4(("al_call_output_caller / V4 SSA output<br/>u_20:8<br/>def O3<br/>[TRAVERSAL ORIGIN]"))
class F0_V4 traversalOrigin;
F0_V5(["al_call_output_caller / V5 SSA output<br/>u_28:8<br/>def O5"])
F0_V6(["al_call_output_caller / V6 SSA output<br/>RAX<br/>def O6"])
F0_O5["al_call_output_caller / O5 INT_ADD<br/>ram:0x1e004<br/>writes u_28:8<br/>inputs u_20:8, RAX"]
F0_O6["al_call_output_caller / O6 COPY<br/>ram:0x1e005<br/>writes RAX<br/>inputs u_28:8"]
F0_V4 -->|value / def-use / must| F0_O5
F0_V5 -->|value / def-use / must| F0_O6
F0_O5 -->|value / def-use / must| F0_V5
F0_O6 -->|value / def-use / must| F0_V6
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

