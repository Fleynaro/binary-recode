# Function `engine::ScriptAsset::checksum` at `0x140002090`

## Function information

- **Entry address:** `0x140002090`
- **Name:** `engine::ScriptAsset::checksum`
- **Namespace:** `engine::ScriptAsset`
- **Signature:** `uint4 __thiscall checksum(::engine::ScriptAsset_* this, uint4 param_1)`
- **Body ranges:** `0x140002090-0x140002099`
- **Body address count:** `10`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__thiscall`

## Call relationships

- **Called functions:** `0`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- None

### Calling functions

- [engine__tick.md](engine__tick.md) — `tick` at `0x1400018B0`

</details>

## Low p-code

- **Original instructions:** `4`
- **P-code instructions (operations):** `36`

<details>
<summary>Expand low p-code</summary>

### `0x140002090` `IMUL EAX,dword ptr [RCX + 0x10],0x11`

```text
unique_8F00:8 = INT_ADD(RCX, 0x10:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
unique_93A00:8 = INT_SEXT(unique_23D00:4)
unique_93B00:8 = INT_SEXT(0x11:4)
unique_93D00:8 = INT_MULT(unique_93A00:8, unique_93B00:8)
EAX = SUBPIECE(unique_93D00:8, 0x0:4)
unique_94000:4 = SUBPIECE(unique_93D00:8, 0x4:4)
unique_5A200:8 = INT_SEXT(EAX)
CF = INT_NOTEQUAL(unique_5A200:8, unique_93D00:8)
OF = COPY(CF)
RAX = INT_ZEXT(EAX)
```

### `0x140002094` `XOR EDX,dword ptr [RCX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RCX, 0x8:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EDX = INT_XOR(EDX, unique_23D00:4)
RDX = INT_ZEXT(EDX)
SF = INT_SLESS(EDX, 0x0:4)
ZF = INT_EQUAL(EDX, 0x0:4)
unique_58300:4 = INT_AND(EDX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002097` `ADD EAX,EDX`

```text
CF = INT_CARRY(EAX, EDX)
OF = INT_SCARRY(EAX, EDX)
EAX = INT_ADD(EAX, EDX)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002099` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `this` | `PdbSignaturePointer_6` |
| Parameter `param_1`<br>Return type | [`uint4`](types/uint4.md) |

## Decompiled C

```c
#include "functions/FUN_140002090/FUN_140002090.h"
#include "types/builtins.h"
#include "types/pdb/engine/engine.h"


uint4 __thiscall engine::ScriptAsset::checksum(::engine::ScriptAsset_* this_, uint4 param_1)

{
  return this_->bytes * 0x11 + (param_1 ^ this_->id);
}
```
