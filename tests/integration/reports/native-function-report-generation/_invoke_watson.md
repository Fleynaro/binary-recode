# Function `_invoke_watson` at `0x140002A5C`

## Function information

- **Entry address:** `0x140002A5C`
- **Name:** `_invoke_watson`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl _invoke_watson(wchar_t* param_1, wchar_t* param_2, wchar_t* param_3, uint4 param_4, uint8 param_5)`
- **Body ranges:** `0x140002A5C-0x140002AA2`
- **Body address count:** `71`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `true`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [acrt__call_reportfault.md](acrt__call_reportfault.md) — `acrt::call_reportfault` at `0x140002778`

### Calling functions

- [_invalid_parameter_internal.md](_invalid_parameter_internal.md) — `_invalid_parameter_internal` at `0x140002984`

</details>

## Low p-code

- **Original instructions:** `16`
- **P-code instructions (operations):** `51`

<details>
<summary>Expand low p-code</summary>

### `0x140002A5C` `SUB RSP,0x28`

```text
CF = INT_LESS(RSP, 0x28:8)
OF = INT_SBORROW(RSP, 0x28:8)
RSP = INT_SUB(RSP, 0x28:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002A60` `MOV ECX,0x17`

```text
RCX = COPY(0x17:8)
```

### `0x140002A65` `CALL qword ptr [0x14000e088]`

```text
unique_75000:8 = COPY(ram[0x14000E088]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002A6B:8)
CALLIND(unique_75000:8)
```

### `0x140002A6B` `TEST EAX,EAX`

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

### `0x140002A6D` `JZ 0x140002a76`

```text
CBRANCH(ram[0x140002A76]:8, ZF)
```

### `0x140002A6F` `MOV ECX,0x5`

```text
RCX = COPY(0x5:8)
```

### `0x140002A74` `INT 0x29`

```text
unique_98200:8 = CALLOTHER(0x10:4, 0x29:1)
CALLIND(unique_98200:8)
```

### `0x140002A76` `MOV R8D,0x1`

```text
R8 = COPY(0x1:8)
```

### `0x140002A7C` `MOV EDX,0xc0000417`

```text
RDX = COPY(0xC0000417:8)
```

### `0x140002A81` `LEA ECX,[R8 + 0x1]`

```text
unique_8F00:8 = INT_ADD(R8, 0x1:8)
ECX = SUBPIECE(unique_8F00:8, 0x0:4)
RCX = INT_ZEXT(ECX)
```

### `0x140002A85` `CALL 0x140002778`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002A8A:8)
CALL(ram[0x140002778]:8)
```

### `0x140002A8A` `CALL qword ptr [0x14000e078]`

```text
unique_75000:8 = COPY(ram[0x14000E078]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002A90:8)
CALLIND(unique_75000:8)
```

### `0x140002A90` `MOV RCX,RAX`

```text
RCX = COPY(RAX)
```

### `0x140002A93` `MOV EDX,0xc0000417`

```text
RDX = COPY(0xC0000417:8)
```

### `0x140002A98` `ADD RSP,0x28`

```text
CF = INT_CARRY(RSP, 0x28:8)
OF = INT_SCARRY(RSP, 0x28:8)
RSP = INT_ADD(RSP, 0x28:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002A9C` `JMP qword ptr [0x14000e080]`

```text
BRANCHIND(ram[0x14000E080]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1`<br>Parameter `param_2`<br>Parameter `param_3` | `PdbFunctionType_4254` |
| Parameter `param_4` | [`uint4`](types/uint4.md) |
| Parameter `param_5` | [`uint8`](types/uint8.md) |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_140002A5C/FUN_140002A5C.h"
#include "types/builtins.h"
#include "functions/FUN_140002778/FUN_140002778.h"


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

[[noreturn]] void_t __cdecl _invoke_watson(wchar_t* param_1, wchar_t* param_2, wchar_t* param_3, uint4 param_4, uint8 param_5)

{
  int4 iVar1;
  code *pcVar2;
  undefined8 xVar3;

  iVar1 = __imp_IsProcessorFeaturePresent(0x17);
  if (iVar1 != 0) {
    pcVar2 = (code *)swi(0x29);
    (*::re::unverified_call_target(reinterpret_cast<void (*)(undefined8)>(pcVar2)))(5);
  }
  acrt::call_reportfault(2,0xc0000417,1);
  xVar3 = __imp_GetCurrentProcess();
  TerminateProcess(xVar3,0xc0000417);
  return;
}
```
