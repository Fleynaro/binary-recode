# Function `update_entity` at `0x1400012B0`

## Function information

- **Entry address:** `0x1400012B0`
- **Name:** `update_entity`
- **Namespace:** `Global`
- **Signature:** `int4 __cdecl update_entity(::engine::Entity_* param_1, int4 param_2)`
- **Body ranges:** `0x1400012B0-0x1400012EA`
- **Body address count:** `59`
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

- [update_entity_pointer.md](update_entity_pointer.md) — `update_entity_pointer` at `0x140001300`

</details>

## Low p-code

- **Original instructions:** `19`
- **P-code instructions (operations):** `71`

<details>
<summary>Expand low p-code</summary>

### `0x1400012B0` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x1400012B5` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400012B6` `SUB RSP,0x20`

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

### `0x1400012BA` `MOV RAX,qword ptr [RCX]`

```text
unique_23E00:8 = LOAD(ram, RCX)
RAX = COPY(unique_23E00:8)
```

### `0x1400012BD` `MOV RBX,RCX`

```text
RBX = COPY(RCX)
```

### `0x1400012C0` `CALL qword ptr [RAX]`

```text
unique_23E00:8 = LOAD(ram, RAX)
unique_75000:8 = COPY(unique_23E00:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400012C2:8)
CALLIND(unique_75000:8)
```

### `0x1400012C2` `MOV RDX,qword ptr [RBX]`

```text
unique_23E00:8 = LOAD(ram, RBX)
RDX = COPY(unique_23E00:8)
```

### `0x1400012C5` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x1400012C8` `MOV EDI,EAX`

```text
EDI = COPY(EAX)
RDI = INT_ZEXT(EDI)
```

### `0x1400012CA` `CALL qword ptr [RDX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
unique_75000:8 = COPY(unique_23E00:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400012CD:8)
CALLIND(unique_75000:8)
```

### `0x1400012CD` `MOV EDX,dword ptr [0x140019ac4]`

```text
EDX = COPY(ram[0x140019AC4]:4)
RDX = INT_ZEXT(EDX)
```

### `0x1400012D3` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x1400012D8` `MOVSX ECX,byte ptr [RAX]`

```text
unique_23B00:1 = LOAD(ram, RAX)
ECX = INT_SEXT(unique_23B00:1)
RCX = INT_ZEXT(ECX)
```

### `0x1400012DB` `MOV EAX,EDI`

```text
EAX = COPY(EDI)
RAX = INT_ZEXT(EAX)
```

### `0x1400012DD` `XOR EDX,ECX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EDX = INT_XOR(EDX, ECX)
RDX = INT_ZEXT(EDX)
SF = INT_SLESS(EDX, 0x0:4)
ZF = INT_EQUAL(EDX, 0x0:4)
unique_58300:4 = INT_AND(EDX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400012DF` `MOV dword ptr [0x140019ac4],EDX`

```text
ram[0x140019AC4]:4 = COPY(EDX)
```

### `0x1400012E5` `ADD RSP,0x20`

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

### `0x1400012E9` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x1400012EA` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_2`<br>Return type | [`int4`](types/int4.md) |
| Parameter `param_1` | `PdbFunctionType_4168` |

## Decompiled C

```c
#include "functions/FUN_1400012B0/FUN_1400012B0.h"
#include "types/builtins.h"
#include "types/pdb/engine/engine.h"
#include "globals/data/engine/default.h"


int4 __cdecl update_entity(::engine::Entity_* param_1, int4 param_2)

{
  int4 iVar1;
  char *pcVar2;
  undefined4 in_RDX;

  iVar1 = (*::re::unverified_call_target
                      (reinterpret_cast<int4 (*)(engine::Entity_*,uint8)>
                                 ((code *)**(undefined8 **)param_1)))
                    (param_1,CONCAT44(in_RDX,param_2));
  pcVar2 = (char *)(*::re::unverified_call_target
                               (reinterpret_cast<undefined8 (*)(engine::Entity_*)>
                                          (*(code **)(*(int8 *)param_1 + 8))))(param_1);
  engine::state = engine::state ^ (int4)*pcVar2;
  return iVar1;
}
```
