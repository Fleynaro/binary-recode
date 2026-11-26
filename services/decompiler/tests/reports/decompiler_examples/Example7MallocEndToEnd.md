# Example7MallocEndToEnd

## Overview

> Example 7: the complete Visual Studio malloc function. The current native model represents HeapAlloc as an indirect call and recovers an int8 result rather than the LPVOID shown in TEST/dec_code_examples/7.md.

| Fact | Value |
| --- | --- |
| Entry | `0x000000014170f4e8` |
| Function interval (end exclusive) | `[0x000000014170f4e8, 0x000000014170f59e)` |
| Input size | 182 bytes |
| Decoded instructions / Low P-Code operations | 47 / 176 |
| Native SSA operations / varnodes | 93 / 155 |
| Decoder | addrsize=2, opsize=1, rexprefix=0, longMode=1 |

## Exact function bytes

<details>
<summary>Show exact input bytes</summary>

```text
48 89 5c 24 08 48 89 74 24 10 57 48 83 ec 20 48
8b d9 48 83 f9 e0 77 7c bf 01 00 00 00 48 85 c9
48 0f 45 f9 48 8b 0d f5 93 5d 01 48 85 c9 75 20
e8 e3 54 00 00 b9 1e 00 00 00 e8 4d 55 00 00 b9
ff 00 00 00 e8 b3 1d 00 00 48 8b 0d d0 93 5d 01
4c 8b c7 33 d2 ff 15 e5 6d 07 00 48 8b f0 48 85
c0 75 2c 39 05 ef 9e 5d 01 74 0e 48 8b cb e8 a5
f5 00 00 85 c0 74 0d eb ab e8 9e 1a 00 00 c7 00
0c 00 00 00 e8 93 1a 00 00 c7 00 0c 00 00 00 48
8b c6 eb 12 e8 7f f5 00 00 e8 7e 1a 00 00 c7 00
0c 00 00 00 33 c0 48 8b 5c 24 30 48 8b 74 24 38
48 83 c4 20 5f c3
```

</details>

## Decompiler input

<details>
<summary>Show symbols, signature, variables, types, and decoder context</summary>

- **Input mode:** bounded x86-64 function bytes decoded with `x86-64.sla`
- **Entry:** `0x000000014170f4e8`
- **Function end (exclusive):** `0x000000014170f59e`
- **Context:** addrsize=2, opsize=1, rexprefix=0, longMode=1

### Input symbols

| Address | Name | Namespace | Kind | Type / size | Attributes |
| --- | --- | --- | --- | --- | --- |
| `0x000000014170f4e8` | malloc | _global_ | function | _unspecified_ | _none_ |
| `0x0000000141711004` | __doserrno | _global_ | function | _unspecified_ | _none_ |
| `0x00000001417112e4` | __crtExitProcess | _global_ | function | _unspecified_ | _none_ |
| `0x0000000141714a00` | _FF_MSGBANNER | _global_ | function | _unspecified_ | _none_ |
| `0x0000000141714a74` | FUN_141714a74 | _global_ | function | _unspecified_ | _none_ |
| `0x000000014171eb00` | _callnewh | _global_ | function | _unspecified_ | _none_ |

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | void * |
| Calling convention | __cdecl |
| Full prototype | void * __cdecl (size_t _Size @ register:0x0000000000000008:8) → register:0x0000000000000000:8 |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| _Size | size_t | `register:0x0000000000000008:8` |

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| local_res8 | undefined8 | `stack:0x0000000000000008:8` | 0 | no |
| local_res10 | undefined8 | `stack:0x0000000000000010:8` | 0 | no |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| size_t | 8 bytes | unsigned integer | true | _no additional definition_ |
| void | 1 bytes | void | true | _no additional definition_ |
| void * | 8 bytes | pointer | true | Element type: void |
| undefined8 | _description unavailable_ | _unclassified_ |  | _Type provider returned no matching record._ |

</details>

## Low P-Code + ASM

Each instruction expands to its decoded ASM and corresponding readable Low P-Code.

<details>
<summary>Show 47 instructions and 176 Low P-Code operations</summary>

<details>
<summary><code>0x000000014170f4e8</code> &nbsp; <code>MOV qword ptr [RSP + 0x8],RBX</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_1:8 = INT_ADD(0x8:8, RSP)
unique_2:8 = COPY(RBX)
STORE<ram>(unique_1:8, unique_2:8)
```

</details>

<details>
<summary><code>0x000000014170f4ed</code> &nbsp; <code>MOV qword ptr [RSP + 0x10],RSI</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_1:8 = INT_ADD(0x10:8, RSP)
unique_2:8 = COPY(RSI)
STORE<ram>(unique_1:8, unique_2:8)
```

</details>

<details>
<summary><code>0x000000014170f4f2</code> &nbsp; <code>PUSH RDI</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_3:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE<ram>(RSP, unique_3:8)
```

</details>

<details>
<summary><code>0x000000014170f4f3</code> &nbsp; <code>SUB RSP,0x20</code> &nbsp; &middot; &nbsp; 9 Low P-Code ops</summary>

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
<summary><code>0x000000014170f4f7</code> &nbsp; <code>MOV RBX,RCX</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
RBX = COPY(RCX)
```

</details>

<details>
<summary><code>0x000000014170f4fa</code> &nbsp; <code>CMP RCX,-0x20</code> &nbsp; &middot; &nbsp; 10 Low P-Code ops</summary>

```text
unique_7:8 = COPY(RCX)
CF = INT_LESS(unique_7:8, 0xffffffffffffffe0:8)
OF = INT_SBORROW(unique_7:8, 0xffffffffffffffe0:8)
unique_8:8 = INT_SUB(unique_7:8, 0xffffffffffffffe0:8)
SF = INT_SLESS(unique_8:8, 0x0:8)
ZF = INT_EQUAL(unique_8:8, 0x0:8)
unique_4:8 = INT_AND(unique_8:8, 0xff:8)
unique_5:1 = POPCOUNT(unique_4:8)
unique_6:1 = INT_AND(unique_5:1, 0x1:1)
PF = INT_EQUAL(unique_6:1, 0x0:1)
```

</details>

<details>
<summary><code>0x000000014170f4fe</code> &nbsp; <code>JA 0x14170f57c</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_9:1 = BOOL_OR(CF, ZF)
unique_10:1 = BOOL_NEGATE(unique_9:1)
CBRANCH(loc_0x14170f57c, unique_10:1)
```

</details>

<details>
<summary><code>0x000000014170f500</code> &nbsp; <code>MOV EDI,0x1</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
RDI = COPY(0x1:8)
```

</details>

<details>
<summary><code>0x000000014170f505</code> &nbsp; <code>TEST RCX,RCX</code> &nbsp; &middot; &nbsp; 9 Low P-Code ops</summary>

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_11:8 = INT_AND(RCX, RCX)
SF = INT_SLESS(unique_11:8, 0x0:8)
ZF = INT_EQUAL(unique_11:8, 0x0:8)
unique_4:8 = INT_AND(unique_11:8, 0xff:8)
unique_5:1 = POPCOUNT(unique_4:8)
unique_6:1 = INT_AND(unique_5:1, 0x1:1)
PF = INT_EQUAL(unique_6:1, 0x0:1)
```

</details>

<details>
<summary><code>0x000000014170f508</code> &nbsp; <code>CMOVNZ RDI,RCX</code> &nbsp; &middot; &nbsp; 5 Low P-Code ops</summary>

```text
unique_12:1 = BOOL_NEGATE(ZF)
unique_13:8 = COPY(RCX)
unique_14:1 = BOOL_NEGATE(unique_12:1)
CBRANCH(loc_0x14170f50c, unique_14:1)
RDI = COPY(unique_13:8)
```

</details>

<details>
<summary><code>0x000000014170f50c</code> &nbsp; <code>MOV RCX,qword ptr [0x142ce8908]</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
RCX = COPY(ram_0x142ce8908:8)
```

</details>

<details>
<summary><code>0x000000014170f513</code> &nbsp; <code>TEST RCX,RCX</code> &nbsp; &middot; &nbsp; 9 Low P-Code ops</summary>

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_11:8 = INT_AND(RCX, RCX)
SF = INT_SLESS(unique_11:8, 0x0:8)
ZF = INT_EQUAL(unique_11:8, 0x0:8)
unique_4:8 = INT_AND(unique_11:8, 0xff:8)
unique_5:1 = POPCOUNT(unique_4:8)
unique_6:1 = INT_AND(unique_5:1, 0x1:1)
PF = INT_EQUAL(unique_6:1, 0x0:1)
```

</details>

<details>
<summary><code>0x000000014170f516</code> &nbsp; <code>JNZ 0x14170f538</code> &nbsp; &middot; &nbsp; 2 Low P-Code ops</summary>

```text
unique_12:1 = BOOL_NEGATE(ZF)
CBRANCH(loc_0x14170f538, unique_12:1)
```

</details>

<details>
<summary><code>0x000000014170f518</code> &nbsp; <code>CALL 0x141714a00</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE<ram>(RSP, 0x14170f51d:8)
CALL(_FF_MSGBANNER)
```

</details>

<details>
<summary><code>0x000000014170f51d</code> &nbsp; <code>MOV ECX,0x1e</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
RCX = COPY(0x1e:8)
```

</details>

<details>
<summary><code>0x000000014170f522</code> &nbsp; <code>CALL 0x141714a74</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE<ram>(RSP, 0x14170f527:8)
CALL(FUN_141714a74)
```

</details>

<details>
<summary><code>0x000000014170f527</code> &nbsp; <code>MOV ECX,0xff</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
RCX = COPY(0xff:8)
```

</details>

<details>
<summary><code>0x000000014170f52c</code> &nbsp; <code>CALL 0x1417112e4</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE<ram>(RSP, 0x14170f531:8)
CALL(__crtExitProcess)
```

</details>

<details>
<summary><code>0x000000014170f531</code> &nbsp; <code>MOV RCX,qword ptr [0x142ce8908]</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
RCX = COPY(ram_0x142ce8908:8)
```

</details>

<details>
<summary><code>0x000000014170f538</code> &nbsp; <code>MOV R8,RDI</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
R8 = COPY(RDI)
```

</details>

<details>
<summary><code>0x000000014170f53b</code> &nbsp; <code>XOR EDX,EDX</code> &nbsp; &middot; &nbsp; 10 Low P-Code ops</summary>

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EDX = INT_XOR(EDX, EDX)
RDX = INT_ZEXT(EDX)
SF = INT_SLESS(EDX, 0x0:4)
ZF = INT_EQUAL(EDX, 0x0:4)
unique_4:4 = INT_AND(EDX, 0xff:4)
unique_5:1 = POPCOUNT(unique_4:4)
unique_6:1 = INT_AND(unique_5:1, 0x1:1)
PF = INT_EQUAL(unique_6:1, 0x0:1)
```

</details>

<details>
<summary><code>0x000000014170f53d</code> &nbsp; <code>CALL qword ptr [0x141786328]</code> &nbsp; &middot; &nbsp; 4 Low P-Code ops</summary>

```text
unique_15:8 = COPY(ram_0x141786328:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE<ram>(RSP, 0x14170f543:8)
CALLIND(unique_15:8)
```

</details>

<details>
<summary><code>0x000000014170f543</code> &nbsp; <code>MOV RSI,RAX</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
RSI = COPY(RAX)
```

</details>

<details>
<summary><code>0x000000014170f546</code> &nbsp; <code>TEST RAX,RAX</code> &nbsp; &middot; &nbsp; 9 Low P-Code ops</summary>

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_11:8 = INT_AND(RAX, RAX)
SF = INT_SLESS(unique_11:8, 0x0:8)
ZF = INT_EQUAL(unique_11:8, 0x0:8)
unique_4:8 = INT_AND(unique_11:8, 0xff:8)
unique_5:1 = POPCOUNT(unique_4:8)
unique_6:1 = INT_AND(unique_5:1, 0x1:1)
PF = INT_EQUAL(unique_6:1, 0x0:1)
```

</details>

<details>
<summary><code>0x000000014170f549</code> &nbsp; <code>JNZ 0x14170f577</code> &nbsp; &middot; &nbsp; 2 Low P-Code ops</summary>

```text
unique_12:1 = BOOL_NEGATE(ZF)
CBRANCH(loc_0x14170f577, unique_12:1)
```

</details>

<details>
<summary><code>0x000000014170f54b</code> &nbsp; <code>CMP dword ptr [0x142ce9440],EAX</code> &nbsp; &middot; &nbsp; 10 Low P-Code ops</summary>

```text
unique_16:4 = COPY(ram_0x142ce9440:4)
CF = INT_LESS(unique_16:4, EAX)
OF = INT_SBORROW(unique_16:4, EAX)
unique_17:4 = INT_SUB(unique_16:4, EAX)
SF = INT_SLESS(unique_17:4, 0x0:4)
ZF = INT_EQUAL(unique_17:4, 0x0:4)
unique_4:4 = INT_AND(unique_17:4, 0xff:4)
unique_5:1 = POPCOUNT(unique_4:4)
unique_6:1 = INT_AND(unique_5:1, 0x1:1)
PF = INT_EQUAL(unique_6:1, 0x0:1)
```

</details>

<details>
<summary><code>0x000000014170f551</code> &nbsp; <code>JZ 0x14170f561</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
CBRANCH(loc_0x14170f561, ZF)
```

</details>

<details>
<summary><code>0x000000014170f553</code> &nbsp; <code>MOV RCX,RBX</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
RCX = COPY(RBX)
```

</details>

<details>
<summary><code>0x000000014170f556</code> &nbsp; <code>CALL 0x14171eb00</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE<ram>(RSP, 0x14170f55b:8)
CALL(_callnewh)
```

</details>

<details>
<summary><code>0x000000014170f55b</code> &nbsp; <code>TEST EAX,EAX</code> &nbsp; &middot; &nbsp; 9 Low P-Code ops</summary>

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_18:4 = INT_AND(EAX, EAX)
SF = INT_SLESS(unique_18:4, 0x0:4)
ZF = INT_EQUAL(unique_18:4, 0x0:4)
unique_4:4 = INT_AND(unique_18:4, 0xff:4)
unique_5:1 = POPCOUNT(unique_4:4)
unique_6:1 = INT_AND(unique_5:1, 0x1:1)
PF = INT_EQUAL(unique_6:1, 0x0:1)
```

</details>

<details>
<summary><code>0x000000014170f55d</code> &nbsp; <code>JZ 0x14170f56c</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
CBRANCH(loc_0x14170f56c, ZF)
```

</details>

<details>
<summary><code>0x000000014170f55f</code> &nbsp; <code>JMP 0x14170f50c</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
BRANCH(loc_0x14170f50c)
```

</details>

<details>
<summary><code>0x000000014170f561</code> &nbsp; <code>CALL 0x141711004</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE<ram>(RSP, 0x14170f566:8)
CALL(__doserrno)
```

</details>

<details>
<summary><code>0x000000014170f566</code> &nbsp; <code>MOV dword ptr [RAX],0xc</code> &nbsp; &middot; &nbsp; 2 Low P-Code ops</summary>

```text
unique_19:4 = COPY(0xc:4)
STORE<ram>(RAX, unique_19:4)
```

</details>

<details>
<summary><code>0x000000014170f56c</code> &nbsp; <code>CALL 0x141711004</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE<ram>(RSP, 0x14170f571:8)
CALL(__doserrno)
```

</details>

<details>
<summary><code>0x000000014170f571</code> &nbsp; <code>MOV dword ptr [RAX],0xc</code> &nbsp; &middot; &nbsp; 2 Low P-Code ops</summary>

```text
unique_19:4 = COPY(0xc:4)
STORE<ram>(RAX, unique_19:4)
```

</details>

<details>
<summary><code>0x000000014170f577</code> &nbsp; <code>MOV RAX,RSI</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
RAX = COPY(RSI)
```

</details>

<details>
<summary><code>0x000000014170f57a</code> &nbsp; <code>JMP 0x14170f58e</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
BRANCH(loc_0x14170f58e)
```

</details>

<details>
<summary><code>0x000000014170f57c</code> &nbsp; <code>CALL 0x14171eb00</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE<ram>(RSP, 0x14170f581:8)
CALL(_callnewh)
```

</details>

<details>
<summary><code>0x000000014170f581</code> &nbsp; <code>CALL 0x141711004</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE<ram>(RSP, 0x14170f586:8)
CALL(__doserrno)
```

</details>

<details>
<summary><code>0x000000014170f586</code> &nbsp; <code>MOV dword ptr [RAX],0xc</code> &nbsp; &middot; &nbsp; 2 Low P-Code ops</summary>

```text
unique_19:4 = COPY(0xc:4)
STORE<ram>(RAX, unique_19:4)
```

</details>

<details>
<summary><code>0x000000014170f58c</code> &nbsp; <code>XOR EAX,EAX</code> &nbsp; &middot; &nbsp; 10 Low P-Code ops</summary>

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
<summary><code>0x000000014170f58e</code> &nbsp; <code>MOV RBX,qword ptr [RSP + 0x30]</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_1:8 = INT_ADD(0x30:8, RSP)
unique_20:8 = LOAD<ram>(unique_1:8)
RBX = COPY(unique_20:8)
```

</details>

<details>
<summary><code>0x000000014170f593</code> &nbsp; <code>MOV RSI,qword ptr [RSP + 0x38]</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_1:8 = INT_ADD(0x38:8, RSP)
unique_20:8 = LOAD<ram>(unique_1:8)
RSI = COPY(unique_20:8)
```

</details>

<details>
<summary><code>0x000000014170f598</code> &nbsp; <code>ADD RSP,0x20</code> &nbsp; &middot; &nbsp; 9 Low P-Code ops</summary>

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
<summary><code>0x000000014170f59c</code> &nbsp; <code>POP RDI</code> &nbsp; &middot; &nbsp; 4 Low P-Code ops</summary>

```text
unique_21:8 = COPY(0x0:8)
unique_21:8 = LOAD<ram>(RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_21:8)
```

</details>

<details>
<summary><code>0x000000014170f59d</code> &nbsp; <code>RET</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
register_0x288:8 = LOAD<ram>(RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(register_0x288:8)
```

</details>

</details>

## Decompiled C

```c

void * __cdecl malloc(size_t _Size)

{
  int iVar1;
  int8 iVar2;
  ulong * puVar3;
  size_t sVar4;

  if (_Size < 0xffffffffffffffe1) {
    sVar4 = 1;
    if (_Size != 0) {
      sVar4 = _Size;
    }
    do {
      if (DAT_142ce8908 == 0) {
        _FF_MSGBANNER();
        FUN_141714a74(0x1e);
        __crtExitProcess(0xff);
      }
      iVar2 = (*DAT_141786328)(DAT_142ce8908,0,sVar4);
      if (iVar2 != 0) goto code_r0x00014170f58e;
      if (DAT_142ce9440 == 0) {
        puVar3 = __doserrno();
        *(undefined4 *)puVar3 = 0xc;
        break;
      }
      iVar1 = _callnewh(_Size);
    } while (iVar1 != 0);
    puVar3 = __doserrno();
    *(undefined4 *)puVar3 = 0xc;
  }
  else {
    _callnewh(_Size);
    puVar3 = __doserrno();
    *(undefined4 *)puVar3 = 0xc;
    iVar2 = 0;
  }
code_r0x00014170f58e:
  return iVar2;
}
```

## High P-Code SSA graph

Operation nodes include sequence, opcode, source address, and block; varnode nodes include storage, width, and high-variable name. Edges show input slots and phi predecessor routing.

<details>
<summary>Show Mermaid SSA graph</summary>

```mermaid
flowchart LR
  vn_80["v80 · unique_1 · 1 bytes"]
  vn_85["v85 · 0x14170f57c · 1 bytes"]
  vn_87["v87 · RDI · 8 bytes"]
  vn_88["v88 · 0x1 · 8 bytes"]
  vn_99["v99 · ZF · 1 bytes"]
  vn_101["v101 · 0x0 · 8 bytes"]
  vn_119["v119 · 0x14170f50c · 1 bytes"]
  vn_135["v135 · ZF · 1 bytes"]
  vn_137["v137 · 0x0 · 8 bytes"]
  vn_151["v151 · 0x14170f538 · 1 bytes"]
  vn_157["v157 · fspec:native_object_1 · 8 bytes"]
  vn_164["v164 · fspec:native_object_2 · 8 bytes"]
  vn_171["v171 · fspec:native_object_3 · 8 bytes"]
  vn_220["v220 · ZF · 1 bytes"]
  vn_222["v222 · 0x0 · 8 bytes"]
  vn_236["v236 · 0x14170f577 · 1 bytes"]
  vn_252["v252 · ZF · 1 bytes"]
  vn_266["v266 · 0x14170f561 · 1 bytes"]
  vn_274["v274 · fspec:native_object_4 · 8 bytes"]
  vn_285["v285 · ZF · 1 bytes"]
  vn_287["v287 · 0x0 · 4 bytes"]
  vn_299["v299 · 0x14170f56c · 1 bytes"]
  vn_306["v306 · fspec:native_object_5 · 8 bytes"]
  vn_309["v309 · const:native_object_6 · 8 bytes"]
  vn_378["v378 · fspec:native_object_7 · 8 bytes"]
  vn_381["v381 · const:native_object_6 · 8 bytes"]
  vn_388["v388 · fspec:native_object_8 · 8 bytes"]
  vn_393["v393 · fspec:native_object_9 · 8 bytes"]
  vn_396["v396 · const:native_object_6 · 8 bytes"]
  vn_452["v452 · 0x0 · 8 bytes"]
  vn_454["v454 · RCX · 8 bytes · _Size"]
  vn_457["v457 · RAX · 8 bytes · puVar3"]
  vn_460["v460 · RAX · 8 bytes · puVar3"]
  vn_462["v462 · EAX · 4 bytes · iVar1"]
  vn_463["v463 · RAX · 8 bytes · puVar3"]
  vn_465["v465 · 0x141786328 · 8 bytes · DAT_141786328"]
  vn_466["v466 · iop:native_object_10 · 8 bytes"]
  vn_468["v468 · 0x141786328 · 8 bytes · DAT_141786328"]
  vn_469["v469 · iop:native_object_11 · 8 bytes"]
  vn_471["v471 · 0x141786328 · 8 bytes · DAT_141786328"]
  vn_472["v472 · iop:native_object_12 · 8 bytes"]
  vn_474["v474 · 0x141786328 · 8 bytes · DAT_141786328"]
  vn_475["v475 · iop:native_object_13 · 8 bytes"]
  vn_477["v477 · 0x141786328 · 8 bytes · DAT_141786328"]
  vn_478["v478 · iop:native_object_14 · 8 bytes"]
  vn_480["v480 · 0x141786328 · 8 bytes · DAT_141786328"]
  vn_481["v481 · iop:native_object_15 · 8 bytes"]
  vn_483["v483 · 0x141786328 · 8 bytes · DAT_141786328"]
  vn_484["v484 · iop:native_object_16 · 8 bytes"]
  vn_486["v486 · 0x141786328 · 8 bytes · DAT_141786328"]
  vn_487["v487 · iop:native_object_17 · 8 bytes"]
  vn_489["v489 · 0x141786328 · 8 bytes · DAT_141786328"]
  vn_490["v490 · iop:native_object_18 · 8 bytes"]
  vn_491["v491 · 0x141786328 · 8 bytes · DAT_141786328"]
  vn_496["v496 · 0x141786328 · 8 bytes · DAT_141786328"]
  vn_499["v499 · 0x141786328 · 8 bytes · DAT_141786328"]
  vn_503["v503 · 0x141786328 · 8 bytes · DAT_141786328"]
  vn_506["v506 · 0x141786328 · 8 bytes · DAT_141786328"]
  vn_510["v510 · 0x142ce8908 · 8 bytes · DAT_142ce8908"]
  vn_511["v511 · iop:native_object_10 · 8 bytes"]
  vn_513["v513 · 0x142ce8908 · 8 bytes · DAT_142ce8908"]
  vn_514["v514 · iop:native_object_11 · 8 bytes"]
  vn_516["v516 · 0x142ce8908 · 8 bytes · DAT_142ce8908"]
  vn_517["v517 · iop:native_object_12 · 8 bytes"]
  vn_519["v519 · 0x142ce8908 · 8 bytes · DAT_142ce8908"]
  vn_520["v520 · iop:native_object_13 · 8 bytes"]
  vn_522["v522 · 0x142ce8908 · 8 bytes · DAT_142ce8908"]
  vn_523["v523 · iop:native_object_14 · 8 bytes"]
  vn_525["v525 · 0x142ce8908 · 8 bytes · DAT_142ce8908"]
  vn_526["v526 · iop:native_object_15 · 8 bytes"]
  vn_528["v528 · 0x142ce8908 · 8 bytes · DAT_142ce8908"]
  vn_529["v529 · iop:native_object_16 · 8 bytes"]
  vn_531["v531 · 0x142ce8908 · 8 bytes · DAT_142ce8908"]
  vn_532["v532 · iop:native_object_17 · 8 bytes"]
  vn_534["v534 · 0x142ce8908 · 8 bytes · DAT_142ce8908"]
  vn_535["v535 · iop:native_object_18 · 8 bytes"]
  vn_536["v536 · 0x142ce8908 · 8 bytes · DAT_142ce8908"]
  vn_541["v541 · 0x142ce8908 · 8 bytes · DAT_142ce8908"]
  vn_544["v544 · 0x142ce8908 · 8 bytes · DAT_142ce8908"]
  vn_548["v548 · 0x142ce8908 · 8 bytes · DAT_142ce8908"]
  vn_551["v551 · 0x142ce8908 · 8 bytes · DAT_142ce8908"]
  vn_555["v555 · 0x142ce9440 · 4 bytes · DAT_142ce9440"]
  vn_556["v556 · iop:native_object_10 · 8 bytes"]
  vn_558["v558 · 0x142ce9440 · 4 bytes · DAT_142ce9440"]
  vn_559["v559 · iop:native_object_11 · 8 bytes"]
  vn_561["v561 · 0x142ce9440 · 4 bytes · DAT_142ce9440"]
  vn_562["v562 · iop:native_object_12 · 8 bytes"]
  vn_564["v564 · 0x142ce9440 · 4 bytes · DAT_142ce9440"]
  vn_565["v565 · iop:native_object_13 · 8 bytes"]
  vn_567["v567 · 0x142ce9440 · 4 bytes · DAT_142ce9440"]
  vn_568["v568 · iop:native_object_14 · 8 bytes"]
  vn_570["v570 · 0x142ce9440 · 4 bytes · DAT_142ce9440"]
  vn_571["v571 · iop:native_object_15 · 8 bytes"]
  vn_573["v573 · 0x142ce9440 · 4 bytes · DAT_142ce9440"]
  vn_574["v574 · iop:native_object_16 · 8 bytes"]
  vn_576["v576 · 0x142ce9440 · 4 bytes · DAT_142ce9440"]
  vn_577["v577 · iop:native_object_17 · 8 bytes"]
  vn_579["v579 · 0x142ce9440 · 4 bytes · DAT_142ce9440"]
  vn_580["v580 · iop:native_object_18 · 8 bytes"]
  vn_581["v581 · 0x142ce9440 · 4 bytes · DAT_142ce9440"]
  vn_586["v586 · 0x142ce9440 · 4 bytes · DAT_142ce9440"]
  vn_589["v589 · 0x142ce9440 · 4 bytes · DAT_142ce9440"]
  vn_593["v593 · 0x142ce9440 · 4 bytes · DAT_142ce9440"]
  vn_596["v596 · 0x142ce9440 · 4 bytes · DAT_142ce9440"]
  vn_632["v632 · RAX · 8 bytes · iVar2"]
  vn_646["v646 · RAX · 8 bytes · iVar2"]
  vn_661["v661 · RAX · 8 bytes · iVar2"]
  vn_782["v782 · RBX · 8 bytes · _Size"]
  vn_783["v783 · iop:native_object_12 · 8 bytes"]
  vn_785["v785 · RBX · 8 bytes · _Size"]
  vn_786["v786 · iop:native_object_13 · 8 bytes"]
  vn_788["v788 · RBX · 8 bytes · _Size"]
  vn_789["v789 · iop:native_object_14 · 8 bytes"]
  vn_791["v791 · RBX · 8 bytes · _Size"]
  vn_792["v792 · iop:native_object_15 · 8 bytes"]
  vn_797["v797 · RBX · 8 bytes · _Size"]
  vn_798["v798 · iop:native_object_17 · 8 bytes"]
  vn_808["v808 · RBX · 8 bytes · _Size"]
  vn_815["v815 · RBX · 8 bytes · _Size"]
  vn_880["v880 · RSI · 8 bytes · iVar2"]
  vn_881["v881 · iop:native_object_16 · 8 bytes"]
  vn_883["v883 · RSI · 8 bytes · iVar2"]
  vn_884["v884 · iop:native_object_17 · 8 bytes"]
  vn_886["v886 · RSI · 8 bytes · iVar2"]
  vn_887["v887 · iop:native_object_18 · 8 bytes"]
  vn_891["v891 · RSI · 8 bytes · iVar2"]
  vn_911["v911 · RDI · 8 bytes · sVar4"]
  vn_912["v912 · iop:native_object_12 · 8 bytes"]
  vn_914["v914 · RDI · 8 bytes · sVar4"]
  vn_915["v915 · iop:native_object_13 · 8 bytes"]
  vn_917["v917 · RDI · 8 bytes · sVar4"]
  vn_918["v918 · iop:native_object_14 · 8 bytes"]
  vn_920["v920 · RDI · 8 bytes · sVar4"]
  vn_921["v921 · iop:native_object_15 · 8 bytes"]
  vn_926["v926 · RDI · 8 bytes · sVar4"]
  vn_927["v927 · iop:native_object_17 · 8 bytes"]
  vn_937["v937 · RDI · 8 bytes · sVar4"]
  vn_944["v944 · RDI · 8 bytes · sVar4"]
  vn_1386["v1386 · 0x141786328 · 8 bytes · DAT_141786328"]
  vn_1387["v1387 · 0x142ce8908 · 8 bytes · DAT_142ce8908"]
  vn_1388["v1388 · 0x142ce9440 · 4 bytes · DAT_142ce9440"]
  vn_1418["v1418 · 0x1e · 4 bytes"]
  vn_1421["v1421 · 0xff · 4 bytes"]
  vn_1427["v1427 · 0x0 · 8 bytes"]
  vn_1431["v1431 · 0xc · 4 bytes"]
  vn_1432["v1432 · 0xc · 4 bytes"]
  vn_1433["v1433 · 0xc · 4 bytes"]
  vn_1437["v1437 · 0x0 · 8 bytes"]
  vn_1574["v1574 · 0x0 · 4 bytes"]
  vn_1575["v1575 · 0xffffffffffffffe1 · 8 bytes"]
  vn_1576["v1576 · unique_2 · 8 bytes · sVar4"]
  vn_1577["v1577 · unique_3 · 8 bytes · sVar4"]
  vn_1578["v1578 · unique_4 · 8 bytes"]
  vn_1579["v1579 · unique_5 · 8 bytes"]
  vn_1580["v1580 · unique_6 · 8 bytes"]
  op_29{"op 29 · &lt; · 0x000000014170f4fe · block 0"}
  vn_454 -->|"in 0"| op_29
  vn_1575 -->|"in 1"| op_29
  op_29 -->|out| vn_80
  op_31{"op 31 · goto · 0x000000014170f4fe · block 0"}
  vn_85 -->|"in 0"| op_31
  vn_80 -->|"in 1"| op_31
  op_32{"op 32 · copy · 0x000000014170f500 · block 1"}
  vn_88 -->|"in 0"| op_32
  op_32 -->|out| vn_87
  op_37{"op 37 · != · 0x000000014170f505 · block 1"}
  vn_454 -->|"in 0"| op_37
  vn_101 -->|"in 1"| op_37
  op_37 -->|out| vn_99
  op_45{"op 45 · goto · 0x000000014170f508 · block 1"}
  vn_119 -->|"in 0"| op_45
  vn_99 -->|"in 1"| op_45
  op_52{"op 52 · == · 0x000000014170f513 · block 3"}
  vn_544 -->|"in 0"| op_52
  vn_137 -->|"in 1"| op_52
  op_52 -->|out| vn_135
  op_58{"op 58 · goto · 0x000000014170f516 · block 3"}
  vn_151 -->|"in 0"| op_58
  vn_135 -->|"in 1"| op_58
  op_60{"op 60 · call · 0x000000014170f518 · calls _FF_MSGBANNER · block 4"}
  vn_157 -->|"in 0"| op_60
  op_63{"op 63 · call · 0x000000014170f522 · calls FUN_141714a74 · block 4"}
  vn_164 -->|"in 0"| op_63
  vn_1418 -->|"in 1"| op_63
  op_66{"op 66 · call · 0x000000014170f52c · calls __crtExitProcess · block 4"}
  vn_171 -->|"in 0"| op_66
  vn_1421 -->|"in 1"| op_66
  op_81{"op 81 · callind · 0x000000014170f53d · block 5"}
  vn_506 -->|"in 0"| op_81
  vn_551 -->|"in 1"| op_81
  vn_1427 -->|"in 2"| op_81
  vn_944 -->|"in 3"| op_81
  op_81 -->|out| vn_646
  op_87{"op 87 · != · 0x000000014170f546 · block 5"}
  vn_646 -->|"in 0"| op_87
  vn_222 -->|"in 1"| op_87
  op_87 -->|out| vn_220
  op_93{"op 93 · goto · 0x000000014170f549 · block 5"}
  vn_236 -->|"in 0"| op_93
  vn_220 -->|"in 1"| op_93
  op_99{"op 99 · == · 0x000000014170f54b · block 6"}
  vn_570 -->|"in 0"| op_99
  vn_1574 -->|"in 1"| op_99
  op_99 -->|out| vn_252
  op_104{"op 104 · goto · 0x000000014170f551 · block 6"}
  vn_266 -->|"in 0"| op_104
  vn_252 -->|"in 1"| op_104
  op_107{"op 107 · call · 0x000000014170f556 · calls _callnewh · block 8"}
  vn_274 -->|"in 0"| op_107
  vn_791 -->|"in 1"| op_107
  op_107 -->|out| vn_462
  op_112{"op 112 · != · 0x000000014170f55b · block 8"}
  vn_462 -->|"in 0"| op_112
  vn_287 -->|"in 1"| op_112
  op_112 -->|out| vn_285
  op_117{"op 117 · goto · 0x000000014170f55d · block 8"}
  vn_299 -->|"in 0"| op_117
  vn_285 -->|"in 1"| op_117
  op_120{"op 120 · call · 0x000000014170f56c · calls __doserrno · block 9"}
  vn_306 -->|"in 0"| op_120
  op_120 -->|out| vn_463
  op_122{"op 122 · store · 0x000000014170f571 · block 9"}
  vn_309 -->|"in 0"| op_122
  vn_1579 -->|"in 1"| op_122
  vn_1432 -->|"in 2"| op_122
  op_146{"op 146 · return · 0x000000014170f59d · block 11"}
  vn_452 -->|"in 0"| op_146
  vn_661 -->|"in 1"| op_146
  op_148{"op 148 · call · 0x000000014170f561 · calls __doserrno · block 7"}
  vn_378 -->|"in 0"| op_148
  op_148 -->|out| vn_460
  op_150{"op 150 · store · 0x000000014170f566 · block 7"}
  vn_381 -->|"in 0"| op_150
  vn_1578 -->|"in 1"| op_150
  vn_1431 -->|"in 2"| op_150
  op_152{"op 152 · call · 0x000000014170f57c · calls _callnewh · block 10"}
  vn_388 -->|"in 0"| op_152
  vn_454 -->|"in 1"| op_152
  op_154{"op 154 · call · 0x000000014170f581 · calls __doserrno · block 10"}
  vn_393 -->|"in 0"| op_154
  op_154 -->|out| vn_457
  op_156{"op 156 · store · 0x000000014170f586 · block 10"}
  vn_396 -->|"in 0"| op_156
  vn_1580 -->|"in 1"| op_156
  vn_1433 -->|"in 2"| op_156
  op_176{"op 176 · [] · 0x000000014170f57c · block 10"}
  vn_1386 -->|"in 0"| op_176
  vn_466 -->|"in 1"| op_176
  op_176 -->|out| vn_465
  op_177{"op 177 · [] · 0x000000014170f581 · block 10"}
  vn_465 -->|"in 0"| op_177
  vn_469 -->|"in 1"| op_177
  op_177 -->|out| vn_468
  op_178{"op 178 · [] · 0x000000014170f518 · block 4"}
  vn_499 -->|"in 0"| op_178
  vn_472 -->|"in 1"| op_178
  op_178 -->|out| vn_471
  op_179{"op 179 · [] · 0x000000014170f522 · block 4"}
  vn_471 -->|"in 0"| op_179
  vn_475 -->|"in 1"| op_179
  op_179 -->|out| vn_474
  op_180{"op 180 · [] · 0x000000014170f52c · block 4"}
  vn_474 -->|"in 0"| op_180
  vn_478 -->|"in 1"| op_180
  op_180 -->|out| vn_477
  op_181{"op 181 · [] · 0x000000014170f53d · block 5"}
  vn_506 -->|"in 0"| op_181
  vn_481 -->|"in 1"| op_181
  op_181 -->|out| vn_480
  op_182{"op 182 · [] · 0x000000014170f561 · block 7"}
  vn_480 -->|"in 0"| op_182
  vn_484 -->|"in 1"| op_182
  op_182 -->|out| vn_483
  op_183{"op 183 · [] · 0x000000014170f556 · block 8"}
  vn_480 -->|"in 0"| op_183
  vn_487 -->|"in 1"| op_183
  op_183 -->|out| vn_486
  op_184{"op 184 · [] · 0x000000014170f56c · block 9"}
  vn_496 -->|"in 0"| op_184
  vn_490 -->|"in 1"| op_184
  op_184 -->|out| vn_489
  op_185{"op 185 · copy · 0x000000014170f59d · block 11"}
  vn_503 -->|"in 0"| op_185
  op_185 -->|out| vn_491
  op_187{"op 187 · MULTIEQUAL · 0x000000014170f56c · block 9"}
  vn_486 -->|"in 0 from block 8 / out 0 / in 0"| op_187
  vn_483 -->|"in 1 from block 7 / out 0 / in 1"| op_187
  op_187 -->|out| vn_496
  op_188{"op 188 · MULTIEQUAL · 0x000000014170f50c · block 3"}
  vn_1386 -->|"in 0 from block 1 / out 0 / in 0"| op_188
  vn_1386 -->|"in 1 from block 2 / out 0 / in 1"| op_188
  vn_486 -->|"in 2 from block 8 / out 1 / in 2"| op_188
  op_188 -->|out| vn_499
  op_189{"op 189 · MULTIEQUAL · 0x000000014170f58e · block 11"}
  vn_468 -->|"in 0 from block 10 / out 0 / in 0"| op_189
  vn_480 -->|"in 1 from block 5 / out 1 / in 1"| op_189
  vn_489 -->|"in 2 from block 9 / out 0 / in 2"| op_189
  op_189 -->|out| vn_503
  op_190{"op 190 · MULTIEQUAL · 0x000000014170f538 · block 5"}
  vn_499 -->|"in 0 from block 3 / out 0 / in 0"| op_190
  vn_477 -->|"in 1 from block 4 / out 0 / in 1"| op_190
  op_190 -->|out| vn_506
  op_191{"op 191 · [] · 0x000000014170f57c · block 10"}
  vn_1387 -->|"in 0"| op_191
  vn_511 -->|"in 1"| op_191
  op_191 -->|out| vn_510
  op_192{"op 192 · [] · 0x000000014170f581 · block 10"}
  vn_510 -->|"in 0"| op_192
  vn_514 -->|"in 1"| op_192
  op_192 -->|out| vn_513
  op_193{"op 193 · [] · 0x000000014170f518 · block 4"}
  vn_544 -->|"in 0"| op_193
  vn_517 -->|"in 1"| op_193
  op_193 -->|out| vn_516
  op_194{"op 194 · [] · 0x000000014170f522 · block 4"}
  vn_516 -->|"in 0"| op_194
  vn_520 -->|"in 1"| op_194
  op_194 -->|out| vn_519
  op_195{"op 195 · [] · 0x000000014170f52c · block 4"}
  vn_519 -->|"in 0"| op_195
  vn_523 -->|"in 1"| op_195
  op_195 -->|out| vn_522
  op_196{"op 196 · [] · 0x000000014170f53d · block 5"}
  vn_551 -->|"in 0"| op_196
  vn_526 -->|"in 1"| op_196
  op_196 -->|out| vn_525
  op_197{"op 197 · [] · 0x000000014170f561 · block 7"}
  vn_525 -->|"in 0"| op_197
  vn_529 -->|"in 1"| op_197
  op_197 -->|out| vn_528
  op_198{"op 198 · [] · 0x000000014170f556 · block 8"}
  vn_525 -->|"in 0"| op_198
  vn_532 -->|"in 1"| op_198
  op_198 -->|out| vn_531
  op_199{"op 199 · [] · 0x000000014170f56c · block 9"}
  vn_541 -->|"in 0"| op_199
  vn_535 -->|"in 1"| op_199
  op_199 -->|out| vn_534
  op_200{"op 200 · copy · 0x000000014170f59d · block 11"}
  vn_548 -->|"in 0"| op_200
  op_200 -->|out| vn_536
  op_202{"op 202 · MULTIEQUAL · 0x000000014170f56c · block 9"}
  vn_531 -->|"in 0 from block 8 / out 0 / in 0"| op_202
  vn_528 -->|"in 1 from block 7 / out 0 / in 1"| op_202
  op_202 -->|out| vn_541
  op_203{"op 203 · MULTIEQUAL · 0x000000014170f50c · block 3"}
  vn_1387 -->|"in 0 from block 1 / out 0 / in 0"| op_203
  vn_1387 -->|"in 1 from block 2 / out 0 / in 1"| op_203
  vn_531 -->|"in 2 from block 8 / out 1 / in 2"| op_203
  op_203 -->|out| vn_544
  op_204{"op 204 · MULTIEQUAL · 0x000000014170f58e · block 11"}
  vn_513 -->|"in 0 from block 10 / out 0 / in 0"| op_204
  vn_525 -->|"in 1 from block 5 / out 1 / in 1"| op_204
  vn_534 -->|"in 2 from block 9 / out 0 / in 2"| op_204
  op_204 -->|out| vn_548
  op_205{"op 205 · MULTIEQUAL · 0x000000014170f538 · block 5"}
  vn_544 -->|"in 0 from block 3 / out 0 / in 0"| op_205
  vn_522 -->|"in 1 from block 4 / out 0 / in 1"| op_205
  op_205 -->|out| vn_551
  op_206{"op 206 · [] · 0x000000014170f57c · block 10"}
  vn_1388 -->|"in 0"| op_206
  vn_556 -->|"in 1"| op_206
  op_206 -->|out| vn_555
  op_207{"op 207 · [] · 0x000000014170f581 · block 10"}
  vn_555 -->|"in 0"| op_207
  vn_559 -->|"in 1"| op_207
  op_207 -->|out| vn_558
  op_208{"op 208 · [] · 0x000000014170f518 · block 4"}
  vn_589 -->|"in 0"| op_208
  vn_562 -->|"in 1"| op_208
  op_208 -->|out| vn_561
  op_209{"op 209 · [] · 0x000000014170f522 · block 4"}
  vn_561 -->|"in 0"| op_209
  vn_565 -->|"in 1"| op_209
  op_209 -->|out| vn_564
  op_210{"op 210 · [] · 0x000000014170f52c · block 4"}
  vn_564 -->|"in 0"| op_210
  vn_568 -->|"in 1"| op_210
  op_210 -->|out| vn_567
  op_211{"op 211 · [] · 0x000000014170f53d · block 5"}
  vn_596 -->|"in 0"| op_211
  vn_571 -->|"in 1"| op_211
  op_211 -->|out| vn_570
  op_212{"op 212 · [] · 0x000000014170f561 · block 7"}
  vn_570 -->|"in 0"| op_212
  vn_574 -->|"in 1"| op_212
  op_212 -->|out| vn_573
  op_213{"op 213 · [] · 0x000000014170f556 · block 8"}
  vn_570 -->|"in 0"| op_213
  vn_577 -->|"in 1"| op_213
  op_213 -->|out| vn_576
  op_214{"op 214 · [] · 0x000000014170f56c · block 9"}
  vn_586 -->|"in 0"| op_214
  vn_580 -->|"in 1"| op_214
  op_214 -->|out| vn_579
  op_215{"op 215 · copy · 0x000000014170f59d · block 11"}
  vn_593 -->|"in 0"| op_215
  op_215 -->|out| vn_581
  op_217{"op 217 · MULTIEQUAL · 0x000000014170f56c · block 9"}
  vn_576 -->|"in 0 from block 8 / out 0 / in 0"| op_217
  vn_573 -->|"in 1 from block 7 / out 0 / in 1"| op_217
  op_217 -->|out| vn_586
  op_218{"op 218 · MULTIEQUAL · 0x000000014170f50c · block 3"}
  vn_1388 -->|"in 0 from block 1 / out 0 / in 0"| op_218
  vn_1388 -->|"in 1 from block 2 / out 0 / in 1"| op_218
  vn_576 -->|"in 2 from block 8 / out 1 / in 2"| op_218
  op_218 -->|out| vn_589
  op_219{"op 219 · MULTIEQUAL · 0x000000014170f58e · block 11"}
  vn_558 -->|"in 0 from block 10 / out 0 / in 0"| op_219
  vn_570 -->|"in 1 from block 5 / out 1 / in 1"| op_219
  vn_579 -->|"in 2 from block 9 / out 0 / in 2"| op_219
  op_219 -->|out| vn_593
  op_220{"op 220 · MULTIEQUAL · 0x000000014170f538 · block 5"}
  vn_589 -->|"in 0 from block 3 / out 0 / in 0"| op_220
  vn_567 -->|"in 1 from block 4 / out 0 / in 1"| op_220
  op_220 -->|out| vn_596
  op_237{"op 237 · copy · 0x000000014170f58c · block 10"}
  vn_1437 -->|"in 0"| op_237
  op_237 -->|out| vn_632
  op_247{"op 247 · MULTIEQUAL · 0x000000014170f58e · block 11"}
  vn_632 -->|"in 0 from block 10 / out 0 / in 0"| op_247
  vn_646 -->|"in 1 from block 5 / out 1 / in 1"| op_247
  vn_886 -->|"in 2 from block 9 / out 0 / in 2"| op_247
  op_247 -->|out| vn_661
  op_289{"op 289 · [] · 0x000000014170f518 · block 4"}
  vn_808 -->|"in 0"| op_289
  vn_783 -->|"in 1"| op_289
  op_289 -->|out| vn_782
  op_290{"op 290 · [] · 0x000000014170f522 · block 4"}
  vn_782 -->|"in 0"| op_290
  vn_786 -->|"in 1"| op_290
  op_290 -->|out| vn_785
  op_291{"op 291 · [] · 0x000000014170f52c · block 4"}
  vn_785 -->|"in 0"| op_291
  vn_789 -->|"in 1"| op_291
  op_291 -->|out| vn_788
  op_292{"op 292 · [] · 0x000000014170f53d · block 5"}
  vn_815 -->|"in 0"| op_292
  vn_792 -->|"in 1"| op_292
  op_292 -->|out| vn_791
  op_294{"op 294 · [] · 0x000000014170f556 · block 8"}
  vn_791 -->|"in 0"| op_294
  vn_798 -->|"in 1"| op_294
  op_294 -->|out| vn_797
  op_298{"op 298 · MULTIEQUAL · 0x000000014170f50c · block 3"}
  vn_454 -->|"in 0 from block 1 / out 0 / in 0"| op_298
  vn_454 -->|"in 1 from block 2 / out 0 / in 1"| op_298
  vn_797 -->|"in 2 from block 8 / out 1 / in 2"| op_298
  op_298 -->|out| vn_808
  op_300{"op 300 · MULTIEQUAL · 0x000000014170f538 · block 5"}
  vn_808 -->|"in 0 from block 3 / out 0 / in 0"| op_300
  vn_788 -->|"in 1 from block 4 / out 0 / in 1"| op_300
  op_300 -->|out| vn_815
  op_321{"op 321 · [] · 0x000000014170f561 · block 7"}
  vn_646 -->|"in 0"| op_321
  vn_881 -->|"in 1"| op_321
  op_321 -->|out| vn_880
  op_322{"op 322 · [] · 0x000000014170f556 · block 8"}
  vn_646 -->|"in 0"| op_322
  vn_884 -->|"in 1"| op_322
  op_322 -->|out| vn_883
  op_323{"op 323 · [] · 0x000000014170f56c · block 9"}
  vn_891 -->|"in 0"| op_323
  vn_887 -->|"in 1"| op_323
  op_323 -->|out| vn_886
  op_325{"op 325 · MULTIEQUAL · 0x000000014170f56c · block 9"}
  vn_883 -->|"in 0 from block 8 / out 0 / in 0"| op_325
  vn_880 -->|"in 1 from block 7 / out 0 / in 1"| op_325
  op_325 -->|out| vn_891
  op_331{"op 331 · [] · 0x000000014170f518 · block 4"}
  vn_937 -->|"in 0"| op_331
  vn_912 -->|"in 1"| op_331
  op_331 -->|out| vn_911
  op_332{"op 332 · [] · 0x000000014170f522 · block 4"}
  vn_911 -->|"in 0"| op_332
  vn_915 -->|"in 1"| op_332
  op_332 -->|out| vn_914
  op_333{"op 333 · [] · 0x000000014170f52c · block 4"}
  vn_914 -->|"in 0"| op_333
  vn_918 -->|"in 1"| op_333
  op_333 -->|out| vn_917
  op_334{"op 334 · [] · 0x000000014170f53d · block 5"}
  vn_944 -->|"in 0"| op_334
  vn_921 -->|"in 1"| op_334
  op_334 -->|out| vn_920
  op_336{"op 336 · [] · 0x000000014170f556 · block 8"}
  vn_920 -->|"in 0"| op_336
  vn_927 -->|"in 1"| op_336
  op_336 -->|out| vn_926
  op_340{"op 340 · MULTIEQUAL · 0x000000014170f50c · block 3"}
  vn_1576 -->|"in 0 from block 1 / out 0 / in 0"| op_340
  vn_1577 -->|"in 1 from block 2 / out 0 / in 1"| op_340
  vn_926 -->|"in 2 from block 8 / out 1 / in 2"| op_340
  op_340 -->|out| vn_937
  op_342{"op 342 · MULTIEQUAL · 0x000000014170f538 · block 5"}
  vn_937 -->|"in 0 from block 3 / out 0 / in 0"| op_342
  vn_917 -->|"in 1 from block 4 / out 0 / in 1"| op_342
  op_342 -->|out| vn_944
  op_532{"op 532 · copy · 0x000000014170f508 · block 1"}
  vn_87 -->|"in 0"| op_532
  op_532 -->|out| vn_1576
  op_533{"op 533 · copy · 0x000000014170f508 · block 2"}
  vn_454 -->|"in 0"| op_533
  op_533 -->|out| vn_1577
  op_534{"op 534 · (cast) · 0x000000014170f566 · block 7"}
  vn_460 -->|"in 0"| op_534
  op_534 -->|out| vn_1578
  op_535{"op 535 · (cast) · 0x000000014170f571 · block 9"}
  vn_463 -->|"in 0"| op_535
  op_535 -->|out| vn_1579
  op_536{"op 536 · (cast) · 0x000000014170f586 · block 10"}
  vn_457 -->|"in 0"| op_536
  op_536 -->|out| vn_1580
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_80 varnode
  class vn_85 varnode
  class vn_87 varnode
  class vn_88 varnode
  class vn_99 varnode
  class vn_101 varnode
  class vn_119 varnode
  class vn_135 varnode
  class vn_137 varnode
  class vn_151 varnode
  class vn_157 varnode
  class vn_164 varnode
  class vn_171 varnode
  class vn_220 varnode
  class vn_222 varnode
  class vn_236 varnode
  class vn_252 varnode
  class vn_266 varnode
  class vn_274 varnode
  class vn_285 varnode
  class vn_287 varnode
  class vn_299 varnode
  class vn_306 varnode
  class vn_309 varnode
  class vn_378 varnode
  class vn_381 varnode
  class vn_388 varnode
  class vn_393 varnode
  class vn_396 varnode
  class vn_452 varnode
  class vn_454 varnode
  class vn_457 varnode
  class vn_460 varnode
  class vn_462 varnode
  class vn_463 varnode
  class vn_465 varnode
  class vn_466 varnode
  class vn_468 varnode
  class vn_469 varnode
  class vn_471 varnode
  class vn_472 varnode
  class vn_474 varnode
  class vn_475 varnode
  class vn_477 varnode
  class vn_478 varnode
  class vn_480 varnode
  class vn_481 varnode
  class vn_483 varnode
  class vn_484 varnode
  class vn_486 varnode
  class vn_487 varnode
  class vn_489 varnode
  class vn_490 varnode
  class vn_491 varnode
  class vn_496 varnode
  class vn_499 varnode
  class vn_503 varnode
  class vn_506 varnode
  class vn_510 varnode
  class vn_511 varnode
  class vn_513 varnode
  class vn_514 varnode
  class vn_516 varnode
  class vn_517 varnode
  class vn_519 varnode
  class vn_520 varnode
  class vn_522 varnode
  class vn_523 varnode
  class vn_525 varnode
  class vn_526 varnode
  class vn_528 varnode
  class vn_529 varnode
  class vn_531 varnode
  class vn_532 varnode
  class vn_534 varnode
  class vn_535 varnode
  class vn_536 varnode
  class vn_541 varnode
  class vn_544 varnode
  class vn_548 varnode
  class vn_551 varnode
  class vn_555 varnode
  class vn_556 varnode
  class vn_558 varnode
  class vn_559 varnode
  class vn_561 varnode
  class vn_562 varnode
  class vn_564 varnode
  class vn_565 varnode
  class vn_567 varnode
  class vn_568 varnode
  class vn_570 varnode
  class vn_571 varnode
  class vn_573 varnode
  class vn_574 varnode
  class vn_576 varnode
  class vn_577 varnode
  class vn_579 varnode
  class vn_580 varnode
  class vn_581 varnode
  class vn_586 varnode
  class vn_589 varnode
  class vn_593 varnode
  class vn_596 varnode
  class vn_632 varnode
  class vn_646 varnode
  class vn_661 varnode
  class vn_782 varnode
  class vn_783 varnode
  class vn_785 varnode
  class vn_786 varnode
  class vn_788 varnode
  class vn_789 varnode
  class vn_791 varnode
  class vn_792 varnode
  class vn_797 varnode
  class vn_798 varnode
  class vn_808 varnode
  class vn_815 varnode
  class vn_880 varnode
  class vn_881 varnode
  class vn_883 varnode
  class vn_884 varnode
  class vn_886 varnode
  class vn_887 varnode
  class vn_891 varnode
  class vn_911 varnode
  class vn_912 varnode
  class vn_914 varnode
  class vn_915 varnode
  class vn_917 varnode
  class vn_918 varnode
  class vn_920 varnode
  class vn_921 varnode
  class vn_926 varnode
  class vn_927 varnode
  class vn_937 varnode
  class vn_944 varnode
  class vn_1386 varnode
  class vn_1387 varnode
  class vn_1388 varnode
  class vn_1418 varnode
  class vn_1421 varnode
  class vn_1427 varnode
  class vn_1431 varnode
  class vn_1432 varnode
  class vn_1433 varnode
  class vn_1437 varnode
  class vn_1574 varnode
  class vn_1575 varnode
  class vn_1576 varnode
  class vn_1577 varnode
  class vn_1578 varnode
  class vn_1579 varnode
  class vn_1580 varnode
  class op_29 operation
  class op_31 operation
  class op_32 operation
  class op_37 operation
  class op_45 operation
  class op_52 operation
  class op_58 operation
  class op_60 operation
  class op_63 operation
  class op_66 operation
  class op_81 operation
  class op_87 operation
  class op_93 operation
  class op_99 operation
  class op_104 operation
  class op_107 operation
  class op_112 operation
  class op_117 operation
  class op_120 operation
  class op_122 operation
  class op_146 operation
  class op_148 operation
  class op_150 operation
  class op_152 operation
  class op_154 operation
  class op_156 operation
  class op_176 operation
  class op_177 operation
  class op_178 operation
  class op_179 operation
  class op_180 operation
  class op_181 operation
  class op_182 operation
  class op_183 operation
  class op_184 operation
  class op_185 operation
  class op_187 operation
  class op_188 operation
  class op_189 operation
  class op_190 operation
  class op_191 operation
  class op_192 operation
  class op_193 operation
  class op_194 operation
  class op_195 operation
  class op_196 operation
  class op_197 operation
  class op_198 operation
  class op_199 operation
  class op_200 operation
  class op_202 operation
  class op_203 operation
  class op_204 operation
  class op_205 operation
  class op_206 operation
  class op_207 operation
  class op_208 operation
  class op_209 operation
  class op_210 operation
  class op_211 operation
  class op_212 operation
  class op_213 operation
  class op_214 operation
  class op_215 operation
  class op_217 operation
  class op_218 operation
  class op_219 operation
  class op_220 operation
  class op_237 operation
  class op_247 operation
  class op_289 operation
  class op_290 operation
  class op_291 operation
  class op_292 operation
  class op_294 operation
  class op_298 operation
  class op_300 operation
  class op_321 operation
  class op_322 operation
  class op_323 operation
  class op_325 operation
  class op_331 operation
  class op_332 operation
  class op_333 operation
  class op_334 operation
  class op_336 operation
  class op_340 operation
  class op_342 operation
  class op_532 operation
  class op_533 operation
  class op_534 operation
  class op_535 operation
  class op_536 operation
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
    <return_type varref="0x295">
      <type color="0x2" id="0xeb85233ac29a7283">void *</type>
      <syntax></syntax>
      <syntax></syntax>
    </return_type>
    <syntax> </syntax>
    <syntax color="0x0">__cdecl</syntax>
    <syntax> </syntax>
    <funcname color="0x3">malloc</funcname>
    <syntax></syntax>
    <syntax open="123">(</syntax>
    <syntax></syntax>
    <vardecl symref="0x4000000000000000">
      <type color="0x2" id="0xc085d8972fcea1df">size_t</type>
      <syntax> </syntax>
      <variable color="0x6">_Size</variable>
    </vardecl>
    <syntax></syntax>
    <syntax close="123">)</syntax>
  </funcproto>
  <break indent="0"/>
  <syntax></syntax>
  <break indent="0"/>
  <syntax>{</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000002">
    <type color="0x2" id="0xc00000fe2e3c3bdf">int</type>
    <syntax> </syntax>
    <variable color="0x4">iVar1</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000003">
    <type color="0x2" id="0xc000fe2ec2902193">int8</type>
    <syntax> </syntax>
    <variable color="0x4">iVar2</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000004">
    <type color="0x2" id="0xd0756c6f90327283">ulong *</type>
    <syntax> </syntax>
    <variable color="0x4">puVar3</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000005">
    <type color="0x2" id="0xc085d8972fcea1df">size_t</type>
    <syntax> </syntax>
    <variable color="0x4">sVar4</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <block blockref="0">
    <block blockref="0">
      <syntax></syntax>
      <break indent="2"/>
      <op color="0x0" opref="0x1f">if</op>
      <syntax> </syntax>
      <syntax open="137">(</syntax>
      <syntax></syntax>
      <variable color="0x6" varref="0x1c6" opref="0x1d">_Size</variable>
      <syntax> </syntax>
      <op opref="0x1d">&lt;</op>
      <syntax> </syntax>
      <variable color="0x5" varref="0x627" opref="0x1d">0xffffffffffffffe1</variable>
      <syntax></syntax>
      <syntax close="137">)</syntax>
      <syntax> </syntax>
      <syntax>{</syntax>
      <block blockref="1">
        <block blockref="1">
          <break indent="4"/>
          <statement opref="0x214">
            <variable color="0x4" varref="0x628" opref="0x214">sVar4</variable>
            <syntax> </syntax>
            <op opref="0x214">=</op>
            <syntax> </syntax>
            <variable color="0x5" varref="0x58" opref="0x20">1</variable>
          </statement>
          <syntax></syntax>
          <syntax>;</syntax>
          <break indent="4"/>
          <op color="0x0" opref="0x2d">if</op>
          <syntax> </syntax>
          <syntax open="144">(</syntax>
          <syntax></syntax>
          <variable color="0x6" varref="0x1c6" opref="0x25">_Size</variable>
          <syntax> </syntax>
          <op opref="0x25">!=</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x65" opref="0x25">0</variable>
          <syntax></syntax>
          <syntax close="144">)</syntax>
          <syntax> </syntax>
          <syntax>{</syntax>
          <block blockref="2">
            <break indent="6"/>
            <statement opref="0x215">
              <variable color="0x4" varref="0x629" opref="0x215">sVar4</variable>
              <syntax> </syntax>
              <op opref="0x215">=</op>
              <syntax> </syntax>
              <variable color="0x6" varref="0x1c6" opref="0x215">_Size</variable>
            </statement>
            <syntax></syntax>
            <syntax>;</syntax>
          </block>
          <break indent="4"/>
          <syntax>}</syntax>
        </block>
        <block blockref="3">
          <break indent="4"/>
          <syntax color="0x0">do</syntax>
          <syntax> </syntax>
          <syntax>{</syntax>
          <block blockref="3">
            <block blockref="3">
              <block blockref="3">
                <block blockref="3">
                  <break indent="6"/>
                  <op color="0x0" opref="0x3a">if</op>
                  <syntax> </syntax>
                  <syntax open="156">(</syntax>
                  <syntax></syntax>
                  <variable color="0x7" varref="0x220" opref="0x34">DAT_142ce8908</variable>
                  <syntax> </syntax>
                  <op opref="0x34">==</op>
                  <syntax> </syntax>
                  <variable color="0x5" varref="0x89" opref="0x34">0</variable>
                  <syntax></syntax>
                  <syntax close="156">)</syntax>
                  <syntax> </syntax>
                  <syntax>{</syntax>
                  <block blockref="4">
                    <break indent="8"/>
                    <statement opref="0x3c">
                      <funcname color="0x3" opref="0x3c">_FF_MSGBANNER</funcname>
                      <syntax></syntax>
                      <syntax open="162">(</syntax>
                      <syntax></syntax>
                      <syntax close="162">)</syntax>
                    </statement>
                    <syntax></syntax>
                    <syntax>;</syntax>
                    <break indent="8"/>
                    <statement opref="0x3f">
                      <funcname color="0x3" opref="0x3f">FUN_141714a74</funcname>
                      <syntax></syntax>
                      <syntax open="165">(</syntax>
                      <syntax></syntax>
                      <variable color="0x5" varref="0x58a" opref="0x3f">0x1e</variable>
                      <syntax></syntax>
                      <syntax close="165">)</syntax>
                    </statement>
                    <syntax></syntax>
                    <syntax>;</syntax>
                    <break indent="8"/>
                    <statement opref="0x42">
                      <funcname color="0x3" opref="0x42">__crtExitProcess</funcname>
                      <syntax></syntax>
                      <syntax open="168">(</syntax>
                      <syntax></syntax>
                      <variable color="0x5" varref="0x58d" opref="0x42">0xff</variable>
                      <syntax></syntax>
                      <syntax close="168">)</syntax>
                    </statement>
                    <syntax></syntax>
                    <syntax>;</syntax>
                  </block>
                  <break indent="6"/>
                  <syntax>}</syntax>
                </block>
                <block blockref="5">
                  <break indent="6"/>
                  <statement opref="0x51">
                    <variable color="0x4" varref="0x286" opref="0x51">iVar2</variable>
                    <syntax> </syntax>
                    <op opref="0x51">=</op>
                    <syntax> </syntax>
                    <syntax open="173">(</syntax>
                    <syntax></syntax>
                    <op opref="0x51">*</op>
                    <syntax></syntax>
                    <variable color="0x7" varref="0x1fa" opref="0x51">DAT_141786328</variable>
                    <syntax></syntax>
                    <syntax close="173">)</syntax>
                    <syntax></syntax>
                    <syntax open="174">(</syntax>
                    <syntax></syntax>
                    <variable color="0x7" varref="0x227" opref="0x51">DAT_142ce8908</variable>
                    <syntax></syntax>
                    <op opref="0x51">,</op>
                    <syntax></syntax>
                    <variable color="0x5" varref="0x593" opref="0x51">0</variable>
                    <syntax></syntax>
                    <op opref="0x51">,</op>
                    <syntax></syntax>
                    <variable color="0x4" varref="0x3b0" opref="0x51">sVar4</variable>
                    <syntax></syntax>
                    <syntax close="174">)</syntax>
                  </statement>
                  <syntax></syntax>
                  <syntax>;</syntax>
                </block>
                <break indent="6"/>
                <op color="0x0" opref="0x5d">if</op>
                <syntax> </syntax>
                <syntax open="177">(</syntax>
                <syntax></syntax>
                <variable color="0x4" varref="0x286" opref="0x57">iVar2</variable>
                <syntax> </syntax>
                <op opref="0x57">!=</op>
                <syntax> </syntax>
                <variable color="0x5" varref="0xde" opref="0x57">0</variable>
                <syntax></syntax>
                <syntax close="177">)</syntax>
                <syntax> </syntax>
                <statement opref="0x5d">
                  <syntax color="0x0">goto</syntax>
                  <syntax> </syntax>
                  <label space="ram" off="0x14170f58e">code_r0x00014170f58e</label>
                  <syntax></syntax>
                  <syntax>;</syntax>
                </statement>
              </block>
              <block blockref="6"/>
              <break indent="6"/>
              <op color="0x0" opref="0x68">if</op>
              <syntax> </syntax>
              <syntax open="181">(</syntax>
              <syntax></syntax>
              <variable color="0x7" varref="0x23a" opref="0x63">DAT_142ce9440</variable>
              <syntax> </syntax>
              <op opref="0x63">==</op>
              <syntax> </syntax>
              <variable color="0x5" varref="0x626" opref="0x63">0</variable>
              <syntax></syntax>
              <syntax close="181">)</syntax>
              <syntax> </syntax>
              <syntax>{</syntax>
              <block blockref="7">
                <break indent="8"/>
                <statement opref="0x94">
                  <variable color="0x4" varref="0x1cc" opref="0x94">puVar3</variable>
                  <syntax> </syntax>
                  <op opref="0x94">=</op>
                  <syntax> </syntax>
                  <funcname color="0x3" opref="0x94">__doserrno</funcname>
                  <syntax></syntax>
                  <syntax open="188">(</syntax>
                  <syntax></syntax>
                  <syntax close="188">)</syntax>
                </statement>
                <syntax></syntax>
                <syntax>;</syntax>
                <break indent="8"/>
                <statement opref="0x96">
                  <op opref="0x96">*</op>
                  <syntax></syntax>
                  <syntax open="193">(</syntax>
                  <syntax></syntax>
                  <type color="0x2" id="0xf56e6b6d6e221707">undefined4</type>
                  <syntax> </syntax>
                  <op>*</op>
                  <syntax></syntax>
                  <syntax></syntax>
                  <syntax></syntax>
                  <syntax close="193">)</syntax>
                  <syntax></syntax>
                  <variable color="0x4" varref="0x1cc" opref="0x216">puVar3</variable>
                  <syntax> </syntax>
                  <op opref="0x96">=</op>
                  <syntax> </syntax>
                  <variable color="0x5" varref="0x597" opref="0x96">0xc</variable>
                </statement>
                <syntax></syntax>
                <syntax>;</syntax>
                <break indent="8"/>
                <statement opref="0x96">
                  <syntax color="0x0">break</syntax>
                  <syntax></syntax>
                  <syntax>;</syntax>
                </statement>
              </block>
              <break indent="6"/>
              <syntax>}</syntax>
            </block>
            <block blockref="8">
              <break indent="6"/>
              <statement opref="0x6b">
                <variable color="0x4" varref="0x1ce" opref="0x6b">iVar1</variable>
                <syntax> </syntax>
                <op opref="0x6b">=</op>
                <syntax> </syntax>
                <funcname color="0x3" opref="0x6b">_callnewh</funcname>
                <syntax></syntax>
                <syntax open="201">(</syntax>
                <syntax></syntax>
                <variable color="0x6" varref="0x317" opref="0x6b">_Size</variable>
                <syntax></syntax>
                <syntax close="201">)</syntax>
              </statement>
              <syntax></syntax>
              <syntax>;</syntax>
            </block>
          </block>
          <break indent="4"/>
          <syntax>}</syntax>
          <syntax> </syntax>
          <op color="0x0" opref="0x75">while</op>
          <syntax> </syntax>
          <syntax open="202">(</syntax>
          <syntax></syntax>
          <variable color="0x4" varref="0x1ce" opref="0x70">iVar1</variable>
          <syntax> </syntax>
          <op opref="0x70">!=</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x11f" opref="0x70">0</variable>
          <syntax></syntax>
          <syntax close="202">)</syntax>
          <syntax></syntax>
          <syntax>;</syntax>
        </block>
        <block blockref="9">
          <break indent="4"/>
          <statement opref="0x78">
            <variable color="0x4" varref="0x1cf" opref="0x78">puVar3</variable>
            <syntax> </syntax>
            <op opref="0x78">=</op>
            <syntax> </syntax>
            <funcname color="0x3" opref="0x78">__doserrno</funcname>
            <syntax></syntax>
            <syntax open="208">(</syntax>
            <syntax></syntax>
            <syntax close="208">)</syntax>
          </statement>
          <syntax></syntax>
          <syntax>;</syntax>
          <break indent="4"/>
          <statement opref="0x7a">
            <op opref="0x7a">*</op>
            <syntax></syntax>
            <syntax open="213">(</syntax>
            <syntax></syntax>
            <type color="0x2" id="0xf56e6b6d6e221707">undefined4</type>
            <syntax> </syntax>
            <op>*</op>
            <syntax></syntax>
            <syntax></syntax>
            <syntax></syntax>
            <syntax close="213">)</syntax>
            <syntax></syntax>
            <variable color="0x4" varref="0x1cf" opref="0x217">puVar3</variable>
            <syntax> </syntax>
            <op opref="0x7a">=</op>
            <syntax> </syntax>
            <variable color="0x5" varref="0x598" opref="0x7a">0xc</variable>
          </statement>
          <syntax></syntax>
          <syntax>;</syntax>
        </block>
      </block>
      <break indent="2"/>
      <syntax>}</syntax>
      <break indent="2"/>
      <syntax color="0x0">else</syntax>
      <syntax> </syntax>
      <syntax>{</syntax>
      <block blockref="10">
        <break indent="4"/>
        <statement opref="0x98">
          <funcname color="0x3" opref="0x98">_callnewh</funcname>
          <syntax></syntax>
          <syntax open="220">(</syntax>
          <syntax></syntax>
          <variable color="0x6" varref="0x1c6" opref="0x98">_Size</variable>
          <syntax></syntax>
          <syntax close="220">)</syntax>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0x9a">
          <variable color="0x4" varref="0x1c9" opref="0x9a">puVar3</variable>
          <syntax> </syntax>
          <op opref="0x9a">=</op>
          <syntax> </syntax>
          <funcname color="0x3" opref="0x9a">__doserrno</funcname>
          <syntax></syntax>
          <syntax open="224">(</syntax>
          <syntax></syntax>
          <syntax close="224">)</syntax>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0x9c">
          <op opref="0x9c">*</op>
          <syntax></syntax>
          <syntax open="229">(</syntax>
          <syntax></syntax>
          <type color="0x2" id="0xf56e6b6d6e221707">undefined4</type>
          <syntax> </syntax>
          <op>*</op>
          <syntax></syntax>
          <syntax></syntax>
          <syntax></syntax>
          <syntax close="229">)</syntax>
          <syntax></syntax>
          <variable color="0x4" varref="0x1c9" opref="0x218">puVar3</variable>
          <syntax> </syntax>
          <op opref="0x9c">=</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x599" opref="0x9c">0xc</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0xed">
          <variable color="0x4" varref="0x278" opref="0xed">iVar2</variable>
          <syntax> </syntax>
          <op opref="0xed">=</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x59d" opref="0xed">0</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
      </block>
      <break indent="2"/>
      <syntax>}</syntax>
    </block>
    <block blockref="11">
      <break indent="0"/>
      <label space="ram" off="0x14170f58e">code_r0x00014170f58e</label>
      <syntax></syntax>
      <syntax>:</syntax>
      <break indent="2"/>
      <statement opref="0x92">
        <op color="0x0" opref="0x92">return</op>
        <syntax> </syntax>
        <variable color="0x4" varref="0x295" opref="0x92">iVar2</variable>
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
