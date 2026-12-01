# Function `_callnewh` at `0x1400053E0`

## Function information

- **Entry address:** `0x1400053E0`
- **Name:** `_callnewh`
- **Namespace:** `Global`
- **Signature:** `int4 __cdecl _callnewh(uint8 param_1)`
- **Body ranges:** `0x1400053E0-0x140005412`
- **Body address count:** `51`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `2`
- **Calling functions:** `3`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [_query_new_handler.md](_query_new_handler.md) — `_query_new_handler` at `0x140005430`
- [guard__dispatch_icall.md](guard__dispatch_icall.md) — `dispatch_icall` at `0x14000D730`

### Calling functions

- [_calloc_base.md](_calloc_base.md) — `_calloc_base` at `0x1400036F0`
- [_malloc_base.md](_malloc_base.md) — `_malloc_base` at `0x140004DE0`
- [_realloc_base.md](_realloc_base.md) — `_realloc_base` at `0x140005CA0`

</details>

## Low p-code

- **Original instructions:** `17`
- **P-code instructions (operations):** `75`

<details>
<summary>Expand low p-code</summary>

### `0x1400053E0` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x1400053E5` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400053E6` `SUB RSP,0x20`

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

### `0x1400053EA` `MOV RDI,RCX`

```text
RDI = COPY(RCX)
```

### `0x1400053ED` `CALL 0x140005430`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400053F2:8)
CALL(ram[0x140005430]:8)
```

### `0x1400053F2` `XOR EBX,EBX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EBX = INT_XOR(EBX, EBX)
RBX = INT_ZEXT(EBX)
SF = INT_SLESS(EBX, 0x0:4)
ZF = INT_EQUAL(EBX, 0x0:4)
unique_58300:4 = INT_AND(EBX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400053F4` `TEST RAX,RAX`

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

### `0x1400053F7` `JZ 0x140005408`

```text
CBRANCH(ram[0x140005408]:8, ZF)
```

### `0x1400053F9` `MOV RCX,RDI`

```text
RCX = COPY(RDI)
```

### `0x1400053FC` `CALL 0x14000d730`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140005401:8)
CALL(ram[0x14000D730]:8)
```

### `0x140005401` `TEST EAX,EAX`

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

### `0x140005403` `SETNZ BL`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
BL = COPY(unique_24F00:1)
```

### `0x140005406` `MOV EAX,EBX`

```text
EAX = COPY(EBX)
RAX = INT_ZEXT(EAX)
```

### `0x140005408` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x14000540D` `ADD RSP,0x20`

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

### `0x140005411` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x140005412` `RET`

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
| Parameter `param_1` | [`uint8`](types/uint8.md) |

## Decompiled C

```c
#include "functions/FUN_1400053E0/FUN_1400053E0.h"
#include "types/builtins.h"
#include "functions/FUN_140005430/FUN_140005430.h"
#include "functions/FUN_14000D730/FUN_14000D730.h"


/* WARNING: Function: dispatch_icall replaced with injection: guard_dispatch_icall */

int4 __cdecl _callnewh(uint8 param_1)

{
  int4 iVar1;
  PdbFunctionType_5863* pPVar2;
  uint4 uVar3;

  pPVar2 = _query_new_handler();
  uVar3 = 0;
  if (pPVar2 != 0) {
    iVar1 = (*reinterpret_cast<decltype(iVar1) (*)(...)>(::re::unverified_call_target(pPVar2)))(param_1);
    uVar3 = (uint4)(iVar1 != 0);
  }
  return uVar3;
}
```
