# Global DFG Integration Report: DiamondDispatchKeepsThreeReceiverViewsDistinct

Three independent vfptr routes call one shared method body through VLeft*, VRight*, and the table-resolved VBase*. Their RCX actuals are complete-object +0x00, +0x18, and +0x40; each callsite keeps a distinct candidate receiver-to-formal relation even though all three image-backed slots identify the same code address.

## Call graph

Each function appears once. Solid edges identify direct targets or externally listed candidates; dotted edges retain residual unknown alternatives. Targets outside this report are shown as address nodes.

```mermaid
flowchart TD
CALL_F0(["diamond_dispatch_from_left_right_and_vbase<br/>ram:0xd34000"])
CALL_F1(["diamond_shared_virtual_method<br/>ram:0xd35000"])
CALL_F0 -->|O22 at ram:0xd34000 / listed candidate| CALL_F1
CALL_UNKNOWN_F0_C0{{"Residual target/effect unknown"}}
CALL_F0 -.->|O22 at ram:0xd34000 / residual unknown| CALL_UNKNOWN_F0_C0
CALL_F0 -->|O24 at ram:0xd34000 / listed candidate| CALL_F1
CALL_UNKNOWN_F0_C1{{"Residual target/effect unknown"}}
CALL_F0 -.->|O24 at ram:0xd34000 / residual unknown| CALL_UNKNOWN_F0_C1
CALL_F0 -->|O26 at ram:0xd34000 / listed candidate| CALL_F1
CALL_UNKNOWN_F0_C2{{"Residual target/effect unknown"}}
CALL_F0 -.->|O26 at ram:0xd34000 / residual unknown| CALL_UNKNOWN_F0_C2
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_UNKNOWN_F0_C0 unresolvedTarget;
class CALL_UNKNOWN_F0_C1 unresolvedTarget;
class CALL_UNKNOWN_F0_C2 unresolvedTarget;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v20-78c947874bec7264a67e6d3d7fc1bb2c27b9067839af8c9b9e6c4e49d7120a6c` (epoch 1) pinned to Global DFG target revision 3. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| diamond_dispatch_from_left_right_and_vbase | none | no | none |
| diamond_shared_virtual_method | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| diamond_dispatch_from_left_right_and_vbase | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| diamond_shared_virtual_method | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| diamond_dispatch_from_left_right_and_vbase | ram:0xd34000 | 1 | 27 | 29 | 3 | 8 | yes |
| diamond_shared_virtual_method | ram:0xd35000 | 1 | 3 | 4 | 0 | 0 | yes |

## Query observations

- The raw report keeps the three vfptr relocations, three slot relocations, and the signed right vbtable entry visible beside the call-boundary traversals. Backward traversal from VBase stops partially at an image-backed LOAD dependency because raw Global DFG traversal does not turn the external image snapshot into a local SSA input edge; the paired semantic model records a MUST +0x40 view relation supported by that exact table-entry LOAD and the captured bytes. Forward traversals show the may call-input edge into the shared method and retain an unmodeled-relation frontier rather than claiming a complete interprocedural walk.

### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| diamond_dispatch_from_left_right_and_vbase@ram:13844480/g:1/call:13844480:21 | diamond_shared_virtual_method | `RCX` | No direct callee LOAD supplied | diamond_dispatch_from_left_right_and_vbase SSA output V21 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |
| diamond_dispatch_from_left_right_and_vbase@ram:13844480/g:1/call:13844480:23 | diamond_shared_virtual_method | `RCX` | No direct callee LOAD supplied | diamond_dispatch_from_left_right_and_vbase SSA output V22 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |
| diamond_dispatch_from_left_right_and_vbase@ram:13844480/g:1/call:13844480:25 | diamond_shared_virtual_method | `RCX` | No direct callee LOAD supplied | diamond_dispatch_from_left_right_and_vbase SSA output V23 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |

## Function diamond_dispatch_from_left_right_and_vbase

Entry: ram:0xd34000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct fx_VBaseImage {
    void **vfptr;
    unsigned int shared_value;
};
struct fx_VLeftImage {
    void **vfptr;
    void **vbptr;
};
struct fx_VRightImage {
    void **vfptr;
    void **vbptr;
};
struct fx_VDiamondImage {
    fx_VLeftImage left;                 // +0x00
    unsigned long long gap_10;          // +0x10
    fx_VRightImage right;                // +0x18
    unsigned long long own_value;        // +0x28
    unsigned long long reserved_30;      // +0x30
    unsigned long long reserved_38;      // +0x38
    fx_VBaseImage shared;                // +0x40
};
unsigned int fx_shared_method(void *self);
void call_each_view(fx_VDiamondImage *d) {
    fx_VLeftImage *left = &d->left;
    fx_VRightImage *right = &d->right;
    fx_VBaseImage *base = (fx_VBaseImage *)((char *)d + 0x20 + 0x20);
    left->vfptr[0](left);
    right->vfptr[0](right);
    base->vfptr[0](base);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd34000 | 0 | COPY | u_d34100:8 | 0x8c0000:8 |
| ram:0xd34000 | 1 | INT_ADD | u_d34108:8 | u_d34100:8, 0x18:8 |
| ram:0xd34000 | 2 | INT_ADD | u_d34110:8 | u_d34108:8, 0x8:8 |
| ram:0xd34000 | 3 | LOAD | u_d34118:8 | 0x1:8, u_d34110:8 |
| ram:0xd34000 | 4 | INT_ADD | u_d34120:8 | u_d34118:8, 0x4:8 |
| ram:0xd34000 | 5 | LOAD | u_d34128:4 | 0x1:8, u_d34120:8 |
| ram:0xd34000 | 6 | INT_SEXT | u_d34130:8 | u_d34128:4 |
| ram:0xd34000 | 7 | INT_ADD | u_d34138:8 | u_d34110:8, u_d34130:8 |
| ram:0xd34000 | 8 | INT_ADD | u_d34148:8 | u_d34100:8, 0x0:8 |
| ram:0xd34000 | 9 | LOAD | u_d34140:8 | 0x1:8, u_d34148:8 |
| ram:0xd34000 | 10 | INT_ADD | u_d34148:8 | u_d34140:8, 0x0:8 |
| ram:0xd34000 | 11 | LOAD | u_d34150:8 | 0x1:8, u_d34148:8 |
| ram:0xd34000 | 12 | INT_ADD | u_d34160:8 | u_d34108:8, 0x0:8 |
| ram:0xd34000 | 13 | LOAD | u_d34158:8 | 0x1:8, u_d34160:8 |
| ram:0xd34000 | 14 | INT_ADD | u_d34160:8 | u_d34158:8, 0x0:8 |
| ram:0xd34000 | 15 | LOAD | u_d34168:8 | 0x1:8, u_d34160:8 |
| ram:0xd34000 | 16 | INT_ADD | u_d34178:8 | u_d34138:8, 0x0:8 |
| ram:0xd34000 | 17 | LOAD | u_d34170:8 | 0x1:8, u_d34178:8 |
| ram:0xd34000 | 18 | INT_ADD | u_d34178:8 | u_d34170:8, 0x0:8 |
| ram:0xd34000 | 19 | LOAD | u_d34180:8 | 0x1:8, u_d34178:8 |
| ram:0xd34000 | 20 | COPY | RCX | u_d34100:8 |
| ram:0xd34000 | 21 | CALLIND | — | u_d34150:8 |
| ram:0xd34000 | 22 | COPY | RCX | u_d34108:8 |
| ram:0xd34000 | 23 | CALLIND | — | u_d34168:8 |
| ram:0xd34000 | 24 | COPY | RCX | u_d34138:8 |
| ram:0xd34000 | 25 | CALLIND | — | u_d34180:8 |
| ram:0xd34000 | 26 | RETURN | — | 0x0:8 |

### Installed machine-image inputs

These exact bytes and relocation formulas were installed in the shared Global DFG image snapshot. They are machine evidence consumed by bounded LOAD evaluation; the source sketch does not supply their values.

| Start | Size | Bytes | Permissions | Byte order |
|---|---:|---|---|---|
| `ram:0x8c0000` | 80 | `0000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000` | read-only, non-executable | little-endian |
| `ram:0x8d0000` | 8 | `0000000000000000` | read-only, non-executable | little-endian |
| `ram:0x8d0100` | 8 | `0000000000000000` | read-only, non-executable | little-endian |
| `ram:0x8d0200` | 8 | `0000000000000000` | read-only, non-executable | little-endian |
| `ram:0x8d0300` | 8 | `0000000020000000` | read-only, non-executable | little-endian |

| Relocation place | Width | Formula | Target | Addend |
|---|---:|---|---|---:|
| `ram:0x8c0000` | 8 bytes | absolute | `ram:0x8d0000` | 0 |
| `ram:0x8c0018` | 8 bytes | absolute | `ram:0x8d0100` | 0 |
| `ram:0x8c0020` | 8 bytes | absolute | `ram:0x8d0300` | 0 |
| `ram:0x8c0040` | 8 bytes | absolute | `ram:0x8d0200` | 0 |
| `ram:0x8d0000` | 8 bytes | absolute | `ram:0xd35000` | 0 |
| `ram:0x8d0100` | 8 bytes | absolute | `ram:0xd35000` | 0 |
| `ram:0x8d0200` | 8 bytes | absolute | `ram:0xd35000` | 0 |


### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xd34000 … ram:0xd34000\nops=27"]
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
F0_V21["V21 SSA output\nRCX"]
F0_V22["V22 SSA output\nRCX"]
F0_V23["V23 SSA output\nRCX"]
F0_V24["V24 constant\n0x8c0000:8\n0x8c0000"]
class F0_V24 constantValue;
F0_V25["V25 constant\n0x18:8\n0x18"]
class F0_V25 constantValue;
F0_V26["V26 constant\n0x8:8\n0x8"]
class F0_V26 constantValue;
F0_V27["V27 constant\n0x1:8\n0x1"]
class F0_V27 constantValue;
F0_V28["V28 constant\n0x4:8\n0x4"]
class F0_V28 constantValue;
F0_V29["V29 constant\n0x0:8\n0x0"]
class F0_V29 constantValue;
F0_O1["O1 COPY\nB1"]
F0_O2["O2 INT_ADD\nB1"]
F0_O3["O3 INT_ADD\nB1"]
F0_O4["O4 LOAD\nB1"]
class F0_O4 loadStoreOperation;
F0_O5["O5 INT_ADD\nB1"]
F0_O6["O6 LOAD\nB1"]
class F0_O6 loadStoreOperation;
F0_O7["O7 INT_SEXT\nB1"]
F0_O8["O8 INT_ADD\nB1"]
F0_O9["O9 INT_ADD\nB1"]
F0_O10["O10 LOAD\nB1"]
class F0_O10 loadStoreOperation;
F0_O11["O11 INT_ADD\nB1"]
F0_O12["O12 LOAD\nB1"]
class F0_O12 loadStoreOperation;
F0_O13["O13 INT_ADD\nB1"]
F0_O14["O14 LOAD\nB1"]
class F0_O14 loadStoreOperation;
F0_O15["O15 INT_ADD\nB1"]
F0_O16["O16 LOAD\nB1"]
class F0_O16 loadStoreOperation;
F0_O17["O17 INT_ADD\nB1"]
F0_O18["O18 LOAD\nB1"]
class F0_O18 loadStoreOperation;
F0_O19["O19 INT_ADD\nB1"]
F0_O20["O20 LOAD\nB1"]
class F0_O20 loadStoreOperation;
F0_O21["O21 COPY\nB1"]
F0_O22["O22 CALLIND\nB1"]
F0_O23["O23 COPY\nB1"]
F0_O24["O24 CALLIND\nB1"]
F0_O25["O25 COPY\nB1"]
F0_O26["O26 CALLIND\nB1"]
F0_O27["O27 RETURN\nB1"]
F0_V24 -->|input 0| F0_O1
F0_O1 -->|writes u_d34100:8 / input 0| F0_O2
F0_V25 -->|input 1| F0_O2
F0_O2 -->|writes u_d34108:8 / input 0| F0_O3
F0_V26 -->|input 1| F0_O3
F0_V27 -->|input 0| F0_O4
F0_O3 -->|writes u_d34110:8 / input 1| F0_O4
F0_O4 -->|writes u_d34118:8 / input 0| F0_O5
F0_V28 -->|input 1| F0_O5
F0_V27 -->|input 0| F0_O6
F0_O5 -->|writes u_d34120:8 / input 1| F0_O6
F0_O6 -->|writes u_d34128:4 / input 0| F0_O7
F0_O3 -->|writes u_d34110:8 / input 0| F0_O8
F0_O7 -->|writes u_d34130:8 / input 1| F0_O8
F0_O1 -->|writes u_d34100:8 / input 0| F0_O9
F0_V29 -->|input 1| F0_O9
F0_V27 -->|input 0| F0_O10
F0_O9 -->|writes u_d34148:8 / input 1| F0_O10
F0_O10 -->|writes u_d34140:8 / input 0| F0_O11
F0_V29 -->|input 1| F0_O11
F0_V27 -->|input 0| F0_O12
F0_O11 -->|writes u_d34148:8 / input 1| F0_O12
F0_O2 -->|writes u_d34108:8 / input 0| F0_O13
F0_V29 -->|input 1| F0_O13
F0_V27 -->|input 0| F0_O14
F0_O13 -->|writes u_d34160:8 / input 1| F0_O14
F0_O14 -->|writes u_d34158:8 / input 0| F0_O15
F0_V29 -->|input 1| F0_O15
F0_V27 -->|input 0| F0_O16
F0_O15 -->|writes u_d34160:8 / input 1| F0_O16
F0_O8 -->|writes u_d34138:8 / input 0| F0_O17
F0_V29 -->|input 1| F0_O17
F0_V27 -->|input 0| F0_O18
F0_O17 -->|writes u_d34178:8 / input 1| F0_O18
F0_O18 -->|writes u_d34170:8 / input 0| F0_O19
F0_V29 -->|input 1| F0_O19
F0_V27 -->|input 0| F0_O20
F0_O19 -->|writes u_d34178:8 / input 1| F0_O20
F0_O1 -->|writes u_d34100:8 / input 0| F0_O21
F0_O21 -->|writes RCX| F0_V21
F0_O12 -->|writes u_d34150:8 / input 0| F0_O22
F0_O2 -->|writes u_d34108:8 / input 0| F0_O23
F0_O23 -->|writes RCX| F0_V22
F0_O16 -->|writes u_d34168:8 / input 0| F0_O24
F0_O8 -->|writes u_d34138:8 / input 0| F0_O25
F0_O25 -->|writes RCX| F0_V23
F0_O20 -->|writes u_d34180:8 / input 0| F0_O26
F0_V29 -->|input 0| F0_O27
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xd34000 + 0 | COPY | V24 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xd34000 + 1 | INT_ADD | V1, V25 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xd34000 + 2 | INT_ADD | V2, V26 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xd34000 + 3 | LOAD | V27, V3 | V4 | true | exact under CFG |
| O5 | B1 | ram:0xd34000 + 4 | INT_ADD | V4, V28 | V5 | true | exact under CFG |
| O6 | B1 | ram:0xd34000 + 5 | LOAD | V27, V5 | V6 | true | exact under CFG |
| O7 | B1 | ram:0xd34000 + 6 | INT_SEXT | V6 | V7 | true | exact under CFG |
| O8 | B1 | ram:0xd34000 + 7 | INT_ADD | V3, V7 | V8 | true | exact under CFG |
| O9 | B1 | ram:0xd34000 + 8 | INT_ADD | V1, V29 | V9 | true | exact under CFG |
| O10 | B1 | ram:0xd34000 + 9 | LOAD | V27, V9 | V10 | true | exact under CFG |
| O11 | B1 | ram:0xd34000 + 10 | INT_ADD | V10, V29 | V11 | true | exact under CFG |
| O12 | B1 | ram:0xd34000 + 11 | LOAD | V27, V11 | V12 | true | exact under CFG |
| O13 | B1 | ram:0xd34000 + 12 | INT_ADD | V2, V29 | V13 | true | exact under CFG |
| O14 | B1 | ram:0xd34000 + 13 | LOAD | V27, V13 | V14 | true | exact under CFG |
| O15 | B1 | ram:0xd34000 + 14 | INT_ADD | V14, V29 | V15 | true | exact under CFG |
| O16 | B1 | ram:0xd34000 + 15 | LOAD | V27, V15 | V16 | true | exact under CFG |
| O17 | B1 | ram:0xd34000 + 16 | INT_ADD | V8, V29 | V17 | true | exact under CFG |
| O18 | B1 | ram:0xd34000 + 17 | LOAD | V27, V17 | V18 | true | exact under CFG |
| O19 | B1 | ram:0xd34000 + 18 | INT_ADD | V18, V29 | V19 | true | exact under CFG |
| O20 | B1 | ram:0xd34000 + 19 | LOAD | V27, V19 | V20 | true | exact under CFG |
| O21 | B1 | ram:0xd34000 + 20 | COPY | V1 | V21 | true | exact under CFG |
| O22 | B1 | ram:0xd34000 + 21 | CALLIND | V12 | — | true | exact under CFG |
| O23 | B1 | ram:0xd34000 + 22 | COPY | V2 | V22 | true | exact under CFG |
| O24 | B1 | ram:0xd34000 + 23 | CALLIND | V16 | — | true | exact under CFG |
| O25 | B1 | ram:0xd34000 + 24 | COPY | V8 | V23 | true | exact under CFG |
| O26 | B1 | ram:0xd34000 + 25 | CALLIND | V20 | — | true | exact under CFG |
| O27 | B1 | ram:0xd34000 + 26 | RETURN | V29 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_d34100:8 | O1 | — |  | yes |
| V2 | SSA output | u_d34108:8 | O2 | — |  | yes |
| V3 | SSA output | u_d34110:8 | O3 | — |  | yes |
| V4 | SSA output | u_d34118:8 | O4 | — |  | yes |
| V5 | SSA output | u_d34120:8 | O5 | — |  | yes |
| V6 | SSA output | u_d34128:4 | O6 | — |  | yes |
| V7 | SSA output | u_d34130:8 | O7 | — |  | yes |
| V8 | SSA output | u_d34138:8 | O8 | — |  | yes |
| V9 | SSA output | u_d34148:8 | O9 | — |  | yes |
| V10 | SSA output | u_d34140:8 | O10 | — |  | yes |
| V11 | SSA output | u_d34148:8 | O11 | — |  | yes |
| V12 | SSA output | u_d34150:8 | O12 | — |  | yes |
| V13 | SSA output | u_d34160:8 | O13 | — |  | yes |
| V14 | SSA output | u_d34158:8 | O14 | — |  | yes |
| V15 | SSA output | u_d34160:8 | O15 | — |  | yes |
| V16 | SSA output | u_d34168:8 | O16 | — |  | yes |
| V17 | SSA output | u_d34178:8 | O17 | — |  | yes |
| V18 | SSA output | u_d34170:8 | O18 | — |  | yes |
| V19 | SSA output | u_d34178:8 | O19 | — |  | yes |
| V20 | SSA output | u_d34180:8 | O20 | — |  | yes |
| V21 | SSA output | RCX | O21 | — |  | yes |
| V22 | SSA output | RCX | O23 | — |  | yes |
| V23 | SSA output | RCX | O25 | — |  | yes |
| V24 | constant | 0x8c0000:8 | — | 0x8c0000 |  | yes |
| V25 | constant | 0x18:8 | — | 0x18 |  | yes |
| V26 | constant | 0x8:8 | — | 0x8 |  | yes |
| V27 | constant | 0x1:8 | — | 0x1 |  | yes |
| V28 | constant | 0x4:8 | — | 0x4 |  | yes |
| V29 | constant | 0x0:8 | — | 0x0 |  | yes |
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
| RCX (register offset 0x8, 8 bytes) | proven no | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| diamond_dispatch_from_left_right_and_vbase@ram:13844480/g:1/call:13844480:21 | 1 | O22 | V12 | unresolved | virtual target/effect relation resolved at query time |
| diamond_dispatch_from_left_right_and_vbase@ram:13844480/g:1/call:13844480:23 | 1 | O24 | V16 | unresolved | virtual target/effect relation resolved at query time |
| diamond_dispatch_from_left_right_and_vbase@ram:13844480/g:1/call:13844480:25 | 1 | O26 | V20 | unresolved | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O4 | LOAD | V3 | V4 | 8 | none observed | no |
| M2 | O6 | LOAD | V5 | V6 | 4 | M1 | no |
| M3 | O10 | LOAD | V9 | V10 | 8 | M2 | no |
| M4 | O12 | LOAD | V11 | V12 | 8 | M3 | no |
| M5 | O14 | LOAD | V13 | V14 | 8 | M4 | no |
| M6 | O16 | LOAD | V15 | V16 | 8 | M5 | no |
| M7 | O18 | LOAD | V17 | V18 | 8 | M6 | no |
| M8 | O20 | LOAD | V19 | V20 | 8 | M7 | no |

## Function diamond_shared_virtual_method

Entry: ram:0xd35000; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
unsigned int fx_shared_method(void *self) {
    (void)self;
    return 0;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd35000 | 0 | COPY | u_d35100:8 | RCX |
| ram:0xd35000 | 1 | COPY | RAX | 0x0:8 |
| ram:0xd35000 | 2 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0xd35000 … ram:0xd35000\nops=3"]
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
F1_V1["V1 SSA output\nu_d35100:8"]
F1_V2["V2 SSA output\nRAX"]
F1_V3["V3 local entry\nRCX"]
class F1_V3 entryPoint;
F1_V4["V4 constant\n0x0:8\n0x0"]
class F1_V4 constantValue;
F1_O1["O1 COPY\nB1"]
F1_O2["O2 COPY\nB1"]
F1_O3["O3 RETURN\nB1"]
F1_V3 -->|input 0| F1_O1
F1_O1 -->|writes u_d35100:8| F1_V1
F1_V4 -->|input 0| F1_O2
F1_O2 -->|writes RAX| F1_V2
F1_V4 -->|input 0| F1_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xd35000 + 0 | COPY | V3 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xd35000 + 1 | COPY | V4 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xd35000 + 2 | RETURN | V4 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_d35100:8 | O1 | — |  | yes |
| V2 | SSA output | RAX | O2 | — |  | yes |
| V3 | local entry | RCX | — | — |  | yes |
| V4 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 COPY input[0] | V3 | RCX (register offset 0x8, 8 bytes) |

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


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: diamond_dispatch_from_left_right_and_vbase / V21 SSA output / RCX

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **5**; nodes: **5**; edges: **4**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["diamond_dispatch_from_left_right_and_vbase / V1 SSA output<br/>u_d34100:8<br/>def O1"])
F0_V21(("diamond_dispatch_from_left_right_and_vbase / V21 SSA output<br/>RCX<br/>def O21<br/>[TRAVERSAL ORIGIN]"))
class F0_V21 traversalOrigin;
F0_V24(["diamond_dispatch_from_left_right_and_vbase / V24 constant<br/>0x8c0000:8<br/>0x8c0000"])
class F0_V24 constantValue;
F0_O1["diamond_dispatch_from_left_right_and_vbase / O1 COPY<br/>ram:0xd34000<br/>writes u_d34100:8<br/>inputs 0x8c0000:8"]
F0_O21["diamond_dispatch_from_left_right_and_vbase / O21 COPY<br/>ram:0xd34000<br/>writes RCX<br/>inputs u_d34100:8"]
F0_O21 -->|value / def-use / must| F0_V1
F0_O1 -->|value / def-use / must| F0_V24
F0_V1 -->|value / def-use / must| F0_O1
F0_V21 -->|value / def-use / must| F0_O21
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **5**; nodes: **4**; edges: **3**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V21(("diamond_dispatch_from_left_right_and_vbase / V21 SSA output<br/>RCX<br/>def O21<br/>[TRAVERSAL ORIGIN]"))
class F0_V21 traversalOrigin;
F1_V1(["diamond_shared_virtual_method / V1 SSA output<br/>u_d35100:8<br/>def O1"])
F1_V3(["diamond_shared_virtual_method / V3 local entry<br/>RCX"])
class F1_V3 entryPoint;
F1_O1["diamond_shared_virtual_method / O1 COPY<br/>ram:0xd35000<br/>writes u_d35100:8<br/>inputs RCX"]
F0_V21 -.->|call input / may / call chain diamond_dispatch_from_left_right_and_vbase@ram:13844480/g:1/call:13844480:21| F1_V3
F1_V3 -->|value / def-use / must / call chain diamond_dispatch_from_left_right_and_vbase@ram:13844480/g:1/call:13844480:21| F1_O1
F1_O1 -->|value / def-use / must / call chain diamond_dispatch_from_left_right_and_vbase@ram:13844480/g:1/call:13844480:21| F1_V1
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V21_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V21_FORWARD_FRONTIER_0 traversalFrontier;
```

### Traversal 2: diamond_dispatch_from_left_right_and_vbase / V22 SSA output / RCX

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **8**; nodes: **8**; edges: **7**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["diamond_dispatch_from_left_right_and_vbase / V1 SSA output<br/>u_d34100:8<br/>def O1"])
F0_V2(["diamond_dispatch_from_left_right_and_vbase / V2 SSA output<br/>u_d34108:8<br/>def O2"])
F0_V22(("diamond_dispatch_from_left_right_and_vbase / V22 SSA output<br/>RCX<br/>def O23<br/>[TRAVERSAL ORIGIN]"))
class F0_V22 traversalOrigin;
F0_V24(["diamond_dispatch_from_left_right_and_vbase / V24 constant<br/>0x8c0000:8<br/>0x8c0000"])
class F0_V24 constantValue;
F0_V25(["diamond_dispatch_from_left_right_and_vbase / V25 constant<br/>0x18:8<br/>0x18"])
class F0_V25 constantValue;
F0_O1["diamond_dispatch_from_left_right_and_vbase / O1 COPY<br/>ram:0xd34000<br/>writes u_d34100:8<br/>inputs 0x8c0000:8"]
F0_O2["diamond_dispatch_from_left_right_and_vbase / O2 INT_ADD<br/>ram:0xd34000<br/>writes u_d34108:8<br/>inputs u_d34100:8, 0x18:8"]
F0_O23["diamond_dispatch_from_left_right_and_vbase / O23 COPY<br/>ram:0xd34000<br/>writes RCX<br/>inputs u_d34108:8"]
F0_O2 -->|value / def-use / must| F0_V1
F0_O23 -->|value / def-use / must| F0_V2
F0_O1 -->|value / def-use / must| F0_V24
F0_O2 -->|value / def-use / must| F0_V25
F0_V1 -->|value / def-use / must| F0_O1
F0_V2 -->|value / def-use / must| F0_O2
F0_V22 -->|value / def-use / must| F0_O23
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **5**; nodes: **4**; edges: **3**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V22(("diamond_dispatch_from_left_right_and_vbase / V22 SSA output<br/>RCX<br/>def O23<br/>[TRAVERSAL ORIGIN]"))
class F0_V22 traversalOrigin;
F1_V1(["diamond_shared_virtual_method / V1 SSA output<br/>u_d35100:8<br/>def O1"])
F1_V3(["diamond_shared_virtual_method / V3 local entry<br/>RCX"])
class F1_V3 entryPoint;
F1_O1["diamond_shared_virtual_method / O1 COPY<br/>ram:0xd35000<br/>writes u_d35100:8<br/>inputs RCX"]
F0_V22 -.->|call input / may / call chain diamond_dispatch_from_left_right_and_vbase@ram:13844480/g:1/call:13844480:23| F1_V3
F1_V3 -->|value / def-use / must / call chain diamond_dispatch_from_left_right_and_vbase@ram:13844480/g:1/call:13844480:23| F1_O1
F1_O1 -->|value / def-use / must / call chain diamond_dispatch_from_left_right_and_vbase@ram:13844480/g:1/call:13844480:23| F1_V1
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V22_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V22_FORWARD_FRONTIER_0 traversalFrontier;
```

### Traversal 3: diamond_dispatch_from_left_right_and_vbase / V23 SSA output / RCX

#### Backward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **23**; nodes: **23**; edges: **26**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["diamond_dispatch_from_left_right_and_vbase / V1 SSA output<br/>u_d34100:8<br/>def O1"])
F0_V2(["diamond_dispatch_from_left_right_and_vbase / V2 SSA output<br/>u_d34108:8<br/>def O2"])
F0_V3(["diamond_dispatch_from_left_right_and_vbase / V3 SSA output<br/>u_d34110:8<br/>def O3"])
F0_V4(["diamond_dispatch_from_left_right_and_vbase / V4 SSA output<br/>u_d34118:8<br/>def O4"])
F0_V5(["diamond_dispatch_from_left_right_and_vbase / V5 SSA output<br/>u_d34120:8<br/>def O5"])
F0_V6(["diamond_dispatch_from_left_right_and_vbase / V6 SSA output<br/>u_d34128:4<br/>def O6"])
F0_V7(["diamond_dispatch_from_left_right_and_vbase / V7 SSA output<br/>u_d34130:8<br/>def O7"])
F0_V8(["diamond_dispatch_from_left_right_and_vbase / V8 SSA output<br/>u_d34138:8<br/>def O8"])
F0_V23(("diamond_dispatch_from_left_right_and_vbase / V23 SSA output<br/>RCX<br/>def O25<br/>[TRAVERSAL ORIGIN]"))
class F0_V23 traversalOrigin;
F0_V24(["diamond_dispatch_from_left_right_and_vbase / V24 constant<br/>0x8c0000:8<br/>0x8c0000"])
class F0_V24 constantValue;
F0_V25(["diamond_dispatch_from_left_right_and_vbase / V25 constant<br/>0x18:8<br/>0x18"])
class F0_V25 constantValue;
F0_V26(["diamond_dispatch_from_left_right_and_vbase / V26 constant<br/>0x8:8<br/>0x8"])
class F0_V26 constantValue;
F0_V27(["diamond_dispatch_from_left_right_and_vbase / V27 constant<br/>0x1:8<br/>0x1"])
class F0_V27 constantValue;
F0_V28(["diamond_dispatch_from_left_right_and_vbase / V28 constant<br/>0x4:8<br/>0x4"])
class F0_V28 constantValue;
F0_O1["diamond_dispatch_from_left_right_and_vbase / O1 COPY<br/>ram:0xd34000<br/>writes u_d34100:8<br/>inputs 0x8c0000:8"]
F0_O2["diamond_dispatch_from_left_right_and_vbase / O2 INT_ADD<br/>ram:0xd34000<br/>writes u_d34108:8<br/>inputs u_d34100:8, 0x18:8"]
F0_O3["diamond_dispatch_from_left_right_and_vbase / O3 INT_ADD<br/>ram:0xd34000<br/>writes u_d34110:8<br/>inputs u_d34108:8, 0x8:8"]
F0_O4["diamond_dispatch_from_left_right_and_vbase / O4 LOAD<br/>ram:0xd34000<br/>writes u_d34118:8<br/>inputs 0x1:8, u_d34110:8"]
class F0_O4 loadStoreOperation;
F0_O5["diamond_dispatch_from_left_right_and_vbase / O5 INT_ADD<br/>ram:0xd34000<br/>writes u_d34120:8<br/>inputs u_d34118:8, 0x4:8"]
F0_O6["diamond_dispatch_from_left_right_and_vbase / O6 LOAD<br/>ram:0xd34000<br/>writes u_d34128:4<br/>inputs 0x1:8, u_d34120:8"]
class F0_O6 loadStoreOperation;
F0_O7["diamond_dispatch_from_left_right_and_vbase / O7 INT_SEXT<br/>ram:0xd34000<br/>writes u_d34130:8<br/>inputs u_d34128:4"]
F0_O8["diamond_dispatch_from_left_right_and_vbase / O8 INT_ADD<br/>ram:0xd34000<br/>writes u_d34138:8<br/>inputs u_d34110:8, u_d34130:8"]
F0_O25["diamond_dispatch_from_left_right_and_vbase / O25 COPY<br/>ram:0xd34000<br/>writes RCX<br/>inputs u_d34138:8"]
F0_O2 -->|value / def-use / must| F0_V1
F0_O3 -->|value / def-use / must| F0_V2
F0_O4 -->|address / must| F0_V3
F0_O8 -->|value / def-use / must| F0_V3
F0_O5 -->|value / def-use / must| F0_V4
F0_O6 -->|address / must| F0_V5
F0_O7 -->|value / def-use / must| F0_V6
F0_O8 -->|value / def-use / must| F0_V7
F0_O25 -->|value / def-use / must| F0_V8
F0_O1 -->|value / def-use / must| F0_V24
F0_O2 -->|value / def-use / must| F0_V25
F0_O3 -->|value / def-use / must| F0_V26
F0_O4 -->|value / def-use / must| F0_V27
F0_O6 -->|value / def-use / must| F0_V27
F0_O5 -->|value / def-use / must| F0_V28
F0_V1 -->|value / def-use / must| F0_O1
F0_O4 -.->|memory contents / unknown| F0_O1
F0_V2 -->|value / def-use / must| F0_O2
F0_V3 -->|value / def-use / must| F0_O3
F0_V4 -->|value / def-use / must| F0_O4
F0_O6 -.->|memory contents / unknown| F0_O4
F0_V5 -->|value / def-use / must| F0_O5
F0_V6 -->|value / def-use / must| F0_O6
F0_V7 -->|value / def-use / must| F0_O7
F0_V8 -->|value / def-use / must| F0_O8
F0_V23 -->|value / def-use / must| F0_O25
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V23_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V23_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **5**; nodes: **4**; edges: **3**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V23(("diamond_dispatch_from_left_right_and_vbase / V23 SSA output<br/>RCX<br/>def O25<br/>[TRAVERSAL ORIGIN]"))
class F0_V23 traversalOrigin;
F1_V1(["diamond_shared_virtual_method / V1 SSA output<br/>u_d35100:8<br/>def O1"])
F1_V3(["diamond_shared_virtual_method / V3 local entry<br/>RCX"])
class F1_V3 entryPoint;
F1_O1["diamond_shared_virtual_method / O1 COPY<br/>ram:0xd35000<br/>writes u_d35100:8<br/>inputs RCX"]
F0_V23 -.->|call input / may / call chain diamond_dispatch_from_left_right_and_vbase@ram:13844480/g:1/call:13844480:25| F1_V3
F1_V3 -->|value / def-use / must / call chain diamond_dispatch_from_left_right_and_vbase@ram:13844480/g:1/call:13844480:25| F1_O1
F1_O1 -->|value / def-use / must / call chain diamond_dispatch_from_left_right_and_vbase@ram:13844480/g:1/call:13844480:25| F1_V1
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V23_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V23_FORWARD_FRONTIER_0 traversalFrontier;
```

