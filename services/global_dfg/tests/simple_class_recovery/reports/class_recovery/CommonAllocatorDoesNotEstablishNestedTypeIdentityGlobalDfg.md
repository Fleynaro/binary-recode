# Global DFG Integration Report: CommonAllocatorDoesNotEstablishNestedTypeIdentityGlobalDfg

Two unrelated parent families call one raw allocator with size requests 0x30 and 0x40, store its result at +0x10, then read conflicting child widths at +0x20 and a compatible field at +0x30.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["opaque_raw_allocator<br/>ram:0x23000"])
CALL_F1(["small_allocation_parent<br/>ram:0x23100"])
CALL_F2(["large_allocation_parent<br/>ram:0x23200"])
CALL_F1 -->|O3 at ram:0x23102 / direct| CALL_F0
CALL_F2 -->|O3 at ram:0x23202 / direct| CALL_F0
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
| opaque_raw_allocator | none | no | none |
| small_allocation_parent | none | no | none |
| large_allocation_parent | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| opaque_raw_allocator | ram:0x23000 | 1 | 3 | 5 | 0 | 0 | yes |
| small_allocation_parent | ram:0x23100 | 2 | 13 | 18 | 1 | 4 | yes |
| large_allocation_parent | ram:0x23200 | 2 | 13 | 19 | 1 | 4 | yes |

## Query observations

- Both parents reference one allocator target, but the resulting nested field widths remain incompatible.
- The recovered target identities stay separate unless machine evidence proves a shared object constructor.

## Function opaque_raw_allocator

Entry: ram:0x23000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void *opaque_raw_allocator(size_t byte_count) { return unknown_allocator_result; }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x23000 | 0 | COPY | u_70:8 | register:0x8:8 |
| ram:0x23001 | 0 | COPY | RAX | u_68:8 |
| ram:0x23002 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x23000 … ram:0x23002\nops=3"]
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
F0_V1["V1 SSA output\nu_70:8"]
F0_V2["V2 SSA output\nRAX"]
F0_V3["V3 local entry\nregister:0x8:8"]
class F0_V3 entryPoint;
F0_V4["V4 unknown\nu_68:8"]
F0_V5["V5 constant\n0x0:8\n0x0"]
class F0_V5 constantValue;
F0_O1["O1 COPY\nB1"]
F0_O2["O2 COPY\nB1"]
F0_O3["O3 RETURN\nB1"]
F0_V3 -->|input 0| F0_O1
F0_O1 -->|writes u_70:8| F0_V1
F0_V4 -->|input 0| F0_O2
F0_O2 -->|writes RAX| F0_V2
F0_V5 -->|input 0| F0_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x23000 + 0 | COPY | V3 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x23001 + 0 | COPY | V4 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x23002 + 0 | RETURN | V5 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_70:8 | O1 | — |  | yes |
| V2 | SSA output | RAX | O2 | — |  | yes |
| V3 | local entry | register:0x8:8 | — | — |  | yes |
| V4 | unknown | u_68:8 | — | — |  | yes |
| V5 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| unnamed register slice (register offset 0x8, 8 bytes) | O1 COPY input[0] | V3 | unnamed register slice (register offset 0x8, 8 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| unnamed register slice (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function small_allocation_parent

Entry: ram:0x23100; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint32_t small_parent(void *self) {
    void *saved_self = self;
    saved_self->child = opaque_raw_allocator(0x30);
    uint32_t observed_other = *(uint32_t *)((uint8_t *)saved_self->child + 0x30);
    return saved_self->child->small_value_0x20;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x23100 | 0 | COPY | u_23180:8 | RCX_parent |
| ram:0x23101 | 0 | COPY | RCX_parent | 0x30:8 |
| ram:0x23102 | 0 | CALL | — | 0x23000:8 |
| ram:0x23103 | 0 | COPY | u_20:8 | RAX |
| ram:0x23104 | 0 | INT_ADD | u_28:8 | u_23180:8, 0x10:8 |
| ram:0x23105 | 0 | STORE | — | 0x1:8, u_28:8, u_20:8 |
| ram:0x23106 | 0 | LOAD | u_30:8 | 0x1:8, u_28:8 |
| ram:0x23107 | 0 | INT_ADD | u_38:8 | u_30:8, 0x20:8 |
| ram:0x23108 | 0 | LOAD | u_40:4 | 0x1:8, u_38:8 |
| ram:0x23109 | 0 | INT_ADD | u_48:8 | u_30:8, 0x30:8 |
| ram:0x2310a | 0 | LOAD | u_50:4 | 0x1:8, u_48:8 |
| ram:0x2310b | 0 | INT_ZEXT | RAX | u_40:4 |
| ram:0x2310c | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x23100 … ram:0x23102\nops=3"]
F1_B2["B2\nram:0x23103 … ram:0x2310c\nops=10"]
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
F1_V1["V1 call effect\nRAX"]
F1_V3["V3 SSA output\nRCX_parent"]
F1_V10["V10 SSA output\nu_50:4"]
F1_V11["V11 SSA output\nRAX"]
F1_V12["V12 local entry\nRCX_parent"]
class F1_V12 entryPoint;
F1_V13["V13 constant\n0x30:8\n0x30"]
class F1_V13 constantValue;
F1_V14["V14 constant\n0x23000:8\n0x23000"]
class F1_V14 constantValue;
F1_V15["V15 constant\n0x10:8\n0x10"]
class F1_V15 constantValue;
F1_V16["V16 constant\n0x1:8\n0x1"]
class F1_V16 constantValue;
F1_V17["V17 constant\n0x20:8\n0x20"]
class F1_V17 constantValue;
F1_V18["V18 constant\n0x0:8\n0x0"]
class F1_V18 constantValue;
F1_O1["O1 COPY\nB1"]
F1_O2["O2 COPY\nB1"]
F1_O3["O3 CALL\nB1"]
F1_O4["O4 COPY\nB2"]
F1_O5["O5 INT_ADD\nB2"]
F1_O6["O6 STORE\nB2"]
class F1_O6 loadStoreOperation;
F1_O7["O7 LOAD\nB2"]
class F1_O7 loadStoreOperation;
F1_O8["O8 INT_ADD\nB2"]
F1_O9["O9 LOAD\nB2"]
class F1_O9 loadStoreOperation;
F1_O10["O10 INT_ADD\nB2"]
F1_O11["O11 LOAD\nB2"]
class F1_O11 loadStoreOperation;
F1_O12["O12 INT_ZEXT\nB2"]
F1_O13["O13 RETURN\nB2"]
F1_V12 -->|input 0| F1_O1
F1_V13 -->|input 0| F1_O2
F1_O2 -->|writes RCX_parent| F1_V3
F1_V14 -->|input 0| F1_O3
F1_V1 -->|input 0| F1_O4
F1_O1 -->|writes u_23180:8 / input 0| F1_O5
F1_V15 -->|input 1| F1_O5
F1_V16 -->|input 0| F1_O6
F1_O5 -->|writes u_28:8 / input 1| F1_O6
F1_O4 -->|writes u_20:8 / input 2| F1_O6
F1_V16 -->|input 0| F1_O7
F1_O5 -->|writes u_28:8 / input 1| F1_O7
F1_O7 -->|writes u_30:8 / input 0| F1_O8
F1_V17 -->|input 1| F1_O8
F1_V16 -->|input 0| F1_O9
F1_O8 -->|writes u_38:8 / input 1| F1_O9
F1_O7 -->|writes u_30:8 / input 0| F1_O10
F1_V13 -->|input 1| F1_O10
F1_V16 -->|input 0| F1_O11
F1_O10 -->|writes u_48:8 / input 1| F1_O11
F1_O11 -->|writes u_50:4| F1_V10
F1_O9 -->|writes u_40:4 / input 0| F1_O12
F1_O12 -->|writes RAX| F1_V11
F1_V18 -->|input 0| F1_O13
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x23100 + 0 | COPY | V12 | V2 | true | exact under CFG |
| O2 | B1 | ram:0x23101 + 0 | COPY | V13 | V3 | true | exact under CFG |
| O3 | B1 | ram:0x23102 + 0 | CALL | V14 | — | true | exact under CFG |
| O4 | B2 | ram:0x23103 + 0 | COPY | V1 | V4 | true | exact under CFG |
| O5 | B2 | ram:0x23104 + 0 | INT_ADD | V2, V15 | V5 | true | exact under CFG |
| O6 | B2 | ram:0x23105 + 0 | STORE | V16, V5, V4 | — | true | exact under CFG |
| O7 | B2 | ram:0x23106 + 0 | LOAD | V16, V5 | V6 | true | exact under CFG |
| O8 | B2 | ram:0x23107 + 0 | INT_ADD | V6, V17 | V7 | true | exact under CFG |
| O9 | B2 | ram:0x23108 + 0 | LOAD | V16, V7 | V8 | true | exact under CFG |
| O10 | B2 | ram:0x23109 + 0 | INT_ADD | V6, V13 | V9 | true | exact under CFG |
| O11 | B2 | ram:0x2310a + 0 | LOAD | V16, V9 | V10 | true | exact under CFG |
| O12 | B2 | ram:0x2310b + 0 | INT_ZEXT | V8 | V11 | true | exact under CFG |
| O13 | B2 | ram:0x2310c + 0 | RETURN | V18 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O3 | — |  | yes |
| V2 | SSA output | u_23180:8 | O1 | — |  | yes |
| V3 | SSA output | RCX_parent | O2 | — |  | yes |
| V4 | SSA output | u_20:8 | O4 | — |  | yes |
| V5 | SSA output | u_28:8 | O5 | — |  | yes |
| V6 | SSA output | u_30:8 | O7 | — |  | yes |
| V7 | SSA output | u_38:8 | O8 | — |  | yes |
| V8 | SSA output | u_40:4 | O9 | — |  | yes |
| V9 | SSA output | u_48:8 | O10 | — |  | yes |
| V10 | SSA output | u_50:4 | O11 | — |  | yes |
| V11 | SSA output | RAX | O12 | — |  | yes |
| V12 | local entry | RCX_parent | — | — |  | yes |
| V13 | constant | 0x30:8 | — | 0x30 |  | yes |
| V14 | constant | 0x23000:8 | — | 0x23000 |  | yes |
| V15 | constant | 0x10:8 | — | 0x10 |  | yes |
| V16 | constant | 0x1:8 | — | 0x1 |  | yes |
| V17 | constant | 0x20:8 | — | 0x20 |  | yes |
| V18 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX_parent (register offset 0x8, 8 bytes) | O1 COPY input[0] | V12 | RCX_parent (register offset 0x8, 8 bytes) |
| RCX_parent (register offset 0x8, 8 bytes) | O5 INT_ADD input[0] | V2 | u_23180:8 |
| RCX_parent (register offset 0x8, 8 bytes) | O6 STORE input[1] | V5 | u_28:8 |
| RCX_parent (register offset 0x8, 8 bytes) | O7 LOAD input[1] | V5 | u_28:8 |
| RCX_parent (register offset 0x8, 8 bytes) | O8 INT_ADD input[0] | V6 | u_30:8 |
| RCX_parent (register offset 0x8, 8 bytes) | O9 LOAD input[1] | V7 | u_38:8 |
| RCX_parent (register offset 0x8, 8 bytes) | O10 INT_ADD input[0] | V6 | u_30:8 |
| RCX_parent (register offset 0x8, 8 bytes) | O11 LOAD input[1] | V9 | u_48:8 |
| RCX_parent (register offset 0x8, 8 bytes) | O12 INT_ZEXT input[0] | V8 | u_40:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | unknown | Exact range and 8 byte facts agree |
| RCX_parent (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| small_allocation_parent@ram:143616/g:2/call:143618:0 | 0 | O3 | V14 | 0x23000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O6 | STORE | V5 | V4 | 8 | none observed | yes |
| M2 | O7 | LOAD | V5 | V6 | 8 | M1 | yes |
| M3 | O9 | LOAD | V7 | V8 | 4 | M2 | yes |
| M4 | O11 | LOAD | V9 | V10 | 4 | M3 | yes |

## Function large_allocation_parent

Entry: ram:0x23200; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t large_parent(void *self) {
    void *saved_self = self;
    saved_self->child = opaque_raw_allocator(0x40);
    uint32_t observed_other = *(uint32_t *)((uint8_t *)saved_self->child + 0x30);
    return saved_self->child->wide_value_0x20;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x23200 | 0 | COPY | u_23280:8 | RCX_parent |
| ram:0x23201 | 0 | COPY | RCX_parent | 0x40:8 |
| ram:0x23202 | 0 | CALL | — | 0x23000:8 |
| ram:0x23203 | 0 | COPY | u_20:8 | RAX |
| ram:0x23204 | 0 | INT_ADD | u_28:8 | u_23280:8, 0x10:8 |
| ram:0x23205 | 0 | STORE | — | 0x1:8, u_28:8, u_20:8 |
| ram:0x23206 | 0 | LOAD | u_30:8 | 0x1:8, u_28:8 |
| ram:0x23207 | 0 | INT_ADD | u_58:8 | u_30:8, 0x20:8 |
| ram:0x23208 | 0 | LOAD | u_60:8 | 0x1:8, u_58:8 |
| ram:0x23209 | 0 | INT_ADD | u_48:8 | u_30:8, 0x30:8 |
| ram:0x2320a | 0 | LOAD | u_50:4 | 0x1:8, u_48:8 |
| ram:0x2320b | 0 | COPY | RAX | u_60:8 |
| ram:0x2320c | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x23200 … ram:0x23202\nops=3"]
F2_B2["B2\nram:0x23203 … ram:0x2320c\nops=10"]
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
F2_V1["V1 call effect\nRAX"]
F2_V3["V3 SSA output\nRCX_parent"]
F2_V10["V10 SSA output\nu_50:4"]
F2_V11["V11 SSA output\nRAX"]
F2_V12["V12 local entry\nRCX_parent"]
class F2_V12 entryPoint;
F2_V13["V13 constant\n0x40:8\n0x40"]
class F2_V13 constantValue;
F2_V14["V14 constant\n0x23000:8\n0x23000"]
class F2_V14 constantValue;
F2_V15["V15 constant\n0x10:8\n0x10"]
class F2_V15 constantValue;
F2_V16["V16 constant\n0x1:8\n0x1"]
class F2_V16 constantValue;
F2_V17["V17 constant\n0x20:8\n0x20"]
class F2_V17 constantValue;
F2_V18["V18 constant\n0x30:8\n0x30"]
class F2_V18 constantValue;
F2_V19["V19 constant\n0x0:8\n0x0"]
class F2_V19 constantValue;
F2_O1["O1 COPY\nB1"]
F2_O2["O2 COPY\nB1"]
F2_O3["O3 CALL\nB1"]
F2_O4["O4 COPY\nB2"]
F2_O5["O5 INT_ADD\nB2"]
F2_O6["O6 STORE\nB2"]
class F2_O6 loadStoreOperation;
F2_O7["O7 LOAD\nB2"]
class F2_O7 loadStoreOperation;
F2_O8["O8 INT_ADD\nB2"]
F2_O9["O9 LOAD\nB2"]
class F2_O9 loadStoreOperation;
F2_O10["O10 INT_ADD\nB2"]
F2_O11["O11 LOAD\nB2"]
class F2_O11 loadStoreOperation;
F2_O12["O12 COPY\nB2"]
F2_O13["O13 RETURN\nB2"]
F2_V12 -->|input 0| F2_O1
F2_V13 -->|input 0| F2_O2
F2_O2 -->|writes RCX_parent| F2_V3
F2_V14 -->|input 0| F2_O3
F2_V1 -->|input 0| F2_O4
F2_O1 -->|writes u_23280:8 / input 0| F2_O5
F2_V15 -->|input 1| F2_O5
F2_V16 -->|input 0| F2_O6
F2_O5 -->|writes u_28:8 / input 1| F2_O6
F2_O4 -->|writes u_20:8 / input 2| F2_O6
F2_V16 -->|input 0| F2_O7
F2_O5 -->|writes u_28:8 / input 1| F2_O7
F2_O7 -->|writes u_30:8 / input 0| F2_O8
F2_V17 -->|input 1| F2_O8
F2_V16 -->|input 0| F2_O9
F2_O8 -->|writes u_58:8 / input 1| F2_O9
F2_O7 -->|writes u_30:8 / input 0| F2_O10
F2_V18 -->|input 1| F2_O10
F2_V16 -->|input 0| F2_O11
F2_O10 -->|writes u_48:8 / input 1| F2_O11
F2_O11 -->|writes u_50:4| F2_V10
F2_O9 -->|writes u_60:8 / input 0| F2_O12
F2_O12 -->|writes RAX| F2_V11
F2_V19 -->|input 0| F2_O13
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x23200 + 0 | COPY | V12 | V2 | true | exact under CFG |
| O2 | B1 | ram:0x23201 + 0 | COPY | V13 | V3 | true | exact under CFG |
| O3 | B1 | ram:0x23202 + 0 | CALL | V14 | — | true | exact under CFG |
| O4 | B2 | ram:0x23203 + 0 | COPY | V1 | V4 | true | exact under CFG |
| O5 | B2 | ram:0x23204 + 0 | INT_ADD | V2, V15 | V5 | true | exact under CFG |
| O6 | B2 | ram:0x23205 + 0 | STORE | V16, V5, V4 | — | true | exact under CFG |
| O7 | B2 | ram:0x23206 + 0 | LOAD | V16, V5 | V6 | true | exact under CFG |
| O8 | B2 | ram:0x23207 + 0 | INT_ADD | V6, V17 | V7 | true | exact under CFG |
| O9 | B2 | ram:0x23208 + 0 | LOAD | V16, V7 | V8 | true | exact under CFG |
| O10 | B2 | ram:0x23209 + 0 | INT_ADD | V6, V18 | V9 | true | exact under CFG |
| O11 | B2 | ram:0x2320a + 0 | LOAD | V16, V9 | V10 | true | exact under CFG |
| O12 | B2 | ram:0x2320b + 0 | COPY | V8 | V11 | true | exact under CFG |
| O13 | B2 | ram:0x2320c + 0 | RETURN | V19 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O3 | — |  | yes |
| V2 | SSA output | u_23280:8 | O1 | — |  | yes |
| V3 | SSA output | RCX_parent | O2 | — |  | yes |
| V4 | SSA output | u_20:8 | O4 | — |  | yes |
| V5 | SSA output | u_28:8 | O5 | — |  | yes |
| V6 | SSA output | u_30:8 | O7 | — |  | yes |
| V7 | SSA output | u_58:8 | O8 | — |  | yes |
| V8 | SSA output | u_60:8 | O9 | — |  | yes |
| V9 | SSA output | u_48:8 | O10 | — |  | yes |
| V10 | SSA output | u_50:4 | O11 | — |  | yes |
| V11 | SSA output | RAX | O12 | — |  | yes |
| V12 | local entry | RCX_parent | — | — |  | yes |
| V13 | constant | 0x40:8 | — | 0x40 |  | yes |
| V14 | constant | 0x23000:8 | — | 0x23000 |  | yes |
| V15 | constant | 0x10:8 | — | 0x10 |  | yes |
| V16 | constant | 0x1:8 | — | 0x1 |  | yes |
| V17 | constant | 0x20:8 | — | 0x20 |  | yes |
| V18 | constant | 0x30:8 | — | 0x30 |  | yes |
| V19 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX_parent (register offset 0x8, 8 bytes) | O1 COPY input[0] | V12 | RCX_parent (register offset 0x8, 8 bytes) |
| RCX_parent (register offset 0x8, 8 bytes) | O5 INT_ADD input[0] | V2 | u_23280:8 |
| RCX_parent (register offset 0x8, 8 bytes) | O6 STORE input[1] | V5 | u_28:8 |
| RCX_parent (register offset 0x8, 8 bytes) | O7 LOAD input[1] | V5 | u_28:8 |
| RCX_parent (register offset 0x8, 8 bytes) | O8 INT_ADD input[0] | V6 | u_30:8 |
| RCX_parent (register offset 0x8, 8 bytes) | O9 LOAD input[1] | V7 | u_58:8 |
| RCX_parent (register offset 0x8, 8 bytes) | O10 INT_ADD input[0] | V6 | u_30:8 |
| RCX_parent (register offset 0x8, 8 bytes) | O11 LOAD input[1] | V9 | u_48:8 |
| RCX_parent (register offset 0x8, 8 bytes) | O12 COPY input[0] | V8 | u_60:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | unknown | Exact range and 8 byte facts agree |
| RCX_parent (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| large_allocation_parent@ram:143872/g:3/call:143874:0 | 0 | O3 | V14 | 0x23000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O6 | STORE | V5 | V4 | 8 | none observed | yes |
| M2 | O7 | LOAD | V5 | V6 | 8 | M1 | yes |
| M3 | O9 | LOAD | V7 | V8 | 8 | M2 | yes |
| M4 | O11 | LOAD | V9 | V10 | 4 | M3 | yes |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: small_allocation_parent / V8 SSA output / u_40:4

#### Backward traversal

Completeness: **partial**; reason: `unknown_memory_effect`; traversed states: **22**; nodes: **21**; edges: **24**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V2(["opaque_raw_allocator / V2 SSA output<br/>RAX<br/>def O2"])
F0_V4(["opaque_raw_allocator / V4 unknown<br/>u_68:8"])
F0_O2["opaque_raw_allocator / O2 COPY<br/>ram:0x23001<br/>writes RAX<br/>inputs u_68:8"]
F1_V1(["small_allocation_parent / V1 call effect<br/>RAX<br/>def O3"])
F1_V2(["small_allocation_parent / V2 SSA output<br/>u_23180:8<br/>def O1"])
F1_V4(["small_allocation_parent / V4 SSA output<br/>u_20:8<br/>def O4"])
F1_V5(["small_allocation_parent / V5 SSA output<br/>u_28:8<br/>def O5"])
F1_V6(["small_allocation_parent / V6 SSA output<br/>u_30:8<br/>def O7"])
F1_V7(["small_allocation_parent / V7 SSA output<br/>u_38:8<br/>def O8"])
F1_V8(("small_allocation_parent / V8 SSA output<br/>u_40:4<br/>def O9<br/>[TRAVERSAL ORIGIN]"))
class F1_V8 traversalOrigin;
F1_V12(["small_allocation_parent / V12 local entry<br/>RCX_parent"])
class F1_V12 entryPoint;
F1_V15(["small_allocation_parent / V15 constant<br/>0x10:8<br/>0x10"])
class F1_V15 constantValue;
F1_V16(["small_allocation_parent / V16 constant<br/>0x1:8<br/>0x1"])
class F1_V16 constantValue;
F1_V17(["small_allocation_parent / V17 constant<br/>0x20:8<br/>0x20"])
class F1_V17 constantValue;
F1_O1["small_allocation_parent / O1 COPY<br/>ram:0x23100<br/>writes u_23180:8<br/>inputs RCX_parent"]
F1_O4["small_allocation_parent / O4 COPY<br/>ram:0x23103<br/>writes u_20:8<br/>inputs RAX"]
F1_O5["small_allocation_parent / O5 INT_ADD<br/>ram:0x23104<br/>writes u_28:8<br/>inputs u_23180:8, 0x10:8"]
F1_O6["small_allocation_parent / O6 STORE<br/>ram:0x23105<br/>inputs 0x1:8, u_28:8, u_20:8"]
class F1_O6 loadStoreOperation;
F1_O7["small_allocation_parent / O7 LOAD<br/>ram:0x23106<br/>writes u_30:8<br/>inputs 0x1:8, u_28:8"]
class F1_O7 loadStoreOperation;
F1_O8["small_allocation_parent / O8 INT_ADD<br/>ram:0x23107<br/>writes u_38:8<br/>inputs u_30:8, 0x20:8"]
F1_O9["small_allocation_parent / O9 LOAD<br/>ram:0x23108<br/>writes u_40:4<br/>inputs 0x1:8, u_38:8"]
class F1_O9 loadStoreOperation;
F1_V1 -.->|call effect / return state / may / target&#40;opaque_raw_allocator@ram:143360&#41; / call chain small_allocation_parent@ram:143616/g:2/call:143618:0| F0_V2
F0_O2 -->|value / def-use / must / target&#40;opaque_raw_allocator@ram:143360&#41; / call chain small_allocation_parent@ram:143616/g:2/call:143618:0| F0_V4
F0_V2 -->|value / def-use / must / target&#40;opaque_raw_allocator@ram:143360&#41; / call chain small_allocation_parent@ram:143616/g:2/call:143618:0| F0_O2
F1_O4 -->|value / def-use / must| F1_V1
F1_O5 -->|value / def-use / must| F1_V2
F1_O6 -->|value / def-use / must| F1_V4
F1_O6 -->|address / must| F1_V5
F1_O7 -->|address / must| F1_V5
F1_O8 -->|value / def-use / must| F1_V6
F1_O9 -->|address / must| F1_V7
F1_O1 -->|value / def-use / must| F1_V12
F1_O5 -->|value / def-use / must| F1_V15
F1_O6 -->|value / def-use / must| F1_V16
F1_O7 -->|value / def-use / must| F1_V16
F1_O9 -->|value / def-use / must| F1_V16
F1_O8 -->|value / def-use / must| F1_V17
F1_V2 -->|value / def-use / must| F1_O1
F1_V4 -->|value / def-use / must| F1_O4
F1_V5 -->|value / def-use / must| F1_O5
F1_O7 -.->|memory contents / may| F1_O6
F1_V6 -->|value / def-use / must| F1_O7
F1_O9 -.->|memory contents / unknown| F1_O7
F1_V7 -->|value / def-use / must| F1_O8
F1_V8 -->|value / def-use / must| F1_O9
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F1_V8_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unknown_memory_effect<br/>node: opaque_raw_allocator / V4 unknown<br/>u_68:8<br/>guard: unknown<br/>certainty: unknown"}}
F0_V4 -.->|incomplete frontier| F1_V8_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V8_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V8(("small_allocation_parent / V8 SSA output<br/>u_40:4<br/>def O9<br/>[TRAVERSAL ORIGIN]"))
class F1_V8 traversalOrigin;
F1_V11(["small_allocation_parent / V11 SSA output<br/>RAX<br/>def O12"])
F1_O12["small_allocation_parent / O12 INT_ZEXT<br/>ram:0x2310b<br/>writes RAX<br/>inputs u_40:4"]
F1_V8 -->|value / def-use / must| F1_O12
F1_O12 -->|value / def-use / must| F1_V11
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 2: large_allocation_parent / V8 SSA output / u_60:8

#### Backward traversal

Completeness: **partial**; reason: `unknown_memory_effect`; traversed states: **22**; nodes: **21**; edges: **24**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V1(["large_allocation_parent / V1 call effect<br/>RAX<br/>def O3"])
F2_V2(["large_allocation_parent / V2 SSA output<br/>u_23280:8<br/>def O1"])
F2_V4(["large_allocation_parent / V4 SSA output<br/>u_20:8<br/>def O4"])
F2_V5(["large_allocation_parent / V5 SSA output<br/>u_28:8<br/>def O5"])
F2_V6(["large_allocation_parent / V6 SSA output<br/>u_30:8<br/>def O7"])
F2_V7(["large_allocation_parent / V7 SSA output<br/>u_58:8<br/>def O8"])
F2_V8(("large_allocation_parent / V8 SSA output<br/>u_60:8<br/>def O9<br/>[TRAVERSAL ORIGIN]"))
class F2_V8 traversalOrigin;
F2_V12(["large_allocation_parent / V12 local entry<br/>RCX_parent"])
class F2_V12 entryPoint;
F2_V15(["large_allocation_parent / V15 constant<br/>0x10:8<br/>0x10"])
class F2_V15 constantValue;
F2_V16(["large_allocation_parent / V16 constant<br/>0x1:8<br/>0x1"])
class F2_V16 constantValue;
F2_V17(["large_allocation_parent / V17 constant<br/>0x20:8<br/>0x20"])
class F2_V17 constantValue;
F2_O1["large_allocation_parent / O1 COPY<br/>ram:0x23200<br/>writes u_23280:8<br/>inputs RCX_parent"]
F2_O4["large_allocation_parent / O4 COPY<br/>ram:0x23203<br/>writes u_20:8<br/>inputs RAX"]
F2_O5["large_allocation_parent / O5 INT_ADD<br/>ram:0x23204<br/>writes u_28:8<br/>inputs u_23280:8, 0x10:8"]
F2_O6["large_allocation_parent / O6 STORE<br/>ram:0x23205<br/>inputs 0x1:8, u_28:8, u_20:8"]
class F2_O6 loadStoreOperation;
F2_O7["large_allocation_parent / O7 LOAD<br/>ram:0x23206<br/>writes u_30:8<br/>inputs 0x1:8, u_28:8"]
class F2_O7 loadStoreOperation;
F2_O8["large_allocation_parent / O8 INT_ADD<br/>ram:0x23207<br/>writes u_58:8<br/>inputs u_30:8, 0x20:8"]
F2_O9["large_allocation_parent / O9 LOAD<br/>ram:0x23208<br/>writes u_60:8<br/>inputs 0x1:8, u_58:8"]
class F2_O9 loadStoreOperation;
F0_V2(["opaque_raw_allocator / V2 SSA output<br/>RAX<br/>def O2"])
F0_V4(["opaque_raw_allocator / V4 unknown<br/>u_68:8"])
F0_O2["opaque_raw_allocator / O2 COPY<br/>ram:0x23001<br/>writes RAX<br/>inputs u_68:8"]
F2_O4 -->|value / def-use / must| F2_V1
F2_O5 -->|value / def-use / must| F2_V2
F2_O6 -->|value / def-use / must| F2_V4
F2_O6 -->|address / must| F2_V5
F2_O7 -->|address / must| F2_V5
F2_O8 -->|value / def-use / must| F2_V6
F2_O9 -->|address / must| F2_V7
F2_O1 -->|value / def-use / must| F2_V12
F2_O5 -->|value / def-use / must| F2_V15
F2_O6 -->|value / def-use / must| F2_V16
F2_O7 -->|value / def-use / must| F2_V16
F2_O9 -->|value / def-use / must| F2_V16
F2_O8 -->|value / def-use / must| F2_V17
F2_V2 -->|value / def-use / must| F2_O1
F2_V4 -->|value / def-use / must| F2_O4
F2_V5 -->|value / def-use / must| F2_O5
F2_O7 -.->|memory contents / may| F2_O6
F2_V6 -->|value / def-use / must| F2_O7
F2_O9 -.->|memory contents / unknown| F2_O7
F2_V7 -->|value / def-use / must| F2_O8
F2_V8 -->|value / def-use / must| F2_O9
F2_V1 -.->|call effect / return state / may / target&#40;opaque_raw_allocator@ram:143360&#41; / call chain large_allocation_parent@ram:143872/g:3/call:143874:0| F0_V2
F0_O2 -->|value / def-use / must / target&#40;opaque_raw_allocator@ram:143360&#41; / call chain large_allocation_parent@ram:143872/g:3/call:143874:0| F0_V4
F0_V2 -->|value / def-use / must / target&#40;opaque_raw_allocator@ram:143360&#41; / call chain large_allocation_parent@ram:143872/g:3/call:143874:0| F0_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F2_V8_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unknown_memory_effect<br/>node: opaque_raw_allocator / V4 unknown<br/>u_68:8<br/>guard: unknown<br/>certainty: unknown"}}
F0_V4 -.->|incomplete frontier| F2_V8_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F2_V8_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V8(("large_allocation_parent / V8 SSA output<br/>u_60:8<br/>def O9<br/>[TRAVERSAL ORIGIN]"))
class F2_V8 traversalOrigin;
F2_V11(["large_allocation_parent / V11 SSA output<br/>RAX<br/>def O12"])
F2_O12["large_allocation_parent / O12 COPY<br/>ram:0x2320b<br/>writes RAX<br/>inputs u_60:8"]
F2_V8 -->|value / def-use / must| F2_O12
F2_O12 -->|value / def-use / must| F2_V11
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

