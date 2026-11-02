# Global DFG Integration Report: VbptrConstructionPhaseTableSelection

The same mutable VRight vbptr slot is written first with a base-constructor vbtable and then with a derived-constructor vbtable. Both signed entries encode +0x40 from the object origin to the shared VBase at +0x40, and each vptr store selects its phase's method candidate. The first route proves an exact SubobjectAt relation; after its CALLIND leaves an unknown memory effect, the second route keeps the exact candidate but does not claim a second MUST layout relation.

## Call graph

Each function appears once. Solid edges identify direct targets or externally listed candidates; dotted edges retain residual unknown alternatives. Targets outside this report are shown as address nodes.

```mermaid
flowchart TD
CALL_F0(["vbptr_construction_phase_dispatch<br/>ram:0xd6a000"])
CALL_F1(["vbase_base_constructor_query<br/>ram:0xd6b000"])
CALL_F2(["vbase_derived_constructor_query<br/>ram:0xd6c000"])
CALL_F0 -->|O15 at ram:0xd6a00e / listed candidate| CALL_F1
CALL_UNKNOWN_F0_C0{{"Residual target/effect unknown"}}
CALL_F0 -.->|O15 at ram:0xd6a00e / residual unknown| CALL_UNKNOWN_F0_C0
CALL_F0 -->|O27 at ram:0xd6a01a / listed candidate| CALL_F2
CALL_UNKNOWN_F0_C1{{"Residual target/effect unknown"}}
CALL_F0 -.->|O27 at ram:0xd6a01a / residual unknown| CALL_UNKNOWN_F0_C1
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
class CALL_UNKNOWN_F0_C0 unresolvedTarget;
class CALL_UNKNOWN_F0_C1 unresolvedTarget;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v24-3c803fe9798e51dc87b4c693598b2d6d7458f764d324e364d770504ae461460c` (epoch 1) pinned to Global DFG target revision 4. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| vbptr_construction_phase_dispatch | none | no | none |
| vbase_base_constructor_query | none | no | none |
| vbase_derived_constructor_query | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| vbptr_construction_phase_dispatch | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| vbase_base_constructor_query | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| vbase_derived_constructor_query | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| vbptr_construction_phase_dispatch | ram:0xd6a000 | 3 | 28 | 30 | 2 | 12 | yes |
| vbase_base_constructor_query | ram:0xd6b000 | 1 | 3 | 6 | 0 | 1 | yes |
| vbase_derived_constructor_query | ram:0xd6c000 | 1 | 3 | 6 | 0 | 1 | yes |

## Query observations

- The raw report shows both writable object-slot STORE/LOAD routes, both little-endian vbtable entries, and both vtable relocations. Backward traversal through table data and forward traversal across the conditional CALLIND inputs remain explicitly partial at the existing memory/interprocedural relation boundaries; only the first phase has a MUST subobject relation because the next phase crosses an unresolved call effect.

### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| vbptr_construction_phase_dispatch@ram:14065664/g:1/call:14065678:0 | vbase_base_constructor_query | `RCX` | No direct callee LOAD supplied | vbptr_construction_phase_dispatch SSA output V12 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |
| vbptr_construction_phase_dispatch@ram:14065664/g:1/call:14065690:0 | vbase_derived_constructor_query | `RCX` | No direct callee LOAD supplied | vbptr_construction_phase_dispatch SSA output V21 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |

## Function vbptr_construction_phase_dispatch

Entry: ram:0xd6a000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct fx_VBaseImage {
    void **vfptr;                    // +0x00
    unsigned int payload;             // +0x08
};
struct fx_VRightImage {
    int *vbptr;                       // complete +0x00
};
struct fx_VConstructionObject {
    fx_VRightImage right;             // +0x00
    unsigned char reserved_08[0x38];
    fx_VBaseImage shared;              // +0x40
};
extern int fx_BaseConstructionVBTable[];
extern int fx_DerivedConstructionVBTable[];
extern void *fx_BaseConstructionVTable[];
extern void *fx_DerivedConstructionVTable[];
void construct_and_query(fx_VConstructionObject *p) {
    p->right.vbptr = fx_BaseConstructionVBTable;
    fx_VBaseImage *base_phase = (fx_VBaseImage *)((char *)p + p->right.vbptr[1]);
    base_phase->vfptr = fx_BaseConstructionVTable;
    base_phase->vfptr[0](base_phase);
    p->right.vbptr = fx_DerivedConstructionVBTable;
    fx_VBaseImage *derived_phase = (fx_VBaseImage *)((char *)p + p->right.vbptr[1]);
    derived_phase->vfptr = fx_DerivedConstructionVTable;
    derived_phase->vfptr[0](derived_phase);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd6a000 | 0 | COPY | u_d6a100:8 | 0x8e0000:8 |
| ram:0xd6a001 | 0 | COPY | u_d6a108:8 | u_d6a100:8 |
| ram:0xd6a002 | 0 | COPY | u_d6a110:8 | u_d6a108:8 |
| ram:0xd6a003 | 0 | STORE | — | 0x1:8, 0x8e0000:8, 0x8f0000:8 |
| ram:0xd6a004 | 0 | LOAD | u_d6a400:8 | 0x1:8, 0x8e0000:8 |
| ram:0xd6a005 | 0 | INT_ADD | u_d6a408:8 | u_d6a400:8, 0x4:8 |
| ram:0xd6a006 | 0 | LOAD | u_d6a410:4 | 0x1:8, u_d6a408:8 |
| ram:0xd6a007 | 0 | INT_SEXT | u_d6a418:8 | u_d6a410:4 |
| ram:0xd6a008 | 0 | INT_ADD | u_d6a420:8 | u_d6a110:8, u_d6a418:8 |
| ram:0xd6a009 | 0 | STORE | — | 0x1:8, 0x8e0040:8, 0x8f0200:8 |
| ram:0xd6a00a | 0 | LOAD | u_d6a428:8 | 0x1:8, u_d6a420:8 |
| ram:0xd6a00b | 0 | INT_ADD | u_d6a430:8 | u_d6a428:8, 0x0:8 |
| ram:0xd6a00c | 0 | LOAD | u_d6a438:8 | 0x1:8, u_d6a430:8 |
| ram:0xd6a00d | 0 | COPY | RCX | u_d6a420:8 |
| ram:0xd6a00e | 0 | CALLIND | — | u_d6a438:8 |
| ram:0xd6a00f | 0 | STORE | — | 0x1:8, 0x8e0000:8, 0x8f0100:8 |
| ram:0xd6a010 | 0 | LOAD | u_d6a480:8 | 0x1:8, 0x8e0000:8 |
| ram:0xd6a011 | 0 | INT_ADD | u_d6a488:8 | u_d6a480:8, 0x4:8 |
| ram:0xd6a012 | 0 | LOAD | u_d6a490:4 | 0x1:8, u_d6a488:8 |
| ram:0xd6a013 | 0 | INT_SEXT | u_d6a498:8 | u_d6a490:4 |
| ram:0xd6a014 | 0 | INT_ADD | u_d6a4a0:8 | u_d6a110:8, u_d6a498:8 |
| ram:0xd6a015 | 0 | STORE | — | 0x1:8, 0x8e0040:8, 0x8f0300:8 |
| ram:0xd6a016 | 0 | LOAD | u_d6a4a8:8 | 0x1:8, u_d6a4a0:8 |
| ram:0xd6a017 | 0 | INT_ADD | u_d6a4b0:8 | u_d6a4a8:8, 0x0:8 |
| ram:0xd6a018 | 0 | LOAD | u_d6a4b8:8 | 0x1:8, u_d6a4b0:8 |
| ram:0xd6a019 | 0 | COPY | RCX | u_d6a4a0:8 |
| ram:0xd6a01a | 0 | CALLIND | — | u_d6a4b8:8 |
| ram:0xd6a01b | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xd6a000 … ram:0xd6a00e\nops=15"]
F0_B2["B2\nram:0xd6a00f … ram:0xd6a01a\nops=12"]
F0_B3["B3\nram:0xd6a01b … ram:0xd6a01b\nops=1"]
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
F0_V12["V12 SSA output\nRCX"]
F0_V21["V21 SSA output\nRCX"]
F0_V22["V22 constant\n0x8e0000:8\n0x8e0000"]
class F0_V22 constantValue;
F0_V23["V23 constant\n0x1:8\n0x1"]
class F0_V23 constantValue;
F0_V24["V24 constant\n0x8f0000:8\n0x8f0000"]
class F0_V24 constantValue;
F0_V25["V25 constant\n0x4:8\n0x4"]
class F0_V25 constantValue;
F0_V26["V26 constant\n0x8e0040:8\n0x8e0040"]
class F0_V26 constantValue;
F0_V27["V27 constant\n0x8f0200:8\n0x8f0200"]
class F0_V27 constantValue;
F0_V28["V28 constant\n0x0:8\n0x0"]
class F0_V28 constantValue;
F0_V29["V29 constant\n0x8f0100:8\n0x8f0100"]
class F0_V29 constantValue;
F0_V30["V30 constant\n0x8f0300:8\n0x8f0300"]
class F0_V30 constantValue;
F0_O1["O1 COPY\nB1"]
F0_O2["O2 COPY\nB1"]
F0_O3["O3 COPY\nB1"]
F0_O4["O4 STORE\nB1"]
class F0_O4 loadStoreOperation;
F0_O5["O5 LOAD\nB1"]
class F0_O5 loadStoreOperation;
F0_O6["O6 INT_ADD\nB1"]
F0_O7["O7 LOAD\nB1"]
class F0_O7 loadStoreOperation;
F0_O8["O8 INT_SEXT\nB1"]
F0_O9["O9 INT_ADD\nB1"]
F0_O10["O10 STORE\nB1"]
class F0_O10 loadStoreOperation;
F0_O11["O11 LOAD\nB1"]
class F0_O11 loadStoreOperation;
F0_O12["O12 INT_ADD\nB1"]
F0_O13["O13 LOAD\nB1"]
class F0_O13 loadStoreOperation;
F0_O14["O14 COPY\nB1"]
F0_O15["O15 CALLIND\nB1"]
F0_O16["O16 STORE\nB2"]
class F0_O16 loadStoreOperation;
F0_O17["O17 LOAD\nB2"]
class F0_O17 loadStoreOperation;
F0_O18["O18 INT_ADD\nB2"]
F0_O19["O19 LOAD\nB2"]
class F0_O19 loadStoreOperation;
F0_O20["O20 INT_SEXT\nB2"]
F0_O21["O21 INT_ADD\nB2"]
F0_O22["O22 STORE\nB2"]
class F0_O22 loadStoreOperation;
F0_O23["O23 LOAD\nB2"]
class F0_O23 loadStoreOperation;
F0_O24["O24 INT_ADD\nB2"]
F0_O25["O25 LOAD\nB2"]
class F0_O25 loadStoreOperation;
F0_O26["O26 COPY\nB2"]
F0_O27["O27 CALLIND\nB2"]
F0_O28["O28 RETURN\nB3"]
F0_V22 -->|input 0| F0_O1
F0_O1 -->|writes u_d6a100:8 / input 0| F0_O2
F0_O2 -->|writes u_d6a108:8 / input 0| F0_O3
F0_V23 -->|input 0| F0_O4
F0_V22 -->|input 1| F0_O4
F0_V24 -->|input 2| F0_O4
F0_V23 -->|input 0| F0_O5
F0_V22 -->|input 1| F0_O5
F0_O5 -->|writes u_d6a400:8 / input 0| F0_O6
F0_V25 -->|input 1| F0_O6
F0_V23 -->|input 0| F0_O7
F0_O6 -->|writes u_d6a408:8 / input 1| F0_O7
F0_O7 -->|writes u_d6a410:4 / input 0| F0_O8
F0_O3 -->|writes u_d6a110:8 / input 0| F0_O9
F0_O8 -->|writes u_d6a418:8 / input 1| F0_O9
F0_V23 -->|input 0| F0_O10
F0_V26 -->|input 1| F0_O10
F0_V27 -->|input 2| F0_O10
F0_V23 -->|input 0| F0_O11
F0_O9 -->|writes u_d6a420:8 / input 1| F0_O11
F0_O11 -->|writes u_d6a428:8 / input 0| F0_O12
F0_V28 -->|input 1| F0_O12
F0_V23 -->|input 0| F0_O13
F0_O12 -->|writes u_d6a430:8 / input 1| F0_O13
F0_O9 -->|writes u_d6a420:8 / input 0| F0_O14
F0_O14 -->|writes RCX| F0_V12
F0_O13 -->|writes u_d6a438:8 / input 0| F0_O15
F0_V23 -->|input 0| F0_O16
F0_V22 -->|input 1| F0_O16
F0_V29 -->|input 2| F0_O16
F0_V23 -->|input 0| F0_O17
F0_V22 -->|input 1| F0_O17
F0_O17 -->|writes u_d6a480:8 / input 0| F0_O18
F0_V25 -->|input 1| F0_O18
F0_V23 -->|input 0| F0_O19
F0_O18 -->|writes u_d6a488:8 / input 1| F0_O19
F0_O19 -->|writes u_d6a490:4 / input 0| F0_O20
F0_O3 -->|writes u_d6a110:8 / input 0| F0_O21
F0_O20 -->|writes u_d6a498:8 / input 1| F0_O21
F0_V23 -->|input 0| F0_O22
F0_V26 -->|input 1| F0_O22
F0_V30 -->|input 2| F0_O22
F0_V23 -->|input 0| F0_O23
F0_O21 -->|writes u_d6a4a0:8 / input 1| F0_O23
F0_O23 -->|writes u_d6a4a8:8 / input 0| F0_O24
F0_V28 -->|input 1| F0_O24
F0_V23 -->|input 0| F0_O25
F0_O24 -->|writes u_d6a4b0:8 / input 1| F0_O25
F0_O21 -->|writes u_d6a4a0:8 / input 0| F0_O26
F0_O26 -->|writes RCX| F0_V21
F0_O25 -->|writes u_d6a4b8:8 / input 0| F0_O27
F0_V28 -->|input 0| F0_O28
F0_GM_ram_9306112_8{{"GLOBAL ram [0x8e0000, 0x8e0008&#41;"}}
class F0_GM_ram_9306112_8 globalMemory;
F0_O4 -->|STORE writes ram:0x8e0000 &#40;8 bytes&#41;| F0_GM_ram_9306112_8
F0_GM_ram_9306112_8 -->|LOAD reads ram:0x8e0000 &#40;8 bytes&#41;| F0_O5
F0_GM_ram_9306176_8{{"GLOBAL ram [0x8e0040, 0x8e0048&#41;"}}
class F0_GM_ram_9306176_8 globalMemory;
F0_O10 -->|STORE writes ram:0x8e0040 &#40;8 bytes&#41;| F0_GM_ram_9306176_8
F0_O16 -->|STORE writes ram:0x8e0000 &#40;8 bytes&#41;| F0_GM_ram_9306112_8
F0_GM_ram_9306112_8 -->|LOAD reads ram:0x8e0000 &#40;8 bytes&#41;| F0_O17
F0_O22 -->|STORE writes ram:0x8e0040 &#40;8 bytes&#41;| F0_GM_ram_9306176_8
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xd6a000 + 0 | COPY | V22 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xd6a001 + 0 | COPY | V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xd6a002 + 0 | COPY | V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xd6a003 + 0 | STORE | V23, V22, V24 | — | true | exact under CFG |
| O5 | B1 | ram:0xd6a004 + 0 | LOAD | V23, V22 | V4 | true | exact under CFG |
| O6 | B1 | ram:0xd6a005 + 0 | INT_ADD | V4, V25 | V5 | true | exact under CFG |
| O7 | B1 | ram:0xd6a006 + 0 | LOAD | V23, V5 | V6 | true | exact under CFG |
| O8 | B1 | ram:0xd6a007 + 0 | INT_SEXT | V6 | V7 | true | exact under CFG |
| O9 | B1 | ram:0xd6a008 + 0 | INT_ADD | V3, V7 | V8 | true | exact under CFG |
| O10 | B1 | ram:0xd6a009 + 0 | STORE | V23, V26, V27 | — | true | exact under CFG |
| O11 | B1 | ram:0xd6a00a + 0 | LOAD | V23, V8 | V9 | true | exact under CFG |
| O12 | B1 | ram:0xd6a00b + 0 | INT_ADD | V9, V28 | V10 | true | exact under CFG |
| O13 | B1 | ram:0xd6a00c + 0 | LOAD | V23, V10 | V11 | true | exact under CFG |
| O14 | B1 | ram:0xd6a00d + 0 | COPY | V8 | V12 | true | exact under CFG |
| O15 | B1 | ram:0xd6a00e + 0 | CALLIND | V11 | — | true | exact under CFG |
| O16 | B2 | ram:0xd6a00f + 0 | STORE | V23, V22, V29 | — | true | exact under CFG |
| O17 | B2 | ram:0xd6a010 + 0 | LOAD | V23, V22 | V13 | true | exact under CFG |
| O18 | B2 | ram:0xd6a011 + 0 | INT_ADD | V13, V25 | V14 | true | exact under CFG |
| O19 | B2 | ram:0xd6a012 + 0 | LOAD | V23, V14 | V15 | true | exact under CFG |
| O20 | B2 | ram:0xd6a013 + 0 | INT_SEXT | V15 | V16 | true | exact under CFG |
| O21 | B2 | ram:0xd6a014 + 0 | INT_ADD | V3, V16 | V17 | true | exact under CFG |
| O22 | B2 | ram:0xd6a015 + 0 | STORE | V23, V26, V30 | — | true | exact under CFG |
| O23 | B2 | ram:0xd6a016 + 0 | LOAD | V23, V17 | V18 | true | exact under CFG |
| O24 | B2 | ram:0xd6a017 + 0 | INT_ADD | V18, V28 | V19 | true | exact under CFG |
| O25 | B2 | ram:0xd6a018 + 0 | LOAD | V23, V19 | V20 | true | exact under CFG |
| O26 | B2 | ram:0xd6a019 + 0 | COPY | V17 | V21 | true | exact under CFG |
| O27 | B2 | ram:0xd6a01a + 0 | CALLIND | V20 | — | true | exact under CFG |
| O28 | B3 | ram:0xd6a01b + 0 | RETURN | V28 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_d6a100:8 | O1 | — |  | yes |
| V2 | SSA output | u_d6a108:8 | O2 | — |  | yes |
| V3 | SSA output | u_d6a110:8 | O3 | — |  | yes |
| V4 | SSA output | u_d6a400:8 | O5 | — |  | yes |
| V5 | SSA output | u_d6a408:8 | O6 | — |  | yes |
| V6 | SSA output | u_d6a410:4 | O7 | — |  | yes |
| V7 | SSA output | u_d6a418:8 | O8 | — |  | yes |
| V8 | SSA output | u_d6a420:8 | O9 | — |  | yes |
| V9 | SSA output | u_d6a428:8 | O11 | — |  | yes |
| V10 | SSA output | u_d6a430:8 | O12 | — |  | yes |
| V11 | SSA output | u_d6a438:8 | O13 | — |  | yes |
| V12 | SSA output | RCX | O14 | — |  | yes |
| V13 | SSA output | u_d6a480:8 | O17 | — |  | yes |
| V14 | SSA output | u_d6a488:8 | O18 | — |  | yes |
| V15 | SSA output | u_d6a490:4 | O19 | — |  | yes |
| V16 | SSA output | u_d6a498:8 | O20 | — |  | yes |
| V17 | SSA output | u_d6a4a0:8 | O21 | — |  | yes |
| V18 | SSA output | u_d6a4a8:8 | O23 | — |  | yes |
| V19 | SSA output | u_d6a4b0:8 | O24 | — |  | yes |
| V20 | SSA output | u_d6a4b8:8 | O25 | — |  | yes |
| V21 | SSA output | RCX | O26 | — |  | yes |
| V22 | constant | 0x8e0000:8 | — | 0x8e0000 |  | yes |
| V23 | constant | 0x1:8 | — | 0x1 |  | yes |
| V24 | constant | 0x8f0000:8 | — | 0x8f0000 |  | yes |
| V25 | constant | 0x4:8 | — | 0x4 |  | yes |
| V26 | constant | 0x8e0040:8 | — | 0x8e0040 |  | yes |
| V27 | constant | 0x8f0200:8 | — | 0x8f0200 |  | yes |
| V28 | constant | 0x0:8 | — | 0x0 |  | yes |
| V29 | constant | 0x8f0100:8 | — | 0x8f0100 |  | yes |
| V30 | constant | 0x8f0300:8 | — | 0x8f0300 |  | yes |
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
| vbptr_construction_phase_dispatch@ram:14065664/g:1/call:14065678:0 | 1 | O15 | V11 | unresolved | virtual target/effect relation resolved at query time |
| vbptr_construction_phase_dispatch@ram:14065664/g:1/call:14065690:0 | 1 | O27 | V20 | unresolved | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O4 | STORE | V22 | V24 | 8 | none observed | no |
| M2 | O5 | LOAD | V22 | V4 | 8 | M1 | no |
| M3 | O7 | LOAD | V5 | V6 | 4 | M2 | no |
| M4 | O10 | STORE | V26 | V27 | 8 | M3 | no |
| M5 | O11 | LOAD | V8 | V9 | 8 | M4 | no |
| M6 | O13 | LOAD | V10 | V11 | 8 | M5 | no |
| M7 | O16 | STORE | V22 | V29 | 8 | M6 | yes |
| M8 | O17 | LOAD | V22 | V13 | 8 | M7 | yes |
| M9 | O19 | LOAD | V14 | V15 | 4 | M8 | yes |
| M10 | O22 | STORE | V26 | V30 | 8 | M9 | yes |
| M11 | O23 | LOAD | V17 | V18 | 8 | M10 | yes |
| M12 | O25 | LOAD | V19 | V20 | 8 | M11 | yes |

## Function vbase_base_constructor_query

Entry: ram:0xd6b000; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
unsigned int fx_base_constructor_query(fx_VBaseImage *self) {
    return self->payload;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd6b000 | 0 | INT_ADD | u_d6b100:8 | RCX, 0x8:8 |
| ram:0xd6b001 | 0 | LOAD | u_d6b108:4 | 0x1:8, u_d6b100:8 |
| ram:0xd6b002 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0xd6b000 … ram:0xd6b002\nops=3"]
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
F1_V2["V2 SSA output\nu_d6b108:4"]
F1_V3["V3 local entry\nRCX"]
class F1_V3 entryPoint;
F1_V4["V4 constant\n0x8:8\n0x8"]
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
F1_O1 -->|writes u_d6b100:8 / input 1| F1_O2
F1_O2 -->|writes u_d6b108:4| F1_V2
F1_V6 -->|input 0| F1_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xd6b000 + 0 | INT_ADD | V3, V4 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xd6b001 + 0 | LOAD | V5, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xd6b002 + 0 | RETURN | V6 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_d6b100:8 | O1 | — |  | yes |
| V2 | SSA output | u_d6b108:4 | O2 | — |  | yes |
| V3 | local entry | RCX | — | — |  | yes |
| V4 | constant | 0x8:8 | — | 0x8 |  | yes |
| V5 | constant | 0x1:8 | — | 0x1 |  | yes |
| V6 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V3 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_d6b100:8 |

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
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |

## Function vbase_derived_constructor_query

Entry: ram:0xd6c000; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
unsigned int fx_derived_constructor_query(fx_VBaseImage *self) {
    return self->payload;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd6c000 | 0 | INT_ADD | u_d6c100:8 | RCX, 0x8:8 |
| ram:0xd6c001 | 0 | LOAD | u_d6c108:4 | 0x1:8, u_d6c100:8 |
| ram:0xd6c002 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0xd6c000 … ram:0xd6c002\nops=3"]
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
F2_V2["V2 SSA output\nu_d6c108:4"]
F2_V3["V3 local entry\nRCX"]
class F2_V3 entryPoint;
F2_V4["V4 constant\n0x8:8\n0x8"]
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
F2_O1 -->|writes u_d6c100:8 / input 1| F2_O2
F2_O2 -->|writes u_d6c108:4| F2_V2
F2_V6 -->|input 0| F2_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xd6c000 + 0 | INT_ADD | V3, V4 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xd6c001 + 0 | LOAD | V5, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xd6c002 + 0 | RETURN | V6 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_d6c100:8 | O1 | — |  | yes |
| V2 | SSA output | u_d6c108:4 | O2 | — |  | yes |
| V3 | local entry | RCX | — | — |  | yes |
| V4 | constant | 0x8:8 | — | 0x8 |  | yes |
| V5 | constant | 0x1:8 | — | 0x1 |  | yes |
| V6 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V3 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_d6c100:8 |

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
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: vbptr_construction_phase_dispatch / V8 SSA output / u_d6a420:8

#### Backward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **21**; nodes: **21**; edges: **25**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["vbptr_construction_phase_dispatch / V1 SSA output<br/>u_d6a100:8<br/>def O1"])
F0_V2(["vbptr_construction_phase_dispatch / V2 SSA output<br/>u_d6a108:8<br/>def O2"])
F0_V3(["vbptr_construction_phase_dispatch / V3 SSA output<br/>u_d6a110:8<br/>def O3"])
F0_V4(["vbptr_construction_phase_dispatch / V4 SSA output<br/>u_d6a400:8<br/>def O5"])
F0_V5(["vbptr_construction_phase_dispatch / V5 SSA output<br/>u_d6a408:8<br/>def O6"])
F0_V6(["vbptr_construction_phase_dispatch / V6 SSA output<br/>u_d6a410:4<br/>def O7"])
F0_V7(["vbptr_construction_phase_dispatch / V7 SSA output<br/>u_d6a418:8<br/>def O8"])
F0_V8(("vbptr_construction_phase_dispatch / V8 SSA output<br/>u_d6a420:8<br/>def O9<br/>[TRAVERSAL ORIGIN]"))
class F0_V8 traversalOrigin;
F0_V22(["vbptr_construction_phase_dispatch / V22 constant<br/>0x8e0000:8<br/>0x8e0000"])
class F0_V22 constantValue;
F0_V23(["vbptr_construction_phase_dispatch / V23 constant<br/>0x1:8<br/>0x1"])
class F0_V23 constantValue;
F0_V24(["vbptr_construction_phase_dispatch / V24 constant<br/>0x8f0000:8<br/>0x8f0000"])
class F0_V24 constantValue;
F0_V25(["vbptr_construction_phase_dispatch / V25 constant<br/>0x4:8<br/>0x4"])
class F0_V25 constantValue;
F0_O1["vbptr_construction_phase_dispatch / O1 COPY<br/>ram:0xd6a000<br/>writes u_d6a100:8<br/>inputs 0x8e0000:8"]
F0_O2["vbptr_construction_phase_dispatch / O2 COPY<br/>ram:0xd6a001<br/>writes u_d6a108:8<br/>inputs u_d6a100:8"]
F0_O3["vbptr_construction_phase_dispatch / O3 COPY<br/>ram:0xd6a002<br/>writes u_d6a110:8<br/>inputs u_d6a108:8"]
F0_O4["vbptr_construction_phase_dispatch / O4 STORE<br/>ram:0xd6a003<br/>inputs 0x1:8, 0x8e0000:8, 0x8f0000:8"]
class F0_O4 loadStoreOperation;
F0_O5["vbptr_construction_phase_dispatch / O5 LOAD<br/>ram:0xd6a004<br/>writes u_d6a400:8<br/>inputs 0x1:8, 0x8e0000:8"]
class F0_O5 loadStoreOperation;
F0_O6["vbptr_construction_phase_dispatch / O6 INT_ADD<br/>ram:0xd6a005<br/>writes u_d6a408:8<br/>inputs u_d6a400:8, 0x4:8"]
F0_O7["vbptr_construction_phase_dispatch / O7 LOAD<br/>ram:0xd6a006<br/>writes u_d6a410:4<br/>inputs 0x1:8, u_d6a408:8"]
class F0_O7 loadStoreOperation;
F0_O8["vbptr_construction_phase_dispatch / O8 INT_SEXT<br/>ram:0xd6a007<br/>writes u_d6a418:8<br/>inputs u_d6a410:4"]
F0_O9["vbptr_construction_phase_dispatch / O9 INT_ADD<br/>ram:0xd6a008<br/>writes u_d6a420:8<br/>inputs u_d6a110:8, u_d6a418:8"]
F0_O2 -->|value / def-use / must| F0_V1
F0_O3 -->|value / def-use / must| F0_V2
F0_O9 -->|value / def-use / must| F0_V3
F0_O6 -->|value / def-use / must| F0_V4
F0_O7 -->|address / must| F0_V5
F0_O8 -->|value / def-use / must| F0_V6
F0_O9 -->|value / def-use / must| F0_V7
F0_O1 -->|value / def-use / must| F0_V22
F0_O4 -->|address / must| F0_V22
F0_O5 -->|address / must| F0_V22
F0_O4 -->|value / def-use / must| F0_V23
F0_O5 -->|value / def-use / must| F0_V23
F0_O7 -->|value / def-use / must| F0_V23
F0_O4 -->|value / def-use / must| F0_V24
F0_O6 -->|value / def-use / must| F0_V25
F0_V1 -->|value / def-use / must| F0_O1
F0_V2 -->|value / def-use / must| F0_O2
F0_V3 -->|value / def-use / must| F0_O3
F0_O5 -->|memory contents / must| F0_O4
F0_V4 -->|value / def-use / must| F0_O5
F0_O7 -.->|memory contents / unknown| F0_O5
F0_V5 -->|value / def-use / must| F0_O6
F0_V6 -->|value / def-use / must| F0_O7
F0_V7 -->|value / def-use / must| F0_O8
F0_V8 -->|value / def-use / must| F0_O9
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V8_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V8_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **17**; nodes: **15**; edges: **15**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V1(["vbase_base_constructor_query / V1 SSA output<br/>u_d6b100:8<br/>def O1"])
F1_V2(["vbase_base_constructor_query / V2 SSA output<br/>u_d6b108:4<br/>def O2"])
F1_V3(["vbase_base_constructor_query / V3 local entry<br/>RCX"])
class F1_V3 entryPoint;
F1_O1["vbase_base_constructor_query / O1 INT_ADD<br/>ram:0xd6b000<br/>writes u_d6b100:8<br/>inputs RCX, 0x8:8"]
F1_O2["vbase_base_constructor_query / O2 LOAD<br/>ram:0xd6b001<br/>writes u_d6b108:4<br/>inputs 0x1:8, u_d6b100:8"]
class F1_O2 loadStoreOperation;
F0_V8(("vbptr_construction_phase_dispatch / V8 SSA output<br/>u_d6a420:8<br/>def O9<br/>[TRAVERSAL ORIGIN]"))
class F0_V8 traversalOrigin;
F0_V9(["vbptr_construction_phase_dispatch / V9 SSA output<br/>u_d6a428:8<br/>def O11"])
F0_V10(["vbptr_construction_phase_dispatch / V10 SSA output<br/>u_d6a430:8<br/>def O12"])
F0_V11(["vbptr_construction_phase_dispatch / V11 SSA output<br/>u_d6a438:8<br/>def O13"])
F0_V12(["vbptr_construction_phase_dispatch / V12 SSA output<br/>RCX<br/>def O14"])
F0_O11["vbptr_construction_phase_dispatch / O11 LOAD<br/>ram:0xd6a00a<br/>writes u_d6a428:8<br/>inputs 0x1:8, u_d6a420:8"]
class F0_O11 loadStoreOperation;
F0_O12["vbptr_construction_phase_dispatch / O12 INT_ADD<br/>ram:0xd6a00b<br/>writes u_d6a430:8<br/>inputs u_d6a428:8, 0x0:8"]
F0_O13["vbptr_construction_phase_dispatch / O13 LOAD<br/>ram:0xd6a00c<br/>writes u_d6a438:8<br/>inputs 0x1:8, u_d6a430:8"]
class F0_O13 loadStoreOperation;
F0_O14["vbptr_construction_phase_dispatch / O14 COPY<br/>ram:0xd6a00d<br/>writes RCX<br/>inputs u_d6a420:8"]
F0_O15["vbptr_construction_phase_dispatch / O15 CALLIND<br/>ram:0xd6a00e<br/>inputs u_d6a438:8"]
F1_V1 -->|address / must / call chain vbptr_construction_phase_dispatch@ram:14065664/g:1/call:14065678:0| F1_O2
F1_V3 -->|value / def-use / must / call chain vbptr_construction_phase_dispatch@ram:14065664/g:1/call:14065678:0| F1_O1
F1_O1 -->|value / def-use / must / call chain vbptr_construction_phase_dispatch@ram:14065664/g:1/call:14065678:0| F1_V1
F1_O2 -->|value / def-use / must / call chain vbptr_construction_phase_dispatch@ram:14065664/g:1/call:14065678:0| F1_V2
F0_V8 -->|address / must| F0_O11
F0_V8 -->|value / def-use / must| F0_O14
F0_V9 -->|value / def-use / must| F0_O12
F0_V10 -->|address / must| F0_O13
F0_V11 -->|value / def-use / must| F0_O15
F0_V12 -.->|call input / may / call chain vbptr_construction_phase_dispatch@ram:14065664/g:1/call:14065678:0| F1_V3
F0_O11 -->|value / def-use / must| F0_V9
F0_O12 -->|value / def-use / must| F0_V10
F0_O13 -->|value / def-use / must| F0_V11
F0_O14 -->|value / def-use / must| F0_V12
F0_O15 -.->|call input / may / call chain vbptr_construction_phase_dispatch@ram:14065664/g:1/call:14065678:0| F1_V3
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V8_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V8_FORWARD_FRONTIER_0 traversalFrontier;
```

### Traversal 2: vbptr_construction_phase_dispatch / V17 SSA output / u_d6a4a0:8

#### Backward traversal

Completeness: **partial**; reason: `unknown_memory_effect`; traversed states: **44**; nodes: **44**; edges: **60**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["vbptr_construction_phase_dispatch / V1 SSA output<br/>u_d6a100:8<br/>def O1"])
F0_V2(["vbptr_construction_phase_dispatch / V2 SSA output<br/>u_d6a108:8<br/>def O2"])
F0_V3(["vbptr_construction_phase_dispatch / V3 SSA output<br/>u_d6a110:8<br/>def O3"])
F0_V4(["vbptr_construction_phase_dispatch / V4 SSA output<br/>u_d6a400:8<br/>def O5"])
F0_V5(["vbptr_construction_phase_dispatch / V5 SSA output<br/>u_d6a408:8<br/>def O6"])
F0_V6(["vbptr_construction_phase_dispatch / V6 SSA output<br/>u_d6a410:4<br/>def O7"])
F0_V7(["vbptr_construction_phase_dispatch / V7 SSA output<br/>u_d6a418:8<br/>def O8"])
F0_V8(["vbptr_construction_phase_dispatch / V8 SSA output<br/>u_d6a420:8<br/>def O9"])
F0_V9(["vbptr_construction_phase_dispatch / V9 SSA output<br/>u_d6a428:8<br/>def O11"])
F0_V10(["vbptr_construction_phase_dispatch / V10 SSA output<br/>u_d6a430:8<br/>def O12"])
F0_V11(["vbptr_construction_phase_dispatch / V11 SSA output<br/>u_d6a438:8<br/>def O13"])
F0_V13(["vbptr_construction_phase_dispatch / V13 SSA output<br/>u_d6a480:8<br/>def O17"])
F0_V14(["vbptr_construction_phase_dispatch / V14 SSA output<br/>u_d6a488:8<br/>def O18"])
F0_V15(["vbptr_construction_phase_dispatch / V15 SSA output<br/>u_d6a490:4<br/>def O19"])
F0_V16(["vbptr_construction_phase_dispatch / V16 SSA output<br/>u_d6a498:8<br/>def O20"])
F0_V17(("vbptr_construction_phase_dispatch / V17 SSA output<br/>u_d6a4a0:8<br/>def O21<br/>[TRAVERSAL ORIGIN]"))
class F0_V17 traversalOrigin;
F0_V22(["vbptr_construction_phase_dispatch / V22 constant<br/>0x8e0000:8<br/>0x8e0000"])
class F0_V22 constantValue;
F0_V23(["vbptr_construction_phase_dispatch / V23 constant<br/>0x1:8<br/>0x1"])
class F0_V23 constantValue;
F0_V24(["vbptr_construction_phase_dispatch / V24 constant<br/>0x8f0000:8<br/>0x8f0000"])
class F0_V24 constantValue;
F0_V25(["vbptr_construction_phase_dispatch / V25 constant<br/>0x4:8<br/>0x4"])
class F0_V25 constantValue;
F0_V26(["vbptr_construction_phase_dispatch / V26 constant<br/>0x8e0040:8<br/>0x8e0040"])
class F0_V26 constantValue;
F0_V27(["vbptr_construction_phase_dispatch / V27 constant<br/>0x8f0200:8<br/>0x8f0200"])
class F0_V27 constantValue;
F0_V28(["vbptr_construction_phase_dispatch / V28 constant<br/>0x0:8<br/>0x0"])
class F0_V28 constantValue;
F0_V29(["vbptr_construction_phase_dispatch / V29 constant<br/>0x8f0100:8<br/>0x8f0100"])
class F0_V29 constantValue;
F0_O1["vbptr_construction_phase_dispatch / O1 COPY<br/>ram:0xd6a000<br/>writes u_d6a100:8<br/>inputs 0x8e0000:8"]
F0_O2["vbptr_construction_phase_dispatch / O2 COPY<br/>ram:0xd6a001<br/>writes u_d6a108:8<br/>inputs u_d6a100:8"]
F0_O3["vbptr_construction_phase_dispatch / O3 COPY<br/>ram:0xd6a002<br/>writes u_d6a110:8<br/>inputs u_d6a108:8"]
F0_O4["vbptr_construction_phase_dispatch / O4 STORE<br/>ram:0xd6a003<br/>inputs 0x1:8, 0x8e0000:8, 0x8f0000:8"]
class F0_O4 loadStoreOperation;
F0_O5["vbptr_construction_phase_dispatch / O5 LOAD<br/>ram:0xd6a004<br/>writes u_d6a400:8<br/>inputs 0x1:8, 0x8e0000:8"]
class F0_O5 loadStoreOperation;
F0_O6["vbptr_construction_phase_dispatch / O6 INT_ADD<br/>ram:0xd6a005<br/>writes u_d6a408:8<br/>inputs u_d6a400:8, 0x4:8"]
F0_O7["vbptr_construction_phase_dispatch / O7 LOAD<br/>ram:0xd6a006<br/>writes u_d6a410:4<br/>inputs 0x1:8, u_d6a408:8"]
class F0_O7 loadStoreOperation;
F0_O8["vbptr_construction_phase_dispatch / O8 INT_SEXT<br/>ram:0xd6a007<br/>writes u_d6a418:8<br/>inputs u_d6a410:4"]
F0_O9["vbptr_construction_phase_dispatch / O9 INT_ADD<br/>ram:0xd6a008<br/>writes u_d6a420:8<br/>inputs u_d6a110:8, u_d6a418:8"]
F0_O10["vbptr_construction_phase_dispatch / O10 STORE<br/>ram:0xd6a009<br/>inputs 0x1:8, 0x8e0040:8, 0x8f0200:8"]
class F0_O10 loadStoreOperation;
F0_O11["vbptr_construction_phase_dispatch / O11 LOAD<br/>ram:0xd6a00a<br/>writes u_d6a428:8<br/>inputs 0x1:8, u_d6a420:8"]
class F0_O11 loadStoreOperation;
F0_O12["vbptr_construction_phase_dispatch / O12 INT_ADD<br/>ram:0xd6a00b<br/>writes u_d6a430:8<br/>inputs u_d6a428:8, 0x0:8"]
F0_O13["vbptr_construction_phase_dispatch / O13 LOAD<br/>ram:0xd6a00c<br/>writes u_d6a438:8<br/>inputs 0x1:8, u_d6a430:8"]
class F0_O13 loadStoreOperation;
F0_O15["vbptr_construction_phase_dispatch / O15 CALLIND<br/>ram:0xd6a00e<br/>inputs u_d6a438:8"]
F0_O16["vbptr_construction_phase_dispatch / O16 STORE<br/>ram:0xd6a00f<br/>inputs 0x1:8, 0x8e0000:8, 0x8f0100:8"]
class F0_O16 loadStoreOperation;
F0_O17["vbptr_construction_phase_dispatch / O17 LOAD<br/>ram:0xd6a010<br/>writes u_d6a480:8<br/>inputs 0x1:8, 0x8e0000:8"]
class F0_O17 loadStoreOperation;
F0_O18["vbptr_construction_phase_dispatch / O18 INT_ADD<br/>ram:0xd6a011<br/>writes u_d6a488:8<br/>inputs u_d6a480:8, 0x4:8"]
F0_O19["vbptr_construction_phase_dispatch / O19 LOAD<br/>ram:0xd6a012<br/>writes u_d6a490:4<br/>inputs 0x1:8, u_d6a488:8"]
class F0_O19 loadStoreOperation;
F0_O20["vbptr_construction_phase_dispatch / O20 INT_SEXT<br/>ram:0xd6a013<br/>writes u_d6a498:8<br/>inputs u_d6a490:4"]
F0_O21["vbptr_construction_phase_dispatch / O21 INT_ADD<br/>ram:0xd6a014<br/>writes u_d6a4a0:8<br/>inputs u_d6a110:8, u_d6a498:8"]
F0_O2 -->|value / def-use / must| F0_V1
F0_O3 -->|value / def-use / must| F0_V2
F0_O9 -->|value / def-use / must| F0_V3
F0_O21 -->|value / def-use / must| F0_V3
F0_O6 -->|value / def-use / must| F0_V4
F0_O7 -->|address / must| F0_V5
F0_O8 -->|value / def-use / must| F0_V6
F0_O9 -->|value / def-use / must| F0_V7
F0_O11 -->|address / must| F0_V8
F0_O12 -->|value / def-use / must| F0_V9
F0_O13 -->|address / must| F0_V10
F0_O15 -->|value / def-use / must| F0_V11
F0_O18 -->|value / def-use / must| F0_V13
F0_O19 -->|address / must| F0_V14
F0_O20 -->|value / def-use / must| F0_V15
F0_O21 -->|value / def-use / must| F0_V16
F0_O1 -->|value / def-use / must| F0_V22
F0_O4 -->|address / must| F0_V22
F0_O5 -->|address / must| F0_V22
F0_O16 -->|address / must| F0_V22
F0_O17 -->|address / must| F0_V22
F0_O4 -->|value / def-use / must| F0_V23
F0_O5 -->|value / def-use / must| F0_V23
F0_O7 -->|value / def-use / must| F0_V23
F0_O10 -->|value / def-use / must| F0_V23
F0_O11 -->|value / def-use / must| F0_V23
F0_O13 -->|value / def-use / must| F0_V23
F0_O16 -->|value / def-use / must| F0_V23
F0_O17 -->|value / def-use / must| F0_V23
F0_O19 -->|value / def-use / must| F0_V23
F0_O4 -->|value / def-use / must| F0_V24
F0_O6 -->|value / def-use / must| F0_V25
F0_O18 -->|value / def-use / must| F0_V25
F0_O10 -->|address / must| F0_V26
F0_O10 -->|value / def-use / must| F0_V27
F0_O12 -->|value / def-use / must| F0_V28
F0_O16 -->|value / def-use / must| F0_V29
F0_V1 -->|value / def-use / must| F0_O1
F0_V2 -->|value / def-use / must| F0_O2
F0_V3 -->|value / def-use / must| F0_O3
F0_O5 -->|memory contents / must| F0_O4
F0_V4 -->|value / def-use / must| F0_O5
F0_O7 -.->|memory contents / unknown| F0_O5
F0_V5 -->|value / def-use / must| F0_O6
F0_V6 -->|value / def-use / must| F0_O7
F0_V7 -->|value / def-use / must| F0_O8
F0_V8 -->|value / def-use / must| F0_O9
F0_O11 -.->|memory contents / may| F0_O10
F0_O13 -.->|memory contents / may| F0_O10
F0_V9 -->|value / def-use / must| F0_O11
F0_V10 -->|value / def-use / must| F0_O12
F0_V11 -->|value / def-use / must| F0_O13
F0_O19 -.->|memory contents / unknown| F0_O15
F0_O17 -->|memory contents / must| F0_O16
F0_V13 -->|value / def-use / must| F0_O17
F0_O19 -.->|memory contents / unknown| F0_O17
F0_V14 -->|value / def-use / must| F0_O18
F0_V15 -->|value / def-use / must| F0_O19
F0_V16 -->|value / def-use / must| F0_O20
F0_V17 -->|value / def-use / must| F0_O21
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V17_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unknown_memory_effect<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V17_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **16**; nodes: **15**; edges: **15**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V1(["vbase_derived_constructor_query / V1 SSA output<br/>u_d6c100:8<br/>def O1"])
F2_V2(["vbase_derived_constructor_query / V2 SSA output<br/>u_d6c108:4<br/>def O2"])
F2_V3(["vbase_derived_constructor_query / V3 local entry<br/>RCX"])
class F2_V3 entryPoint;
F2_O1["vbase_derived_constructor_query / O1 INT_ADD<br/>ram:0xd6c000<br/>writes u_d6c100:8<br/>inputs RCX, 0x8:8"]
F2_O2["vbase_derived_constructor_query / O2 LOAD<br/>ram:0xd6c001<br/>writes u_d6c108:4<br/>inputs 0x1:8, u_d6c100:8"]
class F2_O2 loadStoreOperation;
F0_V17(("vbptr_construction_phase_dispatch / V17 SSA output<br/>u_d6a4a0:8<br/>def O21<br/>[TRAVERSAL ORIGIN]"))
class F0_V17 traversalOrigin;
F0_V18(["vbptr_construction_phase_dispatch / V18 SSA output<br/>u_d6a4a8:8<br/>def O23"])
F0_V19(["vbptr_construction_phase_dispatch / V19 SSA output<br/>u_d6a4b0:8<br/>def O24"])
F0_V20(["vbptr_construction_phase_dispatch / V20 SSA output<br/>u_d6a4b8:8<br/>def O25"])
F0_V21(["vbptr_construction_phase_dispatch / V21 SSA output<br/>RCX<br/>def O26"])
F0_O23["vbptr_construction_phase_dispatch / O23 LOAD<br/>ram:0xd6a016<br/>writes u_d6a4a8:8<br/>inputs 0x1:8, u_d6a4a0:8"]
class F0_O23 loadStoreOperation;
F0_O24["vbptr_construction_phase_dispatch / O24 INT_ADD<br/>ram:0xd6a017<br/>writes u_d6a4b0:8<br/>inputs u_d6a4a8:8, 0x0:8"]
F0_O25["vbptr_construction_phase_dispatch / O25 LOAD<br/>ram:0xd6a018<br/>writes u_d6a4b8:8<br/>inputs 0x1:8, u_d6a4b0:8"]
class F0_O25 loadStoreOperation;
F0_O26["vbptr_construction_phase_dispatch / O26 COPY<br/>ram:0xd6a019<br/>writes RCX<br/>inputs u_d6a4a0:8"]
F0_O27["vbptr_construction_phase_dispatch / O27 CALLIND<br/>ram:0xd6a01a<br/>inputs u_d6a4b8:8"]
F2_V1 -->|address / must / call chain vbptr_construction_phase_dispatch@ram:14065664/g:1/call:14065690:0| F2_O2
F2_V3 -->|value / def-use / must / call chain vbptr_construction_phase_dispatch@ram:14065664/g:1/call:14065690:0| F2_O1
F2_O1 -->|value / def-use / must / call chain vbptr_construction_phase_dispatch@ram:14065664/g:1/call:14065690:0| F2_V1
F2_O2 -->|value / def-use / must / call chain vbptr_construction_phase_dispatch@ram:14065664/g:1/call:14065690:0| F2_V2
F0_V17 -->|address / must| F0_O23
F0_V17 -->|value / def-use / must| F0_O26
F0_V18 -->|value / def-use / must| F0_O24
F0_V19 -->|address / must| F0_O25
F0_V20 -->|value / def-use / must| F0_O27
F0_V21 -.->|call input / may / call chain vbptr_construction_phase_dispatch@ram:14065664/g:1/call:14065690:0| F2_V3
F0_O23 -->|value / def-use / must| F0_V18
F0_O24 -->|value / def-use / must| F0_V19
F0_O25 -->|value / def-use / must| F0_V20
F0_O26 -->|value / def-use / must| F0_V21
F0_O27 -.->|call input / may / call chain vbptr_construction_phase_dispatch@ram:14065664/g:1/call:14065690:0| F2_V3
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V17_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V17_FORWARD_FRONTIER_0 traversalFrontier;
```

