# Function `snapshot::global_write_helper` at `0x1400015D0`

## Function information

- **Entry address:** `0x1400015D0`
- **Name:** `snapshot::global_write_helper`
- **Namespace:** `snapshot`
- **Signature:** `uint4 __cdecl global_write_helper(uint4 param_1)`
- **Body ranges:** `0x1400015D0-0x1400015E6`
- **Body address count:** `23`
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

- [snapshot__global_write_caller.md](snapshot__global_write_caller.md) — `snapshot::global_write_caller` at `0x1400015F0`

</details>

## Low p-code

- **Original instructions:** `6`
- **P-code instructions (operations):** `35`

<details>
<summary>Expand low p-code</summary>

### `0x1400015D0` `IMUL EAX,ECX,0xd`

```text
unique_93A00:8 = INT_SEXT(ECX)
unique_93B00:8 = INT_SEXT(0xD:4)
unique_93D00:8 = INT_MULT(unique_93A00:8, unique_93B00:8)
EAX = SUBPIECE(unique_93D00:8, 0x0:4)
unique_94000:4 = SUBPIECE(unique_93D00:8, 0x4:4)
unique_5A200:8 = INT_SEXT(EAX)
CF = INT_NOTEQUAL(unique_5A200:8, unique_93D00:8)
OF = COPY(CF)
RAX = INT_ZEXT(EAX)
```

### `0x1400015D3` `XOR ECX,0x11223344`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
ECX = INT_XOR(ECX, 0x11223344:4)
RCX = INT_ZEXT(ECX)
SF = INT_SLESS(ECX, 0x0:4)
ZF = INT_EQUAL(ECX, 0x0:4)
unique_58300:4 = INT_AND(ECX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400015D9` `ADD EAX,0x5a5a5a5a`

```text
CF = INT_CARRY(EAX, 0x5A5A5A5A:4)
OF = INT_SCARRY(EAX, 0x5A5A5A5A:4)
EAX = INT_ADD(EAX, 0x5A5A5A5A:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400015DE` `MOV dword ptr [0x140019ac8],EAX`

```text
ram[0x140019AC8]:4 = COPY(EAX)
```

### `0x1400015E4` `MOV EAX,ECX`

```text
EAX = COPY(ECX)
RAX = INT_ZEXT(EAX)
```

### `0x1400015E6` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1`<br>Return type | [`uint4`](types/uint4.md) |

## Decompiled C

```c
#include "functions/FUN_1400015D0/FUN_1400015D0.h"
#include "types/builtins.h"
#include "globals/data/snapshot/output/default.h"

namespace snapshot {

uint4 __cdecl global_write_helper(uint4 param_1)

{
  output::only_global = param_1 * 0xd + 0x5a5a5a5a;
  return param_1 ^ 0x11223344;
}
} // namespace snapshot
```
