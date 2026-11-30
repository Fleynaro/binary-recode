# Function `_CallSETranslator___FrameHandler4_` at `0x140005E10`

## Function information

- **Entry address:** `0x140005E10`
- **Name:** `_CallSETranslator___FrameHandler4_`
- **Namespace:** `Global`
- **Signature:** `int4 __cdecl _CallSETranslator___FrameHandler4_(::EHExceptionRecord_* param_1, uint8* param_2, ::_CONTEXT* param_3, ::_xDISPATCHER_CONTEXT* param_4, ::FH4::FuncInfo4* param_5, uint4 param_6, uint8* param_7, int4 param_8)`
- **Body ranges:** `0x140005E10-0x140005E60`
- **Body address count:** `81`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [vcrt__getptd.md](vcrt__getptd.md) — `getptd` at `0x140007938`

### Calling functions

- [FindHandlerForForeignException___FrameHandler4.md](FindHandlerForForeignException___FrameHandler4.md) — `FindHandlerForForeignException___FrameHandler4` at `0x140008F38`

</details>

## Low p-code

- **Original instructions:** `22`
- **P-code instructions (operations):** `86`

<details>
<summary>Expand low p-code</summary>

### `0x140005E10` `MOV RAX,RSP`

```text
RAX = COPY(RSP)
```

### `0x140005E13` `MOV qword ptr [RAX + 0x20],R9`

```text
unique_8F00:8 = INT_ADD(RAX, 0x20:8)
unique_D500:8 = COPY(R9)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140005E17` `MOV qword ptr [RAX + 0x18],R8`

```text
unique_8F00:8 = INT_ADD(RAX, 0x18:8)
unique_D500:8 = COPY(R8)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140005E1B` `MOV qword ptr [RAX + 0x10],RDX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x10:8)
unique_D500:8 = COPY(RDX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140005E1F` `MOV qword ptr [RAX + 0x8],RCX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x8:8)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140005E23` `PUSH RBX`

```text
unique_4F900:8 = COPY(RBX)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140005E24` `SUB RSP,0x70`

```text
CF = INT_LESS(RSP, 0x70:8)
OF = INT_SBORROW(RSP, 0x70:8)
RSP = INT_SUB(RSP, 0x70:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005E28` `MOV RBX,RCX`

```text
RBX = COPY(RCX)
```

### `0x140005E2B` `AND dword ptr [RAX + -0x38],0x0`

```text
unique_8F00:8 = INT_ADD(RAX, 0xFFFFFFFFFFFFFFC8:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_D400:4 = INT_AND(unique_D400:4, 0x0:4)
STORE(ram, unique_8F00:8, unique_D400:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
SF = INT_SLESS(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
ZF = INT_EQUAL(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_58300:4 = INT_AND(unique_D400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005E2F` `MOV qword ptr [RAX + -0x20],RCX`

```text
unique_8F00:8 = INT_ADD(RAX, 0xFFFFFFFFFFFFFFE0:8)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140005E33` `MOV qword ptr [RAX + -0x18],R8`

```text
unique_8F00:8 = INT_ADD(RAX, 0xFFFFFFFFFFFFFFE8:8)
unique_D500:8 = COPY(R8)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140005E37` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140005E3C:8)
CALL(ram[0x140007938]:8)
```

### `0x140005E3C` `LEA RDX,[RSP + 0x58]`

```text
unique_9D00:8 = INT_ADD(0x58:8, RSP)
RDX = COPY(unique_9D00:8)
```

### `0x140005E41` `MOV ECX,dword ptr [RBX]`

```text
unique_23D00:4 = LOAD(ram, RBX)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x140005E43` `MOV RAX,qword ptr [RAX + 0x10]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x10:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x140005E47` `CALL qword ptr [0x14000e1f0]`

```text
unique_75000:8 = COPY(ram[0x14000E1F0]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140005E4D:8)
CALLIND(unique_75000:8)
```

### `0x140005E4D` `MOV dword ptr [RSP + 0x40],0x0`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_D400:4 = COPY(0x0:4)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140005E55` `JMP 0x140005e57`

```text
BRANCH(ram[0x140005E57]:8)
```

### `0x140005E57` `MOV EAX,dword ptr [RSP + 0x40]`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_23D00:4 = LOAD(ram, unique_9D00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140005E5B` `ADD RSP,0x70`

```text
CF = INT_CARRY(RSP, 0x70:8)
OF = INT_SCARRY(RSP, 0x70:8)
RSP = INT_ADD(RSP, 0x70:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005E5F` `POP RBX`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBX = COPY(unique_A7200:8)
```

### `0x140005E60` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_8`<br>Return type | [`int4`](types/int4.md) |
| Parameter `param_3` | `PdbFunctionType_4364` |
| Parameter `param_1` | `PdbFunctionType_7579` |
| Parameter `param_4` | `PdbFunctionType_8495` |
| Parameter `param_5` | `PdbFunctionType_8899` |
| Parameter `param_2`<br>Parameter `param_7` | `PdbSimplePointer_6` |
| Parameter `param_6` | [`uint4`](types/uint4.md) |

## Decompiled C

```c
#include "functions/FUN_140005E10/FUN_140005E10.h"
#include "types/builtins.h"
#include "types/pdb/FH4/FH4.h"
#include "types/pdb/_global/_global.h"
#include "functions/FUN_140007938/FUN_140007938.h"
#include "globals/rdata/guard/default.h"


int4 __cdecl _CallSETranslator___FrameHandler4_(::EHExceptionRecord_* param_1, uint8* param_2, ::_CONTEXT* param_3, ::_xDISPATCHER_CONTEXT* param_4, ::FH4::FuncInfo4* param_5, uint4 param_6, uint8* param_7, int4 param_8)

{
  EHExceptionRecord_* local_20;
  _CONTEXT* local_18;

  local_20 = param_1;
  local_18 = param_3;
  vcrt::getptd();
  (*::re::unverified_call_target
              (reinterpret_cast<void (*)(uint4,EHExceptionRecord_* *)>(guard::dispatch_icall_fptr)))
            (param_1->ExceptionCode,&local_20);
  return 0;
}
```
