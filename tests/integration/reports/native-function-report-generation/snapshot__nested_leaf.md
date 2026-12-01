# Function `snapshot::nested_leaf` at `0x1400016D0`

## Function information

- **Entry address:** `0x1400016D0`
- **Name:** `snapshot::nested_leaf`
- **Namespace:** `snapshot`
- **Signature:** `uint4 __cdecl nested_leaf(uint4 param_1, uint4 param_2)`
- **Body ranges:** `0x1400016D0-0x140001717`
- **Body address count:** `72`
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

- [snapshot__nested_control_flow.md](snapshot__nested_control_flow.md) — `snapshot::nested_control_flow` at `0x140001720`
- [fixture_entry.md](fixture_entry.md) — `fixture_entry` at `0x140001C30`

</details>

## Low p-code

- **Original instructions:** `27`
- **P-code instructions (operations):** `157`

<details>
<summary>Expand low p-code</summary>

### `0x1400016D0` `XOR R8D,R8D`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R8D = INT_XOR(R8D, R8D)
R8 = INT_ZEXT(R8D)
SF = INT_SLESS(R8D, 0x0:4)
ZF = INT_EQUAL(R8D, 0x0:4)
unique_58300:4 = INT_AND(R8D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400016D3` `MOV R9D,R8D`

```text
R9D = COPY(R8D)
R9 = INT_ZEXT(R9D)
```

### `0x1400016D6` `LEA EAX,[R8 + RDX*0x1]`

```text
unique_9300:8 = INT_MULT(RDX, 0x1:8)
unique_9500:8 = INT_ADD(R8, unique_9300:8)
EAX = SUBPIECE(unique_9500:8, 0x0:4)
RAX = INT_ZEXT(EAX)
```

### `0x1400016DA` `TEST AL,0x1`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D1F00:1 = INT_AND(AL, 0x1:1)
SF = INT_SLESS(unique_D1F00:1, 0x0:1)
ZF = INT_EQUAL(unique_D1F00:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D1F00:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400016DC` `JZ 0x1400016f2`

```text
CBRANCH(ram[0x1400016F2]:8, ZF)
```

### `0x1400016DE` `TEST CL,0x4`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D2700:1 = INT_AND(CL, 0x4:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400016E1` `JZ 0x1400016eb`

```text
CBRANCH(ram[0x1400016EB]:8, ZF)
```

### `0x1400016E3` `ADD ECX,0x7`

```text
CF = INT_CARRY(ECX, 0x7:4)
OF = INT_SCARRY(ECX, 0x7:4)
ECX = INT_ADD(ECX, 0x7:4)
RCX = INT_ZEXT(ECX)
SF = INT_SLESS(ECX, 0x0:4)
ZF = INT_EQUAL(ECX, 0x0:4)
unique_58300:4 = INT_AND(ECX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400016E6` `ADD ECX,R9D`

```text
CF = INT_CARRY(ECX, R9D)
OF = INT_SCARRY(ECX, R9D)
ECX = INT_ADD(ECX, R9D)
RCX = INT_ZEXT(ECX)
SF = INT_SLESS(ECX, 0x0:4)
ZF = INT_EQUAL(ECX, 0x0:4)
unique_58300:4 = INT_AND(ECX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400016E9` `JMP 0x140001708`

```text
BRANCH(ram[0x140001708]:8)
```

### `0x1400016EB` `ADD EAX,0x31`

```text
CF = INT_CARRY(EAX, 0x31:4)
OF = INT_SCARRY(EAX, 0x31:4)
EAX = INT_ADD(EAX, 0x31:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400016EE` `XOR ECX,EAX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
ECX = INT_XOR(ECX, EAX)
RCX = INT_ZEXT(ECX)
SF = INT_SLESS(ECX, 0x0:4)
ZF = INT_EQUAL(ECX, 0x0:4)
unique_58300:4 = INT_AND(ECX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400016F0` `JMP 0x140001708`

```text
BRANCH(ram[0x140001708]:8)
```

### `0x1400016F2` `TEST CL,0x2`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D2700:1 = INT_AND(CL, 0x2:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400016F5` `JZ 0x140001701`

```text
CBRANCH(ram[0x140001701]:8, ZF)
```

### `0x1400016F7` `MOV EAX,0xffffffff`

```text
RAX = COPY(0xFFFFFFFF:8)
```

### `0x1400016FC` `SUB EAX,R8D`

```text
CF = INT_LESS(EAX, R8D)
OF = INT_SBORROW(EAX, R8D)
EAX = INT_SUB(EAX, R8D)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400016FF` `JMP 0x140001706`

```text
BRANCH(ram[0x140001706]:8)
```

### `0x140001701` `MOV EAX,R8D`

```text
EAX = COPY(R8D)
RAX = INT_ZEXT(EAX)
```

### `0x140001704` `XOR EAX,EDX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EAX = INT_XOR(EAX, EDX)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001706` `ADD ECX,EAX`

```text
CF = INT_CARRY(ECX, EAX)
OF = INT_SCARRY(ECX, EAX)
ECX = INT_ADD(ECX, EAX)
RCX = INT_ZEXT(ECX)
SF = INT_SLESS(ECX, 0x0:4)
ZF = INT_EQUAL(ECX, 0x0:4)
unique_58300:4 = INT_AND(ECX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001708` `INC R8D`

```text
OF = INT_SCARRY(R8D, 0x1:4)
R8D = INT_ADD(R8D, 0x1:4)
R8 = INT_ZEXT(R8D)
SF = INT_SLESS(R8D, 0x0:4)
ZF = INT_EQUAL(R8D, 0x0:4)
unique_58300:4 = INT_AND(R8D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000170B` `ADD R9D,0x7`

```text
CF = INT_CARRY(R9D, 0x7:4)
OF = INT_SCARRY(R9D, 0x7:4)
R9D = INT_ADD(R9D, 0x7:4)
R9 = INT_ZEXT(R9D)
SF = INT_SLESS(R9D, 0x0:4)
ZF = INT_EQUAL(R9D, 0x0:4)
unique_58300:4 = INT_AND(R9D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000170F` `CMP R9D,0x15`

```text
unique_78B00:4 = COPY(R9D)
CF = INT_LESS(unique_78B00:4, 0x15:4)
OF = INT_SBORROW(unique_78B00:4, 0x15:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x15:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001713` `JC 0x1400016d6`

```text
CBRANCH(ram[0x1400016D6]:8, CF)
```

### `0x140001715` `MOV EAX,ECX`

```text
EAX = COPY(ECX)
RAX = INT_ZEXT(EAX)
```

### `0x140001717` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1`<br>Parameter `param_2`<br>Return type | [`uint4`](types/uint4.md) |

## Decompiled C

```c
#include "functions/FUN_1400016D0/FUN_1400016D0.h"
#include "types/builtins.h"

namespace snapshot {

uint4 __cdecl nested_leaf(uint4 param_1, uint4 param_2)

{
  uint4 uVar1;
  uint4 uVar2;
  uint4 uVar3;

  uVar2 = 0;
  uVar3 = 0;
  do {
    if ((uVar2 + param_2 & 1) == 0) {
      if ((param_1 & 2) == 0) {
        uVar1 = uVar2 ^ param_2;
      }
      else {
        uVar1 = -uVar2 - 1;
      }
      param_1 = param_1 + uVar1;
    }
    else if ((param_1 & 4) == 0) {
      param_1 = param_1 ^ uVar2 + param_2 + 0x31;
    }
    else {
      param_1 = param_1 + 7 + uVar3;
    }
    uVar2 = uVar2 + 1;
    uVar3 = uVar3 + 7;
  } while (uVar3 < 0x15);
  return param_1;
}
} // namespace snapshot
```
