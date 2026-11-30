# Function `TypeMatchHelper___FrameHandler3` at `0x140009228`

## Function information

- **Entry address:** `0x140009228`
- **Name:** `TypeMatchHelper___FrameHandler3`
- **Namespace:** `Global`
- **Signature:** `int4 __cdecl TypeMatchHelper___FrameHandler3(::_s_HandlerType* param_1, ::_s_CatchableType* param_2, ::_s_ThrowInfo* param_3)`
- **Body ranges:** `0x140009228-0x140009364`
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

- [_GetImageBase.md](_GetImageBase.md) — `_GetImageBase` at `0x1400068CC`
- [_GetThrowImageBase.md](_GetThrowImageBase.md) — `_GetThrowImageBase` at `0x1400068E0`

### Calling functions

- [FindHandler___FrameHandler3.md](FindHandler___FrameHandler3.md) — `FindHandler___FrameHandler3` at `0x140008348`
- [IsInExceptionSpec.md](IsInExceptionSpec.md) — `IsInExceptionSpec` at `0x14000A804`

</details>

## Low p-code

- **Original instructions:** `99`
- **P-code instructions (operations):** `430`

<details>
<summary>Expand low p-code</summary>

### `0x140009228` `MOV RAX,RSP`

```text
RAX = COPY(RSP)
```

### `0x14000922B` `MOV qword ptr [RAX + 0x8],RBX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x8:8)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000922F` `MOV qword ptr [RAX + 0x10],RBP`

```text
unique_8F00:8 = INT_ADD(RAX, 0x10:8)
unique_D500:8 = COPY(RBP)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140009233` `MOV qword ptr [RAX + 0x18],RSI`

```text
unique_8F00:8 = INT_ADD(RAX, 0x18:8)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140009237` `MOV qword ptr [RAX + 0x20],RDI`

```text
unique_8F00:8 = INT_ADD(RAX, 0x20:8)
unique_D500:8 = COPY(RDI)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000923B` `PUSH R14`

```text
unique_4F900:8 = COPY(R14)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000923D` `SUB RSP,0x20`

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

### `0x140009241` `XOR EBX,EBX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EBX = INT_XOR(EBX, EBX)
RBX = INT_ZEXT(EBX)
SF = INT_SLESS(EBX, 0x0:4)
ZF = INT_EQUAL(EBX, 0x0:4)
unique_58300:4 = INT_AND(EBX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140009243` `MOV R14,R8`

```text
R14 = COPY(R8)
```

### `0x140009246` `MOV RBP,RDX`

```text
RBP = COPY(RDX)
```

### `0x140009249` `MOV RDI,RCX`

```text
RDI = COPY(RCX)
```

### `0x14000924C` `CMP dword ptr [RCX + 0x4],EBX`

```text
unique_8F00:8 = INT_ADD(RCX, 0x4:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
unique_79700:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_79700:4, EBX)
OF = INT_SBORROW(unique_79700:4, EBX)
unique_79900:4 = INT_SUB(unique_79700:4, EBX)
SF = INT_SLESS(unique_79900:4, 0x0:4)
ZF = INT_EQUAL(unique_79900:4, 0x0:4)
unique_58300:4 = INT_AND(unique_79900:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000924F` `JZ 0x140009345`

```text
CBRANCH(ram[0x140009345]:8, ZF)
```

### `0x140009255` `MOVSXD RSI,dword ptr [RCX + 0x4]`

```text
unique_8F00:8 = INT_ADD(RCX, 0x4:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RSI = INT_SEXT(unique_23D00:4)
```

### `0x140009259` `CALL 0x1400068cc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000925E:8)
CALL(ram[0x1400068CC]:8)
```

### `0x14000925E` `MOV R9,RAX`

```text
R9 = COPY(RAX)
```

### `0x140009261` `ADD R9,RSI`

```text
CF = INT_CARRY(R9, RSI)
OF = INT_SCARRY(R9, RSI)
R9 = INT_ADD(R9, RSI)
SF = INT_SLESS(R9, 0x0:8)
ZF = INT_EQUAL(R9, 0x0:8)
unique_58300:8 = INT_AND(R9, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140009264` `JZ 0x140009345`

```text
CBRANCH(ram[0x140009345]:8, ZF)
```

### `0x14000926A` `TEST ESI,ESI`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3300:4 = INT_AND(ESI, ESI)
SF = INT_SLESS(unique_D3300:4, 0x0:4)
ZF = INT_EQUAL(unique_D3300:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D3300:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000926C` `JZ 0x14000927d`

```text
CBRANCH(ram[0x14000927D]:8, ZF)
```

### `0x14000926E` `MOVSXD RSI,dword ptr [RDI + 0x4]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x4:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RSI = INT_SEXT(unique_23D00:4)
```

### `0x140009272` `CALL 0x1400068cc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140009277:8)
CALL(ram[0x1400068CC]:8)
```

### `0x140009277` `LEA RCX,[RSI + RAX*0x1]`

```text
unique_9300:8 = INT_MULT(RAX, 0x1:8)
unique_9500:8 = INT_ADD(RSI, unique_9300:8)
RCX = COPY(unique_9500:8)
```

### `0x14000927B` `JMP 0x140009282`

```text
BRANCH(ram[0x140009282]:8)
```

### `0x14000927D` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x140009280` `MOV ESI,EBX`

```text
ESI = COPY(EBX)
RSI = INT_ZEXT(ESI)
```

### `0x140009282` `CMP byte ptr [RCX + 0x10],BL`

```text
unique_8F00:8 = INT_ADD(RCX, 0x10:8)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
unique_79100:1 = COPY(unique_23B00:1)
CF = INT_LESS(unique_79100:1, BL)
OF = INT_SBORROW(unique_79100:1, BL)
unique_79300:1 = INT_SUB(unique_79100:1, BL)
SF = INT_SLESS(unique_79300:1, 0x0:1)
ZF = INT_EQUAL(unique_79300:1, 0x0:1)
unique_58300:1 = INT_AND(unique_79300:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140009285` `JZ 0x140009345`

```text
CBRANCH(ram[0x140009345]:8, ZF)
```

### `0x14000928B` `TEST byte ptr [RDI],0x80`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_23B00:1 = LOAD(ram, RDI)
unique_D2700:1 = INT_AND(unique_23B00:1, 0x80:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000928E` `JZ 0x14000929a`

```text
CBRANCH(ram[0x14000929A]:8, ZF)
```

### `0x140009290` `TEST byte ptr [RBP],0x10`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_23B00:1 = LOAD(ram, RBP)
unique_D2700:1 = INT_AND(unique_23B00:1, 0x10:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140009294` `JNZ 0x140009345`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140009345]:8, unique_24F00:1)
```

### `0x14000929A` `TEST ESI,ESI`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3300:4 = INT_AND(ESI, ESI)
SF = INT_SLESS(unique_D3300:4, 0x0:4)
ZF = INT_EQUAL(unique_D3300:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D3300:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000929C` `JZ 0x1400092af`

```text
CBRANCH(ram[0x1400092AF]:8, ZF)
```

### `0x14000929E` `CALL 0x1400068cc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400092A3:8)
CALL(ram[0x1400068CC]:8)
```

### `0x1400092A3` `MOV RSI,RAX`

```text
RSI = COPY(RAX)
```

### `0x1400092A6` `MOVSXD RAX,dword ptr [RDI + 0x4]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x4:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RAX = INT_SEXT(unique_23D00:4)
```

### `0x1400092AA` `ADD RSI,RAX`

```text
CF = INT_CARRY(RSI, RAX)
OF = INT_SCARRY(RSI, RAX)
RSI = INT_ADD(RSI, RAX)
SF = INT_SLESS(RSI, 0x0:8)
ZF = INT_EQUAL(RSI, 0x0:8)
unique_58300:8 = INT_AND(RSI, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400092AD` `JMP 0x1400092b2`

```text
BRANCH(ram[0x1400092B2]:8)
```

### `0x1400092AF` `MOV RSI,RBX`

```text
RSI = COPY(RBX)
```

### `0x1400092B2` `CALL 0x1400068e0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400092B7:8)
CALL(ram[0x1400068E0]:8)
```

### `0x1400092B7` `MOV RCX,RAX`

```text
RCX = COPY(RAX)
```

### `0x1400092BA` `MOVSXD RAX,dword ptr [RBP + 0x4]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x4:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RAX = INT_SEXT(unique_23D00:4)
```

### `0x1400092BE` `ADD RCX,RAX`

```text
CF = INT_CARRY(RCX, RAX)
OF = INT_SCARRY(RCX, RAX)
RCX = INT_ADD(RCX, RAX)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400092C1` `CMP RSI,RCX`

```text
unique_7A900:8 = COPY(RCX)
CF = INT_LESS(RSI, unique_7A900:8)
OF = INT_SBORROW(RSI, unique_7A900:8)
unique_7AB00:8 = INT_SUB(RSI, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400092C4` `JZ 0x140009311`

```text
CBRANCH(ram[0x140009311]:8, ZF)
```

### `0x1400092C6` `CMP dword ptr [RDI + 0x4],EBX`

```text
unique_8F00:8 = INT_ADD(RDI, 0x4:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
unique_79700:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_79700:4, EBX)
OF = INT_SBORROW(unique_79700:4, EBX)
unique_79900:4 = INT_SUB(unique_79700:4, EBX)
SF = INT_SLESS(unique_79900:4, 0x0:4)
ZF = INT_EQUAL(unique_79900:4, 0x0:4)
unique_58300:4 = INT_AND(unique_79900:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400092C9` `JZ 0x1400092dc`

```text
CBRANCH(ram[0x1400092DC]:8, ZF)
```

### `0x1400092CB` `CALL 0x1400068cc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400092D0:8)
CALL(ram[0x1400068CC]:8)
```

### `0x1400092D0` `MOV RSI,RAX`

```text
RSI = COPY(RAX)
```

### `0x1400092D3` `MOVSXD RAX,dword ptr [RDI + 0x4]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x4:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RAX = INT_SEXT(unique_23D00:4)
```

### `0x1400092D7` `ADD RSI,RAX`

```text
CF = INT_CARRY(RSI, RAX)
OF = INT_SCARRY(RSI, RAX)
RSI = INT_ADD(RSI, RAX)
SF = INT_SLESS(RSI, 0x0:8)
ZF = INT_EQUAL(RSI, 0x0:8)
unique_58300:8 = INT_AND(RSI, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400092DA` `JMP 0x1400092df`

```text
BRANCH(ram[0x1400092DF]:8)
```

### `0x1400092DC` `MOV RSI,RBX`

```text
RSI = COPY(RBX)
```

### `0x1400092DF` `CALL 0x1400068e0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400092E4:8)
CALL(ram[0x1400068E0]:8)
```

### `0x1400092E4` `MOVSXD R8,dword ptr [RBP + 0x4]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x4:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
R8 = INT_SEXT(unique_23D00:4)
```

### `0x1400092E8` `ADD R8,0x10`

```text
CF = INT_CARRY(R8, 0x10:8)
OF = INT_SCARRY(R8, 0x10:8)
R8 = INT_ADD(R8, 0x10:8)
SF = INT_SLESS(R8, 0x0:8)
ZF = INT_EQUAL(R8, 0x0:8)
unique_58300:8 = INT_AND(R8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400092EC` `ADD R8,RAX`

```text
CF = INT_CARRY(R8, RAX)
OF = INT_SCARRY(R8, RAX)
R8 = INT_ADD(R8, RAX)
SF = INT_SLESS(R8, 0x0:8)
ZF = INT_EQUAL(R8, 0x0:8)
unique_58300:8 = INT_AND(R8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400092EF` `LEA RAX,[RSI + 0x10]`

```text
unique_8F00:8 = INT_ADD(RSI, 0x10:8)
RAX = COPY(unique_8F00:8)
```

### `0x1400092F3` `SUB R8,RAX`

```text
CF = INT_LESS(R8, RAX)
OF = INT_SBORROW(R8, RAX)
R8 = INT_SUB(R8, RAX)
SF = INT_SLESS(R8, 0x0:8)
ZF = INT_EQUAL(R8, 0x0:8)
unique_58300:8 = INT_AND(R8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400092F6` `MOVZX ECX,byte ptr [RAX]`

```text
unique_23B00:1 = LOAD(ram, RAX)
ECX = INT_ZEXT(unique_23B00:1)
RCX = INT_ZEXT(ECX)
```

### `0x1400092F9` `MOVZX EDX,byte ptr [RAX + R8*0x1]`

```text
unique_9300:8 = INT_MULT(R8, 0x1:8)
unique_9500:8 = INT_ADD(RAX, unique_9300:8)
unique_23B00:1 = LOAD(ram, unique_9500:8)
EDX = INT_ZEXT(unique_23B00:1)
RDX = INT_ZEXT(EDX)
```

### `0x1400092FE` `SUB ECX,EDX`

```text
CF = INT_LESS(ECX, EDX)
OF = INT_SBORROW(ECX, EDX)
ECX = INT_SUB(ECX, EDX)
RCX = INT_ZEXT(ECX)
SF = INT_SLESS(ECX, 0x0:4)
ZF = INT_EQUAL(ECX, 0x0:4)
unique_58300:4 = INT_AND(ECX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140009300` `JNZ 0x140009309`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140009309]:8, unique_24F00:1)
```

### `0x140009302` `INC RAX`

```text
OF = INT_SCARRY(RAX, 0x1:8)
RAX = INT_ADD(RAX, 0x1:8)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140009305` `TEST EDX,EDX`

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

### `0x140009307` `JNZ 0x1400092f6`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x1400092F6]:8, unique_24F00:1)
```

### `0x140009309` `TEST ECX,ECX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3300:4 = INT_AND(ECX, ECX)
SF = INT_SLESS(unique_D3300:4, 0x0:4)
ZF = INT_EQUAL(unique_D3300:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D3300:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000930B` `JZ 0x140009311`

```text
CBRANCH(ram[0x140009311]:8, ZF)
```

### `0x14000930D` `XOR EAX,EAX`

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

### `0x14000930F` `JMP 0x14000934a`

```text
BRANCH(ram[0x14000934A]:8)
```

### `0x140009311` `MOV AL,0x2`

```text
AL = COPY(0x2:1)
```

### `0x140009313` `TEST byte ptr [RBP],AL`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_23B00:1 = LOAD(ram, RBP)
unique_D2F00:1 = INT_AND(unique_23B00:1, AL)
SF = INT_SLESS(unique_D2F00:1, 0x0:1)
ZF = INT_EQUAL(unique_D2F00:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2F00:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140009316` `JZ 0x14000931d`

```text
CBRANCH(ram[0x14000931D]:8, ZF)
```

### `0x140009318` `TEST byte ptr [RDI],0x8`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_23B00:1 = LOAD(ram, RDI)
unique_D2700:1 = INT_AND(unique_23B00:1, 0x8:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000931B` `JZ 0x140009341`

```text
CBRANCH(ram[0x140009341]:8, ZF)
```

### `0x14000931D` `TEST byte ptr [R14],0x1`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_23B00:1 = LOAD(ram, R14)
unique_D2700:1 = INT_AND(unique_23B00:1, 0x1:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140009321` `JZ 0x140009328`

```text
CBRANCH(ram[0x140009328]:8, ZF)
```

### `0x140009323` `TEST byte ptr [RDI],0x1`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_23B00:1 = LOAD(ram, RDI)
unique_D2700:1 = INT_AND(unique_23B00:1, 0x1:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140009326` `JZ 0x140009341`

```text
CBRANCH(ram[0x140009341]:8, ZF)
```

### `0x140009328` `TEST byte ptr [R14],0x4`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_23B00:1 = LOAD(ram, R14)
unique_D2700:1 = INT_AND(unique_23B00:1, 0x4:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000932C` `JZ 0x140009333`

```text
CBRANCH(ram[0x140009333]:8, ZF)
```

### `0x14000932E` `TEST byte ptr [RDI],0x4`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_23B00:1 = LOAD(ram, RDI)
unique_D2700:1 = INT_AND(unique_23B00:1, 0x4:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140009331` `JZ 0x140009341`

```text
CBRANCH(ram[0x140009341]:8, ZF)
```

### `0x140009333` `TEST byte ptr [R14],AL`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_23B00:1 = LOAD(ram, R14)
unique_D2F00:1 = INT_AND(unique_23B00:1, AL)
SF = INT_SLESS(unique_D2F00:1, 0x0:1)
ZF = INT_EQUAL(unique_D2F00:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2F00:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140009336` `JZ 0x14000933c`

```text
CBRANCH(ram[0x14000933C]:8, ZF)
```

### `0x140009338` `TEST byte ptr [RDI],AL`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_23B00:1 = LOAD(ram, RDI)
unique_D2F00:1 = INT_AND(unique_23B00:1, AL)
SF = INT_SLESS(unique_D2F00:1, 0x0:1)
ZF = INT_EQUAL(unique_D2F00:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2F00:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000933A` `JZ 0x140009341`

```text
CBRANCH(ram[0x140009341]:8, ZF)
```

### `0x14000933C` `MOV EBX,0x1`

```text
RBX = COPY(0x1:8)
```

### `0x140009341` `MOV EAX,EBX`

```text
EAX = COPY(EBX)
RAX = INT_ZEXT(EAX)
```

### `0x140009343` `JMP 0x14000934a`

```text
BRANCH(ram[0x14000934A]:8)
```

### `0x140009345` `MOV EAX,0x1`

```text
RAX = COPY(0x1:8)
```

### `0x14000934A` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x14000934F` `MOV RBP,qword ptr [RSP + 0x38]`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBP = COPY(unique_23E00:8)
```

### `0x140009354` `MOV RSI,qword ptr [RSP + 0x40]`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RSI = COPY(unique_23E00:8)
```

### `0x140009359` `MOV RDI,qword ptr [RSP + 0x48]`

```text
unique_9D00:8 = INT_ADD(0x48:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RDI = COPY(unique_23E00:8)
```

### `0x14000935E` `ADD RSP,0x20`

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

### `0x140009362` `POP R14`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R14 = COPY(unique_A7200:8)
```

### `0x140009364` `RET`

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
| Parameter `param_1` | `PdbFunctionType_8519` |
| Parameter `param_2` | `PdbFunctionType_8523` |
| Parameter `param_3` | `PdbFunctionType_8529` |

## Decompiled C

```c
#include "functions/FUN_140009228/FUN_140009228.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"
#include "functions/FUN_1400068CC/FUN_1400068CC.h"
#include "functions/FUN_1400068E0/FUN_1400068E0.h"


int4 __cdecl TypeMatchHelper___FrameHandler3(::_s_HandlerType* param_1, ::_s_CatchableType* param_2, ::_s_ThrowInfo* param_3)

{
  uint8 uVar1;
  char *pcVar2;
  int4 iVar3;
  int8 iVar4;
  char cVar5;
  char cVar6;

  if (param_1->dispType != 0) {
    iVar3 = param_1->dispType;
    uVar1 = _GetImageBase();
    if (uVar1 + (int8)iVar3 != 0) {
      if (iVar3 == 0) {
        iVar4 = 0;
        iVar3 = 0;
      }
      else {
        iVar3 = param_1->dispType;
        uVar1 = _GetImageBase();
        iVar4 = (int8)iVar3 + uVar1;
      }
      if ((*(char *)(iVar4 + 0x10) != '\0') &&
         (((param_1->adjectives & 0x80) == 0 || ((param_2->properties & 0x10) == 0)))) {
        if (iVar3 == 0) {
          iVar4 = 0;
        }
        else {
          uVar1 = _GetImageBase();
          iVar4 = uVar1 + (int8)param_1->dispType;
        }
        uVar1 = _GetThrowImageBase();
        if (iVar4 != uVar1 + (int8)param_2->pType) {
          if (param_1->dispType == 0) {
            iVar4 = 0;
          }
          else {
            uVar1 = _GetImageBase();
            iVar4 = uVar1 + (int8)param_1->dispType;
          }
          uVar1 = _GetThrowImageBase();
          pcVar2 = (char *)(iVar4 + 0x10);
          iVar4 = ((int8)param_2->pType + 0x10 + uVar1) - (int8)pcVar2;
          do {
            cVar5 = *pcVar2;
            cVar6 = pcVar2[iVar4];
            if (cVar5 != cVar6) break;
            pcVar2 = pcVar2 + 1;
          } while (cVar6 != '\0');
          if (cVar5 != cVar6) {
            return 0;
          }
        }
        if (((param_2->properties & 2) != 0) && ((param_1->adjectives & 8) == 0)) {
          return 0;
        }
        if (((param_3->attributes & 1) != 0) && ((param_1->adjectives & 1) == 0)) {
          return 0;
        }
        if (((param_3->attributes & 4) != 0) && ((param_1->adjectives & 4) == 0)) {
          return 0;
        }
        if (((param_3->attributes & 2) == 0) || ((param_1->adjectives & 2) != 0)) {
          return 1;
        }
        return 0;
      }
    }
  }
  return 1;
}
```
