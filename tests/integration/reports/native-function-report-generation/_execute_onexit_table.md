# Function `_execute_onexit_table_` at `0x14000530C`

## Function information

- **Entry address:** `0x14000530C`
- **Name:** `_execute_onexit_table_`
- **Namespace:** `Global`
- **Signature:** `int4 __cdecl _execute_onexit_table_(::_onexit_table_t* param_1)`
- **Body ranges:** `0x14000530C-0x14000534E`
- **Body address count:** `67`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [crt__seh_guarded_call_int__operator_lambda_7777bce6b2f8c936911f934f8298dc43_lambda_f03950bc5685219e0bcd2087efbe011e___la__6CD87D8FFEAA8EED.md](crt__seh_guarded_call_int__operator_lambda_7777bce6b2f8c936911f934f8298dc43_lambda_f03950bc5685219e0bcd2087efbe011e___la__6CD87D8FFEAA8EED.md) — `crt::seh_guarded_call_int::operator_lambda_7777bce6b2f8c936911f934f8298dc43_lambda_f03950bc5685219e0bcd2087efbe011e___lambda_3883c3dff614d5e0c5f61bb1ac94921c__` at `0x1400051B8`

### Calling functions

- [_lambda_6e4b09c48022b2350581041d5f6b0c4c__operator.md](_lambda_6e4b09c48022b2350581041d5f6b0c4c__operator.md) — `operator__` at `0x1400031D0`

</details>

## Low p-code

- **Original instructions:** `17`
- **P-code instructions (operations):** `51`

<details>
<summary>Expand low p-code</summary>

### `0x14000530C` `MOV R11,RSP`

```text
R11 = COPY(RSP)
```

### `0x14000530F` `MOV qword ptr [R11 + 0x8],RCX`

```text
unique_8F00:8 = INT_ADD(R11, 0x8:8)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140005313` `SUB RSP,0x38`

```text
CF = INT_LESS(RSP, 0x38:8)
OF = INT_SBORROW(RSP, 0x38:8)
RSP = INT_SUB(RSP, 0x38:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005317` `MOV qword ptr [R11 + -0x10],-0x2`

```text
unique_8F00:8 = INT_ADD(R11, 0xFFFFFFFFFFFFFFF0:8)
unique_D500:8 = COPY(0xFFFFFFFFFFFFFFFE:8)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000531F` `LEA RAX,[R11 + 0x8]`

```text
unique_8F00:8 = INT_ADD(R11, 0x8:8)
RAX = COPY(unique_8F00:8)
```

### `0x140005323` `MOV qword ptr [R11 + -0x18],RAX`

```text
unique_8F00:8 = INT_ADD(R11, 0xFFFFFFFFFFFFFFE8:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140005327` `MOV EAX,0x2`

```text
RAX = COPY(0x2:8)
```

### `0x14000532C` `MOV dword ptr [RSP + 0x50],EAX`

```text
unique_9D00:8 = INT_ADD(0x50:8, RSP)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140005330` `MOV dword ptr [RSP + 0x58],EAX`

```text
unique_9D00:8 = INT_ADD(0x58:8, RSP)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140005334` `LEA R9,[R11 + 0x18]`

```text
unique_8F00:8 = INT_ADD(R11, 0x18:8)
R9 = COPY(unique_8F00:8)
```

### `0x140005338` `LEA R8,[R11 + -0x18]`

```text
unique_8F00:8 = INT_ADD(R11, 0xFFFFFFFFFFFFFFE8:8)
R8 = COPY(unique_8F00:8)
```

### `0x14000533C` `LEA RDX,[R11 + 0x20]`

```text
unique_8F00:8 = INT_ADD(R11, 0x20:8)
RDX = COPY(unique_8F00:8)
```

### `0x140005340` `LEA RCX,[R11 + 0x10]`

```text
unique_8F00:8 = INT_ADD(R11, 0x10:8)
RCX = COPY(unique_8F00:8)
```

### `0x140005344` `CALL 0x1400051b8`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140005349:8)
CALL(ram[0x1400051B8]:8)
```

### `0x140005349` `NOP`

```text
<instruction has no p-code operations>
```

### `0x14000534A` `ADD RSP,0x38`

```text
CF = INT_CARRY(RSP, 0x38:8)
OF = INT_SCARRY(RSP, 0x38:8)
RSP = INT_ADD(RSP, 0x38:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000534E` `RET`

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
| Parameter `param_1` | `PdbFunctionType_5751` |

## Decompiled C

```c
#include "functions/FUN_14000530C/FUN_14000530C.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"
#include "functions/FUN_1400051B8/FUN_1400051B8.h"


int4 __cdecl _execute_onexit_table_(::_onexit_table_t* param_1)

{
  int4 iVar1;
  _onexit_table_t* local_res8;
  crt::seh_guarded_call_int_ local_res10 [8];
  acrt::lock_and_call::__l2::_lambda_3883c3dff614d5e0c5f61bb1ac94921c local_res18 [2];
  acrt::lock_and_call::__l2::_lambda_7777bce6b2f8c936911f934f8298dc43 local_res20 [2];
  _execute_onexit_table::__l2::_lambda_f03950bc5685219e0bcd2087efbe011e local_18;
  undefined8 local_10;

  local_10 = 0xfffffffffffffffe;
  local_18.table = &local_res8;
  local_res18[0].lock_id = ::acrt::lock_id::__acrt_exit_lock;
  local_res20[0].lock_id = ::acrt::lock_id::__acrt_exit_lock;
  local_res8 = param_1;
  iVar1 = crt::seh_guarded_call_int::operator_lambda_7777bce6b2f8c936911f934f8298dc43_lambda_f03950bc5685219e0bcd2087efbe011e___lambda_3883c3dff614d5e0c5f61bb1ac94921c__
                    (local_res10,local_res20,&local_18,local_res18);
  return iVar1;
}
```
