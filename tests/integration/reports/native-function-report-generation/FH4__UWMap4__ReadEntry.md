# Function `FH4::UWMap4::ReadEntry` at `0x14000A97C`

## Function information

- **Entry address:** `0x14000A97C`
- **Name:** `FH4::UWMap4::ReadEntry`
- **Namespace:** `FH4::UWMap4`
- **Signature:** `void_t __thiscall ReadEntry(::FH4::UWMap4_* this, uint1** param_1)`
- **Body ranges:** `0x14000A97C-0x14000AA17`
- **Body address count:** `156`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__thiscall`

## Call relationships

- **Called functions:** `0`
- **Calling functions:** `3`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- None

### Calling functions

- [__FrameHandler4__FrameUnwindToState.md](__FrameHandler4__FrameUnwindToState.md) — `FrameUnwindToState_` at `0x14000A470`
- [FH4__UWMap4__getStartStop.md](FH4__UWMap4__getStartStop.md) — `FH4::UWMap4::getStartStop` at `0x14000AA34`
- [FH4__UWMap4__getStateFromIterators.md](FH4__UWMap4__getStateFromIterators.md) — `FH4::UWMap4::getStateFromIterators` at `0x14000AB04`

</details>

## Low p-code

- **Original instructions:** `44`
- **P-code instructions (operations):** `301`

<details>
<summary>Expand low p-code</summary>

### `0x14000A97C` `MOV R8,qword ptr [RDX]`

```text
unique_23E00:8 = LOAD(ram, RDX)
R8 = COPY(unique_23E00:8)
```

### `0x14000A97F` `LEA R11,[0x140000000]`

```text
R11 = COPY(0x140000000:8)
```

### `0x14000A986` `MOV R10,RCX`

```text
R10 = COPY(RCX)
```

### `0x14000A989` `MOV R9,RDX`

```text
R9 = COPY(RDX)
```

### `0x14000A98C` `MOVZX ECX,byte ptr [R8]`

```text
unique_23B00:1 = LOAD(ram, R8)
ECX = INT_ZEXT(unique_23B00:1)
RCX = INT_ZEXT(ECX)
```

### `0x14000A990` `AND ECX,0xf`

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

### `0x14000A993` `MOVSX RAX,byte ptr [RCX + R11*0x1 + 0x12dc8]`

```text
unique_A700:8 = INT_ADD(0x12DC8:8, RCX)
unique_A800:8 = INT_MULT(R11, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
RAX = INT_SEXT(unique_23B00:1)
```

### `0x14000A99C` `MOV CL,byte ptr [RCX + R11*0x1 + 0x12dd8]`

```text
unique_A700:8 = INT_ADD(0x12DD8:8, RCX)
unique_A800:8 = INT_MULT(R11, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
CL = COPY(unique_23B00:1)
```

### `0x14000A9A4` `SUB R8,RAX`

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

### `0x14000A9A7` `MOV EAX,dword ptr [R8 + -0x4]`

```text
unique_8F00:8 = INT_ADD(R8, 0xFFFFFFFFFFFFFFFC:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000A9AB` `SHR EAX,CL`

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

### `0x14000A9AD` `MOV ECX,EAX`

```text
ECX = COPY(EAX)
RCX = INT_ZEXT(ECX)
```

### `0x14000A9AF` `MOV qword ptr [RDX],R8`

```text
unique_D500:8 = COPY(R8)
STORE(ram, RDX, unique_D500:8)
```

### `0x14000A9B2` `AND ECX,0x3`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
ECX = INT_AND(ECX, 0x3:4)
RCX = INT_ZEXT(ECX)
SF = INT_SLESS(ECX, 0x0:4)
ZF = INT_EQUAL(ECX, 0x0:4)
unique_58300:4 = INT_AND(ECX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A9B5` `SHR EAX,0x2`

```text
unique_CEC00:4 = INT_AND(0x2:4, 0x1F:4)
unique_CED00:4 = COPY(EAX)
EAX = INT_RIGHT(EAX, unique_CEC00:4)
RAX = INT_ZEXT(EAX)
unique_5BE00:1 = INT_EQUAL(unique_CEC00:4, 0x0:4)
unique_5BF00:4 = INT_SUB(unique_CEC00:4, 0x1:4)
unique_5C000:4 = INT_RIGHT(unique_CED00:4, unique_5BF00:4)
unique_5C100:4 = INT_AND(unique_5C000:4, 0x1:4)
unique_5C200:1 = INT_NOTEQUAL(unique_5C100:4, 0x0:4)
unique_0:1 = COPY(unique_5BE00:1)
unique_100:1 = INT_MULT(unique_0:1, CF)
unique_200:1 = BOOL_NEGATE(unique_5BE00:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5C200:1)
CF = INT_OR(unique_100:1, unique_400:1)
unique_5C300:1 = INT_EQUAL(unique_CEC00:4, 0x1:4)
unique_5C400:1 = INT_SLESS(unique_CED00:4, 0x0:4)
unique_0:1 = COPY(unique_5C300:1)
unique_100:1 = INT_MULT(unique_0:1, 0x0:1)
unique_200:1 = BOOL_NEGATE(unique_5C300:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5C400:1)
OF = INT_OR(unique_100:1, unique_400:1)
unique_58800:1 = INT_NOTEQUAL(unique_CEC00:4, 0x0:4)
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

### `0x14000A9B8` `MOV dword ptr [R10 + 0x10],EAX`

```text
unique_8F00:8 = INT_ADD(R10, 0x10:8)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000A9BC` `MOV dword ptr [R10 + 0x14],ECX`

```text
unique_8F00:8 = INT_ADD(R10, 0x14:8)
unique_D400:4 = COPY(ECX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000A9C0` `LEA EAX,[RCX + -0x1]`

```text
unique_8F00:8 = INT_ADD(RCX, 0xFFFFFFFFFFFFFFFF:8)
EAX = SUBPIECE(unique_8F00:8, 0x0:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000A9C3` `CMP EAX,0x1`

```text
unique_78B00:4 = COPY(EAX)
CF = INT_LESS(unique_78B00:4, 0x1:4)
OF = INT_SBORROW(unique_78B00:4, 0x1:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x1:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A9C6` `JBE 0x14000a9de`

```text
unique_25100:1 = BOOL_OR(CF, ZF)
CBRANCH(ram[0x14000A9DE]:8, unique_25100:1)
```

### `0x14000A9C8` `CMP ECX,0x3`

```text
unique_78B00:4 = COPY(ECX)
CF = INT_LESS(unique_78B00:4, 0x3:4)
OF = INT_SBORROW(unique_78B00:4, 0x3:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x3:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A9CB` `JNZ 0x14000aa17`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000AA17]:8, unique_24F00:1)
```

### `0x14000A9CD` `MOV RAX,qword ptr [RDX]`

```text
unique_23E00:8 = LOAD(ram, RDX)
RAX = COPY(unique_23E00:8)
```

### `0x14000A9D0` `MOV ECX,dword ptr [RAX]`

```text
unique_23D00:4 = LOAD(ram, RAX)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x14000A9D2` `ADD RAX,0x4`

```text
CF = INT_CARRY(RAX, 0x4:8)
OF = INT_SCARRY(RAX, 0x4:8)
RAX = INT_ADD(RAX, 0x4:8)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A9D6` `MOV qword ptr [RDX],RAX`

```text
unique_D500:8 = COPY(RAX)
STORE(ram, RDX, unique_D500:8)
```

### `0x14000A9D9` `MOV dword ptr [R10 + 0x18],ECX`

```text
unique_8F00:8 = INT_ADD(R10, 0x18:8)
unique_D400:4 = COPY(ECX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000A9DD` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x14000A9DE` `MOV RAX,qword ptr [RDX]`

```text
unique_23E00:8 = LOAD(ram, RDX)
RAX = COPY(unique_23E00:8)
```

### `0x14000A9E1` `MOV ECX,dword ptr [RAX]`

```text
unique_23D00:4 = LOAD(ram, RAX)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x14000A9E3` `ADD RAX,0x4`

```text
CF = INT_CARRY(RAX, 0x4:8)
OF = INT_SCARRY(RAX, 0x4:8)
RAX = INT_ADD(RAX, 0x4:8)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A9E7` `MOV qword ptr [RDX],RAX`

```text
unique_D500:8 = COPY(RAX)
STORE(ram, RDX, unique_D500:8)
```

### `0x14000A9EA` `MOV dword ptr [R10 + 0x18],ECX`

```text
unique_8F00:8 = INT_ADD(R10, 0x18:8)
unique_D400:4 = COPY(ECX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000A9EE` `MOV RDX,qword ptr [RDX]`

```text
unique_23E00:8 = LOAD(ram, RDX)
RDX = COPY(unique_23E00:8)
```

### `0x14000A9F1` `MOVZX ECX,byte ptr [RDX]`

```text
unique_23B00:1 = LOAD(ram, RDX)
ECX = INT_ZEXT(unique_23B00:1)
RCX = INT_ZEXT(ECX)
```

### `0x14000A9F4` `AND ECX,0xf`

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

### `0x14000A9F7` `MOVSX RAX,byte ptr [RCX + R11*0x1 + 0x12dc8]`

```text
unique_A700:8 = INT_ADD(0x12DC8:8, RCX)
unique_A800:8 = INT_MULT(R11, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
RAX = INT_SEXT(unique_23B00:1)
```

### `0x14000AA00` `MOV CL,byte ptr [RCX + R11*0x1 + 0x12dd8]`

```text
unique_A700:8 = INT_ADD(0x12DD8:8, RCX)
unique_A800:8 = INT_MULT(R11, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
CL = COPY(unique_23B00:1)
```

### `0x14000AA08` `SUB RDX,RAX`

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

### `0x14000AA0B` `MOV EAX,dword ptr [RDX + -0x4]`

```text
unique_8F00:8 = INT_ADD(RDX, 0xFFFFFFFFFFFFFFFC:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000AA0E` `SHR EAX,CL`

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

### `0x14000AA10` `MOV qword ptr [R9],RDX`

```text
unique_D500:8 = COPY(RDX)
STORE(ram, R9, unique_D500:8)
```

### `0x14000AA13` `MOV dword ptr [R10 + 0x1c],EAX`

```text
unique_8F00:8 = INT_ADD(R10, 0x1C:8)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000AA17` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1` | `PdbSignaturePointer_41` |
| Parameter `this` | `PdbSignaturePointer_42` |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_14000A97C/FUN_14000A97C.h"
#include "types/builtins.h"
#include "types/pdb/FH4/FH4.h"
#include "globals/rdata/FH4/default.h"


void_t __thiscall FH4::UWMap4::ReadEntry(::FH4::UWMap4_* this_, uint1** param_1)

{
  FH4::UnwindMapEntry4::Type FVar1;
  FH4::UnwindMapEntry4::Type FVar2;
  uint8 uVar3;
  uint1* puVar4;
  uint1 uVar5;
  int4 iVar6;
  uint4 uVar7;

  uVar3 = (uint8)((uint4)**param_1 & 0xf);
  puVar4 = *param_1 + -(int8)*(char *)(uVar3 + 0x140012dc8);
  FVar1 = *(uint4 *)(puVar4 + -4) >> (*(uint1 *)(uVar3 + 0x140012dd8) & 0x1f);
  *param_1 = puVar4;
  FVar2 = FVar1 & ::FH4::UnwindMapEntry4::Type::RVA;
  (this_->_UWEntry).nextOffset = (uint4)FVar1 >> 2;
  (this_->_UWEntry).type = FVar2;
  if ((uint4)(FVar2 + static_cast<FH4::UnwindMapEntry4::Type>(0xffffffff)) < 2) {
    iVar6 = *(int4 *)*param_1;
    *param_1 = *param_1 + 4;
    (this_->_UWEntry).action = iVar6;
    uVar3 = (uint8)((uint4)**param_1 & 0xf);
    uVar5 = *(uint1 *)(uVar3 + 0x140012dd8);
    puVar4 = *param_1 + -(int8)*(char *)(uVar3 + 0x140012dc8);
    uVar7 = *(uint4 *)(puVar4 + -4);
    *param_1 = puVar4;
    (this_->_UWEntry).object = uVar7 >> (uVar5 & 0x1f);
  }
  else if (FVar2 == ::FH4::UnwindMapEntry4::Type::RVA) {
    iVar6 = *(int4 *)*param_1;
    *param_1 = *param_1 + 4;
    (this_->_UWEntry).action = iVar6;
    return;
  }
  return;
}
```
