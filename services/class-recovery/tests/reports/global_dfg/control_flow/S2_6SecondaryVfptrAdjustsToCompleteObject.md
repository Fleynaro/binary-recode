# Global DFG Integration Report: S2_6SecondaryVfptrAdjustsToCompleteObject

A complete object has primary and secondary vfptr locations at +0x00 and +0x10. The secondary table selects an adjusting thunk that subtracts 0x10 from its receiver before the shared implementation reads health at complete-object offset +0x20.

## Call graph

Each function appears once. Solid edges identify direct targets or externally listed candidates; dotted edges retain residual unknown alternatives. Targets outside this report are shown as address nodes.

```mermaid
flowchart TD
CALL_F0(["complete_object_secondary_dispatch<br/>ram:0xd60000"])
CALL_F1(["primary_field_method<br/>ram:0xd61000"])
CALL_F2(["secondary_receiver_adjusting_thunk<br/>ram:0xd61100"])
CALL_F3(["complete_object_health_method<br/>ram:0xd61200"])
CALL_F0 -->|O10 at ram:0xd60009 / listed candidate| CALL_F1
CALL_UNKNOWN_F0_C0{{"Residual target/effect unknown"}}
CALL_F0 -.->|O10 at ram:0xd60009 / residual unknown| CALL_UNKNOWN_F0_C0
CALL_F0 -->|O15 at ram:0xd6000e / listed candidate| CALL_F2
CALL_UNKNOWN_F0_C1{{"Residual target/effect unknown"}}
CALL_F0 -.->|O15 at ram:0xd6000e / residual unknown| CALL_UNKNOWN_F0_C1
CALL_F2 -->|O3 at ram:0xd61102 / direct| CALL_F3
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
class CALL_F3 reportFunction;
class CALL_UNKNOWN_F0_C0 unresolvedTarget;
class CALL_UNKNOWN_F0_C1 unresolvedTarget;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v24-d119f72068ca970a59700980a25971075f7d145973b0589402ea9058fd84633b` (epoch 1) pinned to Global DFG target revision 2. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| complete_object_secondary_dispatch | none | no | none |
| primary_field_method | none | no | none |
| secondary_receiver_adjusting_thunk | none | no | none |
| complete_object_health_method | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| complete_object_secondary_dispatch | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| primary_field_method | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| secondary_receiver_adjusting_thunk | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| complete_object_health_method | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| complete_object_secondary_dispatch | ram:0xd60000 | 3 | 16 | 18 | 2 | 7 | yes |
| primary_field_method | ram:0xd61000 | 1 | 4 | 7 | 0 | 1 | yes |
| secondary_receiver_adjusting_thunk | ram:0xd61100 | 2 | 4 | 6 | 1 | 0 | yes |
| complete_object_health_method | ram:0xd61200 | 1 | 4 | 7 | 0 | 1 | yes |

## Query observations

- The Low P-code driver combines constructor stores and both callsites so each table LOAD has an exact local reaching STORE.
- The table images are explicit read-only relocation data; source names and class declarations occur only in the report oracle.
- The signed `this - 0x10` operation records a secondary-to-complete address adjustment, not pointer-bit identity or a second allocation.

### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| complete_object_secondary_dispatch@ram:14024704/g:1/call:14024713:0 | primary_field_method | `RCX` | No direct callee LOAD supplied | complete_object_secondary_dispatch SSA output V6 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |
| complete_object_secondary_dispatch@ram:14024704/g:1/call:14024718:0 | secondary_receiver_adjusting_thunk | `RCX` | No direct callee LOAD supplied | complete_object_secondary_dispatch SSA output V10 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |
| secondary_receiver_adjusting_thunk@ram:14029056/g:3/call:14029058:0 | complete_object_health_method | `RCX` | No direct callee LOAD supplied | secondary_receiver_adjusting_thunk SSA output V2 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |

## Function complete_object_secondary_dispatch

Entry: ram:0xd60000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct fx_PrimaryImage { void **vptr; unsigned long long id; }; // size 0x10
struct fx_SecondaryImage { void **vptr; unsigned int faction; unsigned int pad; }; // size 0x10
struct fx_MIEnemyImage { fx_PrimaryImage primary; fx_SecondaryImage secondary; unsigned long long health; }; // health +0x20
struct fx_PrimaryTable { codeptr get_id; codeptr destroy; };
struct fx_SecondaryTable { codeptr get_health_thunk; codeptr destroy_thunk; };
void fx_mi_driver(fx_MIEnemyImage *p) {
    write64((addr)p + 0x00, VT_MI_PRIMARY);
    write64((addr)p + 0x10, VT_MI_SECONDARY);
    write64((addr)p + 0x20, 200);
    call_indirect(read64(read64((addr)p + 0x00) + 0x00), p);
    fx_SecondaryImage *s = (fx_SecondaryImage *)((addr)p + 0x10);
    call_indirect(read64(read64((addr)s + 0x00) + 0x00), s);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd60000 | 0 | STORE | — | 0x1:8, 0x850000:8, 0x851000:8 |
| ram:0xd60001 | 0 | INT_ADD | u_d60100:8 | 0x850000:8, 0x10:8 |
| ram:0xd60002 | 0 | STORE | — | 0x1:8, u_d60100:8, 0x851100:8 |
| ram:0xd60003 | 0 | INT_ADD | u_d60138:8 | 0x850000:8, 0x20:8 |
| ram:0xd60004 | 0 | STORE | — | 0x1:8, u_d60138:8, 0xc8:8 |
| ram:0xd60005 | 0 | LOAD | u_d60108:8 | 0x1:8, 0x850000:8 |
| ram:0xd60006 | 0 | INT_ADD | u_d60110:8 | u_d60108:8, 0x0:8 |
| ram:0xd60007 | 0 | LOAD | u_d60118:8 | 0x1:8, u_d60110:8 |
| ram:0xd60008 | 0 | COPY | RCX | 0x850000:8 |
| ram:0xd60009 | 0 | CALLIND | — | u_d60118:8 |
| ram:0xd6000a | 0 | LOAD | u_d60120:8 | 0x1:8, u_d60100:8 |
| ram:0xd6000b | 0 | INT_ADD | u_d60128:8 | u_d60120:8, 0x0:8 |
| ram:0xd6000c | 0 | LOAD | u_d60130:8 | 0x1:8, u_d60128:8 |
| ram:0xd6000d | 0 | COPY | RCX | u_d60100:8 |
| ram:0xd6000e | 0 | CALLIND | — | u_d60130:8 |
| ram:0xd6000f | 0 | RETURN | — | 0x0:8 |

### Installed machine-image inputs

These exact bytes and relocation formulas were installed in the shared Global DFG image snapshot. They are machine evidence consumed by bounded LOAD evaluation; the source sketch does not supply their values.

| Start | Size | Bytes | Permissions | Byte order |
|---|---:|---|---|---|
| `ram:0x850000` | 40 | `00000000000000000000000000000000000000000000000000000000000000000000000000000000` | writable, non-executable | little-endian |
| `ram:0x851000` | 16 | `00000000000000000000000000000000` | read-only, non-executable | little-endian |
| `ram:0x851100` | 16 | `00000000000000000000000000000000` | read-only, non-executable | little-endian |

| Relocation place | Width | Formula | Target | Addend |
|---|---:|---|---|---:|
| `ram:0x850000` | 8 bytes | absolute | `ram:0x851000` | 0 |
| `ram:0x850010` | 8 bytes | absolute | `ram:0x851100` | 0 |
| `ram:0x851000` | 8 bytes | absolute | `ram:0xd61000` | 0 |
| `ram:0x851008` | 8 bytes | absolute | `ram:0xd61300` | 0 |
| `ram:0x851100` | 8 bytes | absolute | `ram:0xd61100` | 0 |
| `ram:0x851108` | 8 bytes | absolute | `ram:0xd61400` | 0 |


### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xd60000 … ram:0xd60009\nops=10"]
F0_B2["B2\nram:0xd6000a … ram:0xd6000e\nops=5"]
F0_B3["B3\nram:0xd6000f … ram:0xd6000f\nops=1"]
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
F0_V6["V6 SSA output\nRCX"]
F0_V10["V10 SSA output\nRCX"]
F0_V11["V11 constant\n0x1:8\n0x1"]
class F0_V11 constantValue;
F0_V12["V12 constant\n0x850000:8\n0x850000"]
class F0_V12 constantValue;
F0_V13["V13 constant\n0x851000:8\n0x851000"]
class F0_V13 constantValue;
F0_V14["V14 constant\n0x10:8\n0x10"]
class F0_V14 constantValue;
F0_V15["V15 constant\n0x851100:8\n0x851100"]
class F0_V15 constantValue;
F0_V16["V16 constant\n0x20:8\n0x20"]
class F0_V16 constantValue;
F0_V17["V17 constant\n0xc8:8\n0xc8"]
class F0_V17 constantValue;
F0_V18["V18 constant\n0x0:8\n0x0"]
class F0_V18 constantValue;
F0_O1["O1 STORE\nB1"]
class F0_O1 loadStoreOperation;
F0_O2["O2 INT_ADD\nB1"]
F0_O3["O3 STORE\nB1"]
class F0_O3 loadStoreOperation;
F0_O4["O4 INT_ADD\nB1"]
F0_O5["O5 STORE\nB1"]
class F0_O5 loadStoreOperation;
F0_O6["O6 LOAD\nB1"]
class F0_O6 loadStoreOperation;
F0_O7["O7 INT_ADD\nB1"]
F0_O8["O8 LOAD\nB1"]
class F0_O8 loadStoreOperation;
F0_O9["O9 COPY\nB1"]
F0_O10["O10 CALLIND\nB1"]
F0_O11["O11 LOAD\nB2"]
class F0_O11 loadStoreOperation;
F0_O12["O12 INT_ADD\nB2"]
F0_O13["O13 LOAD\nB2"]
class F0_O13 loadStoreOperation;
F0_O14["O14 COPY\nB2"]
F0_O15["O15 CALLIND\nB2"]
F0_O16["O16 RETURN\nB3"]
F0_V11 -->|input 0| F0_O1
F0_V12 -->|input 1| F0_O1
F0_V13 -->|input 2| F0_O1
F0_V12 -->|input 0| F0_O2
F0_V14 -->|input 1| F0_O2
F0_V11 -->|input 0| F0_O3
F0_O2 -->|writes u_d60100:8 / input 1| F0_O3
F0_V15 -->|input 2| F0_O3
F0_V12 -->|input 0| F0_O4
F0_V16 -->|input 1| F0_O4
F0_V11 -->|input 0| F0_O5
F0_O4 -->|writes u_d60138:8 / input 1| F0_O5
F0_V17 -->|input 2| F0_O5
F0_V11 -->|input 0| F0_O6
F0_V12 -->|input 1| F0_O6
F0_O6 -->|writes u_d60108:8 / input 0| F0_O7
F0_V18 -->|input 1| F0_O7
F0_V11 -->|input 0| F0_O8
F0_O7 -->|writes u_d60110:8 / input 1| F0_O8
F0_V12 -->|input 0| F0_O9
F0_O9 -->|writes RCX| F0_V6
F0_O8 -->|writes u_d60118:8 / input 0| F0_O10
F0_V11 -->|input 0| F0_O11
F0_O2 -->|writes u_d60100:8 / input 1| F0_O11
F0_O11 -->|writes u_d60120:8 / input 0| F0_O12
F0_V18 -->|input 1| F0_O12
F0_V11 -->|input 0| F0_O13
F0_O12 -->|writes u_d60128:8 / input 1| F0_O13
F0_O2 -->|writes u_d60100:8 / input 0| F0_O14
F0_O14 -->|writes RCX| F0_V10
F0_O13 -->|writes u_d60130:8 / input 0| F0_O15
F0_V18 -->|input 0| F0_O16
F0_GM_ram_8716288_8{{"GLOBAL ram [0x850000, 0x850008&#41;"}}
class F0_GM_ram_8716288_8 globalMemory;
F0_O1 -->|STORE writes ram:0x850000 &#40;8 bytes&#41;| F0_GM_ram_8716288_8
F0_GM_ram_8716304_8{{"GLOBAL ram [0x850010, 0x850018&#41;"}}
class F0_GM_ram_8716304_8 globalMemory;
F0_O3 -->|STORE writes ram:0x850010 &#40;8 bytes&#41;| F0_GM_ram_8716304_8
F0_GM_ram_8716320_8{{"GLOBAL ram [0x850020, 0x850028&#41;"}}
class F0_GM_ram_8716320_8 globalMemory;
F0_O5 -->|STORE writes ram:0x850020 &#40;8 bytes&#41;| F0_GM_ram_8716320_8
F0_GM_ram_8716288_8 -->|LOAD reads ram:0x850000 &#40;8 bytes&#41;| F0_O6
F0_GM_ram_8716304_8 -->|LOAD reads ram:0x850010 &#40;8 bytes&#41;| F0_O11
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xd60000 + 0 | STORE | V11, V12, V13 | — | true | exact under CFG |
| O2 | B1 | ram:0xd60001 + 0 | INT_ADD | V12, V14 | V1 | true | exact under CFG |
| O3 | B1 | ram:0xd60002 + 0 | STORE | V11, V1, V15 | — | true | exact under CFG |
| O4 | B1 | ram:0xd60003 + 0 | INT_ADD | V12, V16 | V2 | true | exact under CFG |
| O5 | B1 | ram:0xd60004 + 0 | STORE | V11, V2, V17 | — | true | exact under CFG |
| O6 | B1 | ram:0xd60005 + 0 | LOAD | V11, V12 | V3 | true | exact under CFG |
| O7 | B1 | ram:0xd60006 + 0 | INT_ADD | V3, V18 | V4 | true | exact under CFG |
| O8 | B1 | ram:0xd60007 + 0 | LOAD | V11, V4 | V5 | true | exact under CFG |
| O9 | B1 | ram:0xd60008 + 0 | COPY | V12 | V6 | true | exact under CFG |
| O10 | B1 | ram:0xd60009 + 0 | CALLIND | V5 | — | true | exact under CFG |
| O11 | B2 | ram:0xd6000a + 0 | LOAD | V11, V1 | V7 | true | exact under CFG |
| O12 | B2 | ram:0xd6000b + 0 | INT_ADD | V7, V18 | V8 | true | exact under CFG |
| O13 | B2 | ram:0xd6000c + 0 | LOAD | V11, V8 | V9 | true | exact under CFG |
| O14 | B2 | ram:0xd6000d + 0 | COPY | V1 | V10 | true | exact under CFG |
| O15 | B2 | ram:0xd6000e + 0 | CALLIND | V9 | — | true | exact under CFG |
| O16 | B3 | ram:0xd6000f + 0 | RETURN | V18 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_d60100:8 | O2 | — |  | yes |
| V2 | SSA output | u_d60138:8 | O4 | — |  | yes |
| V3 | SSA output | u_d60108:8 | O6 | — |  | yes |
| V4 | SSA output | u_d60110:8 | O7 | — |  | yes |
| V5 | SSA output | u_d60118:8 | O8 | — |  | yes |
| V6 | SSA output | RCX | O9 | — |  | yes |
| V7 | SSA output | u_d60120:8 | O11 | — |  | yes |
| V8 | SSA output | u_d60128:8 | O12 | — |  | yes |
| V9 | SSA output | u_d60130:8 | O13 | — |  | yes |
| V10 | SSA output | RCX | O14 | — |  | yes |
| V11 | constant | 0x1:8 | — | 0x1 |  | yes |
| V12 | constant | 0x850000:8 | — | 0x850000 |  | yes |
| V13 | constant | 0x851000:8 | — | 0x851000 |  | yes |
| V14 | constant | 0x10:8 | — | 0x10 |  | yes |
| V15 | constant | 0x851100:8 | — | 0x851100 |  | yes |
| V16 | constant | 0x20:8 | — | 0x20 |  | yes |
| V17 | constant | 0xc8:8 | — | 0xc8 |  | yes |
| V18 | constant | 0x0:8 | — | 0x0 |  | yes |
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
| complete_object_secondary_dispatch@ram:14024704/g:1/call:14024713:0 | 1 | O10 | V5 | unresolved | virtual target/effect relation resolved at query time |
| complete_object_secondary_dispatch@ram:14024704/g:1/call:14024718:0 | 1 | O15 | V9 | unresolved | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O1 | STORE | V12 | V13 | 8 | none observed | no |
| M2 | O3 | STORE | V1 | V15 | 8 | M1 | no |
| M3 | O5 | STORE | V2 | V17 | 8 | M2 | no |
| M4 | O6 | LOAD | V12 | V3 | 8 | M3 | no |
| M5 | O8 | LOAD | V4 | V5 | 8 | M4 | no |
| M6 | O11 | LOAD | V1 | V7 | 8 | M5 | yes |
| M7 | O13 | LOAD | V8 | V9 | 8 | M6 | yes |

## Function primary_field_method

Entry: ram:0xd61000; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
u64 fx_enemy_get_id(fx_MIEnemyImage *complete_this) {
    return read64((addr)complete_this + 0x08);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd61000 | 0 | INT_ADD | u_d61100:8 | RCX, 0x8:8 |
| ram:0xd61001 | 0 | LOAD | u_d61108:8 | 0x1:8, u_d61100:8 |
| ram:0xd61002 | 0 | COPY | RAX | u_d61108:8 |
| ram:0xd61003 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0xd61000 … ram:0xd61003\nops=4"]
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
F1_V5["V5 constant\n0x8:8\n0x8"]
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
F1_O1 -->|writes u_d61100:8 / input 1| F1_O2
F1_O2 -->|writes u_d61108:8 / input 0| F1_O3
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
| O1 | B1 | ram:0xd61000 + 0 | INT_ADD | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xd61001 + 0 | LOAD | V6, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xd61002 + 0 | COPY | V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xd61003 + 0 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_d61100:8 | O1 | — |  | yes |
| V2 | SSA output | u_d61108:8 | O2 | — |  | yes |
| V3 | SSA output | RAX | O3 | — |  | yes |
| V4 | local entry | RCX | — | — |  | yes |
| V5 | constant | 0x8:8 | — | 0x8 |  | yes |
| V6 | constant | 0x1:8 | — | 0x1 |  | yes |
| V7 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V4 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_d61100:8 |
| RCX (register offset 0x8, 8 bytes) | O3 COPY input[0] | V2 | u_d61108:8 |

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

## Function secondary_receiver_adjusting_thunk

Entry: ram:0xd61100; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
u64 fx_enemy_secondary_get_health_thunk(fx_SecondaryImage *secondary_this) {
    fx_MIEnemyImage *complete_this = (fx_MIEnemyImage *)((addr)secondary_this - 0x10);
    return fx_enemy_get_health(complete_this);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd61100 | 0 | INT_SUB | u_d61200:8 | RCX, 0x10:8 |
| ram:0xd61101 | 0 | COPY | RCX | u_d61200:8 |
| ram:0xd61102 | 0 | CALL | — | 0xd61200:8 |
| ram:0xd61103 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0xd61100 … ram:0xd61102\nops=3"]
F2_B2["B2\nram:0xd61103 … ram:0xd61103\nops=1"]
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
F2_V2["V2 SSA output\nRCX"]
F2_V3["V3 local entry\nRCX"]
class F2_V3 entryPoint;
F2_V4["V4 constant\n0x10:8\n0x10"]
class F2_V4 constantValue;
F2_V5["V5 constant\n0xd61200:8\n0xd61200"]
class F2_V5 constantValue;
F2_V6["V6 constant\n0x0:8\n0x0"]
class F2_V6 constantValue;
F2_O1["O1 INT_SUB\nB1"]
F2_O2["O2 COPY\nB1"]
F2_O3["O3 CALL\nB1"]
F2_O4["O4 RETURN\nB2"]
F2_V3 -->|input 0| F2_O1
F2_V4 -->|input 1| F2_O1
F2_O1 -->|writes u_d61200:8 / input 0| F2_O2
F2_O2 -->|writes RCX| F2_V2
F2_V5 -->|input 0| F2_O3
F2_V6 -->|input 0| F2_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xd61100 + 0 | INT_SUB | V3, V4 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xd61101 + 0 | COPY | V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xd61102 + 0 | CALL | V5 | — | true | exact under CFG |
| O4 | B2 | ram:0xd61103 + 0 | RETURN | V6 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_d61200:8 | O1 | — |  | yes |
| V2 | SSA output | RCX | O2 | — |  | yes |
| V3 | local entry | RCX | — | — |  | yes |
| V4 | constant | 0x10:8 | — | 0x10 |  | yes |
| V5 | constant | 0xd61200:8 | — | 0xd61200 |  | yes |
| V6 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_SUB input[0] | V3 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 COPY input[0] | V1 | u_d61200:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| secondary_receiver_adjusting_thunk@ram:14029056/g:3/call:14029058:0 | 0 | O3 | V5 | 0xd61200 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function complete_object_health_method

Entry: ram:0xd61200; local graph revision: 4; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
u64 fx_enemy_get_health(fx_MIEnemyImage *complete_this) {
    return read64((addr)complete_this + 0x20);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd61200 | 0 | INT_ADD | u_d61300:8 | RCX, 0x20:8 |
| ram:0xd61201 | 0 | LOAD | u_d61308:8 | 0x1:8, u_d61300:8 |
| ram:0xd61202 | 0 | COPY | RAX | u_d61308:8 |
| ram:0xd61203 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F3_ENTRY([function entry])
F3_B1["B1\nram:0xd61200 … ram:0xd61203\nops=4"]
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
F3_V3["V3 SSA output\nRAX"]
F3_V4["V4 local entry\nRCX"]
class F3_V4 entryPoint;
F3_V5["V5 constant\n0x20:8\n0x20"]
class F3_V5 constantValue;
F3_V6["V6 constant\n0x1:8\n0x1"]
class F3_V6 constantValue;
F3_V7["V7 constant\n0x0:8\n0x0"]
class F3_V7 constantValue;
F3_O1["O1 INT_ADD\nB1"]
F3_O2["O2 LOAD\nB1"]
class F3_O2 loadStoreOperation;
F3_O3["O3 COPY\nB1"]
F3_O4["O4 RETURN\nB1"]
F3_V4 -->|input 0| F3_O1
F3_V5 -->|input 1| F3_O1
F3_V6 -->|input 0| F3_O2
F3_O1 -->|writes u_d61300:8 / input 1| F3_O2
F3_O2 -->|writes u_d61308:8 / input 0| F3_O3
F3_O3 -->|writes RAX| F3_V3
F3_V7 -->|input 0| F3_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xd61200 + 0 | INT_ADD | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xd61201 + 0 | LOAD | V6, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xd61202 + 0 | COPY | V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xd61203 + 0 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_d61300:8 | O1 | — |  | yes |
| V2 | SSA output | u_d61308:8 | O2 | — |  | yes |
| V3 | SSA output | RAX | O3 | — |  | yes |
| V4 | local entry | RCX | — | — |  | yes |
| V5 | constant | 0x20:8 | — | 0x20 |  | yes |
| V6 | constant | 0x1:8 | — | 0x1 |  | yes |
| V7 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V4 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_d61300:8 |
| RCX (register offset 0x8, 8 bytes) | O3 COPY input[0] | V2 | u_d61308:8 |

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

### Traversal 1: complete_object_secondary_dispatch / V1 SSA output / u_d60100:8

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **4**; nodes: **4**; edges: **3**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("complete_object_secondary_dispatch / V1 SSA output<br/>u_d60100:8<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V12(["complete_object_secondary_dispatch / V12 constant<br/>0x850000:8<br/>0x850000"])
class F0_V12 constantValue;
F0_V14(["complete_object_secondary_dispatch / V14 constant<br/>0x10:8<br/>0x10"])
class F0_V14 constantValue;
F0_O2["complete_object_secondary_dispatch / O2 INT_ADD<br/>ram:0xd60001<br/>writes u_d60100:8<br/>inputs 0x850000:8, 0x10:8"]
F0_O2 -->|value / def-use / must| F0_V12
F0_O2 -->|value / def-use / must| F0_V14
F0_V1 -->|value / def-use / must| F0_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward traversal

Completeness: **partial**; reason: `residual_call_target`; traversed states: **32**; nodes: **23**; edges: **23**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F3_V1(["complete_object_health_method / V1 SSA output<br/>u_d61300:8<br/>def O1"])
F3_V2(["complete_object_health_method / V2 SSA output<br/>u_d61308:8<br/>def O2"])
F3_V3(["complete_object_health_method / V3 SSA output<br/>RAX<br/>def O3"])
F3_V4(["complete_object_health_method / V4 local entry<br/>RCX"])
class F3_V4 entryPoint;
F3_O1["complete_object_health_method / O1 INT_ADD<br/>ram:0xd61200<br/>writes u_d61300:8<br/>inputs RCX, 0x20:8"]
F3_O2["complete_object_health_method / O2 LOAD<br/>ram:0xd61201<br/>writes u_d61308:8<br/>inputs 0x1:8, u_d61300:8"]
class F3_O2 loadStoreOperation;
F3_O3["complete_object_health_method / O3 COPY<br/>ram:0xd61202<br/>writes RAX<br/>inputs u_d61308:8"]
F0_V1(("complete_object_secondary_dispatch / V1 SSA output<br/>u_d60100:8<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V7(["complete_object_secondary_dispatch / V7 SSA output<br/>u_d60120:8<br/>def O11"])
F0_V8(["complete_object_secondary_dispatch / V8 SSA output<br/>u_d60128:8<br/>def O12"])
F0_V9(["complete_object_secondary_dispatch / V9 SSA output<br/>u_d60130:8<br/>def O13"])
F0_V10(["complete_object_secondary_dispatch / V10 SSA output<br/>RCX<br/>def O14"])
F0_O3["complete_object_secondary_dispatch / O3 STORE<br/>ram:0xd60002<br/>inputs 0x1:8, u_d60100:8, 0x851100:8"]
class F0_O3 loadStoreOperation;
F0_O11["complete_object_secondary_dispatch / O11 LOAD<br/>ram:0xd6000a<br/>writes u_d60120:8<br/>inputs 0x1:8, u_d60100:8"]
class F0_O11 loadStoreOperation;
F0_O12["complete_object_secondary_dispatch / O12 INT_ADD<br/>ram:0xd6000b<br/>writes u_d60128:8<br/>inputs u_d60120:8, 0x0:8"]
F0_O13["complete_object_secondary_dispatch / O13 LOAD<br/>ram:0xd6000c<br/>writes u_d60130:8<br/>inputs 0x1:8, u_d60128:8"]
class F0_O13 loadStoreOperation;
F0_O14["complete_object_secondary_dispatch / O14 COPY<br/>ram:0xd6000d<br/>writes RCX<br/>inputs u_d60100:8"]
F0_O15["complete_object_secondary_dispatch / O15 CALLIND<br/>ram:0xd6000e<br/>inputs u_d60130:8"]
F2_V1(["secondary_receiver_adjusting_thunk / V1 SSA output<br/>u_d61200:8<br/>def O1"])
F2_V2(["secondary_receiver_adjusting_thunk / V2 SSA output<br/>RCX<br/>def O2"])
F2_V3(["secondary_receiver_adjusting_thunk / V3 local entry<br/>RCX"])
class F2_V3 entryPoint;
F2_O1["secondary_receiver_adjusting_thunk / O1 INT_SUB<br/>ram:0xd61100<br/>writes u_d61200:8<br/>inputs RCX, 0x10:8"]
F2_O2["secondary_receiver_adjusting_thunk / O2 COPY<br/>ram:0xd61101<br/>writes RCX<br/>inputs u_d61200:8"]
F3_V1 -->|address / must / call chain complete_object_secondary_dispatch@ram:14024704/g:1/call:14024718:0 -&gt; secondary_receiver_adjusting_thunk@ram:14029056/g:3/call:14029058:0| F3_O2
F3_V2 -->|value / def-use / must / call chain complete_object_secondary_dispatch@ram:14024704/g:1/call:14024718:0 -&gt; secondary_receiver_adjusting_thunk@ram:14029056/g:3/call:14029058:0| F3_O3
F3_V4 -->|value / def-use / must / call chain complete_object_secondary_dispatch@ram:14024704/g:1/call:14024718:0 -&gt; secondary_receiver_adjusting_thunk@ram:14029056/g:3/call:14029058:0| F3_O1
F3_O1 -->|value / def-use / must / call chain complete_object_secondary_dispatch@ram:14024704/g:1/call:14024718:0 -&gt; secondary_receiver_adjusting_thunk@ram:14029056/g:3/call:14029058:0| F3_V1
F3_O2 -->|value / def-use / must / call chain complete_object_secondary_dispatch@ram:14024704/g:1/call:14024718:0 -&gt; secondary_receiver_adjusting_thunk@ram:14029056/g:3/call:14029058:0| F3_V2
F3_O3 -->|value / def-use / must / call chain complete_object_secondary_dispatch@ram:14024704/g:1/call:14024718:0 -&gt; secondary_receiver_adjusting_thunk@ram:14029056/g:3/call:14029058:0| F3_V3
F0_V1 -->|address / must| F0_O3
F0_V1 -->|address / must| F0_O11
F0_V1 -->|value / def-use / must| F0_O14
F0_V7 -->|value / def-use / must| F0_O12
F0_V8 -->|address / must| F0_O13
F0_V9 -->|value / def-use / must| F0_O15
F0_V10 -.->|call input / may / call chain complete_object_secondary_dispatch@ram:14024704/g:1/call:14024718:0| F2_V3
F0_O11 -->|value / def-use / must| F0_V7
F0_O12 -->|value / def-use / must| F0_V8
F0_O13 -->|value / def-use / must| F0_V9
F0_O14 -->|value / def-use / must| F0_V10
F0_O15 -.->|call input / may / call chain complete_object_secondary_dispatch@ram:14024704/g:1/call:14024718:0| F2_V3
F2_V1 -->|value / def-use / must / call chain complete_object_secondary_dispatch@ram:14024704/g:1/call:14024718:0| F2_O2
F2_V2 -.->|call input / may / call chain complete_object_secondary_dispatch@ram:14024704/g:1/call:14024718:0 -&gt; secondary_receiver_adjusting_thunk@ram:14029056/g:3/call:14029058:0| F3_V4
F2_V3 -->|value / def-use / must / call chain complete_object_secondary_dispatch@ram:14024704/g:1/call:14024718:0| F2_O1
F2_O1 -->|value / def-use / must / call chain complete_object_secondary_dispatch@ram:14024704/g:1/call:14024718:0| F2_V1
F2_O2 -->|value / def-use / must / call chain complete_object_secondary_dispatch@ram:14024704/g:1/call:14024718:0| F2_V2
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V1_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: residual_call_target<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V1_FORWARD_FRONTIER_0 traversalFrontier;
```

### Traversal 2: secondary_receiver_adjusting_thunk / V1 SSA output / u_d61200:8

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **5**; nodes: **4**; edges: **3**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V1(("secondary_receiver_adjusting_thunk / V1 SSA output<br/>u_d61200:8<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F2_V1 traversalOrigin;
F2_V3(["secondary_receiver_adjusting_thunk / V3 local entry<br/>RCX"])
class F2_V3 entryPoint;
F2_V4(["secondary_receiver_adjusting_thunk / V4 constant<br/>0x10:8<br/>0x10"])
class F2_V4 constantValue;
F2_O1["secondary_receiver_adjusting_thunk / O1 INT_SUB<br/>ram:0xd61100<br/>writes u_d61200:8<br/>inputs RCX, 0x10:8"]
F2_O1 -->|value / def-use / must| F2_V3
F2_O1 -->|value / def-use / must| F2_V4
F2_V1 -->|value / def-use / must| F2_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F2_V1_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F2_V1_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **16**; nodes: **10**; edges: **9**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F3_V1(["complete_object_health_method / V1 SSA output<br/>u_d61300:8<br/>def O1"])
F3_V2(["complete_object_health_method / V2 SSA output<br/>u_d61308:8<br/>def O2"])
F3_V3(["complete_object_health_method / V3 SSA output<br/>RAX<br/>def O3"])
F3_V4(["complete_object_health_method / V4 local entry<br/>RCX"])
class F3_V4 entryPoint;
F3_O1["complete_object_health_method / O1 INT_ADD<br/>ram:0xd61200<br/>writes u_d61300:8<br/>inputs RCX, 0x20:8"]
F3_O2["complete_object_health_method / O2 LOAD<br/>ram:0xd61201<br/>writes u_d61308:8<br/>inputs 0x1:8, u_d61300:8"]
class F3_O2 loadStoreOperation;
F3_O3["complete_object_health_method / O3 COPY<br/>ram:0xd61202<br/>writes RAX<br/>inputs u_d61308:8"]
F2_V1(("secondary_receiver_adjusting_thunk / V1 SSA output<br/>u_d61200:8<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F2_V1 traversalOrigin;
F2_V2(["secondary_receiver_adjusting_thunk / V2 SSA output<br/>RCX<br/>def O2"])
F2_O2["secondary_receiver_adjusting_thunk / O2 COPY<br/>ram:0xd61101<br/>writes RCX<br/>inputs u_d61200:8"]
F3_V1 -->|address / must / call chain secondary_receiver_adjusting_thunk@ram:14029056/g:3/call:14029058:0| F3_O2
F3_V2 -->|value / def-use / must / call chain secondary_receiver_adjusting_thunk@ram:14029056/g:3/call:14029058:0| F3_O3
F3_V4 -->|value / def-use / must / call chain secondary_receiver_adjusting_thunk@ram:14029056/g:3/call:14029058:0| F3_O1
F3_O1 -->|value / def-use / must / call chain secondary_receiver_adjusting_thunk@ram:14029056/g:3/call:14029058:0| F3_V1
F3_O2 -->|value / def-use / must / call chain secondary_receiver_adjusting_thunk@ram:14029056/g:3/call:14029058:0| F3_V2
F3_O3 -->|value / def-use / must / call chain secondary_receiver_adjusting_thunk@ram:14029056/g:3/call:14029058:0| F3_V3
F2_V1 -->|value / def-use / must| F2_O2
F2_V2 -.->|call input / may / call chain secondary_receiver_adjusting_thunk@ram:14029056/g:3/call:14029058:0| F3_V4
F2_O2 -->|value / def-use / must| F2_V2
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 3: complete_object_health_method / V2 SSA output / u_d61308:8

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **15**; nodes: **13**; edges: **12**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F3_V1(["complete_object_health_method / V1 SSA output<br/>u_d61300:8<br/>def O1"])
F3_V2(("complete_object_health_method / V2 SSA output<br/>u_d61308:8<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F3_V2 traversalOrigin;
F3_V4(["complete_object_health_method / V4 local entry<br/>RCX"])
class F3_V4 entryPoint;
F3_V5(["complete_object_health_method / V5 constant<br/>0x20:8<br/>0x20"])
class F3_V5 constantValue;
F3_V6(["complete_object_health_method / V6 constant<br/>0x1:8<br/>0x1"])
class F3_V6 constantValue;
F3_O1["complete_object_health_method / O1 INT_ADD<br/>ram:0xd61200<br/>writes u_d61300:8<br/>inputs RCX, 0x20:8"]
F3_O2["complete_object_health_method / O2 LOAD<br/>ram:0xd61201<br/>writes u_d61308:8<br/>inputs 0x1:8, u_d61300:8"]
class F3_O2 loadStoreOperation;
F2_V1(["secondary_receiver_adjusting_thunk / V1 SSA output<br/>u_d61200:8<br/>def O1"])
F2_V2(["secondary_receiver_adjusting_thunk / V2 SSA output<br/>RCX<br/>def O2"])
F2_V3(["secondary_receiver_adjusting_thunk / V3 local entry<br/>RCX"])
class F2_V3 entryPoint;
F2_V4(["secondary_receiver_adjusting_thunk / V4 constant<br/>0x10:8<br/>0x10"])
class F2_V4 constantValue;
F2_O1["secondary_receiver_adjusting_thunk / O1 INT_SUB<br/>ram:0xd61100<br/>writes u_d61200:8<br/>inputs RCX, 0x10:8"]
F2_O2["secondary_receiver_adjusting_thunk / O2 COPY<br/>ram:0xd61101<br/>writes RCX<br/>inputs u_d61200:8"]
F3_O2 -->|address / must| F3_V1
F3_O1 -->|value / def-use / must| F3_V4
F3_O1 -->|value / def-use / must| F3_V5
F3_O2 -->|value / def-use / must| F3_V6
F3_V1 -->|value / def-use / must| F3_O1
F3_V2 -->|value / def-use / must| F3_O2
F2_O2 -->|value / def-use / must| F2_V1
F3_V4 -.->|call input / may| F2_V2
F2_O1 -->|value / def-use / must| F2_V3
F2_O1 -->|value / def-use / must| F2_V4
F2_V1 -->|value / def-use / must| F2_O1
F2_V2 -->|value / def-use / must| F2_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F3_V2_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F3_V2_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **8**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F3_V2(("complete_object_health_method / V2 SSA output<br/>u_d61308:8<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F3_V2 traversalOrigin;
F3_V3(["complete_object_health_method / V3 SSA output<br/>RAX<br/>def O3"])
F3_O3["complete_object_health_method / O3 COPY<br/>ram:0xd61202<br/>writes RAX<br/>inputs u_d61308:8"]
F3_V2 -->|value / def-use / must| F3_O3
F3_O3 -->|value / def-use / must| F3_V3
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Transparent bit-range value flow

The service keeps every P-code operation in the canonical graph, then returns these compact routes with operation witnesses, guards, and dependency roles. Bit ranges are half-open and numbered from bit zero at the least significant end, so `[3,10)` selects bits 3 through 9. Edge labels keep canonical source-to-destination ranges even when backward arrows run toward the source. Constant fill edges state whether the selected destination bits are zero or one. When an operation splits the selected interval, each connected origin subrange is highlighted separately. `computed dependency` means the bits can influence a result; it never means that the source and destination bits are equal.

#### Value-flow selection 1: secondary_receiver_adjusting_thunk / V1 / u_d61200:8 / selected bits [0,64)

#### Backward value-flow traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; visited states: **3**; transitions: **3**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_B_N0(["secondary_receiver_adjusting_thunk / V1 SSA output<br/>u_d61200:8<br/>def O1<br/>selected bits [0,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF0_B_N1(["secondary_receiver_adjusting_thunk / V3 local entry<br/>RCX<br/>selected bits [0,64&#41;"])
VF0_B_N2(["secondary_receiver_adjusting_thunk / V4 constant<br/>0x10:8<br/>0x10<br/>selected bits [0,64&#41;"])
VF0_B_FRONTIER2(["External or unresolved source frontier"])
VF0_B_STOP0(["Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: secondary_receiver_adjusting_thunk / V3 local entry<br/>RCX<br/>selected bits: [0,64&#41;<br/>certainty: unknown"])
VF0_B_N0 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / INT_SUB / role payload / INT_SUB output may depend on all lower input bits / conservative support / witnessed by secondary_receiver_adjusting_thunk / O1 INT_SUB<br/>ram:0xd61100<br/>writes u_d61200:8<br/>inputs RCX, 0x10:8| VF0_B_N1
VF0_B_N0 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / INT_SUB / role payload / INT_SUB output may depend on all lower input bits / conservative support / witnessed by secondary_receiver_adjusting_thunk / O1 INT_SUB<br/>ram:0xd61100<br/>writes u_d61200:8<br/>inputs RCX, 0x10:8| VF0_B_N2
VF0_B_N1 -.->|unresolved dependency / source bits none to destination bits &#91;0,64&#41; / role payload / Function-entry value has no matched caller binding in the installed graph set / mapping unresolved / unknown| VF0_B_FRONTIER2
VF0_B_N1 -.->|incomplete frontier / no_caller_for_implicit_entry / unknown| VF0_B_STOP0
class VF0_B_N0 valueFlowOrigin;
class VF0_B_N1 entryPoint;
class VF0_B_N2 constantValue;
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF0_B_FRONTIER2 flowFrontier;
class VF0_B_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **4**; transitions: **3**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_F_N3(["secondary_receiver_adjusting_thunk / V1 SSA output<br/>u_d61200:8<br/>def O1<br/>selected bits [0,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF0_F_N2(["secondary_receiver_adjusting_thunk / V2 SSA output<br/>RCX<br/>def O2<br/>selected bits [0,64&#41;"])
VF0_F_N0(["complete_object_health_method / V1 SSA output<br/>u_d61300:8<br/>def O1<br/>selected bits [0,64&#41;"])
VF0_F_N1(["complete_object_health_method / V4 local entry<br/>RCX<br/>selected bits [0,64&#41;"])
VF0_F_N1 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / may / calls secondary_receiver_adjusting_thunk@ram:14029056/g:3/call:14029058:0 / witnessed by complete_object_health_method / O1 INT_ADD<br/>ram:0xd61200<br/>writes u_d61300:8<br/>inputs RCX, 0x20:8| VF0_F_N0
VF0_F_N3 -->|exact identity / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / COPY / role payload / COPY / witnessed by secondary_receiver_adjusting_thunk / O2 COPY<br/>ram:0xd61101<br/>writes RCX<br/>inputs u_d61200:8| VF0_F_N2
VF0_F_N2 -.->|exact identity / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / role payload / Resolved interprocedural path carries selected value bits unchanged / may / calls secondary_receiver_adjusting_thunk@ram:14029056/g:3/call:14029058:0 / witnessed by secondary_receiver_adjusting_thunk / O3 CALL<br/>ram:0xd61102<br/>inputs 0xd61200:8| VF0_F_N1
class VF0_F_N1 entryPoint;
class VF0_F_N3 valueFlowOrigin;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

