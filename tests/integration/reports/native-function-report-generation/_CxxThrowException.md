# Function `_CxxThrowException` at `0x140005D1C`

## Function information

- **Entry address:** `0x140005D1C`
- **Name:** `_CxxThrowException`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl _CxxThrowException(void_t* param_1, ::_s__ThrowInfo* param_2)`
- **Body ranges:** `0x140005D1C-0x140005DBB`
- **Body address count:** `160`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `true`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `0`
- **Calling functions:** `3`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- None

### Calling functions

- [exception_throwing_fixture.md](exception_throwing_fixture.md) — `exception_throwing_fixture` at `0x140002220`
- [FindHandler___FrameHandler3.md](FindHandler___FrameHandler3.md) — `FindHandler___FrameHandler3` at `0x140008348`
- [FindHandler___FrameHandler4.md](FindHandler___FrameHandler4.md) — `FindHandler___FrameHandler4` at `0x140008820`

</details>

## Low p-code

- **Original instructions:** `42`
- **P-code instructions (operations):** `154`

<details>
<summary>Expand low p-code</summary>

### `0x140005D1C` `MOV qword ptr [RSP + 0x18],RBX`

```text
unique_9D00:8 = INT_ADD(0x18:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140005D21` `MOV qword ptr [RSP + 0x20],RSI`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140005D26` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140005D27` `SUB RSP,0x50`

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

### `0x140005D2B` `MOV RBX,RDX`

```text
RBX = COPY(RDX)
```

### `0x140005D2E` `MOV RSI,RCX`

```text
RSI = COPY(RCX)
```

### `0x140005D31` `MOV EDI,0x19930520`

```text
RDI = COPY(0x19930520:8)
```

### `0x140005D36` `TEST RDX,RDX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RDX, RDX)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005D39` `JZ 0x140005d58`

```text
CBRANCH(ram[0x140005D58]:8, ZF)
```

### `0x140005D3B` `TEST byte ptr [RDX],0x10`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_23B00:1 = LOAD(ram, RDX)
unique_D2700:1 = INT_AND(unique_23B00:1, 0x10:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005D3E` `JZ 0x140005d58`

```text
CBRANCH(ram[0x140005D58]:8, ZF)
```

### `0x140005D40` `MOV RCX,qword ptr [RCX]`

```text
unique_23E00:8 = LOAD(ram, RCX)
RCX = COPY(unique_23E00:8)
```

### `0x140005D43` `SUB RCX,0x8`

```text
CF = INT_LESS(RCX, 0x8:8)
OF = INT_SBORROW(RCX, 0x8:8)
RCX = INT_SUB(RCX, 0x8:8)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005D47` `MOV RAX,qword ptr [RCX]`

```text
unique_23E00:8 = LOAD(ram, RCX)
RAX = COPY(unique_23E00:8)
```

### `0x140005D4A` `MOV RBX,qword ptr [RAX + 0x30]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x30:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RBX = COPY(unique_23E00:8)
```

### `0x140005D4E` `MOV RAX,qword ptr [RAX + 0x40]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x40:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x140005D52` `CALL qword ptr [0x14000e1f0]`

```text
unique_75000:8 = COPY(ram[0x14000E1F0]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140005D58:8)
CALLIND(unique_75000:8)
```

### `0x140005D58` `LEA RDX,[RSP + 0x20]`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
RDX = COPY(unique_9D00:8)
```

### `0x140005D5D` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x140005D60` `CALL qword ptr [0x14000e158]`

```text
unique_75000:8 = COPY(ram[0x14000E158]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140005D66:8)
CALLIND(unique_75000:8)
```

### `0x140005D66` `MOV qword ptr [RSP + 0x20],RAX`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140005D6B` `TEST RBX,RBX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RBX, RBX)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005D6E` `JZ 0x140005d7f`

```text
CBRANCH(ram[0x140005D7F]:8, ZF)
```

### `0x140005D70` `TEST byte ptr [RBX],0x8`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_23B00:1 = LOAD(ram, RBX)
unique_D2700:1 = INT_AND(unique_23B00:1, 0x8:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005D73` `JNZ 0x140005d7a`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140005D7A]:8, unique_24F00:1)
```

### `0x140005D75` `TEST RAX,RAX`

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

### `0x140005D78` `JNZ 0x140005d7f`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140005D7F]:8, unique_24F00:1)
```

### `0x140005D7A` `MOV EDI,0x1994000`

```text
RDI = COPY(0x1994000:8)
```

### `0x140005D7F` `MOV EDX,0x1`

```text
RDX = COPY(0x1:8)
```

### `0x140005D84` `MOV qword ptr [RSP + 0x28],RDI`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D500:8 = COPY(RDI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140005D89` `LEA R9,[RSP + 0x28]`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
R9 = COPY(unique_9D00:8)
```

### `0x140005D8E` `MOV qword ptr [RSP + 0x30],RSI`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140005D93` `MOV ECX,0xe06d7363`

```text
RCX = COPY(0xE06D7363:8)
```

### `0x140005D98` `MOV qword ptr [RSP + 0x38],RBX`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140005D9D` `MOV qword ptr [RSP + 0x40],RAX`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140005DA2` `LEA R8D,[RDX + 0x3]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x3:8)
R8D = SUBPIECE(unique_8F00:8, 0x0:4)
R8 = INT_ZEXT(R8D)
```

### `0x140005DA6` `CALL qword ptr [0x14000e160]`

```text
unique_75000:8 = COPY(ram[0x14000E160]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140005DAC:8)
CALLIND(unique_75000:8)
```

### `0x140005DAC` `MOV RBX,qword ptr [RSP + 0x70]`

```text
unique_9D00:8 = INT_ADD(0x70:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x140005DB1` `MOV RSI,qword ptr [RSP + 0x78]`

```text
unique_9D00:8 = INT_ADD(0x78:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RSI = COPY(unique_23E00:8)
```

### `0x140005DB6` `ADD RSP,0x50`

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

### `0x140005DBA` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x140005DBB` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_2` | `PdbFunctionType_9078` |
| Parameter `param_1` | `PdbVoidPointer` |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_140005D1C/FUN_140005D1C.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"
#include "globals/rdata/guard/default.h"


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

[[noreturn]] void_t __cdecl _CxxThrowException(void_t* param_1, ::_s__ThrowInfo* param_2)

{
  undefined8 xVar1;
  int8 local_38;
  undefined8 local_30;
  void_t* local_28;
  _s__ThrowInfo* local_20;
  int8 local_18;

  xVar1 = 0x19930520;
  if ((param_2 != 0) && ((param_2->attributes & 0x10) != 0)) {
    param_2 = *(_s__ThrowInfo* *)(*(int8 *)(*(int8 *)param_1 + -8) + 0x30);
    (*::re::unverified_call_target(reinterpret_cast<void (*)(void)>(guard::dispatch_icall_fptr)))();
  }
  local_38 = __imp_RtlPcToFileHeader(param_2,&local_38);
  if ((param_2 != 0) && (((param_2->attributes & 8) != 0 || (local_38 == 0)))) {
    xVar1 = 0x1994000;
  }
  local_30 = xVar1;
  local_28 = param_1;
  local_20 = param_2;
  local_18 = local_38;
                    /* WARNING: Subroutine does not return */
  __imp_RaiseException(0xe06d7363,1,4,&local_30);
}
```
