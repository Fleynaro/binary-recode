# Function `__chkstk` at `0x14000B270`

## Function information

- **Entry address:** `0x14000B270`
- **Name:** `__chkstk`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl __chkstk(void)`
- **Body ranges:** `0x14000B270-0x14000B2BD`
- **Body address count:** `78`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `0`
- **Calling functions:** `5`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- None

### Calling functions

- [acrt__GetStringTypeA.md](acrt__GetStringTypeA.md) — `GetStringTypeA` at `0x140004E74`
- [acrt__LCMapStringA_stat.md](acrt__LCMapStringA_stat.md) — `LCMapStringA_stat` at `0x1400055C4`
- [write_text_ansi_nolock.md](write_text_ansi_nolock.md) — `write_text_ansi_nolock` at `0x14000C9A0`
- [write_text_utf16le_nolock.md](write_text_utf16le_nolock.md) — `write_text_utf16le_nolock` at `0x14000CAA8`
- [write_text_utf8_nolock.md](write_text_utf8_nolock.md) — `write_text_utf8_nolock` at `0x14000CBC4`

</details>

## Low p-code

- **Original instructions:** `19`
- **P-code instructions (operations):** `95`

<details>
<summary>Expand low p-code</summary>

### `0x14000B270` `SUB RSP,0x10`

```text
CF = INT_LESS(RSP, 0x10:8)
OF = INT_SBORROW(RSP, 0x10:8)
RSP = INT_SUB(RSP, 0x10:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B274` `MOV qword ptr [RSP],R10`

```text
unique_D500:8 = COPY(R10)
STORE(ram, RSP, unique_D500:8)
```

### `0x14000B278` `MOV qword ptr [RSP + 0x8],R11`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(R11)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000B27D` `XOR R11,R11`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R11 = INT_XOR(R11, R11)
SF = INT_SLESS(R11, 0x0:8)
ZF = INT_EQUAL(R11, 0x0:8)
unique_58300:8 = INT_AND(R11, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B280` `LEA R10,[RSP + 0x18]`

```text
unique_9D00:8 = INT_ADD(0x18:8, RSP)
R10 = COPY(unique_9D00:8)
```

### `0x14000B285` `SUB R10,RAX`

```text
CF = INT_LESS(R10, RAX)
OF = INT_SBORROW(R10, RAX)
R10 = INT_SUB(R10, RAX)
SF = INT_SLESS(R10, 0x0:8)
ZF = INT_EQUAL(R10, 0x0:8)
unique_58300:8 = INT_AND(R10, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B288` `CMOVC R10,R11`

```text
unique_77200:8 = COPY(R11)
unique_77300:1 = BOOL_NEGATE(CF)
CBRANCH(ram[0x14000B28C]:8, unique_77300:1)
R10 = COPY(unique_77200:8)
```

### `0x14000B28C` `MOV R11,qword ptr GS:[0x10]`

```text
unique_C900:8 = INT_ADD(GS_OFFSET, 0x10:8)
unique_23E00:8 = LOAD(ram, unique_C900:8)
R11 = COPY(unique_23E00:8)
```

### `0x14000B295` `CMP R10,R11`

```text
unique_7A900:8 = COPY(R11)
CF = INT_LESS(R10, unique_7A900:8)
OF = INT_SBORROW(R10, unique_7A900:8)
unique_7AB00:8 = INT_SUB(R10, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B298` `JNC 0x14000b2b0`

```text
unique_24D00:1 = BOOL_NEGATE(CF)
CBRANCH(ram[0x14000B2B0]:8, unique_24D00:1)
```

### `0x14000B29A` `AND R10W,0xf000`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R10W = INT_AND(R10W, 0xF000:2)
SF = INT_SLESS(R10W, 0x0:2)
ZF = INT_EQUAL(R10W, 0x0:2)
unique_58300:2 = INT_AND(R10W, 0xFF:2)
unique_58400:1 = POPCOUNT(unique_58300:2)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B2A0` `LEA R11,[R11 + -0x1000]`

```text
unique_9100:8 = INT_ADD(R11, 0xFFFFFFFFFFFFF000:8)
R11 = COPY(unique_9100:8)
```

### `0x14000B2A7` `MOV byte ptr [R11],0x0`

```text
unique_D200:1 = COPY(0x0:1)
STORE(ram, R11, unique_D200:1)
```

### `0x14000B2AB` `CMP R10,R11`

```text
unique_7A900:8 = COPY(R11)
CF = INT_LESS(R10, unique_7A900:8)
OF = INT_SBORROW(R10, unique_7A900:8)
unique_7AB00:8 = INT_SUB(R10, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B2AE` `JNZ 0x14000b2a0`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000B2A0]:8, unique_24F00:1)
```

### `0x14000B2B0` `MOV R10,qword ptr [RSP]`

```text
unique_23E00:8 = LOAD(ram, RSP)
R10 = COPY(unique_23E00:8)
```

### `0x14000B2B4` `MOV R11,qword ptr [RSP + 0x8]`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
R11 = COPY(unique_23E00:8)
```

### `0x14000B2B9` `ADD RSP,0x10`

```text
CF = INT_CARRY(RSP, 0x10:8)
OF = INT_SCARRY(RSP, 0x10:8)
RSP = INT_ADD(RSP, 0x10:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B2BD` `RET`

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
#include "functions/FUN_14000B270/FUN_14000B270.h"
#include "types/builtins.h"


/* WARNING: This is an inlined function */

void_t __cdecl __chkstk(void)

{
  undefined1 *in_RAX;
  undefined1 *pxVar1;
  undefined1 *pxVar2;
  int8 unaff_GS_OFFSET;
  undefined1 local_res8 [32];

  pxVar1 = local_res8 + -(int8)in_RAX;
  if (local_res8 < in_RAX) {
    pxVar1 = 0;
  }
  pxVar2 = *(undefined1 **)(unaff_GS_OFFSET + 0x10);
  if (pxVar1 < pxVar2) {
    do {
      pxVar2 = pxVar2 + -0x1000;
      *pxVar2 = 0;
    } while ((undefined1 *)(reinterpret_cast<uint8>(pxVar1) & 0xfffffffffffff000) != pxVar2);
  }
  return;
}
```
