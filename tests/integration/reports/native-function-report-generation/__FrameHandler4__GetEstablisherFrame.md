# Function `__FrameHandler4::GetEstablisherFrame` at `0x140006184`

## Function information

- **Entry address:** `0x140006184`
- **Name:** `__FrameHandler4::GetEstablisherFrame`
- **Namespace:** `__FrameHandler4`
- **Signature:** `uint8* __cdecl GetEstablisherFrame(uint8* param_1, ::_xDISPATCHER_CONTEXT* param_2, ::FH4::FuncInfo4* param_3, uint8* param_4)`
- **Body ranges:** `0x140006184-0x1400061A4`
- **Body address count:** `33`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `0`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- None

### Calling functions

- [CatchIt___FrameHandler4.md](CatchIt___FrameHandler4.md) — `CatchIt___FrameHandler4` at `0x140008274`

</details>

## Low p-code

- **Original instructions:** `11`
- **P-code instructions (operations):** `32`

<details>
<summary>Expand low p-code</summary>

### `0x140006184` `MOV RAX,qword ptr [RCX]`

```text
unique_23E00:8 = LOAD(ram, RCX)
RAX = COPY(unique_23E00:8)
```

### `0x140006187` `MOV RDX,RCX`

```text
RDX = COPY(RCX)
```

### `0x14000618A` `MOV qword ptr [R9],RAX`

```text
unique_D500:8 = COPY(RAX)
STORE(ram, R9, unique_D500:8)
```

### `0x14000618D` `TEST byte ptr [R8],0x1`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_23B00:1 = LOAD(ram, R8)
unique_D2700:1 = INT_AND(unique_23B00:1, 0x1:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006191` `JZ 0x1400061a1`

```text
CBRANCH(ram[0x1400061A1]:8, ZF)
```

### `0x140006193` `MOV ECX,dword ptr [R8 + 0x14]`

```text
unique_8F00:8 = INT_ADD(R8, 0x14:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x140006197` `MOV RAX,qword ptr [RDX]`

```text
unique_23E00:8 = LOAD(ram, RDX)
RAX = COPY(unique_23E00:8)
```

### `0x14000619A` `MOV RCX,qword ptr [RCX + RAX*0x1]`

```text
unique_9300:8 = INT_MULT(RAX, 0x1:8)
unique_9500:8 = INT_ADD(RCX, unique_9300:8)
unique_23E00:8 = LOAD(ram, unique_9500:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000619E` `MOV qword ptr [R9],RCX`

```text
unique_D500:8 = COPY(RCX)
STORE(ram, R9, unique_D500:8)
```

### `0x1400061A1` `MOV RAX,R9`

```text
RAX = COPY(R9)
```

### `0x1400061A4` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_2` | `PdbFunctionType_8495` |
| Parameter `param_3` | `PdbFunctionType_8899` |
| Parameter `param_1`<br>Parameter `param_4`<br>Return type | `PdbSimplePointer_6` |

## Decompiled C

```c
#include "functions/FUN_140006184/FUN_140006184.h"
#include "types/builtins.h"
#include "types/pdb/FH4/FH4.h"
#include "types/pdb/_global/_global.h"

namespace __FrameHandler4 {

uint8* __cdecl GetEstablisherFrame(uint8* param_1, ::_xDISPATCHER_CONTEXT* param_2, ::FH4::FuncInfo4* param_3, uint8* param_4)

{
  *param_4 = *param_1;
  if (((uint1)param_3->header & 1) != 0) {
    *param_4 = *(uint8 *)((uint8)param_3->dispFrame + *param_1);
  }
  return param_4;
}
} // namespace __FrameHandler4
```
