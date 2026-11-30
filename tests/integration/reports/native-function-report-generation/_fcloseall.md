# Function `_fcloseall` at `0x14000BC08`

## Function information

- **Entry address:** `0x14000BC08`
- **Name:** `_fcloseall`
- **Namespace:** `Global`
- **Signature:** `int4 __cdecl _fcloseall(void)`
- **Body ranges:** `0x14000BC08-0x14000BCB9`
- **Body address count:** `178`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `4`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [_free_base.md](_free_base.md) — `_free_base` at `0x140002C00`
- [acrt__lock.md](acrt__lock.md) — `lock` at `0x140003B74`
- [acrt__unlock.md](acrt__unlock.md) — `unlock` at `0x140003B90`
- [fclose.md](fclose.md) — `fclose` at `0x14000C354`

### Calling functions

- [acrt__uninitialize_stdio.md](acrt__uninitialize_stdio.md) — `acrt::uninitialize_stdio` at `0x14000BB78`

</details>

## Low p-code

- **Original instructions:** `46`
- **P-code instructions (operations):** `237`

<details>
<summary>Expand low p-code</summary>

### `0x14000BC08` `MOV qword ptr [RSP + 0x10],RBX`

```text
unique_9D00:8 = INT_ADD(0x10:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000BC0D` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000BC0E` `SUB RSP,0x30`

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

### `0x14000BC12` `AND dword ptr [RSP + 0x20],0x0`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D400:4 = LOAD(ram, unique_9D00:8)
unique_D400:4 = INT_AND(unique_D400:4, 0x0:4)
STORE(ram, unique_9D00:8, unique_D400:4)
unique_D400:4 = LOAD(ram, unique_9D00:8)
SF = INT_SLESS(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_9D00:8)
ZF = INT_EQUAL(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_9D00:8)
unique_58300:4 = INT_AND(unique_D400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000BC17` `MOV ECX,0x8`

```text
RCX = COPY(0x8:8)
```

### `0x14000BC1C` `CALL 0x140003b74`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000BC21:8)
CALL(ram[0x140003B74]:8)
```

### `0x14000BC21` `NOP`

```text
<instruction has no p-code operations>
```

### `0x14000BC22` `MOV EBX,0x3`

```text
RBX = COPY(0x3:8)
```

### `0x14000BC27` `MOV dword ptr [RSP + 0x24],EBX`

```text
unique_9D00:8 = INT_ADD(0x24:8, RSP)
unique_D400:4 = COPY(EBX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x14000BC2B` `CMP EBX,dword ptr [0x14001a5b8]`

```text
unique_7A600:4 = COPY(ram[0x14001A5B8]:4)
CF = INT_LESS(EBX, unique_7A600:4)
OF = INT_SBORROW(EBX, unique_7A600:4)
unique_7A800:4 = INT_SUB(EBX, unique_7A600:4)
SF = INT_SLESS(unique_7A800:4, 0x0:4)
ZF = INT_EQUAL(unique_7A800:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A800:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000BC31` `JZ 0x14000bca1`

```text
CBRANCH(ram[0x14000BCA1]:8, ZF)
```

### `0x14000BC33` `MOVSXD RDI,EBX`

```text
RDI = INT_SEXT(EBX)
```

### `0x14000BC36` `MOV RAX,qword ptr [0x14001a5c0]`

```text
RAX = COPY(ram[0x14001A5C0]:8)
```

### `0x14000BC3D` `MOV RAX,qword ptr [RAX + RDI*0x8]`

```text
unique_9300:8 = INT_MULT(RDI, 0x8:8)
unique_9500:8 = INT_ADD(RAX, unique_9300:8)
unique_23E00:8 = LOAD(ram, unique_9500:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000BC41` `TEST RAX,RAX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RAX, RAX)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000BC44` `JNZ 0x14000bc48`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000BC48]:8, unique_24F00:1)
```

### `0x14000BC46` `JMP 0x14000bc9d`

```text
BRANCH(ram[0x14000BC9D]:8)
```

### `0x14000BC48` `MOV EAX,dword ptr [RAX + 0x14]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x14:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000BC4B` `NOP`

```text
<instruction has no p-code operations>
```

### `0x14000BC4C` `SHR EAX,0xd`

```text
unique_CEC00:4 = INT_AND(0xD:4, 0x1F:4)
unique_CED00:4 = COPY(EAX)
EAX = INT_RIGHT(EAX, unique_CEC00:4)
RAX = INT_ZEXT(EAX)
unique_5BE00:1 = INT_EQUAL(unique_CEC00:4, 0x0:4)
unique_5BF00:4 = INT_SUB(unique_CEC00:4, 0x1:4)
unique_5C000:4 = INT_RIGHT(unique_CED00:4, unique_5BF00:4)
unique_5C100:4 = INT_AND(unique_5C000:4, 0x1:4)
unique_5C200:1 = INT_NOTEQUAL(unique_5C100:4, 0x0:4)
unique_0:1 = COPY(unique_5BE00:1)
unique_100:1 = INT_MULT(unique_0:1, CF)
unique_200:1 = BOOL_NEGATE(unique_5BE00:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5C200:1)
CF = INT_OR(unique_100:1, unique_400:1)
unique_5C300:1 = INT_EQUAL(unique_CEC00:4, 0x1:4)
unique_5C400:1 = INT_SLESS(unique_CED00:4, 0x0:4)
unique_0:1 = COPY(unique_5C300:1)
unique_100:1 = INT_MULT(unique_0:1, 0x0:1)
unique_200:1 = BOOL_NEGATE(unique_5C300:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5C400:1)
OF = INT_OR(unique_100:1, unique_400:1)
unique_58800:1 = INT_NOTEQUAL(unique_CEC00:4, 0x0:4)
unique_58A00:1 = INT_SLESS(EAX, 0x0:4)
unique_58B00:1 = BOOL_NEGATE(unique_58800:1)
unique_58C00:1 = INT_AND(unique_58B00:1, SF)
unique_58D00:1 = INT_AND(unique_58800:1, unique_58A00:1)
SF = INT_OR(unique_58C00:1, unique_58D00:1)
unique_59000:1 = INT_EQUAL(EAX, 0x0:4)
unique_59100:1 = BOOL_NEGATE(unique_58800:1)
unique_59200:1 = INT_AND(unique_59100:1, ZF)
unique_59300:1 = INT_AND(unique_58800:1, unique_59000:1)
ZF = INT_OR(unique_59200:1, unique_59300:1)
unique_59500:4 = INT_AND(EAX, 0xFF:4)
unique_59600:1 = POPCOUNT(unique_59500:4)
unique_59700:1 = INT_AND(unique_59600:1, 0x1:1)
unique_59900:1 = INT_EQUAL(unique_59700:1, 0x0:1)
unique_59A00:1 = BOOL_NEGATE(unique_58800:1)
unique_59B00:1 = INT_AND(unique_59A00:1, PF)
unique_59C00:1 = INT_AND(unique_58800:1, unique_59900:1)
PF = INT_OR(unique_59B00:1, unique_59C00:1)
```

### `0x14000BC4F` `TEST AL,0x1`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D1F00:1 = INT_AND(AL, 0x1:1)
SF = INT_SLESS(unique_D1F00:1, 0x0:1)
ZF = INT_EQUAL(unique_D1F00:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D1F00:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000BC51` `JZ 0x14000bc6c`

```text
CBRANCH(ram[0x14000BC6C]:8, ZF)
```

### `0x14000BC53` `MOV RCX,qword ptr [0x14001a5c0]`

```text
RCX = COPY(ram[0x14001A5C0]:8)
```

### `0x14000BC5A` `MOV RCX,qword ptr [RCX + RDI*0x8]`

```text
unique_9300:8 = INT_MULT(RDI, 0x8:8)
unique_9500:8 = INT_ADD(RCX, unique_9300:8)
unique_23E00:8 = LOAD(ram, unique_9500:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000BC5E` `CALL 0x14000c354`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000BC63:8)
CALL(ram[0x14000C354]:8)
```

### `0x14000BC63` `CMP EAX,-0x1`

```text
unique_78B00:4 = COPY(EAX)
CF = INT_LESS(unique_78B00:4, 0xFFFFFFFF:4)
OF = INT_SBORROW(unique_78B00:4, 0xFFFFFFFF:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0xFFFFFFFF:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000BC66` `JZ 0x14000bc6c`

```text
CBRANCH(ram[0x14000BC6C]:8, ZF)
```

### `0x14000BC68` `INC dword ptr [RSP + 0x20]`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D400:4 = LOAD(ram, unique_9D00:8)
OF = INT_SCARRY(unique_D400:4, 0x1:4)
unique_D400:4 = LOAD(ram, unique_9D00:8)
unique_D400:4 = INT_ADD(unique_D400:4, 0x1:4)
STORE(ram, unique_9D00:8, unique_D400:4)
unique_D400:4 = LOAD(ram, unique_9D00:8)
SF = INT_SLESS(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_9D00:8)
ZF = INT_EQUAL(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_9D00:8)
unique_58300:4 = INT_AND(unique_D400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000BC6C` `MOV RAX,qword ptr [0x14001a5c0]`

```text
RAX = COPY(ram[0x14001A5C0]:8)
```

### `0x14000BC73` `MOV RCX,qword ptr [RAX + RDI*0x8]`

```text
unique_9300:8 = INT_MULT(RDI, 0x8:8)
unique_9500:8 = INT_ADD(RAX, unique_9300:8)
unique_23E00:8 = LOAD(ram, unique_9500:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000BC77` `ADD RCX,0x30`

```text
CF = INT_CARRY(RCX, 0x30:8)
OF = INT_SCARRY(RCX, 0x30:8)
RCX = INT_ADD(RCX, 0x30:8)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000BC7B` `CALL qword ptr [0x14000e0d8]`

```text
unique_75000:8 = COPY(ram[0x14000E0D8]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000BC81:8)
CALLIND(unique_75000:8)
```

### `0x14000BC81` `MOV RCX,qword ptr [0x14001a5c0]`

```text
RCX = COPY(ram[0x14001A5C0]:8)
```

### `0x14000BC88` `MOV RCX,qword ptr [RCX + RDI*0x8]`

```text
unique_9300:8 = INT_MULT(RDI, 0x8:8)
unique_9500:8 = INT_ADD(RCX, unique_9300:8)
unique_23E00:8 = LOAD(ram, unique_9500:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000BC8C` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000BC91:8)
CALL(ram[0x140002C00]:8)
```

### `0x14000BC91` `MOV RAX,qword ptr [0x14001a5c0]`

```text
RAX = COPY(ram[0x14001A5C0]:8)
```

### `0x14000BC98` `AND qword ptr [RAX + RDI*0x8],0x0`

```text
unique_9300:8 = INT_MULT(RDI, 0x8:8)
unique_9500:8 = INT_ADD(RAX, unique_9300:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D500:8 = LOAD(ram, unique_9500:8)
unique_D500:8 = INT_AND(unique_D500:8, 0x0:8)
STORE(ram, unique_9500:8, unique_D500:8)
unique_D500:8 = LOAD(ram, unique_9500:8)
SF = INT_SLESS(unique_D500:8, 0x0:8)
unique_D500:8 = LOAD(ram, unique_9500:8)
ZF = INT_EQUAL(unique_D500:8, 0x0:8)
unique_D500:8 = LOAD(ram, unique_9500:8)
unique_58300:8 = INT_AND(unique_D500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000BC9D` `INC EBX`

```text
OF = INT_SCARRY(EBX, 0x1:4)
EBX = INT_ADD(EBX, 0x1:4)
RBX = INT_ZEXT(EBX)
SF = INT_SLESS(EBX, 0x0:4)
ZF = INT_EQUAL(EBX, 0x0:4)
unique_58300:4 = INT_AND(EBX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000BC9F` `JMP 0x14000bc27`

```text
BRANCH(ram[0x14000BC27]:8)
```

### `0x14000BCA1` `MOV ECX,0x8`

```text
RCX = COPY(0x8:8)
```

### `0x14000BCA6` `CALL 0x140003b90`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000BCAB:8)
CALL(ram[0x140003B90]:8)
```

### `0x14000BCAB` `MOV EAX,dword ptr [RSP + 0x20]`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_23D00:4 = LOAD(ram, unique_9D00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000BCAF` `MOV RBX,qword ptr [RSP + 0x48]`

```text
unique_9D00:8 = INT_ADD(0x48:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x14000BCB4` `ADD RSP,0x30`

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

### `0x14000BCB8` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x14000BCB9` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | [`int4`](types/int4.md) |

## Decompiled C

```c
#include "functions/FUN_14000BC08/FUN_14000BC08.h"
#include "types/builtins.h"
#include "functions/FUN_140002C00/FUN_140002C00.h"
#include "functions/FUN_140003B74/FUN_140003B74.h"
#include "functions/FUN_140003B90/FUN_140003B90.h"
#include "functions/FUN_14000C354/FUN_14000C354.h"
#include "globals/data/_global/default.h"


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int4 __cdecl _fcloseall(void)

{
  int4 iVar1;
  int4 iVar2;
  int4 local_18;

  local_18 = 0;
  acrt::lock(::acrt::lock_id::__acrt_stdio_index_lock);
  for (iVar2 = 3; iVar2 != _nstream; iVar2 = iVar2 + 1) {
    if (__piob[iVar2] != 0) {
      if ((((uint4)__piob[iVar2]->_flags >> 0xd & 1) != 0) &&
         (iVar1 = fclose((_iobuf*)__piob[iVar2]), iVar1 != -1)) {
        local_18 = local_18 + 1;
      }
      __imp_DeleteCriticalSection(&__piob[iVar2]->_lock);
      _free_base(__piob[iVar2]);
      __piob[iVar2] = 0;
    }
  }
  acrt::unlock(::acrt::lock_id::__acrt_stdio_index_lock);
  return local_18;
}
```
