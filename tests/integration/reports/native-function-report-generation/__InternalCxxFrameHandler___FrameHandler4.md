# Function `__InternalCxxFrameHandler___FrameHandler4` at `0x1400096E4`

## Function information

- **Entry address:** `0x1400096E4`
- **Name:** `__InternalCxxFrameHandler___FrameHandler4`
- **Namespace:** `Global`
- **Signature:** `::_EXCEPTION_DISPOSITION __cdecl __InternalCxxFrameHandler___FrameHandler4(::EHExceptionRecord_* param_1, uint8* param_2, ::_CONTEXT* param_3, ::_xDISPATCHER_CONTEXT* param_4, ::FH4::FuncInfo4* param_5, int4 param_6, uint8* param_7, uint1 param_8)`
- **Body ranges:** `0x1400096E4-0x140009976`
- **Body address count:** `659`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `9`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [abort.md](abort.md) — `abort` at `0x140002C58`
- [__FrameHandler4__FrameUnwindToEmptyState.md](__FrameHandler4__FrameUnwindToEmptyState.md) — `FrameUnwindToEmptyState` at `0x140006084`
- [_GetThrowImageBase.md](_GetThrowImageBase.md) — `_GetThrowImageBase` at `0x1400068E0`
- [vcrt__getptd.md](vcrt__getptd.md) — `getptd` at `0x140007938`
- [__FrameHandler4__StateFromIp.md](__FrameHandler4__StateFromIp.md) — `StateFromIp` at `0x140007B28`
- [FindHandler___FrameHandler4.md](FindHandler___FrameHandler4.md) — `FindHandler___FrameHandler4` at `0x140008820`
- [FH4__TryBlockMap4__TryBlockMap4.md](FH4__TryBlockMap4__TryBlockMap4.md) — `TryBlockMap4` at `0x140009A58`
- [__FrameHandler4__FrameUnwindToState.md](__FrameHandler4__FrameUnwindToState.md) — `FrameUnwindToState_` at `0x14000A470`
- [__except_validate_context_record.md](__except_validate_context_record.md) — `__except_validate_context_record` at `0x14000AC14`

### Calling functions

- [__InternalCxxFrameHandlerWrapper___FrameHandler4.md](__InternalCxxFrameHandlerWrapper___FrameHandler4.md) — `__InternalCxxFrameHandlerWrapper___FrameHandler4_` at `0x140009980`

</details>

## Low p-code

- **Original instructions:** `162`
- **P-code instructions (operations):** `809`

<details>
<summary>Expand low p-code</summary>

### `0x1400096E4` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x1400096E9` `MOV qword ptr [RSP + 0x10],RBP`

```text
unique_9D00:8 = INT_ADD(0x10:8, RSP)
unique_D500:8 = COPY(RBP)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x1400096EE` `MOV qword ptr [RSP + 0x18],RSI`

```text
unique_9D00:8 = INT_ADD(0x18:8, RSP)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x1400096F3` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400096F4` `PUSH R14`

```text
unique_4F900:8 = COPY(R14)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400096F6` `PUSH R15`

```text
unique_4F900:8 = COPY(R15)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400096F8` `SUB RSP,0x80`

```text
CF = INT_LESS(RSP, 0x80:8)
OF = INT_SBORROW(RSP, 0x80:8)
RSP = INT_SUB(RSP, 0x80:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400096FF` `MOV RBX,RCX`

```text
RBX = COPY(RCX)
```

### `0x140009702` `MOV RBP,R9`

```text
RBP = COPY(R9)
```

### `0x140009705` `MOV RCX,R8`

```text
RCX = COPY(R8)
```

### `0x140009708` `MOV R15,R8`

```text
R15 = COPY(R8)
```

### `0x14000970B` `MOV R14,RDX`

```text
R14 = COPY(RDX)
```

### `0x14000970E` `CALL 0x14000ac14`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140009713:8)
CALL(ram[0x14000AC14]:8)
```

### `0x140009713` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140009718:8)
CALL(ram[0x140007938]:8)
```

### `0x140009718` `MOV RDI,qword ptr [RSP + 0xc0]`

```text
unique_A600:8 = INT_ADD(0xC0:8, RSP)
unique_23E00:8 = LOAD(ram, unique_A600:8)
RDI = COPY(unique_23E00:8)
```

### `0x140009720` `XOR ESI,ESI`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
ESI = INT_XOR(ESI, ESI)
RSI = INT_ZEXT(ESI)
SF = INT_SLESS(ESI, 0x0:4)
ZF = INT_EQUAL(ESI, 0x0:4)
unique_58300:4 = INT_AND(ESI, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140009722` `MOV R8D,0x80000029`

```text
R8 = COPY(0x80000029:8)
```

### `0x140009728` `MOV R9D,0x80000026`

```text
R9 = COPY(0x80000026:8)
```

### `0x14000972E` `CMP dword ptr [RAX + 0x40],ESI`

```text
unique_8F00:8 = INT_ADD(RAX, 0x40:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
unique_79700:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_79700:4, ESI)
OF = INT_SBORROW(unique_79700:4, ESI)
unique_79900:4 = INT_SUB(unique_79700:4, ESI)
SF = INT_SLESS(unique_79900:4, 0x0:4)
ZF = INT_EQUAL(unique_79900:4, 0x0:4)
unique_58300:4 = INT_AND(unique_79900:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140009731` `JNZ 0x14000975e`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000975E]:8, unique_24F00:1)
```

### `0x140009733` `CMP dword ptr [RBX],0xe06d7363`

```text
unique_23D00:4 = LOAD(ram, RBX)
unique_78200:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_78200:4, 0xE06D7363:4)
OF = INT_SBORROW(unique_78200:4, 0xE06D7363:4)
unique_78400:4 = INT_SUB(unique_78200:4, 0xE06D7363:4)
SF = INT_SLESS(unique_78400:4, 0x0:4)
ZF = INT_EQUAL(unique_78400:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140009739` `JZ 0x14000975e`

```text
CBRANCH(ram[0x14000975E]:8, ZF)
```

### `0x14000973B` `CMP dword ptr [RBX],R8D`

```text
unique_23D00:4 = LOAD(ram, RBX)
unique_79700:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_79700:4, R8D)
OF = INT_SBORROW(unique_79700:4, R8D)
unique_79900:4 = INT_SUB(unique_79700:4, R8D)
SF = INT_SLESS(unique_79900:4, 0x0:4)
ZF = INT_EQUAL(unique_79900:4, 0x0:4)
unique_58300:4 = INT_AND(unique_79900:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000973E` `JNZ 0x140009750`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140009750]:8, unique_24F00:1)
```

### `0x140009740` `CMP dword ptr [RBX + 0x18],0xf`

```text
unique_8F00:8 = INT_ADD(RBX, 0x18:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
unique_78B00:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_78B00:4, 0xF:4)
OF = INT_SBORROW(unique_78B00:4, 0xF:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0xF:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140009744` `JNZ 0x140009755`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140009755]:8, unique_24F00:1)
```

### `0x140009746` `CMP qword ptr [RBX + 0x60],0x19930520`

```text
unique_8F00:8 = INT_ADD(RBX, 0x60:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
unique_78500:8 = COPY(unique_23E00:8)
CF = INT_LESS(unique_78500:8, 0x19930520:8)
OF = INT_SBORROW(unique_78500:8, 0x19930520:8)
unique_78700:8 = INT_SUB(unique_78500:8, 0x19930520:8)
SF = INT_SLESS(unique_78700:8, 0x0:8)
ZF = INT_EQUAL(unique_78700:8, 0x0:8)
unique_58300:8 = INT_AND(unique_78700:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000974E` `JZ 0x14000975e`

```text
CBRANCH(ram[0x14000975E]:8, ZF)
```

### `0x140009750` `CMP dword ptr [RBX],R9D`

```text
unique_23D00:4 = LOAD(ram, RBX)
unique_79700:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_79700:4, R9D)
OF = INT_SBORROW(unique_79700:4, R9D)
unique_79900:4 = INT_SUB(unique_79700:4, R9D)
SF = INT_SLESS(unique_79900:4, 0x0:4)
ZF = INT_EQUAL(unique_79900:4, 0x0:4)
unique_58300:4 = INT_AND(unique_79900:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140009753` `JZ 0x14000975e`

```text
CBRANCH(ram[0x14000975E]:8, ZF)
```

### `0x140009755` `TEST byte ptr [RDI],0x20`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_23B00:1 = LOAD(ram, RDI)
unique_D2700:1 = INT_AND(unique_23B00:1, 0x20:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140009758` `JNZ 0x140009950`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140009950]:8, unique_24F00:1)
```

### `0x14000975E` `TEST byte ptr [RBX + 0x4],0x66`

```text
unique_8F00:8 = INT_ADD(RBX, 0x4:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
unique_D2700:1 = INT_AND(unique_23B00:1, 0x66:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140009762` `JZ 0x140009882`

```text
CBRANCH(ram[0x140009882]:8, ZF)
```

### `0x140009768` `CMP dword ptr [RDI + 0x8],ESI`

```text
unique_8F00:8 = INT_ADD(RDI, 0x8:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
unique_79700:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_79700:4, ESI)
OF = INT_SBORROW(unique_79700:4, ESI)
unique_79900:4 = INT_SUB(unique_79700:4, ESI)
SF = INT_SLESS(unique_79900:4, 0x0:4)
ZF = INT_EQUAL(unique_79900:4, 0x0:4)
unique_58300:4 = INT_AND(unique_79900:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000976B` `JZ 0x140009950`

```text
CBRANCH(ram[0x140009950]:8, ZF)
```

### `0x140009771` `MOVSXD RDX,dword ptr [RDI + 0x8]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x8:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RDX = INT_SEXT(unique_23D00:4)
```

### `0x140009775` `LEA R15,[0x140000000]`

```text
R15 = COPY(0x140000000:8)
```

### `0x14000977C` `ADD RDX,qword ptr [RBP + 0x8]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
CF = INT_CARRY(RDX, unique_23E00:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
OF = INT_SCARRY(RDX, unique_23E00:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RDX = INT_ADD(RDX, unique_23E00:8)
SF = INT_SLESS(RDX, 0x0:8)
ZF = INT_EQUAL(RDX, 0x0:8)
unique_58300:8 = INT_AND(RDX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140009780` `MOVZX ECX,byte ptr [RDX]`

```text
unique_23B00:1 = LOAD(ram, RDX)
ECX = INT_ZEXT(unique_23B00:1)
RCX = INT_ZEXT(ECX)
```

### `0x140009783` `AND ECX,0xf`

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

### `0x140009786` `MOVSX RAX,byte ptr [RCX + R15*0x1 + 0x12dc8]`

```text
unique_A700:8 = INT_ADD(0x12DC8:8, RCX)
unique_A800:8 = INT_MULT(R15, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
RAX = INT_SEXT(unique_23B00:1)
```

### `0x14000978F` `MOV CL,byte ptr [RCX + R15*0x1 + 0x12dd8]`

```text
unique_A700:8 = INT_ADD(0x12DD8:8, RCX)
unique_A800:8 = INT_MULT(R15, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
CL = COPY(unique_23B00:1)
```

### `0x140009797` `SUB RDX,RAX`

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

### `0x14000979A` `MOV EAX,dword ptr [RDX + -0x4]`

```text
unique_8F00:8 = INT_ADD(RDX, 0xFFFFFFFFFFFFFFFC:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000979D` `SHR EAX,CL`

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

### `0x14000979F` `TEST EAX,EAX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3300:4 = INT_AND(EAX, EAX)
SF = INT_SLESS(unique_D3300:4, 0x0:4)
ZF = INT_EQUAL(unique_D3300:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D3300:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400097A1` `JZ 0x140009950`

```text
CBRANCH(ram[0x140009950]:8, ZF)
```

### `0x1400097A7` `CMP dword ptr [RSP + 0xc8],ESI`

```text
unique_A600:8 = INT_ADD(0xC8:8, RSP)
unique_23D00:4 = LOAD(ram, unique_A600:8)
unique_79700:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_79700:4, ESI)
OF = INT_SBORROW(unique_79700:4, ESI)
unique_79900:4 = INT_SUB(unique_79700:4, ESI)
SF = INT_SLESS(unique_79900:4, 0x0:4)
ZF = INT_EQUAL(unique_79900:4, 0x0:4)
unique_58300:4 = INT_AND(unique_79900:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400097AE` `JNZ 0x140009950`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140009950]:8, unique_24F00:1)
```

### `0x1400097B4` `TEST byte ptr [RBX + 0x4],0x20`

```text
unique_8F00:8 = INT_ADD(RBX, 0x4:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
unique_D2700:1 = INT_AND(unique_23B00:1, 0x20:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400097B8` `JZ 0x14000986f`

```text
CBRANCH(ram[0x14000986F]:8, ZF)
```

### `0x1400097BE` `CMP dword ptr [RBX],R9D`

```text
unique_23D00:4 = LOAD(ram, RBX)
unique_79700:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_79700:4, R9D)
OF = INT_SBORROW(unique_79700:4, R9D)
unique_79900:4 = INT_SUB(unique_79700:4, R9D)
SF = INT_SLESS(unique_79900:4, 0x0:4)
ZF = INT_EQUAL(unique_79900:4, 0x0:4)
unique_58300:4 = INT_AND(unique_79900:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400097C1` `JNZ 0x140009826`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140009826]:8, unique_24F00:1)
```

### `0x1400097C3` `MOV R8,qword ptr [RBP + 0x20]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x20:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
R8 = COPY(unique_23E00:8)
```

### `0x1400097C7` `MOV RDX,RBP`

```text
RDX = COPY(RBP)
```

### `0x1400097CA` `MOV RCX,RDI`

```text
RCX = COPY(RDI)
```

### `0x1400097CD` `CALL 0x140007b28`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400097D2:8)
CALL(ram[0x140007B28]:8)
```

### `0x1400097D2` `MOV R9D,EAX`

```text
R9D = COPY(EAX)
R9 = INT_ZEXT(R9D)
```

### `0x1400097D5` `CMP EAX,-0x1`

```text
unique_78B00:4 = COPY(EAX)
CF = INT_LESS(unique_78B00:4, 0xFFFFFFFF:4)
OF = INT_SBORROW(unique_78B00:4, 0xFFFFFFFF:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0xFFFFFFFF:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400097D8` `JL 0x140009972`

```text
unique_25A00:1 = INT_NOTEQUAL(OF, SF)
CBRANCH(ram[0x140009972]:8, unique_25A00:1)
```

### `0x1400097DE` `CMP dword ptr [RDI + 0x8],ESI`

```text
unique_8F00:8 = INT_ADD(RDI, 0x8:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
unique_79700:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_79700:4, ESI)
OF = INT_SBORROW(unique_79700:4, ESI)
unique_79900:4 = INT_SUB(unique_79700:4, ESI)
SF = INT_SLESS(unique_79900:4, 0x0:4)
ZF = INT_EQUAL(unique_79900:4, 0x0:4)
unique_58300:4 = INT_AND(unique_79900:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400097E1` `JZ 0x14000980a`

```text
CBRANCH(ram[0x14000980A]:8, ZF)
```

### `0x1400097E3` `MOVSXD RDX,dword ptr [RDI + 0x8]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x8:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RDX = INT_SEXT(unique_23D00:4)
```

### `0x1400097E7` `ADD RDX,qword ptr [RBP + 0x8]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
CF = INT_CARRY(RDX, unique_23E00:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
OF = INT_SCARRY(RDX, unique_23E00:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RDX = INT_ADD(RDX, unique_23E00:8)
SF = INT_SLESS(RDX, 0x0:8)
ZF = INT_EQUAL(RDX, 0x0:8)
unique_58300:8 = INT_AND(RDX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400097EB` `MOVZX ECX,byte ptr [RDX]`

```text
unique_23B00:1 = LOAD(ram, RDX)
ECX = INT_ZEXT(unique_23B00:1)
RCX = INT_ZEXT(ECX)
```

### `0x1400097EE` `AND ECX,0xf`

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

### `0x1400097F1` `MOVSX RAX,byte ptr [RCX + R15*0x1 + 0x12dc8]`

```text
unique_A700:8 = INT_ADD(0x12DC8:8, RCX)
unique_A800:8 = INT_MULT(R15, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
RAX = INT_SEXT(unique_23B00:1)
```

### `0x1400097FA` `MOV CL,byte ptr [RCX + R15*0x1 + 0x12dd8]`

```text
unique_A700:8 = INT_ADD(0x12DD8:8, RCX)
unique_A800:8 = INT_MULT(R15, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
CL = COPY(unique_23B00:1)
```

### `0x140009802` `SUB RDX,RAX`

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

### `0x140009805` `MOV ESI,dword ptr [RDX + -0x4]`

```text
unique_8F00:8 = INT_ADD(RDX, 0xFFFFFFFFFFFFFFFC:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
ESI = COPY(unique_23D00:4)
RSI = INT_ZEXT(ESI)
```

### `0x140009808` `SHR ESI,CL`

```text
unique_CE800:1 = INT_AND(CL, 0x1F:1)
unique_CE900:4 = COPY(ESI)
ESI = INT_RIGHT(ESI, unique_CE800:1)
RSI = INT_ZEXT(ESI)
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
unique_58A00:1 = INT_SLESS(ESI, 0x0:4)
unique_58B00:1 = BOOL_NEGATE(unique_58800:1)
unique_58C00:1 = INT_AND(unique_58B00:1, SF)
unique_58D00:1 = INT_AND(unique_58800:1, unique_58A00:1)
SF = INT_OR(unique_58C00:1, unique_58D00:1)
unique_59000:1 = INT_EQUAL(ESI, 0x0:4)
unique_59100:1 = BOOL_NEGATE(unique_58800:1)
unique_59200:1 = INT_AND(unique_59100:1, ZF)
unique_59300:1 = INT_AND(unique_58800:1, unique_59000:1)
ZF = INT_OR(unique_59200:1, unique_59300:1)
unique_59500:4 = INT_AND(ESI, 0xFF:4)
unique_59600:1 = POPCOUNT(unique_59500:4)
unique_59700:1 = INT_AND(unique_59600:1, 0x1:1)
unique_59900:1 = INT_EQUAL(unique_59700:1, 0x0:1)
unique_59A00:1 = BOOL_NEGATE(unique_58800:1)
unique_59B00:1 = INT_AND(unique_59A00:1, PF)
unique_59C00:1 = INT_AND(unique_58800:1, unique_59900:1)
PF = INT_OR(unique_59B00:1, unique_59C00:1)
```

### `0x14000980A` `CMP R9D,ESI`

```text
unique_7A300:4 = COPY(ESI)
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

### `0x14000980D` `JGE 0x140009972`

```text
unique_25C00:1 = INT_EQUAL(OF, SF)
CBRANCH(ram[0x140009972]:8, unique_25C00:1)
```

### `0x140009813` `MOV RCX,R14`

```text
RCX = COPY(R14)
```

### `0x140009816` `MOV RDX,RBP`

```text
RDX = COPY(RBP)
```

### `0x140009819` `MOV R8,RDI`

```text
R8 = COPY(RDI)
```

### `0x14000981C` `CALL 0x14000a470`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140009821:8)
CALL(ram[0x14000A470]:8)
```

### `0x140009821` `JMP 0x140009950`

```text
BRANCH(ram[0x140009950]:8)
```

### `0x140009826` `CMP dword ptr [RBX],R8D`

```text
unique_23D00:4 = LOAD(ram, RBX)
unique_79700:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_79700:4, R8D)
OF = INT_SBORROW(unique_79700:4, R8D)
unique_79900:4 = INT_SUB(unique_79700:4, R8D)
SF = INT_SLESS(unique_79900:4, 0x0:4)
ZF = INT_EQUAL(unique_79900:4, 0x0:4)
unique_58300:4 = INT_AND(unique_79900:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140009829` `JNZ 0x14000986f`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000986F]:8, unique_24F00:1)
```

### `0x14000982B` `MOV R9D,dword ptr [RBX + 0x38]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x38:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
R9D = COPY(unique_23D00:4)
R9 = INT_ZEXT(R9D)
```

### `0x14000982F` `CMP R9D,-0x1`

```text
unique_78B00:4 = COPY(R9D)
CF = INT_LESS(unique_78B00:4, 0xFFFFFFFF:4)
OF = INT_SBORROW(unique_78B00:4, 0xFFFFFFFF:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0xFFFFFFFF:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140009833` `JL 0x140009972`

```text
unique_25A00:1 = INT_NOTEQUAL(OF, SF)
CBRANCH(ram[0x140009972]:8, unique_25A00:1)
```

### `0x140009839` `MOVSXD RDX,dword ptr [RDI + 0x8]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x8:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RDX = INT_SEXT(unique_23D00:4)
```

### `0x14000983D` `ADD RDX,qword ptr [RBP + 0x8]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
CF = INT_CARRY(RDX, unique_23E00:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
OF = INT_SCARRY(RDX, unique_23E00:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RDX = INT_ADD(RDX, unique_23E00:8)
SF = INT_SLESS(RDX, 0x0:8)
ZF = INT_EQUAL(RDX, 0x0:8)
unique_58300:8 = INT_AND(RDX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140009841` `MOVZX ECX,byte ptr [RDX]`

```text
unique_23B00:1 = LOAD(ram, RDX)
ECX = INT_ZEXT(unique_23B00:1)
RCX = INT_ZEXT(ECX)
```

### `0x140009844` `AND ECX,0xf`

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

### `0x140009847` `MOVSX RAX,byte ptr [RCX + R15*0x1 + 0x12dc8]`

```text
unique_A700:8 = INT_ADD(0x12DC8:8, RCX)
unique_A800:8 = INT_MULT(R15, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
RAX = INT_SEXT(unique_23B00:1)
```

### `0x140009850` `MOV CL,byte ptr [RCX + R15*0x1 + 0x12dd8]`

```text
unique_A700:8 = INT_ADD(0x12DD8:8, RCX)
unique_A800:8 = INT_MULT(R15, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
CL = COPY(unique_23B00:1)
```

### `0x140009858` `SUB RDX,RAX`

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

### `0x14000985B` `MOV EAX,dword ptr [RDX + -0x4]`

```text
unique_8F00:8 = INT_ADD(RDX, 0xFFFFFFFFFFFFFFFC:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000985E` `SHR EAX,CL`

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

### `0x140009860` `CMP R9D,EAX`

```text
unique_7A300:4 = COPY(EAX)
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

### `0x140009863` `JGE 0x140009972`

```text
unique_25C00:1 = INT_EQUAL(OF, SF)
CBRANCH(ram[0x140009972]:8, unique_25C00:1)
```

### `0x140009869` `MOV RCX,qword ptr [RBX + 0x28]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x28:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000986D` `JMP 0x140009816`

```text
BRANCH(ram[0x140009816]:8)
```

### `0x14000986F` `MOV R8,RDI`

```text
R8 = COPY(RDI)
```

### `0x140009872` `MOV RDX,RBP`

```text
RDX = COPY(RBP)
```

### `0x140009875` `MOV RCX,R14`

```text
RCX = COPY(R14)
```

### `0x140009878` `CALL 0x140006084`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000987D:8)
CALL(ram[0x140006084]:8)
```

### `0x14000987D` `JMP 0x140009950`

```text
BRANCH(ram[0x140009950]:8)
```

### `0x140009882` `MOV R8,qword ptr [RBP + 0x8]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
R8 = COPY(unique_23E00:8)
```

### `0x140009886` `LEA RCX,[RSP + 0x50]`

```text
unique_9D00:8 = INT_ADD(0x50:8, RSP)
RCX = COPY(unique_9D00:8)
```

### `0x14000988B` `MOV RDX,RDI`

```text
RDX = COPY(RDI)
```

### `0x14000988E` `CALL 0x140009a58`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140009893:8)
CALL(ram[0x140009A58]:8)
```

### `0x140009893` `CMP dword ptr [RSP + 0x50],ESI`

```text
unique_9D00:8 = INT_ADD(0x50:8, RSP)
unique_23D00:4 = LOAD(ram, unique_9D00:8)
unique_79700:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_79700:4, ESI)
OF = INT_SBORROW(unique_79700:4, ESI)
unique_79900:4 = INT_SUB(unique_79700:4, ESI)
SF = INT_SLESS(unique_79900:4, 0x0:4)
ZF = INT_EQUAL(unique_79900:4, 0x0:4)
unique_58300:4 = INT_AND(unique_79900:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140009897` `JNZ 0x1400098a2`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x1400098A2]:8, unique_24F00:1)
```

### `0x140009899` `TEST byte ptr [RDI],0x40`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_23B00:1 = LOAD(ram, RDI)
unique_D2700:1 = INT_AND(unique_23B00:1, 0x40:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000989C` `JZ 0x140009950`

```text
CBRANCH(ram[0x140009950]:8, ZF)
```

### `0x1400098A2` `CMP dword ptr [RBX],0xe06d7363`

```text
unique_23D00:4 = LOAD(ram, RBX)
unique_78200:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_78200:4, 0xE06D7363:4)
OF = INT_SBORROW(unique_78200:4, 0xE06D7363:4)
unique_78400:4 = INT_SUB(unique_78200:4, 0xE06D7363:4)
SF = INT_SLESS(unique_78400:4, 0x0:4)
ZF = INT_EQUAL(unique_78400:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400098A8` `JNZ 0x140009917`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140009917]:8, unique_24F00:1)
```

### `0x1400098AA` `CMP dword ptr [RBX + 0x18],0x3`

```text
unique_8F00:8 = INT_ADD(RBX, 0x18:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
unique_78B00:4 = COPY(unique_23D00:4)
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

### `0x1400098AE` `JC 0x140009917`

```text
CBRANCH(ram[0x140009917]:8, CF)
```

### `0x1400098B0` `CMP dword ptr [RBX + 0x20],0x19930522`

```text
unique_8F00:8 = INT_ADD(RBX, 0x20:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
unique_78200:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_78200:4, 0x19930522:4)
OF = INT_SBORROW(unique_78200:4, 0x19930522:4)
unique_78400:4 = INT_SUB(unique_78200:4, 0x19930522:4)
SF = INT_SLESS(unique_78400:4, 0x0:4)
ZF = INT_EQUAL(unique_78400:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400098B7` `JBE 0x140009917`

```text
unique_25100:1 = BOOL_OR(CF, ZF)
CBRANCH(ram[0x140009917]:8, unique_25100:1)
```

### `0x1400098B9` `MOV RAX,qword ptr [RBX + 0x30]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x30:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x1400098BD` `CMP dword ptr [RAX + 0x8],ESI`

```text
unique_8F00:8 = INT_ADD(RAX, 0x8:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
unique_79700:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_79700:4, ESI)
OF = INT_SBORROW(unique_79700:4, ESI)
unique_79900:4 = INT_SUB(unique_79700:4, ESI)
SF = INT_SLESS(unique_79900:4, 0x0:4)
ZF = INT_EQUAL(unique_79900:4, 0x0:4)
unique_58300:4 = INT_AND(unique_79900:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400098C0` `JZ 0x140009917`

```text
CBRANCH(ram[0x140009917]:8, ZF)
```

### `0x1400098C2` `CALL 0x1400068e0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400098C7:8)
CALL(ram[0x1400068E0]:8)
```

### `0x1400098C7` `MOV RCX,qword ptr [RBX + 0x30]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x30:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x1400098CB` `MOV R10,RAX`

```text
R10 = COPY(RAX)
```

### `0x1400098CE` `MOVSXD RDX,dword ptr [RCX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RCX, 0x8:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RDX = INT_SEXT(unique_23D00:4)
```

### `0x1400098D2` `ADD R10,RDX`

```text
CF = INT_CARRY(R10, RDX)
OF = INT_SCARRY(R10, RDX)
R10 = INT_ADD(R10, RDX)
SF = INT_SLESS(R10, 0x0:8)
ZF = INT_EQUAL(R10, 0x0:8)
unique_58300:8 = INT_AND(R10, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400098D5` `JZ 0x140009917`

```text
CBRANCH(ram[0x140009917]:8, ZF)
```

### `0x1400098D7` `MOVZX ECX,byte ptr [RSP + 0xd8]`

```text
unique_A600:8 = INT_ADD(0xD8:8, RSP)
unique_23B00:1 = LOAD(ram, unique_A600:8)
ECX = INT_ZEXT(unique_23B00:1)
RCX = INT_ZEXT(ECX)
```

### `0x1400098DF` `MOV R9,RBP`

```text
R9 = COPY(RBP)
```

### `0x1400098E2` `MOV EAX,dword ptr [RSP + 0xc8]`

```text
unique_A600:8 = INT_ADD(0xC8:8, RSP)
unique_23D00:4 = LOAD(ram, unique_A600:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x1400098E9` `MOV R8,R15`

```text
R8 = COPY(R15)
```

### `0x1400098EC` `MOV dword ptr [RSP + 0x38],ECX`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_D400:4 = COPY(ECX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x1400098F0` `MOV RDX,R14`

```text
RDX = COPY(R14)
```

### `0x1400098F3` `MOV RCX,qword ptr [RSP + 0xd0]`

```text
unique_A600:8 = INT_ADD(0xD0:8, RSP)
unique_23E00:8 = LOAD(ram, unique_A600:8)
RCX = COPY(unique_23E00:8)
```

### `0x1400098FB` `MOV qword ptr [RSP + 0x30],RCX`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140009900` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x140009903` `MOV dword ptr [RSP + 0x28],EAX`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140009907` `MOV RAX,R10`

```text
RAX = COPY(R10)
```

### `0x14000990A` `MOV qword ptr [RSP + 0x20],RDI`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RDI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000990F` `CALL qword ptr [0x14000e1f0]`

```text
unique_75000:8 = COPY(ram[0x14000E1F0]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140009915:8)
CALLIND(unique_75000:8)
```

### `0x140009915` `JMP 0x140009955`

```text
BRANCH(ram[0x140009955]:8)
```

### `0x140009917` `MOV RAX,qword ptr [RSP + 0xd0]`

```text
unique_A600:8 = INT_ADD(0xD0:8, RSP)
unique_23E00:8 = LOAD(ram, unique_A600:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000991F` `MOV R9,RBP`

```text
R9 = COPY(RBP)
```

### `0x140009922` `MOV qword ptr [RSP + 0x38],RAX`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140009927` `MOV R8,R15`

```text
R8 = COPY(R15)
```

### `0x14000992A` `MOV EAX,dword ptr [RSP + 0xc8]`

```text
unique_A600:8 = INT_ADD(0xC8:8, RSP)
unique_23D00:4 = LOAD(ram, unique_A600:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140009931` `MOV RDX,R14`

```text
RDX = COPY(R14)
```

### `0x140009934` `MOV dword ptr [RSP + 0x30],EAX`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140009938` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x14000993B` `MOV AL,byte ptr [RSP + 0xd8]`

```text
unique_A600:8 = INT_ADD(0xD8:8, RSP)
unique_23B00:1 = LOAD(ram, unique_A600:8)
AL = COPY(unique_23B00:1)
```

### `0x140009942` `MOV byte ptr [RSP + 0x28],AL`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D200:1 = COPY(AL)
STORE(ram, unique_9D00:8, unique_D200:1)
```

### `0x140009946` `MOV qword ptr [RSP + 0x20],RDI`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RDI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000994B` `CALL 0x140008820`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140009950:8)
CALL(ram[0x140008820]:8)
```

### `0x140009950` `MOV EAX,0x1`

```text
RAX = COPY(0x1:8)
```

### `0x140009955` `LEA R11,[RSP + 0x80]`

```text
unique_A600:8 = INT_ADD(0x80:8, RSP)
R11 = COPY(unique_A600:8)
```

### `0x14000995D` `MOV RBX,qword ptr [R11 + 0x20]`

```text
unique_8F00:8 = INT_ADD(R11, 0x20:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RBX = COPY(unique_23E00:8)
```

### `0x140009961` `MOV RBP,qword ptr [R11 + 0x28]`

```text
unique_8F00:8 = INT_ADD(R11, 0x28:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RBP = COPY(unique_23E00:8)
```

### `0x140009965` `MOV RSI,qword ptr [R11 + 0x30]`

```text
unique_8F00:8 = INT_ADD(R11, 0x30:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RSI = COPY(unique_23E00:8)
```

### `0x140009969` `MOV RSP,R11`

```text
RSP = COPY(R11)
```

### `0x14000996C` `POP R15`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R15 = COPY(unique_A7200:8)
```

### `0x14000996E` `POP R14`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R14 = COPY(unique_A7200:8)
```

### `0x140009970` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x140009971` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x140009972` `CALL 0x140002c58`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140009977:8)
CALL(ram[0x140002C58]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_6` | [`int4`](types/int4.md) |
| Return type | [`_EXCEPTION_DISPOSITION`](types/_exception_disposition.md) |
| Parameter `param_3` | `PdbFunctionType_4364` |
| Parameter `param_1` | `PdbFunctionType_7579` |
| Parameter `param_4` | `PdbFunctionType_8495` |
| Parameter `param_5` | `PdbFunctionType_8899` |
| Parameter `param_2`<br>Parameter `param_7` | `PdbSimplePointer_6` |
| Parameter `param_8` | [`uint1`](types/uint1.md) |

## Decompiled C

```c
#include "functions/FUN_1400096E4/FUN_1400096E4.h"
#include "types/builtins.h"
#include "types/pdb/FH4/FH4.h"
#include "types/pdb/_global/_global.h"
#include "types/pdb/vcrt/vcrt.h"
#include "functions/FUN_140002C58/FUN_140002C58.h"
#include "functions/FUN_140006084/FUN_140006084.h"
#include "functions/FUN_1400068E0/FUN_1400068E0.h"
#include "functions/FUN_140007938/FUN_140007938.h"
#include "functions/FUN_140007B28/FUN_140007B28.h"
#include "functions/FUN_140008820/FUN_140008820.h"
#include "functions/FUN_140009A58/FUN_140009A58.h"
#include "functions/FUN_14000A470/FUN_14000A470.h"
#include "functions/FUN_14000AC14/FUN_14000AC14.h"
#include "globals/rdata/FH4/default.h"
#include "globals/rdata/guard/default.h"


::_EXCEPTION_DISPOSITION __cdecl __InternalCxxFrameHandler___FrameHandler4(::EHExceptionRecord_* param_1, uint8* param_2, ::_CONTEXT* param_3, ::_xDISPATCHER_CONTEXT* param_4, ::FH4::FuncInfo4* param_5, int4 param_6, uint8* param_7, uint1 param_8)

{
  int4 iVar1;
  _EXCEPTION_DISPOSITION _Var2;
  vcrt::ptd* pvVar3;
  uint8 uVar4;
  uint1 *puVar5;
  uint4 uVar6;
  undefined8 local_60;
  undefined4 xVar7;
  FH4::TryBlockMap4_ local_48;

  xVar7 = (undefined4)((uint8)local_60 >> 0x20);
  __except_validate_context_record(param_3);
  pvVar3 = vcrt::getptd();
  uVar6 = 0;
  if ((pvVar3->_cxxReThrow == 0) && (param_1->ExceptionCode != 0xe06d7363)) {
    if (param_1->ExceptionCode == 0x80000029) {
      if (param_1->NumberParameters == 0xf) {
        if (*(int8 *)&param_1[1].params == 0x19930520) goto code_r0x00014000975e;
        goto code_r0x000140009750;
      }
    }
    else {
code_r0x000140009750:
      if (param_1->ExceptionCode == 0x80000026) goto code_r0x00014000975e;
    }
    if (((uint1)param_5->header & 0x20) != 0) {
      return ::_EXCEPTION_DISPOSITION::ExceptionContinueSearch;
    }
  }
code_r0x00014000975e:
  if ((param_1->ExceptionFlags & 0x66) == 0) {
    FH4::TryBlockMap4::TryBlockMap4(&local_48,param_5,param_4->ImageBase);
    if ((local_48._numTryBlocks == 0) && (((uint1)param_5->header & 0x40) == 0)) {
      return ::_EXCEPTION_DISPOSITION::ExceptionContinueSearch;
    }
    if ((((param_1->ExceptionCode == 0xe06d7363) && (2 < param_1->NumberParameters)) &&
        (0x19930522 < (param_1->params).magicNumber)) &&
       ((((param_1->params).pThrowInfo)->pForwardCompat != 0 &&
        (uVar4 = _GetThrowImageBase(),
        uVar4 + (int8)((param_1->params).pThrowInfo)->pForwardCompat != 0)))) {
      _Var2 = (*::re::unverified_call_target
                          (reinterpret_cast
                           <_EXCEPTION_DISPOSITION
                            (*)(EHExceptionRecord_*,uint8*,_CONTEXT*,_xDISPATCHER_CONTEXT*,
                                FH4::FuncInfo4*,int4,uint8*,uint8)>(guard::dispatch_icall_fptr)))
                        (param_1,param_2,param_3,param_4,param_5,param_6,param_7,
                         CONCAT44(xVar7,(uint4)param_8));
      return _Var2;
    }
    FindHandler___FrameHandler4(param_1,param_2,param_3,param_4,param_5,param_8,param_6,param_7);
    return ::_EXCEPTION_DISPOSITION::ExceptionContinueSearch;
  }
  if (param_5->dispUnwindMap == 0) {
    return ::_EXCEPTION_DISPOSITION::ExceptionContinueSearch;
  }
  puVar5 = (uint1 *)((int8)param_5->dispUnwindMap + param_4->ImageBase);
  uVar4 = (uint8)((uint4)*puVar5 & 0xf);
  if (*(uint4 *)(puVar5 + (-4 - (int8)*(char *)(uVar4 + 0x140012dc8))) >>
      (*(uint1 *)(uVar4 + 0x140012dd8) & 0x1f) == 0) {
    return ::_EXCEPTION_DISPOSITION::ExceptionContinueSearch;
  }
  if (param_6 != 0) {
    return ::_EXCEPTION_DISPOSITION::ExceptionContinueSearch;
  }
  if ((param_1->ExceptionFlags & 0x20) == 0) {
code_r0x00014000986f:
    __FrameHandler4::FrameUnwindToEmptyState(param_2,param_4,param_5);
  }
  else {
    if (param_1->ExceptionCode == 0x80000026) {
      iVar1 = __FrameHandler4::StateFromIp(param_5,param_4,param_4->TargetIp);
      if (iVar1 < -1) {
code_r0x000140009972:
                    /* WARNING: Subroutine does not return */
        abort();
      }
      if (param_5->dispUnwindMap != 0) {
        puVar5 = (uint1 *)((int8)param_5->dispUnwindMap + param_4->ImageBase);
        uVar4 = (uint8)((uint4)*puVar5 & 0xf);
        uVar6 = *(uint4 *)(puVar5 + (-4 - (int8)*(char *)(uVar4 + 0x140012dc8))) >>
                (*(uint1 *)(uVar4 + 0x140012dd8) & 0x1f);
      }
      if ((int4)uVar6 <= iVar1) goto code_r0x000140009972;
    }
    else {
      if (param_1->ExceptionCode != 0x80000029) goto code_r0x00014000986f;
      iVar1 = *(int4 *)&(param_1->params).pThrowImageBase;
      if ((iVar1 < -1) ||
         (puVar5 = (uint1 *)((int8)param_5->dispUnwindMap + param_4->ImageBase),
         uVar4 = (uint8)((uint4)*puVar5 & 0xf),
         (int4)(*(uint4 *)(puVar5 + (-4 - (int8)*(char *)(uVar4 + 0x140012dc8))) >>
               (*(uint1 *)(uVar4 + 0x140012dd8) & 0x1f)) <= iVar1)) goto code_r0x000140009972;
      param_2 = static_cast<uint8*>((param_1->params).pExceptionObject);
    }
    __FrameHandler4::FrameUnwindToState_(param_2,param_4,param_5,iVar1);
  }
  return ::_EXCEPTION_DISPOSITION::ExceptionContinueSearch;
}
```
