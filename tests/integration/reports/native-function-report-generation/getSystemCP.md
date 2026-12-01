# Function `getSystemCP` at `0x1400041A4`

## Function information

- **Entry address:** `0x1400041A4`
- **Name:** `getSystemCP`
- **Namespace:** `Global`
- **Signature:** `int4 __cdecl getSystemCP(int4 param_1)`
- **Body ranges:** `0x1400041A4-0x140004220`
- **Body address count:** `125`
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

- [_LocaleUpdate___LocaleUpdate.md](_LocaleUpdate___LocaleUpdate.md) — `_LocaleUpdate` at `0x140004108`

### Calling functions

- [setmbcp_internal.md](setmbcp_internal.md) — `setmbcp_internal_` at `0x1400044B4`
- [_setmbcp_nolock.md](_setmbcp_nolock.md) — `_setmbcp_nolock` at `0x140004858`

</details>

## Low p-code

- **Original instructions:** `31`
- **P-code instructions (operations):** `145`

<details>
<summary>Expand low p-code</summary>

### `0x1400041A4` `PUSH RBX`

```text
unique_4F900:8 = COPY(RBX)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400041A6` `SUB RSP,0x40`

```text
CF = INT_LESS(RSP, 0x40:8)
OF = INT_SBORROW(RSP, 0x40:8)
RSP = INT_SUB(RSP, 0x40:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400041AA` `MOV EBX,ECX`

```text
EBX = COPY(ECX)
RBX = INT_ZEXT(EBX)
```

### `0x1400041AC` `XOR EDX,EDX`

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

### `0x1400041AE` `LEA RCX,[RSP + 0x20]`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
RCX = COPY(unique_9D00:8)
```

### `0x1400041B3` `CALL 0x140004108`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400041B8:8)
CALL(ram[0x140004108]:8)
```

### `0x1400041B8` `AND dword ptr [0x140019e70],0x0`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
ram[0x140019E70]:4 = INT_AND(ram[0x140019E70]:4, 0x0:4)
SF = INT_SLESS(ram[0x140019E70]:4, 0x0:4)
ZF = INT_EQUAL(ram[0x140019E70]:4, 0x0:4)
unique_58300:4 = INT_AND(ram[0x140019E70]:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400041BF` `CMP EBX,-0x2`

```text
unique_78B00:4 = COPY(EBX)
CF = INT_LESS(unique_78B00:4, 0xFFFFFFFE:4)
OF = INT_SBORROW(unique_78B00:4, 0xFFFFFFFE:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0xFFFFFFFE:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400041C2` `JNZ 0x1400041d6`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x1400041D6]:8, unique_24F00:1)
```

### `0x1400041C4` `MOV dword ptr [0x140019e70],0x1`

```text
ram[0x140019E70]:4 = COPY(0x1:4)
```

### `0x1400041CE` `CALL qword ptr [0x14000e120]`

```text
unique_75000:8 = COPY(ram[0x14000E120]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400041D4:8)
CALLIND(unique_75000:8)
```

### `0x1400041D4` `JMP 0x1400041eb`

```text
BRANCH(ram[0x1400041EB]:8)
```

### `0x1400041D6` `CMP EBX,-0x3`

```text
unique_78B00:4 = COPY(EBX)
CF = INT_LESS(unique_78B00:4, 0xFFFFFFFD:4)
OF = INT_SBORROW(unique_78B00:4, 0xFFFFFFFD:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0xFFFFFFFD:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400041D9` `JNZ 0x1400041ef`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x1400041EF]:8, unique_24F00:1)
```

### `0x1400041DB` `MOV dword ptr [0x140019e70],0x1`

```text
ram[0x140019E70]:4 = COPY(0x1:4)
```

### `0x1400041E5` `CALL qword ptr [0x14000e118]`

```text
unique_75000:8 = COPY(ram[0x14000E118]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400041EB:8)
CALLIND(unique_75000:8)
```

### `0x1400041EB` `MOV EBX,EAX`

```text
EBX = COPY(EAX)
RBX = INT_ZEXT(EBX)
```

### `0x1400041ED` `JMP 0x140004206`

```text
BRANCH(ram[0x140004206]:8)
```

### `0x1400041EF` `CMP EBX,-0x4`

```text
unique_78B00:4 = COPY(EBX)
CF = INT_LESS(unique_78B00:4, 0xFFFFFFFC:4)
OF = INT_SBORROW(unique_78B00:4, 0xFFFFFFFC:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0xFFFFFFFC:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400041F2` `JNZ 0x140004206`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140004206]:8, unique_24F00:1)
```

### `0x1400041F4` `MOV RAX,qword ptr [RSP + 0x28]`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RAX = COPY(unique_23E00:8)
```

### `0x1400041F9` `MOV dword ptr [0x140019e70],0x1`

```text
ram[0x140019E70]:4 = COPY(0x1:4)
```

### `0x140004203` `MOV EBX,dword ptr [RAX + 0xc]`

```text
unique_8F00:8 = INT_ADD(RAX, 0xC:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EBX = COPY(unique_23D00:4)
RBX = INT_ZEXT(EBX)
```

### `0x140004206` `CMP byte ptr [RSP + 0x38],0x0`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_23B00:1 = LOAD(ram, unique_9D00:8)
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

### `0x14000420B` `JZ 0x140004219`

```text
CBRANCH(ram[0x140004219]:8, ZF)
```

### `0x14000420D` `MOV RCX,qword ptr [RSP + 0x20]`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RCX = COPY(unique_23E00:8)
```

### `0x140004212` `AND dword ptr [RCX + 0x3a8],0xfffffffd`

```text
unique_9100:8 = INT_ADD(RCX, 0x3A8:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D400:4 = LOAD(ram, unique_9100:8)
unique_D400:4 = INT_AND(unique_D400:4, 0xFFFFFFFD:4)
STORE(ram, unique_9100:8, unique_D400:4)
unique_D400:4 = LOAD(ram, unique_9100:8)
SF = INT_SLESS(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_9100:8)
ZF = INT_EQUAL(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_9100:8)
unique_58300:4 = INT_AND(unique_D400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004219` `MOV EAX,EBX`

```text
EAX = COPY(EBX)
RAX = INT_ZEXT(EAX)
```

### `0x14000421B` `ADD RSP,0x40`

```text
CF = INT_CARRY(RSP, 0x40:8)
OF = INT_SCARRY(RSP, 0x40:8)
RSP = INT_ADD(RSP, 0x40:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000421F` `POP RBX`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBX = COPY(unique_A7200:8)
```

### `0x140004220` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1`<br>Return type | [`int4`](types/int4.md) |

## Decompiled C

```c
#include "functions/FUN_1400041A4/FUN_1400041A4.h"
#include "types/builtins.h"
#include "types/pdb/crt/locale/locale.h"
#include "functions/FUN_140004108/FUN_140004108.h"
#include "globals/data/_global/default.h"


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int4 __cdecl getSystemCP(int4 param_1)

{
  _LocaleUpdate_ _Stack_28;

  LocaleUpdate_ns::_LocaleUpdate(&_Stack_28,static_cast<crt::locale::pointers*>(nullptr));
  fSystemSet = 0;
  if (param_1 == -2) {
    fSystemSet = 1;
    param_1 = __imp_GetOEMCP();
  }
  else if (param_1 == -3) {
    fSystemSet = 1;
    param_1 = __imp_GetACP();
  }
  else if (param_1 == -4) {
    fSystemSet = 1;
    param_1 = ((_Stack_28._locale_pointers.locinfo)->_public)._locale_lc_codepage;
  }
  if (_Stack_28._updated != false) {
    (_Stack_28._ptd)->_own_locale = (_Stack_28._ptd)->_own_locale & 0xfffffffd;
  }
  return param_1;
}
```
