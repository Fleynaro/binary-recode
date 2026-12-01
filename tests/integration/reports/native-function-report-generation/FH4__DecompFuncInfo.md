# Function `FH4::DecompFuncInfo` at `0x140005EC8`

## Function information

- **Entry address:** `0x140005EC8`
- **Name:** `FH4::DecompFuncInfo`
- **Namespace:** `FH4`
- **Signature:** `int8 __cdecl DecompFuncInfo(uint1* param_1, ::FH4::FuncInfo4* param_2, uint8 param_3, int4 param_4, bool param_5)`
- **Body ranges:** `0x140005EC8-0x140005FE9`
- **Body address count:** `290`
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

- [__CxxFrameHandler4.md](__CxxFrameHandler4.md) — `__CxxFrameHandler4` at `0x1400069AC`

</details>

## Low p-code

- **Original instructions:** `82`
- **P-code instructions (operations):** `469`

<details>
<summary>Expand low p-code</summary>

### `0x140005EC8` `MOV RAX,RSP`

```text
RAX = COPY(RSP)
```

### `0x140005ECB` `MOV qword ptr [RAX + 0x8],RBX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x8:8)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140005ECF` `MOV qword ptr [RAX + 0x10],RBP`

```text
unique_8F00:8 = INT_ADD(RAX, 0x10:8)
unique_D500:8 = COPY(RBP)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140005ED3` `MOV qword ptr [RAX + 0x18],RSI`

```text
unique_8F00:8 = INT_ADD(RAX, 0x18:8)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140005ED7` `MOV qword ptr [RAX + 0x20],RDI`

```text
unique_8F00:8 = INT_ADD(RAX, 0x20:8)
unique_D500:8 = COPY(RDI)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140005EDB` `PUSH R14`

```text
unique_4F900:8 = COPY(R14)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140005EDD` `MOV BL,byte ptr [RCX]`

```text
unique_23B00:1 = LOAD(ram, RCX)
BL = COPY(unique_23B00:1)
```

### `0x140005EDF` `LEA R10,[RCX + 0x1]`

```text
unique_8F00:8 = INT_ADD(RCX, 0x1:8)
R10 = COPY(unique_8F00:8)
```

### `0x140005EE3` `MOV byte ptr [RDX],BL`

```text
unique_D200:1 = COPY(BL)
STORE(ram, RDX, unique_D200:1)
```

### `0x140005EE5` `MOV ESI,R9D`

```text
ESI = COPY(R9D)
RSI = INT_ZEXT(ESI)
```

### `0x140005EE8` `LEA R14,[0x140000000]`

```text
R14 = COPY(0x140000000:8)
```

### `0x140005EEF` `MOV RBP,R8`

```text
RBP = COPY(R8)
```

### `0x140005EF2` `MOV R11,RDX`

```text
R11 = COPY(RDX)
```

### `0x140005EF5` `MOV RDI,RCX`

```text
RDI = COPY(RCX)
```

### `0x140005EF8` `TEST BL,0x4`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D2700:1 = INT_AND(BL, 0x4:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005EFB` `JZ 0x140005f21`

```text
CBRANCH(ram[0x140005F21]:8, ZF)
```

### `0x140005EFD` `MOVZX ECX,byte ptr [R10]`

```text
unique_23B00:1 = LOAD(ram, R10)
ECX = INT_ZEXT(unique_23B00:1)
RCX = INT_ZEXT(ECX)
```

### `0x140005F01` `AND ECX,0xf`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
ECX = INT_AND(ECX, 0xF:4)
RCX = INT_ZEXT(ECX)
SF = INT_SLESS(ECX, 0x0:4)
ZF = INT_EQUAL(ECX, 0x0:4)
unique_58300:4 = INT_AND(ECX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005F04` `MOVSX RAX,byte ptr [RCX + R14*0x1 + 0x12dc8]`

```text
unique_A700:8 = INT_ADD(0x12DC8:8, RCX)
unique_A800:8 = INT_MULT(R14, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
RAX = INT_SEXT(unique_23B00:1)
```

### `0x140005F0D` `MOV CL,byte ptr [RCX + R14*0x1 + 0x12dd8]`

```text
unique_A700:8 = INT_ADD(0x12DD8:8, RCX)
unique_A800:8 = INT_MULT(R14, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
CL = COPY(unique_23B00:1)
```

### `0x140005F15` `SUB R10,RAX`

```text
CF = INT_LESS(R10, RAX)
OF = INT_SBORROW(R10, RAX)
R10 = INT_SUB(R10, RAX)
SF = INT_SLESS(R10, 0x0:8)
ZF = INT_EQUAL(R10, 0x0:8)
unique_58300:8 = INT_AND(R10, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005F18` `MOV EAX,dword ptr [R10 + -0x4]`

```text
unique_8F00:8 = INT_ADD(R10, 0xFFFFFFFFFFFFFFFC:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140005F1C` `SHR EAX,CL`

```text
unique_CE800:1 = INT_AND(CL, 0x1F:1)
unique_CE900:4 = COPY(EAX)
EAX = INT_RIGHT(EAX, unique_CE800:1)
RAX = INT_ZEXT(EAX)
unique_5BE00:1 = INT_EQUAL(unique_CE800:1, 0x0:1)
unique_5BF00:1 = INT_SUB(unique_CE800:1, 0x1:1)
unique_5C000:4 = INT_RIGHT(unique_CE900:4, unique_5BF00:1)
unique_5C100:4 = INT_AND(unique_5C000:4, 0x1:4)
unique_5C200:1 = INT_NOTEQUAL(unique_5C100:4, 0x0:4)
unique_0:1 = COPY(unique_5BE00:1)
unique_100:1 = INT_MULT(unique_0:1, CF)
unique_200:1 = BOOL_NEGATE(unique_5BE00:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5C200:1)
CF = INT_OR(unique_100:1, unique_400:1)
unique_5C300:1 = INT_EQUAL(unique_CE800:1, 0x1:1)
unique_5C400:1 = INT_SLESS(unique_CE900:4, 0x0:4)
unique_0:1 = COPY(unique_5C300:1)
unique_100:1 = INT_MULT(unique_0:1, 0x0:1)
unique_200:1 = BOOL_NEGATE(unique_5C300:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5C400:1)
OF = INT_OR(unique_100:1, unique_400:1)
unique_58800:1 = INT_NOTEQUAL(unique_CE800:1, 0x0:1)
unique_58A00:1 = INT_SLESS(EAX, 0x0:4)
unique_58B00:1 = BOOL_NEGATE(unique_58800:1)
unique_58C00:1 = INT_AND(unique_58B00:1, SF)
unique_58D00:1 = INT_AND(unique_58800:1, unique_58A00:1)
SF = INT_OR(unique_58C00:1, unique_58D00:1)
unique_59000:1 = INT_EQUAL(EAX, 0x0:4)
unique_59100:1 = BOOL_NEGATE(unique_58800:1)
unique_59200:1 = INT_AND(unique_59100:1, ZF)
unique_59300:1 = INT_AND(unique_58800:1, unique_59000:1)
ZF = INT_OR(unique_59200:1, unique_59300:1)
unique_59500:4 = INT_AND(EAX, 0xFF:4)
unique_59600:1 = POPCOUNT(unique_59500:4)
unique_59700:1 = INT_AND(unique_59600:1, 0x1:1)
unique_59900:1 = INT_EQUAL(unique_59700:1, 0x0:1)
unique_59A00:1 = BOOL_NEGATE(unique_58800:1)
unique_59B00:1 = INT_AND(unique_59A00:1, PF)
unique_59C00:1 = INT_AND(unique_58800:1, unique_59900:1)
PF = INT_OR(unique_59B00:1, unique_59C00:1)
```

### `0x140005F1E` `MOV dword ptr [RDX + 0x4],EAX`

```text
unique_8F00:8 = INT_ADD(RDX, 0x4:8)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x140005F21` `TEST BL,0x8`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D2700:1 = INT_AND(BL, 0x8:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005F24` `JZ 0x140005f30`

```text
CBRANCH(ram[0x140005F30]:8, ZF)
```

### `0x140005F26` `MOV EAX,dword ptr [R10]`

```text
unique_23D00:4 = LOAD(ram, R10)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140005F29` `ADD R10,0x4`

```text
CF = INT_CARRY(R10, 0x4:8)
OF = INT_SCARRY(R10, 0x4:8)
R10 = INT_ADD(R10, 0x4:8)
SF = INT_SLESS(R10, 0x0:8)
ZF = INT_EQUAL(R10, 0x0:8)
unique_58300:8 = INT_AND(R10, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005F2D` `MOV dword ptr [RDX + 0x8],EAX`

```text
unique_8F00:8 = INT_ADD(RDX, 0x8:8)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x140005F30` `TEST BL,0x10`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D2700:1 = INT_AND(BL, 0x10:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005F33` `JZ 0x140005f3f`

```text
CBRANCH(ram[0x140005F3F]:8, ZF)
```

### `0x140005F35` `MOV EAX,dword ptr [R10]`

```text
unique_23D00:4 = LOAD(ram, R10)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140005F38` `ADD R10,0x4`

```text
CF = INT_CARRY(R10, 0x4:8)
OF = INT_SCARRY(R10, 0x4:8)
R10 = INT_ADD(R10, 0x4:8)
SF = INT_SLESS(R10, 0x0:8)
ZF = INT_EQUAL(R10, 0x0:8)
unique_58300:8 = INT_AND(R10, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005F3C` `MOV dword ptr [RDX + 0xc],EAX`

```text
unique_8F00:8 = INT_ADD(RDX, 0xC:8)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x140005F3F` `MOVSXD RAX,dword ptr [R10]`

```text
unique_23D00:4 = LOAD(ram, R10)
RAX = INT_SEXT(unique_23D00:4)
```

### `0x140005F42` `LEA R8,[R10 + 0x4]`

```text
unique_8F00:8 = INT_ADD(R10, 0x4:8)
R8 = COPY(unique_8F00:8)
```

### `0x140005F46` `XOR R9D,R9D`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R9D = INT_XOR(R9D, R9D)
R9 = INT_ZEXT(R9D)
SF = INT_SLESS(R9D, 0x0:4)
ZF = INT_EQUAL(R9D, 0x0:4)
unique_58300:4 = INT_AND(R9D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005F49` `CMP byte ptr [RSP + 0x30],R9B`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23B00:1 = LOAD(ram, unique_9D00:8)
unique_79100:1 = COPY(unique_23B00:1)
CF = INT_LESS(unique_79100:1, R9B)
OF = INT_SBORROW(unique_79100:1, R9B)
unique_79300:1 = INT_SUB(unique_79100:1, R9B)
SF = INT_SLESS(unique_79300:1, 0x0:1)
ZF = INT_EQUAL(unique_79300:1, 0x0:1)
unique_58300:1 = INT_AND(unique_79300:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005F4E` `JNZ 0x140005fa0`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140005FA0]:8, unique_24F00:1)
```

### `0x140005F50` `TEST BL,0x2`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D2700:1 = INT_AND(BL, 0x2:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005F53` `JZ 0x140005fa0`

```text
CBRANCH(ram[0x140005FA0]:8, ZF)
```

### `0x140005F55` `LEA RDX,[RAX + RBP*0x1]`

```text
unique_9300:8 = INT_MULT(RBP, 0x1:8)
unique_9500:8 = INT_ADD(RAX, unique_9300:8)
RDX = COPY(unique_9500:8)
```

### `0x140005F59` `MOVZX ECX,byte ptr [RDX]`

```text
unique_23B00:1 = LOAD(ram, RDX)
ECX = INT_ZEXT(unique_23B00:1)
RCX = INT_ZEXT(ECX)
```

### `0x140005F5C` `AND ECX,0xf`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
ECX = INT_AND(ECX, 0xF:4)
RCX = INT_ZEXT(ECX)
SF = INT_SLESS(ECX, 0x0:4)
ZF = INT_EQUAL(ECX, 0x0:4)
unique_58300:4 = INT_AND(ECX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005F5F` `MOVSX RAX,byte ptr [RCX + R14*0x1 + 0x12dc8]`

```text
unique_A700:8 = INT_ADD(0x12DC8:8, RCX)
unique_A800:8 = INT_MULT(R14, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
RAX = INT_SEXT(unique_23B00:1)
```

### `0x140005F68` `MOV CL,byte ptr [RCX + R14*0x1 + 0x12dd8]`

```text
unique_A700:8 = INT_ADD(0x12DD8:8, RCX)
unique_A800:8 = INT_MULT(R14, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
CL = COPY(unique_23B00:1)
```

### `0x140005F70` `SUB RDX,RAX`

```text
CF = INT_LESS(RDX, RAX)
OF = INT_SBORROW(RDX, RAX)
RDX = INT_SUB(RDX, RAX)
SF = INT_SLESS(RDX, 0x0:8)
ZF = INT_EQUAL(RDX, 0x0:8)
unique_58300:8 = INT_AND(RDX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005F73` `MOV R10D,dword ptr [RDX + -0x4]`

```text
unique_8F00:8 = INT_ADD(RDX, 0xFFFFFFFFFFFFFFFC:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
R10D = COPY(unique_23D00:4)
R10 = INT_ZEXT(R10D)
```

### `0x140005F77` `SHR R10D,CL`

```text
unique_CE800:1 = INT_AND(CL, 0x1F:1)
unique_CE900:4 = COPY(R10D)
R10D = INT_RIGHT(R10D, unique_CE800:1)
R10 = INT_ZEXT(R10D)
unique_5BE00:1 = INT_EQUAL(unique_CE800:1, 0x0:1)
unique_5BF00:1 = INT_SUB(unique_CE800:1, 0x1:1)
unique_5C000:4 = INT_RIGHT(unique_CE900:4, unique_5BF00:1)
unique_5C100:4 = INT_AND(unique_5C000:4, 0x1:4)
unique_5C200:1 = INT_NOTEQUAL(unique_5C100:4, 0x0:4)
unique_0:1 = COPY(unique_5BE00:1)
unique_100:1 = INT_MULT(unique_0:1, CF)
unique_200:1 = BOOL_NEGATE(unique_5BE00:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5C200:1)
CF = INT_OR(unique_100:1, unique_400:1)
unique_5C300:1 = INT_EQUAL(unique_CE800:1, 0x1:1)
unique_5C400:1 = INT_SLESS(unique_CE900:4, 0x0:4)
unique_0:1 = COPY(unique_5C300:1)
unique_100:1 = INT_MULT(unique_0:1, 0x0:1)
unique_200:1 = BOOL_NEGATE(unique_5C300:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5C400:1)
OF = INT_OR(unique_100:1, unique_400:1)
unique_58800:1 = INT_NOTEQUAL(unique_CE800:1, 0x0:1)
unique_58A00:1 = INT_SLESS(R10D, 0x0:4)
unique_58B00:1 = BOOL_NEGATE(unique_58800:1)
unique_58C00:1 = INT_AND(unique_58B00:1, SF)
unique_58D00:1 = INT_AND(unique_58800:1, unique_58A00:1)
SF = INT_OR(unique_58C00:1, unique_58D00:1)
unique_59000:1 = INT_EQUAL(R10D, 0x0:4)
unique_59100:1 = BOOL_NEGATE(unique_58800:1)
unique_59200:1 = INT_AND(unique_59100:1, ZF)
unique_59300:1 = INT_AND(unique_58800:1, unique_59000:1)
ZF = INT_OR(unique_59200:1, unique_59300:1)
unique_59500:4 = INT_AND(R10D, 0xFF:4)
unique_59600:1 = POPCOUNT(unique_59500:4)
unique_59700:1 = INT_AND(unique_59600:1, 0x1:1)
unique_59900:1 = INT_EQUAL(unique_59700:1, 0x0:1)
unique_59A00:1 = BOOL_NEGATE(unique_58800:1)
unique_59B00:1 = INT_AND(unique_59A00:1, PF)
unique_59C00:1 = INT_AND(unique_58800:1, unique_59900:1)
PF = INT_OR(unique_59B00:1, unique_59C00:1)
```

### `0x140005F7A` `MOV dword ptr [R11 + 0x10],R9D`

```text
unique_8F00:8 = INT_ADD(R11, 0x10:8)
unique_D400:4 = COPY(R9D)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x140005F7E` `TEST R10D,R10D`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3300:4 = INT_AND(R10D, R10D)
SF = INT_SLESS(unique_D3300:4, 0x0:4)
ZF = INT_EQUAL(unique_D3300:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D3300:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005F81` `JZ 0x140005fa3`

```text
CBRANCH(ram[0x140005FA3]:8, ZF)
```

### `0x140005F83` `MOV EAX,dword ptr [RDX]`

```text
unique_23D00:4 = LOAD(ram, RDX)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140005F85` `MOV ECX,dword ptr [RDX + 0x4]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x4:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x140005F88` `LEA RDX,[RDX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x8:8)
RDX = COPY(unique_8F00:8)
```

### `0x140005F8C` `CMP EAX,ESI`

```text
unique_7A300:4 = COPY(ESI)
CF = INT_LESS(EAX, unique_7A300:4)
OF = INT_SBORROW(EAX, unique_7A300:4)
unique_7A500:4 = INT_SUB(EAX, unique_7A300:4)
SF = INT_SLESS(unique_7A500:4, 0x0:4)
ZF = INT_EQUAL(unique_7A500:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A500:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005F8E` `JZ 0x140005f9a`

```text
CBRANCH(ram[0x140005F9A]:8, ZF)
```

### `0x140005F90` `INC R9D`

```text
OF = INT_SCARRY(R9D, 0x1:4)
R9D = INT_ADD(R9D, 0x1:4)
R9 = INT_ZEXT(R9D)
SF = INT_SLESS(R9D, 0x0:4)
ZF = INT_EQUAL(R9D, 0x0:4)
unique_58300:4 = INT_AND(R9D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005F93` `CMP R9D,R10D`

```text
unique_7A300:4 = COPY(R10D)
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

### `0x140005F96` `JC 0x140005f83`

```text
CBRANCH(ram[0x140005F83]:8, CF)
```

### `0x140005F98` `JMP 0x140005fa3`

```text
BRANCH(ram[0x140005FA3]:8)
```

### `0x140005F9A` `MOV dword ptr [R11 + 0x10],ECX`

```text
unique_8F00:8 = INT_ADD(R11, 0x10:8)
unique_D400:4 = COPY(ECX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x140005F9E` `JMP 0x140005fa3`

```text
BRANCH(ram[0x140005FA3]:8)
```

### `0x140005FA0` `MOV dword ptr [RDX + 0x10],EAX`

```text
unique_8F00:8 = INT_ADD(RDX, 0x10:8)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x140005FA3` `TEST BL,0x1`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D2700:1 = INT_AND(BL, 0x1:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005FA6` `JZ 0x140005fcd`

```text
CBRANCH(ram[0x140005FCD]:8, ZF)
```

### `0x140005FA8` `MOVZX ECX,byte ptr [R8]`

```text
unique_23B00:1 = LOAD(ram, R8)
ECX = INT_ZEXT(unique_23B00:1)
RCX = INT_ZEXT(ECX)
```

### `0x140005FAC` `AND ECX,0xf`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
ECX = INT_AND(ECX, 0xF:4)
RCX = INT_ZEXT(ECX)
SF = INT_SLESS(ECX, 0x0:4)
ZF = INT_EQUAL(ECX, 0x0:4)
unique_58300:4 = INT_AND(ECX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005FAF` `MOVSX RDX,byte ptr [RCX + R14*0x1 + 0x12dc8]`

```text
unique_A700:8 = INT_ADD(0x12DC8:8, RCX)
unique_A800:8 = INT_MULT(R14, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
RDX = INT_SEXT(unique_23B00:1)
```

### `0x140005FB8` `MOV CL,byte ptr [RCX + R14*0x1 + 0x12dd8]`

```text
unique_A700:8 = INT_ADD(0x12DD8:8, RCX)
unique_A800:8 = INT_MULT(R14, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
CL = COPY(unique_23B00:1)
```

### `0x140005FC0` `SUB R8,RDX`

```text
CF = INT_LESS(R8, RDX)
OF = INT_SBORROW(R8, RDX)
R8 = INT_SUB(R8, RDX)
SF = INT_SLESS(R8, 0x0:8)
ZF = INT_EQUAL(R8, 0x0:8)
unique_58300:8 = INT_AND(R8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005FC3` `MOV EDX,dword ptr [R8 + -0x4]`

```text
unique_8F00:8 = INT_ADD(R8, 0xFFFFFFFFFFFFFFFC:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EDX = COPY(unique_23D00:4)
RDX = INT_ZEXT(EDX)
```

### `0x140005FC7` `SHR EDX,CL`

```text
unique_CE800:1 = INT_AND(CL, 0x1F:1)
unique_CE900:4 = COPY(EDX)
EDX = INT_RIGHT(EDX, unique_CE800:1)
RDX = INT_ZEXT(EDX)
unique_5BE00:1 = INT_EQUAL(unique_CE800:1, 0x0:1)
unique_5BF00:1 = INT_SUB(unique_CE800:1, 0x1:1)
unique_5C000:4 = INT_RIGHT(unique_CE900:4, unique_5BF00:1)
unique_5C100:4 = INT_AND(unique_5C000:4, 0x1:4)
unique_5C200:1 = INT_NOTEQUAL(unique_5C100:4, 0x0:4)
unique_0:1 = COPY(unique_5BE00:1)
unique_100:1 = INT_MULT(unique_0:1, CF)
unique_200:1 = BOOL_NEGATE(unique_5BE00:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5C200:1)
CF = INT_OR(unique_100:1, unique_400:1)
unique_5C300:1 = INT_EQUAL(unique_CE800:1, 0x1:1)
unique_5C400:1 = INT_SLESS(unique_CE900:4, 0x0:4)
unique_0:1 = COPY(unique_5C300:1)
unique_100:1 = INT_MULT(unique_0:1, 0x0:1)
unique_200:1 = BOOL_NEGATE(unique_5C300:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5C400:1)
OF = INT_OR(unique_100:1, unique_400:1)
unique_58800:1 = INT_NOTEQUAL(unique_CE800:1, 0x0:1)
unique_58A00:1 = INT_SLESS(EDX, 0x0:4)
unique_58B00:1 = BOOL_NEGATE(unique_58800:1)
unique_58C00:1 = INT_AND(unique_58B00:1, SF)
unique_58D00:1 = INT_AND(unique_58800:1, unique_58A00:1)
SF = INT_OR(unique_58C00:1, unique_58D00:1)
unique_59000:1 = INT_EQUAL(EDX, 0x0:4)
unique_59100:1 = BOOL_NEGATE(unique_58800:1)
unique_59200:1 = INT_AND(unique_59100:1, ZF)
unique_59300:1 = INT_AND(unique_58800:1, unique_59000:1)
ZF = INT_OR(unique_59200:1, unique_59300:1)
unique_59500:4 = INT_AND(EDX, 0xFF:4)
unique_59600:1 = POPCOUNT(unique_59500:4)
unique_59700:1 = INT_AND(unique_59600:1, 0x1:1)
unique_59900:1 = INT_EQUAL(unique_59700:1, 0x0:1)
unique_59A00:1 = BOOL_NEGATE(unique_58800:1)
unique_59B00:1 = INT_AND(unique_59A00:1, PF)
unique_59C00:1 = INT_AND(unique_58800:1, unique_59900:1)
PF = INT_OR(unique_59B00:1, unique_59C00:1)
```

### `0x140005FC9` `MOV dword ptr [R11 + 0x14],EDX`

```text
unique_8F00:8 = INT_ADD(R11, 0x14:8)
unique_D400:4 = COPY(EDX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x140005FCD` `MOV RBX,qword ptr [RSP + 0x10]`

```text
unique_9D00:8 = INT_ADD(0x10:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x140005FD2` `SUB R8,RDI`

```text
CF = INT_LESS(R8, RDI)
OF = INT_SBORROW(R8, RDI)
R8 = INT_SUB(R8, RDI)
SF = INT_SLESS(R8, 0x0:8)
ZF = INT_EQUAL(R8, 0x0:8)
unique_58300:8 = INT_AND(R8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005FD5` `MOV RBP,qword ptr [RSP + 0x18]`

```text
unique_9D00:8 = INT_ADD(0x18:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBP = COPY(unique_23E00:8)
```

### `0x140005FDA` `MOV RAX,R8`

```text
RAX = COPY(R8)
```

### `0x140005FDD` `MOV RSI,qword ptr [RSP + 0x20]`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RSI = COPY(unique_23E00:8)
```

### `0x140005FE2` `MOV RDI,qword ptr [RSP + 0x28]`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RDI = COPY(unique_23E00:8)
```

### `0x140005FE7` `POP R14`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R14 = COPY(unique_A7200:8)
```

### `0x140005FE9` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_4` | [`int4`](types/int4.md) |
| Return type | [`int8`](types/int8.md) |
| Parameter `param_5` | [`bool`](types/bool.md) |
| Parameter `param_2` | `PdbFunctionType_9098` |
| Parameter `param_1` | `PdbSimplePointer_3` |
| Parameter `param_3` | [`uint8`](types/uint8.md) |

## Decompiled C

```c
#include "functions/FUN_140005EC8/FUN_140005EC8.h"
#include "types/builtins.h"
#include "types/pdb/FH4/FH4.h"
#include "globals/rdata/FH4/default.h"

namespace FH4 {

int8 __cdecl DecompFuncInfo(uint1* param_1, ::FH4::FuncInfo4* param_2, uint8 param_3, int4 param_4, bool param_5)

{
  uint8 uVar1;
  uint1 *puVar2;
  uint1* puVar3;
  uint4 uVar4;
  uint4 uVar5;
  uint1* puVar6;
  uint1 *puVar7;
  FH4::FuncInfoHeader FVar8;
  uint1 uVar9;
  int4 iVar10;

  FVar8 = (FH4::FuncInfoHeader)*param_1;
  puVar6 = param_1 + 1;
  param_2->header = FVar8;
  if (((uint1)FVar8 & 4) != 0) {
    uVar9 = *puVar6;
    puVar6 = puVar6 + -(int8)*(char *)((uint8)((uint4)uVar9 & 0xf) + 0x140012dc8);
    param_2->bbtFlags =
         *(uint4 *)(puVar6 + -4) >> (*(uint1 *)((uint8)((uint4)uVar9 & 0xf) + 0x140012dd8) & 0x1f);
  }
  if (((uint1)FVar8 & 8) != 0) {
    iVar10 = *(int4 *)puVar6;
    puVar6 = puVar6 + 4;
    param_2->dispUnwindMap = iVar10;
  }
  if (((uint1)FVar8 & 0x10) != 0) {
    iVar10 = *(int4 *)puVar6;
    puVar6 = puVar6 + 4;
    param_2->dispTryBlockMap = iVar10;
  }
  puVar3 = puVar6 + 4;
  uVar4 = 0;
  if ((param_5) || (((uint1)FVar8 & 2) == 0)) {
    param_2->dispIPtoStateMap = *(int4 *)puVar6;
  }
  else {
    puVar2 = (uint1 *)((int8)*(int4 *)puVar6 + param_3);
    uVar1 = (uint8)((uint4)*puVar2 & 0xf);
    puVar2 = puVar2 + -(int8)*(char *)(uVar1 + 0x140012dc8);
    uVar5 = *(uint4 *)(puVar2 + -4) >> (*(uint1 *)(uVar1 + 0x140012dd8) & 0x1f);
    param_2->dispIPtoStateMap = 0;
    if (uVar5 != 0) {
      do {
        iVar10 = *(int4 *)puVar2;
        puVar7 = puVar2 + 4;
        puVar2 = puVar2 + 8;
        if (iVar10 == param_4) {
          param_2->dispIPtoStateMap = *(int4 *)puVar7;
          break;
        }
        uVar4 = uVar4 + 1;
      } while (uVar4 < uVar5);
    }
  }
  if (((uint1)FVar8 & 1) != 0) {
    uVar9 = *puVar3;
    puVar3 = puVar3 + -(int8)*(char *)((uint8)((uint4)uVar9 & 0xf) + 0x140012dc8);
    param_2->dispFrame =
         *(uint4 *)(puVar3 + -4) >> (*(uint1 *)((uint8)((uint4)uVar9 & 0xf) + 0x140012dd8) & 0x1f);
  }
  return (int8)puVar3 - (int8)param_1;
}
} // namespace FH4
```
