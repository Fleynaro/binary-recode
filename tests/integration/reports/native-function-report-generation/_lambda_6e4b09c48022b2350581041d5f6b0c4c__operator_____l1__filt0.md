# Function `_lambda_6e4b09c48022b2350581041d5f6b0c4c::operator_::__l1::filt0` at `0x14000D8E4`

## Function information

- **Entry address:** `0x14000D8E4`
- **Name:** `_lambda_6e4b09c48022b2350581041d5f6b0c4c::operator_::__l1::filt0`
- **Namespace:** `_lambda_6e4b09c48022b2350581041d5f6b0c4c::operator_::__l1`
- **Signature:** `::undefined4 filt0(undefined8* param_1, int8 param_2)`
- **Body ranges:** `0x14000D8E4-0x14000D90F`
- **Body address count:** `44`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `unknown`

## Call relationships

- **Called functions:** `0`
- **Calling functions:** `0`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- None

### Calling functions

- None

</details>

## Low p-code

- **Original instructions:** `15`
- **P-code instructions (operations):** `68`

<details>
<summary>Expand low p-code</summary>

### `0x14000D8E4` `PUSH RBP`

```text
unique_4F900:8 = COPY(RBP)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000D8E6` `SUB RSP,0x20`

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

### `0x14000D8EA` `MOV RBP,RDX`

```text
RBP = COPY(RDX)
```

### `0x14000D8ED` `MOV qword ptr [RBP + 0x28],RCX`

```text
unique_8F00:8 = INT_ADD(RBP, 0x28:8)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000D8F1` `MOV RAX,qword ptr [RCX]`

```text
unique_23E00:8 = LOAD(ram, RCX)
RAX = COPY(unique_23E00:8)
```

### `0x14000D8F4` `MOV ECX,dword ptr [RAX]`

```text
unique_23D00:4 = LOAD(ram, RAX)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x14000D8F6` `MOV dword ptr [RBP + 0x24],ECX`

```text
unique_8F00:8 = INT_ADD(RBP, 0x24:8)
unique_D400:4 = COPY(ECX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000D8F9` `XOR EAX,EAX`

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

### `0x14000D8FB` `CMP ECX,0xe06d7363`

```text
unique_78200:4 = COPY(ECX)
CF = INT_LESS(unique_78200:4, 0xE06D7363:4)
OF = INT_SBORROW(unique_78200:4, 0xE06D7363:4)
unique_78400:4 = INT_SUB(unique_78200:4, 0xE06D7363:4)
SF = INT_SLESS(unique_78400:4, 0x0:4)
ZF = INT_EQUAL(unique_78400:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D901` `SETZ AL`

```text
AL = COPY(ZF)
```

### `0x14000D904` `MOV dword ptr [RBP + 0x20],EAX`

```text
unique_8F00:8 = INT_ADD(RBP, 0x20:8)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000D907` `MOV EAX,dword ptr [RBP + 0x20]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x20:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000D90A` `ADD RSP,0x20`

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

### `0x14000D90E` `POP RBP`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBP = COPY(unique_A7200:8)
```

### `0x14000D90F` `RET`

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
#include "functions/FUN_14000D8E4/FUN_14000D8E4.h"
#include "types/builtins.h"

namespace _lambda_6e4b09c48022b2350581041d5f6b0c4c {
namespace operator_ {
namespace __l1 {

::undefined4 filt0(undefined8 *param_1, int8 param_2)

{
  int4 iVar1;

  *(undefined8 **)(param_2 + 0x28) = param_1;
  iVar1 = *(int4 *)*param_1;
  *(int4 *)(param_2 + 0x24) = iVar1;
  *(uint4 *)(param_2 + 0x20) = (uint4)(iVar1 == -0x1f928c9d);
  return *(undefined4 *)(param_2 + 0x20);
}
} // namespace __l1
} // namespace operator_
} // namespace _lambda_6e4b09c48022b2350581041d5f6b0c4c
```
