# Function `_updatetlocinfoEx_nolock` at `0x140003B0C`

## Function information

- **Entry address:** `0x140003B0C`
- **Name:** `_updatetlocinfoEx_nolock`
- **Namespace:** `Global`
- **Signature:** `::crt::locale::data* __cdecl _updatetlocinfoEx_nolock(::crt::locale::data** param_1, ::crt::locale::data* param_2)`
- **Body ranges:** `0x140003B0C-0x140003B70`
- **Body address count:** `101`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `3`
- **Calling functions:** `2`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [acrt__add_locale_ref.md](acrt__add_locale_ref.md) — `add_locale_ref` at `0x140003768`
- [acrt__free_locale.md](acrt__free_locale.md) — `free_locale` at `0x1400037F4`
- [acrt__release_locale_ref.md](acrt__release_locale_ref.md) — `acrt::release_locale_ref` at `0x1400039F4`

### Calling functions

- [crt__seh_guarded_call_void__operator_lambda_410d79af7f07d98d83a3f525b3859a53_lambda_3e16ef9562a7dcce91392c22ab16ea36___l__D50540C1AECF862F.md](crt__seh_guarded_call_void__operator_lambda_410d79af7f07d98d83a3f525b3859a53_lambda_3e16ef9562a7dcce91392c22ab16ea36___l__D50540C1AECF862F.md) — `operator_lambda_410d79af7f07d98d83a3f525b3859a53_lambda_3e16ef9562a7dcce91392c22ab16ea36___lambda_38119f0e861e05405d8a144b9b982f0a__` at `0x140003080`
- [acrt__update_thread_locale_data.md](acrt__update_thread_locale_data.md) — `acrt::update_thread_locale_data` at `0x140003A9C`

</details>

## Low p-code

- **Original instructions:** `33`
- **P-code instructions (operations):** `132`

<details>
<summary>Expand low p-code</summary>

### `0x140003B0C` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140003B11` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140003B12` `SUB RSP,0x20`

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

### `0x140003B16` `MOV RDI,RDX`

```text
RDI = COPY(RDX)
```

### `0x140003B19` `TEST RDX,RDX`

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

### `0x140003B1C` `JZ 0x140003b64`

```text
CBRANCH(ram[0x140003B64]:8, ZF)
```

### `0x140003B1E` `TEST RCX,RCX`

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

### `0x140003B21` `JZ 0x140003b64`

```text
CBRANCH(ram[0x140003B64]:8, ZF)
```

### `0x140003B23` `MOV RBX,qword ptr [RCX]`

```text
unique_23E00:8 = LOAD(ram, RCX)
RBX = COPY(unique_23E00:8)
```

### `0x140003B26` `CMP RBX,RDX`

```text
unique_7A900:8 = COPY(RDX)
CF = INT_LESS(RBX, unique_7A900:8)
OF = INT_SBORROW(RBX, unique_7A900:8)
unique_7AB00:8 = INT_SUB(RBX, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140003B29` `JNZ 0x140003b30`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140003B30]:8, unique_24F00:1)
```

### `0x140003B2B` `MOV RAX,RDI`

```text
RAX = COPY(RDI)
```

### `0x140003B2E` `JMP 0x140003b66`

```text
BRANCH(ram[0x140003B66]:8)
```

### `0x140003B30` `MOV qword ptr [RCX],RDI`

```text
unique_D500:8 = COPY(RDI)
STORE(ram, RCX, unique_D500:8)
```

### `0x140003B33` `MOV RCX,RDI`

```text
RCX = COPY(RDI)
```

### `0x140003B36` `CALL 0x140003768`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140003B3B:8)
CALL(ram[0x140003768]:8)
```

### `0x140003B3B` `TEST RBX,RBX`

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

### `0x140003B3E` `JZ 0x140003b2b`

```text
CBRANCH(ram[0x140003B2B]:8, ZF)
```

### `0x140003B40` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x140003B43` `CALL 0x1400039f4`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140003B48:8)
CALL(ram[0x1400039F4]:8)
```

### `0x140003B48` `CMP dword ptr [RBX + 0x10],0x0`

```text
unique_8F00:8 = INT_ADD(RBX, 0x10:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
unique_78B00:4 = COPY(unique_23D00:4)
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

### `0x140003B4C` `JNZ 0x140003b2b`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140003B2B]:8, unique_24F00:1)
```

### `0x140003B4E` `LEA RAX,[0x140019070]`

```text
RAX = COPY(0x140019070:8)
```

### `0x140003B55` `CMP RBX,RAX`

```text
unique_7A900:8 = COPY(RAX)
CF = INT_LESS(RBX, unique_7A900:8)
OF = INT_SBORROW(RBX, unique_7A900:8)
unique_7AB00:8 = INT_SUB(RBX, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140003B58` `JZ 0x140003b2b`

```text
CBRANCH(ram[0x140003B2B]:8, ZF)
```

### `0x140003B5A` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x140003B5D` `CALL 0x1400037f4`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140003B62:8)
CALL(ram[0x1400037F4]:8)
```

### `0x140003B62` `JMP 0x140003b2b`

```text
BRANCH(ram[0x140003B2B]:8)
```

### `0x140003B64` `XOR EAX,EAX`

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

### `0x140003B66` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x140003B6B` `ADD RSP,0x20`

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

### `0x140003B6F` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x140003B70` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_2`<br>Return type | `PdbFunctionType_4221` |
| Parameter `param_1` | `PdbFunctionType_4757` |

## Decompiled C

```c
#include "functions/FUN_140003B0C/FUN_140003B0C.h"
#include "types/builtins.h"
#include "types/pdb/crt/locale/locale.h"
#include "functions/FUN_140003768/FUN_140003768.h"
#include "functions/FUN_1400037F4/FUN_1400037F4.h"
#include "functions/FUN_1400039F4/FUN_1400039F4.h"
#include "globals/data/acrt/default.h"


::crt::locale::data* __cdecl _updatetlocinfoEx_nolock(::crt::locale::data** param_1, ::crt::locale::data* param_2)

{
  crt::locale::data* pcVar1;

  if ((param_2 == 0) || (param_1 == 0)) {
    param_2 = 0;
  }
  else {
    pcVar1 = *param_1;
    if (pcVar1 != param_2) {
      *param_1 = param_2;
      acrt::add_locale_ref(param_2);
      if (((pcVar1 != 0) && (acrt::release_locale_ref(pcVar1), pcVar1->refcount == 0)) &&
         (pcVar1 != (crt::locale::data*)0x140019070)) {
        acrt::free_locale(pcVar1);
      }
    }
  }
  return param_2;
}
```
