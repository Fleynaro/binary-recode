# Function `_FindPESection` at `0x14000B2C0`

## Function information

- **Entry address:** `0x14000B2C0`
- **Name:** `_FindPESection`
- **Namespace:** `Global`
- **Signature:** `::IMAGE::SECTION_HEADER* __cdecl _FindPESection(uint1* param_1, uint8 param_2)`
- **Body ranges:** `0x14000B2C0-0x14000B303`
- **Body address count:** `68`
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

- [_IsNonwritableInCurrentImage.md](_IsNonwritableInCurrentImage.md) — `_IsNonwritableInCurrentImage` at `0x14000B310`

</details>

## Low p-code

- **Original instructions:** `23`
- **P-code instructions (operations):** `141`

<details>
<summary>Expand low p-code</summary>

### `0x14000B2C0` `MOVSXD R8,dword ptr [RCX + 0x3c]`

```text
unique_8F00:8 = INT_ADD(RCX, 0x3C:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
R8 = INT_SEXT(unique_23D00:4)
```

### `0x14000B2C4` `XOR R9D,R9D`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R9D = INT_XOR(R9D, R9D)
R9 = INT_ZEXT(R9D)
SF = INT_SLESS(R9D, 0x0:4)
ZF = INT_EQUAL(R9D, 0x0:4)
unique_58300:4 = INT_AND(R9D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B2C7` `ADD R8,RCX`

```text
CF = INT_CARRY(R8, RCX)
OF = INT_SCARRY(R8, RCX)
R8 = INT_ADD(R8, RCX)
SF = INT_SLESS(R8, 0x0:8)
ZF = INT_EQUAL(R8, 0x0:8)
unique_58300:8 = INT_AND(R8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B2CA` `MOV R10,RDX`

```text
R10 = COPY(RDX)
```

### `0x14000B2CD` `MOVZX EAX,word ptr [R8 + 0x14]`

```text
unique_8F00:8 = INT_ADD(R8, 0x14:8)
unique_23C00:2 = LOAD(ram, unique_8F00:8)
EAX = INT_ZEXT(unique_23C00:2)
RAX = INT_ZEXT(EAX)
```

### `0x14000B2D2` `MOVZX R11D,word ptr [R8 + 0x6]`

```text
unique_8F00:8 = INT_ADD(R8, 0x6:8)
unique_23C00:2 = LOAD(ram, unique_8F00:8)
R11D = INT_ZEXT(unique_23C00:2)
R11 = INT_ZEXT(R11D)
```

### `0x14000B2D7` `ADD RAX,0x18`

```text
CF = INT_CARRY(RAX, 0x18:8)
OF = INT_SCARRY(RAX, 0x18:8)
RAX = INT_ADD(RAX, 0x18:8)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B2DB` `ADD RAX,R8`

```text
CF = INT_CARRY(RAX, R8)
OF = INT_SCARRY(RAX, R8)
RAX = INT_ADD(RAX, R8)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B2DE` `TEST R11D,R11D`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3300:4 = INT_AND(R11D, R11D)
SF = INT_SLESS(unique_D3300:4, 0x0:4)
ZF = INT_EQUAL(unique_D3300:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D3300:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B2E1` `JZ 0x14000b301`

```text
CBRANCH(ram[0x14000B301]:8, ZF)
```

### `0x14000B2E3` `MOV EDX,dword ptr [RAX + 0xc]`

```text
unique_8F00:8 = INT_ADD(RAX, 0xC:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EDX = COPY(unique_23D00:4)
RDX = INT_ZEXT(EDX)
```

### `0x14000B2E6` `CMP R10,RDX`

```text
unique_7A900:8 = COPY(RDX)
CF = INT_LESS(R10, unique_7A900:8)
OF = INT_SBORROW(R10, unique_7A900:8)
unique_7AB00:8 = INT_SUB(R10, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B2E9` `JC 0x14000b2f5`

```text
CBRANCH(ram[0x14000B2F5]:8, CF)
```

### `0x14000B2EB` `MOV ECX,dword ptr [RAX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x8:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x14000B2EE` `ADD ECX,EDX`

```text
CF = INT_CARRY(ECX, EDX)
OF = INT_SCARRY(ECX, EDX)
ECX = INT_ADD(ECX, EDX)
RCX = INT_ZEXT(ECX)
SF = INT_SLESS(ECX, 0x0:4)
ZF = INT_EQUAL(ECX, 0x0:4)
unique_58300:4 = INT_AND(ECX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B2F0` `CMP R10,RCX`

```text
unique_7A900:8 = COPY(RCX)
CF = INT_LESS(R10, unique_7A900:8)
OF = INT_SBORROW(R10, unique_7A900:8)
unique_7AB00:8 = INT_SUB(R10, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B2F3` `JC 0x14000b303`

```text
CBRANCH(ram[0x14000B303]:8, CF)
```

### `0x14000B2F5` `INC R9D`

```text
OF = INT_SCARRY(R9D, 0x1:4)
R9D = INT_ADD(R9D, 0x1:4)
R9 = INT_ZEXT(R9D)
SF = INT_SLESS(R9D, 0x0:4)
ZF = INT_EQUAL(R9D, 0x0:4)
unique_58300:4 = INT_AND(R9D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B2F8` `ADD RAX,0x28`

```text
CF = INT_CARRY(RAX, 0x28:8)
OF = INT_SCARRY(RAX, 0x28:8)
RAX = INT_ADD(RAX, 0x28:8)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B2FC` `CMP R9D,R11D`

```text
unique_7A300:4 = COPY(R11D)
CF = INT_LESS(R9D, unique_7A300:4)
OF = INT_SBORROW(R9D, unique_7A300:4)
unique_7A500:4 = INT_SUB(R9D, unique_7A300:4)
SF = INT_SLESS(unique_7A500:4, 0x0:4)
ZF = INT_EQUAL(unique_7A500:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A500:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B2FF` `JC 0x14000b2e3`

```text
CBRANCH(ram[0x14000B2E3]:8, CF)
```

### `0x14000B301` `XOR EAX,EAX`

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

### `0x14000B303` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | `PdbFunctionType_10165` |
| Parameter `param_1` | `PdbSimplePointer_3` |
| Parameter `param_2` | [`uint8`](types/uint8.md) |

## Decompiled C

```c
#include "functions/FUN_14000B2C0/FUN_14000B2C0.h"
#include "types/builtins.h"
#include "types/pdb/IMAGE/IMAGE.h"


::IMAGE::SECTION_HEADER* __cdecl _FindPESection(uint1* param_1, uint8 param_2)

{
  IMAGE::SECTION_HEADER* pIVar1;
  uint4 uVar2;
  int4 iVar3;

  iVar3 = *(int4 *)(param_1 + 0x3c);
  uVar2 = 0;
  pIVar1 = (IMAGE::SECTION_HEADER*)
           (param_1 + (uint8)*(uint2 *)(param_1 + (int8)iVar3 + 0x14) + 0x18 + (int8)iVar3);
  if (*(uint2 *)(param_1 + (int8)iVar3 + 6) != 0) {
    do {
      if ((pIVar1->VirtualAddress <= param_2) &&
         (param_2 < *(int4 *)&pIVar1->field_0x8 + pIVar1->VirtualAddress)) {
        return pIVar1;
      }
      uVar2 = uVar2 + 1;
      pIVar1 = pIVar1 + 1;
    } while (uVar2 < *(uint2 *)(param_1 + (int8)iVar3 + 6));
  }
  return 0;
}
```
