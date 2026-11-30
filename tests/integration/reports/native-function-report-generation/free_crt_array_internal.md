# Function `free_crt_array_internal` at `0x140004C98`

## Function information

- **Entry address:** `0x140004C98`
- **Name:** `free_crt_array_internal`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl free_crt_array_internal(void_t** param_1, uint8 param_2)`
- **Body ranges:** `0x140004C98-0x140004CC9`
- **Body address count:** `50`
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

- [_free_base.md](_free_base.md) — `_free_base` at `0x140002C00`

### Calling functions

- [acrt__locale__free_time.md](acrt__locale__free_time.md) — `acrt::locale::free_time` at `0x140004CCC`

</details>

## Low p-code

- **Original instructions:** `16`
- **P-code instructions (operations):** `75`

<details>
<summary>Expand low p-code</summary>

### `0x140004C98` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140004C9D` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140004C9E` `SUB RSP,0x20`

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

### `0x140004CA2` `LEA RDI,[RCX + RDX*0x8]`

```text
unique_9300:8 = INT_MULT(RDX, 0x8:8)
unique_9500:8 = INT_ADD(RCX, unique_9300:8)
RDI = COPY(unique_9500:8)
```

### `0x140004CA6` `MOV RBX,RCX`

```text
RBX = COPY(RCX)
```

### `0x140004CA9` `CMP RCX,RDI`

```text
unique_7A900:8 = COPY(RDI)
CF = INT_LESS(RCX, unique_7A900:8)
OF = INT_SBORROW(RCX, unique_7A900:8)
unique_7AB00:8 = INT_SUB(RCX, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004CAC` `JZ 0x140004cbf`

```text
CBRANCH(ram[0x140004CBF]:8, ZF)
```

### `0x140004CAE` `MOV RCX,qword ptr [RBX]`

```text
unique_23E00:8 = LOAD(ram, RBX)
RCX = COPY(unique_23E00:8)
```

### `0x140004CB1` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004CB6:8)
CALL(ram[0x140002C00]:8)
```

### `0x140004CB6` `ADD RBX,0x8`

```text
CF = INT_CARRY(RBX, 0x8:8)
OF = INT_SCARRY(RBX, 0x8:8)
RBX = INT_ADD(RBX, 0x8:8)
SF = INT_SLESS(RBX, 0x0:8)
ZF = INT_EQUAL(RBX, 0x0:8)
unique_58300:8 = INT_AND(RBX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004CBA` `CMP RBX,RDI`

```text
unique_7A900:8 = COPY(RDI)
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

### `0x140004CBD` `JNZ 0x140004cae`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140004CAE]:8, unique_24F00:1)
```

### `0x140004CBF` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x140004CC4` `ADD RSP,0x20`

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

### `0x140004CC8` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x140004CC9` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1` | `PdbFunctionType_6610` |
| Parameter `param_2` | [`uint8`](types/uint8.md) |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_140004C98/FUN_140004C98.h"
#include "types/builtins.h"
#include "functions/FUN_140002C00/FUN_140002C00.h"


void_t __cdecl free_crt_array_internal(void_t** param_1, uint8 param_2)

{
  void_t** ppvVar1;

  ppvVar1 = param_1 + param_2;
  for (; param_1 != ppvVar1; param_1 = param_1 + 1) {
    _free_base(*param_1);
  }
  return;
}
```
