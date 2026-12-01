# Function `fclose` at `0x14000C354`

## Function information

- **Entry address:** `0x14000C354`
- **Name:** `fclose`
- **Namespace:** `Global`
- **Signature:** `int4 __cdecl fclose(::_iobuf* param_1)`
- **Body ranges:** `0x14000C354-0x14000C3EB`
- **Body address count:** `152`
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

- [crt__cached_ptd_host__get_raw_ptd.md](crt__cached_ptd_host__get_raw_ptd.md) — `get_raw_ptd` at `0x140002658`
- [_fclose_internal.md](_fclose_internal.md) — `_fclose_internal_` at `0x14000C230`

### Calling functions

- [_fcloseall.md](_fcloseall.md) — `_fcloseall` at `0x14000BC08`

</details>

## Low p-code

- **Original instructions:** `40`
- **P-code instructions (operations):** `182`

<details>
<summary>Expand low p-code</summary>

### `0x14000C354` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000C359` `MOV qword ptr [RSP + 0x10],RDI`

```text
unique_9D00:8 = INT_ADD(0x10:8, RSP)
unique_D500:8 = COPY(RDI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000C35E` `PUSH RBP`

```text
unique_4F900:8 = COPY(RBP)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000C35F` `MOV RBP,RSP`

```text
RBP = COPY(RSP)
```

### `0x14000C362` `SUB RSP,0x60`

```text
CF = INT_LESS(RSP, 0x60:8)
OF = INT_SBORROW(RSP, 0x60:8)
RSP = INT_SUB(RSP, 0x60:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C366` `AND qword ptr [RBP + -0x40],0x0`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFC0:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D500:8 = LOAD(ram, unique_8F00:8)
unique_D500:8 = INT_AND(unique_D500:8, 0x0:8)
STORE(ram, unique_8F00:8, unique_D500:8)
unique_D500:8 = LOAD(ram, unique_8F00:8)
SF = INT_SLESS(unique_D500:8, 0x0:8)
unique_D500:8 = LOAD(ram, unique_8F00:8)
ZF = INT_EQUAL(unique_D500:8, 0x0:8)
unique_D500:8 = LOAD(ram, unique_8F00:8)
unique_58300:8 = INT_AND(unique_D500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C36B` `CMP dword ptr [0x140019aec],0x0`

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

### `0x14000C372` `MOV byte ptr [RBP + -0x30],0x0`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFD0:8)
unique_D200:1 = COPY(0x0:1)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x14000C376` `MOV byte ptr [RBP + -0x18],0x0`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFE8:8)
unique_D200:1 = COPY(0x0:1)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x14000C37A` `MOV byte ptr [RBP + -0x10],0x0`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFF0:8)
unique_D200:1 = COPY(0x0:1)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x14000C37E` `MOV byte ptr [RBP + -0x8],0x0`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFF8:8)
unique_D200:1 = COPY(0x0:1)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x14000C382` `JNZ 0x14000c394`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000C394]:8, unique_24F00:1)
```

### `0x14000C384` `MOVUPS XMM0, xmmword ptr [0x1400191c8]`

```text
unique_10F400:16 = COPY(ram[0x1400191C8]:16)
XMM0_Da = COPY(unique_10F400:4)
XMM0_Db = COPY(unique_10F404:4)
XMM0_Dc = COPY(unique_10F408:4)
XMM0_Dd = COPY(unique_10F40C:4)
```

### `0x14000C38B` `MOV byte ptr [RBP + -0x18],0x1`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFE8:8)
unique_D200:1 = COPY(0x1:1)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x14000C38F` `MOVDQU xmmword ptr [RBP + -0x28], XMM0`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFD8:8)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x14000C394` `LEA RDX,[RBP + -0x40]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFC0:8)
RDX = COPY(unique_8F00:8)
```

### `0x14000C398` `CALL 0x14000c230`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000C39D:8)
CALL(ram[0x14000C230]:8)
```

### `0x14000C39D` `CMP byte ptr [RBP + -0x18],0x2`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFE8:8)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
unique_77C00:1 = COPY(unique_23B00:1)
CF = INT_LESS(unique_77C00:1, 0x2:1)
OF = INT_SBORROW(unique_77C00:1, 0x2:1)
unique_77E00:1 = INT_SUB(unique_77C00:1, 0x2:1)
SF = INT_SLESS(unique_77E00:1, 0x0:1)
ZF = INT_EQUAL(unique_77E00:1, 0x0:1)
unique_58300:1 = INT_AND(unique_77E00:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C3A1` `MOV EDI,EAX`

```text
EDI = COPY(EAX)
RDI = INT_ZEXT(EDI)
```

### `0x14000C3A3` `JNZ 0x14000c3b0`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000C3B0]:8, unique_24F00:1)
```

### `0x14000C3A5` `MOV RCX,qword ptr [RBP + -0x40]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFC0:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000C3A9` `AND dword ptr [RCX + 0x3a8],0xfffffffd`

```text
unique_9100:8 = INT_ADD(RCX, 0x3A8:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D400:4 = LOAD(ram, unique_9100:8)
unique_D400:4 = INT_AND(unique_D400:4, 0xFFFFFFFD:4)
STORE(ram, unique_9100:8, unique_D400:4)
unique_D400:4 = LOAD(ram, unique_9100:8)
SF = INT_SLESS(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_9100:8)
ZF = INT_EQUAL(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_9100:8)
unique_58300:4 = INT_AND(unique_D400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C3B0` `CMP byte ptr [RBP + -0x10],0x0`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFF0:8)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
unique_77C00:1 = COPY(unique_23B00:1)
CF = INT_LESS(unique_77C00:1, 0x0:1)
OF = INT_SBORROW(unique_77C00:1, 0x0:1)
unique_77E00:1 = INT_SUB(unique_77C00:1, 0x0:1)
SF = INT_SLESS(unique_77E00:1, 0x0:1)
ZF = INT_EQUAL(unique_77E00:1, 0x0:1)
unique_58300:1 = INT_AND(unique_77E00:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C3B4` `JZ 0x14000c3c5`

```text
CBRANCH(ram[0x14000C3C5]:8, ZF)
```

### `0x14000C3B6` `MOV EBX,dword ptr [RBP + -0x14]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFEC:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EBX = COPY(unique_23D00:4)
RBX = INT_ZEXT(EBX)
```

### `0x14000C3B9` `LEA RCX,[RBP + -0x40]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFC0:8)
RCX = COPY(unique_8F00:8)
```

### `0x14000C3BD` `CALL 0x140002658`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000C3C2:8)
CALL(ram[0x140002658]:8)
```

### `0x14000C3C2` `MOV dword ptr [RAX + 0x20],EBX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x20:8)
unique_D400:4 = COPY(EBX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000C3C5` `CMP byte ptr [RBP + -0x8],0x0`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFF8:8)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
unique_77C00:1 = COPY(unique_23B00:1)
CF = INT_LESS(unique_77C00:1, 0x0:1)
OF = INT_SBORROW(unique_77C00:1, 0x0:1)
unique_77E00:1 = INT_SUB(unique_77C00:1, 0x0:1)
SF = INT_SLESS(unique_77E00:1, 0x0:1)
ZF = INT_EQUAL(unique_77E00:1, 0x0:1)
unique_58300:1 = INT_AND(unique_77E00:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C3C9` `JZ 0x14000c3da`

```text
CBRANCH(ram[0x14000C3DA]:8, ZF)
```

### `0x14000C3CB` `MOV EBX,dword ptr [RBP + -0xc]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFF4:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EBX = COPY(unique_23D00:4)
RBX = INT_ZEXT(EBX)
```

### `0x14000C3CE` `LEA RCX,[RBP + -0x40]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFC0:8)
RCX = COPY(unique_8F00:8)
```

### `0x14000C3D2` `CALL 0x140002658`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000C3D7:8)
CALL(ram[0x140002658]:8)
```

### `0x14000C3D7` `MOV dword ptr [RAX + 0x24],EBX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x24:8)
unique_D400:4 = COPY(EBX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000C3DA` `MOV RBX,qword ptr [RSP + 0x70]`

```text
unique_9D00:8 = INT_ADD(0x70:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x14000C3DF` `MOV EAX,EDI`

```text
EAX = COPY(EDI)
RAX = INT_ZEXT(EAX)
```

### `0x14000C3E1` `MOV RDI,qword ptr [RSP + 0x78]`

```text
unique_9D00:8 = INT_ADD(0x78:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RDI = COPY(unique_23E00:8)
```

### `0x14000C3E6` `ADD RSP,0x60`

```text
CF = INT_CARRY(RSP, 0x60:8)
OF = INT_SCARRY(RSP, 0x60:8)
RSP = INT_ADD(RSP, 0x60:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C3EA` `POP RBP`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBP = COPY(unique_A7200:8)
```

### `0x14000C3EB` `RET`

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
| Parameter `param_1` | `PdbFunctionType_11068` |

## Decompiled C

```c
#include "functions/FUN_14000C354/FUN_14000C354.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"
#include "types/pdb/acrt/acrt.h"
#include "types/pdb/crt/crt.h"
#include "functions/FUN_140002658/FUN_140002658.h"
#include "functions/FUN_14000C230/FUN_14000C230.h"
#include "globals/data/acrt/default.h"
#include "globals/data/acrt/locale/default.h"


int4 __cdecl fclose(::_iobuf* param_1)

{
  int4 iVar1;
  acrt::ptd* paVar2;
  crt::cached_ptd_host_ cStack_48;

  cStack_48._ptd = 0;
  cStack_48._locale_status = acrt::locale::changed_data == 0;
  cStack_48._current_global_state_index_valid = false;
  cStack_48._current_errno._valid = false;
  cStack_48._current_doserrno._valid = false;
  if ((bool)cStack_48._locale_status) {
    cStack_48._locale_pointers = acrt::initial_locale_pointers;
  }
  iVar1 = _fclose_internal_(param_1,&cStack_48);
  if (cStack_48._locale_status == ::crt::cached_ptd_host::locale_status::updated_via_ptd) {
    (cStack_48._ptd)->_own_locale = (cStack_48._ptd)->_own_locale & 0xfffffffd;
  }
  if (cStack_48._current_errno._valid != false) {
    paVar2 = crt::cached_ptd_host::get_raw_ptd(&cStack_48);
    paVar2->_terrno = cStack_48._current_errno._value;
  }
  if (cStack_48._current_doserrno._valid != false) {
    paVar2 = crt::cached_ptd_host::get_raw_ptd(&cStack_48);
    paVar2->_tdoserrno = cStack_48._current_doserrno._value;
  }
  return iVar1;
}
```
