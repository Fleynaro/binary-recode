# Function `crt::seh_guarded_call_void____cdecl_int::operator_lambda_450d765d439847d4c735a33c368b5fc0_lambda_44731a7d0e6d81c3e6aa82d741081786___lambda_601a2a7da3b7a96e9554ac7215c4b07c__` at `0x140003414`

## Function information

- **Entry address:** `0x140003414`
- **Name:** `crt::seh_guarded_call_void____cdecl_int::operator_lambda_450d765d439847d4c735a33c368b5fc0_lambda_44731a7d0e6d81c3e6aa82d741081786___lambda_601a2a7da3b7a96e9554ac7215c4b07c__`
- **Namespace:** `crt::seh_guarded_call_void____cdecl_int`
- **Signature:** `uint8 operator_lambda_450d765d439847d4c735a33c368b5fc0_lambda_44731a7d0e6d81c3e6aa82d741081786___lambda_601a2a7da3b7a96e9554ac7215c4b07c__(::undefined8 param_1, acrt::lock_id* param_2, ::undefined8 param_3, acrt::lock_id* param_4)`
- **Body ranges:** `0x140003414-0x14000345B`
- **Body address count:** `72`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `unknown`

## Call relationships

- **Called functions:** `2`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [acrt__lock.md](acrt__lock.md) — `lock` at `0x140003B74`
- [acrt__unlock.md](acrt__unlock.md) — `unlock` at `0x140003B90`

### Calling functions

- [acrt__get_sigabrt_handler.md](acrt__get_sigabrt_handler.md) — `acrt::get_sigabrt_handler_` at `0x14000345C`

</details>

## Low p-code

- **Original instructions:** `21`
- **P-code instructions (operations):** `97`

<details>
<summary>Expand low p-code</summary>

### `0x140003414` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140003419` `MOV qword ptr [RSP + 0x20],R9`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(R9)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000341E` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000341F` `SUB RSP,0x20`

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

### `0x140003423` `MOV RDI,R9`

```text
RDI = COPY(R9)
```

### `0x140003426` `MOV ECX,dword ptr [RDX]`

```text
unique_23D00:4 = LOAD(ram, RDX)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x140003428` `CALL 0x140003b74`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000342D:8)
CALL(ram[0x140003B74]:8)
```

### `0x14000342D` `NOP`

```text
<instruction has no p-code operations>
```

### `0x14000342E` `MOV RAX,qword ptr [0x1400197e0]`

```text
RAX = COPY(ram[0x1400197E0]:8)
```

### `0x140003435` `MOV ECX,EAX`

```text
ECX = COPY(EAX)
RCX = INT_ZEXT(ECX)
```

### `0x140003437` `AND ECX,0x3f`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
ECX = INT_AND(ECX, 0x3F:4)
RCX = INT_ZEXT(ECX)
SF = INT_SLESS(ECX, 0x0:4)
ZF = INT_EQUAL(ECX, 0x0:4)
unique_58300:4 = INT_AND(ECX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000343A` `MOV RBX,qword ptr [0x140019b28]`

```text
RBX = COPY(ram[0x140019B28]:8)
```

### `0x140003441` `XOR RBX,RAX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
RBX = INT_XOR(RBX, RAX)
SF = INT_SLESS(RBX, 0x0:8)
ZF = INT_EQUAL(RBX, 0x0:8)
unique_58300:8 = INT_AND(RBX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140003444` `ROR RBX,CL`

```text
unique_BFA00:1 = INT_AND(CL, 0x3F:1)
unique_BFB00:8 = INT_RIGHT(RBX, unique_BFA00:1)
unique_BFC00:1 = INT_SUB(0x40:1, unique_BFA00:1)
unique_BFD00:8 = INT_LEFT(RBX, unique_BFC00:1)
RBX = INT_OR(unique_BFB00:8, unique_BFD00:8)
unique_5AB00:1 = INT_EQUAL(unique_BFA00:1, 0x0:1)
unique_5AC00:1 = INT_SLESS(RBX, 0x0:8)
unique_0:1 = COPY(unique_5AB00:1)
unique_100:1 = INT_MULT(unique_0:1, CF)
unique_200:1 = BOOL_NEGATE(unique_5AB00:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5AC00:1)
CF = INT_OR(unique_100:1, unique_400:1)
unique_5AD00:1 = INT_EQUAL(unique_BFA00:1, 0x1:1)
unique_5AE00:8 = INT_LEFT(RBX, 0x1:4)
unique_5AF00:1 = INT_SLESS(unique_5AE00:8, 0x0:8)
unique_5B000:1 = INT_XOR(CF, unique_5AF00:1)
unique_0:1 = COPY(unique_5AD00:1)
unique_100:1 = INT_MULT(unique_0:1, unique_5B000:1)
unique_200:1 = BOOL_NEGATE(unique_5AD00:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, OF)
OF = INT_OR(unique_100:1, unique_400:1)
```

### `0x140003447` `MOV ECX,dword ptr [RDI]`

```text
unique_23D00:4 = LOAD(ram, RDI)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x140003449` `CALL 0x140003b90`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000344E:8)
CALL(ram[0x140003B90]:8)
```

### `0x14000344E` `MOV RAX,RBX`

```text
RAX = COPY(RBX)
```

### `0x140003451` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x140003456` `ADD RSP,0x20`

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

### `0x14000345A` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x14000345B` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

No current types are assigned to this function.

## Decompiled C

```c
#include "functions/FUN_140003414/FUN_140003414.h"
#include "types/builtins.h"
#include "types/pdb/acrt/acrt.h"
#include "functions/FUN_140003B74/FUN_140003B74.h"
#include "functions/FUN_140003B90/FUN_140003B90.h"
#include "globals/data/_global/default.h"

namespace crt {
namespace seh_guarded_call_void____cdecl_int {

uint8 operator_lambda_450d765d439847d4c735a33c368b5fc0_lambda_44731a7d0e6d81c3e6aa82d741081786___lambda_601a2a7da3b7a96e9554ac7215c4b07c__(::undefined8 param_1, acrt::lock_id *param_2, ::undefined8 param_3, acrt::lock_id *param_4)

{
  uint1 uVar1;
  uint8 uVar2;

  acrt::lock(*param_2);
  uVar1 = (uint1)recode_global___security_cookie & 0x3f;
  uVar2 = abort_action ^ recode_global___security_cookie;
  acrt::unlock(*param_4);
  return uVar2 >> uVar1 | uVar2 << 0x40 - uVar1;
}
} // namespace seh_guarded_call_void____cdecl_int
} // namespace crt
```
