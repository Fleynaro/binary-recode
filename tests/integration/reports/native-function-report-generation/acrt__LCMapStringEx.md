# Function `acrt::LCMapStringEx` at `0x140003DE0`

## Function information

- **Entry address:** `0x140003DE0`
- **Name:** `acrt::LCMapStringEx`
- **Namespace:** `acrt`
- **Signature:** `int4 __cdecl LCMapStringEx(wchar_t* param_1, uint4 param_2, wchar_t* param_3, int4 param_4, wchar_t* param_5, int4 param_6, ::_nlsversioninfo* param_7, void_t* param_8, int8 param_9)`
- **Body ranges:** `0x140003DE0-0x140003ED1`
- **Body address count:** `242`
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

- [try_get_function_slow.md](try_get_function_slow.md) — `try_get_function_slow` at `0x140003BAC`
- [acrt__LocaleNameToLCID.md](acrt__LocaleNameToLCID.md) — `acrt::LocaleNameToLCID` at `0x140003ED4`
- [guard__dispatch_icall.md](guard__dispatch_icall.md) — `dispatch_icall` at `0x14000D730`

### Calling functions

- [acrt__LCMapStringA_stat.md](acrt__LCMapStringA_stat.md) — `LCMapStringA_stat` at `0x1400055C4`

</details>

## Low p-code

- **Original instructions:** `57`
- **P-code instructions (operations):** `175`

<details>
<summary>Expand low p-code</summary>

### `0x140003DE0` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140003DE5` `MOV qword ptr [RSP + 0x10],RBP`

```text
unique_9D00:8 = INT_ADD(0x10:8, RSP)
unique_D500:8 = COPY(RBP)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140003DEA` `MOV qword ptr [RSP + 0x18],RSI`

```text
unique_9D00:8 = INT_ADD(0x18:8, RSP)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140003DEF` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140003DF0` `SUB RSP,0x50`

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

### `0x140003DF4` `MOV R10,qword ptr [0x14001c090]`

```text
R10 = COPY(ram[0x14001C090]:8)
```

### `0x140003DFB` `MOV EBX,R9D`

```text
EBX = COPY(R9D)
RBX = INT_ZEXT(EBX)
```

### `0x140003DFE` `MOV RDI,R8`

```text
RDI = COPY(R8)
```

### `0x140003E01` `MOV ESI,EDX`

```text
ESI = COPY(EDX)
RSI = INT_ZEXT(ESI)
```

### `0x140003E03` `MOV RBP,RCX`

```text
RBP = COPY(RCX)
```

### `0x140003E06` `CMP R10,-0x1`

```text
unique_78E00:8 = COPY(R10)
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

### `0x140003E0A` `JZ 0x140003e8b`

```text
CBRANCH(ram[0x140003E8B]:8, ZF)
```

### `0x140003E0C` `TEST R10,R10`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(R10, R10)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140003E0F` `JNZ 0x140003e37`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140003E37]:8, unique_24F00:1)
```

### `0x140003E11` `LEA R9,[0x14000f300]`

```text
R9 = COPY(0x14000F300:8)
```

### `0x140003E18` `LEA R8,[0x14000f2f8]`

```text
R8 = COPY(0x14000F2F8:8)
```

### `0x140003E1F` `LEA RDX,[0x14000f300]`

```text
RDX = COPY(0x14000F300:8)
```

### `0x140003E26` `LEA ECX,[R10 + 0x12]`

```text
unique_8F00:8 = INT_ADD(R10, 0x12:8)
ECX = SUBPIECE(unique_8F00:8, 0x0:4)
RCX = INT_ZEXT(ECX)
```

### `0x140003E2A` `CALL 0x140003bac`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140003E2F:8)
CALL(ram[0x140003BAC]:8)
```

### `0x140003E2F` `MOV R10,RAX`

```text
R10 = COPY(RAX)
```

### `0x140003E32` `TEST RAX,RAX`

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

### `0x140003E35` `JZ 0x140003e8b`

```text
CBRANCH(ram[0x140003E8B]:8, ZF)
```

### `0x140003E37` `MOV RCX,qword ptr [RSP + 0xa0]`

```text
unique_A600:8 = INT_ADD(0xA0:8, RSP)
unique_23E00:8 = LOAD(ram, unique_A600:8)
RCX = COPY(unique_23E00:8)
```

### `0x140003E3F` `MOV R9D,EBX`

```text
R9D = COPY(EBX)
R9 = INT_ZEXT(R9D)
```

### `0x140003E42` `MOV EAX,dword ptr [RSP + 0x88]`

```text
unique_A600:8 = INT_ADD(0x88:8, RSP)
unique_23D00:4 = LOAD(ram, unique_A600:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140003E49` `MOV R8,RDI`

```text
R8 = COPY(RDI)
```

### `0x140003E4C` `MOV qword ptr [RSP + 0x40],RCX`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140003E51` `MOV EDX,ESI`

```text
EDX = COPY(ESI)
RDX = INT_ZEXT(EDX)
```

### `0x140003E53` `MOV RCX,qword ptr [RSP + 0x98]`

```text
unique_A600:8 = INT_ADD(0x98:8, RSP)
unique_23E00:8 = LOAD(ram, unique_A600:8)
RCX = COPY(unique_23E00:8)
```

### `0x140003E5B` `MOV qword ptr [RSP + 0x38],RCX`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140003E60` `MOV RCX,qword ptr [RSP + 0x90]`

```text
unique_A600:8 = INT_ADD(0x90:8, RSP)
unique_23E00:8 = LOAD(ram, unique_A600:8)
RCX = COPY(unique_23E00:8)
```

### `0x140003E68` `MOV qword ptr [RSP + 0x30],RCX`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140003E6D` `MOV RCX,RBP`

```text
RCX = COPY(RBP)
```

### `0x140003E70` `MOV dword ptr [RSP + 0x28],EAX`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140003E74` `MOV RAX,qword ptr [RSP + 0x80]`

```text
unique_A600:8 = INT_ADD(0x80:8, RSP)
unique_23E00:8 = LOAD(ram, unique_A600:8)
RAX = COPY(unique_23E00:8)
```

### `0x140003E7C` `MOV qword ptr [RSP + 0x20],RAX`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140003E81` `MOV RAX,R10`

```text
RAX = COPY(R10)
```

### `0x140003E84` `CALL 0x14000d730`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140003E89:8)
CALL(ram[0x14000D730]:8)
```

### `0x140003E89` `JMP 0x140003ebd`

```text
BRANCH(ram[0x140003EBD]:8)
```

### `0x140003E8B` `XOR EDX,EDX`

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

### `0x140003E8D` `MOV RCX,RBP`

```text
RCX = COPY(RBP)
```

### `0x140003E90` `CALL 0x140003ed4`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140003E95:8)
CALL(ram[0x140003ED4]:8)
```

### `0x140003E95` `MOV ECX,EAX`

```text
ECX = COPY(EAX)
RCX = INT_ZEXT(ECX)
```

### `0x140003E97` `MOV R9D,EBX`

```text
R9D = COPY(EBX)
R9 = INT_ZEXT(R9D)
```

### `0x140003E9A` `MOV EAX,dword ptr [RSP + 0x88]`

```text
unique_A600:8 = INT_ADD(0x88:8, RSP)
unique_23D00:4 = LOAD(ram, unique_A600:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140003EA1` `MOV R8,RDI`

```text
R8 = COPY(RDI)
```

### `0x140003EA4` `MOV dword ptr [RSP + 0x28],EAX`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140003EA8` `MOV EDX,ESI`

```text
EDX = COPY(ESI)
RDX = INT_ZEXT(EDX)
```

### `0x140003EAA` `MOV RAX,qword ptr [RSP + 0x80]`

```text
unique_A600:8 = INT_ADD(0x80:8, RSP)
unique_23E00:8 = LOAD(ram, unique_A600:8)
RAX = COPY(unique_23E00:8)
```

### `0x140003EB2` `MOV qword ptr [RSP + 0x20],RAX`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140003EB7` `CALL qword ptr [0x14000e108]`

```text
unique_75000:8 = COPY(ram[0x14000E108]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140003EBD:8)
CALLIND(unique_75000:8)
```

### `0x140003EBD` `MOV RBX,qword ptr [RSP + 0x60]`

```text
unique_9D00:8 = INT_ADD(0x60:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x140003EC2` `MOV RBP,qword ptr [RSP + 0x68]`

```text
unique_9D00:8 = INT_ADD(0x68:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBP = COPY(unique_23E00:8)
```

### `0x140003EC7` `MOV RSI,qword ptr [RSP + 0x70]`

```text
unique_9D00:8 = INT_ADD(0x70:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RSI = COPY(unique_23E00:8)
```

### `0x140003ECC` `ADD RSP,0x50`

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

### `0x140003ED0` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x140003ED1` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_4`<br>Parameter `param_6`<br>Return type | [`int4`](types/int4.md) |
| Parameter `param_9` | [`int8`](types/int8.md) |
| Parameter `param_1`<br>Parameter `param_3` | `PdbFunctionType_4254` |
| Parameter `param_7` | `PdbFunctionType_5956` |
| Parameter `param_8` | `PdbVoidPointer` |
| Parameter `param_5` | `PdbSimplePointer_10` |
| Parameter `param_2` | [`uint4`](types/uint4.md) |

## Decompiled C

```c
#include "functions/FUN_140003DE0/FUN_140003DE0.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"
#include "functions/FUN_140003BAC/FUN_140003BAC.h"
#include "functions/FUN_140003ED4/FUN_140003ED4.h"
#include "functions/FUN_14000D730/FUN_14000D730.h"
#include "globals/fptable/_global/default.h"

namespace acrt {

/* WARNING: Function: dispatch_icall replaced with injection: guard_dispatch_icall */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int4 __cdecl LCMapStringEx(wchar_t* param_1, uint4 param_2, wchar_t* param_3, int4 param_4, wchar_t* param_5, int4 param_6, ::_nlsversioninfo* param_7, void_t* param_8, int8 param_9)

{
  uint4 uVar1;
  int4 iVar2;
  code *pcVar3;

  if ((function_pointers_2[0x12] == (void_t*)0xffffffffffffffff) ||
     ((pcVar3 = reinterpret_cast<code *>(function_pointers_2[0x12]), function_pointers_2[0x12] == 0
      && (pcVar3 = reinterpret_cast<code *>
                             (try_get_function_slow
                                        (0x12,"LCMapStringEx",0x14000f2f8
                                         ,"LCMapStringEx")), pcVar3 == 0)
      ))) {
    uVar1 = acrt::LocaleNameToLCID(param_1,0);
    iVar2 = __imp_LCMapStringW(uVar1,param_2,param_3,param_4,param_5,param_6);
  }
  else {
    iVar2 = (*::re::unverified_call_target
                        (reinterpret_cast
                         <int4 (*)(wchar_t*,uint4,wchar_t*,int4,wchar_t*,int4,_nlsversioninfo*,
                                   void_t*,int8)>(pcVar3)))
                      (param_1,param_2,param_3,param_4,param_5,param_6,param_7,param_8,param_9);
  }
  return iVar2;
}
} // namespace acrt
```
