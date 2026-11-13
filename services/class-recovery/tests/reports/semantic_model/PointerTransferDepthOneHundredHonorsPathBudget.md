# PointerTransferDepthOneHundredHonorsPathBudget

A one-hundred-hop exact pointer-value chain reaches a four-byte leaf observation when its configured path budget is sufficient. Rebuilding the same immutable Global DFG with a shorter budget retains the known prefix and emits an explicit pointer_transfer_depth frontier. A separate linked-node PHI fixture verifies that cyclic pointer provenance converges without merging distinct objects.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `stress-pointer-transfer-depth-100-complete-v1` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 1 / 103 / 106 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 1 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 0 |
| Relations / fields / type uses / frontiers | 208 / 1 / 269 / 1 |
| Source instructions / exact encodings / observed bytes | 103 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `pointer_transfer_depth_one_hundred` | 0 / 103 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `pointer_transfer_depth_one_hundred` at `ram:0x968000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function pointer_transfer_depth_one_hundred

Entry: `ram:0x968000`; graph revision: 1; operations: 103; values: 106.

### Independent source-model oracle

```c
uint32_t read_after_100_exact_pointer_transfers(void *input) {
    // Low P-code contains one hundred ordered full-width COPY operations.
    void *leaf = input;
    return *(uint32_t *)((char *)leaf + 0x20);
}

```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x968000 | 0 | COPY | unique:0x968200:8 | register:0x8:8 |
| ram:0x968001 | 0 | COPY | unique:0x968208:8 | unique:0x968200:8 |
| ram:0x968002 | 0 | COPY | unique:0x968210:8 | unique:0x968208:8 |
| ram:0x968003 | 0 | COPY | unique:0x968218:8 | unique:0x968210:8 |
| ram:0x968004 | 0 | COPY | unique:0x968220:8 | unique:0x968218:8 |
| ram:0x968005 | 0 | COPY | unique:0x968228:8 | unique:0x968220:8 |
| ram:0x968006 | 0 | COPY | unique:0x968230:8 | unique:0x968228:8 |
| ram:0x968007 | 0 | COPY | unique:0x968238:8 | unique:0x968230:8 |
| ram:0x968008 | 0 | COPY | unique:0x968240:8 | unique:0x968238:8 |
| ram:0x968009 | 0 | COPY | unique:0x968248:8 | unique:0x968240:8 |
| ram:0x96800a | 0 | COPY | unique:0x968250:8 | unique:0x968248:8 |
| ram:0x96800b | 0 | COPY | unique:0x968258:8 | unique:0x968250:8 |
| ram:0x96800c | 0 | COPY | unique:0x968260:8 | unique:0x968258:8 |
| ram:0x96800d | 0 | COPY | unique:0x968268:8 | unique:0x968260:8 |
| ram:0x96800e | 0 | COPY | unique:0x968270:8 | unique:0x968268:8 |
| ram:0x96800f | 0 | COPY | unique:0x968278:8 | unique:0x968270:8 |
| ram:0x968010 | 0 | COPY | unique:0x968280:8 | unique:0x968278:8 |
| ram:0x968011 | 0 | COPY | unique:0x968288:8 | unique:0x968280:8 |
| ram:0x968012 | 0 | COPY | unique:0x968290:8 | unique:0x968288:8 |
| ram:0x968013 | 0 | COPY | unique:0x968298:8 | unique:0x968290:8 |
| ram:0x968014 | 0 | COPY | unique:0x9682a0:8 | unique:0x968298:8 |
| ram:0x968015 | 0 | COPY | unique:0x9682a8:8 | unique:0x9682a0:8 |
| ram:0x968016 | 0 | COPY | unique:0x9682b0:8 | unique:0x9682a8:8 |
| ram:0x968017 | 0 | COPY | unique:0x9682b8:8 | unique:0x9682b0:8 |
| ram:0x968018 | 0 | COPY | unique:0x9682c0:8 | unique:0x9682b8:8 |
| ram:0x968019 | 0 | COPY | unique:0x9682c8:8 | unique:0x9682c0:8 |
| ram:0x96801a | 0 | COPY | unique:0x9682d0:8 | unique:0x9682c8:8 |
| ram:0x96801b | 0 | COPY | unique:0x9682d8:8 | unique:0x9682d0:8 |
| ram:0x96801c | 0 | COPY | unique:0x9682e0:8 | unique:0x9682d8:8 |
| ram:0x96801d | 0 | COPY | unique:0x9682e8:8 | unique:0x9682e0:8 |
| ram:0x96801e | 0 | COPY | unique:0x9682f0:8 | unique:0x9682e8:8 |
| ram:0x96801f | 0 | COPY | unique:0x9682f8:8 | unique:0x9682f0:8 |
| ram:0x968020 | 0 | COPY | unique:0x968300:8 | unique:0x9682f8:8 |
| ram:0x968021 | 0 | COPY | unique:0x968308:8 | unique:0x968300:8 |
| ram:0x968022 | 0 | COPY | unique:0x968310:8 | unique:0x968308:8 |
| ram:0x968023 | 0 | COPY | unique:0x968318:8 | unique:0x968310:8 |
| ram:0x968024 | 0 | COPY | unique:0x968320:8 | unique:0x968318:8 |
| ram:0x968025 | 0 | COPY | unique:0x968328:8 | unique:0x968320:8 |
| ram:0x968026 | 0 | COPY | unique:0x968330:8 | unique:0x968328:8 |
| ram:0x968027 | 0 | COPY | unique:0x968338:8 | unique:0x968330:8 |
| ram:0x968028 | 0 | COPY | unique:0x968340:8 | unique:0x968338:8 |
| ram:0x968029 | 0 | COPY | unique:0x968348:8 | unique:0x968340:8 |
| ram:0x96802a | 0 | COPY | unique:0x968350:8 | unique:0x968348:8 |
| ram:0x96802b | 0 | COPY | unique:0x968358:8 | unique:0x968350:8 |
| ram:0x96802c | 0 | COPY | unique:0x968360:8 | unique:0x968358:8 |
| ram:0x96802d | 0 | COPY | unique:0x968368:8 | unique:0x968360:8 |
| ram:0x96802e | 0 | COPY | unique:0x968370:8 | unique:0x968368:8 |
| ram:0x96802f | 0 | COPY | unique:0x968378:8 | unique:0x968370:8 |
| ram:0x968030 | 0 | COPY | unique:0x968380:8 | unique:0x968378:8 |
| ram:0x968031 | 0 | COPY | unique:0x968388:8 | unique:0x968380:8 |
| ram:0x968032 | 0 | COPY | unique:0x968390:8 | unique:0x968388:8 |
| ram:0x968033 | 0 | COPY | unique:0x968398:8 | unique:0x968390:8 |
| ram:0x968034 | 0 | COPY | unique:0x9683a0:8 | unique:0x968398:8 |
| ram:0x968035 | 0 | COPY | unique:0x9683a8:8 | unique:0x9683a0:8 |
| ram:0x968036 | 0 | COPY | unique:0x9683b0:8 | unique:0x9683a8:8 |
| ram:0x968037 | 0 | COPY | unique:0x9683b8:8 | unique:0x9683b0:8 |
| ram:0x968038 | 0 | COPY | unique:0x9683c0:8 | unique:0x9683b8:8 |
| ram:0x968039 | 0 | COPY | unique:0x9683c8:8 | unique:0x9683c0:8 |
| ram:0x96803a | 0 | COPY | unique:0x9683d0:8 | unique:0x9683c8:8 |
| ram:0x96803b | 0 | COPY | unique:0x9683d8:8 | unique:0x9683d0:8 |
| ram:0x96803c | 0 | COPY | unique:0x9683e0:8 | unique:0x9683d8:8 |
| ram:0x96803d | 0 | COPY | unique:0x9683e8:8 | unique:0x9683e0:8 |
| ram:0x96803e | 0 | COPY | unique:0x9683f0:8 | unique:0x9683e8:8 |
| ram:0x96803f | 0 | COPY | unique:0x9683f8:8 | unique:0x9683f0:8 |
| ram:0x968040 | 0 | COPY | unique:0x968400:8 | unique:0x9683f8:8 |
| ram:0x968041 | 0 | COPY | unique:0x968408:8 | unique:0x968400:8 |
| ram:0x968042 | 0 | COPY | unique:0x968410:8 | unique:0x968408:8 |
| ram:0x968043 | 0 | COPY | unique:0x968418:8 | unique:0x968410:8 |
| ram:0x968044 | 0 | COPY | unique:0x968420:8 | unique:0x968418:8 |
| ram:0x968045 | 0 | COPY | unique:0x968428:8 | unique:0x968420:8 |
| ram:0x968046 | 0 | COPY | unique:0x968430:8 | unique:0x968428:8 |
| ram:0x968047 | 0 | COPY | unique:0x968438:8 | unique:0x968430:8 |
| ram:0x968048 | 0 | COPY | unique:0x968440:8 | unique:0x968438:8 |
| ram:0x968049 | 0 | COPY | unique:0x968448:8 | unique:0x968440:8 |
| ram:0x96804a | 0 | COPY | unique:0x968450:8 | unique:0x968448:8 |
| ram:0x96804b | 0 | COPY | unique:0x968458:8 | unique:0x968450:8 |
| ram:0x96804c | 0 | COPY | unique:0x968460:8 | unique:0x968458:8 |
| ram:0x96804d | 0 | COPY | unique:0x968468:8 | unique:0x968460:8 |
| ram:0x96804e | 0 | COPY | unique:0x968470:8 | unique:0x968468:8 |
| ram:0x96804f | 0 | COPY | unique:0x968478:8 | unique:0x968470:8 |
| ram:0x968050 | 0 | COPY | unique:0x968480:8 | unique:0x968478:8 |
| ram:0x968051 | 0 | COPY | unique:0x968488:8 | unique:0x968480:8 |
| ram:0x968052 | 0 | COPY | unique:0x968490:8 | unique:0x968488:8 |
| ram:0x968053 | 0 | COPY | unique:0x968498:8 | unique:0x968490:8 |
| ram:0x968054 | 0 | COPY | unique:0x9684a0:8 | unique:0x968498:8 |
| ram:0x968055 | 0 | COPY | unique:0x9684a8:8 | unique:0x9684a0:8 |
| ram:0x968056 | 0 | COPY | unique:0x9684b0:8 | unique:0x9684a8:8 |
| ram:0x968057 | 0 | COPY | unique:0x9684b8:8 | unique:0x9684b0:8 |
| ram:0x968058 | 0 | COPY | unique:0x9684c0:8 | unique:0x9684b8:8 |
| ram:0x968059 | 0 | COPY | unique:0x9684c8:8 | unique:0x9684c0:8 |
| ram:0x96805a | 0 | COPY | unique:0x9684d0:8 | unique:0x9684c8:8 |
| ram:0x96805b | 0 | COPY | unique:0x9684d8:8 | unique:0x9684d0:8 |
| ram:0x96805c | 0 | COPY | unique:0x9684e0:8 | unique:0x9684d8:8 |
| ram:0x96805d | 0 | COPY | unique:0x9684e8:8 | unique:0x9684e0:8 |
| ram:0x96805e | 0 | COPY | unique:0x9684f0:8 | unique:0x9684e8:8 |
| ram:0x96805f | 0 | COPY | unique:0x9684f8:8 | unique:0x9684f0:8 |
| ram:0x968060 | 0 | COPY | unique:0x968500:8 | unique:0x9684f8:8 |
| ram:0x968061 | 0 | COPY | unique:0x968508:8 | unique:0x968500:8 |
| ram:0x968062 | 0 | COPY | unique:0x968510:8 | unique:0x968508:8 |
| ram:0x968063 | 0 | COPY | unique:0x968518:8 | unique:0x968510:8 |
| ram:0x968064 | 0 | INT_ADD | unique:0x969000:8 | unique:0x968518:8, const:0x20:8 |
| ram:0x968065 | 0 | LOAD | unique:0x969008:4 | const:0x1:8, unique:0x969000:8 |
| ram:0x968066 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F0([function entry])
  B_F0_1["block 1"]
  ENTRY_F0 -->|entry e1| B_F0_1
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 102 | 4 bytes | read | 32 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O103 (F0/V1), O104 (F0/V2), O105 (F0/V3), O106 (F0/V4), O107 (F0/V5), O108 (F0/V6), O109 (F0/V7), O110 (F0/V8), O111 (F0/V9), O112 (F0/V10), O113 (F0/V11), O114 (F0/V12), O115 (F0/V13), O116 (F0/V14), O117 (F0/V15), O118 (F0/V16), O119 (F0/V17), O120 (F0/V18), O121 (F0/V19), O122 (F0/V20), O123 (F0/V21), O124 (F0/V22), O125 (F0/V23), O126 (F0/V24), O127 (F0/V25), O128 (F0/V26), O129 (F0/V27), O130 (F0/V28), O131 (F0/V29), O132 (F0/V30), O133 (F0/V31), O134 (F0/V32), O135 (F0/V33), O136 (F0/V34), O137 (F0/V35), O138 (F0/V36), O139 (F0/V37), O140 (F0/V38), O141 (F0/V39), O142 (F0/V40), O143 (F0/V41), O144 (F0/V42), O145 (F0/V43), O146 (F0/V44), O147 (F0/V45), O148 (F0/V46), O149 (F0/V47), O150 (F0/V48), O151 (F0/V49), O152 (F0/V50), O153 (F0/V51), O154 (F0/V52), O155 (F0/V53), O156 (F0/V54), O157 (F0/V55), O158 (F0/V56), O159 (F0/V57), O160 (F0/V58), O161 (F0/V59), O162 (F0/V60), O163 (F0/V61), O164 (F0/V62), O165 (F0/V63), O166 (F0/V64), O167 (F0/V65), O168 (F0/V66), O169 (F0/V67), O170 (F0/V68), O171 (F0/V69), O172 (F0/V70), O173 (F0/V71), O174 (F0/V72), O175 (F0/V73), O176 (F0/V74), O177 (F0/V75), O178 (F0/V76), O179 (F0/V77), O180 (F0/V78), O181 (F0/V79), O182 (F0/V80), O183 (F0/V81), O184 (F0/V82), O185 (F0/V83), O186 (F0/V84), O187 (F0/V85), O188 (F0/V86), O189 (F0/V87), O190 (F0/V88), O191 (F0/V89), O192 (F0/V90), O193 (F0/V91), O194 (F0/V92), O195 (F0/V93), O196 (F0/V94), O197 (F0/V95), O198 (F0/V96), O199 (F0/V97), O200 (F0/V98), O201 (F0/V99), O202 (F0/V100), O205 (F0/V103) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O103, O104, O105, O106, O107, O108, O109, O110, O111, O112, O113, O114, O115, O116, O117, O118, O119, O120, O121, O122, O123, O124, O125, O126, O127, O128, O129, O130, O131, O132, O133, O134, O135, O136, O137, O138, O139, O140, O141, O142, O143, O144, O145, O146, O147, O148, O149, O150, O151, O152, O153, O154, O155, O156, O157, O158, O159, O160, O161, O162, O163, O164, O165, O166, O167, O168, O169, O170, O171, O172, O173, O174, O175, O176, O177, O178, O179, O180, O181, O182, O183, O184, O185, O186, O187, O188, O189, O190, O191, O192, O193, O194, O195, O196, O197, O198, O199, O200, O201, O202, O205 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | no | +0x20/4B / R | F0 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | unknown origin | - | - | unknown |
| G1 | unknown origin | - | - | unknown |
| G2 | unknown origin | - | - | unknown |
| G3 | unknown origin | - | - | unknown |
| G4 | unknown origin | - | - | unknown |
| G5 | unknown origin | - | - | unknown |
| G6 | unknown origin | - | - | unknown |
| G7 | unknown origin | - | - | unknown |
| G8 | unknown origin | - | - | unknown |
| G9 | unknown origin | - | - | unknown |
| G10 | unknown origin | - | - | unknown |
| G11 | unknown origin | - | - | unknown |
| G12 | unknown origin | - | - | unknown |
| G13 | unknown origin | - | - | unknown |
| G14 | unknown origin | - | - | unknown |
| G15 | unknown origin | - | - | unknown |
| G16 | unknown origin | - | - | unknown |
| G17 | unknown origin | - | - | unknown |
| G18 | unknown origin | - | - | unknown |
| G19 | unknown origin | - | - | unknown |
| G20 | unknown origin | - | - | unknown |
| G21 | unknown origin | - | - | unknown |
| G22 | unknown origin | - | - | unknown |
| G23 | unknown origin | - | - | unknown |
| G24 | unknown origin | - | - | unknown |
| G25 | unknown origin | - | - | unknown |
| G26 | unknown origin | - | - | unknown |
| G27 | unknown origin | - | - | unknown |
| G28 | unknown origin | - | - | unknown |
| G29 | unknown origin | - | - | unknown |
| G30 | unknown origin | - | - | unknown |
| G31 | unknown origin | - | - | unknown |
| G32 | unknown origin | - | - | unknown |
| G33 | unknown origin | - | - | unknown |
| G34 | unknown origin | - | - | unknown |
| G35 | unknown origin | - | - | unknown |
| G36 | unknown origin | - | - | unknown |
| G37 | unknown origin | - | - | unknown |
| G38 | unknown origin | - | - | unknown |
| G39 | unknown origin | - | - | unknown |
| G40 | unknown origin | - | - | unknown |
| G41 | unknown origin | - | - | unknown |
| G42 | unknown origin | - | - | unknown |
| G43 | unknown origin | - | - | unknown |
| G44 | unknown origin | - | - | unknown |
| G45 | unknown origin | - | - | unknown |
| G46 | unknown origin | - | - | unknown |
| G47 | unknown origin | - | - | unknown |
| G48 | unknown origin | - | - | unknown |
| G49 | unknown origin | - | - | unknown |
| G50 | unknown origin | - | - | unknown |
| G51 | unknown origin | - | - | unknown |
| G52 | unknown origin | - | - | unknown |
| G53 | unknown origin | - | - | unknown |
| G54 | unknown origin | - | - | unknown |
| G55 | unknown origin | - | - | unknown |
| G56 | unknown origin | - | - | unknown |
| G57 | unknown origin | - | - | unknown |
| G58 | unknown origin | - | - | unknown |
| G59 | unknown origin | - | - | unknown |
| G60 | unknown origin | - | - | unknown |
| G61 | unknown origin | - | - | unknown |
| G62 | unknown origin | - | - | unknown |
| G63 | unknown origin | - | - | unknown |
| G64 | unknown origin | - | - | unknown |
| G65 | unknown origin | - | - | unknown |
| G66 | unknown origin | - | - | unknown |
| G67 | unknown origin | - | - | unknown |
| G68 | unknown origin | - | - | unknown |
| G69 | unknown origin | - | - | unknown |
| G70 | unknown origin | - | - | unknown |
| G71 | unknown origin | - | - | unknown |
| G72 | unknown origin | - | - | unknown |
| G73 | unknown origin | - | - | unknown |
| G74 | unknown origin | - | - | unknown |
| G75 | unknown origin | - | - | unknown |
| G76 | unknown origin | - | - | unknown |
| G77 | unknown origin | - | - | unknown |
| G78 | unknown origin | - | - | unknown |
| G79 | unknown origin | - | - | unknown |
| G80 | unknown origin | - | - | unknown |
| G81 | unknown origin | - | - | unknown |
| G82 | unknown origin | - | - | unknown |
| G83 | unknown origin | - | - | unknown |
| G84 | unknown origin | - | - | unknown |
| G85 | unknown origin | - | - | unknown |
| G86 | unknown origin | - | - | unknown |
| G87 | unknown origin | - | - | unknown |
| G88 | unknown origin | - | - | unknown |
| G89 | unknown origin | - | - | unknown |
| G90 | unknown origin | - | - | unknown |
| G91 | unknown origin | - | - | unknown |
| G92 | unknown origin | - | - | unknown |
| G93 | unknown origin | - | - | unknown |
| G94 | unknown origin | - | - | unknown |
| G95 | unknown origin | - | - | unknown |
| G96 | unknown origin | - | - | unknown |
| G97 | unknown origin | - | - | unknown |
| G98 | unknown origin | - | - | unknown |
| G99 | unknown origin | - | - | unknown |
| G100 | unknown origin | - | - | unknown |
| G101 | unknown origin | - | - | unknown |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O139 (pointer_transfer_depth_one_hundred / V37)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O101 (pointer_transfer_depth_one_hundred / op102)` |
| `O139 (pointer_transfer_depth_one_hundred / V37)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O101 (pointer_transfer_depth_one_hundred / op102)` |
| `O203 (pointer_transfer_depth_one_hundred / V101)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O101 (pointer_transfer_depth_one_hundred / op102)` |
| `O203 (pointer_transfer_depth_one_hundred / V101)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O101 (pointer_transfer_depth_one_hundred / op102)` |
| `O203 (pointer_transfer_depth_one_hundred / V101)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O101 (pointer_transfer_depth_one_hundred / op102)` |
| `O140 (pointer_transfer_depth_one_hundred / V38)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O37 (pointer_transfer_depth_one_hundred / op38)` |
| `O138 (pointer_transfer_depth_one_hundred / V36)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O36 (pointer_transfer_depth_one_hundred / op37)` |
| `O202 (pointer_transfer_depth_one_hundred / V100)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O101 (pointer_transfer_depth_one_hundred / op102)` |
| `O202 (pointer_transfer_depth_one_hundred / V100)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O101 (pointer_transfer_depth_one_hundred / op102)` |
| `O141 (pointer_transfer_depth_one_hundred / V39)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O38 (pointer_transfer_depth_one_hundred / op39)` |
| `O137 (pointer_transfer_depth_one_hundred / V35)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O35 (pointer_transfer_depth_one_hundred / op36)` |
| `O201 (pointer_transfer_depth_one_hundred / V99)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O99 (pointer_transfer_depth_one_hundred / op100)` |
| `O201 (pointer_transfer_depth_one_hundred / V99)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O99 (pointer_transfer_depth_one_hundred / op100)` |
| `O142 (pointer_transfer_depth_one_hundred / V40)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O39 (pointer_transfer_depth_one_hundred / op40)` |
| `O136 (pointer_transfer_depth_one_hundred / V34)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O34 (pointer_transfer_depth_one_hundred / op35)` |
| `O200 (pointer_transfer_depth_one_hundred / V98)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O98 (pointer_transfer_depth_one_hundred / op99)` |
| `O200 (pointer_transfer_depth_one_hundred / V98)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O98 (pointer_transfer_depth_one_hundred / op99)` |
| `O143 (pointer_transfer_depth_one_hundred / V41)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O40 (pointer_transfer_depth_one_hundred / op41)` |
| `O135 (pointer_transfer_depth_one_hundred / V33)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O33 (pointer_transfer_depth_one_hundred / op34)` |
| `O199 (pointer_transfer_depth_one_hundred / V97)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O97 (pointer_transfer_depth_one_hundred / op98)` |
| `O199 (pointer_transfer_depth_one_hundred / V97)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O97 (pointer_transfer_depth_one_hundred / op98)` |
| `O144 (pointer_transfer_depth_one_hundred / V42)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O41 (pointer_transfer_depth_one_hundred / op42)` |
| `O134 (pointer_transfer_depth_one_hundred / V32)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O32 (pointer_transfer_depth_one_hundred / op33)` |
| `O198 (pointer_transfer_depth_one_hundred / V96)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O96 (pointer_transfer_depth_one_hundred / op97)` |
| `O198 (pointer_transfer_depth_one_hundred / V96)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O96 (pointer_transfer_depth_one_hundred / op97)` |
| `O145 (pointer_transfer_depth_one_hundred / V43)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O42 (pointer_transfer_depth_one_hundred / op43)` |
| `O133 (pointer_transfer_depth_one_hundred / V31)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O31 (pointer_transfer_depth_one_hundred / op32)` |
| `O197 (pointer_transfer_depth_one_hundred / V95)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O95 (pointer_transfer_depth_one_hundred / op96)` |
| `O197 (pointer_transfer_depth_one_hundred / V95)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O95 (pointer_transfer_depth_one_hundred / op96)` |
| `O146 (pointer_transfer_depth_one_hundred / V44)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O43 (pointer_transfer_depth_one_hundred / op44)` |
| `O132 (pointer_transfer_depth_one_hundred / V30)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O30 (pointer_transfer_depth_one_hundred / op31)` |
| `O196 (pointer_transfer_depth_one_hundred / V94)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O94 (pointer_transfer_depth_one_hundred / op95)` |
| `O196 (pointer_transfer_depth_one_hundred / V94)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O94 (pointer_transfer_depth_one_hundred / op95)` |
| `O147 (pointer_transfer_depth_one_hundred / V45)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O44 (pointer_transfer_depth_one_hundred / op45)` |
| `O131 (pointer_transfer_depth_one_hundred / V29)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O29 (pointer_transfer_depth_one_hundred / op30)` |
| `O195 (pointer_transfer_depth_one_hundred / V93)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O93 (pointer_transfer_depth_one_hundred / op94)` |
| `O195 (pointer_transfer_depth_one_hundred / V93)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O93 (pointer_transfer_depth_one_hundred / op94)` |
| `O148 (pointer_transfer_depth_one_hundred / V46)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O45 (pointer_transfer_depth_one_hundred / op46)` |
| `O130 (pointer_transfer_depth_one_hundred / V28)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O28 (pointer_transfer_depth_one_hundred / op29)` |
| `O194 (pointer_transfer_depth_one_hundred / V92)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O92 (pointer_transfer_depth_one_hundred / op93)` |
| `O194 (pointer_transfer_depth_one_hundred / V92)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O92 (pointer_transfer_depth_one_hundred / op93)` |
| `O149 (pointer_transfer_depth_one_hundred / V47)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O46 (pointer_transfer_depth_one_hundred / op47)` |
| `O129 (pointer_transfer_depth_one_hundred / V27)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O27 (pointer_transfer_depth_one_hundred / op28)` |
| `O193 (pointer_transfer_depth_one_hundred / V91)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O91 (pointer_transfer_depth_one_hundred / op92)` |
| `O193 (pointer_transfer_depth_one_hundred / V91)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O91 (pointer_transfer_depth_one_hundred / op92)` |
| `O150 (pointer_transfer_depth_one_hundred / V48)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O47 (pointer_transfer_depth_one_hundred / op48)` |
| `O128 (pointer_transfer_depth_one_hundred / V26)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O26 (pointer_transfer_depth_one_hundred / op27)` |
| `O192 (pointer_transfer_depth_one_hundred / V90)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O90 (pointer_transfer_depth_one_hundred / op91)` |
| `O192 (pointer_transfer_depth_one_hundred / V90)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O90 (pointer_transfer_depth_one_hundred / op91)` |
| `O151 (pointer_transfer_depth_one_hundred / V49)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O48 (pointer_transfer_depth_one_hundred / op49)` |
| `O127 (pointer_transfer_depth_one_hundred / V25)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O25 (pointer_transfer_depth_one_hundred / op26)` |
| `O191 (pointer_transfer_depth_one_hundred / V89)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O89 (pointer_transfer_depth_one_hundred / op90)` |
| `O191 (pointer_transfer_depth_one_hundred / V89)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O89 (pointer_transfer_depth_one_hundred / op90)` |
| `O152 (pointer_transfer_depth_one_hundred / V50)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O49 (pointer_transfer_depth_one_hundred / op50)` |
| `O126 (pointer_transfer_depth_one_hundred / V24)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O24 (pointer_transfer_depth_one_hundred / op25)` |
| `O190 (pointer_transfer_depth_one_hundred / V88)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O88 (pointer_transfer_depth_one_hundred / op89)` |
| `O190 (pointer_transfer_depth_one_hundred / V88)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O88 (pointer_transfer_depth_one_hundred / op89)` |
| `O153 (pointer_transfer_depth_one_hundred / V51)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O50 (pointer_transfer_depth_one_hundred / op51)` |
| `O125 (pointer_transfer_depth_one_hundred / V23)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O23 (pointer_transfer_depth_one_hundred / op24)` |
| `O189 (pointer_transfer_depth_one_hundred / V87)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O87 (pointer_transfer_depth_one_hundred / op88)` |
| `O189 (pointer_transfer_depth_one_hundred / V87)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O87 (pointer_transfer_depth_one_hundred / op88)` |
| `O154 (pointer_transfer_depth_one_hundred / V52)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O51 (pointer_transfer_depth_one_hundred / op52)` |
| `O124 (pointer_transfer_depth_one_hundred / V22)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O22 (pointer_transfer_depth_one_hundred / op23)` |
| `O188 (pointer_transfer_depth_one_hundred / V86)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O86 (pointer_transfer_depth_one_hundred / op87)` |
| `O188 (pointer_transfer_depth_one_hundred / V86)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O86 (pointer_transfer_depth_one_hundred / op87)` |
| `O155 (pointer_transfer_depth_one_hundred / V53)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O52 (pointer_transfer_depth_one_hundred / op53)` |
| `O123 (pointer_transfer_depth_one_hundred / V21)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O21 (pointer_transfer_depth_one_hundred / op22)` |
| `O187 (pointer_transfer_depth_one_hundred / V85)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O85 (pointer_transfer_depth_one_hundred / op86)` |
| `O187 (pointer_transfer_depth_one_hundred / V85)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O85 (pointer_transfer_depth_one_hundred / op86)` |
| `O156 (pointer_transfer_depth_one_hundred / V54)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O53 (pointer_transfer_depth_one_hundred / op54)` |
| `O122 (pointer_transfer_depth_one_hundred / V20)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O20 (pointer_transfer_depth_one_hundred / op21)` |
| `O186 (pointer_transfer_depth_one_hundred / V84)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O84 (pointer_transfer_depth_one_hundred / op85)` |
| `O186 (pointer_transfer_depth_one_hundred / V84)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O84 (pointer_transfer_depth_one_hundred / op85)` |
| `O157 (pointer_transfer_depth_one_hundred / V55)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O54 (pointer_transfer_depth_one_hundred / op55)` |
| `O121 (pointer_transfer_depth_one_hundred / V19)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O19 (pointer_transfer_depth_one_hundred / op20)` |
| `O185 (pointer_transfer_depth_one_hundred / V83)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O83 (pointer_transfer_depth_one_hundred / op84)` |
| `O185 (pointer_transfer_depth_one_hundred / V83)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O83 (pointer_transfer_depth_one_hundred / op84)` |
| `O158 (pointer_transfer_depth_one_hundred / V56)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O55 (pointer_transfer_depth_one_hundred / op56)` |
| `O120 (pointer_transfer_depth_one_hundred / V18)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O18 (pointer_transfer_depth_one_hundred / op19)` |
| `O184 (pointer_transfer_depth_one_hundred / V82)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O82 (pointer_transfer_depth_one_hundred / op83)` |
| `O184 (pointer_transfer_depth_one_hundred / V82)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O82 (pointer_transfer_depth_one_hundred / op83)` |
| `O159 (pointer_transfer_depth_one_hundred / V57)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O56 (pointer_transfer_depth_one_hundred / op57)` |
| `O119 (pointer_transfer_depth_one_hundred / V17)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O17 (pointer_transfer_depth_one_hundred / op18)` |
| `O183 (pointer_transfer_depth_one_hundred / V81)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O81 (pointer_transfer_depth_one_hundred / op82)` |
| `O183 (pointer_transfer_depth_one_hundred / V81)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O81 (pointer_transfer_depth_one_hundred / op82)` |
| `O160 (pointer_transfer_depth_one_hundred / V58)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O57 (pointer_transfer_depth_one_hundred / op58)` |
| `O118 (pointer_transfer_depth_one_hundred / V16)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O16 (pointer_transfer_depth_one_hundred / op17)` |
| `O182 (pointer_transfer_depth_one_hundred / V80)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O80 (pointer_transfer_depth_one_hundred / op81)` |
| `O182 (pointer_transfer_depth_one_hundred / V80)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O80 (pointer_transfer_depth_one_hundred / op81)` |
| `O161 (pointer_transfer_depth_one_hundred / V59)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O58 (pointer_transfer_depth_one_hundred / op59)` |
| `O117 (pointer_transfer_depth_one_hundred / V15)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O15 (pointer_transfer_depth_one_hundred / op16)` |
| `O181 (pointer_transfer_depth_one_hundred / V79)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O79 (pointer_transfer_depth_one_hundred / op80)` |
| `O181 (pointer_transfer_depth_one_hundred / V79)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O79 (pointer_transfer_depth_one_hundred / op80)` |
| `O162 (pointer_transfer_depth_one_hundred / V60)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O59 (pointer_transfer_depth_one_hundred / op60)` |
| `O116 (pointer_transfer_depth_one_hundred / V14)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O14 (pointer_transfer_depth_one_hundred / op15)` |
| `O180 (pointer_transfer_depth_one_hundred / V78)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O78 (pointer_transfer_depth_one_hundred / op79)` |
| `O180 (pointer_transfer_depth_one_hundred / V78)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O78 (pointer_transfer_depth_one_hundred / op79)` |
| `O163 (pointer_transfer_depth_one_hundred / V61)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O60 (pointer_transfer_depth_one_hundred / op61)` |
| `O115 (pointer_transfer_depth_one_hundred / V13)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O13 (pointer_transfer_depth_one_hundred / op14)` |
| `O179 (pointer_transfer_depth_one_hundred / V77)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O77 (pointer_transfer_depth_one_hundred / op78)` |
| `O179 (pointer_transfer_depth_one_hundred / V77)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O77 (pointer_transfer_depth_one_hundred / op78)` |
| `O164 (pointer_transfer_depth_one_hundred / V62)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O61 (pointer_transfer_depth_one_hundred / op62)` |
| `O114 (pointer_transfer_depth_one_hundred / V12)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O12 (pointer_transfer_depth_one_hundred / op13)` |
| `O178 (pointer_transfer_depth_one_hundred / V76)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O76 (pointer_transfer_depth_one_hundred / op77)` |
| `O178 (pointer_transfer_depth_one_hundred / V76)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O76 (pointer_transfer_depth_one_hundred / op77)` |
| `O165 (pointer_transfer_depth_one_hundred / V63)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O62 (pointer_transfer_depth_one_hundred / op63)` |
| `O113 (pointer_transfer_depth_one_hundred / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O11 (pointer_transfer_depth_one_hundred / op12)` |
| `O177 (pointer_transfer_depth_one_hundred / V75)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O75 (pointer_transfer_depth_one_hundred / op76)` |
| `O177 (pointer_transfer_depth_one_hundred / V75)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O75 (pointer_transfer_depth_one_hundred / op76)` |
| `O166 (pointer_transfer_depth_one_hundred / V64)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O63 (pointer_transfer_depth_one_hundred / op64)` |
| `O112 (pointer_transfer_depth_one_hundred / V10)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O10 (pointer_transfer_depth_one_hundred / op11)` |
| `O176 (pointer_transfer_depth_one_hundred / V74)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O74 (pointer_transfer_depth_one_hundred / op75)` |
| `O176 (pointer_transfer_depth_one_hundred / V74)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O74 (pointer_transfer_depth_one_hundred / op75)` |
| `O167 (pointer_transfer_depth_one_hundred / V65)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O64 (pointer_transfer_depth_one_hundred / op65)` |
| `O111 (pointer_transfer_depth_one_hundred / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O9 (pointer_transfer_depth_one_hundred / op10)` |
| `O175 (pointer_transfer_depth_one_hundred / V73)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O73 (pointer_transfer_depth_one_hundred / op74)` |
| `O175 (pointer_transfer_depth_one_hundred / V73)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O73 (pointer_transfer_depth_one_hundred / op74)` |
| `O168 (pointer_transfer_depth_one_hundred / V66)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O65 (pointer_transfer_depth_one_hundred / op66)` |
| `O110 (pointer_transfer_depth_one_hundred / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O8 (pointer_transfer_depth_one_hundred / op9)` |
| `O174 (pointer_transfer_depth_one_hundred / V72)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O72 (pointer_transfer_depth_one_hundred / op73)` |
| `O174 (pointer_transfer_depth_one_hundred / V72)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O72 (pointer_transfer_depth_one_hundred / op73)` |
| `O169 (pointer_transfer_depth_one_hundred / V67)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O66 (pointer_transfer_depth_one_hundred / op67)` |
| `O109 (pointer_transfer_depth_one_hundred / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O7 (pointer_transfer_depth_one_hundred / op8)` |
| `O173 (pointer_transfer_depth_one_hundred / V71)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O71 (pointer_transfer_depth_one_hundred / op72)` |
| `O173 (pointer_transfer_depth_one_hundred / V71)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O71 (pointer_transfer_depth_one_hundred / op72)` |
| `O170 (pointer_transfer_depth_one_hundred / V68)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O67 (pointer_transfer_depth_one_hundred / op68)` |
| `O108 (pointer_transfer_depth_one_hundred / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O6 (pointer_transfer_depth_one_hundred / op7)` |
| `O172 (pointer_transfer_depth_one_hundred / V70)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O70 (pointer_transfer_depth_one_hundred / op71)` |
| `O172 (pointer_transfer_depth_one_hundred / V70)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O70 (pointer_transfer_depth_one_hundred / op71)` |
| `O171 (pointer_transfer_depth_one_hundred / V69)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O68 (pointer_transfer_depth_one_hundred / op69)` |
| `O107 (pointer_transfer_depth_one_hundred / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O5 (pointer_transfer_depth_one_hundred / op6)` |
| `O171 (pointer_transfer_depth_one_hundred / V69)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O69 (pointer_transfer_depth_one_hundred / op70)` |
| `O171 (pointer_transfer_depth_one_hundred / V69)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O69 (pointer_transfer_depth_one_hundred / op70)` |
| `O172 (pointer_transfer_depth_one_hundred / V70)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O69 (pointer_transfer_depth_one_hundred / op70)` |
| `O106 (pointer_transfer_depth_one_hundred / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O4 (pointer_transfer_depth_one_hundred / op5)` |
| `O170 (pointer_transfer_depth_one_hundred / V68)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O68 (pointer_transfer_depth_one_hundred / op69)` |
| `O170 (pointer_transfer_depth_one_hundred / V68)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O68 (pointer_transfer_depth_one_hundred / op69)` |
| `O173 (pointer_transfer_depth_one_hundred / V71)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O70 (pointer_transfer_depth_one_hundred / op71)` |
| `O105 (pointer_transfer_depth_one_hundred / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O3 (pointer_transfer_depth_one_hundred / op4)` |
| `O169 (pointer_transfer_depth_one_hundred / V67)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O67 (pointer_transfer_depth_one_hundred / op68)` |
| `O169 (pointer_transfer_depth_one_hundred / V67)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O67 (pointer_transfer_depth_one_hundred / op68)` |
| `O174 (pointer_transfer_depth_one_hundred / V72)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O71 (pointer_transfer_depth_one_hundred / op72)` |
| `O104 (pointer_transfer_depth_one_hundred / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O2 (pointer_transfer_depth_one_hundred / op3)` |
| `O168 (pointer_transfer_depth_one_hundred / V66)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O66 (pointer_transfer_depth_one_hundred / op67)` |
| `O168 (pointer_transfer_depth_one_hundred / V66)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O66 (pointer_transfer_depth_one_hundred / op67)` |
| `O175 (pointer_transfer_depth_one_hundred / V73)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O72 (pointer_transfer_depth_one_hundred / op73)` |
| `O103 (pointer_transfer_depth_one_hundred / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (pointer_transfer_depth_one_hundred / op2)` |
| `O167 (pointer_transfer_depth_one_hundred / V65)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O65 (pointer_transfer_depth_one_hundred / op66)` |
| `O167 (pointer_transfer_depth_one_hundred / V65)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O65 (pointer_transfer_depth_one_hundred / op66)` |
| `O176 (pointer_transfer_depth_one_hundred / V74)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O73 (pointer_transfer_depth_one_hundred / op74)` |
| `O205 (pointer_transfer_depth_one_hundred / V103)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O0 (pointer_transfer_depth_one_hundred / op1)` |
| `O166 (pointer_transfer_depth_one_hundred / V64)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O64 (pointer_transfer_depth_one_hundred / op65)` |
| `O166 (pointer_transfer_depth_one_hundred / V64)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O64 (pointer_transfer_depth_one_hundred / op65)` |
| `O177 (pointer_transfer_depth_one_hundred / V75)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O74 (pointer_transfer_depth_one_hundred / op75)` |
| `O165 (pointer_transfer_depth_one_hundred / V63)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O63 (pointer_transfer_depth_one_hundred / op64)` |
| `O165 (pointer_transfer_depth_one_hundred / V63)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O63 (pointer_transfer_depth_one_hundred / op64)` |
| `O178 (pointer_transfer_depth_one_hundred / V76)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O75 (pointer_transfer_depth_one_hundred / op76)` |
| `O164 (pointer_transfer_depth_one_hundred / V62)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O62 (pointer_transfer_depth_one_hundred / op63)` |
| `O164 (pointer_transfer_depth_one_hundred / V62)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O62 (pointer_transfer_depth_one_hundred / op63)` |
| `O179 (pointer_transfer_depth_one_hundred / V77)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O76 (pointer_transfer_depth_one_hundred / op77)` |
| `O163 (pointer_transfer_depth_one_hundred / V61)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O61 (pointer_transfer_depth_one_hundred / op62)` |
| `O163 (pointer_transfer_depth_one_hundred / V61)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O61 (pointer_transfer_depth_one_hundred / op62)` |
| `O180 (pointer_transfer_depth_one_hundred / V78)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O77 (pointer_transfer_depth_one_hundred / op78)` |
| `O162 (pointer_transfer_depth_one_hundred / V60)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O60 (pointer_transfer_depth_one_hundred / op61)` |
| `O162 (pointer_transfer_depth_one_hundred / V60)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O60 (pointer_transfer_depth_one_hundred / op61)` |
| `O181 (pointer_transfer_depth_one_hundred / V79)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O78 (pointer_transfer_depth_one_hundred / op79)` |
| `O161 (pointer_transfer_depth_one_hundred / V59)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O59 (pointer_transfer_depth_one_hundred / op60)` |
| `O161 (pointer_transfer_depth_one_hundred / V59)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O59 (pointer_transfer_depth_one_hundred / op60)` |
| `O182 (pointer_transfer_depth_one_hundred / V80)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O79 (pointer_transfer_depth_one_hundred / op80)` |
| `O160 (pointer_transfer_depth_one_hundred / V58)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O58 (pointer_transfer_depth_one_hundred / op59)` |
| `O160 (pointer_transfer_depth_one_hundred / V58)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O58 (pointer_transfer_depth_one_hundred / op59)` |
| `O183 (pointer_transfer_depth_one_hundred / V81)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O80 (pointer_transfer_depth_one_hundred / op81)` |
| `O159 (pointer_transfer_depth_one_hundred / V57)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O57 (pointer_transfer_depth_one_hundred / op58)` |
| `O159 (pointer_transfer_depth_one_hundred / V57)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O57 (pointer_transfer_depth_one_hundred / op58)` |
| `O184 (pointer_transfer_depth_one_hundred / V82)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O81 (pointer_transfer_depth_one_hundred / op82)` |
| `O158 (pointer_transfer_depth_one_hundred / V56)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O56 (pointer_transfer_depth_one_hundred / op57)` |
| `O158 (pointer_transfer_depth_one_hundred / V56)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O56 (pointer_transfer_depth_one_hundred / op57)` |
| `O185 (pointer_transfer_depth_one_hundred / V83)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O82 (pointer_transfer_depth_one_hundred / op83)` |
| `O157 (pointer_transfer_depth_one_hundred / V55)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O55 (pointer_transfer_depth_one_hundred / op56)` |
| `O157 (pointer_transfer_depth_one_hundred / V55)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O55 (pointer_transfer_depth_one_hundred / op56)` |
| `O186 (pointer_transfer_depth_one_hundred / V84)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O83 (pointer_transfer_depth_one_hundred / op84)` |
| `O156 (pointer_transfer_depth_one_hundred / V54)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O54 (pointer_transfer_depth_one_hundred / op55)` |
| `O156 (pointer_transfer_depth_one_hundred / V54)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O54 (pointer_transfer_depth_one_hundred / op55)` |
| `O187 (pointer_transfer_depth_one_hundred / V85)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O84 (pointer_transfer_depth_one_hundred / op85)` |
| `O155 (pointer_transfer_depth_one_hundred / V53)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O53 (pointer_transfer_depth_one_hundred / op54)` |
| `O155 (pointer_transfer_depth_one_hundred / V53)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O53 (pointer_transfer_depth_one_hundred / op54)` |
| `O188 (pointer_transfer_depth_one_hundred / V86)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O85 (pointer_transfer_depth_one_hundred / op86)` |
| `O154 (pointer_transfer_depth_one_hundred / V52)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O52 (pointer_transfer_depth_one_hundred / op53)` |
| `O154 (pointer_transfer_depth_one_hundred / V52)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O52 (pointer_transfer_depth_one_hundred / op53)` |
| `O189 (pointer_transfer_depth_one_hundred / V87)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O86 (pointer_transfer_depth_one_hundred / op87)` |
| `O153 (pointer_transfer_depth_one_hundred / V51)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O51 (pointer_transfer_depth_one_hundred / op52)` |
| `O153 (pointer_transfer_depth_one_hundred / V51)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O51 (pointer_transfer_depth_one_hundred / op52)` |
| `O190 (pointer_transfer_depth_one_hundred / V88)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O87 (pointer_transfer_depth_one_hundred / op88)` |
| `O152 (pointer_transfer_depth_one_hundred / V50)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O50 (pointer_transfer_depth_one_hundred / op51)` |
| `O152 (pointer_transfer_depth_one_hundred / V50)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O50 (pointer_transfer_depth_one_hundred / op51)` |
| `O191 (pointer_transfer_depth_one_hundred / V89)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O88 (pointer_transfer_depth_one_hundred / op89)` |
| `O151 (pointer_transfer_depth_one_hundred / V49)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O49 (pointer_transfer_depth_one_hundred / op50)` |
| `O151 (pointer_transfer_depth_one_hundred / V49)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O49 (pointer_transfer_depth_one_hundred / op50)` |
| `O192 (pointer_transfer_depth_one_hundred / V90)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O89 (pointer_transfer_depth_one_hundred / op90)` |
| `O150 (pointer_transfer_depth_one_hundred / V48)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O48 (pointer_transfer_depth_one_hundred / op49)` |
| `O150 (pointer_transfer_depth_one_hundred / V48)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O48 (pointer_transfer_depth_one_hundred / op49)` |
| `O193 (pointer_transfer_depth_one_hundred / V91)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O90 (pointer_transfer_depth_one_hundred / op91)` |
| `O149 (pointer_transfer_depth_one_hundred / V47)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O47 (pointer_transfer_depth_one_hundred / op48)` |
| `O149 (pointer_transfer_depth_one_hundred / V47)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O47 (pointer_transfer_depth_one_hundred / op48)` |
| `O194 (pointer_transfer_depth_one_hundred / V92)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O91 (pointer_transfer_depth_one_hundred / op92)` |
| `O148 (pointer_transfer_depth_one_hundred / V46)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O46 (pointer_transfer_depth_one_hundred / op47)` |
| `O148 (pointer_transfer_depth_one_hundred / V46)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O46 (pointer_transfer_depth_one_hundred / op47)` |
| `O195 (pointer_transfer_depth_one_hundred / V93)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O92 (pointer_transfer_depth_one_hundred / op93)` |
| `O147 (pointer_transfer_depth_one_hundred / V45)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O45 (pointer_transfer_depth_one_hundred / op46)` |
| `O147 (pointer_transfer_depth_one_hundred / V45)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O45 (pointer_transfer_depth_one_hundred / op46)` |
| `O196 (pointer_transfer_depth_one_hundred / V94)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O93 (pointer_transfer_depth_one_hundred / op94)` |
| `O146 (pointer_transfer_depth_one_hundred / V44)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O44 (pointer_transfer_depth_one_hundred / op45)` |
| `O146 (pointer_transfer_depth_one_hundred / V44)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O44 (pointer_transfer_depth_one_hundred / op45)` |
| `O197 (pointer_transfer_depth_one_hundred / V95)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O94 (pointer_transfer_depth_one_hundred / op95)` |
| `O145 (pointer_transfer_depth_one_hundred / V43)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O43 (pointer_transfer_depth_one_hundred / op44)` |
| `O145 (pointer_transfer_depth_one_hundred / V43)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O43 (pointer_transfer_depth_one_hundred / op44)` |
| `O198 (pointer_transfer_depth_one_hundred / V96)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O95 (pointer_transfer_depth_one_hundred / op96)` |
| `O144 (pointer_transfer_depth_one_hundred / V42)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O42 (pointer_transfer_depth_one_hundred / op43)` |
| `O144 (pointer_transfer_depth_one_hundred / V42)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O42 (pointer_transfer_depth_one_hundred / op43)` |
| `O199 (pointer_transfer_depth_one_hundred / V97)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O96 (pointer_transfer_depth_one_hundred / op97)` |
| `O143 (pointer_transfer_depth_one_hundred / V41)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O41 (pointer_transfer_depth_one_hundred / op42)` |
| `O143 (pointer_transfer_depth_one_hundred / V41)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O41 (pointer_transfer_depth_one_hundred / op42)` |
| `O200 (pointer_transfer_depth_one_hundred / V98)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O97 (pointer_transfer_depth_one_hundred / op98)` |
| `O142 (pointer_transfer_depth_one_hundred / V40)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O40 (pointer_transfer_depth_one_hundred / op41)` |
| `O142 (pointer_transfer_depth_one_hundred / V40)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O40 (pointer_transfer_depth_one_hundred / op41)` |
| `O201 (pointer_transfer_depth_one_hundred / V99)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O98 (pointer_transfer_depth_one_hundred / op99)` |
| `O141 (pointer_transfer_depth_one_hundred / V39)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O39 (pointer_transfer_depth_one_hundred / op40)` |
| `O141 (pointer_transfer_depth_one_hundred / V39)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O39 (pointer_transfer_depth_one_hundred / op40)` |
| `O202 (pointer_transfer_depth_one_hundred / V100)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O99 (pointer_transfer_depth_one_hundred / op100)` |
| `O140 (pointer_transfer_depth_one_hundred / V38)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O38 (pointer_transfer_depth_one_hundred / op39)` |
| `O140 (pointer_transfer_depth_one_hundred / V38)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O38 (pointer_transfer_depth_one_hundred / op39)` |
| `O139 (pointer_transfer_depth_one_hundred / V37)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O37 (pointer_transfer_depth_one_hundred / op38)` |
| `O138 (pointer_transfer_depth_one_hundred / V36)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O36 (pointer_transfer_depth_one_hundred / op37)` |
| `O137 (pointer_transfer_depth_one_hundred / V35)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O35 (pointer_transfer_depth_one_hundred / op36)` |
| `O136 (pointer_transfer_depth_one_hundred / V34)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O34 (pointer_transfer_depth_one_hundred / op35)` |
| `O135 (pointer_transfer_depth_one_hundred / V33)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O33 (pointer_transfer_depth_one_hundred / op34)` |
| `O134 (pointer_transfer_depth_one_hundred / V32)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O32 (pointer_transfer_depth_one_hundred / op33)` |
| `O133 (pointer_transfer_depth_one_hundred / V31)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O31 (pointer_transfer_depth_one_hundred / op32)` |
| `O132 (pointer_transfer_depth_one_hundred / V30)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O30 (pointer_transfer_depth_one_hundred / op31)` |
| `O131 (pointer_transfer_depth_one_hundred / V29)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O29 (pointer_transfer_depth_one_hundred / op30)` |
| `O130 (pointer_transfer_depth_one_hundred / V28)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O28 (pointer_transfer_depth_one_hundred / op29)` |
| `O129 (pointer_transfer_depth_one_hundred / V27)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O27 (pointer_transfer_depth_one_hundred / op28)` |
| `O128 (pointer_transfer_depth_one_hundred / V26)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O26 (pointer_transfer_depth_one_hundred / op27)` |
| `O127 (pointer_transfer_depth_one_hundred / V25)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O25 (pointer_transfer_depth_one_hundred / op26)` |
| `O126 (pointer_transfer_depth_one_hundred / V24)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O24 (pointer_transfer_depth_one_hundred / op25)` |
| `O125 (pointer_transfer_depth_one_hundred / V23)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O23 (pointer_transfer_depth_one_hundred / op24)` |
| `O124 (pointer_transfer_depth_one_hundred / V22)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O22 (pointer_transfer_depth_one_hundred / op23)` |
| `O123 (pointer_transfer_depth_one_hundred / V21)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O21 (pointer_transfer_depth_one_hundred / op22)` |
| `O122 (pointer_transfer_depth_one_hundred / V20)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O20 (pointer_transfer_depth_one_hundred / op21)` |
| `O121 (pointer_transfer_depth_one_hundred / V19)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O19 (pointer_transfer_depth_one_hundred / op20)` |
| `O120 (pointer_transfer_depth_one_hundred / V18)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O18 (pointer_transfer_depth_one_hundred / op19)` |
| `O119 (pointer_transfer_depth_one_hundred / V17)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O17 (pointer_transfer_depth_one_hundred / op18)` |
| `O118 (pointer_transfer_depth_one_hundred / V16)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O16 (pointer_transfer_depth_one_hundred / op17)` |
| `O117 (pointer_transfer_depth_one_hundred / V15)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O15 (pointer_transfer_depth_one_hundred / op16)` |
| `O116 (pointer_transfer_depth_one_hundred / V14)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O14 (pointer_transfer_depth_one_hundred / op15)` |
| `O115 (pointer_transfer_depth_one_hundred / V13)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O13 (pointer_transfer_depth_one_hundred / op14)` |
| `O114 (pointer_transfer_depth_one_hundred / V12)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O12 (pointer_transfer_depth_one_hundred / op13)` |
| `O113 (pointer_transfer_depth_one_hundred / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O11 (pointer_transfer_depth_one_hundred / op12)` |
| `O112 (pointer_transfer_depth_one_hundred / V10)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O10 (pointer_transfer_depth_one_hundred / op11)` |
| `O111 (pointer_transfer_depth_one_hundred / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O9 (pointer_transfer_depth_one_hundred / op10)` |
| `O110 (pointer_transfer_depth_one_hundred / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O8 (pointer_transfer_depth_one_hundred / op9)` |
| `O109 (pointer_transfer_depth_one_hundred / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O7 (pointer_transfer_depth_one_hundred / op8)` |
| `O108 (pointer_transfer_depth_one_hundred / V6)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O6 (pointer_transfer_depth_one_hundred / op7)` |
| `O107 (pointer_transfer_depth_one_hundred / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O5 (pointer_transfer_depth_one_hundred / op6)` |
| `O106 (pointer_transfer_depth_one_hundred / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O4 (pointer_transfer_depth_one_hundred / op5)` |
| `O105 (pointer_transfer_depth_one_hundred / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O3 (pointer_transfer_depth_one_hundred / op4)` |
| `O104 (pointer_transfer_depth_one_hundred / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O2 (pointer_transfer_depth_one_hundred / op3)` |
| `O103 (pointer_transfer_depth_one_hundred / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (pointer_transfer_depth_one_hundred / op2)` |
| `O205 (pointer_transfer_depth_one_hundred / V103)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O0 (pointer_transfer_depth_one_hundred / op1)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| - | - | - | - | - | - | - | No typed edge atoms | - | - | - | unknown |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| - | - | - | No conjunctive context references |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O103["F0 / V1"]
  O104["F0 / V2"]
  O105["F0 / V3"]
  O106["F0 / V4"]
  O107["F0 / V5"]
  O108["F0 / V6"]
  O109["F0 / V7"]
  O110["F0 / V8"]
  O111["F0 / V9"]
  O112["F0 / V10"]
  O113["F0 / V11"]
  O114["F0 / V12"]
  O115["F0 / V13"]
  O116["F0 / V14"]
  O117["F0 / V15"]
  O118["F0 / V16"]
  O119["F0 / V17"]
  O120["F0 / V18"]
  O121["F0 / V19"]
  O122["F0 / V20"]
  O123["F0 / V21"]
  O124["F0 / V22"]
  O125["F0 / V23"]
  O126["F0 / V24"]
  O127["F0 / V25"]
  O128["F0 / V26"]
  O129["F0 / V27"]
  O130["F0 / V28"]
  O131["F0 / V29"]
  O132["F0 / V30"]
  O133["F0 / V31"]
  O134["F0 / V32"]
  O135["F0 / V33"]
  O136["F0 / V34"]
  O137["F0 / V35"]
  O138["F0 / V36"]
  O139["F0 / V37"]
  O140["F0 / V38"]
  O141["F0 / V39"]
  O142["F0 / V40"]
  O143["F0 / V41"]
  O144["F0 / V42"]
  O145["F0 / V43"]
  O146["F0 / V44"]
  O147["F0 / V45"]
  O148["F0 / V46"]
  O149["F0 / V47"]
  O150["F0 / V48"]
  O151["F0 / V49"]
  O152["F0 / V50"]
  O153["F0 / V51"]
  O154["F0 / V52"]
  O155["F0 / V53"]
  O156["F0 / V54"]
  O157["F0 / V55"]
  O158["F0 / V56"]
  O159["F0 / V57"]
  O160["F0 / V58"]
  O161["F0 / V59"]
  O162["F0 / V60"]
  O163["F0 / V61"]
  O164["F0 / V62"]
  O165["F0 / V63"]
  O166["F0 / V64"]
  O167["F0 / V65"]
  O168["F0 / V66"]
  O169["F0 / V67"]
  O170["F0 / V68"]
  O171["F0 / V69"]
  O172["F0 / V70"]
  O173["F0 / V71"]
  O174["F0 / V72"]
  O175["F0 / V73"]
  O176["F0 / V74"]
  O177["F0 / V75"]
  O178["F0 / V76"]
  O179["F0 / V77"]
  O180["F0 / V78"]
  O181["F0 / V79"]
  O182["F0 / V80"]
  O183["F0 / V81"]
  O184["F0 / V82"]
  O185["F0 / V83"]
  O186["F0 / V84"]
  O187["F0 / V85"]
  O188["F0 / V86"]
  O189["F0 / V87"]
  O190["F0 / V88"]
  O191["F0 / V89"]
  O192["F0 / V90"]
  O193["F0 / V91"]
  O194["F0 / V92"]
  O195["F0 / V93"]
  O196["F0 / V94"]
  O197["F0 / V95"]
  O198["F0 / V96"]
  O199["F0 / V97"]
  O200["F0 / V98"]
  O201["F0 / V99"]
  O202["F0 / V100"]
  O203["F0 / V101"]
  O204["F0 / V102"]
  O205["F0 / V103"]
  O206["F0 / V104"]
  O207["F0 / V105"]
  O202 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O101| O203
  O205 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O0| O103
  O103 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O1| O104
  O104 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O2| O105
  O105 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O3| O106
  O106 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O4| O107
  O107 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O5| O108
  O108 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O6| O109
  O109 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O7| O110
  O110 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O8| O111
  O111 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O9| O112
  O112 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O10| O113
  O113 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O11| O114
  O114 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O12| O115
  O115 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O13| O116
  O116 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O14| O117
  O117 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O15| O118
  O118 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O16| O119
  O119 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O17| O120
  O120 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O18| O121
  O121 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O19| O122
  O122 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O20| O123
  O123 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O21| O124
  O124 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O22| O125
  O125 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O23| O126
  O126 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O24| O127
  O127 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O25| O128
  O128 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O26| O129
  O129 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O27| O130
  O130 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O28| O131
  O131 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O29| O132
  O132 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O30| O133
  O133 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O31| O134
  O134 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O32| O135
  O135 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O33| O136
  O136 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O34| O137
  O137 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O35| O138
  O138 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O36| O139
  O139 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O37| O140
  O140 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O38| O141
  O141 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O39| O142
  O142 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O40| O143
  O143 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O41| O144
  O144 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O42| O145
  O145 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O43| O146
  O146 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O44| O147
  O147 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O45| O148
  O148 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O46| O149
  O149 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O47| O150
  O150 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O48| O151
  O151 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O49| O152
  O152 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O50| O153
  O153 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O51| O154
  O154 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O52| O155
  O155 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O53| O156
  O156 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O54| O157
  O157 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O55| O158
  O158 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O56| O159
  O159 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O57| O160
  O160 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O58| O161
  O161 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O59| O162
  O162 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O60| O163
  O163 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O61| O164
  O164 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O62| O165
  O165 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O63| O166
  O166 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O64| O167
  O167 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O65| O168
  O168 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O66| O169
  O169 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O67| O170
  O170 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O68| O171
  O171 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O69| O172
  O172 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O70| O173
  O173 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O71| O174
  O174 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O72| O175
  O175 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O73| O176
  O176 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O74| O177
  O177 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O75| O178
  O178 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O76| O179
  O179 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O77| O180
  O180 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O78| O181
  O181 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O79| O182
  O182 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O80| O183
  O183 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O81| O184
  O184 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O82| O185
  O185 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O83| O186
  O186 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O84| O187
  O187 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O85| O188
  O188 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O86| O189
  O189 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O87| O190
  O190 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O88| O191
  O191 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O89| O192
  O192 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O90| O193
  O193 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O91| O194
  O194 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O92| O195
  O195 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O93| O196
  O196 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O94| O197
  O197 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O95| O198
  O198 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O96| O199
  O199 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O97| O200
  O200 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O98| O201
  O201 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O99| O202
  O202 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O100| O203
  O206 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O100| O203
  O207 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O101| O204
  O203 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O101| O204
  O205 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O0| O103
  O103 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O1| O104
  O104 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O2| O105
  O105 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O3| O106
  O106 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O4| O107
  O107 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O5| O108
  O108 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O6| O109
  O109 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O7| O110
  O110 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O8| O111
  O111 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O9| O112
  O112 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O10| O113
  O113 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O11| O114
  O114 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O12| O115
  O115 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O13| O116
  O116 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O14| O117
  O117 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O15| O118
  O118 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O16| O119
  O119 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O17| O120
  O120 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O18| O121
  O121 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O19| O122
  O122 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O20| O123
  O123 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O21| O124
  O124 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O22| O125
  O125 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O23| O126
  O126 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O24| O127
  O127 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O25| O128
  O128 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O26| O129
  O129 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O27| O130
  O130 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O28| O131
  O131 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O29| O132
  O132 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O30| O133
  O133 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O31| O134
  O134 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O32| O135
  O135 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O33| O136
  O136 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O34| O137
  O137 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O35| O138
  O138 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O36| O139
  O139 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O37| O140
  O140 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O38| O141
  O141 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O39| O142
  O142 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O40| O143
  O143 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O41| O144
  O144 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O42| O145
  O145 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O43| O146
  O146 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O44| O147
  O147 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O45| O148
  O148 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O46| O149
  O149 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O47| O150
  O150 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O48| O151
  O151 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O49| O152
  O152 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O50| O153
  O153 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O51| O154
  O154 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O52| O155
  O155 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O53| O156
  O156 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O54| O157
  O157 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O55| O158
  O158 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O56| O159
  O159 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O57| O160
  O160 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O58| O161
  O161 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O59| O162
  O162 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O60| O163
  O163 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O61| O164
  O164 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O62| O165
  O165 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O63| O166
  O166 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O64| O167
  O167 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O65| O168
  O168 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O66| O169
  O169 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O67| O170
  O170 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O68| O171
  O171 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O69| O172
  O172 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O70| O173
  O173 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O71| O174
  O174 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O72| O175
  O175 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O73| O176
  O176 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O74| O177
  O177 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O75| O178
  O178 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O76| O179
  O179 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O77| O180
  O180 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O78| O181
  O181 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O79| O182
  O182 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O80| O183
  O183 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O81| O184
  O184 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O82| O185
  O185 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O83| O186
  O186 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O84| O187
  O187 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O85| O188
  O188 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O86| O189
  O189 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O87| O190
  O190 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O88| O191
  O191 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O89| O192
  O192 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O90| O193
  O193 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O91| O194
  O194 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O92| O195
  O195 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O93| O196
  O196 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O94| O197
  O197 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O95| O198
  O198 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O96| O199
  O199 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O97| O200
  O200 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O98| O201
  O201 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O99| O202
  O202 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O101| O203
  O202 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O100| O203
  O202 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O100| O203
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +32 bytes | address calculation | O202 | unspecified | O203 | unspecified | 0 | `true` | must | 101 |
| exact bits | exact identity | O205 | [0,64) | O103 | [0,64) | - | `true` | must | 0 |
| exact bits | exact identity | O103 | [0,64) | O104 | [0,64) | - | `true` | must | 1 |
| exact bits | exact identity | O104 | [0,64) | O105 | [0,64) | - | `true` | must | 2 |
| exact bits | exact identity | O105 | [0,64) | O106 | [0,64) | - | `true` | must | 3 |
| exact bits | exact identity | O106 | [0,64) | O107 | [0,64) | - | `true` | must | 4 |
| exact bits | exact identity | O107 | [0,64) | O108 | [0,64) | - | `true` | must | 5 |
| exact bits | exact identity | O108 | [0,64) | O109 | [0,64) | - | `true` | must | 6 |
| exact bits | exact identity | O109 | [0,64) | O110 | [0,64) | - | `true` | must | 7 |
| exact bits | exact identity | O110 | [0,64) | O111 | [0,64) | - | `true` | must | 8 |
| exact bits | exact identity | O111 | [0,64) | O112 | [0,64) | - | `true` | must | 9 |
| exact bits | exact identity | O112 | [0,64) | O113 | [0,64) | - | `true` | must | 10 |
| exact bits | exact identity | O113 | [0,64) | O114 | [0,64) | - | `true` | must | 11 |
| exact bits | exact identity | O114 | [0,64) | O115 | [0,64) | - | `true` | must | 12 |
| exact bits | exact identity | O115 | [0,64) | O116 | [0,64) | - | `true` | must | 13 |
| exact bits | exact identity | O116 | [0,64) | O117 | [0,64) | - | `true` | must | 14 |
| exact bits | exact identity | O117 | [0,64) | O118 | [0,64) | - | `true` | must | 15 |
| exact bits | exact identity | O118 | [0,64) | O119 | [0,64) | - | `true` | must | 16 |
| exact bits | exact identity | O119 | [0,64) | O120 | [0,64) | - | `true` | must | 17 |
| exact bits | exact identity | O120 | [0,64) | O121 | [0,64) | - | `true` | must | 18 |
| exact bits | exact identity | O121 | [0,64) | O122 | [0,64) | - | `true` | must | 19 |
| exact bits | exact identity | O122 | [0,64) | O123 | [0,64) | - | `true` | must | 20 |
| exact bits | exact identity | O123 | [0,64) | O124 | [0,64) | - | `true` | must | 21 |
| exact bits | exact identity | O124 | [0,64) | O125 | [0,64) | - | `true` | must | 22 |
| exact bits | exact identity | O125 | [0,64) | O126 | [0,64) | - | `true` | must | 23 |
| exact bits | exact identity | O126 | [0,64) | O127 | [0,64) | - | `true` | must | 24 |
| exact bits | exact identity | O127 | [0,64) | O128 | [0,64) | - | `true` | must | 25 |
| exact bits | exact identity | O128 | [0,64) | O129 | [0,64) | - | `true` | must | 26 |
| exact bits | exact identity | O129 | [0,64) | O130 | [0,64) | - | `true` | must | 27 |
| exact bits | exact identity | O130 | [0,64) | O131 | [0,64) | - | `true` | must | 28 |
| exact bits | exact identity | O131 | [0,64) | O132 | [0,64) | - | `true` | must | 29 |
| exact bits | exact identity | O132 | [0,64) | O133 | [0,64) | - | `true` | must | 30 |
| exact bits | exact identity | O133 | [0,64) | O134 | [0,64) | - | `true` | must | 31 |
| exact bits | exact identity | O134 | [0,64) | O135 | [0,64) | - | `true` | must | 32 |
| exact bits | exact identity | O135 | [0,64) | O136 | [0,64) | - | `true` | must | 33 |
| exact bits | exact identity | O136 | [0,64) | O137 | [0,64) | - | `true` | must | 34 |
| exact bits | exact identity | O137 | [0,64) | O138 | [0,64) | - | `true` | must | 35 |
| exact bits | exact identity | O138 | [0,64) | O139 | [0,64) | - | `true` | must | 36 |
| exact bits | exact identity | O139 | [0,64) | O140 | [0,64) | - | `true` | must | 37 |
| exact bits | exact identity | O140 | [0,64) | O141 | [0,64) | - | `true` | must | 38 |
| exact bits | exact identity | O141 | [0,64) | O142 | [0,64) | - | `true` | must | 39 |
| exact bits | exact identity | O142 | [0,64) | O143 | [0,64) | - | `true` | must | 40 |
| exact bits | exact identity | O143 | [0,64) | O144 | [0,64) | - | `true` | must | 41 |
| exact bits | exact identity | O144 | [0,64) | O145 | [0,64) | - | `true` | must | 42 |
| exact bits | exact identity | O145 | [0,64) | O146 | [0,64) | - | `true` | must | 43 |
| exact bits | exact identity | O146 | [0,64) | O147 | [0,64) | - | `true` | must | 44 |
| exact bits | exact identity | O147 | [0,64) | O148 | [0,64) | - | `true` | must | 45 |
| exact bits | exact identity | O148 | [0,64) | O149 | [0,64) | - | `true` | must | 46 |
| exact bits | exact identity | O149 | [0,64) | O150 | [0,64) | - | `true` | must | 47 |
| exact bits | exact identity | O150 | [0,64) | O151 | [0,64) | - | `true` | must | 48 |
| exact bits | exact identity | O151 | [0,64) | O152 | [0,64) | - | `true` | must | 49 |
| exact bits | exact identity | O152 | [0,64) | O153 | [0,64) | - | `true` | must | 50 |
| exact bits | exact identity | O153 | [0,64) | O154 | [0,64) | - | `true` | must | 51 |
| exact bits | exact identity | O154 | [0,64) | O155 | [0,64) | - | `true` | must | 52 |
| exact bits | exact identity | O155 | [0,64) | O156 | [0,64) | - | `true` | must | 53 |
| exact bits | exact identity | O156 | [0,64) | O157 | [0,64) | - | `true` | must | 54 |
| exact bits | exact identity | O157 | [0,64) | O158 | [0,64) | - | `true` | must | 55 |
| exact bits | exact identity | O158 | [0,64) | O159 | [0,64) | - | `true` | must | 56 |
| exact bits | exact identity | O159 | [0,64) | O160 | [0,64) | - | `true` | must | 57 |
| exact bits | exact identity | O160 | [0,64) | O161 | [0,64) | - | `true` | must | 58 |
| exact bits | exact identity | O161 | [0,64) | O162 | [0,64) | - | `true` | must | 59 |
| exact bits | exact identity | O162 | [0,64) | O163 | [0,64) | - | `true` | must | 60 |
| exact bits | exact identity | O163 | [0,64) | O164 | [0,64) | - | `true` | must | 61 |
| exact bits | exact identity | O164 | [0,64) | O165 | [0,64) | - | `true` | must | 62 |
| exact bits | exact identity | O165 | [0,64) | O166 | [0,64) | - | `true` | must | 63 |
| exact bits | exact identity | O166 | [0,64) | O167 | [0,64) | - | `true` | must | 64 |
| exact bits | exact identity | O167 | [0,64) | O168 | [0,64) | - | `true` | must | 65 |
| exact bits | exact identity | O168 | [0,64) | O169 | [0,64) | - | `true` | must | 66 |
| exact bits | exact identity | O169 | [0,64) | O170 | [0,64) | - | `true` | must | 67 |
| exact bits | exact identity | O170 | [0,64) | O171 | [0,64) | - | `true` | must | 68 |
| exact bits | exact identity | O171 | [0,64) | O172 | [0,64) | - | `true` | must | 69 |
| exact bits | exact identity | O172 | [0,64) | O173 | [0,64) | - | `true` | must | 70 |
| exact bits | exact identity | O173 | [0,64) | O174 | [0,64) | - | `true` | must | 71 |
| exact bits | exact identity | O174 | [0,64) | O175 | [0,64) | - | `true` | must | 72 |
| exact bits | exact identity | O175 | [0,64) | O176 | [0,64) | - | `true` | must | 73 |
| exact bits | exact identity | O176 | [0,64) | O177 | [0,64) | - | `true` | must | 74 |
| exact bits | exact identity | O177 | [0,64) | O178 | [0,64) | - | `true` | must | 75 |
| exact bits | exact identity | O178 | [0,64) | O179 | [0,64) | - | `true` | must | 76 |
| exact bits | exact identity | O179 | [0,64) | O180 | [0,64) | - | `true` | must | 77 |
| exact bits | exact identity | O180 | [0,64) | O181 | [0,64) | - | `true` | must | 78 |
| exact bits | exact identity | O181 | [0,64) | O182 | [0,64) | - | `true` | must | 79 |
| exact bits | exact identity | O182 | [0,64) | O183 | [0,64) | - | `true` | must | 80 |
| exact bits | exact identity | O183 | [0,64) | O184 | [0,64) | - | `true` | must | 81 |
| exact bits | exact identity | O184 | [0,64) | O185 | [0,64) | - | `true` | must | 82 |
| exact bits | exact identity | O185 | [0,64) | O186 | [0,64) | - | `true` | must | 83 |
| exact bits | exact identity | O186 | [0,64) | O187 | [0,64) | - | `true` | must | 84 |
| exact bits | exact identity | O187 | [0,64) | O188 | [0,64) | - | `true` | must | 85 |
| exact bits | exact identity | O188 | [0,64) | O189 | [0,64) | - | `true` | must | 86 |
| exact bits | exact identity | O189 | [0,64) | O190 | [0,64) | - | `true` | must | 87 |
| exact bits | exact identity | O190 | [0,64) | O191 | [0,64) | - | `true` | must | 88 |
| exact bits | exact identity | O191 | [0,64) | O192 | [0,64) | - | `true` | must | 89 |
| exact bits | exact identity | O192 | [0,64) | O193 | [0,64) | - | `true` | must | 90 |
| exact bits | exact identity | O193 | [0,64) | O194 | [0,64) | - | `true` | must | 91 |
| exact bits | exact identity | O194 | [0,64) | O195 | [0,64) | - | `true` | must | 92 |
| exact bits | exact identity | O195 | [0,64) | O196 | [0,64) | - | `true` | must | 93 |
| exact bits | exact identity | O196 | [0,64) | O197 | [0,64) | - | `true` | must | 94 |
| exact bits | exact identity | O197 | [0,64) | O198 | [0,64) | - | `true` | must | 95 |
| exact bits | exact identity | O198 | [0,64) | O199 | [0,64) | - | `true` | must | 96 |
| exact bits | exact identity | O199 | [0,64) | O200 | [0,64) | - | `true` | must | 97 |
| exact bits | exact identity | O200 | [0,64) | O201 | [0,64) | - | `true` | must | 98 |
| exact bits | exact identity | O201 | [0,64) | O202 | [0,64) | - | `true` | must | 99 |
| computed dependency | address calculation | O202 | unspecified | O203 | unspecified | - | `true` | may | 100 |
| computed dependency | address calculation | O206 | unspecified | O203 | unspecified | - | `true` | may | 100 |
| computed dependency | memory load | O207 | unspecified | O204 | unspecified | - | `true` | may | 101 |
| computed dependency | memory load | O203 | unspecified | O204 | unspecified | - | `true` | may | 101 |
| same object | exact identity | O205 | [0,64) | O103 | [0,64) | - | `true` | must | 0 |
| same object | exact identity | O103 | [0,64) | O104 | [0,64) | - | `true` | must | 1 |
| same object | exact identity | O104 | [0,64) | O105 | [0,64) | - | `true` | must | 2 |
| same object | exact identity | O105 | [0,64) | O106 | [0,64) | - | `true` | must | 3 |
| same object | exact identity | O106 | [0,64) | O107 | [0,64) | - | `true` | must | 4 |
| same object | exact identity | O107 | [0,64) | O108 | [0,64) | - | `true` | must | 5 |
| same object | exact identity | O108 | [0,64) | O109 | [0,64) | - | `true` | must | 6 |
| same object | exact identity | O109 | [0,64) | O110 | [0,64) | - | `true` | must | 7 |
| same object | exact identity | O110 | [0,64) | O111 | [0,64) | - | `true` | must | 8 |
| same object | exact identity | O111 | [0,64) | O112 | [0,64) | - | `true` | must | 9 |
| same object | exact identity | O112 | [0,64) | O113 | [0,64) | - | `true` | must | 10 |
| same object | exact identity | O113 | [0,64) | O114 | [0,64) | - | `true` | must | 11 |
| same object | exact identity | O114 | [0,64) | O115 | [0,64) | - | `true` | must | 12 |
| same object | exact identity | O115 | [0,64) | O116 | [0,64) | - | `true` | must | 13 |
| same object | exact identity | O116 | [0,64) | O117 | [0,64) | - | `true` | must | 14 |
| same object | exact identity | O117 | [0,64) | O118 | [0,64) | - | `true` | must | 15 |
| same object | exact identity | O118 | [0,64) | O119 | [0,64) | - | `true` | must | 16 |
| same object | exact identity | O119 | [0,64) | O120 | [0,64) | - | `true` | must | 17 |
| same object | exact identity | O120 | [0,64) | O121 | [0,64) | - | `true` | must | 18 |
| same object | exact identity | O121 | [0,64) | O122 | [0,64) | - | `true` | must | 19 |
| same object | exact identity | O122 | [0,64) | O123 | [0,64) | - | `true` | must | 20 |
| same object | exact identity | O123 | [0,64) | O124 | [0,64) | - | `true` | must | 21 |
| same object | exact identity | O124 | [0,64) | O125 | [0,64) | - | `true` | must | 22 |
| same object | exact identity | O125 | [0,64) | O126 | [0,64) | - | `true` | must | 23 |
| same object | exact identity | O126 | [0,64) | O127 | [0,64) | - | `true` | must | 24 |
| same object | exact identity | O127 | [0,64) | O128 | [0,64) | - | `true` | must | 25 |
| same object | exact identity | O128 | [0,64) | O129 | [0,64) | - | `true` | must | 26 |
| same object | exact identity | O129 | [0,64) | O130 | [0,64) | - | `true` | must | 27 |
| same object | exact identity | O130 | [0,64) | O131 | [0,64) | - | `true` | must | 28 |
| same object | exact identity | O131 | [0,64) | O132 | [0,64) | - | `true` | must | 29 |
| same object | exact identity | O132 | [0,64) | O133 | [0,64) | - | `true` | must | 30 |
| same object | exact identity | O133 | [0,64) | O134 | [0,64) | - | `true` | must | 31 |
| same object | exact identity | O134 | [0,64) | O135 | [0,64) | - | `true` | must | 32 |
| same object | exact identity | O135 | [0,64) | O136 | [0,64) | - | `true` | must | 33 |
| same object | exact identity | O136 | [0,64) | O137 | [0,64) | - | `true` | must | 34 |
| same object | exact identity | O137 | [0,64) | O138 | [0,64) | - | `true` | must | 35 |
| same object | exact identity | O138 | [0,64) | O139 | [0,64) | - | `true` | must | 36 |
| same object | exact identity | O139 | [0,64) | O140 | [0,64) | - | `true` | must | 37 |
| same object | exact identity | O140 | [0,64) | O141 | [0,64) | - | `true` | must | 38 |
| same object | exact identity | O141 | [0,64) | O142 | [0,64) | - | `true` | must | 39 |
| same object | exact identity | O142 | [0,64) | O143 | [0,64) | - | `true` | must | 40 |
| same object | exact identity | O143 | [0,64) | O144 | [0,64) | - | `true` | must | 41 |
| same object | exact identity | O144 | [0,64) | O145 | [0,64) | - | `true` | must | 42 |
| same object | exact identity | O145 | [0,64) | O146 | [0,64) | - | `true` | must | 43 |
| same object | exact identity | O146 | [0,64) | O147 | [0,64) | - | `true` | must | 44 |
| same object | exact identity | O147 | [0,64) | O148 | [0,64) | - | `true` | must | 45 |
| same object | exact identity | O148 | [0,64) | O149 | [0,64) | - | `true` | must | 46 |
| same object | exact identity | O149 | [0,64) | O150 | [0,64) | - | `true` | must | 47 |
| same object | exact identity | O150 | [0,64) | O151 | [0,64) | - | `true` | must | 48 |
| same object | exact identity | O151 | [0,64) | O152 | [0,64) | - | `true` | must | 49 |
| same object | exact identity | O152 | [0,64) | O153 | [0,64) | - | `true` | must | 50 |
| same object | exact identity | O153 | [0,64) | O154 | [0,64) | - | `true` | must | 51 |
| same object | exact identity | O154 | [0,64) | O155 | [0,64) | - | `true` | must | 52 |
| same object | exact identity | O155 | [0,64) | O156 | [0,64) | - | `true` | must | 53 |
| same object | exact identity | O156 | [0,64) | O157 | [0,64) | - | `true` | must | 54 |
| same object | exact identity | O157 | [0,64) | O158 | [0,64) | - | `true` | must | 55 |
| same object | exact identity | O158 | [0,64) | O159 | [0,64) | - | `true` | must | 56 |
| same object | exact identity | O159 | [0,64) | O160 | [0,64) | - | `true` | must | 57 |
| same object | exact identity | O160 | [0,64) | O161 | [0,64) | - | `true` | must | 58 |
| same object | exact identity | O161 | [0,64) | O162 | [0,64) | - | `true` | must | 59 |
| same object | exact identity | O162 | [0,64) | O163 | [0,64) | - | `true` | must | 60 |
| same object | exact identity | O163 | [0,64) | O164 | [0,64) | - | `true` | must | 61 |
| same object | exact identity | O164 | [0,64) | O165 | [0,64) | - | `true` | must | 62 |
| same object | exact identity | O165 | [0,64) | O166 | [0,64) | - | `true` | must | 63 |
| same object | exact identity | O166 | [0,64) | O167 | [0,64) | - | `true` | must | 64 |
| same object | exact identity | O167 | [0,64) | O168 | [0,64) | - | `true` | must | 65 |
| same object | exact identity | O168 | [0,64) | O169 | [0,64) | - | `true` | must | 66 |
| same object | exact identity | O169 | [0,64) | O170 | [0,64) | - | `true` | must | 67 |
| same object | exact identity | O170 | [0,64) | O171 | [0,64) | - | `true` | must | 68 |
| same object | exact identity | O171 | [0,64) | O172 | [0,64) | - | `true` | must | 69 |
| same object | exact identity | O172 | [0,64) | O173 | [0,64) | - | `true` | must | 70 |
| same object | exact identity | O173 | [0,64) | O174 | [0,64) | - | `true` | must | 71 |
| same object | exact identity | O174 | [0,64) | O175 | [0,64) | - | `true` | must | 72 |
| same object | exact identity | O175 | [0,64) | O176 | [0,64) | - | `true` | must | 73 |
| same object | exact identity | O176 | [0,64) | O177 | [0,64) | - | `true` | must | 74 |
| same object | exact identity | O177 | [0,64) | O178 | [0,64) | - | `true` | must | 75 |
| same object | exact identity | O178 | [0,64) | O179 | [0,64) | - | `true` | must | 76 |
| same object | exact identity | O179 | [0,64) | O180 | [0,64) | - | `true` | must | 77 |
| same object | exact identity | O180 | [0,64) | O181 | [0,64) | - | `true` | must | 78 |
| same object | exact identity | O181 | [0,64) | O182 | [0,64) | - | `true` | must | 79 |
| same object | exact identity | O182 | [0,64) | O183 | [0,64) | - | `true` | must | 80 |
| same object | exact identity | O183 | [0,64) | O184 | [0,64) | - | `true` | must | 81 |
| same object | exact identity | O184 | [0,64) | O185 | [0,64) | - | `true` | must | 82 |
| same object | exact identity | O185 | [0,64) | O186 | [0,64) | - | `true` | must | 83 |
| same object | exact identity | O186 | [0,64) | O187 | [0,64) | - | `true` | must | 84 |
| same object | exact identity | O187 | [0,64) | O188 | [0,64) | - | `true` | must | 85 |
| same object | exact identity | O188 | [0,64) | O189 | [0,64) | - | `true` | must | 86 |
| same object | exact identity | O189 | [0,64) | O190 | [0,64) | - | `true` | must | 87 |
| same object | exact identity | O190 | [0,64) | O191 | [0,64) | - | `true` | must | 88 |
| same object | exact identity | O191 | [0,64) | O192 | [0,64) | - | `true` | must | 89 |
| same object | exact identity | O192 | [0,64) | O193 | [0,64) | - | `true` | must | 90 |
| same object | exact identity | O193 | [0,64) | O194 | [0,64) | - | `true` | must | 91 |
| same object | exact identity | O194 | [0,64) | O195 | [0,64) | - | `true` | must | 92 |
| same object | exact identity | O195 | [0,64) | O196 | [0,64) | - | `true` | must | 93 |
| same object | exact identity | O196 | [0,64) | O197 | [0,64) | - | `true` | must | 94 |
| same object | exact identity | O197 | [0,64) | O198 | [0,64) | - | `true` | must | 95 |
| same object | exact identity | O198 | [0,64) | O199 | [0,64) | - | `true` | must | 96 |
| same object | exact identity | O199 | [0,64) | O200 | [0,64) | - | `true` | must | 97 |
| same object | exact identity | O200 | [0,64) | O201 | [0,64) | - | `true` | must | 98 |
| same object | exact identity | O201 | [0,64) | O202 | [0,64) | - | `true` | must | 99 |
| subobject / delta +32 bytes | address calculation | O202 | unspecified | O203 | unspecified | 0 | `true` | must | 101 |
| address expression / delta +32 bytes | address calculation | O202 | unspecified | O203 | unspecified | 0 | `true` | must | 100 |
| subobject / delta +32 bytes | address calculation | O202 | unspecified | O203 | unspecified | 0 | `true` | must | 100 |

## Independent machine oracle

### MUST

- All one hundred full-width transfers remain traversable within the configured depth budget.
- The leaf LOAD remains an exact four-byte observation at offset +0x20.

### MAY

- No candidate projection expected.

### MUST NOT

- Computed address arithmetic is promoted to exact pointer identity.

## Unresolved frontiers

- **opaque_address_root** at `pointer_transfer_depth_one_hundred/O102` / G0 / context C0: The field is anchored at a computed pointer view; its relationship to an earlier object remains unresolved.
