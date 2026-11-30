# Function `__except_validate_context_record` at `0x14000AC14`

## Function information

- **Entry address:** `0x14000AC14`
- **Name:** `__except_validate_context_record`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl __except_validate_context_record(::_CONTEXT* param_1)`
- **Body ranges:** `0x14000AC14-0x14000AC4A`
- **Body address count:** `55`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `0`
- **Calling functions:** `5`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- None

### Calling functions

- [__C_specific_handler.md](__C_specific_handler.md) — `__C_specific_handler` at `0x140006F64`
- [__InternalCxxFrameHandler___FrameHandler3.md](__InternalCxxFrameHandler___FrameHandler3.md) — `__InternalCxxFrameHandler___FrameHandler3` at `0x1400094AC`
- [__InternalCxxFrameHandler___FrameHandler4.md](__InternalCxxFrameHandler___FrameHandler4.md) — `__InternalCxxFrameHandler___FrameHandler4` at `0x1400096E4`
- [__FrameHandler3__CxxCallCatchBlock.md](__FrameHandler3__CxxCallCatchBlock.md) — `CxxCallCatchBlock_` at `0x140009C5C`
- [__FrameHandler4__CxxCallCatchBlock.md](__FrameHandler4__CxxCallCatchBlock.md) — `CxxCallCatchBlock_` at `0x140009E48`

</details>

## Low p-code

- **Original instructions:** `13`
- **P-code instructions (operations):** `52`

<details>
<summary>Expand low p-code</summary>

### `0x14000AC14` `MOV RAX,qword ptr [0x14000e1e8]`

```text
RAX = COPY(ram[0x14000E1E8]:8)
```

### `0x14000AC1B` `LEA RDX,[0x140005170]`

```text
RDX = COPY(0x140005170:8)
```

### `0x14000AC22` `CMP RAX,RDX`

```text
unique_7A900:8 = COPY(RDX)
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

### `0x14000AC25` `JZ 0x14000ac4a`

```text
CBRANCH(ram[0x14000AC4A]:8, ZF)
```

### `0x14000AC27` `MOV RAX,qword ptr GS:[0x30]`

```text
unique_C900:8 = INT_ADD(GS_OFFSET, 0x30:8)
unique_23E00:8 = LOAD(ram, unique_C900:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000AC30` `MOV RCX,qword ptr [RCX + 0x98]`

```text
unique_9100:8 = INT_ADD(RCX, 0x98:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000AC37` `CMP RCX,qword ptr [RAX + 0x10]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x10:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
unique_7A900:8 = COPY(unique_23E00:8)
CF = INT_LESS(RCX, unique_7A900:8)
OF = INT_SBORROW(RCX, unique_7A900:8)
unique_7AB00:8 = INT_SUB(RCX, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000AC3B` `JC 0x14000ac43`

```text
CBRANCH(ram[0x14000AC43]:8, CF)
```

### `0x14000AC3D` `CMP RCX,qword ptr [RAX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
unique_7A900:8 = COPY(unique_23E00:8)
CF = INT_LESS(RCX, unique_7A900:8)
OF = INT_SBORROW(RCX, unique_7A900:8)
unique_7AB00:8 = INT_SUB(RCX, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000AC41` `JBE 0x14000ac4a`

```text
unique_25100:1 = BOOL_OR(CF, ZF)
CBRANCH(ram[0x14000AC4A]:8, unique_25100:1)
```

### `0x14000AC43` `MOV ECX,0xd`

```text
RCX = COPY(0xD:8)
```

### `0x14000AC48` `INT 0x29`

```text
unique_98200:8 = CALLOTHER(0x10:4, 0x29:1)
CALLIND(unique_98200:8)
```

### `0x14000AC4A` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1` | `PdbFunctionType_4364` |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_14000AC14/FUN_14000AC14.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"
#include "globals/rdata/guard/default.h"


void_t __cdecl __except_validate_context_record(::_CONTEXT* param_1)

{
  int8 unaff_GS_OFFSET;
  code *pcVar1;

  if (guard::check_icall_fptr != (void_t*)0x140005170) {
    if ((param_1->Rsp < *(uint8 *)(*(int8 *)(unaff_GS_OFFSET + 0x30) + 0x10)) ||
       (*(uint8 *)(*(int8 *)(unaff_GS_OFFSET + 0x30) + 8) < param_1->Rsp)) {
      pcVar1 = (code *)swi(0x29);
      (*::re::unverified_call_target(reinterpret_cast<void (*)(undefined8)>(pcVar1)))(0xd);
    }
  }
  return;
}
```
