# Function `__strncnt` at `0x140005B50`

## Function information

- **Entry address:** `0x140005B50`
- **Name:** `__strncnt`
- **Namespace:** `Global`
- **Signature:** `uint8 __cdecl __strncnt(int1* param_1, uint8 param_2)`
- **Body ranges:** `0x140005B50-0x140005B64`
- **Body address count:** `21`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `0`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- None

### Calling functions

- [acrt__LCMapStringA_stat.md](acrt__LCMapStringA_stat.md) — `acrt::LCMapStringA_stat` at `0x1400055C4`

</details>

## Low p-code

- **Original instructions:** `9`
- **P-code instructions (operations):** `59`

<details>
<summary>Expand low p-code</summary>

### `0x140005B50` `XOR EAX,EAX`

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

### `0x140005B52` `CMP byte ptr [RCX],AL`

```text
unique_23B00:1 = LOAD(ram, RCX)
unique_79100:1 = COPY(unique_23B00:1)
CF = INT_LESS(unique_79100:1, AL)
OF = INT_SBORROW(unique_79100:1, AL)
unique_79300:1 = INT_SUB(unique_79100:1, AL)
SF = INT_SLESS(unique_79300:1, 0x0:1)
ZF = INT_EQUAL(unique_79300:1, 0x0:1)
unique_58300:1 = INT_AND(unique_79300:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005B54` `JZ 0x140005b64`

```text
CBRANCH(ram[0x140005B64]:8, ZF)
```

### `0x140005B56` `CMP RAX,RDX`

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

### `0x140005B59` `JZ 0x140005b64`

```text
CBRANCH(ram[0x140005B64]:8, ZF)
```

### `0x140005B5B` `INC RAX`

```text
OF = INT_SCARRY(RAX, 0x1:8)
RAX = INT_ADD(RAX, 0x1:8)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005B5E` `CMP byte ptr [RAX + RCX*0x1],0x0`

```text
unique_9300:8 = INT_MULT(RCX, 0x1:8)
unique_9500:8 = INT_ADD(RAX, unique_9300:8)
unique_23B00:1 = LOAD(ram, unique_9500:8)
unique_77C00:1 = COPY(unique_23B00:1)
CF = INT_LESS(unique_77C00:1, 0x0:1)
OF = INT_SBORROW(unique_77C00:1, 0x0:1)
unique_77E00:1 = INT_SUB(unique_77C00:1, 0x0:1)
SF = INT_SLESS(unique_77E00:1, 0x0:1)
ZF = INT_EQUAL(unique_77E00:1, 0x0:1)
unique_58300:1 = INT_AND(unique_77E00:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005B62` `JNZ 0x140005b56`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140005B56]:8, unique_24F00:1)
```

### `0x140005B64` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1` | `PdbFunctionType_4178` |
| Parameter `param_2`<br>Return type | [`uint8`](types/uint8.md) |

## Decompiled C

```c
#include "functions/FUN_140005B50/FUN_140005B50.h"
#include "types/builtins.h"


uint8 __cdecl __strncnt(int1* param_1,uint8 param_2)

{
  uint8 uVar1;
  int1 iVar2;

  uVar1 = 0;
  iVar2 = *param_1;
  while ((iVar2 != 0 && (uVar1 != param_2))) {
    uVar1 = uVar1 + 1;
    iVar2 = param_1[uVar1];
  }
  return uVar1;
}
```
