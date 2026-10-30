# Global DFG Integration Report: PointerTransferDepthOneHundredHonorsPathBudget

A one-hundred-hop exact pointer-value chain reaches a four-byte leaf observation when its configured path budget is sufficient. Rebuilding the same immutable Global DFG with a shorter budget retains the known prefix and emits an explicit pointer_transfer_depth frontier. A separate linked-node PHI fixture verifies that cyclic pointer provenance converges without merging distinct objects.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["pointer_transfer_depth_one_hundred<br/>ram:0x968000"])
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v24-3b3a684efbab6599a57ebcec90c770028ae46b6d671a8b53d9bedb9f5621ce2f` (epoch 1) pinned to Global DFG target revision 1. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| pointer_transfer_depth_one_hundred | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| pointer_transfer_depth_one_hundred | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| pointer_transfer_depth_one_hundred | ram:0x968000 | 1 | 103 | 106 | 0 | 1 | yes |

## Query observations

- Forward traversal from the first copied pointer follows the full-width transfer chain to the leaf address calculation and LOAD.

## Function pointer_transfer_depth_one_hundred

Entry: ram:0x968000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint32_t read_after_100_exact_pointer_transfers(void *input) {
    // Low P-code contains one hundred ordered full-width COPY operations.
    void *leaf = input;
    return *(uint32_t *)((char *)leaf + 0x20);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x968000 | 0 | COPY | u_968200:8 | RCX |
| ram:0x968001 | 0 | COPY | u_968208:8 | u_968200:8 |
| ram:0x968002 | 0 | COPY | u_968210:8 | u_968208:8 |
| ram:0x968003 | 0 | COPY | u_968218:8 | u_968210:8 |
| ram:0x968004 | 0 | COPY | u_968220:8 | u_968218:8 |
| ram:0x968005 | 0 | COPY | u_968228:8 | u_968220:8 |
| ram:0x968006 | 0 | COPY | u_968230:8 | u_968228:8 |
| ram:0x968007 | 0 | COPY | u_968238:8 | u_968230:8 |
| ram:0x968008 | 0 | COPY | u_968240:8 | u_968238:8 |
| ram:0x968009 | 0 | COPY | u_968248:8 | u_968240:8 |
| ram:0x96800a | 0 | COPY | u_968250:8 | u_968248:8 |
| ram:0x96800b | 0 | COPY | u_968258:8 | u_968250:8 |
| ram:0x96800c | 0 | COPY | u_968260:8 | u_968258:8 |
| ram:0x96800d | 0 | COPY | u_968268:8 | u_968260:8 |
| ram:0x96800e | 0 | COPY | u_968270:8 | u_968268:8 |
| ram:0x96800f | 0 | COPY | u_968278:8 | u_968270:8 |
| ram:0x968010 | 0 | COPY | u_968280:8 | u_968278:8 |
| ram:0x968011 | 0 | COPY | u_968288:8 | u_968280:8 |
| ram:0x968012 | 0 | COPY | u_968290:8 | u_968288:8 |
| ram:0x968013 | 0 | COPY | u_968298:8 | u_968290:8 |
| ram:0x968014 | 0 | COPY | u_9682a0:8 | u_968298:8 |
| ram:0x968015 | 0 | COPY | u_9682a8:8 | u_9682a0:8 |
| ram:0x968016 | 0 | COPY | u_9682b0:8 | u_9682a8:8 |
| ram:0x968017 | 0 | COPY | u_9682b8:8 | u_9682b0:8 |
| ram:0x968018 | 0 | COPY | u_9682c0:8 | u_9682b8:8 |
| ram:0x968019 | 0 | COPY | u_9682c8:8 | u_9682c0:8 |
| ram:0x96801a | 0 | COPY | u_9682d0:8 | u_9682c8:8 |
| ram:0x96801b | 0 | COPY | u_9682d8:8 | u_9682d0:8 |
| ram:0x96801c | 0 | COPY | u_9682e0:8 | u_9682d8:8 |
| ram:0x96801d | 0 | COPY | u_9682e8:8 | u_9682e0:8 |
| ram:0x96801e | 0 | COPY | u_9682f0:8 | u_9682e8:8 |
| ram:0x96801f | 0 | COPY | u_9682f8:8 | u_9682f0:8 |
| ram:0x968020 | 0 | COPY | u_968300:8 | u_9682f8:8 |
| ram:0x968021 | 0 | COPY | u_968308:8 | u_968300:8 |
| ram:0x968022 | 0 | COPY | u_968310:8 | u_968308:8 |
| ram:0x968023 | 0 | COPY | u_968318:8 | u_968310:8 |
| ram:0x968024 | 0 | COPY | u_968320:8 | u_968318:8 |
| ram:0x968025 | 0 | COPY | u_968328:8 | u_968320:8 |
| ram:0x968026 | 0 | COPY | u_968330:8 | u_968328:8 |
| ram:0x968027 | 0 | COPY | u_968338:8 | u_968330:8 |
| ram:0x968028 | 0 | COPY | u_968340:8 | u_968338:8 |
| ram:0x968029 | 0 | COPY | u_968348:8 | u_968340:8 |
| ram:0x96802a | 0 | COPY | u_968350:8 | u_968348:8 |
| ram:0x96802b | 0 | COPY | u_968358:8 | u_968350:8 |
| ram:0x96802c | 0 | COPY | u_968360:8 | u_968358:8 |
| ram:0x96802d | 0 | COPY | u_968368:8 | u_968360:8 |
| ram:0x96802e | 0 | COPY | u_968370:8 | u_968368:8 |
| ram:0x96802f | 0 | COPY | u_968378:8 | u_968370:8 |
| ram:0x968030 | 0 | COPY | u_968380:8 | u_968378:8 |
| ram:0x968031 | 0 | COPY | u_968388:8 | u_968380:8 |
| ram:0x968032 | 0 | COPY | u_968390:8 | u_968388:8 |
| ram:0x968033 | 0 | COPY | u_968398:8 | u_968390:8 |
| ram:0x968034 | 0 | COPY | u_9683a0:8 | u_968398:8 |
| ram:0x968035 | 0 | COPY | u_9683a8:8 | u_9683a0:8 |
| ram:0x968036 | 0 | COPY | u_9683b0:8 | u_9683a8:8 |
| ram:0x968037 | 0 | COPY | u_9683b8:8 | u_9683b0:8 |
| ram:0x968038 | 0 | COPY | u_9683c0:8 | u_9683b8:8 |
| ram:0x968039 | 0 | COPY | u_9683c8:8 | u_9683c0:8 |
| ram:0x96803a | 0 | COPY | u_9683d0:8 | u_9683c8:8 |
| ram:0x96803b | 0 | COPY | u_9683d8:8 | u_9683d0:8 |
| ram:0x96803c | 0 | COPY | u_9683e0:8 | u_9683d8:8 |
| ram:0x96803d | 0 | COPY | u_9683e8:8 | u_9683e0:8 |
| ram:0x96803e | 0 | COPY | u_9683f0:8 | u_9683e8:8 |
| ram:0x96803f | 0 | COPY | u_9683f8:8 | u_9683f0:8 |
| ram:0x968040 | 0 | COPY | u_968400:8 | u_9683f8:8 |
| ram:0x968041 | 0 | COPY | u_968408:8 | u_968400:8 |
| ram:0x968042 | 0 | COPY | u_968410:8 | u_968408:8 |
| ram:0x968043 | 0 | COPY | u_968418:8 | u_968410:8 |
| ram:0x968044 | 0 | COPY | u_968420:8 | u_968418:8 |
| ram:0x968045 | 0 | COPY | u_968428:8 | u_968420:8 |
| ram:0x968046 | 0 | COPY | u_968430:8 | u_968428:8 |
| ram:0x968047 | 0 | COPY | u_968438:8 | u_968430:8 |
| ram:0x968048 | 0 | COPY | u_968440:8 | u_968438:8 |
| ram:0x968049 | 0 | COPY | u_968448:8 | u_968440:8 |
| ram:0x96804a | 0 | COPY | u_968450:8 | u_968448:8 |
| ram:0x96804b | 0 | COPY | u_968458:8 | u_968450:8 |
| ram:0x96804c | 0 | COPY | u_968460:8 | u_968458:8 |
| ram:0x96804d | 0 | COPY | u_968468:8 | u_968460:8 |
| ram:0x96804e | 0 | COPY | u_968470:8 | u_968468:8 |
| ram:0x96804f | 0 | COPY | u_968478:8 | u_968470:8 |
| ram:0x968050 | 0 | COPY | u_968480:8 | u_968478:8 |
| ram:0x968051 | 0 | COPY | u_968488:8 | u_968480:8 |
| ram:0x968052 | 0 | COPY | u_968490:8 | u_968488:8 |
| ram:0x968053 | 0 | COPY | u_968498:8 | u_968490:8 |
| ram:0x968054 | 0 | COPY | u_9684a0:8 | u_968498:8 |
| ram:0x968055 | 0 | COPY | u_9684a8:8 | u_9684a0:8 |
| ram:0x968056 | 0 | COPY | u_9684b0:8 | u_9684a8:8 |
| ram:0x968057 | 0 | COPY | u_9684b8:8 | u_9684b0:8 |
| ram:0x968058 | 0 | COPY | u_9684c0:8 | u_9684b8:8 |
| ram:0x968059 | 0 | COPY | u_9684c8:8 | u_9684c0:8 |
| ram:0x96805a | 0 | COPY | u_9684d0:8 | u_9684c8:8 |
| ram:0x96805b | 0 | COPY | u_9684d8:8 | u_9684d0:8 |
| ram:0x96805c | 0 | COPY | u_9684e0:8 | u_9684d8:8 |
| ram:0x96805d | 0 | COPY | u_9684e8:8 | u_9684e0:8 |
| ram:0x96805e | 0 | COPY | u_9684f0:8 | u_9684e8:8 |
| ram:0x96805f | 0 | COPY | u_9684f8:8 | u_9684f0:8 |
| ram:0x968060 | 0 | COPY | u_968500:8 | u_9684f8:8 |
| ram:0x968061 | 0 | COPY | u_968508:8 | u_968500:8 |
| ram:0x968062 | 0 | COPY | u_968510:8 | u_968508:8 |
| ram:0x968063 | 0 | COPY | u_968518:8 | u_968510:8 |
| ram:0x968064 | 0 | INT_ADD | u_969000:8 | u_968518:8, 0x20:8 |
| ram:0x968065 | 0 | LOAD | u_969008:4 | 0x1:8, u_969000:8 |
| ram:0x968066 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x968000 … ram:0x968066\nops=103"]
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
F0_V102["V102 SSA output\nu_969008:4"]
F0_V103["V103 local entry\nRCX"]
class F0_V103 entryPoint;
F0_V104["V104 constant\n0x20:8\n0x20"]
class F0_V104 constantValue;
F0_V105["V105 constant\n0x1:8\n0x1"]
class F0_V105 constantValue;
F0_V106["V106 constant\n0x0:8\n0x0"]
class F0_V106 constantValue;
F0_O1["O1 COPY\nB1"]
F0_O2["O2 COPY\nB1"]
F0_O3["O3 COPY\nB1"]
F0_O4["O4 COPY\nB1"]
F0_O5["O5 COPY\nB1"]
F0_O6["O6 COPY\nB1"]
F0_O7["O7 COPY\nB1"]
F0_O8["O8 COPY\nB1"]
F0_O9["O9 COPY\nB1"]
F0_O10["O10 COPY\nB1"]
F0_O11["O11 COPY\nB1"]
F0_O12["O12 COPY\nB1"]
F0_O13["O13 COPY\nB1"]
F0_O14["O14 COPY\nB1"]
F0_O15["O15 COPY\nB1"]
F0_O16["O16 COPY\nB1"]
F0_O17["O17 COPY\nB1"]
F0_O18["O18 COPY\nB1"]
F0_O19["O19 COPY\nB1"]
F0_O20["O20 COPY\nB1"]
F0_O21["O21 COPY\nB1"]
F0_O22["O22 COPY\nB1"]
F0_O23["O23 COPY\nB1"]
F0_O24["O24 COPY\nB1"]
F0_O25["O25 COPY\nB1"]
F0_O26["O26 COPY\nB1"]
F0_O27["O27 COPY\nB1"]
F0_O28["O28 COPY\nB1"]
F0_O29["O29 COPY\nB1"]
F0_O30["O30 COPY\nB1"]
F0_O31["O31 COPY\nB1"]
F0_O32["O32 COPY\nB1"]
F0_O33["O33 COPY\nB1"]
F0_O34["O34 COPY\nB1"]
F0_O35["O35 COPY\nB1"]
F0_O36["O36 COPY\nB1"]
F0_O37["O37 COPY\nB1"]
F0_O38["O38 COPY\nB1"]
F0_O39["O39 COPY\nB1"]
F0_O40["O40 COPY\nB1"]
F0_O41["O41 COPY\nB1"]
F0_O42["O42 COPY\nB1"]
F0_O43["O43 COPY\nB1"]
F0_O44["O44 COPY\nB1"]
F0_O45["O45 COPY\nB1"]
F0_O46["O46 COPY\nB1"]
F0_O47["O47 COPY\nB1"]
F0_O48["O48 COPY\nB1"]
F0_O49["O49 COPY\nB1"]
F0_O50["O50 COPY\nB1"]
F0_O51["O51 COPY\nB1"]
F0_O52["O52 COPY\nB1"]
F0_O53["O53 COPY\nB1"]
F0_O54["O54 COPY\nB1"]
F0_O55["O55 COPY\nB1"]
F0_O56["O56 COPY\nB1"]
F0_O57["O57 COPY\nB1"]
F0_O58["O58 COPY\nB1"]
F0_O59["O59 COPY\nB1"]
F0_O60["O60 COPY\nB1"]
F0_O61["O61 COPY\nB1"]
F0_O62["O62 COPY\nB1"]
F0_O63["O63 COPY\nB1"]
F0_O64["O64 COPY\nB1"]
F0_O65["O65 COPY\nB1"]
F0_O66["O66 COPY\nB1"]
F0_O67["O67 COPY\nB1"]
F0_O68["O68 COPY\nB1"]
F0_O69["O69 COPY\nB1"]
F0_O70["O70 COPY\nB1"]
F0_O71["O71 COPY\nB1"]
F0_O72["O72 COPY\nB1"]
F0_O73["O73 COPY\nB1"]
F0_O74["O74 COPY\nB1"]
F0_O75["O75 COPY\nB1"]
F0_O76["O76 COPY\nB1"]
F0_O77["O77 COPY\nB1"]
F0_O78["O78 COPY\nB1"]
F0_O79["O79 COPY\nB1"]
F0_O80["O80 COPY\nB1"]
F0_O81["O81 COPY\nB1"]
F0_O82["O82 COPY\nB1"]
F0_O83["O83 COPY\nB1"]
F0_O84["O84 COPY\nB1"]
F0_O85["O85 COPY\nB1"]
F0_O86["O86 COPY\nB1"]
F0_O87["O87 COPY\nB1"]
F0_O88["O88 COPY\nB1"]
F0_O89["O89 COPY\nB1"]
F0_O90["O90 COPY\nB1"]
F0_O91["O91 COPY\nB1"]
F0_O92["O92 COPY\nB1"]
F0_O93["O93 COPY\nB1"]
F0_O94["O94 COPY\nB1"]
F0_O95["O95 COPY\nB1"]
F0_O96["O96 COPY\nB1"]
F0_O97["O97 COPY\nB1"]
F0_O98["O98 COPY\nB1"]
F0_O99["O99 COPY\nB1"]
F0_O100["O100 COPY\nB1"]
F0_O101["O101 INT_ADD\nB1"]
F0_O102["O102 LOAD\nB1"]
class F0_O102 loadStoreOperation;
F0_O103["O103 RETURN\nB1"]
F0_V103 -->|input 0| F0_O1
F0_O1 -->|writes u_968200:8 / input 0| F0_O2
F0_O2 -->|writes u_968208:8 / input 0| F0_O3
F0_O3 -->|writes u_968210:8 / input 0| F0_O4
F0_O4 -->|writes u_968218:8 / input 0| F0_O5
F0_O5 -->|writes u_968220:8 / input 0| F0_O6
F0_O6 -->|writes u_968228:8 / input 0| F0_O7
F0_O7 -->|writes u_968230:8 / input 0| F0_O8
F0_O8 -->|writes u_968238:8 / input 0| F0_O9
F0_O9 -->|writes u_968240:8 / input 0| F0_O10
F0_O10 -->|writes u_968248:8 / input 0| F0_O11
F0_O11 -->|writes u_968250:8 / input 0| F0_O12
F0_O12 -->|writes u_968258:8 / input 0| F0_O13
F0_O13 -->|writes u_968260:8 / input 0| F0_O14
F0_O14 -->|writes u_968268:8 / input 0| F0_O15
F0_O15 -->|writes u_968270:8 / input 0| F0_O16
F0_O16 -->|writes u_968278:8 / input 0| F0_O17
F0_O17 -->|writes u_968280:8 / input 0| F0_O18
F0_O18 -->|writes u_968288:8 / input 0| F0_O19
F0_O19 -->|writes u_968290:8 / input 0| F0_O20
F0_O20 -->|writes u_968298:8 / input 0| F0_O21
F0_O21 -->|writes u_9682a0:8 / input 0| F0_O22
F0_O22 -->|writes u_9682a8:8 / input 0| F0_O23
F0_O23 -->|writes u_9682b0:8 / input 0| F0_O24
F0_O24 -->|writes u_9682b8:8 / input 0| F0_O25
F0_O25 -->|writes u_9682c0:8 / input 0| F0_O26
F0_O26 -->|writes u_9682c8:8 / input 0| F0_O27
F0_O27 -->|writes u_9682d0:8 / input 0| F0_O28
F0_O28 -->|writes u_9682d8:8 / input 0| F0_O29
F0_O29 -->|writes u_9682e0:8 / input 0| F0_O30
F0_O30 -->|writes u_9682e8:8 / input 0| F0_O31
F0_O31 -->|writes u_9682f0:8 / input 0| F0_O32
F0_O32 -->|writes u_9682f8:8 / input 0| F0_O33
F0_O33 -->|writes u_968300:8 / input 0| F0_O34
F0_O34 -->|writes u_968308:8 / input 0| F0_O35
F0_O35 -->|writes u_968310:8 / input 0| F0_O36
F0_O36 -->|writes u_968318:8 / input 0| F0_O37
F0_O37 -->|writes u_968320:8 / input 0| F0_O38
F0_O38 -->|writes u_968328:8 / input 0| F0_O39
F0_O39 -->|writes u_968330:8 / input 0| F0_O40
F0_O40 -->|writes u_968338:8 / input 0| F0_O41
F0_O41 -->|writes u_968340:8 / input 0| F0_O42
F0_O42 -->|writes u_968348:8 / input 0| F0_O43
F0_O43 -->|writes u_968350:8 / input 0| F0_O44
F0_O44 -->|writes u_968358:8 / input 0| F0_O45
F0_O45 -->|writes u_968360:8 / input 0| F0_O46
F0_O46 -->|writes u_968368:8 / input 0| F0_O47
F0_O47 -->|writes u_968370:8 / input 0| F0_O48
F0_O48 -->|writes u_968378:8 / input 0| F0_O49
F0_O49 -->|writes u_968380:8 / input 0| F0_O50
F0_O50 -->|writes u_968388:8 / input 0| F0_O51
F0_O51 -->|writes u_968390:8 / input 0| F0_O52
F0_O52 -->|writes u_968398:8 / input 0| F0_O53
F0_O53 -->|writes u_9683a0:8 / input 0| F0_O54
F0_O54 -->|writes u_9683a8:8 / input 0| F0_O55
F0_O55 -->|writes u_9683b0:8 / input 0| F0_O56
F0_O56 -->|writes u_9683b8:8 / input 0| F0_O57
F0_O57 -->|writes u_9683c0:8 / input 0| F0_O58
F0_O58 -->|writes u_9683c8:8 / input 0| F0_O59
F0_O59 -->|writes u_9683d0:8 / input 0| F0_O60
F0_O60 -->|writes u_9683d8:8 / input 0| F0_O61
F0_O61 -->|writes u_9683e0:8 / input 0| F0_O62
F0_O62 -->|writes u_9683e8:8 / input 0| F0_O63
F0_O63 -->|writes u_9683f0:8 / input 0| F0_O64
F0_O64 -->|writes u_9683f8:8 / input 0| F0_O65
F0_O65 -->|writes u_968400:8 / input 0| F0_O66
F0_O66 -->|writes u_968408:8 / input 0| F0_O67
F0_O67 -->|writes u_968410:8 / input 0| F0_O68
F0_O68 -->|writes u_968418:8 / input 0| F0_O69
F0_O69 -->|writes u_968420:8 / input 0| F0_O70
F0_O70 -->|writes u_968428:8 / input 0| F0_O71
F0_O71 -->|writes u_968430:8 / input 0| F0_O72
F0_O72 -->|writes u_968438:8 / input 0| F0_O73
F0_O73 -->|writes u_968440:8 / input 0| F0_O74
F0_O74 -->|writes u_968448:8 / input 0| F0_O75
F0_O75 -->|writes u_968450:8 / input 0| F0_O76
F0_O76 -->|writes u_968458:8 / input 0| F0_O77
F0_O77 -->|writes u_968460:8 / input 0| F0_O78
F0_O78 -->|writes u_968468:8 / input 0| F0_O79
F0_O79 -->|writes u_968470:8 / input 0| F0_O80
F0_O80 -->|writes u_968478:8 / input 0| F0_O81
F0_O81 -->|writes u_968480:8 / input 0| F0_O82
F0_O82 -->|writes u_968488:8 / input 0| F0_O83
F0_O83 -->|writes u_968490:8 / input 0| F0_O84
F0_O84 -->|writes u_968498:8 / input 0| F0_O85
F0_O85 -->|writes u_9684a0:8 / input 0| F0_O86
F0_O86 -->|writes u_9684a8:8 / input 0| F0_O87
F0_O87 -->|writes u_9684b0:8 / input 0| F0_O88
F0_O88 -->|writes u_9684b8:8 / input 0| F0_O89
F0_O89 -->|writes u_9684c0:8 / input 0| F0_O90
F0_O90 -->|writes u_9684c8:8 / input 0| F0_O91
F0_O91 -->|writes u_9684d0:8 / input 0| F0_O92
F0_O92 -->|writes u_9684d8:8 / input 0| F0_O93
F0_O93 -->|writes u_9684e0:8 / input 0| F0_O94
F0_O94 -->|writes u_9684e8:8 / input 0| F0_O95
F0_O95 -->|writes u_9684f0:8 / input 0| F0_O96
F0_O96 -->|writes u_9684f8:8 / input 0| F0_O97
F0_O97 -->|writes u_968500:8 / input 0| F0_O98
F0_O98 -->|writes u_968508:8 / input 0| F0_O99
F0_O99 -->|writes u_968510:8 / input 0| F0_O100
F0_O100 -->|writes u_968518:8 / input 0| F0_O101
F0_V104 -->|input 1| F0_O101
F0_V105 -->|input 0| F0_O102
F0_O101 -->|writes u_969000:8 / input 1| F0_O102
F0_O102 -->|writes u_969008:4| F0_V102
F0_V106 -->|input 0| F0_O103
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x968000 + 0 | COPY | V103 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x968001 + 0 | COPY | V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x968002 + 0 | COPY | V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x968003 + 0 | COPY | V3 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x968004 + 0 | COPY | V4 | V5 | true | exact under CFG |
| O6 | B1 | ram:0x968005 + 0 | COPY | V5 | V6 | true | exact under CFG |
| O7 | B1 | ram:0x968006 + 0 | COPY | V6 | V7 | true | exact under CFG |
| O8 | B1 | ram:0x968007 + 0 | COPY | V7 | V8 | true | exact under CFG |
| O9 | B1 | ram:0x968008 + 0 | COPY | V8 | V9 | true | exact under CFG |
| O10 | B1 | ram:0x968009 + 0 | COPY | V9 | V10 | true | exact under CFG |
| O11 | B1 | ram:0x96800a + 0 | COPY | V10 | V11 | true | exact under CFG |
| O12 | B1 | ram:0x96800b + 0 | COPY | V11 | V12 | true | exact under CFG |
| O13 | B1 | ram:0x96800c + 0 | COPY | V12 | V13 | true | exact under CFG |
| O14 | B1 | ram:0x96800d + 0 | COPY | V13 | V14 | true | exact under CFG |
| O15 | B1 | ram:0x96800e + 0 | COPY | V14 | V15 | true | exact under CFG |
| O16 | B1 | ram:0x96800f + 0 | COPY | V15 | V16 | true | exact under CFG |
| O17 | B1 | ram:0x968010 + 0 | COPY | V16 | V17 | true | exact under CFG |
| O18 | B1 | ram:0x968011 + 0 | COPY | V17 | V18 | true | exact under CFG |
| O19 | B1 | ram:0x968012 + 0 | COPY | V18 | V19 | true | exact under CFG |
| O20 | B1 | ram:0x968013 + 0 | COPY | V19 | V20 | true | exact under CFG |
| O21 | B1 | ram:0x968014 + 0 | COPY | V20 | V21 | true | exact under CFG |
| O22 | B1 | ram:0x968015 + 0 | COPY | V21 | V22 | true | exact under CFG |
| O23 | B1 | ram:0x968016 + 0 | COPY | V22 | V23 | true | exact under CFG |
| O24 | B1 | ram:0x968017 + 0 | COPY | V23 | V24 | true | exact under CFG |
| O25 | B1 | ram:0x968018 + 0 | COPY | V24 | V25 | true | exact under CFG |
| O26 | B1 | ram:0x968019 + 0 | COPY | V25 | V26 | true | exact under CFG |
| O27 | B1 | ram:0x96801a + 0 | COPY | V26 | V27 | true | exact under CFG |
| O28 | B1 | ram:0x96801b + 0 | COPY | V27 | V28 | true | exact under CFG |
| O29 | B1 | ram:0x96801c + 0 | COPY | V28 | V29 | true | exact under CFG |
| O30 | B1 | ram:0x96801d + 0 | COPY | V29 | V30 | true | exact under CFG |
| O31 | B1 | ram:0x96801e + 0 | COPY | V30 | V31 | true | exact under CFG |
| O32 | B1 | ram:0x96801f + 0 | COPY | V31 | V32 | true | exact under CFG |
| O33 | B1 | ram:0x968020 + 0 | COPY | V32 | V33 | true | exact under CFG |
| O34 | B1 | ram:0x968021 + 0 | COPY | V33 | V34 | true | exact under CFG |
| O35 | B1 | ram:0x968022 + 0 | COPY | V34 | V35 | true | exact under CFG |
| O36 | B1 | ram:0x968023 + 0 | COPY | V35 | V36 | true | exact under CFG |
| O37 | B1 | ram:0x968024 + 0 | COPY | V36 | V37 | true | exact under CFG |
| O38 | B1 | ram:0x968025 + 0 | COPY | V37 | V38 | true | exact under CFG |
| O39 | B1 | ram:0x968026 + 0 | COPY | V38 | V39 | true | exact under CFG |
| O40 | B1 | ram:0x968027 + 0 | COPY | V39 | V40 | true | exact under CFG |
| O41 | B1 | ram:0x968028 + 0 | COPY | V40 | V41 | true | exact under CFG |
| O42 | B1 | ram:0x968029 + 0 | COPY | V41 | V42 | true | exact under CFG |
| O43 | B1 | ram:0x96802a + 0 | COPY | V42 | V43 | true | exact under CFG |
| O44 | B1 | ram:0x96802b + 0 | COPY | V43 | V44 | true | exact under CFG |
| O45 | B1 | ram:0x96802c + 0 | COPY | V44 | V45 | true | exact under CFG |
| O46 | B1 | ram:0x96802d + 0 | COPY | V45 | V46 | true | exact under CFG |
| O47 | B1 | ram:0x96802e + 0 | COPY | V46 | V47 | true | exact under CFG |
| O48 | B1 | ram:0x96802f + 0 | COPY | V47 | V48 | true | exact under CFG |
| O49 | B1 | ram:0x968030 + 0 | COPY | V48 | V49 | true | exact under CFG |
| O50 | B1 | ram:0x968031 + 0 | COPY | V49 | V50 | true | exact under CFG |
| O51 | B1 | ram:0x968032 + 0 | COPY | V50 | V51 | true | exact under CFG |
| O52 | B1 | ram:0x968033 + 0 | COPY | V51 | V52 | true | exact under CFG |
| O53 | B1 | ram:0x968034 + 0 | COPY | V52 | V53 | true | exact under CFG |
| O54 | B1 | ram:0x968035 + 0 | COPY | V53 | V54 | true | exact under CFG |
| O55 | B1 | ram:0x968036 + 0 | COPY | V54 | V55 | true | exact under CFG |
| O56 | B1 | ram:0x968037 + 0 | COPY | V55 | V56 | true | exact under CFG |
| O57 | B1 | ram:0x968038 + 0 | COPY | V56 | V57 | true | exact under CFG |
| O58 | B1 | ram:0x968039 + 0 | COPY | V57 | V58 | true | exact under CFG |
| O59 | B1 | ram:0x96803a + 0 | COPY | V58 | V59 | true | exact under CFG |
| O60 | B1 | ram:0x96803b + 0 | COPY | V59 | V60 | true | exact under CFG |
| O61 | B1 | ram:0x96803c + 0 | COPY | V60 | V61 | true | exact under CFG |
| O62 | B1 | ram:0x96803d + 0 | COPY | V61 | V62 | true | exact under CFG |
| O63 | B1 | ram:0x96803e + 0 | COPY | V62 | V63 | true | exact under CFG |
| O64 | B1 | ram:0x96803f + 0 | COPY | V63 | V64 | true | exact under CFG |
| O65 | B1 | ram:0x968040 + 0 | COPY | V64 | V65 | true | exact under CFG |
| O66 | B1 | ram:0x968041 + 0 | COPY | V65 | V66 | true | exact under CFG |
| O67 | B1 | ram:0x968042 + 0 | COPY | V66 | V67 | true | exact under CFG |
| O68 | B1 | ram:0x968043 + 0 | COPY | V67 | V68 | true | exact under CFG |
| O69 | B1 | ram:0x968044 + 0 | COPY | V68 | V69 | true | exact under CFG |
| O70 | B1 | ram:0x968045 + 0 | COPY | V69 | V70 | true | exact under CFG |
| O71 | B1 | ram:0x968046 + 0 | COPY | V70 | V71 | true | exact under CFG |
| O72 | B1 | ram:0x968047 + 0 | COPY | V71 | V72 | true | exact under CFG |
| O73 | B1 | ram:0x968048 + 0 | COPY | V72 | V73 | true | exact under CFG |
| O74 | B1 | ram:0x968049 + 0 | COPY | V73 | V74 | true | exact under CFG |
| O75 | B1 | ram:0x96804a + 0 | COPY | V74 | V75 | true | exact under CFG |
| O76 | B1 | ram:0x96804b + 0 | COPY | V75 | V76 | true | exact under CFG |
| O77 | B1 | ram:0x96804c + 0 | COPY | V76 | V77 | true | exact under CFG |
| O78 | B1 | ram:0x96804d + 0 | COPY | V77 | V78 | true | exact under CFG |
| O79 | B1 | ram:0x96804e + 0 | COPY | V78 | V79 | true | exact under CFG |
| O80 | B1 | ram:0x96804f + 0 | COPY | V79 | V80 | true | exact under CFG |
| O81 | B1 | ram:0x968050 + 0 | COPY | V80 | V81 | true | exact under CFG |
| O82 | B1 | ram:0x968051 + 0 | COPY | V81 | V82 | true | exact under CFG |
| O83 | B1 | ram:0x968052 + 0 | COPY | V82 | V83 | true | exact under CFG |
| O84 | B1 | ram:0x968053 + 0 | COPY | V83 | V84 | true | exact under CFG |
| O85 | B1 | ram:0x968054 + 0 | COPY | V84 | V85 | true | exact under CFG |
| O86 | B1 | ram:0x968055 + 0 | COPY | V85 | V86 | true | exact under CFG |
| O87 | B1 | ram:0x968056 + 0 | COPY | V86 | V87 | true | exact under CFG |
| O88 | B1 | ram:0x968057 + 0 | COPY | V87 | V88 | true | exact under CFG |
| O89 | B1 | ram:0x968058 + 0 | COPY | V88 | V89 | true | exact under CFG |
| O90 | B1 | ram:0x968059 + 0 | COPY | V89 | V90 | true | exact under CFG |
| O91 | B1 | ram:0x96805a + 0 | COPY | V90 | V91 | true | exact under CFG |
| O92 | B1 | ram:0x96805b + 0 | COPY | V91 | V92 | true | exact under CFG |
| O93 | B1 | ram:0x96805c + 0 | COPY | V92 | V93 | true | exact under CFG |
| O94 | B1 | ram:0x96805d + 0 | COPY | V93 | V94 | true | exact under CFG |
| O95 | B1 | ram:0x96805e + 0 | COPY | V94 | V95 | true | exact under CFG |
| O96 | B1 | ram:0x96805f + 0 | COPY | V95 | V96 | true | exact under CFG |
| O97 | B1 | ram:0x968060 + 0 | COPY | V96 | V97 | true | exact under CFG |
| O98 | B1 | ram:0x968061 + 0 | COPY | V97 | V98 | true | exact under CFG |
| O99 | B1 | ram:0x968062 + 0 | COPY | V98 | V99 | true | exact under CFG |
| O100 | B1 | ram:0x968063 + 0 | COPY | V99 | V100 | true | exact under CFG |
| O101 | B1 | ram:0x968064 + 0 | INT_ADD | V100, V104 | V101 | true | exact under CFG |
| O102 | B1 | ram:0x968065 + 0 | LOAD | V105, V101 | V102 | true | exact under CFG |
| O103 | B1 | ram:0x968066 + 0 | RETURN | V106 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_968200:8 | O1 | — |  | yes |
| V2 | SSA output | u_968208:8 | O2 | — |  | yes |
| V3 | SSA output | u_968210:8 | O3 | — |  | yes |
| V4 | SSA output | u_968218:8 | O4 | — |  | yes |
| V5 | SSA output | u_968220:8 | O5 | — |  | yes |
| V6 | SSA output | u_968228:8 | O6 | — |  | yes |
| V7 | SSA output | u_968230:8 | O7 | — |  | yes |
| V8 | SSA output | u_968238:8 | O8 | — |  | yes |
| V9 | SSA output | u_968240:8 | O9 | — |  | yes |
| V10 | SSA output | u_968248:8 | O10 | — |  | yes |
| V11 | SSA output | u_968250:8 | O11 | — |  | yes |
| V12 | SSA output | u_968258:8 | O12 | — |  | yes |
| V13 | SSA output | u_968260:8 | O13 | — |  | yes |
| V14 | SSA output | u_968268:8 | O14 | — |  | yes |
| V15 | SSA output | u_968270:8 | O15 | — |  | yes |
| V16 | SSA output | u_968278:8 | O16 | — |  | yes |
| V17 | SSA output | u_968280:8 | O17 | — |  | yes |
| V18 | SSA output | u_968288:8 | O18 | — |  | yes |
| V19 | SSA output | u_968290:8 | O19 | — |  | yes |
| V20 | SSA output | u_968298:8 | O20 | — |  | yes |
| V21 | SSA output | u_9682a0:8 | O21 | — |  | yes |
| V22 | SSA output | u_9682a8:8 | O22 | — |  | yes |
| V23 | SSA output | u_9682b0:8 | O23 | — |  | yes |
| V24 | SSA output | u_9682b8:8 | O24 | — |  | yes |
| V25 | SSA output | u_9682c0:8 | O25 | — |  | yes |
| V26 | SSA output | u_9682c8:8 | O26 | — |  | yes |
| V27 | SSA output | u_9682d0:8 | O27 | — |  | yes |
| V28 | SSA output | u_9682d8:8 | O28 | — |  | yes |
| V29 | SSA output | u_9682e0:8 | O29 | — |  | yes |
| V30 | SSA output | u_9682e8:8 | O30 | — |  | yes |
| V31 | SSA output | u_9682f0:8 | O31 | — |  | yes |
| V32 | SSA output | u_9682f8:8 | O32 | — |  | yes |
| V33 | SSA output | u_968300:8 | O33 | — |  | yes |
| V34 | SSA output | u_968308:8 | O34 | — |  | yes |
| V35 | SSA output | u_968310:8 | O35 | — |  | yes |
| V36 | SSA output | u_968318:8 | O36 | — |  | yes |
| V37 | SSA output | u_968320:8 | O37 | — |  | yes |
| V38 | SSA output | u_968328:8 | O38 | — |  | yes |
| V39 | SSA output | u_968330:8 | O39 | — |  | yes |
| V40 | SSA output | u_968338:8 | O40 | — |  | yes |
| V41 | SSA output | u_968340:8 | O41 | — |  | yes |
| V42 | SSA output | u_968348:8 | O42 | — |  | yes |
| V43 | SSA output | u_968350:8 | O43 | — |  | yes |
| V44 | SSA output | u_968358:8 | O44 | — |  | yes |
| V45 | SSA output | u_968360:8 | O45 | — |  | yes |
| V46 | SSA output | u_968368:8 | O46 | — |  | yes |
| V47 | SSA output | u_968370:8 | O47 | — |  | yes |
| V48 | SSA output | u_968378:8 | O48 | — |  | yes |
| V49 | SSA output | u_968380:8 | O49 | — |  | yes |
| V50 | SSA output | u_968388:8 | O50 | — |  | yes |
| V51 | SSA output | u_968390:8 | O51 | — |  | yes |
| V52 | SSA output | u_968398:8 | O52 | — |  | yes |
| V53 | SSA output | u_9683a0:8 | O53 | — |  | yes |
| V54 | SSA output | u_9683a8:8 | O54 | — |  | yes |
| V55 | SSA output | u_9683b0:8 | O55 | — |  | yes |
| V56 | SSA output | u_9683b8:8 | O56 | — |  | yes |
| V57 | SSA output | u_9683c0:8 | O57 | — |  | yes |
| V58 | SSA output | u_9683c8:8 | O58 | — |  | yes |
| V59 | SSA output | u_9683d0:8 | O59 | — |  | yes |
| V60 | SSA output | u_9683d8:8 | O60 | — |  | yes |
| V61 | SSA output | u_9683e0:8 | O61 | — |  | yes |
| V62 | SSA output | u_9683e8:8 | O62 | — |  | yes |
| V63 | SSA output | u_9683f0:8 | O63 | — |  | yes |
| V64 | SSA output | u_9683f8:8 | O64 | — |  | yes |
| V65 | SSA output | u_968400:8 | O65 | — |  | yes |
| V66 | SSA output | u_968408:8 | O66 | — |  | yes |
| V67 | SSA output | u_968410:8 | O67 | — |  | yes |
| V68 | SSA output | u_968418:8 | O68 | — |  | yes |
| V69 | SSA output | u_968420:8 | O69 | — |  | yes |
| V70 | SSA output | u_968428:8 | O70 | — |  | yes |
| V71 | SSA output | u_968430:8 | O71 | — |  | yes |
| V72 | SSA output | u_968438:8 | O72 | — |  | yes |
| V73 | SSA output | u_968440:8 | O73 | — |  | yes |
| V74 | SSA output | u_968448:8 | O74 | — |  | yes |
| V75 | SSA output | u_968450:8 | O75 | — |  | yes |
| V76 | SSA output | u_968458:8 | O76 | — |  | yes |
| V77 | SSA output | u_968460:8 | O77 | — |  | yes |
| V78 | SSA output | u_968468:8 | O78 | — |  | yes |
| V79 | SSA output | u_968470:8 | O79 | — |  | yes |
| V80 | SSA output | u_968478:8 | O80 | — |  | yes |
| V81 | SSA output | u_968480:8 | O81 | — |  | yes |
| V82 | SSA output | u_968488:8 | O82 | — |  | yes |
| V83 | SSA output | u_968490:8 | O83 | — |  | yes |
| V84 | SSA output | u_968498:8 | O84 | — |  | yes |
| V85 | SSA output | u_9684a0:8 | O85 | — |  | yes |
| V86 | SSA output | u_9684a8:8 | O86 | — |  | yes |
| V87 | SSA output | u_9684b0:8 | O87 | — |  | yes |
| V88 | SSA output | u_9684b8:8 | O88 | — |  | yes |
| V89 | SSA output | u_9684c0:8 | O89 | — |  | yes |
| V90 | SSA output | u_9684c8:8 | O90 | — |  | yes |
| V91 | SSA output | u_9684d0:8 | O91 | — |  | yes |
| V92 | SSA output | u_9684d8:8 | O92 | — |  | yes |
| V93 | SSA output | u_9684e0:8 | O93 | — |  | yes |
| V94 | SSA output | u_9684e8:8 | O94 | — |  | yes |
| V95 | SSA output | u_9684f0:8 | O95 | — |  | yes |
| V96 | SSA output | u_9684f8:8 | O96 | — |  | yes |
| V97 | SSA output | u_968500:8 | O97 | — |  | yes |
| V98 | SSA output | u_968508:8 | O98 | — |  | yes |
| V99 | SSA output | u_968510:8 | O99 | — |  | yes |
| V100 | SSA output | u_968518:8 | O100 | — |  | yes |
| V101 | SSA output | u_969000:8 | O101 | — |  | yes |
| V102 | SSA output | u_969008:4 | O102 | — |  | yes |
| V103 | local entry | RCX | — | — |  | yes |
| V104 | constant | 0x20:8 | — | 0x20 |  | yes |
| V105 | constant | 0x1:8 | — | 0x1 |  | yes |
| V106 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 COPY input[0] | V103 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 COPY input[0] | V1 | u_968200:8 |
| RCX (register offset 0x8, 8 bytes) | O3 COPY input[0] | V2 | u_968208:8 |
| RCX (register offset 0x8, 8 bytes) | O4 COPY input[0] | V3 | u_968210:8 |
| RCX (register offset 0x8, 8 bytes) | O5 COPY input[0] | V4 | u_968218:8 |
| RCX (register offset 0x8, 8 bytes) | O6 COPY input[0] | V5 | u_968220:8 |
| RCX (register offset 0x8, 8 bytes) | O7 COPY input[0] | V6 | u_968228:8 |
| RCX (register offset 0x8, 8 bytes) | O8 COPY input[0] | V7 | u_968230:8 |
| RCX (register offset 0x8, 8 bytes) | O9 COPY input[0] | V8 | u_968238:8 |
| RCX (register offset 0x8, 8 bytes) | O10 COPY input[0] | V9 | u_968240:8 |
| RCX (register offset 0x8, 8 bytes) | O11 COPY input[0] | V10 | u_968248:8 |
| RCX (register offset 0x8, 8 bytes) | O12 COPY input[0] | V11 | u_968250:8 |
| RCX (register offset 0x8, 8 bytes) | O13 COPY input[0] | V12 | u_968258:8 |
| RCX (register offset 0x8, 8 bytes) | O14 COPY input[0] | V13 | u_968260:8 |
| RCX (register offset 0x8, 8 bytes) | O15 COPY input[0] | V14 | u_968268:8 |
| RCX (register offset 0x8, 8 bytes) | O16 COPY input[0] | V15 | u_968270:8 |
| RCX (register offset 0x8, 8 bytes) | O17 COPY input[0] | V16 | u_968278:8 |
| RCX (register offset 0x8, 8 bytes) | O18 COPY input[0] | V17 | u_968280:8 |
| RCX (register offset 0x8, 8 bytes) | O19 COPY input[0] | V18 | u_968288:8 |
| RCX (register offset 0x8, 8 bytes) | O20 COPY input[0] | V19 | u_968290:8 |
| RCX (register offset 0x8, 8 bytes) | O21 COPY input[0] | V20 | u_968298:8 |
| RCX (register offset 0x8, 8 bytes) | O22 COPY input[0] | V21 | u_9682a0:8 |
| RCX (register offset 0x8, 8 bytes) | O23 COPY input[0] | V22 | u_9682a8:8 |
| RCX (register offset 0x8, 8 bytes) | O24 COPY input[0] | V23 | u_9682b0:8 |
| RCX (register offset 0x8, 8 bytes) | O25 COPY input[0] | V24 | u_9682b8:8 |
| RCX (register offset 0x8, 8 bytes) | O26 COPY input[0] | V25 | u_9682c0:8 |
| RCX (register offset 0x8, 8 bytes) | O27 COPY input[0] | V26 | u_9682c8:8 |
| RCX (register offset 0x8, 8 bytes) | O28 COPY input[0] | V27 | u_9682d0:8 |
| RCX (register offset 0x8, 8 bytes) | O29 COPY input[0] | V28 | u_9682d8:8 |
| RCX (register offset 0x8, 8 bytes) | O30 COPY input[0] | V29 | u_9682e0:8 |
| RCX (register offset 0x8, 8 bytes) | O31 COPY input[0] | V30 | u_9682e8:8 |
| RCX (register offset 0x8, 8 bytes) | O32 COPY input[0] | V31 | u_9682f0:8 |
| RCX (register offset 0x8, 8 bytes) | O33 COPY input[0] | V32 | u_9682f8:8 |
| RCX (register offset 0x8, 8 bytes) | O34 COPY input[0] | V33 | u_968300:8 |
| RCX (register offset 0x8, 8 bytes) | O35 COPY input[0] | V34 | u_968308:8 |
| RCX (register offset 0x8, 8 bytes) | O36 COPY input[0] | V35 | u_968310:8 |
| RCX (register offset 0x8, 8 bytes) | O37 COPY input[0] | V36 | u_968318:8 |
| RCX (register offset 0x8, 8 bytes) | O38 COPY input[0] | V37 | u_968320:8 |
| RCX (register offset 0x8, 8 bytes) | O39 COPY input[0] | V38 | u_968328:8 |
| RCX (register offset 0x8, 8 bytes) | O40 COPY input[0] | V39 | u_968330:8 |
| RCX (register offset 0x8, 8 bytes) | O41 COPY input[0] | V40 | u_968338:8 |
| RCX (register offset 0x8, 8 bytes) | O42 COPY input[0] | V41 | u_968340:8 |
| RCX (register offset 0x8, 8 bytes) | O43 COPY input[0] | V42 | u_968348:8 |
| RCX (register offset 0x8, 8 bytes) | O44 COPY input[0] | V43 | u_968350:8 |
| RCX (register offset 0x8, 8 bytes) | O45 COPY input[0] | V44 | u_968358:8 |
| RCX (register offset 0x8, 8 bytes) | O46 COPY input[0] | V45 | u_968360:8 |
| RCX (register offset 0x8, 8 bytes) | O47 COPY input[0] | V46 | u_968368:8 |
| RCX (register offset 0x8, 8 bytes) | O48 COPY input[0] | V47 | u_968370:8 |
| RCX (register offset 0x8, 8 bytes) | O49 COPY input[0] | V48 | u_968378:8 |
| RCX (register offset 0x8, 8 bytes) | O50 COPY input[0] | V49 | u_968380:8 |
| RCX (register offset 0x8, 8 bytes) | O51 COPY input[0] | V50 | u_968388:8 |
| RCX (register offset 0x8, 8 bytes) | O52 COPY input[0] | V51 | u_968390:8 |
| RCX (register offset 0x8, 8 bytes) | O53 COPY input[0] | V52 | u_968398:8 |
| RCX (register offset 0x8, 8 bytes) | O54 COPY input[0] | V53 | u_9683a0:8 |
| RCX (register offset 0x8, 8 bytes) | O55 COPY input[0] | V54 | u_9683a8:8 |
| RCX (register offset 0x8, 8 bytes) | O56 COPY input[0] | V55 | u_9683b0:8 |
| RCX (register offset 0x8, 8 bytes) | O57 COPY input[0] | V56 | u_9683b8:8 |
| RCX (register offset 0x8, 8 bytes) | O58 COPY input[0] | V57 | u_9683c0:8 |
| RCX (register offset 0x8, 8 bytes) | O59 COPY input[0] | V58 | u_9683c8:8 |
| RCX (register offset 0x8, 8 bytes) | O60 COPY input[0] | V59 | u_9683d0:8 |
| RCX (register offset 0x8, 8 bytes) | O61 COPY input[0] | V60 | u_9683d8:8 |
| RCX (register offset 0x8, 8 bytes) | O62 COPY input[0] | V61 | u_9683e0:8 |
| RCX (register offset 0x8, 8 bytes) | O63 COPY input[0] | V62 | u_9683e8:8 |
| RCX (register offset 0x8, 8 bytes) | O64 COPY input[0] | V63 | u_9683f0:8 |
| RCX (register offset 0x8, 8 bytes) | O65 COPY input[0] | V64 | u_9683f8:8 |
| RCX (register offset 0x8, 8 bytes) | O66 COPY input[0] | V65 | u_968400:8 |
| RCX (register offset 0x8, 8 bytes) | O67 COPY input[0] | V66 | u_968408:8 |
| RCX (register offset 0x8, 8 bytes) | O68 COPY input[0] | V67 | u_968410:8 |
| RCX (register offset 0x8, 8 bytes) | O69 COPY input[0] | V68 | u_968418:8 |
| RCX (register offset 0x8, 8 bytes) | O70 COPY input[0] | V69 | u_968420:8 |
| RCX (register offset 0x8, 8 bytes) | O71 COPY input[0] | V70 | u_968428:8 |
| RCX (register offset 0x8, 8 bytes) | O72 COPY input[0] | V71 | u_968430:8 |
| RCX (register offset 0x8, 8 bytes) | O73 COPY input[0] | V72 | u_968438:8 |
| RCX (register offset 0x8, 8 bytes) | O74 COPY input[0] | V73 | u_968440:8 |
| RCX (register offset 0x8, 8 bytes) | O75 COPY input[0] | V74 | u_968448:8 |
| RCX (register offset 0x8, 8 bytes) | O76 COPY input[0] | V75 | u_968450:8 |
| RCX (register offset 0x8, 8 bytes) | O77 COPY input[0] | V76 | u_968458:8 |
| RCX (register offset 0x8, 8 bytes) | O78 COPY input[0] | V77 | u_968460:8 |
| RCX (register offset 0x8, 8 bytes) | O79 COPY input[0] | V78 | u_968468:8 |
| RCX (register offset 0x8, 8 bytes) | O80 COPY input[0] | V79 | u_968470:8 |
| RCX (register offset 0x8, 8 bytes) | O81 COPY input[0] | V80 | u_968478:8 |
| RCX (register offset 0x8, 8 bytes) | O82 COPY input[0] | V81 | u_968480:8 |
| RCX (register offset 0x8, 8 bytes) | O83 COPY input[0] | V82 | u_968488:8 |
| RCX (register offset 0x8, 8 bytes) | O84 COPY input[0] | V83 | u_968490:8 |
| RCX (register offset 0x8, 8 bytes) | O85 COPY input[0] | V84 | u_968498:8 |
| RCX (register offset 0x8, 8 bytes) | O86 COPY input[0] | V85 | u_9684a0:8 |
| RCX (register offset 0x8, 8 bytes) | O87 COPY input[0] | V86 | u_9684a8:8 |
| RCX (register offset 0x8, 8 bytes) | O88 COPY input[0] | V87 | u_9684b0:8 |
| RCX (register offset 0x8, 8 bytes) | O89 COPY input[0] | V88 | u_9684b8:8 |
| RCX (register offset 0x8, 8 bytes) | O90 COPY input[0] | V89 | u_9684c0:8 |
| RCX (register offset 0x8, 8 bytes) | O91 COPY input[0] | V90 | u_9684c8:8 |
| RCX (register offset 0x8, 8 bytes) | O92 COPY input[0] | V91 | u_9684d0:8 |
| RCX (register offset 0x8, 8 bytes) | O93 COPY input[0] | V92 | u_9684d8:8 |
| RCX (register offset 0x8, 8 bytes) | O94 COPY input[0] | V93 | u_9684e0:8 |
| RCX (register offset 0x8, 8 bytes) | O95 COPY input[0] | V94 | u_9684e8:8 |
| RCX (register offset 0x8, 8 bytes) | O96 COPY input[0] | V95 | u_9684f0:8 |
| RCX (register offset 0x8, 8 bytes) | O97 COPY input[0] | V96 | u_9684f8:8 |
| RCX (register offset 0x8, 8 bytes) | O98 COPY input[0] | V97 | u_968500:8 |
| RCX (register offset 0x8, 8 bytes) | O99 COPY input[0] | V98 | u_968508:8 |
| RCX (register offset 0x8, 8 bytes) | O100 COPY input[0] | V99 | u_968510:8 |
| RCX (register offset 0x8, 8 bytes) | O101 INT_ADD input[0] | V100 | u_968518:8 |
| RCX (register offset 0x8, 8 bytes) | O102 LOAD input[1] | V101 | u_969000:8 |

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
| M1 | O102 | LOAD | V101 | V102 | 4 | none observed | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: pointer_transfer_depth_one_hundred / V1 SSA output / u_968200:8

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **4**; nodes: **3**; edges: **2**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("pointer_transfer_depth_one_hundred / V1 SSA output<br/>u_968200:8<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V103(["pointer_transfer_depth_one_hundred / V103 local entry<br/>RCX"])
class F0_V103 entryPoint;
F0_O1["pointer_transfer_depth_one_hundred / O1 COPY<br/>ram:0x968000<br/>writes u_968200:8<br/>inputs RCX"]
F0_O1 -->|value / def-use / must| F0_V103
F0_V1 -->|value / def-use / must| F0_O1
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V1_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V1_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **203**; nodes: **203**; edges: **202**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("pointer_transfer_depth_one_hundred / V1 SSA output<br/>u_968200:8<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V2(["pointer_transfer_depth_one_hundred / V2 SSA output<br/>u_968208:8<br/>def O2"])
F0_V3(["pointer_transfer_depth_one_hundred / V3 SSA output<br/>u_968210:8<br/>def O3"])
F0_V4(["pointer_transfer_depth_one_hundred / V4 SSA output<br/>u_968218:8<br/>def O4"])
F0_V5(["pointer_transfer_depth_one_hundred / V5 SSA output<br/>u_968220:8<br/>def O5"])
F0_V6(["pointer_transfer_depth_one_hundred / V6 SSA output<br/>u_968228:8<br/>def O6"])
F0_V7(["pointer_transfer_depth_one_hundred / V7 SSA output<br/>u_968230:8<br/>def O7"])
F0_V8(["pointer_transfer_depth_one_hundred / V8 SSA output<br/>u_968238:8<br/>def O8"])
F0_V9(["pointer_transfer_depth_one_hundred / V9 SSA output<br/>u_968240:8<br/>def O9"])
F0_V10(["pointer_transfer_depth_one_hundred / V10 SSA output<br/>u_968248:8<br/>def O10"])
F0_V11(["pointer_transfer_depth_one_hundred / V11 SSA output<br/>u_968250:8<br/>def O11"])
F0_V12(["pointer_transfer_depth_one_hundred / V12 SSA output<br/>u_968258:8<br/>def O12"])
F0_V13(["pointer_transfer_depth_one_hundred / V13 SSA output<br/>u_968260:8<br/>def O13"])
F0_V14(["pointer_transfer_depth_one_hundred / V14 SSA output<br/>u_968268:8<br/>def O14"])
F0_V15(["pointer_transfer_depth_one_hundred / V15 SSA output<br/>u_968270:8<br/>def O15"])
F0_V16(["pointer_transfer_depth_one_hundred / V16 SSA output<br/>u_968278:8<br/>def O16"])
F0_V17(["pointer_transfer_depth_one_hundred / V17 SSA output<br/>u_968280:8<br/>def O17"])
F0_V18(["pointer_transfer_depth_one_hundred / V18 SSA output<br/>u_968288:8<br/>def O18"])
F0_V19(["pointer_transfer_depth_one_hundred / V19 SSA output<br/>u_968290:8<br/>def O19"])
F0_V20(["pointer_transfer_depth_one_hundred / V20 SSA output<br/>u_968298:8<br/>def O20"])
F0_V21(["pointer_transfer_depth_one_hundred / V21 SSA output<br/>u_9682a0:8<br/>def O21"])
F0_V22(["pointer_transfer_depth_one_hundred / V22 SSA output<br/>u_9682a8:8<br/>def O22"])
F0_V23(["pointer_transfer_depth_one_hundred / V23 SSA output<br/>u_9682b0:8<br/>def O23"])
F0_V24(["pointer_transfer_depth_one_hundred / V24 SSA output<br/>u_9682b8:8<br/>def O24"])
F0_V25(["pointer_transfer_depth_one_hundred / V25 SSA output<br/>u_9682c0:8<br/>def O25"])
F0_V26(["pointer_transfer_depth_one_hundred / V26 SSA output<br/>u_9682c8:8<br/>def O26"])
F0_V27(["pointer_transfer_depth_one_hundred / V27 SSA output<br/>u_9682d0:8<br/>def O27"])
F0_V28(["pointer_transfer_depth_one_hundred / V28 SSA output<br/>u_9682d8:8<br/>def O28"])
F0_V29(["pointer_transfer_depth_one_hundred / V29 SSA output<br/>u_9682e0:8<br/>def O29"])
F0_V30(["pointer_transfer_depth_one_hundred / V30 SSA output<br/>u_9682e8:8<br/>def O30"])
F0_V31(["pointer_transfer_depth_one_hundred / V31 SSA output<br/>u_9682f0:8<br/>def O31"])
F0_V32(["pointer_transfer_depth_one_hundred / V32 SSA output<br/>u_9682f8:8<br/>def O32"])
F0_V33(["pointer_transfer_depth_one_hundred / V33 SSA output<br/>u_968300:8<br/>def O33"])
F0_V34(["pointer_transfer_depth_one_hundred / V34 SSA output<br/>u_968308:8<br/>def O34"])
F0_V35(["pointer_transfer_depth_one_hundred / V35 SSA output<br/>u_968310:8<br/>def O35"])
F0_V36(["pointer_transfer_depth_one_hundred / V36 SSA output<br/>u_968318:8<br/>def O36"])
F0_V37(["pointer_transfer_depth_one_hundred / V37 SSA output<br/>u_968320:8<br/>def O37"])
F0_V38(["pointer_transfer_depth_one_hundred / V38 SSA output<br/>u_968328:8<br/>def O38"])
F0_V39(["pointer_transfer_depth_one_hundred / V39 SSA output<br/>u_968330:8<br/>def O39"])
F0_V40(["pointer_transfer_depth_one_hundred / V40 SSA output<br/>u_968338:8<br/>def O40"])
F0_V41(["pointer_transfer_depth_one_hundred / V41 SSA output<br/>u_968340:8<br/>def O41"])
F0_V42(["pointer_transfer_depth_one_hundred / V42 SSA output<br/>u_968348:8<br/>def O42"])
F0_V43(["pointer_transfer_depth_one_hundred / V43 SSA output<br/>u_968350:8<br/>def O43"])
F0_V44(["pointer_transfer_depth_one_hundred / V44 SSA output<br/>u_968358:8<br/>def O44"])
F0_V45(["pointer_transfer_depth_one_hundred / V45 SSA output<br/>u_968360:8<br/>def O45"])
F0_V46(["pointer_transfer_depth_one_hundred / V46 SSA output<br/>u_968368:8<br/>def O46"])
F0_V47(["pointer_transfer_depth_one_hundred / V47 SSA output<br/>u_968370:8<br/>def O47"])
F0_V48(["pointer_transfer_depth_one_hundred / V48 SSA output<br/>u_968378:8<br/>def O48"])
F0_V49(["pointer_transfer_depth_one_hundred / V49 SSA output<br/>u_968380:8<br/>def O49"])
F0_V50(["pointer_transfer_depth_one_hundred / V50 SSA output<br/>u_968388:8<br/>def O50"])
F0_V51(["pointer_transfer_depth_one_hundred / V51 SSA output<br/>u_968390:8<br/>def O51"])
F0_V52(["pointer_transfer_depth_one_hundred / V52 SSA output<br/>u_968398:8<br/>def O52"])
F0_V53(["pointer_transfer_depth_one_hundred / V53 SSA output<br/>u_9683a0:8<br/>def O53"])
F0_V54(["pointer_transfer_depth_one_hundred / V54 SSA output<br/>u_9683a8:8<br/>def O54"])
F0_V55(["pointer_transfer_depth_one_hundred / V55 SSA output<br/>u_9683b0:8<br/>def O55"])
F0_V56(["pointer_transfer_depth_one_hundred / V56 SSA output<br/>u_9683b8:8<br/>def O56"])
F0_V57(["pointer_transfer_depth_one_hundred / V57 SSA output<br/>u_9683c0:8<br/>def O57"])
F0_V58(["pointer_transfer_depth_one_hundred / V58 SSA output<br/>u_9683c8:8<br/>def O58"])
F0_V59(["pointer_transfer_depth_one_hundred / V59 SSA output<br/>u_9683d0:8<br/>def O59"])
F0_V60(["pointer_transfer_depth_one_hundred / V60 SSA output<br/>u_9683d8:8<br/>def O60"])
F0_V61(["pointer_transfer_depth_one_hundred / V61 SSA output<br/>u_9683e0:8<br/>def O61"])
F0_V62(["pointer_transfer_depth_one_hundred / V62 SSA output<br/>u_9683e8:8<br/>def O62"])
F0_V63(["pointer_transfer_depth_one_hundred / V63 SSA output<br/>u_9683f0:8<br/>def O63"])
F0_V64(["pointer_transfer_depth_one_hundred / V64 SSA output<br/>u_9683f8:8<br/>def O64"])
F0_V65(["pointer_transfer_depth_one_hundred / V65 SSA output<br/>u_968400:8<br/>def O65"])
F0_V66(["pointer_transfer_depth_one_hundred / V66 SSA output<br/>u_968408:8<br/>def O66"])
F0_V67(["pointer_transfer_depth_one_hundred / V67 SSA output<br/>u_968410:8<br/>def O67"])
F0_V68(["pointer_transfer_depth_one_hundred / V68 SSA output<br/>u_968418:8<br/>def O68"])
F0_V69(["pointer_transfer_depth_one_hundred / V69 SSA output<br/>u_968420:8<br/>def O69"])
F0_V70(["pointer_transfer_depth_one_hundred / V70 SSA output<br/>u_968428:8<br/>def O70"])
F0_V71(["pointer_transfer_depth_one_hundred / V71 SSA output<br/>u_968430:8<br/>def O71"])
F0_V72(["pointer_transfer_depth_one_hundred / V72 SSA output<br/>u_968438:8<br/>def O72"])
F0_V73(["pointer_transfer_depth_one_hundred / V73 SSA output<br/>u_968440:8<br/>def O73"])
F0_V74(["pointer_transfer_depth_one_hundred / V74 SSA output<br/>u_968448:8<br/>def O74"])
F0_V75(["pointer_transfer_depth_one_hundred / V75 SSA output<br/>u_968450:8<br/>def O75"])
F0_V76(["pointer_transfer_depth_one_hundred / V76 SSA output<br/>u_968458:8<br/>def O76"])
F0_V77(["pointer_transfer_depth_one_hundred / V77 SSA output<br/>u_968460:8<br/>def O77"])
F0_V78(["pointer_transfer_depth_one_hundred / V78 SSA output<br/>u_968468:8<br/>def O78"])
F0_V79(["pointer_transfer_depth_one_hundred / V79 SSA output<br/>u_968470:8<br/>def O79"])
F0_V80(["pointer_transfer_depth_one_hundred / V80 SSA output<br/>u_968478:8<br/>def O80"])
F0_V81(["pointer_transfer_depth_one_hundred / V81 SSA output<br/>u_968480:8<br/>def O81"])
F0_V82(["pointer_transfer_depth_one_hundred / V82 SSA output<br/>u_968488:8<br/>def O82"])
F0_V83(["pointer_transfer_depth_one_hundred / V83 SSA output<br/>u_968490:8<br/>def O83"])
F0_V84(["pointer_transfer_depth_one_hundred / V84 SSA output<br/>u_968498:8<br/>def O84"])
F0_V85(["pointer_transfer_depth_one_hundred / V85 SSA output<br/>u_9684a0:8<br/>def O85"])
F0_V86(["pointer_transfer_depth_one_hundred / V86 SSA output<br/>u_9684a8:8<br/>def O86"])
F0_V87(["pointer_transfer_depth_one_hundred / V87 SSA output<br/>u_9684b0:8<br/>def O87"])
F0_V88(["pointer_transfer_depth_one_hundred / V88 SSA output<br/>u_9684b8:8<br/>def O88"])
F0_V89(["pointer_transfer_depth_one_hundred / V89 SSA output<br/>u_9684c0:8<br/>def O89"])
F0_V90(["pointer_transfer_depth_one_hundred / V90 SSA output<br/>u_9684c8:8<br/>def O90"])
F0_V91(["pointer_transfer_depth_one_hundred / V91 SSA output<br/>u_9684d0:8<br/>def O91"])
F0_V92(["pointer_transfer_depth_one_hundred / V92 SSA output<br/>u_9684d8:8<br/>def O92"])
F0_V93(["pointer_transfer_depth_one_hundred / V93 SSA output<br/>u_9684e0:8<br/>def O93"])
F0_V94(["pointer_transfer_depth_one_hundred / V94 SSA output<br/>u_9684e8:8<br/>def O94"])
F0_V95(["pointer_transfer_depth_one_hundred / V95 SSA output<br/>u_9684f0:8<br/>def O95"])
F0_V96(["pointer_transfer_depth_one_hundred / V96 SSA output<br/>u_9684f8:8<br/>def O96"])
F0_V97(["pointer_transfer_depth_one_hundred / V97 SSA output<br/>u_968500:8<br/>def O97"])
F0_V98(["pointer_transfer_depth_one_hundred / V98 SSA output<br/>u_968508:8<br/>def O98"])
F0_V99(["pointer_transfer_depth_one_hundred / V99 SSA output<br/>u_968510:8<br/>def O99"])
F0_V100(["pointer_transfer_depth_one_hundred / V100 SSA output<br/>u_968518:8<br/>def O100"])
F0_V101(["pointer_transfer_depth_one_hundred / V101 SSA output<br/>u_969000:8<br/>def O101"])
F0_V102(["pointer_transfer_depth_one_hundred / V102 SSA output<br/>u_969008:4<br/>def O102"])
F0_O2["pointer_transfer_depth_one_hundred / O2 COPY<br/>ram:0x968001<br/>writes u_968208:8<br/>inputs u_968200:8"]
F0_O3["pointer_transfer_depth_one_hundred / O3 COPY<br/>ram:0x968002<br/>writes u_968210:8<br/>inputs u_968208:8"]
F0_O4["pointer_transfer_depth_one_hundred / O4 COPY<br/>ram:0x968003<br/>writes u_968218:8<br/>inputs u_968210:8"]
F0_O5["pointer_transfer_depth_one_hundred / O5 COPY<br/>ram:0x968004<br/>writes u_968220:8<br/>inputs u_968218:8"]
F0_O6["pointer_transfer_depth_one_hundred / O6 COPY<br/>ram:0x968005<br/>writes u_968228:8<br/>inputs u_968220:8"]
F0_O7["pointer_transfer_depth_one_hundred / O7 COPY<br/>ram:0x968006<br/>writes u_968230:8<br/>inputs u_968228:8"]
F0_O8["pointer_transfer_depth_one_hundred / O8 COPY<br/>ram:0x968007<br/>writes u_968238:8<br/>inputs u_968230:8"]
F0_O9["pointer_transfer_depth_one_hundred / O9 COPY<br/>ram:0x968008<br/>writes u_968240:8<br/>inputs u_968238:8"]
F0_O10["pointer_transfer_depth_one_hundred / O10 COPY<br/>ram:0x968009<br/>writes u_968248:8<br/>inputs u_968240:8"]
F0_O11["pointer_transfer_depth_one_hundred / O11 COPY<br/>ram:0x96800a<br/>writes u_968250:8<br/>inputs u_968248:8"]
F0_O12["pointer_transfer_depth_one_hundred / O12 COPY<br/>ram:0x96800b<br/>writes u_968258:8<br/>inputs u_968250:8"]
F0_O13["pointer_transfer_depth_one_hundred / O13 COPY<br/>ram:0x96800c<br/>writes u_968260:8<br/>inputs u_968258:8"]
F0_O14["pointer_transfer_depth_one_hundred / O14 COPY<br/>ram:0x96800d<br/>writes u_968268:8<br/>inputs u_968260:8"]
F0_O15["pointer_transfer_depth_one_hundred / O15 COPY<br/>ram:0x96800e<br/>writes u_968270:8<br/>inputs u_968268:8"]
F0_O16["pointer_transfer_depth_one_hundred / O16 COPY<br/>ram:0x96800f<br/>writes u_968278:8<br/>inputs u_968270:8"]
F0_O17["pointer_transfer_depth_one_hundred / O17 COPY<br/>ram:0x968010<br/>writes u_968280:8<br/>inputs u_968278:8"]
F0_O18["pointer_transfer_depth_one_hundred / O18 COPY<br/>ram:0x968011<br/>writes u_968288:8<br/>inputs u_968280:8"]
F0_O19["pointer_transfer_depth_one_hundred / O19 COPY<br/>ram:0x968012<br/>writes u_968290:8<br/>inputs u_968288:8"]
F0_O20["pointer_transfer_depth_one_hundred / O20 COPY<br/>ram:0x968013<br/>writes u_968298:8<br/>inputs u_968290:8"]
F0_O21["pointer_transfer_depth_one_hundred / O21 COPY<br/>ram:0x968014<br/>writes u_9682a0:8<br/>inputs u_968298:8"]
F0_O22["pointer_transfer_depth_one_hundred / O22 COPY<br/>ram:0x968015<br/>writes u_9682a8:8<br/>inputs u_9682a0:8"]
F0_O23["pointer_transfer_depth_one_hundred / O23 COPY<br/>ram:0x968016<br/>writes u_9682b0:8<br/>inputs u_9682a8:8"]
F0_O24["pointer_transfer_depth_one_hundred / O24 COPY<br/>ram:0x968017<br/>writes u_9682b8:8<br/>inputs u_9682b0:8"]
F0_O25["pointer_transfer_depth_one_hundred / O25 COPY<br/>ram:0x968018<br/>writes u_9682c0:8<br/>inputs u_9682b8:8"]
F0_O26["pointer_transfer_depth_one_hundred / O26 COPY<br/>ram:0x968019<br/>writes u_9682c8:8<br/>inputs u_9682c0:8"]
F0_O27["pointer_transfer_depth_one_hundred / O27 COPY<br/>ram:0x96801a<br/>writes u_9682d0:8<br/>inputs u_9682c8:8"]
F0_O28["pointer_transfer_depth_one_hundred / O28 COPY<br/>ram:0x96801b<br/>writes u_9682d8:8<br/>inputs u_9682d0:8"]
F0_O29["pointer_transfer_depth_one_hundred / O29 COPY<br/>ram:0x96801c<br/>writes u_9682e0:8<br/>inputs u_9682d8:8"]
F0_O30["pointer_transfer_depth_one_hundred / O30 COPY<br/>ram:0x96801d<br/>writes u_9682e8:8<br/>inputs u_9682e0:8"]
F0_O31["pointer_transfer_depth_one_hundred / O31 COPY<br/>ram:0x96801e<br/>writes u_9682f0:8<br/>inputs u_9682e8:8"]
F0_O32["pointer_transfer_depth_one_hundred / O32 COPY<br/>ram:0x96801f<br/>writes u_9682f8:8<br/>inputs u_9682f0:8"]
F0_O33["pointer_transfer_depth_one_hundred / O33 COPY<br/>ram:0x968020<br/>writes u_968300:8<br/>inputs u_9682f8:8"]
F0_O34["pointer_transfer_depth_one_hundred / O34 COPY<br/>ram:0x968021<br/>writes u_968308:8<br/>inputs u_968300:8"]
F0_O35["pointer_transfer_depth_one_hundred / O35 COPY<br/>ram:0x968022<br/>writes u_968310:8<br/>inputs u_968308:8"]
F0_O36["pointer_transfer_depth_one_hundred / O36 COPY<br/>ram:0x968023<br/>writes u_968318:8<br/>inputs u_968310:8"]
F0_O37["pointer_transfer_depth_one_hundred / O37 COPY<br/>ram:0x968024<br/>writes u_968320:8<br/>inputs u_968318:8"]
F0_O38["pointer_transfer_depth_one_hundred / O38 COPY<br/>ram:0x968025<br/>writes u_968328:8<br/>inputs u_968320:8"]
F0_O39["pointer_transfer_depth_one_hundred / O39 COPY<br/>ram:0x968026<br/>writes u_968330:8<br/>inputs u_968328:8"]
F0_O40["pointer_transfer_depth_one_hundred / O40 COPY<br/>ram:0x968027<br/>writes u_968338:8<br/>inputs u_968330:8"]
F0_O41["pointer_transfer_depth_one_hundred / O41 COPY<br/>ram:0x968028<br/>writes u_968340:8<br/>inputs u_968338:8"]
F0_O42["pointer_transfer_depth_one_hundred / O42 COPY<br/>ram:0x968029<br/>writes u_968348:8<br/>inputs u_968340:8"]
F0_O43["pointer_transfer_depth_one_hundred / O43 COPY<br/>ram:0x96802a<br/>writes u_968350:8<br/>inputs u_968348:8"]
F0_O44["pointer_transfer_depth_one_hundred / O44 COPY<br/>ram:0x96802b<br/>writes u_968358:8<br/>inputs u_968350:8"]
F0_O45["pointer_transfer_depth_one_hundred / O45 COPY<br/>ram:0x96802c<br/>writes u_968360:8<br/>inputs u_968358:8"]
F0_O46["pointer_transfer_depth_one_hundred / O46 COPY<br/>ram:0x96802d<br/>writes u_968368:8<br/>inputs u_968360:8"]
F0_O47["pointer_transfer_depth_one_hundred / O47 COPY<br/>ram:0x96802e<br/>writes u_968370:8<br/>inputs u_968368:8"]
F0_O48["pointer_transfer_depth_one_hundred / O48 COPY<br/>ram:0x96802f<br/>writes u_968378:8<br/>inputs u_968370:8"]
F0_O49["pointer_transfer_depth_one_hundred / O49 COPY<br/>ram:0x968030<br/>writes u_968380:8<br/>inputs u_968378:8"]
F0_O50["pointer_transfer_depth_one_hundred / O50 COPY<br/>ram:0x968031<br/>writes u_968388:8<br/>inputs u_968380:8"]
F0_O51["pointer_transfer_depth_one_hundred / O51 COPY<br/>ram:0x968032<br/>writes u_968390:8<br/>inputs u_968388:8"]
F0_O52["pointer_transfer_depth_one_hundred / O52 COPY<br/>ram:0x968033<br/>writes u_968398:8<br/>inputs u_968390:8"]
F0_O53["pointer_transfer_depth_one_hundred / O53 COPY<br/>ram:0x968034<br/>writes u_9683a0:8<br/>inputs u_968398:8"]
F0_O54["pointer_transfer_depth_one_hundred / O54 COPY<br/>ram:0x968035<br/>writes u_9683a8:8<br/>inputs u_9683a0:8"]
F0_O55["pointer_transfer_depth_one_hundred / O55 COPY<br/>ram:0x968036<br/>writes u_9683b0:8<br/>inputs u_9683a8:8"]
F0_O56["pointer_transfer_depth_one_hundred / O56 COPY<br/>ram:0x968037<br/>writes u_9683b8:8<br/>inputs u_9683b0:8"]
F0_O57["pointer_transfer_depth_one_hundred / O57 COPY<br/>ram:0x968038<br/>writes u_9683c0:8<br/>inputs u_9683b8:8"]
F0_O58["pointer_transfer_depth_one_hundred / O58 COPY<br/>ram:0x968039<br/>writes u_9683c8:8<br/>inputs u_9683c0:8"]
F0_O59["pointer_transfer_depth_one_hundred / O59 COPY<br/>ram:0x96803a<br/>writes u_9683d0:8<br/>inputs u_9683c8:8"]
F0_O60["pointer_transfer_depth_one_hundred / O60 COPY<br/>ram:0x96803b<br/>writes u_9683d8:8<br/>inputs u_9683d0:8"]
F0_O61["pointer_transfer_depth_one_hundred / O61 COPY<br/>ram:0x96803c<br/>writes u_9683e0:8<br/>inputs u_9683d8:8"]
F0_O62["pointer_transfer_depth_one_hundred / O62 COPY<br/>ram:0x96803d<br/>writes u_9683e8:8<br/>inputs u_9683e0:8"]
F0_O63["pointer_transfer_depth_one_hundred / O63 COPY<br/>ram:0x96803e<br/>writes u_9683f0:8<br/>inputs u_9683e8:8"]
F0_O64["pointer_transfer_depth_one_hundred / O64 COPY<br/>ram:0x96803f<br/>writes u_9683f8:8<br/>inputs u_9683f0:8"]
F0_O65["pointer_transfer_depth_one_hundred / O65 COPY<br/>ram:0x968040<br/>writes u_968400:8<br/>inputs u_9683f8:8"]
F0_O66["pointer_transfer_depth_one_hundred / O66 COPY<br/>ram:0x968041<br/>writes u_968408:8<br/>inputs u_968400:8"]
F0_O67["pointer_transfer_depth_one_hundred / O67 COPY<br/>ram:0x968042<br/>writes u_968410:8<br/>inputs u_968408:8"]
F0_O68["pointer_transfer_depth_one_hundred / O68 COPY<br/>ram:0x968043<br/>writes u_968418:8<br/>inputs u_968410:8"]
F0_O69["pointer_transfer_depth_one_hundred / O69 COPY<br/>ram:0x968044<br/>writes u_968420:8<br/>inputs u_968418:8"]
F0_O70["pointer_transfer_depth_one_hundred / O70 COPY<br/>ram:0x968045<br/>writes u_968428:8<br/>inputs u_968420:8"]
F0_O71["pointer_transfer_depth_one_hundred / O71 COPY<br/>ram:0x968046<br/>writes u_968430:8<br/>inputs u_968428:8"]
F0_O72["pointer_transfer_depth_one_hundred / O72 COPY<br/>ram:0x968047<br/>writes u_968438:8<br/>inputs u_968430:8"]
F0_O73["pointer_transfer_depth_one_hundred / O73 COPY<br/>ram:0x968048<br/>writes u_968440:8<br/>inputs u_968438:8"]
F0_O74["pointer_transfer_depth_one_hundred / O74 COPY<br/>ram:0x968049<br/>writes u_968448:8<br/>inputs u_968440:8"]
F0_O75["pointer_transfer_depth_one_hundred / O75 COPY<br/>ram:0x96804a<br/>writes u_968450:8<br/>inputs u_968448:8"]
F0_O76["pointer_transfer_depth_one_hundred / O76 COPY<br/>ram:0x96804b<br/>writes u_968458:8<br/>inputs u_968450:8"]
F0_O77["pointer_transfer_depth_one_hundred / O77 COPY<br/>ram:0x96804c<br/>writes u_968460:8<br/>inputs u_968458:8"]
F0_O78["pointer_transfer_depth_one_hundred / O78 COPY<br/>ram:0x96804d<br/>writes u_968468:8<br/>inputs u_968460:8"]
F0_O79["pointer_transfer_depth_one_hundred / O79 COPY<br/>ram:0x96804e<br/>writes u_968470:8<br/>inputs u_968468:8"]
F0_O80["pointer_transfer_depth_one_hundred / O80 COPY<br/>ram:0x96804f<br/>writes u_968478:8<br/>inputs u_968470:8"]
F0_O81["pointer_transfer_depth_one_hundred / O81 COPY<br/>ram:0x968050<br/>writes u_968480:8<br/>inputs u_968478:8"]
F0_O82["pointer_transfer_depth_one_hundred / O82 COPY<br/>ram:0x968051<br/>writes u_968488:8<br/>inputs u_968480:8"]
F0_O83["pointer_transfer_depth_one_hundred / O83 COPY<br/>ram:0x968052<br/>writes u_968490:8<br/>inputs u_968488:8"]
F0_O84["pointer_transfer_depth_one_hundred / O84 COPY<br/>ram:0x968053<br/>writes u_968498:8<br/>inputs u_968490:8"]
F0_O85["pointer_transfer_depth_one_hundred / O85 COPY<br/>ram:0x968054<br/>writes u_9684a0:8<br/>inputs u_968498:8"]
F0_O86["pointer_transfer_depth_one_hundred / O86 COPY<br/>ram:0x968055<br/>writes u_9684a8:8<br/>inputs u_9684a0:8"]
F0_O87["pointer_transfer_depth_one_hundred / O87 COPY<br/>ram:0x968056<br/>writes u_9684b0:8<br/>inputs u_9684a8:8"]
F0_O88["pointer_transfer_depth_one_hundred / O88 COPY<br/>ram:0x968057<br/>writes u_9684b8:8<br/>inputs u_9684b0:8"]
F0_O89["pointer_transfer_depth_one_hundred / O89 COPY<br/>ram:0x968058<br/>writes u_9684c0:8<br/>inputs u_9684b8:8"]
F0_O90["pointer_transfer_depth_one_hundred / O90 COPY<br/>ram:0x968059<br/>writes u_9684c8:8<br/>inputs u_9684c0:8"]
F0_O91["pointer_transfer_depth_one_hundred / O91 COPY<br/>ram:0x96805a<br/>writes u_9684d0:8<br/>inputs u_9684c8:8"]
F0_O92["pointer_transfer_depth_one_hundred / O92 COPY<br/>ram:0x96805b<br/>writes u_9684d8:8<br/>inputs u_9684d0:8"]
F0_O93["pointer_transfer_depth_one_hundred / O93 COPY<br/>ram:0x96805c<br/>writes u_9684e0:8<br/>inputs u_9684d8:8"]
F0_O94["pointer_transfer_depth_one_hundred / O94 COPY<br/>ram:0x96805d<br/>writes u_9684e8:8<br/>inputs u_9684e0:8"]
F0_O95["pointer_transfer_depth_one_hundred / O95 COPY<br/>ram:0x96805e<br/>writes u_9684f0:8<br/>inputs u_9684e8:8"]
F0_O96["pointer_transfer_depth_one_hundred / O96 COPY<br/>ram:0x96805f<br/>writes u_9684f8:8<br/>inputs u_9684f0:8"]
F0_O97["pointer_transfer_depth_one_hundred / O97 COPY<br/>ram:0x968060<br/>writes u_968500:8<br/>inputs u_9684f8:8"]
F0_O98["pointer_transfer_depth_one_hundred / O98 COPY<br/>ram:0x968061<br/>writes u_968508:8<br/>inputs u_968500:8"]
F0_O99["pointer_transfer_depth_one_hundred / O99 COPY<br/>ram:0x968062<br/>writes u_968510:8<br/>inputs u_968508:8"]
F0_O100["pointer_transfer_depth_one_hundred / O100 COPY<br/>ram:0x968063<br/>writes u_968518:8<br/>inputs u_968510:8"]
F0_O101["pointer_transfer_depth_one_hundred / O101 INT_ADD<br/>ram:0x968064<br/>writes u_969000:8<br/>inputs u_968518:8, 0x20:8"]
F0_O102["pointer_transfer_depth_one_hundred / O102 LOAD<br/>ram:0x968065<br/>writes u_969008:4<br/>inputs 0x1:8, u_969000:8"]
class F0_O102 loadStoreOperation;
F0_V1 -->|value / def-use / must| F0_O2
F0_V2 -->|value / def-use / must| F0_O3
F0_V3 -->|value / def-use / must| F0_O4
F0_V4 -->|value / def-use / must| F0_O5
F0_V5 -->|value / def-use / must| F0_O6
F0_V6 -->|value / def-use / must| F0_O7
F0_V7 -->|value / def-use / must| F0_O8
F0_V8 -->|value / def-use / must| F0_O9
F0_V9 -->|value / def-use / must| F0_O10
F0_V10 -->|value / def-use / must| F0_O11
F0_V11 -->|value / def-use / must| F0_O12
F0_V12 -->|value / def-use / must| F0_O13
F0_V13 -->|value / def-use / must| F0_O14
F0_V14 -->|value / def-use / must| F0_O15
F0_V15 -->|value / def-use / must| F0_O16
F0_V16 -->|value / def-use / must| F0_O17
F0_V17 -->|value / def-use / must| F0_O18
F0_V18 -->|value / def-use / must| F0_O19
F0_V19 -->|value / def-use / must| F0_O20
F0_V20 -->|value / def-use / must| F0_O21
F0_V21 -->|value / def-use / must| F0_O22
F0_V22 -->|value / def-use / must| F0_O23
F0_V23 -->|value / def-use / must| F0_O24
F0_V24 -->|value / def-use / must| F0_O25
F0_V25 -->|value / def-use / must| F0_O26
F0_V26 -->|value / def-use / must| F0_O27
F0_V27 -->|value / def-use / must| F0_O28
F0_V28 -->|value / def-use / must| F0_O29
F0_V29 -->|value / def-use / must| F0_O30
F0_V30 -->|value / def-use / must| F0_O31
F0_V31 -->|value / def-use / must| F0_O32
F0_V32 -->|value / def-use / must| F0_O33
F0_V33 -->|value / def-use / must| F0_O34
F0_V34 -->|value / def-use / must| F0_O35
F0_V35 -->|value / def-use / must| F0_O36
F0_V36 -->|value / def-use / must| F0_O37
F0_V37 -->|value / def-use / must| F0_O38
F0_V38 -->|value / def-use / must| F0_O39
F0_V39 -->|value / def-use / must| F0_O40
F0_V40 -->|value / def-use / must| F0_O41
F0_V41 -->|value / def-use / must| F0_O42
F0_V42 -->|value / def-use / must| F0_O43
F0_V43 -->|value / def-use / must| F0_O44
F0_V44 -->|value / def-use / must| F0_O45
F0_V45 -->|value / def-use / must| F0_O46
F0_V46 -->|value / def-use / must| F0_O47
F0_V47 -->|value / def-use / must| F0_O48
F0_V48 -->|value / def-use / must| F0_O49
F0_V49 -->|value / def-use / must| F0_O50
F0_V50 -->|value / def-use / must| F0_O51
F0_V51 -->|value / def-use / must| F0_O52
F0_V52 -->|value / def-use / must| F0_O53
F0_V53 -->|value / def-use / must| F0_O54
F0_V54 -->|value / def-use / must| F0_O55
F0_V55 -->|value / def-use / must| F0_O56
F0_V56 -->|value / def-use / must| F0_O57
F0_V57 -->|value / def-use / must| F0_O58
F0_V58 -->|value / def-use / must| F0_O59
F0_V59 -->|value / def-use / must| F0_O60
F0_V60 -->|value / def-use / must| F0_O61
F0_V61 -->|value / def-use / must| F0_O62
F0_V62 -->|value / def-use / must| F0_O63
F0_V63 -->|value / def-use / must| F0_O64
F0_V64 -->|value / def-use / must| F0_O65
F0_V65 -->|value / def-use / must| F0_O66
F0_V66 -->|value / def-use / must| F0_O67
F0_V67 -->|value / def-use / must| F0_O68
F0_V68 -->|value / def-use / must| F0_O69
F0_V69 -->|value / def-use / must| F0_O70
F0_V70 -->|value / def-use / must| F0_O71
F0_V71 -->|value / def-use / must| F0_O72
F0_V72 -->|value / def-use / must| F0_O73
F0_V73 -->|value / def-use / must| F0_O74
F0_V74 -->|value / def-use / must| F0_O75
F0_V75 -->|value / def-use / must| F0_O76
F0_V76 -->|value / def-use / must| F0_O77
F0_V77 -->|value / def-use / must| F0_O78
F0_V78 -->|value / def-use / must| F0_O79
F0_V79 -->|value / def-use / must| F0_O80
F0_V80 -->|value / def-use / must| F0_O81
F0_V81 -->|value / def-use / must| F0_O82
F0_V82 -->|value / def-use / must| F0_O83
F0_V83 -->|value / def-use / must| F0_O84
F0_V84 -->|value / def-use / must| F0_O85
F0_V85 -->|value / def-use / must| F0_O86
F0_V86 -->|value / def-use / must| F0_O87
F0_V87 -->|value / def-use / must| F0_O88
F0_V88 -->|value / def-use / must| F0_O89
F0_V89 -->|value / def-use / must| F0_O90
F0_V90 -->|value / def-use / must| F0_O91
F0_V91 -->|value / def-use / must| F0_O92
F0_V92 -->|value / def-use / must| F0_O93
F0_V93 -->|value / def-use / must| F0_O94
F0_V94 -->|value / def-use / must| F0_O95
F0_V95 -->|value / def-use / must| F0_O96
F0_V96 -->|value / def-use / must| F0_O97
F0_V97 -->|value / def-use / must| F0_O98
F0_V98 -->|value / def-use / must| F0_O99
F0_V99 -->|value / def-use / must| F0_O100
F0_V100 -->|value / def-use / must| F0_O101
F0_V101 -->|address / must| F0_O102
F0_O2 -->|value / def-use / must| F0_V2
F0_O3 -->|value / def-use / must| F0_V3
F0_O4 -->|value / def-use / must| F0_V4
F0_O5 -->|value / def-use / must| F0_V5
F0_O6 -->|value / def-use / must| F0_V6
F0_O7 -->|value / def-use / must| F0_V7
F0_O8 -->|value / def-use / must| F0_V8
F0_O9 -->|value / def-use / must| F0_V9
F0_O10 -->|value / def-use / must| F0_V10
F0_O11 -->|value / def-use / must| F0_V11
F0_O12 -->|value / def-use / must| F0_V12
F0_O13 -->|value / def-use / must| F0_V13
F0_O14 -->|value / def-use / must| F0_V14
F0_O15 -->|value / def-use / must| F0_V15
F0_O16 -->|value / def-use / must| F0_V16
F0_O17 -->|value / def-use / must| F0_V17
F0_O18 -->|value / def-use / must| F0_V18
F0_O19 -->|value / def-use / must| F0_V19
F0_O20 -->|value / def-use / must| F0_V20
F0_O21 -->|value / def-use / must| F0_V21
F0_O22 -->|value / def-use / must| F0_V22
F0_O23 -->|value / def-use / must| F0_V23
F0_O24 -->|value / def-use / must| F0_V24
F0_O25 -->|value / def-use / must| F0_V25
F0_O26 -->|value / def-use / must| F0_V26
F0_O27 -->|value / def-use / must| F0_V27
F0_O28 -->|value / def-use / must| F0_V28
F0_O29 -->|value / def-use / must| F0_V29
F0_O30 -->|value / def-use / must| F0_V30
F0_O31 -->|value / def-use / must| F0_V31
F0_O32 -->|value / def-use / must| F0_V32
F0_O33 -->|value / def-use / must| F0_V33
F0_O34 -->|value / def-use / must| F0_V34
F0_O35 -->|value / def-use / must| F0_V35
F0_O36 -->|value / def-use / must| F0_V36
F0_O37 -->|value / def-use / must| F0_V37
F0_O38 -->|value / def-use / must| F0_V38
F0_O39 -->|value / def-use / must| F0_V39
F0_O40 -->|value / def-use / must| F0_V40
F0_O41 -->|value / def-use / must| F0_V41
F0_O42 -->|value / def-use / must| F0_V42
F0_O43 -->|value / def-use / must| F0_V43
F0_O44 -->|value / def-use / must| F0_V44
F0_O45 -->|value / def-use / must| F0_V45
F0_O46 -->|value / def-use / must| F0_V46
F0_O47 -->|value / def-use / must| F0_V47
F0_O48 -->|value / def-use / must| F0_V48
F0_O49 -->|value / def-use / must| F0_V49
F0_O50 -->|value / def-use / must| F0_V50
F0_O51 -->|value / def-use / must| F0_V51
F0_O52 -->|value / def-use / must| F0_V52
F0_O53 -->|value / def-use / must| F0_V53
F0_O54 -->|value / def-use / must| F0_V54
F0_O55 -->|value / def-use / must| F0_V55
F0_O56 -->|value / def-use / must| F0_V56
F0_O57 -->|value / def-use / must| F0_V57
F0_O58 -->|value / def-use / must| F0_V58
F0_O59 -->|value / def-use / must| F0_V59
F0_O60 -->|value / def-use / must| F0_V60
F0_O61 -->|value / def-use / must| F0_V61
F0_O62 -->|value / def-use / must| F0_V62
F0_O63 -->|value / def-use / must| F0_V63
F0_O64 -->|value / def-use / must| F0_V64
F0_O65 -->|value / def-use / must| F0_V65
F0_O66 -->|value / def-use / must| F0_V66
F0_O67 -->|value / def-use / must| F0_V67
F0_O68 -->|value / def-use / must| F0_V68
F0_O69 -->|value / def-use / must| F0_V69
F0_O70 -->|value / def-use / must| F0_V70
F0_O71 -->|value / def-use / must| F0_V71
F0_O72 -->|value / def-use / must| F0_V72
F0_O73 -->|value / def-use / must| F0_V73
F0_O74 -->|value / def-use / must| F0_V74
F0_O75 -->|value / def-use / must| F0_V75
F0_O76 -->|value / def-use / must| F0_V76
F0_O77 -->|value / def-use / must| F0_V77
F0_O78 -->|value / def-use / must| F0_V78
F0_O79 -->|value / def-use / must| F0_V79
F0_O80 -->|value / def-use / must| F0_V80
F0_O81 -->|value / def-use / must| F0_V81
F0_O82 -->|value / def-use / must| F0_V82
F0_O83 -->|value / def-use / must| F0_V83
F0_O84 -->|value / def-use / must| F0_V84
F0_O85 -->|value / def-use / must| F0_V85
F0_O86 -->|value / def-use / must| F0_V86
F0_O87 -->|value / def-use / must| F0_V87
F0_O88 -->|value / def-use / must| F0_V88
F0_O89 -->|value / def-use / must| F0_V89
F0_O90 -->|value / def-use / must| F0_V90
F0_O91 -->|value / def-use / must| F0_V91
F0_O92 -->|value / def-use / must| F0_V92
F0_O93 -->|value / def-use / must| F0_V93
F0_O94 -->|value / def-use / must| F0_V94
F0_O95 -->|value / def-use / must| F0_V95
F0_O96 -->|value / def-use / must| F0_V96
F0_O97 -->|value / def-use / must| F0_V97
F0_O98 -->|value / def-use / must| F0_V98
F0_O99 -->|value / def-use / must| F0_V99
F0_O100 -->|value / def-use / must| F0_V100
F0_O101 -->|value / def-use / must| F0_V101
F0_O102 -->|value / def-use / must| F0_V102
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

