# Function `_fclose_nolock_internal` at `0x14000C2AC`

## Function information

- **Entry address:** `0x14000C2AC`
- **Name:** `_fclose_nolock_internal`
- **Namespace:** `Global`
- **Signature:** `int4 __cdecl _fclose_nolock_internal(::_iobuf* param_1, ::crt::cached_ptd_host_* param_2)`
- **Body ranges:** `0x14000C2AC-0x14000C350`
- **Body address count:** `165`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `7`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [_invalid_parameter_internal.md](_invalid_parameter_internal.md) — `_invalid_parameter_internal` at `0x140002984`
- [_free_base.md](_free_base.md) — `_free_base` at `0x140002C00`
- [_fileno.md](_fileno.md) — `_fileno` at `0x14000BA30`
- [acrt__stdio__flush_nolock.md](acrt__stdio__flush_nolock.md) — `acrt::stdio::flush_nolock` at `0x14000BE9C`
- [acrt__stdio__free_buffer_nolock.md](acrt__stdio__free_buffer_nolock.md) — `acrt::stdio::free_buffer_nolock` at `0x14000C004`
- [_close_internal.md](_close_internal.md) — `_close_internal_` at `0x14000D37C`
- [acrt__stdio__free_stream.md](acrt__stdio__free_stream.md) — `free_stream` at `0x14000D510`

### Calling functions

- [_fclose_internal.md](_fclose_internal.md) — `_fclose_internal_` at `0x14000C230`

</details>

## Low p-code

- **Original instructions:** `51`
- **P-code instructions (operations):** `266`

<details>
<summary>Expand low p-code</summary>

### `0x14000C2AC` `MOV RAX,RSP`

```text
RAX = COPY(RSP)
```

### `0x14000C2AF` `MOV qword ptr [RAX + 0x8],RBX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x8:8)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000C2B3` `MOV qword ptr [RAX + 0x10],RSI`

```text
unique_8F00:8 = INT_ADD(RAX, 0x10:8)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000C2B7` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000C2B8` `SUB RSP,0x30`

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

### `0x14000C2BC` `MOV RDI,RDX`

```text
RDI = COPY(RDX)
```

### `0x14000C2BF` `MOV RBX,RCX`

```text
RBX = COPY(RCX)
```

### `0x14000C2C2` `TEST RCX,RCX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RCX, RCX)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C2C5` `JNZ 0x14000c2ec`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000C2EC]:8, unique_24F00:1)
```

### `0x14000C2C7` `MOV qword ptr [RAX + -0x10],RDX`

```text
unique_8F00:8 = INT_ADD(RAX, 0xFFFFFFFFFFFFFFF0:8)
unique_D500:8 = COPY(RDX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000C2CB` `XOR R9D,R9D`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R9D = INT_XOR(R9D, R9D)
R9 = INT_ZEXT(R9D)
SF = INT_SLESS(R9D, 0x0:4)
ZF = INT_EQUAL(R9D, 0x0:4)
unique_58300:4 = INT_AND(R9D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C2CE` `AND qword ptr [RAX + -0x18],RCX`

```text
unique_8F00:8 = INT_ADD(RAX, 0xFFFFFFFFFFFFFFE8:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D500:8 = LOAD(ram, unique_8F00:8)
unique_D500:8 = INT_AND(unique_D500:8, RCX)
STORE(ram, unique_8F00:8, unique_D500:8)
unique_D500:8 = LOAD(ram, unique_8F00:8)
SF = INT_SLESS(unique_D500:8, 0x0:8)
unique_D500:8 = LOAD(ram, unique_8F00:8)
ZF = INT_EQUAL(unique_D500:8, 0x0:8)
unique_D500:8 = LOAD(ram, unique_8F00:8)
unique_58300:8 = INT_AND(unique_D500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C2D2` `XOR R8D,R8D`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R8D = INT_XOR(R8D, R8D)
R8 = INT_ZEXT(R8D)
SF = INT_SLESS(R8D, 0x0:4)
ZF = INT_EQUAL(R8D, 0x0:4)
unique_58300:4 = INT_AND(R8D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C2D5` `MOV byte ptr [RDX + 0x30],0x1`

```text
unique_8F00:8 = INT_ADD(RDX, 0x30:8)
unique_D200:1 = COPY(0x1:1)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x14000C2D9` `MOV dword ptr [RDX + 0x2c],0x16`

```text
unique_8F00:8 = INT_ADD(RDX, 0x2C:8)
unique_D400:4 = COPY(0x16:4)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000C2E0` `XOR EDX,EDX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EDX = INT_XOR(EDX, EDX)
RDX = INT_ZEXT(EDX)
SF = INT_SLESS(EDX, 0x0:4)
ZF = INT_EQUAL(EDX, 0x0:4)
unique_58300:4 = INT_AND(EDX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C2E2` `CALL 0x140002984`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000C2E7:8)
CALL(ram[0x140002984]:8)
```

### `0x14000C2E7` `OR EAX,0xffffffff`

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

### `0x14000C2EA` `JMP 0x14000c341`

```text
BRANCH(ram[0x14000C341]:8)
```

### `0x14000C2EC` `MOV EAX,dword ptr [RCX + 0x14]`

```text
unique_8F00:8 = INT_ADD(RCX, 0x14:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000C2EF` `OR ESI,0xffffffff`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
ESI = INT_OR(ESI, 0xFFFFFFFF:4)
RSI = INT_ZEXT(ESI)
SF = INT_SLESS(ESI, 0x0:4)
ZF = INT_EQUAL(ESI, 0x0:4)
unique_58300:4 = INT_AND(ESI, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C2F2` `SHR EAX,0xd`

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

### `0x14000C2F5` `NOP`

```text
<instruction has no p-code operations>
```

### `0x14000C2F6` `TEST AL,0x1`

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

### `0x14000C2F8` `JZ 0x14000c337`

```text
CBRANCH(ram[0x14000C337]:8, ZF)
```

### `0x14000C2FA` `CALL 0x14000be9c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000C2FF:8)
CALL(ram[0x14000BE9C]:8)
```

### `0x14000C2FF` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x14000C302` `MOV ESI,EAX`

```text
ESI = COPY(EAX)
RSI = INT_ZEXT(ESI)
```

### `0x14000C304` `CALL 0x14000c004`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000C309:8)
CALL(ram[0x14000C004]:8)
```

### `0x14000C309` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x14000C30C` `CALL 0x14000ba30`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000C311:8)
CALL(ram[0x14000BA30]:8)
```

### `0x14000C311` `MOV ECX,EAX`

```text
ECX = COPY(EAX)
RCX = INT_ZEXT(ECX)
```

### `0x14000C313` `MOV RDX,RDI`

```text
RDX = COPY(RDI)
```

### `0x14000C316` `CALL 0x14000d37c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000C31B:8)
CALL(ram[0x14000D37C]:8)
```

### `0x14000C31B` `TEST EAX,EAX`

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

### `0x14000C31D` `JNS 0x14000c324`

```text
unique_25600:1 = BOOL_NEGATE(SF)
CBRANCH(ram[0x14000C324]:8, unique_25600:1)
```

### `0x14000C31F` `OR ESI,0xffffffff`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
ESI = INT_OR(ESI, 0xFFFFFFFF:4)
RSI = INT_ZEXT(ESI)
SF = INT_SLESS(ESI, 0x0:4)
ZF = INT_EQUAL(ESI, 0x0:4)
unique_58300:4 = INT_AND(ESI, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C322` `JMP 0x14000c337`

```text
BRANCH(ram[0x14000C337]:8)
```

### `0x14000C324` `MOV RCX,qword ptr [RBX + 0x28]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x28:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000C328` `TEST RCX,RCX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RCX, RCX)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C32B` `JZ 0x14000c337`

```text
CBRANCH(ram[0x14000C337]:8, ZF)
```

### `0x14000C32D` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000C332:8)
CALL(ram[0x140002C00]:8)
```

### `0x14000C332` `AND qword ptr [RBX + 0x28],0x0`

```text
unique_8F00:8 = INT_ADD(RBX, 0x28:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D500:8 = LOAD(ram, unique_8F00:8)
unique_D500:8 = INT_AND(unique_D500:8, 0x0:8)
STORE(ram, unique_8F00:8, unique_D500:8)
unique_D500:8 = LOAD(ram, unique_8F00:8)
SF = INT_SLESS(unique_D500:8, 0x0:8)
unique_D500:8 = LOAD(ram, unique_8F00:8)
ZF = INT_EQUAL(unique_D500:8, 0x0:8)
unique_D500:8 = LOAD(ram, unique_8F00:8)
unique_58300:8 = INT_AND(unique_D500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C337` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x14000C33A` `CALL 0x14000d510`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000C33F:8)
CALL(ram[0x14000D510]:8)
```

### `0x14000C33F` `MOV EAX,ESI`

```text
EAX = COPY(ESI)
RAX = INT_ZEXT(EAX)
```

### `0x14000C341` `MOV RBX,qword ptr [RSP + 0x40]`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x14000C346` `MOV RSI,qword ptr [RSP + 0x48]`

```text
unique_9D00:8 = INT_ADD(0x48:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RSI = COPY(unique_23E00:8)
```

### `0x14000C34B` `ADD RSP,0x30`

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

### `0x14000C34F` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x14000C350` `RET`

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
| Parameter `param_2` | `PdbFunctionType_4266` |
| Parameter `param_1` | `PdbFunctionType_7391` |

## Decompiled C

```c
#include "functions/FUN_14000C2AC/FUN_14000C2AC.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"
#include "types/pdb/crt/crt.h"
#include "functions/FUN_140002984/FUN_140002984.h"
#include "functions/FUN_140002C00/FUN_140002C00.h"
#include "functions/FUN_14000BA30/FUN_14000BA30.h"
#include "functions/FUN_14000BE9C/FUN_14000BE9C.h"
#include "functions/FUN_14000C004/FUN_14000C004.h"
#include "functions/FUN_14000D37C/FUN_14000D37C.h"
#include "functions/FUN_14000D510/FUN_14000D510.h"


int4 __cdecl _fclose_nolock_internal(::_iobuf* param_1, ::crt::cached_ptd_host_* param_2)

{
  int4 iVar1;
  int4 iVar2;

  if (param_1 == 0) {
    (param_2->_current_errno)._valid = true;
    (param_2->_current_errno)._value = 0x16;
    _invalid_parameter_internal
              (static_cast<wchar_t*>(nullptr),static_cast<wchar_t*>(nullptr),
               static_cast<wchar_t*>(nullptr),0,0,param_2);
    iVar1 = -1;
  }
  else {
    iVar1 = -1;
    if ((*(uint4 *)((int8)&param_1[2]._Placeholder + 4) >> 0xd & 1) != 0) {
      iVar1 = acrt::stdio::flush_nolock(param_1,param_2);
      acrt::stdio::free_buffer_nolock(param_1);
      iVar2 = _fileno(param_1);
      iVar2 = _close_internal_(iVar2,param_2);
      if (iVar2 < 0) {
        iVar1 = -1;
      }
      else if (param_1[5]._Placeholder != 0) {
        _free_base(param_1[5]._Placeholder);
        param_1[5]._Placeholder = 0;
      }
    }
    acrt::stdio::free_stream(::crt::stdio_stream{static_cast<crt::stdio_stream_data*>(static_cast<void *>(param_1))});
  }
  return iVar1;
}
```
