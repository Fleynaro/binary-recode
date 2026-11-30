# Function `acrt::errno_from_os_error` at `0x140002AA4`

## Function information

- **Entry address:** `0x140002AA4`
- **Name:** `acrt::errno_from_os_error`
- **Namespace:** `acrt`
- **Signature:** `int4 __cdecl errno_from_os_error(uint4 param_1)`
- **Body ranges:** `0x140002AA4-0x140002B72`
- **Body address count:** `207`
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

- [acrt__errno_map_os_error_ptd.md](acrt__errno_map_os_error_ptd.md) — `acrt::errno_map_os_error_ptd` at `0x140002B74`
- [_free_base.md](_free_base.md) — `_free_base` at `0x140002C00`

</details>

## Low p-code

- **Original instructions:** `60`
- **P-code instructions (operations):** `243`

<details>
<summary>Expand low p-code</summary>

### `0x140002AA4` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140002AA9` `MOV qword ptr [RSP + 0x10],RSI`

```text
unique_9D00:8 = INT_ADD(0x10:8, RSP)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140002AAE` `MOV qword ptr [RSP + 0x18],RDI`

```text
unique_9D00:8 = INT_ADD(0x18:8, RSP)
unique_D500:8 = COPY(RDI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140002AB3` `MOV EDX,ECX`

```text
EDX = COPY(ECX)
RDX = INT_ZEXT(EDX)
```

### `0x140002AB5` `CMP ECX,0x1`

```text
unique_78B00:4 = COPY(ECX)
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

### `0x140002AB8` `JC 0x140002b27`

```text
CBRANCH(ram[0x140002B27]:8, CF)
```

### `0x140002ABA` `CMP ECX,0xd`

```text
unique_78B00:4 = COPY(ECX)
CF = INT_LESS(unique_78B00:4, 0xD:4)
OF = INT_SBORROW(unique_78B00:4, 0xD:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0xD:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002ABD` `JA 0x140002ad3`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x140002AD3]:8, unique_25400:1)
```

### `0x140002ABF` `LEA EAX,[RCX + -0x1]`

```text
unique_8F00:8 = INT_ADD(RCX, 0xFFFFFFFFFFFFFFFF:8)
EAX = SUBPIECE(unique_8F00:8, 0x0:4)
RAX = INT_ZEXT(EAX)
```

### `0x140002AC2` `LEA R9,[0x14000e3c0]`

```text
R9 = COPY(0x14000E3C0:8)
```

### `0x140002AC9` `MOV EAX,dword ptr [R9 + RAX*0x8 + 0x4]`

```text
unique_9E00:8 = INT_ADD(0x4:8, R9)
unique_9F00:8 = INT_MULT(RAX, 0x8:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_23D00:4 = LOAD(ram, unique_A100:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140002ACE` `JMP 0x140002b63`

```text
BRANCH(ram[0x140002B63]:8)
```

### `0x140002AD3` `CMP EDX,0x718`

```text
unique_78200:4 = COPY(EDX)
CF = INT_LESS(unique_78200:4, 0x718:4)
OF = INT_SBORROW(unique_78200:4, 0x718:4)
unique_78400:4 = INT_SUB(unique_78200:4, 0x718:4)
SF = INT_SLESS(unique_78400:4, 0x0:4)
ZF = INT_EQUAL(unique_78400:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002AD9` `JA 0x140002b27`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x140002B27]:8, unique_25400:1)
```

### `0x140002ADB` `MOV ECX,0x2d`

```text
RCX = COPY(0x2D:8)
```

### `0x140002AE0` `LEA R9,[0x14000e3c0]`

```text
R9 = COPY(0x14000E3C0:8)
```

### `0x140002AE7` `XOR ESI,ESI`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
ESI = INT_XOR(ESI, ESI)
RSI = INT_ZEXT(ESI)
SF = INT_SLESS(ESI, 0x0:4)
ZF = INT_EQUAL(ESI, 0x0:4)
unique_58300:4 = INT_AND(ESI, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002AE9` `MOV R10D,ESI`

```text
R10D = COPY(ESI)
R10 = INT_ZEXT(R10D)
```

### `0x140002AEC` `LEA EDI,[RCX + -0x1]`

```text
unique_8F00:8 = INT_ADD(RCX, 0xFFFFFFFFFFFFFFFF:8)
EDI = SUBPIECE(unique_8F00:8, 0x0:4)
RDI = INT_ZEXT(EDI)
```

### `0x140002AEF` `MOV R8,RCX`

```text
R8 = COPY(RCX)
```

### `0x140002AF2` `SHR R8,0x1`

```text
unique_CEF00:8 = INT_AND(R8, 0x1:8)
CF = INT_NOTEQUAL(unique_CEF00:8, 0x0:8)
OF = INT_SLESS(R8, 0x0:8)
R8 = INT_RIGHT(R8, 0x1:4)
SF = INT_SLESS(R8, 0x0:8)
ZF = INT_EQUAL(R8, 0x0:8)
unique_58300:8 = INT_AND(R8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002AF5` `JZ 0x140002b36`

```text
CBRANCH(ram[0x140002B36]:8, ZF)
```

### `0x140002AF7` `TEST CL,0x1`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D2700:1 = INT_AND(CL, 0x1:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002AFA` `LEA RCX,[R8 + -0x1]`

```text
unique_8F00:8 = INT_ADD(R8, 0xFFFFFFFFFFFFFFFF:8)
RCX = COPY(unique_8F00:8)
```

### `0x140002AFE` `CMOVNZ RCX,R8`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
unique_77200:8 = COPY(R8)
unique_77300:1 = BOOL_NEGATE(unique_24F00:1)
CBRANCH(ram[0x140002B02]:8, unique_77300:1)
RCX = COPY(unique_77200:8)
```

### `0x140002B02` `LEA R11,[RCX + R10*0x1]`

```text
unique_9300:8 = INT_MULT(R10, 0x1:8)
unique_9500:8 = INT_ADD(RCX, unique_9300:8)
R11 = COPY(unique_9500:8)
```

### `0x140002B06` `LEA RAX,[R9 + R11*0x8]`

```text
unique_9300:8 = INT_MULT(R11, 0x8:8)
unique_9500:8 = INT_ADD(R9, unique_9300:8)
RAX = COPY(unique_9500:8)
```

### `0x140002B0A` `CMP EDX,dword ptr [RAX]`

```text
unique_D400:4 = LOAD(ram, RAX)
unique_7A600:4 = COPY(unique_D400:4)
CF = INT_LESS(EDX, unique_7A600:4)
OF = INT_SBORROW(EDX, unique_7A600:4)
unique_7A800:4 = INT_SUB(EDX, unique_7A600:4)
SF = INT_SLESS(unique_7A800:4, 0x0:4)
ZF = INT_EQUAL(unique_7A800:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A800:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002B0C` `JZ 0x140002b45`

```text
CBRANCH(ram[0x140002B45]:8, ZF)
```

### `0x140002B0E` `JC 0x140002b17`

```text
CBRANCH(ram[0x140002B17]:8, CF)
```

### `0x140002B10` `LEA R10,[R11 + 0x1]`

```text
unique_8F00:8 = INT_ADD(R11, 0x1:8)
R10 = COPY(unique_8F00:8)
```

### `0x140002B14` `MOV RCX,R8`

```text
RCX = COPY(R8)
```

### `0x140002B17` `LEA RAX,[R11 + -0x1]`

```text
unique_8F00:8 = INT_ADD(R11, 0xFFFFFFFFFFFFFFFF:8)
RAX = COPY(unique_8F00:8)
```

### `0x140002B1B` `CMOVNC RAX,RDI`

```text
unique_24D00:1 = BOOL_NEGATE(CF)
unique_77200:8 = COPY(RDI)
unique_77300:1 = BOOL_NEGATE(unique_24D00:1)
CBRANCH(ram[0x140002B1F]:8, unique_77300:1)
RAX = COPY(unique_77200:8)
```

### `0x140002B1F` `MOV RDI,RAX`

```text
RDI = COPY(RAX)
```

### `0x140002B22` `CMP R10,RAX`

```text
unique_7A900:8 = COPY(RAX)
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

### `0x140002B25` `JBE 0x140002aef`

```text
unique_25100:1 = BOOL_OR(CF, ZF)
CBRANCH(ram[0x140002AEF]:8, unique_25100:1)
```

### `0x140002B27` `LEA ECX,[RDX + -0x13]`

```text
unique_8F00:8 = INT_ADD(RDX, 0xFFFFFFFFFFFFFFED:8)
ECX = SUBPIECE(unique_8F00:8, 0x0:4)
RCX = INT_ZEXT(ECX)
```

### `0x140002B2A` `CMP ECX,0x11`

```text
unique_78B00:4 = COPY(ECX)
CF = INT_LESS(unique_78B00:4, 0x11:4)
OF = INT_SBORROW(unique_78B00:4, 0x11:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x11:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002B2D` `JA 0x140002b4f`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x140002B4F]:8, unique_25400:1)
```

### `0x140002B2F` `MOV EAX,0xd`

```text
RAX = COPY(0xD:8)
```

### `0x140002B34` `JMP 0x140002b63`

```text
BRANCH(ram[0x140002B63]:8)
```

### `0x140002B36` `TEST RCX,RCX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RCX, RCX)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002B39` `JZ 0x140002b27`

```text
CBRANCH(ram[0x140002B27]:8, ZF)
```

### `0x140002B3B` `LEA RAX,[R9 + R10*0x8]`

```text
unique_9300:8 = INT_MULT(R10, 0x8:8)
unique_9500:8 = INT_ADD(R9, unique_9300:8)
RAX = COPY(unique_9500:8)
```

### `0x140002B3F` `CMP EDX,dword ptr [RAX]`

```text
unique_D400:4 = LOAD(ram, RAX)
unique_7A600:4 = COPY(unique_D400:4)
CF = INT_LESS(EDX, unique_7A600:4)
OF = INT_SBORROW(EDX, unique_7A600:4)
unique_7A800:4 = INT_SUB(EDX, unique_7A600:4)
SF = INT_SLESS(unique_7A800:4, 0x0:4)
ZF = INT_EQUAL(unique_7A800:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A800:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002B41` `CMOVNZ RAX,RSI`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
unique_77200:8 = COPY(RSI)
unique_77300:1 = BOOL_NEGATE(unique_24F00:1)
CBRANCH(ram[0x140002B45]:8, unique_77300:1)
RAX = COPY(unique_77200:8)
```

### `0x140002B45` `TEST RAX,RAX`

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

### `0x140002B48` `JZ 0x140002b27`

```text
CBRANCH(ram[0x140002B27]:8, ZF)
```

### `0x140002B4A` `MOV EAX,dword ptr [RAX + 0x4]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x4:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140002B4D` `JMP 0x140002b63`

```text
BRANCH(ram[0x140002B63]:8)
```

### `0x140002B4F` `MOV EAX,0x16`

```text
RAX = COPY(0x16:8)
```

### `0x140002B54` `LEA ECX,[RDX + -0xbc]`

```text
unique_9100:8 = INT_ADD(RDX, 0xFFFFFFFFFFFFFF44:8)
ECX = SUBPIECE(unique_9100:8, 0x0:4)
RCX = INT_ZEXT(ECX)
```

### `0x140002B5A` `CMP ECX,0xe`

```text
unique_78B00:4 = COPY(ECX)
CF = INT_LESS(unique_78B00:4, 0xE:4)
OF = INT_SBORROW(unique_78B00:4, 0xE:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0xE:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002B5D` `LEA EDX,[RAX + -0xe]`

```text
unique_8F00:8 = INT_ADD(RAX, 0xFFFFFFFFFFFFFFF2:8)
EDX = SUBPIECE(unique_8F00:8, 0x0:4)
RDX = INT_ZEXT(EDX)
```

### `0x140002B60` `CMOVBE EAX,EDX`

```text
unique_25100:1 = BOOL_OR(CF, ZF)
unique_77000:4 = COPY(EDX)
RAX = INT_ZEXT(EAX)
unique_77100:1 = BOOL_NEGATE(unique_25100:1)
CBRANCH(ram[0x140002B63]:8, unique_77100:1)
EAX = COPY(unique_77000:4)
```

### `0x140002B63` `MOV RBX,qword ptr [RSP + 0x8]`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x140002B68` `MOV RSI,qword ptr [RSP + 0x10]`

```text
unique_9D00:8 = INT_ADD(0x10:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RSI = COPY(unique_23E00:8)
```

### `0x140002B6D` `MOV RDI,qword ptr [RSP + 0x18]`

```text
unique_9D00:8 = INT_ADD(0x18:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RDI = COPY(unique_23E00:8)
```

### `0x140002B72` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | [`int4`](types/int4.md) |
| Parameter `param_1` | [`uint4`](types/uint4.md) |

## Decompiled C

```c
#include "functions/FUN_140002AA4/FUN_140002AA4.h"
#include "types/builtins.h"
#include "globals/rdata/type/info/default.h"

namespace acrt {

int4 __cdecl errno_from_os_error(uint4 param_1)

{
  int4 iVar1;
  uint8 uVar2;
  PdbFunctionType_4196* *ppPVar3;
  uint8 uVar4;
  uint8 uVar5;
  uint8 uVar6;
  uint8 uVar7;
  uint8 uVar8;
  int8 iVar9;

  if (param_1 != 0) {
    if (param_1 < 0xe) {
      return *(int4 *)((int8)type::info::vftable + (uint8)(param_1 - 1) * 8 + 0xc);
    }
    if (param_1 < 0x719) {
      uVar4 = 0x2d;
      uVar8 = 0;
      uVar6 = 0x2c;
      do {
        uVar7 = uVar4 >> 1;
        if (uVar7 == 0) {
          if (uVar4 != 0) {
            ppPVar3 = type::info::vftable + uVar8 + 1;
            if (param_1 != *(uint4 *)ppPVar3) {
              ppPVar3 = 0;
            }
code_r0x000140002b45:
            if (ppPVar3 != 0) {
              return *(uint4 *)((int8)ppPVar3 + 4);
            }
          }
          break;
        }
        uVar5 = uVar7 - 1;
        if ((uVar4 & 1) != 0) {
          uVar5 = uVar7;
        }
        iVar9 = uVar5 + uVar8;
        ppPVar3 = type::info::vftable + iVar9 + 1;
        if (param_1 == *(uint4 *)ppPVar3) goto code_r0x000140002b45;
        uVar2 = iVar9 - 1;
        uVar4 = uVar5;
        if (*(uint4 *)ppPVar3 <= param_1) {
          uVar8 = iVar9 + 1;
          uVar2 = uVar6;
          uVar4 = uVar7;
        }
        uVar6 = uVar2;
      } while (uVar8 <= uVar2);
    }
  }
  if (param_1 - 0x13 < 0x12) {
    iVar1 = 0xd;
  }
  else {
    iVar1 = 0x16;
    if (param_1 - 0xbc < 0xf) {
      iVar1 = 8;
    }
  }
  return iVar1;
}
} // namespace acrt
```
