# Example11GlobalSlotRegistrationEndToEnd

## Overview

> Example 11: the global slot-search and registration helper.

| Fact | Value |
| --- | --- |
| Entry | `0x0000000141500c44` |
| Function interval (end exclusive) | `[0x0000000141500c44, 0x0000000141500cad)` |
| Input size | 105 bytes |
| Decoded instructions / Low P-Code operations | 30 / 152 |
| Native SSA operations / varnodes | 60 / 94 |
| Decoder | addrsize=2, opsize=1, rexprefix=0, longMode=1 |

## Exact function bytes

<details>
<summary>Show exact input bytes</summary>

```text
83 79 58 00 4c 8b c9 75 34 0f b7 05 04 b6 6e 01
45 33 c0 33 c9 44 8b d0 85 c0 7e 21 48 8b 05 e9
b5 6e 01 48 83 38 00 75 05 39 50 08 74 12 48 ff
c1 41 ff c0 48 83 c0 18 49 3b ca 7c e6 32 c0 c3
41 89 51 58 48 8b 0d c1 b5 6e 01 4f 8d 04 40 4a
8b 54 c1 10 b0 01 49 89 91 b0 00 00 00 48 8b 0d
a8 b5 6e 01 4e 89 0c c1 c3
```

</details>

## Decompiler input

<details>
<summary>Show symbols, signature, variables, types, and decoder context</summary>

- **Input mode:** bounded x86-64 function bytes decoded with `x86-64.sla`
- **Entry:** `0x0000000141500c44`
- **Function end (exclusive):** `0x0000000141500cad`
- **Context:** addrsize=2, opsize=1, rexprefix=0, longMode=1

### Input symbols

| Address | Name | Namespace | Kind | Type / size | Attributes |
| --- | --- | --- | --- | --- | --- |
| `0x0000000141500c44` | FUN_141500c44 | _global_ | function | _unspecified_ | _none_ |

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | ulonglong |
| Calling convention | default |
| Full prototype | ulonglong default (longlong param_1 @ register:0x0000000000000008:8, int param_2 @ register:0x0000000000000010:4) → register:0x0000000000000000:8 |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| param_1 | longlong | `register:0x0000000000000008:8` |
| param_2 | int | `register:0x0000000000000010:4` |

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| _none_ |  |  |  |  |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| int | 4 bytes | signed integer | true | _no additional definition_ |
| longlong | 8 bytes | signed integer | true | _no additional definition_ |
| ulonglong | 8 bytes | unsigned integer | true | _no additional definition_ |

</details>

## Low P-Code + ASM

Each instruction expands to its decoded ASM and corresponding readable Low P-Code.

<details>
<summary>Show 30 instructions and 152 Low P-Code operations</summary>

<details>
<summary><code>0x0000000141500c44</code> &nbsp; <code>CMP dword ptr [RCX + 0x58],0x0</code> &nbsp; &middot; &nbsp; 12 Low P-Code ops</summary>

```text
unique_1:8 = INT_ADD(RCX, 0x58:8)
unique_2:4 = LOAD<ram>(unique_1:8)
unique_3:4 = COPY(unique_2:4)
CF = INT_LESS(unique_3:4, 0x0:4)
OF = INT_SBORROW(unique_3:4, 0x0:4)
unique_4:4 = INT_SUB(unique_3:4, 0x0:4)
SF = INT_SLESS(unique_4:4, 0x0:4)
ZF = INT_EQUAL(unique_4:4, 0x0:4)
unique_5:4 = INT_AND(unique_4:4, 0xff:4)
unique_6:1 = POPCOUNT(unique_5:4)
unique_7:1 = INT_AND(unique_6:1, 0x1:1)
PF = INT_EQUAL(unique_7:1, 0x0:1)
```

</details>

<details>
<summary><code>0x0000000141500c48</code> &nbsp; <code>MOV R9,RCX</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
R9 = COPY(RCX)
```

</details>

<details>
<summary><code>0x0000000141500c4b</code> &nbsp; <code>JNZ 0x141500c81</code> &nbsp; &middot; &nbsp; 2 Low P-Code ops</summary>

```text
unique_8:1 = BOOL_NEGATE(ZF)
CBRANCH(loc_0x141500c81, unique_8:1)
```

</details>

<details>
<summary><code>0x0000000141500c4d</code> &nbsp; <code>MOVZX EAX,word ptr [0x142bec258]</code> &nbsp; &middot; &nbsp; 2 Low P-Code ops</summary>

```text
EAX = INT_ZEXT(ram_0x142bec258:2)
RAX = INT_ZEXT(EAX)
```

</details>

<details>
<summary><code>0x0000000141500c54</code> &nbsp; <code>XOR R8D,R8D</code> &nbsp; &middot; &nbsp; 10 Low P-Code ops</summary>

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R8D = INT_XOR(R8D, R8D)
R8 = INT_ZEXT(R8D)
SF = INT_SLESS(R8D, 0x0:4)
ZF = INT_EQUAL(R8D, 0x0:4)
unique_5:4 = INT_AND(R8D, 0xff:4)
unique_6:1 = POPCOUNT(unique_5:4)
unique_7:1 = INT_AND(unique_6:1, 0x1:1)
PF = INT_EQUAL(unique_7:1, 0x0:1)
```

</details>

<details>
<summary><code>0x0000000141500c57</code> &nbsp; <code>XOR ECX,ECX</code> &nbsp; &middot; &nbsp; 10 Low P-Code ops</summary>

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
ECX = INT_XOR(ECX, ECX)
RCX = INT_ZEXT(ECX)
SF = INT_SLESS(ECX, 0x0:4)
ZF = INT_EQUAL(ECX, 0x0:4)
unique_5:4 = INT_AND(ECX, 0xff:4)
unique_6:1 = POPCOUNT(unique_5:4)
unique_7:1 = INT_AND(unique_6:1, 0x1:1)
PF = INT_EQUAL(unique_7:1, 0x0:1)
```

</details>

<details>
<summary><code>0x0000000141500c59</code> &nbsp; <code>MOV R10D,EAX</code> &nbsp; &middot; &nbsp; 2 Low P-Code ops</summary>

```text
R10D = COPY(EAX)
R10 = INT_ZEXT(R10D)
```

</details>

<details>
<summary><code>0x0000000141500c5c</code> &nbsp; <code>TEST EAX,EAX</code> &nbsp; &middot; &nbsp; 9 Low P-Code ops</summary>

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_9:4 = INT_AND(EAX, EAX)
SF = INT_SLESS(unique_9:4, 0x0:4)
ZF = INT_EQUAL(unique_9:4, 0x0:4)
unique_5:4 = INT_AND(unique_9:4, 0xff:4)
unique_6:1 = POPCOUNT(unique_5:4)
unique_7:1 = INT_AND(unique_6:1, 0x1:1)
PF = INT_EQUAL(unique_7:1, 0x0:1)
```

</details>

<details>
<summary><code>0x0000000141500c5e</code> &nbsp; <code>JLE 0x141500c81</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_10:1 = INT_NOTEQUAL(OF, SF)
unique_11:1 = BOOL_OR(ZF, unique_10:1)
CBRANCH(loc_0x141500c81, unique_11:1)
```

</details>

<details>
<summary><code>0x0000000141500c60</code> &nbsp; <code>MOV RAX,qword ptr [0x142bec250]</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
RAX = COPY(ram_0x142bec250:8)
```

</details>

<details>
<summary><code>0x0000000141500c67</code> &nbsp; <code>CMP qword ptr [RAX],0x0</code> &nbsp; &middot; &nbsp; 11 Low P-Code ops</summary>

```text
unique_12:8 = LOAD<ram>(RAX)
unique_13:8 = COPY(unique_12:8)
CF = INT_LESS(unique_13:8, 0x0:8)
OF = INT_SBORROW(unique_13:8, 0x0:8)
unique_14:8 = INT_SUB(unique_13:8, 0x0:8)
SF = INT_SLESS(unique_14:8, 0x0:8)
ZF = INT_EQUAL(unique_14:8, 0x0:8)
unique_5:8 = INT_AND(unique_14:8, 0xff:8)
unique_6:1 = POPCOUNT(unique_5:8)
unique_7:1 = INT_AND(unique_6:1, 0x1:1)
PF = INT_EQUAL(unique_7:1, 0x0:1)
```

</details>

<details>
<summary><code>0x0000000141500c6b</code> &nbsp; <code>JNZ 0x141500c72</code> &nbsp; &middot; &nbsp; 2 Low P-Code ops</summary>

```text
unique_8:1 = BOOL_NEGATE(ZF)
CBRANCH(loc_0x141500c72, unique_8:1)
```

</details>

<details>
<summary><code>0x0000000141500c6d</code> &nbsp; <code>CMP dword ptr [RAX + 0x8],EDX</code> &nbsp; &middot; &nbsp; 12 Low P-Code ops</summary>

```text
unique_1:8 = INT_ADD(RAX, 0x8:8)
unique_2:4 = LOAD<ram>(unique_1:8)
unique_15:4 = COPY(unique_2:4)
CF = INT_LESS(unique_15:4, EDX)
OF = INT_SBORROW(unique_15:4, EDX)
unique_16:4 = INT_SUB(unique_15:4, EDX)
SF = INT_SLESS(unique_16:4, 0x0:4)
ZF = INT_EQUAL(unique_16:4, 0x0:4)
unique_5:4 = INT_AND(unique_16:4, 0xff:4)
unique_6:1 = POPCOUNT(unique_5:4)
unique_7:1 = INT_AND(unique_6:1, 0x1:1)
PF = INT_EQUAL(unique_7:1, 0x0:1)
```

</details>

<details>
<summary><code>0x0000000141500c70</code> &nbsp; <code>JZ 0x141500c84</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
CBRANCH(loc_0x141500c84, ZF)
```

</details>

<details>
<summary><code>0x0000000141500c72</code> &nbsp; <code>INC RCX</code> &nbsp; &middot; &nbsp; 8 Low P-Code ops</summary>

```text
OF = INT_SCARRY(RCX, 0x1:8)
RCX = INT_ADD(RCX, 0x1:8)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_5:8 = INT_AND(RCX, 0xff:8)
unique_6:1 = POPCOUNT(unique_5:8)
unique_7:1 = INT_AND(unique_6:1, 0x1:1)
PF = INT_EQUAL(unique_7:1, 0x0:1)
```

</details>

<details>
<summary><code>0x0000000141500c75</code> &nbsp; <code>INC R8D</code> &nbsp; &middot; &nbsp; 9 Low P-Code ops</summary>

```text
OF = INT_SCARRY(R8D, 0x1:4)
R8D = INT_ADD(R8D, 0x1:4)
R8 = INT_ZEXT(R8D)
SF = INT_SLESS(R8D, 0x0:4)
ZF = INT_EQUAL(R8D, 0x0:4)
unique_5:4 = INT_AND(R8D, 0xff:4)
unique_6:1 = POPCOUNT(unique_5:4)
unique_7:1 = INT_AND(unique_6:1, 0x1:1)
PF = INT_EQUAL(unique_7:1, 0x0:1)
```

</details>

<details>
<summary><code>0x0000000141500c78</code> &nbsp; <code>ADD RAX,0x18</code> &nbsp; &middot; &nbsp; 9 Low P-Code ops</summary>

```text
CF = INT_CARRY(RAX, 0x18:8)
OF = INT_SCARRY(RAX, 0x18:8)
RAX = INT_ADD(RAX, 0x18:8)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_5:8 = INT_AND(RAX, 0xff:8)
unique_6:1 = POPCOUNT(unique_5:8)
unique_7:1 = INT_AND(unique_6:1, 0x1:1)
PF = INT_EQUAL(unique_7:1, 0x0:1)
```

</details>

<details>
<summary><code>0x0000000141500c7c</code> &nbsp; <code>CMP RCX,R10</code> &nbsp; &middot; &nbsp; 10 Low P-Code ops</summary>

```text
unique_17:8 = COPY(R10)
CF = INT_LESS(RCX, unique_17:8)
OF = INT_SBORROW(RCX, unique_17:8)
unique_18:8 = INT_SUB(RCX, unique_17:8)
SF = INT_SLESS(unique_18:8, 0x0:8)
ZF = INT_EQUAL(unique_18:8, 0x0:8)
unique_5:8 = INT_AND(unique_18:8, 0xff:8)
unique_6:1 = POPCOUNT(unique_5:8)
unique_7:1 = INT_AND(unique_6:1, 0x1:1)
PF = INT_EQUAL(unique_7:1, 0x0:1)
```

</details>

<details>
<summary><code>0x0000000141500c7f</code> &nbsp; <code>JL 0x141500c67</code> &nbsp; &middot; &nbsp; 2 Low P-Code ops</summary>

```text
unique_19:1 = INT_NOTEQUAL(OF, SF)
CBRANCH(loc_0x141500c67, unique_19:1)
```

</details>

<details>
<summary><code>0x0000000141500c81</code> &nbsp; <code>XOR AL,AL</code> &nbsp; &middot; &nbsp; 9 Low P-Code ops</summary>

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
AL = INT_XOR(AL, AL)
SF = INT_SLESS(AL, 0x0:1)
ZF = INT_EQUAL(AL, 0x0:1)
unique_5:1 = INT_AND(AL, 0xff:1)
unique_6:1 = POPCOUNT(unique_5:1)
unique_7:1 = INT_AND(unique_6:1, 0x1:1)
PF = INT_EQUAL(unique_7:1, 0x0:1)
```

</details>

<details>
<summary><code>0x0000000141500c83</code> &nbsp; <code>RET</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
register_0x288:8 = LOAD<ram>(RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(register_0x288:8)
```

</details>

<details>
<summary><code>0x0000000141500c84</code> &nbsp; <code>MOV dword ptr [R9 + 0x58],EDX</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_1:8 = INT_ADD(R9, 0x58:8)
unique_20:4 = COPY(EDX)
STORE<ram>(unique_1:8, unique_20:4)
```

</details>

<details>
<summary><code>0x0000000141500c88</code> &nbsp; <code>MOV RCX,qword ptr [0x142bec250]</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
RCX = COPY(ram_0x142bec250:8)
```

</details>

<details>
<summary><code>0x0000000141500c8f</code> &nbsp; <code>LEA R8,[R8 + R8*0x2]</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_21:8 = INT_MULT(R8, 0x2:8)
unique_22:8 = INT_ADD(R8, unique_21:8)
R8 = COPY(unique_22:8)
```

</details>

<details>
<summary><code>0x0000000141500c93</code> &nbsp; <code>MOV RDX,qword ptr [RCX + R8*0x8 + 0x10]</code> &nbsp; &middot; &nbsp; 5 Low P-Code ops</summary>

```text
unique_23:8 = INT_ADD(0x10:8, RCX)
unique_24:8 = INT_MULT(R8, 0x8:8)
unique_25:8 = INT_ADD(unique_23:8, unique_24:8)
unique_12:8 = LOAD<ram>(unique_25:8)
RDX = COPY(unique_12:8)
```

</details>

<details>
<summary><code>0x0000000141500c98</code> &nbsp; <code>MOV AL,0x1</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
AL = COPY(0x1:1)
```

</details>

<details>
<summary><code>0x0000000141500c9a</code> &nbsp; <code>MOV qword ptr [R9 + 0xb0],RDX</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_26:8 = INT_ADD(R9, 0xb0:8)
unique_27:8 = COPY(RDX)
STORE<ram>(unique_26:8, unique_27:8)
```

</details>

<details>
<summary><code>0x0000000141500ca1</code> &nbsp; <code>MOV RCX,qword ptr [0x142bec250]</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
RCX = COPY(ram_0x142bec250:8)
```

</details>

<details>
<summary><code>0x0000000141500ca8</code> &nbsp; <code>MOV qword ptr [RCX + R8*0x8],R9</code> &nbsp; &middot; &nbsp; 4 Low P-Code ops</summary>

```text
unique_21:8 = INT_MULT(R8, 0x8:8)
unique_22:8 = INT_ADD(RCX, unique_21:8)
unique_27:8 = COPY(R9)
STORE<ram>(unique_22:8, unique_27:8)
```

</details>

<details>
<summary><code>0x0000000141500cac</code> &nbsp; <code>RET</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
register_0x288:8 = LOAD<ram>(RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(register_0x288:8)
```

</details>

</details>

## Decompiled C

```c

ulonglong __cdecl FUN_141500c44(longlong param_1,int param_2)

{
  int8 *in_RAX;
  int8 iVar1;
  uint8 uVar2;

  if (*(int4 *)(param_1 + 0x58) == 0) {
    in_RAX = (int8 *)(uint8)DAT_142bec258;
    uVar2 = 0;
    iVar1 = 0;
    if ((uint4)DAT_142bec258 != 0) {
      in_RAX = DAT_142bec250;
      do {
        if ((*in_RAX == 0) && ((int4)in_RAX[1] == param_2)) {
          *(int *)(param_1 + 0x58) = param_2;
          *(int8 *)(param_1 + 0xb0) = DAT_142bec250[uVar2 * 3 + 2];
          DAT_142bec250[uVar2 * 3] = param_1;
          return CONCAT71((unkint7)((uint8)in_RAX >> 8),1);
        }
        iVar1 = iVar1 + 1;
        uVar2 = (uint8)((int4)uVar2 + 1);
        in_RAX = in_RAX + 3;
      } while (iVar1 < (int8)(uint8)(uint4)DAT_142bec258);
    }
  }
  return (uint8)in_RAX & 0xffffffffffffff00;
}
```

## High P-Code SSA graph

Operation nodes include sequence, opcode, source address, and block; varnode nodes include storage, width, and high-variable name. Edges show input slots and phi predecessor routing.

<details>
<summary>Show Mermaid SSA graph</summary>

```mermaid
flowchart LR
  vn_0["v0 · unique_1 · 8 bytes"]
  vn_2["v2 · 0x58 · 8 bytes"]
  vn_3["v3 · unique_2 · 4 bytes"]
  vn_4["v4 · const:native_object_1 · 8 bytes"]
  vn_20["v20 · ZF · 1 bytes"]
  vn_38["v38 · 0x141500c81 · 1 bytes"]
  vn_97["v97 · EAX · 4 bytes"]
  vn_110["v110 · ZF · 1 bytes"]
  vn_112["v112 · 0x0 · 4 bytes"]
  vn_130["v130 · 0x141500c81 · 1 bytes"]
  vn_134["v134 · unique_3 · 8 bytes"]
  vn_135["v135 · const:native_object_1 · 8 bytes"]
  vn_151["v151 · ZF · 1 bytes"]
  vn_167["v167 · 0x141500c72 · 1 bytes"]
  vn_169["v169 · unique_1 · 8 bytes"]
  vn_172["v172 · unique_2 · 4 bytes"]
  vn_173["v173 · const:native_object_1 · 8 bytes"]
  vn_189["v189 · ZF · 1 bytes"]
  vn_203["v203 · 0x141500c84 · 1 bytes"]
  vn_208["v208 · RCX · 8 bytes · iVar1"]
  vn_210["v210 · 0x1 · 8 bytes"]
  vn_231["v231 · R8D · 4 bytes"]
  vn_232["v232 · R8D · 4 bytes"]
  vn_233["v233 · 0x1 · 4 bytes"]
  vn_259["v259 · RAX · 8 bytes · in_RAX"]
  vn_307["v307 · unique_4 · 1 bytes"]
  vn_310["v310 · 0x141500c67 · 1 bytes"]
  vn_343["v343 · unique_1 · 8 bytes"]
  vn_345["v345 · 0x58 · 8 bytes"]
  vn_348["v348 · const:native_object_1 · 8 bytes"]
  vn_367["v367 · unique_5 · 8 bytes"]
  vn_370["v370 · unique_3 · 8 bytes"]
  vn_371["v371 · const:native_object_1 · 8 bytes"]
  vn_377["v377 · unique_6 · 8 bytes"]
  vn_379["v379 · 0xb0 · 8 bytes"]
  vn_382["v382 · const:native_object_1 · 8 bytes"]
  vn_390["v390 · unique_7 · 8 bytes"]
  vn_395["v395 · const:native_object_1 · 8 bytes"]
  vn_405["v405 · 0x0 · 8 bytes"]
  vn_406["v406 · 0x0 · 8 bytes"]
  vn_409["v409 · RCX · 8 bytes · param_1"]
  vn_410["v410 · EDX · 4 bytes · param_2"]
  vn_411["v411 · 0x142bec250 · 8 bytes · DAT_142bec250"]
  vn_413["v413 · 0x142bec250 · 8 bytes · DAT_142bec250"]
  vn_415["v415 · 0x142bec258 · 2 bytes · DAT_142bec258"]
  vn_417["v417 · 0x142bec258 · 2 bytes · DAT_142bec258"]
  vn_440["v440 · RAX · 8 bytes"]
  vn_441["v441 · register:0x1 · 7 bytes"]
  vn_444["v444 · RAX · 8 bytes"]
  vn_448["v448 · RAX · 8 bytes · in_RAX"]
  vn_449["v449 · RAX · 8 bytes · in_RAX"]
  vn_453["v453 · RAX · 8 bytes · in_RAX"]
  vn_471["v471 · RCX · 8 bytes · iVar1"]
  vn_476["v476 · RCX · 8 bytes · iVar1"]
  vn_504["v504 · 0x0 · 8 bytes"]
  vn_516["v516 · R8 · 8 bytes · uVar2"]
  vn_520["v520 · R8 · 8 bytes · uVar2"]
  vn_525["v525 · R8 · 8 bytes · uVar2"]
  vn_533["v533 · R10 · 8 bytes"]
  vn_776["v776 · RAX · 8 bytes · in_RAX"]
  vn_777["v777 · 0x142bec258 · 2 bytes · DAT_142bec258"]
  vn_778["v778 · 0x142bec250 · 8 bytes · DAT_142bec250"]
  vn_787["v787 · 0x0 · 4 bytes"]
  vn_794["v794 · 0x0 · 8 bytes"]
  vn_799["v799 · 0x0 · 8 bytes"]
  vn_809["v809 · 0x0 · 8 bytes"]
  vn_828["v828 · 0x1 · 1 bytes"]
  vn_830["v830 · 0xffffffffffffff00 · 8 bytes"]
  vn_831["v831 · 0x1 · 8 bytes"]
  vn_832["v832 · 0x8 · 8 bytes"]
  vn_834["v834 · 0x3 · 8 bytes"]
  vn_835["v835 · 0x8 · 8 bytes"]
  vn_839["v839 · 0x2 · 8 bytes"]
  vn_840["v840 · 0x3 · 8 bytes"]
  vn_841["v841 · unique_8 · 8 bytes"]
  vn_842["v842 · unique_9 · 8 bytes"]
  vn_843["v843 · 0x8 · 8 bytes"]
  vn_845["v845 · 0x3 · 8 bytes"]
  vn_846["v846 · unique_10 · 8 bytes"]
  vn_847["v847 · 0x8 · 8 bytes"]
  vn_849["v849 · unique_11 · 8 bytes"]
  vn_850["v850 · 0x0 · 4 bytes"]
  vn_851["v851 · unique_12 · 8 bytes"]
  vn_852["v852 · 0x8 · 4 bytes"]
  vn_853["v853 · 0x0 · 4 bytes"]
  vn_854["v854 · unique_13 · 8 bytes · in_RAX"]
  vn_855["v855 · unique_14 · 8 bytes · in_RAX"]
  vn_856["v856 · unique_15 · 8 bytes"]
  vn_857["v857 · unique_16 · 8 bytes"]
  vn_858["v858 · unique_17 · 8 bytes"]
  vn_859["v859 · unique_18 · 8 bytes"]
  vn_860["v860 · unique_19 · 8 bytes"]
  vn_861["v861 · unique_20 · 8 bytes"]
  vn_862["v862 · unique_21 · 8 bytes"]
  op_0{"op 0 · + · 0x0000000141500c44 · block 0"}
  vn_409 -->|"in 0"| op_0
  vn_2 -->|"in 1"| op_0
  op_0 -->|out| vn_856
  op_1{"op 1 · load · 0x0000000141500c44 · block 0"}
  vn_4 -->|"in 0"| op_1
  vn_0 -->|"in 1"| op_1
  op_1 -->|out| vn_3
  op_7{"op 7 · == · 0x0000000141500c44 · block 0"}
  vn_3 -->|"in 0"| op_7
  vn_787 -->|"in 1"| op_7
  op_7 -->|out| vn_20
  op_14{"op 14 · goto · 0x0000000141500c4b · block 0"}
  vn_38 -->|"in 0"| op_14
  vn_20 -->|"in 1"| op_14
  op_43{"op 43 · != · 0x0000000141500c5c · block 1"}
  vn_97 -->|"in 0"| op_43
  vn_112 -->|"in 1"| op_43
  op_43 -->|out| vn_110
  op_50{"op 50 · goto · 0x0000000141500c5e · block 1"}
  vn_130 -->|"in 0"| op_50
  vn_110 -->|"in 1"| op_50
  op_52{"op 52 · load · 0x0000000141500c67 · block 3"}
  vn_135 -->|"in 0"| op_52
  vn_453 -->|"in 1"| op_52
  op_52 -->|out| vn_134
  op_58{"op 58 · == · 0x0000000141500c67 · block 3"}
  vn_134 -->|"in 0"| op_58
  vn_809 -->|"in 1"| op_58
  op_58 -->|out| vn_151
  op_64{"op 64 · goto · 0x0000000141500c6b · block 3"}
  vn_167 -->|"in 0"| op_64
  vn_151 -->|"in 1"| op_64
  op_66{"op 66 · load · 0x0000000141500c6d · block 4"}
  vn_173 -->|"in 0"| op_66
  vn_169 -->|"in 1"| op_66
  op_66 -->|out| vn_849
  op_72{"op 72 · == · 0x0000000141500c6d · block 4"}
  vn_172 -->|"in 0"| op_72
  vn_410 -->|"in 1"| op_72
  op_72 -->|out| vn_189
  op_77{"op 77 · goto · 0x0000000141500c70 · block 4"}
  vn_203 -->|"in 0"| op_77
  vn_189 -->|"in 1"| op_77
  op_79{"op 79 · + · 0x0000000141500c72 · block 6"}
  vn_476 -->|"in 0"| op_79
  vn_210 -->|"in 1"| op_79
  op_79 -->|out| vn_208
  op_87{"op 87 · + · 0x0000000141500c75 · block 6"}
  vn_232 -->|"in 0"| op_87
  vn_233 -->|"in 1"| op_87
  op_87 -->|out| vn_231
  op_114{"op 114 · &lt; · 0x0000000141500c7f · block 6"}
  vn_208 -->|"in 0"| op_114
  vn_861 -->|"in 1"| op_114
  op_114 -->|out| vn_307
  op_115{"op 115 · goto · 0x0000000141500c7f · block 6"}
  vn_310 -->|"in 0"| op_115
  vn_307 -->|"in 1"| op_115
  op_127{"op 127 · return · 0x0000000141500c83 · block 7"}
  vn_405 -->|"in 0"| op_127
  vn_440 -->|"in 1"| op_127
  op_128{"op 128 · + · 0x0000000141500c84 · block 5"}
  vn_409 -->|"in 0"| op_128
  vn_345 -->|"in 1"| op_128
  op_128 -->|out| vn_858
  op_130{"op 130 · store · 0x0000000141500c84 · block 5"}
  vn_348 -->|"in 0"| op_130
  vn_343 -->|"in 1"| op_130
  vn_410 -->|"in 2"| op_130
  op_138{"op 138 · load · 0x0000000141500c93 · block 5"}
  vn_371 -->|"in 0"| op_138
  vn_367 -->|"in 1"| op_138
  op_138 -->|out| vn_370
  op_141{"op 141 · + · 0x0000000141500c9a · block 5"}
  vn_409 -->|"in 0"| op_141
  vn_379 -->|"in 1"| op_141
  op_141 -->|out| vn_860
  op_143{"op 143 · store · 0x0000000141500c9a · block 5"}
  vn_382 -->|"in 0"| op_143
  vn_377 -->|"in 1"| op_143
  vn_370 -->|"in 2"| op_143
  op_148{"op 148 · store · 0x0000000141500ca8 · block 5"}
  vn_395 -->|"in 0"| op_148
  vn_390 -->|"in 1"| op_148
  vn_409 -->|"in 2"| op_148
  op_151{"op 151 · return · 0x0000000141500cac · block 5"}
  vn_406 -->|"in 0"| op_151
  vn_444 -->|"in 1"| op_151
  op_152{"op 152 · copy · 0x0000000141500c83 · block 7"}
  vn_778 -->|"in 0"| op_152
  op_152 -->|out| vn_411
  op_153{"op 153 · copy · 0x0000000141500cac · block 5"}
  vn_778 -->|"in 0"| op_153
  op_153 -->|out| vn_413
  op_154{"op 154 · copy · 0x0000000141500c83 · block 7"}
  vn_777 -->|"in 0"| op_154
  op_154 -->|out| vn_415
  op_155{"op 155 · copy · 0x0000000141500cac · block 5"}
  vn_777 -->|"in 0"| op_155
  op_155 -->|out| vn_417
  op_162{"op 162 · ZEXT · 0x0000000141500c59 · block 1"}
  vn_777 -->|"in 0"| op_162
  op_162 -->|out| vn_97
  op_166{"op 166 · &amp; · 0x0000000141500c81 · block 7"}
  vn_862 -->|"in 0"| op_166
  vn_830 -->|"in 1"| op_166
  op_166 -->|out| vn_440
  op_167{"op 167 · SUB · 0x0000000141500c98 · block 5"}
  vn_851 -->|"in 0"| op_167
  vn_853 -->|"in 1"| op_167
  op_167 -->|out| vn_441
  op_168{"op 168 · CONCAT · 0x0000000141500c98 · block 5"}
  vn_441 -->|"in 0"| op_168
  vn_828 -->|"in 1"| op_168
  op_168 -->|out| vn_444
  op_170{"op 170 · ZEXT · 0x0000000141500c4d · block 1"}
  vn_777 -->|"in 0"| op_170
  op_170 -->|out| vn_857
  op_171{"op 171 · MULTIEQUAL · 0x0000000141500c81 · block 7"}
  vn_776 -->|"in 0 from block 0 / out 0 / in 0"| op_171
  vn_448 -->|"in 1 from block 1 / out 0 / in 1"| op_171
  vn_259 -->|"in 2 from block 6 / out 0 / in 2"| op_171
  op_171 -->|out| vn_449
  op_172{"op 172 · MULTIEQUAL · 0x0000000141500c67 · block 3"}
  vn_855 -->|"in 0 from block 2 / out 0 / in 0"| op_172
  vn_854 -->|"in 1 from block 6 / out 1 / in 1"| op_172
  op_172 -->|out| vn_453
  op_180{"op 180 · copy · 0x0000000141500c57 · block 1"}
  vn_799 -->|"in 0"| op_180
  op_180 -->|out| vn_471
  op_182{"op 182 · MULTIEQUAL · 0x0000000141500c67 · block 3"}
  vn_471 -->|"in 0 from block 2 / out 0 / in 0"| op_182
  vn_208 -->|"in 1 from block 6 / out 1 / in 1"| op_182
  op_182 -->|out| vn_476
  op_195{"op 195 · SUB · 0x0000000141500c75 · block 6"}
  vn_525 -->|"in 0"| op_195
  vn_504 -->|"in 1"| op_195
  op_195 -->|out| vn_232
  op_201{"op 201 · copy · 0x0000000141500c54 · block 1"}
  vn_794 -->|"in 0"| op_201
  op_201 -->|out| vn_516
  op_203{"op 203 · ZEXT · 0x0000000141500c75 · block 6"}
  vn_231 -->|"in 0"| op_203
  op_203 -->|out| vn_520
  op_205{"op 205 · MULTIEQUAL · 0x0000000141500c67 · block 3"}
  vn_516 -->|"in 0 from block 2 / out 0 / in 0"| op_205
  vn_520 -->|"in 1 from block 6 / out 1 / in 1"| op_205
  op_205 -->|out| vn_525
  op_208{"op 208 · ZEXT · 0x0000000141500c59 · block 1"}
  vn_97 -->|"in 0"| op_208
  op_208 -->|out| vn_533
  op_290{"op 290 · + · 0x0000000141500c6d · block 4"}
  vn_453 -->|"in 0"| op_290
  vn_831 -->|"in 1"| op_290
  vn_832 -->|"in 2"| op_290
  op_290 -->|out| vn_169
  op_291{"op 291 · + · 0x0000000141500c78 · block 6"}
  vn_453 -->|"in 0"| op_291
  vn_834 -->|"in 1"| op_291
  vn_835 -->|"in 2"| op_291
  op_291 -->|out| vn_259
  op_293{"op 293 · * · 0x0000000141500c93 · block 5"}
  vn_525 -->|"in 0"| op_293
  vn_840 -->|"in 1"| op_293
  op_293 -->|out| vn_841
  op_294{"op 294 · + · 0x0000000141500c93 · block 5"}
  vn_841 -->|"in 0"| op_294
  vn_839 -->|"in 1"| op_294
  op_294 -->|out| vn_842
  op_295{"op 295 · + · 0x0000000141500c93 · block 5"}
  vn_778 -->|"in 0"| op_295
  vn_842 -->|"in 1"| op_295
  vn_843 -->|"in 2"| op_295
  op_295 -->|out| vn_367
  op_296{"op 296 · * · 0x0000000141500ca8 · block 5"}
  vn_525 -->|"in 0"| op_296
  vn_845 -->|"in 1"| op_296
  op_296 -->|out| vn_846
  op_297{"op 297 · + · 0x0000000141500ca8 · block 5"}
  vn_778 -->|"in 0"| op_297
  vn_846 -->|"in 1"| op_297
  vn_847 -->|"in 2"| op_297
  op_297 -->|out| vn_390
  op_298{"op 298 · SUB · 0x0000000141500c6d · block 4"}
  vn_849 -->|"in 0"| op_298
  vn_850 -->|"in 1"| op_298
  op_298 -->|out| vn_172
  op_299{"op 299 · &gt;&gt; · 0x0000000141500c98 · block 5"}
  vn_859 -->|"in 0"| op_299
  vn_852 -->|"in 1"| op_299
  op_299 -->|out| vn_851
  op_300{"op 300 · copy · 0x0000000141500c7f · block 6"}
  vn_259 -->|"in 0"| op_300
  op_300 -->|out| vn_854
  op_301{"op 301 · copy · 0x0000000141500c60 · block 2"}
  vn_778 -->|"in 0"| op_301
  op_301 -->|out| vn_855
  op_302{"op 302 · (cast) · 0x0000000141500c44 · block 0"}
  vn_856 -->|"in 0"| op_302
  op_302 -->|out| vn_0
  op_303{"op 303 · (cast) · 0x0000000141500c4d · block 1"}
  vn_857 -->|"in 0"| op_303
  op_303 -->|out| vn_448
  op_304{"op 304 · (cast) · 0x0000000141500c84 · block 5"}
  vn_858 -->|"in 0"| op_304
  op_304 -->|out| vn_343
  op_305{"op 305 · (cast) · 0x0000000141500c98 · block 5"}
  vn_453 -->|"in 0"| op_305
  op_305 -->|out| vn_859
  op_306{"op 306 · (cast) · 0x0000000141500c9a · block 5"}
  vn_860 -->|"in 0"| op_306
  op_306 -->|out| vn_377
  op_307{"op 307 · (cast) · 0x0000000141500c7f · block 6"}
  vn_533 -->|"in 0"| op_307
  op_307 -->|out| vn_861
  op_308{"op 308 · (cast) · 0x0000000141500c81 · block 7"}
  vn_449 -->|"in 0"| op_308
  op_308 -->|out| vn_862
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_0 varnode
  class vn_2 varnode
  class vn_3 varnode
  class vn_4 varnode
  class vn_20 varnode
  class vn_38 varnode
  class vn_97 varnode
  class vn_110 varnode
  class vn_112 varnode
  class vn_130 varnode
  class vn_134 varnode
  class vn_135 varnode
  class vn_151 varnode
  class vn_167 varnode
  class vn_169 varnode
  class vn_172 varnode
  class vn_173 varnode
  class vn_189 varnode
  class vn_203 varnode
  class vn_208 varnode
  class vn_210 varnode
  class vn_231 varnode
  class vn_232 varnode
  class vn_233 varnode
  class vn_259 varnode
  class vn_307 varnode
  class vn_310 varnode
  class vn_343 varnode
  class vn_345 varnode
  class vn_348 varnode
  class vn_367 varnode
  class vn_370 varnode
  class vn_371 varnode
  class vn_377 varnode
  class vn_379 varnode
  class vn_382 varnode
  class vn_390 varnode
  class vn_395 varnode
  class vn_405 varnode
  class vn_406 varnode
  class vn_409 varnode
  class vn_410 varnode
  class vn_411 varnode
  class vn_413 varnode
  class vn_415 varnode
  class vn_417 varnode
  class vn_440 varnode
  class vn_441 varnode
  class vn_444 varnode
  class vn_448 varnode
  class vn_449 varnode
  class vn_453 varnode
  class vn_471 varnode
  class vn_476 varnode
  class vn_504 varnode
  class vn_516 varnode
  class vn_520 varnode
  class vn_525 varnode
  class vn_533 varnode
  class vn_776 varnode
  class vn_777 varnode
  class vn_778 varnode
  class vn_787 varnode
  class vn_794 varnode
  class vn_799 varnode
  class vn_809 varnode
  class vn_828 varnode
  class vn_830 varnode
  class vn_831 varnode
  class vn_832 varnode
  class vn_834 varnode
  class vn_835 varnode
  class vn_839 varnode
  class vn_840 varnode
  class vn_841 varnode
  class vn_842 varnode
  class vn_843 varnode
  class vn_845 varnode
  class vn_846 varnode
  class vn_847 varnode
  class vn_849 varnode
  class vn_850 varnode
  class vn_851 varnode
  class vn_852 varnode
  class vn_853 varnode
  class vn_854 varnode
  class vn_855 varnode
  class vn_856 varnode
  class vn_857 varnode
  class vn_858 varnode
  class vn_859 varnode
  class vn_860 varnode
  class vn_861 varnode
  class vn_862 varnode
  class op_0 operation
  class op_1 operation
  class op_7 operation
  class op_14 operation
  class op_43 operation
  class op_50 operation
  class op_52 operation
  class op_58 operation
  class op_64 operation
  class op_66 operation
  class op_72 operation
  class op_77 operation
  class op_79 operation
  class op_87 operation
  class op_114 operation
  class op_115 operation
  class op_127 operation
  class op_128 operation
  class op_130 operation
  class op_138 operation
  class op_141 operation
  class op_143 operation
  class op_148 operation
  class op_151 operation
  class op_152 operation
  class op_153 operation
  class op_154 operation
  class op_155 operation
  class op_162 operation
  class op_166 operation
  class op_167 operation
  class op_168 operation
  class op_170 operation
  class op_171 operation
  class op_172 operation
  class op_180 operation
  class op_182 operation
  class op_195 operation
  class op_201 operation
  class op_203 operation
  class op_205 operation
  class op_208 operation
  class op_290 operation
  class op_291 operation
  class op_293 operation
  class op_294 operation
  class op_295 operation
  class op_296 operation
  class op_297 operation
  class op_298 operation
  class op_299 operation
  class op_300 operation
  class op_301 operation
  class op_302 operation
  class op_303 operation
  class op_304 operation
  class op_305 operation
  class op_306 operation
  class op_307 operation
  class op_308 operation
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
    <return_type varref="0x1b8">
      <type color="0x2" id="0xec6f6e679d3b6b77">ulonglong</type>
      <syntax></syntax>
      <syntax></syntax>
    </return_type>
    <syntax> </syntax>
    <syntax color="0x0">__cdecl</syntax>
    <syntax> </syntax>
    <funcname color="0x3">FUN_141500c44</funcname>
    <syntax></syntax>
    <syntax open="147">(</syntax>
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
      <type color="0x2" id="0xc00000fe2e3c3bdf">int</type>
      <syntax> </syntax>
      <variable color="0x6">param_2</variable>
    </vardecl>
    <syntax></syntax>
    <syntax close="147">)</syntax>
  </funcproto>
  <break indent="0"/>
  <syntax></syntax>
  <break indent="0"/>
  <syntax>{</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000002">
    <type color="0x2" id="0xc000fe2ec2902193">int8</type>
    <syntax> </syntax>
    <op>*</op>
    <syntax></syntax>
    <variable color="0x4">in_RAX</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000003">
    <type color="0x2" id="0xc000fe2ec2902193">int8</type>
    <syntax> </syntax>
    <variable color="0x4">iVar1</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000004">
    <type color="0x2" id="0xc0008520c2902193">uint8</type>
    <syntax> </syntax>
    <variable color="0x4">uVar2</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <block blockref="0">
    <block blockref="0">
      <syntax></syntax>
      <break indent="2"/>
      <op color="0x0" opref="0xe">if</op>
      <syntax> </syntax>
      <syntax open="162">(</syntax>
      <syntax></syntax>
      <op opref="0x1">*</op>
      <syntax></syntax>
      <syntax open="166">(</syntax>
      <syntax></syntax>
      <type color="0x2" id="0xc000fe2ec290219f">int4</type>
      <syntax> </syntax>
      <op>*</op>
      <syntax></syntax>
      <syntax></syntax>
      <syntax></syntax>
      <syntax close="166">)</syntax>
      <syntax></syntax>
      <syntax open="169">(</syntax>
      <syntax></syntax>
      <variable color="0x6" varref="0x199" opref="0x0">param_1</variable>
      <syntax> </syntax>
      <op opref="0x0">+</op>
      <syntax> </syntax>
      <variable color="0x5" varref="0x2" opref="0x0">0x58</variable>
      <syntax></syntax>
      <syntax close="169">)</syntax>
      <syntax> </syntax>
      <op opref="0x7">==</op>
      <syntax> </syntax>
      <variable color="0x5" varref="0x313" opref="0x7">0</variable>
      <syntax></syntax>
      <syntax close="162">)</syntax>
      <syntax> </syntax>
      <syntax>{</syntax>
      <block blockref="1">
        <break indent="4"/>
        <statement opref="0x12f">
          <variable color="0x4" varref="0x1c0" opref="0x12f">in_RAX</variable>
          <syntax> </syntax>
          <op opref="0x12f">=</op>
          <syntax> </syntax>
          <syntax open="175">(</syntax>
          <syntax></syntax>
          <type color="0x2" id="0xc000fe2ec2902193">int8</type>
          <syntax> </syntax>
          <op>*</op>
          <syntax></syntax>
          <syntax></syntax>
          <syntax></syntax>
          <syntax close="175">)</syntax>
          <syntax></syntax>
          <syntax open="179">(</syntax>
          <syntax></syntax>
          <type color="0x2" id="0xc0008520c2902193">uint8</type>
          <syntax></syntax>
          <syntax></syntax>
          <syntax></syntax>
          <syntax close="179">)</syntax>
          <syntax></syntax>
          <variable color="0x7" varref="0x309" opref="0xaa">DAT_142bec258</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0xc9">
          <variable color="0x4" varref="0x204" opref="0xc9">uVar2</variable>
          <syntax> </syntax>
          <op opref="0xc9">=</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x31a" opref="0xc9">0</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0xb4">
          <variable color="0x4" varref="0x1d7" opref="0xb4">iVar1</variable>
          <syntax> </syntax>
          <op opref="0xb4">=</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x31f" opref="0xb4">0</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <op color="0x0" opref="0x32">if</op>
        <syntax> </syntax>
        <syntax open="185">(</syntax>
        <syntax></syntax>
        <syntax open="188">(</syntax>
        <syntax></syntax>
        <type color="0x2" id="0xc0008520c290219f">uint4</type>
        <syntax></syntax>
        <syntax></syntax>
        <syntax></syntax>
        <syntax close="188">)</syntax>
        <syntax></syntax>
        <variable color="0x7" varref="0x309" opref="0xa2">DAT_142bec258</variable>
        <syntax> </syntax>
        <op opref="0x2b">!=</op>
        <syntax> </syntax>
        <variable color="0x5" varref="0x70" opref="0x2b">0</variable>
        <syntax></syntax>
        <syntax close="185">)</syntax>
        <syntax> </syntax>
        <syntax>{</syntax>
        <block blockref="2">
          <block blockref="2">
            <break indent="6"/>
            <statement opref="0x12d">
              <variable color="0x4" varref="0x357" opref="0x12d">in_RAX</variable>
              <syntax> </syntax>
              <op opref="0x12d">=</op>
              <syntax> </syntax>
              <variable color="0x7" varref="0x30a" opref="0x12d">DAT_142bec250</variable>
            </statement>
            <syntax></syntax>
            <syntax>;</syntax>
          </block>
          <block blockref="3">
            <break indent="6"/>
            <syntax color="0x0">do</syntax>
            <syntax> </syntax>
            <syntax>{</syntax>
            <block blockref="3">
              <block blockref="3">
                <block blockref="3"/>
                <break indent="8"/>
                <op color="0x0" opref="0x4d">if</op>
                <syntax> </syntax>
                <syntax open="200">(</syntax>
                <syntax></syntax>
                <syntax open="201">(</syntax>
                <syntax></syntax>
                <op opref="0x34">*</op>
                <syntax></syntax>
                <variable color="0x4" varref="0x1c5" opref="0x34">in_RAX</variable>
                <syntax> </syntax>
                <op opref="0x3a">==</op>
                <syntax> </syntax>
                <variable color="0x5" varref="0x329" opref="0x3a">0</variable>
                <syntax></syntax>
                <syntax close="201">)</syntax>
                <syntax> </syntax>
                <op>&amp;&amp;</op>
                <syntax> </syntax>
                <syntax open="204">(</syntax>
                <syntax></syntax>
                <statement opref="0x4d">
                  <syntax open="209">(</syntax>
                  <syntax></syntax>
                  <type color="0x2" id="0xc000fe2ec290219f">int4</type>
                  <syntax></syntax>
                  <syntax></syntax>
                  <syntax></syntax>
                  <syntax close="209">)</syntax>
                  <syntax></syntax>
                  <variable color="0x4" varref="0x1c5" opref="0x122">in_RAX</variable>
                  <syntax></syntax>
                  <syntax open="212">[</syntax>
                  <syntax></syntax>
                  <variable color="0x5" varref="0x33f" opref="0x122">1</variable>
                  <syntax></syntax>
                  <syntax close="212">]</syntax>
                  <syntax> </syntax>
                  <op opref="0x48">==</op>
                  <syntax> </syntax>
                  <variable color="0x6" varref="0x19a" opref="0x48">param_2</variable>
                </statement>
                <syntax></syntax>
                <syntax close="204">)</syntax>
                <syntax></syntax>
                <syntax close="200">)</syntax>
                <syntax> </syntax>
                <syntax>{</syntax>
                <block blockref="5">
                  <break indent="10"/>
                  <statement opref="0x82">
                    <op opref="0x82">*</op>
                    <syntax></syntax>
                    <syntax open="219">(</syntax>
                    <syntax></syntax>
                    <type color="0x2" id="0xc00000fe2e3c3bdf">int</type>
                    <syntax> </syntax>
                    <op>*</op>
                    <syntax></syntax>
                    <syntax></syntax>
                    <syntax></syntax>
                    <syntax close="219">)</syntax>
                    <syntax></syntax>
                    <syntax open="222">(</syntax>
                    <syntax></syntax>
                    <variable color="0x6" varref="0x199" opref="0x80">param_1</variable>
                    <syntax> </syntax>
                    <op opref="0x80">+</op>
                    <syntax> </syntax>
                    <variable color="0x5" varref="0x159" opref="0x80">0x58</variable>
                    <syntax></syntax>
                    <syntax close="222">)</syntax>
                    <syntax> </syntax>
                    <op opref="0x82">=</op>
                    <syntax> </syntax>
                    <variable color="0x6" varref="0x19a" opref="0x82">param_2</variable>
                  </statement>
                  <syntax></syntax>
                  <syntax>;</syntax>
                  <break indent="10"/>
                  <statement opref="0x8f">
                    <op opref="0x8f">*</op>
                    <syntax></syntax>
                    <syntax open="227">(</syntax>
                    <syntax></syntax>
                    <type color="0x2" id="0xc000fe2ec2902193">int8</type>
                    <syntax> </syntax>
                    <op>*</op>
                    <syntax></syntax>
                    <syntax></syntax>
                    <syntax></syntax>
                    <syntax close="227">)</syntax>
                    <syntax></syntax>
                    <syntax open="230">(</syntax>
                    <syntax></syntax>
                    <variable color="0x6" varref="0x199" opref="0x8d">param_1</variable>
                    <syntax> </syntax>
                    <op opref="0x8d">+</op>
                    <syntax> </syntax>
                    <variable color="0x5" varref="0x17b" opref="0x8d">0xb0</variable>
                    <syntax></syntax>
                    <syntax close="230">)</syntax>
                    <syntax> </syntax>
                    <op opref="0x8f">=</op>
                    <syntax> </syntax>
                    <variable color="0x7" varref="0x30a" opref="0x127">DAT_142bec250</variable>
                    <syntax></syntax>
                    <syntax open="232">[</syntax>
                    <syntax></syntax>
                    <variable color="0x4" varref="0x20d" opref="0x125">uVar2</variable>
                    <syntax> </syntax>
                    <op opref="0x125">*</op>
                    <syntax> </syntax>
                    <variable color="0x5" varref="0x348" opref="0x125">3</variable>
                    <syntax> </syntax>
                    <op opref="0x126">+</op>
                    <syntax> </syntax>
                    <variable color="0x5" varref="0x347" opref="0x126">2</variable>
                    <syntax></syntax>
                    <syntax close="232">]</syntax>
                  </statement>
                  <syntax></syntax>
                  <syntax>;</syntax>
                  <break indent="10"/>
                  <statement opref="0x94">
                    <variable color="0x7" varref="0x30a" opref="0x129">DAT_142bec250</variable>
                    <syntax></syntax>
                    <syntax open="238">[</syntax>
                    <syntax></syntax>
                    <variable color="0x4" varref="0x20d" opref="0x128">uVar2</variable>
                    <syntax> </syntax>
                    <op opref="0x128">*</op>
                    <syntax> </syntax>
                    <variable color="0x5" varref="0x34d" opref="0x128">3</variable>
                    <syntax></syntax>
                    <syntax close="238">]</syntax>
                    <syntax> </syntax>
                    <op opref="0x94">=</op>
                    <syntax> </syntax>
                    <variable color="0x6" varref="0x199" opref="0x94">param_1</variable>
                  </statement>
                  <syntax></syntax>
                  <syntax>;</syntax>
                  <break indent="10"/>
                  <statement opref="0x97">
                    <op color="0x0" opref="0x97">return</op>
                    <syntax> </syntax>
                    <op opref="0xa8">CONCAT71</op>
                    <syntax></syntax>
                    <syntax open="242">(</syntax>
                    <syntax></syntax>
                    <syntax open="245">(</syntax>
                    <syntax></syntax>
                    <type color="0x2">unkint7</type>
                    <syntax></syntax>
                    <syntax></syntax>
                    <syntax></syntax>
                    <syntax close="245">)</syntax>
                    <syntax></syntax>
                    <syntax open="247">(</syntax>
                    <syntax></syntax>
                    <syntax open="249">(</syntax>
                    <syntax></syntax>
                    <type color="0x2" id="0xc0008520c2902193">uint8</type>
                    <syntax></syntax>
                    <syntax></syntax>
                    <syntax></syntax>
                    <syntax close="249">)</syntax>
                    <syntax></syntax>
                    <variable color="0x4" varref="0x1c5" opref="0x131">in_RAX</variable>
                    <syntax> </syntax>
                    <op opref="0x12b">&gt;&gt;</op>
                    <syntax> </syntax>
                    <variable color="0x5" varref="0x354" opref="0x12b">8</variable>
                    <syntax></syntax>
                    <syntax close="247">)</syntax>
                    <syntax></syntax>
                    <op opref="0xa8">,</op>
                    <syntax></syntax>
                    <variable color="0x5" varref="0x33c" opref="0xa8">1</variable>
                    <syntax></syntax>
                    <syntax close="242">)</syntax>
                  </statement>
                  <syntax></syntax>
                  <syntax>;</syntax>
                </block>
                <break indent="8"/>
                <syntax>}</syntax>
              </block>
              <block blockref="6">
                <break indent="8"/>
                <statement opref="0x4f">
                  <variable color="0x4" varref="0xd0" opref="0x4f">iVar1</variable>
                  <syntax> </syntax>
                  <op opref="0x4f">=</op>
                  <syntax> </syntax>
                  <variable color="0x4" varref="0x1dc" opref="0x4f">iVar1</variable>
                  <syntax> </syntax>
                  <op opref="0x4f">+</op>
                  <syntax> </syntax>
                  <variable color="0x5" varref="0xd2" opref="0x4f">1</variable>
                </statement>
                <syntax></syntax>
                <syntax>;</syntax>
                <break indent="8"/>
                <statement opref="0xcb">
                  <variable color="0x4" varref="0x208" opref="0xcb">uVar2</variable>
                  <syntax> </syntax>
                  <op opref="0xcb">=</op>
                  <syntax> </syntax>
                  <syntax open="258">(</syntax>
                  <syntax></syntax>
                  <type color="0x2" id="0xc0008520c2902193">uint8</type>
                  <syntax></syntax>
                  <syntax></syntax>
                  <syntax></syntax>
                  <syntax close="258">)</syntax>
                  <syntax></syntax>
                  <syntax open="260">(</syntax>
                  <syntax></syntax>
                  <syntax open="262">(</syntax>
                  <syntax></syntax>
                  <type color="0x2" id="0xc000fe2ec290219f">int4</type>
                  <syntax></syntax>
                  <syntax></syntax>
                  <syntax></syntax>
                  <syntax close="262">)</syntax>
                  <syntax></syntax>
                  <variable color="0x4" varref="0x20d" opref="0xc3">uVar2</variable>
                  <syntax> </syntax>
                  <op opref="0x57">+</op>
                  <syntax> </syntax>
                  <variable color="0x5" varref="0xe9" opref="0x57">1</variable>
                  <syntax></syntax>
                  <syntax close="260">)</syntax>
                </statement>
                <syntax></syntax>
                <syntax>;</syntax>
                <break indent="8"/>
                <statement opref="0x123">
                  <variable color="0x4" varref="0x103" opref="0x123">in_RAX</variable>
                  <syntax> </syntax>
                  <op opref="0x123">=</op>
                  <syntax> </syntax>
                  <variable color="0x4" varref="0x1c5" opref="0x123">in_RAX</variable>
                  <syntax> </syntax>
                  <op opref="0x123">+</op>
                  <syntax> </syntax>
                  <variable color="0x5" varref="0x342" opref="0x123">3</variable>
                </statement>
                <syntax></syntax>
                <syntax>;</syntax>
              </block>
            </block>
            <break indent="6"/>
            <syntax>}</syntax>
            <syntax> </syntax>
            <op color="0x0" opref="0x73">while</op>
            <syntax> </syntax>
            <syntax open="267">(</syntax>
            <syntax></syntax>
            <variable color="0x4" varref="0xd0" opref="0x72">iVar1</variable>
            <syntax> </syntax>
            <op opref="0x72">&lt;</op>
            <syntax> </syntax>
            <syntax open="270">(</syntax>
            <syntax></syntax>
            <type color="0x2" id="0xc000fe2ec2902193">int8</type>
            <syntax></syntax>
            <syntax></syntax>
            <syntax></syntax>
            <syntax close="270">)</syntax>
            <syntax></syntax>
            <syntax open="273">(</syntax>
            <syntax></syntax>
            <type color="0x2" id="0xc0008520c2902193">uint8</type>
            <syntax></syntax>
            <syntax></syntax>
            <syntax></syntax>
            <syntax close="273">)</syntax>
            <syntax></syntax>
            <syntax open="276">(</syntax>
            <syntax></syntax>
            <type color="0x2" id="0xc0008520c290219f">uint4</type>
            <syntax></syntax>
            <syntax></syntax>
            <syntax></syntax>
            <syntax close="276">)</syntax>
            <syntax></syntax>
            <variable color="0x7" varref="0x309" opref="0xa2">DAT_142bec258</variable>
            <syntax></syntax>
            <syntax close="267">)</syntax>
            <syntax></syntax>
            <syntax>;</syntax>
          </block>
        </block>
        <break indent="4"/>
        <syntax>}</syntax>
      </block>
      <break indent="2"/>
      <syntax>}</syntax>
    </block>
    <block blockref="7">
      <break indent="2"/>
      <statement opref="0x7f">
        <op color="0x0" opref="0x7f">return</op>
        <syntax> </syntax>
        <syntax open="282">(</syntax>
        <syntax></syntax>
        <type color="0x2" id="0xc0008520c2902193">uint8</type>
        <syntax></syntax>
        <syntax></syntax>
        <syntax></syntax>
        <syntax close="282">)</syntax>
        <syntax></syntax>
        <variable color="0x4" varref="0x1c1" opref="0x134">in_RAX</variable>
        <syntax> </syntax>
        <op opref="0xa6">&amp;</op>
        <syntax> </syntax>
        <variable color="0x5" varref="0x33e" opref="0xa6">0xffffffffffffff00</variable>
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
