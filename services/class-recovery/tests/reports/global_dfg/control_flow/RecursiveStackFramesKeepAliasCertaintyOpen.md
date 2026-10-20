# Global DFG Integration Report: RecursiveStackFramesKeepAliasCertaintyOpen

A self-recursive function and a mutually recursive pair each access function-relative stack slots. The same static offset and distinct offsets across recursive activations cannot prove must-alias or no-alias because the dynamic stack-frame bases are not identified. An acyclic control retains exact results.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["self_recursive_stack<br/>ram:0xa21400"])
CALL_F1(["mutual_stack_A<br/>ram:0xa21500"])
CALL_F2(["mutual_stack_B<br/>ram:0xa21600"])
CALL_F3(["acyclic_stack<br/>ram:0xa21700"])
CALL_F0 -->|O4 at ram:0xa21403 / direct| CALL_F0
CALL_F1 -->|O4 at ram:0xa21503 / direct| CALL_F2
CALL_F2 -->|O4 at ram:0xa21603 / direct| CALL_F1
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
class CALL_F3 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v20-5f7d80cdc7c42f7fbcb247c143604141ce24a0e240a06176525551bfa06f79be` (epoch 1) pinned to Global DFG target revision 1. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| self_recursive_stack | class-recovery-s1-15-stack-frame-effects-v1 | yes | none |
| mutual_stack_A | class-recovery-s1-15-stack-frame-effects-v1 | yes | none |
| mutual_stack_B | class-recovery-s1-15-stack-frame-effects-v1 | yes | none |
| acyclic_stack | class-recovery-s1-15-stack-frame-effects-v1 | yes | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| self_recursive_stack | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| mutual_stack_A | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| mutual_stack_B | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| acyclic_stack | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| self_recursive_stack | ram:0xa21400 | 2 | 9 | 15 | 1 | 3 | yes |
| mutual_stack_A | ram:0xa21500 | 2 | 9 | 15 | 1 | 3 | yes |
| mutual_stack_B | ram:0xa21600 | 2 | 9 | 15 | 1 | 3 | yes |
| acyclic_stack | ram:0xa21700 | 1 | 9 | 14 | 0 | 3 | yes |

## Query observations

No interprocedural query was required for this report.


## Function self_recursive_stack

Entry: ram:0xa21400; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct Frame { unsigned long long slot; unsigned long long adjacent; };
void self_recursive_stack(void) { Frame local; observe(local.slot); self_recursive_stack(); observe(local.slot); observe(local.adjacent); }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa21400 | 0 | INT_SUB | RSP | RSP, 0x40:8 |
| ram:0xa21401 | 0 | INT_ADD | u_a21500:8 | RSP, 0x20:8 |
| ram:0xa21402 | 0 | LOAD | u_a21510:8 | 0x1:8, u_a21500:8 |
| ram:0xa21403 | 0 | CALL | — | 0xa21400:8 |
| ram:0xa21404 | 0 | LOAD | u_a21518:8 | 0x1:8, u_a21500:8 |
| ram:0xa21405 | 0 | INT_ADD | u_a21508:8 | u_a21500:8, 0x8:8 |
| ram:0xa21406 | 0 | LOAD | u_a21520:8 | 0x1:8, u_a21508:8 |
| ram:0xa21407 | 0 | INT_ADD | RSP | RSP, 0x40:8 |
| ram:0xa21408 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xa21400 … ram:0xa21403\nops=4"]
F0_B2["B2\nram:0xa21404 … ram:0xa21408\nops=5"]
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
F0_V4["V4 SSA output\nu_a21510:8"]
F0_V5["V5 SSA output\nu_a21518:8"]
F0_V7["V7 SSA output\nu_a21520:8"]
F0_V8["V8 SSA output\nRSP"]
F0_V9["V9 local entry\nRSP"]
class F0_V9 entryPoint;
F0_V10["V10 constant\n0x40:8\n0x40"]
class F0_V10 constantValue;
F0_V11["V11 constant\n0x20:8\n0x20"]
class F0_V11 constantValue;
F0_V12["V12 constant\n0x1:8\n0x1"]
class F0_V12 constantValue;
F0_V13["V13 constant\n0xa21400:8\n0xa21400"]
class F0_V13 constantValue;
F0_V14["V14 constant\n0x8:8\n0x8"]
class F0_V14 constantValue;
F0_V15["V15 constant\n0x0:8\n0x0"]
class F0_V15 constantValue;
F0_O1["O1 INT_SUB\nB1"]
F0_O2["O2 INT_ADD\nB1"]
F0_O3["O3 LOAD\nB1"]
class F0_O3 loadStoreOperation;
F0_O4["O4 CALL\nB1"]
F0_O5["O5 LOAD\nB2"]
class F0_O5 loadStoreOperation;
F0_O6["O6 INT_ADD\nB2"]
F0_O7["O7 LOAD\nB2"]
class F0_O7 loadStoreOperation;
F0_O8["O8 INT_ADD\nB2"]
F0_O9["O9 RETURN\nB2"]
F0_V9 -->|input 0| F0_O1
F0_V10 -->|input 1| F0_O1
F0_O1 -->|writes RSP / input 0| F0_O2
F0_V11 -->|input 1| F0_O2
F0_V12 -->|input 0| F0_O3
F0_O2 -->|writes u_a21500:8 / input 1| F0_O3
F0_O3 -->|writes u_a21510:8| F0_V4
F0_V13 -->|input 0| F0_O4
F0_V12 -->|input 0| F0_O5
F0_O2 -->|writes u_a21500:8 / input 1| F0_O5
F0_O5 -->|writes u_a21518:8| F0_V5
F0_O2 -->|writes u_a21500:8 / input 0| F0_O6
F0_V14 -->|input 1| F0_O6
F0_V12 -->|input 0| F0_O7
F0_O6 -->|writes u_a21508:8 / input 1| F0_O7
F0_O7 -->|writes u_a21520:8| F0_V7
F0_V1 -->|input 0| F0_O8
F0_V10 -->|input 1| F0_O8
F0_O8 -->|writes RSP| F0_V8
F0_V15 -->|input 0| F0_O9
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa21400 + 0 | INT_SUB | V9, V10 | V2 | true | exact under CFG |
| O2 | B1 | ram:0xa21401 + 0 | INT_ADD | V2, V11 | V3 | true | exact under CFG |
| O3 | B1 | ram:0xa21402 + 0 | LOAD | V12, V3 | V4 | true | exact under CFG |
| O4 | B1 | ram:0xa21403 + 0 | CALL | V13 | — | true | exact under CFG |
| O5 | B2 | ram:0xa21404 + 0 | LOAD | V12, V3 | V5 | true | exact under CFG |
| O6 | B2 | ram:0xa21405 + 0 | INT_ADD | V3, V14 | V6 | true | exact under CFG |
| O7 | B2 | ram:0xa21406 + 0 | LOAD | V12, V6 | V7 | true | exact under CFG |
| O8 | B2 | ram:0xa21407 + 0 | INT_ADD | V1, V10 | V8 | true | exact under CFG |
| O9 | B2 | ram:0xa21408 + 0 | RETURN | V15 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RSP | O4 | — |  | yes |
| V2 | SSA output | RSP | O1 | — |  | yes |
| V3 | SSA output | u_a21500:8 | O2 | — |  | yes |
| V4 | SSA output | u_a21510:8 | O3 | — |  | yes |
| V5 | SSA output | u_a21518:8 | O5 | — |  | yes |
| V6 | SSA output | u_a21508:8 | O6 | — |  | yes |
| V7 | SSA output | u_a21520:8 | O7 | — |  | yes |
| V8 | SSA output | RSP | O8 | — |  | yes |
| V9 | local entry | RSP | — | — |  | yes |
| V10 | constant | 0x40:8 | — | 0x40 |  | yes |
| V11 | constant | 0x20:8 | — | 0x20 |  | yes |
| V12 | constant | 0x1:8 | — | 0x1 |  | yes |
| V13 | constant | 0xa21400:8 | — | 0xa21400 |  | yes |
| V14 | constant | 0x8:8 | — | 0x8 |  | yes |
| V15 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RSP (register offset 0x20, 8 bytes) | O1 INT_SUB input[0] | V9 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O2 INT_ADD input[0] | V2 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O3 LOAD input[1] | V3 | u_a21500:8 |
| RSP (register offset 0x20, 8 bytes) | O5 LOAD input[1] | V3 | u_a21500:8 |
| RSP (register offset 0x20, 8 bytes) | O6 INT_ADD input[0] | V3 | u_a21500:8 |
| RSP (register offset 0x20, 8 bytes) | O7 LOAD input[1] | V6 | u_a21508:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RSP (register offset 0x20, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| self_recursive_stack@ram:10621952/g:1/call:10621955:0 | 0 | O4 | V13 | 0xa21400 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O3 | LOAD | V3 | V4 | 8 | none observed | no |
| M2 | O5 | LOAD | V3 | V5 | 8 | M1 | yes |
| M3 | O7 | LOAD | V6 | V7 | 8 | M2 | yes |

## Function mutual_stack_A

Entry: ram:0xa21500; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct FrameA { unsigned long long slot; unsigned long long adjacent; };
void mutual_stack_A(void); void mutual_stack_B(void);
void mutual_stack_A(void) { FrameA local; observe(local.slot); mutual_stack_B(); observe(local.slot); observe(local.adjacent); }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa21500 | 0 | INT_SUB | RSP | RSP, 0x40:8 |
| ram:0xa21501 | 0 | INT_ADD | u_a21600:8 | RSP, 0x20:8 |
| ram:0xa21502 | 0 | LOAD | u_a21610:8 | 0x1:8, u_a21600:8 |
| ram:0xa21503 | 0 | CALL | — | 0xa21600:8 |
| ram:0xa21504 | 0 | LOAD | u_a21618:8 | 0x1:8, u_a21600:8 |
| ram:0xa21505 | 0 | INT_ADD | u_a21608:8 | u_a21600:8, 0x8:8 |
| ram:0xa21506 | 0 | LOAD | u_a21620:8 | 0x1:8, u_a21608:8 |
| ram:0xa21507 | 0 | INT_ADD | RSP | RSP, 0x40:8 |
| ram:0xa21508 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0xa21500 … ram:0xa21503\nops=4"]
F1_B2["B2\nram:0xa21504 … ram:0xa21508\nops=5"]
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
F1_V1["V1 call effect\nRSP"]
F1_V4["V4 SSA output\nu_a21610:8"]
F1_V5["V5 SSA output\nu_a21618:8"]
F1_V7["V7 SSA output\nu_a21620:8"]
F1_V8["V8 SSA output\nRSP"]
F1_V9["V9 local entry\nRSP"]
class F1_V9 entryPoint;
F1_V10["V10 constant\n0x40:8\n0x40"]
class F1_V10 constantValue;
F1_V11["V11 constant\n0x20:8\n0x20"]
class F1_V11 constantValue;
F1_V12["V12 constant\n0x1:8\n0x1"]
class F1_V12 constantValue;
F1_V13["V13 constant\n0xa21600:8\n0xa21600"]
class F1_V13 constantValue;
F1_V14["V14 constant\n0x8:8\n0x8"]
class F1_V14 constantValue;
F1_V15["V15 constant\n0x0:8\n0x0"]
class F1_V15 constantValue;
F1_O1["O1 INT_SUB\nB1"]
F1_O2["O2 INT_ADD\nB1"]
F1_O3["O3 LOAD\nB1"]
class F1_O3 loadStoreOperation;
F1_O4["O4 CALL\nB1"]
F1_O5["O5 LOAD\nB2"]
class F1_O5 loadStoreOperation;
F1_O6["O6 INT_ADD\nB2"]
F1_O7["O7 LOAD\nB2"]
class F1_O7 loadStoreOperation;
F1_O8["O8 INT_ADD\nB2"]
F1_O9["O9 RETURN\nB2"]
F1_V9 -->|input 0| F1_O1
F1_V10 -->|input 1| F1_O1
F1_O1 -->|writes RSP / input 0| F1_O2
F1_V11 -->|input 1| F1_O2
F1_V12 -->|input 0| F1_O3
F1_O2 -->|writes u_a21600:8 / input 1| F1_O3
F1_O3 -->|writes u_a21610:8| F1_V4
F1_V13 -->|input 0| F1_O4
F1_V12 -->|input 0| F1_O5
F1_O2 -->|writes u_a21600:8 / input 1| F1_O5
F1_O5 -->|writes u_a21618:8| F1_V5
F1_O2 -->|writes u_a21600:8 / input 0| F1_O6
F1_V14 -->|input 1| F1_O6
F1_V12 -->|input 0| F1_O7
F1_O6 -->|writes u_a21608:8 / input 1| F1_O7
F1_O7 -->|writes u_a21620:8| F1_V7
F1_V1 -->|input 0| F1_O8
F1_V10 -->|input 1| F1_O8
F1_O8 -->|writes RSP| F1_V8
F1_V15 -->|input 0| F1_O9
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa21500 + 0 | INT_SUB | V9, V10 | V2 | true | exact under CFG |
| O2 | B1 | ram:0xa21501 + 0 | INT_ADD | V2, V11 | V3 | true | exact under CFG |
| O3 | B1 | ram:0xa21502 + 0 | LOAD | V12, V3 | V4 | true | exact under CFG |
| O4 | B1 | ram:0xa21503 + 0 | CALL | V13 | — | true | exact under CFG |
| O5 | B2 | ram:0xa21504 + 0 | LOAD | V12, V3 | V5 | true | exact under CFG |
| O6 | B2 | ram:0xa21505 + 0 | INT_ADD | V3, V14 | V6 | true | exact under CFG |
| O7 | B2 | ram:0xa21506 + 0 | LOAD | V12, V6 | V7 | true | exact under CFG |
| O8 | B2 | ram:0xa21507 + 0 | INT_ADD | V1, V10 | V8 | true | exact under CFG |
| O9 | B2 | ram:0xa21508 + 0 | RETURN | V15 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RSP | O4 | — |  | yes |
| V2 | SSA output | RSP | O1 | — |  | yes |
| V3 | SSA output | u_a21600:8 | O2 | — |  | yes |
| V4 | SSA output | u_a21610:8 | O3 | — |  | yes |
| V5 | SSA output | u_a21618:8 | O5 | — |  | yes |
| V6 | SSA output | u_a21608:8 | O6 | — |  | yes |
| V7 | SSA output | u_a21620:8 | O7 | — |  | yes |
| V8 | SSA output | RSP | O8 | — |  | yes |
| V9 | local entry | RSP | — | — |  | yes |
| V10 | constant | 0x40:8 | — | 0x40 |  | yes |
| V11 | constant | 0x20:8 | — | 0x20 |  | yes |
| V12 | constant | 0x1:8 | — | 0x1 |  | yes |
| V13 | constant | 0xa21600:8 | — | 0xa21600 |  | yes |
| V14 | constant | 0x8:8 | — | 0x8 |  | yes |
| V15 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RSP (register offset 0x20, 8 bytes) | O1 INT_SUB input[0] | V9 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O2 INT_ADD input[0] | V2 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O3 LOAD input[1] | V3 | u_a21600:8 |
| RSP (register offset 0x20, 8 bytes) | O5 LOAD input[1] | V3 | u_a21600:8 |
| RSP (register offset 0x20, 8 bytes) | O6 INT_ADD input[0] | V3 | u_a21600:8 |
| RSP (register offset 0x20, 8 bytes) | O7 LOAD input[1] | V6 | u_a21608:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RSP (register offset 0x20, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| mutual_stack_A@ram:10622208/g:2/call:10622211:0 | 0 | O4 | V13 | 0xa21600 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O3 | LOAD | V3 | V4 | 8 | none observed | no |
| M2 | O5 | LOAD | V3 | V5 | 8 | M1 | yes |
| M3 | O7 | LOAD | V6 | V7 | 8 | M2 | yes |

## Function mutual_stack_B

Entry: ram:0xa21600; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct FrameB { unsigned long long slot; unsigned long long adjacent; };
void mutual_stack_A(void); void mutual_stack_B(void);
void mutual_stack_B(void) { FrameB local; observe(local.slot); mutual_stack_A(); observe(local.slot); observe(local.adjacent); }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa21600 | 0 | INT_SUB | RSP | RSP, 0x40:8 |
| ram:0xa21601 | 0 | INT_ADD | u_a21700:8 | RSP, 0x20:8 |
| ram:0xa21602 | 0 | LOAD | u_a21710:8 | 0x1:8, u_a21700:8 |
| ram:0xa21603 | 0 | CALL | — | 0xa21500:8 |
| ram:0xa21604 | 0 | LOAD | u_a21718:8 | 0x1:8, u_a21700:8 |
| ram:0xa21605 | 0 | INT_ADD | u_a21708:8 | u_a21700:8, 0x8:8 |
| ram:0xa21606 | 0 | LOAD | u_a21720:8 | 0x1:8, u_a21708:8 |
| ram:0xa21607 | 0 | INT_ADD | RSP | RSP, 0x40:8 |
| ram:0xa21608 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0xa21600 … ram:0xa21603\nops=4"]
F2_B2["B2\nram:0xa21604 … ram:0xa21608\nops=5"]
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
F2_V1["V1 call effect\nRSP"]
F2_V4["V4 SSA output\nu_a21710:8"]
F2_V5["V5 SSA output\nu_a21718:8"]
F2_V7["V7 SSA output\nu_a21720:8"]
F2_V8["V8 SSA output\nRSP"]
F2_V9["V9 local entry\nRSP"]
class F2_V9 entryPoint;
F2_V10["V10 constant\n0x40:8\n0x40"]
class F2_V10 constantValue;
F2_V11["V11 constant\n0x20:8\n0x20"]
class F2_V11 constantValue;
F2_V12["V12 constant\n0x1:8\n0x1"]
class F2_V12 constantValue;
F2_V13["V13 constant\n0xa21500:8\n0xa21500"]
class F2_V13 constantValue;
F2_V14["V14 constant\n0x8:8\n0x8"]
class F2_V14 constantValue;
F2_V15["V15 constant\n0x0:8\n0x0"]
class F2_V15 constantValue;
F2_O1["O1 INT_SUB\nB1"]
F2_O2["O2 INT_ADD\nB1"]
F2_O3["O3 LOAD\nB1"]
class F2_O3 loadStoreOperation;
F2_O4["O4 CALL\nB1"]
F2_O5["O5 LOAD\nB2"]
class F2_O5 loadStoreOperation;
F2_O6["O6 INT_ADD\nB2"]
F2_O7["O7 LOAD\nB2"]
class F2_O7 loadStoreOperation;
F2_O8["O8 INT_ADD\nB2"]
F2_O9["O9 RETURN\nB2"]
F2_V9 -->|input 0| F2_O1
F2_V10 -->|input 1| F2_O1
F2_O1 -->|writes RSP / input 0| F2_O2
F2_V11 -->|input 1| F2_O2
F2_V12 -->|input 0| F2_O3
F2_O2 -->|writes u_a21700:8 / input 1| F2_O3
F2_O3 -->|writes u_a21710:8| F2_V4
F2_V13 -->|input 0| F2_O4
F2_V12 -->|input 0| F2_O5
F2_O2 -->|writes u_a21700:8 / input 1| F2_O5
F2_O5 -->|writes u_a21718:8| F2_V5
F2_O2 -->|writes u_a21700:8 / input 0| F2_O6
F2_V14 -->|input 1| F2_O6
F2_V12 -->|input 0| F2_O7
F2_O6 -->|writes u_a21708:8 / input 1| F2_O7
F2_O7 -->|writes u_a21720:8| F2_V7
F2_V1 -->|input 0| F2_O8
F2_V10 -->|input 1| F2_O8
F2_O8 -->|writes RSP| F2_V8
F2_V15 -->|input 0| F2_O9
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa21600 + 0 | INT_SUB | V9, V10 | V2 | true | exact under CFG |
| O2 | B1 | ram:0xa21601 + 0 | INT_ADD | V2, V11 | V3 | true | exact under CFG |
| O3 | B1 | ram:0xa21602 + 0 | LOAD | V12, V3 | V4 | true | exact under CFG |
| O4 | B1 | ram:0xa21603 + 0 | CALL | V13 | — | true | exact under CFG |
| O5 | B2 | ram:0xa21604 + 0 | LOAD | V12, V3 | V5 | true | exact under CFG |
| O6 | B2 | ram:0xa21605 + 0 | INT_ADD | V3, V14 | V6 | true | exact under CFG |
| O7 | B2 | ram:0xa21606 + 0 | LOAD | V12, V6 | V7 | true | exact under CFG |
| O8 | B2 | ram:0xa21607 + 0 | INT_ADD | V1, V10 | V8 | true | exact under CFG |
| O9 | B2 | ram:0xa21608 + 0 | RETURN | V15 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RSP | O4 | — |  | yes |
| V2 | SSA output | RSP | O1 | — |  | yes |
| V3 | SSA output | u_a21700:8 | O2 | — |  | yes |
| V4 | SSA output | u_a21710:8 | O3 | — |  | yes |
| V5 | SSA output | u_a21718:8 | O5 | — |  | yes |
| V6 | SSA output | u_a21708:8 | O6 | — |  | yes |
| V7 | SSA output | u_a21720:8 | O7 | — |  | yes |
| V8 | SSA output | RSP | O8 | — |  | yes |
| V9 | local entry | RSP | — | — |  | yes |
| V10 | constant | 0x40:8 | — | 0x40 |  | yes |
| V11 | constant | 0x20:8 | — | 0x20 |  | yes |
| V12 | constant | 0x1:8 | — | 0x1 |  | yes |
| V13 | constant | 0xa21500:8 | — | 0xa21500 |  | yes |
| V14 | constant | 0x8:8 | — | 0x8 |  | yes |
| V15 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RSP (register offset 0x20, 8 bytes) | O1 INT_SUB input[0] | V9 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O2 INT_ADD input[0] | V2 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O3 LOAD input[1] | V3 | u_a21700:8 |
| RSP (register offset 0x20, 8 bytes) | O5 LOAD input[1] | V3 | u_a21700:8 |
| RSP (register offset 0x20, 8 bytes) | O6 INT_ADD input[0] | V3 | u_a21700:8 |
| RSP (register offset 0x20, 8 bytes) | O7 LOAD input[1] | V6 | u_a21708:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RSP (register offset 0x20, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| mutual_stack_B@ram:10622464/g:3/call:10622467:0 | 0 | O4 | V13 | 0xa21500 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O3 | LOAD | V3 | V4 | 8 | none observed | no |
| M2 | O5 | LOAD | V3 | V5 | 8 | M1 | yes |
| M3 | O7 | LOAD | V6 | V7 | 8 | M2 | yes |

## Function acyclic_stack

Entry: ram:0xa21700; local graph revision: 4; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct Frame { unsigned long long slot; unsigned long long adjacent; };
void acyclic_stack(void) { Frame local; observe(local.slot); observe(local.slot); observe(local.adjacent); }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa21700 | 0 | INT_SUB | RSP | RSP, 0x40:8 |
| ram:0xa21701 | 0 | INT_ADD | u_a21800:8 | RSP, 0x20:8 |
| ram:0xa21702 | 0 | LOAD | u_a21810:8 | 0x1:8, u_a21800:8 |
| ram:0xa21703 | 0 | COPY | u_a21828:8 | 0x0:8 |
| ram:0xa21704 | 0 | LOAD | u_a21818:8 | 0x1:8, u_a21800:8 |
| ram:0xa21705 | 0 | INT_ADD | u_a21808:8 | u_a21800:8, 0x8:8 |
| ram:0xa21706 | 0 | LOAD | u_a21820:8 | 0x1:8, u_a21808:8 |
| ram:0xa21707 | 0 | INT_ADD | RSP | RSP, 0x40:8 |
| ram:0xa21708 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F3_ENTRY([function entry])
F3_B1["B1\nram:0xa21700 … ram:0xa21708\nops=9"]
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
F3_V3["V3 SSA output\nu_a21810:8"]
F3_V4["V4 SSA output\nu_a21828:8"]
F3_V5["V5 SSA output\nu_a21818:8"]
F3_V7["V7 SSA output\nu_a21820:8"]
F3_V8["V8 SSA output\nRSP"]
F3_V9["V9 local entry\nRSP"]
class F3_V9 entryPoint;
F3_V10["V10 constant\n0x40:8\n0x40"]
class F3_V10 constantValue;
F3_V11["V11 constant\n0x20:8\n0x20"]
class F3_V11 constantValue;
F3_V12["V12 constant\n0x1:8\n0x1"]
class F3_V12 constantValue;
F3_V13["V13 constant\n0x0:8\n0x0"]
class F3_V13 constantValue;
F3_V14["V14 constant\n0x8:8\n0x8"]
class F3_V14 constantValue;
F3_O1["O1 INT_SUB\nB1"]
F3_O2["O2 INT_ADD\nB1"]
F3_O3["O3 LOAD\nB1"]
class F3_O3 loadStoreOperation;
F3_O4["O4 COPY\nB1"]
F3_O5["O5 LOAD\nB1"]
class F3_O5 loadStoreOperation;
F3_O6["O6 INT_ADD\nB1"]
F3_O7["O7 LOAD\nB1"]
class F3_O7 loadStoreOperation;
F3_O8["O8 INT_ADD\nB1"]
F3_O9["O9 RETURN\nB1"]
F3_V9 -->|input 0| F3_O1
F3_V10 -->|input 1| F3_O1
F3_O1 -->|writes RSP / input 0| F3_O2
F3_V11 -->|input 1| F3_O2
F3_V12 -->|input 0| F3_O3
F3_O2 -->|writes u_a21800:8 / input 1| F3_O3
F3_O3 -->|writes u_a21810:8| F3_V3
F3_V13 -->|input 0| F3_O4
F3_O4 -->|writes u_a21828:8| F3_V4
F3_V12 -->|input 0| F3_O5
F3_O2 -->|writes u_a21800:8 / input 1| F3_O5
F3_O5 -->|writes u_a21818:8| F3_V5
F3_O2 -->|writes u_a21800:8 / input 0| F3_O6
F3_V14 -->|input 1| F3_O6
F3_V12 -->|input 0| F3_O7
F3_O6 -->|writes u_a21808:8 / input 1| F3_O7
F3_O7 -->|writes u_a21820:8| F3_V7
F3_O1 -->|writes RSP / input 0| F3_O8
F3_V10 -->|input 1| F3_O8
F3_O8 -->|writes RSP| F3_V8
F3_V13 -->|input 0| F3_O9
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa21700 + 0 | INT_SUB | V9, V10 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xa21701 + 0 | INT_ADD | V1, V11 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xa21702 + 0 | LOAD | V12, V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xa21703 + 0 | COPY | V13 | V4 | true | exact under CFG |
| O5 | B1 | ram:0xa21704 + 0 | LOAD | V12, V2 | V5 | true | exact under CFG |
| O6 | B1 | ram:0xa21705 + 0 | INT_ADD | V2, V14 | V6 | true | exact under CFG |
| O7 | B1 | ram:0xa21706 + 0 | LOAD | V12, V6 | V7 | true | exact under CFG |
| O8 | B1 | ram:0xa21707 + 0 | INT_ADD | V1, V10 | V8 | true | exact under CFG |
| O9 | B1 | ram:0xa21708 + 0 | RETURN | V13 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | RSP | O1 | — |  | yes |
| V2 | SSA output | u_a21800:8 | O2 | — |  | yes |
| V3 | SSA output | u_a21810:8 | O3 | — |  | yes |
| V4 | SSA output | u_a21828:8 | O4 | — |  | yes |
| V5 | SSA output | u_a21818:8 | O5 | — |  | yes |
| V6 | SSA output | u_a21808:8 | O6 | — |  | yes |
| V7 | SSA output | u_a21820:8 | O7 | — |  | yes |
| V8 | SSA output | RSP | O8 | — |  | yes |
| V9 | local entry | RSP | — | — |  | yes |
| V10 | constant | 0x40:8 | — | 0x40 |  | yes |
| V11 | constant | 0x20:8 | — | 0x20 |  | yes |
| V12 | constant | 0x1:8 | — | 0x1 |  | yes |
| V13 | constant | 0x0:8 | — | 0x0 |  | yes |
| V14 | constant | 0x8:8 | — | 0x8 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RSP (register offset 0x20, 8 bytes) | O1 INT_SUB input[0] | V9 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O2 INT_ADD input[0] | V1 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O3 LOAD input[1] | V2 | u_a21800:8 |
| RSP (register offset 0x20, 8 bytes) | O5 LOAD input[1] | V2 | u_a21800:8 |
| RSP (register offset 0x20, 8 bytes) | O6 INT_ADD input[0] | V2 | u_a21800:8 |
| RSP (register offset 0x20, 8 bytes) | O7 LOAD input[1] | V6 | u_a21808:8 |
| RSP (register offset 0x20, 8 bytes) | O8 INT_ADD input[0] | V1 | RSP (register offset 0x20, 8 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RSP (register offset 0x20, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O3 | LOAD | V2 | V3 | 8 | none observed | no |
| M2 | O5 | LOAD | V2 | V5 | 8 | M1 | no |
| M3 | O7 | LOAD | V6 | V7 | 8 | M2 | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: self_recursive_stack / V3 SSA output / u_a21500:8

#### Backward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **8**; nodes: **7**; edges: **6**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V2(["self_recursive_stack / V2 SSA output<br/>RSP<br/>def O1"])
F0_V3(("self_recursive_stack / V3 SSA output<br/>u_a21500:8<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F0_V3 traversalOrigin;
F0_V9(["self_recursive_stack / V9 local entry<br/>RSP"])
class F0_V9 entryPoint;
F0_V10(["self_recursive_stack / V10 constant<br/>0x40:8<br/>0x40"])
class F0_V10 constantValue;
F0_V11(["self_recursive_stack / V11 constant<br/>0x20:8<br/>0x20"])
class F0_V11 constantValue;
F0_O1["self_recursive_stack / O1 INT_SUB<br/>ram:0xa21400<br/>writes RSP<br/>inputs RSP, 0x40:8"]
F0_O2["self_recursive_stack / O2 INT_ADD<br/>ram:0xa21401<br/>writes u_a21500:8<br/>inputs RSP, 0x20:8"]
F0_O2 -->|value / def-use / must| F0_V2
F0_O1 -->|value / def-use / must| F0_V9
F0_O1 -->|value / def-use / must| F0_V10
F0_O2 -->|value / def-use / must| F0_V11
F0_V2 -->|value / def-use / must| F0_O1
F0_V3 -->|value / def-use / must| F0_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V3_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V3_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **9**; nodes: **9**; edges: **8**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V3(("self_recursive_stack / V3 SSA output<br/>u_a21500:8<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F0_V3 traversalOrigin;
F0_V4(["self_recursive_stack / V4 SSA output<br/>u_a21510:8<br/>def O3"])
F0_V5(["self_recursive_stack / V5 SSA output<br/>u_a21518:8<br/>def O5"])
F0_V6(["self_recursive_stack / V6 SSA output<br/>u_a21508:8<br/>def O6"])
F0_V7(["self_recursive_stack / V7 SSA output<br/>u_a21520:8<br/>def O7"])
F0_O3["self_recursive_stack / O3 LOAD<br/>ram:0xa21402<br/>writes u_a21510:8<br/>inputs 0x1:8, u_a21500:8"]
class F0_O3 loadStoreOperation;
F0_O5["self_recursive_stack / O5 LOAD<br/>ram:0xa21404<br/>writes u_a21518:8<br/>inputs 0x1:8, u_a21500:8"]
class F0_O5 loadStoreOperation;
F0_O6["self_recursive_stack / O6 INT_ADD<br/>ram:0xa21405<br/>writes u_a21508:8<br/>inputs u_a21500:8, 0x8:8"]
F0_O7["self_recursive_stack / O7 LOAD<br/>ram:0xa21406<br/>writes u_a21520:8<br/>inputs 0x1:8, u_a21508:8"]
class F0_O7 loadStoreOperation;
F0_V3 -->|address / must| F0_O3
F0_V3 -->|address / must| F0_O5
F0_V3 -->|value / def-use / must| F0_O6
F0_V6 -->|address / must| F0_O7
F0_O3 -->|value / def-use / must| F0_V4
F0_O5 -->|value / def-use / must| F0_V5
F0_O6 -->|value / def-use / must| F0_V6
F0_O7 -->|value / def-use / must| F0_V7
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V3_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V3_FORWARD_FRONTIER_0 traversalFrontier;
```

