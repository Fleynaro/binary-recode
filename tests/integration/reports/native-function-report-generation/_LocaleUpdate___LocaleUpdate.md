# Function `_LocaleUpdate::_LocaleUpdate` at `0x140004108`

## Function information

- **Entry address:** `0x140004108`
- **Name:** `_LocaleUpdate::_LocaleUpdate`
- **Namespace:** `_LocaleUpdate`
- **Signature:** `::_LocaleUpdate_* __thiscall _LocaleUpdate(::_LocaleUpdate_* this, ::crt::locale::pointers* param_1)`
- **Body ranges:** `0x140004108-0x1400041A2`
- **Body address count:** `155`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__thiscall`

## Call relationships

- **Called functions:** `3`
- **Calling functions:** `3`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [acrt__getptd.md](acrt__getptd.md) — `getptd` at `0x140002F28`
- [acrt__update_locale_info.md](acrt__update_locale_info.md) — `update_locale_info` at `0x140005094`
- [acrt__update_multibyte_info.md](acrt__update_multibyte_info.md) — `update_multibyte_info` at `0x140005100`

### Calling functions

- [getSystemCP.md](getSystemCP.md) — `getSystemCP` at `0x1400041A4`
- [acrt__GetStringTypeA.md](acrt__GetStringTypeA.md) — `GetStringTypeA` at `0x140004E74`
- [acrt__LCMapStringA.md](acrt__LCMapStringA.md) — `LCMapStringA` at `0x1400058F8`

</details>

## Low p-code

- **Original instructions:** `41`
- **P-code instructions (operations):** `145`

<details>
<summary>Expand low p-code</summary>

### `0x140004108` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000410D` `MOV qword ptr [RSP + 0x10],RSI`

```text
unique_9D00:8 = INT_ADD(0x10:8, RSP)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140004112` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140004113` `SUB RSP,0x20`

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

### `0x140004117` `MOV byte ptr [RCX + 0x18],0x0`

```text
unique_8F00:8 = INT_ADD(RCX, 0x18:8)
unique_D200:1 = COPY(0x0:1)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x14000411B` `MOV RDI,RCX`

```text
RDI = COPY(RCX)
```

### `0x14000411E` `LEA RSI,[RCX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RCX, 0x8:8)
RSI = COPY(unique_8F00:8)
```

### `0x140004122` `TEST RDX,RDX`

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

### `0x140004125` `JZ 0x14000412c`

```text
CBRANCH(ram[0x14000412C]:8, ZF)
```

### `0x140004127` `MOVUPS XMM0, xmmword ptr [RDX]`

```text
unique_D700:16 = LOAD(ram, RDX)
unique_10F400:16 = COPY(unique_D700:16)
XMM0_Da = COPY(unique_10F400:4)
XMM0_Db = COPY(unique_10F404:4)
XMM0_Dc = COPY(unique_10F408:4)
XMM0_Dd = COPY(unique_10F40C:4)
```

### `0x14000412A` `JMP 0x14000413c`

```text
BRANCH(ram[0x14000413C]:8)
```

### `0x14000412C` `CMP dword ptr [0x140019aec],0x0`

```text
unique_78B00:4 = COPY(ram[0x140019AEC]:4)
CF = INT_LESS(unique_78B00:4, 0x0:4)
OF = INT_SBORROW(unique_78B00:4, 0x0:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x0:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004133` `JNZ 0x140004142`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140004142]:8, unique_24F00:1)
```

### `0x140004135` `MOVUPS XMM0, xmmword ptr [0x1400191c8]`

```text
unique_10F400:16 = COPY(ram[0x1400191C8]:16)
XMM0_Da = COPY(unique_10F400:4)
XMM0_Db = COPY(unique_10F404:4)
XMM0_Dc = COPY(unique_10F408:4)
XMM0_Dd = COPY(unique_10F40C:4)
```

### `0x14000413C` `MOVDQU xmmword ptr [RSI], XMM0`

```text
unique_D700:16 = COPY(XMM0)
STORE(ram, RSI, unique_D700:16)
```

### `0x140004140` `JMP 0x140004190`

```text
BRANCH(ram[0x140004190]:8)
```

### `0x140004142` `CALL 0x140002f28`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004147:8)
CALL(ram[0x140002F28]:8)
```

### `0x140004147` `MOV qword ptr [RDI],RAX`

```text
unique_D500:8 = COPY(RAX)
STORE(ram, RDI, unique_D500:8)
```

### `0x14000414A` `MOV RDX,RSI`

```text
RDX = COPY(RSI)
```

### `0x14000414D` `MOV RCX,qword ptr [RAX + 0x90]`

```text
unique_9100:8 = INT_ADD(RAX, 0x90:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RCX = COPY(unique_23E00:8)
```

### `0x140004154` `MOV qword ptr [RSI],RCX`

```text
unique_D500:8 = COPY(RCX)
STORE(ram, RSI, unique_D500:8)
```

### `0x140004157` `MOV RCX,qword ptr [RAX + 0x88]`

```text
unique_9100:8 = INT_ADD(RAX, 0x88:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000415E` `MOV qword ptr [RDI + 0x10],RCX`

```text
unique_8F00:8 = INT_ADD(RDI, 0x10:8)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140004162` `MOV RCX,RAX`

```text
RCX = COPY(RAX)
```

### `0x140004165` `CALL 0x140005094`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000416A:8)
CALL(ram[0x140005094]:8)
```

### `0x14000416A` `MOV RCX,qword ptr [RDI]`

```text
unique_23E00:8 = LOAD(ram, RDI)
RCX = COPY(unique_23E00:8)
```

### `0x14000416D` `LEA RDX,[RDI + 0x10]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x10:8)
RDX = COPY(unique_8F00:8)
```

### `0x140004171` `CALL 0x140005100`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004176:8)
CALL(ram[0x140005100]:8)
```

### `0x140004176` `MOV RCX,qword ptr [RDI]`

```text
unique_23E00:8 = LOAD(ram, RDI)
RCX = COPY(unique_23E00:8)
```

### `0x140004179` `MOV EAX,dword ptr [RCX + 0x3a8]`

```text
unique_9100:8 = INT_ADD(RCX, 0x3A8:8)
unique_23D00:4 = LOAD(ram, unique_9100:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000417F` `TEST AL,0x2`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D1F00:1 = INT_AND(AL, 0x2:1)
SF = INT_SLESS(unique_D1F00:1, 0x0:1)
ZF = INT_EQUAL(unique_D1F00:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D1F00:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004181` `JNZ 0x140004190`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140004190]:8, unique_24F00:1)
```

### `0x140004183` `OR EAX,0x2`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EAX = INT_OR(EAX, 0x2:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004186` `MOV dword ptr [RCX + 0x3a8],EAX`

```text
unique_9100:8 = INT_ADD(RCX, 0x3A8:8)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_9100:8, unique_D400:4)
```

### `0x14000418C` `MOV byte ptr [RDI + 0x18],0x1`

```text
unique_8F00:8 = INT_ADD(RDI, 0x18:8)
unique_D200:1 = COPY(0x1:1)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x140004190` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x140004195` `MOV RAX,RDI`

```text
RAX = COPY(RDI)
```

### `0x140004198` `MOV RSI,qword ptr [RSP + 0x38]`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RSI = COPY(unique_23E00:8)
```

### `0x14000419D` `ADD RSP,0x20`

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

### `0x1400041A1` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x1400041A2` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `this`<br>Return type | `PdbSignaturePointer_29` |
| Parameter `param_1` | `PdbSignaturePointer_30` |

## Decompiled C

```c
#include "functions/FUN_140004108/FUN_140004108.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"
#include "types/pdb/acrt/acrt.h"
#include "types/pdb/crt/locale/locale.h"
#include "functions/FUN_140002F28/FUN_140002F28.h"
#include "functions/FUN_140005094/FUN_140005094.h"
#include "functions/FUN_140005100/FUN_140005100.h"
#include "globals/data/acrt/default.h"
#include "globals/data/acrt/locale/default.h"


::_LocaleUpdate_* __thiscall LocaleUpdate_ns::_LocaleUpdate(::_LocaleUpdate_* this_, ::crt::locale::pointers* param_1)

{
  acrt::ptd* paVar1;
  undefined4 xVar2;
  undefined4 xVar3;
  undefined4 xVar4;
  undefined4 xVar5;
  crt::locale::pointers *pcVar6;
  uint4 uVar7;

  this_->_updated = false;
  pcVar6 = &this_->_locale_pointers;
  if (param_1 == 0) {
    if (acrt::locale::changed_data != 0) {
      paVar1 = acrt::getptd();
      this_->_ptd = paVar1;
      pcVar6->locinfo = paVar1->_locale_info;
      (this_->_locale_pointers).mbcinfo = paVar1->_multibyte_info;
      acrt::update_locale_info(paVar1,&pcVar6->locinfo);
      acrt::update_multibyte_info(this_->_ptd,&(this_->_locale_pointers).mbcinfo);
      uVar7 = this_->_ptd->_own_locale;
      if ((uVar7 & 2) == 0) {
        this_->_ptd->_own_locale = uVar7 | 2;
        this_->_updated = true;
        return this_;
      }
      return this_;
    }
    xVar2 = re::subpiece<0U, 4U>(acrt::initial_locale_pointers.locinfo);
    xVar3 = re::subpiece<4U, 4U>(acrt::initial_locale_pointers.locinfo);
    xVar4 = re::subpiece<0U, 4U>(acrt::initial_locale_pointers.mbcinfo);
    xVar5 = re::subpiece<4U, 4U>(acrt::initial_locale_pointers.mbcinfo);
  }
  else {
    xVar2 = *(undefined4 *)&param_1->locinfo;
    xVar3 = *(undefined4 *)((int8)&param_1->locinfo + 4);
    xVar4 = *(undefined4 *)&param_1->mbcinfo;
    xVar5 = *(undefined4 *)((int8)&param_1->mbcinfo + 4);
  }
  *(undefined4 *)&pcVar6->locinfo = xVar2;
  *(undefined4 *)((int8)&(this_->_locale_pointers).locinfo + 4) = xVar3;
  *(undefined4 *)&(this_->_locale_pointers).mbcinfo = xVar4;
  *(undefined4 *)((int8)&(this_->_locale_pointers).mbcinfo + 4) = xVar5;
  return this_;
}
```
