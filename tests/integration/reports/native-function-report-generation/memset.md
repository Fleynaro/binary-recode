# Function `memset` at `0x140006AA0`

## Function information

- **Entry address:** `0x140006AA0`
- **Name:** `memset`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl memset(void)`
- **Body ranges:** `0x140006AA0-0x140006B00, 0x140006B10-0x140006B1C, 0x140006B20-0x140006B4E, 0x140006B50-0x140006C82, 0x140006C90-0x140006D45, 0x140006D50-0x140006DEA`
- **Body address count:** `801`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `0`
- **Calling functions:** `7`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- None

### Calling functions

- [qsort.md](qsort.md) — `qsort` at `0x1400022B0`
- [acrt__call_reportfault.md](acrt__call_reportfault.md) — `call_reportfault` at `0x140002778`
- [crt__seh_guarded_call_void__operator_lambda_efdfa57d1f175319df784efa44bb7b81_lambda_5f0a4c1567f8adc6734073e5d1e1b35c___l__8E919DACE4C44628.md](crt__seh_guarded_call_void__operator_lambda_efdfa57d1f175319df784efa44bb7b81_lambda_5f0a4c1567f8adc6734073e5d1e1b35c___l__8E919DACE4C44628.md) — `operator_lambda_efdfa57d1f175319df784efa44bb7b81_lambda_5f0a4c1567f8adc6734073e5d1e1b35c___lambda_2e8a7d3640ea6ccb4c2413664c2db6fd__` at `0x140003F38`
- [setSBCS.md](setSBCS.md) — `setSBCS` at `0x140004224`
- [_setmbcp_nolock.md](_setmbcp_nolock.md) — `_setmbcp_nolock` at `0x140004858`
- [acrt__GetStringTypeA.md](acrt__GetStringTypeA.md) — `GetStringTypeA` at `0x140004E74`
- [_recalloc_base.md](_recalloc_base.md) — `_recalloc_base` at `0x140005AA0`

</details>

## Low p-code

- **Original instructions:** `161`
- **P-code instructions (operations):** `1024`

<details>
<summary>Expand low p-code</summary>

### `0x140006AA0` `MOV RAX,RCX`

```text
RAX = COPY(RCX)
```

### `0x140006AA3` `MOV R9,RCX`

```text
R9 = COPY(RCX)
```

### `0x140006AA6` `LEA R10,[0x140000000]`

```text
R10 = COPY(0x140000000:8)
```

### `0x140006AAD` `MOVZX EDX,DL`

```text
EDX = INT_ZEXT(DL)
RDX = INT_ZEXT(EDX)
```

### `0x140006AB0` `MOV R11,0x101010101010101`

```text
R11 = COPY(0x101010101010101:8)
```

### `0x140006ABA` `IMUL R11,RDX`

```text
unique_92C00:16 = INT_SEXT(R11)
unique_92D00:16 = INT_SEXT(RDX)
unique_92F00:16 = INT_MULT(unique_92C00:16, unique_92D00:16)
R11 = INT_MULT(R11, RDX)
unique_93200:8 = SUBPIECE(unique_92F00:16, 0x8:4)
unique_5A200:16 = INT_SEXT(R11)
CF = INT_NOTEQUAL(unique_5A200:16, unique_92F00:16)
OF = COPY(CF)
```

### `0x140006ABE` `MOVQ XMM0, R11`

```text
XMM0 = INT_ZEXT(R11)
```

### `0x140006AC3` `CMP R8,0xf`

```text
unique_78E00:8 = COPY(R8)
CF = INT_LESS(unique_78E00:8, 0xF:8)
OF = INT_SBORROW(unique_78E00:8, 0xF:8)
unique_79000:8 = INT_SUB(unique_78E00:8, 0xF:8)
SF = INT_SLESS(unique_79000:8, 0x0:8)
ZF = INT_EQUAL(unique_79000:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79000:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006AC7` `JA 0x140006b50`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x140006B50]:8, unique_25400:1)
```

### `0x140006ACD` `NOP dword ptr [RAX]`

```text
<instruction has no p-code operations>
```

### `0x140006AD0` `ADD RCX,R8`

```text
CF = INT_CARRY(RCX, R8)
OF = INT_SCARRY(RCX, R8)
RCX = INT_ADD(RCX, R8)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006AD3` `MOV R9D,dword ptr [R10 + R8*0x4 + 0x1d000]`

```text
unique_A700:8 = INT_ADD(0x1D000:8, R10)
unique_A800:8 = INT_MULT(R8, 0x4:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23D00:4 = LOAD(ram, unique_AA00:8)
R9D = COPY(unique_23D00:4)
R9 = INT_ZEXT(R9D)
```

### `0x140006ADB` `ADD R9,R10`

```text
CF = INT_CARRY(R9, R10)
OF = INT_SCARRY(R9, R10)
R9 = INT_ADD(R9, R10)
SF = INT_SLESS(R9, 0x0:8)
ZF = INT_EQUAL(R9, 0x0:8)
unique_58300:8 = INT_AND(R9, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006ADE` `JMP R9`

```text
BRANCHIND(R9)
```

### `0x140006AE1` `MOV qword ptr [RCX + -0xf],R11`

```text
unique_8F00:8 = INT_ADD(RCX, 0xFFFFFFFFFFFFFFF1:8)
unique_D500:8 = COPY(R11)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140006AE5` `MOV dword ptr [RCX + -0x7],R11D`

```text
unique_8F00:8 = INT_ADD(RCX, 0xFFFFFFFFFFFFFFF9:8)
unique_D400:4 = COPY(R11D)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x140006AE9` `MOV word ptr [RCX + -0x3],R11W`

```text
unique_8F00:8 = INT_ADD(RCX, 0xFFFFFFFFFFFFFFFD:8)
unique_D300:2 = COPY(R11W)
STORE(ram, unique_8F00:8, unique_D300:2)
```

### `0x140006AEE` `MOV byte ptr [RCX + -0x1],R11B`

```text
unique_8F00:8 = INT_ADD(RCX, 0xFFFFFFFFFFFFFFFF:8)
unique_D200:1 = COPY(R11B)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x140006AF2` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x140006AF3` `MOV qword ptr [RCX + -0xe],R11`

```text
unique_8F00:8 = INT_ADD(RCX, 0xFFFFFFFFFFFFFFF2:8)
unique_D500:8 = COPY(R11)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140006AF7` `MOV dword ptr [RCX + -0x6],R11D`

```text
unique_8F00:8 = INT_ADD(RCX, 0xFFFFFFFFFFFFFFFA:8)
unique_D400:4 = COPY(R11D)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x140006AFB` `MOV word ptr [RCX + -0x2],R11W`

```text
unique_8F00:8 = INT_ADD(RCX, 0xFFFFFFFFFFFFFFFE:8)
unique_D300:2 = COPY(R11W)
STORE(ram, unique_8F00:8, unique_D300:2)
```

### `0x140006B00` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x140006B10` `MOV qword ptr [RCX + -0xd],R11`

```text
unique_8F00:8 = INT_ADD(RCX, 0xFFFFFFFFFFFFFFF3:8)
unique_D500:8 = COPY(R11)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140006B14` `MOV dword ptr [RCX + -0x5],R11D`

```text
unique_8F00:8 = INT_ADD(RCX, 0xFFFFFFFFFFFFFFFB:8)
unique_D400:4 = COPY(R11D)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x140006B18` `MOV byte ptr [RCX + -0x1],R11B`

```text
unique_8F00:8 = INT_ADD(RCX, 0xFFFFFFFFFFFFFFFF:8)
unique_D200:1 = COPY(R11B)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x140006B1C` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x140006B20` `MOV qword ptr [RCX + -0xc],R11`

```text
unique_8F00:8 = INT_ADD(RCX, 0xFFFFFFFFFFFFFFF4:8)
unique_D500:8 = COPY(R11)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140006B24` `MOV dword ptr [RCX + -0x4],R11D`

```text
unique_8F00:8 = INT_ADD(RCX, 0xFFFFFFFFFFFFFFFC:8)
unique_D400:4 = COPY(R11D)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x140006B28` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x140006B29` `MOV qword ptr [RCX + -0xb],R11`

```text
unique_8F00:8 = INT_ADD(RCX, 0xFFFFFFFFFFFFFFF5:8)
unique_D500:8 = COPY(R11)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140006B2D` `MOV word ptr [RCX + -0x3],R11W`

```text
unique_8F00:8 = INT_ADD(RCX, 0xFFFFFFFFFFFFFFFD:8)
unique_D300:2 = COPY(R11W)
STORE(ram, unique_8F00:8, unique_D300:2)
```

### `0x140006B32` `MOV byte ptr [RCX + -0x1],R11B`

```text
unique_8F00:8 = INT_ADD(RCX, 0xFFFFFFFFFFFFFFFF:8)
unique_D200:1 = COPY(R11B)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x140006B36` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x140006B37` `MOV qword ptr [RCX + -0x9],R11`

```text
unique_8F00:8 = INT_ADD(RCX, 0xFFFFFFFFFFFFFFF7:8)
unique_D500:8 = COPY(R11)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140006B3B` `MOV byte ptr [RCX + -0x1],R11B`

```text
unique_8F00:8 = INT_ADD(RCX, 0xFFFFFFFFFFFFFFFF:8)
unique_D200:1 = COPY(R11B)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x140006B3F` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x140006B40` `MOV qword ptr [RCX + -0xa],R11`

```text
unique_8F00:8 = INT_ADD(RCX, 0xFFFFFFFFFFFFFFF6:8)
unique_D500:8 = COPY(R11)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140006B44` `MOV word ptr [RCX + -0x2],R11W`

```text
unique_8F00:8 = INT_ADD(RCX, 0xFFFFFFFFFFFFFFFE:8)
unique_D300:2 = COPY(R11W)
STORE(ram, unique_8F00:8, unique_D300:2)
```

### `0x140006B49` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x140006B4A` `MOV qword ptr [RCX + -0x8],R11`

```text
unique_8F00:8 = INT_ADD(RCX, 0xFFFFFFFFFFFFFFF8:8)
unique_D500:8 = COPY(R11)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140006B4E` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x140006B50` `PUNPCKLQDQ XMM0, XMM0`

```text
XMM0_Qb = COPY(XMM0_Qa)
```

### `0x140006B54` `CMP R8,0x20`

```text
unique_78E00:8 = COPY(R8)
CF = INT_LESS(unique_78E00:8, 0x20:8)
OF = INT_SBORROW(unique_78E00:8, 0x20:8)
unique_79000:8 = INT_SUB(unique_78E00:8, 0x20:8)
SF = INT_SLESS(unique_79000:8, 0x0:8)
ZF = INT_EQUAL(unique_79000:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79000:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006B58` `JA 0x140006b66`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x140006B66]:8, unique_25400:1)
```

### `0x140006B5A` `MOVDQU xmmword ptr [RCX], XMM0`

```text
unique_D700:16 = COPY(XMM0)
STORE(ram, RCX, unique_D700:16)
```

### `0x140006B5E` `MOVDQU xmmword ptr [RCX + R8*0x1 + -0x10], XMM0`

```text
unique_9E00:8 = INT_ADD(0xFFFFFFFFFFFFFFF0:8, RCX)
unique_9F00:8 = INT_MULT(R8, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_A100:8, unique_D700:16)
```

### `0x140006B65` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x140006B66` `CMP dword ptr [0x1400197f0],0x3`

```text
unique_78B00:4 = COPY(ram[0x1400197F0]:4)
CF = INT_LESS(unique_78B00:4, 0x3:4)
OF = INT_SBORROW(unique_78B00:4, 0x3:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x3:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006B6D` `JC 0x140006d50`

```text
CBRANCH(ram[0x140006D50]:8, CF)
```

### `0x140006B73` `CMP R8,qword ptr [0x1400197f8]`

```text
unique_7A900:8 = COPY(ram[0x1400197F8]:8)
CF = INT_LESS(R8, unique_7A900:8)
OF = INT_SBORROW(R8, unique_7A900:8)
unique_7AB00:8 = INT_SUB(R8, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006B7A` `JBE 0x140006b92`

```text
unique_25100:1 = BOOL_OR(CF, ZF)
CBRANCH(ram[0x140006B92]:8, unique_25100:1)
```

### `0x140006B7C` `CMP R8,qword ptr [0x140019800]`

```text
unique_7A900:8 = COPY(ram[0x140019800]:8)
CF = INT_LESS(R8, unique_7A900:8)
OF = INT_SBORROW(R8, unique_7A900:8)
unique_7AB00:8 = INT_SUB(R8, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006B83` `JA 0x140006b92`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x140006B92]:8, unique_25400:1)
```

### `0x140006B85` `TEST byte ptr [0x14001a5a4],0x2`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D2700:1 = INT_AND(ram[0x14001A5A4]:1, 0x2:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006B8C` `JNZ 0x140006a80`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140006A80]:8, unique_24F00:1)
```

### `0x140006B92` `VINSERTF128 YMM0, YMM0, XMM0, 0x1`

```text
unique_1DD800:1 = INT_AND(0x1:1, 0x1:1)
unique_1DDA00:1 = INT_EQUAL(unique_1DD800:1, 0x1:1)
unique_1DDB00:16 = COPY(XMM0)
unique_1DDC00:16 = COPY(YMM0_H)
unique_1DDD00:16 = COPY(XMM0)
XMM0 = COPY(unique_1DDD00:16)
YMM0_H = COPY(unique_1DDC00:16)
unique_1DDE00:1 = INT_EQUAL(unique_1DDA00:1, 0x0:1)
CBRANCH(0x3:4, unique_1DDE00:1)
XMM0 = COPY(unique_1DDB00:16)
YMM0_H = COPY(unique_1DDD00:16)
ZMM0 = INT_ZEXT(YMM0)
```

### `0x140006B98` `MOV R9,RCX`

```text
R9 = COPY(RCX)
```

### `0x140006B9B` `AND R9,0x1f`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R9 = INT_AND(R9, 0x1F:8)
SF = INT_SLESS(R9, 0x0:8)
ZF = INT_EQUAL(R9, 0x0:8)
unique_58300:8 = INT_AND(R9, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006B9F` `SUB R9,0x20`

```text
CF = INT_LESS(R9, 0x20:8)
OF = INT_SBORROW(R9, 0x20:8)
R9 = INT_SUB(R9, 0x20:8)
SF = INT_SLESS(R9, 0x0:8)
ZF = INT_EQUAL(R9, 0x0:8)
unique_58300:8 = INT_AND(R9, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006BA3` `SUB RCX,R9`

```text
CF = INT_LESS(RCX, R9)
OF = INT_SBORROW(RCX, R9)
RCX = INT_SUB(RCX, R9)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006BA6` `SUB RDX,R9`

```text
CF = INT_LESS(RDX, R9)
OF = INT_SBORROW(RDX, R9)
RDX = INT_SUB(RDX, R9)
SF = INT_SLESS(RDX, 0x0:8)
ZF = INT_EQUAL(RDX, 0x0:8)
unique_58300:8 = INT_AND(RDX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006BA9` `ADD R8,R9`

```text
CF = INT_CARRY(R8, R9)
OF = INT_SCARRY(R8, R9)
R8 = INT_ADD(R8, R9)
SF = INT_SLESS(R8, 0x0:8)
ZF = INT_EQUAL(R8, 0x0:8)
unique_58300:8 = INT_AND(R8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006BAC` `CMP R8,0x100`

```text
unique_78500:8 = COPY(R8)
CF = INT_LESS(unique_78500:8, 0x100:8)
OF = INT_SBORROW(unique_78500:8, 0x100:8)
unique_78700:8 = INT_SUB(unique_78500:8, 0x100:8)
SF = INT_SLESS(unique_78700:8, 0x0:8)
ZF = INT_EQUAL(unique_78700:8, 0x0:8)
unique_58300:8 = INT_AND(unique_78700:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006BB3` `JBE 0x140006c1a`

```text
unique_25100:1 = BOOL_OR(CF, ZF)
CBRANCH(ram[0x140006C1A]:8, unique_25100:1)
```

### `0x140006BB5` `CMP R8,qword ptr [0x140019800]`

```text
unique_7A900:8 = COPY(ram[0x140019800]:8)
CF = INT_LESS(R8, unique_7A900:8)
OF = INT_SBORROW(R8, unique_7A900:8)
unique_7AB00:8 = INT_SUB(R8, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006BBC` `JA 0x140006c90`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x140006C90]:8, unique_25400:1)
```

### `0x140006BC2` `NOP dword ptr [RAX + RAX*0x1]`

```text
unique_AB00:8 = INT_MULT(RAX, 0x1:8)
unique_AD00:8 = INT_ADD(RAX, unique_AB00:8)
```

### `0x140006BD0` `VMOVDQA ymmword ptr [RCX], YMM0`

```text
unique_D800:32 = COPY(YMM0)
STORE(ram, RCX, unique_D800:32)
```

### `0x140006BD4` `VMOVDQA ymmword ptr [RCX + 0x20], YMM0`

```text
unique_8F00:8 = INT_ADD(RCX, 0x20:8)
unique_D800:32 = COPY(YMM0)
STORE(ram, unique_8F00:8, unique_D800:32)
```

### `0x140006BD9` `VMOVDQA ymmword ptr [RCX + 0x40], YMM0`

```text
unique_8F00:8 = INT_ADD(RCX, 0x40:8)
unique_D800:32 = COPY(YMM0)
STORE(ram, unique_8F00:8, unique_D800:32)
```

### `0x140006BDE` `VMOVDQA ymmword ptr [RCX + 0x60], YMM0`

```text
unique_8F00:8 = INT_ADD(RCX, 0x60:8)
unique_D800:32 = COPY(YMM0)
STORE(ram, unique_8F00:8, unique_D800:32)
```

### `0x140006BE3` `VMOVDQA ymmword ptr [RCX + 0x80], YMM0`

```text
unique_9100:8 = INT_ADD(RCX, 0x80:8)
unique_D800:32 = COPY(YMM0)
STORE(ram, unique_9100:8, unique_D800:32)
```

### `0x140006BEB` `VMOVDQA ymmword ptr [RCX + 0xa0], YMM0`

```text
unique_9100:8 = INT_ADD(RCX, 0xA0:8)
unique_D800:32 = COPY(YMM0)
STORE(ram, unique_9100:8, unique_D800:32)
```

### `0x140006BF3` `VMOVDQA ymmword ptr [RCX + 0xc0], YMM0`

```text
unique_9100:8 = INT_ADD(RCX, 0xC0:8)
unique_D800:32 = COPY(YMM0)
STORE(ram, unique_9100:8, unique_D800:32)
```

### `0x140006BFB` `VMOVDQA ymmword ptr [RCX + 0xe0], YMM0`

```text
unique_9100:8 = INT_ADD(RCX, 0xE0:8)
unique_D800:32 = COPY(YMM0)
STORE(ram, unique_9100:8, unique_D800:32)
```

### `0x140006C03` `ADD RCX,0x100`

```text
CF = INT_CARRY(RCX, 0x100:8)
OF = INT_SCARRY(RCX, 0x100:8)
RCX = INT_ADD(RCX, 0x100:8)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006C0A` `SUB R8,0x100`

```text
CF = INT_LESS(R8, 0x100:8)
OF = INT_SBORROW(R8, 0x100:8)
R8 = INT_SUB(R8, 0x100:8)
SF = INT_SLESS(R8, 0x0:8)
ZF = INT_EQUAL(R8, 0x0:8)
unique_58300:8 = INT_AND(R8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006C11` `CMP R8,0x100`

```text
unique_78500:8 = COPY(R8)
CF = INT_LESS(unique_78500:8, 0x100:8)
OF = INT_SBORROW(unique_78500:8, 0x100:8)
unique_78700:8 = INT_SUB(unique_78500:8, 0x100:8)
SF = INT_SLESS(unique_78700:8, 0x0:8)
ZF = INT_EQUAL(unique_78700:8, 0x0:8)
unique_58300:8 = INT_AND(unique_78700:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006C18` `JNC 0x140006bd0`

```text
unique_24D00:1 = BOOL_NEGATE(CF)
CBRANCH(ram[0x140006BD0]:8, unique_24D00:1)
```

### `0x140006C1A` `LEA R9,[R8 + 0x1f]`

```text
unique_8F00:8 = INT_ADD(R8, 0x1F:8)
R9 = COPY(unique_8F00:8)
```

### `0x140006C1E` `AND R9,-0x20`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R9 = INT_AND(R9, 0xFFFFFFFFFFFFFFE0:8)
SF = INT_SLESS(R9, 0x0:8)
ZF = INT_EQUAL(R9, 0x0:8)
unique_58300:8 = INT_AND(R9, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006C22` `MOV R11,R9`

```text
R11 = COPY(R9)
```

### `0x140006C25` `SHR R11,0x5`

```text
unique_CF800:4 = INT_AND(0x5:4, 0x3F:4)
unique_CF900:8 = COPY(R11)
R11 = INT_RIGHT(R11, unique_CF800:4)
unique_5BE00:1 = INT_EQUAL(unique_CF800:4, 0x0:4)
unique_5BF00:4 = INT_SUB(unique_CF800:4, 0x1:4)
unique_5C000:8 = INT_RIGHT(unique_CF900:8, unique_5BF00:4)
unique_5C100:8 = INT_AND(unique_5C000:8, 0x1:8)
unique_5C200:1 = INT_NOTEQUAL(unique_5C100:8, 0x0:8)
unique_0:1 = COPY(unique_5BE00:1)
unique_100:1 = INT_MULT(unique_0:1, CF)
unique_200:1 = BOOL_NEGATE(unique_5BE00:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5C200:1)
CF = INT_OR(unique_100:1, unique_400:1)
unique_5C300:1 = INT_EQUAL(unique_CF800:4, 0x1:4)
unique_5C400:1 = INT_SLESS(unique_CF900:8, 0x0:8)
unique_0:1 = COPY(unique_5C300:1)
unique_100:1 = INT_MULT(unique_0:1, 0x0:1)
unique_200:1 = BOOL_NEGATE(unique_5C300:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5C400:1)
OF = INT_OR(unique_100:1, unique_400:1)
unique_58800:1 = INT_NOTEQUAL(unique_CF800:4, 0x0:4)
unique_58A00:1 = INT_SLESS(R11, 0x0:8)
unique_58B00:1 = BOOL_NEGATE(unique_58800:1)
unique_58C00:1 = INT_AND(unique_58B00:1, SF)
unique_58D00:1 = INT_AND(unique_58800:1, unique_58A00:1)
SF = INT_OR(unique_58C00:1, unique_58D00:1)
unique_59000:1 = INT_EQUAL(R11, 0x0:8)
unique_59100:1 = BOOL_NEGATE(unique_58800:1)
unique_59200:1 = INT_AND(unique_59100:1, ZF)
unique_59300:1 = INT_AND(unique_58800:1, unique_59000:1)
ZF = INT_OR(unique_59200:1, unique_59300:1)
unique_59500:8 = INT_AND(R11, 0xFF:8)
unique_59600:1 = POPCOUNT(unique_59500:8)
unique_59700:1 = INT_AND(unique_59600:1, 0x1:1)
unique_59900:1 = INT_EQUAL(unique_59700:1, 0x0:1)
unique_59A00:1 = BOOL_NEGATE(unique_58800:1)
unique_59B00:1 = INT_AND(unique_59A00:1, PF)
unique_59C00:1 = INT_AND(unique_58800:1, unique_59900:1)
PF = INT_OR(unique_59B00:1, unique_59C00:1)
```

### `0x140006C29` `MOV R11D,dword ptr [R10 + R11*0x4 + 0x1d040]`

```text
unique_A700:8 = INT_ADD(0x1D040:8, R10)
unique_A800:8 = INT_MULT(R11, 0x4:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23D00:4 = LOAD(ram, unique_AA00:8)
R11D = COPY(unique_23D00:4)
R11 = INT_ZEXT(R11D)
```

### `0x140006C31` `ADD R11,R10`

```text
CF = INT_CARRY(R11, R10)
OF = INT_SCARRY(R11, R10)
R11 = INT_ADD(R11, R10)
SF = INT_SLESS(R11, 0x0:8)
ZF = INT_EQUAL(R11, 0x0:8)
unique_58300:8 = INT_AND(R11, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006C34` `JMP R11`

```text
BRANCHIND(R11)
```

### `0x140006C37` `VMOVDQU ymmword ptr [RCX + R9*0x1 + -0x100], YMM0`

```text
unique_A700:8 = INT_ADD(0xFFFFFFFFFFFFFF00:8, RCX)
unique_A800:8 = INT_MULT(R9, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_D800:32 = COPY(YMM0)
STORE(ram, unique_AA00:8, unique_D800:32)
```

### `0x140006C41` `VMOVDQU ymmword ptr [RCX + R9*0x1 + -0xe0], YMM0`

```text
unique_A700:8 = INT_ADD(0xFFFFFFFFFFFFFF20:8, RCX)
unique_A800:8 = INT_MULT(R9, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_D800:32 = COPY(YMM0)
STORE(ram, unique_AA00:8, unique_D800:32)
```

### `0x140006C4B` `VMOVDQU ymmword ptr [RCX + R9*0x1 + -0xc0], YMM0`

```text
unique_A700:8 = INT_ADD(0xFFFFFFFFFFFFFF40:8, RCX)
unique_A800:8 = INT_MULT(R9, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_D800:32 = COPY(YMM0)
STORE(ram, unique_AA00:8, unique_D800:32)
```

### `0x140006C55` `VMOVDQU ymmword ptr [RCX + R9*0x1 + -0xa0], YMM0`

```text
unique_A700:8 = INT_ADD(0xFFFFFFFFFFFFFF60:8, RCX)
unique_A800:8 = INT_MULT(R9, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_D800:32 = COPY(YMM0)
STORE(ram, unique_AA00:8, unique_D800:32)
```

### `0x140006C5F` `VMOVDQU ymmword ptr [RCX + R9*0x1 + -0x80], YMM0`

```text
unique_9E00:8 = INT_ADD(0xFFFFFFFFFFFFFF80:8, RCX)
unique_9F00:8 = INT_MULT(R9, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D800:32 = COPY(YMM0)
STORE(ram, unique_A100:8, unique_D800:32)
```

### `0x140006C66` `VMOVDQU ymmword ptr [RCX + R9*0x1 + -0x60], YMM0`

```text
unique_9E00:8 = INT_ADD(0xFFFFFFFFFFFFFFA0:8, RCX)
unique_9F00:8 = INT_MULT(R9, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D800:32 = COPY(YMM0)
STORE(ram, unique_A100:8, unique_D800:32)
```

### `0x140006C6D` `VMOVDQU ymmword ptr [RCX + R9*0x1 + -0x40], YMM0`

```text
unique_9E00:8 = INT_ADD(0xFFFFFFFFFFFFFFC0:8, RCX)
unique_9F00:8 = INT_MULT(R9, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D800:32 = COPY(YMM0)
STORE(ram, unique_A100:8, unique_D800:32)
```

### `0x140006C74` `VMOVDQU ymmword ptr [RCX + R8*0x1 + -0x20], YMM0`

```text
unique_9E00:8 = INT_ADD(0xFFFFFFFFFFFFFFE0:8, RCX)
unique_9F00:8 = INT_MULT(R8, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D800:32 = COPY(YMM0)
STORE(ram, unique_A100:8, unique_D800:32)
```

### `0x140006C7B` `VMOVDQU ymmword ptr [RAX], YMM0`

```text
unique_D800:32 = COPY(YMM0)
STORE(ram, RAX, unique_D800:32)
```

### `0x140006C7F` `VZEROUPPER`

```text
YMM0_H = COPY(0x0:8)
YMM0_H = COPY(0x0:8)
register[0x1220]:8 = COPY(0x0:8)
register[0x1228]:8 = COPY(0x0:8)
register[0x1230]:8 = COPY(0x0:8)
register[0x1238]:8 = COPY(0x0:8)
YMM1_H = COPY(0x0:8)
YMM1_H = COPY(0x0:8)
register[0x1260]:8 = COPY(0x0:8)
register[0x1268]:8 = COPY(0x0:8)
register[0x1270]:8 = COPY(0x0:8)
register[0x1278]:8 = COPY(0x0:8)
YMM2_H = COPY(0x0:8)
YMM2_H = COPY(0x0:8)
register[0x12A0]:8 = COPY(0x0:8)
register[0x12A8]:8 = COPY(0x0:8)
register[0x12B0]:8 = COPY(0x0:8)
register[0x12B8]:8 = COPY(0x0:8)
YMM3_H = COPY(0x0:8)
YMM3_H = COPY(0x0:8)
register[0x12E0]:8 = COPY(0x0:8)
register[0x12E8]:8 = COPY(0x0:8)
register[0x12F0]:8 = COPY(0x0:8)
register[0x12F8]:8 = COPY(0x0:8)
YMM4_H = COPY(0x0:8)
YMM4_H = COPY(0x0:8)
register[0x1320]:8 = COPY(0x0:8)
register[0x1328]:8 = COPY(0x0:8)
register[0x1330]:8 = COPY(0x0:8)
register[0x1338]:8 = COPY(0x0:8)
YMM5_H = COPY(0x0:8)
YMM5_H = COPY(0x0:8)
register[0x1360]:8 = COPY(0x0:8)
register[0x1368]:8 = COPY(0x0:8)
register[0x1370]:8 = COPY(0x0:8)
register[0x1378]:8 = COPY(0x0:8)
YMM6_H = COPY(0x0:8)
YMM6_H = COPY(0x0:8)
register[0x13A0]:8 = COPY(0x0:8)
register[0x13A8]:8 = COPY(0x0:8)
register[0x13B0]:8 = COPY(0x0:8)
register[0x13B8]:8 = COPY(0x0:8)
YMM7_H = COPY(0x0:8)
YMM7_H = COPY(0x0:8)
register[0x13E0]:8 = COPY(0x0:8)
register[0x13E8]:8 = COPY(0x0:8)
register[0x13F0]:8 = COPY(0x0:8)
register[0x13F8]:8 = COPY(0x0:8)
YMM8_H = COPY(0x0:8)
YMM8_H = COPY(0x0:8)
register[0x1420]:8 = COPY(0x0:8)
register[0x1428]:8 = COPY(0x0:8)
register[0x1430]:8 = COPY(0x0:8)
register[0x1438]:8 = COPY(0x0:8)
YMM9_H = COPY(0x0:8)
YMM9_H = COPY(0x0:8)
register[0x1460]:8 = COPY(0x0:8)
register[0x1468]:8 = COPY(0x0:8)
register[0x1470]:8 = COPY(0x0:8)
register[0x1478]:8 = COPY(0x0:8)
YMM10_H = COPY(0x0:8)
YMM10_H = COPY(0x0:8)
register[0x14A0]:8 = COPY(0x0:8)
register[0x14A8]:8 = COPY(0x0:8)
register[0x14B0]:8 = COPY(0x0:8)
register[0x14B8]:8 = COPY(0x0:8)
YMM11_H = COPY(0x0:8)
YMM11_H = COPY(0x0:8)
register[0x14E0]:8 = COPY(0x0:8)
register[0x14E8]:8 = COPY(0x0:8)
register[0x14F0]:8 = COPY(0x0:8)
register[0x14F8]:8 = COPY(0x0:8)
YMM12_H = COPY(0x0:8)
YMM12_H = COPY(0x0:8)
register[0x1520]:8 = COPY(0x0:8)
register[0x1528]:8 = COPY(0x0:8)
register[0x1530]:8 = COPY(0x0:8)
register[0x1538]:8 = COPY(0x0:8)
YMM13_H = COPY(0x0:8)
YMM13_H = COPY(0x0:8)
register[0x1560]:8 = COPY(0x0:8)
register[0x1568]:8 = COPY(0x0:8)
register[0x1570]:8 = COPY(0x0:8)
register[0x1578]:8 = COPY(0x0:8)
YMM14_H = COPY(0x0:8)
YMM14_H = COPY(0x0:8)
register[0x15A0]:8 = COPY(0x0:8)
register[0x15A8]:8 = COPY(0x0:8)
register[0x15B0]:8 = COPY(0x0:8)
register[0x15B8]:8 = COPY(0x0:8)
YMM15_H = COPY(0x0:8)
YMM15_H = COPY(0x0:8)
register[0x15E0]:8 = COPY(0x0:8)
register[0x15E8]:8 = COPY(0x0:8)
register[0x15F0]:8 = COPY(0x0:8)
register[0x15F8]:8 = COPY(0x0:8)
```

### `0x140006C82` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x140006C90` `VMOVNTDQ ymmword ptr [RCX], YMM0`

```text
unique_D800:32 = CALLOTHER(0x14F:4, YMM0)
STORE(ram, RCX, unique_D800:32)
```

### `0x140006C94` `VMOVNTDQ ymmword ptr [RCX + 0x20], YMM0`

```text
unique_8F00:8 = INT_ADD(RCX, 0x20:8)
unique_D800:32 = CALLOTHER(0x14F:4, YMM0)
STORE(ram, unique_8F00:8, unique_D800:32)
```

### `0x140006C99` `VMOVNTDQ ymmword ptr [RCX + 0x40], YMM0`

```text
unique_8F00:8 = INT_ADD(RCX, 0x40:8)
unique_D800:32 = CALLOTHER(0x14F:4, YMM0)
STORE(ram, unique_8F00:8, unique_D800:32)
```

### `0x140006C9E` `VMOVNTDQ ymmword ptr [RCX + 0x60], YMM0`

```text
unique_8F00:8 = INT_ADD(RCX, 0x60:8)
unique_D800:32 = CALLOTHER(0x14F:4, YMM0)
STORE(ram, unique_8F00:8, unique_D800:32)
```

### `0x140006CA3` `VMOVNTDQ ymmword ptr [RCX + 0x80], YMM0`

```text
unique_9100:8 = INT_ADD(RCX, 0x80:8)
unique_D800:32 = CALLOTHER(0x14F:4, YMM0)
STORE(ram, unique_9100:8, unique_D800:32)
```

### `0x140006CAB` `VMOVNTDQ ymmword ptr [RCX + 0xa0], YMM0`

```text
unique_9100:8 = INT_ADD(RCX, 0xA0:8)
unique_D800:32 = CALLOTHER(0x14F:4, YMM0)
STORE(ram, unique_9100:8, unique_D800:32)
```

### `0x140006CB3` `VMOVNTDQ ymmword ptr [RCX + 0xc0], YMM0`

```text
unique_9100:8 = INT_ADD(RCX, 0xC0:8)
unique_D800:32 = CALLOTHER(0x14F:4, YMM0)
STORE(ram, unique_9100:8, unique_D800:32)
```

### `0x140006CBB` `VMOVNTDQ ymmword ptr [RCX + 0xe0], YMM0`

```text
unique_9100:8 = INT_ADD(RCX, 0xE0:8)
unique_D800:32 = CALLOTHER(0x14F:4, YMM0)
STORE(ram, unique_9100:8, unique_D800:32)
```

### `0x140006CC3` `ADD RCX,0x100`

```text
CF = INT_CARRY(RCX, 0x100:8)
OF = INT_SCARRY(RCX, 0x100:8)
RCX = INT_ADD(RCX, 0x100:8)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006CCA` `SUB R8,0x100`

```text
CF = INT_LESS(R8, 0x100:8)
OF = INT_SBORROW(R8, 0x100:8)
R8 = INT_SUB(R8, 0x100:8)
SF = INT_SLESS(R8, 0x0:8)
ZF = INT_EQUAL(R8, 0x0:8)
unique_58300:8 = INT_AND(R8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006CD1` `CMP R8,0x100`

```text
unique_78500:8 = COPY(R8)
CF = INT_LESS(unique_78500:8, 0x100:8)
OF = INT_SBORROW(unique_78500:8, 0x100:8)
unique_78700:8 = INT_SUB(unique_78500:8, 0x100:8)
SF = INT_SLESS(unique_78700:8, 0x0:8)
ZF = INT_EQUAL(unique_78700:8, 0x0:8)
unique_58300:8 = INT_AND(unique_78700:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006CD8` `JNC 0x140006c90`

```text
unique_24D00:1 = BOOL_NEGATE(CF)
CBRANCH(ram[0x140006C90]:8, unique_24D00:1)
```

### `0x140006CDA` `LEA R9,[R8 + 0x1f]`

```text
unique_8F00:8 = INT_ADD(R8, 0x1F:8)
R9 = COPY(unique_8F00:8)
```

### `0x140006CDE` `AND R9,-0x20`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R9 = INT_AND(R9, 0xFFFFFFFFFFFFFFE0:8)
SF = INT_SLESS(R9, 0x0:8)
ZF = INT_EQUAL(R9, 0x0:8)
unique_58300:8 = INT_AND(R9, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006CE2` `MOV R11,R9`

```text
R11 = COPY(R9)
```

### `0x140006CE5` `SHR R11,0x5`

```text
unique_CF800:4 = INT_AND(0x5:4, 0x3F:4)
unique_CF900:8 = COPY(R11)
R11 = INT_RIGHT(R11, unique_CF800:4)
unique_5BE00:1 = INT_EQUAL(unique_CF800:4, 0x0:4)
unique_5BF00:4 = INT_SUB(unique_CF800:4, 0x1:4)
unique_5C000:8 = INT_RIGHT(unique_CF900:8, unique_5BF00:4)
unique_5C100:8 = INT_AND(unique_5C000:8, 0x1:8)
unique_5C200:1 = INT_NOTEQUAL(unique_5C100:8, 0x0:8)
unique_0:1 = COPY(unique_5BE00:1)
unique_100:1 = INT_MULT(unique_0:1, CF)
unique_200:1 = BOOL_NEGATE(unique_5BE00:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5C200:1)
CF = INT_OR(unique_100:1, unique_400:1)
unique_5C300:1 = INT_EQUAL(unique_CF800:4, 0x1:4)
unique_5C400:1 = INT_SLESS(unique_CF900:8, 0x0:8)
unique_0:1 = COPY(unique_5C300:1)
unique_100:1 = INT_MULT(unique_0:1, 0x0:1)
unique_200:1 = BOOL_NEGATE(unique_5C300:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5C400:1)
OF = INT_OR(unique_100:1, unique_400:1)
unique_58800:1 = INT_NOTEQUAL(unique_CF800:4, 0x0:4)
unique_58A00:1 = INT_SLESS(R11, 0x0:8)
unique_58B00:1 = BOOL_NEGATE(unique_58800:1)
unique_58C00:1 = INT_AND(unique_58B00:1, SF)
unique_58D00:1 = INT_AND(unique_58800:1, unique_58A00:1)
SF = INT_OR(unique_58C00:1, unique_58D00:1)
unique_59000:1 = INT_EQUAL(R11, 0x0:8)
unique_59100:1 = BOOL_NEGATE(unique_58800:1)
unique_59200:1 = INT_AND(unique_59100:1, ZF)
unique_59300:1 = INT_AND(unique_58800:1, unique_59000:1)
ZF = INT_OR(unique_59200:1, unique_59300:1)
unique_59500:8 = INT_AND(R11, 0xFF:8)
unique_59600:1 = POPCOUNT(unique_59500:8)
unique_59700:1 = INT_AND(unique_59600:1, 0x1:1)
unique_59900:1 = INT_EQUAL(unique_59700:1, 0x0:1)
unique_59A00:1 = BOOL_NEGATE(unique_58800:1)
unique_59B00:1 = INT_AND(unique_59A00:1, PF)
unique_59C00:1 = INT_AND(unique_58800:1, unique_59900:1)
PF = INT_OR(unique_59B00:1, unique_59C00:1)
```

### `0x140006CE9` `MOV R11D,dword ptr [R10 + R11*0x4 + 0x1d064]`

```text
unique_A700:8 = INT_ADD(0x1D064:8, R10)
unique_A800:8 = INT_MULT(R11, 0x4:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23D00:4 = LOAD(ram, unique_AA00:8)
R11D = COPY(unique_23D00:4)
R11 = INT_ZEXT(R11D)
```

### `0x140006CF1` `ADD R11,R10`

```text
CF = INT_CARRY(R11, R10)
OF = INT_SCARRY(R11, R10)
R11 = INT_ADD(R11, R10)
SF = INT_SLESS(R11, 0x0:8)
ZF = INT_EQUAL(R11, 0x0:8)
unique_58300:8 = INT_AND(R11, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006CF4` `JMP R11`

```text
BRANCHIND(R11)
```

### `0x140006CF7` `VMOVNTDQ ymmword ptr [RCX + R9*0x1 + -0x100], YMM0`

```text
unique_A700:8 = INT_ADD(0xFFFFFFFFFFFFFF00:8, RCX)
unique_A800:8 = INT_MULT(R9, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_D800:32 = CALLOTHER(0x14F:4, YMM0)
STORE(ram, unique_AA00:8, unique_D800:32)
```

### `0x140006D01` `VMOVNTDQ ymmword ptr [RCX + R9*0x1 + -0xe0], YMM0`

```text
unique_A700:8 = INT_ADD(0xFFFFFFFFFFFFFF20:8, RCX)
unique_A800:8 = INT_MULT(R9, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_D800:32 = CALLOTHER(0x14F:4, YMM0)
STORE(ram, unique_AA00:8, unique_D800:32)
```

### `0x140006D0B` `VMOVNTDQ ymmword ptr [RCX + R9*0x1 + -0xc0], YMM0`

```text
unique_A700:8 = INT_ADD(0xFFFFFFFFFFFFFF40:8, RCX)
unique_A800:8 = INT_MULT(R9, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_D800:32 = CALLOTHER(0x14F:4, YMM0)
STORE(ram, unique_AA00:8, unique_D800:32)
```

### `0x140006D15` `VMOVNTDQ ymmword ptr [RCX + R9*0x1 + -0xa0], YMM0`

```text
unique_A700:8 = INT_ADD(0xFFFFFFFFFFFFFF60:8, RCX)
unique_A800:8 = INT_MULT(R9, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_D800:32 = CALLOTHER(0x14F:4, YMM0)
STORE(ram, unique_AA00:8, unique_D800:32)
```

### `0x140006D1F` `VMOVNTDQ ymmword ptr [RCX + R9*0x1 + -0x80], YMM0`

```text
unique_9E00:8 = INT_ADD(0xFFFFFFFFFFFFFF80:8, RCX)
unique_9F00:8 = INT_MULT(R9, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D800:32 = CALLOTHER(0x14F:4, YMM0)
STORE(ram, unique_A100:8, unique_D800:32)
```

### `0x140006D26` `VMOVNTDQ ymmword ptr [RCX + R9*0x1 + -0x60], YMM0`

```text
unique_9E00:8 = INT_ADD(0xFFFFFFFFFFFFFFA0:8, RCX)
unique_9F00:8 = INT_MULT(R9, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D800:32 = CALLOTHER(0x14F:4, YMM0)
STORE(ram, unique_A100:8, unique_D800:32)
```

### `0x140006D2D` `VMOVNTDQ ymmword ptr [RCX + R9*0x1 + -0x40], YMM0`

```text
unique_9E00:8 = INT_ADD(0xFFFFFFFFFFFFFFC0:8, RCX)
unique_9F00:8 = INT_MULT(R9, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D800:32 = CALLOTHER(0x14F:4, YMM0)
STORE(ram, unique_A100:8, unique_D800:32)
```

### `0x140006D34` `VMOVDQU ymmword ptr [RCX + R8*0x1 + -0x20], YMM0`

```text
unique_9E00:8 = INT_ADD(0xFFFFFFFFFFFFFFE0:8, RCX)
unique_9F00:8 = INT_MULT(R8, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D800:32 = COPY(YMM0)
STORE(ram, unique_A100:8, unique_D800:32)
```

### `0x140006D3B` `VMOVDQU ymmword ptr [RAX], YMM0`

```text
unique_D800:32 = COPY(YMM0)
STORE(ram, RAX, unique_D800:32)
```

### `0x140006D3F` `SFENCE`

```text
<instruction has no p-code operations>
```

### `0x140006D42` `VZEROUPPER`

```text
YMM0_H = COPY(0x0:8)
YMM0_H = COPY(0x0:8)
register[0x1220]:8 = COPY(0x0:8)
register[0x1228]:8 = COPY(0x0:8)
register[0x1230]:8 = COPY(0x0:8)
register[0x1238]:8 = COPY(0x0:8)
YMM1_H = COPY(0x0:8)
YMM1_H = COPY(0x0:8)
register[0x1260]:8 = COPY(0x0:8)
register[0x1268]:8 = COPY(0x0:8)
register[0x1270]:8 = COPY(0x0:8)
register[0x1278]:8 = COPY(0x0:8)
YMM2_H = COPY(0x0:8)
YMM2_H = COPY(0x0:8)
register[0x12A0]:8 = COPY(0x0:8)
register[0x12A8]:8 = COPY(0x0:8)
register[0x12B0]:8 = COPY(0x0:8)
register[0x12B8]:8 = COPY(0x0:8)
YMM3_H = COPY(0x0:8)
YMM3_H = COPY(0x0:8)
register[0x12E0]:8 = COPY(0x0:8)
register[0x12E8]:8 = COPY(0x0:8)
register[0x12F0]:8 = COPY(0x0:8)
register[0x12F8]:8 = COPY(0x0:8)
YMM4_H = COPY(0x0:8)
YMM4_H = COPY(0x0:8)
register[0x1320]:8 = COPY(0x0:8)
register[0x1328]:8 = COPY(0x0:8)
register[0x1330]:8 = COPY(0x0:8)
register[0x1338]:8 = COPY(0x0:8)
YMM5_H = COPY(0x0:8)
YMM5_H = COPY(0x0:8)
register[0x1360]:8 = COPY(0x0:8)
register[0x1368]:8 = COPY(0x0:8)
register[0x1370]:8 = COPY(0x0:8)
register[0x1378]:8 = COPY(0x0:8)
YMM6_H = COPY(0x0:8)
YMM6_H = COPY(0x0:8)
register[0x13A0]:8 = COPY(0x0:8)
register[0x13A8]:8 = COPY(0x0:8)
register[0x13B0]:8 = COPY(0x0:8)
register[0x13B8]:8 = COPY(0x0:8)
YMM7_H = COPY(0x0:8)
YMM7_H = COPY(0x0:8)
register[0x13E0]:8 = COPY(0x0:8)
register[0x13E8]:8 = COPY(0x0:8)
register[0x13F0]:8 = COPY(0x0:8)
register[0x13F8]:8 = COPY(0x0:8)
YMM8_H = COPY(0x0:8)
YMM8_H = COPY(0x0:8)
register[0x1420]:8 = COPY(0x0:8)
register[0x1428]:8 = COPY(0x0:8)
register[0x1430]:8 = COPY(0x0:8)
register[0x1438]:8 = COPY(0x0:8)
YMM9_H = COPY(0x0:8)
YMM9_H = COPY(0x0:8)
register[0x1460]:8 = COPY(0x0:8)
register[0x1468]:8 = COPY(0x0:8)
register[0x1470]:8 = COPY(0x0:8)
register[0x1478]:8 = COPY(0x0:8)
YMM10_H = COPY(0x0:8)
YMM10_H = COPY(0x0:8)
register[0x14A0]:8 = COPY(0x0:8)
register[0x14A8]:8 = COPY(0x0:8)
register[0x14B0]:8 = COPY(0x0:8)
register[0x14B8]:8 = COPY(0x0:8)
YMM11_H = COPY(0x0:8)
YMM11_H = COPY(0x0:8)
register[0x14E0]:8 = COPY(0x0:8)
register[0x14E8]:8 = COPY(0x0:8)
register[0x14F0]:8 = COPY(0x0:8)
register[0x14F8]:8 = COPY(0x0:8)
YMM12_H = COPY(0x0:8)
YMM12_H = COPY(0x0:8)
register[0x1520]:8 = COPY(0x0:8)
register[0x1528]:8 = COPY(0x0:8)
register[0x1530]:8 = COPY(0x0:8)
register[0x1538]:8 = COPY(0x0:8)
YMM13_H = COPY(0x0:8)
YMM13_H = COPY(0x0:8)
register[0x1560]:8 = COPY(0x0:8)
register[0x1568]:8 = COPY(0x0:8)
register[0x1570]:8 = COPY(0x0:8)
register[0x1578]:8 = COPY(0x0:8)
YMM14_H = COPY(0x0:8)
YMM14_H = COPY(0x0:8)
register[0x15A0]:8 = COPY(0x0:8)
register[0x15A8]:8 = COPY(0x0:8)
register[0x15B0]:8 = COPY(0x0:8)
register[0x15B8]:8 = COPY(0x0:8)
YMM15_H = COPY(0x0:8)
YMM15_H = COPY(0x0:8)
register[0x15E0]:8 = COPY(0x0:8)
register[0x15E8]:8 = COPY(0x0:8)
register[0x15F0]:8 = COPY(0x0:8)
register[0x15F8]:8 = COPY(0x0:8)
```

### `0x140006D45` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x140006D50` `CMP R8,qword ptr [0x1400197f8]`

```text
unique_7A900:8 = COPY(ram[0x1400197F8]:8)
CF = INT_LESS(R8, unique_7A900:8)
OF = INT_SBORROW(R8, unique_7A900:8)
unique_7AB00:8 = INT_SUB(R8, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006D57` `JBE 0x140006d66`

```text
unique_25100:1 = BOOL_OR(CF, ZF)
CBRANCH(ram[0x140006D66]:8, unique_25100:1)
```

### `0x140006D59` `TEST byte ptr [0x14001a5a4],0x2`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D2700:1 = INT_AND(ram[0x14001A5A4]:1, 0x2:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006D60` `JNZ 0x140006a80`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140006A80]:8, unique_24F00:1)
```

### `0x140006D66` `MOV R9,RCX`

```text
R9 = COPY(RCX)
```

### `0x140006D69` `AND R9,0xf`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R9 = INT_AND(R9, 0xF:8)
SF = INT_SLESS(R9, 0x0:8)
ZF = INT_EQUAL(R9, 0x0:8)
unique_58300:8 = INT_AND(R9, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006D6D` `SUB R9,0x10`

```text
CF = INT_LESS(R9, 0x10:8)
OF = INT_SBORROW(R9, 0x10:8)
R9 = INT_SUB(R9, 0x10:8)
SF = INT_SLESS(R9, 0x0:8)
ZF = INT_EQUAL(R9, 0x0:8)
unique_58300:8 = INT_AND(R9, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006D71` `SUB RCX,R9`

```text
CF = INT_LESS(RCX, R9)
OF = INT_SBORROW(RCX, R9)
RCX = INT_SUB(RCX, R9)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006D74` `SUB RDX,R9`

```text
CF = INT_LESS(RDX, R9)
OF = INT_SBORROW(RDX, R9)
RDX = INT_SUB(RDX, R9)
SF = INT_SLESS(RDX, 0x0:8)
ZF = INT_EQUAL(RDX, 0x0:8)
unique_58300:8 = INT_AND(RDX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006D77` `ADD R8,R9`

```text
CF = INT_CARRY(R8, R9)
OF = INT_SCARRY(R8, R9)
R8 = INT_ADD(R8, R9)
SF = INT_SLESS(R8, 0x0:8)
ZF = INT_EQUAL(R8, 0x0:8)
unique_58300:8 = INT_AND(R8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006D7A` `CMP R8,0x80`

```text
unique_78500:8 = COPY(R8)
CF = INT_LESS(unique_78500:8, 0x80:8)
OF = INT_SBORROW(unique_78500:8, 0x80:8)
unique_78700:8 = INT_SUB(unique_78500:8, 0x80:8)
SF = INT_SLESS(unique_78700:8, 0x0:8)
ZF = INT_EQUAL(unique_78700:8, 0x0:8)
unique_58300:8 = INT_AND(unique_78700:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006D81` `JBE 0x140006dce`

```text
unique_25100:1 = BOOL_OR(CF, ZF)
CBRANCH(ram[0x140006DCE]:8, unique_25100:1)
```

### `0x140006D83` `NOP word ptr [RAX + RAX*0x1]`

```text
unique_AB00:8 = INT_MULT(RAX, 0x1:8)
unique_AD00:8 = INT_ADD(RAX, unique_AB00:8)
```

### `0x140006D90` `MOVDQA xmmword ptr [RCX], XMM0`

```text
unique_D700:16 = COPY(XMM0)
STORE(ram, RCX, unique_D700:16)
```

### `0x140006D94` `MOVDQA xmmword ptr [RCX + 0x10], XMM0`

```text
unique_8F00:8 = INT_ADD(RCX, 0x10:8)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x140006D99` `MOVDQA xmmword ptr [RCX + 0x20], XMM0`

```text
unique_8F00:8 = INT_ADD(RCX, 0x20:8)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x140006D9E` `MOVDQA xmmword ptr [RCX + 0x30], XMM0`

```text
unique_8F00:8 = INT_ADD(RCX, 0x30:8)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x140006DA3` `MOVDQA xmmword ptr [RCX + 0x40], XMM0`

```text
unique_8F00:8 = INT_ADD(RCX, 0x40:8)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x140006DA8` `MOVDQA xmmword ptr [RCX + 0x50], XMM0`

```text
unique_8F00:8 = INT_ADD(RCX, 0x50:8)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x140006DAD` `MOVDQA xmmword ptr [RCX + 0x60], XMM0`

```text
unique_8F00:8 = INT_ADD(RCX, 0x60:8)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x140006DB2` `MOVDQA xmmword ptr [RCX + 0x70], XMM0`

```text
unique_8F00:8 = INT_ADD(RCX, 0x70:8)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x140006DB7` `ADD RCX,0x80`

```text
CF = INT_CARRY(RCX, 0x80:8)
OF = INT_SCARRY(RCX, 0x80:8)
RCX = INT_ADD(RCX, 0x80:8)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006DBE` `SUB R8,0x80`

```text
CF = INT_LESS(R8, 0x80:8)
OF = INT_SBORROW(R8, 0x80:8)
R8 = INT_SUB(R8, 0x80:8)
SF = INT_SLESS(R8, 0x0:8)
ZF = INT_EQUAL(R8, 0x0:8)
unique_58300:8 = INT_AND(R8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006DC5` `CMP R8,0x80`

```text
unique_78500:8 = COPY(R8)
CF = INT_LESS(unique_78500:8, 0x80:8)
OF = INT_SBORROW(unique_78500:8, 0x80:8)
unique_78700:8 = INT_SUB(unique_78500:8, 0x80:8)
SF = INT_SLESS(unique_78700:8, 0x0:8)
ZF = INT_EQUAL(unique_78700:8, 0x0:8)
unique_58300:8 = INT_AND(unique_78700:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006DCC` `JNC 0x140006d90`

```text
unique_24D00:1 = BOOL_NEGATE(CF)
CBRANCH(ram[0x140006D90]:8, unique_24D00:1)
```

### `0x140006DCE` `LEA R9,[R8 + 0xf]`

```text
unique_8F00:8 = INT_ADD(R8, 0xF:8)
R9 = COPY(unique_8F00:8)
```

### `0x140006DD2` `AND R9,-0x10`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R9 = INT_AND(R9, 0xFFFFFFFFFFFFFFF0:8)
SF = INT_SLESS(R9, 0x0:8)
ZF = INT_EQUAL(R9, 0x0:8)
unique_58300:8 = INT_AND(R9, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006DD6` `MOV R11,R9`

```text
R11 = COPY(R9)
```

### `0x140006DD9` `SHR R11,0x4`

```text
unique_CF800:4 = INT_AND(0x4:4, 0x3F:4)
unique_CF900:8 = COPY(R11)
R11 = INT_RIGHT(R11, unique_CF800:4)
unique_5BE00:1 = INT_EQUAL(unique_CF800:4, 0x0:4)
unique_5BF00:4 = INT_SUB(unique_CF800:4, 0x1:4)
unique_5C000:8 = INT_RIGHT(unique_CF900:8, unique_5BF00:4)
unique_5C100:8 = INT_AND(unique_5C000:8, 0x1:8)
unique_5C200:1 = INT_NOTEQUAL(unique_5C100:8, 0x0:8)
unique_0:1 = COPY(unique_5BE00:1)
unique_100:1 = INT_MULT(unique_0:1, CF)
unique_200:1 = BOOL_NEGATE(unique_5BE00:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5C200:1)
CF = INT_OR(unique_100:1, unique_400:1)
unique_5C300:1 = INT_EQUAL(unique_CF800:4, 0x1:4)
unique_5C400:1 = INT_SLESS(unique_CF900:8, 0x0:8)
unique_0:1 = COPY(unique_5C300:1)
unique_100:1 = INT_MULT(unique_0:1, 0x0:1)
unique_200:1 = BOOL_NEGATE(unique_5C300:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5C400:1)
OF = INT_OR(unique_100:1, unique_400:1)
unique_58800:1 = INT_NOTEQUAL(unique_CF800:4, 0x0:4)
unique_58A00:1 = INT_SLESS(R11, 0x0:8)
unique_58B00:1 = BOOL_NEGATE(unique_58800:1)
unique_58C00:1 = INT_AND(unique_58B00:1, SF)
unique_58D00:1 = INT_AND(unique_58800:1, unique_58A00:1)
SF = INT_OR(unique_58C00:1, unique_58D00:1)
unique_59000:1 = INT_EQUAL(R11, 0x0:8)
unique_59100:1 = BOOL_NEGATE(unique_58800:1)
unique_59200:1 = INT_AND(unique_59100:1, ZF)
unique_59300:1 = INT_AND(unique_58800:1, unique_59000:1)
ZF = INT_OR(unique_59200:1, unique_59300:1)
unique_59500:8 = INT_AND(R11, 0xFF:8)
unique_59600:1 = POPCOUNT(unique_59500:8)
unique_59700:1 = INT_AND(unique_59600:1, 0x1:1)
unique_59900:1 = INT_EQUAL(unique_59700:1, 0x0:1)
unique_59A00:1 = BOOL_NEGATE(unique_58800:1)
unique_59B00:1 = INT_AND(unique_59A00:1, PF)
unique_59C00:1 = INT_AND(unique_58800:1, unique_59900:1)
PF = INT_OR(unique_59B00:1, unique_59C00:1)
```

### `0x140006DDD` `MOV R11D,dword ptr [R10 + R11*0x4 + 0x1d088]`

```text
unique_A700:8 = INT_ADD(0x1D088:8, R10)
unique_A800:8 = INT_MULT(R11, 0x4:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23D00:4 = LOAD(ram, unique_AA00:8)
R11D = COPY(unique_23D00:4)
R11 = INT_ZEXT(R11D)
```

### `0x140006DE5` `ADD R11,R10`

```text
CF = INT_CARRY(R11, R10)
OF = INT_SCARRY(R11, R10)
R11 = INT_ADD(R11, R10)
SF = INT_SLESS(R11, 0x0:8)
ZF = INT_EQUAL(R11, 0x0:8)
unique_58300:8 = INT_AND(R11, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006DE8` `JMP R11`

```text
BRANCHIND(R11)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_140006AA0/FUN_140006AA0.h"
#include "types/builtins.h"
#include "functions/FUN_140006A80/FUN_140006A80.h"
#include "globals/data/_global/default.h"


/* WARNING (jumptable): Removing unreachable block (ram,0x000140006b20) */
/* WARNING (jumptable): Removing unreachable block (ram,0x000140006b10) */
/* WARNING (jumptable): Removing unreachable block (ram,0x000140006deb) */

void_t __cdecl memset(void)

{
  undefined1 (*in_RCX) [32];
  undefined1 (*paxVar1) [32];
  undefined1 (*paxVar2) [32];
  undefined1 (*paxVar3) [16];
  uint1 in_RDX;
  uint8 in_R8;
  uint8 uVar4;
  uint8 uVar5;
  undefined1 xVar6;
  undefined2 xVar7;
  undefined4 xVar8;
  int8 iVar9;
  undefined1 axVar10 [16];
  undefined1 axVar11 [32];
  undefined1 axVar12 [32];

  iVar9 = (uint8)in_RDX * 0x101010101010101;
  xVar6 = (undefined1)iVar9;
  xVar7 = (undefined2)iVar9;
  xVar8 = (undefined4)iVar9;
  switch(in_R8) {
  case 0:
    return;
  case 8:
    *(int8 *)(in_RCX[-1] + in_R8 + 0x18) = iVar9;
    return;
  case 9:
    *(int8 *)(in_RCX[-1] + in_R8 + 0x17) = iVar9;
    in_RCX[-1][in_R8 + 0x1f] = xVar6;
    return;
  case 10:
    *(int8 *)(in_RCX[-1] + in_R8 + 0x16) = iVar9;
    *(undefined2 *)(in_RCX[-1] + in_R8 + 0x1e) = xVar7;
    return;
  case 0xb:
    *(int8 *)(in_RCX[-1] + in_R8 + 0x15) = iVar9;
    *(undefined2 *)(in_RCX[-1] + in_R8 + 0x1d) = xVar7;
    in_RCX[-1][in_R8 + 0x1f] = xVar6;
    return;
  case 0xc:
    *(int8 *)(in_RCX[-1] + in_R8 + 0x14) = iVar9;
  case 4:
    *(undefined4 *)(in_RCX[-1] + in_R8 + 0x1c) = xVar8;
    return;
  case 0xd:
    *(int8 *)(in_RCX[-1] + in_R8 + 0x13) = iVar9;
  case 5:
    *(undefined4 *)(in_RCX[-1] + in_R8 + 0x1b) = xVar8;
    in_RCX[-1][in_R8 + 0x1f] = xVar6;
    return;
  case 0xe:
    *(int8 *)(in_RCX[-1] + in_R8 + 0x12) = iVar9;
  case 6:
    *(undefined4 *)(in_RCX[-1] + in_R8 + 0x1a) = xVar8;
  case 2:
    *(undefined2 *)(in_RCX[-1] + in_R8 + 0x1e) = xVar7;
    return;
  case 0xf:
    *(int8 *)(in_RCX[-1] + in_R8 + 0x11) = iVar9;
  case 7:
    *(undefined4 *)(in_RCX[-1] + in_R8 + 0x19) = xVar8;
  case 3:
    *(undefined2 *)(in_RCX[-1] + in_R8 + 0x1d) = xVar7;
  case 1:
    in_RCX[-1][in_R8 + 0x1f] = xVar6;
    return;
  }
  re::subpiece<8U, 8U>(axVar10) = iVar9;
  re::subpiece<0U, 8U>(axVar10) = iVar9;
  if (in_R8 < 0x21) {
    *(undefined1 (*) [16])*in_RCX = axVar10;
    *(undefined1 (*) [16])(in_RCX[-1] + in_R8 + 0x10) = axVar10;
    return;
  }
  if ((uint4)__isa_available < 3) {
    if ((in_R8 <= (uint8)__memset_fast_string_threshold) || (((uint1)__favor & 2) == 0)) {
      iVar9 = (reinterpret_cast<uint8>(in_RCX) & 0xf) - 0x10;
      paxVar3 = (undefined1 (*) [16])((int8)in_RCX - iVar9);
      uVar4 = in_R8 + iVar9;
      if (0x80 < uVar4) {
        do {
          *paxVar3 = axVar10;
          paxVar3[1] = axVar10;
          paxVar3[2] = axVar10;
          paxVar3[3] = axVar10;
          paxVar3[4] = axVar10;
          paxVar3[5] = axVar10;
          paxVar3[6] = axVar10;
          paxVar3[7] = axVar10;
          paxVar3 = paxVar3 + 8;
          uVar4 = uVar4 - 0x80;
        } while (0x7f < uVar4);
      }
      uVar5 = uVar4 + 0xf & 0xfffffffffffffff0;
      switch(uVar4) {
      case 0x71:
      case 0x72:
      case 0x73:
      case 0x74:
      case 0x75:
      case 0x76:
      case 0x77:
      case 0x78:
      case 0x79:
      case 0x7a:
      case 0x7b:
      case 0x7c:
      case 0x7d:
      case 0x7e:
      case 0x7f:
      case 0x80:
        *(undefined1 (*) [16])(paxVar3[-8] + uVar5) = axVar10;
      case 0x61:
      case 0x62:
      case 99:
      case 100:
      case 0x65:
      case 0x66:
      case 0x67:
      case 0x68:
      case 0x69:
      case 0x6a:
      case 0x6b:
      case 0x6c:
      case 0x6d:
      case 0x6e:
      case 0x6f:
      case 0x70:
        *(undefined1 (*) [16])(paxVar3[-7] + uVar5) = axVar10;
      case 0x51:
      case 0x52:
      case 0x53:
      case 0x54:
      case 0x55:
      case 0x56:
      case 0x57:
      case 0x58:
      case 0x59:
      case 0x5a:
      case 0x5b:
      case 0x5c:
      case 0x5d:
      case 0x5e:
      case 0x5f:
      case 0x60:
        *(undefined1 (*) [16])(paxVar3[-6] + uVar5) = axVar10;
      case 0x41:
      case 0x42:
      case 0x43:
      case 0x44:
      case 0x45:
      case 0x46:
      case 0x47:
      case 0x48:
      case 0x49:
      case 0x4a:
      case 0x4b:
      case 0x4c:
      case 0x4d:
      case 0x4e:
      case 0x4f:
      case 0x50:
        *(undefined1 (*) [16])(paxVar3[-5] + uVar5) = axVar10;
      case 0x31:
      case 0x32:
      case 0x33:
      case 0x34:
      case 0x35:
      case 0x36:
      case 0x37:
      case 0x38:
      case 0x39:
      case 0x3a:
      case 0x3b:
      case 0x3c:
      case 0x3d:
      case 0x3e:
      case 0x3f:
      case 0x40:
        *(undefined1 (*) [16])(paxVar3[-4] + uVar5) = axVar10;
      case 0x21:
      case 0x22:
      case 0x23:
      case 0x24:
      case 0x25:
      case 0x26:
      case 0x27:
      case 0x28:
      case 0x29:
      case 0x2a:
      case 0x2b:
      case 0x2c:
      case 0x2d:
      case 0x2e:
      case 0x2f:
      case 0x30:
        *(undefined1 (*) [16])(paxVar3[-3] + uVar5) = axVar10;
      case 0x11:
      case 0x12:
      case 0x13:
      case 0x14:
      case 0x15:
      case 0x16:
      case 0x17:
      case 0x18:
      case 0x19:
      case 0x1a:
      case 0x1b:
      case 0x1c:
      case 0x1d:
      case 0x1e:
      case 0x1f:
      case 0x20:
        *(undefined1 (*) [16])(paxVar3[-2] + uVar5) = axVar10;
      default:
        *(undefined1 (*) [16])(paxVar3[-1] + uVar4) = axVar10;
      case 0:
        *(undefined1 (*) [16])*in_RCX = axVar10;
        return;
      }
    }
  }
  else if (((in_R8 <= (uint8)__memset_fast_string_threshold) ||
           ((uint8)__memset_nt_threshold < in_R8)) || (((uint1)__favor & 2) == 0)) {
    re::subpiece<16U, 16U>(axVar11) = axVar10;
    re::subpiece<0U, 16U>(axVar11) = axVar10;
    iVar9 = (reinterpret_cast<uint8>(in_RCX) & 0x1f) - 0x20;
    paxVar1 = (undefined1 (*) [32])((int8)in_RCX - iVar9);
    uVar4 = in_R8 + iVar9;
    if (0x100 < uVar4) {
      if ((uint8)__memset_nt_threshold < uVar4) {
        do {
          uVar5 = uVar4;
          paxVar2 = paxVar1;
          axVar12 = vmovntdq_avx(axVar11);
          *paxVar2 = axVar12;
          axVar12 = vmovntdq_avx(axVar11);
          paxVar2[1] = axVar12;
          axVar12 = vmovntdq_avx(axVar11);
          paxVar2[2] = axVar12;
          axVar12 = vmovntdq_avx(axVar11);
          paxVar2[3] = axVar12;
          axVar12 = vmovntdq_avx(axVar11);
          paxVar2[4] = axVar12;
          axVar12 = vmovntdq_avx(axVar11);
          paxVar2[5] = axVar12;
          axVar12 = vmovntdq_avx(axVar11);
          paxVar2[6] = axVar12;
          axVar12 = vmovntdq_avx(axVar11);
          paxVar2[7] = axVar12;
          paxVar1 = paxVar2 + 8;
          uVar4 = uVar5 - 0x100;
        } while (0xff < uVar5 - 0x100);
        uVar4 = uVar5 - 0xe1 & 0xffffffffffffffe0;
        switch(uVar5) {
        case 0x1e1:
        case 0x1e2:
        case 0x1e3:
        case 0x1e4:
        case 0x1e5:
        case 0x1e6:
        case 0x1e7:
        case 0x1e8:
        case 0x1e9:
        case 0x1ea:
        case 0x1eb:
        case 0x1ec:
        case 0x1ed:
        case 0x1ee:
        case 0x1ef:
        case 0x1f0:
        case 0x1f1:
        case 0x1f2:
        case 499:
        case 500:
        case 0x1f5:
        case 0x1f6:
        case 0x1f7:
        case 0x1f8:
        case 0x1f9:
        case 0x1fa:
        case 0x1fb:
        case 0x1fc:
        case 0x1fd:
        case 0x1fe:
        case 0x1ff:
          axVar12 = vmovntdq_avx(axVar11);
          *(undefined1 (*) [32])(*paxVar2 + uVar4) = axVar12;
        case 0x1c1:
        case 0x1c2:
        case 0x1c3:
        case 0x1c4:
        case 0x1c5:
        case 0x1c6:
        case 0x1c7:
        case 0x1c8:
        case 0x1c9:
        case 0x1ca:
        case 0x1cb:
        case 0x1cc:
        case 0x1cd:
        case 0x1ce:
        case 0x1cf:
        case 0x1d0:
        case 0x1d1:
        case 0x1d2:
        case 0x1d3:
        case 0x1d4:
        case 0x1d5:
        case 0x1d6:
        case 0x1d7:
        case 0x1d8:
        case 0x1d9:
        case 0x1da:
        case 0x1db:
        case 0x1dc:
        case 0x1dd:
        case 0x1de:
        case 0x1df:
        case 0x1e0:
          axVar12 = vmovntdq_avx(axVar11);
          *(undefined1 (*) [32])(paxVar2[1] + uVar4) = axVar12;
        case 0x1a1:
        case 0x1a2:
        case 0x1a3:
        case 0x1a4:
        case 0x1a5:
        case 0x1a6:
        case 0x1a7:
        case 0x1a8:
        case 0x1a9:
        case 0x1aa:
        case 0x1ab:
        case 0x1ac:
        case 0x1ad:
        case 0x1ae:
        case 0x1af:
        case 0x1b0:
        case 0x1b1:
        case 0x1b2:
        case 0x1b3:
        case 0x1b4:
        case 0x1b5:
        case 0x1b6:
        case 0x1b7:
        case 0x1b8:
        case 0x1b9:
        case 0x1ba:
        case 0x1bb:
        case 0x1bc:
        case 0x1bd:
        case 0x1be:
        case 0x1bf:
        case 0x1c0:
          axVar12 = vmovntdq_avx(axVar11);
          *(undefined1 (*) [32])(paxVar2[2] + uVar4) = axVar12;
        case 0x181:
        case 0x182:
        case 0x183:
        case 0x184:
        case 0x185:
        case 0x186:
        case 0x187:
        case 0x188:
        case 0x189:
        case 0x18a:
        case 0x18b:
        case 0x18c:
        case 0x18d:
        case 0x18e:
        case 399:
        case 400:
        case 0x191:
        case 0x192:
        case 0x193:
        case 0x194:
        case 0x195:
        case 0x196:
        case 0x197:
        case 0x198:
        case 0x199:
        case 0x19a:
        case 0x19b:
        case 0x19c:
        case 0x19d:
        case 0x19e:
        case 0x19f:
        case 0x1a0:
          axVar12 = vmovntdq_avx(axVar11);
          *(undefined1 (*) [32])(paxVar2[3] + uVar4) = axVar12;
        case 0x161:
        case 0x162:
        case 0x163:
        case 0x164:
        case 0x165:
        case 0x166:
        case 0x167:
        case 0x168:
        case 0x169:
        case 0x16a:
        case 0x16b:
        case 0x16c:
        case 0x16d:
        case 0x16e:
        case 0x16f:
        case 0x170:
        case 0x171:
        case 0x172:
        case 0x173:
        case 0x174:
        case 0x175:
        case 0x176:
        case 0x177:
        case 0x178:
        case 0x179:
        case 0x17a:
        case 0x17b:
        case 0x17c:
        case 0x17d:
        case 0x17e:
        case 0x17f:
        case 0x180:
          axVar12 = vmovntdq_avx(axVar11);
          *(undefined1 (*) [32])(paxVar2[4] + uVar4) = axVar12;
        case 0x141:
        case 0x142:
        case 0x143:
        case 0x144:
        case 0x145:
        case 0x146:
        case 0x147:
        case 0x148:
        case 0x149:
        case 0x14a:
        case 0x14b:
        case 0x14c:
        case 0x14d:
        case 0x14e:
        case 0x14f:
        case 0x150:
        case 0x151:
        case 0x152:
        case 0x153:
        case 0x154:
        case 0x155:
        case 0x156:
        case 0x157:
        case 0x158:
        case 0x159:
        case 0x15a:
        case 0x15b:
        case 0x15c:
        case 0x15d:
        case 0x15e:
        case 0x15f:
        case 0x160:
          axVar12 = vmovntdq_avx(axVar11);
          *(undefined1 (*) [32])(paxVar2[5] + uVar4) = axVar12;
        case 0x121:
        case 0x122:
        case 0x123:
        case 0x124:
        case 0x125:
        case 0x126:
        case 0x127:
        case 0x128:
        case 0x129:
        case 0x12a:
        case 299:
        case 300:
        case 0x12d:
        case 0x12e:
        case 0x12f:
        case 0x130:
        case 0x131:
        case 0x132:
        case 0x133:
        case 0x134:
        case 0x135:
        case 0x136:
        case 0x137:
        case 0x138:
        case 0x139:
        case 0x13a:
        case 0x13b:
        case 0x13c:
        case 0x13d:
        case 0x13e:
        case 0x13f:
        case 0x140:
          axVar12 = vmovntdq_avx(axVar11);
          *(undefined1 (*) [32])(paxVar2[6] + uVar4) = axVar12;
        default:
          *(undefined1 (*) [32])(paxVar2[-1] + uVar5) = axVar11;
        case 0x100:
          *in_RCX = axVar11;
          return;
        }
      }
      do {
        *paxVar1 = axVar11;
        paxVar1[1] = axVar11;
        paxVar1[2] = axVar11;
        paxVar1[3] = axVar11;
        paxVar1[4] = axVar11;
        paxVar1[5] = axVar11;
        paxVar1[6] = axVar11;
        paxVar1[7] = axVar11;
        paxVar1 = paxVar1 + 8;
        uVar4 = uVar4 - 0x100;
      } while (0xff < uVar4);
    }
    uVar5 = uVar4 + 0x1f & 0xffffffffffffffe0;
    switch(uVar4) {
    case 0xe1:
    case 0xe2:
    case 0xe3:
    case 0xe4:
    case 0xe5:
    case 0xe6:
    case 0xe7:
    case 0xe8:
    case 0xe9:
    case 0xea:
    case 0xeb:
    case 0xec:
    case 0xed:
    case 0xee:
    case 0xef:
    case 0xf0:
    case 0xf1:
    case 0xf2:
    case 0xf3:
    case 0xf4:
    case 0xf5:
    case 0xf6:
    case 0xf7:
    case 0xf8:
    case 0xf9:
    case 0xfa:
    case 0xfb:
    case 0xfc:
    case 0xfd:
    case 0xfe:
    case 0xff:
    case 0x100:
      *(undefined1 (*) [32])(paxVar1[-8] + uVar5) = axVar11;
    case 0xc1:
    case 0xc2:
    case 0xc3:
    case 0xc4:
    case 0xc5:
    case 0xc6:
    case 199:
    case 200:
    case 0xc9:
    case 0xca:
    case 0xcb:
    case 0xcc:
    case 0xcd:
    case 0xce:
    case 0xcf:
    case 0xd0:
    case 0xd1:
    case 0xd2:
    case 0xd3:
    case 0xd4:
    case 0xd5:
    case 0xd6:
    case 0xd7:
    case 0xd8:
    case 0xd9:
    case 0xda:
    case 0xdb:
    case 0xdc:
    case 0xdd:
    case 0xde:
    case 0xdf:
    case 0xe0:
      *(undefined1 (*) [32])(paxVar1[-7] + uVar5) = axVar11;
    case 0xa1:
    case 0xa2:
    case 0xa3:
    case 0xa4:
    case 0xa5:
    case 0xa6:
    case 0xa7:
    case 0xa8:
    case 0xa9:
    case 0xaa:
    case 0xab:
    case 0xac:
    case 0xad:
    case 0xae:
    case 0xaf:
    case 0xb0:
    case 0xb1:
    case 0xb2:
    case 0xb3:
    case 0xb4:
    case 0xb5:
    case 0xb6:
    case 0xb7:
    case 0xb8:
    case 0xb9:
    case 0xba:
    case 0xbb:
    case 0xbc:
    case 0xbd:
    case 0xbe:
    case 0xbf:
    case 0xc0:
      *(undefined1 (*) [32])(paxVar1[-6] + uVar5) = axVar11;
    case 0x81:
    case 0x82:
    case 0x83:
    case 0x84:
    case 0x85:
    case 0x86:
    case 0x87:
    case 0x88:
    case 0x89:
    case 0x8a:
    case 0x8b:
    case 0x8c:
    case 0x8d:
    case 0x8e:
    case 0x8f:
    case 0x90:
    case 0x91:
    case 0x92:
    case 0x93:
    case 0x94:
    case 0x95:
    case 0x96:
    case 0x97:
    case 0x98:
    case 0x99:
    case 0x9a:
    case 0x9b:
    case 0x9c:
    case 0x9d:
    case 0x9e:
    case 0x9f:
    case 0xa0:
      *(undefined1 (*) [32])(paxVar1[-5] + uVar5) = axVar11;
    case 0x61:
    case 0x62:
    case 99:
    case 100:
    case 0x65:
    case 0x66:
    case 0x67:
    case 0x68:
    case 0x69:
    case 0x6a:
    case 0x6b:
    case 0x6c:
    case 0x6d:
    case 0x6e:
    case 0x6f:
    case 0x70:
    case 0x71:
    case 0x72:
    case 0x73:
    case 0x74:
    case 0x75:
    case 0x76:
    case 0x77:
    case 0x78:
    case 0x79:
    case 0x7a:
    case 0x7b:
    case 0x7c:
    case 0x7d:
    case 0x7e:
    case 0x7f:
    case 0x80:
      *(undefined1 (*) [32])(paxVar1[-4] + uVar5) = axVar11;
    case 0x41:
    case 0x42:
    case 0x43:
    case 0x44:
    case 0x45:
    case 0x46:
    case 0x47:
    case 0x48:
    case 0x49:
    case 0x4a:
    case 0x4b:
    case 0x4c:
    case 0x4d:
    case 0x4e:
    case 0x4f:
    case 0x50:
    case 0x51:
    case 0x52:
    case 0x53:
    case 0x54:
    case 0x55:
    case 0x56:
    case 0x57:
    case 0x58:
    case 0x59:
    case 0x5a:
    case 0x5b:
    case 0x5c:
    case 0x5d:
    case 0x5e:
    case 0x5f:
    case 0x60:
      *(undefined1 (*) [32])(paxVar1[-3] + uVar5) = axVar11;
    case 0x21:
    case 0x22:
    case 0x23:
    case 0x24:
    case 0x25:
    case 0x26:
    case 0x27:
    case 0x28:
    case 0x29:
    case 0x2a:
    case 0x2b:
    case 0x2c:
    case 0x2d:
    case 0x2e:
    case 0x2f:
    case 0x30:
    case 0x31:
    case 0x32:
    case 0x33:
    case 0x34:
    case 0x35:
    case 0x36:
    case 0x37:
    case 0x38:
    case 0x39:
    case 0x3a:
    case 0x3b:
    case 0x3c:
    case 0x3d:
    case 0x3e:
    case 0x3f:
    case 0x40:
      *(undefined1 (*) [32])(paxVar1[-2] + uVar5) = axVar11;
    default:
      *(undefined1 (*) [32])(paxVar1[-1] + uVar4) = axVar11;
    case 0:
      *in_RCX = axVar11;
      return;
    }
  }
  for (; in_R8 != 0; in_R8 = in_R8 - 1) {
    (*in_RCX)[0] = in_RDX;
    in_RCX = (undefined1 (*) [32])(*in_RCX + 1);
  }
  return;
}
```
