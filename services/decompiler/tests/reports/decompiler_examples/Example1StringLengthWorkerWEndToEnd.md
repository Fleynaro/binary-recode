# Example1StringLengthWorkerWEndToEnd

## Overview

> Example 1: the complete StringLengthWorkerW machine-code function.

| Fact | Value |
| --- | --- |
| Entry | `0x0000000000001000` |
| Function interval (end exclusive) | `[0x0000000000001000, 0x00000000000010a0)` |
| Input size | 160 bytes |
| Decoded instructions / Low P-Code operations | 38 / 171 |
| Native SSA operations / varnodes | 27 / 42 |
| Decoder | addrsize=2, opsize=1, rexprefix=0, longMode=1 |

## Exact function bytes

<details>
<summary>Show exact input bytes</summary>

```text
4c 89 44 24 18 48 89 54 24 10 48 89 4c 24 08 48
83 ec 18 c7 44 24 08 00 00 00 00 48 8b 44 24 28
48 89 04 24 48 83 7c 24 28 00 74 2a 48 8b 44 24
20 0f b7 00 85 c0 74 1e 48 8b 44 24 20 48 83 c0
02 48 89 44 24 20 48 8b 44 24 28 48 83 e8 01 48
89 44 24 28 eb ce 48 83 7c 24 28 00 75 08 c7 44
24 08 57 00 07 80 48 83 7c 24 30 00 74 29 83 7c
24 08 00 7c 16 48 8b 44 24 28 48 8b 0c 24 48 2b
c8 48 8b 44 24 30 48 89 08 eb 0c 48 8b 44 24 30
48 c7 00 00 00 00 00 8b 44 24 08 48 83 c4 18 c3
```

</details>

## Decompiler input

<details>
<summary>Show symbols, signature, variables, types, and decoder context</summary>

- **Input mode:** bounded x86-64 function bytes decoded with `x86-64.sla`
- **Entry:** `0x0000000000001000`
- **Function end (exclusive):** `0x00000000000010a0`
- **Context:** addrsize=2, opsize=1, rexprefix=0, longMode=1

### Input symbols

| Address | Name | Namespace | Kind | Type / size | Attributes |
| --- | --- | --- | --- | --- | --- |
| `0x0000000000001000` | StringLengthWorkerW | _global_ | function | _unspecified_ | _none_ |

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | long |
| Calling convention | __cdecl |
| Full prototype | long __cdecl (wchar_t * param_1 @ register:0x0000000000000008:8, __uint64 param_2 @ register:0x0000000000000010:8, __uint64 * param_3 @ register:0x0000000000000080:8) → register:0x0000000000000000:4 |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| param_1 | wchar_t * | `register:0x0000000000000008:8` |
| param_2 | __uint64 | `register:0x0000000000000010:8` |
| param_3 | __uint64 * | `register:0x0000000000000080:8` |

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| local_res8 | wchar_t * | `stack:0x0000000000000008:8` | 0 | no |
| local_res10 | __uint64 | `stack:0x0000000000000010:8` | 0 | no |
| local_10 | int | `stack:0xfffffffffffffff0:4` | 0 | no |
| local_res18 | __uint64 | `stack:0xffffffffffffffe8:8` | 0 | no |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| __uint64 | 8 bytes | unsigned integer | true | _no additional definition_ |
| __uint64 * | 8 bytes | pointer | true | Element type: __uint64 |
| int | 4 bytes | signed integer | true | _no additional definition_ |
| long | 4 bytes | signed integer | true | _no additional definition_ |
| wchar_t | 2 bytes | Unicode character | true | _no additional definition_ |
| wchar_t * | 8 bytes | pointer | true | Element type: wchar_t |

</details>

## Low P-Code + ASM

Each instruction expands to its decoded ASM and corresponding readable Low P-Code.

<details>
<summary>Show 38 instructions and 171 Low P-Code operations</summary>

<details>
<summary><code>0x0000000000001000</code> &nbsp; <code>MOV qword ptr [RSP + 0x18],R8</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_1:8 = INT_ADD(0x18:8, RSP)
unique_2:8 = COPY(R8)
STORE<ram>(unique_1:8, unique_2:8)
```

</details>

<details>
<summary><code>0x0000000000001005</code> &nbsp; <code>MOV qword ptr [RSP + 0x10],RDX</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_1:8 = INT_ADD(0x10:8, RSP)
unique_2:8 = COPY(RDX)
STORE<ram>(unique_1:8, unique_2:8)
```

</details>

<details>
<summary><code>0x000000000000100a</code> &nbsp; <code>MOV qword ptr [RSP + 0x8],RCX</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_1:8 = INT_ADD(0x8:8, RSP)
unique_2:8 = COPY(RCX)
STORE<ram>(unique_1:8, unique_2:8)
```

</details>

<details>
<summary><code>0x000000000000100f</code> &nbsp; <code>SUB RSP,0x18</code> &nbsp; &middot; &nbsp; 9 Low P-Code ops</summary>

```text
CF = INT_LESS(RSP, 0x18:8)
OF = INT_SBORROW(RSP, 0x18:8)
RSP = INT_SUB(RSP, 0x18:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_3:8 = INT_AND(RSP, 0xff:8)
unique_4:1 = POPCOUNT(unique_3:8)
unique_5:1 = INT_AND(unique_4:1, 0x1:1)
PF = INT_EQUAL(unique_5:1, 0x0:1)
```

</details>

<details>
<summary><code>0x0000000000001013</code> &nbsp; <code>MOV dword ptr [RSP + 0x8],0x0</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_1:8 = INT_ADD(0x8:8, RSP)
unique_6:4 = COPY(0x0:4)
STORE<ram>(unique_1:8, unique_6:4)
```

</details>

<details>
<summary><code>0x000000000000101b</code> &nbsp; <code>MOV RAX,qword ptr [RSP + 0x28]</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_1:8 = INT_ADD(0x28:8, RSP)
unique_7:8 = LOAD<ram>(unique_1:8)
RAX = COPY(unique_7:8)
```

</details>

<details>
<summary><code>0x0000000000001020</code> &nbsp; <code>MOV qword ptr [RSP],RAX</code> &nbsp; &middot; &nbsp; 2 Low P-Code ops</summary>

```text
unique_2:8 = COPY(RAX)
STORE<ram>(RSP, unique_2:8)
```

</details>

<details>
<summary><code>0x0000000000001024</code> &nbsp; <code>CMP qword ptr [RSP + 0x28],0x0</code> &nbsp; &middot; &nbsp; 12 Low P-Code ops</summary>

```text
unique_1:8 = INT_ADD(0x28:8, RSP)
unique_7:8 = LOAD<ram>(unique_1:8)
unique_8:8 = COPY(unique_7:8)
CF = INT_LESS(unique_8:8, 0x0:8)
OF = INT_SBORROW(unique_8:8, 0x0:8)
unique_9:8 = INT_SUB(unique_8:8, 0x0:8)
SF = INT_SLESS(unique_9:8, 0x0:8)
ZF = INT_EQUAL(unique_9:8, 0x0:8)
unique_3:8 = INT_AND(unique_9:8, 0xff:8)
unique_4:1 = POPCOUNT(unique_3:8)
unique_5:1 = INT_AND(unique_4:1, 0x1:1)
PF = INT_EQUAL(unique_5:1, 0x0:1)
```

</details>

<details>
<summary><code>0x000000000000102a</code> &nbsp; <code>JZ 0x1056</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
CBRANCH(loc_0x1056, ZF)
```

</details>

<details>
<summary><code>0x000000000000102c</code> &nbsp; <code>MOV RAX,qword ptr [RSP + 0x20]</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_1:8 = INT_ADD(0x20:8, RSP)
unique_7:8 = LOAD<ram>(unique_1:8)
RAX = COPY(unique_7:8)
```

</details>

<details>
<summary><code>0x0000000000001031</code> &nbsp; <code>MOVZX EAX,word ptr [RAX]</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_10:2 = LOAD<ram>(RAX)
EAX = INT_ZEXT(unique_10:2)
RAX = INT_ZEXT(EAX)
```

</details>

<details>
<summary><code>0x0000000000001034</code> &nbsp; <code>TEST EAX,EAX</code> &nbsp; &middot; &nbsp; 9 Low P-Code ops</summary>

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_11:4 = INT_AND(EAX, EAX)
SF = INT_SLESS(unique_11:4, 0x0:4)
ZF = INT_EQUAL(unique_11:4, 0x0:4)
unique_3:4 = INT_AND(unique_11:4, 0xff:4)
unique_4:1 = POPCOUNT(unique_3:4)
unique_5:1 = INT_AND(unique_4:1, 0x1:1)
PF = INT_EQUAL(unique_5:1, 0x0:1)
```

</details>

<details>
<summary><code>0x0000000000001036</code> &nbsp; <code>JZ 0x1056</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
CBRANCH(loc_0x1056, ZF)
```

</details>

<details>
<summary><code>0x0000000000001038</code> &nbsp; <code>MOV RAX,qword ptr [RSP + 0x20]</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_1:8 = INT_ADD(0x20:8, RSP)
unique_7:8 = LOAD<ram>(unique_1:8)
RAX = COPY(unique_7:8)
```

</details>

<details>
<summary><code>0x000000000000103d</code> &nbsp; <code>ADD RAX,0x2</code> &nbsp; &middot; &nbsp; 9 Low P-Code ops</summary>

```text
CF = INT_CARRY(RAX, 0x2:8)
OF = INT_SCARRY(RAX, 0x2:8)
RAX = INT_ADD(RAX, 0x2:8)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_3:8 = INT_AND(RAX, 0xff:8)
unique_4:1 = POPCOUNT(unique_3:8)
unique_5:1 = INT_AND(unique_4:1, 0x1:1)
PF = INT_EQUAL(unique_5:1, 0x0:1)
```

</details>

<details>
<summary><code>0x0000000000001041</code> &nbsp; <code>MOV qword ptr [RSP + 0x20],RAX</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_1:8 = INT_ADD(0x20:8, RSP)
unique_2:8 = COPY(RAX)
STORE<ram>(unique_1:8, unique_2:8)
```

</details>

<details>
<summary><code>0x0000000000001046</code> &nbsp; <code>MOV RAX,qword ptr [RSP + 0x28]</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_1:8 = INT_ADD(0x28:8, RSP)
unique_7:8 = LOAD<ram>(unique_1:8)
RAX = COPY(unique_7:8)
```

</details>

<details>
<summary><code>0x000000000000104b</code> &nbsp; <code>SUB RAX,0x1</code> &nbsp; &middot; &nbsp; 9 Low P-Code ops</summary>

```text
CF = INT_LESS(RAX, 0x1:8)
OF = INT_SBORROW(RAX, 0x1:8)
RAX = INT_SUB(RAX, 0x1:8)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_3:8 = INT_AND(RAX, 0xff:8)
unique_4:1 = POPCOUNT(unique_3:8)
unique_5:1 = INT_AND(unique_4:1, 0x1:1)
PF = INT_EQUAL(unique_5:1, 0x0:1)
```

</details>

<details>
<summary><code>0x000000000000104f</code> &nbsp; <code>MOV qword ptr [RSP + 0x28],RAX</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_1:8 = INT_ADD(0x28:8, RSP)
unique_2:8 = COPY(RAX)
STORE<ram>(unique_1:8, unique_2:8)
```

</details>

<details>
<summary><code>0x0000000000001054</code> &nbsp; <code>JMP 0x1024</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
BRANCH(loc_0x1024)
```

</details>

<details>
<summary><code>0x0000000000001056</code> &nbsp; <code>CMP qword ptr [RSP + 0x28],0x0</code> &nbsp; &middot; &nbsp; 12 Low P-Code ops</summary>

```text
unique_1:8 = INT_ADD(0x28:8, RSP)
unique_7:8 = LOAD<ram>(unique_1:8)
unique_8:8 = COPY(unique_7:8)
CF = INT_LESS(unique_8:8, 0x0:8)
OF = INT_SBORROW(unique_8:8, 0x0:8)
unique_9:8 = INT_SUB(unique_8:8, 0x0:8)
SF = INT_SLESS(unique_9:8, 0x0:8)
ZF = INT_EQUAL(unique_9:8, 0x0:8)
unique_3:8 = INT_AND(unique_9:8, 0xff:8)
unique_4:1 = POPCOUNT(unique_3:8)
unique_5:1 = INT_AND(unique_4:1, 0x1:1)
PF = INT_EQUAL(unique_5:1, 0x0:1)
```

</details>

<details>
<summary><code>0x000000000000105c</code> &nbsp; <code>JNZ 0x1066</code> &nbsp; &middot; &nbsp; 2 Low P-Code ops</summary>

```text
unique_12:1 = BOOL_NEGATE(ZF)
CBRANCH(loc_0x1066, unique_12:1)
```

</details>

<details>
<summary><code>0x000000000000105e</code> &nbsp; <code>MOV dword ptr [RSP + 0x8],0x80070057</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_1:8 = INT_ADD(0x8:8, RSP)
unique_6:4 = COPY(0x80070057:4)
STORE<ram>(unique_1:8, unique_6:4)
```

</details>

<details>
<summary><code>0x0000000000001066</code> &nbsp; <code>CMP qword ptr [RSP + 0x30],0x0</code> &nbsp; &middot; &nbsp; 12 Low P-Code ops</summary>

```text
unique_1:8 = INT_ADD(0x30:8, RSP)
unique_7:8 = LOAD<ram>(unique_1:8)
unique_8:8 = COPY(unique_7:8)
CF = INT_LESS(unique_8:8, 0x0:8)
OF = INT_SBORROW(unique_8:8, 0x0:8)
unique_9:8 = INT_SUB(unique_8:8, 0x0:8)
SF = INT_SLESS(unique_9:8, 0x0:8)
ZF = INT_EQUAL(unique_9:8, 0x0:8)
unique_3:8 = INT_AND(unique_9:8, 0xff:8)
unique_4:1 = POPCOUNT(unique_3:8)
unique_5:1 = INT_AND(unique_4:1, 0x1:1)
PF = INT_EQUAL(unique_5:1, 0x0:1)
```

</details>

<details>
<summary><code>0x000000000000106c</code> &nbsp; <code>JZ 0x1097</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
CBRANCH(loc_0x1097, ZF)
```

</details>

<details>
<summary><code>0x000000000000106e</code> &nbsp; <code>CMP dword ptr [RSP + 0x8],0x0</code> &nbsp; &middot; &nbsp; 12 Low P-Code ops</summary>

```text
unique_1:8 = INT_ADD(0x8:8, RSP)
unique_13:4 = LOAD<ram>(unique_1:8)
unique_14:4 = COPY(unique_13:4)
CF = INT_LESS(unique_14:4, 0x0:4)
OF = INT_SBORROW(unique_14:4, 0x0:4)
unique_15:4 = INT_SUB(unique_14:4, 0x0:4)
SF = INT_SLESS(unique_15:4, 0x0:4)
ZF = INT_EQUAL(unique_15:4, 0x0:4)
unique_3:4 = INT_AND(unique_15:4, 0xff:4)
unique_4:1 = POPCOUNT(unique_3:4)
unique_5:1 = INT_AND(unique_4:1, 0x1:1)
PF = INT_EQUAL(unique_5:1, 0x0:1)
```

</details>

<details>
<summary><code>0x0000000000001073</code> &nbsp; <code>JL 0x108b</code> &nbsp; &middot; &nbsp; 2 Low P-Code ops</summary>

```text
unique_16:1 = INT_NOTEQUAL(OF, SF)
CBRANCH(loc_0x108b, unique_16:1)
```

</details>

<details>
<summary><code>0x0000000000001075</code> &nbsp; <code>MOV RAX,qword ptr [RSP + 0x28]</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_1:8 = INT_ADD(0x28:8, RSP)
unique_7:8 = LOAD<ram>(unique_1:8)
RAX = COPY(unique_7:8)
```

</details>

<details>
<summary><code>0x000000000000107a</code> &nbsp; <code>MOV RCX,qword ptr [RSP]</code> &nbsp; &middot; &nbsp; 2 Low P-Code ops</summary>

```text
unique_7:8 = LOAD<ram>(RSP)
RCX = COPY(unique_7:8)
```

</details>

<details>
<summary><code>0x000000000000107e</code> &nbsp; <code>SUB RCX,RAX</code> &nbsp; &middot; &nbsp; 9 Low P-Code ops</summary>

```text
CF = INT_LESS(RCX, RAX)
OF = INT_SBORROW(RCX, RAX)
RCX = INT_SUB(RCX, RAX)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_3:8 = INT_AND(RCX, 0xff:8)
unique_4:1 = POPCOUNT(unique_3:8)
unique_5:1 = INT_AND(unique_4:1, 0x1:1)
PF = INT_EQUAL(unique_5:1, 0x0:1)
```

</details>

<details>
<summary><code>0x0000000000001081</code> &nbsp; <code>MOV RAX,qword ptr [RSP + 0x30]</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_1:8 = INT_ADD(0x30:8, RSP)
unique_7:8 = LOAD<ram>(unique_1:8)
RAX = COPY(unique_7:8)
```

</details>

<details>
<summary><code>0x0000000000001086</code> &nbsp; <code>MOV qword ptr [RAX],RCX</code> &nbsp; &middot; &nbsp; 2 Low P-Code ops</summary>

```text
unique_2:8 = COPY(RCX)
STORE<ram>(RAX, unique_2:8)
```

</details>

<details>
<summary><code>0x0000000000001089</code> &nbsp; <code>JMP 0x1097</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
BRANCH(loc_0x1097)
```

</details>

<details>
<summary><code>0x000000000000108b</code> &nbsp; <code>MOV RAX,qword ptr [RSP + 0x30]</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_1:8 = INT_ADD(0x30:8, RSP)
unique_7:8 = LOAD<ram>(unique_1:8)
RAX = COPY(unique_7:8)
```

</details>

<details>
<summary><code>0x0000000000001090</code> &nbsp; <code>MOV qword ptr [RAX],0x0</code> &nbsp; &middot; &nbsp; 2 Low P-Code ops</summary>

```text
unique_2:8 = COPY(0x0:8)
STORE<ram>(RAX, unique_2:8)
```

</details>

<details>
<summary><code>0x0000000000001097</code> &nbsp; <code>MOV EAX,dword ptr [RSP + 0x8]</code> &nbsp; &middot; &nbsp; 4 Low P-Code ops</summary>

```text
unique_1:8 = INT_ADD(0x8:8, RSP)
unique_13:4 = LOAD<ram>(unique_1:8)
EAX = COPY(unique_13:4)
RAX = INT_ZEXT(EAX)
```

</details>

<details>
<summary><code>0x000000000000109b</code> &nbsp; <code>ADD RSP,0x18</code> &nbsp; &middot; &nbsp; 9 Low P-Code ops</summary>

```text
CF = INT_CARRY(RSP, 0x18:8)
OF = INT_SCARRY(RSP, 0x18:8)
RSP = INT_ADD(RSP, 0x18:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_3:8 = INT_AND(RSP, 0xff:8)
unique_4:1 = POPCOUNT(unique_3:8)
unique_5:1 = INT_AND(unique_4:1, 0x1:1)
PF = INT_EQUAL(unique_5:1, 0x0:1)
```

</details>

<details>
<summary><code>0x000000000000109f</code> &nbsp; <code>RET</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
register_0x288:8 = LOAD<ram>(RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(register_0x288:8)
```

</details>

</details>

## Decompiled C

```c

long __cdecl StringLengthWorkerW(wchar_t * param_1,__uint64 param_2,__uint64 * param_3)

{
  wchar_t * local_res8;
  __uint64 local_res10;
  int local_10;

  local_10 = 0;
  local_res10 = param_2;
  for (local_res8 = param_1; (local_res10 != 0 && (*local_res8 != L'\0'));
      local_res8 = local_res8 + 1) {
    local_res10 = local_res10 - 1;
  }
  if (local_res10 == 0) {
    local_10 = -0x7ff8ffa9;
  }
  if (param_3 != (__uint64 *)0x0) {
    if (local_10 < 0) {
      *param_3 = 0;
    }
    else {
      *param_3 = param_2 - local_res10;
    }
  }
  return local_10;
}
```

## High P-Code SSA graph

Operation nodes include sequence, opcode, source address, and block; varnode nodes include storage, width, and high-variable name. Edges show input slots and phi predecessor routing.

<details>
<summary>Show Mermaid SSA graph</summary>

```mermaid
flowchart LR
  vn_91["v91 · ZF · 1 bytes"]
  vn_105["v105 · 0x1056 · 1 bytes"]
  vn_115["v115 · unique_1 · 2 bytes"]
  vn_116["v116 · const:native_object_1 · 8 bytes"]
  vn_132["v132 · ZF · 1 bytes"]
  vn_146["v146 · 0x1056 · 1 bytes"]
  vn_162["v162 · RAX · 8 bytes · local_res8"]
  vn_204["v204 · RAX · 8 bytes · local_res10"]
  vn_232["v232 · 0x1024 · 1 bytes"]
  vn_253["v253 · ZF · 1 bytes"]
  vn_269["v269 · 0x1066 · 1 bytes"]
  vn_299["v299 · ZF · 1 bytes"]
  vn_313["v313 · 0x1097 · 1 bytes"]
  vn_332["v332 · SF · 1 bytes"]
  vn_334["v334 · 0x0 · 4 bytes"]
  vn_352["v352 · 0x108b · 1 bytes"]
  vn_373["v373 · RCX · 8 bytes"]
  vn_403["v403 · const:native_object_1 · 8 bytes"]
  vn_406["v406 · 0x1097 · 1 bytes"]
  vn_460["v460 · const:native_object_1 · 8 bytes"]
  vn_463["v463 · 0x0 · 8 bytes"]
  vn_464["v464 · EAX · 4 bytes"]
  vn_465["v465 · RCX · 8 bytes · param_1"]
  vn_466["v466 · RDX · 8 bytes · param_2"]
  vn_467["v467 · R8 · 8 bytes · param_3"]
  vn_681["v681 · 0x0 · 4 bytes"]
  vn_686["v686 · 0x0 · 8 bytes"]
  vn_702["v702 · 0x0 · 8 bytes"]
  vn_706["v706 · 0x80070057 · 4 bytes"]
  vn_710["v710 · 0x0 · 8 bytes"]
  vn_725["v725 · 0x0 · 8 bytes"]
  vn_730["v730 · 0x0 · 2 bytes"]
  vn_734["v734 · stack:0xfffffffffffffff0 · 4 bytes · local_10"]
  vn_744["v744 · stack:0xfffffffffffffff0 · 4 bytes · local_10"]
  vn_752["v752 · stack:0x8 · 8 bytes · local_res8"]
  vn_755["v755 · stack:0x10 · 8 bytes · local_res10"]
  vn_758["v758 · stack:0xfffffffffffffff0 · 4 bytes · local_10"]
  vn_761["v761 · 0x1 · 8 bytes"]
  vn_762["v762 · 0x2 · 8 bytes"]
  vn_764["v764 · 0x1 · 8 bytes"]
  vn_765["v765 · unique_2 · 8 bytes · local_res8"]
  vn_766["v766 · unique_3 · 8 bytes · local_res10"]
  op_20{"op 20 · copy · 0x0000000000001013 · block 0"}
  vn_681 -->|"in 0"| op_20
  op_20 -->|out| vn_734
  op_33{"op 33 · != · 0x0000000000001024 · block 1"}
  vn_755 -->|"in 0"| op_33
  vn_686 -->|"in 1"| op_33
  op_33 -->|out| vn_91
  op_38{"op 38 · goto · 0x000000000000102a · block 1"}
  vn_105 -->|"in 0"| op_38
  vn_91 -->|"in 1"| op_38
  op_42{"op 42 · load · 0x0000000000001031 · block 2"}
  vn_116 -->|"in 0"| op_42
  vn_752 -->|"in 1"| op_42
  op_42 -->|out| vn_115
  op_49{"op 49 · != · 0x0000000000001034 · block 2"}
  vn_115 -->|"in 0"| op_49
  vn_730 -->|"in 1"| op_49
  op_49 -->|out| vn_132
  op_54{"op 54 · goto · 0x0000000000001036 · block 2"}
  vn_146 -->|"in 0"| op_54
  vn_132 -->|"in 1"| op_54
  op_75{"op 75 · - · 0x000000000000104b · block 10"}
  vn_755 -->|"in 0"| op_75
  vn_764 -->|"in 1"| op_75
  op_75 -->|out| vn_204
  op_85{"op 85 · goto · 0x0000000000001054 · block 10"}
  vn_232 -->|"in 0"| op_85
  op_93{"op 93 · == · 0x0000000000001056 · block 3"}
  vn_755 -->|"in 0"| op_93
  vn_702 -->|"in 1"| op_93
  op_93 -->|out| vn_253
  op_99{"op 99 · goto · 0x000000000000105c · block 3"}
  vn_269 -->|"in 0"| op_99
  vn_253 -->|"in 1"| op_99
  op_102{"op 102 · copy · 0x000000000000105e · block 4"}
  vn_706 -->|"in 0"| op_102
  op_102 -->|out| vn_744
  op_110{"op 110 · != · 0x0000000000001066 · block 5"}
  vn_467 -->|"in 0"| op_110
  vn_710 -->|"in 1"| op_110
  op_110 -->|out| vn_299
  op_115{"op 115 · goto · 0x000000000000106c · block 5"}
  vn_313 -->|"in 0"| op_115
  vn_299 -->|"in 1"| op_115
  op_122{"op 122 · &lt; · 0x000000000000106e · block 6"}
  vn_758 -->|"in 0"| op_122
  vn_334 -->|"in 1"| op_122
  op_122 -->|out| vn_332
  op_129{"op 129 · goto · 0x0000000000001073 · block 6"}
  vn_352 -->|"in 0"| op_129
  vn_332 -->|"in 1"| op_129
  op_137{"op 137 · - · 0x000000000000107e · block 8"}
  vn_466 -->|"in 0"| op_137
  vn_755 -->|"in 1"| op_137
  op_137 -->|out| vn_373
  op_148{"op 148 · store · 0x0000000000001086 · block 8"}
  vn_403 -->|"in 0"| op_148
  vn_467 -->|"in 1"| op_148
  vn_373 -->|"in 2"| op_148
  op_149{"op 149 · goto · 0x0000000000001089 · block 8"}
  vn_406 -->|"in 0"| op_149
  op_165{"op 165 · return · 0x000000000000109f · block 9"}
  vn_463 -->|"in 0"| op_165
  vn_464 -->|"in 1"| op_165
  op_170{"op 170 · store · 0x0000000000001090 · block 7"}
  vn_460 -->|"in 0"| op_170
  vn_467 -->|"in 1"| op_170
  vn_725 -->|"in 2"| op_170
  op_175{"op 175 · copy · 0x000000000000109f · block 9"}
  vn_758 -->|"in 0"| op_175
  op_175 -->|out| vn_464
  op_243{"op 243 · MULTIEQUAL · 0x0000000000001024 · block 1"}
  vn_765 -->|"in 0 from block 0 / out 0 / in 0"| op_243
  vn_162 -->|"in 1 from block 10 / out 0 / in 1"| op_243
  op_243 -->|out| vn_752
  op_244{"op 244 · MULTIEQUAL · 0x0000000000001024 · block 1"}
  vn_766 -->|"in 0 from block 0 / out 0 / in 0"| op_244
  vn_204 -->|"in 1 from block 10 / out 0 / in 1"| op_244
  op_244 -->|out| vn_755
  op_245{"op 245 · MULTIEQUAL · 0x0000000000001066 · block 5"}
  vn_734 -->|"in 0 from block 3 / out 0 / in 0"| op_245
  vn_744 -->|"in 1 from block 4 / out 0 / in 1"| op_245
  op_245 -->|out| vn_758
  op_246{"op 246 · + · 0x000000000000103d · block 10"}
  vn_752 -->|"in 0"| op_246
  vn_761 -->|"in 1"| op_246
  vn_762 -->|"in 2"| op_246
  op_246 -->|out| vn_162
  op_247{"op 247 · copy · 0x0000000000001020 · block 0"}
  vn_465 -->|"in 0"| op_247
  op_247 -->|out| vn_765
  op_248{"op 248 · copy · 0x0000000000001020 · block 0"}
  vn_466 -->|"in 0"| op_248
  op_248 -->|out| vn_766
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_91 varnode
  class vn_105 varnode
  class vn_115 varnode
  class vn_116 varnode
  class vn_132 varnode
  class vn_146 varnode
  class vn_162 varnode
  class vn_204 varnode
  class vn_232 varnode
  class vn_253 varnode
  class vn_269 varnode
  class vn_299 varnode
  class vn_313 varnode
  class vn_332 varnode
  class vn_334 varnode
  class vn_352 varnode
  class vn_373 varnode
  class vn_403 varnode
  class vn_406 varnode
  class vn_460 varnode
  class vn_463 varnode
  class vn_464 varnode
  class vn_465 varnode
  class vn_466 varnode
  class vn_467 varnode
  class vn_681 varnode
  class vn_686 varnode
  class vn_702 varnode
  class vn_706 varnode
  class vn_710 varnode
  class vn_725 varnode
  class vn_730 varnode
  class vn_734 varnode
  class vn_744 varnode
  class vn_752 varnode
  class vn_755 varnode
  class vn_758 varnode
  class vn_761 varnode
  class vn_762 varnode
  class vn_764 varnode
  class vn_765 varnode
  class vn_766 varnode
  class op_20 operation
  class op_33 operation
  class op_38 operation
  class op_42 operation
  class op_49 operation
  class op_54 operation
  class op_75 operation
  class op_85 operation
  class op_93 operation
  class op_99 operation
  class op_102 operation
  class op_110 operation
  class op_115 operation
  class op_122 operation
  class op_129 operation
  class op_137 operation
  class op_148 operation
  class op_149 operation
  class op_165 operation
  class op_170 operation
  class op_175 operation
  class op_243 operation
  class op_244 operation
  class op_245 operation
  class op_246 operation
  class op_247 operation
  class op_248 operation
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
    <return_type varref="0x1d0">
      <type color="0x2" id="0xc0feab7b6c91c567">long</type>
      <syntax></syntax>
      <syntax></syntax>
    </return_type>
    <syntax> </syntax>
    <syntax color="0x0">__cdecl</syntax>
    <syntax> </syntax>
    <funcname color="0x3">StringLengthWorkerW</funcname>
    <syntax></syntax>
    <syntax open="82">(</syntax>
    <syntax></syntax>
    <vardecl symref="0x4000000000000000">
      <type color="0x2" id="0xe36861725f7458ad">wchar_t *</type>
      <syntax> </syntax>
      <variable color="0x6">param_1</variable>
    </vardecl>
    <syntax></syntax>
    <syntax>,</syntax>
    <syntax></syntax>
    <vardecl symref="0x4000000000000001">
      <type color="0x2" id="0xdfa120c290219daf">__uint64</type>
      <syntax> </syntax>
      <variable color="0x6">param_2</variable>
    </vardecl>
    <syntax></syntax>
    <syntax>,</syntax>
    <syntax></syntax>
    <vardecl symref="0x4000000000000002">
      <type color="0x2" id="0xe0c290219daf7fcb">__uint64 *</type>
      <syntax> </syntax>
      <variable color="0x6">param_3</variable>
    </vardecl>
    <syntax></syntax>
    <syntax close="82">)</syntax>
  </funcproto>
  <break indent="0"/>
  <syntax></syntax>
  <break indent="0"/>
  <syntax>{</syntax>
  <break indent="2"/>
  <vardecl symref="0x400000000000000b">
    <type color="0x2" id="0xe36861725f7458ad">wchar_t *</type>
    <syntax> </syntax>
    <variable color="0x4">local_res8</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x400000000000000c">
    <type color="0x2" id="0xdfa120c290219daf">__uint64</type>
    <syntax> </syntax>
    <variable color="0x4">local_res10</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x400000000000000a">
    <type color="0x2" id="0xc00000fe2e3c3bdf">int</type>
    <syntax> </syntax>
    <variable color="0x4">local_10</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <block blockref="0">
    <block blockref="0">
      <block blockref="0">
        <syntax></syntax>
        <break indent="2"/>
        <statement opref="0x14">
          <variable color="0x4" varref="0x2de" opref="0x14">local_10</variable>
          <syntax> </syntax>
          <op opref="0x14">=</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x2a9" opref="0x14">0</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="2"/>
        <statement opref="0xf8">
          <variable color="0x4" varref="0x2fe" opref="0xf8">local_res10</variable>
          <syntax> </syntax>
          <op opref="0xf8">=</op>
          <syntax> </syntax>
          <variable color="0x6" varref="0x1d2" opref="0xf8">param_2</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
      </block>
      <block blockref="1">
        <break indent="2"/>
        <op color="0x0" opref="0x36">for</op>
        <syntax> </syntax>
        <syntax open="104">(</syntax>
        <syntax></syntax>
        <statement opref="0xf7">
          <variable color="0x4" varref="0x2fd" opref="0xf7">local_res8</variable>
          <syntax> </syntax>
          <op opref="0xf7">=</op>
          <syntax> </syntax>
          <variable color="0x6" varref="0x1d1" opref="0xf7">param_1</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <syntax> </syntax>
        <syntax open="107">(</syntax>
        <syntax></syntax>
        <statement opref="0x26">
          <variable color="0x4" varref="0x2f3" opref="0x21">local_res10</variable>
          <syntax> </syntax>
          <op opref="0x21">!=</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x2ae" opref="0x21">0</variable>
        </statement>
        <syntax> </syntax>
        <op>&amp;&amp;</op>
        <syntax> </syntax>
        <syntax open="111">(</syntax>
        <syntax></syntax>
        <statement opref="0x36">
          <op opref="0x2a">*</op>
          <syntax></syntax>
          <variable color="0x4" varref="0x2f0" opref="0x2a">local_res8</variable>
          <syntax> </syntax>
          <op opref="0x31">!=</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x2da" opref="0x31">L&apos;\0&apos;</variable>
        </statement>
        <syntax></syntax>
        <syntax close="111">)</syntax>
        <syntax></syntax>
        <syntax close="107">)</syntax>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="6"/>
        <statement opref="0xf6">
          <variable color="0x4" varref="0xa2" opref="0xf6">local_res8</variable>
          <syntax> </syntax>
          <op opref="0xf6">=</op>
          <syntax> </syntax>
          <variable color="0x4" varref="0x2f0" opref="0xf6">local_res8</variable>
          <syntax> </syntax>
          <op opref="0xf6">+</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x2f9" opref="0xf6">1</variable>
        </statement>
        <syntax></syntax>
        <syntax close="104">)</syntax>
        <syntax> </syntax>
        <syntax>{</syntax>
        <block blockref="10">
          <break indent="4"/>
          <statement opref="0x4b">
            <variable color="0x4" varref="0xcc" opref="0x4b">local_res10</variable>
            <syntax> </syntax>
            <op opref="0x4b">=</op>
            <syntax> </syntax>
            <variable color="0x4" varref="0x2f3" opref="0x4b">local_res10</variable>
            <syntax> </syntax>
            <op opref="0x4b">-</op>
            <syntax> </syntax>
            <variable color="0x5" varref="0x2fc" opref="0x4b">1</variable>
          </statement>
          <syntax></syntax>
          <syntax>;</syntax>
        </block>
        <break indent="2"/>
        <syntax>}</syntax>
      </block>
      <block blockref="3">
        <break indent="2"/>
        <op color="0x0" opref="0x63">if</op>
        <syntax> </syntax>
        <syntax open="125">(</syntax>
        <syntax></syntax>
        <variable color="0x4" varref="0x2f3" opref="0x5d">local_res10</variable>
        <syntax> </syntax>
        <op opref="0x5d">==</op>
        <syntax> </syntax>
        <variable color="0x5" varref="0x2be" opref="0x5d">0</variable>
        <syntax></syntax>
        <syntax close="125">)</syntax>
        <syntax> </syntax>
        <syntax>{</syntax>
        <block blockref="4">
          <break indent="4"/>
          <statement opref="0x66">
            <variable color="0x4" varref="0x2e8" opref="0x66">local_10</variable>
            <syntax> </syntax>
            <op opref="0x66">=</op>
            <syntax> </syntax>
            <variable color="0x5" varref="0x2c2" opref="0x66">-0x7ff8ffa9</variable>
          </statement>
          <syntax></syntax>
          <syntax>;</syntax>
        </block>
        <break indent="2"/>
        <syntax>}</syntax>
      </block>
      <block blockref="5"/>
      <break indent="2"/>
      <op color="0x0" opref="0x73">if</op>
      <syntax> </syntax>
      <syntax open="132">(</syntax>
      <syntax></syntax>
      <variable color="0x6" varref="0x1d3" opref="0x6e">param_3</variable>
      <syntax> </syntax>
      <op opref="0x6e">!=</op>
      <syntax> </syntax>
      <syntax open="135">(</syntax>
      <syntax></syntax>
      <type color="0x2" id="0xe0c290219daf7fcb">__uint64 *</type>
      <syntax></syntax>
      <syntax></syntax>
      <syntax></syntax>
      <syntax close="135">)</syntax>
      <syntax></syntax>
      <variable color="0x5" varref="0x2c6" opref="0x6e">0x0</variable>
      <syntax></syntax>
      <syntax close="132">)</syntax>
      <syntax> </syntax>
      <syntax>{</syntax>
      <block blockref="6">
        <break indent="4"/>
        <op color="0x0" opref="0x81">if</op>
        <syntax> </syntax>
        <syntax open="139">(</syntax>
        <syntax></syntax>
        <variable color="0x4" varref="0x2f6" opref="0x7a">local_10</variable>
        <syntax> </syntax>
        <op opref="0x7a">&lt;</op>
        <syntax> </syntax>
        <variable color="0x5" varref="0x14e" opref="0x7a">0</variable>
        <syntax></syntax>
        <syntax close="139">)</syntax>
        <syntax> </syntax>
        <syntax>{</syntax>
        <block blockref="7">
          <break indent="6"/>
          <statement opref="0xaa">
            <op opref="0xaa">*</op>
            <syntax></syntax>
            <variable color="0x6" varref="0x1d3" opref="0xaa">param_3</variable>
            <syntax> </syntax>
            <op opref="0xaa">=</op>
            <syntax> </syntax>
            <variable color="0x5" varref="0x2d5" opref="0xaa">0</variable>
          </statement>
          <syntax></syntax>
          <syntax>;</syntax>
        </block>
        <break indent="4"/>
        <syntax>}</syntax>
        <break indent="4"/>
        <syntax color="0x0">else</syntax>
        <syntax> </syntax>
        <syntax>{</syntax>
        <block blockref="8">
          <break indent="6"/>
          <statement opref="0x94">
            <op opref="0x94">*</op>
            <syntax></syntax>
            <variable color="0x6" varref="0x1d3" opref="0x94">param_3</variable>
            <syntax> </syntax>
            <op opref="0x94">=</op>
            <syntax> </syntax>
            <variable color="0x6" varref="0x1d2" opref="0x89">param_2</variable>
            <syntax> </syntax>
            <op opref="0x89">-</op>
            <syntax> </syntax>
            <variable color="0x4" varref="0x2f3" opref="0x89">local_res10</variable>
          </statement>
          <syntax></syntax>
          <syntax>;</syntax>
        </block>
        <break indent="4"/>
        <syntax>}</syntax>
      </block>
      <break indent="2"/>
      <syntax>}</syntax>
    </block>
    <block blockref="9">
      <break indent="2"/>
      <statement opref="0xa5">
        <op color="0x0" opref="0xa5">return</op>
        <syntax> </syntax>
        <variable color="0x4" varref="0x2f6" opref="0xaf">local_10</variable>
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
