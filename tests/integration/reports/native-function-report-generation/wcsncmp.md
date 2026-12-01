# Function `wcsncmp` at `0x140004E40`

## Function information

- **Entry address:** `0x140004E40`
- **Name:** `wcsncmp`
- **Namespace:** `Global`
- **Signature:** `int4 __cdecl wcsncmp(wchar_t* param_1, wchar_t* param_2, uint8 param_3)`
- **Body ranges:** `0x140004E40-0x140004E73`
- **Body address count:** `52`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `0`
- **Calling functions:** `2`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- None

### Calling functions

- [try_get_function_slow.md](try_get_function_slow.md) — `try_get_function_slow` at `0x140003BAC`
- [try_get_function.md](try_get_function.md) — `try_get_function` at `0x14000AC4C`

</details>

## Low p-code

- **Original instructions:** `20`
- **P-code instructions (operations):** `108`

<details>
<summary>Expand low p-code</summary>

### `0x140004E40` `TEST R8,R8`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(R8, R8)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004E43` `JNZ 0x140004e48`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140004E48]:8, unique_24F00:1)
```

### `0x140004E45` `XOR EAX,EAX`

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

### `0x140004E47` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x140004E48` `SUB R8,0x1`

```text
CF = INT_LESS(R8, 0x1:8)
OF = INT_SBORROW(R8, 0x1:8)
R8 = INT_SUB(R8, 0x1:8)
SF = INT_SLESS(R8, 0x0:8)
ZF = INT_EQUAL(R8, 0x0:8)
unique_58300:8 = INT_AND(R8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004E4C` `JZ 0x140004e6b`

```text
CBRANCH(ram[0x140004E6B]:8, ZF)
```

### `0x140004E4E` `NOP`

```text
<instruction has no p-code operations>
```

### `0x140004E50` `MOVZX EAX,word ptr [RCX]`

```text
unique_23C00:2 = LOAD(ram, RCX)
EAX = INT_ZEXT(unique_23C00:2)
RAX = INT_ZEXT(EAX)
```

### `0x140004E53` `TEST AX,AX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3100:2 = INT_AND(AX, AX)
SF = INT_SLESS(unique_D3100:2, 0x0:2)
ZF = INT_EQUAL(unique_D3100:2, 0x0:2)
unique_58300:2 = INT_AND(unique_D3100:2, 0xFF:2)
unique_58400:1 = POPCOUNT(unique_58300:2)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004E56` `JZ 0x140004e6b`

```text
CBRANCH(ram[0x140004E6B]:8, ZF)
```

### `0x140004E58` `CMP AX,word ptr [RDX]`

```text
unique_23C00:2 = LOAD(ram, RDX)
unique_7A000:2 = COPY(unique_23C00:2)
CF = INT_LESS(AX, unique_7A000:2)
OF = INT_SBORROW(AX, unique_7A000:2)
unique_7A200:2 = INT_SUB(AX, unique_7A000:2)
SF = INT_SLESS(unique_7A200:2, 0x0:2)
ZF = INT_EQUAL(unique_7A200:2, 0x0:2)
unique_58300:2 = INT_AND(unique_7A200:2, 0xFF:2)
unique_58400:1 = POPCOUNT(unique_58300:2)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004E5B` `JNZ 0x140004e6b`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140004E6B]:8, unique_24F00:1)
```

### `0x140004E5D` `ADD RCX,0x2`

```text
CF = INT_CARRY(RCX, 0x2:8)
OF = INT_SCARRY(RCX, 0x2:8)
RCX = INT_ADD(RCX, 0x2:8)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004E61` `ADD RDX,0x2`

```text
CF = INT_CARRY(RDX, 0x2:8)
OF = INT_SCARRY(RDX, 0x2:8)
RDX = INT_ADD(RDX, 0x2:8)
SF = INT_SLESS(RDX, 0x0:8)
ZF = INT_EQUAL(RDX, 0x0:8)
unique_58300:8 = INT_AND(RDX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004E65` `SUB R8,0x1`

```text
CF = INT_LESS(R8, 0x1:8)
OF = INT_SBORROW(R8, 0x1:8)
R8 = INT_SUB(R8, 0x1:8)
SF = INT_SLESS(R8, 0x0:8)
ZF = INT_EQUAL(R8, 0x0:8)
unique_58300:8 = INT_AND(R8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004E69` `JNZ 0x140004e50`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140004E50]:8, unique_24F00:1)
```

### `0x140004E6B` `MOVZX EAX,word ptr [RCX]`

```text
unique_23C00:2 = LOAD(ram, RCX)
EAX = INT_ZEXT(unique_23C00:2)
RAX = INT_ZEXT(EAX)
```

### `0x140004E6E` `MOVZX ECX,word ptr [RDX]`

```text
unique_23C00:2 = LOAD(ram, RDX)
ECX = INT_ZEXT(unique_23C00:2)
RCX = INT_ZEXT(ECX)
```

### `0x140004E71` `SUB EAX,ECX`

```text
CF = INT_LESS(EAX, ECX)
OF = INT_SBORROW(EAX, ECX)
EAX = INT_SUB(EAX, ECX)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004E73` `RET`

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
| Parameter `param_1`<br>Parameter `param_2` | `PdbFunctionType_4254` |
| Parameter `param_3` | [`uint8`](types/uint8.md) |

## Decompiled C

```c
#include "functions/FUN_140004E40/FUN_140004E40.h"
#include "types/builtins.h"


int4 __cdecl wcsncmp(wchar_t* param_1,wchar_t* param_2,uint8 param_3)

{
  if (param_3 == 0) {
    return 0;
  }
  for (; ((param_3 = param_3 - 1, param_3 != 0 && (*param_1 != 0)) && (*param_1 == *param_2));
      param_1 = param_1 + 1) {
    param_2 = param_2 + 1;
  }
  return (uint4)*param_1 - (uint4)*param_2;
}
```
