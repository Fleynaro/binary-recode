# Function `__InternalCxxFrameHandlerWrapper___FrameHandler3` at `0x140009978`

## Function information

- **Entry address:** `0x140009978`
- **Name:** `__InternalCxxFrameHandlerWrapper___FrameHandler3`
- **Namespace:** `Global`
- **Signature:** `::_EXCEPTION_DISPOSITION __cdecl __InternalCxxFrameHandlerWrapper___FrameHandler3(::EHExceptionRecord_* param_1, uint8* param_2, ::_CONTEXT* param_3, ::_xDISPATCHER_CONTEXT* param_4, ::_s_FuncInfo* param_5, int4 param_6, uint8* param_7, uint1 param_8)`
- **Body ranges:** `0x140009978-0x14000997C`
- **Body address count:** `5`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `2`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [__InternalCxxFrameHandler___FrameHandler3.md](__InternalCxxFrameHandler___FrameHandler3.md) — `__InternalCxxFrameHandler___FrameHandler3` at `0x1400094AC`

### Calling functions

- [__CxxFrameHandler3.md](__CxxFrameHandler3.md) — `__CxxFrameHandler3` at `0x140006924`
- [_CallSETranslator___FrameHandler3____l1__filt0.md](_CallSETranslator___FrameHandler3____l1__filt0.md) — `filt0` at `0x14000D9EC`

</details>

## Low p-code

- **Original instructions:** `1`
- **P-code instructions (operations):** `1`

<details>
<summary>Expand low p-code</summary>

### `0x140009978` `JMP 0x1400094ac`

```text
BRANCH(ram[0x1400094AC]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_6` | [`int4`](types/int4.md) |
| Return type | [`_EXCEPTION_DISPOSITION`](types/_exception_disposition.md) |
| Parameter `param_3` | `PdbFunctionType_4364` |
| Parameter `param_1` | `PdbFunctionType_7579` |
| Parameter `param_5` | `PdbFunctionType_8486` |
| Parameter `param_4` | `PdbFunctionType_8495` |
| Parameter `param_2`<br>Parameter `param_7` | `PdbSimplePointer_6` |
| Parameter `param_8` | [`uint1`](types/uint1.md) |

## Decompiled C

```c
#include "functions/FUN_140009978/FUN_140009978.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"
#include "functions/FUN_1400094AC/FUN_1400094AC.h"


::_EXCEPTION_DISPOSITION __cdecl __InternalCxxFrameHandlerWrapper___FrameHandler3(::EHExceptionRecord_* param_1, uint8* param_2, ::_CONTEXT* param_3, ::_xDISPATCHER_CONTEXT* param_4, ::_s_FuncInfo* param_5, int4 param_6, uint8* param_7, uint1 param_8)

{
  _EXCEPTION_DISPOSITION _Var1;

  _Var1 = __InternalCxxFrameHandler___FrameHandler3
                    (param_1,param_2,param_3,param_4,param_5,param_6,param_7,param_8);
  return _Var1;
}
```
