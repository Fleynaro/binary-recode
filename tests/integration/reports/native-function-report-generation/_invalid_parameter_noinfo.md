# Function `_invalid_parameter_noinfo` at `0x140002A3C`

## Function information

- **Entry address:** `0x140002A3C`
- **Name:** `_invalid_parameter_noinfo`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl _invalid_parameter_noinfo(void)`
- **Body ranges:** `0x140002A3C-0x140002A59`
- **Body address count:** `30`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `10`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [_invalid_parameter.md](_invalid_parameter.md) — `_invalid_parameter` at `0x1400028E8`

### Calling functions

- [qsort.md](qsort.md) — `qsort` at `0x1400022B0`
- [raise.md](raise.md) — `raise` at `0x14000348C`
- [crt__seh_guarded_call_void__operator_lambda_efdfa57d1f175319df784efa44bb7b81_lambda_5f0a4c1567f8adc6734073e5d1e1b35c___l__8E919DACE4C44628.md](crt__seh_guarded_call_void__operator_lambda_efdfa57d1f175319df784efa44bb7b81_lambda_5f0a4c1567f8adc6734073e5d1e1b35c___l__8E919DACE4C44628.md) — `operator_lambda_efdfa57d1f175319df784efa44bb7b81_lambda_5f0a4c1567f8adc6734073e5d1e1b35c___lambda_2e8a7d3640ea6ccb4c2413664c2db6fd__` at `0x140003F38`
- [_set_new_mode.md](_set_new_mode.md) — `_set_new_mode` at `0x1400054F0`
- [_msize_base.md](_msize_base.md) — `_msize_base` at `0x140005C50`
- [strcpy_s.md](strcpy_s.md) — `strcpy_s` at `0x14000B440`
- [_fileno.md](_fileno.md) — `_fileno` at `0x14000BA30`
- [_isatty.md](_isatty.md) — `_isatty` at `0x14000C048`
- [_get_osfhandle.md](_get_osfhandle.md) — `_get_osfhandle` at `0x14000C1B4`
- [_commit.md](_commit.md) — `_commit_` at `0x14000C478`

</details>

## Low p-code

- **Original instructions:** `9`
- **P-code instructions (operations):** `79`

<details>
<summary>Expand low p-code</summary>

### `0x140002A3C` `SUB RSP,0x38`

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

### `0x140002A40` `AND qword ptr [RSP + 0x20],0x0`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D500:8 = LOAD(ram, unique_9D00:8)
unique_D500:8 = INT_AND(unique_D500:8, 0x0:8)
STORE(ram, unique_9D00:8, unique_D500:8)
unique_D500:8 = LOAD(ram, unique_9D00:8)
SF = INT_SLESS(unique_D500:8, 0x0:8)
unique_D500:8 = LOAD(ram, unique_9D00:8)
ZF = INT_EQUAL(unique_D500:8, 0x0:8)
unique_D500:8 = LOAD(ram, unique_9D00:8)
unique_58300:8 = INT_AND(unique_D500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002A46` `XOR R9D,R9D`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R9D = INT_XOR(R9D, R9D)
R9 = INT_ZEXT(R9D)
SF = INT_SLESS(R9D, 0x0:4)
ZF = INT_EQUAL(R9D, 0x0:4)
unique_58300:4 = INT_AND(R9D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002A49` `XOR R8D,R8D`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R8D = INT_XOR(R8D, R8D)
R8 = INT_ZEXT(R8D)
SF = INT_SLESS(R8D, 0x0:4)
ZF = INT_EQUAL(R8D, 0x0:4)
unique_58300:4 = INT_AND(R8D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002A4C` `XOR EDX,EDX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EDX = INT_XOR(EDX, EDX)
RDX = INT_ZEXT(EDX)
SF = INT_SLESS(EDX, 0x0:4)
ZF = INT_EQUAL(EDX, 0x0:4)
unique_58300:4 = INT_AND(EDX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002A4E` `XOR ECX,ECX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
ECX = INT_XOR(ECX, ECX)
RCX = INT_ZEXT(ECX)
SF = INT_SLESS(ECX, 0x0:4)
ZF = INT_EQUAL(ECX, 0x0:4)
unique_58300:4 = INT_AND(ECX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002A50` `CALL 0x1400028e8`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002A55:8)
CALL(ram[0x1400028E8]:8)
```

### `0x140002A55` `ADD RSP,0x38`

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

### `0x140002A59` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_140002A3C/FUN_140002A3C.h"
#include "types/builtins.h"
#include "functions/FUN_1400028E8/FUN_1400028E8.h"


void_t __cdecl _invalid_parameter_noinfo(void)

{
  _invalid_parameter(static_cast<wchar_t*>(nullptr),static_cast<wchar_t*>(nullptr),
                     static_cast<wchar_t*>(nullptr),0,0);
  return;
}
```
