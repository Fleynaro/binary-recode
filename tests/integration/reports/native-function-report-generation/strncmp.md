# Function `strncmp` at `0x14000D7C0`

## Function information

- **Entry address:** `0x14000D7C0`
- **Name:** `strncmp`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl strncmp(void)`
- **Body ranges:** `0x14000D7C0-0x14000D83C`
- **Body address count:** `125`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `0`
- **Calling functions:** `0`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- None

### Calling functions

- None

</details>

## Low p-code

- **Original instructions:** `37`
- **P-code instructions (operations):** `213`

<details>
<summary>Expand low p-code</summary>

### `0x14000D7C0` `SUB RDX,RCX`

```text
CF = INT_LESS(RDX, RCX)
OF = INT_SBORROW(RDX, RCX)
RDX = INT_SUB(RDX, RCX)
SF = INT_SLESS(RDX, 0x0:8)
ZF = INT_EQUAL(RDX, 0x0:8)
unique_58300:8 = INT_AND(RDX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D7C3` `TEST R8,R8`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(R8, R8)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D7C6` `JZ 0x14000d832`

```text
CBRANCH(ram[0x14000D832]:8, ZF)
```

### `0x14000D7C8` `TEST ECX,0x7`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D2B00:4 = INT_AND(ECX, 0x7:4)
SF = INT_SLESS(unique_D2B00:4, 0x0:4)
ZF = INT_EQUAL(unique_D2B00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D2B00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D7CE` `JZ 0x14000d7ed`

```text
CBRANCH(ram[0x14000D7ED]:8, ZF)
```

### `0x14000D7D0` `MOVZX EAX,byte ptr [RCX]`

```text
unique_23B00:1 = LOAD(ram, RCX)
EAX = INT_ZEXT(unique_23B00:1)
RAX = INT_ZEXT(EAX)
```

### `0x14000D7D3` `CMP AL,byte ptr [RDX + RCX*0x1]`

```text
unique_9300:8 = INT_MULT(RCX, 0x1:8)
unique_9500:8 = INT_ADD(RDX, unique_9300:8)
unique_23B00:1 = LOAD(ram, unique_9500:8)
unique_79D00:1 = COPY(unique_23B00:1)
CF = INT_LESS(AL, unique_79D00:1)
OF = INT_SBORROW(AL, unique_79D00:1)
unique_79F00:1 = INT_SUB(AL, unique_79D00:1)
SF = INT_SLESS(unique_79F00:1, 0x0:1)
ZF = INT_EQUAL(unique_79F00:1, 0x0:1)
unique_58300:1 = INT_AND(unique_79F00:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D7D6` `JNZ 0x14000d835`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000D835]:8, unique_24F00:1)
```

### `0x14000D7D8` `INC RCX`

```text
OF = INT_SCARRY(RCX, 0x1:8)
RCX = INT_ADD(RCX, 0x1:8)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D7DB` `DEC R8`

```text
OF = INT_SBORROW(R8, 0x1:8)
R8 = INT_SUB(R8, 0x1:8)
SF = INT_SLESS(R8, 0x0:8)
ZF = INT_EQUAL(R8, 0x0:8)
unique_58300:8 = INT_AND(R8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D7DE` `JZ 0x14000d832`

```text
CBRANCH(ram[0x14000D832]:8, ZF)
```

### `0x14000D7E0` `TEST AL,AL`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D2F00:1 = INT_AND(AL, AL)
SF = INT_SLESS(unique_D2F00:1, 0x0:1)
ZF = INT_EQUAL(unique_D2F00:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2F00:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D7E2` `JZ 0x14000d832`

```text
CBRANCH(ram[0x14000D832]:8, ZF)
```

### `0x14000D7E4` `TEST RCX,0x7`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D2D00:8 = INT_AND(RCX, 0x7:8)
SF = INT_SLESS(unique_D2D00:8, 0x0:8)
ZF = INT_EQUAL(unique_D2D00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D2D00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D7EB` `JNZ 0x14000d7d0`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000D7D0]:8, unique_24F00:1)
```

### `0x14000D7ED` `MOV R11,-0x7f7f7f7f7f7f7f80`

```text
R11 = COPY(0x8080808080808080:8)
```

### `0x14000D7F7` `MOV R10,-0x101010101010101`

```text
R10 = COPY(0xFEFEFEFEFEFEFEFF:8)
```

### `0x14000D801` `LEA EAX,[RDX + RCX*0x1]`

```text
unique_9300:8 = INT_MULT(RCX, 0x1:8)
unique_9500:8 = INT_ADD(RDX, unique_9300:8)
EAX = SUBPIECE(unique_9500:8, 0x0:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000D804` `AND EAX,0xfff`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EAX = INT_AND(EAX, 0xFFF:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D809` `CMP EAX,0xff8`

```text
CF = INT_LESS(EAX, 0xFF8:4)
OF = INT_SBORROW(EAX, 0xFF8:4)
unique_77900:4 = INT_SUB(EAX, 0xFF8:4)
SF = INT_SLESS(unique_77900:4, 0x0:4)
ZF = INT_EQUAL(unique_77900:4, 0x0:4)
unique_58300:4 = INT_AND(unique_77900:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D80E` `JA 0x14000d7d0`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x14000D7D0]:8, unique_25400:1)
```

### `0x14000D810` `MOV RAX,qword ptr [RCX]`

```text
unique_23E00:8 = LOAD(ram, RCX)
RAX = COPY(unique_23E00:8)
```

### `0x14000D813` `CMP RAX,qword ptr [RDX + RCX*0x1]`

```text
unique_9300:8 = INT_MULT(RCX, 0x1:8)
unique_9500:8 = INT_ADD(RDX, unique_9300:8)
unique_23E00:8 = LOAD(ram, unique_9500:8)
unique_7A900:8 = COPY(unique_23E00:8)
CF = INT_LESS(RAX, unique_7A900:8)
OF = INT_SBORROW(RAX, unique_7A900:8)
unique_7AB00:8 = INT_SUB(RAX, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D817` `JNZ 0x14000d7d0`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000D7D0]:8, unique_24F00:1)
```

### `0x14000D819` `ADD RCX,0x8`

```text
CF = INT_CARRY(RCX, 0x8:8)
OF = INT_SCARRY(RCX, 0x8:8)
RCX = INT_ADD(RCX, 0x8:8)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D81D` `SUB R8,0x8`

```text
CF = INT_LESS(R8, 0x8:8)
OF = INT_SBORROW(R8, 0x8:8)
R8 = INT_SUB(R8, 0x8:8)
SF = INT_SLESS(R8, 0x0:8)
ZF = INT_EQUAL(R8, 0x0:8)
unique_58300:8 = INT_AND(R8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D821` `JBE 0x14000d832`

```text
unique_25100:1 = BOOL_OR(CF, ZF)
CBRANCH(ram[0x14000D832]:8, unique_25100:1)
```

### `0x14000D823` `LEA R9,[R10 + RAX*0x1]`

```text
unique_9300:8 = INT_MULT(RAX, 0x1:8)
unique_9500:8 = INT_ADD(R10, unique_9300:8)
R9 = COPY(unique_9500:8)
```

### `0x14000D827` `NOT RAX`

```text
RAX = INT_NEGATE(RAX)
```

### `0x14000D82A` `AND RAX,R9`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
RAX = INT_AND(RAX, R9)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D82D` `TEST R11,RAX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(R11, RAX)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D830` `JZ 0x14000d801`

```text
CBRANCH(ram[0x14000D801]:8, ZF)
```

### `0x14000D832` `XOR EAX,EAX`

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

### `0x14000D834` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x14000D835` `SBB RAX,RAX`

```text
unique_57700:8 = INT_ZEXT(CF)
CF = INT_LESS(RAX, RAX)
OF = INT_SBORROW(RAX, RAX)
unique_57B00:8 = INT_SUB(RAX, RAX)
unique_57C00:1 = INT_LESS(unique_57B00:8, unique_57700:8)
CF = BOOL_OR(CF, unique_57C00:1)
unique_57E00:1 = INT_SBORROW(unique_57B00:8, unique_57700:8)
OF = BOOL_XOR(OF, unique_57E00:1)
RAX = INT_SUB(unique_57B00:8, unique_57700:8)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D838` `OR RAX,0x1`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
RAX = INT_OR(RAX, 0x1:8)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D83C` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_14000D7C0/FUN_14000D7C0.h"
#include "types/builtins.h"


void_t __cdecl strncmp(void)

{
  uint8 *in_RCX;
  int8 in_RDX;
  int8 iVar1;
  uint8 in_R8;
  bool bVar2;
  uint8 uVar3;

  iVar1 = in_RDX - (int8)in_RCX;
  if (in_R8 != 0) {
    do {
      if ((reinterpret_cast<uint8>(in_RCX) & 7) == 0) {
        while ((((int4)iVar1 + (int4)in_RCX & 0xfffU) < 0xff9 &&
               (uVar3 = *in_RCX, uVar3 == *(uint8 *)(iVar1 + (int8)in_RCX)))) {
          in_RCX = in_RCX + 1;
          bVar2 = in_R8 < 8;
          in_R8 = in_R8 - 8;
          if (bVar2 || in_R8 == 0) {
            return;
          }
          if ((~uVar3 & uVar3 + 0xfefefefefefefeff & 0x8080808080808080) != 0) {
            return;
          }
        }
      }
      uVar3 = *in_RCX;
      if ((char)uVar3 != *(char *)(iVar1 + (int8)in_RCX)) {
        return;
      }
      in_RCX = (uint8 *)((int8)in_RCX + 1);
      in_R8 = in_R8 - 1;
    } while ((in_R8 != 0) && ((char)uVar3 != '\0'));
  }
  return;
}
```
