# Function `_free_osfhnd` at `0x14000C0F8`

## Function information

- **Entry address:** `0x14000C0F8`
- **Name:** `_free_osfhnd`
- **Namespace:** `Global`
- **Signature:** `int4 __cdecl _free_osfhnd(int4 param_1)`
- **Body ranges:** `0x14000C0F8-0x14000C1B1`
- **Body address count:** `186`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `3`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [__doserrno.md](__doserrno.md) — `__doserrno` at `0x140002B98`
- [_errno.md](_errno.md) — `_errno` at `0x140002BBC`
- [_query_app_type.md](_query_app_type.md) — `_query_app_type` at `0x14000D240`

### Calling functions

- [_close_nolock_internal.md](_close_nolock_internal.md) — `_close_nolock_internal` at `0x14000D440`

</details>

## Low p-code

- **Original instructions:** `52`
- **P-code instructions (operations):** `290`

<details>
<summary>Expand low p-code</summary>

### `0x14000C0F8` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000C0FD` `MOV qword ptr [RSP + 0x10],RSI`

```text
unique_9D00:8 = INT_ADD(0x10:8, RSP)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000C102` `MOV qword ptr [RSP + 0x18],RDI`

```text
unique_9D00:8 = INT_ADD(0x18:8, RSP)
unique_D500:8 = COPY(RDI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000C107` `PUSH R14`

```text
unique_4F900:8 = COPY(R14)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000C109` `SUB RSP,0x20`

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

### `0x14000C10D` `MOVSXD RBX,ECX`

```text
RBX = INT_SEXT(ECX)
```

### `0x14000C110` `TEST ECX,ECX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3300:4 = INT_AND(ECX, ECX)
SF = INT_SLESS(unique_D3300:4, 0x0:4)
ZF = INT_EQUAL(unique_D3300:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D3300:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C112` `JS 0x14000c186`

```text
CBRANCH(ram[0x14000C186]:8, SF)
```

### `0x14000C114` `CMP EBX,dword ptr [0x14001a9d0]`

```text
unique_7A600:4 = COPY(ram[0x14001A9D0]:4)
CF = INT_LESS(EBX, unique_7A600:4)
OF = INT_SBORROW(EBX, unique_7A600:4)
unique_7A800:4 = INT_SUB(EBX, unique_7A600:4)
SF = INT_SLESS(unique_7A800:4, 0x0:4)
ZF = INT_EQUAL(unique_7A800:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A800:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C11A` `JNC 0x14000c186`

```text
unique_24D00:1 = BOOL_NEGATE(CF)
CBRANCH(ram[0x14000C186]:8, unique_24D00:1)
```

### `0x14000C11C` `MOV RAX,RBX`

```text
RAX = COPY(RBX)
```

### `0x14000C11F` `LEA R14,[0x14001a5d0]`

```text
R14 = COPY(0x14001A5D0:8)
```

### `0x14000C126` `AND EAX,0x3f`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EAX = INT_AND(EAX, 0x3F:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C129` `MOV RSI,RBX`

```text
RSI = COPY(RBX)
```

### `0x14000C12C` `SHR RSI,0x6`

```text
unique_CF800:4 = INT_AND(0x6:4, 0x3F:4)
unique_CF900:8 = COPY(RSI)
RSI = INT_RIGHT(RSI, unique_CF800:4)
unique_5BE00:1 = INT_EQUAL(unique_CF800:4, 0x0:4)
unique_5BF00:4 = INT_SUB(unique_CF800:4, 0x1:4)
unique_5C000:8 = INT_RIGHT(unique_CF900:8, unique_5BF00:4)
unique_5C100:8 = INT_AND(unique_5C000:8, 0x1:8)
unique_5C200:1 = INT_NOTEQUAL(unique_5C100:8, 0x0:8)
unique_0:1 = COPY(unique_5BE00:1)
unique_100:1 = INT_MULT(unique_0:1, CF)
unique_200:1 = BOOL_NEGATE(unique_5BE00:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5C200:1)
CF = INT_OR(unique_100:1, unique_400:1)
unique_5C300:1 = INT_EQUAL(unique_CF800:4, 0x1:4)
unique_5C400:1 = INT_SLESS(unique_CF900:8, 0x0:8)
unique_0:1 = COPY(unique_5C300:1)
unique_100:1 = INT_MULT(unique_0:1, 0x0:1)
unique_200:1 = BOOL_NEGATE(unique_5C300:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5C400:1)
OF = INT_OR(unique_100:1, unique_400:1)
unique_58800:1 = INT_NOTEQUAL(unique_CF800:4, 0x0:4)
unique_58A00:1 = INT_SLESS(RSI, 0x0:8)
unique_58B00:1 = BOOL_NEGATE(unique_58800:1)
unique_58C00:1 = INT_AND(unique_58B00:1, SF)
unique_58D00:1 = INT_AND(unique_58800:1, unique_58A00:1)
SF = INT_OR(unique_58C00:1, unique_58D00:1)
unique_59000:1 = INT_EQUAL(RSI, 0x0:8)
unique_59100:1 = BOOL_NEGATE(unique_58800:1)
unique_59200:1 = INT_AND(unique_59100:1, ZF)
unique_59300:1 = INT_AND(unique_58800:1, unique_59000:1)
ZF = INT_OR(unique_59200:1, unique_59300:1)
unique_59500:8 = INT_AND(RSI, 0xFF:8)
unique_59600:1 = POPCOUNT(unique_59500:8)
unique_59700:1 = INT_AND(unique_59600:1, 0x1:1)
unique_59900:1 = INT_EQUAL(unique_59700:1, 0x0:1)
unique_59A00:1 = BOOL_NEGATE(unique_58800:1)
unique_59B00:1 = INT_AND(unique_59A00:1, PF)
unique_59C00:1 = INT_AND(unique_58800:1, unique_59900:1)
PF = INT_OR(unique_59B00:1, unique_59C00:1)
```

### `0x14000C130` `LEA RDI,[RAX + RAX*0x8]`

```text
unique_9300:8 = INT_MULT(RAX, 0x8:8)
unique_9500:8 = INT_ADD(RAX, unique_9300:8)
RDI = COPY(unique_9500:8)
```

### `0x14000C134` `MOV RAX,qword ptr [R14 + RSI*0x8]`

```text
unique_9300:8 = INT_MULT(RSI, 0x8:8)
unique_9500:8 = INT_ADD(R14, unique_9300:8)
unique_23E00:8 = LOAD(ram, unique_9500:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000C138` `TEST byte ptr [RAX + RDI*0x8 + 0x38],0x1`

```text
unique_9E00:8 = INT_ADD(0x38:8, RAX)
unique_9F00:8 = INT_MULT(RDI, 0x8:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_23B00:1 = LOAD(ram, unique_A100:8)
unique_D2700:1 = INT_AND(unique_23B00:1, 0x1:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C13D` `JZ 0x14000c186`

```text
CBRANCH(ram[0x14000C186]:8, ZF)
```

### `0x14000C13F` `CMP qword ptr [RAX + RDI*0x8 + 0x28],-0x1`

```text
unique_9E00:8 = INT_ADD(0x28:8, RAX)
unique_9F00:8 = INT_MULT(RDI, 0x8:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_23E00:8 = LOAD(ram, unique_A100:8)
unique_78E00:8 = COPY(unique_23E00:8)
CF = INT_LESS(unique_78E00:8, 0xFFFFFFFFFFFFFFFF:8)
OF = INT_SBORROW(unique_78E00:8, 0xFFFFFFFFFFFFFFFF:8)
unique_79000:8 = INT_SUB(unique_78E00:8, 0xFFFFFFFFFFFFFFFF:8)
SF = INT_SLESS(unique_79000:8, 0x0:8)
ZF = INT_EQUAL(unique_79000:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79000:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C145` `JZ 0x14000c186`

```text
CBRANCH(ram[0x14000C186]:8, ZF)
```

### `0x14000C147` `CALL 0x14000d240`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000C14C:8)
CALL(ram[0x14000D240]:8)
```

### `0x14000C14C` `CMP EAX,0x1`

```text
unique_78B00:4 = COPY(EAX)
CF = INT_LESS(unique_78B00:4, 0x1:4)
OF = INT_SBORROW(unique_78B00:4, 0x1:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x1:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C14F` `JNZ 0x14000c178`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000C178]:8, unique_24F00:1)
```

### `0x14000C151` `TEST EBX,EBX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3300:4 = INT_AND(EBX, EBX)
SF = INT_SLESS(unique_D3300:4, 0x0:4)
ZF = INT_EQUAL(unique_D3300:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D3300:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C153` `JZ 0x14000c16b`

```text
CBRANCH(ram[0x14000C16B]:8, ZF)
```

### `0x14000C155` `SUB EBX,EAX`

```text
CF = INT_LESS(EBX, EAX)
OF = INT_SBORROW(EBX, EAX)
EBX = INT_SUB(EBX, EAX)
RBX = INT_ZEXT(EBX)
SF = INT_SLESS(EBX, 0x0:4)
ZF = INT_EQUAL(EBX, 0x0:4)
unique_58300:4 = INT_AND(EBX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C157` `JZ 0x14000c164`

```text
CBRANCH(ram[0x14000C164]:8, ZF)
```

### `0x14000C159` `CMP EBX,EAX`

```text
unique_7A300:4 = COPY(EAX)
CF = INT_LESS(EBX, unique_7A300:4)
OF = INT_SBORROW(EBX, unique_7A300:4)
unique_7A500:4 = INT_SUB(EBX, unique_7A300:4)
SF = INT_SLESS(unique_7A500:4, 0x0:4)
ZF = INT_EQUAL(unique_7A500:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A500:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C15B` `JNZ 0x14000c178`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000C178]:8, unique_24F00:1)
```

### `0x14000C15D` `MOV ECX,0xfffffff4`

```text
RCX = COPY(0xFFFFFFF4:8)
```

### `0x14000C162` `JMP 0x14000c170`

```text
BRANCH(ram[0x14000C170]:8)
```

### `0x14000C164` `MOV ECX,0xfffffff5`

```text
RCX = COPY(0xFFFFFFF5:8)
```

### `0x14000C169` `JMP 0x14000c170`

```text
BRANCH(ram[0x14000C170]:8)
```

### `0x14000C16B` `MOV ECX,0xfffffff6`

```text
RCX = COPY(0xFFFFFFF6:8)
```

### `0x14000C170` `XOR EDX,EDX`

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

### `0x14000C172` `CALL qword ptr [0x14000e198]`

```text
unique_75000:8 = COPY(ram[0x14000E198]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000C178:8)
CALLIND(unique_75000:8)
```

### `0x14000C178` `MOV RAX,qword ptr [R14 + RSI*0x8]`

```text
unique_9300:8 = INT_MULT(RSI, 0x8:8)
unique_9500:8 = INT_ADD(R14, unique_9300:8)
unique_23E00:8 = LOAD(ram, unique_9500:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000C17C` `OR qword ptr [RAX + RDI*0x8 + 0x28],-0x1`

```text
unique_9E00:8 = INT_ADD(0x28:8, RAX)
unique_9F00:8 = INT_MULT(RDI, 0x8:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D500:8 = LOAD(ram, unique_A100:8)
unique_D500:8 = INT_OR(unique_D500:8, 0xFFFFFFFFFFFFFFFF:8)
STORE(ram, unique_A100:8, unique_D500:8)
unique_D500:8 = LOAD(ram, unique_A100:8)
SF = INT_SLESS(unique_D500:8, 0x0:8)
unique_D500:8 = LOAD(ram, unique_A100:8)
ZF = INT_EQUAL(unique_D500:8, 0x0:8)
unique_D500:8 = LOAD(ram, unique_A100:8)
unique_58300:8 = INT_AND(unique_D500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C182` `XOR EAX,EAX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EAX = INT_XOR(EAX, EAX)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C184` `JMP 0x14000c19c`

```text
BRANCH(ram[0x14000C19C]:8)
```

### `0x14000C186` `CALL 0x140002bbc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000C18B:8)
CALL(ram[0x140002BBC]:8)
```

### `0x14000C18B` `MOV dword ptr [RAX],0x9`

```text
unique_D400:4 = COPY(0x9:4)
STORE(ram, RAX, unique_D400:4)
```

### `0x14000C191` `CALL 0x140002b98`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000C196:8)
CALL(ram[0x140002B98]:8)
```

### `0x14000C196` `AND dword ptr [RAX],0x0`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D400:4 = LOAD(ram, RAX)
unique_D400:4 = INT_AND(unique_D400:4, 0x0:4)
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
```

### `0x14000C199` `OR EAX,0xffffffff`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EAX = INT_OR(EAX, 0xFFFFFFFF:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C19C` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x14000C1A1` `MOV RSI,qword ptr [RSP + 0x38]`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RSI = COPY(unique_23E00:8)
```

### `0x14000C1A6` `MOV RDI,qword ptr [RSP + 0x40]`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RDI = COPY(unique_23E00:8)
```

### `0x14000C1AB` `ADD RSP,0x20`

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

### `0x14000C1AF` `POP R14`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R14 = COPY(unique_A7200:8)
```

### `0x14000C1B1` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1`<br>Return type | [`int4`](types/int4.md) |

## Decompiled C

```c
#include "functions/FUN_14000C0F8/FUN_14000C0F8.h"
#include "types/builtins.h"
#include "types/pdb/crt/crt.h"
#include "functions/FUN_140002B98/FUN_140002B98.h"
#include "functions/FUN_140002BBC/FUN_140002BBC.h"
#include "functions/FUN_14000D240/FUN_14000D240.h"
#include "globals/data/_global/default.h"


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int4 __cdecl _free_osfhnd(int4 param_1)

{
  uint4 uVar1;
  crt::app_type cVar2;
  int4* piVar3;
  uint4* puVar4;
  undefined8 xVar5;

  if ((-1 < param_1) && ((uint4)param_1 < (uint4)_nhandle)) {
    uVar1 = param_1 & 0x3f;
    if (((__pioinfo[(uint8)(int8)param_1 >> 6][uVar1].osfile & 1) != 0) &&
       (__pioinfo[(uint8)(int8)param_1 >> 6][uVar1].osfhnd != -1)) {
      cVar2 = _query_app_type();
      if (cVar2 == ::crt::app_type::_crt_console_app) {
        if (param_1 == 0) {
          xVar5 = 0xfffffff6;
        }
        else if (param_1 == 1) {
          xVar5 = 0xfffffff5;
        }
        else {
          if (param_1 != 2) goto code_r0x00014000c178;
          xVar5 = 0xfffffff4;
        }
        __imp_SetStdHandle(xVar5,0);
      }
code_r0x00014000c178:
      __pioinfo[(uint8)(int8)param_1 >> 6][uVar1].osfhnd = -1;
      return 0;
    }
  }
  piVar3 = _errno();
  *piVar3 = 9;
  puVar4 = __doserrno();
  *puVar4 = 0;
  return -1;
}
```
