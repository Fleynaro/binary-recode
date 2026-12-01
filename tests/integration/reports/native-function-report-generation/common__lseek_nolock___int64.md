# Function `common::lseek_nolock___int64` at `0x14000D188`

## Function information

- **Entry address:** `0x14000D188`
- **Name:** `common::lseek_nolock___int64`
- **Namespace:** `common`
- **Signature:** `int8 __cdecl lseek_nolock___int64(int4 param_1, int8 param_2, int4 param_3, ::crt::cached_ptd_host_* param_4)`
- **Body ranges:** `0x14000D188-0x14000D236`
- **Body address count:** `175`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `2`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [acrt__errno_map_os_error_ptd.md](acrt__errno_map_os_error_ptd.md) — `errno_map_os_error_ptd` at `0x140002B74`
- [_get_osfhandle.md](_get_osfhandle.md) — `_get_osfhandle` at `0x14000C1B4`

### Calling functions

- [_lseeki64_nolock_internal.md](_lseeki64_nolock_internal.md) — `_lseeki64_nolock_internal` at `0x14000D238`

</details>

## Low p-code

- **Original instructions:** `47`
- **P-code instructions (operations):** `222`

<details>
<summary>Expand low p-code</summary>

### `0x14000D188` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000D18D` `MOV qword ptr [RSP + 0x10],RBP`

```text
unique_9D00:8 = INT_ADD(0x10:8, RSP)
unique_D500:8 = COPY(RBP)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000D192` `MOV qword ptr [RSP + 0x18],RSI`

```text
unique_9D00:8 = INT_ADD(0x18:8, RSP)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000D197` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000D198` `SUB RSP,0x30`

```text
CF = INT_LESS(RSP, 0x30:8)
OF = INT_SBORROW(RSP, 0x30:8)
RSP = INT_SUB(RSP, 0x30:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D19C` `MOVSXD RDI,ECX`

```text
RDI = INT_SEXT(ECX)
```

### `0x14000D19F` `MOV RBX,R9`

```text
RBX = COPY(R9)
```

### `0x14000D1A2` `MOV ECX,EDI`

```text
ECX = COPY(EDI)
RCX = INT_ZEXT(ECX)
```

### `0x14000D1A4` `MOV ESI,R8D`

```text
ESI = COPY(R8D)
RSI = INT_ZEXT(ESI)
```

### `0x14000D1A7` `MOV RBP,RDX`

```text
RBP = COPY(RDX)
```

### `0x14000D1AA` `CALL 0x14000c1b4`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000D1AF:8)
CALL(ram[0x14000C1B4]:8)
```

### `0x14000D1AF` `CMP RAX,-0x1`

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

### `0x14000D1B3` `JNZ 0x14000d1c6`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000D1C6]:8, unique_24F00:1)
```

### `0x14000D1B5` `MOV byte ptr [RBX + 0x30],0x1`

```text
unique_8F00:8 = INT_ADD(RBX, 0x30:8)
unique_D200:1 = COPY(0x1:1)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x14000D1B9` `MOV dword ptr [RBX + 0x2c],0x9`

```text
unique_8F00:8 = INT_ADD(RBX, 0x2C:8)
unique_D400:4 = COPY(0x9:4)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000D1C0` `OR RAX,-0x1`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
RAX = INT_OR(RAX, 0xFFFFFFFFFFFFFFFF:8)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D1C4` `JMP 0x14000d222`

```text
BRANCH(ram[0x14000D222]:8)
```

### `0x14000D1C6` `AND qword ptr [RSP + 0x20],0x0`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D500:8 = LOAD(ram, unique_9D00:8)
unique_D500:8 = INT_AND(unique_D500:8, 0x0:8)
STORE(ram, unique_9D00:8, unique_D500:8)
unique_D500:8 = LOAD(ram, unique_9D00:8)
SF = INT_SLESS(unique_D500:8, 0x0:8)
unique_D500:8 = LOAD(ram, unique_9D00:8)
ZF = INT_EQUAL(unique_D500:8, 0x0:8)
unique_D500:8 = LOAD(ram, unique_9D00:8)
unique_58300:8 = INT_AND(unique_D500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D1CC` `LEA R8,[RSP + 0x20]`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
R8 = COPY(unique_9D00:8)
```

### `0x14000D1D1` `MOV R9D,ESI`

```text
R9D = COPY(ESI)
R9 = INT_ZEXT(R9D)
```

### `0x14000D1D4` `MOV RDX,RBP`

```text
RDX = COPY(RBP)
```

### `0x14000D1D7` `MOV RCX,RAX`

```text
RCX = COPY(RAX)
```

### `0x14000D1DA` `CALL qword ptr [0x14000e190]`

```text
unique_75000:8 = COPY(ram[0x14000E190]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000D1E0:8)
CALLIND(unique_75000:8)
```

### `0x14000D1E0` `TEST EAX,EAX`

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

### `0x14000D1E2` `JNZ 0x14000d1f6`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000D1F6]:8, unique_24F00:1)
```

### `0x14000D1E4` `CALL qword ptr [0x14000e068]`

```text
unique_75000:8 = COPY(ram[0x14000E068]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000D1EA:8)
CALLIND(unique_75000:8)
```

### `0x14000D1EA` `MOV ECX,EAX`

```text
ECX = COPY(EAX)
RCX = INT_ZEXT(ECX)
```

### `0x14000D1EC` `MOV RDX,RBX`

```text
RDX = COPY(RBX)
```

### `0x14000D1EF` `CALL 0x140002b74`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000D1F4:8)
CALL(ram[0x140002B74]:8)
```

### `0x14000D1F4` `JMP 0x14000d1c0`

```text
BRANCH(ram[0x14000D1C0]:8)
```

### `0x14000D1F6` `MOV RAX,qword ptr [RSP + 0x20]`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000D1FB` `CMP RAX,-0x1`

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

### `0x14000D1FF` `JZ 0x14000d1c0`

```text
CBRANCH(ram[0x14000D1C0]:8, ZF)
```

### `0x14000D201` `MOV RDX,RDI`

```text
RDX = COPY(RDI)
```

### `0x14000D204` `LEA R8,[0x14001a5d0]`

```text
R8 = COPY(0x14001A5D0:8)
```

### `0x14000D20B` `AND EDX,0x3f`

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

### `0x14000D20E` `MOV RCX,RDI`

```text
RCX = COPY(RDI)
```

### `0x14000D211` `SAR RCX,0x6`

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

### `0x14000D215` `LEA RDX,[RDX + RDX*0x8]`

```text
unique_9300:8 = INT_MULT(RDX, 0x8:8)
unique_9500:8 = INT_ADD(RDX, unique_9300:8)
RDX = COPY(unique_9500:8)
```

### `0x14000D219` `MOV RCX,qword ptr [R8 + RCX*0x8]`

```text
unique_9300:8 = INT_MULT(RCX, 0x8:8)
unique_9500:8 = INT_ADD(R8, unique_9300:8)
unique_23E00:8 = LOAD(ram, unique_9500:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000D21D` `AND byte ptr [RCX + RDX*0x8 + 0x38],0xfd`

```text
unique_9E00:8 = INT_ADD(0x38:8, RCX)
unique_9F00:8 = INT_MULT(RDX, 0x8:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D200:1 = LOAD(ram, unique_A100:8)
unique_D200:1 = INT_AND(unique_D200:1, 0xFD:1)
STORE(ram, unique_A100:8, unique_D200:1)
unique_D200:1 = LOAD(ram, unique_A100:8)
SF = INT_SLESS(unique_D200:1, 0x0:1)
unique_D200:1 = LOAD(ram, unique_A100:8)
ZF = INT_EQUAL(unique_D200:1, 0x0:1)
unique_D200:1 = LOAD(ram, unique_A100:8)
unique_58300:1 = INT_AND(unique_D200:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D222` `MOV RBX,qword ptr [RSP + 0x40]`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x14000D227` `MOV RBP,qword ptr [RSP + 0x48]`

```text
unique_9D00:8 = INT_ADD(0x48:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBP = COPY(unique_23E00:8)
```

### `0x14000D22C` `MOV RSI,qword ptr [RSP + 0x50]`

```text
unique_9D00:8 = INT_ADD(0x50:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RSI = COPY(unique_23E00:8)
```

### `0x14000D231` `ADD RSP,0x30`

```text
CF = INT_CARRY(RSP, 0x30:8)
OF = INT_SCARRY(RSP, 0x30:8)
RSP = INT_ADD(RSP, 0x30:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D235` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x14000D236` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1`<br>Parameter `param_3` | [`int4`](types/int4.md) |
| Parameter `param_2`<br>Return type | [`int8`](types/int8.md) |
| Parameter `param_4` | `PdbFunctionType_4266` |

## Decompiled C

```c
#include "functions/FUN_14000D188/FUN_14000D188.h"
#include "types/builtins.h"
#include "types/pdb/crt/crt.h"
#include "functions/FUN_140002B74/FUN_140002B74.h"
#include "functions/FUN_14000C1B4/FUN_14000C1B4.h"
#include "globals/data/_global/default.h"

namespace common {

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int8 __cdecl lseek_nolock___int64(int4 param_1, int8 param_2, int4 param_3, ::crt::cached_ptd_host_* param_4)

{
  int4 iVar1;
  uint4 uVar2;
  int8 iVar3;
  int8 local_18 [2];

  iVar3 = _get_osfhandle(param_1);
  if (iVar3 == -1) {
    (param_4->_current_errno)._valid = true;
    (param_4->_current_errno)._value = 9;
  }
  else {
    local_18[0] = 0;
    iVar1 = __imp_SetFilePointerEx(iVar3,param_2,local_18,param_3);
    if (iVar1 == 0) {
      uVar2 = __imp_GetLastError();
      acrt::errno_map_os_error_ptd(uVar2,param_4);
    }
    else if (local_18[0] != -1) {
      __pioinfo[(int8)param_1 >> 6][param_1 & 0x3f].osfile =
           __pioinfo[(int8)param_1 >> 6][param_1 & 0x3f].osfile & 0xfd;
      return local_18[0];
    }
  }
  return -1;
}
} // namespace common
```
