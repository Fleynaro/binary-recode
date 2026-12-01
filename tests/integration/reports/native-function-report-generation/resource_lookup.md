# Function `resource_lookup` at `0x1400013F0`

## Function information

- **Entry address:** `0x1400013F0`
- **Name:** `resource_lookup`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl resource_lookup(void)`
- **Body ranges:** `0x1400013F0-0x140001467`
- **Body address count:** `120`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `0`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- None

### Calling functions

- [fixture_entry.md](fixture_entry.md) — `fixture_entry` at `0x140001C30`

</details>

## Low p-code

- **Original instructions:** `27`
- **P-code instructions (operations):** `104`

<details>
<summary>Expand low p-code</summary>

### `0x1400013F0` `MOV RAX,RSP`

```text
RAX = COPY(RSP)
```

### `0x1400013F3` `SUB RSP,0xa8`

```text
CF = INT_LESS(RSP, 0xA8:8)
OF = INT_SBORROW(RSP, 0xA8:8)
RSP = INT_SUB(RSP, 0xA8:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400013FA` `XORPS XMM0, XMM0`

```text
XMM0_Da = INT_XOR(XMM0_Da, XMM0_Da)
XMM0_Db = INT_XOR(XMM0_Db, XMM0_Db)
XMM0_Dc = INT_XOR(XMM0_Dc, XMM0_Dc)
XMM0_Dd = INT_XOR(XMM0_Dd, XMM0_Dd)
```

### `0x1400013FD` `LEA R8,[RSP + 0x20]`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
R8 = COPY(unique_9D00:8)
```

### `0x140001402` `MOVUPS xmmword ptr [RSP + 0x20], XMM0`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_9D00:8, unique_D700:16)
```

### `0x140001407` `MOV R9D,0x40`

```text
R9 = COPY(0x40:8)
```

### `0x14000140D` `XOR ECX,ECX`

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

### `0x14000140F` `MOVUPS xmmword ptr [RAX + -0x78], XMM0`

```text
unique_8F00:8 = INT_ADD(RAX, 0xFFFFFFFFFFFFFF88:8)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x140001413` `MOVUPS xmmword ptr [RAX + -0x68], XMM0`

```text
unique_8F00:8 = INT_ADD(RAX, 0xFFFFFFFFFFFFFF98:8)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x140001417` `LEA EDX,[R9 + 0x25]`

```text
unique_8F00:8 = INT_ADD(R9, 0x25:8)
EDX = SUBPIECE(unique_8F00:8, 0x0:4)
RDX = INT_ZEXT(EDX)
```

### `0x14000141B` `MOVUPS xmmword ptr [RAX + -0x58], XMM0`

```text
unique_8F00:8 = INT_ADD(RAX, 0xFFFFFFFFFFFFFFA8:8)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x14000141F` `MOVUPS xmmword ptr [RAX + -0x48], XMM0`

```text
unique_8F00:8 = INT_ADD(RAX, 0xFFFFFFFFFFFFFFB8:8)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x140001423` `MOVUPS xmmword ptr [RAX + -0x38], XMM0`

```text
unique_8F00:8 = INT_ADD(RAX, 0xFFFFFFFFFFFFFFC8:8)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x140001427` `MOVUPS xmmword ptr [RAX + -0x28], XMM0`

```text
unique_8F00:8 = INT_ADD(RAX, 0xFFFFFFFFFFFFFFD8:8)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x14000142B` `MOVUPS xmmword ptr [RAX + -0x18], XMM0`

```text
unique_8F00:8 = INT_ADD(RAX, 0xFFFFFFFFFFFFFFE8:8)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x14000142F` `CALL qword ptr [0x14000e1d8]`

```text
unique_75000:8 = COPY(ram[0x14000E1D8]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001435:8)
CALLIND(unique_75000:8)
```

### `0x140001435` `MOV R9D,0x40`

```text
R9 = COPY(0x40:8)
```

### `0x14000143B` `LEA R8,[RSP + 0x20]`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
R8 = COPY(unique_9D00:8)
```

### `0x140001440` `XOR ECX,ECX`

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

### `0x140001442` `MOV dword ptr [0x140019ac4],EAX`

```text
ram[0x140019AC4]:4 = COPY(EAX)
```

### `0x140001448` `LEA EDX,[R9 + 0x26]`

```text
unique_8F00:8 = INT_ADD(R9, 0x26:8)
EDX = SUBPIECE(unique_8F00:8, 0x0:4)
RDX = INT_ZEXT(EDX)
```

### `0x14000144C` `CALL qword ptr [0x14000e1d8]`

```text
unique_75000:8 = COPY(ram[0x14000E1D8]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001452:8)
CALLIND(unique_75000:8)
```

### `0x140001452` `MOV ECX,dword ptr [0x140019ac4]`

```text
ECX = COPY(ram[0x140019AC4]:4)
RCX = INT_ZEXT(ECX)
```

### `0x140001458` `ADD EAX,ECX`

```text
CF = INT_CARRY(EAX, ECX)
OF = INT_SCARRY(EAX, ECX)
EAX = INT_ADD(EAX, ECX)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000145A` `MOV dword ptr [0x140019ac4],EAX`

```text
ram[0x140019AC4]:4 = COPY(EAX)
```

### `0x140001460` `ADD RSP,0xa8`

```text
CF = INT_CARRY(RSP, 0xA8:8)
OF = INT_SCARRY(RSP, 0xA8:8)
RSP = INT_ADD(RSP, 0xA8:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001467` `RET`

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
#include "functions/FUN_1400013F0/FUN_1400013F0.h"
#include "types/builtins.h"
#include "globals/data/engine/default.h"


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void_t __cdecl resource_lookup(void)

{
  int4 iVar1;
  undefined8 local_88;
  undefined8 xStack_80;
  undefined8 local_78;
  undefined8 xStack_70;
  undefined8 local_68;
  undefined8 xStack_60;
  undefined8 local_58;
  undefined8 xStack_50;
  undefined8 local_48;
  undefined8 xStack_40;
  undefined8 local_38;
  undefined8 xStack_30;
  undefined8 local_28;
  undefined8 xStack_20;
  undefined8 local_18;
  undefined8 xStack_10;

  local_88 = 0;
  xStack_80 = 0;
  local_78 = 0;
  xStack_70 = 0;
  local_68 = 0;
  xStack_60 = 0;
  local_58 = 0;
  xStack_50 = 0;
  local_48 = 0;
  xStack_40 = 0;
  local_38 = 0;
  xStack_30 = 0;
  local_28 = 0;
  xStack_20 = 0;
  local_18 = 0;
  xStack_10 = 0;
  engine::state = __imp_LoadStringW(static_cast<void_t*>(nullptr),0x65,&local_88,0x40);
  iVar1 = __imp_LoadStringW(static_cast<void_t*>(nullptr),0x66,&local_88,0x40);
  engine::state = iVar1 + engine::state;
  return;
}
```
