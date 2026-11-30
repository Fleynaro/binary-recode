# Function `_exit` at `0x140003408`

## Function information

- **Entry address:** `0x140003408`
- **Name:** `_exit`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl _exit(int4 param_1)`
- **Body ranges:** `0x140003408-0x140003413`
- **Body address count:** `12`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `true`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `2`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [common__exit.md](common__exit.md) — `common::exit_` at `0x140003290`

### Calling functions

- [abort.md](abort.md) — `abort` at `0x140002C58`
- [raise.md](raise.md) — `raise` at `0x14000348C`

</details>

## Low p-code

- **Original instructions:** `3`
- **P-code instructions (operations):** `14`

<details>
<summary>Expand low p-code</summary>

### `0x140003408` `XOR R8D,R8D`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R8D = INT_XOR(R8D, R8D)
R8 = INT_ZEXT(R8D)
SF = INT_SLESS(R8D, 0x0:4)
ZF = INT_EQUAL(R8D, 0x0:4)
unique_58300:4 = INT_AND(R8D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000340B` `LEA EDX,[R8 + 0x2]`

```text
unique_8F00:8 = INT_ADD(R8, 0x2:8)
EDX = SUBPIECE(unique_8F00:8, 0x0:4)
RDX = INT_ZEXT(EDX)
```

### `0x14000340F` `JMP 0x140003290`

```text
BRANCH(ram[0x140003290]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1` | [`int4`](types/int4.md) |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_140003408/FUN_140003408.h"
#include "types/builtins.h"
#include "functions/FUN_140003290/FUN_140003290.h"


[[noreturn]] void_t __cdecl _exit(int4 param_1)

{
  common::exit_(param_1,::crt::exit_cleanup_mode::_crt_exit_no_cleanup,
                ::crt::exit_return_mode::_crt_exit_terminate_process);
  return;
}
```
