# Global DFG Integration Report: RecursiveSymbolicFieldSummaryRequiresStablePointerArgument

Two self-recursive helpers write a four-byte field through an object pointer. The first uses a fixture ABI with its object in callee-preserved RDI, so the exact entry pointer remains valid across recursion and Global DFG derives a grounded pointer-relative write alternative while retaining the unbounded frontier. The second rewrites RDI from RDX before its recursive call; its same-register field spelling must not qualify for that summary.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["recursive_symbolic_field_stable_pointer<br/>ram:0x13b00"])
CALL_F1(["recursive_symbolic_field_changed_pointer<br/>ram:0x13b80"])
CALL_F0 -->|O3 at ram:0x13b02 / direct| CALL_F0
CALL_F1 -->|O4 at ram:0x13b83 / direct| CALL_F1
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
```

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| recursive_symbolic_field_stable_pointer | none | no | none |
| recursive_symbolic_field_changed_pointer | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| recursive_symbolic_field_stable_pointer | function override | `test-x64-rdi-preserved-object.v1` | #0 integer/pointer: stable object pointer (register offset 0x38, 8 bytes)<br/>#0 scalar float: unnamed register slice (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: unnamed register slice (register offset 0x10, 8 bytes)<br/>#1 scalar float: unnamed register slice (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: unnamed register slice (register offset 0x40, 8 bytes)<br/>#2 scalar float: unnamed register slice (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: unnamed register slice (register offset 0x48, 8 bytes)<br/>#3 scalar float: unnamed register slice (register offset 0x118, 8 bytes) | integer/pointer: unnamed register slice (register offset 0x0, 8 bytes)<br/>scalar float: unnamed register slice (register offset 0x100, 8 bytes)<br/>vector: unnamed register slice (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | unnamed register slice (register offset 0x18, 8 bytes), unnamed register slice (register offset 0x20, 8 bytes), unnamed register slice (register offset 0x28, 8 bytes), unnamed register slice (register offset 0x30, 8 bytes), stable object pointer (register offset 0x38, 8 bytes), unnamed register slice (register offset 0x60, 8 bytes), unnamed register slice (register offset 0x68, 8 bytes), unnamed register slice (register offset 0x70, 8 bytes), unnamed register slice (register offset 0x78, 8 bytes), unnamed register slice (register offset 0x130, 16 bytes), unnamed register slice (register offset 0x138, 16 bytes), unnamed register slice (register offset 0x140, 16 bytes), unnamed register slice (register offset 0x148, 16 bytes), unnamed register slice (register offset 0x150, 16 bytes), unnamed register slice (register offset 0x158, 16 bytes), unnamed register slice (register offset 0x160, 16 bytes), unnamed register slice (register offset 0x168, 16 bytes), unnamed register slice (register offset 0x170, 16 bytes), unnamed register slice (register offset 0x178, 16 bytes) |
| recursive_symbolic_field_changed_pointer | function override | `test-x64-rdi-preserved-object.v1` | #0 integer/pointer: reassigned object pointer (register offset 0x38, 8 bytes)<br/>#0 scalar float: unnamed register slice (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: alternate pointer (register offset 0x10, 8 bytes)<br/>#1 scalar float: unnamed register slice (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: unnamed register slice (register offset 0x40, 8 bytes)<br/>#2 scalar float: unnamed register slice (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: unnamed register slice (register offset 0x48, 8 bytes)<br/>#3 scalar float: unnamed register slice (register offset 0x118, 8 bytes) | integer/pointer: unnamed register slice (register offset 0x0, 8 bytes)<br/>scalar float: unnamed register slice (register offset 0x100, 8 bytes)<br/>vector: unnamed register slice (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | unnamed register slice (register offset 0x18, 8 bytes), unnamed register slice (register offset 0x20, 8 bytes), unnamed register slice (register offset 0x28, 8 bytes), unnamed register slice (register offset 0x30, 8 bytes), reassigned object pointer (register offset 0x38, 8 bytes), unnamed register slice (register offset 0x60, 8 bytes), unnamed register slice (register offset 0x68, 8 bytes), unnamed register slice (register offset 0x70, 8 bytes), unnamed register slice (register offset 0x78, 8 bytes), unnamed register slice (register offset 0x130, 16 bytes), unnamed register slice (register offset 0x138, 16 bytes), unnamed register slice (register offset 0x140, 16 bytes), unnamed register slice (register offset 0x148, 16 bytes), unnamed register slice (register offset 0x150, 16 bytes), unnamed register slice (register offset 0x158, 16 bytes), unnamed register slice (register offset 0x160, 16 bytes), unnamed register slice (register offset 0x168, 16 bytes), unnamed register slice (register offset 0x170, 16 bytes), unnamed register slice (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| recursive_symbolic_field_stable_pointer | ram:0x13b00 | 4 | 7 | 10 | 1 | 1 | yes |
| recursive_symbolic_field_changed_pointer | ram:0x13b80 | 4 | 8 | 11 | 1 | 1 | yes |

## Query observations

- The stable function's memory summary is keyed by the exact argument base and +8 byte displacement.
- The stable recursive write remains MAY because the activation cycle is unbounded.
- The changed-base helper fails the unchanged-entry proof. Its 0xe1 write remains guarded by nonzero RDX, while an Unknown remainder keeps the whole query incomplete.
- The report shows both Low P-code graphs, follows the stored constant to its STORE, and traces the computed RDI+8 address backward to its inputs and forward to the STORE.

## Function recursive_symbolic_field_stable_pointer

Entry: ram:0x13b00; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint32_t recursive_field_stable(uint32_t *object) {
    if (object == nullptr) return 0;
    // No pointer arithmetic changes the recursive ABI input.
    recursive_field_stable(object);
    *(uint32_t *)((char *)object + 8) = 0x99;
    return 0;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x13b00 | 0 | INT_EQUAL | u_13b20:1 | stable object pointer, 0x0:8 |
| ram:0x13b01 | 0 | CBRANCH | — | 0x13b06:8, u_13b20:1 |
| ram:0x13b02 | 0 | CALL | — | 0x13b00:8 |
| ram:0x13b03 | 0 | INT_ADD | u_13b28:8 | stable object pointer, 0x8:8 |
| ram:0x13b04 | 0 | STORE | — | 0x1:8, u_13b28:8, 0x99:4 |
| ram:0x13b05 | 0 | RETURN | — | 0x0:8 |
| ram:0x13b06 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x13b00 … ram:0x13b01\nops=2"]
F0_B2["B2\nram:0x13b02 … ram:0x13b02\nops=1"]
F0_B3["B3\nram:0x13b03 … ram:0x13b05\nops=3"]
F0_B4["B4\nram:0x13b06 … ram:0x13b06\nops=1"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 taken / in-slot 0| F0_B4
F0_B1 -->|e3 fallthrough / in-slot 0| F0_B2
F0_B2 -->|e4 unconditional / in-slot 0| F0_B3
class F0_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B4 | 0 | taken | stable object pointer == 0x0:8 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | stable object pointer != 0x0:8 | no |
| e4 | B2 | 0 | B3 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V1["V1 call effect\nstable object pointer"]
F0_V4["V4 local entry\nstable object pointer"]
class F0_V4 entryPoint;
F0_V5["V5 constant\n0x0:8\n0x0"]
class F0_V5 constantValue;
F0_V6["V6 constant\n0x13b06:8\n0x13b06"]
class F0_V6 constantValue;
F0_V7["V7 constant\n0x13b00:8\n0x13b00"]
class F0_V7 constantValue;
F0_V8["V8 constant\n0x8:8\n0x8"]
class F0_V8 constantValue;
F0_V9["V9 constant\n0x1:8\n0x1"]
class F0_V9 constantValue;
F0_V10["V10 constant\n0x99:4\n0x99"]
class F0_V10 constantValue;
F0_O1["O1 INT_EQUAL\nB1"]
F0_O2["O2 CBRANCH\nB1"]
F0_O3["O3 CALL\nB2"]
F0_O4["O4 INT_ADD\nB3"]
F0_O5["O5 STORE\nB3"]
class F0_O5 loadStoreOperation;
F0_O6["O6 RETURN\nB3"]
F0_O7["O7 RETURN\nB4"]
F0_V4 -->|input 0| F0_O1
F0_V5 -->|input 1| F0_O1
F0_V6 -->|input 0| F0_O2
F0_O1 -->|writes u_13b20:1 / input 1| F0_O2
F0_V7 -->|input 0| F0_O3
F0_V1 -->|input 0| F0_O4
F0_V8 -->|input 1| F0_O4
F0_V9 -->|input 0| F0_O5
F0_O4 -->|writes u_13b28:8 / input 1| F0_O5
F0_V10 -->|input 2| F0_O5
F0_V5 -->|input 0| F0_O6
F0_V5 -->|input 0| F0_O7
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x13b00 + 0 | INT_EQUAL | V4, V5 | V2 | true | exact under CFG |
| O2 | B1 | ram:0x13b01 + 0 | CBRANCH | V6, V2 | — | true | exact under CFG |
| O3 | B2 | ram:0x13b02 + 0 | CALL | V7 | — | (true && stable object pointer != 0x0:8) | exact under CFG |
| O4 | B3 | ram:0x13b03 + 0 | INT_ADD | V1, V8 | V3 | (true && stable object pointer != 0x0:8) | exact under CFG |
| O5 | B3 | ram:0x13b04 + 0 | STORE | V9, V3, V10 | — | (true && stable object pointer != 0x0:8) | exact under CFG |
| O6 | B3 | ram:0x13b05 + 0 | RETURN | V5 | — | (true && stable object pointer != 0x0:8) | exact under CFG |
| O7 | B4 | ram:0x13b06 + 0 | RETURN | V5 | — | (true && stable object pointer == 0x0:8) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | stable object pointer | O3 | — |  | yes |
| V2 | SSA output | u_13b20:1 | O1 | — |  | yes |
| V3 | SSA output | u_13b28:8 | O4 | — |  | yes |
| V4 | local entry | stable object pointer | — | — |  | yes |
| V5 | constant | 0x0:8 | — | 0x0 |  | yes |
| V6 | constant | 0x13b06:8 | — | 0x13b06 |  | yes |
| V7 | constant | 0x13b00:8 | — | 0x13b00 |  | yes |
| V8 | constant | 0x8:8 | — | 0x8 |  | yes |
| V9 | constant | 0x1:8 | — | 0x1 |  | yes |
| V10 | constant | 0x99:4 | — | 0x99 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| stable object pointer (register offset 0x38, 8 bytes) | O1 INT_EQUAL input[0] | V4 | stable object pointer (register offset 0x38, 8 bytes) |
| stable object pointer (register offset 0x38, 8 bytes) | O2 CBRANCH input[1] | V2 | u_13b20:1 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| stable object pointer (register offset 0x38, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| recursive_symbolic_field_stable_pointer@ram:80640/g:1/call:80642:0 | 0 | O3 | V7 | 0x13b00 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O5 | STORE | V3 | V10 | 4 | none observed | yes |

## Function recursive_symbolic_field_changed_pointer

Entry: ram:0x13b80; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint32_t recursive_field_changed(uint32_t *object, uint32_t *other) {
    if (other == nullptr) return 0;
    object = other;
    recursive_field_changed(object);
    *(uint32_t *)((char *)object + 8) = 0xe1;
    return 0;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x13b80 | 0 | INT_EQUAL | u_13ba0:1 | alternate pointer, 0x0:8 |
| ram:0x13b81 | 0 | CBRANCH | — | 0x13b87:8, u_13ba0:1 |
| ram:0x13b82 | 0 | COPY | reassigned object pointer | alternate pointer |
| ram:0x13b83 | 0 | CALL | — | 0x13b80:8 |
| ram:0x13b84 | 0 | INT_ADD | u_13bb0:8 | reassigned object pointer, 0x8:8 |
| ram:0x13b85 | 0 | STORE | — | 0x1:8, u_13bb0:8, 0xe1:4 |
| ram:0x13b86 | 0 | RETURN | — | 0x0:8 |
| ram:0x13b87 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x13b80 … ram:0x13b81\nops=2"]
F1_B2["B2\nram:0x13b82 … ram:0x13b83\nops=2"]
F1_B3["B3\nram:0x13b84 … ram:0x13b86\nops=3"]
F1_B4["B4\nram:0x13b87 … ram:0x13b87\nops=1"]
F1_ENTRY -->|entry e1| F1_B1
F1_B1 -->|e2 taken / in-slot 0| F1_B4
F1_B1 -->|e3 fallthrough / in-slot 0| F1_B2
F1_B2 -->|e4 unconditional / in-slot 0| F1_B3
class F1_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B4 | 0 | taken | alternate pointer == 0x0:8 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | alternate pointer != 0x0:8 | no |
| e4 | B2 | 0 | B3 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F1_V1["V1 call effect\nreassigned object pointer"]
F1_V3["V3 SSA output\nreassigned object pointer"]
F1_V5["V5 local entry\nalternate pointer"]
class F1_V5 entryPoint;
F1_V6["V6 constant\n0x0:8\n0x0"]
class F1_V6 constantValue;
F1_V7["V7 constant\n0x13b87:8\n0x13b87"]
class F1_V7 constantValue;
F1_V8["V8 constant\n0x13b80:8\n0x13b80"]
class F1_V8 constantValue;
F1_V9["V9 constant\n0x8:8\n0x8"]
class F1_V9 constantValue;
F1_V10["V10 constant\n0x1:8\n0x1"]
class F1_V10 constantValue;
F1_V11["V11 constant\n0xe1:4\n0xe1"]
class F1_V11 constantValue;
F1_O1["O1 INT_EQUAL\nB1"]
F1_O2["O2 CBRANCH\nB1"]
F1_O3["O3 COPY\nB2"]
F1_O4["O4 CALL\nB2"]
F1_O5["O5 INT_ADD\nB3"]
F1_O6["O6 STORE\nB3"]
class F1_O6 loadStoreOperation;
F1_O7["O7 RETURN\nB3"]
F1_O8["O8 RETURN\nB4"]
F1_V5 -->|input 0| F1_O1
F1_V6 -->|input 1| F1_O1
F1_V7 -->|input 0| F1_O2
F1_O1 -->|writes u_13ba0:1 / input 1| F1_O2
F1_V5 -->|input 0| F1_O3
F1_O3 -->|writes reassigned object pointer| F1_V3
F1_V8 -->|input 0| F1_O4
F1_V1 -->|input 0| F1_O5
F1_V9 -->|input 1| F1_O5
F1_V10 -->|input 0| F1_O6
F1_O5 -->|writes u_13bb0:8 / input 1| F1_O6
F1_V11 -->|input 2| F1_O6
F1_V6 -->|input 0| F1_O7
F1_V6 -->|input 0| F1_O8
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x13b80 + 0 | INT_EQUAL | V5, V6 | V2 | true | exact under CFG |
| O2 | B1 | ram:0x13b81 + 0 | CBRANCH | V7, V2 | — | true | exact under CFG |
| O3 | B2 | ram:0x13b82 + 0 | COPY | V5 | V3 | (true && alternate pointer != 0x0:8) | exact under CFG |
| O4 | B2 | ram:0x13b83 + 0 | CALL | V8 | — | (true && alternate pointer != 0x0:8) | exact under CFG |
| O5 | B3 | ram:0x13b84 + 0 | INT_ADD | V1, V9 | V4 | (true && alternate pointer != 0x0:8) | exact under CFG |
| O6 | B3 | ram:0x13b85 + 0 | STORE | V10, V4, V11 | — | (true && alternate pointer != 0x0:8) | exact under CFG |
| O7 | B3 | ram:0x13b86 + 0 | RETURN | V6 | — | (true && alternate pointer != 0x0:8) | exact under CFG |
| O8 | B4 | ram:0x13b87 + 0 | RETURN | V6 | — | (true && alternate pointer == 0x0:8) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | reassigned object pointer | O4 | — |  | yes |
| V2 | SSA output | u_13ba0:1 | O1 | — |  | yes |
| V3 | SSA output | reassigned object pointer | O3 | — |  | yes |
| V4 | SSA output | u_13bb0:8 | O5 | — |  | yes |
| V5 | local entry | alternate pointer | — | — |  | yes |
| V6 | constant | 0x0:8 | — | 0x0 |  | yes |
| V7 | constant | 0x13b87:8 | — | 0x13b87 |  | yes |
| V8 | constant | 0x13b80:8 | — | 0x13b80 |  | yes |
| V9 | constant | 0x8:8 | — | 0x8 |  | yes |
| V10 | constant | 0x1:8 | — | 0x1 |  | yes |
| V11 | constant | 0xe1:4 | — | 0xe1 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| alternate pointer (register offset 0x10, 8 bytes) | O1 INT_EQUAL input[0] | V5 | alternate pointer (register offset 0x10, 8 bytes) |
| alternate pointer (register offset 0x10, 8 bytes) | O2 CBRANCH input[1] | V2 | u_13ba0:1 |
| alternate pointer (register offset 0x10, 8 bytes) | O3 COPY input[0] | V5 | alternate pointer (register offset 0x10, 8 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| alternate pointer (register offset 0x10, 8 bytes) | must read | Exact range and 8 byte facts agree |
| reassigned object pointer (register offset 0x38, 8 bytes) | proven no | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| recursive_symbolic_field_changed_pointer@ram:80768/g:2/call:80771:0 | 0 | O4 | V8 | 0x13b80 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O6 | STORE | V4 | V11 | 4 | none observed | yes |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: recursive_symbolic_field_stable_pointer / V10 constant / 0x99:4

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **1**; nodes: **1**; edges: **0**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V10(("recursive_symbolic_field_stable_pointer / V10 constant<br/>0x99:4<br/>0x99<br/>[TRAVERSAL ORIGIN]"))
class F0_V10 constantValueOrigin;
classDef constantValueOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward traversal

Completeness: **partial**; reason: `unknown_store_aliases`; traversed states: **2**; nodes: **2**; edges: **1**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V10(("recursive_symbolic_field_stable_pointer / V10 constant<br/>0x99:4<br/>0x99<br/>[TRAVERSAL ORIGIN]"))
class F0_V10 constantValueOrigin;
F0_O5["recursive_symbolic_field_stable_pointer / O5 STORE<br/>ram:0x13b04<br/>inputs 0x1:8, u_13b28:8, 0x99:4"]
class F0_O5 loadStoreOperation;
F0_V10 -->|value / def-use / must| F0_O5
classDef constantValueOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
F0_V10_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unknown_store_aliases<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V10_FORWARD_FRONTIER_0 traversalFrontier;
```

### Traversal 2: recursive_symbolic_field_stable_pointer / V3 SSA output / u_13b28:8

#### Backward traversal

Completeness: **partial**; reason: `call_depth_budget`; traversed states: **15**; nodes: **5**; edges: **4**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["recursive_symbolic_field_stable_pointer / V1 call effect<br/>stable object pointer<br/>def O3"])
F0_V3(("recursive_symbolic_field_stable_pointer / V3 SSA output<br/>u_13b28:8<br/>def O4<br/>[TRAVERSAL ORIGIN]"))
class F0_V3 traversalOrigin;
F0_V4(["recursive_symbolic_field_stable_pointer / V4 local entry<br/>stable object pointer"])
class F0_V4 entryPoint;
F0_V8(["recursive_symbolic_field_stable_pointer / V8 constant<br/>0x8:8<br/>0x8"])
class F0_V8 constantValue;
F0_O4["recursive_symbolic_field_stable_pointer / O4 INT_ADD<br/>ram:0x13b03<br/>writes u_13b28:8<br/>inputs stable object pointer, 0x8:8"]
F0_O4 -->|value / def-use / must| F0_V1
F0_V1 -.->|call effect / return state / may / register:56:8 != 0x0:8| F0_V4
F0_O4 -->|value / def-use / must| F0_V8
F0_V3 -->|value / def-use / must| F0_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V3_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: call_depth_budget<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V3_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unknown_store_aliases`; traversed states: **2**; nodes: **2**; edges: **1**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V3(("recursive_symbolic_field_stable_pointer / V3 SSA output<br/>u_13b28:8<br/>def O4<br/>[TRAVERSAL ORIGIN]"))
class F0_V3 traversalOrigin;
F0_O5["recursive_symbolic_field_stable_pointer / O5 STORE<br/>ram:0x13b04<br/>inputs 0x1:8, u_13b28:8, 0x99:4"]
class F0_O5 loadStoreOperation;
F0_V3 -->|address / must| F0_O5
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V3_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unknown_store_aliases<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V3_FORWARD_FRONTIER_0 traversalFrontier;
```

