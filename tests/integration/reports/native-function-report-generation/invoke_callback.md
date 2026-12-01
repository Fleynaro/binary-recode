# Function `invoke_callback` at `0x140001290`

## Function information

- **Entry address:** `0x140001290`
- **Name:** `invoke_callback`
- **Namespace:** `Global`
- **Signature:** `uint4 __cdecl invoke_callback(uint4 param_1, uint4 param_2)`
- **Body ranges:** `0x140001290-0x1400012A4`
- **Body address count:** `21`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `0`
- **Calling functions:** `2`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- None

### Calling functions

- [engine__tick.md](engine__tick.md) — `tick` at `0x1400018B0`
- [fixture_entry.md](fixture_entry.md) — `fixture_entry` at `0x140001C30`

</details>

## Low p-code

- **Original instructions:** `6`
- **P-code instructions (operations):** `20`

<details>
<summary>Expand low p-code</summary>

### `0x140001290` `MOV EAX,ECX`

```text
EAX = COPY(ECX)
RAX = INT_ZEXT(EAX)
```

### `0x140001292` `LEA RCX,[0x140015b00]`

```text
RCX = COPY(0x140015B00:8)
```

### `0x140001299` `AND EAX,0x3`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EAX = INT_AND(EAX, 0x3:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000129C` `MOV RAX,qword ptr [RCX + RAX*0x8]`

```text
unique_9300:8 = INT_MULT(RAX, 0x8:8)
unique_9500:8 = INT_ADD(RCX, unique_9300:8)
unique_23E00:8 = LOAD(ram, unique_9500:8)
RAX = COPY(unique_23E00:8)
```

### `0x1400012A0` `MOV ECX,EDX`

```text
ECX = COPY(EDX)
RCX = INT_ZEXT(ECX)
```

### `0x1400012A2` `JMP RAX`

```text
BRANCHIND(RAX)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1`<br>Parameter `param_2`<br>Return type | [`uint4`](types/uint4.md) |

## Decompiled C

```c
#include "functions/FUN_140001290/FUN_140001290.h"
#include "types/builtins.h"


/* WARNING (jumptable): Removing unreachable block (ram,0x0001400010f0) */
/* WARNING (jumptable): Removing unreachable block (ram,0x0001400010e0) */
/* WARNING (jumptable): Removing unreachable block (ram,0x000140001100) */

uint4 __cdecl invoke_callback(uint4 param_1,uint4 param_2)

{
                    /* WARNING: Switch is manually overridden */
  switch(param_1 & 3) {
  default:
    return param_2 + 0x11;
  case 1:
    return param_2 << 3 | param_2 >> 0x1d;
  case 2:
    return (param_2 ^ 0xffa5a5a5) & 0xffffff;
  }
}
```
