# Function `demangle_fixture::Calculator::scale` at `0x140001090`

## Function information

- **Entry address:** `0x140001090`
- **Name:** `demangle_fixture::Calculator::scale`
- **Namespace:** `demangle_fixture::Calculator`
- **Signature:** `int4 __cdecl scale(int4 param_1)`
- **Body ranges:** `0x140001090-0x14000109F`
- **Body address count:** `16`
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

- [engine__tick.md](engine__tick.md) — `tick` at `0x1400018B0`

</details>

## Low p-code

- **Original instructions:** `4`
- **P-code instructions (operations):** `10`

<details>
<summary>Expand low p-code</summary>

### `0x140001090` `LEA EAX,[RCX + RCX*0x2]`

```text
unique_9300:8 = INT_MULT(RCX, 0x2:8)
unique_9500:8 = INT_ADD(RCX, unique_9300:8)
EAX = SUBPIECE(unique_9500:8, 0x0:4)
RAX = INT_ZEXT(EAX)
```

### `0x140001093` `MOV dword ptr [0x140019ac4],EAX`

```text
ram[0x140019AC4]:4 = COPY(EAX)
```

### `0x140001099` `MOV EAX,dword ptr [0x140019ac4]`

```text
EAX = COPY(ram[0x140019AC4]:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000109F` `RET`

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
#include "functions/FUN_140001090/FUN_140001090.h"
#include "types/builtins.h"
#include "globals/data/engine/default.h"

namespace demangle_fixture {
namespace Calculator {

int4 __cdecl scale(int4 param_1)

{
  engine::state = param_1 * 3;
  return param_1 * 3;
}
} // namespace Calculator
} // namespace demangle_fixture
```
