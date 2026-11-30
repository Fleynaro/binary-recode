# Function `acrt::FlsGetValue` at `0x140003DBC`

## Function information

- **Entry address:** `0x140003DBC`
- **Name:** `acrt::FlsGetValue`
- **Namespace:** `acrt`
- **Signature:** `void_t* __cdecl FlsGetValue(uint4 param_1)`
- **Body ranges:** `0x140003DBC-0x140003DC2`
- **Body address count:** `7`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `0`
- **Calling functions:** `3`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- None

### Calling functions

- [acrt__getptd_head.md](acrt__getptd_head.md) — `getptd_head` at `0x140002F44`
- [acrt__getptd_noexit.md](acrt__getptd_noexit.md) — `getptd_noexit` at `0x140002F88`
- [acrt__getptd_noexit_explicit.md](acrt__getptd_noexit_explicit.md) — `getptd_noexit_explicit` at `0x140003018`

</details>

## Low p-code

- **Original instructions:** `1`
- **P-code instructions (operations):** `1`

<details>
<summary>Expand low p-code</summary>

### `0x140003DBC` `JMP qword ptr [0x14000e0e0]`

```text
BRANCHIND(ram[0x14000E0E0]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | `PdbVoidPointer` |
| Parameter `param_1` | [`uint4`](types/uint4.md) |

## Decompiled C

```c
#include "functions/FUN_140003DBC/FUN_140003DBC.h"
#include "types/builtins.h"

namespace acrt {

void_t* __cdecl FlsGetValue(uint4 param_1)

{
  void_t* pvVar1;

  pvVar1 = ::FlsGetValue(param_1);
  return pvVar1;
}
} // namespace acrt
```
