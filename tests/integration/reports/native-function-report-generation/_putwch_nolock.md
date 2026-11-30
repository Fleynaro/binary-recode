# Function `_putwch_nolock` at `0x14000D52C`

## Function information

- **Entry address:** `0x14000D52C`
- **Name:** `_putwch_nolock`
- **Namespace:** `Global`
- **Signature:** `uint2 __cdecl _putwch_nolock(wchar_t param_1)`
- **Body ranges:** `0x14000D52C-0x14000D56B`
- **Body address count:** `64`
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

- [dcrt__lowio_ensure_console_output_initialized.md](dcrt__lowio_ensure_console_output_initialized.md) — `lowio_ensure_console_output_initialized` at `0x14000D56C`
- [dcrt__write_console.md](dcrt__write_console.md) — `write_console` at `0x14000D5DC`

### Calling functions

- [_write_nolock.md](_write_nolock.md) — `_write_nolock` at `0x14000CE58`

</details>

## Low p-code

- **Original instructions:** `17`
- **P-code instructions (operations):** `76`

<details>
<summary>Expand low p-code</summary>

### `0x14000D52C` `MOV word ptr [RSP + 0x8],CX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D300:2 = COPY(CX)
STORE(ram, unique_9D00:8, unique_D300:2)
```

### `0x14000D531` `SUB RSP,0x28`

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

### `0x14000D535` `CALL 0x14000d56c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000D53A:8)
CALL(ram[0x14000D56C]:8)
```

### `0x14000D53A` `TEST EAX,EAX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3300:4 = INT_AND(EAX, EAX)
SF = INT_SLESS(unique_D3300:4, 0x0:4)
ZF = INT_EQUAL(unique_D3300:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D3300:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D53C` `JZ 0x14000d562`

```text
CBRANCH(ram[0x14000D562]:8, ZF)
```

### `0x14000D53E` `AND dword ptr [RSP + 0x38],0x0`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D400:4 = LOAD(ram, unique_9D00:8)
unique_D400:4 = INT_AND(unique_D400:4, 0x0:4)
STORE(ram, unique_9D00:8, unique_D400:4)
unique_D400:4 = LOAD(ram, unique_9D00:8)
SF = INT_SLESS(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_9D00:8)
ZF = INT_EQUAL(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_9D00:8)
unique_58300:4 = INT_AND(unique_D400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D543` `LEA R8,[RSP + 0x38]`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
R8 = COPY(unique_9D00:8)
```

### `0x14000D548` `MOV EDX,0x1`

```text
RDX = COPY(0x1:8)
```

### `0x14000D54D` `LEA RCX,[RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
RCX = COPY(unique_9D00:8)
```

### `0x14000D552` `CALL 0x14000d5dc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000D557:8)
CALL(ram[0x14000D5DC]:8)
```

### `0x14000D557` `TEST EAX,EAX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3300:4 = INT_AND(EAX, EAX)
SF = INT_SLESS(unique_D3300:4, 0x0:4)
ZF = INT_EQUAL(unique_D3300:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D3300:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D559` `JZ 0x14000d562`

```text
CBRANCH(ram[0x14000D562]:8, ZF)
```

### `0x14000D55B` `MOVZX EAX,word ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23C00:2 = LOAD(ram, unique_9D00:8)
EAX = INT_ZEXT(unique_23C00:2)
RAX = INT_ZEXT(EAX)
```

### `0x14000D560` `JMP 0x14000d567`

```text
BRANCH(ram[0x14000D567]:8)
```

### `0x14000D562` `MOV EAX,0xffff`

```text
RAX = COPY(0xFFFF:8)
```

### `0x14000D567` `ADD RSP,0x28`

```text
CF = INT_CARRY(RSP, 0x28:8)
OF = INT_SCARRY(RSP, 0x28:8)
RSP = INT_ADD(RSP, 0x28:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D56B` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1` | [`wchar_t`](types/wchar_t.md) |
| Return type | [`uint2`](types/uint2.md) |

## Decompiled C

```c
#include "functions/FUN_14000D52C/FUN_14000D52C.h"
#include "types/builtins.h"
#include "functions/FUN_14000D56C/FUN_14000D56C.h"
#include "functions/FUN_14000D5DC/FUN_14000D5DC.h"


uint2 __cdecl _putwch_nolock(wchar_t param_1)

{
  int4 iVar1;
  uint2 local_res8 [4];
  uint4 local_res10 [6];

  local_res8[0] = param_1;
  iVar1 = dcrt::lowio_ensure_console_output_initialized();
  if (iVar1 != 0) {
    local_res10[0] = 0;
    iVar1 = dcrt::write_console(local_res8,1,local_res10);
    if (iVar1 != 0) {
      return local_res8[0];
    }
  }
  return 0xffff;
}
```
