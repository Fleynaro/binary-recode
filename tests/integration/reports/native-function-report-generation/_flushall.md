# Function `_flushall` at `0x14000BFFC`

## Function information

- **Entry address:** `0x14000BFFC`
- **Name:** `_flushall`
- **Namespace:** `Global`
- **Signature:** `int4 __cdecl _flushall(void)`
- **Body ranges:** `0x14000BFFC-0x14000C002`
- **Body address count:** `7`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [common__flush_all.md](common__flush_all.md) — `common::flush_all_` at `0x14000BE3C`

### Calling functions

- [acrt__uninitialize_stdio.md](acrt__uninitialize_stdio.md) — `uninitialize_stdio` at `0x14000BB78`

</details>

## Low p-code

- **Original instructions:** `2`
- **P-code instructions (operations):** `2`

<details>
<summary>Expand low p-code</summary>

### `0x14000BFFC` `MOV CL,0x1`

```text
CL = COPY(0x1:1)
```

### `0x14000BFFE` `JMP 0x14000be3c`

```text
BRANCH(ram[0x14000BE3C]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | [`int4`](types/int4.md) |

## Decompiled C

```c
#include "functions/FUN_14000BFFC/FUN_14000BFFC.h"
#include "types/builtins.h"
#include "functions/FUN_14000BE3C/FUN_14000BE3C.h"


int4 __cdecl _flushall(void)

{
  int4 iVar1;

  iVar1 = common::flush_all_(true);
  return iVar1;
}
```
