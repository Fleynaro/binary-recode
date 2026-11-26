# Example6MetricSpentOnBankInterestEndToEnd

## Overview

> Example 6: the MetricSpentOnBankInterest constructor/destructor path. The report also records the current stack-variable typing, which remains less complete than the original TEST/dec_code_examples/6.md fixture.

| Fact | Value |
| --- | --- |
| Entry | `0x0000000140a6d118` |
| Function interval (end exclusive) | `[0x0000000140a6d118, 0x0000000140a6d1e3)` |
| Input size | 203 bytes |
| Decoded instructions / Low P-Code operations | 42 / 145 |
| Native SSA operations / varnodes | 58 / 114 |
| Decoder | addrsize=2, opsize=1, rexprefix=0, longMode=1 |

## Exact function bytes

<details>
<summary>Show exact input bytes</summary>

```text
85 c9 0f 88 c2 00 00 00 48 89 5c 24 10 48 89 74
24 18 57 48 81 ec 00 01 00 00 48 63 d9 48 8d 4c
24 60 41 8a f0 40 8a fa e8 17 a3 8b 00 48 8d 4c
24 78 e8 9d 0b 6f ff 48 8d 8c 24 b0 00 00 00 e8
2c 0c 6f ff 83 a4 24 10 01 00 00 00 c6 44 24 50
00 c6 44 24 48 00 83 4c 24 40 ff c7 44 24 38 5b
12 ba 0b 48 8d 05 36 3f e8 00 48 8b cb 45 33 c9
48 89 44 24 60 48 8d 84 24 10 01 00 00 44 8a c6
48 89 44 24 30 48 8d 44 24 60 40 8a d7 48 89 44
24 28 48 89 9c 24 e0 00 00 00 40 88 bc 24 f0 00
00 00 c6 44 24 20 00 e8 74 f6 ff ff 48 8d 4c 24
60 e8 ea be 8b 00 4c 8d 9c 24 00 01 00 00 49 8b
5b 18 49 8b 73 20 49 8b e3 5f c3
```

</details>

## Decompiler input

<details>
<summary>Show symbols, signature, variables, types, and decoder context</summary>

- **Input mode:** bounded x86-64 function bytes decoded with `x86-64.sla`
- **Entry:** `0x0000000140a6d118`
- **Function end (exclusive):** `0x0000000140a6d1e3`
- **Context:** addrsize=2, opsize=1, rexprefix=0, longMode=1

### Input symbols

| Address | Name | Namespace | Kind | Type / size | Attributes |
| --- | --- | --- | --- | --- | --- |
| `0x000000014015dcec` | FUN_14015dcec | _global_ | function | _unspecified_ | _none_ |
| `0x000000014015dd88` | FUN_14015dd88 | _global_ | function | _unspecified_ | _none_ |
| `0x0000000140a6c838` | rage::fwEvent::~fwEvent | _global_ | function | _unspecified_ | _none_ |
| `0x0000000140a6d118` | MetricSpentOnBankInterest::MetricSpentOnBankInterest_Constructor_or_Destructor | _global_ | function | _unspecified_ | _none_ |
| `0x000000014132745c` | FUN_14132745c | _global_ | function | _unspecified_ | _none_ |
| `0x00000001413290b8` | FUN_1413290b8 | _global_ | function | _unspecified_ | _none_ |

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | void |
| Calling convention | __fastcall |
| Full prototype | void __fastcall (int param_1 @ register:0x0000000000000008:4, undefined1 param_2 @ register:0x0000000000000010:1, undefined1 param_3 @ register:0x0000000000000080:1) |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| param_1 | int | `register:0x0000000000000008:4` |
| param_2 | undefined1 | `register:0x0000000000000010:1` |
| param_3 | undefined1 | `register:0x0000000000000080:1` |

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| local_res8 | undefined4[2] | `stack:0x0000000000000008:8` | 0 | no |
| local_a8 | MetricSpentOnBankInterest_vftable *[3] | `stack:0xffffffffffffff58:24` | 0 | no |
| local_90 | undefined1[56] | `stack:0xffffffffffffff70:56` | 0 | no |
| local_58 | undefined1[48] | `stack:0xffffffffffffffa8:48` | 0 | no |
| local_res18 | undefined8 | `stack:0x0000000000000018:8` | 0 | no |
| local_res10 | undefined8 | `stack:0x0000000000000010:8` | 0 | no |
| local_8 | undefined | `stack:0xfffffffffffffff8:1` | 0 | no |
| local_18 | undefined1 | `stack:0xffffffffffffffe8:1` | 0 | no |
| local_28 | undefined8 | `stack:0xffffffffffffffd8:8` | 0 | no |
| local_b8 | undefined1 | `stack:0xffffffffffffff48:1` | 0 | no |
| local_c0 | undefined1 | `stack:0xffffffffffffff40:1` | 0 | no |
| local_c8 | undefined4 | `stack:0xffffffffffffff38:4` | 0 | no |
| local_d0 | undefined4 | `stack:0xffffffffffffff30:4` | 0 | no |
| local_d8 | undefined8 | `stack:0xffffffffffffff28:8` | 0 | no |
| local_e0 | undefined8 | `stack:0xffffffffffffff20:8` | 0 | no |
| local_e8 | undefined1 | `stack:0xffffffffffffff18:1` | 0 | no |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| MetricSpentOnBankInterest_vftable * | 8 bytes | pointer | true | Element type: MetricSpentOnBankInterest_vftable |
| MetricSpentOnBankInterest_vftable *[3] | 24 bytes | array | true | Element type: MetricSpentOnBankInterest_vftable *<br/>Element count: 3 |
| int | 4 bytes | signed integer | true | _no additional definition_ |
| undefined | 1 bytes | unsigned integer | true | _no additional definition_ |
| undefined1 | 1 bytes | unsigned integer | true | _no additional definition_ |
| undefined1[48] | 48 bytes | array | true | Element type: undefined1<br/>Element count: 48 |
| undefined1[56] | 56 bytes | array | true | Element type: undefined1<br/>Element count: 56 |
| undefined4 | 4 bytes | unsigned integer | true | _no additional definition_ |
| undefined4[2] | 8 bytes | array | true | Element type: undefined4<br/>Element count: 2 |
| undefined8 | 8 bytes | unsigned integer | true | _no additional definition_ |
| void | 1 bytes | void | true | _no additional definition_ |
| MetricSpentOnBankInterest_vftable | _description unavailable_ | _unclassified_ |  | _Type provider returned no matching record._ |

</details>

## Low P-Code + ASM

Each instruction expands to its decoded ASM and corresponding readable Low P-Code.

<details>
<summary>Show 42 instructions and 145 Low P-Code operations</summary>

<details>
<summary><code>0x0000000140a6d118</code> &nbsp; <code>TEST ECX,ECX</code> &nbsp; &middot; &nbsp; 9 Low P-Code ops</summary>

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
<summary><code>0x0000000140a6d11a</code> &nbsp; <code>JS 0x140a6d1e2</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
CBRANCH(loc_0x140a6d1e2, SF)
```

</details>

<details>
<summary><code>0x0000000140a6d120</code> &nbsp; <code>MOV qword ptr [RSP + 0x10],RBX</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_5:8 = INT_ADD(0x10:8, RSP)
unique_6:8 = COPY(RBX)
STORE<ram>(unique_5:8, unique_6:8)
```

</details>

<details>
<summary><code>0x0000000140a6d125</code> &nbsp; <code>MOV qword ptr [RSP + 0x18],RSI</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_5:8 = INT_ADD(0x18:8, RSP)
unique_6:8 = COPY(RSI)
STORE<ram>(unique_5:8, unique_6:8)
```

</details>

<details>
<summary><code>0x0000000140a6d12a</code> &nbsp; <code>PUSH RDI</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_7:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE<ram>(RSP, unique_7:8)
```

</details>

<details>
<summary><code>0x0000000140a6d12b</code> &nbsp; <code>SUB RSP,0x100</code> &nbsp; &middot; &nbsp; 9 Low P-Code ops</summary>

```text
CF = INT_LESS(RSP, 0x100:8)
OF = INT_SBORROW(RSP, 0x100:8)
RSP = INT_SUB(RSP, 0x100:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_2:8 = INT_AND(RSP, 0xff:8)
unique_3:1 = POPCOUNT(unique_2:8)
unique_4:1 = INT_AND(unique_3:1, 0x1:1)
PF = INT_EQUAL(unique_4:1, 0x0:1)
```

</details>

<details>
<summary><code>0x0000000140a6d132</code> &nbsp; <code>MOVSXD RBX,ECX</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
RBX = INT_SEXT(ECX)
```

</details>

<details>
<summary><code>0x0000000140a6d135</code> &nbsp; <code>LEA RCX,[RSP + 0x60]</code> &nbsp; &middot; &nbsp; 2 Low P-Code ops</summary>

```text
unique_5:8 = INT_ADD(0x60:8, RSP)
RCX = COPY(unique_5:8)
```

</details>

<details>
<summary><code>0x0000000140a6d13a</code> &nbsp; <code>MOV SIL,R8B</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
SIL = COPY(R8B)
```

</details>

<details>
<summary><code>0x0000000140a6d13d</code> &nbsp; <code>MOV DIL,DL</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
DIL = COPY(DL)
```

</details>

<details>
<summary><code>0x0000000140a6d140</code> &nbsp; <code>CALL 0x14132745c</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE<ram>(RSP, 0x140a6d145:8)
CALL(FUN_14132745c)
```

</details>

<details>
<summary><code>0x0000000140a6d145</code> &nbsp; <code>LEA RCX,[RSP + 0x78]</code> &nbsp; &middot; &nbsp; 2 Low P-Code ops</summary>

```text
unique_5:8 = INT_ADD(0x78:8, RSP)
RCX = COPY(unique_5:8)
```

</details>

<details>
<summary><code>0x0000000140a6d14a</code> &nbsp; <code>CALL 0x14015dcec</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE<ram>(RSP, 0x140a6d14f:8)
CALL(FUN_14015dcec)
```

</details>

<details>
<summary><code>0x0000000140a6d14f</code> &nbsp; <code>LEA RCX,[RSP + 0xb0]</code> &nbsp; &middot; &nbsp; 2 Low P-Code ops</summary>

```text
unique_8:8 = INT_ADD(0xb0:8, RSP)
RCX = COPY(unique_8:8)
```

</details>

<details>
<summary><code>0x0000000140a6d157</code> &nbsp; <code>CALL 0x14015dd88</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE<ram>(RSP, 0x140a6d15c:8)
CALL(FUN_14015dd88)
```

</details>

<details>
<summary><code>0x0000000140a6d15c</code> &nbsp; <code>AND dword ptr [RSP + 0x110],0x0</code> &nbsp; &middot; &nbsp; 15 Low P-Code ops</summary>

```text
unique_8:8 = INT_ADD(0x110:8, RSP)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_9:4 = LOAD<ram>(unique_8:8)
unique_9:4 = INT_AND(unique_9:4, 0x0:4)
STORE<ram>(unique_8:8, unique_9:4)
unique_9:4 = LOAD<ram>(unique_8:8)
SF = INT_SLESS(unique_9:4, 0x0:4)
unique_9:4 = LOAD<ram>(unique_8:8)
ZF = INT_EQUAL(unique_9:4, 0x0:4)
unique_9:4 = LOAD<ram>(unique_8:8)
unique_2:4 = INT_AND(unique_9:4, 0xff:4)
unique_3:1 = POPCOUNT(unique_2:4)
unique_4:1 = INT_AND(unique_3:1, 0x1:1)
PF = INT_EQUAL(unique_4:1, 0x0:1)
```

</details>

<details>
<summary><code>0x0000000140a6d164</code> &nbsp; <code>MOV byte ptr [RSP + 0x50],0x0</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_5:8 = INT_ADD(0x50:8, RSP)
unique_10:1 = COPY(0x0:1)
STORE<ram>(unique_5:8, unique_10:1)
```

</details>

<details>
<summary><code>0x0000000140a6d169</code> &nbsp; <code>MOV byte ptr [RSP + 0x48],0x0</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_5:8 = INT_ADD(0x48:8, RSP)
unique_10:1 = COPY(0x0:1)
STORE<ram>(unique_5:8, unique_10:1)
```

</details>

<details>
<summary><code>0x0000000140a6d16e</code> &nbsp; <code>OR dword ptr [RSP + 0x40],0xffffffff</code> &nbsp; &middot; &nbsp; 15 Low P-Code ops</summary>

```text
unique_5:8 = INT_ADD(0x40:8, RSP)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_9:4 = LOAD<ram>(unique_5:8)
unique_9:4 = INT_OR(unique_9:4, 0xffffffff:4)
STORE<ram>(unique_5:8, unique_9:4)
unique_9:4 = LOAD<ram>(unique_5:8)
SF = INT_SLESS(unique_9:4, 0x0:4)
unique_9:4 = LOAD<ram>(unique_5:8)
ZF = INT_EQUAL(unique_9:4, 0x0:4)
unique_9:4 = LOAD<ram>(unique_5:8)
unique_2:4 = INT_AND(unique_9:4, 0xff:4)
unique_3:1 = POPCOUNT(unique_2:4)
unique_4:1 = INT_AND(unique_3:1, 0x1:1)
PF = INT_EQUAL(unique_4:1, 0x0:1)
```

</details>

<details>
<summary><code>0x0000000140a6d173</code> &nbsp; <code>MOV dword ptr [RSP + 0x38],0xbba125b</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_5:8 = INT_ADD(0x38:8, RSP)
unique_9:4 = COPY(0xbba125b:4)
STORE<ram>(unique_5:8, unique_9:4)
```

</details>

<details>
<summary><code>0x0000000140a6d17b</code> &nbsp; <code>LEA RAX,[0x1418f10b8]</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
RAX = COPY(0x1418f10b8:8)
```

</details>

<details>
<summary><code>0x0000000140a6d182</code> &nbsp; <code>MOV RCX,RBX</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
RCX = COPY(RBX)
```

</details>

<details>
<summary><code>0x0000000140a6d185</code> &nbsp; <code>XOR R9D,R9D</code> &nbsp; &middot; &nbsp; 10 Low P-Code ops</summary>

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R9D = INT_XOR(R9D, R9D)
R9 = INT_ZEXT(R9D)
SF = INT_SLESS(R9D, 0x0:4)
ZF = INT_EQUAL(R9D, 0x0:4)
unique_2:4 = INT_AND(R9D, 0xff:4)
unique_3:1 = POPCOUNT(unique_2:4)
unique_4:1 = INT_AND(unique_3:1, 0x1:1)
PF = INT_EQUAL(unique_4:1, 0x0:1)
```

</details>

<details>
<summary><code>0x0000000140a6d188</code> &nbsp; <code>MOV qword ptr [RSP + 0x60],RAX</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_5:8 = INT_ADD(0x60:8, RSP)
unique_6:8 = COPY(RAX)
STORE<ram>(unique_5:8, unique_6:8)
```

</details>

<details>
<summary><code>0x0000000140a6d18d</code> &nbsp; <code>LEA RAX,[RSP + 0x110]</code> &nbsp; &middot; &nbsp; 2 Low P-Code ops</summary>

```text
unique_8:8 = INT_ADD(0x110:8, RSP)
RAX = COPY(unique_8:8)
```

</details>

<details>
<summary><code>0x0000000140a6d195</code> &nbsp; <code>MOV R8B,SIL</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
R8B = COPY(SIL)
```

</details>

<details>
<summary><code>0x0000000140a6d198</code> &nbsp; <code>MOV qword ptr [RSP + 0x30],RAX</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_5:8 = INT_ADD(0x30:8, RSP)
unique_6:8 = COPY(RAX)
STORE<ram>(unique_5:8, unique_6:8)
```

</details>

<details>
<summary><code>0x0000000140a6d19d</code> &nbsp; <code>LEA RAX,[RSP + 0x60]</code> &nbsp; &middot; &nbsp; 2 Low P-Code ops</summary>

```text
unique_5:8 = INT_ADD(0x60:8, RSP)
RAX = COPY(unique_5:8)
```

</details>

<details>
<summary><code>0x0000000140a6d1a2</code> &nbsp; <code>MOV DL,DIL</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
DL = COPY(DIL)
```

</details>

<details>
<summary><code>0x0000000140a6d1a5</code> &nbsp; <code>MOV qword ptr [RSP + 0x28],RAX</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_5:8 = INT_ADD(0x28:8, RSP)
unique_6:8 = COPY(RAX)
STORE<ram>(unique_5:8, unique_6:8)
```

</details>

<details>
<summary><code>0x0000000140a6d1aa</code> &nbsp; <code>MOV qword ptr [RSP + 0xe0],RBX</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_8:8 = INT_ADD(0xe0:8, RSP)
unique_6:8 = COPY(RBX)
STORE<ram>(unique_8:8, unique_6:8)
```

</details>

<details>
<summary><code>0x0000000140a6d1b2</code> &nbsp; <code>MOV byte ptr [RSP + 0xf0],DIL</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_8:8 = INT_ADD(0xf0:8, RSP)
unique_10:1 = COPY(DIL)
STORE<ram>(unique_8:8, unique_10:1)
```

</details>

<details>
<summary><code>0x0000000140a6d1ba</code> &nbsp; <code>MOV byte ptr [RSP + 0x20],0x0</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_5:8 = INT_ADD(0x20:8, RSP)
unique_10:1 = COPY(0x0:1)
STORE<ram>(unique_5:8, unique_10:1)
```

</details>

<details>
<summary><code>0x0000000140a6d1bf</code> &nbsp; <code>CALL 0x140a6c838</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE<ram>(RSP, 0x140a6d1c4:8)
CALL(rage::fwEvent::~fwEvent)
```

</details>

<details>
<summary><code>0x0000000140a6d1c4</code> &nbsp; <code>LEA RCX,[RSP + 0x60]</code> &nbsp; &middot; &nbsp; 2 Low P-Code ops</summary>

```text
unique_5:8 = INT_ADD(0x60:8, RSP)
RCX = COPY(unique_5:8)
```

</details>

<details>
<summary><code>0x0000000140a6d1c9</code> &nbsp; <code>CALL 0x1413290b8</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE<ram>(RSP, 0x140a6d1ce:8)
CALL(FUN_1413290b8)
```

</details>

<details>
<summary><code>0x0000000140a6d1ce</code> &nbsp; <code>LEA R11,[RSP + 0x100]</code> &nbsp; &middot; &nbsp; 2 Low P-Code ops</summary>

```text
unique_8:8 = INT_ADD(0x100:8, RSP)
R11 = COPY(unique_8:8)
```

</details>

<details>
<summary><code>0x0000000140a6d1d6</code> &nbsp; <code>MOV RBX,qword ptr [R11 + 0x18]</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_11:8 = INT_ADD(R11, 0x18:8)
unique_12:8 = LOAD<ram>(unique_11:8)
RBX = COPY(unique_12:8)
```

</details>

<details>
<summary><code>0x0000000140a6d1da</code> &nbsp; <code>MOV RSI,qword ptr [R11 + 0x20]</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_11:8 = INT_ADD(R11, 0x20:8)
unique_12:8 = LOAD<ram>(unique_11:8)
RSI = COPY(unique_12:8)
```

</details>

<details>
<summary><code>0x0000000140a6d1de</code> &nbsp; <code>MOV RSP,R11</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
RSP = COPY(R11)
```

</details>

<details>
<summary><code>0x0000000140a6d1e1</code> &nbsp; <code>POP RDI</code> &nbsp; &middot; &nbsp; 4 Low P-Code ops</summary>

```text
unique_13:8 = COPY(0x0:8)
unique_13:8 = LOAD<ram>(RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_13:8)
```

</details>

<details>
<summary><code>0x0000000140a6d1e2</code> &nbsp; <code>RET</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
register_0x288:8 = LOAD<ram>(RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(register_0x288:8)
```

</details>

</details>

## Decompiled C

```c

void __fastcall
MetricSpentOnBankInterest::MetricSpentOnBankInterest_Constructor_or_Destructor
          (int param_1,undefined1 param_2,undefined1 param_3)

{
  int8 iVar1;
  BADSPACEBASE *in_RSP;
  undefined1 *pxVar2;
  undefined1 local_e8;
  undefined8 local_28;

  if (-1 < param_1) {
    iVar1 = (int8)param_1;
    pxVar2 = &local_e8;
    FUN_14132745c(&local_28);
    FUN_14015dcec((undefined1 *)(pxVar2 + 0x80));
    FUN_14015dd88((undefined1 *)(pxVar2 + 0xb8));
    *(undefined4 *)(pxVar2 + 0x118) = 0;
    pxVar2[0x58] = 0;
    pxVar2[0x50] = 0;
    *(undefined4 *)(pxVar2 + 0x48) = 0xffffffff;
    *(undefined4 *)(pxVar2 + 0x40) = 0xbba125b;
    *(undefined8 *)(pxVar2 + 0x68) = 0x1418f10b8;
    *(undefined1 **)(pxVar2 + 0x38) = pxVar2 + 0x118;
    *(undefined1 **)(pxVar2 + 0x30) = pxVar2 + 0x68;
    *(int8 *)(pxVar2 + 0xe8) = iVar1;
    pxVar2[0xf8] = param_2;
    pxVar2[0x28] = 0;
    rage::fwEvent::~fwEvent();
    FUN_1413290b8((MetricSpentOnBankInterest_vftable *)(pxVar2 + 0x68));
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
  vn_7["v7 · SF · 1 bytes"]
  vn_24["v24 · 0x140a6d1e2 · 1 bytes"]
  vn_76["v76 · RBX · 8 bytes · iVar1"]
  vn_78["v78 · unique_1 · 8 bytes"]
  vn_87["v87 · RSP · 8 bytes · pxVar2"]
  vn_91["v91 · fspec:native_object_1 · 8 bytes"]
  vn_92["v92 · unique_1 · 8 bytes"]
  vn_101["v101 · fspec:native_object_2 · 8 bytes"]
  vn_102["v102 · unique_2 · 8 bytes"]
  vn_111["v111 · fspec:native_object_3 · 8 bytes"]
  vn_112["v112 · unique_2 · 8 bytes"]
  vn_125["v125 · const:native_object_4 · 8 bytes"]
  vn_154["v154 · unique_1 · 8 bytes"]
  vn_159["v159 · const:native_object_4 · 8 bytes"]
  vn_162["v162 · unique_1 · 8 bytes"]
  vn_167["v167 · const:native_object_4 · 8 bytes"]
  vn_170["v170 · unique_1 · 8 bytes"]
  vn_183["v183 · const:native_object_4 · 8 bytes"]
  vn_212["v212 · unique_1 · 8 bytes"]
  vn_217["v217 · const:native_object_4 · 8 bytes"]
  vn_250["v250 · unique_1 · 8 bytes"]
  vn_255["v255 · const:native_object_4 · 8 bytes"]
  vn_258["v258 · unique_2 · 8 bytes"]
  vn_265["v265 · unique_1 · 8 bytes"]
  vn_270["v270 · const:native_object_4 · 8 bytes"]
  vn_273["v273 · unique_1 · 8 bytes"]
  vn_280["v280 · unique_1 · 8 bytes"]
  vn_285["v285 · const:native_object_4 · 8 bytes"]
  vn_288["v288 · unique_2 · 8 bytes"]
  vn_293["v293 · const:native_object_4 · 8 bytes"]
  vn_296["v296 · unique_2 · 8 bytes"]
  vn_301["v301 · const:native_object_4 · 8 bytes"]
  vn_304["v304 · unique_1 · 8 bytes"]
  vn_309["v309 · const:native_object_4 · 8 bytes"]
  vn_316["v316 · fspec:native_object_5 · 8 bytes"]
  vn_317["v317 · unique_1 · 8 bytes"]
  vn_326["v326 · fspec:native_object_6 · 8 bytes"]
  vn_382["v382 · 0x0 · 8 bytes"]
  vn_383["v383 · ECX · 4 bytes · param_1"]
  vn_384["v384 · DL · 1 bytes · param_2"]
  vn_385["v385 · R8B · 1 bytes · param_3"]
  vn_458["v458 · RBX · 8 bytes · iVar1"]
  vn_459["v459 · iop:native_object_7 · 8 bytes"]
  vn_461["v461 · RBX · 8 bytes · iVar1"]
  vn_462["v462 · iop:native_object_8 · 8 bytes"]
  vn_464["v464 · RBX · 8 bytes · iVar1"]
  vn_465["v465 · iop:native_object_9 · 8 bytes"]
  vn_476["v476 · RSP · 8 bytes · pxVar2"]
  vn_477["v477 · iop:native_object_7 · 8 bytes"]
  vn_479["v479 · RSP · 8 bytes · pxVar2"]
  vn_480["v480 · iop:native_object_8 · 8 bytes"]
  vn_482["v482 · RSP · 8 bytes · pxVar2"]
  vn_483["v483 · iop:native_object_9 · 8 bytes"]
  vn_485["v485 · RSP · 8 bytes · pxVar2"]
  vn_486["v486 · iop:native_object_10 · 8 bytes"]
  vn_797["v797 · RSP · 8 bytes · in_RSP"]
  vn_816["v816 · 0x80 · 8 bytes"]
  vn_821["v821 · 0xb8 · 8 bytes"]
  vn_826["v826 · 0x118 · 8 bytes"]
  vn_828["v828 · 0x0 · 4 bytes"]
  vn_829["v829 · 0x58 · 8 bytes"]
  vn_830["v830 · 0x0 · 1 bytes"]
  vn_831["v831 · 0x50 · 8 bytes"]
  vn_832["v832 · 0x0 · 1 bytes"]
  vn_833["v833 · 0x48 · 8 bytes"]
  vn_835["v835 · 0xffffffff · 4 bytes"]
  vn_836["v836 · 0x40 · 8 bytes"]
  vn_837["v837 · 0xbba125b · 4 bytes"]
  vn_839["v839 · 0x68 · 8 bytes"]
  vn_840["v840 · 0x1418f10b8 · 8 bytes"]
  vn_841["v841 · 0x118 · 8 bytes"]
  vn_842["v842 · 0x38 · 8 bytes"]
  vn_843["v843 · 0x68 · 8 bytes"]
  vn_844["v844 · 0x30 · 8 bytes"]
  vn_845["v845 · 0xe8 · 8 bytes"]
  vn_846["v846 · 0xf8 · 8 bytes"]
  vn_849["v849 · DIL · 1 bytes · param_2"]
  vn_850["v850 · iop:native_object_9 · 8 bytes"]
  vn_851["v851 · 0x28 · 8 bytes"]
  vn_852["v852 · 0x0 · 1 bytes"]
  vn_859["v859 · 0x68 · 8 bytes"]
  vn_873["v873 · DIL · 1 bytes · param_2"]
  vn_874["v874 · iop:native_object_8 · 8 bytes"]
  vn_877["v877 · DIL · 1 bytes · param_2"]
  vn_878["v878 · iop:native_object_7 · 8 bytes"]
  vn_1038["v1038 · 0xffffffff · 4 bytes"]
  vn_1039["v1039 · 0xffffffffffffff58 · 8 bytes"]
  vn_1041["v1041 · 0xfffffffffffffef0 · 8 bytes"]
  vn_1043["v1043 · 0x1 · 8 bytes"]
  vn_1044["v1044 · 0x1 · 8 bytes"]
  vn_1045["v1045 · 0x1 · 8 bytes"]
  vn_1046["v1046 · 0x1 · 8 bytes"]
  vn_1047["v1047 · 0x1 · 8 bytes"]
  vn_1048["v1048 · 0x1 · 8 bytes"]
  vn_1049["v1049 · 0x1 · 8 bytes"]
  vn_1050["v1050 · 0x1 · 8 bytes"]
  vn_1051["v1051 · 0x1 · 8 bytes"]
  vn_1052["v1052 · 0x1 · 8 bytes"]
  vn_1053["v1053 · 0x1 · 8 bytes"]
  vn_1054["v1054 · 0x1 · 8 bytes"]
  vn_1055["v1055 · 0x1 · 8 bytes"]
  vn_1056["v1056 · 0x1 · 8 bytes"]
  vn_1057["v1057 · 0x1 · 8 bytes"]
  vn_1058["v1058 · 0x1 · 8 bytes"]
  vn_1059["v1059 · unique_3 · 8 bytes"]
  vn_1060["v1060 · unique_4 · 8 bytes"]
  vn_1061["v1061 · unique_5 · 8 bytes"]
  vn_1062["v1062 · unique_6 · 8 bytes"]
  vn_1063["v1063 · unique_7 · 8 bytes"]
  vn_1064["v1064 · unique_8 · 8 bytes"]
  vn_1065["v1065 · unique_9 · 8 bytes"]
  vn_1066["v1066 · unique_10 · 8 bytes"]
  vn_1067["v1067 · unique_11 · 8 bytes"]
  vn_1068["v1068 · unique_12 · 8 bytes"]
  op_3{"op 3 · &lt; · 0x0000000140a6d118 · block 0"}
  vn_1038 -->|"in 0"| op_3
  vn_383 -->|"in 1"| op_3
  op_3 -->|out| vn_7
  op_9{"op 9 · goto · 0x0000000140a6d11a · block 0"}
  vn_24 -->|"in 0"| op_9
  vn_7 -->|"in 1"| op_9
  op_28{"op 28 · SEXT · 0x0000000140a6d132 · block 1"}
  vn_383 -->|"in 0"| op_28
  op_28 -->|out| vn_76
  op_34{"op 34 · call · 0x0000000140a6d140 · calls FUN_14132745c · block 1"}
  vn_91 -->|"in 0"| op_34
  vn_78 -->|"in 1"| op_34
  op_35{"op 35 · + · 0x0000000140a6d145 · block 1"}
  vn_476 -->|"in 0"| op_35
  vn_816 -->|"in 1"| op_35
  vn_1043 -->|"in 2"| op_35
  op_35 -->|out| vn_92
  op_38{"op 38 · call · 0x0000000140a6d14a · calls FUN_14015dcec · block 1"}
  vn_101 -->|"in 0"| op_38
  vn_1059 -->|"in 1"| op_38
  op_39{"op 39 · + · 0x0000000140a6d14f · block 1"}
  vn_479 -->|"in 0"| op_39
  vn_821 -->|"in 1"| op_39
  vn_1044 -->|"in 2"| op_39
  op_39 -->|out| vn_102
  op_42{"op 42 · call · 0x0000000140a6d157 · calls FUN_14015dd88 · block 1"}
  vn_111 -->|"in 0"| op_42
  vn_1060 -->|"in 1"| op_42
  op_43{"op 43 · + · 0x0000000140a6d15c · block 1"}
  vn_482 -->|"in 0"| op_43
  vn_826 -->|"in 1"| op_43
  vn_1045 -->|"in 2"| op_43
  op_43 -->|out| vn_112
  op_48{"op 48 · store · 0x0000000140a6d15c · block 1"}
  vn_125 -->|"in 0"| op_48
  vn_1061 -->|"in 1"| op_48
  vn_828 -->|"in 2"| op_48
  op_58{"op 58 · + · 0x0000000140a6d164 · block 1"}
  vn_482 -->|"in 0"| op_58
  vn_829 -->|"in 1"| op_58
  vn_1046 -->|"in 2"| op_58
  op_58 -->|out| vn_154
  op_60{"op 60 · store · 0x0000000140a6d164 · block 1"}
  vn_159 -->|"in 0"| op_60
  vn_154 -->|"in 1"| op_60
  vn_830 -->|"in 2"| op_60
  op_61{"op 61 · + · 0x0000000140a6d169 · block 1"}
  vn_482 -->|"in 0"| op_61
  vn_831 -->|"in 1"| op_61
  vn_1047 -->|"in 2"| op_61
  op_61 -->|out| vn_162
  op_63{"op 63 · store · 0x0000000140a6d169 · block 1"}
  vn_167 -->|"in 0"| op_63
  vn_162 -->|"in 1"| op_63
  vn_832 -->|"in 2"| op_63
  op_64{"op 64 · + · 0x0000000140a6d16e · block 1"}
  vn_482 -->|"in 0"| op_64
  vn_833 -->|"in 1"| op_64
  vn_1048 -->|"in 2"| op_64
  op_64 -->|out| vn_170
  op_69{"op 69 · store · 0x0000000140a6d16e · block 1"}
  vn_183 -->|"in 0"| op_69
  vn_1062 -->|"in 1"| op_69
  vn_835 -->|"in 2"| op_69
  op_79{"op 79 · + · 0x0000000140a6d173 · block 1"}
  vn_482 -->|"in 0"| op_79
  vn_836 -->|"in 1"| op_79
  vn_1049 -->|"in 2"| op_79
  op_79 -->|out| vn_212
  op_81{"op 81 · store · 0x0000000140a6d173 · block 1"}
  vn_217 -->|"in 0"| op_81
  vn_1063 -->|"in 1"| op_81
  vn_837 -->|"in 2"| op_81
  op_94{"op 94 · + · 0x0000000140a6d188 · block 1"}
  vn_482 -->|"in 0"| op_94
  vn_839 -->|"in 1"| op_94
  vn_1050 -->|"in 2"| op_94
  op_94 -->|out| vn_250
  op_96{"op 96 · store · 0x0000000140a6d188 · block 1"}
  vn_255 -->|"in 0"| op_96
  vn_1064 -->|"in 1"| op_96
  vn_840 -->|"in 2"| op_96
  op_97{"op 97 · + · 0x0000000140a6d18d · block 1"}
  vn_482 -->|"in 0"| op_97
  vn_841 -->|"in 1"| op_97
  vn_1051 -->|"in 2"| op_97
  op_97 -->|out| vn_258
  op_100{"op 100 · + · 0x0000000140a6d198 · block 1"}
  vn_482 -->|"in 0"| op_100
  vn_842 -->|"in 1"| op_100
  vn_1052 -->|"in 2"| op_100
  op_100 -->|out| vn_265
  op_102{"op 102 · store · 0x0000000140a6d198 · block 1"}
  vn_270 -->|"in 0"| op_102
  vn_1065 -->|"in 1"| op_102
  vn_258 -->|"in 2"| op_102
  op_103{"op 103 · + · 0x0000000140a6d19d · block 1"}
  vn_482 -->|"in 0"| op_103
  vn_843 -->|"in 1"| op_103
  vn_1053 -->|"in 2"| op_103
  op_103 -->|out| vn_273
  op_106{"op 106 · + · 0x0000000140a6d1a5 · block 1"}
  vn_482 -->|"in 0"| op_106
  vn_844 -->|"in 1"| op_106
  vn_1054 -->|"in 2"| op_106
  op_106 -->|out| vn_280
  op_108{"op 108 · store · 0x0000000140a6d1a5 · block 1"}
  vn_285 -->|"in 0"| op_108
  vn_1066 -->|"in 1"| op_108
  vn_273 -->|"in 2"| op_108
  op_109{"op 109 · + · 0x0000000140a6d1aa · block 1"}
  vn_482 -->|"in 0"| op_109
  vn_845 -->|"in 1"| op_109
  vn_1055 -->|"in 2"| op_109
  op_109 -->|out| vn_288
  op_111{"op 111 · store · 0x0000000140a6d1aa · block 1"}
  vn_293 -->|"in 0"| op_111
  vn_1067 -->|"in 1"| op_111
  vn_464 -->|"in 2"| op_111
  op_112{"op 112 · + · 0x0000000140a6d1b2 · block 1"}
  vn_482 -->|"in 0"| op_112
  vn_846 -->|"in 1"| op_112
  vn_1056 -->|"in 2"| op_112
  op_112 -->|out| vn_296
  op_114{"op 114 · store · 0x0000000140a6d1b2 · block 1"}
  vn_301 -->|"in 0"| op_114
  vn_296 -->|"in 1"| op_114
  vn_849 -->|"in 2"| op_114
  op_115{"op 115 · + · 0x0000000140a6d1ba · block 1"}
  vn_482 -->|"in 0"| op_115
  vn_851 -->|"in 1"| op_115
  vn_1057 -->|"in 2"| op_115
  op_115 -->|out| vn_304
  op_117{"op 117 · store · 0x0000000140a6d1ba · block 1"}
  vn_309 -->|"in 0"| op_117
  vn_304 -->|"in 1"| op_117
  vn_852 -->|"in 2"| op_117
  op_119{"op 119 · call · 0x0000000140a6d1bf · calls rage::fwEvent::~fwEvent · block 1"}
  vn_316 -->|"in 0"| op_119
  op_120{"op 120 · + · 0x0000000140a6d1c4 · block 1"}
  vn_485 -->|"in 0"| op_120
  vn_859 -->|"in 1"| op_120
  vn_1058 -->|"in 2"| op_120
  op_120 -->|out| vn_317
  op_123{"op 123 · call · 0x0000000140a6d1c9 · calls FUN_1413290b8 · block 1"}
  vn_326 -->|"in 0"| op_123
  vn_1068 -->|"in 1"| op_123
  op_139{"op 139 · return · 0x0000000140a6d1e2 · block 2"}
  vn_382 -->|"in 0"| op_139
  op_169{"op 169 · [] · 0x0000000140a6d140 · block 1"}
  vn_76 -->|"in 0"| op_169
  vn_459 -->|"in 1"| op_169
  op_169 -->|out| vn_458
  op_170{"op 170 · [] · 0x0000000140a6d14a · block 1"}
  vn_458 -->|"in 0"| op_170
  vn_462 -->|"in 1"| op_170
  op_170 -->|out| vn_461
  op_171{"op 171 · [] · 0x0000000140a6d157 · block 1"}
  vn_461 -->|"in 0"| op_171
  vn_465 -->|"in 1"| op_171
  op_171 -->|out| vn_464
  op_175{"op 175 · [] · 0x0000000140a6d140 · block 1"}
  vn_87 -->|"in 0"| op_175
  vn_477 -->|"in 1"| op_175
  op_175 -->|out| vn_476
  op_176{"op 176 · [] · 0x0000000140a6d14a · block 1"}
  vn_476 -->|"in 0"| op_176
  vn_480 -->|"in 1"| op_176
  op_176 -->|out| vn_479
  op_177{"op 177 · [] · 0x0000000140a6d157 · block 1"}
  vn_479 -->|"in 0"| op_177
  vn_483 -->|"in 1"| op_177
  op_177 -->|out| vn_482
  op_178{"op 178 · [] · 0x0000000140a6d1bf · block 1"}
  vn_482 -->|"in 0"| op_178
  vn_486 -->|"in 1"| op_178
  op_178 -->|out| vn_485
  op_292{"op 292 · [] · 0x0000000140a6d157 · block 1"}
  vn_873 -->|"in 0"| op_292
  vn_850 -->|"in 1"| op_292
  op_292 -->|out| vn_849
  op_295{"op 295 · [] · 0x0000000140a6d14a · block 1"}
  vn_877 -->|"in 0"| op_295
  vn_874 -->|"in 1"| op_295
  op_295 -->|out| vn_873
  op_297{"op 297 · [] · 0x0000000140a6d140 · block 1"}
  vn_384 -->|"in 0"| op_297
  vn_878 -->|"in 1"| op_297
  op_297 -->|out| vn_877
  op_349{"op 349 · -&gt; · 0x0000000140a6d135 · block 1"}
  vn_797 -->|"in 0"| op_349
  vn_1039 -->|"in 1"| op_349
  op_349 -->|out| vn_78
  op_350{"op 350 · -&gt; · 0x0000000140a6d140 · block 1"}
  vn_797 -->|"in 0"| op_350
  vn_1041 -->|"in 1"| op_350
  op_350 -->|out| vn_87
  op_351{"op 351 · (cast) · 0x0000000140a6d14a · block 1"}
  vn_92 -->|"in 0"| op_351
  op_351 -->|out| vn_1059
  op_352{"op 352 · (cast) · 0x0000000140a6d157 · block 1"}
  vn_102 -->|"in 0"| op_352
  op_352 -->|out| vn_1060
  op_353{"op 353 · (cast) · 0x0000000140a6d15c · block 1"}
  vn_112 -->|"in 0"| op_353
  op_353 -->|out| vn_1061
  op_354{"op 354 · (cast) · 0x0000000140a6d16e · block 1"}
  vn_170 -->|"in 0"| op_354
  op_354 -->|out| vn_1062
  op_355{"op 355 · (cast) · 0x0000000140a6d173 · block 1"}
  vn_212 -->|"in 0"| op_355
  op_355 -->|out| vn_1063
  op_356{"op 356 · (cast) · 0x0000000140a6d188 · block 1"}
  vn_250 -->|"in 0"| op_356
  op_356 -->|out| vn_1064
  op_357{"op 357 · (cast) · 0x0000000140a6d198 · block 1"}
  vn_265 -->|"in 0"| op_357
  op_357 -->|out| vn_1065
  op_358{"op 358 · (cast) · 0x0000000140a6d1a5 · block 1"}
  vn_280 -->|"in 0"| op_358
  op_358 -->|out| vn_1066
  op_359{"op 359 · (cast) · 0x0000000140a6d1aa · block 1"}
  vn_288 -->|"in 0"| op_359
  op_359 -->|out| vn_1067
  op_360{"op 360 · (cast) · 0x0000000140a6d1c9 · block 1"}
  vn_317 -->|"in 0"| op_360
  op_360 -->|out| vn_1068
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_7 varnode
  class vn_24 varnode
  class vn_76 varnode
  class vn_78 varnode
  class vn_87 varnode
  class vn_91 varnode
  class vn_92 varnode
  class vn_101 varnode
  class vn_102 varnode
  class vn_111 varnode
  class vn_112 varnode
  class vn_125 varnode
  class vn_154 varnode
  class vn_159 varnode
  class vn_162 varnode
  class vn_167 varnode
  class vn_170 varnode
  class vn_183 varnode
  class vn_212 varnode
  class vn_217 varnode
  class vn_250 varnode
  class vn_255 varnode
  class vn_258 varnode
  class vn_265 varnode
  class vn_270 varnode
  class vn_273 varnode
  class vn_280 varnode
  class vn_285 varnode
  class vn_288 varnode
  class vn_293 varnode
  class vn_296 varnode
  class vn_301 varnode
  class vn_304 varnode
  class vn_309 varnode
  class vn_316 varnode
  class vn_317 varnode
  class vn_326 varnode
  class vn_382 varnode
  class vn_383 varnode
  class vn_384 varnode
  class vn_385 varnode
  class vn_458 varnode
  class vn_459 varnode
  class vn_461 varnode
  class vn_462 varnode
  class vn_464 varnode
  class vn_465 varnode
  class vn_476 varnode
  class vn_477 varnode
  class vn_479 varnode
  class vn_480 varnode
  class vn_482 varnode
  class vn_483 varnode
  class vn_485 varnode
  class vn_486 varnode
  class vn_797 varnode
  class vn_816 varnode
  class vn_821 varnode
  class vn_826 varnode
  class vn_828 varnode
  class vn_829 varnode
  class vn_830 varnode
  class vn_831 varnode
  class vn_832 varnode
  class vn_833 varnode
  class vn_835 varnode
  class vn_836 varnode
  class vn_837 varnode
  class vn_839 varnode
  class vn_840 varnode
  class vn_841 varnode
  class vn_842 varnode
  class vn_843 varnode
  class vn_844 varnode
  class vn_845 varnode
  class vn_846 varnode
  class vn_849 varnode
  class vn_850 varnode
  class vn_851 varnode
  class vn_852 varnode
  class vn_859 varnode
  class vn_873 varnode
  class vn_874 varnode
  class vn_877 varnode
  class vn_878 varnode
  class vn_1038 varnode
  class vn_1039 varnode
  class vn_1041 varnode
  class vn_1043 varnode
  class vn_1044 varnode
  class vn_1045 varnode
  class vn_1046 varnode
  class vn_1047 varnode
  class vn_1048 varnode
  class vn_1049 varnode
  class vn_1050 varnode
  class vn_1051 varnode
  class vn_1052 varnode
  class vn_1053 varnode
  class vn_1054 varnode
  class vn_1055 varnode
  class vn_1056 varnode
  class vn_1057 varnode
  class vn_1058 varnode
  class vn_1059 varnode
  class vn_1060 varnode
  class vn_1061 varnode
  class vn_1062 varnode
  class vn_1063 varnode
  class vn_1064 varnode
  class vn_1065 varnode
  class vn_1066 varnode
  class vn_1067 varnode
  class vn_1068 varnode
  class op_3 operation
  class op_9 operation
  class op_28 operation
  class op_34 operation
  class op_35 operation
  class op_38 operation
  class op_39 operation
  class op_42 operation
  class op_43 operation
  class op_48 operation
  class op_58 operation
  class op_60 operation
  class op_61 operation
  class op_63 operation
  class op_64 operation
  class op_69 operation
  class op_79 operation
  class op_81 operation
  class op_94 operation
  class op_96 operation
  class op_97 operation
  class op_100 operation
  class op_102 operation
  class op_103 operation
  class op_106 operation
  class op_108 operation
  class op_109 operation
  class op_111 operation
  class op_112 operation
  class op_114 operation
  class op_115 operation
  class op_117 operation
  class op_119 operation
  class op_120 operation
  class op_123 operation
  class op_139 operation
  class op_169 operation
  class op_170 operation
  class op_171 operation
  class op_175 operation
  class op_176 operation
  class op_177 operation
  class op_178 operation
  class op_292 operation
  class op_295 operation
  class op_297 operation
  class op_349 operation
  class op_350 operation
  class op_351 operation
  class op_352 operation
  class op_353 operation
  class op_354 operation
  class op_355 operation
  class op_356 operation
  class op_357 operation
  class op_358 operation
  class op_359 operation
  class op_360 operation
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
    <syntax color="0x0">__fastcall</syntax>
    <break indent="0"/>
    <syntax color="0x7">MetricSpentOnBankInterest</syntax>
    <syntax></syntax>
    <syntax>::</syntax>
    <syntax></syntax>
    <funcname color="0x3">MetricSpentOnBankInterest_Constructor_or_Destructor</funcname>
    <break indent="10"/>
    <syntax open="152">(</syntax>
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
      <type color="0x2" id="0xe465666a92c6d15d">undefined1</type>
      <syntax> </syntax>
      <variable color="0x6">param_2</variable>
    </vardecl>
    <syntax></syntax>
    <syntax>,</syntax>
    <syntax></syntax>
    <vardecl symref="0x4000000000000002">
      <type color="0x2" id="0xe465666a92c6d15d">undefined1</type>
      <syntax> </syntax>
      <variable color="0x6">param_3</variable>
    </vardecl>
    <syntax></syntax>
    <syntax close="152">)</syntax>
  </funcproto>
  <break indent="0"/>
  <syntax></syntax>
  <break indent="0"/>
  <syntax>{</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000010">
    <type color="0x2" id="0xc000fe2ec2902193">int8</type>
    <syntax> </syntax>
    <variable color="0x4">iVar1</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000011">
    <type color="0x2">BADSPACEBASE</type>
    <syntax> </syntax>
    <op>*</op>
    <syntax></syntax>
    <variable color="0x4">in_RSP</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000012">
    <type color="0x2" id="0xf56e6b6d9089e9a9">undefined1</type>
    <syntax> </syntax>
    <op>*</op>
    <syntax></syntax>
    <variable color="0x4">pxVar2</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x400000000000000e">
    <type color="0x2" id="0xe465666a92c6d15d">undefined1</type>
    <syntax> </syntax>
    <variable color="0x4">local_e8</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x400000000000000f">
    <type color="0x2" id="0xe465666a6c6d2ffd">undefined8</type>
    <syntax> </syntax>
    <variable color="0x4">local_28</variable>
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
      <syntax open="174">(</syntax>
      <syntax></syntax>
      <variable color="0x5" varref="0x40e" opref="0x3">-1</variable>
      <syntax> </syntax>
      <op opref="0x3">&lt;</op>
      <syntax> </syntax>
      <variable color="0x6" varref="0x17f" opref="0x3">param_1</variable>
      <syntax></syntax>
      <syntax close="174">)</syntax>
      <syntax> </syntax>
      <syntax>{</syntax>
      <block blockref="1">
        <break indent="4"/>
        <statement opref="0x1c">
          <variable color="0x4" varref="0x4c" opref="0x1c">iVar1</variable>
          <syntax> </syntax>
          <op opref="0x1c">=</op>
          <syntax> </syntax>
          <syntax open="181">(</syntax>
          <syntax></syntax>
          <type color="0x2" id="0xc000fe2ec2902193">int8</type>
          <syntax></syntax>
          <syntax></syntax>
          <syntax></syntax>
          <syntax close="181">)</syntax>
          <syntax></syntax>
          <variable color="0x6" varref="0x17f" opref="0x1c">param_1</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0x15e">
          <variable color="0x4" varref="0x57" opref="0x15e">pxVar2</variable>
          <syntax> </syntax>
          <op opref="0x15e">=</op>
          <syntax> </syntax>
          <op opref="0x15e">&amp;</op>
          <syntax></syntax>
          <variable color="0x4" opref="0x15e">local_e8</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0x22">
          <funcname color="0x3" opref="0x22">FUN_14132745c</funcname>
          <syntax></syntax>
          <syntax open="188">(</syntax>
          <syntax></syntax>
          <op opref="0x15d">&amp;</op>
          <syntax></syntax>
          <variable color="0x4" opref="0x15d">local_28</variable>
          <syntax></syntax>
          <syntax close="188">)</syntax>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0x26">
          <funcname color="0x3" opref="0x26">FUN_14015dcec</funcname>
          <syntax></syntax>
          <syntax open="192">(</syntax>
          <syntax></syntax>
          <syntax open="194">(</syntax>
          <syntax></syntax>
          <type color="0x2" id="0xe66a92387aa32f8f">undefined1 *</type>
          <syntax></syntax>
          <syntax></syntax>
          <syntax></syntax>
          <syntax close="194">)</syntax>
          <syntax></syntax>
          <syntax open="196">(</syntax>
          <syntax></syntax>
          <variable color="0x4" varref="0x1dc" opref="0x23">pxVar2</variable>
          <syntax> </syntax>
          <op opref="0x23">+</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x330" opref="0x23">0x80</variable>
          <syntax></syntax>
          <syntax close="196">)</syntax>
          <syntax></syntax>
          <syntax close="192">)</syntax>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0x2a">
          <funcname color="0x3" opref="0x2a">FUN_14015dd88</funcname>
          <syntax></syntax>
          <syntax open="199">(</syntax>
          <syntax></syntax>
          <syntax open="201">(</syntax>
          <syntax></syntax>
          <type color="0x2" id="0xe66a92387aa32f8f">undefined1 *</type>
          <syntax></syntax>
          <syntax></syntax>
          <syntax></syntax>
          <syntax close="201">)</syntax>
          <syntax></syntax>
          <syntax open="203">(</syntax>
          <syntax></syntax>
          <variable color="0x4" varref="0x1df" opref="0x27">pxVar2</variable>
          <syntax> </syntax>
          <op opref="0x27">+</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x335" opref="0x27">0xb8</variable>
          <syntax></syntax>
          <syntax close="203">)</syntax>
          <syntax></syntax>
          <syntax close="199">)</syntax>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0x30">
          <op opref="0x30">*</op>
          <syntax></syntax>
          <syntax open="208">(</syntax>
          <syntax></syntax>
          <type color="0x2" id="0xf56e6b6d6e221707">undefined4</type>
          <syntax> </syntax>
          <op>*</op>
          <syntax></syntax>
          <syntax></syntax>
          <syntax></syntax>
          <syntax close="208">)</syntax>
          <syntax></syntax>
          <syntax open="211">(</syntax>
          <syntax></syntax>
          <variable color="0x4" varref="0x1e2" opref="0x2b">pxVar2</variable>
          <syntax> </syntax>
          <op opref="0x2b">+</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x33a" opref="0x2b">0x118</variable>
          <syntax></syntax>
          <syntax close="211">)</syntax>
          <syntax> </syntax>
          <op opref="0x30">=</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x33c" opref="0x30">0</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0x3c">
          <variable color="0x4" varref="0x1e2" opref="0x3a">pxVar2</variable>
          <syntax></syntax>
          <syntax open="215">[</syntax>
          <syntax></syntax>
          <variable color="0x5" varref="0x33d" opref="0x3a">0x58</variable>
          <syntax></syntax>
          <syntax close="215">]</syntax>
          <syntax> </syntax>
          <op opref="0x3c">=</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x33e" opref="0x3c">0</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0x3f">
          <variable color="0x4" varref="0x1e2" opref="0x3d">pxVar2</variable>
          <syntax></syntax>
          <syntax open="219">[</syntax>
          <syntax></syntax>
          <variable color="0x5" varref="0x33f" opref="0x3d">0x50</variable>
          <syntax></syntax>
          <syntax close="219">]</syntax>
          <syntax> </syntax>
          <op opref="0x3f">=</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x340" opref="0x3f">0</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0x45">
          <op opref="0x45">*</op>
          <syntax></syntax>
          <syntax open="224">(</syntax>
          <syntax></syntax>
          <type color="0x2" id="0xf56e6b6d6e221707">undefined4</type>
          <syntax> </syntax>
          <op>*</op>
          <syntax></syntax>
          <syntax></syntax>
          <syntax></syntax>
          <syntax close="224">)</syntax>
          <syntax></syntax>
          <syntax open="227">(</syntax>
          <syntax></syntax>
          <variable color="0x4" varref="0x1e2" opref="0x40">pxVar2</variable>
          <syntax> </syntax>
          <op opref="0x40">+</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x341" opref="0x40">0x48</variable>
          <syntax></syntax>
          <syntax close="227">)</syntax>
          <syntax> </syntax>
          <op opref="0x45">=</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x343" opref="0x45">0xffffffff</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0x51">
          <op opref="0x51">*</op>
          <syntax></syntax>
          <syntax open="232">(</syntax>
          <syntax></syntax>
          <type color="0x2" id="0xf56e6b6d6e221707">undefined4</type>
          <syntax> </syntax>
          <op>*</op>
          <syntax></syntax>
          <syntax></syntax>
          <syntax></syntax>
          <syntax close="232">)</syntax>
          <syntax></syntax>
          <syntax open="235">(</syntax>
          <syntax></syntax>
          <variable color="0x4" varref="0x1e2" opref="0x4f">pxVar2</variable>
          <syntax> </syntax>
          <op opref="0x4f">+</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x344" opref="0x4f">0x40</variable>
          <syntax></syntax>
          <syntax close="235">)</syntax>
          <syntax> </syntax>
          <op opref="0x51">=</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x345" opref="0x51">0xbba125b</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0x60">
          <op opref="0x60">*</op>
          <syntax></syntax>
          <syntax open="240">(</syntax>
          <syntax></syntax>
          <type color="0x2" id="0xf56e6b6d6e22171b">undefined8</type>
          <syntax> </syntax>
          <op>*</op>
          <syntax></syntax>
          <syntax></syntax>
          <syntax></syntax>
          <syntax close="240">)</syntax>
          <syntax></syntax>
          <syntax open="243">(</syntax>
          <syntax></syntax>
          <variable color="0x4" varref="0x1e2" opref="0x5e">pxVar2</variable>
          <syntax> </syntax>
          <op opref="0x5e">+</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x347" opref="0x5e">0x68</variable>
          <syntax></syntax>
          <syntax close="243">)</syntax>
          <syntax> </syntax>
          <op opref="0x60">=</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x348" opref="0x60">0x1418f10b8</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0x66">
          <op opref="0x66">*</op>
          <syntax></syntax>
          <syntax open="248">(</syntax>
          <syntax></syntax>
          <type color="0x2" id="0xf56e6b6d9089e9a9">undefined1</type>
          <syntax> </syntax>
          <op>*</op>
          <syntax></syntax>
          <op>*</op>
          <syntax></syntax>
          <syntax></syntax>
          <syntax></syntax>
          <syntax close="248">)</syntax>
          <syntax></syntax>
          <syntax open="252">(</syntax>
          <syntax></syntax>
          <variable color="0x4" varref="0x1e2" opref="0x64">pxVar2</variable>
          <syntax> </syntax>
          <op opref="0x64">+</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x34a" opref="0x64">0x38</variable>
          <syntax></syntax>
          <syntax close="252">)</syntax>
          <syntax> </syntax>
          <op opref="0x66">=</op>
          <syntax> </syntax>
          <variable color="0x4" varref="0x1e2" opref="0x61">pxVar2</variable>
          <syntax> </syntax>
          <op opref="0x61">+</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x349" opref="0x61">0x118</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0x6c">
          <op opref="0x6c">*</op>
          <syntax></syntax>
          <syntax open="258">(</syntax>
          <syntax></syntax>
          <type color="0x2" id="0xf56e6b6d9089e9a9">undefined1</type>
          <syntax> </syntax>
          <op>*</op>
          <syntax></syntax>
          <op>*</op>
          <syntax></syntax>
          <syntax></syntax>
          <syntax></syntax>
          <syntax close="258">)</syntax>
          <syntax></syntax>
          <syntax open="262">(</syntax>
          <syntax></syntax>
          <variable color="0x4" varref="0x1e2" opref="0x6a">pxVar2</variable>
          <syntax> </syntax>
          <op opref="0x6a">+</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x34c" opref="0x6a">0x30</variable>
          <syntax></syntax>
          <syntax close="262">)</syntax>
          <syntax> </syntax>
          <op opref="0x6c">=</op>
          <syntax> </syntax>
          <variable color="0x4" varref="0x1e2" opref="0x67">pxVar2</variable>
          <syntax> </syntax>
          <op opref="0x67">+</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x34b" opref="0x67">0x68</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0x6f">
          <op opref="0x6f">*</op>
          <syntax></syntax>
          <syntax open="268">(</syntax>
          <syntax></syntax>
          <type color="0x2" id="0xc000fe2ec2902193">int8</type>
          <syntax> </syntax>
          <op>*</op>
          <syntax></syntax>
          <syntax></syntax>
          <syntax></syntax>
          <syntax close="268">)</syntax>
          <syntax></syntax>
          <syntax open="271">(</syntax>
          <syntax></syntax>
          <variable color="0x4" varref="0x1e2" opref="0x6d">pxVar2</variable>
          <syntax> </syntax>
          <op opref="0x6d">+</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x34d" opref="0x6d">0xe8</variable>
          <syntax></syntax>
          <syntax close="271">)</syntax>
          <syntax> </syntax>
          <op opref="0x6f">=</op>
          <syntax> </syntax>
          <variable color="0x4" varref="0x1d0" opref="0x6f">iVar1</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0x72">
          <variable color="0x4" varref="0x1e2" opref="0x70">pxVar2</variable>
          <syntax></syntax>
          <syntax open="275">[</syntax>
          <syntax></syntax>
          <variable color="0x5" varref="0x34e" opref="0x70">0xf8</variable>
          <syntax></syntax>
          <syntax close="275">]</syntax>
          <syntax> </syntax>
          <op opref="0x72">=</op>
          <syntax> </syntax>
          <variable color="0x6" varref="0x351" opref="0x72">param_2</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0x75">
          <variable color="0x4" varref="0x1e2" opref="0x73">pxVar2</variable>
          <syntax></syntax>
          <syntax open="279">[</syntax>
          <syntax></syntax>
          <variable color="0x5" varref="0x353" opref="0x73">0x28</variable>
          <syntax></syntax>
          <syntax close="279">]</syntax>
          <syntax> </syntax>
          <op opref="0x75">=</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x354" opref="0x75">0</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0x77">
          <syntax color="0x7">rage</syntax>
          <syntax></syntax>
          <op>::</op>
          <syntax></syntax>
          <syntax color="0x7">fwEvent</syntax>
          <syntax></syntax>
          <op>::</op>
          <syntax></syntax>
          <funcname color="0x3" opref="0x77">~fwEvent</funcname>
          <syntax></syntax>
          <syntax open="284">(</syntax>
          <syntax></syntax>
          <syntax close="284">)</syntax>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0x7b">
          <funcname color="0x3" opref="0x7b">FUN_1413290b8</funcname>
          <syntax></syntax>
          <syntax open="287">(</syntax>
          <syntax></syntax>
          <syntax open="289">(</syntax>
          <syntax></syntax>
          <type color="0x2" id="0xc2db9e60936e0d9f">MetricSpentOnBankInterest_vftable *</type>
          <syntax></syntax>
          <syntax></syntax>
          <syntax></syntax>
          <syntax close="289">)</syntax>
          <syntax></syntax>
          <syntax open="291">(</syntax>
          <syntax></syntax>
          <variable color="0x4" varref="0x1e5" opref="0x78">pxVar2</variable>
          <syntax> </syntax>
          <op opref="0x78">+</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x35b" opref="0x78">0x68</variable>
          <syntax></syntax>
          <syntax close="291">)</syntax>
          <syntax></syntax>
          <syntax close="287">)</syntax>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
      </block>
      <break indent="2"/>
      <syntax>}</syntax>
    </block>
    <block blockref="2">
      <break indent="2"/>
      <statement opref="0x8b">
        <op color="0x0" opref="0x8b">return</op>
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
