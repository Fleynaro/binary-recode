# Function `_close_nolock_internal` at `0x14000D440`

## Function information

- **Entry address:** `0x14000D440`
- **Name:** `_close_nolock_internal`
- **Namespace:** `Global`
- **Signature:** `int4 __cdecl _close_nolock_internal(int4 param_1, ::crt::cached_ptd_host_* param_2)`
- **Body ranges:** `0x14000D440-0x14000D50C`
- **Body address count:** `205`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `3`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [acrt__errno_map_os_error_ptd.md](acrt__errno_map_os_error_ptd.md) — `errno_map_os_error_ptd` at `0x140002B74`
- [_free_osfhnd.md](_free_osfhnd.md) — `_free_osfhnd` at `0x14000C0F8`
- [_get_osfhandle.md](_get_osfhandle.md) — `_get_osfhandle` at `0x14000C1B4`

### Calling functions

- [crt__seh_guarded_call_int__operator_lambda_ad8af0d99a0adf03d037d7dffe354bb5_lambda_c9ba49e555ba839a7b07aa3fbecb7617___la__A80E391984D19A9D.md](crt__seh_guarded_call_int__operator_lambda_ad8af0d99a0adf03d037d7dffe354bb5_lambda_c9ba49e555ba839a7b07aa3fbecb7617___la__A80E391984D19A9D.md) — `crt::seh_guarded_call_int::operator_lambda_ad8af0d99a0adf03d037d7dffe354bb5_lambda_c9ba49e555ba839a7b07aa3fbecb7617___lambda_2f1ebd5d68526518146ae959c9e734c8__` at `0x14000D304`

</details>

## Low p-code

- **Original instructions:** `59`
- **P-code instructions (operations):** `274`

<details>
<summary>Expand low p-code</summary>

### `0x14000D440` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000D445` `MOV qword ptr [RSP + 0x10],RSI`

```text
unique_9D00:8 = INT_ADD(0x10:8, RSP)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000D44A` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000D44B` `SUB RSP,0x20`

```text
CF = INT_LESS(RSP, 0x20:8)
OF = INT_SBORROW(RSP, 0x20:8)
RSP = INT_SUB(RSP, 0x20:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D44F` `MOVSXD RDI,ECX`

```text
RDI = INT_SEXT(ECX)
```

### `0x14000D452` `MOV RSI,RDX`

```text
RSI = COPY(RDX)
```

### `0x14000D455` `MOV ECX,EDI`

```text
ECX = COPY(EDI)
RCX = INT_ZEXT(ECX)
```

### `0x14000D457` `CALL 0x14000c1b4`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000D45C:8)
CALL(ram[0x14000C1B4]:8)
```

### `0x14000D45C` `CMP RAX,-0x1`

```text
unique_78E00:8 = COPY(RAX)
CF = INT_LESS(unique_78E00:8, 0xFFFFFFFFFFFFFFFF:8)
OF = INT_SBORROW(unique_78E00:8, 0xFFFFFFFFFFFFFFFF:8)
unique_79000:8 = INT_SUB(unique_78E00:8, 0xFFFFFFFFFFFFFFFF:8)
SF = INT_SLESS(unique_79000:8, 0x0:8)
ZF = INT_EQUAL(unique_79000:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79000:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D460` `JNZ 0x14000d466`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000D466]:8, unique_24F00:1)
```

### `0x14000D462` `XOR EBX,EBX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EBX = INT_XOR(EBX, EBX)
RBX = INT_ZEXT(EBX)
SF = INT_SLESS(EBX, 0x0:4)
ZF = INT_EQUAL(EBX, 0x0:4)
unique_58300:4 = INT_AND(EBX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D464` `JMP 0x14000d4c0`

```text
BRANCH(ram[0x14000D4C0]:8)
```

### `0x14000D466` `MOV RAX,qword ptr [0x14001a5d0]`

```text
RAX = COPY(ram[0x14001A5D0]:8)
```

### `0x14000D46D` `MOV ECX,0x2`

```text
RCX = COPY(0x2:8)
```

### `0x14000D472` `CMP EDI,0x1`

```text
unique_78B00:4 = COPY(EDI)
CF = INT_LESS(unique_78B00:4, 0x1:4)
OF = INT_SBORROW(unique_78B00:4, 0x1:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x1:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D475` `JNZ 0x14000d480`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000D480]:8, unique_24F00:1)
```

### `0x14000D477` `TEST byte ptr [RAX + 0xc8],DIL`

```text
unique_9100:8 = INT_ADD(RAX, 0xC8:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_23B00:1 = LOAD(ram, unique_9100:8)
unique_D2F00:1 = INT_AND(unique_23B00:1, DIL)
SF = INT_SLESS(unique_D2F00:1, 0x0:1)
ZF = INT_EQUAL(unique_D2F00:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2F00:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D47E` `JNZ 0x14000d48d`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000D48D]:8, unique_24F00:1)
```

### `0x14000D480` `CMP EDI,ECX`

```text
unique_7A300:4 = COPY(ECX)
CF = INT_LESS(EDI, unique_7A300:4)
OF = INT_SBORROW(EDI, unique_7A300:4)
unique_7A500:4 = INT_SUB(EDI, unique_7A300:4)
SF = INT_SLESS(unique_7A500:4, 0x0:4)
ZF = INT_EQUAL(unique_7A500:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A500:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D482` `JNZ 0x14000d4a4`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000D4A4]:8, unique_24F00:1)
```

### `0x14000D484` `TEST byte ptr [RAX + 0x80],0x1`

```text
unique_9100:8 = INT_ADD(RAX, 0x80:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_23B00:1 = LOAD(ram, unique_9100:8)
unique_D2700:1 = INT_AND(unique_23B00:1, 0x1:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D48B` `JZ 0x14000d4a4`

```text
CBRANCH(ram[0x14000D4A4]:8, ZF)
```

### `0x14000D48D` `CALL 0x14000c1b4`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000D492:8)
CALL(ram[0x14000C1B4]:8)
```

### `0x14000D492` `MOV ECX,0x1`

```text
RCX = COPY(0x1:8)
```

### `0x14000D497` `MOV RBX,RAX`

```text
RBX = COPY(RAX)
```

### `0x14000D49A` `CALL 0x14000c1b4`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000D49F:8)
CALL(ram[0x14000C1B4]:8)
```

### `0x14000D49F` `CMP RAX,RBX`

```text
unique_7A900:8 = COPY(RBX)
CF = INT_LESS(RAX, unique_7A900:8)
OF = INT_SBORROW(RAX, unique_7A900:8)
unique_7AB00:8 = INT_SUB(RAX, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D4A2` `JZ 0x14000d462`

```text
CBRANCH(ram[0x14000D462]:8, ZF)
```

### `0x14000D4A4` `MOV ECX,EDI`

```text
ECX = COPY(EDI)
RCX = INT_ZEXT(ECX)
```

### `0x14000D4A6` `CALL 0x14000c1b4`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000D4AB:8)
CALL(ram[0x14000C1B4]:8)
```

### `0x14000D4AB` `MOV RCX,RAX`

```text
RCX = COPY(RAX)
```

### `0x14000D4AE` `CALL qword ptr [0x14000e1c0]`

```text
unique_75000:8 = COPY(ram[0x14000E1C0]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000D4B4:8)
CALLIND(unique_75000:8)
```

### `0x14000D4B4` `TEST EAX,EAX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3300:4 = INT_AND(EAX, EAX)
SF = INT_SLESS(unique_D3300:4, 0x0:4)
ZF = INT_EQUAL(unique_D3300:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D3300:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D4B6` `JNZ 0x14000d462`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000D462]:8, unique_24F00:1)
```

### `0x14000D4B8` `CALL qword ptr [0x14000e068]`

```text
unique_75000:8 = COPY(ram[0x14000E068]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000D4BE:8)
CALLIND(unique_75000:8)
```

### `0x14000D4BE` `MOV EBX,EAX`

```text
EBX = COPY(EAX)
RBX = INT_ZEXT(EBX)
```

### `0x14000D4C0` `MOV ECX,EDI`

```text
ECX = COPY(EDI)
RCX = INT_ZEXT(ECX)
```

### `0x14000D4C2` `CALL 0x14000c0f8`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000D4C7:8)
CALL(ram[0x14000C0F8]:8)
```

### `0x14000D4C7` `MOV RDX,RDI`

```text
RDX = COPY(RDI)
```

### `0x14000D4CA` `LEA R8,[0x14001a5d0]`

```text
R8 = COPY(0x14001A5D0:8)
```

### `0x14000D4D1` `AND EDX,0x3f`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EDX = INT_AND(EDX, 0x3F:4)
RDX = INT_ZEXT(EDX)
SF = INT_SLESS(EDX, 0x0:4)
ZF = INT_EQUAL(EDX, 0x0:4)
unique_58300:4 = INT_AND(EDX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D4D4` `MOV RCX,RDI`

```text
RCX = COPY(RDI)
```

### `0x14000D4D7` `SAR RCX,0x6`

```text
unique_C3A00:4 = INT_AND(0x6:4, 0x3F:4)
unique_C3B00:8 = COPY(RCX)
RCX = INT_SRIGHT(RCX, unique_C3A00:4)
unique_5B800:1 = INT_EQUAL(unique_C3A00:4, 0x0:4)
unique_5B900:4 = INT_SUB(unique_C3A00:4, 0x1:4)
unique_5BA00:8 = INT_SRIGHT(unique_C3B00:8, unique_5B900:4)
unique_5BB00:8 = INT_AND(unique_5BA00:8, 0x1:8)
unique_5BC00:1 = INT_NOTEQUAL(unique_5BB00:8, 0x0:8)
unique_0:1 = COPY(unique_5B800:1)
unique_100:1 = INT_MULT(unique_0:1, CF)
unique_200:1 = BOOL_NEGATE(unique_5B800:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5BC00:1)
CF = INT_OR(unique_100:1, unique_400:1)
unique_5BD00:1 = INT_EQUAL(unique_C3A00:4, 0x1:4)
unique_0:1 = COPY(unique_5BD00:1)
unique_100:1 = INT_MULT(unique_0:1, 0x0:1)
unique_200:1 = BOOL_NEGATE(unique_5BD00:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, OF)
OF = INT_OR(unique_100:1, unique_400:1)
unique_58800:1 = INT_NOTEQUAL(unique_C3A00:4, 0x0:4)
unique_58A00:1 = INT_SLESS(RCX, 0x0:8)
unique_58B00:1 = BOOL_NEGATE(unique_58800:1)
unique_58C00:1 = INT_AND(unique_58B00:1, SF)
unique_58D00:1 = INT_AND(unique_58800:1, unique_58A00:1)
SF = INT_OR(unique_58C00:1, unique_58D00:1)
unique_59000:1 = INT_EQUAL(RCX, 0x0:8)
unique_59100:1 = BOOL_NEGATE(unique_58800:1)
unique_59200:1 = INT_AND(unique_59100:1, ZF)
unique_59300:1 = INT_AND(unique_58800:1, unique_59000:1)
ZF = INT_OR(unique_59200:1, unique_59300:1)
unique_59500:8 = INT_AND(RCX, 0xFF:8)
unique_59600:1 = POPCOUNT(unique_59500:8)
unique_59700:1 = INT_AND(unique_59600:1, 0x1:1)
unique_59900:1 = INT_EQUAL(unique_59700:1, 0x0:1)
unique_59A00:1 = BOOL_NEGATE(unique_58800:1)
unique_59B00:1 = INT_AND(unique_59A00:1, PF)
unique_59C00:1 = INT_AND(unique_58800:1, unique_59900:1)
PF = INT_OR(unique_59B00:1, unique_59C00:1)
```

### `0x14000D4DB` `LEA RDX,[RDX + RDX*0x8]`

```text
unique_9300:8 = INT_MULT(RDX, 0x8:8)
unique_9500:8 = INT_ADD(RDX, unique_9300:8)
RDX = COPY(unique_9500:8)
```

### `0x14000D4DF` `MOV RCX,qword ptr [R8 + RCX*0x8]`

```text
unique_9300:8 = INT_MULT(RCX, 0x8:8)
unique_9500:8 = INT_ADD(R8, unique_9300:8)
unique_23E00:8 = LOAD(ram, unique_9500:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000D4E3` `MOV byte ptr [RCX + RDX*0x8 + 0x38],0x0`

```text
unique_9E00:8 = INT_ADD(0x38:8, RCX)
unique_9F00:8 = INT_MULT(RDX, 0x8:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D200:1 = COPY(0x0:1)
STORE(ram, unique_A100:8, unique_D200:1)
```

### `0x14000D4E8` `TEST EBX,EBX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3300:4 = INT_AND(EBX, EBX)
SF = INT_SLESS(unique_D3300:4, 0x0:4)
ZF = INT_EQUAL(unique_D3300:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D3300:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D4EA` `JZ 0x14000d4fb`

```text
CBRANCH(ram[0x14000D4FB]:8, ZF)
```

### `0x14000D4EC` `MOV RDX,RSI`

```text
RDX = COPY(RSI)
```

### `0x14000D4EF` `MOV ECX,EBX`

```text
ECX = COPY(EBX)
RCX = INT_ZEXT(ECX)
```

### `0x14000D4F1` `CALL 0x140002b74`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000D4F6:8)
CALL(ram[0x140002B74]:8)
```

### `0x14000D4F6` `OR EAX,0xffffffff`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EAX = INT_OR(EAX, 0xFFFFFFFF:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D4F9` `JMP 0x14000d4fd`

```text
BRANCH(ram[0x14000D4FD]:8)
```

### `0x14000D4FB` `XOR EAX,EAX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EAX = INT_XOR(EAX, EAX)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D4FD` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x14000D502` `MOV RSI,qword ptr [RSP + 0x38]`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RSI = COPY(unique_23E00:8)
```

### `0x14000D507` `ADD RSP,0x20`

```text
CF = INT_CARRY(RSP, 0x20:8)
OF = INT_SCARRY(RSP, 0x20:8)
RSP = INT_ADD(RSP, 0x20:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D50B` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x14000D50C` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1`<br>Return type | [`int4`](types/int4.md) |
| Parameter `param_2` | `PdbFunctionType_4266` |

## Decompiled C

```c
#include "functions/FUN_14000D440/FUN_14000D440.h"
#include "types/builtins.h"
#include "types/pdb/crt/crt.h"
#include "functions/FUN_140002B74/FUN_140002B74.h"
#include "functions/FUN_14000C0F8/FUN_14000C0F8.h"
#include "functions/FUN_14000C1B4/FUN_14000C1B4.h"
#include "globals/data/_global/default.h"


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int4 __cdecl _close_nolock_internal(int4 param_1, ::crt::cached_ptd_host_* param_2)

{
  uint4 uVar1;
  int4 iVar2;
  int8 iVar3;
  int8 iVar4;
  void_t* hObject;

  iVar3 = _get_osfhandle(param_1);
  if (iVar3 != -1) {
    if (((param_1 == 1) && ((__pioinfo[0][2].osfile & 1) != 0)) ||
       ((param_1 == 2 && ((__pioinfo[0][1].osfile & 1) != 0)))) {
      iVar3 = _get_osfhandle(2);
      iVar4 = _get_osfhandle(1);
      if (iVar4 == iVar3) goto code_r0x00014000d462;
    }
    hObject = (void_t*)_get_osfhandle(param_1);
    iVar2 = __imp_CloseHandle(hObject);
    if (iVar2 == 0) {
      uVar1 = __imp_GetLastError();
      goto code_r0x00014000d4c0;
    }
  }
code_r0x00014000d462:
  uVar1 = 0;
code_r0x00014000d4c0:
  _free_osfhnd(param_1);
  __pioinfo[(int8)param_1 >> 6][param_1 & 0x3f].osfile = 0;
  if (uVar1 == 0) {
    iVar2 = 0;
  }
  else {
    acrt::errno_map_os_error_ptd(uVar1,param_2);
    iVar2 = -1;
  }
  return iVar2;
}
```
