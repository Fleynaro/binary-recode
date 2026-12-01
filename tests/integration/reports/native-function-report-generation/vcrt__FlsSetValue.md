# Function `vcrt::FlsSetValue` at `0x14000ADE4`

## Function information

- **Entry address:** `0x14000ADE4`
- **Name:** `vcrt::FlsSetValue`
- **Namespace:** `vcrt`
- **Signature:** `int4 __cdecl FlsSetValue(uint4 param_1, void_t* param_2)`
- **Body ranges:** `0x14000ADE4-0x14000AE34`
- **Body address count:** `81`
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

- [try_get_function.md](try_get_function.md) — `try_get_function` at `0x14000AC4C`

### Calling functions

- [vcrt__getptd_noexit.md](vcrt__getptd_noexit.md) — `getptd_noexit` at `0x140007954`

</details>

## Low p-code

- **Original instructions:** `21`
- **P-code instructions (operations):** `66`

<details>
<summary>Expand low p-code</summary>

### `0x14000ADE4` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000ADE9` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000ADEA` `SUB RSP,0x20`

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

### `0x14000ADEE` `MOV RBX,RDX`

```text
RBX = COPY(RDX)
```

### `0x14000ADF1` `LEA R9,[0x140013000]`

```text
R9 = COPY(0x140013000:8)
```

### `0x14000ADF8` `MOV EDI,ECX`

```text
EDI = COPY(ECX)
RDI = INT_ZEXT(EDI)
```

### `0x14000ADFA` `LEA RDX,[0x140013000]`

```text
RDX = COPY(0x140013000:8)
```

### `0x14000AE01` `MOV ECX,0x3`

```text
RCX = COPY(0x3:8)
```

### `0x14000AE06` `LEA R8,[0x140012ff8]`

```text
R8 = COPY(0x140012FF8:8)
```

### `0x14000AE0D` `CALL 0x14000ac4c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000AE12:8)
CALL(ram[0x14000AC4C]:8)
```

### `0x14000AE12` `MOV RDX,RBX`

```text
RDX = COPY(RBX)
```

### `0x14000AE15` `MOV ECX,EDI`

```text
ECX = COPY(EDI)
RCX = INT_ZEXT(ECX)
```

### `0x14000AE17` `TEST RAX,RAX`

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

### `0x14000AE1A` `JZ 0x14000ae24`

```text
CBRANCH(ram[0x14000AE24]:8, ZF)
```

### `0x14000AE1C` `CALL qword ptr [0x14000e1f0]`

```text
unique_75000:8 = COPY(ram[0x14000E1F0]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000AE22:8)
CALLIND(unique_75000:8)
```

### `0x14000AE22` `JMP 0x14000ae2a`

```text
BRANCH(ram[0x14000AE2A]:8)
```

### `0x14000AE24` `CALL qword ptr [0x14000e180]`

```text
unique_75000:8 = COPY(ram[0x14000E180]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000AE2A:8)
CALLIND(unique_75000:8)
```

### `0x14000AE2A` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x14000AE2F` `ADD RSP,0x20`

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

### `0x14000AE33` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x14000AE34` `RET`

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
| Parameter `param_2` | `PdbVoidPointer` |
| Parameter `param_1` | [`uint4`](types/uint4.md) |

## Decompiled C

```c
#include "functions/FUN_14000ADE4/FUN_14000ADE4.h"
#include "types/builtins.h"
#include "functions/FUN_14000AC4C/FUN_14000AC4C.h"
#include "globals/rdata/guard/default.h"

namespace vcrt {

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int4 __cdecl FlsSetValue(uint4 param_1, void_t* param_2)

{
  int4 iVar1;
  void_t * pvVar2;

  pvVar2 = try_get_function(3,"FlsSetValue",reinterpret_cast<uint4 *>(0x140012ff8),
                            reinterpret_cast<uint4 *>("FlsSetValue"));
  if (pvVar2 == 0) {
    iVar1 = __imp_TlsSetValue(param_1,param_2);
  }
  else {
    iVar1 = (*::re::unverified_call_target
                        (reinterpret_cast<int4 (*)(void)>(guard::dispatch_icall_fptr)))();
  }
  return iVar1;
}
} // namespace vcrt
```
