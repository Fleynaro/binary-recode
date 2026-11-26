# Example3TypedChildCallEndToEnd

## Overview

> Example 3: a typed caller with direct helpers, floating-point branches, and rand().

| Fact | Value |
| --- | --- |
| Entry | `0x0000000140333210` |
| Function interval (end exclusive) | `[0x0000000140333210, 0x0000000140333299)` |
| Input size | 137 bytes |
| Decoded instructions / Low P-Code operations | 36 / 110 |
| Native SSA operations / varnodes | 23 / 39 |
| Decoder | addrsize=2, opsize=1, rexprefix=0, longMode=1 |

## Exact function bytes

<details>
<summary>Show exact input bytes</summary>

```text
48 89 5c 24 08 57 48 83 ec 40 0f 29 74 24 30 8b
fa 48 8b d9 0f 29 7c 24 20 e8 c6 84 ff ff 48 8b
cb 0f 28 f8 e8 a7 83 ff ff 0f 28 f0 85 ff 74 24
f3 0f 5c f7 40 0f b6 c7 66 0f 6e c8 0f 5b c9 f3
0f 59 0d 79 fd 50 01 f3 0f 59 f1 f3 0f 58 f7 0f
28 c6 eb 20 e8 a7 27 3d 01 f3 0f 5c f7 66 0f 6e
c0 0f 5b c0 f3 0f 59 05 fc d1 53 01 f3 0f 59 c6
f3 0f 58 c7 48 8b 5c 24 50 0f 28 74 24 30 0f 28
7c 24 20 48 83 c4 40 5f c3
```

</details>

## Decompiler input

<details>
<summary>Show symbols, signature, variables, types, and decoder context</summary>

- **Input mode:** bounded x86-64 function bytes decoded with `x86-64.sla`
- **Entry:** `0x0000000140333210`
- **Function end (exclusive):** `0x0000000140333299`
- **Context:** addrsize=2, opsize=1, rexprefix=0, longMode=1

### Input symbols

| Address | Name | Namespace | Kind | Type / size | Attributes |
| --- | --- | --- | --- | --- | --- |
| `0x0000000140333210` | FUN_140333210 | _global_ | function | _unspecified_ | _none_ |
| `0x0000000141705a10` | rand | _global_ | function | _unspecified_ | _none_ |

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | int |
| Calling convention | __fastcall |
| Full prototype | int __fastcall (undefined8 param_1 @ register:0x0000000000000008:8, int param_2 @ register:0x0000000000000010:4) → register:0x0000000000000000:4 |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| param_1 | undefined8 | `register:0x0000000000000008:8` |
| param_2 | int | `register:0x0000000000000010:4` |

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| local_res8 | undefined8 | `stack:0x0000000000000008:8` | 0 | no |
| local_18 | undefined1[16] | `stack:0xffffffffffffffe8:16` | 0 | no |
| local_28 | undefined1[16] | `stack:0xffffffffffffffd8:16` | 0 | no |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| int | 4 bytes | signed integer | true | _no additional definition_ |
| undefined1 | 1 bytes | unsigned integer | true | _no additional definition_ |
| undefined1[16] | 16 bytes | array | true | Element type: undefined1<br/>Element count: 16 |
| undefined8 | 8 bytes | unsigned integer | true | _no additional definition_ |

</details>

## Low P-Code + ASM

Each instruction expands to its decoded ASM and corresponding readable Low P-Code.

<details>
<summary>Show 36 instructions and 110 Low P-Code operations</summary>

<details>
<summary><code>0x0000000140333210</code> &nbsp; <code>MOV qword ptr [RSP + 0x8],RBX</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_1:8 = INT_ADD(0x8:8, RSP)
unique_2:8 = COPY(RBX)
STORE<ram>(unique_1:8, unique_2:8)
```

</details>

<details>
<summary><code>0x0000000140333215</code> &nbsp; <code>PUSH RDI</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_3:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE<ram>(RSP, unique_3:8)
```

</details>

<details>
<summary><code>0x0000000140333216</code> &nbsp; <code>SUB RSP,0x40</code> &nbsp; &middot; &nbsp; 9 Low P-Code ops</summary>

```text
CF = INT_LESS(RSP, 0x40:8)
OF = INT_SBORROW(RSP, 0x40:8)
RSP = INT_SUB(RSP, 0x40:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_4:8 = INT_AND(RSP, 0xff:8)
unique_5:1 = POPCOUNT(unique_4:8)
unique_6:1 = INT_AND(unique_5:1, 0x1:1)
PF = INT_EQUAL(unique_6:1, 0x0:1)
```

</details>

<details>
<summary><code>0x000000014033321a</code> &nbsp; <code>MOVAPS xmmword ptr [RSP + 0x30], XMM6</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_1:8 = INT_ADD(0x30:8, RSP)
unique_7:16 = COPY(XMM6)
STORE<ram>(unique_1:8, unique_7:16)
```

</details>

<details>
<summary><code>0x000000014033321f</code> &nbsp; <code>MOV EDI,EDX</code> &nbsp; &middot; &nbsp; 2 Low P-Code ops</summary>

```text
EDI = COPY(EDX)
RDI = INT_ZEXT(EDI)
```

</details>

<details>
<summary><code>0x0000000140333221</code> &nbsp; <code>MOV RBX,RCX</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
RBX = COPY(RCX)
```

</details>

<details>
<summary><code>0x0000000140333224</code> &nbsp; <code>MOVAPS xmmword ptr [RSP + 0x20], XMM7</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_1:8 = INT_ADD(0x20:8, RSP)
unique_7:16 = COPY(XMM7)
STORE<ram>(unique_1:8, unique_7:16)
```

</details>

<details>
<summary><code>0x0000000140333229</code> &nbsp; <code>CALL 0x14032b6f4</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE<ram>(RSP, 0x14033322e:8)
CALL(first_helper)
```

</details>

<details>
<summary><code>0x000000014033322e</code> &nbsp; <code>MOV RCX,RBX</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
RCX = COPY(RBX)
```

</details>

<details>
<summary><code>0x0000000140333231</code> &nbsp; <code>MOVAPS XMM7, XMM0</code> &nbsp; &middot; &nbsp; 4 Low P-Code ops</summary>

```text
XMM7_low32 = COPY(XMM0_low32)
register_0x13c4:4 = COPY(register_0x1204:4)
register_0x13c8:4 = COPY(register_0x1208:4)
register_0x13cc:4 = COPY(register_0x120c:4)
```

</details>

<details>
<summary><code>0x0000000140333234</code> &nbsp; <code>CALL 0x14032b5e0</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE<ram>(RSP, 0x140333239:8)
CALL(second_helper)
```

</details>

<details>
<summary><code>0x0000000140333239</code> &nbsp; <code>MOVAPS XMM6, XMM0</code> &nbsp; &middot; &nbsp; 4 Low P-Code ops</summary>

```text
XMM6_low32 = COPY(XMM0_low32)
register_0x1384:4 = COPY(register_0x1204:4)
register_0x1388:4 = COPY(register_0x1208:4)
register_0x138c:4 = COPY(register_0x120c:4)
```

</details>

<details>
<summary><code>0x000000014033323c</code> &nbsp; <code>TEST EDI,EDI</code> &nbsp; &middot; &nbsp; 9 Low P-Code ops</summary>

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_8:4 = INT_AND(EDI, EDI)
SF = INT_SLESS(unique_8:4, 0x0:4)
ZF = INT_EQUAL(unique_8:4, 0x0:4)
unique_4:4 = INT_AND(unique_8:4, 0xff:4)
unique_5:1 = POPCOUNT(unique_4:4)
unique_6:1 = INT_AND(unique_5:1, 0x1:1)
PF = INT_EQUAL(unique_6:1, 0x0:1)
```

</details>

<details>
<summary><code>0x000000014033323e</code> &nbsp; <code>JZ 0x140333264</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
CBRANCH(loc_0x140333264, ZF)
```

</details>

<details>
<summary><code>0x0000000140333240</code> &nbsp; <code>SUBSS XMM6, XMM7</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
XMM6_low32 = FLOAT_SUB(XMM6_low32, XMM7_low32)
```

</details>

<details>
<summary><code>0x0000000140333244</code> &nbsp; <code>MOVZX EAX,DIL</code> &nbsp; &middot; &nbsp; 2 Low P-Code ops</summary>

```text
EAX = INT_ZEXT(DIL)
RAX = INT_ZEXT(EAX)
```

</details>

<details>
<summary><code>0x0000000140333248</code> &nbsp; <code>MOVD XMM1, EAX</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
XMM1 = INT_ZEXT(EAX)
```

</details>

<details>
<summary><code>0x000000014033324c</code> &nbsp; <code>CVTDQ2PS XMM1, XMM1</code> &nbsp; &middot; &nbsp; 4 Low P-Code ops</summary>

```text
XMM1_low32 = INT2FLOAT(XMM1_low32)
register_0x1244:4 = INT2FLOAT(register_0x1244:4)
register_0x1248:4 = INT2FLOAT(register_0x1248:4)
register_0x124c:4 = INT2FLOAT(register_0x124c:4)
```

</details>

<details>
<summary><code>0x000000014033324f</code> &nbsp; <code>MULSS XMM1, dword ptr [0x141842fd0]</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
XMM1_low32 = FLOAT_MULT(XMM1_low32, ram_0x141842fd0:4)
```

</details>

<details>
<summary><code>0x0000000140333257</code> &nbsp; <code>MULSS XMM6, XMM1</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
XMM6_low32 = FLOAT_MULT(XMM6_low32, XMM1_low32)
```

</details>

<details>
<summary><code>0x000000014033325b</code> &nbsp; <code>ADDSS XMM6, XMM7</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
XMM6_low32 = FLOAT_ADD(XMM6_low32, XMM7_low32)
```

</details>

<details>
<summary><code>0x000000014033325f</code> &nbsp; <code>MOVAPS XMM0, XMM6</code> &nbsp; &middot; &nbsp; 4 Low P-Code ops</summary>

```text
XMM0_low32 = COPY(XMM6_low32)
register_0x1204:4 = COPY(register_0x1384:4)
register_0x1208:4 = COPY(register_0x1388:4)
register_0x120c:4 = COPY(register_0x138c:4)
```

</details>

<details>
<summary><code>0x0000000140333262</code> &nbsp; <code>JMP 0x140333284</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
BRANCH(loc_0x140333284)
```

</details>

<details>
<summary><code>0x0000000140333264</code> &nbsp; <code>CALL 0x141705a10</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE<ram>(RSP, 0x140333269:8)
CALL(rand)
```

</details>

<details>
<summary><code>0x0000000140333269</code> &nbsp; <code>SUBSS XMM6, XMM7</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
XMM6_low32 = FLOAT_SUB(XMM6_low32, XMM7_low32)
```

</details>

<details>
<summary><code>0x000000014033326d</code> &nbsp; <code>MOVD XMM0, EAX</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
XMM0 = INT_ZEXT(EAX)
```

</details>

<details>
<summary><code>0x0000000140333271</code> &nbsp; <code>CVTDQ2PS XMM0, XMM0</code> &nbsp; &middot; &nbsp; 4 Low P-Code ops</summary>

```text
XMM0_low32 = INT2FLOAT(XMM0_low32)
register_0x1204:4 = INT2FLOAT(register_0x1204:4)
register_0x1208:4 = INT2FLOAT(register_0x1208:4)
register_0x120c:4 = INT2FLOAT(register_0x120c:4)
```

</details>

<details>
<summary><code>0x0000000140333274</code> &nbsp; <code>MULSS XMM0, dword ptr [0x141870478]</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
XMM0_low32 = FLOAT_MULT(XMM0_low32, ram_0x141870478:4)
```

</details>

<details>
<summary><code>0x000000014033327c</code> &nbsp; <code>MULSS XMM0, XMM6</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
XMM0_low32 = FLOAT_MULT(XMM0_low32, XMM6_low32)
```

</details>

<details>
<summary><code>0x0000000140333280</code> &nbsp; <code>ADDSS XMM0, XMM7</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
XMM0_low32 = FLOAT_ADD(XMM0_low32, XMM7_low32)
```

</details>

<details>
<summary><code>0x0000000140333284</code> &nbsp; <code>MOV RBX,qword ptr [RSP + 0x50]</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_1:8 = INT_ADD(0x50:8, RSP)
unique_9:8 = LOAD<ram>(unique_1:8)
RBX = COPY(unique_9:8)
```

</details>

<details>
<summary><code>0x0000000140333289</code> &nbsp; <code>MOVAPS XMM6, xmmword ptr [RSP + 0x30]</code> &nbsp; &middot; &nbsp; 7 Low P-Code ops</summary>

```text
unique_1:8 = INT_ADD(0x30:8, RSP)
unique_7:16 = LOAD<ram>(unique_1:8)
unique_10:16 = COPY(unique_7:16)
XMM6_low32 = COPY(unique_10:4)
register_0x1384:4 = COPY(unique_11:4)
register_0x1388:4 = COPY(unique_12:4)
register_0x138c:4 = COPY(unique_13:4)
```

</details>

<details>
<summary><code>0x000000014033328e</code> &nbsp; <code>MOVAPS XMM7, xmmword ptr [RSP + 0x20]</code> &nbsp; &middot; &nbsp; 7 Low P-Code ops</summary>

```text
unique_1:8 = INT_ADD(0x20:8, RSP)
unique_7:16 = LOAD<ram>(unique_1:8)
unique_10:16 = COPY(unique_7:16)
XMM7_low32 = COPY(unique_10:4)
register_0x13c4:4 = COPY(unique_11:4)
register_0x13c8:4 = COPY(unique_12:4)
register_0x13cc:4 = COPY(unique_13:4)
```

</details>

<details>
<summary><code>0x0000000140333293</code> &nbsp; <code>ADD RSP,0x40</code> &nbsp; &middot; &nbsp; 9 Low P-Code ops</summary>

```text
CF = INT_CARRY(RSP, 0x40:8)
OF = INT_SCARRY(RSP, 0x40:8)
RSP = INT_ADD(RSP, 0x40:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_4:8 = INT_AND(RSP, 0xff:8)
unique_5:1 = POPCOUNT(unique_4:8)
unique_6:1 = INT_AND(unique_5:1, 0x1:1)
PF = INT_EQUAL(unique_6:1, 0x0:1)
```

</details>

<details>
<summary><code>0x0000000140333297</code> &nbsp; <code>POP RDI</code> &nbsp; &middot; &nbsp; 4 Low P-Code ops</summary>

```text
unique_14:8 = COPY(0x0:8)
unique_14:8 = LOAD<ram>(RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_14:8)
```

</details>

<details>
<summary><code>0x0000000140333298</code> &nbsp; <code>RET</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
register_0x288:8 = LOAD<ram>(RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(register_0x288:8)
```

</details>

</details>

## Decompiled C

```c

int __fastcall FUN_140333210(undefined8 param_1,int param_2)

{
  uint4 uVar1;

  first_helper();
  second_helper(param_1);
  if (param_2 == 0) {
    uVar1 = rand();
  }
  else {
    uVar1 = param_2 & 0xff;
  }
  return uVar1;
}
```

## High P-Code SSA graph

Operation nodes include sequence, opcode, source address, and block; varnode nodes include storage, width, and high-variable name. Edges show input slots and phi predecessor routing.

<details>
<summary>Show Mermaid SSA graph</summary>

```mermaid
flowchart LR
  vn_68["v68 · fspec:native_object_1 · 8 bytes"]
  vn_83["v83 · fspec:native_object_2 · 8 bytes"]
  vn_102["v102 · ZF · 1 bytes"]
  vn_104["v104 · 0x0 · 4 bytes"]
  vn_116["v116 · 0x140333264 · 1 bytes"]
  vn_121["v121 · EAX · 4 bytes · uVar1"]
  vn_152["v152 · 0x140333284 · 1 bytes"]
  vn_240["v240 · fspec:native_object_3 · 8 bytes"]
  vn_272["v272 · 0x0 · 8 bytes"]
  vn_273["v273 · EAX · 4 bytes"]
  vn_274["v274 · RCX · 8 bytes · param_1"]
  vn_275["v275 · EDX · 4 bytes · param_2"]
  vn_277["v277 · EAX · 4 bytes · uVar1"]
  vn_279["v279 · 0x141842fd0 · 4 bytes · DAT_141842fd0"]
  vn_280["v280 · iop:native_object_4 · 8 bytes"]
  vn_282["v282 · 0x141842fd0 · 4 bytes · DAT_141842fd0"]
  vn_283["v283 · iop:native_object_5 · 8 bytes"]
  vn_285["v285 · 0x141842fd0 · 4 bytes · DAT_141842fd0"]
  vn_286["v286 · iop:native_object_6 · 8 bytes"]
  vn_287["v287 · 0x141842fd0 · 4 bytes · DAT_141842fd0"]
  vn_289["v289 · 0x141842fd0 · 4 bytes · DAT_141842fd0"]
  vn_293["v293 · 0x141870478 · 4 bytes · DAT_141870478"]
  vn_294["v294 · iop:native_object_4 · 8 bytes"]
  vn_296["v296 · 0x141870478 · 4 bytes · DAT_141870478"]
  vn_297["v297 · iop:native_object_5 · 8 bytes"]
  vn_299["v299 · 0x141870478 · 4 bytes · DAT_141870478"]
  vn_300["v300 · iop:native_object_6 · 8 bytes"]
  vn_301["v301 · 0x141870478 · 4 bytes · DAT_141870478"]
  vn_303["v303 · 0x141870478 · 4 bytes · DAT_141870478"]
  vn_359["v359 · RBX · 8 bytes · param_1"]
  vn_360["v360 · iop:native_object_4 · 8 bytes"]
  vn_777["v777 · 0x141842fd0 · 4 bytes · DAT_141842fd0"]
  vn_778["v778 · 0x141870478 · 4 bytes · DAT_141870478"]
  vn_804["v804 · EDI · 4 bytes · param_2"]
  vn_805["v805 · iop:native_object_5 · 8 bytes"]
  vn_806["v806 · 0xff · 4 bytes"]
  vn_810["v810 · EAX · 4 bytes · uVar1"]
  vn_816["v816 · EDI · 4 bytes · param_2"]
  vn_817["v817 · iop:native_object_4 · 8 bytes"]
  op_25{"op 25 · call · 0x0000000140333229 · calls first_helper · block 0"}
  vn_68 -->|"in 0"| op_25
  op_32{"op 32 · call · 0x0000000140333234 · calls second_helper · block 0"}
  vn_83 -->|"in 0"| op_32
  vn_359 -->|"in 1"| op_32
  op_41{"op 41 · == · 0x000000014033323c · block 0"}
  vn_804 -->|"in 0"| op_41
  vn_104 -->|"in 1"| op_41
  op_41 -->|out| vn_102
  op_46{"op 46 · goto · 0x000000014033323e · block 0"}
  vn_116 -->|"in 0"| op_46
  vn_102 -->|"in 1"| op_46
  op_48{"op 48 · &amp; · 0x0000000140333244 · block 2"}
  vn_804 -->|"in 0"| op_48
  vn_806 -->|"in 1"| op_48
  op_48 -->|out| vn_121
  op_62{"op 62 · goto · 0x0000000140333262 · block 2"}
  vn_152 -->|"in 0"| op_62
  op_95{"op 95 · return · 0x0000000140333298 · block 3"}
  vn_272 -->|"in 0"| op_95
  vn_273 -->|"in 1"| op_95
  op_97{"op 97 · call · 0x0000000140333264 · calls rand · block 1"}
  vn_240 -->|"in 0"| op_97
  op_97 -->|out| vn_277
  op_110{"op 110 · [] · 0x0000000140333229 · block 0"}
  vn_777 -->|"in 0"| op_110
  vn_280 -->|"in 1"| op_110
  op_110 -->|out| vn_279
  op_111{"op 111 · [] · 0x0000000140333234 · block 0"}
  vn_279 -->|"in 0"| op_111
  vn_283 -->|"in 1"| op_111
  op_111 -->|out| vn_282
  op_112{"op 112 · [] · 0x0000000140333264 · block 1"}
  vn_282 -->|"in 0"| op_112
  vn_286 -->|"in 1"| op_112
  op_112 -->|out| vn_285
  op_113{"op 113 · copy · 0x0000000140333298 · block 3"}
  vn_289 -->|"in 0"| op_113
  op_113 -->|out| vn_287
  op_114{"op 114 · MULTIEQUAL · 0x0000000140333284 · block 3"}
  vn_282 -->|"in 0 from block 2 / out 0 / in 0"| op_114
  vn_285 -->|"in 1 from block 1 / out 0 / in 1"| op_114
  op_114 -->|out| vn_289
  op_115{"op 115 · [] · 0x0000000140333229 · block 0"}
  vn_778 -->|"in 0"| op_115
  vn_294 -->|"in 1"| op_115
  op_115 -->|out| vn_293
  op_116{"op 116 · [] · 0x0000000140333234 · block 0"}
  vn_293 -->|"in 0"| op_116
  vn_297 -->|"in 1"| op_116
  op_116 -->|out| vn_296
  op_117{"op 117 · [] · 0x0000000140333264 · block 1"}
  vn_296 -->|"in 0"| op_117
  vn_300 -->|"in 1"| op_117
  op_117 -->|out| vn_299
  op_118{"op 118 · copy · 0x0000000140333298 · block 3"}
  vn_303 -->|"in 0"| op_118
  op_118 -->|out| vn_301
  op_119{"op 119 · MULTIEQUAL · 0x0000000140333284 · block 3"}
  vn_296 -->|"in 0 from block 2 / out 0 / in 0"| op_119
  vn_299 -->|"in 1 from block 1 / out 0 / in 1"| op_119
  op_119 -->|out| vn_303
  op_123{"op 123 · copy · 0x0000000140333298 · block 3"}
  vn_810 -->|"in 0"| op_123
  op_123 -->|out| vn_273
  op_140{"op 140 · [] · 0x0000000140333229 · block 0"}
  vn_274 -->|"in 0"| op_140
  vn_360 -->|"in 1"| op_140
  op_140 -->|out| vn_359
  op_307{"op 307 · [] · 0x0000000140333234 · block 0"}
  vn_816 -->|"in 0"| op_307
  vn_805 -->|"in 1"| op_307
  op_307 -->|out| vn_804
  op_310{"op 310 · MULTIEQUAL · 0x0000000140333284 · block 3"}
  vn_121 -->|"in 0 from block 2 / out 0 / in 0"| op_310
  vn_277 -->|"in 1 from block 1 / out 0 / in 1"| op_310
  op_310 -->|out| vn_810
  op_313{"op 313 · [] · 0x0000000140333229 · block 0"}
  vn_275 -->|"in 0"| op_313
  vn_817 -->|"in 1"| op_313
  op_313 -->|out| vn_816
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_68 varnode
  class vn_83 varnode
  class vn_102 varnode
  class vn_104 varnode
  class vn_116 varnode
  class vn_121 varnode
  class vn_152 varnode
  class vn_240 varnode
  class vn_272 varnode
  class vn_273 varnode
  class vn_274 varnode
  class vn_275 varnode
  class vn_277 varnode
  class vn_279 varnode
  class vn_280 varnode
  class vn_282 varnode
  class vn_283 varnode
  class vn_285 varnode
  class vn_286 varnode
  class vn_287 varnode
  class vn_289 varnode
  class vn_293 varnode
  class vn_294 varnode
  class vn_296 varnode
  class vn_297 varnode
  class vn_299 varnode
  class vn_300 varnode
  class vn_301 varnode
  class vn_303 varnode
  class vn_359 varnode
  class vn_360 varnode
  class vn_777 varnode
  class vn_778 varnode
  class vn_804 varnode
  class vn_805 varnode
  class vn_806 varnode
  class vn_810 varnode
  class vn_816 varnode
  class vn_817 varnode
  class op_25 operation
  class op_32 operation
  class op_41 operation
  class op_46 operation
  class op_48 operation
  class op_62 operation
  class op_95 operation
  class op_97 operation
  class op_110 operation
  class op_111 operation
  class op_112 operation
  class op_113 operation
  class op_114 operation
  class op_115 operation
  class op_116 operation
  class op_117 operation
  class op_118 operation
  class op_119 operation
  class op_123 operation
  class op_140 operation
  class op_307 operation
  class op_310 operation
  class op_313 operation
```

</details>

## Raw clang markup

<details>
<summary>Show original XML markup</summary>

```xml

<function>
  <syntax></syntax>
  <break indent="0"/>
  <funcproto>
    <return_type varref="0x111">
      <type color="0x2" id="0xc00000fe2e3c3bdf">int</type>
      <syntax></syntax>
      <syntax></syntax>
    </return_type>
    <syntax> </syntax>
    <syntax color="0x0">__fastcall</syntax>
    <syntax> </syntax>
    <funcname color="0x3">FUN_140333210</funcname>
    <syntax></syntax>
    <syntax open="41">(</syntax>
    <syntax></syntax>
    <vardecl symref="0x4000000000000000">
      <type color="0x2" id="0xe465666a6c6d2ffd">undefined8</type>
      <syntax> </syntax>
      <variable color="0x6">param_1</variable>
    </vardecl>
    <syntax></syntax>
    <syntax>,</syntax>
    <syntax></syntax>
    <vardecl symref="0x4000000000000001">
      <type color="0x2" id="0xc00000fe2e3c3bdf">int</type>
      <syntax> </syntax>
      <variable color="0x6">param_2</variable>
    </vardecl>
    <syntax></syntax>
    <syntax close="41">)</syntax>
  </funcproto>
  <break indent="0"/>
  <syntax></syntax>
  <break indent="0"/>
  <syntax>{</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000005">
    <type color="0x2" id="0xc0008520c290219f">uint4</type>
    <syntax> </syntax>
    <variable color="0x4">uVar1</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <block blockref="0">
    <block blockref="0">
      <syntax></syntax>
      <break indent="2"/>
      <statement opref="0x19">
        <funcname color="0x3" opref="0x19">first_helper</funcname>
        <syntax></syntax>
        <syntax open="53">(</syntax>
        <syntax></syntax>
        <syntax close="53">)</syntax>
      </statement>
      <syntax></syntax>
      <syntax>;</syntax>
      <break indent="2"/>
      <statement opref="0x20">
        <funcname color="0x3" opref="0x20">second_helper</funcname>
        <syntax></syntax>
        <syntax open="56">(</syntax>
        <syntax></syntax>
        <variable color="0x6" varref="0x167" opref="0x20">param_1</variable>
        <syntax></syntax>
        <syntax close="56">)</syntax>
      </statement>
      <syntax></syntax>
      <syntax>;</syntax>
      <break indent="2"/>
      <op color="0x0" opref="0x2e">if</op>
      <syntax> </syntax>
      <syntax open="57">(</syntax>
      <syntax></syntax>
      <variable color="0x6" varref="0x324" opref="0x29">param_2</variable>
      <syntax> </syntax>
      <op opref="0x29">==</op>
      <syntax> </syntax>
      <variable color="0x5" varref="0x68" opref="0x29">0</variable>
      <syntax></syntax>
      <syntax close="57">)</syntax>
      <syntax> </syntax>
      <syntax>{</syntax>
      <block blockref="1">
        <break indent="4"/>
        <statement opref="0x61">
          <variable color="0x4" varref="0x115" opref="0x61">uVar1</variable>
          <syntax> </syntax>
          <op opref="0x61">=</op>
          <syntax> </syntax>
          <funcname color="0x3" opref="0x61">rand</funcname>
          <syntax></syntax>
          <syntax open="64">(</syntax>
          <syntax></syntax>
          <syntax close="64">)</syntax>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
      </block>
      <break indent="2"/>
      <syntax>}</syntax>
      <break indent="2"/>
      <syntax color="0x0">else</syntax>
      <syntax> </syntax>
      <syntax>{</syntax>
      <block blockref="2">
        <break indent="4"/>
        <statement opref="0x30">
          <variable color="0x4" varref="0x79" opref="0x30">uVar1</variable>
          <syntax> </syntax>
          <op opref="0x30">=</op>
          <syntax> </syntax>
          <variable color="0x6" varref="0x324" opref="0x30">param_2</variable>
          <syntax> </syntax>
          <op opref="0x30">&amp;</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x326" opref="0x30">0xff</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
      </block>
      <break indent="2"/>
      <syntax>}</syntax>
    </block>
    <block blockref="3">
      <break indent="2"/>
      <statement opref="0x5f">
        <op color="0x0" opref="0x5f">return</op>
        <syntax> </syntax>
        <variable color="0x4" varref="0x32a" opref="0x7b">uVar1</variable>
      </statement>
      <syntax></syntax>
      <syntax>;</syntax>
    </block>
  </block>
  <break indent="0"/>
  <syntax>}</syntax>
  <break indent="0"/>
  <syntax></syntax>
</function>
```

</details>

---
