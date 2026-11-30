# Function `vcrt::FlsGetValue` at `0x14000AD9C`

## Function information

- **Entry address:** `0x14000AD9C`
- **Name:** `vcrt::FlsGetValue`
- **Namespace:** `vcrt`
- **Signature:** `void_t* __cdecl FlsGetValue(uint4 param_1)`
- **Body ranges:** `0x14000AD9C-0x14000ADE1`
- **Body address count:** `70`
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

- **Original instructions:** `17`
- **P-code instructions (operations):** `61`

<details>
<summary>Expand low p-code</summary>

### `0x14000AD9C` `PUSH RBX`

```text
unique_4F900:8 = COPY(RBX)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000AD9E` `SUB RSP,0x20`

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

### `0x14000ADA2` `MOV EBX,ECX`

```text
EBX = COPY(ECX)
RBX = INT_ZEXT(EBX)
```

### `0x14000ADA4` `LEA R9,[0x140012fe8]`

```text
R9 = COPY(0x140012FE8:8)
```

### `0x14000ADAB` `MOV ECX,0x2`

```text
RCX = COPY(0x2:8)
```

### `0x14000ADB0` `LEA R8,[0x140012fe0]`

```text
R8 = COPY(0x140012FE0:8)
```

### `0x14000ADB7` `LEA RDX,[0x140012fe8]`

```text
RDX = COPY(0x140012FE8:8)
```

### `0x14000ADBE` `CALL 0x14000ac4c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000ADC3:8)
CALL(ram[0x14000AC4C]:8)
```

### `0x14000ADC3` `MOV ECX,EBX`

```text
ECX = COPY(EBX)
RCX = INT_ZEXT(ECX)
```

### `0x14000ADC5` `TEST RAX,RAX`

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

### `0x14000ADC8` `JZ 0x14000add6`

```text
CBRANCH(ram[0x14000ADD6]:8, ZF)
```

### `0x14000ADCA` `ADD RSP,0x20`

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

### `0x14000ADCE` `POP RBX`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBX = COPY(unique_A7200:8)
```

### `0x14000ADCF` `JMP qword ptr [0x14000e1f0]`

```text
BRANCHIND(ram[0x14000E1F0]:8)
```

### `0x14000ADD6` `ADD RSP,0x20`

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

### `0x14000ADDA` `POP RBX`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBX = COPY(unique_A7200:8)
```

### `0x14000ADDB` `JMP qword ptr [0x14000e178]`

```text
BRANCHIND(ram[0x14000E178]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | `PdbVoidPointer` |
| Parameter `param_1` | [`uint4`](types/uint4.md) |

## Decompiled C

```c
#include "functions/FUN_14000AD9C/FUN_14000AD9C.h"
#include "types/builtins.h"
#include "functions/FUN_14000AC4C/FUN_14000AC4C.h"
#include "globals/rdata/guard/default.h"

namespace vcrt {

void_t* __cdecl FlsGetValue(uint4 param_1)

{
  void_t * pvVar1;
  void_t* pvVar2;

  pvVar1 = try_get_function(2,"FlsGetValue",0x140012fe0,
                            "FlsGetValue");
  if (pvVar1 == 0) {
    pvVar2 = (void_t*)TlsGetValue(param_1);
    return pvVar2;
  }
                    /* WARNING: Could not recover jumptable at 0x00014000adcf. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  pvVar2 = (void_t*)(*::re::unverified_call_target
                                (reinterpret_cast<undefined8 (*)(void)>(guard::dispatch_icall_fptr))
                    )();
  return pvVar2;
}
} // namespace vcrt
```
