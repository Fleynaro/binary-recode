# Function `acrt::AppPolicyGetProcessTerminationMethodInternal` at `0x140003D60`

## Function information

- **Entry address:** `0x140003D60`
- **Name:** `acrt::AppPolicyGetProcessTerminationMethodInternal`
- **Namespace:** `acrt`
- **Signature:** `int4 __cdecl AppPolicyGetProcessTerminationMethodInternal(::AppPolicyProcessTerminationMethod* param_1)`
- **Body ranges:** `0x140003D60-0x140003DBB`
- **Body address count:** `92`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `2`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [try_get_function_slow.md](try_get_function_slow.md) — `try_get_function_slow` at `0x140003BAC`
- [guard__dispatch_icall.md](guard__dispatch_icall.md) — `dispatch_icall` at `0x14000D730`

### Calling functions

- [acrt__get_process_end_policy.md](acrt__get_process_end_policy.md) — `get_process_end_policy_` at `0x1400053A4`

</details>

## Low p-code

- **Original instructions:** `24`
- **P-code instructions (operations):** `88`

<details>
<summary>Expand low p-code</summary>

### `0x140003D60` `PUSH RBX`

```text
unique_4F900:8 = COPY(RBX)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140003D62` `SUB RSP,0x20`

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

### `0x140003D66` `MOV RAX,qword ptr [0x14001c0d0]`

```text
RAX = COPY(ram[0x14001C0D0]:8)
```

### `0x140003D6D` `MOV RBX,RCX`

```text
RBX = COPY(RCX)
```

### `0x140003D70` `CMP RAX,-0x1`

```text
unique_78E00:8 = COPY(RAX)
CF = INT_LESS(unique_78E00:8, 0xFFFFFFFFFFFFFFFF:8)
OF = INT_SBORROW(unique_78E00:8, 0xFFFFFFFFFFFFFFFF:8)
unique_79000:8 = INT_SUB(unique_78E00:8, 0xFFFFFFFFFFFFFFFF:8)
SF = INT_SLESS(unique_79000:8, 0x0:8)
ZF = INT_EQUAL(unique_79000:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79000:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140003D74` `JZ 0x140003db1`

```text
CBRANCH(ram[0x140003DB1]:8, ZF)
```

### `0x140003D76` `TEST RAX,RAX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RAX, RAX)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140003D79` `JNZ 0x140003d9d`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140003D9D]:8, unique_24F00:1)
```

### `0x140003D7B` `LEA R9,[0x14000f330]`

```text
R9 = COPY(0x14000F330:8)
```

### `0x140003D82` `LEA R8,[0x14000f32c]`

```text
R8 = COPY(0x14000F32C:8)
```

### `0x140003D89` `LEA RDX,[0x14000f330]`

```text
RDX = COPY(0x14000F330:8)
```

### `0x140003D90` `LEA ECX,[RAX + 0x1a]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x1A:8)
ECX = SUBPIECE(unique_8F00:8, 0x0:4)
RCX = INT_ZEXT(ECX)
```

### `0x140003D93` `CALL 0x140003bac`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140003D98:8)
CALL(ram[0x140003BAC]:8)
```

### `0x140003D98` `TEST RAX,RAX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RAX, RAX)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140003D9B` `JZ 0x140003db1`

```text
CBRANCH(ram[0x140003DB1]:8, ZF)
```

### `0x140003D9D` `MOV RDX,RBX`

```text
RDX = COPY(RBX)
```

### `0x140003DA0` `MOV RCX,-0x6`

```text
RCX = COPY(0xFFFFFFFFFFFFFFFA:8)
```

### `0x140003DA7` `ADD RSP,0x20`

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

### `0x140003DAB` `POP RBX`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBX = COPY(unique_A7200:8)
```

### `0x140003DAC` `JMP 0x14000d730`

```text
BRANCH(ram[0x14000D730]:8)
```

### `0x140003DB1` `MOV EAX,0xc0000225`

```text
RAX = COPY(0xC0000225:8)
```

### `0x140003DB6` `ADD RSP,0x20`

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

### `0x140003DBA` `POP RBX`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBX = COPY(unique_A7200:8)
```

### `0x140003DBB` `RET`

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
| Parameter `param_1` | `PdbFunctionType_6022` |

## Decompiled C

```c
#include "functions/FUN_140003D60/FUN_140003D60.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"
#include "functions/FUN_140003BAC/FUN_140003BAC.h"
#include "functions/FUN_14000D730/FUN_14000D730.h"
#include "globals/fptable/_global/default.h"

namespace acrt {

/* WARNING: Function: dispatch_icall replaced with injection: guard_dispatch_icall */

int4 __cdecl AppPolicyGetProcessTerminationMethodInternal(::AppPolicyProcessTerminationMethod* param_1)

{
  int4 iVar1;
  code *pcVar2;

  if ((function_pointers_2[0x1a] == (void_t*)0xffffffffffffffff) ||
     ((pcVar2 = reinterpret_cast<code *>(function_pointers_2[0x1a]), function_pointers_2[0x1a] == 0
      && (pcVar2 = reinterpret_cast<code *>
                             (try_get_function_slow
                                        (0x1a,"AppPolicyGetProcessTerminationMethod",
                                         0x14000f32c,
                                         "AppPolicyGetProcessTerminationMethod")),
         pcVar2 == 0)))) {
    return -0x3ffffddb;
  }
  iVar1 = (*::re::unverified_call_target
                      (reinterpret_cast<int4 (*)(undefined8,AppPolicyProcessTerminationMethod*)>
                                 (pcVar2)))(0xfffffffffffffffa,param_1);
  return iVar1;
}
} // namespace acrt
```
