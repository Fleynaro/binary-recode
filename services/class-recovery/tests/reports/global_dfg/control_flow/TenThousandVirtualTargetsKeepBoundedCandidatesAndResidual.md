# Global DFG Integration Report: TenThousandVirtualTargetsKeepBoundedCandidatesAndResidual

One indirect dispatcher receives 10,000 installed virtual-target candidates plus one unmapped candidate address. The model keeps every installed target in its bounded durable fact table and records the omitted address as an explicit residual frontier. The raw graph samples 16 target edges for readability; model counts and assertions cover the full candidate set.

## Call graph

Each function appears once. Solid edges identify direct targets or externally listed candidates; dotted edges retain residual unknown alternatives. Targets outside this report are shown as address nodes.

```mermaid
flowchart TD
CALL_F0(["l3_virtual_dispatcher<br/>ram:0x30000000"])
CALL_F1(["l3_virtual_target_00000<br/>ram:0x40000000"])
CALL_F2(["l3_virtual_target_05000<br/>ram:0x40013880"])
CALL_F3(["l3_virtual_target_09999<br/>ram:0x400270f0"])
CALL_F0 -->|O1 at ram:0x30000000 / listed candidate| CALL_F1
CALL_EXTERNAL_F0_C0_T1["l3_virtual_target_00666<br/>ram:0x400029a0"]
CALL_F0 -->|O1 at ram:0x30000000 / listed candidate| CALL_EXTERNAL_F0_C0_T1
CALL_EXTERNAL_F0_C0_T2["l3_virtual_target_01333<br/>ram:0x40005350"]
CALL_F0 -->|O1 at ram:0x30000000 / listed candidate| CALL_EXTERNAL_F0_C0_T2
CALL_EXTERNAL_F0_C0_T3["l3_virtual_target_01999<br/>ram:0x40007cf0"]
CALL_F0 -->|O1 at ram:0x30000000 / listed candidate| CALL_EXTERNAL_F0_C0_T3
CALL_EXTERNAL_F0_C0_T4["l3_virtual_target_02666<br/>ram:0x4000a6a0"]
CALL_F0 -->|O1 at ram:0x30000000 / listed candidate| CALL_EXTERNAL_F0_C0_T4
CALL_EXTERNAL_F0_C0_T5["l3_virtual_target_03333<br/>ram:0x4000d050"]
CALL_F0 -->|O1 at ram:0x30000000 / listed candidate| CALL_EXTERNAL_F0_C0_T5
CALL_EXTERNAL_F0_C0_T6["l3_virtual_target_03999<br/>ram:0x4000f9f0"]
CALL_F0 -->|O1 at ram:0x30000000 / listed candidate| CALL_EXTERNAL_F0_C0_T6
CALL_EXTERNAL_F0_C0_T7["l3_virtual_target_04666<br/>ram:0x400123a0"]
CALL_F0 -->|O1 at ram:0x30000000 / listed candidate| CALL_EXTERNAL_F0_C0_T7
CALL_EXTERNAL_F0_C0_T8["l3_virtual_target_05332<br/>ram:0x40014d40"]
CALL_F0 -->|O1 at ram:0x30000000 / listed candidate| CALL_EXTERNAL_F0_C0_T8
CALL_EXTERNAL_F0_C0_T9["l3_virtual_target_05999<br/>ram:0x400176f0"]
CALL_F0 -->|O1 at ram:0x30000000 / listed candidate| CALL_EXTERNAL_F0_C0_T9
CALL_EXTERNAL_F0_C0_T10["l3_virtual_target_06666<br/>ram:0x4001a0a0"]
CALL_F0 -->|O1 at ram:0x30000000 / listed candidate| CALL_EXTERNAL_F0_C0_T10
CALL_EXTERNAL_F0_C0_T11["l3_virtual_target_07332<br/>ram:0x4001ca40"]
CALL_F0 -->|O1 at ram:0x30000000 / listed candidate| CALL_EXTERNAL_F0_C0_T11
CALL_EXTERNAL_F0_C0_T12["l3_virtual_target_07999<br/>ram:0x4001f3f0"]
CALL_F0 -->|O1 at ram:0x30000000 / listed candidate| CALL_EXTERNAL_F0_C0_T12
CALL_EXTERNAL_F0_C0_T13["l3_virtual_target_08665<br/>ram:0x40021d90"]
CALL_F0 -->|O1 at ram:0x30000000 / listed candidate| CALL_EXTERNAL_F0_C0_T13
CALL_EXTERNAL_F0_C0_T14["l3_virtual_target_09332<br/>ram:0x40024740"]
CALL_F0 -->|O1 at ram:0x30000000 / listed candidate| CALL_EXTERNAL_F0_C0_T14
CALL_F0 -->|O1 at ram:0x30000000 / listed candidate| CALL_F3
CALL_UNKNOWN_F0_C0{{"Residual target/effect unknown"}}
CALL_F0 -.->|O1 at ram:0x30000000 / residual unknown| CALL_UNKNOWN_F0_C0
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
class CALL_F3 reportFunction;
class CALL_EXTERNAL_F0_C0_T1 externalTarget;
class CALL_EXTERNAL_F0_C0_T2 externalTarget;
class CALL_EXTERNAL_F0_C0_T3 externalTarget;
class CALL_EXTERNAL_F0_C0_T4 externalTarget;
class CALL_EXTERNAL_F0_C0_T5 externalTarget;
class CALL_EXTERNAL_F0_C0_T6 externalTarget;
class CALL_EXTERNAL_F0_C0_T7 externalTarget;
class CALL_EXTERNAL_F0_C0_T8 externalTarget;
class CALL_EXTERNAL_F0_C0_T9 externalTarget;
class CALL_EXTERNAL_F0_C0_T10 externalTarget;
class CALL_EXTERNAL_F0_C0_T11 externalTarget;
class CALL_EXTERNAL_F0_C0_T12 externalTarget;
class CALL_EXTERNAL_F0_C0_T13 externalTarget;
class CALL_EXTERNAL_F0_C0_T14 externalTarget;
class CALL_UNKNOWN_F0_C0 unresolvedTarget;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v24-5a8bbe54c0fc4c1a05c555f663463988340b53386cb7441e2fd1faa6b395c3f8` (epoch 1) pinned to Global DFG target revision 1. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| l3_virtual_dispatcher | none | no | none |
| l3_virtual_target_00000 | none | no | none |
| l3_virtual_target_05000 | none | no | none |
| l3_virtual_target_09999 | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| l3_virtual_dispatcher | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| l3_virtual_target_00000 | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| l3_virtual_target_05000 | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| l3_virtual_target_09999 | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| l3_virtual_dispatcher | ram:0x30000000 | 2 | 3 | 4 | 1 | 0 | yes |
| l3_virtual_target_00000 | ram:0x40000000 | 1 | 1 | 1 | 0 | 0 | yes |
| l3_virtual_target_05000 | ram:0x40013880 | 1 | 1 | 1 | 0 | 0 | yes |
| l3_virtual_target_09999 | ram:0x400270f0 | 1 | 1 | 1 | 0 | 0 | yes |

## Query observations

- The semantic target fact contains 10,000 distinct function identities and addresses; the diagram is an explicitly sampled view.

## Function l3_virtual_dispatcher

Entry: ram:0x30000000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
Fixture-only target body; candidate identity comes from the bounded immutable analysis overlay.
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x30000000 | 0 | CALLIND | — | register:0x50:8 |
| ram:0x30000001 | 0 | INT_ADD | u_30000100:8 | 0x1:8, 0x2:8 |
| ram:0x30000002 | 0 | RETURN | — | u_30000100:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x30000000 … ram:0x30000000\nops=1"]
F0_B2["B2\nram:0x30000001 … ram:0x30000002\nops=2"]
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
F0_V2["V2 local entry\nregister:0x50:8"]
class F0_V2 entryPoint;
F0_V3["V3 constant\n0x1:8\n0x1"]
class F0_V3 constantValue;
F0_V4["V4 constant\n0x2:8\n0x2"]
class F0_V4 constantValue;
F0_O1["O1 CALLIND\nB1"]
F0_O2["O2 INT_ADD\nB2"]
F0_O3["O3 RETURN\nB2"]
F0_V2 -->|input 0| F0_O1
F0_V3 -->|input 0| F0_O2
F0_V4 -->|input 1| F0_O2
F0_O2 -->|writes u_30000100:8 / input 0| F0_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x30000000 + 0 | CALLIND | V2 | — | true | exact under CFG |
| O2 | B2 | ram:0x30000001 + 0 | INT_ADD | V3, V4 | V1 | true | exact under CFG |
| O3 | B2 | ram:0x30000002 + 0 | RETURN | V1 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_30000100:8 | O2 | — |  | yes |
| V2 | local entry | register:0x50:8 | — | — |  | yes |
| V3 | constant | 0x1:8 | — | 0x1 |  | yes |
| V4 | constant | 0x2:8 | — | 0x2 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| unnamed register slice (register offset 0x50, 8 bytes) | O1 CALLIND input[0] | V2 | unnamed register slice (register offset 0x50, 8 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| unnamed register slice (register offset 0x50, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| l3_virtual_dispatcher@ram:805306368/g:1/call:805306368:0 | 1 | O1 | V2 | unresolved | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function l3_virtual_target_00000

Entry: ram:0x40000000; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
Fixture-only target body; candidate identity comes from the bounded immutable analysis overlay.
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x40000000 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x40000000 … ram:0x40000000\nops=1"]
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
F1_V1["V1 constant\n0x0:8\n0x0"]
class F1_V1 constantValue;
F1_O1["O1 RETURN\nB1"]
F1_V1 -->|input 0| F1_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x40000000 + 0 | RETURN | V1 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | constant | 0x0:8 | — | 0x0 |  | yes |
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

## Function l3_virtual_target_05000

Entry: ram:0x40013880; local graph revision: 5002; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
Fixture-only target body; candidate identity comes from the bounded immutable analysis overlay.
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x40013880 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x40013880 … ram:0x40013880\nops=1"]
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
F2_V1["V1 constant\n0x0:8\n0x0"]
class F2_V1 constantValue;
F2_O1["O1 RETURN\nB1"]
F2_V1 -->|input 0| F2_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x40013880 + 0 | RETURN | V1 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | constant | 0x0:8 | — | 0x0 |  | yes |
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

## Function l3_virtual_target_09999

Entry: ram:0x400270f0; local graph revision: 10001; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
Fixture-only target body; candidate identity comes from the bounded immutable analysis overlay.
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x400270f0 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F3_ENTRY([function entry])
F3_B1["B1\nram:0x400270f0 … ram:0x400270f0\nops=1"]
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
F3_V1["V1 constant\n0x0:8\n0x0"]
class F3_V1 constantValue;
F3_O1["O1 RETURN\nB1"]
F3_V1 -->|input 0| F3_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x400270f0 + 0 | RETURN | V1 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | constant | 0x0:8 | — | 0x0 |  | yes |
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


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: l3_virtual_dispatcher / V1 SSA output / u_30000100:8

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **4**; nodes: **4**; edges: **3**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("l3_virtual_dispatcher / V1 SSA output<br/>u_30000100:8<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V3(["l3_virtual_dispatcher / V3 constant<br/>0x1:8<br/>0x1"])
class F0_V3 constantValue;
F0_V4(["l3_virtual_dispatcher / V4 constant<br/>0x2:8<br/>0x2"])
class F0_V4 constantValue;
F0_O2["l3_virtual_dispatcher / O2 INT_ADD<br/>ram:0x30000001<br/>writes u_30000100:8<br/>inputs 0x1:8, 0x2:8"]
F0_O2 -->|value / def-use / must| F0_V3
F0_O2 -->|value / def-use / must| F0_V4
F0_V1 -->|value / def-use / must| F0_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **2**; nodes: **2**; edges: **1**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("l3_virtual_dispatcher / V1 SSA output<br/>u_30000100:8<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_O3["l3_virtual_dispatcher / O3 RETURN<br/>ram:0x30000002<br/>inputs u_30000100:8"]
F0_V1 -->|value / def-use / must| F0_O3
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

