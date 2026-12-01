# Function `acrt::DownlevelLocaleNameToLCID` at `0x14000551C`

## Function information

- **Entry address:** `0x14000551C`
- **Name:** `acrt::DownlevelLocaleNameToLCID`
- **Namespace:** `acrt`
- **Signature:** `uint4 __cdecl DownlevelLocaleNameToLCID(wchar_t* param_1)`
- **Body ranges:** `0x14000551C-0x1400055C2`
- **Body address count:** `167`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [__ascii_wcsnicmp.md](__ascii_wcsnicmp.md) — `__ascii_wcsnicmp` at `0x140005A30`

### Calling functions

- [acrt__LocaleNameToLCID.md](acrt__LocaleNameToLCID.md) — `LocaleNameToLCID` at `0x140003ED4`

</details>

## Low p-code

- **Original instructions:** `50`
- **P-code instructions (operations):** `227`

<details>
<summary>Expand low p-code</summary>

### `0x14000551C` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140005521` `MOV qword ptr [RSP + 0x10],RBP`

```text
unique_9D00:8 = INT_ADD(0x10:8, RSP)
unique_D500:8 = COPY(RBP)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140005526` `MOV qword ptr [RSP + 0x18],RSI`

```text
unique_9D00:8 = INT_ADD(0x18:8, RSP)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000552B` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000552C` `PUSH R14`

```text
unique_4F900:8 = COPY(R14)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000552E` `PUSH R15`

```text
unique_4F900:8 = COPY(R15)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140005530` `SUB RSP,0x20`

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

### `0x140005534` `MOV RDI,RCX`

```text
RDI = COPY(RCX)
```

### `0x140005537` `TEST RCX,RCX`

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

### `0x14000553A` `JZ 0x140005587`

```text
CBRANCH(ram[0x140005587]:8, ZF)
```

### `0x14000553C` `XOR EBX,EBX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EBX = INT_XOR(EBX, EBX)
RBX = INT_ZEXT(EBX)
SF = INT_SLESS(EBX, 0x0:4)
ZF = INT_EQUAL(EBX, 0x0:4)
unique_58300:4 = INT_AND(EBX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000553E` `LEA R15,[0x140000000]`

```text
R15 = COPY(0x140000000:8)
```

### `0x140005545` `MOV ESI,0xe3`

```text
RSI = COPY(0xE3:8)
```

### `0x14000554A` `LEA EAX,[RSI + RBX*0x1]`

```text
unique_9300:8 = INT_MULT(RBX, 0x1:8)
unique_9500:8 = INT_ADD(RSI, unique_9300:8)
EAX = SUBPIECE(unique_9500:8, 0x0:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000554D` `MOV R8D,0x55`

```text
R8 = COPY(0x55:8)
```

### `0x140005553` `CDQ`

```text
unique_76600:8 = INT_SEXT(EAX)
EDX = SUBPIECE(unique_76600:8, 0x4:4)
RDX = INT_ZEXT(EDX)
```

### `0x140005554` `MOV RCX,RDI`

```text
RCX = COPY(RDI)
```

### `0x140005557` `SUB EAX,EDX`

```text
CF = INT_LESS(EAX, EDX)
OF = INT_SBORROW(EAX, EDX)
EAX = INT_SUB(EAX, EDX)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005559` `SAR EAX,0x1`

```text
unique_C2700:4 = INT_AND(EAX, 0x1:4)
CF = INT_NOTEQUAL(unique_C2700:4, 0x0:4)
OF = COPY(0x0:1)
EAX = INT_SRIGHT(EAX, 0x1:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000555B` `MOVSXD RBP,EAX`

```text
RBP = INT_SEXT(EAX)
```

### `0x14000555E` `MOV R14,RBP`

```text
R14 = COPY(RBP)
```

### `0x140005561` `ADD R14,R14`

```text
CF = INT_CARRY(R14, R14)
OF = INT_SCARRY(R14, R14)
R14 = INT_ADD(R14, R14)
SF = INT_SLESS(R14, 0x0:8)
ZF = INT_EQUAL(R14, 0x0:8)
unique_58300:8 = INT_AND(R14, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005564` `MOV RDX,qword ptr [R15 + R14*0x8 + 0x11530]`

```text
unique_A700:8 = INT_ADD(0x11530:8, R15)
unique_A800:8 = INT_MULT(R14, 0x8:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23E00:8 = LOAD(ram, unique_AA00:8)
RDX = COPY(unique_23E00:8)
```

### `0x14000556C` `CALL 0x140005a30`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140005571:8)
CALL(ram[0x140005A30]:8)
```

### `0x140005571` `TEST EAX,EAX`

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

### `0x140005573` `JZ 0x1400055a2`

```text
CBRANCH(ram[0x1400055A2]:8, ZF)
```

### `0x140005575` `LEA ECX,[RBP + -0x1]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFFF:8)
ECX = SUBPIECE(unique_8F00:8, 0x0:4)
RCX = INT_ZEXT(ECX)
```

### `0x140005578` `CMOVNS ECX,ESI`

```text
unique_25600:1 = BOOL_NEGATE(SF)
unique_77000:4 = COPY(ESI)
RCX = INT_ZEXT(ECX)
unique_77100:1 = BOOL_NEGATE(unique_25600:1)
CBRANCH(ram[0x14000557B]:8, unique_77100:1)
ECX = COPY(unique_77000:4)
```

### `0x14000557B` `MOV ESI,ECX`

```text
ESI = COPY(ECX)
RSI = INT_ZEXT(ESI)
```

### `0x14000557D` `LEA ECX,[RBP + 0x1]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x1:8)
ECX = SUBPIECE(unique_8F00:8, 0x0:4)
RCX = INT_ZEXT(ECX)
```

### `0x140005580` `CMOVNS EBX,ECX`

```text
unique_25600:1 = BOOL_NEGATE(SF)
unique_77000:4 = COPY(ECX)
RBX = INT_ZEXT(EBX)
unique_77100:1 = BOOL_NEGATE(unique_25600:1)
CBRANCH(ram[0x140005583]:8, unique_77100:1)
EBX = COPY(unique_77000:4)
```

### `0x140005583` `CMP EBX,ESI`

```text
unique_7A300:4 = COPY(ESI)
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

### `0x140005585` `JLE 0x14000554a`

```text
unique_25D00:1 = INT_NOTEQUAL(OF, SF)
unique_25F00:1 = BOOL_OR(ZF, unique_25D00:1)
CBRANCH(ram[0x14000554A]:8, unique_25F00:1)
```

### `0x140005587` `XOR EAX,EAX`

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

### `0x140005589` `MOV RBX,qword ptr [RSP + 0x40]`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x14000558E` `MOV RBP,qword ptr [RSP + 0x48]`

```text
unique_9D00:8 = INT_ADD(0x48:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBP = COPY(unique_23E00:8)
```

### `0x140005593` `MOV RSI,qword ptr [RSP + 0x50]`

```text
unique_9D00:8 = INT_ADD(0x50:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RSI = COPY(unique_23E00:8)
```

### `0x140005598` `ADD RSP,0x20`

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

### `0x14000559C` `POP R15`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R15 = COPY(unique_A7200:8)
```

### `0x14000559E` `POP R14`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R14 = COPY(unique_A7200:8)
```

### `0x1400055A0` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x1400055A1` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x1400055A2` `MOVSXD RAX,dword ptr [R15 + R14*0x8 + 0x11538]`

```text
unique_A700:8 = INT_ADD(0x11538:8, R15)
unique_A800:8 = INT_MULT(R14, 0x8:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23D00:4 = LOAD(ram, unique_AA00:8)
RAX = INT_SEXT(unique_23D00:4)
```

### `0x1400055AA` `TEST EAX,EAX`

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

### `0x1400055AC` `JS 0x140005587`

```text
CBRANCH(ram[0x140005587]:8, SF)
```

### `0x1400055AE` `CMP RAX,0xe4`

```text
CF = INT_LESS(RAX, 0xE4:8)
OF = INT_SBORROW(RAX, 0xE4:8)
unique_77B00:8 = INT_SUB(RAX, 0xE4:8)
SF = INT_SLESS(unique_77B00:8, 0x0:8)
ZF = INT_EQUAL(unique_77B00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_77B00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400055B4` `JNC 0x140005587`

```text
unique_24D00:1 = BOOL_NEGATE(CF)
CBRANCH(ram[0x140005587]:8, unique_24D00:1)
```

### `0x1400055B6` `ADD RAX,RAX`

```text
CF = INT_CARRY(RAX, RAX)
OF = INT_SCARRY(RAX, RAX)
RAX = INT_ADD(RAX, RAX)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400055B9` `MOV EAX,dword ptr [R15 + RAX*0x8 + 0xfad0]`

```text
unique_A700:8 = INT_ADD(0xFAD0:8, R15)
unique_A800:8 = INT_MULT(RAX, 0x8:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23D00:4 = LOAD(ram, unique_AA00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x1400055C1` `JMP 0x140005589`

```text
BRANCH(ram[0x140005589]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1` | `PdbFunctionType_4254` |
| Return type | [`uint4`](types/uint4.md) |

## Decompiled C

```c
#include "functions/FUN_14000551C/FUN_14000551C.h"
#include "types/builtins.h"
#include "functions/FUN_140005A30/FUN_140005A30.h"

namespace acrt {

uint4 __cdecl DownlevelLocaleNameToLCID(wchar_t* param_1)

{
  int4 iVar1;
  int4 iVar2;
  int4 iVar3;
  int4 iVar4;
  int4 iVar5;

  if (param_1 != 0) {
    iVar3 = 0;
    iVar4 = 0xe3;
    do {
      iVar1 = (iVar4 + iVar3) / 2;
      iVar2 = __ascii_wcsnicmp(param_1,*(wchar_t* *)(LocaleNameToIndexTable + (int8)iVar1 * 0x10),
                               0x55);
      if (iVar2 == 0) {
        iVar3 = *(int4 *)(LocaleNameToIndexTable + (int8)iVar1 * 0x10 + 8);
        if (iVar3 < 0) {
          return 0;
        }
        if ((uint8)(int8)iVar3 < 0xe4) {
          return *(uint4 *)((int8)iVar3 * 0x10 + 0x14000fad0);
        }
        return 0;
      }
      iVar5 = iVar1 + -1;
      if (-1 < iVar2) {
        iVar3 = iVar1 + 1;
        iVar5 = iVar4;
      }
      iVar4 = iVar5;
    } while (iVar3 <= iVar4);
  }
  return 0;
}
} // namespace acrt
```
