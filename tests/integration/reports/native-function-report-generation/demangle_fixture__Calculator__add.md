# Function `demangle_fixture::Calculator::add` at `0x140001070`

## Function information

- **Entry address:** `0x140001070`
- **Name:** `demangle_fixture::Calculator::add`
- **Namespace:** `demangle_fixture::Calculator`
- **Signature:** `int4 __thiscall add(::demangle_fixture::Calculator_* this, int4 param_1, int4 param_2)`
- **Body ranges:** `0x140001070-0x140001080`
- **Body address count:** `17`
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
- **P-code instructions (operations):** `10`

<details>
<summary>Expand low p-code</summary>

### `0x140001070` `LEA EAX,[RDX + R8*0x1]`

```text
unique_9300:8 = INT_MULT(R8, 0x1:8)
unique_9500:8 = INT_ADD(RDX, unique_9300:8)
EAX = SUBPIECE(unique_9500:8, 0x0:4)
RAX = INT_ZEXT(EAX)
```

### `0x140001074` `MOV dword ptr [0x140019ac4],EAX`

```text
ram[0x140019AC4]:4 = COPY(EAX)
```

### `0x14000107A` `MOV EAX,dword ptr [0x140019ac4]`

```text
EAX = COPY(ram[0x140019AC4]:4)
RAX = INT_ZEXT(EAX)
```

### `0x140001080` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1`<br>Parameter `param_2`<br>Return type | [`int4`](types/int4.md) |
| Parameter `this` | `PdbSignaturePointer` |

## Decompiled C

```c
#include "functions/FUN_140001070/FUN_140001070.h"
#include "types/builtins.h"
#include "types/pdb/demangle_fixture/demangle_fixture.h"
#include "globals/data/engine/default.h"


int4 __thiscall demangle_fixture::Calculator::add(::demangle_fixture::Calculator_* this_, int4 param_1, int4 param_2)

{
  engine::state = param_1 + param_2;
  return param_1 + param_2;
}
```
