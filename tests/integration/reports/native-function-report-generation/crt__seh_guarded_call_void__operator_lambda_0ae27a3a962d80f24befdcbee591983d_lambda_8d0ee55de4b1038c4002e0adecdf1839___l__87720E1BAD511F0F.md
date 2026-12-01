# Function `crt::seh_guarded_call_void::operator_lambda_0ae27a3a962d80f24befdcbee591983d_lambda_8d0ee55de4b1038c4002e0adecdf1839___lambda_dc504788e8f1664fe9b84e20bfb512f2__` at `0x140002CB0`

## Function information

- **Entry address:** `0x140002CB0`
- **Name:** `crt::seh_guarded_call_void::operator_lambda_0ae27a3a962d80f24befdcbee591983d_lambda_8d0ee55de4b1038c4002e0adecdf1839___lambda_dc504788e8f1664fe9b84e20bfb512f2__`
- **Namespace:** `crt::seh_guarded_call_void`
- **Signature:** `void_t __thiscall operator_lambda_0ae27a3a962d80f24befdcbee591983d_lambda_8d0ee55de4b1038c4002e0adecdf1839___lambda_dc504788e8f1664fe9b84e20bfb512f2__(::crt::seh_guarded_call_void_* this, ::acrt::lock_and_call::__l2::_lambda_0ae27a3a962d80f24befdcbee591983d* param_1, ::construct_ptd::__l2::_lambda_8d0ee55de4b1038c4002e0adecdf1839* param_2, ::acrt::lock_and_call::__l2::_lambda_dc504788e8f1664fe9b84e20bfb512f2* param_3)`
- **Body ranges:** `0x140002CB0-0x140002CEE`
- **Body address count:** `63`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__thiscall`

## Call relationships

- **Called functions:** `2`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [acrt__lock.md](acrt__lock.md) — `lock` at `0x140003B74`
- [acrt__unlock.md](acrt__unlock.md) — `unlock` at `0x140003B90`

### Calling functions

- [construct_ptd_array.md](construct_ptd_array.md) — `construct_ptd_array` at `0x140002D38`

</details>

## Low p-code

- **Original instructions:** `19`
- **P-code instructions (operations):** `74`

<details>
<summary>Expand low p-code</summary>

### `0x140002CB0` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140002CB5` `MOV qword ptr [RSP + 0x20],R9`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(R9)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140002CBA` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140002CBB` `SUB RSP,0x20`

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

### `0x140002CBF` `MOV RBX,R9`

```text
RBX = COPY(R9)
```

### `0x140002CC2` `MOV RDI,R8`

```text
RDI = COPY(R8)
```

### `0x140002CC5` `MOV ECX,dword ptr [RDX]`

```text
unique_23D00:4 = LOAD(ram, RDX)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x140002CC7` `CALL 0x140003b74`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002CCC:8)
CALL(ram[0x140003B74]:8)
```

### `0x140002CCC` `NOP`

```text
<instruction has no p-code operations>
```

### `0x140002CCD` `MOV RAX,qword ptr [RDI]`

```text
unique_23E00:8 = LOAD(ram, RDI)
RAX = COPY(unique_23E00:8)
```

### `0x140002CD0` `MOV RCX,qword ptr [RAX]`

```text
unique_23E00:8 = LOAD(ram, RAX)
RCX = COPY(unique_23E00:8)
```

### `0x140002CD3` `MOV RAX,qword ptr [RCX + 0x88]`

```text
unique_9100:8 = INT_ADD(RCX, 0x88:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RAX = COPY(unique_23E00:8)
```

### `0x140002CDA` `INC.LOCK dword ptr [RAX]`

```text
CALLOTHER(0x11:4)
unique_D400:4 = LOAD(ram, RAX)
OF = INT_SCARRY(unique_D400:4, 0x1:4)
unique_D400:4 = LOAD(ram, RAX)
unique_D400:4 = INT_ADD(unique_D400:4, 0x1:4)
STORE(ram, RAX, unique_D400:4)
unique_D400:4 = LOAD(ram, RAX)
SF = INT_SLESS(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, RAX)
ZF = INT_EQUAL(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, RAX)
unique_58300:4 = INT_AND(unique_D400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
CALLOTHER(0x12:4)
```

### `0x140002CDD` `MOV ECX,dword ptr [RBX]`

```text
unique_23D00:4 = LOAD(ram, RBX)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x140002CDF` `CALL 0x140003b90`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002CE4:8)
CALL(ram[0x140003B90]:8)
```

### `0x140002CE4` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x140002CE9` `ADD RSP,0x20`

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

### `0x140002CED` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x140002CEE` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `this` | `PdbSignaturePointer_13` |
| Parameter `param_1` | `PdbSignaturePointer_14` |
| Parameter `param_2` | `PdbSignaturePointer_15` |
| Parameter `param_3` | `PdbSignaturePointer_16` |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_140002CB0/FUN_140002CB0.h"
#include "types/builtins.h"
#include "types/pdb/crt/crt.h"
#include "functions/FUN_140003B74/FUN_140003B74.h"
#include "functions/FUN_140003B90/FUN_140003B90.h"


void_t __thiscall crt::seh_guarded_call_void::operator_lambda_0ae27a3a962d80f24befdcbee591983d_lambda_8d0ee55de4b1038c4002e0adecdf1839___lambda_dc504788e8f1664fe9b84e20bfb512f2__(::crt::seh_guarded_call_void_* this_, ::acrt::lock_and_call::__l2::_lambda_0ae27a3a962d80f24befdcbee591983d* param_1, ::construct_ptd::__l2::_lambda_8d0ee55de4b1038c4002e0adecdf1839* param_2, ::acrt::lock_and_call::__l2::_lambda_dc504788e8f1664fe9b84e20bfb512f2* param_3)

{
  crt::multibyte_data* pcVar1;

  acrt::lock(param_1->lock_id);
  pcVar1 = (*param_2->ptd)->_multibyte_info;
  LOCK();
  pcVar1->refcount = pcVar1->refcount + 1;
  UNLOCK();
  acrt::unlock(param_3->lock_id);
  return;
}
```
