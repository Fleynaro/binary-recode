# Global DFG Integration Report: S3_1TargetMutationEpoch3_T3_ActionBAndCOpen

S3.1 stage T3_ActionBAndCOpen: T3 removes action_A and adds action_C; its call binding and write/read body evidence replace A's target support, but the open remainder prevents a must-current tag. The four canonical local graphs and their revisions are fixed; only the immutable analysis target overlay changes between fresh model generations.

## Call graph

Each function appears once. Solid edges identify direct targets or externally listed candidates; dotted edges retain residual unknown alternatives. Targets outside this report are shown as address nodes.

```mermaid
flowchart TD
CALL_F0(["fx_dynamic_action_dispatch<br/>ram:0xe31000"])
CALL_F1(["fx_action_A<br/>ram:0xe31100"])
CALL_F2(["fx_action_B<br/>ram:0xe31200"])
CALL_F3(["fx_action_C<br/>ram:0xe31300"])
CALL_F0 -->|O8 at ram:0xe31007 / listed candidate| CALL_F2
CALL_F0 -->|O8 at ram:0xe31007 / listed candidate| CALL_F3
CALL_UNKNOWN_F0_C0{{"Residual target/effect unknown"}}
CALL_F0 -.->|O8 at ram:0xe31007 / residual unknown| CALL_UNKNOWN_F0_C0
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
class CALL_F3 reportFunction;
class CALL_UNKNOWN_F0_C0 unresolvedTarget;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v20-14e8cf734a829d5c00110ee894dc7edb5c651d90844398d03c2564f0c6bd8439` (epoch 1) pinned to Global DFG target revision 4. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| fx_dynamic_action_dispatch | s3-1-dispatcher-x64-effects-v1 | yes | none |
| fx_action_A | none | no | none |
| fx_action_B | none | no | none |
| fx_action_C | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| fx_dynamic_action_dispatch | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| fx_action_A | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| fx_action_B | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| fx_action_C | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| fx_dynamic_action_dispatch | ram:0xe31000 | 4 | 11 | 14 | 1 | 3 | yes |
| fx_action_A | ram:0xe31100 | 1 | 3 | 6 | 0 | 1 | yes |
| fx_action_B | ram:0xe31200 | 1 | 3 | 6 | 0 | 1 | yes |
| fx_action_C | ram:0xe31300 | 1 | 5 | 9 | 0 | 2 | yes |

## Query observations

- This report stage uses the same fixed CALLIND operation and local graph revisions as every other S3.1 stage.
- The semantic target row and projected field evidence are rebuilt from this stage's query-local overlay.

### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| fx_dynamic_action_dispatch@ram:14880768/g:1/call:14880775:0 | fx_action_B | `RCX` | No direct callee LOAD supplied | local entry (`register:0x8:8`): ImplicitEntryRef; no persistent local node when `value:v4[unique:14881056:4] == const:3:4` | No exact caller STORE in query provenance | complete |
| fx_dynamic_action_dispatch@ram:14880768/g:1/call:14880775:0 | fx_action_C | `RCX` | No direct callee LOAD supplied | local entry (`register:0x8:8`): ImplicitEntryRef; no persistent local node when `value:v4[unique:14881056:4] == const:3:4` | No exact caller STORE in query provenance | complete |

## Function fx_dynamic_action_dispatch

Entry: ram:0xe31000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct fx_ActionCtx { unsigned long long id; unsigned int kind; unsigned int pad; unsigned long long a; unsigned long long b; };
void fx_dynamic_action_dispatch(fx_ActionCtx *p, void (*fn)(fx_ActionCtx *)) {
    ActionCtx *saved_p = p;
    saved_p->kind = 3;
    if (saved_p->kind == 3) {
        fn(p); // One static CALLIND; targets change only in the query-local overlay.
        observe64(saved_p->id);
    }
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xe31000 | 0 | COPY | RDI | RCX |
| ram:0xe31001 | 0 | INT_ADD | u_e31100:8 | RDI, 0x8:8 |
| ram:0xe31002 | 0 | STORE | — | 0x1:8, u_e31100:8, 0x3:4 |
| ram:0xe31003 | 0 | LOAD | u_e31120:4 | 0x1:8, u_e31100:8 |
| ram:0xe31004 | 0 | INT_EQUAL | u_e31128:1 | u_e31120:4, 0x3:4 |
| ram:0xe31005 | 0 | CBRANCH | — | 0xe31007:8, u_e31128:1 |
| ram:0xe31006 | 0 | RETURN | — | 0x0:8 |
| ram:0xe31007 | 0 | CALLIND | — | RDX |
| ram:0xe31008 | 0 | INT_ADD | u_e31108:8 | RDI, 0x0:8 |
| ram:0xe31009 | 0 | LOAD | u_e31118:8 | 0x1:8, u_e31108:8 |
| ram:0xe3100a | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xe31000 … ram:0xe31005\nops=6"]
F0_B2["B2\nram:0xe31006 … ram:0xe31006\nops=1"]
F0_B3["B3\nram:0xe31007 … ram:0xe31007\nops=1"]
F0_B4["B4\nram:0xe31008 … ram:0xe3100a\nops=3"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 taken / in-slot 0| F0_B3
F0_B1 -->|e3 fallthrough / in-slot 0| F0_B2
F0_B3 -->|e4 unconditional / in-slot 0| F0_B4
class F0_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | value:v4[u_e31120:4] == 0x3:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v4[u_e31120:4] != 0x3:4 | no |
| e4 | B3 | 0 | B4 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V1["V1 call effect\nRDI"]
F0_V7["V7 SSA output\nu_e31118:8"]
F0_V8["V8 local entry\nRCX"]
class F0_V8 entryPoint;
F0_V9["V9 constant\n0x8:8\n0x8"]
class F0_V9 constantValue;
F0_V10["V10 constant\n0x1:8\n0x1"]
class F0_V10 constantValue;
F0_V11["V11 constant\n0x3:4\n0x3"]
class F0_V11 constantValue;
F0_V12["V12 constant\n0xe31007:8\n0xe31007"]
class F0_V12 constantValue;
F0_V13["V13 constant\n0x0:8\n0x0"]
class F0_V13 constantValue;
F0_V14["V14 local entry\nRDX"]
class F0_V14 entryPoint;
F0_O1["O1 COPY\nB1"]
F0_O2["O2 INT_ADD\nB1"]
F0_O3["O3 STORE\nB1"]
class F0_O3 loadStoreOperation;
F0_O4["O4 LOAD\nB1"]
class F0_O4 loadStoreOperation;
F0_O5["O5 INT_EQUAL\nB1"]
F0_O6["O6 CBRANCH\nB1"]
F0_O7["O7 RETURN\nB2"]
F0_O8["O8 CALLIND\nB3"]
F0_O9["O9 INT_ADD\nB4"]
F0_O10["O10 LOAD\nB4"]
class F0_O10 loadStoreOperation;
F0_O11["O11 RETURN\nB4"]
F0_V8 -->|input 0| F0_O1
F0_O1 -->|writes RDI / input 0| F0_O2
F0_V9 -->|input 1| F0_O2
F0_V10 -->|input 0| F0_O3
F0_O2 -->|writes u_e31100:8 / input 1| F0_O3
F0_V11 -->|input 2| F0_O3
F0_V10 -->|input 0| F0_O4
F0_O2 -->|writes u_e31100:8 / input 1| F0_O4
F0_O4 -->|writes u_e31120:4 / input 0| F0_O5
F0_V11 -->|input 1| F0_O5
F0_V12 -->|input 0| F0_O6
F0_O5 -->|writes u_e31128:1 / input 1| F0_O6
F0_V13 -->|input 0| F0_O7
F0_V14 -->|input 0| F0_O8
F0_V1 -->|input 0| F0_O9
F0_V13 -->|input 1| F0_O9
F0_V10 -->|input 0| F0_O10
F0_O9 -->|writes u_e31108:8 / input 1| F0_O10
F0_O10 -->|writes u_e31118:8| F0_V7
F0_V13 -->|input 0| F0_O11
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xe31000 + 0 | COPY | V8 | V2 | true | exact under CFG |
| O2 | B1 | ram:0xe31001 + 0 | INT_ADD | V2, V9 | V3 | true | exact under CFG |
| O3 | B1 | ram:0xe31002 + 0 | STORE | V10, V3, V11 | — | true | exact under CFG |
| O4 | B1 | ram:0xe31003 + 0 | LOAD | V10, V3 | V4 | true | exact under CFG |
| O5 | B1 | ram:0xe31004 + 0 | INT_EQUAL | V4, V11 | V5 | true | exact under CFG |
| O6 | B1 | ram:0xe31005 + 0 | CBRANCH | V12, V5 | — | true | exact under CFG |
| O7 | B2 | ram:0xe31006 + 0 | RETURN | V13 | — | (true && value:v4[u_e31120:4] != 0x3:4) | exact under CFG |
| O8 | B3 | ram:0xe31007 + 0 | CALLIND | V14 | — | (true && value:v4[u_e31120:4] == 0x3:4) | exact under CFG |
| O9 | B4 | ram:0xe31008 + 0 | INT_ADD | V1, V13 | V6 | (true && value:v4[u_e31120:4] == 0x3:4) | exact under CFG |
| O10 | B4 | ram:0xe31009 + 0 | LOAD | V10, V6 | V7 | (true && value:v4[u_e31120:4] == 0x3:4) | exact under CFG |
| O11 | B4 | ram:0xe3100a + 0 | RETURN | V13 | — | (true && value:v4[u_e31120:4] == 0x3:4) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RDI | O8 | — |  | yes |
| V2 | SSA output | RDI | O1 | — |  | yes |
| V3 | SSA output | u_e31100:8 | O2 | — |  | yes |
| V4 | SSA output | u_e31120:4 | O4 | — |  | yes |
| V5 | SSA output | u_e31128:1 | O5 | — |  | yes |
| V6 | SSA output | u_e31108:8 | O9 | — |  | yes |
| V7 | SSA output | u_e31118:8 | O10 | — |  | yes |
| V8 | local entry | RCX | — | — |  | yes |
| V9 | constant | 0x8:8 | — | 0x8 |  | yes |
| V10 | constant | 0x1:8 | — | 0x1 |  | yes |
| V11 | constant | 0x3:4 | — | 0x3 |  | yes |
| V12 | constant | 0xe31007:8 | — | 0xe31007 |  | yes |
| V13 | constant | 0x0:8 | — | 0x0 |  | yes |
| V14 | local entry | RDX | — | — |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 COPY input[0] | V8 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 INT_ADD input[0] | V2 | RDI (register offset 0x38, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O3 STORE input[1] | V3 | u_e31100:8 |
| RCX (register offset 0x8, 8 bytes) | O4 LOAD input[1] | V3 | u_e31100:8 |
| RCX (register offset 0x8, 8 bytes) | O5 INT_EQUAL input[0] | V4 | u_e31120:4 |
| RCX (register offset 0x8, 8 bytes) | O6 CBRANCH input[1] | V5 | u_e31128:1 |
| RDX (register offset 0x10, 8 bytes) | O8 CALLIND input[0] | V14 | RDX (register offset 0x10, 8 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RDX (register offset 0x10, 8 bytes) | may read | Exact range and 8 byte facts agree |
| RDI (register offset 0x38, 8 bytes) | proven no | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| fx_dynamic_action_dispatch@ram:14880768/g:1/call:14880775:0 | 1 | O8 | V14 | unresolved | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O3 | STORE | V3 | V11 | 4 | none observed | no |
| M2 | O4 | LOAD | V3 | V4 | 4 | M1 | no |
| M3 | O10 | LOAD | V6 | V7 | 8 | M2 | yes |

## Function fx_action_A

Entry: ram:0xe31100; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void fx_action_A(fx_ActionCtx *p) { observe64(p->a); }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xe31100 | 0 | INT_ADD | u_e31200:8 | RCX, 0x10:8 |
| ram:0xe31101 | 0 | LOAD | u_e31208:8 | 0x1:8, u_e31200:8 |
| ram:0xe31102 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0xe31100 … ram:0xe31102\nops=3"]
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
F1_V2["V2 SSA output\nu_e31208:8"]
F1_V3["V3 local entry\nRCX"]
class F1_V3 entryPoint;
F1_V4["V4 constant\n0x10:8\n0x10"]
class F1_V4 constantValue;
F1_V5["V5 constant\n0x1:8\n0x1"]
class F1_V5 constantValue;
F1_V6["V6 constant\n0x0:8\n0x0"]
class F1_V6 constantValue;
F1_O1["O1 INT_ADD\nB1"]
F1_O2["O2 LOAD\nB1"]
class F1_O2 loadStoreOperation;
F1_O3["O3 RETURN\nB1"]
F1_V3 -->|input 0| F1_O1
F1_V4 -->|input 1| F1_O1
F1_V5 -->|input 0| F1_O2
F1_O1 -->|writes u_e31200:8 / input 1| F1_O2
F1_O2 -->|writes u_e31208:8| F1_V2
F1_V6 -->|input 0| F1_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xe31100 + 0 | INT_ADD | V3, V4 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xe31101 + 0 | LOAD | V5, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xe31102 + 0 | RETURN | V6 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_e31200:8 | O1 | — |  | yes |
| V2 | SSA output | u_e31208:8 | O2 | — |  | yes |
| V3 | local entry | RCX | — | — |  | yes |
| V4 | constant | 0x10:8 | — | 0x10 |  | yes |
| V5 | constant | 0x1:8 | — | 0x1 |  | yes |
| V6 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V3 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_e31200:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 8 | none observed | no |

## Function fx_action_B

Entry: ram:0xe31200; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void fx_action_B(fx_ActionCtx *p) { observe64(p->b); }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xe31200 | 0 | INT_ADD | u_e31300:8 | RCX, 0x18:8 |
| ram:0xe31201 | 0 | LOAD | u_e31308:8 | 0x1:8, u_e31300:8 |
| ram:0xe31202 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0xe31200 … ram:0xe31202\nops=3"]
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
F2_V2["V2 SSA output\nu_e31308:8"]
F2_V3["V3 local entry\nRCX"]
class F2_V3 entryPoint;
F2_V4["V4 constant\n0x18:8\n0x18"]
class F2_V4 constantValue;
F2_V5["V5 constant\n0x1:8\n0x1"]
class F2_V5 constantValue;
F2_V6["V6 constant\n0x0:8\n0x0"]
class F2_V6 constantValue;
F2_O1["O1 INT_ADD\nB1"]
F2_O2["O2 LOAD\nB1"]
class F2_O2 loadStoreOperation;
F2_O3["O3 RETURN\nB1"]
F2_V3 -->|input 0| F2_O1
F2_V4 -->|input 1| F2_O1
F2_V5 -->|input 0| F2_O2
F2_O1 -->|writes u_e31300:8 / input 1| F2_O2
F2_O2 -->|writes u_e31308:8| F2_V2
F2_V6 -->|input 0| F2_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xe31200 + 0 | INT_ADD | V3, V4 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xe31201 + 0 | LOAD | V5, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xe31202 + 0 | RETURN | V6 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_e31300:8 | O1 | — |  | yes |
| V2 | SSA output | u_e31308:8 | O2 | — |  | yes |
| V3 | local entry | RCX | — | — |  | yes |
| V4 | constant | 0x18:8 | — | 0x18 |  | yes |
| V5 | constant | 0x1:8 | — | 0x1 |  | yes |
| V6 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V3 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_e31300:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 8 | none observed | no |

## Function fx_action_C

Entry: ram:0xe31300; local graph revision: 4; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void fx_action_C(fx_ActionCtx *p) { p->kind = 3; observe64(p->a); }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xe31300 | 0 | INT_ADD | u_e31410:8 | RCX, 0x8:8 |
| ram:0xe31301 | 0 | STORE | — | 0x1:8, u_e31410:8, 0x3:4 |
| ram:0xe31302 | 0 | INT_ADD | u_e31400:8 | RCX, 0x10:8 |
| ram:0xe31303 | 0 | LOAD | u_e31408:8 | 0x1:8, u_e31400:8 |
| ram:0xe31304 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F3_ENTRY([function entry])
F3_B1["B1\nram:0xe31300 … ram:0xe31304\nops=5"]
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
F3_V3["V3 SSA output\nu_e31408:8"]
F3_V4["V4 local entry\nRCX"]
class F3_V4 entryPoint;
F3_V5["V5 constant\n0x8:8\n0x8"]
class F3_V5 constantValue;
F3_V6["V6 constant\n0x1:8\n0x1"]
class F3_V6 constantValue;
F3_V7["V7 constant\n0x3:4\n0x3"]
class F3_V7 constantValue;
F3_V8["V8 constant\n0x10:8\n0x10"]
class F3_V8 constantValue;
F3_V9["V9 constant\n0x0:8\n0x0"]
class F3_V9 constantValue;
F3_O1["O1 INT_ADD\nB1"]
F3_O2["O2 STORE\nB1"]
class F3_O2 loadStoreOperation;
F3_O3["O3 INT_ADD\nB1"]
F3_O4["O4 LOAD\nB1"]
class F3_O4 loadStoreOperation;
F3_O5["O5 RETURN\nB1"]
F3_V4 -->|input 0| F3_O1
F3_V5 -->|input 1| F3_O1
F3_V6 -->|input 0| F3_O2
F3_O1 -->|writes u_e31410:8 / input 1| F3_O2
F3_V7 -->|input 2| F3_O2
F3_V4 -->|input 0| F3_O3
F3_V8 -->|input 1| F3_O3
F3_V6 -->|input 0| F3_O4
F3_O3 -->|writes u_e31400:8 / input 1| F3_O4
F3_O4 -->|writes u_e31408:8| F3_V3
F3_V9 -->|input 0| F3_O5
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xe31300 + 0 | INT_ADD | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xe31301 + 0 | STORE | V6, V1, V7 | — | true | exact under CFG |
| O3 | B1 | ram:0xe31302 + 0 | INT_ADD | V4, V8 | V2 | true | exact under CFG |
| O4 | B1 | ram:0xe31303 + 0 | LOAD | V6, V2 | V3 | true | exact under CFG |
| O5 | B1 | ram:0xe31304 + 0 | RETURN | V9 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_e31410:8 | O1 | — |  | yes |
| V2 | SSA output | u_e31400:8 | O3 | — |  | yes |
| V3 | SSA output | u_e31408:8 | O4 | — |  | yes |
| V4 | local entry | RCX | — | — |  | yes |
| V5 | constant | 0x8:8 | — | 0x8 |  | yes |
| V6 | constant | 0x1:8 | — | 0x1 |  | yes |
| V7 | constant | 0x3:4 | — | 0x3 |  | yes |
| V8 | constant | 0x10:8 | — | 0x10 |  | yes |
| V9 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V4 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 STORE input[1] | V1 | u_e31410:8 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_ADD input[0] | V4 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O4 LOAD input[1] | V2 | u_e31400:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | STORE | V1 | V7 | 4 | none observed | no |
| M2 | O4 | LOAD | V2 | V3 | 8 | M1 | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: fx_dynamic_action_dispatch / V14 local entry / RDX

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **2**; nodes: **1**; edges: **0**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V14(("fx_dynamic_action_dispatch / V14 local entry<br/>RDX<br/>[TRAVERSAL ORIGIN]"))
class F0_V14 entryPointOrigin;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V14_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V14_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **17**; nodes: **15**; edges: **14**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V1(["fx_action_B / V1 SSA output<br/>u_e31300:8<br/>def O1"])
F2_V2(["fx_action_B / V2 SSA output<br/>u_e31308:8<br/>def O2"])
F2_V3(["fx_action_B / V3 local entry<br/>RCX"])
class F2_V3 entryPoint;
F2_O1["fx_action_B / O1 INT_ADD<br/>ram:0xe31200<br/>writes u_e31300:8<br/>inputs RCX, 0x18:8"]
F2_O2["fx_action_B / O2 LOAD<br/>ram:0xe31201<br/>writes u_e31308:8<br/>inputs 0x1:8, u_e31300:8"]
class F2_O2 loadStoreOperation;
F3_V1(["fx_action_C / V1 SSA output<br/>u_e31410:8<br/>def O1"])
F3_V2(["fx_action_C / V2 SSA output<br/>u_e31400:8<br/>def O3"])
F3_V3(["fx_action_C / V3 SSA output<br/>u_e31408:8<br/>def O4"])
F3_V4(["fx_action_C / V4 local entry<br/>RCX"])
class F3_V4 entryPoint;
F3_O1["fx_action_C / O1 INT_ADD<br/>ram:0xe31300<br/>writes u_e31410:8<br/>inputs RCX, 0x8:8"]
F3_O2["fx_action_C / O2 STORE<br/>ram:0xe31301<br/>inputs 0x1:8, u_e31410:8, 0x3:4"]
class F3_O2 loadStoreOperation;
F3_O3["fx_action_C / O3 INT_ADD<br/>ram:0xe31302<br/>writes u_e31400:8<br/>inputs RCX, 0x10:8"]
F3_O4["fx_action_C / O4 LOAD<br/>ram:0xe31303<br/>writes u_e31408:8<br/>inputs 0x1:8, u_e31400:8"]
class F3_O4 loadStoreOperation;
F0_V14(("fx_dynamic_action_dispatch / V14 local entry<br/>RDX<br/>[TRAVERSAL ORIGIN]"))
class F0_V14 entryPointOrigin;
F0_O8["fx_dynamic_action_dispatch / O8 CALLIND<br/>ram:0xe31007<br/>inputs RDX"]
F2_V1 -->|address / must / &#40;true &amp;&amp; value:v4&#91;u_e31120:4&#93; == 0x3:4&#41; / call chain fx_dynamic_action_dispatch@ram:14880768/g:1/call:14880775:0| F2_O2
F2_V3 -->|value / def-use / must / &#40;true &amp;&amp; value:v4&#91;u_e31120:4&#93; == 0x3:4&#41; / call chain fx_dynamic_action_dispatch@ram:14880768/g:1/call:14880775:0| F2_O1
F2_O1 -->|value / def-use / must / &#40;true &amp;&amp; value:v4&#91;u_e31120:4&#93; == 0x3:4&#41; / call chain fx_dynamic_action_dispatch@ram:14880768/g:1/call:14880775:0| F2_V1
F2_O2 -->|value / def-use / must / &#40;true &amp;&amp; value:v4&#91;u_e31120:4&#93; == 0x3:4&#41; / call chain fx_dynamic_action_dispatch@ram:14880768/g:1/call:14880775:0| F2_V2
F3_V1 -->|address / must / &#40;true &amp;&amp; value:v4&#91;u_e31120:4&#93; == 0x3:4&#41; / call chain fx_dynamic_action_dispatch@ram:14880768/g:1/call:14880775:0| F3_O2
F3_V2 -->|address / must / &#40;true &amp;&amp; value:v4&#91;u_e31120:4&#93; == 0x3:4&#41; / call chain fx_dynamic_action_dispatch@ram:14880768/g:1/call:14880775:0| F3_O4
F3_V4 -->|value / def-use / must / &#40;true &amp;&amp; value:v4&#91;u_e31120:4&#93; == 0x3:4&#41; / call chain fx_dynamic_action_dispatch@ram:14880768/g:1/call:14880775:0| F3_O1
F3_V4 -->|value / def-use / must / &#40;true &amp;&amp; value:v4&#91;u_e31120:4&#93; == 0x3:4&#41; / call chain fx_dynamic_action_dispatch@ram:14880768/g:1/call:14880775:0| F3_O3
F3_O1 -->|value / def-use / must / &#40;true &amp;&amp; value:v4&#91;u_e31120:4&#93; == 0x3:4&#41; / call chain fx_dynamic_action_dispatch@ram:14880768/g:1/call:14880775:0| F3_V1
F3_O3 -->|value / def-use / must / &#40;true &amp;&amp; value:v4&#91;u_e31120:4&#93; == 0x3:4&#41; / call chain fx_dynamic_action_dispatch@ram:14880768/g:1/call:14880775:0| F3_V2
F3_O4 -->|value / def-use / must / &#40;true &amp;&amp; value:v4&#91;u_e31120:4&#93; == 0x3:4&#41; / call chain fx_dynamic_action_dispatch@ram:14880768/g:1/call:14880775:0| F3_V3
F0_V14 -->|value / def-use / must| F0_O8
F0_O8 -.->|call input / may / &#40;true &amp;&amp; value:v4&#91;u_e31120:4&#93; == 0x3:4&#41; / call chain fx_dynamic_action_dispatch@ram:14880768/g:1/call:14880775:0| F2_V3
F0_O8 -.->|call input / may / &#40;true &amp;&amp; value:v4&#91;u_e31120:4&#93; == 0x3:4&#41; / call chain fx_dynamic_action_dispatch@ram:14880768/g:1/call:14880775:0| F3_V4
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
F0_V14_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V14_FORWARD_FRONTIER_0 traversalFrontier;
```

