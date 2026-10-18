# Global DFG Integration Report: S2_11DirectIndirectInlineFieldEquivalence

One Low P-code caller observes the same field layout through a direct helper, a vptr-backed indirect call, and an inline-expanded address calculation plus LOAD. The reads retain separate provenance while reporting the same +0x10/8-byte field shape; a declared but unused +0x18 member is intentionally absent from the recovered evidence.

## Call graph

Each function appears once. Solid edges identify direct targets or externally listed candidates; dotted edges retain residual unknown alternatives. Targets outside this report are shown as address nodes.

```mermaid
flowchart TD
CALL_F0(["lowering_sequence<br/>ram:0xd50000"])
CALL_F1(["lowering_direct_body<br/>ram:0xd51000"])
CALL_F2(["lowering_indirect_body<br/>ram:0xd52000"])
CALL_F0 -->|O3 at ram:0xd50002 / direct| CALL_F1
CALL_F0 -->|O8 at ram:0xd50007 / listed candidate| CALL_F2
CALL_UNKNOWN_F0_C1{{"Residual target/effect unknown"}}
CALL_F0 -.->|O8 at ram:0xd50007 / residual unknown| CALL_UNKNOWN_F0_C1
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
class CALL_UNKNOWN_F0_C1 unresolvedTarget;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v20-1ab24cf8bd57d777a95d503a2f0f406cf40ad2cf6cc3ba793699d88d0bc4ee7d` (epoch 1) pinned to Global DFG target revision 2. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| lowering_sequence | none | no | none |
| lowering_direct_body | none | no | none |
| lowering_indirect_body | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| lowering_sequence | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| lowering_direct_body | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| lowering_indirect_body | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| lowering_sequence | ram:0xd50000 | 3 | 12 | 15 | 2 | 3 | yes |
| lowering_direct_body | ram:0xd51000 | 1 | 4 | 7 | 0 | 1 | yes |
| lowering_indirect_body | ram:0xd52000 | 1 | 4 | 7 | 0 | 1 | yes |

## Query observations

- The source sketches are report-only; the analyzer receives only three generic Low-P-code functions, one read-only object image, one read-only vtable image, and exact absolute relocations.
- The inline lowering appears as an address calculation and memory LOAD in the caller's own graph; there is no extra function body or call boundary for the inlined method.
- The +0x18 bytes exist in the supplied object image and oracle declaration but are not read by any machine operation, so they do not become field evidence. The inline parameter remains an independent object view.

### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| lowering_sequence@ram:13959168/g:1/call:13959170:0 | lowering_direct_body | `RCX` | No direct callee LOAD supplied | lowering_sequence SSA output V2 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |
| lowering_sequence@ram:13959168/g:1/call:13959175:0 | lowering_indirect_body | `RCX` | No direct callee LOAD supplied | lowering_sequence SSA output V6 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |

## Function lowering_sequence

Entry: ram:0xd50000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct fx_Record {
    void **dispatch;                       // +0x00
    unsigned long long reserved_08;        // +0x08
    unsigned long long live_value;          // +0x10
    unsigned long long dead_value;          // +0x18, declared but never read
};
typedef unsigned long long (*fx_Read)(fx_Record *);
extern fx_Record fx_fixture;
unsigned long long fx_exercise(fx_Record *p) {
    fx_read_direct(&fx_fixture);               // actual direct CALL; return value unused
    fx_Read read_live = (fx_Read)fx_fixture.dispatch[0];
    read_live(&fx_fixture);                     // actual vptr-backed CALLIND; result unused
    return p->live_value;                       // inlined body lowers to INT_ADD + LOAD
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd50000 | 0 | COPY | u_d50100:8 | RCX |
| ram:0xd50001 | 0 | COPY | RCX | 0xd53000:8 |
| ram:0xd50002 | 0 | CALL | — | 0xd51000:8 |
| ram:0xd50003 | 0 | LOAD | u_d50200:8 | 0x1:8, 0xd53000:8 |
| ram:0xd50004 | 0 | INT_ADD | u_d50208:8 | u_d50200:8, 0x0:8 |
| ram:0xd50005 | 0 | LOAD | u_d50210:8 | 0x1:8, u_d50208:8 |
| ram:0xd50006 | 0 | COPY | RCX | 0xd53000:8 |
| ram:0xd50007 | 0 | CALLIND | — | u_d50210:8 |
| ram:0xd50008 | 0 | INT_ADD | u_d50118:8 | u_d50100:8, 0x10:8 |
| ram:0xd50009 | 0 | LOAD | u_d50120:8 | 0x1:8, u_d50118:8 |
| ram:0xd5000a | 0 | COPY | RAX | u_d50120:8 |
| ram:0xd5000b | 0 | RETURN | — | 0x0:8 |

### Installed machine-image inputs

These exact bytes and relocation formulas were installed in the shared Global DFG image snapshot. They are machine evidence consumed by bounded LOAD evaluation; the source sketch does not supply their values.

| Start | Size | Bytes | Permissions | Byte order |
|---|---:|---|---|---|
| `ram:0xd53000` | 32 | `000000000000000000000000000000008877665544332211bebafecaefbeadde` | read-only, non-executable | little-endian |
| `ram:0xd53100` | 8 | `0000000000000000` | read-only, non-executable | little-endian |

| Relocation place | Width | Formula | Target | Addend |
|---|---:|---|---|---:|
| `ram:0xd53000` | 8 bytes | absolute | `ram:0xd53100` | 0 |
| `ram:0xd53100` | 8 bytes | absolute | `ram:0xd52000` | 0 |


### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xd50000 … ram:0xd50002\nops=3"]
F0_B2["B2\nram:0xd50003 … ram:0xd50007\nops=5"]
F0_B3["B3\nram:0xd50008 … ram:0xd5000b\nops=4"]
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
F0_V2["V2 SSA output\nRCX"]
F0_V6["V6 SSA output\nRCX"]
F0_V9["V9 SSA output\nRAX"]
F0_V10["V10 local entry\nRCX"]
class F0_V10 entryPoint;
F0_V11["V11 constant\n0xd53000:8\n0xd53000"]
class F0_V11 constantValue;
F0_V12["V12 constant\n0xd51000:8\n0xd51000"]
class F0_V12 constantValue;
F0_V13["V13 constant\n0x1:8\n0x1"]
class F0_V13 constantValue;
F0_V14["V14 constant\n0x0:8\n0x0"]
class F0_V14 constantValue;
F0_V15["V15 constant\n0x10:8\n0x10"]
class F0_V15 constantValue;
F0_O1["O1 COPY\nB1"]
F0_O2["O2 COPY\nB1"]
F0_O3["O3 CALL\nB1"]
F0_O4["O4 LOAD\nB2"]
class F0_O4 loadStoreOperation;
F0_O5["O5 INT_ADD\nB2"]
F0_O6["O6 LOAD\nB2"]
class F0_O6 loadStoreOperation;
F0_O7["O7 COPY\nB2"]
F0_O8["O8 CALLIND\nB2"]
F0_O9["O9 INT_ADD\nB3"]
F0_O10["O10 LOAD\nB3"]
class F0_O10 loadStoreOperation;
F0_O11["O11 COPY\nB3"]
F0_O12["O12 RETURN\nB3"]
F0_V10 -->|input 0| F0_O1
F0_V11 -->|input 0| F0_O2
F0_O2 -->|writes RCX| F0_V2
F0_V12 -->|input 0| F0_O3
F0_V13 -->|input 0| F0_O4
F0_V11 -->|input 1| F0_O4
F0_O4 -->|writes u_d50200:8 / input 0| F0_O5
F0_V14 -->|input 1| F0_O5
F0_V13 -->|input 0| F0_O6
F0_O5 -->|writes u_d50208:8 / input 1| F0_O6
F0_V11 -->|input 0| F0_O7
F0_O7 -->|writes RCX| F0_V6
F0_O6 -->|writes u_d50210:8 / input 0| F0_O8
F0_O1 -->|writes u_d50100:8 / input 0| F0_O9
F0_V15 -->|input 1| F0_O9
F0_V13 -->|input 0| F0_O10
F0_O9 -->|writes u_d50118:8 / input 1| F0_O10
F0_O10 -->|writes u_d50120:8 / input 0| F0_O11
F0_O11 -->|writes RAX| F0_V9
F0_V14 -->|input 0| F0_O12
F0_GM_ram_13971456_8{{"GLOBAL ram [0xd53000, 0xd53008&#41;"}}
class F0_GM_ram_13971456_8 globalMemory;
F0_GM_ram_13971456_8 -->|LOAD reads ram:0xd53000 &#40;8 bytes&#41;| F0_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xd50000 + 0 | COPY | V10 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xd50001 + 0 | COPY | V11 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xd50002 + 0 | CALL | V12 | — | true | exact under CFG |
| O4 | B2 | ram:0xd50003 + 0 | LOAD | V13, V11 | V3 | true | exact under CFG |
| O5 | B2 | ram:0xd50004 + 0 | INT_ADD | V3, V14 | V4 | true | exact under CFG |
| O6 | B2 | ram:0xd50005 + 0 | LOAD | V13, V4 | V5 | true | exact under CFG |
| O7 | B2 | ram:0xd50006 + 0 | COPY | V11 | V6 | true | exact under CFG |
| O8 | B2 | ram:0xd50007 + 0 | CALLIND | V5 | — | true | exact under CFG |
| O9 | B3 | ram:0xd50008 + 0 | INT_ADD | V1, V15 | V7 | true | exact under CFG |
| O10 | B3 | ram:0xd50009 + 0 | LOAD | V13, V7 | V8 | true | exact under CFG |
| O11 | B3 | ram:0xd5000a + 0 | COPY | V8 | V9 | true | exact under CFG |
| O12 | B3 | ram:0xd5000b + 0 | RETURN | V14 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_d50100:8 | O1 | — |  | yes |
| V2 | SSA output | RCX | O2 | — |  | yes |
| V3 | SSA output | u_d50200:8 | O4 | — |  | yes |
| V4 | SSA output | u_d50208:8 | O5 | — |  | yes |
| V5 | SSA output | u_d50210:8 | O6 | — |  | yes |
| V6 | SSA output | RCX | O7 | — |  | yes |
| V7 | SSA output | u_d50118:8 | O9 | — |  | yes |
| V8 | SSA output | u_d50120:8 | O10 | — |  | yes |
| V9 | SSA output | RAX | O11 | — |  | yes |
| V10 | local entry | RCX | — | — |  | yes |
| V11 | constant | 0xd53000:8 | — | 0xd53000 |  | yes |
| V12 | constant | 0xd51000:8 | — | 0xd51000 |  | yes |
| V13 | constant | 0x1:8 | — | 0x1 |  | yes |
| V14 | constant | 0x0:8 | — | 0x0 |  | yes |
| V15 | constant | 0x10:8 | — | 0x10 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 COPY input[0] | V10 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O9 INT_ADD input[0] | V1 | u_d50100:8 |
| RCX (register offset 0x8, 8 bytes) | O10 LOAD input[1] | V7 | u_d50118:8 |
| RCX (register offset 0x8, 8 bytes) | O11 COPY input[0] | V8 | u_d50120:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| lowering_sequence@ram:13959168/g:1/call:13959170:0 | 0 | O3 | V12 | 0xd51000 | virtual target/effect relation resolved at query time |
| lowering_sequence@ram:13959168/g:1/call:13959175:0 | 1 | O8 | V5 | unresolved | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O4 | LOAD | V11 | V3 | 8 | none observed | yes |
| M2 | O6 | LOAD | V4 | V5 | 8 | M1 | yes |
| M3 | O10 | LOAD | V7 | V8 | 8 | M2 | yes |

## Function lowering_direct_body

Entry: ram:0xd51000; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
unsigned long long fx_read_direct(fx_Record *p) {
    return p->live_value; // receiver-relative 8-byte LOAD at +0x10
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd51000 | 0 | INT_ADD | u_d51100:8 | RCX, 0x10:8 |
| ram:0xd51001 | 0 | LOAD | u_d51108:8 | 0x1:8, u_d51100:8 |
| ram:0xd51002 | 0 | COPY | RAX | u_d51108:8 |
| ram:0xd51003 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0xd51000 … ram:0xd51003\nops=4"]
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
F1_V3["V3 SSA output\nRAX"]
F1_V4["V4 local entry\nRCX"]
class F1_V4 entryPoint;
F1_V5["V5 constant\n0x10:8\n0x10"]
class F1_V5 constantValue;
F1_V6["V6 constant\n0x1:8\n0x1"]
class F1_V6 constantValue;
F1_V7["V7 constant\n0x0:8\n0x0"]
class F1_V7 constantValue;
F1_O1["O1 INT_ADD\nB1"]
F1_O2["O2 LOAD\nB1"]
class F1_O2 loadStoreOperation;
F1_O3["O3 COPY\nB1"]
F1_O4["O4 RETURN\nB1"]
F1_V4 -->|input 0| F1_O1
F1_V5 -->|input 1| F1_O1
F1_V6 -->|input 0| F1_O2
F1_O1 -->|writes u_d51100:8 / input 1| F1_O2
F1_O2 -->|writes u_d51108:8 / input 0| F1_O3
F1_O3 -->|writes RAX| F1_V3
F1_V7 -->|input 0| F1_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xd51000 + 0 | INT_ADD | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xd51001 + 0 | LOAD | V6, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xd51002 + 0 | COPY | V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xd51003 + 0 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_d51100:8 | O1 | — |  | yes |
| V2 | SSA output | u_d51108:8 | O2 | — |  | yes |
| V3 | SSA output | RAX | O3 | — |  | yes |
| V4 | local entry | RCX | — | — |  | yes |
| V5 | constant | 0x10:8 | — | 0x10 |  | yes |
| V6 | constant | 0x1:8 | — | 0x1 |  | yes |
| V7 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V4 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_d51100:8 |
| RCX (register offset 0x8, 8 bytes) | O3 COPY input[0] | V2 | u_d51108:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 8 | none observed | no |

## Function lowering_indirect_body

Entry: ram:0xd52000; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
unsigned long long fx_read_virtual(fx_Record *p) {
    return p->live_value; // same field shape reached by the indirect call
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd52000 | 0 | INT_ADD | u_d52100:8 | RCX, 0x10:8 |
| ram:0xd52001 | 0 | LOAD | u_d52108:8 | 0x1:8, u_d52100:8 |
| ram:0xd52002 | 0 | COPY | RAX | u_d52108:8 |
| ram:0xd52003 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0xd52000 … ram:0xd52003\nops=4"]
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
F2_V3["V3 SSA output\nRAX"]
F2_V4["V4 local entry\nRCX"]
class F2_V4 entryPoint;
F2_V5["V5 constant\n0x10:8\n0x10"]
class F2_V5 constantValue;
F2_V6["V6 constant\n0x1:8\n0x1"]
class F2_V6 constantValue;
F2_V7["V7 constant\n0x0:8\n0x0"]
class F2_V7 constantValue;
F2_O1["O1 INT_ADD\nB1"]
F2_O2["O2 LOAD\nB1"]
class F2_O2 loadStoreOperation;
F2_O3["O3 COPY\nB1"]
F2_O4["O4 RETURN\nB1"]
F2_V4 -->|input 0| F2_O1
F2_V5 -->|input 1| F2_O1
F2_V6 -->|input 0| F2_O2
F2_O1 -->|writes u_d52100:8 / input 1| F2_O2
F2_O2 -->|writes u_d52108:8 / input 0| F2_O3
F2_O3 -->|writes RAX| F2_V3
F2_V7 -->|input 0| F2_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xd52000 + 0 | INT_ADD | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xd52001 + 0 | LOAD | V6, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xd52002 + 0 | COPY | V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xd52003 + 0 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_d52100:8 | O1 | — |  | yes |
| V2 | SSA output | u_d52108:8 | O2 | — |  | yes |
| V3 | SSA output | RAX | O3 | — |  | yes |
| V4 | local entry | RCX | — | — |  | yes |
| V5 | constant | 0x10:8 | — | 0x10 |  | yes |
| V6 | constant | 0x1:8 | — | 0x1 |  | yes |
| V7 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V4 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_d52100:8 |
| RCX (register offset 0x8, 8 bytes) | O3 COPY input[0] | V2 | u_d52108:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 8 | none observed | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: lowering_sequence / V8 SSA output / u_d50120:8

#### Backward traversal

Completeness: **partial**; reason: `unknown_memory_effect`; traversed states: **21**; nodes: **20**; edges: **23**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["lowering_sequence / V1 SSA output<br/>u_d50100:8<br/>def O1"])
F0_V3(["lowering_sequence / V3 SSA output<br/>u_d50200:8<br/>def O4"])
F0_V4(["lowering_sequence / V4 SSA output<br/>u_d50208:8<br/>def O5"])
F0_V5(["lowering_sequence / V5 SSA output<br/>u_d50210:8<br/>def O6"])
F0_V7(["lowering_sequence / V7 SSA output<br/>u_d50118:8<br/>def O9"])
F0_V8(("lowering_sequence / V8 SSA output<br/>u_d50120:8<br/>def O10<br/>[TRAVERSAL ORIGIN]"))
class F0_V8 traversalOrigin;
F0_V10(["lowering_sequence / V10 local entry<br/>RCX"])
class F0_V10 entryPoint;
F0_V11(["lowering_sequence / V11 constant<br/>0xd53000:8<br/>0xd53000"])
class F0_V11 constantValue;
F0_V12(["lowering_sequence / V12 constant<br/>0xd51000:8<br/>0xd51000"])
class F0_V12 constantValue;
F0_V13(["lowering_sequence / V13 constant<br/>0x1:8<br/>0x1"])
class F0_V13 constantValue;
F0_V14(["lowering_sequence / V14 constant<br/>0x0:8<br/>0x0"])
class F0_V14 constantValue;
F0_V15(["lowering_sequence / V15 constant<br/>0x10:8<br/>0x10"])
class F0_V15 constantValue;
F0_O1["lowering_sequence / O1 COPY<br/>ram:0xd50000<br/>writes u_d50100:8<br/>inputs RCX"]
F0_O3["lowering_sequence / O3 CALL<br/>ram:0xd50002<br/>inputs 0xd51000:8"]
F0_O4["lowering_sequence / O4 LOAD<br/>ram:0xd50003<br/>writes u_d50200:8<br/>inputs 0x1:8, 0xd53000:8"]
class F0_O4 loadStoreOperation;
F0_O5["lowering_sequence / O5 INT_ADD<br/>ram:0xd50004<br/>writes u_d50208:8<br/>inputs u_d50200:8, 0x0:8"]
F0_O6["lowering_sequence / O6 LOAD<br/>ram:0xd50005<br/>writes u_d50210:8<br/>inputs 0x1:8, u_d50208:8"]
class F0_O6 loadStoreOperation;
F0_O8["lowering_sequence / O8 CALLIND<br/>ram:0xd50007<br/>inputs u_d50210:8"]
F0_O9["lowering_sequence / O9 INT_ADD<br/>ram:0xd50008<br/>writes u_d50118:8<br/>inputs u_d50100:8, 0x10:8"]
F0_O10["lowering_sequence / O10 LOAD<br/>ram:0xd50009<br/>writes u_d50120:8<br/>inputs 0x1:8, u_d50118:8"]
class F0_O10 loadStoreOperation;
F0_O9 -->|value / def-use / must| F0_V1
F0_O5 -->|value / def-use / must| F0_V3
F0_O6 -->|address / must| F0_V4
F0_O8 -->|value / def-use / must| F0_V5
F0_O10 -->|address / must| F0_V7
F0_O1 -->|value / def-use / must| F0_V10
F0_O4 -->|address / must| F0_V11
F0_O3 -->|value / def-use / must| F0_V12
F0_O4 -->|value / def-use / must| F0_V13
F0_O6 -->|value / def-use / must| F0_V13
F0_O10 -->|value / def-use / must| F0_V13
F0_O5 -->|value / def-use / must| F0_V14
F0_O9 -->|value / def-use / must| F0_V15
F0_V1 -->|value / def-use / must| F0_O1
F0_O4 -.->|memory contents / unknown| F0_O3
F0_O10 -.->|memory contents / unknown| F0_O3
F0_V3 -->|value / def-use / must| F0_O4
F0_O6 -.->|memory contents / unknown| F0_O4
F0_V4 -->|value / def-use / must| F0_O5
F0_V5 -->|value / def-use / must| F0_O6
F0_O10 -.->|memory contents / unknown| F0_O8
F0_V7 -->|value / def-use / must| F0_O9
F0_V8 -->|value / def-use / must| F0_O10
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V8_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unknown_memory_effect<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V8_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V8(("lowering_sequence / V8 SSA output<br/>u_d50120:8<br/>def O10<br/>[TRAVERSAL ORIGIN]"))
class F0_V8 traversalOrigin;
F0_V9(["lowering_sequence / V9 SSA output<br/>RAX<br/>def O11"])
F0_O11["lowering_sequence / O11 COPY<br/>ram:0xd5000a<br/>writes RAX<br/>inputs u_d50120:8"]
F0_V8 -->|value / def-use / must| F0_O11
F0_O11 -->|value / def-use / must| F0_V9
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 2: lowering_direct_body / V2 SSA output / u_d51108:8

#### Backward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **11**; nodes: **10**; edges: **9**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V1(["lowering_direct_body / V1 SSA output<br/>u_d51100:8<br/>def O1"])
F1_V2(("lowering_direct_body / V2 SSA output<br/>u_d51108:8<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F1_V2 traversalOrigin;
F1_V4(["lowering_direct_body / V4 local entry<br/>RCX"])
class F1_V4 entryPoint;
F1_V5(["lowering_direct_body / V5 constant<br/>0x10:8<br/>0x10"])
class F1_V5 constantValue;
F1_V6(["lowering_direct_body / V6 constant<br/>0x1:8<br/>0x1"])
class F1_V6 constantValue;
F1_O1["lowering_direct_body / O1 INT_ADD<br/>ram:0xd51000<br/>writes u_d51100:8<br/>inputs RCX, 0x10:8"]
F1_O2["lowering_direct_body / O2 LOAD<br/>ram:0xd51001<br/>writes u_d51108:8<br/>inputs 0x1:8, u_d51100:8"]
class F1_O2 loadStoreOperation;
F0_V2(["lowering_sequence / V2 SSA output<br/>RCX<br/>def O2"])
F0_V11(["lowering_sequence / V11 constant<br/>0xd53000:8<br/>0xd53000"])
class F0_V11 constantValue;
F0_O2["lowering_sequence / O2 COPY<br/>ram:0xd50001<br/>writes RCX<br/>inputs 0xd53000:8"]
F1_O2 -->|address / must| F1_V1
F1_O1 -->|value / def-use / must| F1_V4
F1_O1 -->|value / def-use / must| F1_V5
F1_O2 -->|value / def-use / must| F1_V6
F1_V1 -->|value / def-use / must| F1_O1
F1_V2 -->|value / def-use / must| F1_O2
F1_V4 -.->|call input / may| F0_V2
F0_O2 -->|value / def-use / must| F0_V11
F0_V2 -->|value / def-use / must| F0_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F1_V2_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V2_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **4**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V2(("lowering_direct_body / V2 SSA output<br/>u_d51108:8<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F1_V2 traversalOrigin;
F1_V3(["lowering_direct_body / V3 SSA output<br/>RAX<br/>def O3"])
F1_O3["lowering_direct_body / O3 COPY<br/>ram:0xd51002<br/>writes RAX<br/>inputs u_d51108:8"]
F1_V2 -->|value / def-use / must| F1_O3
F1_O3 -->|value / def-use / must| F1_V3
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 3: lowering_indirect_body / V2 SSA output / u_d52108:8

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **8**; nodes: **7**; edges: **6**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V1(["lowering_indirect_body / V1 SSA output<br/>u_d52100:8<br/>def O1"])
F2_V2(("lowering_indirect_body / V2 SSA output<br/>u_d52108:8<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F2_V2 traversalOrigin;
F2_V4(["lowering_indirect_body / V4 local entry<br/>RCX"])
class F2_V4 entryPoint;
F2_V5(["lowering_indirect_body / V5 constant<br/>0x10:8<br/>0x10"])
class F2_V5 constantValue;
F2_V6(["lowering_indirect_body / V6 constant<br/>0x1:8<br/>0x1"])
class F2_V6 constantValue;
F2_O1["lowering_indirect_body / O1 INT_ADD<br/>ram:0xd52000<br/>writes u_d52100:8<br/>inputs RCX, 0x10:8"]
F2_O2["lowering_indirect_body / O2 LOAD<br/>ram:0xd52001<br/>writes u_d52108:8<br/>inputs 0x1:8, u_d52100:8"]
class F2_O2 loadStoreOperation;
F2_O2 -->|address / must| F2_V1
F2_O1 -->|value / def-use / must| F2_V4
F2_O1 -->|value / def-use / must| F2_V5
F2_O2 -->|value / def-use / must| F2_V6
F2_V1 -->|value / def-use / must| F2_O1
F2_V2 -->|value / def-use / must| F2_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F2_V2_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F2_V2_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V2(("lowering_indirect_body / V2 SSA output<br/>u_d52108:8<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F2_V2 traversalOrigin;
F2_V3(["lowering_indirect_body / V3 SSA output<br/>RAX<br/>def O3"])
F2_O3["lowering_indirect_body / O3 COPY<br/>ram:0xd52002<br/>writes RAX<br/>inputs u_d52108:8"]
F2_V2 -->|value / def-use / must| F2_O3
F2_O3 -->|value / def-use / must| F2_V3
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

