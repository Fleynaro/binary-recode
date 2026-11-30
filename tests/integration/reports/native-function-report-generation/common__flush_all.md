# Function `common::flush_all_` at `0x14000BE3C`

## Function information

- **Entry address:** `0x14000BE3C`
- **Name:** `common::flush_all_`
- **Namespace:** `common`
- **Signature:** `int4 __cdecl flush_all_(bool param_1)`
- **Body ranges:** `0x14000BE3C-0x14000BE98`
- **Body address count:** `93`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `2`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [crt__seh_guarded_call_void__operator_lambda_886d6c58226a84441f68b9f2b8217b83_lambda_ab61a845afdef5b7c387490eaf3616ee___l__502652DA6186CC96.md](crt__seh_guarded_call_void__operator_lambda_886d6c58226a84441f68b9f2b8217b83_lambda_ab61a845afdef5b7c387490eaf3616ee___l__502652DA6186CC96.md) — `crt::seh_guarded_call_void::operator_lambda_886d6c58226a84441f68b9f2b8217b83_lambda_ab61a845afdef5b7c387490eaf3616ee___lambda_f7f22ab5edc0698d5f6905b0d3f44752__` at `0x14000BD58`

### Calling functions

- [_fflush_nolock.md](_fflush_nolock.md) — `_fflush_nolock` at `0x14000BF28`
- [_flushall.md](_flushall.md) — `_flushall` at `0x14000BFFC`

</details>

## Low p-code

- **Original instructions:** `26`
- **P-code instructions (operations):** `119`

<details>
<summary>Expand low p-code</summary>

### `0x14000BE3C` `MOV byte ptr [RSP + 0x8],CL`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D200:1 = COPY(CL)
STORE(ram, unique_9D00:8, unique_D200:1)
```

### `0x14000BE40` `PUSH RBP`

```text
unique_4F900:8 = COPY(RBP)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000BE41` `MOV RBP,RSP`

```text
RBP = COPY(RSP)
```

### `0x14000BE44` `SUB RSP,0x40`

```text
CF = INT_LESS(RSP, 0x40:8)
OF = INT_SBORROW(RSP, 0x40:8)
RSP = INT_SUB(RSP, 0x40:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000BE48` `AND dword ptr [RBP + 0x28],0x0`

```text
unique_8F00:8 = INT_ADD(RBP, 0x28:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_D400:4 = INT_AND(unique_D400:4, 0x0:4)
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

### `0x14000BE4C` `LEA RAX,[RBP + 0x28]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x28:8)
RAX = COPY(unique_8F00:8)
```

### `0x14000BE50` `AND dword ptr [RBP + 0x20],0x0`

```text
unique_8F00:8 = INT_ADD(RBP, 0x20:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_D400:4 = INT_AND(unique_D400:4, 0x0:4)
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

### `0x14000BE54` `LEA R9,[RBP + -0x20]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFE0:8)
R9 = COPY(unique_8F00:8)
```

### `0x14000BE58` `MOV qword ptr [RBP + -0x18],RAX`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFE8:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000BE5C` `LEA R8,[RBP + -0x18]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFE8:8)
R8 = COPY(unique_8F00:8)
```

### `0x14000BE60` `LEA RAX,[RBP + 0x10]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x10:8)
RAX = COPY(unique_8F00:8)
```

### `0x14000BE64` `MOV qword ptr [RBP + -0x10],RAX`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFF0:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000BE68` `LEA RDX,[RBP + -0x1c]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFE4:8)
RDX = COPY(unique_8F00:8)
```

### `0x14000BE6C` `LEA RAX,[RBP + 0x20]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x20:8)
RAX = COPY(unique_8F00:8)
```

### `0x14000BE70` `MOV qword ptr [RBP + -0x8],RAX`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFF8:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000BE74` `LEA RCX,[RBP + 0x18]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x18:8)
RCX = COPY(unique_8F00:8)
```

### `0x14000BE78` `MOV EAX,0x8`

```text
RAX = COPY(0x8:8)
```

### `0x14000BE7D` `MOV dword ptr [RBP + -0x20],EAX`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFE0:8)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000BE80` `MOV dword ptr [RBP + -0x1c],EAX`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFE4:8)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000BE83` `CALL 0x14000bd58`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000BE88:8)
CALL(ram[0x14000BD58]:8)
```

### `0x14000BE88` `CMP byte ptr [RBP + 0x10],0x0`

```text
unique_8F00:8 = INT_ADD(RBP, 0x10:8)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
unique_77C00:1 = COPY(unique_23B00:1)
CF = INT_LESS(unique_77C00:1, 0x0:1)
OF = INT_SBORROW(unique_77C00:1, 0x0:1)
unique_77E00:1 = INT_SUB(unique_77C00:1, 0x0:1)
SF = INT_SLESS(unique_77E00:1, 0x0:1)
ZF = INT_EQUAL(unique_77E00:1, 0x0:1)
unique_58300:1 = INT_AND(unique_77E00:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000BE8C` `MOV EAX,dword ptr [RBP + 0x20]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x20:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000BE8F` `CMOVNZ EAX,dword ptr [RBP + 0x28]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x28:8)
unique_24F00:1 = BOOL_NEGATE(ZF)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
unique_77000:4 = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
unique_77100:1 = BOOL_NEGATE(unique_24F00:1)
CBRANCH(ram[0x14000BE93]:8, unique_77100:1)
EAX = COPY(unique_77000:4)
```

### `0x14000BE93` `ADD RSP,0x40`

```text
CF = INT_CARRY(RSP, 0x40:8)
OF = INT_SCARRY(RSP, 0x40:8)
RSP = INT_ADD(RSP, 0x40:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000BE97` `POP RBP`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBP = COPY(unique_A7200:8)
```

### `0x14000BE98` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | [`int4`](types/int4.md) |
| Parameter `param_1` | [`bool`](types/bool.md) |

## Decompiled C

```c
#include "functions/FUN_14000BE3C/FUN_14000BE3C.h"
#include "types/builtins.h"
#include "functions/FUN_14000BD58/FUN_14000BD58.h"

namespace common {

int4 __cdecl flush_all_(bool param_1)

{
  bool local_res8 [8];
  crt::seh_guarded_call_void_ local_res10 [8];
  int4 local_res18 [2];
  int4 local_res20 [2];
  acrt::lock_and_call::__l2::_lambda_f7f22ab5edc0698d5f6905b0d3f44752 local_28;
  acrt::lock_and_call::__l2::_lambda_886d6c58226a84441f68b9f2b8217b83 local_24;
  common::flush_all::__l2::_lambda_ab61a845afdef5b7c387490eaf3616ee cStack_20;

  local_res20[0] = 0;
  cStack_20.count = local_res20;
  local_res18[0] = 0;
  cStack_20.flush_read_mode_streams = local_res8;
  cStack_20.error = local_res18;
  local_28.lock_id = ::acrt::lock_id::__acrt_stdio_index_lock;
  local_24.lock_id = ::acrt::lock_id::__acrt_stdio_index_lock;
  local_res8[0] = param_1;
  crt::seh_guarded_call_void::operator_lambda_886d6c58226a84441f68b9f2b8217b83_lambda_ab61a845afdef5b7c387490eaf3616ee___lambda_f7f22ab5edc0698d5f6905b0d3f44752__
            (local_res10,&local_24,&cStack_20,&local_28);
  if (local_res8[0] != false) {
    local_res18[0] = local_res20[0];
  }
  return local_res18[0];
}
} // namespace common
```
