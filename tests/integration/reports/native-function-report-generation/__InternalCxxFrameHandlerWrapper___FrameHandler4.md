# Function `__InternalCxxFrameHandlerWrapper___FrameHandler4_` at `0x140009980`

## Function information

- **Entry address:** `0x140009980`
- **Name:** `__InternalCxxFrameHandlerWrapper___FrameHandler4_`
- **Namespace:** `Global`
- **Signature:** `::_EXCEPTION_DISPOSITION __cdecl __InternalCxxFrameHandlerWrapper___FrameHandler4_(::EHExceptionRecord_* param_1, uint8* param_2, ::_CONTEXT* param_3, ::_xDISPATCHER_CONTEXT* param_4, ::FH4::FuncInfo4* param_5, int4 param_6, uint8* param_7, uint1 param_8)`
- **Body ranges:** `0x140009980-0x1400099DA`
- **Body address count:** `91`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `2`
- **Calling functions:** `2`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [__InternalCxxFrameHandler___FrameHandler4.md](__InternalCxxFrameHandler___FrameHandler4.md) — `__InternalCxxFrameHandler___FrameHandler4` at `0x1400096E4`
- [_local_unwind.md](_local_unwind.md) — `_local_unwind` at `0x14000B028`

### Calling functions

- [__CxxFrameHandler4.md](__CxxFrameHandler4.md) — `__CxxFrameHandler4` at `0x1400069AC`
- [_CallSETranslator___FrameHandler4____l1__filt0.md](_CallSETranslator___FrameHandler4____l1__filt0.md) — `filt0` at `0x14000DA8F`

</details>

## Low p-code

- **Original instructions:** `19`
- **P-code instructions (operations):** `64`

<details>
<summary>Expand low p-code</summary>

### `0x140009980` `SUB RSP,0x58`

```text
CF = INT_LESS(RSP, 0x58:8)
OF = INT_SBORROW(RSP, 0x58:8)
RSP = INT_SUB(RSP, 0x58:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140009984` `MOV qword ptr [RSP + 0x48],RSP`

```text
unique_9D00:8 = INT_ADD(0x48:8, RSP)
unique_D500:8 = COPY(RSP)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140009989` `MOV AL,byte ptr [RSP + 0x98]`

```text
unique_A600:8 = INT_ADD(0x98:8, RSP)
unique_23B00:1 = LOAD(ram, unique_A600:8)
AL = COPY(unique_23B00:1)
```

### `0x140009990` `MOV byte ptr [RSP + 0x38],AL`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_D200:1 = COPY(AL)
STORE(ram, unique_9D00:8, unique_D200:1)
```

### `0x140009994` `MOV RAX,qword ptr [RSP + 0x90]`

```text
unique_A600:8 = INT_ADD(0x90:8, RSP)
unique_23E00:8 = LOAD(ram, unique_A600:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000999C` `MOV qword ptr [RSP + 0x30],RAX`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x1400099A1` `MOV EAX,dword ptr [RSP + 0x88]`

```text
unique_A600:8 = INT_ADD(0x88:8, RSP)
unique_23D00:4 = LOAD(ram, unique_A600:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x1400099A8` `MOV dword ptr [RSP + 0x28],EAX`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x1400099AC` `MOV RAX,qword ptr [RSP + 0x80]`

```text
unique_A600:8 = INT_ADD(0x80:8, RSP)
unique_23E00:8 = LOAD(ram, unique_A600:8)
RAX = COPY(unique_23E00:8)
```

### `0x1400099B4` `MOV qword ptr [RSP + 0x20],RAX`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x1400099B9` `CALL 0x1400096e4`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400099BE:8)
CALL(ram[0x1400096E4]:8)
```

### `0x1400099BE` `MOV dword ptr [RSP + 0x40],EAX`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x1400099C2` `LEA RDX,[0x1400099d2]`

```text
RDX = COPY(0x1400099D2:8)
```

### `0x1400099C9` `MOV RCX,RSP`

```text
RCX = COPY(RSP)
```

### `0x1400099CC` `CALL 0x14000b028`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400099D1:8)
CALL(ram[0x14000B028]:8)
```

### `0x1400099D1` `NOP`

```text
<instruction has no p-code operations>
```

### `0x1400099D2` `MOV EAX,dword ptr [RSP + 0x40]`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_23D00:4 = LOAD(ram, unique_9D00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x1400099D6` `ADD RSP,0x58`

```text
CF = INT_CARRY(RSP, 0x58:8)
OF = INT_SCARRY(RSP, 0x58:8)
RSP = INT_ADD(RSP, 0x58:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400099DA` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_6` | [`int4`](types/int4.md) |
| Return type | [`_EXCEPTION_DISPOSITION`](types/_exception_disposition.md) |
| Parameter `param_3` | `PdbFunctionType_4364` |
| Parameter `param_1` | `PdbFunctionType_7579` |
| Parameter `param_4` | `PdbFunctionType_8495` |
| Parameter `param_5` | `PdbFunctionType_8899` |
| Parameter `param_2`<br>Parameter `param_7` | `PdbSimplePointer_6` |
| Parameter `param_8` | [`uint1`](types/uint1.md) |

## Decompiled C

```c
#include "functions/FUN_140009980/FUN_140009980.h"
#include "types/builtins.h"
#include "types/pdb/FH4/FH4.h"
#include "types/pdb/_global/_global.h"
#include "functions/FUN_1400096E4/FUN_1400096E4.h"
#include "functions/FUN_14000B028/FUN_14000B028.h"


::_EXCEPTION_DISPOSITION __cdecl __InternalCxxFrameHandlerWrapper___FrameHandler4_(::EHExceptionRecord_* param_1, uint8* param_2, ::_CONTEXT* param_3, ::_xDISPATCHER_CONTEXT* param_4, ::FH4::FuncInfo4* param_5, int4 param_6, uint8* param_7, uint1 param_8)

{
  _EXCEPTION_DISPOSITION _Var1;
  undefined1 axStackY_58 [32];

  _Var1 = __InternalCxxFrameHandler___FrameHandler4
                    (param_1,param_2,param_3,param_4,param_5,param_6,param_7,param_8);
  _local_unwind(axStackY_58,(void_t*)0x1400099d2);
  return _Var1;
}
```
