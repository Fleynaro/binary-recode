# Function `update_thread_multibyte_data_internal::__l1::fin0` at `0x14000D97F`

## Function information

- **Entry address:** `0x14000D97F`
- **Name:** `update_thread_multibyte_data_internal::__l1::fin0`
- **Namespace:** `update_thread_multibyte_data_internal::__l1`
- **Signature:** `void_t fin0(void)`
- **Body ranges:** `0x14000D97F-0x14000D996`
- **Body address count:** `24`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `unknown`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `0`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [acrt__unlock.md](acrt__unlock.md) — `unlock` at `0x140003B90`

### Calling functions

- None

</details>

## Low p-code

- **Original instructions:** `7`
- **P-code instructions (operations):** `28`

<details>
<summary>Expand low p-code</summary>

### `0x14000D97F` `PUSH RBP`

```text
unique_4F900:8 = COPY(RBP)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000D981` `SUB RSP,0x20`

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

### `0x14000D985` `MOV RBP,RDX`

```text
RBP = COPY(RDX)
```

### `0x14000D988` `MOV ECX,0x5`

```text
RCX = COPY(0x5:8)
```

### `0x14000D98D` `ADD RSP,0x20`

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

### `0x14000D991` `POP RBP`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBP = COPY(unique_A7200:8)
```

### `0x14000D992` `JMP 0x140003b90`

```text
BRANCH(ram[0x140003B90]:8)
```

</details>

## Types

No current types are assigned to this function.

## Decompiled C

```c
#include "functions/FUN_14000D97F/FUN_14000D97F.h"
#include "types/builtins.h"
#include "functions/FUN_140003B90/FUN_140003B90.h"

namespace update_thread_multibyte_data_internal {
namespace __l1 {

void_t fin0(void)

{
  acrt::unlock(::acrt::lock_id::__acrt_multibyte_cp_lock);
  return;
}
} // namespace __l1
} // namespace update_thread_multibyte_data_internal
```
