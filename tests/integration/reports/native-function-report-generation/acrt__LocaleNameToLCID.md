# Function `acrt::LocaleNameToLCID` at `0x140003ED4`

## Function information

- **Entry address:** `0x140003ED4`
- **Name:** `acrt::LocaleNameToLCID`
- **Namespace:** `acrt`
- **Signature:** `uint4 __cdecl LocaleNameToLCID(wchar_t* param_1, uint4 param_2)`
- **Body ranges:** `0x140003ED4-0x140003F35`
- **Body address count:** `98`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `3`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [try_get_function_slow.md](try_get_function_slow.md) — `try_get_function_slow` at `0x140003BAC`
- [acrt__DownlevelLocaleNameToLCID.md](acrt__DownlevelLocaleNameToLCID.md) — `DownlevelLocaleNameToLCID` at `0x14000551C`
- [guard__dispatch_icall.md](guard__dispatch_icall.md) — `dispatch_icall` at `0x14000D730`

### Calling functions

- [acrt__LCMapStringEx.md](acrt__LCMapStringEx.md) — `acrt::LCMapStringEx` at `0x140003DE0`

</details>

## Low p-code

- **Original instructions:** `27`
- **P-code instructions (operations):** `90`

<details>
<summary>Expand low p-code</summary>

### `0x140003ED4` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140003ED9` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140003EDA` `SUB RSP,0x20`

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

### `0x140003EDE` `MOV RAX,qword ptr [0x14001c0a0]`

```text
RAX = COPY(ram[0x14001C0A0]:8)
```

### `0x140003EE5` `MOV EDI,EDX`

```text
EDI = COPY(EDX)
RDI = INT_ZEXT(EDI)
```

### `0x140003EE7` `MOV RBX,RCX`

```text
RBX = COPY(RCX)
```

### `0x140003EEA` `CMP RAX,-0x1`

```text
unique_78E00:8 = COPY(RAX)
CF = INT_LESS(unique_78E00:8, 0xFFFFFFFFFFFFFFFF:8)
OF = INT_SBORROW(unique_78E00:8, 0xFFFFFFFFFFFFFFFF:8)
unique_79000:8 = INT_SUB(unique_78E00:8, 0xFFFFFFFFFFFFFFFF:8)
SF = INT_SLESS(unique_79000:8, 0x0:8)
ZF = INT_EQUAL(unique_79000:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79000:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140003EEE` `JZ 0x140003f23`

```text
CBRANCH(ram[0x140003F23]:8, ZF)
```

### `0x140003EF0` `TEST RAX,RAX`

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

### `0x140003EF3` `JNZ 0x140003f17`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140003F17]:8, unique_24F00:1)
```

### `0x140003EF5` `LEA R9,[0x14000f318]`

```text
R9 = COPY(0x14000F318:8)
```

### `0x140003EFC` `LEA R8,[0x14000f310]`

```text
R8 = COPY(0x14000F310:8)
```

### `0x140003F03` `LEA RDX,[0x14000f318]`

```text
RDX = COPY(0x14000F318:8)
```

### `0x140003F0A` `LEA ECX,[RAX + 0x14]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x14:8)
ECX = SUBPIECE(unique_8F00:8, 0x0:4)
RCX = INT_ZEXT(ECX)
```

### `0x140003F0D` `CALL 0x140003bac`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140003F12:8)
CALL(ram[0x140003BAC]:8)
```

### `0x140003F12` `TEST RAX,RAX`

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

### `0x140003F15` `JZ 0x140003f23`

```text
CBRANCH(ram[0x140003F23]:8, ZF)
```

### `0x140003F17` `MOV EDX,EDI`

```text
EDX = COPY(EDI)
RDX = INT_ZEXT(EDX)
```

### `0x140003F19` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x140003F1C` `CALL 0x14000d730`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140003F21:8)
CALL(ram[0x14000D730]:8)
```

### `0x140003F21` `JMP 0x140003f2b`

```text
BRANCH(ram[0x140003F2B]:8)
```

### `0x140003F23` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x140003F26` `CALL 0x14000551c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140003F2B:8)
CALL(ram[0x14000551C]:8)
```

### `0x140003F2B` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x140003F30` `ADD RSP,0x20`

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

### `0x140003F34` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x140003F35` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1` | `PdbFunctionType_4254` |
| Parameter `param_2`<br>Return type | [`uint4`](types/uint4.md) |

## Decompiled C

```c
#include "functions/FUN_140003ED4/FUN_140003ED4.h"
#include "types/builtins.h"
#include "functions/FUN_140003BAC/FUN_140003BAC.h"
#include "functions/FUN_14000551C/FUN_14000551C.h"
#include "functions/FUN_14000D730/FUN_14000D730.h"
#include "globals/fptable/_global/default.h"

namespace acrt {

/* WARNING: Function: dispatch_icall replaced with injection: guard_dispatch_icall */

uint4 __cdecl LocaleNameToLCID(wchar_t* param_1, uint4 param_2)

{
  uint4 uVar1;
  code *pcVar2;

  if ((function_pointers_2[0x14] == (void_t*)0xffffffffffffffff) ||
     ((pcVar2 = reinterpret_cast<code *>(function_pointers_2[0x14]), function_pointers_2[0x14] == 0
      && (pcVar2 = (code *)try_get_function_slow
                                     (0x14,"LocaleNameToLCID",0x14000f310,"LocaleNameToLCID"),
         pcVar2 == 0)))) {
    uVar1 = acrt::DownlevelLocaleNameToLCID(param_1);
  }
  else {
    uVar1 = (*::re::unverified_call_target(reinterpret_cast<uint4 (*)(wchar_t*,uint4)>(pcVar2)))
                      (param_1,param_2);
  }
  return uVar1;
}
} // namespace acrt
```
