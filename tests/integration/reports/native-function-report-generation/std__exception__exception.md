# Function `std::exception::exception` at `0x140009B8C`

## Function information

- **Entry address:** `0x140009B8C`
- **Name:** `std::exception::exception`
- **Namespace:** `std::exception`
- **Signature:** `::std_::exception_* __thiscall exception(::std_::exception_* this, ::std_::exception_* param_1)`
- **Body ranges:** `0x140009B8C-0x140009BBD`
- **Body address count:** `50`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__thiscall`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `0`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [__std_exception_copy.md](__std_exception_copy.md) — `__std_exception_copy` at `0x14000AF48`

### Calling functions

- None

</details>

## Low p-code

- **Original instructions:** `15`
- **P-code instructions (operations):** `47`

<details>
<summary>Expand low p-code</summary>

### `0x140009B8C` `PUSH RBX`

```text
unique_4F900:8 = COPY(RBX)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140009B8E` `SUB RSP,0x20`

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

### `0x140009B92` `MOV RBX,RCX`

```text
RBX = COPY(RCX)
```

### `0x140009B95` `MOV RAX,RDX`

```text
RAX = COPY(RDX)
```

### `0x140009B98` `LEA RCX,[0x140012f38]`

```text
RCX = COPY(0x140012F38:8)
```

### `0x140009B9F` `XORPS XMM0, XMM0`

```text
XMM0_Da = INT_XOR(XMM0_Da, XMM0_Da)
XMM0_Db = INT_XOR(XMM0_Db, XMM0_Db)
XMM0_Dc = INT_XOR(XMM0_Dc, XMM0_Dc)
XMM0_Dd = INT_XOR(XMM0_Dd, XMM0_Dd)
```

### `0x140009BA2` `MOV qword ptr [RBX],RCX`

```text
unique_D500:8 = COPY(RCX)
STORE(ram, RBX, unique_D500:8)
```

### `0x140009BA5` `LEA RDX,[RBX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x8:8)
RDX = COPY(unique_8F00:8)
```

### `0x140009BA9` `LEA RCX,[RAX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x8:8)
RCX = COPY(unique_8F00:8)
```

### `0x140009BAD` `MOVUPS xmmword ptr [RDX], XMM0`

```text
unique_D700:16 = COPY(XMM0)
STORE(ram, RDX, unique_D700:16)
```

### `0x140009BB0` `CALL 0x14000af48`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140009BB5:8)
CALL(ram[0x14000AF48]:8)
```

### `0x140009BB5` `MOV RAX,RBX`

```text
RAX = COPY(RBX)
```

### `0x140009BB8` `ADD RSP,0x20`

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

### `0x140009BBC` `POP RBX`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBX = COPY(unique_A7200:8)
```

### `0x140009BBD` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1`<br>Parameter `this`<br>Return type | `PdbSignaturePointer_40` |

## Decompiled C

```c
#include "functions/FUN_140009B8C/FUN_140009B8C.h"
#include "types/builtins.h"
#include "functions/FUN_14000AF48/FUN_14000AF48.h"
#include "globals/rdata/std/exception/default.h"


::std_::exception_* __thiscall std_::exception::exception(::std_::exception_* this_, ::std_::exception_* param_1)

{
  *(PdbFunctionType_4196* **)this_ = std_::exception::vftable;
  (this_->_Data)._What = 0;
  *(undefined8 *)&(this_->_Data)._DoFree = 0;
  __std_exception_copy(&param_1->_Data,&this_->_Data);
  return this_;
}
```
