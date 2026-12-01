# Function `acrt::stdio::free_stream` at `0x14000D510`

## Function information

- **Entry address:** `0x14000D510`
- **Name:** `acrt::stdio::free_stream`
- **Namespace:** `acrt::stdio`
- **Signature:** `void_t __cdecl free_stream(::crt::stdio_stream param_1)`
- **Body ranges:** `0x14000D510-0x14000D52B`
- **Body address count:** `28`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `0`
- **Calling functions:** `2`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- None

### Calling functions

- [_fclose_internal.md](_fclose_internal.md) — `_fclose_internal_` at `0x14000C230`
- [_fclose_nolock_internal.md](_fclose_nolock_internal.md) — `_fclose_nolock_internal` at `0x14000C2AC`

</details>

## Low p-code

- **Original instructions:** `9`
- **P-code instructions (operations):** `50`

<details>
<summary>Expand low p-code</summary>

### `0x14000D510` `OR dword ptr [RCX + 0x18],0xffffffff`

```text
unique_8F00:8 = INT_ADD(RCX, 0x18:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_D400:4 = INT_OR(unique_D400:4, 0xFFFFFFFF:4)
STORE(ram, unique_8F00:8, unique_D400:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
SF = INT_SLESS(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
ZF = INT_EQUAL(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_58300:4 = INT_AND(unique_D400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D514` `XOR EAX,EAX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EAX = INT_XOR(EAX, EAX)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D516` `MOV qword ptr [RCX],RAX`

```text
unique_D500:8 = COPY(RAX)
STORE(ram, RCX, unique_D500:8)
```

### `0x14000D519` `MOV qword ptr [RCX + 0x8],RAX`

```text
unique_8F00:8 = INT_ADD(RCX, 0x8:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000D51D` `MOV dword ptr [RCX + 0x10],EAX`

```text
unique_8F00:8 = INT_ADD(RCX, 0x10:8)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000D520` `MOV qword ptr [RCX + 0x1c],RAX`

```text
unique_8F00:8 = INT_ADD(RCX, 0x1C:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000D524` `MOV qword ptr [RCX + 0x28],RAX`

```text
unique_8F00:8 = INT_ADD(RCX, 0x28:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000D528` `XCHG dword ptr [RCX + 0x14],EAX`

```text
CALLOTHER(0x11:4)
unique_8F00:8 = INT_ADD(RCX, 0x14:8)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_19DB00:4 = COPY(unique_D400:4)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_8F00:8, unique_D400:4)
EAX = COPY(unique_19DB00:4)
CALLOTHER(0x12:4)
```

### `0x14000D52B` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1` | [`crt::stdio_stream`](types/stdio_stream.md) |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_14000D510/FUN_14000D510.h"
#include "types/builtins.h"
#include "types/pdb/crt/crt.h"

namespace acrt {
namespace stdio {

void_t __cdecl free_stream(::crt::stdio_stream param_1)

{
  (param_1._stream)->_file = -1;
  *(undefined8 *)param_1._stream = 0;
  (param_1._stream)->_base = 0;
  (param_1._stream)->_cnt = 0;
  (param_1._stream)->_charbuf = 0;
  (param_1._stream)->_bufsiz = 0;
  (param_1._stream)->_tmpfname = 0;
  LOCK();
  (param_1._stream)->_flags = 0;
  UNLOCK();
  return;
}
} // namespace stdio
} // namespace acrt
```
