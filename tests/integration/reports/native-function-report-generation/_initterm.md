# Function `_initterm` at `0x140005180`

## Function information

- **Entry address:** `0x140005180`
- **Name:** `_initterm`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl _initterm(::PdbFunctionType_4196* param_1, ::PdbFunctionType_4196* param_2)`
- **Body ranges:** `0x140005180-0x1400051B5`
- **Body address count:** `54`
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

- [guard__dispatch_icall.md](guard__dispatch_icall.md) — `dispatch_icall` at `0x14000D730`

### Calling functions

- [_lambda_6e4b09c48022b2350581041d5f6b0c4c__operator.md](_lambda_6e4b09c48022b2350581041d5f6b0c4c__operator.md) — `operator__` at `0x1400031D0`

</details>

## Low p-code

- **Original instructions:** `18`
- **P-code instructions (operations):** `83`

<details>
<summary>Expand low p-code</summary>

### `0x140005180` `CMP RCX,RDX`

```text
unique_7A900:8 = COPY(RDX)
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

### `0x140005183` `JZ 0x1400051b5`

```text
CBRANCH(ram[0x1400051B5]:8, ZF)
```

### `0x140005185` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000518A` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000518B` `SUB RSP,0x20`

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

### `0x14000518F` `MOV RDI,RDX`

```text
RDI = COPY(RDX)
```

### `0x140005192` `MOV RBX,RCX`

```text
RBX = COPY(RCX)
```

### `0x140005195` `MOV RAX,qword ptr [RBX]`

```text
unique_23E00:8 = LOAD(ram, RBX)
RAX = COPY(unique_23E00:8)
```

### `0x140005198` `TEST RAX,RAX`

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

### `0x14000519B` `JZ 0x1400051a2`

```text
CBRANCH(ram[0x1400051A2]:8, ZF)
```

### `0x14000519D` `CALL 0x14000d730`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400051A2:8)
CALL(ram[0x14000D730]:8)
```

### `0x1400051A2` `ADD RBX,0x8`

```text
CF = INT_CARRY(RBX, 0x8:8)
OF = INT_SCARRY(RBX, 0x8:8)
RBX = INT_ADD(RBX, 0x8:8)
SF = INT_SLESS(RBX, 0x0:8)
ZF = INT_EQUAL(RBX, 0x0:8)
unique_58300:8 = INT_AND(RBX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400051A6` `CMP RBX,RDI`

```text
unique_7A900:8 = COPY(RDI)
CF = INT_LESS(RBX, unique_7A900:8)
OF = INT_SBORROW(RBX, unique_7A900:8)
unique_7AB00:8 = INT_SUB(RBX, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400051A9` `JNZ 0x140005195`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140005195]:8, unique_24F00:1)
```

### `0x1400051AB` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x1400051B0` `ADD RSP,0x20`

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

### `0x1400051B4` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x1400051B5` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1`<br>Parameter `param_2` | `PdbFunctionType_5499` |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_140005180/FUN_140005180.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"
#include "functions/FUN_14000D730/FUN_14000D730.h"


/* WARNING: Function: dispatch_icall replaced with injection: guard_dispatch_icall */

void_t __cdecl _initterm(::PdbFunctionType_4196 *param_1, ::PdbFunctionType_4196 *param_2)

{
  if (param_1 != param_2) {
    do {
      if (*param_1 != 0) {
        (**param_1)();
      }
      param_1 = param_1 + 1;
    } while (param_1 != param_2);
  }
  return;
}
```
