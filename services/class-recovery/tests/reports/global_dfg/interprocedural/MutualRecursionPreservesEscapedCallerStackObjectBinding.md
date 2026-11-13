# Global DFG Integration Report: MutualRecursionPreservesEscapedCallerStackObjectBinding

The caller passes an exact stack-local object into function A. A calls B after decrementing depth; B calls A with the same pointer. The A base case writes object+8 while both functions write a same-offset local relative to their own RSP. Check that the original caller object remains bound through the mutual cycle, the concrete write retains all callsite provenance, and the unresolved recursive frontier stays explicit.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["mutual_stack_object_owner<br/>ram:0xa21f00"])
CALL_F1(["mutual_stack_writer_A<br/>ram:0xa22000"])
CALL_F2(["mutual_stack_writer_B<br/>ram:0xa22100"])
CALL_F0 -->|O5 at ram:0xa21f04 / direct| CALL_F1
CALL_F1 -->|O4 at ram:0xa22003 / direct| CALL_F2
CALL_F2 -->|O3 at ram:0xa22102 / direct| CALL_F1
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use an immutable analysis-owned view (epoch 1) pinned to Global DFG target revision 1. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| mutual_stack_object_owner | class-recovery-stack-origin-fixture | yes | none |
| mutual_stack_writer_A | class-recovery-stack-origin-fixture | yes | none |
| mutual_stack_writer_B | class-recovery-stack-origin-fixture | yes | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| mutual_stack_object_owner | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| mutual_stack_writer_A | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| mutual_stack_writer_B | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| mutual_stack_object_owner | ram:0xa21f00 | 2 | 9 | 15 | 1 | 1 | yes |
| mutual_stack_writer_A | ram:0xa22000 | 4 | 10 | 15 | 1 | 2 | yes |
| mutual_stack_writer_B | ram:0xa22100 | 2 | 4 | 9 | 1 | 1 | yes |

## Query observations

- The memory query is rooted at the caller's local object, then rebased through exact RCX call arguments on each A/B hop. Direct RSP-relative stores remain activation-local and are shown separately.

### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| mutual_stack_object_owner@ram:10624768/g:1/call:10624772:0 | mutual_stack_writer_A | `RDX` | No direct callee LOAD supplied | mutual_stack_object_owner SSA output V5 (`RDX`): local SSA value | No exact caller STORE in query provenance | complete |
| mutual_stack_object_owner@ram:10624768/g:1/call:10624772:0 | mutual_stack_writer_A | `RCX` | No direct callee LOAD supplied | mutual_stack_object_owner SSA output V4 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |
| mutual_stack_writer_A@ram:10625024/g:2/call:10625027:0 | mutual_stack_writer_B | `RCX` | No direct callee LOAD supplied | local entry (`register:0x8:8`): ImplicitEntryRef; no persistent local node when `register:16:8 != const:0:8` | No exact caller STORE in query provenance | complete |
| mutual_stack_writer_A@ram:10625024/g:2/call:10625027:0 | mutual_stack_writer_B | `RDX` | No direct callee LOAD supplied | local entry (`register:0x10:8`): ImplicitEntryRef; no persistent local node when `register:16:8 != const:0:8` | No exact caller STORE in query provenance | complete |
| mutual_stack_writer_B@ram:10625280/g:3/call:10625282:0 | mutual_stack_writer_A | `RDX` | No direct callee LOAD supplied | local entry (`register:0x10:8`): ImplicitEntryRef; no persistent local node | No exact caller STORE in query provenance | complete |
| mutual_stack_writer_B@ram:10625280/g:3/call:10625282:0 | mutual_stack_writer_A | `RCX` | No direct callee LOAD supplied | local entry (`register:0x8:8`): ImplicitEntryRef; no persistent local node | No exact caller STORE in query provenance | complete |

## Function mutual_stack_object_owner

Entry: ram:0xa21f00; local graph revision: 1; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
unsigned int mutual_stack_object_owner(void) {
    unsigned char local_object[0x20];
    mutual_stack_writer_A(local_object, 2);
    return *(unsigned int *)(local_object + 8);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa21f00 | 0 | INT_SUB | RSP | RSP, 0x38:8 |
| ram:0xa21f01 | 0 | INT_ADD | u_a22000:8 | RSP, 0x18:8 |
| ram:0xa21f02 | 0 | COPY | RCX | u_a22000:8 |
| ram:0xa21f03 | 0 | COPY | RDX | 0x2:8 |
| ram:0xa21f04 | 0 | CALL | — | 0xa22000:8, RCX, RDX |
| ram:0xa21f05 | 0 | INT_ADD | u_a22008:8 | u_a22000:8, 0x8:8 |
| ram:0xa21f06 | 0 | LOAD | u_a22010:4 | 0x1:8, u_a22008:8 |
| ram:0xa21f07 | 0 | INT_ADD | RSP | RSP, 0x38:8 |
| ram:0xa21f08 | 0 | RETURN | — | u_a22010:4 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xa21f00 … ram:0xa21f04\nops=5"]
F0_B2["B2\nram:0xa21f05 … ram:0xa21f08\nops=4"]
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
F0_V1["V1 call effect\nRSP"]
F0_V8["V8 SSA output\nRSP"]
F0_V9["V9 local entry\nRSP"]
class F0_V9 entryPoint;
F0_V10["V10 constant\n0x38:8\n0x38"]
class F0_V10 constantValue;
F0_V11["V11 constant\n0x18:8\n0x18"]
class F0_V11 constantValue;
F0_V12["V12 constant\n0x2:8\n0x2"]
class F0_V12 constantValue;
F0_V13["V13 constant\n0xa22000:8\n0xa22000"]
class F0_V13 constantValue;
F0_V14["V14 constant\n0x8:8\n0x8"]
class F0_V14 constantValue;
F0_V15["V15 constant\n0x1:8\n0x1"]
class F0_V15 constantValue;
F0_O1["O1 INT_SUB\nB1"]
F0_O2["O2 INT_ADD\nB1"]
F0_O3["O3 COPY\nB1"]
F0_O4["O4 COPY\nB1"]
F0_O5["O5 CALL\nB1"]
F0_O6["O6 INT_ADD\nB2"]
F0_O7["O7 LOAD\nB2"]
class F0_O7 loadStoreOperation;
F0_O8["O8 INT_ADD\nB2"]
F0_O9["O9 RETURN\nB2"]
F0_V9 -->|input 0| F0_O1
F0_V10 -->|input 1| F0_O1
F0_O1 -->|writes RSP / input 0| F0_O2
F0_V11 -->|input 1| F0_O2
F0_O2 -->|writes u_a22000:8 / input 0| F0_O3
F0_V12 -->|input 0| F0_O4
F0_V13 -->|input 0| F0_O5
F0_O3 -->|writes RCX / input 1| F0_O5
F0_O4 -->|writes RDX / input 2| F0_O5
F0_O2 -->|writes u_a22000:8 / input 0| F0_O6
F0_V14 -->|input 1| F0_O6
F0_V15 -->|input 0| F0_O7
F0_O6 -->|writes u_a22008:8 / input 1| F0_O7
F0_V1 -->|input 0| F0_O8
F0_V10 -->|input 1| F0_O8
F0_O8 -->|writes RSP| F0_V8
F0_O7 -->|writes u_a22010:4 / input 0| F0_O9
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa21f00 + 0 | INT_SUB | V9, V10 | V2 | true | exact under CFG |
| O2 | B1 | ram:0xa21f01 + 0 | INT_ADD | V2, V11 | V3 | true | exact under CFG |
| O3 | B1 | ram:0xa21f02 + 0 | COPY | V3 | V4 | true | exact under CFG |
| O4 | B1 | ram:0xa21f03 + 0 | COPY | V12 | V5 | true | exact under CFG |
| O5 | B1 | ram:0xa21f04 + 0 | CALL | V13, V4, V5 | — | true | exact under CFG |
| O6 | B2 | ram:0xa21f05 + 0 | INT_ADD | V3, V14 | V6 | true | exact under CFG |
| O7 | B2 | ram:0xa21f06 + 0 | LOAD | V15, V6 | V7 | true | exact under CFG |
| O8 | B2 | ram:0xa21f07 + 0 | INT_ADD | V1, V10 | V8 | true | exact under CFG |
| O9 | B2 | ram:0xa21f08 + 0 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RSP | O5 | — |  | yes |
| V2 | SSA output | RSP | O1 | — |  | yes |
| V3 | SSA output | u_a22000:8 | O2 | — |  | yes |
| V4 | SSA output | RCX | O3 | — |  | yes |
| V5 | SSA output | RDX | O4 | — |  | yes |
| V6 | SSA output | u_a22008:8 | O6 | — |  | yes |
| V7 | SSA output | u_a22010:4 | O7 | — |  | yes |
| V8 | SSA output | RSP | O8 | — |  | yes |
| V9 | local entry | RSP | — | — |  | yes |
| V10 | constant | 0x38:8 | — | 0x38 |  | yes |
| V11 | constant | 0x18:8 | — | 0x18 |  | yes |
| V12 | constant | 0x2:8 | — | 0x2 |  | yes |
| V13 | constant | 0xa22000:8 | — | 0xa22000 |  | yes |
| V14 | constant | 0x8:8 | — | 0x8 |  | yes |
| V15 | constant | 0x1:8 | — | 0x1 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RSP (register offset 0x20, 8 bytes) | O1 INT_SUB input[0] | V9 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O2 INT_ADD input[0] | V2 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O3 COPY input[0] | V3 | u_a22000:8 |
| RSP (register offset 0x20, 8 bytes) | O5 CALL input[1] | V4 | RCX (register offset 0x8, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O6 INT_ADD input[0] | V3 | u_a22000:8 |
| RSP (register offset 0x20, 8 bytes) | O7 LOAD input[1] | V6 | u_a22008:8 |
| RSP (register offset 0x20, 8 bytes) | O9 RETURN input[0] | V7 | u_a22010:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RDX (register offset 0x10, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RSP (register offset 0x20, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| mutual_stack_object_owner@ram:10624768/g:1/call:10624772:0 | 0 | O5 | V13 | 0xa22000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O7 | LOAD | V6 | V7 | 4 | none observed | yes |

## Function mutual_stack_writer_A

Entry: ram:0xa22000; local graph revision: 2; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void mutual_stack_writer_A(unsigned char *object, unsigned int depth) {
    if (depth == 0) {
        unsigned int activation_local = 0xe1; // A RSP - 0x18
        (void)activation_local;
        *(unsigned int *)(object + 8) = 0x5a;
        return;
    }
    mutual_stack_writer_B(object, depth - 1);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa22000 | 0 | INT_EQUAL | u_a22100:1 | RDX, 0x0:8 |
| ram:0xa22001 | 0 | CBRANCH | — | 0xa22020:8, u_a22100:1 |
| ram:0xa22002 | 0 | INT_SUB | u_a22108:8 | RDX, 0x1:8 |
| ram:0xa22003 | 0 | CALL | — | 0xa22100:8, RCX, u_a22108:8 |
| ram:0xa22004 | 0 | RETURN | — | 0x0:8 |
| ram:0xa22020 | 0 | INT_SUB | u_a22110:8 | RSP, 0x18:8 |
| ram:0xa22021 | 0 | STORE | — | 0x1:8, u_a22110:8, 0xe1:4 |
| ram:0xa22022 | 0 | INT_ADD | u_a22118:8 | RCX, 0x8:8 |
| ram:0xa22023 | 0 | STORE | — | 0x1:8, u_a22118:8, 0x5a:4 |
| ram:0xa22024 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0xa22000 … ram:0xa22001\nops=2"]
F1_B2["B2\nram:0xa22002 … ram:0xa22003\nops=2"]
F1_B3["B3\nram:0xa22004 … ram:0xa22004\nops=1"]
F1_B4["B4\nram:0xa22020 … ram:0xa22024\nops=5"]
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
| e2 | B1 | 0 | B4 | 0 | taken | RDX == 0x0:8 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | RDX != 0x0:8 | no |
| e4 | B2 | 0 | B3 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F1_V5["V5 local entry\nRDX"]
class F1_V5 entryPoint;
F1_V6["V6 constant\n0x0:8\n0x0"]
class F1_V6 constantValue;
F1_V7["V7 constant\n0xa22020:8\n0xa22020"]
class F1_V7 constantValue;
F1_V8["V8 constant\n0x1:8\n0x1"]
class F1_V8 constantValue;
F1_V9["V9 constant\n0xa22100:8\n0xa22100"]
class F1_V9 constantValue;
F1_V10["V10 local entry\nRCX"]
class F1_V10 entryPoint;
F1_V11["V11 local entry\nRSP"]
class F1_V11 entryPoint;
F1_V12["V12 constant\n0x18:8\n0x18"]
class F1_V12 constantValue;
F1_V13["V13 constant\n0xe1:4\n0xe1"]
class F1_V13 constantValue;
F1_V14["V14 constant\n0x8:8\n0x8"]
class F1_V14 constantValue;
F1_V15["V15 constant\n0x5a:4\n0x5a"]
class F1_V15 constantValue;
F1_O1["O1 INT_EQUAL\nB1"]
F1_O2["O2 CBRANCH\nB1"]
F1_O3["O3 INT_SUB\nB2"]
F1_O4["O4 CALL\nB2"]
F1_O5["O5 RETURN\nB3"]
F1_O6["O6 INT_SUB\nB4"]
F1_O7["O7 STORE\nB4"]
class F1_O7 loadStoreOperation;
F1_O8["O8 INT_ADD\nB4"]
F1_O9["O9 STORE\nB4"]
class F1_O9 loadStoreOperation;
F1_O10["O10 RETURN\nB4"]
F1_V5 -->|input 0| F1_O1
F1_V6 -->|input 1| F1_O1
F1_V7 -->|input 0| F1_O2
F1_O1 -->|writes u_a22100:1 / input 1| F1_O2
F1_V5 -->|input 0| F1_O3
F1_V8 -->|input 1| F1_O3
F1_V9 -->|input 0| F1_O4
F1_V10 -->|input 1| F1_O4
F1_O3 -->|writes u_a22108:8 / input 2| F1_O4
F1_V6 -->|input 0| F1_O5
F1_V11 -->|input 0| F1_O6
F1_V12 -->|input 1| F1_O6
F1_V8 -->|input 0| F1_O7
F1_O6 -->|writes u_a22110:8 / input 1| F1_O7
F1_V13 -->|input 2| F1_O7
F1_V10 -->|input 0| F1_O8
F1_V14 -->|input 1| F1_O8
F1_V8 -->|input 0| F1_O9
F1_O8 -->|writes u_a22118:8 / input 1| F1_O9
F1_V15 -->|input 2| F1_O9
F1_V6 -->|input 0| F1_O10
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa22000 + 0 | INT_EQUAL | V5, V6 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xa22001 + 0 | CBRANCH | V7, V1 | — | true | exact under CFG |
| O3 | B2 | ram:0xa22002 + 0 | INT_SUB | V5, V8 | V2 | (true && RDX != 0x0:8) | exact under CFG |
| O4 | B2 | ram:0xa22003 + 0 | CALL | V9, V10, V2 | — | (true && RDX != 0x0:8) | exact under CFG |
| O5 | B3 | ram:0xa22004 + 0 | RETURN | V6 | — | (true && RDX != 0x0:8) | exact under CFG |
| O6 | B4 | ram:0xa22020 + 0 | INT_SUB | V11, V12 | V3 | (true && RDX == 0x0:8) | exact under CFG |
| O7 | B4 | ram:0xa22021 + 0 | STORE | V8, V3, V13 | — | (true && RDX == 0x0:8) | exact under CFG |
| O8 | B4 | ram:0xa22022 + 0 | INT_ADD | V10, V14 | V4 | (true && RDX == 0x0:8) | exact under CFG |
| O9 | B4 | ram:0xa22023 + 0 | STORE | V8, V4, V15 | — | (true && RDX == 0x0:8) | exact under CFG |
| O10 | B4 | ram:0xa22024 + 0 | RETURN | V6 | — | (true && RDX == 0x0:8) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_a22100:1 | O1 | — |  | yes |
| V2 | SSA output | u_a22108:8 | O3 | — |  | yes |
| V3 | SSA output | u_a22110:8 | O6 | — |  | yes |
| V4 | SSA output | u_a22118:8 | O8 | — |  | yes |
| V5 | local entry | RDX | — | — |  | yes |
| V6 | constant | 0x0:8 | — | 0x0 |  | yes |
| V7 | constant | 0xa22020:8 | — | 0xa22020 |  | yes |
| V8 | constant | 0x1:8 | — | 0x1 |  | yes |
| V9 | constant | 0xa22100:8 | — | 0xa22100 |  | yes |
| V10 | local entry | RCX | — | — |  | yes |
| V11 | local entry | RSP | — | — |  | yes |
| V12 | constant | 0x18:8 | — | 0x18 |  | yes |
| V13 | constant | 0xe1:4 | — | 0xe1 |  | yes |
| V14 | constant | 0x8:8 | — | 0x8 |  | yes |
| V15 | constant | 0x5a:4 | — | 0x5a |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RDX (register offset 0x10, 8 bytes) | O1 INT_EQUAL input[0] | V5 | RDX (register offset 0x10, 8 bytes) |
| RDX (register offset 0x10, 8 bytes) | O2 CBRANCH input[1] | V1 | u_a22100:1 |
| RDX (register offset 0x10, 8 bytes) | O3 INT_SUB input[0] | V5 | RDX (register offset 0x10, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O4 CALL input[1] | V10 | RCX (register offset 0x8, 8 bytes) |
| RDX (register offset 0x10, 8 bytes) | O4 CALL input[2] | V2 | u_a22108:8 |
| RSP (register offset 0x20, 8 bytes) | O6 INT_SUB input[0] | V11 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O7 STORE input[1] | V3 | u_a22110:8 |
| RCX (register offset 0x8, 8 bytes) | O8 INT_ADD input[0] | V10 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O9 STORE input[1] | V4 | u_a22118:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RDX (register offset 0x10, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RSP (register offset 0x20, 8 bytes) | may read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| mutual_stack_writer_A@ram:10625024/g:2/call:10625027:0 | 0 | O4 | V9 | 0xa22100 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O7 | STORE | V3 | V13 | 4 | none observed | yes |
| M2 | O9 | STORE | V4 | V15 | 4 | M1 | yes |

## Function mutual_stack_writer_B

Entry: ram:0xa22100; local graph revision: 3; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void mutual_stack_writer_B(unsigned char *object, unsigned int depth) {
    unsigned int activation_local = 0xe2; // B RSP - 0x18
    (void)activation_local;
    mutual_stack_writer_A(object, depth);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa22100 | 0 | INT_SUB | u_a22200:8 | RSP, 0x18:8 |
| ram:0xa22101 | 0 | STORE | — | 0x1:8, u_a22200:8, 0xe2:4 |
| ram:0xa22102 | 0 | CALL | — | 0xa22000:8, RCX, RDX |
| ram:0xa22103 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0xa22100 … ram:0xa22102\nops=3"]
F2_B2["B2\nram:0xa22103 … ram:0xa22103\nops=1"]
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
F2_V2["V2 local entry\nRSP"]
class F2_V2 entryPoint;
F2_V3["V3 constant\n0x18:8\n0x18"]
class F2_V3 constantValue;
F2_V4["V4 constant\n0x1:8\n0x1"]
class F2_V4 constantValue;
F2_V5["V5 constant\n0xe2:4\n0xe2"]
class F2_V5 constantValue;
F2_V6["V6 constant\n0xa22000:8\n0xa22000"]
class F2_V6 constantValue;
F2_V7["V7 local entry\nRCX"]
class F2_V7 entryPoint;
F2_V8["V8 local entry\nRDX"]
class F2_V8 entryPoint;
F2_V9["V9 constant\n0x0:8\n0x0"]
class F2_V9 constantValue;
F2_O1["O1 INT_SUB\nB1"]
F2_O2["O2 STORE\nB1"]
class F2_O2 loadStoreOperation;
F2_O3["O3 CALL\nB1"]
F2_O4["O4 RETURN\nB2"]
F2_V2 -->|input 0| F2_O1
F2_V3 -->|input 1| F2_O1
F2_V4 -->|input 0| F2_O2
F2_O1 -->|writes u_a22200:8 / input 1| F2_O2
F2_V5 -->|input 2| F2_O2
F2_V6 -->|input 0| F2_O3
F2_V7 -->|input 1| F2_O3
F2_V8 -->|input 2| F2_O3
F2_V9 -->|input 0| F2_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa22100 + 0 | INT_SUB | V2, V3 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xa22101 + 0 | STORE | V4, V1, V5 | — | true | exact under CFG |
| O3 | B1 | ram:0xa22102 + 0 | CALL | V6, V7, V8 | — | true | exact under CFG |
| O4 | B2 | ram:0xa22103 + 0 | RETURN | V9 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_a22200:8 | O1 | — |  | yes |
| V2 | local entry | RSP | — | — |  | yes |
| V3 | constant | 0x18:8 | — | 0x18 |  | yes |
| V4 | constant | 0x1:8 | — | 0x1 |  | yes |
| V5 | constant | 0xe2:4 | — | 0xe2 |  | yes |
| V6 | constant | 0xa22000:8 | — | 0xa22000 |  | yes |
| V7 | local entry | RCX | — | — |  | yes |
| V8 | local entry | RDX | — | — |  | yes |
| V9 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RSP (register offset 0x20, 8 bytes) | O1 INT_SUB input[0] | V2 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O2 STORE input[1] | V1 | u_a22200:8 |
| RCX (register offset 0x8, 8 bytes) | O3 CALL input[1] | V7 | RCX (register offset 0x8, 8 bytes) |
| RDX (register offset 0x10, 8 bytes) | O3 CALL input[2] | V8 | RDX (register offset 0x10, 8 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RDX (register offset 0x10, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RSP (register offset 0x20, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| mutual_stack_writer_B@ram:10625280/g:3/call:10625282:0 | 0 | O3 | V6 | 0xa22000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | STORE | V1 | V5 | 4 | none observed | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: mutual_stack_writer_A / V15 constant / 0x5a:4

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **1**; nodes: **1**; edges: **0**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V15(("mutual_stack_writer_A / V15 constant<br/>0x5a:4<br/>0x5a<br/>[TRAVERSAL ORIGIN]"))
class F1_V15 constantValueOrigin;
classDef constantValueOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward traversal

Completeness: **partial**; reason: `unknown_store_aliases`; traversed states: **2**; nodes: **2**; edges: **1**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V15(("mutual_stack_writer_A / V15 constant<br/>0x5a:4<br/>0x5a<br/>[TRAVERSAL ORIGIN]"))
class F1_V15 constantValueOrigin;
F1_O9["mutual_stack_writer_A / O9 STORE<br/>ram:0xa22023<br/>inputs 0x1:8, u_a22118:8, 0x5a:4"]
class F1_O9 loadStoreOperation;
F1_V15 -->|value / def-use / must| F1_O9
classDef constantValueOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
F1_V15_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unknown_store_aliases<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V15_FORWARD_FRONTIER_0 traversalFrontier;
```

