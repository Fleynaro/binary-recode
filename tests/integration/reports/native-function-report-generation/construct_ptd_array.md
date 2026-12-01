# Function `construct_ptd_array` at `0x140002D38`

## Function information

- **Entry address:** `0x140002D38`
- **Name:** `construct_ptd_array`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl construct_ptd_array(::acrt::ptd* param_1)`
- **Body ranges:** `0x140002D38-0x140002E04`
- **Body address count:** `205`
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

- [crt__seh_guarded_call_void__operator_lambda_0ae27a3a962d80f24befdcbee591983d_lambda_8d0ee55de4b1038c4002e0adecdf1839___l__87720E1BAD511F0F.md](crt__seh_guarded_call_void__operator_lambda_0ae27a3a962d80f24befdcbee591983d_lambda_8d0ee55de4b1038c4002e0adecdf1839___l__87720E1BAD511F0F.md) — `crt::seh_guarded_call_void::operator_lambda_0ae27a3a962d80f24befdcbee591983d_lambda_8d0ee55de4b1038c4002e0adecdf1839___lambda_dc504788e8f1664fe9b84e20bfb512f2__` at `0x140002CB0`
- [crt__seh_guarded_call_void__operator_lambda_aa87e3671a710a21b5dc78c0bdf72e11_lambda_92619d2358a28f41a33ba319515a20b9___l__5E4413EF41150612.md](crt__seh_guarded_call_void__operator_lambda_aa87e3671a710a21b5dc78c0bdf72e11_lambda_92619d2358a28f41a33ba319515a20b9___l__5E4413EF41150612.md) — `crt::seh_guarded_call_void::operator_lambda_aa87e3671a710a21b5dc78c0bdf72e11_lambda_92619d2358a28f41a33ba319515a20b9___lambda_6992ecaafeb10aed2b74cb1fae11a551__` at `0x140002CF0`

### Calling functions

- [internal_get_ptd_head_slow.md](internal_get_ptd_head_slow.md) — `internal_get_ptd_head_slow` at `0x140002E08`

</details>

## Low p-code

- **Original instructions:** `48`
- **P-code instructions (operations):** `143`

<details>
<summary>Expand low p-code</summary>

### `0x140002D38` `PUSH RBP`

```text
unique_4F900:8 = COPY(RBP)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140002D3A` `MOV RBP,RSP`

```text
RBP = COPY(RSP)
```

### `0x140002D3D` `SUB RSP,0x50`

```text
CF = INT_LESS(RSP, 0x50:8)
OF = INT_SBORROW(RSP, 0x50:8)
RSP = INT_SUB(RSP, 0x50:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002D41` `MOV qword ptr [RBP + -0x28],RCX`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFD8:8)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140002D45` `LEA RAX,[RBP + -0x28]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFD8:8)
RAX = COPY(unique_8F00:8)
```

### `0x140002D49` `MOV qword ptr [RBP + -0x18],RAX`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFE8:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140002D4D` `LEA R9,[RBP + 0x20]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x20:8)
R9 = COPY(unique_8F00:8)
```

### `0x140002D51` `MOV EDX,0x1`

```text
RDX = COPY(0x1:8)
```

### `0x140002D56` `LEA R8,[RBP + -0x18]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFE8:8)
R8 = COPY(unique_8F00:8)
```

### `0x140002D5A` `MOV EAX,0x5`

```text
RAX = COPY(0x5:8)
```

### `0x140002D5F` `MOV dword ptr [RBP + 0x20],EAX`

```text
unique_8F00:8 = INT_ADD(RBP, 0x20:8)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x140002D62` `MOV dword ptr [RBP + 0x28],EAX`

```text
unique_8F00:8 = INT_ADD(RBP, 0x28:8)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x140002D65` `LEA RAX,[RBP + -0x28]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFD8:8)
RAX = COPY(unique_8F00:8)
```

### `0x140002D69` `MOV qword ptr [RBP + -0x10],RAX`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFF0:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140002D6D` `LEA RAX,[RBP + -0x20]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFE0:8)
RAX = COPY(unique_8F00:8)
```

### `0x140002D71` `MOV qword ptr [RBP + -0x8],RAX`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFF8:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140002D75` `MOV EAX,0x4`

```text
RAX = COPY(0x4:8)
```

### `0x140002D7A` `MOV dword ptr [RBP + -0x30],EAX`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFD0:8)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x140002D7D` `MOV dword ptr [RBP + -0x2c],EAX`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFD4:8)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x140002D80` `LEA RAX,[0x140019af0]`

```text
RAX = COPY(0x140019AF0:8)
```

### `0x140002D87` `MOV qword ptr [RBP + -0x20],RAX`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFE0:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140002D8B` `MOV dword ptr [RCX + 0x28],EDX`

```text
unique_8F00:8 = INT_ADD(RCX, 0x28:8)
unique_D400:4 = COPY(EDX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x140002D8E` `LEA RCX,[0x14000f3c0]`

```text
RCX = COPY(0x14000F3C0:8)
```

### `0x140002D95` `MOV RAX,qword ptr [RBP + -0x28]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFD8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x140002D99` `MOV qword ptr [RAX],RCX`

```text
unique_D500:8 = COPY(RCX)
STORE(ram, RAX, unique_D500:8)
```

### `0x140002D9C` `LEA RCX,[0x1400191e0]`

```text
RCX = COPY(0x1400191E0:8)
```

### `0x140002DA3` `MOV RAX,qword ptr [RBP + -0x28]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFD8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x140002DA7` `MOV dword ptr [RAX + 0x3a8],EDX`

```text
unique_9100:8 = INT_ADD(RAX, 0x3A8:8)
unique_D400:4 = COPY(EDX)
STORE(ram, unique_9100:8, unique_D400:4)
```

### `0x140002DAD` `MOV RAX,qword ptr [RBP + -0x28]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFD8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x140002DB1` `MOV qword ptr [RAX + 0x88],RCX`

```text
unique_9100:8 = INT_ADD(RAX, 0x88:8)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_9100:8, unique_D500:8)
```

### `0x140002DB8` `LEA ECX,[RDX + 0x42]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x42:8)
ECX = SUBPIECE(unique_8F00:8, 0x0:4)
RCX = INT_ZEXT(ECX)
```

### `0x140002DBB` `MOV RAX,qword ptr [RBP + -0x28]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFD8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x140002DBF` `LEA RDX,[RBP + 0x28]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x28:8)
RDX = COPY(unique_8F00:8)
```

### `0x140002DC3` `MOV word ptr [RAX + 0xbc],CX`

```text
unique_9100:8 = INT_ADD(RAX, 0xBC:8)
unique_D300:2 = COPY(CX)
STORE(ram, unique_9100:8, unique_D300:2)
```

### `0x140002DCA` `MOV RAX,qword ptr [RBP + -0x28]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFD8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x140002DCE` `MOV word ptr [RAX + 0x1c2],CX`

```text
unique_9100:8 = INT_ADD(RAX, 0x1C2:8)
unique_D300:2 = COPY(CX)
STORE(ram, unique_9100:8, unique_D300:2)
```

### `0x140002DD5` `LEA RCX,[RBP + 0x18]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x18:8)
RCX = COPY(unique_8F00:8)
```

### `0x140002DD9` `MOV RAX,qword ptr [RBP + -0x28]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFD8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x140002DDD` `AND qword ptr [RAX + 0x3a0],0x0`

```text
unique_9100:8 = INT_ADD(RAX, 0x3A0:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D500:8 = LOAD(ram, unique_9100:8)
unique_D500:8 = INT_AND(unique_D500:8, 0x0:8)
STORE(ram, unique_9100:8, unique_D500:8)
unique_D500:8 = LOAD(ram, unique_9100:8)
SF = INT_SLESS(unique_D500:8, 0x0:8)
unique_D500:8 = LOAD(ram, unique_9100:8)
ZF = INT_EQUAL(unique_D500:8, 0x0:8)
unique_D500:8 = LOAD(ram, unique_9100:8)
unique_58300:8 = INT_AND(unique_D500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002DE5` `CALL 0x140002cb0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002DEA:8)
CALL(ram[0x140002CB0]:8)
```

### `0x140002DEA` `LEA R9,[RBP + -0x30]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFD0:8)
R9 = COPY(unique_8F00:8)
```

### `0x140002DEE` `LEA R8,[RBP + -0x10]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFF0:8)
R8 = COPY(unique_8F00:8)
```

### `0x140002DF2` `LEA RDX,[RBP + -0x2c]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFD4:8)
RDX = COPY(unique_8F00:8)
```

### `0x140002DF6` `LEA RCX,[RBP + 0x18]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x18:8)
RCX = COPY(unique_8F00:8)
```

### `0x140002DFA` `CALL 0x140002cf0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002DFF:8)
CALL(ram[0x140002CF0]:8)
```

### `0x140002DFF` `ADD RSP,0x50`

```text
CF = INT_CARRY(RSP, 0x50:8)
OF = INT_SCARRY(RSP, 0x50:8)
RSP = INT_ADD(RSP, 0x50:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002E03` `POP RBP`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBP = COPY(unique_A7200:8)
```

### `0x140002E04` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1` | `PdbFunctionType_4687` |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_140002D38/FUN_140002D38.h"
#include "types/builtins.h"
#include "types/pdb/acrt/acrt.h"
#include "types/pdb/crt/crt.h"
#include "types/pdb/crt/locale/locale.h"
#include "functions/FUN_140002CB0/FUN_140002CB0.h"
#include "functions/FUN_140002CF0/FUN_140002CF0.h"
#include "globals/data/acrt/default.h"
#include "globals/rdata/acrt/default.h"


void_t __cdecl construct_ptd_array(::acrt::ptd* param_1)

{
  crt::seh_guarded_call_void_ local_res10 [8];
  acrt::lock_and_call::__l2::_lambda_dc504788e8f1664fe9b84e20bfb512f2 local_res18 [2];
  acrt::lock_and_call::__l2::_lambda_0ae27a3a962d80f24befdcbee591983d local_res20 [2];
  acrt::lock_and_call::__l2::_lambda_6992ecaafeb10aed2b74cb1fae11a551 local_38;
  acrt::lock_and_call::__l2::_lambda_aa87e3671a710a21b5dc78c0bdf72e11 local_34;
  acrt::ptd* local_30;
  crt::locale::data** local_28;
  construct_ptd::__l2::_lambda_8d0ee55de4b1038c4002e0adecdf1839 local_20;
  construct_ptd::__l2::_lambda_92619d2358a28f41a33ba319515a20b9 cStack_18;

  local_20.ptd = &local_30;
  local_res18[0].lock_id = ::acrt::lock_id::__acrt_multibyte_cp_lock;
  local_res20[0].lock_id = ::acrt::lock_id::__acrt_multibyte_cp_lock;
  cStack_18.ptd = &local_30;
  cStack_18.locale_data = &local_28;
  local_38.lock_id = ::acrt::lock_id::__acrt_locale_lock;
  local_34.lock_id = ::acrt::lock_id::__acrt_locale_lock;
  local_28 = (crt::locale::data**)0x140019af0;
  param_1->_rand_state = 1;
  param_1->_pxcptacttab = (crt::signal_action_t*)0x14000f3c0;
  param_1->_own_locale = 1;
  param_1->_multibyte_info = (crt::multibyte_data*)0x1400191e0;
  (param_1->_setloc_data)._cachein[0] = 0x43;
  (param_1->_setloc_data)._cacheout[0] = 0x43;
  param_1->_setloc_downlevel_data = 0;
  local_30 = param_1;
  crt::seh_guarded_call_void::operator_lambda_0ae27a3a962d80f24befdcbee591983d_lambda_8d0ee55de4b1038c4002e0adecdf1839___lambda_dc504788e8f1664fe9b84e20bfb512f2__
            (local_res10,local_res20,&local_20,local_res18);
  crt::seh_guarded_call_void::operator_lambda_aa87e3671a710a21b5dc78c0bdf72e11_lambda_92619d2358a28f41a33ba319515a20b9___lambda_6992ecaafeb10aed2b74cb1fae11a551__
            (local_res10,&local_34,&cStack_18,&local_38);
  return;
}
```
