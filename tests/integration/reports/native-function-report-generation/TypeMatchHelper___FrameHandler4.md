# Function `TypeMatchHelper___FrameHandler4` at `0x140009368`

## Function information

- **Entry address:** `0x140009368`
- **Name:** `TypeMatchHelper___FrameHandler4`
- **Namespace:** `Global`
- **Signature:** `int4 __cdecl TypeMatchHelper___FrameHandler4(::FH4::HandlerType4* param_1, ::_s_CatchableType* param_2, ::_s_ThrowInfo* param_3)`
- **Body ranges:** `0x140009368-0x1400094A9`
- **Body address count:** `322`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `2`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [_GetImageBase.md](_GetImageBase.md) — `_GetImageBase` at `0x1400068CC`
- [_GetThrowImageBase.md](_GetThrowImageBase.md) — `_GetThrowImageBase` at `0x1400068E0`

### Calling functions

- [FindHandler___FrameHandler4.md](FindHandler___FrameHandler4.md) — `FindHandler___FrameHandler4` at `0x140008820`

</details>

## Low p-code

- **Original instructions:** `99`
- **P-code instructions (operations):** `435`

<details>
<summary>Expand low p-code</summary>

### `0x140009368` `MOV RAX,RSP`

```text
RAX = COPY(RSP)
```

### `0x14000936B` `MOV qword ptr [RAX + 0x8],RBX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x8:8)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000936F` `MOV qword ptr [RAX + 0x10],RBP`

```text
unique_8F00:8 = INT_ADD(RAX, 0x10:8)
unique_D500:8 = COPY(RBP)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140009373` `MOV qword ptr [RAX + 0x18],RSI`

```text
unique_8F00:8 = INT_ADD(RAX, 0x18:8)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140009377` `MOV qword ptr [RAX + 0x20],RDI`

```text
unique_8F00:8 = INT_ADD(RAX, 0x20:8)
unique_D500:8 = COPY(RDI)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000937B` `PUSH R14`

```text
unique_4F900:8 = COPY(R14)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000937D` `SUB RSP,0x20`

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

### `0x140009381` `XOR EBX,EBX`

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

### `0x140009383` `MOV R14,R8`

```text
R14 = COPY(R8)
```

### `0x140009386` `MOV RBP,RDX`

```text
RBP = COPY(RDX)
```

### `0x140009389` `MOV RDI,RCX`

```text
RDI = COPY(RCX)
```

### `0x14000938C` `CMP dword ptr [RCX + 0x8],EBX`

```text
unique_8F00:8 = INT_ADD(RCX, 0x8:8)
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

### `0x14000938F` `JZ 0x14000948a`

```text
CBRANCH(ram[0x14000948A]:8, ZF)
```

### `0x140009395` `MOVSXD RSI,dword ptr [RCX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RCX, 0x8:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RSI = INT_SEXT(unique_23D00:4)
```

### `0x140009399` `CALL 0x1400068cc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000939E:8)
CALL(ram[0x1400068CC]:8)
```

### `0x14000939E` `MOV R9,RAX`

```text
R9 = COPY(RAX)
```

### `0x1400093A1` `ADD R9,RSI`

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

### `0x1400093A4` `JZ 0x14000948a`

```text
CBRANCH(ram[0x14000948A]:8, ZF)
```

### `0x1400093AA` `TEST ESI,ESI`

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

### `0x1400093AC` `JZ 0x1400093bd`

```text
CBRANCH(ram[0x1400093BD]:8, ZF)
```

### `0x1400093AE` `MOVSXD RSI,dword ptr [RDI + 0x8]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x8:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RSI = INT_SEXT(unique_23D00:4)
```

### `0x1400093B2` `CALL 0x1400068cc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400093B7:8)
CALL(ram[0x1400068CC]:8)
```

### `0x1400093B7` `LEA RCX,[RSI + RAX*0x1]`

```text
unique_9300:8 = INT_MULT(RAX, 0x1:8)
unique_9500:8 = INT_ADD(RSI, unique_9300:8)
RCX = COPY(unique_9500:8)
```

### `0x1400093BB` `JMP 0x1400093c2`

```text
BRANCH(ram[0x1400093C2]:8)
```

### `0x1400093BD` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x1400093C0` `MOV ESI,EBX`

```text
ESI = COPY(EBX)
RSI = INT_ZEXT(ESI)
```

### `0x1400093C2` `CMP byte ptr [RCX + 0x10],BL`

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

### `0x1400093C5` `JZ 0x14000948a`

```text
CBRANCH(ram[0x14000948A]:8, ZF)
```

### `0x1400093CB` `TEST byte ptr [RDI + 0x4],0x80`

```text
unique_8F00:8 = INT_ADD(RDI, 0x4:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
unique_D2700:1 = INT_AND(unique_23B00:1, 0x80:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400093CF` `JZ 0x1400093db`

```text
CBRANCH(ram[0x1400093DB]:8, ZF)
```

### `0x1400093D1` `TEST byte ptr [RBP],0x10`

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

### `0x1400093D5` `JNZ 0x14000948a`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000948A]:8, unique_24F00:1)
```

### `0x1400093DB` `TEST ESI,ESI`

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

### `0x1400093DD` `JZ 0x1400093f0`

```text
CBRANCH(ram[0x1400093F0]:8, ZF)
```

### `0x1400093DF` `CALL 0x1400068cc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400093E4:8)
CALL(ram[0x1400068CC]:8)
```

### `0x1400093E4` `MOV RSI,RAX`

```text
RSI = COPY(RAX)
```

### `0x1400093E7` `MOVSXD RAX,dword ptr [RDI + 0x8]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x8:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RAX = INT_SEXT(unique_23D00:4)
```

### `0x1400093EB` `ADD RSI,RAX`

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

### `0x1400093EE` `JMP 0x1400093f3`

```text
BRANCH(ram[0x1400093F3]:8)
```

### `0x1400093F0` `MOV RSI,RBX`

```text
RSI = COPY(RBX)
```

### `0x1400093F3` `CALL 0x1400068e0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400093F8:8)
CALL(ram[0x1400068E0]:8)
```

### `0x1400093F8` `MOV RCX,RAX`

```text
RCX = COPY(RAX)
```

### `0x1400093FB` `MOVSXD RAX,dword ptr [RBP + 0x4]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x4:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RAX = INT_SEXT(unique_23D00:4)
```

### `0x1400093FF` `ADD RCX,RAX`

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

### `0x140009402` `CMP RSI,RCX`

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

### `0x140009405` `JZ 0x140009452`

```text
CBRANCH(ram[0x140009452]:8, ZF)
```

### `0x140009407` `CMP dword ptr [RDI + 0x8],EBX`

```text
unique_8F00:8 = INT_ADD(RDI, 0x8:8)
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

### `0x14000940A` `JZ 0x14000941d`

```text
CBRANCH(ram[0x14000941D]:8, ZF)
```

### `0x14000940C` `CALL 0x1400068cc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140009411:8)
CALL(ram[0x1400068CC]:8)
```

### `0x140009411` `MOV RSI,RAX`

```text
RSI = COPY(RAX)
```

### `0x140009414` `MOVSXD RAX,dword ptr [RDI + 0x8]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x8:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RAX = INT_SEXT(unique_23D00:4)
```

### `0x140009418` `ADD RSI,RAX`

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

### `0x14000941B` `JMP 0x140009420`

```text
BRANCH(ram[0x140009420]:8)
```

### `0x14000941D` `MOV RSI,RBX`

```text
RSI = COPY(RBX)
```

### `0x140009420` `CALL 0x1400068e0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140009425:8)
CALL(ram[0x1400068E0]:8)
```

### `0x140009425` `MOVSXD R8,dword ptr [RBP + 0x4]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x4:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
R8 = INT_SEXT(unique_23D00:4)
```

### `0x140009429` `ADD R8,0x10`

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

### `0x14000942D` `ADD R8,RAX`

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

### `0x140009430` `LEA RAX,[RSI + 0x10]`

```text
unique_8F00:8 = INT_ADD(RSI, 0x10:8)
RAX = COPY(unique_8F00:8)
```

### `0x140009434` `SUB R8,RAX`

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

### `0x140009437` `MOVZX ECX,byte ptr [RAX]`

```text
unique_23B00:1 = LOAD(ram, RAX)
ECX = INT_ZEXT(unique_23B00:1)
RCX = INT_ZEXT(ECX)
```

### `0x14000943A` `MOVZX EDX,byte ptr [RAX + R8*0x1]`

```text
unique_9300:8 = INT_MULT(R8, 0x1:8)
unique_9500:8 = INT_ADD(RAX, unique_9300:8)
unique_23B00:1 = LOAD(ram, unique_9500:8)
EDX = INT_ZEXT(unique_23B00:1)
RDX = INT_ZEXT(EDX)
```

### `0x14000943F` `SUB ECX,EDX`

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

### `0x140009441` `JNZ 0x14000944a`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000944A]:8, unique_24F00:1)
```

### `0x140009443` `INC RAX`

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

### `0x140009446` `TEST EDX,EDX`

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

### `0x140009448` `JNZ 0x140009437`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140009437]:8, unique_24F00:1)
```

### `0x14000944A` `TEST ECX,ECX`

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

### `0x14000944C` `JZ 0x140009452`

```text
CBRANCH(ram[0x140009452]:8, ZF)
```

### `0x14000944E` `XOR EAX,EAX`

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

### `0x140009450` `JMP 0x14000948f`

```text
BRANCH(ram[0x14000948F]:8)
```

### `0x140009452` `MOV AL,0x2`

```text
AL = COPY(0x2:1)
```

### `0x140009454` `TEST byte ptr [RBP],AL`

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

### `0x140009457` `JZ 0x14000945f`

```text
CBRANCH(ram[0x14000945F]:8, ZF)
```

### `0x140009459` `TEST byte ptr [RDI + 0x4],0x8`

```text
unique_8F00:8 = INT_ADD(RDI, 0x4:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
unique_D2700:1 = INT_AND(unique_23B00:1, 0x8:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000945D` `JZ 0x140009486`

```text
CBRANCH(ram[0x140009486]:8, ZF)
```

### `0x14000945F` `TEST byte ptr [R14],0x1`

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

### `0x140009463` `JZ 0x14000946b`

```text
CBRANCH(ram[0x14000946B]:8, ZF)
```

### `0x140009465` `TEST byte ptr [RDI + 0x4],0x1`

```text
unique_8F00:8 = INT_ADD(RDI, 0x4:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
unique_D2700:1 = INT_AND(unique_23B00:1, 0x1:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140009469` `JZ 0x140009486`

```text
CBRANCH(ram[0x140009486]:8, ZF)
```

### `0x14000946B` `TEST byte ptr [R14],0x4`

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

### `0x14000946F` `JZ 0x140009477`

```text
CBRANCH(ram[0x140009477]:8, ZF)
```

### `0x140009471` `TEST byte ptr [RDI + 0x4],0x4`

```text
unique_8F00:8 = INT_ADD(RDI, 0x4:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
unique_D2700:1 = INT_AND(unique_23B00:1, 0x4:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140009475` `JZ 0x140009486`

```text
CBRANCH(ram[0x140009486]:8, ZF)
```

### `0x140009477` `TEST byte ptr [R14],AL`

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

### `0x14000947A` `JZ 0x140009481`

```text
CBRANCH(ram[0x140009481]:8, ZF)
```

### `0x14000947C` `TEST byte ptr [RDI + 0x4],AL`

```text
unique_8F00:8 = INT_ADD(RDI, 0x4:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
unique_D2F00:1 = INT_AND(unique_23B00:1, AL)
SF = INT_SLESS(unique_D2F00:1, 0x0:1)
ZF = INT_EQUAL(unique_D2F00:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2F00:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000947F` `JZ 0x140009486`

```text
CBRANCH(ram[0x140009486]:8, ZF)
```

### `0x140009481` `MOV EBX,0x1`

```text
RBX = COPY(0x1:8)
```

### `0x140009486` `MOV EAX,EBX`

```text
EAX = COPY(EBX)
RAX = INT_ZEXT(EAX)
```

### `0x140009488` `JMP 0x14000948f`

```text
BRANCH(ram[0x14000948F]:8)
```

### `0x14000948A` `MOV EAX,0x1`

```text
RAX = COPY(0x1:8)
```

### `0x14000948F` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x140009494` `MOV RBP,qword ptr [RSP + 0x38]`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBP = COPY(unique_23E00:8)
```

### `0x140009499` `MOV RSI,qword ptr [RSP + 0x40]`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RSI = COPY(unique_23E00:8)
```

### `0x14000949E` `MOV RDI,qword ptr [RSP + 0x48]`

```text
unique_9D00:8 = INT_ADD(0x48:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RDI = COPY(unique_23E00:8)
```

### `0x1400094A3` `ADD RSP,0x20`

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

### `0x1400094A7` `POP R14`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R14 = COPY(unique_A7200:8)
```

### `0x1400094A9` `RET`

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
| Parameter `param_1` | `PdbFunctionType_8037` |
| Parameter `param_2` | `PdbFunctionType_8523` |
| Parameter `param_3` | `PdbFunctionType_8529` |

## Decompiled C

```c
#include "functions/FUN_140009368/FUN_140009368.h"
#include "types/builtins.h"
#include "types/pdb/FH4/FH4.h"
#include "types/pdb/_global/_global.h"
#include "functions/FUN_1400068CC/FUN_1400068CC.h"
#include "functions/FUN_1400068E0/FUN_1400068E0.h"


int4 __cdecl TypeMatchHelper___FrameHandler4(::FH4::HandlerType4* param_1, ::_s_CatchableType* param_2, ::_s_ThrowInfo* param_3)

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
