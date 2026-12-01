# Function `terminate` at `0x140005350`

## Function information

- **Entry address:** `0x140005350`
- **Name:** `terminate`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl terminate(void)`
- **Body ranges:** `0x140005350-0x14000536D`
- **Body address count:** `30`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `true`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `3`
- **Calling functions:** `6`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [abort.md](abort.md) — `abort` at `0x140002C58`
- [acrt__getptd.md](acrt__getptd.md) — `getptd` at `0x140002F28`
- [guard__dispatch_icall.md](guard__dispatch_icall.md) — `dispatch_icall` at `0x14000D730`

### Calling functions

- [__FrameUnwindFilter.md](__FrameUnwindFilter.md) — `__FrameUnwindFilter` at `0x140006EF0`
- [__std_terminate.md](__std_terminate.md) — `__std_terminate` at `0x140006F58`
- [__C_specific_handler_noexcept.md](__C_specific_handler_noexcept.md) — `__C_specific_handler_noexcept` at `0x140007238`
- [FindHandler___FrameHandler3.md](FindHandler___FrameHandler3.md) — `FindHandler___FrameHandler3` at `0x140008348`
- [FindHandler___FrameHandler4.md](FindHandler___FrameHandler4.md) — `FindHandler___FrameHandler4` at `0x140008820`
- [__DestructExceptionObjectfilt0.md](__DestructExceptionObjectfilt0.md) — `__DestructExceptionObjectfilt0` at `0x14000DB40`

</details>

## Low p-code

- **Original instructions:** `8`
- **P-code instructions (operations):** `32`

<details>
<summary>Expand low p-code</summary>

### `0x140005350` `SUB RSP,0x28`

```text
CF = INT_LESS(RSP, 0x28:8)
OF = INT_SBORROW(RSP, 0x28:8)
RSP = INT_SUB(RSP, 0x28:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005354` `CALL 0x140002f28`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140005359:8)
CALL(ram[0x140002F28]:8)
```

### `0x140005359` `MOV RAX,qword ptr [RAX + 0x18]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x18:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000535D` `TEST RAX,RAX`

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

### `0x140005360` `JZ 0x140005369`

```text
CBRANCH(ram[0x140005369]:8, ZF)
```

### `0x140005362` `CALL 0x14000d730`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140005367:8)
CALL(ram[0x14000D730]:8)
```

### `0x140005367` `JMP 0x140005369`

```text
BRANCH(ram[0x140005369]:8)
```

### `0x140005369` `CALL 0x140002c58`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000536E:8)
CALL(ram[0x140002C58]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_140005350/FUN_140005350.h"
#include "types/builtins.h"
#include "types/pdb/acrt/acrt.h"
#include "functions/FUN_140002C58/FUN_140002C58.h"
#include "functions/FUN_140002F28/FUN_140002F28.h"
#include "functions/FUN_14000D730/FUN_14000D730.h"


/* WARNING: Function: dispatch_icall replaced with injection: guard_dispatch_icall */

[[noreturn]] void_t __cdecl terminate(void)

{
  acrt::ptd* paVar1;

  paVar1 = acrt::getptd();
  if (paVar1->_terminate != 0) {
    (*paVar1->_terminate)();
  }
                    /* WARNING: Subroutine does not return */
  abort();
}
```
