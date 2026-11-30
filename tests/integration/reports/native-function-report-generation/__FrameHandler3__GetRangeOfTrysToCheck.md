# Function `__FrameHandler3::GetRangeOfTrysToCheck` at `0x1400061A8`

## Function information

- **Entry address:** `0x1400061A8`
- **Name:** `__FrameHandler3::GetRangeOfTrysToCheck`
- **Namespace:** `__FrameHandler3`
- **Signature:** `::std_::pair___FrameHandler3_TryBlockMap_iterator___FrameHandler3_TryBlockMap_iterator __cdecl GetRangeOfTrysToCheck(::__FrameHandler3::TryBlockMap_* param_1, int4 param_2, ::_xDISPATCHER_CONTEXT* param_3, ::_s_FuncInfo* param_4, int4 param_5)`
- **Body ranges:** `0x1400061A8-0x1400062E4`
- **Body address count:** `317`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `2`
- **Calling functions:** `2`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [abort.md](abort.md) — `abort` at `0x140002C58`
- [__FrameHandler3__StateFromControlPc.md](__FrameHandler3__StateFromControlPc.md) — `StateFromControlPc` at `0x140007AB0`

### Calling functions

- [FindHandler___FrameHandler3.md](FindHandler___FrameHandler3.md) — `FindHandler___FrameHandler3` at `0x140008348`
- [FindHandlerForForeignException___FrameHandler3.md](FindHandlerForForeignException___FrameHandler3.md) — `FindHandlerForForeignException___FrameHandler3` at `0x140008D1C`

</details>

## Low p-code

- **Original instructions:** `96`
- **P-code instructions (operations):** `420`

<details>
<summary>Expand low p-code</summary>

### `0x1400061A8` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x1400061AD` `MOV qword ptr [RSP + 0x10],RBP`

```text
unique_9D00:8 = INT_ADD(0x10:8, RSP)
unique_D500:8 = COPY(RBP)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x1400061B2` `MOV qword ptr [RSP + 0x18],RSI`

```text
unique_9D00:8 = INT_ADD(0x18:8, RSP)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x1400061B7` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400061B8` `PUSH R12`

```text
unique_4F900:8 = COPY(R12)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400061BA` `PUSH R13`

```text
unique_4F900:8 = COPY(R13)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400061BC` `PUSH R14`

```text
unique_4F900:8 = COPY(R14)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400061BE` `PUSH R15`

```text
unique_4F900:8 = COPY(R15)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400061C0` `SUB RSP,0x40`

```text
CF = INT_LESS(RSP, 0x40:8)
OF = INT_SBORROW(RSP, 0x40:8)
RSP = INT_SUB(RSP, 0x40:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400061C4` `MOV RBX,qword ptr [RSP + 0x90]`

```text
unique_A600:8 = INT_ADD(0x90:8, RSP)
unique_23E00:8 = LOAD(ram, unique_A600:8)
RBX = COPY(unique_23E00:8)
```

### `0x1400061CC` `MOV R12,RDX`

```text
R12 = COPY(RDX)
```

### `0x1400061CF` `MOV RBP,RCX`

```text
RBP = COPY(RCX)
```

### `0x1400061D2` `MOV RDX,R9`

```text
RDX = COPY(R9)
```

### `0x1400061D5` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x1400061D8` `MOV RDI,R9`

```text
RDI = COPY(R9)
```

### `0x1400061DB` `MOV R15D,R8D`

```text
R15D = COPY(R8D)
R15 = INT_ZEXT(R15D)
```

### `0x1400061DE` `MOV R14D,dword ptr [RBX + 0xc]`

```text
unique_8F00:8 = INT_ADD(RBX, 0xC:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
R14D = COPY(unique_23D00:4)
R14 = INT_ZEXT(R14D)
```

### `0x1400061E2` `CALL 0x140007ab0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400061E7:8)
CALL(ram[0x140007AB0]:8)
```

### `0x1400061E7` `XOR R10D,R10D`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R10D = INT_XOR(R10D, R10D)
R10 = INT_ZEXT(R10D)
SF = INT_SLESS(R10D, 0x0:4)
ZF = INT_EQUAL(R10D, 0x0:4)
unique_58300:4 = INT_AND(R10D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400061EA` `MOV ESI,EAX`

```text
ESI = COPY(EAX)
RSI = INT_ZEXT(ESI)
```

### `0x1400061EC` `TEST R14D,R14D`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3300:4 = INT_AND(R14D, R14D)
SF = INT_SLESS(unique_D3300:4, 0x0:4)
ZF = INT_EQUAL(unique_D3300:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D3300:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400061EF` `JZ 0x1400062e0`

```text
CBRANCH(ram[0x1400062E0]:8, ZF)
```

### `0x1400061F5` `MOV R11,qword ptr [RDI + 0x8]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
R11 = COPY(unique_23E00:8)
```

### `0x1400061F9` `OR EAX,0xffffffff`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EAX = INT_OR(EAX, 0xFFFFFFFF:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400061FC` `MOVSXD RBX,dword ptr [RBX + 0x10]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x10:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RBX = INT_SEXT(unique_23D00:4)
```

### `0x140006200` `MOV R9D,EAX`

```text
R9D = COPY(EAX)
R9 = INT_ZEXT(R9D)
```

### `0x140006203` `MOV R13D,EAX`

```text
R13D = COPY(EAX)
R13 = INT_ZEXT(R13D)
```

### `0x140006206` `MOV EDX,R14D`

```text
EDX = COPY(R14D)
RDX = INT_ZEXT(EDX)
```

### `0x140006209` `LEA R8D,[RDX + -0x1]`

```text
unique_8F00:8 = INT_ADD(RDX, 0xFFFFFFFFFFFFFFFF:8)
R8D = SUBPIECE(unique_8F00:8, 0x0:4)
R8 = INT_ZEXT(R8D)
```

### `0x14000620D` `LEA RCX,[R8 + R8*0x4]`

```text
unique_9300:8 = INT_MULT(R8, 0x4:8)
unique_9500:8 = INT_ADD(R8, unique_9300:8)
RCX = COPY(unique_9500:8)
```

### `0x140006211` `LEA RAX,[R11 + RCX*0x4]`

```text
unique_9300:8 = INT_MULT(RCX, 0x4:8)
unique_9500:8 = INT_ADD(R11, unique_9300:8)
RAX = COPY(unique_9500:8)
```

### `0x140006215` `CMP ESI,dword ptr [RAX + RBX*0x1 + 0x4]`

```text
unique_9E00:8 = INT_ADD(0x4:8, RAX)
unique_9F00:8 = INT_MULT(RBX, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D400:4 = LOAD(ram, unique_A100:8)
unique_7A600:4 = COPY(unique_D400:4)
CF = INT_LESS(ESI, unique_7A600:4)
OF = INT_SBORROW(ESI, unique_7A600:4)
unique_7A800:4 = INT_SUB(ESI, unique_7A600:4)
SF = INT_SLESS(unique_7A800:4, 0x0:4)
ZF = INT_EQUAL(unique_7A800:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A800:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006219` `JLE 0x140006221`

```text
unique_25D00:1 = INT_NOTEQUAL(OF, SF)
unique_25F00:1 = BOOL_OR(ZF, unique_25D00:1)
CBRANCH(ram[0x140006221]:8, unique_25F00:1)
```

### `0x14000621B` `CMP ESI,dword ptr [RAX + RBX*0x1 + 0x8]`

```text
unique_9E00:8 = INT_ADD(0x8:8, RAX)
unique_9F00:8 = INT_MULT(RBX, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D400:4 = LOAD(ram, unique_A100:8)
unique_7A600:4 = COPY(unique_D400:4)
CF = INT_LESS(ESI, unique_7A600:4)
OF = INT_SBORROW(ESI, unique_7A600:4)
unique_7A800:4 = INT_SUB(ESI, unique_7A600:4)
SF = INT_SLESS(unique_7A800:4, 0x0:4)
ZF = INT_EQUAL(unique_7A800:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A800:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000621F` `JLE 0x140006229`

```text
unique_25D00:1 = INT_NOTEQUAL(OF, SF)
unique_25F00:1 = BOOL_OR(ZF, unique_25D00:1)
CBRANCH(ram[0x140006229]:8, unique_25F00:1)
```

### `0x140006221` `MOV EDX,R8D`

```text
EDX = COPY(R8D)
RDX = INT_ZEXT(EDX)
```

### `0x140006224` `TEST R8D,R8D`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3300:4 = INT_AND(R8D, R8D)
SF = INT_SLESS(unique_D3300:4, 0x0:4)
ZF = INT_EQUAL(unique_D3300:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D3300:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006227` `JNZ 0x140006209`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140006209]:8, unique_24F00:1)
```

### `0x140006229` `MOV R8D,R10D`

```text
R8D = COPY(R10D)
R8 = INT_ZEXT(R8D)
```

### `0x14000622C` `TEST EDX,EDX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3300:4 = INT_AND(EDX, EDX)
SF = INT_SLESS(unique_D3300:4, 0x0:4)
ZF = INT_EQUAL(unique_D3300:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D3300:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000622E` `JZ 0x140006240`

```text
CBRANCH(ram[0x140006240]:8, ZF)
```

### `0x140006230` `LEA EAX,[RDX + -0x1]`

```text
unique_8F00:8 = INT_ADD(RDX, 0xFFFFFFFFFFFFFFFF:8)
EAX = SUBPIECE(unique_8F00:8, 0x0:4)
RAX = INT_ZEXT(EAX)
```

### `0x140006233` `LEA RAX,[RAX + RAX*0x4]`

```text
unique_9300:8 = INT_MULT(RAX, 0x4:8)
unique_9500:8 = INT_ADD(RAX, unique_9300:8)
RAX = COPY(unique_9500:8)
```

### `0x140006237` `LEA RDX,[RBX + RAX*0x4]`

```text
unique_9300:8 = INT_MULT(RAX, 0x4:8)
unique_9500:8 = INT_ADD(RBX, unique_9300:8)
RDX = COPY(unique_9500:8)
```

### `0x14000623B` `ADD RDX,R11`

```text
CF = INT_CARRY(RDX, R11)
OF = INT_SCARRY(RDX, R11)
RDX = INT_ADD(RDX, R11)
SF = INT_SLESS(RDX, 0x0:8)
ZF = INT_EQUAL(RDX, 0x0:8)
unique_58300:8 = INT_AND(RDX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000623E` `JMP 0x140006243`

```text
BRANCH(ram[0x140006243]:8)
```

### `0x140006240` `MOV RDX,R10`

```text
RDX = COPY(R10)
```

### `0x140006243` `LEA RCX,[R11 + RBX*0x1]`

```text
unique_9300:8 = INT_MULT(RBX, 0x1:8)
unique_9500:8 = INT_ADD(R11, unique_9300:8)
RCX = COPY(unique_9500:8)
```

### `0x140006247` `OR R11D,0xffffffff`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R11D = INT_OR(R11D, 0xFFFFFFFF:4)
R11 = INT_ZEXT(R11D)
SF = INT_SLESS(R11D, 0x0:4)
ZF = INT_EQUAL(R11D, 0x0:4)
unique_58300:4 = INT_AND(R11D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000624B` `TEST RDX,RDX`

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

### `0x14000624E` `JZ 0x14000625f`

```text
CBRANCH(ram[0x14000625F]:8, ZF)
```

### `0x140006250` `MOV EAX,dword ptr [RDX + 0x4]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x4:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140006253` `CMP dword ptr [RCX],EAX`

```text
unique_23D00:4 = LOAD(ram, RCX)
unique_79700:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_79700:4, EAX)
OF = INT_SBORROW(unique_79700:4, EAX)
unique_79900:4 = INT_SUB(unique_79700:4, EAX)
SF = INT_SLESS(unique_79900:4, 0x0:4)
ZF = INT_EQUAL(unique_79900:4, 0x0:4)
unique_58300:4 = INT_AND(unique_79900:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006255` `JLE 0x14000627a`

```text
unique_25D00:1 = INT_NOTEQUAL(OF, SF)
unique_25F00:1 = BOOL_OR(ZF, unique_25D00:1)
CBRANCH(ram[0x14000627A]:8, unique_25F00:1)
```

### `0x140006257` `MOV EAX,dword ptr [RDX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x8:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000625A` `CMP dword ptr [RCX + 0x4],EAX`

```text
unique_8F00:8 = INT_ADD(RCX, 0x4:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
unique_79700:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_79700:4, EAX)
OF = INT_SBORROW(unique_79700:4, EAX)
unique_79900:4 = INT_SUB(unique_79700:4, EAX)
SF = INT_SLESS(unique_79900:4, 0x0:4)
ZF = INT_EQUAL(unique_79900:4, 0x0:4)
unique_58300:4 = INT_AND(unique_79900:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000625D` `JG 0x14000627a`

```text
unique_26000:1 = BOOL_NEGATE(ZF)
unique_26100:1 = INT_EQUAL(OF, SF)
unique_26300:1 = BOOL_AND(unique_26000:1, unique_26100:1)
CBRANCH(ram[0x14000627A]:8, unique_26300:1)
```

### `0x14000625F` `CMP R15D,dword ptr [RCX]`

```text
unique_D400:4 = LOAD(ram, RCX)
unique_7A600:4 = COPY(unique_D400:4)
CF = INT_LESS(R15D, unique_7A600:4)
OF = INT_SBORROW(R15D, unique_7A600:4)
unique_7A800:4 = INT_SUB(R15D, unique_7A600:4)
SF = INT_SLESS(unique_7A800:4, 0x0:4)
ZF = INT_EQUAL(unique_7A800:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A800:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006262` `JL 0x14000627a`

```text
unique_25A00:1 = INT_NOTEQUAL(OF, SF)
CBRANCH(ram[0x14000627A]:8, unique_25A00:1)
```

### `0x140006264` `CMP R15D,dword ptr [RCX + 0x4]`

```text
unique_8F00:8 = INT_ADD(RCX, 0x4:8)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_7A600:4 = COPY(unique_D400:4)
CF = INT_LESS(R15D, unique_7A600:4)
OF = INT_SBORROW(R15D, unique_7A600:4)
unique_7A800:4 = INT_SUB(R15D, unique_7A600:4)
SF = INT_SLESS(unique_7A800:4, 0x0:4)
ZF = INT_EQUAL(unique_7A800:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A800:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006268` `JG 0x14000627a`

```text
unique_26000:1 = BOOL_NEGATE(ZF)
unique_26100:1 = INT_EQUAL(OF, SF)
unique_26300:1 = BOOL_AND(unique_26000:1, unique_26100:1)
CBRANCH(ram[0x14000627A]:8, unique_26300:1)
```

### `0x14000626A` `CMP R9D,R11D`

```text
unique_7A300:4 = COPY(R11D)
CF = INT_LESS(R9D, unique_7A300:4)
OF = INT_SBORROW(R9D, unique_7A300:4)
unique_7A500:4 = INT_SUB(R9D, unique_7A300:4)
SF = INT_SLESS(unique_7A500:4, 0x0:4)
ZF = INT_EQUAL(unique_7A500:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A500:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000626D` `MOV EAX,R8D`

```text
EAX = COPY(R8D)
RAX = INT_ZEXT(EAX)
```

### `0x140006270` `MOV R13D,R8D`

```text
R13D = COPY(R8D)
R13 = INT_ZEXT(R13D)
```

### `0x140006273` `CMOVNZ EAX,R9D`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
unique_77000:4 = COPY(R9D)
RAX = INT_ZEXT(EAX)
unique_77100:1 = BOOL_NEGATE(unique_24F00:1)
CBRANCH(ram[0x140006277]:8, unique_77100:1)
EAX = COPY(unique_77000:4)
```

### `0x140006277` `MOV R9D,EAX`

```text
R9D = COPY(EAX)
R9 = INT_ZEXT(R9D)
```

### `0x14000627A` `INC R8D`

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

### `0x14000627D` `ADD RCX,0x14`

```text
CF = INT_CARRY(RCX, 0x14:8)
OF = INT_SCARRY(RCX, 0x14:8)
RCX = INT_ADD(RCX, 0x14:8)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006281` `CMP R8D,R14D`

```text
unique_7A300:4 = COPY(R14D)
CF = INT_LESS(R8D, unique_7A300:4)
OF = INT_SBORROW(R8D, unique_7A300:4)
unique_7A500:4 = INT_SUB(R8D, unique_7A300:4)
SF = INT_SLESS(unique_7A500:4, 0x0:4)
ZF = INT_EQUAL(unique_7A500:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A500:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006284` `JC 0x14000624b`

```text
CBRANCH(ram[0x14000624B]:8, CF)
```

### `0x140006286` `CMP R9D,R11D`

```text
unique_7A300:4 = COPY(R11D)
CF = INT_LESS(R9D, unique_7A300:4)
OF = INT_SBORROW(R9D, unique_7A300:4)
unique_7A500:4 = INT_SUB(R9D, unique_7A300:4)
SF = INT_SLESS(unique_7A500:4, 0x0:4)
ZF = INT_EQUAL(unique_7A500:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A500:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006289` `MOV qword ptr [RSP + 0x20],R12`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(R12)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000628E` `MOV EAX,R10D`

```text
EAX = COPY(R10D)
RAX = INT_ZEXT(EAX)
```

### `0x140006291` `MOV qword ptr [RSP + 0x30],R12`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D500:8 = COPY(R12)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140006296` `CMOVNZ EAX,R9D`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
unique_77000:4 = COPY(R9D)
RAX = INT_ZEXT(EAX)
unique_77100:1 = BOOL_NEGATE(unique_24F00:1)
CBRANCH(ram[0x14000629A]:8, unique_77100:1)
EAX = COPY(unique_77000:4)
```

### `0x14000629A` `LEA R11,[RSP + 0x40]`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
R11 = COPY(unique_9D00:8)
```

### `0x14000629F` `MOV RBX,qword ptr [R11 + 0x30]`

```text
unique_8F00:8 = INT_ADD(R11, 0x30:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RBX = COPY(unique_23E00:8)
```

### `0x1400062A3` `MOV RSI,qword ptr [R11 + 0x40]`

```text
unique_8F00:8 = INT_ADD(R11, 0x40:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RSI = COPY(unique_23E00:8)
```

### `0x1400062A7` `MOV dword ptr [RSP + 0x28],EAX`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x1400062AB` `LEA EAX,[R13 + 0x1]`

```text
unique_8F00:8 = INT_ADD(R13, 0x1:8)
EAX = SUBPIECE(unique_8F00:8, 0x0:4)
RAX = INT_ZEXT(EAX)
```

### `0x1400062AF` `MOVUPS XMM0, xmmword ptr [RSP + 0x20]`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D700:16 = LOAD(ram, unique_9D00:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM0_Da = COPY(unique_10F400:4)
XMM0_Db = COPY(unique_10F404:4)
XMM0_Dc = COPY(unique_10F408:4)
XMM0_Dd = COPY(unique_10F40C:4)
```

### `0x1400062B4` `CMOVNZ R10D,EAX`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
unique_77000:4 = COPY(EAX)
R10 = INT_ZEXT(R10D)
unique_77100:1 = BOOL_NEGATE(unique_24F00:1)
CBRANCH(ram[0x1400062B8]:8, unique_77100:1)
R10D = COPY(unique_77000:4)
```

### `0x1400062B8` `MOV RAX,RBP`

```text
RAX = COPY(RBP)
```

### `0x1400062BB` `MOV dword ptr [RSP + 0x38],R10D`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_D400:4 = COPY(R10D)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x1400062C0` `MOVUPS XMM1, xmmword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D700:16 = LOAD(ram, unique_9D00:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM1_Da = COPY(unique_10F400:4)
XMM1_Db = COPY(unique_10F404:4)
XMM1_Dc = COPY(unique_10F408:4)
XMM1_Dd = COPY(unique_10F40C:4)
```

### `0x1400062C5` `MOVDQU xmmword ptr [RBP], XMM0`

```text
unique_D700:16 = COPY(XMM0)
STORE(ram, RBP, unique_D700:16)
```

### `0x1400062CA` `MOVDQU xmmword ptr [RBP + 0x10], XMM1`

```text
unique_8F00:8 = INT_ADD(RBP, 0x10:8)
unique_D700:16 = COPY(XMM1)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x1400062CF` `MOV RBP,qword ptr [R11 + 0x38]`

```text
unique_8F00:8 = INT_ADD(R11, 0x38:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RBP = COPY(unique_23E00:8)
```

### `0x1400062D3` `MOV RSP,R11`

```text
RSP = COPY(R11)
```

### `0x1400062D6` `POP R15`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R15 = COPY(unique_A7200:8)
```

### `0x1400062D8` `POP R14`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R14 = COPY(unique_A7200:8)
```

### `0x1400062DA` `POP R13`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R13 = COPY(unique_A7200:8)
```

### `0x1400062DC` `POP R12`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R12 = COPY(unique_A7200:8)
```

### `0x1400062DE` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x1400062DF` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x1400062E0` `CALL 0x140002c58`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400062E5:8)
CALL(ram[0x140002C58]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_2`<br>Parameter `param_5` | [`int4`](types/int4.md) |
| Return type | [`std::pair___FrameHandler3_TryBlockMap_iterator___FrameHandler3_TryBlockMap_iterator`](types/pair___framehandler3_tryblockmap_iterator___framehandler3_tryblockmap_iterator.md) |
| Parameter `param_4` | `PdbFunctionType_8486` |
| Parameter `param_3` | `PdbFunctionType_8495` |
| Parameter `param_1` | `PdbFunctionType_8561` |

## Decompiled C

```c
#include "functions/FUN_1400061A8/FUN_1400061A8.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"
#include "functions/FUN_140002C58/FUN_140002C58.h"
#include "functions/FUN_140007AB0/FUN_140007AB0.h"

namespace __FrameHandler3 {

::std_::pair___FrameHandler3_TryBlockMap_iterator___FrameHandler3_TryBlockMap_iterator* __cdecl GetRangeOfTrysToCheck(::std_::pair___FrameHandler3_TryBlockMap_iterator___FrameHandler3_TryBlockMap_iterator* __return_storage_ptr__, ::__FrameHandler3::TryBlockMap_* param_1, int4 param_2, ::_xDISPATCHER_CONTEXT* param_3, ::_s_FuncInfo* param_4, int4 param_5)

{
  int4 iVar1;
  uint4 uVar2;
  int4 *piVar3;
  uint4 uVar4;
  int8 iVar5;
  int8 iVar6;
  uint4 uVar7;
  uint4 uVar8;
  uint4 uVar9;
  int8 iVar10;
  undefined4 xStack_3c;
  undefined4 xStack_2c;

  uVar2 = param_4->nTryBlocks;
  iVar1 = __FrameHandler3::StateFromControlPc(param_4,param_3);
  if (uVar2 == 0) {
                    /* WARNING: Subroutine does not return */
    abort();
  }
  iVar10 = param_3->ImageBase;
  iVar6 = (int8)param_4->dispTryBlockMap;
  uVar8 = 0xffffffff;
  uVar9 = 0xffffffff;
  uVar4 = uVar2;
  do {
    uVar7 = uVar4 - 1;
    iVar5 = iVar10 + (uint8)uVar7 * 0x14;
    if ((*(int4 *)(iVar5 + 4 + iVar6) < iVar1) && (iVar1 <= *(int4 *)(iVar5 + 8 + iVar6))) break;
    uVar4 = uVar7;
  } while (uVar7 != 0);
  uVar7 = 0;
  if (uVar4 == 0) {
    iVar5 = 0;
  }
  else {
    iVar5 = iVar6 + (uint8)(uVar4 - 1) * 0x14 + iVar10;
  }
  piVar3 = (int4 *)(iVar10 + iVar6);
  do {
    if ((((iVar5 == 0) || ((*(int4 *)(iVar5 + 4) < *piVar3 && (piVar3[1] <= *(int4 *)(iVar5 + 8)))))
        && (*piVar3 <= param_2)) && (param_2 <= piVar3[1])) {
      uVar4 = uVar7;
      if (uVar8 != 0xffffffff) {
        uVar4 = uVar8;
      }
      uVar8 = uVar4;
      uVar9 = uVar7;
    }
    uVar7 = uVar7 + 1;
    piVar3 = piVar3 + 5;
  } while (uVar7 < uVar2);
  uVar2 = 0;
  if (uVar8 != 0xffffffff) {
    uVar2 = uVar8;
  }
  iVar1 = 0;
  if (uVar8 != 0xffffffff) {
    iVar1 = uVar9 + 1;
  }
  (__return_storage_ptr__->first)._tryBlockMap = param_1;
  *(uint8 *)&(__return_storage_ptr__->first)._index = CONCAT44(xStack_3c,uVar2);
  (__return_storage_ptr__->second)._tryBlockMap = param_1;
  *(uint8 *)&(__return_storage_ptr__->second)._index = CONCAT44(xStack_2c,iVar1);
  return __return_storage_ptr__;
}
} // namespace __FrameHandler3
```
