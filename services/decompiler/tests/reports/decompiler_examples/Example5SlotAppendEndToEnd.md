# Example5SlotAppendEndToEnd

## Overview

> Example 5: the complete slot-append helper function.

| Fact | Value |
| --- | --- |
| Entry | `0x0000000141501684` |
| Function interval (end exclusive) | `[0x0000000141501684, 0x00000001415016f5)` |
| Input size | 113 bytes |
| Decoded instructions / Low P-Code operations | 31 / 140 |
| Native SSA operations / varnodes | 51 / 90 |
| Decoder | addrsize=2, opsize=1, rexprefix=0, longMode=1 |

## Exact function bytes

<details>
<summary>Show exact input bytes</summary>

```text
48 89 5c 24 08 48 89 6c 24 10 48 89 74 24 18 57
48 83 ec 20 0f b6 fa 49 8b e8 48 8b f2 48 8b 04
f9 48 8b d9 48 85 c0 74 06 83 78 40 07 75 19 b9
80 00 00 00 e8 87 f9 af fe 48 8b 0c fb 83 60 40
00 48 89 08 48 89 04 fb 8b 48 40 48 8b 5c 24 30
48 89 74 c8 48 48 8b 48 40 48 8b 74 24 40 48 89
6c c8 08 ff 40 40 48 8b 6c 24 38 48 83 c4 20 5f
c3
```

</details>

## Decompiler input

<details>
<summary>Show symbols, signature, variables, types, and decoder context</summary>

- **Input mode:** bounded x86-64 function bytes decoded with `x86-64.sla`
- **Entry:** `0x0000000141501684`
- **Function end (exclusive):** `0x00000001415016f5`
- **Context:** addrsize=2, opsize=1, rexprefix=0, longMode=1

### Input symbols

| Address | Name | Namespace | Kind | Type / size | Attributes |
| --- | --- | --- | --- | --- | --- |
| `0x0000000000000288` | FUN_140001044 | _global_ | function | _unspecified_ | _none_ |
| `0x0000000140001044` | FUN_140001044 | _global_ | function | _unspecified_ | _none_ |
| `0x0000000141501684` | FUN_141501684 | _global_ | function | _unspecified_ | _none_ |
| `0x00000001415016b3` | FUN_140001044 | _global_ | function | _unspecified_ | _none_ |
| `0x00000001415016cc` | FUN_140001044 | _global_ | function | _unspecified_ | _none_ |

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | void |
| Calling convention | default |
| Full prototype | void default (longlong param_1 @ register:0x0000000000000008:8, ulonglong param_2 @ register:0x0000000000000010:8, undefined8 param_3 @ register:0x0000000000000080:8) |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| param_1 | longlong | `register:0x0000000000000008:8` |
| param_2 | ulonglong | `register:0x0000000000000010:8` |
| param_3 | undefined8 | `register:0x0000000000000080:8` |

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
| longlong | 8 bytes | unsigned integer | true | _no additional definition_ |
| ulonglong | 8 bytes | unsigned integer | true | _no additional definition_ |
| undefined8 | 8 bytes | unsigned integer | true | _no additional definition_ |
| void | 1 bytes | void | true | _no additional definition_ |

</details>

## Low P-Code + ASM

Each instruction expands to its decoded ASM and corresponding readable Low P-Code.

<details>
<summary>Show 31 instructions and 140 Low P-Code operations</summary>

<details>
<summary><code>0x0000000141501684</code> &nbsp; <code>MOV qword ptr [RSP + 0x8],RBX</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_1:8 = INT_ADD(0x8:8, RSP)
unique_2:8 = COPY(RBX)
STORE<ram>(unique_1:8, unique_2:8)
```

</details>

<details>
<summary><code>0x0000000141501689</code> &nbsp; <code>MOV qword ptr [RSP + 0x10],RBP</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_1:8 = INT_ADD(0x10:8, RSP)
unique_2:8 = COPY(RBP)
STORE<ram>(unique_1:8, unique_2:8)
```

</details>

<details>
<summary><code>0x000000014150168e</code> &nbsp; <code>MOV qword ptr [RSP + 0x18],RSI</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_1:8 = INT_ADD(0x18:8, RSP)
unique_2:8 = COPY(RSI)
STORE<ram>(unique_1:8, unique_2:8)
```

</details>

<details>
<summary><code>0x0000000141501693</code> &nbsp; <code>PUSH RDI</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_3:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE<ram>(RSP, unique_3:8)
```

</details>

<details>
<summary><code>0x0000000141501694</code> &nbsp; <code>SUB RSP,0x20</code> &nbsp; &middot; &nbsp; 9 Low P-Code ops</summary>

```text
CF = INT_LESS(RSP, 0x20:8)
OF = INT_SBORROW(RSP, 0x20:8)
RSP = INT_SUB(RSP, 0x20:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_4:8 = INT_AND(RSP, 0xff:8)
unique_5:1 = POPCOUNT(unique_4:8)
unique_6:1 = INT_AND(unique_5:1, 0x1:1)
PF = INT_EQUAL(unique_6:1, 0x0:1)
```

</details>

<details>
<summary><code>0x0000000141501698</code> &nbsp; <code>MOVZX EDI,DL</code> &nbsp; &middot; &nbsp; 2 Low P-Code ops</summary>

```text
EDI = INT_ZEXT(DL)
RDI = INT_ZEXT(EDI)
```

</details>

<details>
<summary><code>0x000000014150169b</code> &nbsp; <code>MOV RBP,R8</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
RBP = COPY(R8)
```

</details>

<details>
<summary><code>0x000000014150169e</code> &nbsp; <code>MOV RSI,RDX</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
RSI = COPY(RDX)
```

</details>

<details>
<summary><code>0x00000001415016a1</code> &nbsp; <code>MOV RAX,qword ptr [RCX + RDI*0x8]</code> &nbsp; &middot; &nbsp; 4 Low P-Code ops</summary>

```text
unique_7:8 = INT_MULT(RDI, 0x8:8)
unique_8:8 = INT_ADD(RCX, unique_7:8)
unique_9:8 = LOAD<ram>(unique_8:8)
RAX = COPY(unique_9:8)
```

</details>

<details>
<summary><code>0x00000001415016a5</code> &nbsp; <code>MOV RBX,RCX</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
RBX = COPY(RCX)
```

</details>

<details>
<summary><code>0x00000001415016a8</code> &nbsp; <code>TEST RAX,RAX</code> &nbsp; &middot; &nbsp; 9 Low P-Code ops</summary>

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_10:8 = INT_AND(RAX, RAX)
SF = INT_SLESS(unique_10:8, 0x0:8)
ZF = INT_EQUAL(unique_10:8, 0x0:8)
unique_4:8 = INT_AND(unique_10:8, 0xff:8)
unique_5:1 = POPCOUNT(unique_4:8)
unique_6:1 = INT_AND(unique_5:1, 0x1:1)
PF = INT_EQUAL(unique_6:1, 0x0:1)
```

</details>

<details>
<summary><code>0x00000001415016ab</code> &nbsp; <code>JZ 0x1415016b3</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
CBRANCH(FUN_140001044, ZF)
```

</details>

<details>
<summary><code>0x00000001415016ad</code> &nbsp; <code>CMP dword ptr [RAX + 0x40],0x7</code> &nbsp; &middot; &nbsp; 12 Low P-Code ops</summary>

```text
unique_11:8 = INT_ADD(RAX, 0x40:8)
unique_12:4 = LOAD<ram>(unique_11:8)
unique_13:4 = COPY(unique_12:4)
CF = INT_LESS(unique_13:4, 0x7:4)
OF = INT_SBORROW(unique_13:4, 0x7:4)
unique_14:4 = INT_SUB(unique_13:4, 0x7:4)
SF = INT_SLESS(unique_14:4, 0x0:4)
ZF = INT_EQUAL(unique_14:4, 0x0:4)
unique_4:4 = INT_AND(unique_14:4, 0xff:4)
unique_5:1 = POPCOUNT(unique_4:4)
unique_6:1 = INT_AND(unique_5:1, 0x1:1)
PF = INT_EQUAL(unique_6:1, 0x0:1)
```

</details>

<details>
<summary><code>0x00000001415016b1</code> &nbsp; <code>JNZ 0x1415016cc</code> &nbsp; &middot; &nbsp; 2 Low P-Code ops</summary>

```text
unique_15:1 = BOOL_NEGATE(ZF)
CBRANCH(FUN_140001044, unique_15:1)
```

</details>

<details>
<summary><code>0x00000001415016b3</code> &nbsp; <code>MOV ECX,0x80</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
RCX = COPY(0x80:8)
```

</details>

<details>
<summary><code>0x00000001415016b8</code> &nbsp; <code>CALL 0x140001044</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE<ram>(RSP, 0x1415016bd:8)
CALL(FUN_140001044)
```

</details>

<details>
<summary><code>0x00000001415016bd</code> &nbsp; <code>MOV RCX,qword ptr [RBX + RDI*0x8]</code> &nbsp; &middot; &nbsp; 4 Low P-Code ops</summary>

```text
unique_7:8 = INT_MULT(RDI, 0x8:8)
unique_8:8 = INT_ADD(RBX, unique_7:8)
unique_9:8 = LOAD<ram>(unique_8:8)
RCX = COPY(unique_9:8)
```

</details>

<details>
<summary><code>0x00000001415016c1</code> &nbsp; <code>AND dword ptr [RAX + 0x40],0x0</code> &nbsp; &middot; &nbsp; 15 Low P-Code ops</summary>

```text
unique_11:8 = INT_ADD(RAX, 0x40:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_16:4 = LOAD<ram>(unique_11:8)
unique_16:4 = INT_AND(unique_16:4, 0x0:4)
STORE<ram>(unique_11:8, unique_16:4)
unique_16:4 = LOAD<ram>(unique_11:8)
SF = INT_SLESS(unique_16:4, 0x0:4)
unique_16:4 = LOAD<ram>(unique_11:8)
ZF = INT_EQUAL(unique_16:4, 0x0:4)
unique_16:4 = LOAD<ram>(unique_11:8)
unique_4:4 = INT_AND(unique_16:4, 0xff:4)
unique_5:1 = POPCOUNT(unique_4:4)
unique_6:1 = INT_AND(unique_5:1, 0x1:1)
PF = INT_EQUAL(unique_6:1, 0x0:1)
```

</details>

<details>
<summary><code>0x00000001415016c5</code> &nbsp; <code>MOV qword ptr [RAX],RCX</code> &nbsp; &middot; &nbsp; 2 Low P-Code ops</summary>

```text
unique_2:8 = COPY(RCX)
STORE<ram>(RAX, unique_2:8)
```

</details>

<details>
<summary><code>0x00000001415016c8</code> &nbsp; <code>MOV qword ptr [RBX + RDI*0x8],RAX</code> &nbsp; &middot; &nbsp; 4 Low P-Code ops</summary>

```text
unique_7:8 = INT_MULT(RDI, 0x8:8)
unique_8:8 = INT_ADD(RBX, unique_7:8)
unique_2:8 = COPY(RAX)
STORE<ram>(unique_8:8, unique_2:8)
```

</details>

<details>
<summary><code>0x00000001415016cc</code> &nbsp; <code>MOV ECX,dword ptr [RAX + 0x40]</code> &nbsp; &middot; &nbsp; 4 Low P-Code ops</summary>

```text
unique_11:8 = INT_ADD(RAX, 0x40:8)
unique_12:4 = LOAD<ram>(unique_11:8)
ECX = COPY(unique_12:4)
RCX = INT_ZEXT(ECX)
```

</details>

<details>
<summary><code>0x00000001415016cf</code> &nbsp; <code>MOV RBX,qword ptr [RSP + 0x30]</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_1:8 = INT_ADD(0x30:8, RSP)
unique_9:8 = LOAD<ram>(unique_1:8)
RBX = COPY(unique_9:8)
```

</details>

<details>
<summary><code>0x00000001415016d4</code> &nbsp; <code>MOV qword ptr [RAX + RCX*0x8 + 0x48],RSI</code> &nbsp; &middot; &nbsp; 5 Low P-Code ops</summary>

```text
unique_17:8 = INT_ADD(0x48:8, RAX)
unique_18:8 = INT_MULT(RCX, 0x8:8)
unique_19:8 = INT_ADD(unique_17:8, unique_18:8)
unique_2:8 = COPY(RSI)
STORE<ram>(unique_19:8, unique_2:8)
```

</details>

<details>
<summary><code>0x00000001415016d9</code> &nbsp; <code>MOV RCX,qword ptr [RAX + 0x40]</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_11:8 = INT_ADD(RAX, 0x40:8)
unique_9:8 = LOAD<ram>(unique_11:8)
RCX = COPY(unique_9:8)
```

</details>

<details>
<summary><code>0x00000001415016dd</code> &nbsp; <code>MOV RSI,qword ptr [RSP + 0x40]</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_1:8 = INT_ADD(0x40:8, RSP)
unique_9:8 = LOAD<ram>(unique_1:8)
RSI = COPY(unique_9:8)
```

</details>

<details>
<summary><code>0x00000001415016e2</code> &nbsp; <code>MOV qword ptr [RAX + RCX*0x8 + 0x8],RBP</code> &nbsp; &middot; &nbsp; 5 Low P-Code ops</summary>

```text
unique_17:8 = INT_ADD(0x8:8, RAX)
unique_18:8 = INT_MULT(RCX, 0x8:8)
unique_19:8 = INT_ADD(unique_17:8, unique_18:8)
unique_2:8 = COPY(RBP)
STORE<ram>(unique_19:8, unique_2:8)
```

</details>

<details>
<summary><code>0x00000001415016e7</code> &nbsp; <code>INC dword ptr [RAX + 0x40]</code> &nbsp; &middot; &nbsp; 15 Low P-Code ops</summary>

```text
unique_11:8 = INT_ADD(RAX, 0x40:8)
unique_16:4 = LOAD<ram>(unique_11:8)
OF = INT_SCARRY(unique_16:4, 0x1:4)
unique_16:4 = LOAD<ram>(unique_11:8)
unique_16:4 = INT_ADD(unique_16:4, 0x1:4)
STORE<ram>(unique_11:8, unique_16:4)
unique_16:4 = LOAD<ram>(unique_11:8)
SF = INT_SLESS(unique_16:4, 0x0:4)
unique_16:4 = LOAD<ram>(unique_11:8)
ZF = INT_EQUAL(unique_16:4, 0x0:4)
unique_16:4 = LOAD<ram>(unique_11:8)
unique_4:4 = INT_AND(unique_16:4, 0xff:4)
unique_5:1 = POPCOUNT(unique_4:4)
unique_6:1 = INT_AND(unique_5:1, 0x1:1)
PF = INT_EQUAL(unique_6:1, 0x0:1)
```

</details>

<details>
<summary><code>0x00000001415016ea</code> &nbsp; <code>MOV RBP,qword ptr [RSP + 0x38]</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_1:8 = INT_ADD(0x38:8, RSP)
unique_9:8 = LOAD<ram>(unique_1:8)
RBP = COPY(unique_9:8)
```

</details>

<details>
<summary><code>0x00000001415016ef</code> &nbsp; <code>ADD RSP,0x20</code> &nbsp; &middot; &nbsp; 9 Low P-Code ops</summary>

```text
CF = INT_CARRY(RSP, 0x20:8)
OF = INT_SCARRY(RSP, 0x20:8)
RSP = INT_ADD(RSP, 0x20:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_4:8 = INT_AND(RSP, 0xff:8)
unique_5:1 = POPCOUNT(unique_4:8)
unique_6:1 = INT_AND(unique_5:1, 0x1:1)
PF = INT_EQUAL(unique_6:1, 0x0:1)
```

</details>

<details>
<summary><code>0x00000001415016f3</code> &nbsp; <code>POP RDI</code> &nbsp; &middot; &nbsp; 4 Low P-Code ops</summary>

```text
unique_20:8 = COPY(0x0:8)
unique_20:8 = LOAD<ram>(RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_20:8)
```

</details>

<details>
<summary><code>0x00000001415016f4</code> &nbsp; <code>RET</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
register_0x288:8 = LOAD<ram>(RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(register_0x288:8)
```

</details>

</details>

## Decompiled C

```c

void __cdecl FUN_141501684(longlong param_1,ulonglong param_2,undefined8 param_3)

{
  void * puVar1;
  uint8 uVar2;
  undefined8 uVar3;

  uVar2 = param_2 & 0xff;
  puVar1 = *(void * *)(param_1 + uVar2 * 8);
  if ((puVar1 == (void *)0x0) || ((int4)puVar1[8] == 7)) {
    puVar1 = FUN_140001044();
    uVar3 = *(undefined8 *)(param_1 + uVar2 * 8);
    *(undefined4 *)(puVar1 + 8) = 0;
    *puVar1 = uVar3;
    *(void * *)(param_1 + uVar2 * 8) = puVar1;
  }
  puVar1[(uint8)(uint4)puVar1[8] + 9] = param_2;
  puVar1[puVar1[8] + 1] = param_3;
  *(int4 *)(puVar1 + 8) = (int4)puVar1[8] + 1;
  return;
}
```

## High P-Code SSA graph

Operation nodes include sequence, opcode, source address, and block; varnode nodes include storage, width, and high-variable name. Edges show input slots and phi predecessor routing.

<details>
<summary>Show Mermaid SSA graph</summary>

```mermaid
flowchart LR
  vn_66["v66 · unique_1 · 8 bytes"]
  vn_68["v68 · 0x8 · 8 bytes"]
  vn_69["v69 · unique_2 · 8 bytes"]
  vn_72["v72 · unique_3 · 8 bytes · puVar1"]
  vn_73["v73 · const:native_object_1 · 8 bytes"]
  vn_89["v89 · ZF · 1 bytes"]
  vn_91["v91 · 0x0 · 8 bytes"]
  vn_103["v103 · FUN_140001044 · 1 bytes"]
  vn_105["v105 · unique_4 · 8 bytes"]
  vn_108["v108 · unique_5 · 4 bytes"]
  vn_109["v109 · const:native_object_1 · 8 bytes"]
  vn_125["v125 · ZF · 1 bytes"]
  vn_141["v141 · FUN_140001044 · 1 bytes"]
  vn_149["v149 · fspec:native_object_2 · 8 bytes"]
  vn_150["v150 · unique_1 · 8 bytes"]
  vn_152["v152 · 0x8 · 8 bytes"]
  vn_153["v153 · unique_2 · 8 bytes"]
  vn_156["v156 · unique_3 · 8 bytes · uVar3"]
  vn_157["v157 · const:native_object_1 · 8 bytes"]
  vn_161["v161 · unique_4 · 8 bytes"]
  vn_174["v174 · const:native_object_1 · 8 bytes"]
  vn_205["v205 · const:native_object_1 · 8 bytes"]
  vn_208["v208 · unique_1 · 8 bytes"]
  vn_210["v210 · 0x8 · 8 bytes"]
  vn_211["v211 · unique_2 · 8 bytes"]
  vn_216["v216 · const:native_object_1 · 8 bytes"]
  vn_219["v219 · unique_4 · 8 bytes"]
  vn_222["v222 · unique_5 · 4 bytes"]
  vn_223["v223 · const:native_object_1 · 8 bytes"]
  vn_243["v243 · unique_6 · 8 bytes"]
  vn_248["v248 · const:native_object_1 · 8 bytes"]
  vn_251["v251 · unique_4 · 8 bytes"]
  vn_254["v254 · unique_3 · 8 bytes"]
  vn_255["v255 · const:native_object_1 · 8 bytes"]
  vn_273["v273 · unique_6 · 8 bytes"]
  vn_278["v278 · const:native_object_1 · 8 bytes"]
  vn_281["v281 · unique_4 · 8 bytes"]
  vn_290["v290 · unique_7 · 4 bytes"]
  vn_291["v291 · const:native_object_1 · 8 bytes"]
  vn_293["v293 · unique_7 · 4 bytes"]
  vn_295["v295 · 0x1 · 4 bytes"]
  vn_296["v296 · const:native_object_1 · 8 bytes"]
  vn_379["v379 · 0x0 · 8 bytes"]
  vn_380["v380 · RCX · 8 bytes · param_1"]
  vn_381["v381 · RDX · 8 bytes · param_2"]
  vn_382["v382 · R8 · 8 bytes · param_3"]
  vn_383["v383 · RAX · 8 bytes · puVar1"]
  vn_384["v384 · RAX · 8 bytes · puVar1"]
  vn_392["v392 · RCX · 8 bytes"]
  vn_419["v419 · RBX · 8 bytes · param_1"]
  vn_420["v420 · iop:native_object_3 · 8 bytes"]
  vn_431["v431 · RBP · 8 bytes · param_3"]
  vn_432["v432 · iop:native_object_3 · 8 bytes"]
  vn_433["v433 · RBP · 8 bytes · param_3"]
  vn_437["v437 · RSI · 8 bytes · param_2"]
  vn_438["v438 · iop:native_object_3 · 8 bytes"]
  vn_439["v439 · RSI · 8 bytes · param_2"]
  vn_447["v447 · RDI · 8 bytes · uVar2"]
  vn_449["v449 · RDI · 8 bytes · uVar2"]
  vn_450["v450 · iop:native_object_3 · 8 bytes"]
  vn_615["v615 · 0xff · 8 bytes"]
  vn_618["v618 · 0x7 · 4 bytes"]
  vn_622["v622 · 0x0 · 4 bytes"]
  vn_652["v652 · 0x8 · 8 bytes"]
  vn_653["v653 · 0x8 · 8 bytes"]
  vn_655["v655 · 0x8 · 8 bytes"]
  vn_656["v656 · 0x8 · 8 bytes"]
  vn_658["v658 · 0x8 · 8 bytes"]
  vn_659["v659 · 0x8 · 8 bytes"]
  vn_663["v663 · 0x9 · 8 bytes"]
  vn_664["v664 · unique_8 · 8 bytes"]
  vn_665["v665 · 0x8 · 8 bytes"]
  vn_667["v667 · 0x8 · 8 bytes"]
  vn_668["v668 · 0x8 · 8 bytes"]
  vn_672["v672 · 0x1 · 8 bytes"]
  vn_673["v673 · unique_9 · 8 bytes"]
  vn_674["v674 · 0x8 · 8 bytes"]
  vn_676["v676 · 0x8 · 8 bytes"]
  vn_677["v677 · 0x8 · 8 bytes"]
  vn_679["v679 · unique_10 · 8 bytes"]
  vn_680["v680 · 0x0 · 4 bytes"]
  vn_681["v681 · unique_11 · 8 bytes"]
  vn_682["v682 · 0x0 · 4 bytes"]
  vn_683["v683 · unique_12 · 8 bytes"]
  vn_684["v684 · 0x0 · 4 bytes"]
  vn_685["v685 · unique_13 · 8 bytes"]
  vn_686["v686 · unique_14 · 8 bytes"]
  vn_687["v687 · unique_15 · 8 bytes"]
  vn_688["v688 · unique_16 · 8 bytes"]
  vn_689["v689 · unique_17 · 8 bytes"]
  op_25{"op 25 · * · 0x00000001415016a1 · block 0"}
  vn_447 -->|"in 0"| op_25
  vn_68 -->|"in 1"| op_25
  op_25 -->|out| vn_66
  op_26{"op 26 · + · 0x00000001415016a1 · block 0"}
  vn_380 -->|"in 0"| op_26
  vn_66 -->|"in 1"| op_26
  op_26 -->|out| vn_685
  op_27{"op 27 · load · 0x00000001415016a1 · block 0"}
  vn_73 -->|"in 0"| op_27
  vn_69 -->|"in 1"| op_27
  op_27 -->|out| vn_72
  op_34{"op 34 · == · 0x00000001415016a8 · block 0"}
  vn_72 -->|"in 0"| op_34
  vn_91 -->|"in 1"| op_34
  op_34 -->|out| vn_89
  op_39{"op 39 · goto · 0x00000001415016ab · block 0"}
  vn_103 -->|"in 0"| op_39
  vn_89 -->|"in 1"| op_39
  op_41{"op 41 · load · 0x00000001415016ad · block 1"}
  vn_109 -->|"in 0"| op_41
  vn_105 -->|"in 1"| op_41
  op_41 -->|out| vn_679
  op_47{"op 47 · == · 0x00000001415016ad · block 1"}
  vn_108 -->|"in 0"| op_47
  vn_618 -->|"in 1"| op_47
  op_47 -->|out| vn_125
  op_53{"op 53 · goto · 0x00000001415016b1 · block 1"}
  vn_141 -->|"in 0"| op_53
  vn_125 -->|"in 1"| op_53
  op_56{"op 56 · call · 0x00000001415016b8 · calls FUN_140001044 · block 2"}
  vn_149 -->|"in 0"| op_56
  op_56 -->|out| vn_383
  op_57{"op 57 · * · 0x00000001415016bd · block 2"}
  vn_449 -->|"in 0"| op_57
  vn_152 -->|"in 1"| op_57
  op_57 -->|out| vn_150
  op_58{"op 58 · + · 0x00000001415016bd · block 2"}
  vn_419 -->|"in 0"| op_58
  vn_150 -->|"in 1"| op_58
  op_58 -->|out| vn_686
  op_59{"op 59 · load · 0x00000001415016bd · block 2"}
  vn_157 -->|"in 0"| op_59
  vn_153 -->|"in 1"| op_59
  op_59 -->|out| vn_156
  op_66{"op 66 · store · 0x00000001415016c1 · block 2"}
  vn_174 -->|"in 0"| op_66
  vn_687 -->|"in 1"| op_66
  vn_622 -->|"in 2"| op_66
  op_77{"op 77 · store · 0x00000001415016c5 · block 2"}
  vn_205 -->|"in 0"| op_77
  vn_383 -->|"in 1"| op_77
  vn_156 -->|"in 2"| op_77
  op_78{"op 78 · * · 0x00000001415016c8 · block 2"}
  vn_449 -->|"in 0"| op_78
  vn_210 -->|"in 1"| op_78
  op_78 -->|out| vn_208
  op_79{"op 79 · + · 0x00000001415016c8 · block 2"}
  vn_419 -->|"in 0"| op_79
  vn_208 -->|"in 1"| op_79
  op_79 -->|out| vn_688
  op_81{"op 81 · store · 0x00000001415016c8 · block 2"}
  vn_216 -->|"in 0"| op_81
  vn_211 -->|"in 1"| op_81
  vn_383 -->|"in 2"| op_81
  op_83{"op 83 · load · 0x00000001415016cc · block 3"}
  vn_223 -->|"in 0"| op_83
  vn_219 -->|"in 1"| op_83
  op_83 -->|out| vn_681
  op_93{"op 93 · store · 0x00000001415016d4 · block 3"}
  vn_248 -->|"in 0"| op_93
  vn_243 -->|"in 1"| op_93
  vn_439 -->|"in 2"| op_93
  op_95{"op 95 · load · 0x00000001415016d9 · block 3"}
  vn_255 -->|"in 0"| op_95
  vn_251 -->|"in 1"| op_95
  op_95 -->|out| vn_254
  op_104{"op 104 · store · 0x00000001415016e2 · block 3"}
  vn_278 -->|"in 0"| op_104
  vn_273 -->|"in 1"| op_104
  vn_433 -->|"in 2"| op_104
  op_108{"op 108 · load · 0x00000001415016e7 · block 3"}
  vn_291 -->|"in 0"| op_108
  vn_281 -->|"in 1"| op_108
  op_108 -->|out| vn_683
  op_109{"op 109 · + · 0x00000001415016e7 · block 3"}
  vn_290 -->|"in 0"| op_109
  vn_295 -->|"in 1"| op_109
  op_109 -->|out| vn_293
  op_110{"op 110 · store · 0x00000001415016e7 · block 3"}
  vn_296 -->|"in 0"| op_110
  vn_689 -->|"in 1"| op_110
  vn_293 -->|"in 2"| op_110
  op_138{"op 138 · return · 0x00000001415016f4 · block 3"}
  vn_379 -->|"in 0"| op_138
  op_140{"op 140 · MULTIEQUAL · 0x00000001415016cc · block 3"}
  vn_72 -->|"in 0 from block 1 / out 0 / in 0"| op_140
  vn_383 -->|"in 1 from block 2 / out 0 / in 1"| op_140
  op_140 -->|out| vn_384
  op_143{"op 143 · ZEXT · 0x00000001415016cc · block 3"}
  vn_222 -->|"in 0"| op_143
  op_143 -->|out| vn_392
  op_153{"op 153 · [] · 0x00000001415016b8 · block 2"}
  vn_380 -->|"in 0"| op_153
  vn_420 -->|"in 1"| op_153
  op_153 -->|out| vn_419
  op_157{"op 157 · [] · 0x00000001415016b8 · block 2"}
  vn_382 -->|"in 0"| op_157
  vn_432 -->|"in 1"| op_157
  op_157 -->|out| vn_431
  op_158{"op 158 · MULTIEQUAL · 0x00000001415016cc · block 3"}
  vn_382 -->|"in 0 from block 1 / out 0 / in 0"| op_158
  vn_431 -->|"in 1 from block 2 / out 0 / in 1"| op_158
  op_158 -->|out| vn_433
  op_159{"op 159 · [] · 0x00000001415016b8 · block 2"}
  vn_381 -->|"in 0"| op_159
  vn_438 -->|"in 1"| op_159
  op_159 -->|out| vn_437
  op_160{"op 160 · MULTIEQUAL · 0x00000001415016cc · block 3"}
  vn_381 -->|"in 0 from block 1 / out 0 / in 0"| op_160
  vn_437 -->|"in 1 from block 2 / out 0 / in 1"| op_160
  op_160 -->|out| vn_439
  op_163{"op 163 · &amp; · 0x0000000141501698 · block 0"}
  vn_381 -->|"in 0"| op_163
  vn_615 -->|"in 1"| op_163
  op_163 -->|out| vn_447
  op_164{"op 164 · [] · 0x00000001415016b8 · block 2"}
  vn_447 -->|"in 0"| op_164
  vn_450 -->|"in 1"| op_164
  op_164 -->|out| vn_449
  op_225{"op 225 · + · 0x00000001415016ad · block 1"}
  vn_72 -->|"in 0"| op_225
  vn_652 -->|"in 1"| op_225
  vn_653 -->|"in 2"| op_225
  op_225 -->|out| vn_105
  op_226{"op 226 · + · 0x00000001415016c1 · block 2"}
  vn_383 -->|"in 0"| op_226
  vn_655 -->|"in 1"| op_226
  vn_656 -->|"in 2"| op_226
  op_226 -->|out| vn_161
  op_227{"op 227 · + · 0x00000001415016cc · block 3"}
  vn_384 -->|"in 0"| op_227
  vn_658 -->|"in 1"| op_227
  vn_659 -->|"in 2"| op_227
  op_227 -->|out| vn_219
  op_229{"op 229 · + · 0x00000001415016d4 · block 3"}
  vn_392 -->|"in 0"| op_229
  vn_663 -->|"in 1"| op_229
  op_229 -->|out| vn_664
  op_230{"op 230 · + · 0x00000001415016d4 · block 3"}
  vn_384 -->|"in 0"| op_230
  vn_664 -->|"in 1"| op_230
  vn_665 -->|"in 2"| op_230
  op_230 -->|out| vn_243
  op_231{"op 231 · + · 0x00000001415016d9 · block 3"}
  vn_384 -->|"in 0"| op_231
  vn_667 -->|"in 1"| op_231
  vn_668 -->|"in 2"| op_231
  op_231 -->|out| vn_251
  op_233{"op 233 · + · 0x00000001415016e2 · block 3"}
  vn_254 -->|"in 0"| op_233
  vn_672 -->|"in 1"| op_233
  op_233 -->|out| vn_673
  op_234{"op 234 · + · 0x00000001415016e2 · block 3"}
  vn_384 -->|"in 0"| op_234
  vn_673 -->|"in 1"| op_234
  vn_674 -->|"in 2"| op_234
  op_234 -->|out| vn_273
  op_235{"op 235 · + · 0x00000001415016e7 · block 3"}
  vn_384 -->|"in 0"| op_235
  vn_676 -->|"in 1"| op_235
  vn_677 -->|"in 2"| op_235
  op_235 -->|out| vn_281
  op_236{"op 236 · SUB · 0x00000001415016ad · block 1"}
  vn_679 -->|"in 0"| op_236
  vn_680 -->|"in 1"| op_236
  op_236 -->|out| vn_108
  op_237{"op 237 · SUB · 0x00000001415016cc · block 3"}
  vn_681 -->|"in 0"| op_237
  vn_682 -->|"in 1"| op_237
  op_237 -->|out| vn_222
  op_238{"op 238 · SUB · 0x00000001415016e7 · block 3"}
  vn_683 -->|"in 0"| op_238
  vn_684 -->|"in 1"| op_238
  op_238 -->|out| vn_290
  op_239{"op 239 · (cast) · 0x00000001415016a1 · block 0"}
  vn_685 -->|"in 0"| op_239
  op_239 -->|out| vn_69
  op_240{"op 240 · (cast) · 0x00000001415016bd · block 2"}
  vn_686 -->|"in 0"| op_240
  op_240 -->|out| vn_153
  op_241{"op 241 · (cast) · 0x00000001415016c1 · block 2"}
  vn_161 -->|"in 0"| op_241
  op_241 -->|out| vn_687
  op_242{"op 242 · (cast) · 0x00000001415016c8 · block 2"}
  vn_688 -->|"in 0"| op_242
  op_242 -->|out| vn_211
  op_243{"op 243 · (cast) · 0x00000001415016e7 · block 3"}
  vn_281 -->|"in 0"| op_243
  op_243 -->|out| vn_689
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_66 varnode
  class vn_68 varnode
  class vn_69 varnode
  class vn_72 varnode
  class vn_73 varnode
  class vn_89 varnode
  class vn_91 varnode
  class vn_103 varnode
  class vn_105 varnode
  class vn_108 varnode
  class vn_109 varnode
  class vn_125 varnode
  class vn_141 varnode
  class vn_149 varnode
  class vn_150 varnode
  class vn_152 varnode
  class vn_153 varnode
  class vn_156 varnode
  class vn_157 varnode
  class vn_161 varnode
  class vn_174 varnode
  class vn_205 varnode
  class vn_208 varnode
  class vn_210 varnode
  class vn_211 varnode
  class vn_216 varnode
  class vn_219 varnode
  class vn_222 varnode
  class vn_223 varnode
  class vn_243 varnode
  class vn_248 varnode
  class vn_251 varnode
  class vn_254 varnode
  class vn_255 varnode
  class vn_273 varnode
  class vn_278 varnode
  class vn_281 varnode
  class vn_290 varnode
  class vn_291 varnode
  class vn_293 varnode
  class vn_295 varnode
  class vn_296 varnode
  class vn_379 varnode
  class vn_380 varnode
  class vn_381 varnode
  class vn_382 varnode
  class vn_383 varnode
  class vn_384 varnode
  class vn_392 varnode
  class vn_419 varnode
  class vn_420 varnode
  class vn_431 varnode
  class vn_432 varnode
  class vn_433 varnode
  class vn_437 varnode
  class vn_438 varnode
  class vn_439 varnode
  class vn_447 varnode
  class vn_449 varnode
  class vn_450 varnode
  class vn_615 varnode
  class vn_618 varnode
  class vn_622 varnode
  class vn_652 varnode
  class vn_653 varnode
  class vn_655 varnode
  class vn_656 varnode
  class vn_658 varnode
  class vn_659 varnode
  class vn_663 varnode
  class vn_664 varnode
  class vn_665 varnode
  class vn_667 varnode
  class vn_668 varnode
  class vn_672 varnode
  class vn_673 varnode
  class vn_674 varnode
  class vn_676 varnode
  class vn_677 varnode
  class vn_679 varnode
  class vn_680 varnode
  class vn_681 varnode
  class vn_682 varnode
  class vn_683 varnode
  class vn_684 varnode
  class vn_685 varnode
  class vn_686 varnode
  class vn_687 varnode
  class vn_688 varnode
  class vn_689 varnode
  class op_25 operation
  class op_26 operation
  class op_27 operation
  class op_34 operation
  class op_39 operation
  class op_41 operation
  class op_47 operation
  class op_53 operation
  class op_56 operation
  class op_57 operation
  class op_58 operation
  class op_59 operation
  class op_66 operation
  class op_77 operation
  class op_78 operation
  class op_79 operation
  class op_81 operation
  class op_83 operation
  class op_93 operation
  class op_95 operation
  class op_104 operation
  class op_108 operation
  class op_109 operation
  class op_110 operation
  class op_138 operation
  class op_140 operation
  class op_143 operation
  class op_153 operation
  class op_157 operation
  class op_158 operation
  class op_159 operation
  class op_160 operation
  class op_163 operation
  class op_164 operation
  class op_225 operation
  class op_226 operation
  class op_227 operation
  class op_229 operation
  class op_230 operation
  class op_231 operation
  class op_233 operation
  class op_234 operation
  class op_235 operation
  class op_236 operation
  class op_237 operation
  class op_238 operation
  class op_239 operation
  class op_240 operation
  class op_241 operation
  class op_242 operation
  class op_243 operation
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
    <funcname color="0x3">FUN_141501684</funcname>
    <syntax></syntax>
    <syntax open="125">(</syntax>
    <syntax></syntax>
    <vardecl symref="0x4000000000000000">
      <type color="0x2" id="0xec6f6e9936c5e749">longlong</type>
      <syntax> </syntax>
      <variable color="0x6">param_1</variable>
    </vardecl>
    <syntax></syntax>
    <syntax>,</syntax>
    <syntax></syntax>
    <vardecl symref="0x4000000000000001">
      <type color="0x2" id="0xec6f6e679d3b6b77">ulonglong</type>
      <syntax> </syntax>
      <variable color="0x6">param_2</variable>
    </vardecl>
    <syntax></syntax>
    <syntax>,</syntax>
    <syntax></syntax>
    <vardecl symref="0x4000000000000002">
      <type color="0x2" id="0xe465666a6c6d2ffd">undefined8</type>
      <syntax> </syntax>
      <variable color="0x6">param_3</variable>
    </vardecl>
    <syntax></syntax>
    <syntax close="125">)</syntax>
  </funcproto>
  <break indent="0"/>
  <syntax></syntax>
  <break indent="0"/>
  <syntax>{</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000004">
    <type color="0x2" id="0xeb85233ac29a7283">void *</type>
    <syntax> </syntax>
    <variable color="0x4">puVar1</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000005">
    <type color="0x2" id="0xc0008520c2902193">uint8</type>
    <syntax> </syntax>
    <variable color="0x4">uVar2</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000006">
    <type color="0x2" id="0xe465666a6c6d2ffd">undefined8</type>
    <syntax> </syntax>
    <variable color="0x4">uVar3</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <block blockref="0">
    <block blockref="0">
      <block blockref="0">
        <syntax></syntax>
        <break indent="2"/>
        <statement opref="0xa3">
          <variable color="0x4" varref="0x1bf" opref="0xa3">uVar2</variable>
          <syntax> </syntax>
          <op opref="0xa3">=</op>
          <syntax> </syntax>
          <variable color="0x6" varref="0x17d" opref="0xa3">param_2</variable>
          <syntax> </syntax>
          <op opref="0xa3">&amp;</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x267" opref="0xa3">0xff</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="2"/>
        <statement opref="0x1b">
          <variable color="0x4" varref="0x48" opref="0x1b">puVar1</variable>
          <syntax> </syntax>
          <op opref="0x1b">=</op>
          <syntax> </syntax>
          <op opref="0x1b">*</op>
          <syntax></syntax>
          <syntax open="149">(</syntax>
          <syntax></syntax>
          <type color="0x2" id="0xeb85233ac29a7283">void *</type>
          <syntax> </syntax>
          <op>*</op>
          <syntax></syntax>
          <syntax></syntax>
          <syntax></syntax>
          <syntax close="149">)</syntax>
          <syntax></syntax>
          <syntax open="152">(</syntax>
          <syntax></syntax>
          <variable color="0x6" varref="0x17c" opref="0x1a">param_1</variable>
          <syntax> </syntax>
          <op opref="0x1a">+</op>
          <syntax> </syntax>
          <variable color="0x4" varref="0x1bf" opref="0x19">uVar2</variable>
          <syntax> </syntax>
          <op opref="0x19">*</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x44" opref="0x19">8</variable>
          <syntax></syntax>
          <syntax close="152">)</syntax>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
      </block>
      <break indent="2"/>
      <op color="0x0" opref="0x35">if</op>
      <syntax> </syntax>
      <syntax open="154">(</syntax>
      <syntax></syntax>
      <syntax open="155">(</syntax>
      <syntax></syntax>
      <variable color="0x4" varref="0x48" opref="0x22">puVar1</variable>
      <syntax> </syntax>
      <op opref="0x22">==</op>
      <syntax> </syntax>
      <syntax open="158">(</syntax>
      <syntax></syntax>
      <type color="0x2" id="0xeb85233ac29a7283">void *</type>
      <syntax></syntax>
      <syntax></syntax>
      <syntax></syntax>
      <syntax close="158">)</syntax>
      <syntax></syntax>
      <variable color="0x5" varref="0x5b" opref="0x22">0x0</variable>
      <syntax></syntax>
      <syntax close="155">)</syntax>
      <syntax> </syntax>
      <op>||</op>
      <syntax> </syntax>
      <syntax open="160">(</syntax>
      <syntax></syntax>
      <statement opref="0x35">
        <syntax open="165">(</syntax>
        <syntax></syntax>
        <type color="0x2" id="0xc000fe2ec290219f">int4</type>
        <syntax></syntax>
        <syntax></syntax>
        <syntax></syntax>
        <syntax close="165">)</syntax>
        <syntax></syntax>
        <variable color="0x4" varref="0x48" opref="0xe1">puVar1</variable>
        <syntax></syntax>
        <syntax open="168">[</syntax>
        <syntax></syntax>
        <variable color="0x5" varref="0x28c" opref="0xe1">8</variable>
        <syntax></syntax>
        <syntax close="168">]</syntax>
        <syntax> </syntax>
        <op opref="0x2f">==</op>
        <syntax> </syntax>
        <variable color="0x5" varref="0x26a" opref="0x2f">7</variable>
      </statement>
      <syntax></syntax>
      <syntax close="160">)</syntax>
      <syntax></syntax>
      <syntax close="154">)</syntax>
      <syntax> </syntax>
      <syntax>{</syntax>
      <block blockref="2">
        <break indent="4"/>
        <statement opref="0x38">
          <variable color="0x4" varref="0x17f" opref="0x38">puVar1</variable>
          <syntax> </syntax>
          <op opref="0x38">=</op>
          <syntax> </syntax>
          <funcname color="0x3" opref="0x38">FUN_140001044</funcname>
          <syntax></syntax>
          <syntax open="174">(</syntax>
          <syntax></syntax>
          <syntax close="174">)</syntax>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0x3b">
          <variable color="0x4" varref="0x9c" opref="0x3b">uVar3</variable>
          <syntax> </syntax>
          <op opref="0x3b">=</op>
          <syntax> </syntax>
          <op opref="0x3b">*</op>
          <syntax></syntax>
          <syntax open="179">(</syntax>
          <syntax></syntax>
          <type color="0x2" id="0xe465666a6c6d2ffd">undefined8</type>
          <syntax> </syntax>
          <op>*</op>
          <syntax></syntax>
          <syntax></syntax>
          <syntax></syntax>
          <syntax close="179">)</syntax>
          <syntax></syntax>
          <syntax open="182">(</syntax>
          <syntax></syntax>
          <variable color="0x6" varref="0x1a3" opref="0x3a">param_1</variable>
          <syntax> </syntax>
          <op opref="0x3a">+</op>
          <syntax> </syntax>
          <variable color="0x4" varref="0x1c1" opref="0x39">uVar2</variable>
          <syntax> </syntax>
          <op opref="0x39">*</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x98" opref="0x39">8</variable>
          <syntax></syntax>
          <syntax close="182">)</syntax>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0x42">
          <op opref="0x42">*</op>
          <syntax></syntax>
          <syntax open="188">(</syntax>
          <syntax></syntax>
          <type color="0x2" id="0xf56e6b6d6e221707">undefined4</type>
          <syntax> </syntax>
          <op>*</op>
          <syntax></syntax>
          <syntax></syntax>
          <syntax></syntax>
          <syntax close="188">)</syntax>
          <syntax></syntax>
          <syntax open="191">(</syntax>
          <syntax></syntax>
          <variable color="0x4" varref="0x17f" opref="0xe2">puVar1</variable>
          <syntax> </syntax>
          <op opref="0xe2">+</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x28f" opref="0xe2">8</variable>
          <syntax></syntax>
          <syntax close="191">)</syntax>
          <syntax> </syntax>
          <op opref="0x42">=</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x26e" opref="0x42">0</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0x4d">
          <op opref="0x4d">*</op>
          <syntax></syntax>
          <variable color="0x4" varref="0x17f" opref="0x4d">puVar1</variable>
          <syntax> </syntax>
          <op opref="0x4d">=</op>
          <syntax> </syntax>
          <variable color="0x4" varref="0x9c" opref="0x4d">uVar3</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0x51">
          <op opref="0x51">*</op>
          <syntax></syntax>
          <syntax open="199">(</syntax>
          <syntax></syntax>
          <type color="0x2" id="0xeb85233ac29a7283">void *</type>
          <syntax> </syntax>
          <op>*</op>
          <syntax></syntax>
          <syntax></syntax>
          <syntax></syntax>
          <syntax close="199">)</syntax>
          <syntax></syntax>
          <syntax open="202">(</syntax>
          <syntax></syntax>
          <variable color="0x6" varref="0x1a3" opref="0x4f">param_1</variable>
          <syntax> </syntax>
          <op opref="0x4f">+</op>
          <syntax> </syntax>
          <variable color="0x4" varref="0x1c1" opref="0x4e">uVar2</variable>
          <syntax> </syntax>
          <op opref="0x4e">*</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0xd2" opref="0x4e">8</variable>
          <syntax></syntax>
          <syntax close="202">)</syntax>
          <syntax> </syntax>
          <op opref="0x51">=</op>
          <syntax> </syntax>
          <variable color="0x4" varref="0x17f" opref="0x51">puVar1</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
      </block>
      <break indent="2"/>
      <syntax>}</syntax>
    </block>
    <block blockref="3">
      <break indent="2"/>
      <statement opref="0x5d">
        <variable color="0x4" varref="0x180" opref="0xe6">puVar1</variable>
        <syntax></syntax>
        <syntax open="208">[</syntax>
        <syntax></syntax>
        <syntax open="211">(</syntax>
        <syntax></syntax>
        <type color="0x2" id="0xc0008520c2902193">uint8</type>
        <syntax></syntax>
        <syntax></syntax>
        <syntax></syntax>
        <syntax close="211">)</syntax>
        <syntax></syntax>
        <syntax open="214">(</syntax>
        <syntax></syntax>
        <type color="0x2" id="0xc0008520c290219f">uint4</type>
        <syntax></syntax>
        <syntax></syntax>
        <syntax></syntax>
        <syntax close="214">)</syntax>
        <syntax></syntax>
        <variable color="0x4" varref="0x180" opref="0xe3">puVar1</variable>
        <syntax></syntax>
        <syntax open="217">[</syntax>
        <syntax></syntax>
        <variable color="0x5" varref="0x292" opref="0xe3">8</variable>
        <syntax></syntax>
        <syntax close="217">]</syntax>
        <syntax> </syntax>
        <op opref="0xe5">+</op>
        <syntax> </syntax>
        <variable color="0x5" varref="0x297" opref="0xe5">9</variable>
        <syntax></syntax>
        <syntax close="208">]</syntax>
        <syntax> </syntax>
        <op opref="0x5d">=</op>
        <syntax> </syntax>
        <variable color="0x6" varref="0x1b7" opref="0x5d">param_2</variable>
      </statement>
      <syntax></syntax>
      <syntax>;</syntax>
      <break indent="2"/>
      <statement opref="0x68">
        <variable color="0x4" varref="0x180" opref="0xea">puVar1</variable>
        <syntax></syntax>
        <syntax open="221">[</syntax>
        <syntax></syntax>
        <variable color="0x4" varref="0x180" opref="0xe7">puVar1</variable>
        <syntax></syntax>
        <syntax open="224">[</syntax>
        <syntax></syntax>
        <variable color="0x5" varref="0x29b" opref="0xe7">8</variable>
        <syntax></syntax>
        <syntax close="224">]</syntax>
        <syntax> </syntax>
        <op opref="0xe9">+</op>
        <syntax> </syntax>
        <variable color="0x5" varref="0x2a0" opref="0xe9">1</variable>
        <syntax></syntax>
        <syntax close="221">]</syntax>
        <syntax> </syntax>
        <op opref="0x68">=</op>
        <syntax> </syntax>
        <variable color="0x6" varref="0x1b1" opref="0x68">param_3</variable>
      </statement>
      <syntax></syntax>
      <syntax>;</syntax>
      <break indent="2"/>
      <statement opref="0x6e">
        <op opref="0x6e">*</op>
        <syntax></syntax>
        <syntax open="229">(</syntax>
        <syntax></syntax>
        <type color="0x2" id="0xc000fe2ec290219f">int4</type>
        <syntax> </syntax>
        <op>*</op>
        <syntax></syntax>
        <syntax></syntax>
        <syntax></syntax>
        <syntax close="229">)</syntax>
        <syntax></syntax>
        <syntax open="232">(</syntax>
        <syntax></syntax>
        <variable color="0x4" varref="0x180" opref="0xeb">puVar1</variable>
        <syntax> </syntax>
        <op opref="0xeb">+</op>
        <syntax> </syntax>
        <variable color="0x5" varref="0x2a4" opref="0xeb">8</variable>
        <syntax></syntax>
        <syntax close="232">)</syntax>
        <syntax> </syntax>
        <op opref="0x6e">=</op>
        <syntax> </syntax>
        <syntax open="235">(</syntax>
        <syntax></syntax>
        <type color="0x2" id="0xc000fe2ec290219f">int4</type>
        <syntax></syntax>
        <syntax></syntax>
        <syntax></syntax>
        <syntax close="235">)</syntax>
        <syntax></syntax>
        <variable color="0x4" varref="0x180" opref="0xeb">puVar1</variable>
        <syntax></syntax>
        <syntax open="238">[</syntax>
        <syntax></syntax>
        <variable color="0x5" varref="0x2a4" opref="0xeb">8</variable>
        <syntax></syntax>
        <syntax close="238">]</syntax>
        <syntax> </syntax>
        <op opref="0x6d">+</op>
        <syntax> </syntax>
        <variable color="0x5" varref="0x127" opref="0x6d">1</variable>
      </statement>
      <syntax></syntax>
      <syntax>;</syntax>
      <break indent="2"/>
      <statement opref="0x8a">
        <op color="0x0" opref="0x8a">return</op>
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
