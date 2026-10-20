# Global DFG Integration Report: S3_14CloneInlineWrapperProvenance

Two address-distinct functions contain cloned Low P-code field readers. A third function wraps one clone, and a dispatcher also contains the same field LOAD inline. The semantic model must preserve every machine access and call boundary while sharing only the compatible observed layout shape.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["s3_14_dispatch_shapes<br/>ram:0xa44000"])
CALL_F1(["s3_14_clone_a<br/>ram:0xa44100"])
CALL_F2(["s3_14_clone_b<br/>ram:0xa44200"])
CALL_F3(["s3_14_forwarding_wrapper<br/>ram:0xa44300"])
CALL_F0 -->|O3 at ram:0xa44001 / direct| CALL_F1
CALL_F0 -->|O5 at ram:0xa44003 / direct| CALL_F2
CALL_F0 -->|O7 at ram:0xa44005 / direct| CALL_F3
CALL_F3 -->|O1 at ram:0xa44300 / direct| CALL_F1
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
class CALL_F3 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v20-e46fdd1450c157dd30258ced28b23b37259331484cddce3cf297f019bb7351ec` (epoch 1) pinned to Global DFG target revision 1. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| s3_14_dispatch_shapes | none | no | none |
| s3_14_clone_a | none | no | none |
| s3_14_clone_b | none | no | none |
| s3_14_forwarding_wrapper | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| s3_14_dispatch_shapes | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| s3_14_clone_a | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| s3_14_clone_b | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| s3_14_forwarding_wrapper | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| s3_14_dispatch_shapes | ram:0xa44000 | 4 | 12 | 16 | 3 | 1 | yes |
| s3_14_clone_a | ram:0xa44100 | 1 | 4 | 7 | 0 | 1 | yes |
| s3_14_clone_b | ram:0xa44200 | 1 | 4 | 7 | 0 | 1 | yes |
| s3_14_forwarding_wrapper | ram:0xa44300 | 2 | 2 | 2 | 1 | 0 | yes |

## Query observations

- Function entry addresses and Low P-code operation anchors differ for the clones even though their opcode sequences match.
- The two caller inputs are independent ABI entries. The fixture supplies no allocation identity, source method identity, or type declaration to the analyzer.
- The caller's backward LOAD slice remains partial at unknown_memory_effect because no call-effect profile claims that the intervening calls preserve memory. Clone-entry backward slices include the known caller routes and keep a no_caller_for_implicit_entry frontier for possible callers outside this fixture.

### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| s3_14_dispatch_shapes@ram:10764288/g:1/call:10764289:0 | s3_14_clone_a | `RCX` | No direct callee LOAD supplied | local entry (`register:0x8:8`): ImplicitEntryRef; no persistent local node | No exact caller STORE in query provenance | complete |
| s3_14_dispatch_shapes@ram:10764288/g:1/call:10764291:0 | s3_14_clone_b | `RCX` | No direct callee LOAD supplied | s3_14_dispatch_shapes SSA output V3 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |
| s3_14_forwarding_wrapper@ram:10765056/g:4/call:10765056:0 | s3_14_clone_a | `RCX` | No direct callee LOAD supplied | local entry (`register:0x8:8`): ImplicitEntryRef; no persistent local node | No exact caller STORE in query provenance | complete |

## Function s3_14_dispatch_shapes

Entry: ram:0xa44000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct fx_CommonThing {
    unsigned long long id;
    unsigned int type;
    unsigned int padding;
    unsigned long long state;
};
void fx_dispatch(fx_CommonThing *a, fx_CommonThing *b) {
    fx_clone_a(a);
    fx_clone_b(b);
    fx_wrapper(a);
    observe64(read64((uintptr_t)a + 0x10)); // inlined equivalent; no CALL
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa44000 | 0 | COPY | u_a44100:8 | RCX |
| ram:0xa44000 | 1 | COPY | u_a44108:8 | RDX |
| ram:0xa44001 | 0 | CALL | — | 0xa44100:8 |
| ram:0xa44002 | 0 | COPY | RCX | u_a44108:8 |
| ram:0xa44003 | 0 | CALL | — | 0xa44200:8 |
| ram:0xa44004 | 0 | COPY | RCX | u_a44100:8 |
| ram:0xa44005 | 0 | CALL | — | 0xa44300:8 |
| ram:0xa44006 | 0 | COPY | RCX | u_a44100:8 |
| ram:0xa44007 | 0 | INT_ADD | u_a44120:8 | RCX, 0x10:8 |
| ram:0xa44008 | 0 | LOAD | u_a44128:8 | 0x1:8, u_a44120:8 |
| ram:0xa44009 | 0 | COPY | RAX | u_a44128:8 |
| ram:0xa4400a | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xa44000 … ram:0xa44001\nops=3"]
F0_B2["B2\nram:0xa44002 … ram:0xa44003\nops=2"]
F0_B3["B3\nram:0xa44004 … ram:0xa44005\nops=2"]
F0_B4["B4\nram:0xa44006 … ram:0xa4400a\nops=5"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 unconditional / in-slot 0| F0_B2
F0_B2 -->|e3 unconditional / in-slot 0| F0_B3
F0_B3 -->|e4 unconditional / in-slot 0| F0_B4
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
| e4 | B3 | 0 | B4 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V3["V3 SSA output\nRCX"]
F0_V4["V4 SSA output\nRCX"]
F0_V8["V8 SSA output\nRAX"]
F0_V9["V9 local entry\nRCX"]
class F0_V9 entryPoint;
F0_V10["V10 local entry\nRDX"]
class F0_V10 entryPoint;
F0_V11["V11 constant\n0xa44100:8\n0xa44100"]
class F0_V11 constantValue;
F0_V12["V12 constant\n0xa44200:8\n0xa44200"]
class F0_V12 constantValue;
F0_V13["V13 constant\n0xa44300:8\n0xa44300"]
class F0_V13 constantValue;
F0_V14["V14 constant\n0x10:8\n0x10"]
class F0_V14 constantValue;
F0_V15["V15 constant\n0x1:8\n0x1"]
class F0_V15 constantValue;
F0_V16["V16 constant\n0x0:8\n0x0"]
class F0_V16 constantValue;
F0_O1["O1 COPY\nB1"]
F0_O2["O2 COPY\nB1"]
F0_O3["O3 CALL\nB1"]
F0_O4["O4 COPY\nB2"]
F0_O5["O5 CALL\nB2"]
F0_O6["O6 COPY\nB3"]
F0_O7["O7 CALL\nB3"]
F0_O8["O8 COPY\nB4"]
F0_O9["O9 INT_ADD\nB4"]
F0_O10["O10 LOAD\nB4"]
class F0_O10 loadStoreOperation;
F0_O11["O11 COPY\nB4"]
F0_O12["O12 RETURN\nB4"]
F0_V9 -->|input 0| F0_O1
F0_V10 -->|input 0| F0_O2
F0_V11 -->|input 0| F0_O3
F0_O2 -->|writes u_a44108:8 / input 0| F0_O4
F0_O4 -->|writes RCX| F0_V3
F0_V12 -->|input 0| F0_O5
F0_O1 -->|writes u_a44100:8 / input 0| F0_O6
F0_O6 -->|writes RCX| F0_V4
F0_V13 -->|input 0| F0_O7
F0_O1 -->|writes u_a44100:8 / input 0| F0_O8
F0_O8 -->|writes RCX / input 0| F0_O9
F0_V14 -->|input 1| F0_O9
F0_V15 -->|input 0| F0_O10
F0_O9 -->|writes u_a44120:8 / input 1| F0_O10
F0_O10 -->|writes u_a44128:8 / input 0| F0_O11
F0_O11 -->|writes RAX| F0_V8
F0_V16 -->|input 0| F0_O12
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa44000 + 0 | COPY | V9 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xa44000 + 1 | COPY | V10 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xa44001 + 0 | CALL | V11 | — | true | exact under CFG |
| O4 | B2 | ram:0xa44002 + 0 | COPY | V2 | V3 | true | exact under CFG |
| O5 | B2 | ram:0xa44003 + 0 | CALL | V12 | — | true | exact under CFG |
| O6 | B3 | ram:0xa44004 + 0 | COPY | V1 | V4 | true | exact under CFG |
| O7 | B3 | ram:0xa44005 + 0 | CALL | V13 | — | true | exact under CFG |
| O8 | B4 | ram:0xa44006 + 0 | COPY | V1 | V5 | true | exact under CFG |
| O9 | B4 | ram:0xa44007 + 0 | INT_ADD | V5, V14 | V6 | true | exact under CFG |
| O10 | B4 | ram:0xa44008 + 0 | LOAD | V15, V6 | V7 | true | exact under CFG |
| O11 | B4 | ram:0xa44009 + 0 | COPY | V7 | V8 | true | exact under CFG |
| O12 | B4 | ram:0xa4400a + 0 | RETURN | V16 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_a44100:8 | O1 | — |  | yes |
| V2 | SSA output | u_a44108:8 | O2 | — |  | yes |
| V3 | SSA output | RCX | O4 | — |  | yes |
| V4 | SSA output | RCX | O6 | — |  | yes |
| V5 | SSA output | RCX | O8 | — |  | yes |
| V6 | SSA output | u_a44120:8 | O9 | — |  | yes |
| V7 | SSA output | u_a44128:8 | O10 | — |  | yes |
| V8 | SSA output | RAX | O11 | — |  | yes |
| V9 | local entry | RCX | — | — |  | yes |
| V10 | local entry | RDX | — | — |  | yes |
| V11 | constant | 0xa44100:8 | — | 0xa44100 |  | yes |
| V12 | constant | 0xa44200:8 | — | 0xa44200 |  | yes |
| V13 | constant | 0xa44300:8 | — | 0xa44300 |  | yes |
| V14 | constant | 0x10:8 | — | 0x10 |  | yes |
| V15 | constant | 0x1:8 | — | 0x1 |  | yes |
| V16 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 COPY input[0] | V9 | RCX (register offset 0x8, 8 bytes) |
| RDX (register offset 0x10, 8 bytes) | O2 COPY input[0] | V10 | RDX (register offset 0x10, 8 bytes) |
| RDX (register offset 0x10, 8 bytes) | O4 COPY input[0] | V2 | u_a44108:8 |
| RCX (register offset 0x8, 8 bytes) | O6 COPY input[0] | V1 | u_a44100:8 |
| RCX (register offset 0x8, 8 bytes) | O8 COPY input[0] | V1 | u_a44100:8 |
| RCX (register offset 0x8, 8 bytes) | O9 INT_ADD input[0] | V5 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O10 LOAD input[1] | V6 | u_a44120:8 |
| RCX (register offset 0x8, 8 bytes) | O11 COPY input[0] | V7 | u_a44128:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RDX (register offset 0x10, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| s3_14_dispatch_shapes@ram:10764288/g:1/call:10764289:0 | 0 | O3 | V11 | 0xa44100 | virtual target/effect relation resolved at query time |
| s3_14_dispatch_shapes@ram:10764288/g:1/call:10764291:0 | 0 | O5 | V12 | 0xa44200 | virtual target/effect relation resolved at query time |
| s3_14_dispatch_shapes@ram:10764288/g:1/call:10764293:0 | 0 | O7 | V13 | 0xa44300 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O10 | LOAD | V6 | V7 | 8 | none observed | yes |

## Function s3_14_clone_a

Entry: ram:0xa44100; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void fx_clone_a(fx_CommonThing *p) {
    observe64(read64((uintptr_t)p + 0x10));
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa44100 | 0 | INT_ADD | u_a44200:8 | RCX, 0x10:8 |
| ram:0xa44101 | 0 | LOAD | u_a44208:8 | 0x1:8, u_a44200:8 |
| ram:0xa44102 | 0 | COPY | RAX | u_a44208:8 |
| ram:0xa44103 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0xa44100 … ram:0xa44103\nops=4"]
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
F1_O1 -->|writes u_a44200:8 / input 1| F1_O2
F1_O2 -->|writes u_a44208:8 / input 0| F1_O3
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
| O1 | B1 | ram:0xa44100 + 0 | INT_ADD | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xa44101 + 0 | LOAD | V6, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xa44102 + 0 | COPY | V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xa44103 + 0 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_a44200:8 | O1 | — |  | yes |
| V2 | SSA output | u_a44208:8 | O2 | — |  | yes |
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
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_a44200:8 |
| RCX (register offset 0x8, 8 bytes) | O3 COPY input[0] | V2 | u_a44208:8 |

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

## Function s3_14_clone_b

Entry: ram:0xa44200; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void fx_clone_b(fx_CommonThing *p) {
    observe64(read64((uintptr_t)p + 0x10)); // cloned Low P-code shape, distinct instructions
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa44200 | 0 | INT_ADD | u_a44300:8 | RCX, 0x10:8 |
| ram:0xa44201 | 0 | LOAD | u_a44308:8 | 0x1:8, u_a44300:8 |
| ram:0xa44202 | 0 | COPY | RAX | u_a44308:8 |
| ram:0xa44203 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0xa44200 … ram:0xa44203\nops=4"]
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
F2_O1 -->|writes u_a44300:8 / input 1| F2_O2
F2_O2 -->|writes u_a44308:8 / input 0| F2_O3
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
| O1 | B1 | ram:0xa44200 + 0 | INT_ADD | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xa44201 + 0 | LOAD | V6, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xa44202 + 0 | COPY | V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xa44203 + 0 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_a44300:8 | O1 | — |  | yes |
| V2 | SSA output | u_a44308:8 | O2 | — |  | yes |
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
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_a44300:8 |
| RCX (register offset 0x8, 8 bytes) | O3 COPY input[0] | V2 | u_a44308:8 |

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

## Function s3_14_forwarding_wrapper

Entry: ram:0xa44300; local graph revision: 4; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void fx_wrapper(fx_CommonThing *p) {
    fx_clone_a(p);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa44300 | 0 | CALL | — | 0xa44100:8 |
| ram:0xa44301 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F3_ENTRY([function entry])
F3_B1["B1\nram:0xa44300 … ram:0xa44300\nops=1"]
F3_B2["B2\nram:0xa44301 … ram:0xa44301\nops=1"]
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
F3_V1["V1 constant\n0xa44100:8\n0xa44100"]
class F3_V1 constantValue;
F3_V2["V2 constant\n0x0:8\n0x0"]
class F3_V2 constantValue;
F3_O1["O1 CALL\nB1"]
F3_O2["O2 RETURN\nB2"]
F3_V1 -->|input 0| F3_O1
F3_V2 -->|input 0| F3_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa44300 + 0 | CALL | V1 | — | true | exact under CFG |
| O2 | B2 | ram:0xa44301 + 0 | RETURN | V2 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | constant | 0xa44100:8 | — | 0xa44100 |  | yes |
| V2 | constant | 0x0:8 | — | 0x0 |  | yes |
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
| s3_14_forwarding_wrapper@ram:10765056/g:4/call:10765056:0 | 0 | O1 | V1 | 0xa44100 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: s3_14_dispatch_shapes / V7 SSA output / u_a44128:8

#### Backward traversal

Completeness: **partial**; reason: `unknown_memory_effect`; traversed states: **18**; nodes: **17**; edges: **16**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["s3_14_dispatch_shapes / V1 SSA output<br/>u_a44100:8<br/>def O1"])
F0_V5(["s3_14_dispatch_shapes / V5 SSA output<br/>RCX<br/>def O8"])
F0_V6(["s3_14_dispatch_shapes / V6 SSA output<br/>u_a44120:8<br/>def O9"])
F0_V7(("s3_14_dispatch_shapes / V7 SSA output<br/>u_a44128:8<br/>def O10<br/>[TRAVERSAL ORIGIN]"))
class F0_V7 traversalOrigin;
F0_V9(["s3_14_dispatch_shapes / V9 local entry<br/>RCX"])
class F0_V9 entryPoint;
F0_V11(["s3_14_dispatch_shapes / V11 constant<br/>0xa44100:8<br/>0xa44100"])
class F0_V11 constantValue;
F0_V12(["s3_14_dispatch_shapes / V12 constant<br/>0xa44200:8<br/>0xa44200"])
class F0_V12 constantValue;
F0_V13(["s3_14_dispatch_shapes / V13 constant<br/>0xa44300:8<br/>0xa44300"])
class F0_V13 constantValue;
F0_V14(["s3_14_dispatch_shapes / V14 constant<br/>0x10:8<br/>0x10"])
class F0_V14 constantValue;
F0_V15(["s3_14_dispatch_shapes / V15 constant<br/>0x1:8<br/>0x1"])
class F0_V15 constantValue;
F0_O1["s3_14_dispatch_shapes / O1 COPY<br/>ram:0xa44000<br/>writes u_a44100:8<br/>inputs RCX"]
F0_O3["s3_14_dispatch_shapes / O3 CALL<br/>ram:0xa44001<br/>inputs 0xa44100:8"]
F0_O5["s3_14_dispatch_shapes / O5 CALL<br/>ram:0xa44003<br/>inputs 0xa44200:8"]
F0_O7["s3_14_dispatch_shapes / O7 CALL<br/>ram:0xa44005<br/>inputs 0xa44300:8"]
F0_O8["s3_14_dispatch_shapes / O8 COPY<br/>ram:0xa44006<br/>writes RCX<br/>inputs u_a44100:8"]
F0_O9["s3_14_dispatch_shapes / O9 INT_ADD<br/>ram:0xa44007<br/>writes u_a44120:8<br/>inputs RCX, 0x10:8"]
F0_O10["s3_14_dispatch_shapes / O10 LOAD<br/>ram:0xa44008<br/>writes u_a44128:8<br/>inputs 0x1:8, u_a44120:8"]
class F0_O10 loadStoreOperation;
F0_O8 -->|value / def-use / must| F0_V1
F0_O9 -->|value / def-use / must| F0_V5
F0_O10 -->|address / must| F0_V6
F0_O1 -->|value / def-use / must| F0_V9
F0_O3 -->|value / def-use / must| F0_V11
F0_O5 -->|value / def-use / must| F0_V12
F0_O7 -->|value / def-use / must| F0_V13
F0_O9 -->|value / def-use / must| F0_V14
F0_O10 -->|value / def-use / must| F0_V15
F0_V1 -->|value / def-use / must| F0_O1
F0_O10 -.->|memory contents / unknown| F0_O3
F0_O10 -.->|memory contents / unknown| F0_O5
F0_O10 -.->|memory contents / unknown| F0_O7
F0_V5 -->|value / def-use / must| F0_O8
F0_V6 -->|value / def-use / must| F0_O9
F0_V7 -->|value / def-use / must| F0_O10
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V7_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unknown_memory_effect<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V7_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V7(("s3_14_dispatch_shapes / V7 SSA output<br/>u_a44128:8<br/>def O10<br/>[TRAVERSAL ORIGIN]"))
class F0_V7 traversalOrigin;
F0_V8(["s3_14_dispatch_shapes / V8 SSA output<br/>RAX<br/>def O11"])
F0_O11["s3_14_dispatch_shapes / O11 COPY<br/>ram:0xa44009<br/>writes RAX<br/>inputs u_a44128:8"]
F0_V7 -->|value / def-use / must| F0_O11
F0_O11 -->|value / def-use / must| F0_V8
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 2: s3_14_clone_a / V2 SSA output / u_a44208:8

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **16**; nodes: **13**; edges: **13**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V1(["s3_14_clone_a / V1 SSA output<br/>u_a44200:8<br/>def O1"])
F1_V2(("s3_14_clone_a / V2 SSA output<br/>u_a44208:8<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F1_V2 traversalOrigin;
F1_V4(["s3_14_clone_a / V4 local entry<br/>RCX"])
class F1_V4 entryPoint;
F1_V5(["s3_14_clone_a / V5 constant<br/>0x10:8<br/>0x10"])
class F1_V5 constantValue;
F1_V6(["s3_14_clone_a / V6 constant<br/>0x1:8<br/>0x1"])
class F1_V6 constantValue;
F1_O1["s3_14_clone_a / O1 INT_ADD<br/>ram:0xa44100<br/>writes u_a44200:8<br/>inputs RCX, 0x10:8"]
F1_O2["s3_14_clone_a / O2 LOAD<br/>ram:0xa44101<br/>writes u_a44208:8<br/>inputs 0x1:8, u_a44200:8"]
class F1_O2 loadStoreOperation;
F0_V1(["s3_14_dispatch_shapes / V1 SSA output<br/>u_a44100:8<br/>def O1"])
F0_V4(["s3_14_dispatch_shapes / V4 SSA output<br/>RCX<br/>def O6"])
F0_V9(["s3_14_dispatch_shapes / V9 local entry<br/>RCX"])
class F0_V9 entryPoint;
F0_O1["s3_14_dispatch_shapes / O1 COPY<br/>ram:0xa44000<br/>writes u_a44100:8<br/>inputs RCX"]
F0_O6["s3_14_dispatch_shapes / O6 COPY<br/>ram:0xa44004<br/>writes RCX<br/>inputs u_a44100:8"]
F3_O1["s3_14_forwarding_wrapper / O1 CALL<br/>ram:0xa44300<br/>inputs 0xa44100:8"]
F1_O2 -->|address / must| F1_V1
F1_O1 -->|value / def-use / must| F1_V4
F1_O1 -->|value / def-use / must| F1_V5
F1_O2 -->|value / def-use / must| F1_V6
F1_V1 -->|value / def-use / must| F1_O1
F1_V2 -->|value / def-use / must| F1_O2
F0_O6 -->|value / def-use / must| F0_V1
F3_O1 -.->|call input / may| F0_V4
F1_V4 -.->|call input / may| F0_V9
F0_O1 -->|value / def-use / must| F0_V9
F0_V1 -->|value / def-use / must| F0_O1
F0_V4 -->|value / def-use / must| F0_O6
F1_V4 -.->|call input / may| F3_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F1_V2_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V2_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **10**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V2(("s3_14_clone_a / V2 SSA output<br/>u_a44208:8<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F1_V2 traversalOrigin;
F1_V3(["s3_14_clone_a / V3 SSA output<br/>RAX<br/>def O3"])
F1_O3["s3_14_clone_a / O3 COPY<br/>ram:0xa44102<br/>writes RAX<br/>inputs u_a44208:8"]
F1_V2 -->|value / def-use / must| F1_O3
F1_O3 -->|value / def-use / must| F1_V3
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 3: s3_14_clone_b / V2 SSA output / u_a44308:8

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **14**; nodes: **12**; edges: **11**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V1(["s3_14_clone_b / V1 SSA output<br/>u_a44300:8<br/>def O1"])
F2_V2(("s3_14_clone_b / V2 SSA output<br/>u_a44308:8<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F2_V2 traversalOrigin;
F2_V4(["s3_14_clone_b / V4 local entry<br/>RCX"])
class F2_V4 entryPoint;
F2_V5(["s3_14_clone_b / V5 constant<br/>0x10:8<br/>0x10"])
class F2_V5 constantValue;
F2_V6(["s3_14_clone_b / V6 constant<br/>0x1:8<br/>0x1"])
class F2_V6 constantValue;
F2_O1["s3_14_clone_b / O1 INT_ADD<br/>ram:0xa44200<br/>writes u_a44300:8<br/>inputs RCX, 0x10:8"]
F2_O2["s3_14_clone_b / O2 LOAD<br/>ram:0xa44201<br/>writes u_a44308:8<br/>inputs 0x1:8, u_a44300:8"]
class F2_O2 loadStoreOperation;
F0_V2(["s3_14_dispatch_shapes / V2 SSA output<br/>u_a44108:8<br/>def O2"])
F0_V3(["s3_14_dispatch_shapes / V3 SSA output<br/>RCX<br/>def O4"])
F0_V10(["s3_14_dispatch_shapes / V10 local entry<br/>RDX"])
class F0_V10 entryPoint;
F0_O2["s3_14_dispatch_shapes / O2 COPY<br/>ram:0xa44000<br/>writes u_a44108:8<br/>inputs RDX"]
F0_O4["s3_14_dispatch_shapes / O4 COPY<br/>ram:0xa44002<br/>writes RCX<br/>inputs u_a44108:8"]
F2_O2 -->|address / must| F2_V1
F2_O1 -->|value / def-use / must| F2_V4
F2_O1 -->|value / def-use / must| F2_V5
F2_O2 -->|value / def-use / must| F2_V6
F2_V1 -->|value / def-use / must| F2_O1
F2_V2 -->|value / def-use / must| F2_O2
F0_O4 -->|value / def-use / must| F0_V2
F2_V4 -.->|call input / may| F0_V3
F0_O2 -->|value / def-use / must| F0_V10
F0_V2 -->|value / def-use / must| F0_O2
F0_V3 -->|value / def-use / must| F0_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F2_V2_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F2_V2_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **4**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V2(("s3_14_clone_b / V2 SSA output<br/>u_a44308:8<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F2_V2 traversalOrigin;
F2_V3(["s3_14_clone_b / V3 SSA output<br/>RAX<br/>def O3"])
F2_O3["s3_14_clone_b / O3 COPY<br/>ram:0xa44202<br/>writes RAX<br/>inputs u_a44308:8"]
F2_V2 -->|value / def-use / must| F2_O3
F2_O3 -->|value / def-use / must| F2_V3
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

