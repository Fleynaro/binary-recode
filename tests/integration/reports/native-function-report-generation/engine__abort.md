# Function `engine::abort` at `0x140001340`

## Function information

- **Entry address:** `0x140001340`
- **Name:** `engine::abort`
- **Namespace:** `engine`
- **Signature:** `void_t __cdecl abort(void)`
- **Body ranges:** `0x140001340-0x140001354`
- **Body address count:** `21`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `true`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `0`
- **Calling functions:** `3`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- None

### Calling functions

- [abort_path_one.md](abort_path_one.md) — `abort_path_one` at `0x140001360`
- [abort_path_two.md](abort_path_two.md) — `abort_path_two` at `0x140001390`
- [abort_path_three.md](abort_path_three.md) — `abort_path_three` at `0x1400013C0`

</details>

## Low p-code

- **Original instructions:** `5`
- **P-code instructions (operations):** `14`

<details>
<summary>Expand low p-code</summary>

### `0x140001340` `NOP`

```text
<instruction has no p-code operations>
```

### `0x140001342` `MOV EAX,dword ptr [0x140019ac4]`

```text
EAX = COPY(ram[0x140019AC4]:4)
RAX = INT_ZEXT(EAX)
```

### `0x140001348` `XOR EAX,0xdeadbeef`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EAX = INT_XOR(EAX, 0xDEADBEEF:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000134D` `MOV dword ptr [0x140019ac4],EAX`

```text
ram[0x140019AC4]:4 = COPY(EAX)
```

### `0x140001353` `JMP 0x140001342`

```text
BRANCH(ram[0x140001342]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_140001340/FUN_140001340.h"
#include "types/builtins.h"

namespace engine {

[[noreturn]] void_t __cdecl abort(void)

{
  do {
                    /* WARNING: Do nothing block with infinite loop */
  } while( true );
}
} // namespace engine
```
