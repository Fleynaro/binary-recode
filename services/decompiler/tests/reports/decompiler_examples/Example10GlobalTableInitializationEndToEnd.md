# Example10GlobalTableInitializationEndToEnd

## Overview

> Example 10: the complete global table-entry initialization loop.

| Fact | Value |
| --- | --- |
| Entry | `0x0000000141500bb0` |
| Function interval (end exclusive) | `[0x0000000141500bb0, 0x0000000141500c44)` |
| Input size | 148 bytes |
| Decoded instructions / Low P-Code operations | 37 / 146 |
| Native SSA operations / varnodes | 60 / 92 |
| Decoder | addrsize=2, opsize=1, rexprefix=0, longMode=1 |

## Exact function bytes

<details>
<summary>Show exact input bytes</summary>

```text
85 c9 0f 84 8b 00 00 00 48 89 5c 24 08 48 89 6c
24 10 48 89 74 24 18 57 41 56 41 57 48 83 ec 20
48 63 ea 8b f1 41 bf 01 00 00 00 4c 8b f5 44 0f
b7 05 72 b6 6e 01 48 8b 1d 63 b6 6e 01 48 c7 c1
ff ff ff ff 4b 8d 3c 40 66 45 03 c7 b8 08 00 00
00 66 44 89 05 4f b6 6e 01 48 83 24 fb 00 89 6c
fb 08 49 f7 e6 48 0f 40 c1 48 8b c8 e8 23 04 b0
fe 48 89 44 fb 10 41 2b f7 75 b3 48 8b 5c 24 40
48 8b 6c 24 48 48 8b 74 24 50 48 83 c4 20 41 5f
41 5e 5f c3
```

</details>

## Decompiler input

<details>
<summary>Show symbols, signature, variables, types, and decoder context</summary>

- **Input mode:** bounded x86-64 function bytes decoded with `x86-64.sla`
- **Entry:** `0x0000000141500bb0`
- **Function end (exclusive):** `0x0000000141500c44`
- **Context:** addrsize=2, opsize=1, rexprefix=0, longMode=1

### Input symbols

| Address | Name | Namespace | Kind | Type / size | Attributes |
| --- | --- | --- | --- | --- | --- |
| `0x0000000140001044` | FUN_140001044 | _global_ | function | _unspecified_ | _none_ |
| `0x0000000141500bb0` | FUN_141500bb0 | _global_ | function | _unspecified_ | _none_ |

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | void |
| Calling convention | default |
| Full prototype | void default (int param_1 @ register:0x0000000000000008:4, int param_2 @ register:0x0000000000000010:4) |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| param_1 | int | `register:0x0000000000000008:4` |
| param_2 | int | `register:0x0000000000000010:4` |

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| local_res8 | undefined8 | `stack:0x0000000000000008:8` | 0 | no |
| local_res10 | undefined8 | `stack:0x0000000000000010:8` | 0 | no |
| local_res18 | undefined8 | `stack:0x0000000000000018:8` | 0 | no |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| int | 4 bytes | signed integer | true | _no additional definition_ |
| undefined8 | 8 bytes | unsigned integer | true | _no additional definition_ |
| void | 1 bytes | void | true | _no additional definition_ |

</details>

## Low P-Code + ASM

Each instruction expands to its decoded ASM and corresponding readable Low P-Code.

<details>
<summary>Show 37 instructions and 146 Low P-Code operations</summary>

<details>
<summary><code>0x0000000141500bb0</code> &nbsp; <code>TEST ECX,ECX</code> &nbsp; &middot; &nbsp; 9 Low P-Code ops</summary>

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_1:4 = INT_AND(ECX, ECX)
SF = INT_SLESS(unique_1:4, 0x0:4)
ZF = INT_EQUAL(unique_1:4, 0x0:4)
unique_2:4 = INT_AND(unique_1:4, 0xff:4)
unique_3:1 = POPCOUNT(unique_2:4)
unique_4:1 = INT_AND(unique_3:1, 0x1:1)
PF = INT_EQUAL(unique_4:1, 0x0:1)
```

</details>

<details>
<summary><code>0x0000000141500bb2</code> &nbsp; <code>JZ 0x141500c43</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
CBRANCH(loc_0x141500c43, ZF)
```

</details>

<details>
<summary><code>0x0000000141500bb8</code> &nbsp; <code>MOV qword ptr [RSP + 0x8],RBX</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_5:8 = INT_ADD(0x8:8, RSP)
unique_6:8 = COPY(RBX)
STORE<ram>(unique_5:8, unique_6:8)
```

</details>

<details>
<summary><code>0x0000000141500bbd</code> &nbsp; <code>MOV qword ptr [RSP + 0x10],RBP</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_5:8 = INT_ADD(0x10:8, RSP)
unique_6:8 = COPY(RBP)
STORE<ram>(unique_5:8, unique_6:8)
```

</details>

<details>
<summary><code>0x0000000141500bc2</code> &nbsp; <code>MOV qword ptr [RSP + 0x18],RSI</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_5:8 = INT_ADD(0x18:8, RSP)
unique_6:8 = COPY(RSI)
STORE<ram>(unique_5:8, unique_6:8)
```

</details>

<details>
<summary><code>0x0000000141500bc7</code> &nbsp; <code>PUSH RDI</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_7:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE<ram>(RSP, unique_7:8)
```

</details>

<details>
<summary><code>0x0000000141500bc8</code> &nbsp; <code>PUSH R14</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_7:8 = COPY(R14)
RSP = INT_SUB(RSP, 0x8:8)
STORE<ram>(RSP, unique_7:8)
```

</details>

<details>
<summary><code>0x0000000141500bca</code> &nbsp; <code>PUSH R15</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_7:8 = COPY(R15)
RSP = INT_SUB(RSP, 0x8:8)
STORE<ram>(RSP, unique_7:8)
```

</details>

<details>
<summary><code>0x0000000141500bcc</code> &nbsp; <code>SUB RSP,0x20</code> &nbsp; &middot; &nbsp; 9 Low P-Code ops</summary>

```text
CF = INT_LESS(RSP, 0x20:8)
OF = INT_SBORROW(RSP, 0x20:8)
RSP = INT_SUB(RSP, 0x20:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_2:8 = INT_AND(RSP, 0xff:8)
unique_3:1 = POPCOUNT(unique_2:8)
unique_4:1 = INT_AND(unique_3:1, 0x1:1)
PF = INT_EQUAL(unique_4:1, 0x0:1)
```

</details>

<details>
<summary><code>0x0000000141500bd0</code> &nbsp; <code>MOVSXD RBP,EDX</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
RBP = INT_SEXT(EDX)
```

</details>

<details>
<summary><code>0x0000000141500bd3</code> &nbsp; <code>MOV ESI,ECX</code> &nbsp; &middot; &nbsp; 2 Low P-Code ops</summary>

```text
ESI = COPY(ECX)
RSI = INT_ZEXT(ESI)
```

</details>

<details>
<summary><code>0x0000000141500bd5</code> &nbsp; <code>MOV R15D,0x1</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
R15 = COPY(0x1:8)
```

</details>

<details>
<summary><code>0x0000000141500bdb</code> &nbsp; <code>MOV R14,RBP</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
R14 = COPY(RBP)
```

</details>

<details>
<summary><code>0x0000000141500bde</code> &nbsp; <code>MOVZX R8D,word ptr [0x142bec258]</code> &nbsp; &middot; &nbsp; 2 Low P-Code ops</summary>

```text
R8D = INT_ZEXT(ram_0x142bec258:2)
R8 = INT_ZEXT(R8D)
```

</details>

<details>
<summary><code>0x0000000141500be6</code> &nbsp; <code>MOV RBX,qword ptr [0x142bec250]</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
RBX = COPY(ram_0x142bec250:8)
```

</details>

<details>
<summary><code>0x0000000141500bed</code> &nbsp; <code>MOV RCX,-0x1</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
RCX = COPY(0xffffffffffffffff:8)
```

</details>

<details>
<summary><code>0x0000000141500bf4</code> &nbsp; <code>LEA RDI,[R8 + R8*0x2]</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_8:8 = INT_MULT(R8, 0x2:8)
unique_9:8 = INT_ADD(R8, unique_8:8)
RDI = COPY(unique_9:8)
```

</details>

<details>
<summary><code>0x0000000141500bf8</code> &nbsp; <code>ADD R8W,R15W</code> &nbsp; &middot; &nbsp; 9 Low P-Code ops</summary>

```text
CF = INT_CARRY(R8W, R15W)
OF = INT_SCARRY(R8W, R15W)
R8W = INT_ADD(R8W, R15W)
SF = INT_SLESS(R8W, 0x0:2)
ZF = INT_EQUAL(R8W, 0x0:2)
unique_2:2 = INT_AND(R8W, 0xff:2)
unique_3:1 = POPCOUNT(unique_2:2)
unique_4:1 = INT_AND(unique_3:1, 0x1:1)
PF = INT_EQUAL(unique_4:1, 0x0:1)
```

</details>

<details>
<summary><code>0x0000000141500bfc</code> &nbsp; <code>MOV EAX,0x8</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
RAX = COPY(0x8:8)
```

</details>

<details>
<summary><code>0x0000000141500c01</code> &nbsp; <code>MOV word ptr [0x142bec258],R8W</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
ram_0x142bec258:2 = COPY(R8W)
```

</details>

<details>
<summary><code>0x0000000141500c09</code> &nbsp; <code>AND qword ptr [RBX + RDI*0x8],0x0</code> &nbsp; &middot; &nbsp; 16 Low P-Code ops</summary>

```text
unique_8:8 = INT_MULT(RDI, 0x8:8)
unique_9:8 = INT_ADD(RBX, unique_8:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_6:8 = LOAD<ram>(unique_9:8)
unique_6:8 = INT_AND(unique_6:8, 0x0:8)
STORE<ram>(unique_9:8, unique_6:8)
unique_6:8 = LOAD<ram>(unique_9:8)
SF = INT_SLESS(unique_6:8, 0x0:8)
unique_6:8 = LOAD<ram>(unique_9:8)
ZF = INT_EQUAL(unique_6:8, 0x0:8)
unique_6:8 = LOAD<ram>(unique_9:8)
unique_2:8 = INT_AND(unique_6:8, 0xff:8)
unique_3:1 = POPCOUNT(unique_2:8)
unique_4:1 = INT_AND(unique_3:1, 0x1:1)
PF = INT_EQUAL(unique_4:1, 0x0:1)
```

</details>

<details>
<summary><code>0x0000000141500c0e</code> &nbsp; <code>MOV dword ptr [RBX + RDI*0x8 + 0x8],EBP</code> &nbsp; &middot; &nbsp; 5 Low P-Code ops</summary>

```text
unique_10:8 = INT_ADD(0x8:8, RBX)
unique_11:8 = INT_MULT(RDI, 0x8:8)
unique_12:8 = INT_ADD(unique_10:8, unique_11:8)
unique_13:4 = COPY(EBP)
STORE<ram>(unique_12:8, unique_13:4)
```

</details>

<details>
<summary><code>0x0000000141500c12</code> &nbsp; <code>MUL R14</code> &nbsp; &middot; &nbsp; 7 Low P-Code ops</summary>

```text
unique_14:16 = INT_ZEXT(RAX)
unique_15:16 = INT_ZEXT(R14)
unique_16:16 = INT_MULT(unique_14:16, unique_15:16)
RDX = SUBPIECE(unique_16:16, 0x8:4)
RAX = SUBPIECE(unique_16:16, 0x0:4)
CF = INT_NOTEQUAL(RDX, 0x0:8)
OF = COPY(CF)
```

</details>

<details>
<summary><code>0x0000000141500c15</code> &nbsp; <code>CMOVO RAX,RCX</code> &nbsp; &middot; &nbsp; 4 Low P-Code ops</summary>

```text
unique_17:8 = COPY(RCX)
unique_18:1 = BOOL_NEGATE(OF)
CBRANCH(loc_0x141500c19, unique_18:1)
RAX = COPY(unique_17:8)
```

</details>

<details>
<summary><code>0x0000000141500c19</code> &nbsp; <code>MOV RCX,RAX</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
RCX = COPY(RAX)
```

</details>

<details>
<summary><code>0x0000000141500c1c</code> &nbsp; <code>CALL 0x140001044</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE<ram>(RSP, 0x141500c21:8)
CALL(FUN_140001044)
```

</details>

<details>
<summary><code>0x0000000141500c21</code> &nbsp; <code>MOV qword ptr [RBX + RDI*0x8 + 0x10],RAX</code> &nbsp; &middot; &nbsp; 5 Low P-Code ops</summary>

```text
unique_10:8 = INT_ADD(0x10:8, RBX)
unique_11:8 = INT_MULT(RDI, 0x8:8)
unique_12:8 = INT_ADD(unique_10:8, unique_11:8)
unique_6:8 = COPY(RAX)
STORE<ram>(unique_12:8, unique_6:8)
```

</details>

<details>
<summary><code>0x0000000141500c26</code> &nbsp; <code>SUB ESI,R15D</code> &nbsp; &middot; &nbsp; 10 Low P-Code ops</summary>

```text
CF = INT_LESS(ESI, R15D)
OF = INT_SBORROW(ESI, R15D)
ESI = INT_SUB(ESI, R15D)
RSI = INT_ZEXT(ESI)
SF = INT_SLESS(ESI, 0x0:4)
ZF = INT_EQUAL(ESI, 0x0:4)
unique_2:4 = INT_AND(ESI, 0xff:4)
unique_3:1 = POPCOUNT(unique_2:4)
unique_4:1 = INT_AND(unique_3:1, 0x1:1)
PF = INT_EQUAL(unique_4:1, 0x0:1)
```

</details>

<details>
<summary><code>0x0000000141500c29</code> &nbsp; <code>JNZ 0x141500bde</code> &nbsp; &middot; &nbsp; 2 Low P-Code ops</summary>

```text
unique_19:1 = BOOL_NEGATE(ZF)
CBRANCH(loc_0x141500bde, unique_19:1)
```

</details>

<details>
<summary><code>0x0000000141500c2b</code> &nbsp; <code>MOV RBX,qword ptr [RSP + 0x40]</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_5:8 = INT_ADD(0x40:8, RSP)
unique_20:8 = LOAD<ram>(unique_5:8)
RBX = COPY(unique_20:8)
```

</details>

<details>
<summary><code>0x0000000141500c30</code> &nbsp; <code>MOV RBP,qword ptr [RSP + 0x48]</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_5:8 = INT_ADD(0x48:8, RSP)
unique_20:8 = LOAD<ram>(unique_5:8)
RBP = COPY(unique_20:8)
```

</details>

<details>
<summary><code>0x0000000141500c35</code> &nbsp; <code>MOV RSI,qword ptr [RSP + 0x50]</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_5:8 = INT_ADD(0x50:8, RSP)
unique_20:8 = LOAD<ram>(unique_5:8)
RSI = COPY(unique_20:8)
```

</details>

<details>
<summary><code>0x0000000141500c3a</code> &nbsp; <code>ADD RSP,0x20</code> &nbsp; &middot; &nbsp; 9 Low P-Code ops</summary>

```text
CF = INT_CARRY(RSP, 0x20:8)
OF = INT_SCARRY(RSP, 0x20:8)
RSP = INT_ADD(RSP, 0x20:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_2:8 = INT_AND(RSP, 0xff:8)
unique_3:1 = POPCOUNT(unique_2:8)
unique_4:1 = INT_AND(unique_3:1, 0x1:1)
PF = INT_EQUAL(unique_4:1, 0x0:1)
```

</details>

<details>
<summary><code>0x0000000141500c3e</code> &nbsp; <code>POP R15</code> &nbsp; &middot; &nbsp; 4 Low P-Code ops</summary>

```text
unique_21:8 = COPY(0x0:8)
unique_21:8 = LOAD<ram>(RSP)
RSP = INT_ADD(RSP, 0x8:8)
R15 = COPY(unique_21:8)
```

</details>

<details>
<summary><code>0x0000000141500c40</code> &nbsp; <code>POP R14</code> &nbsp; &middot; &nbsp; 4 Low P-Code ops</summary>

```text
unique_21:8 = COPY(0x0:8)
unique_21:8 = LOAD<ram>(RSP)
RSP = INT_ADD(RSP, 0x8:8)
R14 = COPY(unique_21:8)
```

</details>

<details>
<summary><code>0x0000000141500c42</code> &nbsp; <code>POP RDI</code> &nbsp; &middot; &nbsp; 4 Low P-Code ops</summary>

```text
unique_21:8 = COPY(0x0:8)
unique_21:8 = LOAD<ram>(RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_21:8)
```

</details>

<details>
<summary><code>0x0000000141500c43</code> &nbsp; <code>RET</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
register_0x288:8 = LOAD<ram>(RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(register_0x288:8)
```

</details>

</details>

## Decompiled C

```c

void __cdecl FUN_141500bb0(int param_1,int param_2)

{
  undefined8 uVar1;
  int8 iVar2;
  uint8 uVar3;
  int8 iVar4;
  uint8 uVar5;
  uint8 uVar6;
  undefined8 xVar7;
  undefined1 axVar8 [16];

  if (param_1 != 0) {
    uVar3 = (uint8)param_2;
    xVar7 = 1;
    uVar6 = uVar3;
    do {
      uVar5 = (uint8)DAT_142bec258;
      iVar4 = uVar5 * 3;
      DAT_142bec258 = DAT_142bec258 + (int2)xVar7;
      *(undefined8 *)(DAT_142bec250 + uVar5 * 0x18) = 0;
      *(int4 *)(DAT_142bec250 + 8 + uVar5 * 0x18) = (int4)uVar3;
      axVar8._8_8_ = 0;
      axVar8._0_8_ = uVar6;
      uVar1 = SUB168(ZEXT816(8) * axVar8,0);
      if (SUB168(ZEXT816(8) * axVar8,8) != 0) {
        uVar1 = 0xffffffffffffffff;
      }
      iVar2 = DAT_142bec250;
      uVar1 = FUN_140001044(uVar1);
      *(undefined8 *)(iVar2 + 0x10 + iVar4 * 8) = uVar1;
      param_1 = param_1 - (int4)xVar7;
    } while (param_1 != 0);
  }
  return;
}
```

## High P-Code SSA graph

Operation nodes include sequence, opcode, source address, and block; varnode nodes include storage, width, and high-variable name. Edges show input slots and phi predecessor routing.

<details>
<summary>Show Mermaid SSA graph</summary>

```mermaid
flowchart LR
  vn_10["v10 · ZF · 1 bytes"]
  vn_12["v12 · 0x0 · 4 bytes"]
  vn_24["v24 · 0x141500c43 · 1 bytes"]
  vn_100["v100 · RBP · 8 bytes · uVar3"]
  vn_106["v106 · R15 · 8 bytes · xVar7"]
  vn_107["v107 · 0x1 · 8 bytes"]
  vn_132["v132 · R8W · 2 bytes · DAT_142bec258"]
  vn_134["v134 · R15W · 2 bytes"]
  vn_156["v156 · unique_1 · 8 bytes"]
  vn_159["v159 · unique_2 · 8 bytes"]
  vn_172["v172 · const:native_object_1 · 8 bytes"]
  vn_201["v201 · unique_3 · 8 bytes"]
  vn_202["v202 · 0x8 · 8 bytes"]
  vn_204["v204 · unique_4 · 8 bytes"]
  vn_207["v207 · unique_5 · 8 bytes"]
  vn_211["v211 · EBP · 4 bytes"]
  vn_212["v212 · const:native_object_1 · 8 bytes"]
  vn_215["v215 · unique_6 · 16 bytes"]
  vn_217["v217 · unique_7 · 16 bytes · axVar8"]
  vn_219["v219 · unique_8 · 16 bytes"]
  vn_222["v222 · RDX · 8 bytes"]
  vn_224["v224 · 0x8 · 4 bytes"]
  vn_225["v225 · RAX · 8 bytes · uVar1"]
  vn_227["v227 · 0x0 · 4 bytes"]
  vn_228["v228 · CF · 1 bytes"]
  vn_230["v230 · 0x0 · 8 bytes"]
  vn_237["v237 · 0x141500c19 · 1 bytes"]
  vn_239["v239 · RAX · 8 bytes · uVar1"]
  vn_247["v247 · fspec:native_object_2 · 8 bytes"]
  vn_248["v248 · unique_3 · 8 bytes"]
  vn_249["v249 · 0x10 · 8 bytes"]
  vn_251["v251 · unique_4 · 8 bytes"]
  vn_253["v253 · 0x8 · 8 bytes"]
  vn_254["v254 · unique_5 · 8 bytes"]
  vn_259["v259 · const:native_object_1 · 8 bytes"]
  vn_268["v268 · ESI · 4 bytes · param_1"]
  vn_270["v270 · R15D · 4 bytes"]
  vn_276["v276 · ZF · 1 bytes"]
  vn_278["v278 · 0x0 · 4 bytes"]
  vn_292["v292 · 0x141500bde · 1 bytes"]
  vn_384["v384 · 0x0 · 8 bytes"]
  vn_385["v385 · ECX · 4 bytes · param_1"]
  vn_386["v386 · EDX · 4 bytes · param_2"]
  vn_388["v388 · RAX · 8 bytes · uVar1"]
  vn_390["v390 · 0x142bec250 · 8 bytes · DAT_142bec250"]
  vn_391["v391 · iop:native_object_3 · 8 bytes"]
  vn_392["v392 · 0x142bec250 · 8 bytes · DAT_142bec250"]
  vn_394["v394 · 0x142bec250 · 8 bytes · DAT_142bec250"]
  vn_397["v397 · 0x142bec250 · 8 bytes · DAT_142bec250"]
  vn_401["v401 · 0x142bec258 · 2 bytes · DAT_142bec258"]
  vn_402["v402 · iop:native_object_3 · 8 bytes"]
  vn_403["v403 · 0x142bec258 · 2 bytes · DAT_142bec258"]
  vn_405["v405 · 0x142bec258 · 2 bytes · DAT_142bec258"]
  vn_408["v408 · 0x142bec258 · 2 bytes · DAT_142bec258"]
  vn_417["v417 · RAX · 8 bytes · uVar1"]
  vn_451["v451 · RBX · 8 bytes · iVar2"]
  vn_452["v452 · iop:native_object_3 · 8 bytes"]
  vn_469["v469 · 0x0 · 8 bytes"]
  vn_471["v471 · RBP · 8 bytes · uVar3"]
  vn_472["v472 · iop:native_object_3 · 8 bytes"]
  vn_476["v476 · RBP · 8 bytes · uVar3"]
  vn_513["v513 · RDI · 8 bytes · iVar4"]
  vn_514["v514 · iop:native_object_3 · 8 bytes"]
  vn_544["v544 · R8 · 8 bytes · uVar5"]
  vn_555["v555 · R14 · 8 bytes · uVar6"]
  vn_556["v556 · iop:native_object_3 · 8 bytes"]
  vn_560["v560 · R14 · 8 bytes · uVar6"]
  vn_568["v568 · 0x0 · 8 bytes"]
  vn_574["v574 · 0x0 · 8 bytes"]
  vn_576["v576 · R15 · 8 bytes · xVar7"]
  vn_577["v577 · iop:native_object_3 · 8 bytes"]
  vn_581["v581 · R15 · 8 bytes · xVar7"]
  vn_792["v792 · 0x142bec258 · 2 bytes · DAT_142bec258"]
  vn_793["v793 · 0x142bec250 · 8 bytes · DAT_142bec250"]
  vn_816["v816 · 0x3 · 8 bytes"]
  vn_818["v818 · unique_9 · 8 bytes · iVar4"]
  vn_820["v820 · 0x8 · 8 bytes"]
  vn_821["v821 · 0x18 · 8 bytes"]
  vn_823["v823 · 0x0 · 8 bytes"]
  vn_824["v824 · 0x18 · 8 bytes"]
  vn_825["v825 · 0xffffffffffffffff · 8 bytes"]
  vn_831["v831 · ESI · 4 bytes · param_1"]
  vn_832["v832 · iop:native_object_3 · 8 bytes"]
  vn_836["v836 · ESI · 4 bytes · param_1"]
  vn_905["v905 · unique_10 · 8 bytes · axVar8"]
  vn_906["v906 · 0x0 · 8 bytes"]
  vn_907["v907 · unique_7 · 8 bytes · axVar8"]
  vn_908["v908 · unique_11 · 8 bytes · iVar2"]
  vn_909["v909 · unique_12 · 8 bytes · uVar6"]
  vn_910["v910 · unique_13 · 8 bytes"]
  vn_911["v911 · unique_14 · 8 bytes"]
  vn_912["v912 · unique_15 · 8 bytes"]
  op_4{"op 4 · != · 0x0000000141500bb0 · block 0"}
  vn_385 -->|"in 0"| op_4
  vn_12 -->|"in 1"| op_4
  op_4 -->|out| vn_10
  op_9{"op 9 · goto · 0x0000000141500bb2 · block 0"}
  vn_24 -->|"in 0"| op_9
  vn_10 -->|"in 1"| op_9
  op_37{"op 37 · SEXT · 0x0000000141500bd0 · block 1"}
  vn_386 -->|"in 0"| op_37
  op_37 -->|out| vn_100
  op_40{"op 40 · copy · 0x0000000141500bd5 · block 1"}
  vn_107 -->|"in 0"| op_40
  op_40 -->|out| vn_106
  op_51{"op 51 · + · 0x0000000141500bf8 · block 2"}
  vn_405 -->|"in 0"| op_51
  vn_134 -->|"in 1"| op_51
  op_51 -->|out| vn_132
  op_60{"op 60 · * · 0x0000000141500c09 · block 2"}
  vn_544 -->|"in 0"| op_60
  vn_821 -->|"in 1"| op_60
  op_60 -->|out| vn_156
  op_61{"op 61 · + · 0x0000000141500c09 · block 2"}
  vn_394 -->|"in 0"| op_61
  vn_156 -->|"in 1"| op_61
  op_61 -->|out| vn_910
  op_66{"op 66 · store · 0x0000000141500c09 · block 2"}
  vn_172 -->|"in 0"| op_66
  vn_159 -->|"in 1"| op_66
  vn_823 -->|"in 2"| op_66
  op_76{"op 76 · + · 0x0000000141500c0e · block 2"}
  vn_394 -->|"in 0"| op_76
  vn_202 -->|"in 1"| op_76
  op_76 -->|out| vn_201
  op_77{"op 77 · * · 0x0000000141500c0e · block 2"}
  vn_544 -->|"in 0"| op_77
  vn_824 -->|"in 1"| op_77
  op_77 -->|out| vn_204
  op_78{"op 78 · + · 0x0000000141500c0e · block 2"}
  vn_201 -->|"in 0"| op_78
  vn_204 -->|"in 1"| op_78
  op_78 -->|out| vn_911
  op_80{"op 80 · store · 0x0000000141500c0e · block 2"}
  vn_212 -->|"in 0"| op_80
  vn_207 -->|"in 1"| op_80
  vn_211 -->|"in 2"| op_80
  op_81{"op 81 · ZEXT · 0x0000000141500c12 · block 2"}
  vn_820 -->|"in 0"| op_81
  op_81 -->|out| vn_215
  op_82{"op 82 · CONCAT · 0x0000000141500c12 · block 2"}
  vn_905 -->|"in 0"| op_82
  vn_907 -->|"in 1"| op_82
  op_82 -->|out| vn_217
  op_83{"op 83 · * · 0x0000000141500c12 · block 2"}
  vn_215 -->|"in 0"| op_83
  vn_217 -->|"in 1"| op_83
  op_83 -->|out| vn_219
  op_84{"op 84 · SUB · 0x0000000141500c12 · block 2"}
  vn_219 -->|"in 0"| op_84
  vn_224 -->|"in 1"| op_84
  op_84 -->|out| vn_222
  op_85{"op 85 · SUB · 0x0000000141500c12 · block 2"}
  vn_219 -->|"in 0"| op_85
  vn_227 -->|"in 1"| op_85
  op_85 -->|out| vn_225
  op_86{"op 86 · != · 0x0000000141500c12 · block 2"}
  vn_222 -->|"in 0"| op_86
  vn_230 -->|"in 1"| op_86
  op_86 -->|out| vn_228
  op_90{"op 90 · goto · 0x0000000141500c15 · block 2"}
  vn_237 -->|"in 0"| op_90
  vn_228 -->|"in 1"| op_90
  op_91{"op 91 · copy · 0x0000000141500c15 · block 3"}
  vn_825 -->|"in 0"| op_91
  op_91 -->|out| vn_239
  op_94{"op 94 · call · 0x0000000141500c1c · calls FUN_140001044 · block 4"}
  vn_247 -->|"in 0"| op_94
  vn_417 -->|"in 1"| op_94
  op_94 -->|out| vn_388
  op_95{"op 95 · + · 0x0000000141500c21 · block 4"}
  vn_451 -->|"in 0"| op_95
  vn_249 -->|"in 1"| op_95
  op_95 -->|out| vn_248
  op_96{"op 96 · * · 0x0000000141500c21 · block 4"}
  vn_513 -->|"in 0"| op_96
  vn_253 -->|"in 1"| op_96
  op_96 -->|out| vn_251
  op_97{"op 97 · + · 0x0000000141500c21 · block 4"}
  vn_248 -->|"in 0"| op_97
  vn_251 -->|"in 1"| op_97
  op_97 -->|out| vn_912
  op_99{"op 99 · store · 0x0000000141500c21 · block 4"}
  vn_259 -->|"in 0"| op_99
  vn_254 -->|"in 1"| op_99
  vn_388 -->|"in 2"| op_99
  op_102{"op 102 · - · 0x0000000141500c26 · block 4"}
  vn_831 -->|"in 0"| op_102
  vn_270 -->|"in 1"| op_102
  op_102 -->|out| vn_268
  op_105{"op 105 · != · 0x0000000141500c26 · block 4"}
  vn_268 -->|"in 0"| op_105
  vn_278 -->|"in 1"| op_105
  op_105 -->|out| vn_276
  op_111{"op 111 · goto · 0x0000000141500c29 · block 4"}
  vn_292 -->|"in 0"| op_111
  vn_276 -->|"in 1"| op_111
  op_144{"op 144 · return · 0x0000000141500c43 · block 5"}
  vn_384 -->|"in 0"| op_144
  op_146{"op 146 · [] · 0x0000000141500c1c · block 4"}
  vn_394 -->|"in 0"| op_146
  vn_391 -->|"in 1"| op_146
  op_146 -->|out| vn_390
  op_147{"op 147 · copy · 0x0000000141500c43 · block 5"}
  vn_397 -->|"in 0"| op_147
  op_147 -->|out| vn_392
  op_148{"op 148 · MULTIEQUAL · 0x0000000141500bde · block 2"}
  vn_793 -->|"in 0 from block 1 / out 0 / in 0"| op_148
  vn_390 -->|"in 1 from block 4 / out 1 / in 1"| op_148
  op_148 -->|out| vn_394
  op_149{"op 149 · MULTIEQUAL · 0x0000000141500c43 · block 5"}
  vn_793 -->|"in 0 from block 0 / out 0 / in 0"| op_149
  vn_390 -->|"in 1 from block 4 / out 0 / in 1"| op_149
  op_149 -->|out| vn_397
  op_150{"op 150 · [] · 0x0000000141500c1c · block 4"}
  vn_132 -->|"in 0"| op_150
  vn_402 -->|"in 1"| op_150
  op_150 -->|out| vn_401
  op_151{"op 151 · copy · 0x0000000141500c43 · block 5"}
  vn_408 -->|"in 0"| op_151
  op_151 -->|out| vn_403
  op_152{"op 152 · MULTIEQUAL · 0x0000000141500bde · block 2"}
  vn_792 -->|"in 0 from block 1 / out 0 / in 0"| op_152
  vn_401 -->|"in 1 from block 4 / out 1 / in 1"| op_152
  op_152 -->|out| vn_405
  op_153{"op 153 · MULTIEQUAL · 0x0000000141500c43 · block 5"}
  vn_792 -->|"in 0 from block 0 / out 0 / in 0"| op_153
  vn_401 -->|"in 1 from block 4 / out 0 / in 1"| op_153
  op_153 -->|out| vn_408
  op_156{"op 156 · MULTIEQUAL · 0x0000000141500c19 · block 4"}
  vn_225 -->|"in 0 from block 2 / out 0 / in 0"| op_156
  vn_239 -->|"in 1 from block 3 / out 0 / in 1"| op_156
  op_156 -->|out| vn_417
  op_169{"op 169 · [] · 0x0000000141500c1c · block 4"}
  vn_908 -->|"in 0"| op_169
  vn_452 -->|"in 1"| op_169
  op_169 -->|out| vn_451
  op_175{"op 175 · SUB · 0x0000000141500c0e · block 2"}
  vn_476 -->|"in 0"| op_175
  vn_469 -->|"in 1"| op_175
  op_175 -->|out| vn_211
  op_176{"op 176 · [] · 0x0000000141500c1c · block 4"}
  vn_476 -->|"in 0"| op_176
  vn_472 -->|"in 1"| op_176
  op_176 -->|out| vn_471
  op_178{"op 178 · MULTIEQUAL · 0x0000000141500bde · block 2"}
  vn_100 -->|"in 0 from block 1 / out 0 / in 0"| op_178
  vn_471 -->|"in 1 from block 4 / out 1 / in 1"| op_178
  op_178 -->|out| vn_476
  op_194{"op 194 · [] · 0x0000000141500c1c · block 4"}
  vn_818 -->|"in 0"| op_194
  vn_514 -->|"in 1"| op_194
  op_194 -->|out| vn_513
  op_208{"op 208 · ZEXT · 0x0000000141500bde · block 2"}
  vn_405 -->|"in 0"| op_208
  op_208 -->|out| vn_544
  op_212{"op 212 · [] · 0x0000000141500c1c · block 4"}
  vn_560 -->|"in 0"| op_212
  vn_556 -->|"in 1"| op_212
  op_212 -->|out| vn_555
  op_214{"op 214 · MULTIEQUAL · 0x0000000141500bde · block 2"}
  vn_909 -->|"in 0 from block 1 / out 0 / in 0"| op_214
  vn_555 -->|"in 1 from block 4 / out 1 / in 1"| op_214
  op_214 -->|out| vn_560
  op_217{"op 217 · SUB · 0x0000000141500bf8 · block 2"}
  vn_581 -->|"in 0"| op_217
  vn_568 -->|"in 1"| op_217
  op_217 -->|out| vn_134
  op_220{"op 220 · SUB · 0x0000000141500c26 · block 4"}
  vn_576 -->|"in 0"| op_220
  vn_574 -->|"in 1"| op_220
  op_220 -->|out| vn_270
  op_221{"op 221 · [] · 0x0000000141500c1c · block 4"}
  vn_581 -->|"in 0"| op_221
  vn_577 -->|"in 1"| op_221
  op_221 -->|out| vn_576
  op_223{"op 223 · MULTIEQUAL · 0x0000000141500bde · block 2"}
  vn_106 -->|"in 0 from block 1 / out 0 / in 0"| op_223
  vn_576 -->|"in 1 from block 4 / out 1 / in 1"| op_223
  op_223 -->|out| vn_581
  op_290{"op 290 · * · 0x0000000141500bf4 · block 2"}
  vn_544 -->|"in 0"| op_290
  vn_816 -->|"in 1"| op_290
  op_290 -->|out| vn_818
  op_294{"op 294 · [] · 0x0000000141500c1c · block 4"}
  vn_836 -->|"in 0"| op_294
  vn_832 -->|"in 1"| op_294
  op_294 -->|out| vn_831
  op_296{"op 296 · MULTIEQUAL · 0x0000000141500bde · block 2"}
  vn_385 -->|"in 0 from block 1 / out 0 / in 0"| op_296
  vn_268 -->|"in 1 from block 4 / out 1 / in 1"| op_296
  op_296 -->|out| vn_836
  op_316{"op 316 · copy · 0x0000000141500c12 · block 2"}
  vn_906 -->|"in 0"| op_316
  op_316 -->|out| vn_905
  op_317{"op 317 · copy · 0x0000000141500c12 · block 2"}
  vn_560 -->|"in 0"| op_317
  op_317 -->|out| vn_907
  op_318{"op 318 · copy · 0x0000000141500c1c · block 4"}
  vn_394 -->|"in 0"| op_318
  op_318 -->|out| vn_908
  op_319{"op 319 · copy · 0x0000000141500bdb · block 1"}
  vn_100 -->|"in 0"| op_319
  op_319 -->|out| vn_909
  op_320{"op 320 · (cast) · 0x0000000141500c09 · block 2"}
  vn_910 -->|"in 0"| op_320
  op_320 -->|out| vn_159
  op_321{"op 321 · (cast) · 0x0000000141500c0e · block 2"}
  vn_911 -->|"in 0"| op_321
  op_321 -->|out| vn_207
  op_322{"op 322 · (cast) · 0x0000000141500c21 · block 4"}
  vn_912 -->|"in 0"| op_322
  op_322 -->|out| vn_254
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_10 varnode
  class vn_12 varnode
  class vn_24 varnode
  class vn_100 varnode
  class vn_106 varnode
  class vn_107 varnode
  class vn_132 varnode
  class vn_134 varnode
  class vn_156 varnode
  class vn_159 varnode
  class vn_172 varnode
  class vn_201 varnode
  class vn_202 varnode
  class vn_204 varnode
  class vn_207 varnode
  class vn_211 varnode
  class vn_212 varnode
  class vn_215 varnode
  class vn_217 varnode
  class vn_219 varnode
  class vn_222 varnode
  class vn_224 varnode
  class vn_225 varnode
  class vn_227 varnode
  class vn_228 varnode
  class vn_230 varnode
  class vn_237 varnode
  class vn_239 varnode
  class vn_247 varnode
  class vn_248 varnode
  class vn_249 varnode
  class vn_251 varnode
  class vn_253 varnode
  class vn_254 varnode
  class vn_259 varnode
  class vn_268 varnode
  class vn_270 varnode
  class vn_276 varnode
  class vn_278 varnode
  class vn_292 varnode
  class vn_384 varnode
  class vn_385 varnode
  class vn_386 varnode
  class vn_388 varnode
  class vn_390 varnode
  class vn_391 varnode
  class vn_392 varnode
  class vn_394 varnode
  class vn_397 varnode
  class vn_401 varnode
  class vn_402 varnode
  class vn_403 varnode
  class vn_405 varnode
  class vn_408 varnode
  class vn_417 varnode
  class vn_451 varnode
  class vn_452 varnode
  class vn_469 varnode
  class vn_471 varnode
  class vn_472 varnode
  class vn_476 varnode
  class vn_513 varnode
  class vn_514 varnode
  class vn_544 varnode
  class vn_555 varnode
  class vn_556 varnode
  class vn_560 varnode
  class vn_568 varnode
  class vn_574 varnode
  class vn_576 varnode
  class vn_577 varnode
  class vn_581 varnode
  class vn_792 varnode
  class vn_793 varnode
  class vn_816 varnode
  class vn_818 varnode
  class vn_820 varnode
  class vn_821 varnode
  class vn_823 varnode
  class vn_824 varnode
  class vn_825 varnode
  class vn_831 varnode
  class vn_832 varnode
  class vn_836 varnode
  class vn_905 varnode
  class vn_906 varnode
  class vn_907 varnode
  class vn_908 varnode
  class vn_909 varnode
  class vn_910 varnode
  class vn_911 varnode
  class vn_912 varnode
  class op_4 operation
  class op_9 operation
  class op_37 operation
  class op_40 operation
  class op_51 operation
  class op_60 operation
  class op_61 operation
  class op_66 operation
  class op_76 operation
  class op_77 operation
  class op_78 operation
  class op_80 operation
  class op_81 operation
  class op_82 operation
  class op_83 operation
  class op_84 operation
  class op_85 operation
  class op_86 operation
  class op_90 operation
  class op_91 operation
  class op_94 operation
  class op_95 operation
  class op_96 operation
  class op_97 operation
  class op_99 operation
  class op_102 operation
  class op_105 operation
  class op_111 operation
  class op_144 operation
  class op_146 operation
  class op_147 operation
  class op_148 operation
  class op_149 operation
  class op_150 operation
  class op_151 operation
  class op_152 operation
  class op_153 operation
  class op_156 operation
  class op_169 operation
  class op_175 operation
  class op_176 operation
  class op_178 operation
  class op_194 operation
  class op_208 operation
  class op_212 operation
  class op_214 operation
  class op_217 operation
  class op_220 operation
  class op_221 operation
  class op_223 operation
  class op_290 operation
  class op_294 operation
  class op_296 operation
  class op_316 operation
  class op_317 operation
  class op_318 operation
  class op_319 operation
  class op_320 operation
  class op_321 operation
  class op_322 operation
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
    <return_type>
      <type color="0x2" id="0xc0feab8523c497cf">void</type>
      <syntax></syntax>
      <syntax></syntax>
    </return_type>
    <syntax> </syntax>
    <syntax color="0x0">__cdecl</syntax>
    <syntax> </syntax>
    <funcname color="0x3">FUN_141500bb0</funcname>
    <syntax></syntax>
    <syntax open="143">(</syntax>
    <syntax></syntax>
    <vardecl symref="0x4000000000000000">
      <type color="0x2" id="0xc00000fe2e3c3bdf">int</type>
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
    <syntax close="143">)</syntax>
  </funcproto>
  <break indent="0"/>
  <syntax></syntax>
  <break indent="0"/>
  <syntax>{</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000005">
    <type color="0x2" id="0xe465666a6c6d2ffd">undefined8</type>
    <syntax> </syntax>
    <variable color="0x4">uVar1</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000006">
    <type color="0x2" id="0xc000fe2ec2902193">int8</type>
    <syntax> </syntax>
    <variable color="0x4">iVar2</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000007">
    <type color="0x2" id="0xc0008520c2902193">uint8</type>
    <syntax> </syntax>
    <variable color="0x4">uVar3</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000008">
    <type color="0x2" id="0xc000fe2ec2902193">int8</type>
    <syntax> </syntax>
    <variable color="0x4">iVar4</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000009">
    <type color="0x2" id="0xc0008520c2902193">uint8</type>
    <syntax> </syntax>
    <variable color="0x4">uVar5</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x400000000000000a">
    <type color="0x2" id="0xc0008520c2902193">uint8</type>
    <syntax> </syntax>
    <variable color="0x4">uVar6</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x400000000000000b">
    <type color="0x2" id="0xf56e6b6d6e22171b">undefined8</type>
    <syntax> </syntax>
    <variable color="0x4">xVar7</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x400000000000000c">
    <type color="0x2" id="0xf56e6b6d9089e9a9">undefined1</type>
    <syntax> </syntax>
    <variable color="0x4">axVar8</variable>
    <syntax> </syntax>
    <syntax open="166">[</syntax>
    <syntax></syntax>
    <syntax color="0x5">16</syntax>
    <syntax></syntax>
    <syntax close="166">]</syntax>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <block blockref="0">
    <block blockref="0">
      <syntax></syntax>
      <break indent="2"/>
      <op color="0x0" opref="0x9">if</op>
      <syntax> </syntax>
      <syntax open="169">(</syntax>
      <syntax></syntax>
      <variable color="0x6" varref="0x181" opref="0x4">param_1</variable>
      <syntax> </syntax>
      <op opref="0x4">!=</op>
      <syntax> </syntax>
      <variable color="0x5" varref="0xc" opref="0x4">0</variable>
      <syntax></syntax>
      <syntax close="169">)</syntax>
      <syntax> </syntax>
      <syntax>{</syntax>
      <block blockref="1">
        <block blockref="1">
          <break indent="4"/>
          <statement opref="0x25">
            <variable color="0x4" varref="0x64" opref="0x25">uVar3</variable>
            <syntax> </syntax>
            <op opref="0x25">=</op>
            <syntax> </syntax>
            <syntax open="177">(</syntax>
            <syntax></syntax>
            <type color="0x2" id="0xc0008520c2902193">uint8</type>
            <syntax></syntax>
            <syntax></syntax>
            <syntax></syntax>
            <syntax close="177">)</syntax>
            <syntax></syntax>
            <variable color="0x6" varref="0x182" opref="0x25">param_2</variable>
          </statement>
          <syntax></syntax>
          <syntax>;</syntax>
          <break indent="4"/>
          <statement opref="0x28">
            <variable color="0x4" varref="0x6a" opref="0x28">xVar7</variable>
            <syntax> </syntax>
            <op opref="0x28">=</op>
            <syntax> </syntax>
            <variable color="0x5" varref="0x6b" opref="0x28">1</variable>
          </statement>
          <syntax></syntax>
          <syntax>;</syntax>
          <break indent="4"/>
          <statement opref="0x13f">
            <variable color="0x4" varref="0x38d" opref="0x13f">uVar6</variable>
            <syntax> </syntax>
            <op opref="0x13f">=</op>
            <syntax> </syntax>
            <variable color="0x4" varref="0x64" opref="0x13f">uVar3</variable>
          </statement>
          <syntax></syntax>
          <syntax>;</syntax>
        </block>
        <block blockref="2">
          <break indent="4"/>
          <syntax color="0x0">do</syntax>
          <syntax> </syntax>
          <syntax>{</syntax>
          <block blockref="2">
            <block blockref="2">
              <break indent="6"/>
              <statement opref="0xd0">
                <variable color="0x4" varref="0x220" opref="0xd0">uVar5</variable>
                <syntax> </syntax>
                <op opref="0xd0">=</op>
                <syntax> </syntax>
                <syntax open="190">(</syntax>
                <syntax></syntax>
                <type color="0x2" id="0xc0008520c2902193">uint8</type>
                <syntax></syntax>
                <syntax></syntax>
                <syntax></syntax>
                <syntax close="190">)</syntax>
                <syntax></syntax>
                <variable color="0x7" varref="0x195" opref="0xd0">DAT_142bec258</variable>
              </statement>
              <syntax></syntax>
              <syntax>;</syntax>
              <break indent="6"/>
              <statement opref="0x122">
                <variable color="0x4" varref="0x332" opref="0x122">iVar4</variable>
                <syntax> </syntax>
                <op opref="0x122">=</op>
                <syntax> </syntax>
                <variable color="0x4" varref="0x220" opref="0x122">uVar5</variable>
                <syntax> </syntax>
                <op opref="0x122">*</op>
                <syntax> </syntax>
                <variable color="0x5" varref="0x330" opref="0x122">3</variable>
              </statement>
              <syntax></syntax>
              <syntax>;</syntax>
              <break indent="6"/>
              <statement opref="0x33">
                <variable color="0x7" varref="0x84" opref="0x33">DAT_142bec258</variable>
                <syntax> </syntax>
                <op opref="0x33">=</op>
                <syntax> </syntax>
                <variable color="0x7" varref="0x195" opref="0x33">DAT_142bec258</variable>
                <syntax> </syntax>
                <op opref="0x33">+</op>
                <syntax> </syntax>
                <syntax open="199">(</syntax>
                <syntax></syntax>
                <type color="0x2" id="0xc000fe2ec2902199">int2</type>
                <syntax></syntax>
                <syntax></syntax>
                <syntax></syntax>
                <syntax close="199">)</syntax>
                <syntax></syntax>
                <variable color="0x4" varref="0x245" opref="0xd9">xVar7</variable>
              </statement>
              <syntax></syntax>
              <syntax>;</syntax>
              <break indent="6"/>
              <statement opref="0x42">
                <op opref="0x42">*</op>
                <syntax></syntax>
                <syntax open="205">(</syntax>
                <syntax></syntax>
                <type color="0x2" id="0xf56e6b6d6e22171b">undefined8</type>
                <syntax> </syntax>
                <op>*</op>
                <syntax></syntax>
                <syntax></syntax>
                <syntax></syntax>
                <syntax close="205">)</syntax>
                <syntax></syntax>
                <syntax open="208">(</syntax>
                <syntax></syntax>
                <variable color="0x7" varref="0x18a" opref="0x3d">DAT_142bec250</variable>
                <syntax> </syntax>
                <op opref="0x3d">+</op>
                <syntax> </syntax>
                <variable color="0x4" varref="0x220" opref="0x3c">uVar5</variable>
                <syntax> </syntax>
                <op opref="0x3c">*</op>
                <syntax> </syntax>
                <variable color="0x5" varref="0x335" opref="0x3c">0x18</variable>
                <syntax></syntax>
                <syntax close="208">)</syntax>
                <syntax> </syntax>
                <op opref="0x42">=</op>
                <syntax> </syntax>
                <variable color="0x5" varref="0x337" opref="0x42">0</variable>
              </statement>
              <syntax></syntax>
              <syntax>;</syntax>
              <break indent="6"/>
              <statement opref="0x50">
                <op opref="0x50">*</op>
                <syntax></syntax>
                <syntax open="214">(</syntax>
                <syntax></syntax>
                <type color="0x2" id="0xc000fe2ec290219f">int4</type>
                <syntax> </syntax>
                <op>*</op>
                <syntax></syntax>
                <syntax></syntax>
                <syntax></syntax>
                <syntax close="214">)</syntax>
                <syntax></syntax>
                <syntax open="217">(</syntax>
                <syntax></syntax>
                <variable color="0x7" varref="0x18a" opref="0x4c">DAT_142bec250</variable>
                <syntax> </syntax>
                <op opref="0x4c">+</op>
                <syntax> </syntax>
                <variable color="0x5" varref="0xca" opref="0x4c">8</variable>
                <syntax> </syntax>
                <op opref="0x4e">+</op>
                <syntax> </syntax>
                <variable color="0x4" varref="0x220" opref="0x4d">uVar5</variable>
                <syntax> </syntax>
                <op opref="0x4d">*</op>
                <syntax> </syntax>
                <variable color="0x5" varref="0x338" opref="0x4d">0x18</variable>
                <syntax></syntax>
                <syntax close="217">)</syntax>
                <syntax> </syntax>
                <op opref="0x50">=</op>
                <syntax> </syntax>
                <syntax open="221">(</syntax>
                <syntax></syntax>
                <type color="0x2" id="0xc000fe2ec290219f">int4</type>
                <syntax></syntax>
                <syntax></syntax>
                <syntax></syntax>
                <syntax close="221">)</syntax>
                <syntax></syntax>
                <variable color="0x4" varref="0x1dc" opref="0xaf">uVar3</variable>
              </statement>
              <syntax></syntax>
              <syntax>;</syntax>
              <break indent="6"/>
              <statement opref="0x13c">
                <variable color="0x4" varref="0x389" opref="0x13c">axVar8</variable>
                <syntax></syntax>
                <op opref="0x13c">.</op>
                <syntax></syntax>
                <syntax>_8_8_</syntax>
                <syntax> </syntax>
                <op opref="0x13c">=</op>
                <syntax> </syntax>
                <variable color="0x5" varref="0x38a" opref="0x13c">0</variable>
              </statement>
              <syntax></syntax>
              <syntax>;</syntax>
              <break indent="6"/>
              <statement opref="0x13d">
                <variable color="0x4" varref="0x38b" opref="0x13d">axVar8</variable>
                <syntax></syntax>
                <op opref="0x13d">.</op>
                <syntax></syntax>
                <syntax>_0_8_</syntax>
                <syntax> </syntax>
                <op opref="0x13d">=</op>
                <syntax> </syntax>
                <variable color="0x4" varref="0x230" opref="0x13d">uVar6</variable>
              </statement>
              <syntax></syntax>
              <syntax>;</syntax>
              <break indent="6"/>
              <statement opref="0x55">
                <variable color="0x4" varref="0xe1" opref="0x55">uVar1</variable>
                <syntax> </syntax>
                <op opref="0x55">=</op>
                <syntax> </syntax>
                <op opref="0x55">SUB168</op>
                <syntax></syntax>
                <syntax open="232">(</syntax>
                <syntax></syntax>
                <op opref="0x51">ZEXT816</op>
                <syntax></syntax>
                <syntax open="236">(</syntax>
                <syntax></syntax>
                <variable color="0x5" varref="0x334" opref="0x51">8</variable>
                <syntax></syntax>
                <syntax close="236">)</syntax>
                <syntax> </syntax>
                <op opref="0x53">*</op>
                <syntax> </syntax>
                <variable color="0x4" varref="0xd9" opref="0x53">axVar8</variable>
                <syntax></syntax>
                <op opref="0x55">,</op>
                <syntax></syntax>
                <variable color="0x5" varref="0xe3" opref="0x55">0</variable>
                <syntax></syntax>
                <syntax close="232">)</syntax>
              </statement>
              <syntax></syntax>
              <syntax>;</syntax>
              <break indent="6"/>
              <op color="0x0" opref="0x5a">if</op>
              <syntax> </syntax>
              <syntax open="237">(</syntax>
              <syntax></syntax>
              <op opref="0x54">SUB168</op>
              <syntax></syntax>
              <syntax open="240">(</syntax>
              <syntax></syntax>
              <op opref="0x51">ZEXT816</op>
              <syntax></syntax>
              <syntax open="244">(</syntax>
              <syntax></syntax>
              <variable color="0x5" varref="0x334" opref="0x51">8</variable>
              <syntax></syntax>
              <syntax close="244">)</syntax>
              <syntax> </syntax>
              <op opref="0x53">*</op>
              <syntax> </syntax>
              <variable color="0x4" varref="0xd9" opref="0x53">axVar8</variable>
              <syntax></syntax>
              <op opref="0x54">,</op>
              <syntax></syntax>
              <variable color="0x5" varref="0xe0" opref="0x54">8</variable>
              <syntax></syntax>
              <syntax close="240">)</syntax>
              <syntax> </syntax>
              <op opref="0x56">!=</op>
              <syntax> </syntax>
              <variable color="0x5" varref="0xe6" opref="0x56">0</variable>
              <syntax></syntax>
              <syntax close="237">)</syntax>
              <syntax> </syntax>
              <syntax>{</syntax>
              <block blockref="3">
                <break indent="8"/>
                <statement opref="0x5b">
                  <variable color="0x4" varref="0xef" opref="0x5b">uVar1</variable>
                  <syntax> </syntax>
                  <op opref="0x5b">=</op>
                  <syntax> </syntax>
                  <variable color="0x5" varref="0x339" opref="0x5b">0xffffffffffffffff</variable>
                </statement>
                <syntax></syntax>
                <syntax>;</syntax>
              </block>
              <break indent="6"/>
              <syntax>}</syntax>
            </block>
            <block blockref="4">
              <break indent="6"/>
              <statement opref="0x13e">
                <variable color="0x4" varref="0x38c" opref="0x13e">iVar2</variable>
                <syntax> </syntax>
                <op opref="0x13e">=</op>
                <syntax> </syntax>
                <variable color="0x7" varref="0x18a" opref="0x13e">DAT_142bec250</variable>
              </statement>
              <syntax></syntax>
              <syntax>;</syntax>
              <break indent="6"/>
              <statement opref="0x5e">
                <variable color="0x4" varref="0x184" opref="0x5e">uVar1</variable>
                <syntax> </syntax>
                <op opref="0x5e">=</op>
                <syntax> </syntax>
                <funcname color="0x3" opref="0x5e">FUN_140001044</funcname>
                <syntax></syntax>
                <syntax open="255">(</syntax>
                <syntax></syntax>
                <variable color="0x4" varref="0x1a1" opref="0x5e">uVar1</variable>
                <syntax></syntax>
                <syntax close="255">)</syntax>
              </statement>
              <syntax></syntax>
              <syntax>;</syntax>
              <break indent="6"/>
              <statement opref="0x63">
                <op opref="0x63">*</op>
                <syntax></syntax>
                <syntax open="260">(</syntax>
                <syntax></syntax>
                <type color="0x2" id="0xe465666a6c6d2ffd">undefined8</type>
                <syntax> </syntax>
                <op>*</op>
                <syntax></syntax>
                <syntax></syntax>
                <syntax></syntax>
                <syntax close="260">)</syntax>
                <syntax></syntax>
                <syntax open="263">(</syntax>
                <syntax></syntax>
                <variable color="0x4" varref="0x1c3" opref="0x5f">iVar2</variable>
                <syntax> </syntax>
                <op opref="0x5f">+</op>
                <syntax> </syntax>
                <variable color="0x5" varref="0xf9" opref="0x5f">0x10</variable>
                <syntax> </syntax>
                <op opref="0x61">+</op>
                <syntax> </syntax>
                <variable color="0x4" varref="0x201" opref="0x60">iVar4</variable>
                <syntax> </syntax>
                <op opref="0x60">*</op>
                <syntax> </syntax>
                <variable color="0x5" varref="0xfd" opref="0x60">8</variable>
                <syntax></syntax>
                <syntax close="263">)</syntax>
                <syntax> </syntax>
                <op opref="0x63">=</op>
                <syntax> </syntax>
                <variable color="0x4" varref="0x184" opref="0x63">uVar1</variable>
              </statement>
              <syntax></syntax>
              <syntax>;</syntax>
              <break indent="6"/>
              <statement opref="0x66">
                <variable color="0x6" varref="0x10c" opref="0x66">param_1</variable>
                <syntax> </syntax>
                <op opref="0x66">=</op>
                <syntax> </syntax>
                <variable color="0x6" varref="0x33f" opref="0x66">param_1</variable>
                <syntax> </syntax>
                <op opref="0x66">-</op>
                <syntax> </syntax>
                <syntax open="270">(</syntax>
                <syntax></syntax>
                <type color="0x2" id="0xc000fe2ec290219f">int4</type>
                <syntax></syntax>
                <syntax></syntax>
                <syntax></syntax>
                <syntax close="270">)</syntax>
                <syntax></syntax>
                <variable color="0x4" varref="0x240" opref="0xdc">xVar7</variable>
              </statement>
              <syntax></syntax>
              <syntax>;</syntax>
            </block>
          </block>
          <break indent="4"/>
          <syntax>}</syntax>
          <syntax> </syntax>
          <op color="0x0" opref="0x6f">while</op>
          <syntax> </syntax>
          <syntax open="272">(</syntax>
          <syntax></syntax>
          <variable color="0x6" varref="0x10c" opref="0x69">param_1</variable>
          <syntax> </syntax>
          <op opref="0x69">!=</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x116" opref="0x69">0</variable>
          <syntax></syntax>
          <syntax close="272">)</syntax>
          <syntax></syntax>
          <syntax>;</syntax>
        </block>
      </block>
      <break indent="2"/>
      <syntax>}</syntax>
    </block>
    <block blockref="5">
      <break indent="2"/>
      <statement opref="0x90">
        <op color="0x0" opref="0x90">return</op>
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
