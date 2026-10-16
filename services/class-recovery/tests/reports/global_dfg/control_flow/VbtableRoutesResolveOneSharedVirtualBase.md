# Global DFG Integration Report: VbtableRoutesResolveOneSharedVirtualBase

A virtual-inheritance diamond has two distinct base views whose vbptr/vbtable routes resolve to one shared virtual-base address. A virtual call then follows that resolved object's vptr and read-only table slot to a method that reads the shared field; source sketches are explanatory oracles only.

## Call graph

Each function appears once. Solid edges identify direct targets or externally listed candidates; dotted edges retain residual unknown alternatives. Targets outside this report are shown as address nodes.

```mermaid
flowchart TD
CALL_F0(["vbtable_diamond_shared_virtual_base<br/>ram:0xd30000"])
CALL_F1(["virtual_base_shared_value<br/>ram:0xd31000"])
CALL_F0 -->|O26 at ram:0xd30000 / listed candidate| CALL_F1
CALL_UNKNOWN_F0_C0{{"Residual target/effect unknown"}}
CALL_F0 -.->|O26 at ram:0xd30000 / residual unknown| CALL_UNKNOWN_F0_C0
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_UNKNOWN_F0_C0 unresolvedTarget;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v12-e181cef4cd97a97c27a1df1465b619b00cc1259f9a8f300ae72cfc021998347f` (epoch 1) pinned to Global DFG target revision 3. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| vbtable_diamond_shared_virtual_base | none | no | none |
| virtual_base_shared_value | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| vbtable_diamond_shared_virtual_base | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| virtual_base_shared_value | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| vbtable_diamond_shared_virtual_base | ram:0xd30000 | 1 | 27 | 31 | 1 | 10 | yes |
| virtual_base_shared_value | ram:0xd31000 | 1 | 4 | 7 | 0 | 1 | yes |

## Query observations

- The canonical Low P-code includes two LOADs per route before the field access: one for the vbptr-backed table pointer and one for the signed vbtable entry.
- The image report shows both absolute vbptr relocations and exact little-endian bytes at vbtable offsets +0x04 and +0x104; the latter encodes -0x18.

### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| vbtable_diamond_shared_virtual_base@ram:13828096/g:1/call:13828096:25 | virtual_base_shared_value | `RCX` | No direct callee LOAD supplied | vbtable_diamond_shared_virtual_base SSA output V24 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |

## Function vbtable_diamond_shared_virtual_base

Entry: ram:0xd30000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct fx_VirtualBase { virtual unsigned int get_shared_value(void); unsigned int shared_value; };
struct fx_Left : virtual fx_VirtualBase { unsigned long long left_value; };
struct fx_Right : virtual fx_VirtualBase { unsigned long long right_value; };
struct fx_Diamond : fx_Left, fx_Right { unsigned int tail; };
void inspect_diamond(void) {
    fx_Diamond *complete = (fx_Diamond *)0x820000;
    // The left and right signed vbtable routes converge on one virtual base at complete+0x40.
    fx_VirtualBase *from_left = (fx_VirtualBase *)((char *)complete + 0x08 + 0x38);
    fx_VirtualBase *from_right = (fx_VirtualBase *)((char *)complete + 0x50 + 0x08 - 0x18);
    unsigned int read_value = from_left->get_shared_value();
    from_right->shared_value = 0x777;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd30000 | 0 | COPY | u_d30100:8 | 0x820000:8 |
| ram:0xd30000 | 1 | LOAD | u_d30108:4 | 0x1:8, u_d30100:8 |
| ram:0xd30000 | 2 | INT_ADD | u_d30110:8 | u_d30100:8, 0x8:8 |
| ram:0xd30000 | 3 | LOAD | u_d30118:8 | 0x1:8, u_d30110:8 |
| ram:0xd30000 | 4 | INT_ADD | u_d30120:8 | u_d30118:8, 0x4:8 |
| ram:0xd30000 | 5 | LOAD | u_d30128:4 | 0x1:8, u_d30120:8 |
| ram:0xd30000 | 6 | INT_SEXT | u_d30130:8 | u_d30128:4 |
| ram:0xd30000 | 7 | INT_ADD | u_d30138:8 | u_d30110:8, u_d30130:8 |
| ram:0xd30000 | 8 | INT_ADD | u_d30140:8 | u_d30138:8, 0x8:8 |
| ram:0xd30000 | 9 | LOAD | u_d30148:4 | 0x1:8, u_d30140:8 |
| ram:0xd30000 | 10 | INT_ADD | u_d30150:8 | u_d30100:8, 0x50:8 |
| ram:0xd30000 | 11 | LOAD | u_d30158:4 | 0x1:8, u_d30150:8 |
| ram:0xd30000 | 12 | INT_ADD | u_d30160:8 | u_d30150:8, 0x8:8 |
| ram:0xd30000 | 13 | LOAD | u_d30168:8 | 0x1:8, u_d30160:8 |
| ram:0xd30000 | 14 | INT_ADD | u_d30170:8 | u_d30168:8, 0x4:8 |
| ram:0xd30000 | 15 | LOAD | u_d30178:4 | 0x1:8, u_d30170:8 |
| ram:0xd30000 | 16 | INT_SEXT | u_d30180:8 | u_d30178:4 |
| ram:0xd30000 | 17 | INT_ADD | u_d30188:8 | u_d30160:8, u_d30180:8 |
| ram:0xd30000 | 18 | INT_ADD | u_d30190:8 | u_d30188:8, 0x8:8 |
| ram:0xd30000 | 19 | STORE | — | 0x1:8, u_d30190:8, 0x777:4 |
| ram:0xd30000 | 20 | INT_ADD | u_d301a0:8 | u_d30138:8, 0x0:8 |
| ram:0xd30000 | 21 | LOAD | u_d30198:8 | 0x1:8, u_d301a0:8 |
| ram:0xd30000 | 22 | INT_ADD | u_d301a0:8 | u_d30198:8, 0x0:8 |
| ram:0xd30000 | 23 | LOAD | u_d301a8:8 | 0x1:8, u_d301a0:8 |
| ram:0xd30000 | 24 | COPY | RCX | u_d30138:8 |
| ram:0xd30000 | 25 | CALLIND | — | u_d301a8:8 |
| ram:0xd30000 | 26 | RETURN | — | 0x0:8 |

### Installed machine-image inputs

These exact bytes and relocation formulas were installed in the shared Global DFG image snapshot. They are machine evidence consumed by bounded LOAD evaluation; the source sketch does not supply their values.

| Start | Size | Bytes | Permissions | Byte order |
|---|---:|---|---|---|
| `ram:0x820000` | 144 | `000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000` | read-only, non-executable | little-endian |
| `ram:0x860000` | 264 | `0000000038000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000e8ffffff` | read-only, non-executable | little-endian |
| `ram:0x860200` | 8 | `0000000000000000` | read-only, non-executable | little-endian |

| Relocation place | Width | Formula | Target | Addend |
|---|---:|---|---|---:|
| `ram:0x820008` | 8 bytes | absolute | `ram:0x860000` | 0 |
| `ram:0x820058` | 8 bytes | absolute | `ram:0x860100` | 0 |
| `ram:0x820040` | 8 bytes | absolute | `ram:0x860200` | 0 |
| `ram:0x860200` | 8 bytes | absolute | `ram:0xd31000` | 0 |


### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xd30000 … ram:0xd30000\nops=27"]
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
F0_V2["V2 SSA output\nu_d30108:4"]
F0_V10["V10 SSA output\nu_d30148:4"]
F0_V12["V12 SSA output\nu_d30158:4"]
F0_V24["V24 SSA output\nRCX"]
F0_V25["V25 constant\n0x820000:8\n0x820000"]
class F0_V25 constantValue;
F0_V26["V26 constant\n0x1:8\n0x1"]
class F0_V26 constantValue;
F0_V27["V27 constant\n0x8:8\n0x8"]
class F0_V27 constantValue;
F0_V28["V28 constant\n0x4:8\n0x4"]
class F0_V28 constantValue;
F0_V29["V29 constant\n0x50:8\n0x50"]
class F0_V29 constantValue;
F0_V30["V30 constant\n0x777:4\n0x777"]
class F0_V30 constantValue;
F0_V31["V31 constant\n0x0:8\n0x0"]
class F0_V31 constantValue;
F0_O1["O1 COPY\nB1"]
F0_O2["O2 LOAD\nB1"]
class F0_O2 loadStoreOperation;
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
F0_O17["O17 INT_SEXT\nB1"]
F0_O18["O18 INT_ADD\nB1"]
F0_O19["O19 INT_ADD\nB1"]
F0_O20["O20 STORE\nB1"]
class F0_O20 loadStoreOperation;
F0_O21["O21 INT_ADD\nB1"]
F0_O22["O22 LOAD\nB1"]
class F0_O22 loadStoreOperation;
F0_O23["O23 INT_ADD\nB1"]
F0_O24["O24 LOAD\nB1"]
class F0_O24 loadStoreOperation;
F0_O25["O25 COPY\nB1"]
F0_O26["O26 CALLIND\nB1"]
F0_O27["O27 RETURN\nB1"]
F0_V25 -->|input 0| F0_O1
F0_V26 -->|input 0| F0_O2
F0_O1 -->|writes u_d30100:8 / input 1| F0_O2
F0_O2 -->|writes u_d30108:4| F0_V2
F0_O1 -->|writes u_d30100:8 / input 0| F0_O3
F0_V27 -->|input 1| F0_O3
F0_V26 -->|input 0| F0_O4
F0_O3 -->|writes u_d30110:8 / input 1| F0_O4
F0_O4 -->|writes u_d30118:8 / input 0| F0_O5
F0_V28 -->|input 1| F0_O5
F0_V26 -->|input 0| F0_O6
F0_O5 -->|writes u_d30120:8 / input 1| F0_O6
F0_O6 -->|writes u_d30128:4 / input 0| F0_O7
F0_O3 -->|writes u_d30110:8 / input 0| F0_O8
F0_O7 -->|writes u_d30130:8 / input 1| F0_O8
F0_O8 -->|writes u_d30138:8 / input 0| F0_O9
F0_V27 -->|input 1| F0_O9
F0_V26 -->|input 0| F0_O10
F0_O9 -->|writes u_d30140:8 / input 1| F0_O10
F0_O10 -->|writes u_d30148:4| F0_V10
F0_O1 -->|writes u_d30100:8 / input 0| F0_O11
F0_V29 -->|input 1| F0_O11
F0_V26 -->|input 0| F0_O12
F0_O11 -->|writes u_d30150:8 / input 1| F0_O12
F0_O12 -->|writes u_d30158:4| F0_V12
F0_O11 -->|writes u_d30150:8 / input 0| F0_O13
F0_V27 -->|input 1| F0_O13
F0_V26 -->|input 0| F0_O14
F0_O13 -->|writes u_d30160:8 / input 1| F0_O14
F0_O14 -->|writes u_d30168:8 / input 0| F0_O15
F0_V28 -->|input 1| F0_O15
F0_V26 -->|input 0| F0_O16
F0_O15 -->|writes u_d30170:8 / input 1| F0_O16
F0_O16 -->|writes u_d30178:4 / input 0| F0_O17
F0_O13 -->|writes u_d30160:8 / input 0| F0_O18
F0_O17 -->|writes u_d30180:8 / input 1| F0_O18
F0_O18 -->|writes u_d30188:8 / input 0| F0_O19
F0_V27 -->|input 1| F0_O19
F0_V26 -->|input 0| F0_O20
F0_O19 -->|writes u_d30190:8 / input 1| F0_O20
F0_V30 -->|input 2| F0_O20
F0_O8 -->|writes u_d30138:8 / input 0| F0_O21
F0_V31 -->|input 1| F0_O21
F0_V26 -->|input 0| F0_O22
F0_O21 -->|writes u_d301a0:8 / input 1| F0_O22
F0_O22 -->|writes u_d30198:8 / input 0| F0_O23
F0_V31 -->|input 1| F0_O23
F0_V26 -->|input 0| F0_O24
F0_O23 -->|writes u_d301a0:8 / input 1| F0_O24
F0_O8 -->|writes u_d30138:8 / input 0| F0_O25
F0_O25 -->|writes RCX| F0_V24
F0_O24 -->|writes u_d301a8:8 / input 0| F0_O26
F0_V31 -->|input 0| F0_O27
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xd30000 + 0 | COPY | V25 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xd30000 + 1 | LOAD | V26, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xd30000 + 2 | INT_ADD | V1, V27 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xd30000 + 3 | LOAD | V26, V3 | V4 | true | exact under CFG |
| O5 | B1 | ram:0xd30000 + 4 | INT_ADD | V4, V28 | V5 | true | exact under CFG |
| O6 | B1 | ram:0xd30000 + 5 | LOAD | V26, V5 | V6 | true | exact under CFG |
| O7 | B1 | ram:0xd30000 + 6 | INT_SEXT | V6 | V7 | true | exact under CFG |
| O8 | B1 | ram:0xd30000 + 7 | INT_ADD | V3, V7 | V8 | true | exact under CFG |
| O9 | B1 | ram:0xd30000 + 8 | INT_ADD | V8, V27 | V9 | true | exact under CFG |
| O10 | B1 | ram:0xd30000 + 9 | LOAD | V26, V9 | V10 | true | exact under CFG |
| O11 | B1 | ram:0xd30000 + 10 | INT_ADD | V1, V29 | V11 | true | exact under CFG |
| O12 | B1 | ram:0xd30000 + 11 | LOAD | V26, V11 | V12 | true | exact under CFG |
| O13 | B1 | ram:0xd30000 + 12 | INT_ADD | V11, V27 | V13 | true | exact under CFG |
| O14 | B1 | ram:0xd30000 + 13 | LOAD | V26, V13 | V14 | true | exact under CFG |
| O15 | B1 | ram:0xd30000 + 14 | INT_ADD | V14, V28 | V15 | true | exact under CFG |
| O16 | B1 | ram:0xd30000 + 15 | LOAD | V26, V15 | V16 | true | exact under CFG |
| O17 | B1 | ram:0xd30000 + 16 | INT_SEXT | V16 | V17 | true | exact under CFG |
| O18 | B1 | ram:0xd30000 + 17 | INT_ADD | V13, V17 | V18 | true | exact under CFG |
| O19 | B1 | ram:0xd30000 + 18 | INT_ADD | V18, V27 | V19 | true | exact under CFG |
| O20 | B1 | ram:0xd30000 + 19 | STORE | V26, V19, V30 | — | true | exact under CFG |
| O21 | B1 | ram:0xd30000 + 20 | INT_ADD | V8, V31 | V20 | true | exact under CFG |
| O22 | B1 | ram:0xd30000 + 21 | LOAD | V26, V20 | V21 | true | exact under CFG |
| O23 | B1 | ram:0xd30000 + 22 | INT_ADD | V21, V31 | V22 | true | exact under CFG |
| O24 | B1 | ram:0xd30000 + 23 | LOAD | V26, V22 | V23 | true | exact under CFG |
| O25 | B1 | ram:0xd30000 + 24 | COPY | V8 | V24 | true | exact under CFG |
| O26 | B1 | ram:0xd30000 + 25 | CALLIND | V23 | — | true | exact under CFG |
| O27 | B1 | ram:0xd30000 + 26 | RETURN | V31 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_d30100:8 | O1 | — |  | yes |
| V2 | SSA output | u_d30108:4 | O2 | — |  | yes |
| V3 | SSA output | u_d30110:8 | O3 | — |  | yes |
| V4 | SSA output | u_d30118:8 | O4 | — |  | yes |
| V5 | SSA output | u_d30120:8 | O5 | — |  | yes |
| V6 | SSA output | u_d30128:4 | O6 | — |  | yes |
| V7 | SSA output | u_d30130:8 | O7 | — |  | yes |
| V8 | SSA output | u_d30138:8 | O8 | — |  | yes |
| V9 | SSA output | u_d30140:8 | O9 | — |  | yes |
| V10 | SSA output | u_d30148:4 | O10 | — |  | yes |
| V11 | SSA output | u_d30150:8 | O11 | — |  | yes |
| V12 | SSA output | u_d30158:4 | O12 | — |  | yes |
| V13 | SSA output | u_d30160:8 | O13 | — |  | yes |
| V14 | SSA output | u_d30168:8 | O14 | — |  | yes |
| V15 | SSA output | u_d30170:8 | O15 | — |  | yes |
| V16 | SSA output | u_d30178:4 | O16 | — |  | yes |
| V17 | SSA output | u_d30180:8 | O17 | — |  | yes |
| V18 | SSA output | u_d30188:8 | O18 | — |  | yes |
| V19 | SSA output | u_d30190:8 | O19 | — |  | yes |
| V20 | SSA output | u_d301a0:8 | O21 | — |  | yes |
| V21 | SSA output | u_d30198:8 | O22 | — |  | yes |
| V22 | SSA output | u_d301a0:8 | O23 | — |  | yes |
| V23 | SSA output | u_d301a8:8 | O24 | — |  | yes |
| V24 | SSA output | RCX | O25 | — |  | yes |
| V25 | constant | 0x820000:8 | — | 0x820000 |  | yes |
| V26 | constant | 0x1:8 | — | 0x1 |  | yes |
| V27 | constant | 0x8:8 | — | 0x8 |  | yes |
| V28 | constant | 0x4:8 | — | 0x4 |  | yes |
| V29 | constant | 0x50:8 | — | 0x50 |  | yes |
| V30 | constant | 0x777:4 | — | 0x777 |  | yes |
| V31 | constant | 0x0:8 | — | 0x0 |  | yes |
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
| vbtable_diamond_shared_virtual_base@ram:13828096/g:1/call:13828096:25 | 1 | O26 | V23 | unresolved | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |
| M2 | O4 | LOAD | V3 | V4 | 8 | M1 | no |
| M3 | O6 | LOAD | V5 | V6 | 4 | M2 | no |
| M4 | O10 | LOAD | V9 | V10 | 4 | M3 | no |
| M5 | O12 | LOAD | V11 | V12 | 4 | M4 | no |
| M6 | O14 | LOAD | V13 | V14 | 8 | M5 | no |
| M7 | O16 | LOAD | V15 | V16 | 4 | M6 | no |
| M8 | O20 | STORE | V19 | V30 | 4 | M7 | no |
| M9 | O22 | LOAD | V20 | V21 | 8 | M8 | no |
| M10 | O24 | LOAD | V22 | V23 | 8 | M9 | no |

## Function virtual_base_shared_value

Entry: ram:0xd31000; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
unsigned int fx_VirtualBase::get_shared_value(void) {
    return ((fx_VirtualBase *)this)->shared_value;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd31000 | 0 | INT_ADD | u_d31100:8 | RCX, 0x8:8 |
| ram:0xd31000 | 1 | LOAD | u_d31108:4 | 0x1:8, u_d31100:8 |
| ram:0xd31000 | 2 | COPY | register:0x0:4 | u_d31108:4 |
| ram:0xd31000 | 3 | RETURN | — | 0x0:8 |

### Installed machine-image inputs

These exact bytes and relocation formulas were installed in the shared Global DFG image snapshot. They are machine evidence consumed by bounded LOAD evaluation; the source sketch does not supply their values.

| Start | Size | Bytes | Permissions | Byte order |
|---|---:|---|---|---|
| `ram:0x820000` | 144 | `000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000` | read-only, non-executable | little-endian |
| `ram:0x860000` | 264 | `0000000038000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000e8ffffff` | read-only, non-executable | little-endian |
| `ram:0x860200` | 8 | `0000000000000000` | read-only, non-executable | little-endian |

| Relocation place | Width | Formula | Target | Addend |
|---|---:|---|---|---:|
| `ram:0x820008` | 8 bytes | absolute | `ram:0x860000` | 0 |
| `ram:0x820058` | 8 bytes | absolute | `ram:0x860100` | 0 |
| `ram:0x820040` | 8 bytes | absolute | `ram:0x860200` | 0 |
| `ram:0x860200` | 8 bytes | absolute | `ram:0xd31000` | 0 |


### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0xd31000 … ram:0xd31000\nops=4"]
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
F1_V3["V3 SSA output\nregister:0x0:4"]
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
F1_O1 -->|writes u_d31100:8 / input 1| F1_O2
F1_O2 -->|writes u_d31108:4 / input 0| F1_O3
F1_O3 -->|writes register:0x0:4| F1_V3
F1_V7 -->|input 0| F1_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xd31000 + 0 | INT_ADD | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xd31000 + 1 | LOAD | V6, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xd31000 + 2 | COPY | V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xd31000 + 3 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_d31100:8 | O1 | — |  | yes |
| V2 | SSA output | u_d31108:4 | O2 | — |  | yes |
| V3 | SSA output | register:0x0:4 | O3 | — |  | yes |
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
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_d31100:8 |
| RCX (register offset 0x8, 8 bytes) | O3 COPY input[0] | V2 | u_d31108:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX slice at byte +0 (register offset 0x0, 4 bytes) | proven no | Exact range and 4 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: vbtable_diamond_shared_virtual_base / V8 SSA output / u_d30138:8

#### Backward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **18**; nodes: **18**; edges: **21**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["vbtable_diamond_shared_virtual_base / V1 SSA output<br/>u_d30100:8<br/>def O1"])
F0_V3(["vbtable_diamond_shared_virtual_base / V3 SSA output<br/>u_d30110:8<br/>def O3"])
F0_V4(["vbtable_diamond_shared_virtual_base / V4 SSA output<br/>u_d30118:8<br/>def O4"])
F0_V5(["vbtable_diamond_shared_virtual_base / V5 SSA output<br/>u_d30120:8<br/>def O5"])
F0_V6(["vbtable_diamond_shared_virtual_base / V6 SSA output<br/>u_d30128:4<br/>def O6"])
F0_V7(["vbtable_diamond_shared_virtual_base / V7 SSA output<br/>u_d30130:8<br/>def O7"])
F0_V8(("vbtable_diamond_shared_virtual_base / V8 SSA output<br/>u_d30138:8<br/>def O8<br/>[TRAVERSAL ORIGIN]"))
class F0_V8 traversalOrigin;
F0_V25(["vbtable_diamond_shared_virtual_base / V25 constant<br/>0x820000:8<br/>0x820000"])
class F0_V25 constantValue;
F0_V26(["vbtable_diamond_shared_virtual_base / V26 constant<br/>0x1:8<br/>0x1"])
class F0_V26 constantValue;
F0_V27(["vbtable_diamond_shared_virtual_base / V27 constant<br/>0x8:8<br/>0x8"])
class F0_V27 constantValue;
F0_V28(["vbtable_diamond_shared_virtual_base / V28 constant<br/>0x4:8<br/>0x4"])
class F0_V28 constantValue;
F0_O1["vbtable_diamond_shared_virtual_base / O1 COPY<br/>ram:0xd30000<br/>writes u_d30100:8<br/>inputs 0x820000:8"]
F0_O3["vbtable_diamond_shared_virtual_base / O3 INT_ADD<br/>ram:0xd30000<br/>writes u_d30110:8<br/>inputs u_d30100:8, 0x8:8"]
F0_O4["vbtable_diamond_shared_virtual_base / O4 LOAD<br/>ram:0xd30000<br/>writes u_d30118:8<br/>inputs 0x1:8, u_d30110:8"]
class F0_O4 loadStoreOperation;
F0_O5["vbtable_diamond_shared_virtual_base / O5 INT_ADD<br/>ram:0xd30000<br/>writes u_d30120:8<br/>inputs u_d30118:8, 0x4:8"]
F0_O6["vbtable_diamond_shared_virtual_base / O6 LOAD<br/>ram:0xd30000<br/>writes u_d30128:4<br/>inputs 0x1:8, u_d30120:8"]
class F0_O6 loadStoreOperation;
F0_O7["vbtable_diamond_shared_virtual_base / O7 INT_SEXT<br/>ram:0xd30000<br/>writes u_d30130:8<br/>inputs u_d30128:4"]
F0_O8["vbtable_diamond_shared_virtual_base / O8 INT_ADD<br/>ram:0xd30000<br/>writes u_d30138:8<br/>inputs u_d30110:8, u_d30130:8"]
F0_O3 -->|value / def-use / must| F0_V1
F0_O4 -->|address / must| F0_V3
F0_O8 -->|value / def-use / must| F0_V3
F0_O5 -->|value / def-use / must| F0_V4
F0_O6 -->|address / must| F0_V5
F0_O7 -->|value / def-use / must| F0_V6
F0_O8 -->|value / def-use / must| F0_V7
F0_O1 -->|value / def-use / must| F0_V25
F0_O4 -->|value / def-use / must| F0_V26
F0_O6 -->|value / def-use / must| F0_V26
F0_O3 -->|value / def-use / must| F0_V27
F0_O5 -->|value / def-use / must| F0_V28
F0_V1 -->|value / def-use / must| F0_O1
F0_O4 -.->|memory contents / unknown| F0_O1
F0_V3 -->|value / def-use / must| F0_O3
F0_V4 -->|value / def-use / must| F0_O4
F0_O6 -.->|memory contents / unknown| F0_O4
F0_V5 -->|value / def-use / must| F0_O5
F0_V6 -->|value / def-use / must| F0_O6
F0_V7 -->|value / def-use / must| F0_O7
F0_V8 -->|value / def-use / must| F0_O8
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V8_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>node: vbtable_diamond_shared_virtual_base / V26 constant<br/>0x1:8<br/>0x1<br/>guard: unknown<br/>certainty: unknown"}}
F0_V26 -.->|incomplete frontier| F0_V8_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V8_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **24**; nodes: **23**; edges: **23**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V8(("vbtable_diamond_shared_virtual_base / V8 SSA output<br/>u_d30138:8<br/>def O8<br/>[TRAVERSAL ORIGIN]"))
class F0_V8 traversalOrigin;
F0_V9(["vbtable_diamond_shared_virtual_base / V9 SSA output<br/>u_d30140:8<br/>def O9"])
F0_V10(["vbtable_diamond_shared_virtual_base / V10 SSA output<br/>u_d30148:4<br/>def O10"])
F0_V20(["vbtable_diamond_shared_virtual_base / V20 SSA output<br/>u_d301a0:8<br/>def O21"])
F0_V21(["vbtable_diamond_shared_virtual_base / V21 SSA output<br/>u_d30198:8<br/>def O22"])
F0_V22(["vbtable_diamond_shared_virtual_base / V22 SSA output<br/>u_d301a0:8<br/>def O23"])
F0_V23(["vbtable_diamond_shared_virtual_base / V23 SSA output<br/>u_d301a8:8<br/>def O24"])
F0_V24(["vbtable_diamond_shared_virtual_base / V24 SSA output<br/>RCX<br/>def O25"])
F0_O9["vbtable_diamond_shared_virtual_base / O9 INT_ADD<br/>ram:0xd30000<br/>writes u_d30140:8<br/>inputs u_d30138:8, 0x8:8"]
F0_O10["vbtable_diamond_shared_virtual_base / O10 LOAD<br/>ram:0xd30000<br/>writes u_d30148:4<br/>inputs 0x1:8, u_d30140:8"]
class F0_O10 loadStoreOperation;
F0_O21["vbtable_diamond_shared_virtual_base / O21 INT_ADD<br/>ram:0xd30000<br/>writes u_d301a0:8<br/>inputs u_d30138:8, 0x0:8"]
F0_O22["vbtable_diamond_shared_virtual_base / O22 LOAD<br/>ram:0xd30000<br/>writes u_d30198:8<br/>inputs 0x1:8, u_d301a0:8"]
class F0_O22 loadStoreOperation;
F0_O23["vbtable_diamond_shared_virtual_base / O23 INT_ADD<br/>ram:0xd30000<br/>writes u_d301a0:8<br/>inputs u_d30198:8, 0x0:8"]
F0_O24["vbtable_diamond_shared_virtual_base / O24 LOAD<br/>ram:0xd30000<br/>writes u_d301a8:8<br/>inputs 0x1:8, u_d301a0:8"]
class F0_O24 loadStoreOperation;
F0_O25["vbtable_diamond_shared_virtual_base / O25 COPY<br/>ram:0xd30000<br/>writes RCX<br/>inputs u_d30138:8"]
F0_O26["vbtable_diamond_shared_virtual_base / O26 CALLIND<br/>ram:0xd30000<br/>inputs u_d301a8:8"]
F1_V1(["virtual_base_shared_value / V1 SSA output<br/>u_d31100:8<br/>def O1"])
F1_V2(["virtual_base_shared_value / V2 SSA output<br/>u_d31108:4<br/>def O2"])
F1_V3(["virtual_base_shared_value / V3 SSA output<br/>register:0x0:4<br/>def O3"])
F1_V4(["virtual_base_shared_value / V4 local entry<br/>RCX"])
class F1_V4 entryPoint;
F1_O1["virtual_base_shared_value / O1 INT_ADD<br/>ram:0xd31000<br/>writes u_d31100:8<br/>inputs RCX, 0x8:8"]
F1_O2["virtual_base_shared_value / O2 LOAD<br/>ram:0xd31000<br/>writes u_d31108:4<br/>inputs 0x1:8, u_d31100:8"]
class F1_O2 loadStoreOperation;
F1_O3["virtual_base_shared_value / O3 COPY<br/>ram:0xd31000<br/>writes register:0x0:4<br/>inputs u_d31108:4"]
F0_V8 -->|value / def-use / must| F0_O9
F0_V8 -->|value / def-use / must| F0_O21
F0_V8 -->|value / def-use / must| F0_O25
F0_V9 -->|address / must| F0_O10
F0_V20 -->|address / must| F0_O22
F0_V21 -->|value / def-use / must| F0_O23
F0_V22 -->|address / must| F0_O24
F0_V23 -->|value / def-use / must| F0_O26
F0_V24 -.->|call input / may / call chain vbtable_diamond_shared_virtual_base@ram:13828096/g:1/call:13828096:25| F1_V4
F0_O9 -->|value / def-use / must| F0_V9
F0_O10 -->|value / def-use / must| F0_V10
F0_O21 -->|value / def-use / must| F0_V20
F0_O22 -->|value / def-use / must| F0_V21
F0_O23 -->|value / def-use / must| F0_V22
F0_O24 -->|value / def-use / must| F0_V23
F0_O25 -->|value / def-use / must| F0_V24
F0_O26 -.->|call input / may / call chain vbtable_diamond_shared_virtual_base@ram:13828096/g:1/call:13828096:25| F1_V4
F1_V1 -->|address / must / call chain vbtable_diamond_shared_virtual_base@ram:13828096/g:1/call:13828096:25| F1_O2
F1_V2 -->|value / def-use / must / call chain vbtable_diamond_shared_virtual_base@ram:13828096/g:1/call:13828096:25| F1_O3
F1_V4 -->|value / def-use / must / call chain vbtable_diamond_shared_virtual_base@ram:13828096/g:1/call:13828096:25| F1_O1
F1_O1 -->|value / def-use / must / call chain vbtable_diamond_shared_virtual_base@ram:13828096/g:1/call:13828096:25| F1_V1
F1_O2 -->|value / def-use / must / call chain vbtable_diamond_shared_virtual_base@ram:13828096/g:1/call:13828096:25| F1_V2
F1_O3 -->|value / def-use / must / call chain vbtable_diamond_shared_virtual_base@ram:13828096/g:1/call:13828096:25| F1_V3
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V8_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>node: vbtable_diamond_shared_virtual_base / V10 SSA output<br/>u_d30148:4<br/>def O10<br/>guard: unknown<br/>certainty: unknown"}}
F0_V10 -.->|incomplete frontier| F0_V8_FORWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V8_FORWARD_FRONTIER_0 traversalFrontier;
```

### Traversal 2: vbtable_diamond_shared_virtual_base / V18 SSA output / u_d30188:8

#### Backward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **21**; nodes: **21**; edges: **24**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["vbtable_diamond_shared_virtual_base / V1 SSA output<br/>u_d30100:8<br/>def O1"])
F0_V11(["vbtable_diamond_shared_virtual_base / V11 SSA output<br/>u_d30150:8<br/>def O11"])
F0_V13(["vbtable_diamond_shared_virtual_base / V13 SSA output<br/>u_d30160:8<br/>def O13"])
F0_V14(["vbtable_diamond_shared_virtual_base / V14 SSA output<br/>u_d30168:8<br/>def O14"])
F0_V15(["vbtable_diamond_shared_virtual_base / V15 SSA output<br/>u_d30170:8<br/>def O15"])
F0_V16(["vbtable_diamond_shared_virtual_base / V16 SSA output<br/>u_d30178:4<br/>def O16"])
F0_V17(["vbtable_diamond_shared_virtual_base / V17 SSA output<br/>u_d30180:8<br/>def O17"])
F0_V18(("vbtable_diamond_shared_virtual_base / V18 SSA output<br/>u_d30188:8<br/>def O18<br/>[TRAVERSAL ORIGIN]"))
class F0_V18 traversalOrigin;
F0_V25(["vbtable_diamond_shared_virtual_base / V25 constant<br/>0x820000:8<br/>0x820000"])
class F0_V25 constantValue;
F0_V26(["vbtable_diamond_shared_virtual_base / V26 constant<br/>0x1:8<br/>0x1"])
class F0_V26 constantValue;
F0_V27(["vbtable_diamond_shared_virtual_base / V27 constant<br/>0x8:8<br/>0x8"])
class F0_V27 constantValue;
F0_V28(["vbtable_diamond_shared_virtual_base / V28 constant<br/>0x4:8<br/>0x4"])
class F0_V28 constantValue;
F0_V29(["vbtable_diamond_shared_virtual_base / V29 constant<br/>0x50:8<br/>0x50"])
class F0_V29 constantValue;
F0_O1["vbtable_diamond_shared_virtual_base / O1 COPY<br/>ram:0xd30000<br/>writes u_d30100:8<br/>inputs 0x820000:8"]
F0_O11["vbtable_diamond_shared_virtual_base / O11 INT_ADD<br/>ram:0xd30000<br/>writes u_d30150:8<br/>inputs u_d30100:8, 0x50:8"]
F0_O13["vbtable_diamond_shared_virtual_base / O13 INT_ADD<br/>ram:0xd30000<br/>writes u_d30160:8<br/>inputs u_d30150:8, 0x8:8"]
F0_O14["vbtable_diamond_shared_virtual_base / O14 LOAD<br/>ram:0xd30000<br/>writes u_d30168:8<br/>inputs 0x1:8, u_d30160:8"]
class F0_O14 loadStoreOperation;
F0_O15["vbtable_diamond_shared_virtual_base / O15 INT_ADD<br/>ram:0xd30000<br/>writes u_d30170:8<br/>inputs u_d30168:8, 0x4:8"]
F0_O16["vbtable_diamond_shared_virtual_base / O16 LOAD<br/>ram:0xd30000<br/>writes u_d30178:4<br/>inputs 0x1:8, u_d30170:8"]
class F0_O16 loadStoreOperation;
F0_O17["vbtable_diamond_shared_virtual_base / O17 INT_SEXT<br/>ram:0xd30000<br/>writes u_d30180:8<br/>inputs u_d30178:4"]
F0_O18["vbtable_diamond_shared_virtual_base / O18 INT_ADD<br/>ram:0xd30000<br/>writes u_d30188:8<br/>inputs u_d30160:8, u_d30180:8"]
F0_O11 -->|value / def-use / must| F0_V1
F0_O13 -->|value / def-use / must| F0_V11
F0_O14 -->|address / must| F0_V13
F0_O18 -->|value / def-use / must| F0_V13
F0_O15 -->|value / def-use / must| F0_V14
F0_O16 -->|address / must| F0_V15
F0_O17 -->|value / def-use / must| F0_V16
F0_O18 -->|value / def-use / must| F0_V17
F0_O1 -->|value / def-use / must| F0_V25
F0_O14 -->|value / def-use / must| F0_V26
F0_O16 -->|value / def-use / must| F0_V26
F0_O13 -->|value / def-use / must| F0_V27
F0_O15 -->|value / def-use / must| F0_V28
F0_O11 -->|value / def-use / must| F0_V29
F0_V1 -->|value / def-use / must| F0_O1
F0_O14 -.->|memory contents / unknown| F0_O1
F0_V11 -->|value / def-use / must| F0_O11
F0_V13 -->|value / def-use / must| F0_O13
F0_V14 -->|value / def-use / must| F0_O14
F0_O16 -.->|memory contents / unknown| F0_O14
F0_V15 -->|value / def-use / must| F0_O15
F0_V16 -->|value / def-use / must| F0_O16
F0_V17 -->|value / def-use / must| F0_O17
F0_V18 -->|value / def-use / must| F0_O18
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V18_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>node: vbtable_diamond_shared_virtual_base / V26 constant<br/>0x1:8<br/>0x1<br/>guard: unknown<br/>certainty: unknown"}}
F0_V26 -.->|incomplete frontier| F0_V18_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V18_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `residual_call_target`; traversed states: **18**; nodes: **18**; edges: **18**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V18(("vbtable_diamond_shared_virtual_base / V18 SSA output<br/>u_d30188:8<br/>def O18<br/>[TRAVERSAL ORIGIN]"))
class F0_V18 traversalOrigin;
F0_V19(["vbtable_diamond_shared_virtual_base / V19 SSA output<br/>u_d30190:8<br/>def O19"])
F0_V21(["vbtable_diamond_shared_virtual_base / V21 SSA output<br/>u_d30198:8<br/>def O22"])
F0_V22(["vbtable_diamond_shared_virtual_base / V22 SSA output<br/>u_d301a0:8<br/>def O23"])
F0_V23(["vbtable_diamond_shared_virtual_base / V23 SSA output<br/>u_d301a8:8<br/>def O24"])
F0_O19["vbtable_diamond_shared_virtual_base / O19 INT_ADD<br/>ram:0xd30000<br/>writes u_d30190:8<br/>inputs u_d30188:8, 0x8:8"]
F0_O20["vbtable_diamond_shared_virtual_base / O20 STORE<br/>ram:0xd30000<br/>inputs 0x1:8, u_d30190:8, 0x777:4"]
class F0_O20 loadStoreOperation;
F0_O22["vbtable_diamond_shared_virtual_base / O22 LOAD<br/>ram:0xd30000<br/>writes u_d30198:8<br/>inputs 0x1:8, u_d301a0:8"]
class F0_O22 loadStoreOperation;
F0_O23["vbtable_diamond_shared_virtual_base / O23 INT_ADD<br/>ram:0xd30000<br/>writes u_d301a0:8<br/>inputs u_d30198:8, 0x0:8"]
F0_O24["vbtable_diamond_shared_virtual_base / O24 LOAD<br/>ram:0xd30000<br/>writes u_d301a8:8<br/>inputs 0x1:8, u_d301a0:8"]
class F0_O24 loadStoreOperation;
F0_O26["vbtable_diamond_shared_virtual_base / O26 CALLIND<br/>ram:0xd30000<br/>inputs u_d301a8:8"]
F1_V1(["virtual_base_shared_value / V1 SSA output<br/>u_d31100:8<br/>def O1"])
F1_V2(["virtual_base_shared_value / V2 SSA output<br/>u_d31108:4<br/>def O2"])
F1_V3(["virtual_base_shared_value / V3 SSA output<br/>register:0x0:4<br/>def O3"])
F1_V4(["virtual_base_shared_value / V4 local entry<br/>RCX"])
class F1_V4 entryPoint;
F1_O1["virtual_base_shared_value / O1 INT_ADD<br/>ram:0xd31000<br/>writes u_d31100:8<br/>inputs RCX, 0x8:8"]
F1_O2["virtual_base_shared_value / O2 LOAD<br/>ram:0xd31000<br/>writes u_d31108:4<br/>inputs 0x1:8, u_d31100:8"]
class F1_O2 loadStoreOperation;
F1_O3["virtual_base_shared_value / O3 COPY<br/>ram:0xd31000<br/>writes register:0x0:4<br/>inputs u_d31108:4"]
F0_V18 -->|value / def-use / must| F0_O19
F0_V19 -->|address / must| F0_O20
F0_V21 -->|value / def-use / must| F0_O23
F0_V22 -->|address / must| F0_O24
F0_V23 -->|value / def-use / must| F0_O26
F0_O19 -->|value / def-use / must| F0_V19
F0_O20 -.->|memory contents / may| F0_O22
F0_O20 -.->|memory contents / may| F0_O24
F0_O22 -->|value / def-use / must| F0_V21
F0_O23 -->|value / def-use / must| F0_V22
F0_O24 -->|value / def-use / must| F0_V23
F0_O26 -.->|call input / may / call chain vbtable_diamond_shared_virtual_base@ram:13828096/g:1/call:13828096:25| F1_V4
F1_V1 -->|address / must / call chain vbtable_diamond_shared_virtual_base@ram:13828096/g:1/call:13828096:25| F1_O2
F1_V2 -->|value / def-use / must / call chain vbtable_diamond_shared_virtual_base@ram:13828096/g:1/call:13828096:25| F1_O3
F1_V4 -->|value / def-use / must / call chain vbtable_diamond_shared_virtual_base@ram:13828096/g:1/call:13828096:25| F1_O1
F1_O1 -->|value / def-use / must / call chain vbtable_diamond_shared_virtual_base@ram:13828096/g:1/call:13828096:25| F1_V1
F1_O2 -->|value / def-use / must / call chain vbtable_diamond_shared_virtual_base@ram:13828096/g:1/call:13828096:25| F1_V2
F1_O3 -->|value / def-use / must / call chain vbtable_diamond_shared_virtual_base@ram:13828096/g:1/call:13828096:25| F1_V3
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V18_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: residual_call_target<br/>node: vbtable_diamond_shared_virtual_base / O24 LOAD<br/>ram:0xd30000<br/>writes u_d301a8:8<br/>inputs 0x1:8, u_d301a0:8<br/>guard: unknown<br/>certainty: unknown"}}
F0_O24 -.->|incomplete frontier| F0_V18_FORWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V18_FORWARD_FRONTIER_0 traversalFrontier;
```

### Traversal 3: virtual_base_shared_value / V2 SSA output / u_d31108:4

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **8**; nodes: **7**; edges: **6**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V1(["virtual_base_shared_value / V1 SSA output<br/>u_d31100:8<br/>def O1"])
F1_V2(("virtual_base_shared_value / V2 SSA output<br/>u_d31108:4<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F1_V2 traversalOrigin;
F1_V4(["virtual_base_shared_value / V4 local entry<br/>RCX"])
class F1_V4 entryPoint;
F1_V5(["virtual_base_shared_value / V5 constant<br/>0x8:8<br/>0x8"])
class F1_V5 constantValue;
F1_V6(["virtual_base_shared_value / V6 constant<br/>0x1:8<br/>0x1"])
class F1_V6 constantValue;
F1_O1["virtual_base_shared_value / O1 INT_ADD<br/>ram:0xd31000<br/>writes u_d31100:8<br/>inputs RCX, 0x8:8"]
F1_O2["virtual_base_shared_value / O2 LOAD<br/>ram:0xd31000<br/>writes u_d31108:4<br/>inputs 0x1:8, u_d31100:8"]
class F1_O2 loadStoreOperation;
F1_O2 -->|address / must| F1_V1
F1_O1 -->|value / def-use / must| F1_V4
F1_O1 -->|value / def-use / must| F1_V5
F1_O2 -->|value / def-use / must| F1_V6
F1_V1 -->|value / def-use / must| F1_O1
F1_V2 -->|value / def-use / must| F1_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F1_V2_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: virtual_base_shared_value / V6 constant<br/>0x1:8<br/>0x1<br/>guard: unknown<br/>certainty: unknown"}}
F1_V6 -.->|incomplete frontier| F1_V2_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V2_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V2(("virtual_base_shared_value / V2 SSA output<br/>u_d31108:4<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F1_V2 traversalOrigin;
F1_V3(["virtual_base_shared_value / V3 SSA output<br/>register:0x0:4<br/>def O3"])
F1_O3["virtual_base_shared_value / O3 COPY<br/>ram:0xd31000<br/>writes register:0x0:4<br/>inputs u_d31108:4"]
F1_V2 -->|value / def-use / must| F1_O3
F1_O3 -->|value / def-use / must| F1_V3
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

