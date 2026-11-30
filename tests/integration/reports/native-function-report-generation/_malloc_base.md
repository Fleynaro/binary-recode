# Function `_malloc_base` at `0x140004DE0`

## Function information

- **Entry address:** `0x140004DE0`
- **Name:** `_malloc_base`
- **Namespace:** `Global`
- **Signature:** `void_t* __cdecl _malloc_base(uint8 param_1)`
- **Body ranges:** `0x140004DE0-0x140004E3D`
- **Body address count:** `94`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `3`
- **Calling functions:** `5`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [_errno.md](_errno.md) — `_errno` at `0x140002BBC`
- [_callnewh.md](_callnewh.md) — `_callnewh` at `0x1400053E0`
- [_query_new_mode.md](_query_new_mode.md) — `_query_new_mode` at `0x1400054E0`

### Calling functions

- [setmbcp_internal.md](setmbcp_internal.md) — `setmbcp_internal_` at `0x1400044B4`
- [acrt__GetStringTypeA.md](acrt__GetStringTypeA.md) — `acrt::GetStringTypeA` at `0x140004E74`
- [acrt__LCMapStringA_stat.md](acrt__LCMapStringA_stat.md) — `LCMapStringA_stat` at `0x1400055C4`
- [_realloc_base.md](_realloc_base.md) — `_realloc_base` at `0x140005CA0`
- [malloc.md](malloc.md) — `malloc` at `0x14000B430`

</details>

## Low p-code

- **Original instructions:** `29`
- **P-code instructions (operations):** `126`

<details>
<summary>Expand low p-code</summary>

### `0x140004DE0` `PUSH RBX`

```text
unique_4F900:8 = COPY(RBX)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140004DE2` `SUB RSP,0x20`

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

### `0x140004DE6` `MOV RBX,RCX`

```text
RBX = COPY(RCX)
```

### `0x140004DE9` `CMP RCX,-0x20`

```text
unique_78E00:8 = COPY(RCX)
CF = INT_LESS(unique_78E00:8, 0xFFFFFFFFFFFFFFE0:8)
OF = INT_SBORROW(unique_78E00:8, 0xFFFFFFFFFFFFFFE0:8)
unique_79000:8 = INT_SUB(unique_78E00:8, 0xFFFFFFFFFFFFFFE0:8)
SF = INT_SLESS(unique_79000:8, 0x0:8)
ZF = INT_EQUAL(unique_79000:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79000:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004DED` `JA 0x140004e2b`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x140004E2B]:8, unique_25400:1)
```

### `0x140004DEF` `TEST RCX,RCX`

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

### `0x140004DF2` `MOV EAX,0x1`

```text
RAX = COPY(0x1:8)
```

### `0x140004DF7` `CMOVZ RBX,RAX`

```text
unique_77200:8 = COPY(RAX)
unique_77300:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140004DFB]:8, unique_77300:1)
RBX = COPY(unique_77200:8)
```

### `0x140004DFB` `JMP 0x140004e12`

```text
BRANCH(ram[0x140004E12]:8)
```

### `0x140004DFD` `CALL 0x1400054e0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004E02:8)
CALL(ram[0x1400054E0]:8)
```

### `0x140004E02` `TEST EAX,EAX`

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

### `0x140004E04` `JZ 0x140004e2b`

```text
CBRANCH(ram[0x140004E2B]:8, ZF)
```

### `0x140004E06` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x140004E09` `CALL 0x1400053e0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004E0E:8)
CALL(ram[0x1400053E0]:8)
```

### `0x140004E0E` `TEST EAX,EAX`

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

### `0x140004E10` `JZ 0x140004e2b`

```text
CBRANCH(ram[0x140004E2B]:8, ZF)
```

### `0x140004E12` `MOV RCX,qword ptr [0x140019af8]`

```text
RCX = COPY(ram[0x140019AF8]:8)
```

### `0x140004E19` `MOV R8,RBX`

```text
R8 = COPY(RBX)
```

### `0x140004E1C` `XOR EDX,EDX`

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

### `0x140004E1E` `CALL qword ptr [0x14000e0c0]`

```text
unique_75000:8 = COPY(ram[0x14000E0C0]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004E24:8)
CALLIND(unique_75000:8)
```

### `0x140004E24` `TEST RAX,RAX`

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

### `0x140004E27` `JZ 0x140004dfd`

```text
CBRANCH(ram[0x140004DFD]:8, ZF)
```

### `0x140004E29` `JMP 0x140004e38`

```text
BRANCH(ram[0x140004E38]:8)
```

### `0x140004E2B` `CALL 0x140002bbc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004E30:8)
CALL(ram[0x140002BBC]:8)
```

### `0x140004E30` `MOV dword ptr [RAX],0xc`

```text
unique_D400:4 = COPY(0xC:4)
STORE(ram, RAX, unique_D400:4)
```

### `0x140004E36` `XOR EAX,EAX`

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

### `0x140004E38` `ADD RSP,0x20`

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

### `0x140004E3C` `POP RBX`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBX = COPY(unique_A7200:8)
```

### `0x140004E3D` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | `PdbVoidPointer` |
| Parameter `param_1` | [`uint8`](types/uint8.md) |

## Decompiled C

```c
#include "functions/FUN_140004DE0/FUN_140004DE0.h"
#include "types/builtins.h"
#include "functions/FUN_140002BBC/FUN_140002BBC.h"
#include "functions/FUN_1400053E0/FUN_1400053E0.h"
#include "functions/FUN_1400054E0/FUN_1400054E0.h"
#include "globals/data/acrt/default.h"


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

extern "C" void_t* __cdecl _malloc_base(uint8 param_1)

{
  int4 iVar1;
  void_t* pvVar2;
  int4* piVar3;

  if (param_1 < 0xffffffffffffffe1) {
    if (param_1 == 0) {
      param_1 = 1;
    }
    do {
      pvVar2 = (void_t*)__imp_HeapAlloc(acrt::heap,0,param_1);
      if (pvVar2 != 0) {
        return pvVar2;
      }
      iVar1 = _query_new_mode();
    } while ((iVar1 != 0) && (iVar1 = _callnewh(param_1), iVar1 != 0));
  }
  piVar3 = _errno();
  *piVar3 = 0xc;
  return 0;
}
```
