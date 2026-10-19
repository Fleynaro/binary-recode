# Global DFG Integration Report: S3_7TailAdjustorKeepsOneReturnFrameAndFifthStackArgument

A calls an RCX-adjusting thunk B with a fifth pointer argument in its outgoing stack slot. B subtracts 0x10 from RCX and tail-branches to C without a local CALL or RETURN. C reads fields at adjusted receiver +0x20 and fifth-argument pointee +0x40, computes RAX, and returns through A's one real call frame. A different decoy at entry-RSP+0x28 makes an extra tail return-address shift observable.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["tail_adjustor_caller<br/>ram:0x938000"])
CALL_F1(["tail_adjustor_thunk<br/>ram:0x938100"])
CALL_F2(["tail_adjustor_method<br/>ram:0x938200"])
CALL_F0 -->|O3 at ram:0x938002 / direct| CALL_F1
CALL_F1 -->|O3 at ram:0x938102 / tail direct| CALL_F2
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v20-d13fc303c7313d4890aba2ab150c8eb407bb28d77fb1458a3ad9af5648868ed2` (epoch 1) pinned to Global DFG target revision 1. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| tail_adjustor_caller | class-recovery-stack-origin-fixture | yes | none |
| tail_adjustor_thunk | class-recovery-stack-origin-fixture | yes | none |
| tail_adjustor_method | class-recovery-stack-origin-fixture | yes | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| tail_adjustor_caller | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| tail_adjustor_thunk | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| tail_adjustor_method | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| tail_adjustor_caller | ram:0x938000 | 2 | 6 | 10 | 1 | 0 | yes |
| tail_adjustor_thunk | ram:0x938100 | 1 | 3 | 5 | 1 | 0 | yes |
| tail_adjustor_method | ram:0x938200 | 1 | 8 | 13 | 0 | 2 | yes |

## Query observations

- The C RAX result reaches A's post-call RAX effect through the matched tail continuation.
- C's fifth argument traces back through A's stack STORE without an extra return-address displacement.

### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| tail_adjustor_caller@ram:9666560/g:1/call:9666562:0 | tail_adjustor_thunk | `RCX` | No direct callee LOAD supplied | local entry (`register:0x8:8`): ImplicitEntryRef; no persistent local node | No exact caller STORE in query provenance | complete |
| tail_adjustor_thunk@ram:9666816/g:2/call:9666818:0 | tail_adjustor_method | `RCX` | No direct callee LOAD supplied | tail_adjustor_thunk SSA output V2 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |

## Function tail_adjustor_caller

Entry: ram:0x938000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct Object { unsigned long long value_0x20; };
struct Extra { unsigned char reserved[0x40]; unsigned long long value_0x40; };
unsigned long long call_adjustor(Object *subobject, Extra *extra, uintptr_t ignored3,
                                 uintptr_t ignored4) {
    // The fixture stages extra in the outgoing fifth-argument slot at caller RSP+0x20.
    return adjustor_thunk(subobject, extra, ignored3, ignored4, extra) + 1;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x938000 | 0 | COPY | stack:0x20:8 | RDX |
| ram:0x938001 | 0 | COPY | stack:0x28:8 | 0xdead:8 |
| ram:0x938002 | 0 | CALL | — | 0x938100:8 |
| ram:0x938003 | 0 | INT_ADD | u_938328:8 | RAX, 0x1:8 |
| ram:0x938004 | 0 | COPY | RAX | u_938328:8 |
| ram:0x938005 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x938000 … ram:0x938002\nops=3"]
F0_B2["B2\nram:0x938003 … ram:0x938005\nops=3"]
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
F0_V1["V1 call effect\nRAX"]
F0_V2["V2 SSA output\nstack:0x20:8"]
F0_V3["V3 SSA output\nstack:0x28:8"]
F0_V5["V5 SSA output\nRAX"]
F0_V6["V6 local entry\nRDX"]
class F0_V6 entryPoint;
F0_V7["V7 constant\n0xdead:8\n0xdead"]
class F0_V7 constantValue;
F0_V8["V8 constant\n0x938100:8\n0x938100"]
class F0_V8 constantValue;
F0_V9["V9 constant\n0x1:8\n0x1"]
class F0_V9 constantValue;
F0_V10["V10 constant\n0x0:8\n0x0"]
class F0_V10 constantValue;
F0_O1["O1 COPY\nB1"]
F0_O2["O2 COPY\nB1"]
F0_O3["O3 CALL\nB1"]
F0_O4["O4 INT_ADD\nB2"]
F0_O5["O5 COPY\nB2"]
F0_O6["O6 RETURN\nB2"]
F0_V6 -->|input 0| F0_O1
F0_O1 -->|writes stack:0x20:8| F0_V2
F0_V7 -->|input 0| F0_O2
F0_O2 -->|writes stack:0x28:8| F0_V3
F0_V8 -->|input 0| F0_O3
F0_V1 -->|input 0| F0_O4
F0_V9 -->|input 1| F0_O4
F0_O4 -->|writes u_938328:8 / input 0| F0_O5
F0_O5 -->|writes RAX| F0_V5
F0_V10 -->|input 0| F0_O6
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x938000 + 0 | COPY | V6 | V2 | true | exact under CFG |
| O2 | B1 | ram:0x938001 + 0 | COPY | V7 | V3 | true | exact under CFG |
| O3 | B1 | ram:0x938002 + 0 | CALL | V8 | — | true | exact under CFG |
| O4 | B2 | ram:0x938003 + 0 | INT_ADD | V1, V9 | V4 | true | exact under CFG |
| O5 | B2 | ram:0x938004 + 0 | COPY | V4 | V5 | true | exact under CFG |
| O6 | B2 | ram:0x938005 + 0 | RETURN | V10 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O3 | — |  | yes |
| V2 | SSA output | stack:0x20:8 | O1 | — |  | yes |
| V3 | SSA output | stack:0x28:8 | O2 | — |  | yes |
| V4 | SSA output | u_938328:8 | O4 | — |  | yes |
| V5 | SSA output | RAX | O5 | — |  | yes |
| V6 | local entry | RDX | — | — |  | yes |
| V7 | constant | 0xdead:8 | — | 0xdead |  | yes |
| V8 | constant | 0x938100:8 | — | 0x938100 |  | yes |
| V9 | constant | 0x1:8 | — | 0x1 |  | yes |
| V10 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RDX (register offset 0x10, 8 bytes) | O1 COPY input[0] | V6 | RDX (register offset 0x10, 8 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | unknown | Exact range and 8 byte facts agree |
| RDX (register offset 0x10, 8 bytes) | must read | Exact range and 8 byte facts agree |
| stack:0x20:8 | proven no | Exact tracked range |
| stack:0x20:16 | proven no | 16 adjacent byte-level facts |
| stack:0x28:8 | proven no | Exact tracked range |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| tail_adjustor_caller@ram:9666560/g:1/call:9666562:0 | 0 | O3 | V8 | 0x938100 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function tail_adjustor_thunk

Entry: ram:0x938100; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
unsigned long long adjustor_thunk(Object *subobject, Extra *second, uintptr_t ignored3,
                                   uintptr_t ignored4, Extra *fifth) {
    // Low P-code subtracts 0x10 from RCX, then ends with an out-of-body BRANCH.
    // There is no local CALL or RETURN frame at this tail-transfer boundary.
    return real_method((Object *)((char *)subobject - 0x10), second, ignored3, ignored4, fifth);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x938100 | 0 | INT_SUB | u_938200:8 | RCX, 0x10:8 |
| ram:0x938101 | 0 | COPY | RCX | u_938200:8 |
| ram:0x938102 | 0 | BRANCH | — | 0x938200:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x938100 … ram:0x938102\nops=3"]
F1_ENTRY -->|entry e1| F1_B1
F1_EXT2["external ram:0x938200"]
F1_B1 -->|e2 unconditional| F1_EXT2
class F1_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | ram:0x938200 | — | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F1_V2["V2 SSA output\nRCX"]
F1_V3["V3 local entry\nRCX"]
class F1_V3 entryPoint;
F1_V4["V4 constant\n0x10:8\n0x10"]
class F1_V4 constantValue;
F1_V5["V5 constant\n0x938200:8\n0x938200"]
class F1_V5 constantValue;
F1_O1["O1 INT_SUB\nB1"]
F1_O2["O2 COPY\nB1"]
F1_O3["O3 BRANCH\nB1"]
F1_V3 -->|input 0| F1_O1
F1_V4 -->|input 1| F1_O1
F1_O1 -->|writes u_938200:8 / input 0| F1_O2
F1_O2 -->|writes RCX| F1_V2
F1_V5 -->|input 0| F1_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x938100 + 0 | INT_SUB | V3, V4 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x938101 + 0 | COPY | V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x938102 + 0 | BRANCH | V5 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_938200:8 | O1 | — |  | yes |
| V2 | SSA output | RCX | O2 | — |  | yes |
| V3 | local entry | RCX | — | — |  | yes |
| V4 | constant | 0x10:8 | — | 0x10 |  | yes |
| V5 | constant | 0x938200:8 | — | 0x938200 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_SUB input[0] | V3 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 COPY input[0] | V1 | u_938200:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | unknown | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| tail_adjustor_thunk@ram:9666816/g:2/call:9666818:0 | 2 | O3 | V5 | 0x938200 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function tail_adjustor_method

Entry: ram:0x938200; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
unsigned long long real_method(Object *object, uintptr_t ignored2, uintptr_t ignored3,
                               uintptr_t ignored4, Extra *fifth) {
    return object->value_0x20 + fifth->value_0x40;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x938200 | 0 | INT_ADD | u_938300:8 | RCX, 0x20:8 |
| ram:0x938201 | 0 | LOAD | u_938308:8 | 0x1:8, u_938300:8 |
| ram:0x938202 | 0 | COPY | u_938310:8 | stack:0x28:8 |
| ram:0x938203 | 0 | INT_ADD | u_938318:8 | u_938310:8, 0x40:8 |
| ram:0x938204 | 0 | LOAD | u_938320:8 | 0x1:8, u_938318:8 |
| ram:0x938205 | 0 | INT_ADD | u_938328:8 | u_938308:8, u_938320:8 |
| ram:0x938206 | 0 | COPY | RAX | u_938328:8 |
| ram:0x938207 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x938200 … ram:0x938207\nops=8"]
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
F2_V7["V7 SSA output\nRAX"]
F2_V8["V8 local entry\nRCX"]
class F2_V8 entryPoint;
F2_V9["V9 constant\n0x20:8\n0x20"]
class F2_V9 constantValue;
F2_V10["V10 constant\n0x1:8\n0x1"]
class F2_V10 constantValue;
F2_V11["V11 local entry\nstack:0x28:8"]
class F2_V11 entryPoint;
F2_V12["V12 constant\n0x40:8\n0x40"]
class F2_V12 constantValue;
F2_V13["V13 constant\n0x0:8\n0x0"]
class F2_V13 constantValue;
F2_O1["O1 INT_ADD\nB1"]
F2_O2["O2 LOAD\nB1"]
class F2_O2 loadStoreOperation;
F2_O3["O3 COPY\nB1"]
F2_O4["O4 INT_ADD\nB1"]
F2_O5["O5 LOAD\nB1"]
class F2_O5 loadStoreOperation;
F2_O6["O6 INT_ADD\nB1"]
F2_O7["O7 COPY\nB1"]
F2_O8["O8 RETURN\nB1"]
F2_V8 -->|input 0| F2_O1
F2_V9 -->|input 1| F2_O1
F2_V10 -->|input 0| F2_O2
F2_O1 -->|writes u_938300:8 / input 1| F2_O2
F2_V11 -->|input 0| F2_O3
F2_O3 -->|writes u_938310:8 / input 0| F2_O4
F2_V12 -->|input 1| F2_O4
F2_V10 -->|input 0| F2_O5
F2_O4 -->|writes u_938318:8 / input 1| F2_O5
F2_O2 -->|writes u_938308:8 / input 0| F2_O6
F2_O5 -->|writes u_938320:8 / input 1| F2_O6
F2_O6 -->|writes u_938328:8 / input 0| F2_O7
F2_O7 -->|writes RAX| F2_V7
F2_V13 -->|input 0| F2_O8
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x938200 + 0 | INT_ADD | V8, V9 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x938201 + 0 | LOAD | V10, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x938202 + 0 | COPY | V11 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x938203 + 0 | INT_ADD | V3, V12 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x938204 + 0 | LOAD | V10, V4 | V5 | true | exact under CFG |
| O6 | B1 | ram:0x938205 + 0 | INT_ADD | V2, V5 | V6 | true | exact under CFG |
| O7 | B1 | ram:0x938206 + 0 | COPY | V6 | V7 | true | exact under CFG |
| O8 | B1 | ram:0x938207 + 0 | RETURN | V13 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_938300:8 | O1 | — |  | yes |
| V2 | SSA output | u_938308:8 | O2 | — |  | yes |
| V3 | SSA output | u_938310:8 | O3 | — |  | yes |
| V4 | SSA output | u_938318:8 | O4 | — |  | yes |
| V5 | SSA output | u_938320:8 | O5 | — |  | yes |
| V6 | SSA output | u_938328:8 | O6 | — |  | yes |
| V7 | SSA output | RAX | O7 | — |  | yes |
| V8 | local entry | RCX | — | — |  | yes |
| V9 | constant | 0x20:8 | — | 0x20 |  | yes |
| V10 | constant | 0x1:8 | — | 0x1 |  | yes |
| V11 | local entry | stack:0x28:8 | — | — |  | yes |
| V12 | constant | 0x40:8 | — | 0x40 |  | yes |
| V13 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V8 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_938300:8 |
| stack:0x28:8 | O3 COPY input[0] | V11 | stack:0x28:8 |
| stack:0x28:8 | O4 INT_ADD input[0] | V3 | u_938310:8 |
| stack:0x28:8 | O5 LOAD input[1] | V4 | u_938318:8 |
| RCX (register offset 0x8, 8 bytes) | O6 INT_ADD input[0] | V2 | u_938308:8 |
| stack:0x28:8 | O6 INT_ADD input[1] | V5 | u_938320:8 |
| RCX (register offset 0x8, 8 bytes) | O7 COPY input[0] | V6 | u_938328:8 |
| stack:0x28:8 | O7 COPY input[0] | V6 | u_938328:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| stack:0x28:8 | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 8 | none observed | no |
| M2 | O5 | LOAD | V4 | V5 | 8 | M1 | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: tail_adjustor_caller / V1 call effect / RAX

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **36**; nodes: **31**; edges: **32**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("tail_adjustor_caller / V1 call effect<br/>RAX<br/>def O3<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V2(["tail_adjustor_caller / V2 SSA output<br/>stack:0x20:8<br/>def O1"])
F0_V6(["tail_adjustor_caller / V6 local entry<br/>RDX"])
class F0_V6 entryPoint;
F0_O1["tail_adjustor_caller / O1 COPY<br/>ram:0x938000<br/>writes stack:0x20:8<br/>inputs RDX"]
F0_O3["tail_adjustor_caller / O3 CALL<br/>ram:0x938002<br/>inputs 0x938100:8"]
F2_V1(["tail_adjustor_method / V1 SSA output<br/>u_938300:8<br/>def O1"])
F2_V2(["tail_adjustor_method / V2 SSA output<br/>u_938308:8<br/>def O2"])
F2_V3(["tail_adjustor_method / V3 SSA output<br/>u_938310:8<br/>def O3"])
F2_V4(["tail_adjustor_method / V4 SSA output<br/>u_938318:8<br/>def O4"])
F2_V5(["tail_adjustor_method / V5 SSA output<br/>u_938320:8<br/>def O5"])
F2_V6(["tail_adjustor_method / V6 SSA output<br/>u_938328:8<br/>def O6"])
F2_V7(["tail_adjustor_method / V7 SSA output<br/>RAX<br/>def O7"])
F2_V8(["tail_adjustor_method / V8 local entry<br/>RCX"])
class F2_V8 entryPoint;
F2_V9(["tail_adjustor_method / V9 constant<br/>0x20:8<br/>0x20"])
class F2_V9 constantValue;
F2_V10(["tail_adjustor_method / V10 constant<br/>0x1:8<br/>0x1"])
class F2_V10 constantValue;
F2_V11(["tail_adjustor_method / V11 local entry<br/>stack:0x28:8"])
class F2_V11 entryPoint;
F2_V12(["tail_adjustor_method / V12 constant<br/>0x40:8<br/>0x40"])
class F2_V12 constantValue;
F2_O1["tail_adjustor_method / O1 INT_ADD<br/>ram:0x938200<br/>writes u_938300:8<br/>inputs RCX, 0x20:8"]
F2_O2["tail_adjustor_method / O2 LOAD<br/>ram:0x938201<br/>writes u_938308:8<br/>inputs 0x1:8, u_938300:8"]
class F2_O2 loadStoreOperation;
F2_O3["tail_adjustor_method / O3 COPY<br/>ram:0x938202<br/>writes u_938310:8<br/>inputs stack:0x28:8"]
F2_O4["tail_adjustor_method / O4 INT_ADD<br/>ram:0x938203<br/>writes u_938318:8<br/>inputs u_938310:8, 0x40:8"]
F2_O5["tail_adjustor_method / O5 LOAD<br/>ram:0x938204<br/>writes u_938320:8<br/>inputs 0x1:8, u_938318:8"]
class F2_O5 loadStoreOperation;
F2_O6["tail_adjustor_method / O6 INT_ADD<br/>ram:0x938205<br/>writes u_938328:8<br/>inputs u_938308:8, u_938320:8"]
F2_O7["tail_adjustor_method / O7 COPY<br/>ram:0x938206<br/>writes RAX<br/>inputs u_938328:8"]
F1_V1(["tail_adjustor_thunk / V1 SSA output<br/>u_938200:8<br/>def O1"])
F1_V2(["tail_adjustor_thunk / V2 SSA output<br/>RCX<br/>def O2"])
F1_V3(["tail_adjustor_thunk / V3 local entry<br/>RCX"])
class F1_V3 entryPoint;
F1_V4(["tail_adjustor_thunk / V4 constant<br/>0x10:8<br/>0x10"])
class F1_V4 constantValue;
F1_O1["tail_adjustor_thunk / O1 INT_SUB<br/>ram:0x938100<br/>writes u_938200:8<br/>inputs RCX, 0x10:8"]
F1_O2["tail_adjustor_thunk / O2 COPY<br/>ram:0x938101<br/>writes RCX<br/>inputs u_938200:8"]
F1_O3["tail_adjustor_thunk / O3 BRANCH<br/>ram:0x938102<br/>inputs 0x938200:8"]
F2_V11 -.->|call input / may / &#40;target&#40;tail_adjustor_thunk@ram:9666816&#41; &amp;&amp; target&#40;tail_adjustor_method@ram:9667072&#41;&#41; / call chain tail_adjustor_caller@ram:9666560/g:1/call:9666562:0| F0_V2
F0_O1 -->|value / def-use / must / &#40;target&#40;tail_adjustor_thunk@ram:9666816&#41; &amp;&amp; target&#40;tail_adjustor_method@ram:9667072&#41;&#41; / call chain tail_adjustor_caller@ram:9666560/g:1/call:9666562:0| F0_V6
F0_V2 -->|value / def-use / must / &#40;target&#40;tail_adjustor_thunk@ram:9666816&#41; &amp;&amp; target&#40;tail_adjustor_method@ram:9667072&#41;&#41; / call chain tail_adjustor_caller@ram:9666560/g:1/call:9666562:0| F0_O1
F0_V1 -.->|call effect / return state / may / &#40;target&#40;tail_adjustor_thunk@ram:9666816&#41; &amp;&amp; target&#40;tail_adjustor_method@ram:9667072&#41;&#41;| F0_O3
F1_V3 -.->|call input / may / &#40;target&#40;tail_adjustor_thunk@ram:9666816&#41; &amp;&amp; target&#40;tail_adjustor_method@ram:9667072&#41;&#41;| F0_O3
F2_O2 -->|address / must / &#40;target&#40;tail_adjustor_thunk@ram:9666816&#41; &amp;&amp; target&#40;tail_adjustor_method@ram:9667072&#41;&#41; / call chain tail_adjustor_caller@ram:9666560/g:1/call:9666562:0 -&gt; tail_adjustor_thunk@ram:9666816/g:2/call:9666818:0| F2_V1
F2_O6 -->|value / def-use / must / &#40;target&#40;tail_adjustor_thunk@ram:9666816&#41; &amp;&amp; target&#40;tail_adjustor_method@ram:9667072&#41;&#41; / call chain tail_adjustor_caller@ram:9666560/g:1/call:9666562:0 -&gt; tail_adjustor_thunk@ram:9666816/g:2/call:9666818:0| F2_V2
F2_O4 -->|value / def-use / must / &#40;target&#40;tail_adjustor_thunk@ram:9666816&#41; &amp;&amp; target&#40;tail_adjustor_method@ram:9667072&#41;&#41; / call chain tail_adjustor_caller@ram:9666560/g:1/call:9666562:0 -&gt; tail_adjustor_thunk@ram:9666816/g:2/call:9666818:0| F2_V3
F2_O5 -->|address / must / &#40;target&#40;tail_adjustor_thunk@ram:9666816&#41; &amp;&amp; target&#40;tail_adjustor_method@ram:9667072&#41;&#41; / call chain tail_adjustor_caller@ram:9666560/g:1/call:9666562:0 -&gt; tail_adjustor_thunk@ram:9666816/g:2/call:9666818:0| F2_V4
F2_O6 -->|value / def-use / must / &#40;target&#40;tail_adjustor_thunk@ram:9666816&#41; &amp;&amp; target&#40;tail_adjustor_method@ram:9667072&#41;&#41; / call chain tail_adjustor_caller@ram:9666560/g:1/call:9666562:0 -&gt; tail_adjustor_thunk@ram:9666816/g:2/call:9666818:0| F2_V5
F2_O7 -->|value / def-use / must / &#40;target&#40;tail_adjustor_thunk@ram:9666816&#41; &amp;&amp; target&#40;tail_adjustor_method@ram:9667072&#41;&#41; / call chain tail_adjustor_caller@ram:9666560/g:1/call:9666562:0 -&gt; tail_adjustor_thunk@ram:9666816/g:2/call:9666818:0| F2_V6
F1_O3 -.->|call effect / return state / may / &#40;target&#40;tail_adjustor_thunk@ram:9666816&#41; &amp;&amp; target&#40;tail_adjustor_method@ram:9667072&#41;&#41;| F2_V7
F2_O1 -->|value / def-use / must / &#40;target&#40;tail_adjustor_thunk@ram:9666816&#41; &amp;&amp; target&#40;tail_adjustor_method@ram:9667072&#41;&#41; / call chain tail_adjustor_caller@ram:9666560/g:1/call:9666562:0 -&gt; tail_adjustor_thunk@ram:9666816/g:2/call:9666818:0| F2_V8
F2_O1 -->|value / def-use / must / &#40;target&#40;tail_adjustor_thunk@ram:9666816&#41; &amp;&amp; target&#40;tail_adjustor_method@ram:9667072&#41;&#41; / call chain tail_adjustor_caller@ram:9666560/g:1/call:9666562:0 -&gt; tail_adjustor_thunk@ram:9666816/g:2/call:9666818:0| F2_V9
F2_O2 -->|value / def-use / must / &#40;target&#40;tail_adjustor_thunk@ram:9666816&#41; &amp;&amp; target&#40;tail_adjustor_method@ram:9667072&#41;&#41; / call chain tail_adjustor_caller@ram:9666560/g:1/call:9666562:0 -&gt; tail_adjustor_thunk@ram:9666816/g:2/call:9666818:0| F2_V10
F2_O5 -->|value / def-use / must / &#40;target&#40;tail_adjustor_thunk@ram:9666816&#41; &amp;&amp; target&#40;tail_adjustor_method@ram:9667072&#41;&#41; / call chain tail_adjustor_caller@ram:9666560/g:1/call:9666562:0 -&gt; tail_adjustor_thunk@ram:9666816/g:2/call:9666818:0| F2_V10
F2_O3 -->|value / def-use / must / &#40;target&#40;tail_adjustor_thunk@ram:9666816&#41; &amp;&amp; target&#40;tail_adjustor_method@ram:9667072&#41;&#41; / call chain tail_adjustor_caller@ram:9666560/g:1/call:9666562:0 -&gt; tail_adjustor_thunk@ram:9666816/g:2/call:9666818:0| F2_V11
F2_O4 -->|value / def-use / must / &#40;target&#40;tail_adjustor_thunk@ram:9666816&#41; &amp;&amp; target&#40;tail_adjustor_method@ram:9667072&#41;&#41; / call chain tail_adjustor_caller@ram:9666560/g:1/call:9666562:0 -&gt; tail_adjustor_thunk@ram:9666816/g:2/call:9666818:0| F2_V12
F2_V1 -->|value / def-use / must / &#40;target&#40;tail_adjustor_thunk@ram:9666816&#41; &amp;&amp; target&#40;tail_adjustor_method@ram:9667072&#41;&#41; / call chain tail_adjustor_caller@ram:9666560/g:1/call:9666562:0 -&gt; tail_adjustor_thunk@ram:9666816/g:2/call:9666818:0| F2_O1
F2_V2 -->|value / def-use / must / &#40;target&#40;tail_adjustor_thunk@ram:9666816&#41; &amp;&amp; target&#40;tail_adjustor_method@ram:9667072&#41;&#41; / call chain tail_adjustor_caller@ram:9666560/g:1/call:9666562:0 -&gt; tail_adjustor_thunk@ram:9666816/g:2/call:9666818:0| F2_O2
F2_V3 -->|value / def-use / must / &#40;target&#40;tail_adjustor_thunk@ram:9666816&#41; &amp;&amp; target&#40;tail_adjustor_method@ram:9667072&#41;&#41; / call chain tail_adjustor_caller@ram:9666560/g:1/call:9666562:0 -&gt; tail_adjustor_thunk@ram:9666816/g:2/call:9666818:0| F2_O3
F2_V4 -->|value / def-use / must / &#40;target&#40;tail_adjustor_thunk@ram:9666816&#41; &amp;&amp; target&#40;tail_adjustor_method@ram:9667072&#41;&#41; / call chain tail_adjustor_caller@ram:9666560/g:1/call:9666562:0 -&gt; tail_adjustor_thunk@ram:9666816/g:2/call:9666818:0| F2_O4
F2_V5 -->|value / def-use / must / &#40;target&#40;tail_adjustor_thunk@ram:9666816&#41; &amp;&amp; target&#40;tail_adjustor_method@ram:9667072&#41;&#41; / call chain tail_adjustor_caller@ram:9666560/g:1/call:9666562:0 -&gt; tail_adjustor_thunk@ram:9666816/g:2/call:9666818:0| F2_O5
F2_V6 -->|value / def-use / must / &#40;target&#40;tail_adjustor_thunk@ram:9666816&#41; &amp;&amp; target&#40;tail_adjustor_method@ram:9667072&#41;&#41; / call chain tail_adjustor_caller@ram:9666560/g:1/call:9666562:0 -&gt; tail_adjustor_thunk@ram:9666816/g:2/call:9666818:0| F2_O6
F2_V7 -->|value / def-use / must / &#40;target&#40;tail_adjustor_thunk@ram:9666816&#41; &amp;&amp; target&#40;tail_adjustor_method@ram:9667072&#41;&#41; / call chain tail_adjustor_caller@ram:9666560/g:1/call:9666562:0 -&gt; tail_adjustor_thunk@ram:9666816/g:2/call:9666818:0| F2_O7
F1_O2 -->|value / def-use / must / &#40;target&#40;tail_adjustor_thunk@ram:9666816&#41; &amp;&amp; target&#40;tail_adjustor_method@ram:9667072&#41;&#41; / call chain tail_adjustor_caller@ram:9666560/g:1/call:9666562:0| F1_V1
F2_V8 -.->|call input / may / &#40;target&#40;tail_adjustor_thunk@ram:9666816&#41; &amp;&amp; target&#40;tail_adjustor_method@ram:9667072&#41;&#41; / call chain tail_adjustor_caller@ram:9666560/g:1/call:9666562:0| F1_V2
F1_O1 -->|value / def-use / must / &#40;target&#40;tail_adjustor_thunk@ram:9666816&#41; &amp;&amp; target&#40;tail_adjustor_method@ram:9667072&#41;&#41; / call chain tail_adjustor_caller@ram:9666560/g:1/call:9666562:0| F1_V3
F1_O1 -->|value / def-use / must / &#40;target&#40;tail_adjustor_thunk@ram:9666816&#41; &amp;&amp; target&#40;tail_adjustor_method@ram:9667072&#41;&#41; / call chain tail_adjustor_caller@ram:9666560/g:1/call:9666562:0| F1_V4
F1_V1 -->|value / def-use / must / &#40;target&#40;tail_adjustor_thunk@ram:9666816&#41; &amp;&amp; target&#40;tail_adjustor_method@ram:9667072&#41;&#41; / call chain tail_adjustor_caller@ram:9666560/g:1/call:9666562:0| F1_O1
F1_V2 -->|value / def-use / must / &#40;target&#40;tail_adjustor_thunk@ram:9666816&#41; &amp;&amp; target&#40;tail_adjustor_method@ram:9667072&#41;&#41; / call chain tail_adjustor_caller@ram:9666560/g:1/call:9666562:0| F1_O2
F0_O3 -.->|call effect / return state / may / &#40;target&#40;tail_adjustor_thunk@ram:9666816&#41; &amp;&amp; target&#40;tail_adjustor_method@ram:9667072&#41;&#41;| F1_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V1_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V1_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **5**; nodes: **5**; edges: **4**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("tail_adjustor_caller / V1 call effect<br/>RAX<br/>def O3<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V4(["tail_adjustor_caller / V4 SSA output<br/>u_938328:8<br/>def O4"])
F0_V5(["tail_adjustor_caller / V5 SSA output<br/>RAX<br/>def O5"])
F0_O4["tail_adjustor_caller / O4 INT_ADD<br/>ram:0x938003<br/>writes u_938328:8<br/>inputs RAX, 0x1:8"]
F0_O5["tail_adjustor_caller / O5 COPY<br/>ram:0x938004<br/>writes RAX<br/>inputs u_938328:8"]
F0_V1 -->|value / def-use / must| F0_O4
F0_V4 -->|value / def-use / must| F0_O5
F0_O4 -->|value / def-use / must| F0_V4
F0_O5 -->|value / def-use / must| F0_V5
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 2: tail_adjustor_caller / V6 local entry / RDX

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **2**; nodes: **1**; edges: **0**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V6(("tail_adjustor_caller / V6 local entry<br/>RDX<br/>[TRAVERSAL ORIGIN]"))
class F0_V6 entryPointOrigin;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V6_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V6_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **11**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V2(["tail_adjustor_caller / V2 SSA output<br/>stack:0x20:8<br/>def O1"])
F0_V6(("tail_adjustor_caller / V6 local entry<br/>RDX<br/>[TRAVERSAL ORIGIN]"))
class F0_V6 entryPointOrigin;
F0_O1["tail_adjustor_caller / O1 COPY<br/>ram:0x938000<br/>writes stack:0x20:8<br/>inputs RDX"]
F0_V6 -->|value / def-use / must| F0_O1
F0_O1 -->|value / def-use / must| F0_V2
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 3: tail_adjustor_thunk / V2 SSA output / RCX

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **8**; nodes: **7**; edges: **6**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_O3["tail_adjustor_caller / O3 CALL<br/>ram:0x938002<br/>inputs 0x938100:8"]
F1_V1(["tail_adjustor_thunk / V1 SSA output<br/>u_938200:8<br/>def O1"])
F1_V2(("tail_adjustor_thunk / V2 SSA output<br/>RCX<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F1_V2 traversalOrigin;
F1_V3(["tail_adjustor_thunk / V3 local entry<br/>RCX"])
class F1_V3 entryPoint;
F1_V4(["tail_adjustor_thunk / V4 constant<br/>0x10:8<br/>0x10"])
class F1_V4 constantValue;
F1_O1["tail_adjustor_thunk / O1 INT_SUB<br/>ram:0x938100<br/>writes u_938200:8<br/>inputs RCX, 0x10:8"]
F1_O2["tail_adjustor_thunk / O2 COPY<br/>ram:0x938101<br/>writes RCX<br/>inputs u_938200:8"]
F1_V3 -.->|call input / may| F0_O3
F1_O2 -->|value / def-use / must| F1_V1
F1_O1 -->|value / def-use / must| F1_V3
F1_O1 -->|value / def-use / must| F1_V4
F1_V1 -->|value / def-use / must| F1_O1
F1_V2 -->|value / def-use / must| F1_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F1_V2_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V2_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **19**; nodes: **17**; edges: **16**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["tail_adjustor_caller / V1 call effect<br/>RAX<br/>def O3"])
F0_V4(["tail_adjustor_caller / V4 SSA output<br/>u_938328:8<br/>def O4"])
F0_V5(["tail_adjustor_caller / V5 SSA output<br/>RAX<br/>def O5"])
F0_O3["tail_adjustor_caller / O3 CALL<br/>ram:0x938002<br/>inputs 0x938100:8"]
F0_O4["tail_adjustor_caller / O4 INT_ADD<br/>ram:0x938003<br/>writes u_938328:8<br/>inputs RAX, 0x1:8"]
F0_O5["tail_adjustor_caller / O5 COPY<br/>ram:0x938004<br/>writes RAX<br/>inputs u_938328:8"]
F2_V1(["tail_adjustor_method / V1 SSA output<br/>u_938300:8<br/>def O1"])
F2_V2(["tail_adjustor_method / V2 SSA output<br/>u_938308:8<br/>def O2"])
F2_V6(["tail_adjustor_method / V6 SSA output<br/>u_938328:8<br/>def O6"])
F2_V7(["tail_adjustor_method / V7 SSA output<br/>RAX<br/>def O7"])
F2_V8(["tail_adjustor_method / V8 local entry<br/>RCX"])
class F2_V8 entryPoint;
F2_O1["tail_adjustor_method / O1 INT_ADD<br/>ram:0x938200<br/>writes u_938300:8<br/>inputs RCX, 0x20:8"]
F2_O2["tail_adjustor_method / O2 LOAD<br/>ram:0x938201<br/>writes u_938308:8<br/>inputs 0x1:8, u_938300:8"]
class F2_O2 loadStoreOperation;
F2_O6["tail_adjustor_method / O6 INT_ADD<br/>ram:0x938205<br/>writes u_938328:8<br/>inputs u_938308:8, u_938320:8"]
F2_O7["tail_adjustor_method / O7 COPY<br/>ram:0x938206<br/>writes RAX<br/>inputs u_938328:8"]
F1_V2(("tail_adjustor_thunk / V2 SSA output<br/>RCX<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F1_V2 traversalOrigin;
F1_O3["tail_adjustor_thunk / O3 BRANCH<br/>ram:0x938102<br/>inputs 0x938200:8"]
F0_V1 -->|value / def-use / must / &#40;target&#40;tail_adjustor_method@ram:9667072&#41; &amp;&amp; target&#40;tail_adjustor_thunk@ram:9666816&#41;&#41;| F0_O4
F0_V4 -->|value / def-use / must / &#40;target&#40;tail_adjustor_method@ram:9667072&#41; &amp;&amp; target&#40;tail_adjustor_thunk@ram:9666816&#41;&#41;| F0_O5
F0_O3 -.->|call effect / return state / may / &#40;target&#40;tail_adjustor_method@ram:9667072&#41; &amp;&amp; target&#40;tail_adjustor_thunk@ram:9666816&#41;&#41; / call chain tail_adjustor_thunk@ram:9666816/g:2/call:9666818:0| F0_V1
F0_O4 -->|value / def-use / must / &#40;target&#40;tail_adjustor_method@ram:9667072&#41; &amp;&amp; target&#40;tail_adjustor_thunk@ram:9666816&#41;&#41;| F0_V4
F0_O5 -->|value / def-use / must / &#40;target&#40;tail_adjustor_method@ram:9667072&#41; &amp;&amp; target&#40;tail_adjustor_thunk@ram:9666816&#41;&#41;| F0_V5
F2_V1 -->|address / must / call chain tail_adjustor_thunk@ram:9666816/g:2/call:9666818:0| F2_O2
F2_V2 -->|value / def-use / must / call chain tail_adjustor_thunk@ram:9666816/g:2/call:9666818:0| F2_O6
F2_V6 -->|value / def-use / must / call chain tail_adjustor_thunk@ram:9666816/g:2/call:9666818:0| F2_O7
F2_V7 -.->|call effect / return state / may / &#40;target&#40;tail_adjustor_method@ram:9667072&#41; &amp;&amp; target&#40;tail_adjustor_thunk@ram:9666816&#41;&#41; / call chain tail_adjustor_thunk@ram:9666816/g:2/call:9666818:0| F1_O3
F2_V8 -->|value / def-use / must / call chain tail_adjustor_thunk@ram:9666816/g:2/call:9666818:0| F2_O1
F2_O1 -->|value / def-use / must / call chain tail_adjustor_thunk@ram:9666816/g:2/call:9666818:0| F2_V1
F2_O2 -->|value / def-use / must / call chain tail_adjustor_thunk@ram:9666816/g:2/call:9666818:0| F2_V2
F2_O6 -->|value / def-use / must / call chain tail_adjustor_thunk@ram:9666816/g:2/call:9666818:0| F2_V6
F2_O7 -->|value / def-use / must / call chain tail_adjustor_thunk@ram:9666816/g:2/call:9666818:0| F2_V7
F1_V2 -.->|call input / may / call chain tail_adjustor_thunk@ram:9666816/g:2/call:9666818:0| F2_V8
F1_O3 -.->|call effect / return state / may / &#40;target&#40;tail_adjustor_method@ram:9667072&#41; &amp;&amp; target&#40;tail_adjustor_thunk@ram:9666816&#41;&#41; / call chain tail_adjustor_thunk@ram:9666816/g:2/call:9666818:0| F0_O3
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 4: tail_adjustor_method / V6 SSA output / u_938328:8

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **31**; nodes: **27**; edges: **27**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V2(["tail_adjustor_caller / V2 SSA output<br/>stack:0x20:8<br/>def O1"])
F0_V6(["tail_adjustor_caller / V6 local entry<br/>RDX"])
class F0_V6 entryPoint;
F0_O1["tail_adjustor_caller / O1 COPY<br/>ram:0x938000<br/>writes stack:0x20:8<br/>inputs RDX"]
F0_O3["tail_adjustor_caller / O3 CALL<br/>ram:0x938002<br/>inputs 0x938100:8"]
F2_V1(["tail_adjustor_method / V1 SSA output<br/>u_938300:8<br/>def O1"])
F2_V2(["tail_adjustor_method / V2 SSA output<br/>u_938308:8<br/>def O2"])
F2_V3(["tail_adjustor_method / V3 SSA output<br/>u_938310:8<br/>def O3"])
F2_V4(["tail_adjustor_method / V4 SSA output<br/>u_938318:8<br/>def O4"])
F2_V5(["tail_adjustor_method / V5 SSA output<br/>u_938320:8<br/>def O5"])
F2_V6(("tail_adjustor_method / V6 SSA output<br/>u_938328:8<br/>def O6<br/>[TRAVERSAL ORIGIN]"))
class F2_V6 traversalOrigin;
F2_V8(["tail_adjustor_method / V8 local entry<br/>RCX"])
class F2_V8 entryPoint;
F2_V9(["tail_adjustor_method / V9 constant<br/>0x20:8<br/>0x20"])
class F2_V9 constantValue;
F2_V10(["tail_adjustor_method / V10 constant<br/>0x1:8<br/>0x1"])
class F2_V10 constantValue;
F2_V11(["tail_adjustor_method / V11 local entry<br/>stack:0x28:8"])
class F2_V11 entryPoint;
F2_V12(["tail_adjustor_method / V12 constant<br/>0x40:8<br/>0x40"])
class F2_V12 constantValue;
F2_O1["tail_adjustor_method / O1 INT_ADD<br/>ram:0x938200<br/>writes u_938300:8<br/>inputs RCX, 0x20:8"]
F2_O2["tail_adjustor_method / O2 LOAD<br/>ram:0x938201<br/>writes u_938308:8<br/>inputs 0x1:8, u_938300:8"]
class F2_O2 loadStoreOperation;
F2_O3["tail_adjustor_method / O3 COPY<br/>ram:0x938202<br/>writes u_938310:8<br/>inputs stack:0x28:8"]
F2_O4["tail_adjustor_method / O4 INT_ADD<br/>ram:0x938203<br/>writes u_938318:8<br/>inputs u_938310:8, 0x40:8"]
F2_O5["tail_adjustor_method / O5 LOAD<br/>ram:0x938204<br/>writes u_938320:8<br/>inputs 0x1:8, u_938318:8"]
class F2_O5 loadStoreOperation;
F2_O6["tail_adjustor_method / O6 INT_ADD<br/>ram:0x938205<br/>writes u_938328:8<br/>inputs u_938308:8, u_938320:8"]
F1_V1(["tail_adjustor_thunk / V1 SSA output<br/>u_938200:8<br/>def O1"])
F1_V2(["tail_adjustor_thunk / V2 SSA output<br/>RCX<br/>def O2"])
F1_V3(["tail_adjustor_thunk / V3 local entry<br/>RCX"])
class F1_V3 entryPoint;
F1_V4(["tail_adjustor_thunk / V4 constant<br/>0x10:8<br/>0x10"])
class F1_V4 constantValue;
F1_O1["tail_adjustor_thunk / O1 INT_SUB<br/>ram:0x938100<br/>writes u_938200:8<br/>inputs RCX, 0x10:8"]
F1_O2["tail_adjustor_thunk / O2 COPY<br/>ram:0x938101<br/>writes RCX<br/>inputs u_938200:8"]
F2_V11 -.->|call input / may / target&#40;tail_adjustor_thunk@ram:9666816&#41;| F0_V2
F0_O1 -->|value / def-use / must / target&#40;tail_adjustor_thunk@ram:9666816&#41;| F0_V6
F0_V2 -->|value / def-use / must / target&#40;tail_adjustor_thunk@ram:9666816&#41;| F0_O1
F1_V3 -.->|call input / may| F0_O3
F2_O2 -->|address / must| F2_V1
F2_O6 -->|value / def-use / must| F2_V2
F2_O4 -->|value / def-use / must| F2_V3
F2_O5 -->|address / must| F2_V4
F2_O6 -->|value / def-use / must| F2_V5
F2_O1 -->|value / def-use / must| F2_V8
F2_O1 -->|value / def-use / must| F2_V9
F2_O2 -->|value / def-use / must| F2_V10
F2_O5 -->|value / def-use / must| F2_V10
F2_O3 -->|value / def-use / must| F2_V11
F2_O4 -->|value / def-use / must| F2_V12
F2_V1 -->|value / def-use / must| F2_O1
F2_V2 -->|value / def-use / must| F2_O2
F2_V3 -->|value / def-use / must| F2_O3
F2_V4 -->|value / def-use / must| F2_O4
F2_V5 -->|value / def-use / must| F2_O5
F2_V6 -->|value / def-use / must| F2_O6
F1_O2 -->|value / def-use / must| F1_V1
F2_V8 -.->|call input / may| F1_V2
F1_O1 -->|value / def-use / must| F1_V3
F1_O1 -->|value / def-use / must| F1_V4
F1_V1 -->|value / def-use / must| F1_O1
F1_V2 -->|value / def-use / must| F1_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F2_V6_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F2_V6_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **11**; nodes: **10**; edges: **9**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["tail_adjustor_caller / V1 call effect<br/>RAX<br/>def O3"])
F0_V4(["tail_adjustor_caller / V4 SSA output<br/>u_938328:8<br/>def O4"])
F0_V5(["tail_adjustor_caller / V5 SSA output<br/>RAX<br/>def O5"])
F0_O3["tail_adjustor_caller / O3 CALL<br/>ram:0x938002<br/>inputs 0x938100:8"]
F0_O4["tail_adjustor_caller / O4 INT_ADD<br/>ram:0x938003<br/>writes u_938328:8<br/>inputs RAX, 0x1:8"]
F0_O5["tail_adjustor_caller / O5 COPY<br/>ram:0x938004<br/>writes RAX<br/>inputs u_938328:8"]
F2_V6(("tail_adjustor_method / V6 SSA output<br/>u_938328:8<br/>def O6<br/>[TRAVERSAL ORIGIN]"))
class F2_V6 traversalOrigin;
F2_V7(["tail_adjustor_method / V7 SSA output<br/>RAX<br/>def O7"])
F2_O7["tail_adjustor_method / O7 COPY<br/>ram:0x938206<br/>writes RAX<br/>inputs u_938328:8"]
F1_O3["tail_adjustor_thunk / O3 BRANCH<br/>ram:0x938102<br/>inputs 0x938200:8"]
F0_V1 -->|value / def-use / must / &#40;target&#40;tail_adjustor_method@ram:9667072&#41; &amp;&amp; target&#40;tail_adjustor_thunk@ram:9666816&#41;&#41;| F0_O4
F0_V4 -->|value / def-use / must / &#40;target&#40;tail_adjustor_method@ram:9667072&#41; &amp;&amp; target&#40;tail_adjustor_thunk@ram:9666816&#41;&#41;| F0_O5
F0_O3 -.->|call effect / return state / may / &#40;target&#40;tail_adjustor_method@ram:9667072&#41; &amp;&amp; target&#40;tail_adjustor_thunk@ram:9666816&#41;&#41;| F0_V1
F0_O4 -->|value / def-use / must / &#40;target&#40;tail_adjustor_method@ram:9667072&#41; &amp;&amp; target&#40;tail_adjustor_thunk@ram:9666816&#41;&#41;| F0_V4
F0_O5 -->|value / def-use / must / &#40;target&#40;tail_adjustor_method@ram:9667072&#41; &amp;&amp; target&#40;tail_adjustor_thunk@ram:9666816&#41;&#41;| F0_V5
F2_V6 -->|value / def-use / must| F2_O7
F2_V7 -.->|call effect / return state / may / &#40;target&#40;tail_adjustor_method@ram:9667072&#41; &amp;&amp; target&#40;tail_adjustor_thunk@ram:9666816&#41;&#41;| F1_O3
F2_O7 -->|value / def-use / must| F2_V7
F1_O3 -.->|call effect / return state / may / &#40;target&#40;tail_adjustor_method@ram:9667072&#41; &amp;&amp; target&#40;tail_adjustor_thunk@ram:9666816&#41;&#41;| F0_O3
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```
