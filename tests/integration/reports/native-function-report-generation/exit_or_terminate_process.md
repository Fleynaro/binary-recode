# Function `exit_or_terminate_process` at `0x140003374`

## Function information

- **Entry address:** `0x140003374`
- **Name:** `exit_or_terminate_process`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl exit_or_terminate_process(uint4 param_1, bool param_2)`
- **Body ranges:** `0x140003374-0x1400033A0`
- **Body address count:** `45`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `true`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [try_cor_exit_process.md](try_cor_exit_process.md) — `try_cor_exit_process` at `0x1400033A4`

### Calling functions

- [common__exit.md](common__exit.md) — `common::exit_` at `0x140003290`

</details>

## Low p-code

- **Original instructions:** `14`
- **P-code instructions (operations):** `49`

<details>
<summary>Expand low p-code</summary>

### `0x140003374` `PUSH RBX`

```text
unique_4F900:8 = COPY(RBX)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140003376` `SUB RSP,0x20`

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

### `0x14000337A` `MOV EBX,ECX`

```text
EBX = COPY(ECX)
RBX = INT_ZEXT(EBX)
```

### `0x14000337C` `TEST DL,DL`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D2F00:1 = INT_AND(DL, DL)
SF = INT_SLESS(unique_D2F00:1, 0x0:1)
ZF = INT_EQUAL(unique_D2F00:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2F00:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000337E` `JZ 0x140003391`

```text
CBRANCH(ram[0x140003391]:8, ZF)
```

### `0x140003380` `CALL qword ptr [0x14000e078]`

```text
unique_75000:8 = COPY(ram[0x14000E078]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140003386:8)
CALLIND(unique_75000:8)
```

### `0x140003386` `MOV RCX,RAX`

```text
RCX = COPY(RAX)
```

### `0x140003389` `MOV EDX,EBX`

```text
EDX = COPY(EBX)
RDX = INT_ZEXT(EDX)
```

### `0x14000338B` `CALL qword ptr [0x14000e080]`

```text
unique_75000:8 = COPY(ram[0x14000E080]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140003391:8)
CALLIND(unique_75000:8)
```

### `0x140003391` `MOV ECX,EBX`

```text
ECX = COPY(EBX)
RCX = INT_ZEXT(ECX)
```

### `0x140003393` `CALL 0x1400033a4`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140003398:8)
CALL(ram[0x1400033A4]:8)
```

### `0x140003398` `MOV ECX,EBX`

```text
ECX = COPY(EBX)
RCX = INT_ZEXT(ECX)
```

### `0x14000339A` `CALL qword ptr [0x14000e028]`

```text
unique_75000:8 = COPY(ram[0x14000E028]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400033A0:8)
CALLIND(unique_75000:8)
```

### `0x1400033A0` `INT3`

```text
unique_97F00:8 = CALLOTHER(0x10:4, 0x3:1)
CALLIND(unique_97F00:8)
RETURN(0x0:1)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_2` | [`bool`](types/bool.md) |
| Parameter `param_1` | [`uint4`](types/uint4.md) |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_140003374/FUN_140003374.h"
#include "types/builtins.h"
#include "functions/FUN_1400033A4/FUN_1400033A4.h"


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

[[noreturn]] void_t __cdecl exit_or_terminate_process(uint4 param_1, bool param_2)

{
  undefined8 xVar1;

  if (param_2) {
    xVar1 = __imp_GetCurrentProcess();
    __imp_TerminateProcess(xVar1,param_1);
  }
  try_cor_exit_process(param_1);
                    /* WARNING: Subroutine does not return */
  __imp_ExitProcess(param_1);
}
```
