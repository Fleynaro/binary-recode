# Example2BsearchEndToEnd

## Overview

> Example 2: the complete x64 bsearch implementation.

| Fact | Value |
| --- | --- |
| Entry | `0x000000014170ca74` |
| Function interval (end exclusive) | `[0x000000014170ca74, 0x000000014170cb64)` |
| Input size | 240 bytes |
| Decoded instructions / Low P-Code operations | 75 / 315 |
| Native SSA operations / varnodes | 95 / 142 |
| Decoder | addrsize=2, opsize=1, rexprefix=0, longMode=1 |

## Exact function bytes

<details>
<summary>Show exact input bytes</summary>

```text
48 8b c4 48 89 58 08 48 89 68 10 48 89 70 18 48
89 78 20 41 55 41 56 41 57 48 83 ec 20 49 8d 78
ff 45 33 f6 4d 8b f9 49 8b f0 48 8b da 4c 8b e9
49 0f af f9 48 03 fa 48 85 d2 75 36 4d 85 c0 74
31 e8 4a 45 00 00 c7 00 16 00 00 00 e8 af 94 00
00 33 c0 48 8b 5c 24 40 48 8b 6c 24 48 48 8b 74
24 50 48 8b 7c 24 58 48 83 c4 20 41 5f 41 5e 41
5d c3 4d 85 c9 74 ca 4c 39 74 24 60 74 c3 48 3b
d7 77 ce 48 8b ee 48 d1 ed 74 41 40 f6 c6 01 48
8d 75 ff 49 8b cd 48 0f 45 f5 4c 8b f6 4d 0f af
f7 4c 03 f3 49 8b d6 ff 54 24 60 85 c0 74 18 79
08 49 8b fe 49 2b ff eb 07 4b 8d 1c 3e 48 8b f5
48 3b df 76 be eb 8a 49 8b c6 eb 87 45 33 f6 48
85 f6 0f 84 79 ff ff ff 48 8b d3 49 8b cd ff 54
24 60 85 c0 49 0f 45 de 48 8b c3 e9 63 ff ff ff
```

</details>

## Decompiler input

<details>
<summary>Show symbols, signature, variables, types, and decoder context</summary>

- **Input mode:** bounded x86-64 function bytes decoded with `x86-64.sla`
- **Entry:** `0x000000014170ca74`
- **Function end (exclusive):** `0x000000014170cb64`
- **Context:** addrsize=2, opsize=1, rexprefix=0, longMode=1

### Input symbols

| Address | Name | Namespace | Kind | Type / size | Attributes |
| --- | --- | --- | --- | --- | --- |
| `0x0000000000000288` | FUN_141715f74 | _global_ | function | _unspecified_ | _none_ |
| `0x0000000000075000` | FUN_141715f74 | _global_ | function | _unspecified_ | _none_ |
| `0x000000014170ca74` | bsearch | _global_ | function | _unspecified_ | _none_ |
| `0x000000014170cab5` | FUN_141715f74 | _global_ | function | _unspecified_ | _none_ |
| `0x000000014170cac5` | FUN_141715f74 | _global_ | function | _unspecified_ | _none_ |
| `0x000000014170cac7` | FUN_141715f74 | _global_ | function | _unspecified_ | _none_ |
| `0x000000014170cae6` | FUN_141715f74 | _global_ | function | _unspecified_ | _none_ |
| `0x000000014170caf7` | FUN_141715f74 | _global_ | function | _unspecified_ | _none_ |
| `0x000000014170cb0e` | FUN_141715f74 | _global_ | function | _unspecified_ | _none_ |
| `0x000000014170cb2d` | FUN_141715f74 | _global_ | function | _unspecified_ | _none_ |
| `0x000000014170cb34` | FUN_141715f74 | _global_ | function | _unspecified_ | _none_ |
| `0x000000014170cb3b` | FUN_141715f74 | _global_ | function | _unspecified_ | _none_ |
| `0x000000014170cb40` | FUN_141715f74 | _global_ | function | _unspecified_ | _none_ |
| `0x000000014170cb5c` | FUN_141715f74 | _global_ | function | _unspecified_ | _none_ |
| `0x0000000141711004` | __doserrno | _global_ | function | _unspecified_ | _none_ |
| `0x0000000141715f74` | FUN_141715f74 | _global_ | function | _unspecified_ | _none_ |

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | void * |
| Calling convention | __cdecl |
| Full prototype | void * __cdecl (void * _Key @ register:0x0000000000000008:8, void * _Base @ register:0x0000000000000010:8, size_t _NumOfElements @ register:0x0000000000000080:8, size_t _SizeOfElements @ register:0x0000000000000088:8, _PtFuncCompare * _PtFuncCompare @ stack:0x0000000000000060:8) → register:0x0000000000000000:8 |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| _Key | void * | `register:0x0000000000000008:8` |
| _Base | void * | `register:0x0000000000000010:8` |
| _NumOfElements | size_t | `register:0x0000000000000080:8` |
| _SizeOfElements | size_t | `register:0x0000000000000088:8` |
| _PtFuncCompare | _PtFuncCompare * | `stack:0x0000000000000060:8` |

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| local_res8 | undefined8 | `stack:0x0000000000000008:8` | 0 | no |
| local_res10 | undefined8 | `stack:0x0000000000000010:8` | 0 | no |
| local_res18 | undefined8 | `stack:0x0000000000000018:8` | 0 | no |
| local_res20 | undefined8 | `stack:0x0000000000000020:8` | 0 | no |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| _PtFuncCompare * | 8 bytes | pointer | true | Element type: void |
| size_t | 8 bytes | unsigned integer | true | _no additional definition_ |
| void | 1 bytes | void | true | _no additional definition_ |
| void * | 8 bytes | pointer | true | Element type: void |
| undefined8 | _description unavailable_ | _unclassified_ |  | _Type provider returned no matching record._ |

</details>

## Low P-Code + ASM

Each instruction expands to its decoded ASM and corresponding readable Low P-Code.

<details>
<summary>Show 75 instructions and 315 Low P-Code operations</summary>

<details>
<summary><code>0x000000014170ca74</code> &nbsp; <code>MOV RAX,RSP</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
RAX = COPY(RSP)
```

</details>

<details>
<summary><code>0x000000014170ca77</code> &nbsp; <code>MOV qword ptr [RAX + 0x8],RBX</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_1:8 = INT_ADD(RAX, 0x8:8)
unique_2:8 = COPY(RBX)
STORE<ram>(unique_1:8, unique_2:8)
```

</details>

<details>
<summary><code>0x000000014170ca7b</code> &nbsp; <code>MOV qword ptr [RAX + 0x10],RBP</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_1:8 = INT_ADD(RAX, 0x10:8)
unique_2:8 = COPY(RBP)
STORE<ram>(unique_1:8, unique_2:8)
```

</details>

<details>
<summary><code>0x000000014170ca7f</code> &nbsp; <code>MOV qword ptr [RAX + 0x18],RSI</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_1:8 = INT_ADD(RAX, 0x18:8)
unique_2:8 = COPY(RSI)
STORE<ram>(unique_1:8, unique_2:8)
```

</details>

<details>
<summary><code>0x000000014170ca83</code> &nbsp; <code>MOV qword ptr [RAX + 0x20],RDI</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_1:8 = INT_ADD(RAX, 0x20:8)
unique_2:8 = COPY(RDI)
STORE<ram>(unique_1:8, unique_2:8)
```

</details>

<details>
<summary><code>0x000000014170ca87</code> &nbsp; <code>PUSH R13</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_3:8 = COPY(R13)
RSP = INT_SUB(RSP, 0x8:8)
STORE<ram>(RSP, unique_3:8)
```

</details>

<details>
<summary><code>0x000000014170ca89</code> &nbsp; <code>PUSH R14</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_3:8 = COPY(R14)
RSP = INT_SUB(RSP, 0x8:8)
STORE<ram>(RSP, unique_3:8)
```

</details>

<details>
<summary><code>0x000000014170ca8b</code> &nbsp; <code>PUSH R15</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_3:8 = COPY(R15)
RSP = INT_SUB(RSP, 0x8:8)
STORE<ram>(RSP, unique_3:8)
```

</details>

<details>
<summary><code>0x000000014170ca8d</code> &nbsp; <code>SUB RSP,0x20</code> &nbsp; &middot; &nbsp; 9 Low P-Code ops</summary>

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
<summary><code>0x000000014170ca91</code> &nbsp; <code>LEA RDI,[R8 + -0x1]</code> &nbsp; &middot; &nbsp; 2 Low P-Code ops</summary>

```text
unique_1:8 = INT_ADD(R8, 0xffffffffffffffff:8)
RDI = COPY(unique_1:8)
```

</details>

<details>
<summary><code>0x000000014170ca95</code> &nbsp; <code>XOR R14D,R14D</code> &nbsp; &middot; &nbsp; 10 Low P-Code ops</summary>

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R14D = INT_XOR(R14D, R14D)
R14 = INT_ZEXT(R14D)
SF = INT_SLESS(R14D, 0x0:4)
ZF = INT_EQUAL(R14D, 0x0:4)
unique_4:4 = INT_AND(R14D, 0xff:4)
unique_5:1 = POPCOUNT(unique_4:4)
unique_6:1 = INT_AND(unique_5:1, 0x1:1)
PF = INT_EQUAL(unique_6:1, 0x0:1)
```

</details>

<details>
<summary><code>0x000000014170ca98</code> &nbsp; <code>MOV R15,R9</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
R15 = COPY(R9)
```

</details>

<details>
<summary><code>0x000000014170ca9b</code> &nbsp; <code>MOV RSI,R8</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
RSI = COPY(R8)
```

</details>

<details>
<summary><code>0x000000014170ca9e</code> &nbsp; <code>MOV RBX,RDX</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
RBX = COPY(RDX)
```

</details>

<details>
<summary><code>0x000000014170caa1</code> &nbsp; <code>MOV R13,RCX</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
R13 = COPY(RCX)
```

</details>

<details>
<summary><code>0x000000014170caa4</code> &nbsp; <code>IMUL RDI,R9</code> &nbsp; &middot; &nbsp; 8 Low P-Code ops</summary>

```text
unique_7:16 = INT_SEXT(RDI)
unique_8:16 = INT_SEXT(R9)
unique_9:16 = INT_MULT(unique_7:16, unique_8:16)
RDI = INT_MULT(RDI, R9)
unique_10:8 = SUBPIECE(unique_9:16, 0x8:4)
unique_11:16 = INT_SEXT(RDI)
CF = INT_NOTEQUAL(unique_11:16, unique_9:16)
OF = COPY(CF)
```

</details>

<details>
<summary><code>0x000000014170caa8</code> &nbsp; <code>ADD RDI,RDX</code> &nbsp; &middot; &nbsp; 9 Low P-Code ops</summary>

```text
CF = INT_CARRY(RDI, RDX)
OF = INT_SCARRY(RDI, RDX)
RDI = INT_ADD(RDI, RDX)
SF = INT_SLESS(RDI, 0x0:8)
ZF = INT_EQUAL(RDI, 0x0:8)
unique_4:8 = INT_AND(RDI, 0xff:8)
unique_5:1 = POPCOUNT(unique_4:8)
unique_6:1 = INT_AND(unique_5:1, 0x1:1)
PF = INT_EQUAL(unique_6:1, 0x0:1)
```

</details>

<details>
<summary><code>0x000000014170caab</code> &nbsp; <code>TEST RDX,RDX</code> &nbsp; &middot; &nbsp; 9 Low P-Code ops</summary>

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_12:8 = INT_AND(RDX, RDX)
SF = INT_SLESS(unique_12:8, 0x0:8)
ZF = INT_EQUAL(unique_12:8, 0x0:8)
unique_4:8 = INT_AND(unique_12:8, 0xff:8)
unique_5:1 = POPCOUNT(unique_4:8)
unique_6:1 = INT_AND(unique_5:1, 0x1:1)
PF = INT_EQUAL(unique_6:1, 0x0:1)
```

</details>

<details>
<summary><code>0x000000014170caae</code> &nbsp; <code>JNZ 0x14170cae6</code> &nbsp; &middot; &nbsp; 2 Low P-Code ops</summary>

```text
unique_13:1 = BOOL_NEGATE(ZF)
CBRANCH(FUN_141715f74, unique_13:1)
```

</details>

<details>
<summary><code>0x000000014170cab0</code> &nbsp; <code>TEST R8,R8</code> &nbsp; &middot; &nbsp; 9 Low P-Code ops</summary>

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_12:8 = INT_AND(R8, R8)
SF = INT_SLESS(unique_12:8, 0x0:8)
ZF = INT_EQUAL(unique_12:8, 0x0:8)
unique_4:8 = INT_AND(unique_12:8, 0xff:8)
unique_5:1 = POPCOUNT(unique_4:8)
unique_6:1 = INT_AND(unique_5:1, 0x1:1)
PF = INT_EQUAL(unique_6:1, 0x0:1)
```

</details>

<details>
<summary><code>0x000000014170cab3</code> &nbsp; <code>JZ 0x14170cae6</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
CBRANCH(FUN_141715f74, ZF)
```

</details>

<details>
<summary><code>0x000000014170cab5</code> &nbsp; <code>CALL 0x141711004</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE<ram>(RSP, 0x14170caba:8)
CALL(__doserrno)
```

</details>

<details>
<summary><code>0x000000014170caba</code> &nbsp; <code>MOV dword ptr [RAX],0x16</code> &nbsp; &middot; &nbsp; 2 Low P-Code ops</summary>

```text
unique_14:4 = COPY(0x16:4)
STORE<ram>(RAX, unique_14:4)
```

</details>

<details>
<summary><code>0x000000014170cac0</code> &nbsp; <code>CALL 0x141715f74</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE<ram>(RSP, FUN_141715f74:8)
CALL(FUN_141715f74)
```

</details>

<details>
<summary><code>0x000000014170cac5</code> &nbsp; <code>XOR EAX,EAX</code> &nbsp; &middot; &nbsp; 10 Low P-Code ops</summary>

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EAX = INT_XOR(EAX, EAX)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_4:4 = INT_AND(EAX, 0xff:4)
unique_5:1 = POPCOUNT(unique_4:4)
unique_6:1 = INT_AND(unique_5:1, 0x1:1)
PF = INT_EQUAL(unique_6:1, 0x0:1)
```

</details>

<details>
<summary><code>0x000000014170cac7</code> &nbsp; <code>MOV RBX,qword ptr [RSP + 0x40]</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_15:8 = INT_ADD(0x40:8, RSP)
unique_16:8 = LOAD<ram>(unique_15:8)
RBX = COPY(unique_16:8)
```

</details>

<details>
<summary><code>0x000000014170cacc</code> &nbsp; <code>MOV RBP,qword ptr [RSP + 0x48]</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_15:8 = INT_ADD(0x48:8, RSP)
unique_16:8 = LOAD<ram>(unique_15:8)
RBP = COPY(unique_16:8)
```

</details>

<details>
<summary><code>0x000000014170cad1</code> &nbsp; <code>MOV RSI,qword ptr [RSP + 0x50]</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_15:8 = INT_ADD(0x50:8, RSP)
unique_16:8 = LOAD<ram>(unique_15:8)
RSI = COPY(unique_16:8)
```

</details>

<details>
<summary><code>0x000000014170cad6</code> &nbsp; <code>MOV RDI,qword ptr [RSP + 0x58]</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_15:8 = INT_ADD(0x58:8, RSP)
unique_16:8 = LOAD<ram>(unique_15:8)
RDI = COPY(unique_16:8)
```

</details>

<details>
<summary><code>0x000000014170cadb</code> &nbsp; <code>ADD RSP,0x20</code> &nbsp; &middot; &nbsp; 9 Low P-Code ops</summary>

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
<summary><code>0x000000014170cadf</code> &nbsp; <code>POP R15</code> &nbsp; &middot; &nbsp; 4 Low P-Code ops</summary>

```text
unique_17:8 = COPY(0x0:8)
unique_17:8 = LOAD<ram>(RSP)
RSP = INT_ADD(RSP, 0x8:8)
R15 = COPY(unique_17:8)
```

</details>

<details>
<summary><code>0x000000014170cae1</code> &nbsp; <code>POP R14</code> &nbsp; &middot; &nbsp; 4 Low P-Code ops</summary>

```text
unique_17:8 = COPY(0x0:8)
unique_17:8 = LOAD<ram>(RSP)
RSP = INT_ADD(RSP, 0x8:8)
R14 = COPY(unique_17:8)
```

</details>

<details>
<summary><code>0x000000014170cae3</code> &nbsp; <code>POP R13</code> &nbsp; &middot; &nbsp; 4 Low P-Code ops</summary>

```text
unique_17:8 = COPY(0x0:8)
unique_17:8 = LOAD<ram>(RSP)
RSP = INT_ADD(RSP, 0x8:8)
R13 = COPY(unique_17:8)
```

</details>

<details>
<summary><code>0x000000014170cae5</code> &nbsp; <code>RET</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
register_0x288:8 = LOAD<ram>(RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(register_0x288:8)
```

</details>

<details>
<summary><code>0x000000014170cae6</code> &nbsp; <code>TEST R9,R9</code> &nbsp; &middot; &nbsp; 9 Low P-Code ops</summary>

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_12:8 = INT_AND(R9, R9)
SF = INT_SLESS(unique_12:8, 0x0:8)
ZF = INT_EQUAL(unique_12:8, 0x0:8)
unique_4:8 = INT_AND(unique_12:8, 0xff:8)
unique_5:1 = POPCOUNT(unique_4:8)
unique_6:1 = INT_AND(unique_5:1, 0x1:1)
PF = INT_EQUAL(unique_6:1, 0x0:1)
```

</details>

<details>
<summary><code>0x000000014170cae9</code> &nbsp; <code>JZ 0x14170cab5</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
CBRANCH(FUN_141715f74, ZF)
```

</details>

<details>
<summary><code>0x000000014170caeb</code> &nbsp; <code>CMP qword ptr [RSP + 0x60],R14</code> &nbsp; &middot; &nbsp; 12 Low P-Code ops</summary>

```text
unique_15:8 = INT_ADD(0x60:8, RSP)
unique_16:8 = LOAD<ram>(unique_15:8)
unique_18:8 = COPY(unique_16:8)
CF = INT_LESS(unique_18:8, R14)
OF = INT_SBORROW(unique_18:8, R14)
unique_19:8 = INT_SUB(unique_18:8, R14)
SF = INT_SLESS(unique_19:8, 0x0:8)
ZF = INT_EQUAL(unique_19:8, 0x0:8)
unique_4:8 = INT_AND(unique_19:8, 0xff:8)
unique_5:1 = POPCOUNT(unique_4:8)
unique_6:1 = INT_AND(unique_5:1, 0x1:1)
PF = INT_EQUAL(unique_6:1, 0x0:1)
```

</details>

<details>
<summary><code>0x000000014170caf0</code> &nbsp; <code>JZ 0x14170cab5</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
CBRANCH(FUN_141715f74, ZF)
```

</details>

<details>
<summary><code>0x000000014170caf2</code> &nbsp; <code>CMP RDX,RDI</code> &nbsp; &middot; &nbsp; 10 Low P-Code ops</summary>

```text
unique_20:8 = COPY(RDI)
CF = INT_LESS(RDX, unique_20:8)
OF = INT_SBORROW(RDX, unique_20:8)
unique_21:8 = INT_SUB(RDX, unique_20:8)
SF = INT_SLESS(unique_21:8, 0x0:8)
ZF = INT_EQUAL(unique_21:8, 0x0:8)
unique_4:8 = INT_AND(unique_21:8, 0xff:8)
unique_5:1 = POPCOUNT(unique_4:8)
unique_6:1 = INT_AND(unique_5:1, 0x1:1)
PF = INT_EQUAL(unique_6:1, 0x0:1)
```

</details>

<details>
<summary><code>0x000000014170caf5</code> &nbsp; <code>JA 0x14170cac5</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_22:1 = BOOL_OR(CF, ZF)
unique_23:1 = BOOL_NEGATE(unique_22:1)
CBRANCH(FUN_141715f74, unique_23:1)
```

</details>

<details>
<summary><code>0x000000014170caf7</code> &nbsp; <code>MOV RBP,RSI</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
RBP = COPY(RSI)
```

</details>

<details>
<summary><code>0x000000014170cafa</code> &nbsp; <code>SHR RBP,0x1</code> &nbsp; &middot; &nbsp; 10 Low P-Code ops</summary>

```text
unique_24:8 = INT_AND(RBP, 0x1:8)
CF = INT_NOTEQUAL(unique_24:8, 0x0:8)
OF = INT_SLESS(RBP, 0x0:8)
RBP = INT_RIGHT(RBP, 0x1:4)
SF = INT_SLESS(RBP, 0x0:8)
ZF = INT_EQUAL(RBP, 0x0:8)
unique_4:8 = INT_AND(RBP, 0xff:8)
unique_5:1 = POPCOUNT(unique_4:8)
unique_6:1 = INT_AND(unique_5:1, 0x1:1)
PF = INT_EQUAL(unique_6:1, 0x0:1)
```

</details>

<details>
<summary><code>0x000000014170cafd</code> &nbsp; <code>JZ 0x14170cb40</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
CBRANCH(FUN_141715f74, ZF)
```

</details>

<details>
<summary><code>0x000000014170caff</code> &nbsp; <code>TEST SIL,0x1</code> &nbsp; &middot; &nbsp; 9 Low P-Code ops</summary>

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_25:1 = INT_AND(SIL, 0x1:1)
SF = INT_SLESS(unique_25:1, 0x0:1)
ZF = INT_EQUAL(unique_25:1, 0x0:1)
unique_4:1 = INT_AND(unique_25:1, 0xff:1)
unique_5:1 = POPCOUNT(unique_4:1)
unique_6:1 = INT_AND(unique_5:1, 0x1:1)
PF = INT_EQUAL(unique_6:1, 0x0:1)
```

</details>

<details>
<summary><code>0x000000014170cb03</code> &nbsp; <code>LEA RSI,[RBP + -0x1]</code> &nbsp; &middot; &nbsp; 2 Low P-Code ops</summary>

```text
unique_1:8 = INT_ADD(RBP, 0xffffffffffffffff:8)
RSI = COPY(unique_1:8)
```

</details>

<details>
<summary><code>0x000000014170cb07</code> &nbsp; <code>MOV RCX,R13</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
RCX = COPY(R13)
```

</details>

<details>
<summary><code>0x000000014170cb0a</code> &nbsp; <code>CMOVNZ RSI,RBP</code> &nbsp; &middot; &nbsp; 5 Low P-Code ops</summary>

```text
unique_13:1 = BOOL_NEGATE(ZF)
unique_26:8 = COPY(RBP)
unique_27:1 = BOOL_NEGATE(unique_13:1)
CBRANCH(FUN_141715f74, unique_27:1)
RSI = COPY(unique_26:8)
```

</details>

<details>
<summary><code>0x000000014170cb0e</code> &nbsp; <code>MOV R14,RSI</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
R14 = COPY(RSI)
```

</details>

<details>
<summary><code>0x000000014170cb11</code> &nbsp; <code>IMUL R14,R15</code> &nbsp; &middot; &nbsp; 8 Low P-Code ops</summary>

```text
unique_7:16 = INT_SEXT(R14)
unique_8:16 = INT_SEXT(R15)
unique_9:16 = INT_MULT(unique_7:16, unique_8:16)
R14 = INT_MULT(R14, R15)
unique_10:8 = SUBPIECE(unique_9:16, 0x8:4)
unique_11:16 = INT_SEXT(R14)
CF = INT_NOTEQUAL(unique_11:16, unique_9:16)
OF = COPY(CF)
```

</details>

<details>
<summary><code>0x000000014170cb15</code> &nbsp; <code>ADD R14,RBX</code> &nbsp; &middot; &nbsp; 9 Low P-Code ops</summary>

```text
CF = INT_CARRY(R14, RBX)
OF = INT_SCARRY(R14, RBX)
R14 = INT_ADD(R14, RBX)
SF = INT_SLESS(R14, 0x0:8)
ZF = INT_EQUAL(R14, 0x0:8)
unique_4:8 = INT_AND(R14, 0xff:8)
unique_5:1 = POPCOUNT(unique_4:8)
unique_6:1 = INT_AND(unique_5:1, 0x1:1)
PF = INT_EQUAL(unique_6:1, 0x0:1)
```

</details>

<details>
<summary><code>0x000000014170cb18</code> &nbsp; <code>MOV RDX,R14</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
RDX = COPY(R14)
```

</details>

<details>
<summary><code>0x000000014170cb1b</code> &nbsp; <code>CALL qword ptr [RSP + 0x60]</code> &nbsp; &middot; &nbsp; 6 Low P-Code ops</summary>

```text
unique_15:8 = INT_ADD(0x60:8, RSP)
unique_16:8 = LOAD<ram>(unique_15:8)
unique_28:8 = COPY(unique_16:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE<ram>(RSP, 0x14170cb1f:8)
CALLIND(unique_28:8) /* resolves to FUN_141715f74 */
```

</details>

<details>
<summary><code>0x000000014170cb1f</code> &nbsp; <code>TEST EAX,EAX</code> &nbsp; &middot; &nbsp; 9 Low P-Code ops</summary>

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_29:4 = INT_AND(EAX, EAX)
SF = INT_SLESS(unique_29:4, 0x0:4)
ZF = INT_EQUAL(unique_29:4, 0x0:4)
unique_4:4 = INT_AND(unique_29:4, 0xff:4)
unique_5:1 = POPCOUNT(unique_4:4)
unique_6:1 = INT_AND(unique_5:1, 0x1:1)
PF = INT_EQUAL(unique_6:1, 0x0:1)
```

</details>

<details>
<summary><code>0x000000014170cb21</code> &nbsp; <code>JZ 0x14170cb3b</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
CBRANCH(FUN_141715f74, ZF)
```

</details>

<details>
<summary><code>0x000000014170cb23</code> &nbsp; <code>JNS 0x14170cb2d</code> &nbsp; &middot; &nbsp; 2 Low P-Code ops</summary>

```text
unique_30:1 = BOOL_NEGATE(SF)
CBRANCH(FUN_141715f74, unique_30:1)
```

</details>

<details>
<summary><code>0x000000014170cb25</code> &nbsp; <code>MOV RDI,R14</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
RDI = COPY(R14)
```

</details>

<details>
<summary><code>0x000000014170cb28</code> &nbsp; <code>SUB RDI,R15</code> &nbsp; &middot; &nbsp; 9 Low P-Code ops</summary>

```text
CF = INT_LESS(RDI, R15)
OF = INT_SBORROW(RDI, R15)
RDI = INT_SUB(RDI, R15)
SF = INT_SLESS(RDI, 0x0:8)
ZF = INT_EQUAL(RDI, 0x0:8)
unique_4:8 = INT_AND(RDI, 0xff:8)
unique_5:1 = POPCOUNT(unique_4:8)
unique_6:1 = INT_AND(unique_5:1, 0x1:1)
PF = INT_EQUAL(unique_6:1, 0x0:1)
```

</details>

<details>
<summary><code>0x000000014170cb2b</code> &nbsp; <code>JMP 0x14170cb34</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
BRANCH(FUN_141715f74)
```

</details>

<details>
<summary><code>0x000000014170cb2d</code> &nbsp; <code>LEA RBX,[R14 + R15*0x1]</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_31:8 = INT_MULT(R15, 0x1:8)
unique_32:8 = INT_ADD(R14, unique_31:8)
RBX = COPY(unique_32:8)
```

</details>

<details>
<summary><code>0x000000014170cb31</code> &nbsp; <code>MOV RSI,RBP</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
RSI = COPY(RBP)
```

</details>

<details>
<summary><code>0x000000014170cb34</code> &nbsp; <code>CMP RBX,RDI</code> &nbsp; &middot; &nbsp; 10 Low P-Code ops</summary>

```text
unique_20:8 = COPY(RDI)
CF = INT_LESS(RBX, unique_20:8)
OF = INT_SBORROW(RBX, unique_20:8)
unique_21:8 = INT_SUB(RBX, unique_20:8)
SF = INT_SLESS(unique_21:8, 0x0:8)
ZF = INT_EQUAL(unique_21:8, 0x0:8)
unique_4:8 = INT_AND(unique_21:8, 0xff:8)
unique_5:1 = POPCOUNT(unique_4:8)
unique_6:1 = INT_AND(unique_5:1, 0x1:1)
PF = INT_EQUAL(unique_6:1, 0x0:1)
```

</details>

<details>
<summary><code>0x000000014170cb37</code> &nbsp; <code>JBE 0x14170caf7</code> &nbsp; &middot; &nbsp; 2 Low P-Code ops</summary>

```text
unique_33:1 = BOOL_OR(CF, ZF)
CBRANCH(FUN_141715f74, unique_33:1)
```

</details>

<details>
<summary><code>0x000000014170cb39</code> &nbsp; <code>JMP 0x14170cac5</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
BRANCH(FUN_141715f74)
```

</details>

<details>
<summary><code>0x000000014170cb3b</code> &nbsp; <code>MOV RAX,R14</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
RAX = COPY(R14)
```

</details>

<details>
<summary><code>0x000000014170cb3e</code> &nbsp; <code>JMP 0x14170cac7</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
BRANCH(FUN_141715f74)
```

</details>

<details>
<summary><code>0x000000014170cb40</code> &nbsp; <code>XOR R14D,R14D</code> &nbsp; &middot; &nbsp; 10 Low P-Code ops</summary>

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R14D = INT_XOR(R14D, R14D)
R14 = INT_ZEXT(R14D)
SF = INT_SLESS(R14D, 0x0:4)
ZF = INT_EQUAL(R14D, 0x0:4)
unique_4:4 = INT_AND(R14D, 0xff:4)
unique_5:1 = POPCOUNT(unique_4:4)
unique_6:1 = INT_AND(unique_5:1, 0x1:1)
PF = INT_EQUAL(unique_6:1, 0x0:1)
```

</details>

<details>
<summary><code>0x000000014170cb43</code> &nbsp; <code>TEST RSI,RSI</code> &nbsp; &middot; &nbsp; 9 Low P-Code ops</summary>

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_12:8 = INT_AND(RSI, RSI)
SF = INT_SLESS(unique_12:8, 0x0:8)
ZF = INT_EQUAL(unique_12:8, 0x0:8)
unique_4:8 = INT_AND(unique_12:8, 0xff:8)
unique_5:1 = POPCOUNT(unique_4:8)
unique_6:1 = INT_AND(unique_5:1, 0x1:1)
PF = INT_EQUAL(unique_6:1, 0x0:1)
```

</details>

<details>
<summary><code>0x000000014170cb46</code> &nbsp; <code>JZ 0x14170cac5</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
CBRANCH(FUN_141715f74, ZF)
```

</details>

<details>
<summary><code>0x000000014170cb4c</code> &nbsp; <code>MOV RDX,RBX</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
RDX = COPY(RBX)
```

</details>

<details>
<summary><code>0x000000014170cb4f</code> &nbsp; <code>MOV RCX,R13</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
RCX = COPY(R13)
```

</details>

<details>
<summary><code>0x000000014170cb52</code> &nbsp; <code>CALL qword ptr [RSP + 0x60]</code> &nbsp; &middot; &nbsp; 6 Low P-Code ops</summary>

```text
unique_15:8 = INT_ADD(0x60:8, RSP)
unique_16:8 = LOAD<ram>(unique_15:8)
unique_28:8 = COPY(unique_16:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE<ram>(RSP, 0x14170cb56:8)
CALLIND(unique_28:8) /* resolves to FUN_141715f74 */
```

</details>

<details>
<summary><code>0x000000014170cb56</code> &nbsp; <code>TEST EAX,EAX</code> &nbsp; &middot; &nbsp; 9 Low P-Code ops</summary>

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_29:4 = INT_AND(EAX, EAX)
SF = INT_SLESS(unique_29:4, 0x0:4)
ZF = INT_EQUAL(unique_29:4, 0x0:4)
unique_4:4 = INT_AND(unique_29:4, 0xff:4)
unique_5:1 = POPCOUNT(unique_4:4)
unique_6:1 = INT_AND(unique_5:1, 0x1:1)
PF = INT_EQUAL(unique_6:1, 0x0:1)
```

</details>

<details>
<summary><code>0x000000014170cb58</code> &nbsp; <code>CMOVNZ RBX,R14</code> &nbsp; &middot; &nbsp; 5 Low P-Code ops</summary>

```text
unique_13:1 = BOOL_NEGATE(ZF)
unique_26:8 = COPY(R14)
unique_27:1 = BOOL_NEGATE(unique_13:1)
CBRANCH(FUN_141715f74, unique_27:1)
RBX = COPY(unique_26:8)
```

</details>

<details>
<summary><code>0x000000014170cb5c</code> &nbsp; <code>MOV RAX,RBX</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
RAX = COPY(RBX)
```

</details>

<details>
<summary><code>0x000000014170cb5f</code> &nbsp; <code>JMP 0x14170cac7</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
BRANCH(FUN_141715f74)
```

</details>

</details>

## Decompiled C

```c

void * __cdecl
bsearch(void * _Key,void * _Base,size_t _NumOfElements,size_t _SizeOfElements,
       _PtFuncCompare * _PtFuncCompare)

{
  int4 iVar1;
  ulong * puVar2;
  BADSPACEBASE *in_RSP;
  undefined1 *pxVar4;
  undefined1 *pxVar3;
  uint8 uVar5;
  uint8 uVar6;
  void * pvVar7;
  void * pvVar8;
  int8 in_stack_00000028;
  undefined1 axStack_38 [56];

  pxVar4 = axStack_38;
  pvVar7 = (void *)((_NumOfElements - 1) * _SizeOfElements + (int8)_Base);
  if ((((_Base == (void *)0x0) && (_NumOfElements != 0)) || (_SizeOfElements == 0)) ||
     (in_stack_00000028 == 0)) {
    puVar2 = __doserrno();
    *(undefined4 *)puVar2 = 0x16;
    FUN_141715f74();
  }
  else if (_Base <= pvVar7) {
    do {
      uVar5 = _NumOfElements >> 1;
      if (uVar5 == 0) {
        pvVar7 = (void *)0x0;
        if (_NumOfElements == 0) {
          return 0;
        }
        iVar1 = (**(code **)(pxVar4 + 0x60))(_Key,_Base);
        if (iVar1 != 0) {
          _Base = pvVar7;
        }
        return _Base;
      }
      uVar6 = uVar5 - 1;
      if ((_NumOfElements & 1) != 0) {
        uVar6 = uVar5;
      }
      pvVar8 = (void *)(uVar6 * _SizeOfElements + (int8)_Base);
      pxVar3 = pxVar4 + -8;
      iVar1 = (**(code **)(pxVar4 + 0x60))(_Key,pvVar8);
      pxVar4 = pxVar3 + 8;
      if (iVar1 == 0) {
        return pvVar8;
      }
      if (iVar1 < 0) {
        pvVar7 = (void *)((int8)pvVar8 - _SizeOfElements);
        uVar5 = uVar6;
      }
      else {
        _Base = (void *)((int8)pvVar8 + _SizeOfElements);
      }
      _NumOfElements = uVar5;
    } while (_Base <= pvVar7);
  }
  return 0;
}
```

## High P-Code SSA graph

Operation nodes include sequence, opcode, source address, and block; varnode nodes include storage, width, and high-variable name. Edges show input slots and phi predecessor routing.

<details>
<summary>Show Mermaid SSA graph</summary>

```mermaid
flowchart LR
  vn_64["v64 · RSP · 8 bytes · pxVar4"]
  vn_84["v84 · unique_1 · 8 bytes"]
  vn_130["v130 · RDI · 8 bytes"]
  vn_149["v149 · RDI · 8 bytes · pvVar7"]
  vn_179["v179 · ZF · 1 bytes"]
  vn_181["v181 · 0x0 · 8 bytes"]
  vn_195["v195 · FUN_141715f74 · 1 bytes"]
  vn_207["v207 · ZF · 1 bytes"]
  vn_209["v209 · 0x0 · 8 bytes"]
  vn_221["v221 · FUN_141715f74 · 1 bytes"]
  vn_227["v227 · fspec:native_object_1 · 8 bytes"]
  vn_230["v230 · const:native_object_2 · 8 bytes"]
  vn_237["v237 · fspec:native_object_3 · 8 bytes"]
  vn_369["v369 · ZF · 1 bytes"]
  vn_371["v371 · 0x0 · 8 bytes"]
  vn_383["v383 · FUN_141715f74 · 1 bytes"]
  vn_405["v405 · ZF · 1 bytes"]
  vn_419["v419 · FUN_141715f74 · 1 bytes"]
  vn_449["v449 · unique_2 · 1 bytes"]
  vn_454["v454 · FUN_141715f74 · 1 bytes"]
  vn_467["v467 · RBP · 8 bytes · uVar5"]
  vn_469["v469 · 0x1 · 4 bytes"]
  vn_473["v473 · ZF · 1 bytes"]
  vn_475["v475 · 0x0 · 8 bytes"]
  vn_487["v487 · FUN_141715f74 · 1 bytes"]
  vn_499["v499 · ZF · 1 bytes"]
  vn_513["v513 · unique_1 · 8 bytes"]
  vn_526["v526 · FUN_141715f74 · 1 bytes"]
  vn_539["v539 · R14 · 8 bytes"]
  vn_558["v558 · R14 · 8 bytes · pvVar8"]
  vn_580["v580 · unique_3 · 8 bytes"]
  vn_581["v581 · 0x60 · 8 bytes"]
  vn_583["v583 · unique_4 · 8 bytes"]
  vn_584["v584 · const:native_object_2 · 8 bytes"]
  vn_588["v588 · RSP · 8 bytes · pxVar3"]
  vn_599["v599 · SF · 1 bytes"]
  vn_602["v602 · ZF · 1 bytes"]
  vn_604["v604 · 0x0 · 4 bytes"]
  vn_616["v616 · FUN_141715f74 · 1 bytes"]
  vn_620["v620 · FUN_141715f74 · 1 bytes"]
  vn_630["v630 · RDI · 8 bytes · pvVar7"]
  vn_650["v650 · FUN_141715f74 · 1 bytes"]
  vn_679["v679 · unique_5 · 1 bytes"]
  vn_682["v682 · FUN_141715f74 · 1 bytes"]
  vn_688["v688 · unique_6 · 8 bytes · _Base"]
  vn_734["v734 · ZF · 1 bytes"]
  vn_736["v736 · 0x0 · 8 bytes"]
  vn_748["v748 · FUN_141715f74 · 1 bytes"]
  vn_754["v754 · unique_3 · 8 bytes"]
  vn_755["v755 · 0x60 · 8 bytes"]
  vn_757["v757 · unique_4 · 8 bytes"]
  vn_758["v758 · const:native_object_2 · 8 bytes"]
  vn_776["v776 · ZF · 1 bytes"]
  vn_778["v778 · 0x0 · 4 bytes"]
  vn_796["v796 · FUN_141715f74 · 1 bytes"]
  vn_806["v806 · RSP · 8 bytes · pxVar4"]
  vn_808["v808 · 0x8 · 8 bytes"]
  vn_815["v815 · 0x0 · 8 bytes"]
  vn_817["v817 · RCX · 8 bytes · _Key"]
  vn_818["v818 · RDX · 8 bytes · _Base"]
  vn_819["v819 · R8 · 8 bytes · _NumOfElements"]
  vn_820["v820 · R9 · 8 bytes · _SizeOfElements"]
  vn_821["v821 · stack:0x60 · 8 bytes · _PtFuncCompare"]
  vn_822["v822 · RAX · 8 bytes · puVar2"]
  vn_856["v856 · RAX · 8 bytes"]
  vn_921["v921 · RBX · 8 bytes · _Base"]
  vn_922["v922 · iop:native_object_4 · 8 bytes"]
  vn_924["v924 · RBX · 8 bytes · _Base"]
  vn_925["v925 · iop:native_object_5 · 8 bytes"]
  vn_932["v932 · RBX · 8 bytes · _Base"]
  vn_935["v935 · RBX · 8 bytes · _Base"]
  vn_943["v943 · RBX · 8 bytes · _Base"]
  vn_954["v954 · RSP · 8 bytes · pxVar3"]
  vn_955["v955 · iop:native_object_5 · 8 bytes"]
  vn_971["v971 · RSP · 8 bytes · pxVar4"]
  vn_978["v978 · RBP · 8 bytes · uVar5"]
  vn_979["v979 · iop:native_object_5 · 8 bytes"]
  vn_1004["v1004 · RSI · 8 bytes · uVar6"]
  vn_1005["v1005 · iop:native_object_5 · 8 bytes"]
  vn_1012["v1012 · RSI · 8 bytes · uVar5"]
  vn_1015["v1015 · RSI · 8 bytes · _NumOfElements"]
  vn_1027["v1027 · RSI · 8 bytes · uVar6"]
  vn_1034["v1034 · RDI · 8 bytes · pvVar7"]
  vn_1035["v1035 · iop:native_object_5 · 8 bytes"]
  vn_1042["v1042 · RDI · 8 bytes · pvVar7"]
  vn_1045["v1045 · RDI · 8 bytes · pvVar7"]
  vn_1113["v1113 · R13 · 8 bytes · _Key"]
  vn_1114["v1114 · iop:native_object_5 · 8 bytes"]
  vn_1130["v1130 · R13 · 8 bytes · _Key"]
  vn_1164["v1164 · R14 · 8 bytes · pvVar7"]
  vn_1166["v1166 · R14 · 8 bytes · pvVar7"]
  vn_1167["v1167 · iop:native_object_4 · 8 bytes"]
  vn_1169["v1169 · R14 · 8 bytes · pvVar8"]
  vn_1170["v1170 · iop:native_object_5 · 8 bytes"]
  vn_1193["v1193 · R15 · 8 bytes · _SizeOfElements"]
  vn_1194["v1194 · iop:native_object_5 · 8 bytes"]
  vn_1210["v1210 · R15 · 8 bytes · _SizeOfElements"]
  vn_1832["v1832 · RSP · 8 bytes · in_RSP"]
  vn_1893["v1893 · 0x16 · 4 bytes"]
  vn_1902["v1902 · 0x0 · 8 bytes"]
  vn_1907["v1907 · 0x1 · 8 bytes"]
  vn_1908["v1908 · unique_7 · 8 bytes"]
  vn_1909["v1909 · 0x0 · 8 bytes"]
  vn_1913["v1913 · 0xfffffffffffffff8 · 8 bytes"]
  vn_1915["v1915 · EAX · 4 bytes · iVar1"]
  vn_1924["v1924 · 0x0 · 8 bytes"]
  vn_1927["v1927 · EAX · 4 bytes · iVar1"]
  vn_2194["v2194 · stack:0x28 · 8 bytes · in_stack_00000028"]
  vn_2196["v2196 · 0xffffffffffffffc8 · 8 bytes"]
  vn_2198["v2198 · 0x1 · 8 bytes"]
  vn_2199["v2199 · 0x1 · 8 bytes"]
  vn_2200["v2200 · 0x1 · 8 bytes"]
  vn_2201["v2201 · 0x1 · 8 bytes"]
  vn_2202["v2202 · RAX · 8 bytes"]
  vn_2203["v2203 · 0x0 · 8 bytes"]
  vn_2204["v2204 · RAX · 8 bytes"]
  vn_2205["v2205 · 0x0 · 8 bytes"]
  vn_2206["v2206 · 0x0 · 8 bytes"]
  vn_2207["v2207 · RAX · 8 bytes"]
  vn_2208["v2208 · 0x0 · 8 bytes"]
  vn_2209["v2209 · 0x0 · 8 bytes"]
  vn_2210["v2210 · 0x1 · 8 bytes"]
  vn_2211["v2211 · 0x1 · 8 bytes"]
  vn_2212["v2212 · 0x0 · 4 bytes"]
  vn_2213["v2213 · unique_8 · 8 bytes · _Base"]
  vn_2214["v2214 · unique_9 · 8 bytes · _Base"]
  vn_2215["v2215 · unique_10 · 8 bytes · uVar5"]
  vn_2216["v2216 · unique_11 · 8 bytes · _NumOfElements"]
  vn_2217["v2217 · unique_12 · 8 bytes · _NumOfElements"]
  vn_2218["v2218 · unique_13 · 8 bytes · uVar6"]
  vn_2219["v2219 · unique_14 · 8 bytes · uVar6"]
  vn_2220["v2220 · unique_15 · 8 bytes"]
  vn_2221["v2221 · unique_16 · 8 bytes"]
  vn_2222["v2222 · unique_17 · 8 bytes"]
  vn_2223["v2223 · unique_18 · 8 bytes"]
  vn_2224["v2224 · unique_19 · 8 bytes"]
  vn_2225["v2225 · unique_20 · 8 bytes"]
  vn_2226["v2226 · unique_21 · 8 bytes"]
  vn_2227["v2227 · unique_22 · 8 bytes"]
  vn_2228["v2228 · unique_23 · 8 bytes"]
  vn_2229["v2229 · unique_24 · 8 bytes"]
  vn_2230["v2230 · unique_25 · 8 bytes"]
  op_31{"op 31 · - · 0x000000014170ca91 · block 0"}
  vn_819 -->|"in 0"| op_31
  vn_2210 -->|"in 1"| op_31
  op_31 -->|out| vn_84
  op_50{"op 50 · * · 0x000000014170caa4 · block 0"}
  vn_84 -->|"in 0"| op_50
  vn_820 -->|"in 1"| op_50
  op_50 -->|out| vn_130
  op_57{"op 57 · + · 0x000000014170caa8 · block 0"}
  vn_130 -->|"in 0"| op_57
  vn_2220 -->|"in 1"| op_57
  op_57 -->|out| vn_2221
  op_68{"op 68 · == · 0x000000014170caab · block 0"}
  vn_818 -->|"in 0"| op_68
  vn_181 -->|"in 1"| op_68
  op_68 -->|out| vn_179
  op_74{"op 74 · goto · 0x000000014170caae · block 0"}
  vn_195 -->|"in 0"| op_74
  vn_179 -->|"in 1"| op_74
  op_79{"op 79 · != · 0x000000014170cab0 · block 1"}
  vn_819 -->|"in 0"| op_79
  vn_209 -->|"in 1"| op_79
  op_79 -->|out| vn_207
  op_84{"op 84 · goto · 0x000000014170cab3 · block 1"}
  vn_221 -->|"in 0"| op_84
  vn_207 -->|"in 1"| op_84
  op_86{"op 86 · call · 0x000000014170cab5 · calls __doserrno · block 4"}
  vn_227 -->|"in 0"| op_86
  op_86 -->|out| vn_822
  op_88{"op 88 · store · 0x000000014170caba · block 4"}
  vn_230 -->|"in 0"| op_88
  vn_2222 -->|"in 1"| op_88
  vn_1893 -->|"in 2"| op_88
  op_90{"op 90 · call · 0x000000014170cac0 · calls FUN_141715f74 · block 4"}
  vn_237 -->|"in 0"| op_90
  op_136{"op 136 · return · 0x000000014170cae5 · block 20"}
  vn_815 -->|"in 0"| op_136
  vn_856 -->|"in 1"| op_136
  op_141{"op 141 · == · 0x000000014170cae6 · block 2"}
  vn_820 -->|"in 0"| op_141
  vn_371 -->|"in 1"| op_141
  op_141 -->|out| vn_369
  op_146{"op 146 · goto · 0x000000014170cae9 · block 2"}
  vn_383 -->|"in 0"| op_146
  vn_369 -->|"in 1"| op_146
  op_154{"op 154 · == · 0x000000014170caeb · block 3"}
  vn_2194 -->|"in 0"| op_154
  vn_1902 -->|"in 1"| op_154
  op_154 -->|out| vn_405
  op_159{"op 159 · goto · 0x000000014170caf0 · block 3"}
  vn_419 -->|"in 0"| op_159
  vn_405 -->|"in 1"| op_159
  op_170{"op 170 · &lt;= · 0x000000014170caf5 · block 5"}
  vn_818 -->|"in 0"| op_170
  vn_149 -->|"in 1"| op_170
  op_170 -->|out| vn_449
  op_172{"op 172 · goto · 0x000000014170caf5 · block 5"}
  vn_454 -->|"in 0"| op_172
  vn_449 -->|"in 1"| op_172
  op_177{"op 177 · &gt;&gt; · 0x000000014170cafa · block 6"}
  vn_1015 -->|"in 0"| op_177
  vn_469 -->|"in 1"| op_177
  op_177 -->|out| vn_467
  op_179{"op 179 · == · 0x000000014170cafa · block 6"}
  vn_467 -->|"in 0"| op_179
  vn_475 -->|"in 1"| op_179
  op_179 -->|out| vn_473
  op_184{"op 184 · goto · 0x000000014170cafd · block 6"}
  vn_487 -->|"in 0"| op_184
  vn_473 -->|"in 1"| op_184
  op_189{"op 189 · != · 0x000000014170caff · block 12"}
  vn_1908 -->|"in 0"| op_189
  vn_1909 -->|"in 1"| op_189
  op_189 -->|out| vn_499
  op_194{"op 194 · - · 0x000000014170cb03 · block 12"}
  vn_467 -->|"in 0"| op_194
  vn_2211 -->|"in 1"| op_194
  op_194 -->|out| vn_513
  op_200{"op 200 · goto · 0x000000014170cb0a · block 12"}
  vn_526 -->|"in 0"| op_200
  vn_499 -->|"in 1"| op_200
  op_206{"op 206 · * · 0x000000014170cb11 · block 14"}
  vn_1027 -->|"in 0"| op_206
  vn_1210 -->|"in 1"| op_206
  op_206 -->|out| vn_539
  op_213{"op 213 · + · 0x000000014170cb15 · block 14"}
  vn_539 -->|"in 0"| op_213
  vn_2224 -->|"in 1"| op_213
  op_213 -->|out| vn_2225
  op_221{"op 221 · + · 0x000000014170cb1b · block 14"}
  vn_971 -->|"in 0"| op_221
  vn_581 -->|"in 1"| op_221
  vn_2198 -->|"in 2"| op_221
  op_221 -->|out| vn_580
  op_222{"op 222 · load · 0x000000014170cb1b · block 14"}
  vn_584 -->|"in 0"| op_222
  vn_2226 -->|"in 1"| op_222
  op_222 -->|out| vn_583
  op_224{"op 224 · + · 0x000000014170cb1b · block 14"}
  vn_971 -->|"in 0"| op_224
  vn_1913 -->|"in 1"| op_224
  vn_2199 -->|"in 2"| op_224
  op_224 -->|out| vn_588
  op_225{"op 225 · callind · 0x000000014170cb1b · block 14"}
  vn_583 -->|"in 0"| op_225
  vn_1130 -->|"in 1"| op_225
  vn_558 -->|"in 2"| op_225
  op_225 -->|out| vn_1915
  op_229{"op 229 · &lt; · 0x000000014170cb1f · block 14"}
  vn_1915 -->|"in 0"| op_229
  vn_2212 -->|"in 1"| op_229
  op_229 -->|out| vn_599
  op_230{"op 230 · == · 0x000000014170cb1f · block 14"}
  vn_1915 -->|"in 0"| op_230
  vn_604 -->|"in 1"| op_230
  op_230 -->|out| vn_602
  op_235{"op 235 · goto · 0x000000014170cb21 · block 14"}
  vn_616 -->|"in 0"| op_235
  vn_602 -->|"in 1"| op_235
  op_237{"op 237 · goto · 0x000000014170cb23 · block 16"}
  vn_620 -->|"in 0"| op_237
  vn_599 -->|"in 1"| op_237
  op_241{"op 241 · - · 0x000000014170cb28 · block 18"}
  vn_2229 -->|"in 0"| op_241
  vn_1193 -->|"in 1"| op_241
  op_241 -->|out| vn_2230
  op_248{"op 248 · goto · 0x000000014170cb2b · block 18"}
  vn_650 -->|"in 0"| op_248
  op_259{"op 259 · &lt;= · 0x000000014170cb37 · block 19"}
  vn_932 -->|"in 0"| op_259
  vn_1042 -->|"in 1"| op_259
  op_259 -->|out| vn_679
  op_260{"op 260 · goto · 0x000000014170cb37 · block 19"}
  vn_682 -->|"in 0"| op_260
  vn_679 -->|"in 1"| op_260
  op_263{"op 263 · + · 0x000000014170cb2d · block 17"}
  vn_2227 -->|"in 0"| op_263
  vn_1193 -->|"in 1"| op_263
  op_263 -->|out| vn_2228
  op_282{"op 282 · == · 0x000000014170cb43 · block 7"}
  vn_1015 -->|"in 0"| op_282
  vn_736 -->|"in 1"| op_282
  op_282 -->|out| vn_734
  op_287{"op 287 · goto · 0x000000014170cb46 · block 7"}
  vn_748 -->|"in 0"| op_287
  vn_734 -->|"in 1"| op_287
  op_290{"op 290 · + · 0x000000014170cb52 · block 8"}
  vn_971 -->|"in 0"| op_290
  vn_755 -->|"in 1"| op_290
  vn_2201 -->|"in 2"| op_290
  op_290 -->|out| vn_754
  op_291{"op 291 · load · 0x000000014170cb52 · block 8"}
  vn_758 -->|"in 0"| op_291
  vn_2223 -->|"in 1"| op_291
  op_291 -->|out| vn_757
  op_294{"op 294 · callind · 0x000000014170cb52 · block 8"}
  vn_757 -->|"in 0"| op_294
  vn_1130 -->|"in 1"| op_294
  vn_935 -->|"in 2"| op_294
  op_294 -->|out| vn_1927
  op_299{"op 299 · != · 0x000000014170cb56 · block 8"}
  vn_1927 -->|"in 0"| op_299
  vn_778 -->|"in 1"| op_299
  op_299 -->|out| vn_776
  op_307{"op 307 · goto · 0x000000014170cb58 · block 8"}
  vn_796 -->|"in 0"| op_307
  vn_776 -->|"in 1"| op_307
  op_312{"op 312 · + · 0x000000014170cb1b · block 14"}
  vn_954 -->|"in 0"| op_312
  vn_808 -->|"in 1"| op_312
  vn_2200 -->|"in 2"| op_312
  op_312 -->|out| vn_806
  op_330{"op 330 · copy · 0x000000014170cac7 · block 20"}
  vn_2206 -->|"in 0"| op_330
  op_330 -->|out| vn_856
  op_347{"op 347 · [] · 0x000000014170cb52 · block 8"}
  vn_935 -->|"in 0"| op_347
  vn_922 -->|"in 1"| op_347
  op_347 -->|out| vn_921
  op_348{"op 348 · [] · 0x000000014170cb1b · block 14"}
  vn_935 -->|"in 0"| op_348
  vn_925 -->|"in 1"| op_348
  op_348 -->|out| vn_924
  op_351{"op 351 · MULTIEQUAL · 0x000000014170cb34 · block 19"}
  vn_924 -->|"in 0 from block 18 / out 0 / in 0"| op_351
  vn_688 -->|"in 1 from block 17 / out 0 / in 1"| op_351
  op_351 -->|out| vn_932
  op_352{"op 352 · MULTIEQUAL · 0x000000014170caf7 · block 6"}
  vn_818 -->|"in 0 from block 5 / out 1 / in 0"| op_352
  vn_932 -->|"in 1 from block 19 / out 1 / in 1"| op_352
  op_352 -->|out| vn_935
  op_354{"op 354 · MULTIEQUAL · 0x000000014170cb5c · block 10"}
  vn_2213 -->|"in 0 from block 8 / out 0 / in 0"| op_354
  vn_2214 -->|"in 1 from block 9 / out 0 / in 1"| op_354
  op_354 -->|out| vn_943
  op_357{"op 357 · [] · 0x000000014170cb1b · block 14"}
  vn_588 -->|"in 0"| op_357
  vn_955 -->|"in 1"| op_357
  op_357 -->|out| vn_954
  op_362{"op 362 · MULTIEQUAL · 0x000000014170caf7 · block 6"}
  vn_64 -->|"in 0 from block 5 / out 1 / in 0"| op_362
  vn_806 -->|"in 1 from block 19 / out 1 / in 1"| op_362
  op_362 -->|out| vn_971
  op_364{"op 364 · [] · 0x000000014170cb1b · block 14"}
  vn_467 -->|"in 0"| op_364
  vn_979 -->|"in 1"| op_364
  op_364 -->|out| vn_978
  op_372{"op 372 · [] · 0x000000014170cb1b · block 14"}
  vn_1027 -->|"in 0"| op_372
  vn_1005 -->|"in 1"| op_372
  op_372 -->|out| vn_1004
  op_375{"op 375 · MULTIEQUAL · 0x000000014170cb34 · block 19"}
  vn_2215 -->|"in 0 from block 18 / out 0 / in 0"| op_375
  vn_978 -->|"in 1 from block 17 / out 0 / in 1"| op_375
  op_375 -->|out| vn_1012
  op_376{"op 376 · MULTIEQUAL · 0x000000014170caf7 · block 6"}
  vn_2216 -->|"in 0 from block 5 / out 1 / in 0"| op_376
  vn_2217 -->|"in 1 from block 19 / out 1 / in 1"| op_376
  op_376 -->|out| vn_1015
  op_379{"op 379 · MULTIEQUAL · 0x000000014170cb0e · block 14"}
  vn_2218 -->|"in 0 from block 12 / out 0 / in 0"| op_379
  vn_2219 -->|"in 1 from block 13 / out 0 / in 1"| op_379
  op_379 -->|out| vn_1027
  op_381{"op 381 · [] · 0x000000014170cb1b · block 14"}
  vn_1045 -->|"in 0"| op_381
  vn_1035 -->|"in 1"| op_381
  op_381 -->|out| vn_1034
  op_384{"op 384 · MULTIEQUAL · 0x000000014170cb34 · block 19"}
  vn_630 -->|"in 0 from block 18 / out 0 / in 0"| op_384
  vn_1034 -->|"in 1 from block 17 / out 0 / in 1"| op_384
  op_384 -->|out| vn_1042
  op_385{"op 385 · MULTIEQUAL · 0x000000014170caf7 · block 6"}
  vn_149 -->|"in 0 from block 5 / out 1 / in 0"| op_385
  vn_1042 -->|"in 1 from block 19 / out 1 / in 1"| op_385
  op_385 -->|out| vn_1045
  op_403{"op 403 · [] · 0x000000014170cb1b · block 14"}
  vn_1130 -->|"in 0"| op_403
  vn_1114 -->|"in 1"| op_403
  op_403 -->|out| vn_1113
  op_408{"op 408 · MULTIEQUAL · 0x000000014170caf7 · block 6"}
  vn_817 -->|"in 0 from block 5 / out 1 / in 0"| op_408
  vn_1113 -->|"in 1 from block 19 / out 1 / in 1"| op_408
  op_408 -->|out| vn_1130
  op_424{"op 424 · copy · 0x000000014170cb40 · block 7"}
  vn_1924 -->|"in 0"| op_424
  op_424 -->|out| vn_1164
  op_425{"op 425 · [] · 0x000000014170cb52 · block 8"}
  vn_1164 -->|"in 0"| op_425
  vn_1167 -->|"in 1"| op_425
  op_425 -->|out| vn_1166
  op_426{"op 426 · [] · 0x000000014170cb1b · block 14"}
  vn_558 -->|"in 0"| op_426
  vn_1170 -->|"in 1"| op_426
  op_426 -->|out| vn_1169
  op_433{"op 433 · [] · 0x000000014170cb1b · block 14"}
  vn_1210 -->|"in 0"| op_433
  vn_1194 -->|"in 1"| op_433
  op_433 -->|out| vn_1193
  op_438{"op 438 · MULTIEQUAL · 0x000000014170caf7 · block 6"}
  vn_820 -->|"in 0 from block 5 / out 1 / in 0"| op_438
  vn_1193 -->|"in 1 from block 19 / out 1 / in 1"| op_438
  op_438 -->|out| vn_1210
  op_618{"op 618 · &amp; · 0x000000014170caff · block 12"}
  vn_1015 -->|"in 0"| op_618
  vn_1907 -->|"in 1"| op_618
  op_618 -->|out| vn_1908
  op_705{"op 705 · -&gt; · 0x000000014170ca8d · block 0"}
  vn_1832 -->|"in 0"| op_705
  vn_2196 -->|"in 1"| op_705
  op_705 -->|out| vn_64
  op_706{"op 706 · copy · 0x000000014170cac7 · block 10"}
  vn_943 -->|"in 0"| op_706
  op_706 -->|out| vn_2202
  op_707{"op 707 · return · 0x000000014170cae5 · block 10"}
  vn_2203 -->|"in 0"| op_707
  vn_2202 -->|"in 1"| op_707
  op_708{"op 708 · copy · 0x000000014170cac7 · block 15"}
  vn_1169 -->|"in 0"| op_708
  op_708 -->|out| vn_2204
  op_709{"op 709 · return · 0x000000014170cae5 · block 15"}
  vn_2205 -->|"in 0"| op_709
  vn_2204 -->|"in 1"| op_709
  op_710{"op 710 · copy · 0x000000014170cac7 · block 11"}
  vn_2208 -->|"in 0"| op_710
  op_710 -->|out| vn_2207
  op_711{"op 711 · return · 0x000000014170cae5 · block 11"}
  vn_2209 -->|"in 0"| op_711
  vn_2207 -->|"in 1"| op_711
  op_712{"op 712 · copy · 0x000000014170cb58 · block 8"}
  vn_921 -->|"in 0"| op_712
  op_712 -->|out| vn_2213
  op_713{"op 713 · copy · 0x000000014170cb58 · block 9"}
  vn_1166 -->|"in 0"| op_713
  op_713 -->|out| vn_2214
  op_714{"op 714 · copy · 0x000000014170cb2b · block 18"}
  vn_1004 -->|"in 0"| op_714
  op_714 -->|out| vn_2215
  op_715{"op 715 · copy · 0x000000014170caf5 · block 5"}
  vn_819 -->|"in 0"| op_715
  op_715 -->|out| vn_2216
  op_716{"op 716 · copy · 0x000000014170cb37 · block 19"}
  vn_1012 -->|"in 0"| op_716
  op_716 -->|out| vn_2217
  op_717{"op 717 · copy · 0x000000014170cb0a · block 12"}
  vn_513 -->|"in 0"| op_717
  op_717 -->|out| vn_2218
  op_718{"op 718 · copy · 0x000000014170cb0a · block 13"}
  vn_467 -->|"in 0"| op_718
  op_718 -->|out| vn_2219
  op_719{"op 719 · (cast) · 0x000000014170caa8 · block 0"}
  vn_818 -->|"in 0"| op_719
  op_719 -->|out| vn_2220
  op_720{"op 720 · (cast) · 0x000000014170caa8 · block 0"}
  vn_2221 -->|"in 0"| op_720
  op_720 -->|out| vn_149
  op_721{"op 721 · (cast) · 0x000000014170caba · block 4"}
  vn_822 -->|"in 0"| op_721
  op_721 -->|out| vn_2222
  op_722{"op 722 · (cast) · 0x000000014170cb52 · block 8"}
  vn_754 -->|"in 0"| op_722
  op_722 -->|out| vn_2223
  op_723{"op 723 · (cast) · 0x000000014170cb15 · block 14"}
  vn_935 -->|"in 0"| op_723
  op_723 -->|out| vn_2224
  op_724{"op 724 · (cast) · 0x000000014170cb15 · block 14"}
  vn_2225 -->|"in 0"| op_724
  op_724 -->|out| vn_558
  op_725{"op 725 · (cast) · 0x000000014170cb1b · block 14"}
  vn_580 -->|"in 0"| op_725
  op_725 -->|out| vn_2226
  op_726{"op 726 · (cast) · 0x000000014170cb2d · block 17"}
  vn_1169 -->|"in 0"| op_726
  op_726 -->|out| vn_2227
  op_727{"op 727 · (cast) · 0x000000014170cb2d · block 17"}
  vn_2228 -->|"in 0"| op_727
  op_727 -->|out| vn_688
  op_728{"op 728 · (cast) · 0x000000014170cb28 · block 18"}
  vn_1169 -->|"in 0"| op_728
  op_728 -->|out| vn_2229
  op_729{"op 729 · (cast) · 0x000000014170cb28 · block 18"}
  vn_2230 -->|"in 0"| op_729
  op_729 -->|out| vn_630
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_64 varnode
  class vn_84 varnode
  class vn_130 varnode
  class vn_149 varnode
  class vn_179 varnode
  class vn_181 varnode
  class vn_195 varnode
  class vn_207 varnode
  class vn_209 varnode
  class vn_221 varnode
  class vn_227 varnode
  class vn_230 varnode
  class vn_237 varnode
  class vn_369 varnode
  class vn_371 varnode
  class vn_383 varnode
  class vn_405 varnode
  class vn_419 varnode
  class vn_449 varnode
  class vn_454 varnode
  class vn_467 varnode
  class vn_469 varnode
  class vn_473 varnode
  class vn_475 varnode
  class vn_487 varnode
  class vn_499 varnode
  class vn_513 varnode
  class vn_526 varnode
  class vn_539 varnode
  class vn_558 varnode
  class vn_580 varnode
  class vn_581 varnode
  class vn_583 varnode
  class vn_584 varnode
  class vn_588 varnode
  class vn_599 varnode
  class vn_602 varnode
  class vn_604 varnode
  class vn_616 varnode
  class vn_620 varnode
  class vn_630 varnode
  class vn_650 varnode
  class vn_679 varnode
  class vn_682 varnode
  class vn_688 varnode
  class vn_734 varnode
  class vn_736 varnode
  class vn_748 varnode
  class vn_754 varnode
  class vn_755 varnode
  class vn_757 varnode
  class vn_758 varnode
  class vn_776 varnode
  class vn_778 varnode
  class vn_796 varnode
  class vn_806 varnode
  class vn_808 varnode
  class vn_815 varnode
  class vn_817 varnode
  class vn_818 varnode
  class vn_819 varnode
  class vn_820 varnode
  class vn_821 varnode
  class vn_822 varnode
  class vn_856 varnode
  class vn_921 varnode
  class vn_922 varnode
  class vn_924 varnode
  class vn_925 varnode
  class vn_932 varnode
  class vn_935 varnode
  class vn_943 varnode
  class vn_954 varnode
  class vn_955 varnode
  class vn_971 varnode
  class vn_978 varnode
  class vn_979 varnode
  class vn_1004 varnode
  class vn_1005 varnode
  class vn_1012 varnode
  class vn_1015 varnode
  class vn_1027 varnode
  class vn_1034 varnode
  class vn_1035 varnode
  class vn_1042 varnode
  class vn_1045 varnode
  class vn_1113 varnode
  class vn_1114 varnode
  class vn_1130 varnode
  class vn_1164 varnode
  class vn_1166 varnode
  class vn_1167 varnode
  class vn_1169 varnode
  class vn_1170 varnode
  class vn_1193 varnode
  class vn_1194 varnode
  class vn_1210 varnode
  class vn_1832 varnode
  class vn_1893 varnode
  class vn_1902 varnode
  class vn_1907 varnode
  class vn_1908 varnode
  class vn_1909 varnode
  class vn_1913 varnode
  class vn_1915 varnode
  class vn_1924 varnode
  class vn_1927 varnode
  class vn_2194 varnode
  class vn_2196 varnode
  class vn_2198 varnode
  class vn_2199 varnode
  class vn_2200 varnode
  class vn_2201 varnode
  class vn_2202 varnode
  class vn_2203 varnode
  class vn_2204 varnode
  class vn_2205 varnode
  class vn_2206 varnode
  class vn_2207 varnode
  class vn_2208 varnode
  class vn_2209 varnode
  class vn_2210 varnode
  class vn_2211 varnode
  class vn_2212 varnode
  class vn_2213 varnode
  class vn_2214 varnode
  class vn_2215 varnode
  class vn_2216 varnode
  class vn_2217 varnode
  class vn_2218 varnode
  class vn_2219 varnode
  class vn_2220 varnode
  class vn_2221 varnode
  class vn_2222 varnode
  class vn_2223 varnode
  class vn_2224 varnode
  class vn_2225 varnode
  class vn_2226 varnode
  class vn_2227 varnode
  class vn_2228 varnode
  class vn_2229 varnode
  class vn_2230 varnode
  class op_31 operation
  class op_50 operation
  class op_57 operation
  class op_68 operation
  class op_74 operation
  class op_79 operation
  class op_84 operation
  class op_86 operation
  class op_88 operation
  class op_90 operation
  class op_136 operation
  class op_141 operation
  class op_146 operation
  class op_154 operation
  class op_159 operation
  class op_170 operation
  class op_172 operation
  class op_177 operation
  class op_179 operation
  class op_184 operation
  class op_189 operation
  class op_194 operation
  class op_200 operation
  class op_206 operation
  class op_213 operation
  class op_221 operation
  class op_222 operation
  class op_224 operation
  class op_225 operation
  class op_229 operation
  class op_230 operation
  class op_235 operation
  class op_237 operation
  class op_241 operation
  class op_248 operation
  class op_259 operation
  class op_260 operation
  class op_263 operation
  class op_282 operation
  class op_287 operation
  class op_290 operation
  class op_291 operation
  class op_294 operation
  class op_299 operation
  class op_307 operation
  class op_312 operation
  class op_330 operation
  class op_347 operation
  class op_348 operation
  class op_351 operation
  class op_352 operation
  class op_354 operation
  class op_357 operation
  class op_362 operation
  class op_364 operation
  class op_372 operation
  class op_375 operation
  class op_376 operation
  class op_379 operation
  class op_381 operation
  class op_384 operation
  class op_385 operation
  class op_403 operation
  class op_408 operation
  class op_424 operation
  class op_425 operation
  class op_426 operation
  class op_433 operation
  class op_438 operation
  class op_618 operation
  class op_705 operation
  class op_706 operation
  class op_707 operation
  class op_708 operation
  class op_709 operation
  class op_710 operation
  class op_711 operation
  class op_712 operation
  class op_713 operation
  class op_714 operation
  class op_715 operation
  class op_716 operation
  class op_717 operation
  class op_718 operation
  class op_719 operation
  class op_720 operation
  class op_721 operation
  class op_722 operation
  class op_723 operation
  class op_724 operation
  class op_725 operation
  class op_726 operation
  class op_727 operation
  class op_728 operation
  class op_729 operation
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
    <return_type varref="0x358">
      <type color="0x2" id="0xeb85233ac29a7283">void *</type>
      <syntax></syntax>
      <syntax></syntax>
    </return_type>
    <syntax> </syntax>
    <syntax color="0x0">__cdecl</syntax>
    <break indent="0"/>
    <funcname color="0x3">bsearch</funcname>
    <syntax></syntax>
    <syntax open="234">(</syntax>
    <syntax></syntax>
    <vardecl symref="0x4000000000000000">
      <type color="0x2" id="0xeb85233ac29a7283">void *</type>
      <syntax> </syntax>
      <variable color="0x6">_Key</variable>
    </vardecl>
    <syntax></syntax>
    <syntax>,</syntax>
    <syntax></syntax>
    <vardecl symref="0x4000000000000001">
      <type color="0x2" id="0xeb85233ac29a7283">void *</type>
      <syntax> </syntax>
      <variable color="0x6">_Base</variable>
    </vardecl>
    <syntax></syntax>
    <syntax>,</syntax>
    <syntax></syntax>
    <vardecl symref="0x4000000000000002">
      <type color="0x2" id="0xc085d8972fcea1df">size_t</type>
      <syntax> </syntax>
      <variable color="0x6">_NumOfElements</variable>
    </vardecl>
    <syntax></syntax>
    <syntax>,</syntax>
    <syntax></syntax>
    <vardecl symref="0x4000000000000003">
      <type color="0x2" id="0xc085d8972fcea1df">size_t</type>
      <syntax> </syntax>
      <variable color="0x6">_SizeOfElements</variable>
    </vardecl>
    <syntax></syntax>
    <syntax>,</syntax>
    <break indent="7"/>
    <vardecl symref="0x4000000000000004">
      <type color="0x2" id="0xe41c4fa700807f37">_PtFuncCompare *</type>
      <syntax> </syntax>
      <variable color="0x6">_PtFuncCompare</variable>
    </vardecl>
    <syntax></syntax>
    <syntax close="234">)</syntax>
  </funcproto>
  <break indent="0"/>
  <syntax></syntax>
  <break indent="0"/>
  <syntax>{</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000014">
    <type color="0x2" id="0xc000fe2ec290219f">int4</type>
    <syntax> </syntax>
    <variable color="0x4">iVar1</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000015">
    <type color="0x2" id="0xd0756c6f90327283">ulong *</type>
    <syntax> </syntax>
    <variable color="0x4">puVar2</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000016">
    <type color="0x2">BADSPACEBASE</type>
    <syntax> </syntax>
    <op>*</op>
    <syntax></syntax>
    <variable color="0x4">in_RSP</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000018">
    <type color="0x2" id="0xf56e6b6d9089e9a9">undefined1</type>
    <syntax> </syntax>
    <op>*</op>
    <syntax></syntax>
    <variable color="0x4">pxVar4</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000017">
    <type color="0x2" id="0xf56e6b6d9089e9a9">undefined1</type>
    <syntax> </syntax>
    <op>*</op>
    <syntax></syntax>
    <variable color="0x4">pxVar3</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000019">
    <type color="0x2" id="0xc0008520c2902193">uint8</type>
    <syntax> </syntax>
    <variable color="0x4">uVar5</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x400000000000001a">
    <type color="0x2" id="0xc0008520c2902193">uint8</type>
    <syntax> </syntax>
    <variable color="0x4">uVar6</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x400000000000001b">
    <type color="0x2" id="0xeb85233ac29a7283">void *</type>
    <syntax> </syntax>
    <variable color="0x4">pvVar7</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x400000000000001c">
    <type color="0x2" id="0xeb85233ac29a7283">void *</type>
    <syntax> </syntax>
    <variable color="0x4">pvVar8</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x400000000000001d">
    <type color="0x2" id="0xc000fe2ec2902193">int8</type>
    <syntax> </syntax>
    <variable color="0x4">in_stack_00000028</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000013">
    <type color="0x2" id="0xf56e6b6d9089e9a9">undefined1</type>
    <syntax> </syntax>
    <variable color="0x4">axStack_38</variable>
    <syntax> </syntax>
    <syntax open="272">[</syntax>
    <syntax></syntax>
    <syntax color="0x5">56</syntax>
    <syntax></syntax>
    <syntax close="272">]</syntax>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <block blockref="0">
    <block blockref="0">
      <block blockref="0">
        <block blockref="0">
          <block blockref="0">
            <syntax></syntax>
            <break indent="2"/>
            <statement opref="0x2c1">
              <variable color="0x4" varref="0x40" opref="0x2c1">pxVar4</variable>
              <syntax> </syntax>
              <op opref="0x2c1">=</op>
              <syntax> </syntax>
              <variable color="0x4" opref="0x2c1">axStack_38</variable>
            </statement>
            <syntax></syntax>
            <syntax>;</syntax>
            <break indent="2"/>
            <statement opref="0x2d0">
              <variable color="0x4" varref="0x95" opref="0x2d0">pvVar7</variable>
              <syntax> </syntax>
              <op opref="0x2d0">=</op>
              <syntax> </syntax>
              <syntax open="283">(</syntax>
              <syntax></syntax>
              <type color="0x2" id="0xeb85233ac29a7283">void *</type>
              <syntax></syntax>
              <syntax></syntax>
              <syntax></syntax>
              <syntax close="283">)</syntax>
              <syntax></syntax>
              <syntax open="285">(</syntax>
              <syntax></syntax>
              <syntax open="287">(</syntax>
              <syntax></syntax>
              <variable color="0x6" varref="0x333" opref="0x1f">_NumOfElements</variable>
              <syntax> </syntax>
              <op opref="0x1f">-</op>
              <syntax> </syntax>
              <variable color="0x5" varref="0x8a2" opref="0x1f">1</variable>
              <syntax></syntax>
              <syntax close="287">)</syntax>
              <syntax> </syntax>
              <op opref="0x32">*</op>
              <syntax> </syntax>
              <variable color="0x6" varref="0x334" opref="0x32">_SizeOfElements</variable>
              <syntax> </syntax>
              <op opref="0x39">+</op>
              <syntax> </syntax>
              <syntax open="289">(</syntax>
              <syntax></syntax>
              <type color="0x2" id="0xc000fe2ec2902193">int8</type>
              <syntax></syntax>
              <syntax></syntax>
              <syntax></syntax>
              <syntax close="289">)</syntax>
              <syntax></syntax>
              <variable color="0x6" varref="0x332" opref="0x2cf">_Base</variable>
              <syntax></syntax>
              <syntax close="285">)</syntax>
            </statement>
            <syntax></syntax>
            <syntax>;</syntax>
          </block>
        </block>
      </block>
      <break indent="2"/>
      <op color="0x0" opref="0x9f">if</op>
      <syntax> </syntax>
      <syntax open="291">(</syntax>
      <syntax></syntax>
      <syntax open="292">(</syntax>
      <syntax></syntax>
      <syntax open="293">(</syntax>
      <syntax></syntax>
      <syntax open="294">(</syntax>
      <syntax></syntax>
      <variable color="0x6" varref="0x332" opref="0x44">_Base</variable>
      <syntax> </syntax>
      <op opref="0x44">==</op>
      <syntax> </syntax>
      <syntax open="297">(</syntax>
      <syntax></syntax>
      <type color="0x2" id="0xeb85233ac29a7283">void *</type>
      <syntax></syntax>
      <syntax></syntax>
      <syntax></syntax>
      <syntax close="297">)</syntax>
      <syntax></syntax>
      <variable color="0x5" varref="0xb5" opref="0x44">0x0</variable>
      <syntax></syntax>
      <syntax close="294">)</syntax>
      <syntax> </syntax>
      <op>&amp;&amp;</op>
      <syntax> </syntax>
      <syntax open="299">(</syntax>
      <syntax></syntax>
      <statement opref="0x54">
        <variable color="0x6" varref="0x333" opref="0x4f">_NumOfElements</variable>
        <syntax> </syntax>
        <op opref="0x4f">!=</op>
        <syntax> </syntax>
        <variable color="0x5" varref="0xd1" opref="0x4f">0</variable>
      </statement>
      <syntax></syntax>
      <syntax close="299">)</syntax>
      <syntax></syntax>
      <syntax close="293">)</syntax>
      <syntax> </syntax>
      <op>||</op>
      <syntax> </syntax>
      <syntax open="303">(</syntax>
      <syntax></syntax>
      <statement opref="0x92">
        <variable color="0x6" varref="0x334" opref="0x8d">_SizeOfElements</variable>
        <syntax> </syntax>
        <op opref="0x8d">==</op>
        <syntax> </syntax>
        <variable color="0x5" varref="0x173" opref="0x8d">0</variable>
      </statement>
      <syntax></syntax>
      <syntax close="303">)</syntax>
      <syntax></syntax>
      <syntax close="292">)</syntax>
      <syntax> </syntax>
      <op>||</op>
      <break indent="5"/>
      <syntax open="307">(</syntax>
      <syntax></syntax>
      <statement opref="0x9f">
        <variable color="0x4" varref="0x892" opref="0x9a">in_stack_00000028</variable>
        <syntax> </syntax>
        <op opref="0x9a">==</op>
        <syntax> </syntax>
        <variable color="0x5" varref="0x76e" opref="0x9a">0</variable>
      </statement>
      <syntax></syntax>
      <syntax close="307">)</syntax>
      <syntax></syntax>
      <syntax close="291">)</syntax>
      <syntax> </syntax>
      <syntax>{</syntax>
      <block blockref="4">
        <break indent="4"/>
        <statement opref="0x56">
          <variable color="0x4" varref="0x336" opref="0x56">puVar2</variable>
          <syntax> </syntax>
          <op opref="0x56">=</op>
          <syntax> </syntax>
          <funcname color="0x3" opref="0x56">__doserrno</funcname>
          <syntax></syntax>
          <syntax open="316">(</syntax>
          <syntax></syntax>
          <syntax close="316">)</syntax>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0x58">
          <op opref="0x58">*</op>
          <syntax></syntax>
          <syntax open="321">(</syntax>
          <syntax></syntax>
          <type color="0x2" id="0xf56e6b6d6e221707">undefined4</type>
          <syntax> </syntax>
          <op>*</op>
          <syntax></syntax>
          <syntax></syntax>
          <syntax></syntax>
          <syntax close="321">)</syntax>
          <syntax></syntax>
          <variable color="0x4" varref="0x336" opref="0x2d1">puVar2</variable>
          <syntax> </syntax>
          <op opref="0x58">=</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x765" opref="0x58">0x16</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0x5a">
          <funcname color="0x3" opref="0x5a">FUN_141715f74</funcname>
          <syntax></syntax>
          <syntax open="326">(</syntax>
          <syntax></syntax>
          <syntax close="326">)</syntax>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
      </block>
      <break indent="2"/>
      <syntax>}</syntax>
      <break indent="2"/>
      <syntax color="0x0">else</syntax>
      <block blockref="5">
        <syntax> </syntax>
        <op color="0x0" opref="0xac">if</op>
        <syntax> </syntax>
        <syntax open="328">(</syntax>
        <syntax></syntax>
        <variable color="0x6" varref="0x332" opref="0xaa">_Base</variable>
        <syntax> </syntax>
        <op opref="0xaa">&lt;=</op>
        <syntax> </syntax>
        <variable color="0x4" varref="0x95" opref="0xaa">pvVar7</variable>
        <syntax></syntax>
        <syntax close="328">)</syntax>
        <syntax> </syntax>
        <syntax>{</syntax>
        <block blockref="6">
          <break indent="4"/>
          <syntax color="0x0">do</syntax>
          <syntax> </syntax>
          <syntax>{</syntax>
          <block blockref="6">
            <block blockref="6">
              <block blockref="6">
                <break indent="6"/>
                <statement opref="0xb1">
                  <variable color="0x4" varref="0x1d3" opref="0xb1">uVar5</variable>
                  <syntax> </syntax>
                  <op opref="0xb1">=</op>
                  <syntax> </syntax>
                  <variable color="0x6" varref="0x3f7" opref="0xb1">_NumOfElements</variable>
                  <syntax> </syntax>
                  <op opref="0xb1">&gt;&gt;</op>
                  <syntax> </syntax>
                  <variable color="0x5" varref="0x1d5" opref="0xb1">1</variable>
                </statement>
                <syntax></syntax>
                <syntax>;</syntax>
                <break indent="6"/>
                <op color="0x0" opref="0xb8">if</op>
                <syntax> </syntax>
                <syntax open="339">(</syntax>
                <syntax></syntax>
                <variable color="0x4" varref="0x1d3" opref="0xb3">uVar5</variable>
                <syntax> </syntax>
                <op opref="0xb3">==</op>
                <syntax> </syntax>
                <variable color="0x5" varref="0x1db" opref="0xb3">0</variable>
                <syntax></syntax>
                <syntax close="339">)</syntax>
                <syntax> </syntax>
                <syntax>{</syntax>
                <block blockref="7">
                  <break indent="8"/>
                  <statement opref="0x1a8">
                    <variable color="0x4" varref="0x48c" opref="0x1a8">pvVar7</variable>
                    <syntax> </syntax>
                    <op opref="0x1a8">=</op>
                    <syntax> </syntax>
                    <syntax open="346">(</syntax>
                    <syntax></syntax>
                    <type color="0x2" id="0xeb85233ac29a7283">void *</type>
                    <syntax></syntax>
                    <syntax></syntax>
                    <syntax></syntax>
                    <syntax close="346">)</syntax>
                    <syntax></syntax>
                    <variable color="0x5" varref="0x784" opref="0x1a8">0x0</variable>
                  </statement>
                  <syntax></syntax>
                  <syntax>;</syntax>
                  <break indent="8"/>
                  <op color="0x0" opref="0x11f">if</op>
                  <syntax> </syntax>
                  <syntax open="348">(</syntax>
                  <syntax></syntax>
                  <variable color="0x6" varref="0x3f7" opref="0x11a">_NumOfElements</variable>
                  <syntax> </syntax>
                  <op opref="0x11a">==</op>
                  <syntax> </syntax>
                  <variable color="0x5" varref="0x2e0" opref="0x11a">0</variable>
                  <syntax></syntax>
                  <syntax close="348">)</syntax>
                  <syntax> </syntax>
                  <syntax>{</syntax>
                  <block blockref="11">
                    <break indent="10"/>
                    <statement opref="0x2c7">
                      <op color="0x0" opref="0x2c7">return</op>
                      <syntax> </syntax>
                      <variable color="0x5" varref="0x8a0" opref="0x2c6">0</variable>
                    </statement>
                    <syntax></syntax>
                    <syntax>;</syntax>
                  </block>
                  <break indent="8"/>
                  <syntax>}</syntax>
                  <block blockref="8">
                    <block blockref="8">
                      <break indent="8"/>
                      <statement opref="0x126">
                        <variable color="0x4" varref="0x787" opref="0x126">iVar1</variable>
                        <syntax> </syntax>
                        <op opref="0x126">=</op>
                        <syntax> </syntax>
                        <syntax open="358">(</syntax>
                        <syntax></syntax>
                        <op opref="0x126">*</op>
                        <syntax></syntax>
                        <op opref="0x123">*</op>
                        <syntax></syntax>
                        <syntax open="361">(</syntax>
                        <syntax></syntax>
                        <type color="0x2" id="0xc0000085c891cf65">code</type>
                        <syntax> </syntax>
                        <op>*</op>
                        <syntax></syntax>
                        <op>*</op>
                        <syntax></syntax>
                        <syntax></syntax>
                        <syntax></syntax>
                        <syntax close="361">)</syntax>
                        <syntax></syntax>
                        <syntax open="365">(</syntax>
                        <syntax></syntax>
                        <variable color="0x4" varref="0x3cb" opref="0x122">pxVar4</variable>
                        <syntax> </syntax>
                        <op opref="0x122">+</op>
                        <syntax> </syntax>
                        <variable color="0x5" varref="0x2f3" opref="0x122">0x60</variable>
                        <syntax></syntax>
                        <syntax close="365">)</syntax>
                        <syntax></syntax>
                        <syntax close="358">)</syntax>
                        <syntax></syntax>
                        <syntax open="366">(</syntax>
                        <syntax></syntax>
                        <variable color="0x6" varref="0x46a" opref="0x126">_Key</variable>
                        <syntax></syntax>
                        <op opref="0x126">,</op>
                        <syntax></syntax>
                        <variable color="0x6" varref="0x3a7" opref="0x126">_Base</variable>
                        <syntax></syntax>
                        <syntax close="366">)</syntax>
                      </statement>
                      <syntax></syntax>
                      <syntax>;</syntax>
                      <break indent="8"/>
                      <op color="0x0" opref="0x133">if</op>
                      <syntax> </syntax>
                      <syntax open="368">(</syntax>
                      <syntax></syntax>
                      <variable color="0x4" varref="0x787" opref="0x12b">iVar1</variable>
                      <syntax> </syntax>
                      <op opref="0x12b">!=</op>
                      <syntax> </syntax>
                      <variable color="0x5" varref="0x30a" opref="0x12b">0</variable>
                      <syntax></syntax>
                      <syntax close="368">)</syntax>
                      <syntax> </syntax>
                      <syntax>{</syntax>
                      <block blockref="9">
                        <break indent="10"/>
                        <statement opref="0x2c9">
                        <variable color="0x6" varref="0x8a6" opref="0x2c9">_Base</variable>
                        <syntax> </syntax>
                        <op opref="0x2c9">=</op>
                        <syntax> </syntax>
                        <variable color="0x4" varref="0x48e" opref="0x2c9">pvVar7</variable>
                        </statement>
                        <syntax></syntax>
                        <syntax>;</syntax>
                      </block>
                      <break indent="8"/>
                      <syntax>}</syntax>
                    </block>
                    <block blockref="10">
                      <break indent="8"/>
                      <statement opref="0x2c3">
                        <op color="0x0" opref="0x2c3">return</op>
                        <syntax> </syntax>
                        <variable color="0x6" varref="0x3af" opref="0x2c2">_Base</variable>
                      </statement>
                      <syntax></syntax>
                      <syntax>;</syntax>
                    </block>
                  </block>
                </block>
                <break indent="6"/>
                <syntax>}</syntax>
              </block>
              <block blockref="12">
                <block blockref="12">
                  <break indent="6"/>
                  <statement opref="0x2cd">
                    <variable color="0x4" varref="0x8aa" opref="0x2cd">uVar6</variable>
                    <syntax> </syntax>
                    <op opref="0x2cd">=</op>
                    <syntax> </syntax>
                    <variable color="0x4" varref="0x1d3" opref="0xc2">uVar5</variable>
                    <syntax> </syntax>
                    <op opref="0xc2">-</op>
                    <syntax> </syntax>
                    <variable color="0x5" varref="0x8a3" opref="0xc2">1</variable>
                  </statement>
                  <syntax></syntax>
                  <syntax>;</syntax>
                  <break indent="6"/>
                  <op color="0x0" opref="0xc8">if</op>
                  <syntax> </syntax>
                  <syntax open="381">(</syntax>
                  <syntax></syntax>
                  <syntax open="383">(</syntax>
                  <syntax></syntax>
                  <variable color="0x6" varref="0x3f7" opref="0x26a">_NumOfElements</variable>
                  <syntax> </syntax>
                  <op opref="0x26a">&amp;</op>
                  <syntax> </syntax>
                  <variable color="0x5" varref="0x773" opref="0x26a">1</variable>
                  <syntax></syntax>
                  <syntax close="383">)</syntax>
                  <syntax> </syntax>
                  <op opref="0xbd">!=</op>
                  <syntax> </syntax>
                  <variable color="0x5" varref="0x775" opref="0xbd">0</variable>
                  <syntax></syntax>
                  <syntax close="381">)</syntax>
                  <syntax> </syntax>
                  <syntax>{</syntax>
                  <block blockref="13">
                    <break indent="8"/>
                    <statement opref="0x2ce">
                      <variable color="0x4" varref="0x8ab" opref="0x2ce">uVar6</variable>
                      <syntax> </syntax>
                      <op opref="0x2ce">=</op>
                      <syntax> </syntax>
                      <variable color="0x4" varref="0x1d3" opref="0x2ce">uVar5</variable>
                    </statement>
                    <syntax></syntax>
                    <syntax>;</syntax>
                  </block>
                  <break indent="6"/>
                  <syntax>}</syntax>
                </block>
                <block blockref="14">
                  <break indent="6"/>
                  <statement opref="0x2d4">
                    <variable color="0x4" varref="0x22e" opref="0x2d4">pvVar8</variable>
                    <syntax> </syntax>
                    <op opref="0x2d4">=</op>
                    <syntax> </syntax>
                    <syntax open="392">(</syntax>
                    <syntax></syntax>
                    <type color="0x2" id="0xeb85233ac29a7283">void *</type>
                    <syntax></syntax>
                    <syntax></syntax>
                    <syntax></syntax>
                    <syntax close="392">)</syntax>
                    <syntax></syntax>
                    <syntax open="394">(</syntax>
                    <syntax></syntax>
                    <variable color="0x4" varref="0x403" opref="0xce">uVar6</variable>
                    <syntax> </syntax>
                    <op opref="0xce">*</op>
                    <syntax> </syntax>
                    <variable color="0x6" varref="0x4ba" opref="0xce">_SizeOfElements</variable>
                    <syntax> </syntax>
                    <op opref="0xd5">+</op>
                    <syntax> </syntax>
                    <syntax open="397">(</syntax>
                    <syntax></syntax>
                    <type color="0x2" id="0xc000fe2ec2902193">int8</type>
                    <syntax></syntax>
                    <syntax></syntax>
                    <syntax></syntax>
                    <syntax close="397">)</syntax>
                    <syntax></syntax>
                    <variable color="0x6" varref="0x3a7" opref="0x2d3">_Base</variable>
                    <syntax></syntax>
                    <syntax close="394">)</syntax>
                  </statement>
                  <syntax></syntax>
                  <syntax>;</syntax>
                  <break indent="6"/>
                  <statement opref="0xe0">
                    <variable color="0x4" varref="0x24c" opref="0xe0">pxVar3</variable>
                    <syntax> </syntax>
                    <op opref="0xe0">=</op>
                    <syntax> </syntax>
                    <variable color="0x4" varref="0x3cb" opref="0xe0">pxVar4</variable>
                    <syntax> </syntax>
                    <op opref="0xe0">+</op>
                    <syntax> </syntax>
                    <variable color="0x5" varref="0x779" opref="0xe0">-8</variable>
                  </statement>
                  <syntax></syntax>
                  <syntax>;</syntax>
                  <break indent="6"/>
                  <statement opref="0xe1">
                    <variable color="0x4" varref="0x77b" opref="0xe1">iVar1</variable>
                    <syntax> </syntax>
                    <op opref="0xe1">=</op>
                    <syntax> </syntax>
                    <syntax open="405">(</syntax>
                    <syntax></syntax>
                    <op opref="0xe1">*</op>
                    <syntax></syntax>
                    <op opref="0xde">*</op>
                    <syntax></syntax>
                    <syntax open="408">(</syntax>
                    <syntax></syntax>
                    <type color="0x2" id="0xc0000085c891cf65">code</type>
                    <syntax> </syntax>
                    <op>*</op>
                    <syntax></syntax>
                    <op>*</op>
                    <syntax></syntax>
                    <syntax></syntax>
                    <syntax></syntax>
                    <syntax close="408">)</syntax>
                    <syntax></syntax>
                    <syntax open="412">(</syntax>
                    <syntax></syntax>
                    <variable color="0x4" varref="0x3cb" opref="0xdd">pxVar4</variable>
                    <syntax> </syntax>
                    <op opref="0xdd">+</op>
                    <syntax> </syntax>
                    <variable color="0x5" varref="0x245" opref="0xdd">0x60</variable>
                    <syntax></syntax>
                    <syntax close="412">)</syntax>
                    <syntax></syntax>
                    <syntax close="405">)</syntax>
                    <syntax></syntax>
                    <syntax open="413">(</syntax>
                    <syntax></syntax>
                    <variable color="0x6" varref="0x46a" opref="0xe1">_Key</variable>
                    <syntax></syntax>
                    <op opref="0xe1">,</op>
                    <syntax></syntax>
                    <variable color="0x4" varref="0x22e" opref="0xe1">pvVar8</variable>
                    <syntax></syntax>
                    <syntax close="413">)</syntax>
                  </statement>
                  <syntax></syntax>
                  <syntax>;</syntax>
                  <break indent="6"/>
                  <statement opref="0x138">
                    <variable color="0x4" varref="0x326" opref="0x138">pxVar4</variable>
                    <syntax> </syntax>
                    <op opref="0x138">=</op>
                    <syntax> </syntax>
                    <variable color="0x4" varref="0x3ba" opref="0x138">pxVar3</variable>
                    <syntax> </syntax>
                    <op opref="0x138">+</op>
                    <syntax> </syntax>
                    <variable color="0x5" varref="0x328" opref="0x138">8</variable>
                  </statement>
                  <syntax></syntax>
                  <syntax>;</syntax>
                </block>
              </block>
              <break indent="6"/>
              <op color="0x0" opref="0xeb">if</op>
              <syntax> </syntax>
              <syntax open="418">(</syntax>
              <syntax></syntax>
              <variable color="0x4" varref="0x77b" opref="0xe6">iVar1</variable>
              <syntax> </syntax>
              <op opref="0xe6">==</op>
              <syntax> </syntax>
              <variable color="0x5" varref="0x25c" opref="0xe6">0</variable>
              <syntax></syntax>
              <syntax close="418">)</syntax>
              <syntax> </syntax>
              <syntax>{</syntax>
              <block blockref="15">
                <break indent="8"/>
                <statement opref="0x2c5">
                  <op color="0x0" opref="0x2c5">return</op>
                  <syntax> </syntax>
                  <variable color="0x4" varref="0x491" opref="0x2c4">pvVar8</variable>
                </statement>
                <syntax></syntax>
                <syntax>;</syntax>
              </block>
              <break indent="6"/>
              <syntax>}</syntax>
            </block>
            <block blockref="16">
              <block blockref="16">
                <break indent="6"/>
                <op color="0x0" opref="0xed">if</op>
                <syntax> </syntax>
                <syntax open="425">(</syntax>
                <syntax></syntax>
                <variable color="0x4" varref="0x77b" opref="0xe5">iVar1</variable>
                <syntax> </syntax>
                <op opref="0xe5">&lt;</op>
                <syntax> </syntax>
                <variable color="0x5" varref="0x8a4" opref="0xe5">0</variable>
                <syntax></syntax>
                <syntax close="425">)</syntax>
                <syntax> </syntax>
                <syntax>{</syntax>
                <block blockref="18">
                  <break indent="8"/>
                  <statement opref="0x2d9">
                    <variable color="0x4" varref="0x276" opref="0x2d9">pvVar7</variable>
                    <syntax> </syntax>
                    <op opref="0x2d9">=</op>
                    <syntax> </syntax>
                    <syntax open="432">(</syntax>
                    <syntax></syntax>
                    <type color="0x2" id="0xeb85233ac29a7283">void *</type>
                    <syntax></syntax>
                    <syntax></syntax>
                    <syntax></syntax>
                    <syntax close="432">)</syntax>
                    <syntax></syntax>
                    <syntax open="434">(</syntax>
                    <syntax></syntax>
                    <syntax open="436">(</syntax>
                    <syntax></syntax>
                    <type color="0x2" id="0xc000fe2ec2902193">int8</type>
                    <syntax></syntax>
                    <syntax></syntax>
                    <syntax></syntax>
                    <syntax close="436">)</syntax>
                    <syntax></syntax>
                    <variable color="0x4" varref="0x491" opref="0x2d8">pvVar8</variable>
                    <syntax> </syntax>
                    <op opref="0xf1">-</op>
                    <syntax> </syntax>
                    <variable color="0x6" varref="0x4a9" opref="0xf1">_SizeOfElements</variable>
                    <syntax></syntax>
                    <syntax close="434">)</syntax>
                  </statement>
                  <syntax></syntax>
                  <syntax>;</syntax>
                  <break indent="8"/>
                  <statement opref="0x2ca">
                    <variable color="0x4" varref="0x8a7" opref="0x2ca">uVar5</variable>
                    <syntax> </syntax>
                    <op opref="0x2ca">=</op>
                    <syntax> </syntax>
                    <variable color="0x4" varref="0x3ec" opref="0x2ca">uVar6</variable>
                  </statement>
                  <syntax></syntax>
                  <syntax>;</syntax>
                </block>
                <break indent="6"/>
                <syntax>}</syntax>
                <break indent="6"/>
                <syntax color="0x0">else</syntax>
                <syntax> </syntax>
                <syntax>{</syntax>
                <block blockref="17">
                  <break indent="8"/>
                  <statement opref="0x2d7">
                    <variable color="0x6" varref="0x2b0" opref="0x2d7">_Base</variable>
                    <syntax> </syntax>
                    <op opref="0x2d7">=</op>
                    <syntax> </syntax>
                    <syntax open="445">(</syntax>
                    <syntax></syntax>
                    <type color="0x2" id="0xeb85233ac29a7283">void *</type>
                    <syntax></syntax>
                    <syntax></syntax>
                    <syntax></syntax>
                    <syntax close="445">)</syntax>
                    <syntax></syntax>
                    <syntax open="447">(</syntax>
                    <syntax></syntax>
                    <syntax open="449">(</syntax>
                    <syntax></syntax>
                    <type color="0x2" id="0xc000fe2ec2902193">int8</type>
                    <syntax></syntax>
                    <syntax></syntax>
                    <syntax></syntax>
                    <syntax close="449">)</syntax>
                    <syntax></syntax>
                    <variable color="0x4" varref="0x491" opref="0x2d6">pvVar8</variable>
                    <syntax> </syntax>
                    <op opref="0x107">+</op>
                    <syntax> </syntax>
                    <variable color="0x6" varref="0x4a9" opref="0x107">_SizeOfElements</variable>
                    <syntax></syntax>
                    <syntax close="447">)</syntax>
                  </statement>
                  <syntax></syntax>
                  <syntax>;</syntax>
                </block>
                <break indent="6"/>
                <syntax>}</syntax>
              </block>
              <block blockref="19">
                <break indent="6"/>
                <statement opref="0x2cc">
                  <variable color="0x6" varref="0x8a9" opref="0x2cc">_NumOfElements</variable>
                  <syntax> </syntax>
                  <op opref="0x2cc">=</op>
                  <syntax> </syntax>
                  <variable color="0x4" varref="0x3f4" opref="0x2cc">uVar5</variable>
                </statement>
                <syntax></syntax>
                <syntax>;</syntax>
              </block>
            </block>
          </block>
          <break indent="4"/>
          <syntax>}</syntax>
          <syntax> </syntax>
          <op color="0x0" opref="0x104">while</op>
          <syntax> </syntax>
          <syntax open="454">(</syntax>
          <syntax></syntax>
          <variable color="0x6" varref="0x3a4" opref="0x103">_Base</variable>
          <syntax> </syntax>
          <op opref="0x103">&lt;=</op>
          <syntax> </syntax>
          <variable color="0x4" varref="0x412" opref="0x103">pvVar7</variable>
          <syntax></syntax>
          <syntax close="454">)</syntax>
          <syntax></syntax>
          <syntax>;</syntax>
        </block>
        <break indent="2"/>
        <syntax>}</syntax>
      </block>
    </block>
    <block blockref="20">
      <break indent="2"/>
      <statement opref="0x88">
        <op color="0x0" opref="0x88">return</op>
        <syntax> </syntax>
        <variable color="0x5" varref="0x89e" opref="0x14a">0</variable>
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
