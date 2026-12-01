# Function `__FrameHandler4::FrameUnwindToState_` at `0x14000A470`

## Function information

- **Entry address:** `0x14000A470`
- **Name:** `__FrameHandler4::FrameUnwindToState_`
- **Namespace:** `__FrameHandler4`
- **Signature:** `void_t __cdecl FrameUnwindToState_(uint8* param_1, ::_xDISPATCHER_CONTEXT* param_2, ::FH4::FuncInfo4* param_3, int4 param_4)`
- **Body ranges:** `0x14000A470-0x14000A704, 0x14000A720-0x14000A767`
- **Body address count:** `733`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `11`
- **Calling functions:** `2`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [abort.md](abort.md) — `abort` at `0x140002C58`
- [_GetImageBase.md](_GetImageBase.md) — `_GetImageBase` at `0x1400068CC`
- [_SetImageBase.md](_SetImageBase.md) — `_SetImageBase` at `0x1400068F4`
- [vcrt__getptd.md](vcrt__getptd.md) — `getptd` at `0x140007938`
- [__FrameHandler4__StateFromControlPc.md](__FrameHandler4__StateFromControlPc.md) — `StateFromControlPc` at `0x140007AB8`
- [FH4__UWMap4__ReadEntry.md](FH4__UWMap4__ReadEntry.md) — `ReadEntry` at `0x14000A97C`
- [FH4__UWMap4__getStartStop.md](FH4__UWMap4__getStartStop.md) — `getStartStop` at `0x14000AA34`
- [FH4__UWMap4__getStateFromIterators.md](FH4__UWMap4__getStateFromIterators.md) — `getStateFromIterators` at `0x14000AB04`
- [_CallSettingFrame.md](_CallSettingFrame.md) — `_CallSettingFrame` at `0x14000AE50`
- [_CallSettingFrameEncoded.md](_CallSettingFrameEncoded.md) — `_CallSettingFrameEncoded` at `0x14000AF00`
- [__security_check_cookie.md](__security_check_cookie.md) — `__security_check_cookie` at `0x14000D790`

### Calling functions

- [__FrameHandler4__FrameUnwindToEmptyState.md](__FrameHandler4__FrameUnwindToEmptyState.md) — `FrameUnwindToEmptyState` at `0x140006084`
- [__InternalCxxFrameHandler___FrameHandler4.md](__InternalCxxFrameHandler___FrameHandler4.md) — `__InternalCxxFrameHandler___FrameHandler4` at `0x1400096E4`

</details>

## Low p-code

- **Original instructions:** `170`
- **P-code instructions (operations):** `728`

<details>
<summary>Expand low p-code</summary>

### `0x14000A470` `MOV RAX,RSP`

```text
RAX = COPY(RSP)
```

### `0x14000A473` `PUSH RBX`

```text
unique_4F900:8 = COPY(RBX)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000A474` `PUSH RSI`

```text
unique_4F900:8 = COPY(RSI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000A475` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000A476` `PUSH R12`

```text
unique_4F900:8 = COPY(R12)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000A478` `PUSH R13`

```text
unique_4F900:8 = COPY(R13)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000A47A` `PUSH R14`

```text
unique_4F900:8 = COPY(R14)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000A47C` `PUSH R15`

```text
unique_4F900:8 = COPY(R15)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000A47E` `SUB RSP,0x100`

```text
CF = INT_LESS(RSP, 0x100:8)
OF = INT_SBORROW(RSP, 0x100:8)
RSP = INT_SUB(RSP, 0x100:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A485` `MOVAPS xmmword ptr [RAX + -0x48], XMM6`

```text
unique_8F00:8 = INT_ADD(RAX, 0xFFFFFFFFFFFFFFB8:8)
unique_D700:16 = COPY(XMM6)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x14000A489` `MOV RAX,qword ptr [0x1400197e0]`

```text
RAX = COPY(ram[0x1400197E0]:8)
```

### `0x14000A490` `XOR RAX,RSP`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
RAX = INT_XOR(RAX, RSP)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A493` `MOV qword ptr [RSP + 0xe0],RAX`

```text
unique_A600:8 = INT_ADD(0xE0:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_A600:8, unique_D500:8)
```

### `0x14000A49B` `MOV R13D,R9D`

```text
R13D = COPY(R9D)
R13 = INT_ZEXT(R13D)
```

### `0x14000A49E` `MOV RBX,R8`

```text
RBX = COPY(R8)
```

### `0x14000A4A1` `MOV RSI,RDX`

```text
RSI = COPY(RDX)
```

### `0x14000A4A4` `MOV R12,RCX`

```text
R12 = COPY(RCX)
```

### `0x14000A4A7` `MOV qword ptr [RSP + 0x70],RCX`

```text
unique_9D00:8 = INT_ADD(0x70:8, RSP)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000A4AC` `MOV qword ptr [RSP + 0x60],RCX`

```text
unique_9D00:8 = INT_ADD(0x60:8, RSP)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000A4B1` `MOV dword ptr [RSP + 0x48],R9D`

```text
unique_9D00:8 = INT_ADD(0x48:8, RSP)
unique_D400:4 = COPY(R9D)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x14000A4B6` `CALL 0x1400068cc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A4BB:8)
CALL(ram[0x1400068CC]:8)
```

### `0x14000A4BB` `MOV qword ptr [RSP + 0x68],RAX`

```text
unique_9D00:8 = INT_ADD(0x68:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000A4C0` `MOV RDX,RSI`

```text
RDX = COPY(RSI)
```

### `0x14000A4C3` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x14000A4C6` `CALL 0x140007ab8`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A4CB:8)
CALL(ram[0x140007AB8]:8)
```

### `0x14000A4CB` `MOV EDI,EAX`

```text
EDI = COPY(EAX)
RDI = INT_ZEXT(EDI)
```

### `0x14000A4CD` `LEA R14,[RSI + 0x48]`

```text
unique_8F00:8 = INT_ADD(RSI, 0x48:8)
R14 = COPY(unique_8F00:8)
```

### `0x14000A4D1` `MOV qword ptr [RSP + 0x78],R14`

```text
unique_9D00:8 = INT_ADD(0x78:8, RSP)
unique_D500:8 = COPY(R14)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000A4D6` `CMP dword ptr [R14],0x0`

```text
unique_23D00:4 = LOAD(ram, R14)
unique_78B00:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_78B00:4, 0x0:4)
OF = INT_SBORROW(unique_78B00:4, 0x0:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x0:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A4DA` `JZ 0x14000a4f3`

```text
CBRANCH(ram[0x14000A4F3]:8, ZF)
```

### `0x14000A4DC` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A4E1:8)
CALL(ram[0x140007938]:8)
```

### `0x14000A4E1` `CMP dword ptr [RAX + 0x78],-0x2`

```text
unique_8F00:8 = INT_ADD(RAX, 0x78:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
unique_78B00:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_78B00:4, 0xFFFFFFFE:4)
OF = INT_SBORROW(unique_78B00:4, 0xFFFFFFFE:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0xFFFFFFFE:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A4E5` `JNZ 0x14000a763`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000A763]:8, unique_24F00:1)
```

### `0x14000A4EB` `MOV EDI,dword ptr [R14]`

```text
unique_23D00:4 = LOAD(ram, R14)
EDI = COPY(unique_23D00:4)
RDI = INT_ZEXT(EDI)
```

### `0x14000A4EE` `SUB EDI,0x2`

```text
CF = INT_LESS(EDI, 0x2:4)
OF = INT_SBORROW(EDI, 0x2:4)
EDI = INT_SUB(EDI, 0x2:4)
RDI = INT_ZEXT(EDI)
SF = INT_SLESS(EDI, 0x0:4)
ZF = INT_EQUAL(EDI, 0x0:4)
unique_58300:4 = INT_AND(EDI, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A4F1` `JMP 0x14000a512`

```text
BRANCH(ram[0x14000A512]:8)
```

### `0x14000A4F3` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A4F8:8)
CALL(ram[0x140007938]:8)
```

### `0x14000A4F8` `CMP dword ptr [RAX + 0x78],-0x2`

```text
unique_8F00:8 = INT_ADD(RAX, 0x78:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
unique_78B00:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_78B00:4, 0xFFFFFFFE:4)
OF = INT_SBORROW(unique_78B00:4, 0xFFFFFFFE:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0xFFFFFFFE:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A4FC` `JZ 0x14000a512`

```text
CBRANCH(ram[0x14000A512]:8, ZF)
```

### `0x14000A4FE` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A503:8)
CALL(ram[0x140007938]:8)
```

### `0x14000A503` `MOV EDI,dword ptr [RAX + 0x78]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x78:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EDI = COPY(unique_23D00:4)
RDI = INT_ZEXT(EDI)
```

### `0x14000A506` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A50B:8)
CALL(ram[0x140007938]:8)
```

### `0x14000A50B` `MOV dword ptr [RAX + 0x78],0xfffffffe`

```text
unique_8F00:8 = INT_ADD(RAX, 0x78:8)
unique_D400:4 = COPY(0xFFFFFFFE:4)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000A512` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A517:8)
CALL(ram[0x140007938]:8)
```

### `0x14000A517` `INC dword ptr [RAX + 0x30]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x30:8)
unique_D400:4 = LOAD(ram, unique_8F00:8)
OF = INT_SCARRY(unique_D400:4, 0x1:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_D400:4 = INT_ADD(unique_D400:4, 0x1:4)
STORE(ram, unique_8F00:8, unique_D400:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
SF = INT_SLESS(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
ZF = INT_EQUAL(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_58300:4 = INT_AND(unique_D400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A51A` `ADD RSI,0x8`

```text
CF = INT_CARRY(RSI, 0x8:8)
OF = INT_SCARRY(RSI, 0x8:8)
RSI = INT_ADD(RSI, 0x8:8)
SF = INT_SLESS(RSI, 0x0:8)
ZF = INT_EQUAL(RSI, 0x0:8)
unique_58300:8 = INT_AND(RSI, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A51E` `MOV qword ptr [RSP + 0x80],RSI`

```text
unique_A600:8 = INT_ADD(0x80:8, RSP)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_A600:8, unique_D500:8)
```

### `0x14000A526` `CMP dword ptr [RBX + 0x8],0x0`

```text
unique_8F00:8 = INT_ADD(RBX, 0x8:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
unique_78B00:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_78B00:4, 0x0:4)
OF = INT_SBORROW(unique_78B00:4, 0x0:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x0:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A52A` `JZ 0x14000a56b`

```text
CBRANCH(ram[0x14000A56B]:8, ZF)
```

### `0x14000A52C` `MOVSXD RDX,dword ptr [RBX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x8:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RDX = INT_SEXT(unique_23D00:4)
```

### `0x14000A530` `ADD RDX,qword ptr [RSI]`

```text
unique_23E00:8 = LOAD(ram, RSI)
CF = INT_CARRY(RDX, unique_23E00:8)
unique_23E00:8 = LOAD(ram, RSI)
OF = INT_SCARRY(RDX, unique_23E00:8)
unique_23E00:8 = LOAD(ram, RSI)
RDX = INT_ADD(RDX, unique_23E00:8)
SF = INT_SLESS(RDX, 0x0:8)
ZF = INT_EQUAL(RDX, 0x0:8)
unique_58300:8 = INT_AND(RDX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A533` `MOVZX ECX,byte ptr [RDX]`

```text
unique_23B00:1 = LOAD(ram, RDX)
ECX = INT_ZEXT(unique_23B00:1)
RCX = INT_ZEXT(ECX)
```

### `0x14000A536` `AND ECX,0xf`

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

### `0x14000A539` `LEA R8,[0x140000000]`

```text
R8 = COPY(0x140000000:8)
```

### `0x14000A540` `MOVSX RAX,byte ptr [RCX + R8*0x1 + 0x12dc8]`

```text
unique_A700:8 = INT_ADD(0x12DC8:8, RCX)
unique_A800:8 = INT_MULT(R8, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
RAX = INT_SEXT(unique_23B00:1)
```

### `0x14000A549` `MOVZX ECX,byte ptr [RCX + R8*0x1 + 0x12dd8]`

```text
unique_A700:8 = INT_ADD(0x12DD8:8, RCX)
unique_A800:8 = INT_MULT(R8, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
ECX = INT_ZEXT(unique_23B00:1)
RCX = INT_ZEXT(ECX)
```

### `0x14000A552` `SUB RDX,RAX`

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

### `0x14000A555` `MOV EAX,dword ptr [RDX + -0x4]`

```text
unique_8F00:8 = INT_ADD(RDX, 0xFFFFFFFFFFFFFFFC:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000A558` `SHR EAX,CL`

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

### `0x14000A55A` `MOV dword ptr [RSP + 0xc0],EAX`

```text
unique_A600:8 = INT_ADD(0xC0:8, RSP)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_A600:8, unique_D400:4)
```

### `0x14000A561` `MOV qword ptr [RSP + 0xc8],RDX`

```text
unique_A600:8 = INT_ADD(0xC8:8, RSP)
unique_D500:8 = COPY(RDX)
STORE(ram, unique_A600:8, unique_D500:8)
```

### `0x14000A569` `JMP 0x14000a57b`

```text
BRANCH(ram[0x14000A57B]:8)
```

### `0x14000A56B` `AND dword ptr [RSP + 0xc0],0x0`

```text
unique_A600:8 = INT_ADD(0xC0:8, RSP)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D400:4 = LOAD(ram, unique_A600:8)
unique_D400:4 = INT_AND(unique_D400:4, 0x0:4)
STORE(ram, unique_A600:8, unique_D400:4)
unique_D400:4 = LOAD(ram, unique_A600:8)
SF = INT_SLESS(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_A600:8)
ZF = INT_EQUAL(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_A600:8)
unique_58300:4 = INT_AND(unique_D400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A573` `MOV RDX,qword ptr [RSP + 0xc8]`

```text
unique_A600:8 = INT_ADD(0xC8:8, RSP)
unique_23E00:8 = LOAD(ram, unique_A600:8)
RDX = COPY(unique_23E00:8)
```

### `0x14000A57B` `LEA RAX,[RSP + 0xc0]`

```text
unique_A600:8 = INT_ADD(0xC0:8, RSP)
RAX = COPY(unique_A600:8)
```

### `0x14000A583` `MOV qword ptr [RSP + 0x30],RAX`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000A588` `MOV qword ptr [RSP + 0x38],RDX`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_D500:8 = COPY(RDX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000A58D` `LEA RAX,[RSP + 0xc0]`

```text
unique_A600:8 = INT_ADD(0xC0:8, RSP)
RAX = COPY(unique_A600:8)
```

### `0x14000A595` `MOV qword ptr [RSP + 0x50],RAX`

```text
unique_9D00:8 = INT_ADD(0x50:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000A59A` `MOV qword ptr [RSP + 0x58],RDX`

```text
unique_9D00:8 = INT_ADD(0x58:8, RSP)
unique_D500:8 = COPY(RDX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000A59F` `LEA RAX,[RSP + 0x50]`

```text
unique_9D00:8 = INT_ADD(0x50:8, RSP)
RAX = COPY(unique_9D00:8)
```

### `0x14000A5A4` `MOV qword ptr [RSP + 0x20],RAX`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000A5A9` `LEA R9,[RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
R9 = COPY(unique_9D00:8)
```

### `0x14000A5AE` `MOV R8D,R13D`

```text
R8D = COPY(R13D)
R8 = INT_ZEXT(R8D)
```

### `0x14000A5B1` `MOV EDX,EDI`

```text
EDX = COPY(EDI)
RDX = INT_ZEXT(EDX)
```

### `0x14000A5B3` `LEA RCX,[RSP + 0xc0]`

```text
unique_A600:8 = INT_ADD(0xC0:8, RSP)
RCX = COPY(unique_A600:8)
```

### `0x14000A5BB` `CALL 0x14000aa34`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A5C0:8)
CALL(ram[0x14000AA34]:8)
```

### `0x14000A5C0` `NOP`

```text
<instruction has no p-code operations>
```

### `0x14000A5C1` `LEA RAX,[RSP + 0xc0]`

```text
unique_A600:8 = INT_ADD(0xC0:8, RSP)
RAX = COPY(unique_A600:8)
```

### `0x14000A5C9` `MOV qword ptr [RSP + 0x98],RAX`

```text
unique_A600:8 = INT_ADD(0x98:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_A600:8, unique_D500:8)
```

### `0x14000A5D1` `MOV RAX,qword ptr [RSP + 0xc8]`

```text
unique_A600:8 = INT_ADD(0xC8:8, RSP)
unique_23E00:8 = LOAD(ram, unique_A600:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000A5D9` `MOV qword ptr [RSP + 0xa0],RAX`

```text
unique_A600:8 = INT_ADD(0xA0:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_A600:8, unique_D500:8)
```

### `0x14000A5E1` `MOV R15,qword ptr [RSP + 0x38]`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
R15 = COPY(unique_23E00:8)
```

### `0x14000A5E6` `CMP R15,RAX`

```text
unique_7A900:8 = COPY(RAX)
CF = INT_LESS(R15, unique_7A900:8)
OF = INT_SBORROW(R15, unique_7A900:8)
unique_7AB00:8 = INT_SUB(R15, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A5E9` `JC 0x14000a725`

```text
CBRANCH(ram[0x14000A725]:8, CF)
```

### `0x14000A5EF` `CMP R15,qword ptr [RSP + 0x58]`

```text
unique_9D00:8 = INT_ADD(0x58:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
unique_7A900:8 = COPY(unique_23E00:8)
CF = INT_LESS(R15, unique_7A900:8)
OF = INT_SBORROW(R15, unique_7A900:8)
unique_7AB00:8 = INT_SUB(R15, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A5F4` `JBE 0x14000a725`

```text
unique_25100:1 = BOOL_OR(CF, ZF)
CBRANCH(ram[0x14000A725]:8, unique_25100:1)
```

### `0x14000A5FA` `LEA RDX,[RSP + 0x38]`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
RDX = COPY(unique_9D00:8)
```

### `0x14000A5FF` `MOV RCX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000A604` `CALL 0x14000a97c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A609:8)
CALL(ram[0x14000A97C]:8)
```

### `0x14000A609` `MOV qword ptr [RSP + 0x38],R15`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_D500:8 = COPY(R15)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000A60E` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x14000A613` `MOVUPS XMM6, xmmword ptr [RBX + 0x10]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x10:8)
unique_D700:16 = LOAD(ram, unique_8F00:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM6_Da = COPY(unique_10F400:4)
XMM6_Db = COPY(unique_10F404:4)
XMM6_Dc = COPY(unique_10F408:4)
XMM6_Dd = COPY(unique_10F40C:4)
```

### `0x14000A617` `MOVUPS xmmword ptr [RSP + 0x88], XMM6`

```text
unique_A600:8 = INT_ADD(0x88:8, RSP)
unique_D700:16 = COPY(XMM6)
STORE(ram, unique_A600:8, unique_D700:16)
```

### `0x14000A61F` `MOVAPS XMM0, xmmword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D700:16 = LOAD(ram, unique_9D00:8)
unique_10E300:16 = COPY(unique_D700:16)
XMM0_Da = COPY(unique_10E300:4)
XMM0_Db = COPY(unique_10E304:4)
XMM0_Dc = COPY(unique_10E308:4)
XMM0_Dd = COPY(unique_10E30C:4)
```

### `0x14000A624` `MOVDQA xmmword ptr [RSP + 0xb0], XMM0`

```text
unique_A600:8 = INT_ADD(0xB0:8, RSP)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_A600:8, unique_D700:16)
```

### `0x14000A62D` `LEA RDX,[RSP + 0x38]`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
RDX = COPY(unique_9D00:8)
```

### `0x14000A632` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x14000A635` `CALL 0x14000a97c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A63A:8)
CALL(ram[0x14000A97C]:8)
```

### `0x14000A63A` `MOV EAX,dword ptr [RBX + 0x10]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x10:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000A63D` `SUB R15,RAX`

```text
CF = INT_LESS(R15, RAX)
OF = INT_SBORROW(R15, RAX)
R15 = INT_SUB(R15, RAX)
SF = INT_SLESS(R15, 0x0:8)
ZF = INT_EQUAL(R15, 0x0:8)
unique_58300:8 = INT_AND(R15, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A640` `MOV qword ptr [RSP + 0x38],R15`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_D500:8 = COPY(R15)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000A645` `LEA RAX,[RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
RAX = COPY(unique_9D00:8)
```

### `0x14000A64A` `MOV qword ptr [RSP + 0x20],RAX`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000A64F` `MOV R9D,EDI`

```text
R9D = COPY(EDI)
R9 = INT_ZEXT(R9D)
```

### `0x14000A652` `LEA R8,[RSP + 0xb0]`

```text
unique_A600:8 = INT_ADD(0xB0:8, RSP)
R8 = COPY(unique_A600:8)
```

### `0x14000A65A` `MOV EDX,R13D`

```text
EDX = COPY(R13D)
RDX = INT_ZEXT(EDX)
```

### `0x14000A65D` `LEA RCX,[RSP + 0x50]`

```text
unique_9D00:8 = INT_ADD(0x50:8, RSP)
RCX = COPY(unique_9D00:8)
```

### `0x14000A662` `CALL 0x14000ab04`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A667:8)
CALL(ram[0x14000AB04]:8)
```

### `0x14000A667` `MOV EDI,EAX`

```text
EDI = COPY(EAX)
RDI = INT_ZEXT(EDI)
```

### `0x14000A669` `MOV dword ptr [RSP + 0x44],EAX`

```text
unique_9D00:8 = INT_ADD(0x44:8, RSP)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x14000A66D` `AND dword ptr [RSP + 0x40],0x0`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D400:4 = LOAD(ram, unique_9D00:8)
unique_D400:4 = INT_AND(unique_D400:4, 0x0:4)
STORE(ram, unique_9D00:8, unique_D400:4)
unique_D400:4 = LOAD(ram, unique_9D00:8)
SF = INT_SLESS(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_9D00:8)
ZF = INT_EQUAL(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_9D00:8)
unique_58300:4 = INT_AND(unique_D400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A672` `XOR R9D,R9D`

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

### `0x14000A675` `MOVDQA XMM0, XMM6`

```text
XMM0 = COPY(XMM6)
```

### `0x14000A679` `PSRLDQ XMM0, 0x8`

```text
unique_160600:4 = INT_MULT(0x8:4, 0x8:4)
XMM0 = INT_RIGHT(XMM0, unique_160600:4)
```

### `0x14000A67E` `MOVD EAX, XMM0`

```text
EAX = SUBPIECE(XMM0, 0x0:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000A682` `PSRLDQ XMM6, 0x4`

```text
unique_160600:4 = INT_MULT(0x4:4, 0x8:4)
XMM6 = INT_RIGHT(XMM6, unique_160600:4)
```

### `0x14000A687` `MOVD ECX, XMM6`

```text
ECX = SUBPIECE(XMM6, 0x0:4)
RCX = INT_ZEXT(ECX)
```

### `0x14000A68B` `TEST ECX,ECX`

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

### `0x14000A68D` `CMOVNZ R9D,EAX`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
unique_77000:4 = COPY(EAX)
R9 = INT_ZEXT(R9D)
unique_77100:1 = BOOL_NEGATE(unique_24F00:1)
CBRANCH(ram[0x14000A691]:8, unique_77100:1)
R9D = COPY(unique_77000:4)
```

### `0x14000A691` `MOV dword ptr [RSP + 0x40],R9D`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_D400:4 = COPY(R9D)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x14000A696` `TEST R9D,R9D`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3300:4 = INT_AND(R9D, R9D)
SF = INT_SLESS(unique_D3300:4, 0x0:4)
ZF = INT_EQUAL(unique_D3300:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D3300:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A699` `JZ 0x14000a720`

```text
CBRANCH(ram[0x14000A720]:8, ZF)
```

### `0x14000A69F` `LEA EAX,[RDI + 0x2]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x2:8)
EAX = SUBPIECE(unique_8F00:8, 0x0:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000A6A2` `MOV dword ptr [R14],EAX`

```text
unique_D400:4 = COPY(EAX)
STORE(ram, R14, unique_D400:4)
```

### `0x14000A6A5` `LEA EAX,[RCX + -0x1]`

```text
unique_8F00:8 = INT_ADD(RCX, 0xFFFFFFFFFFFFFFFF:8)
EAX = SUBPIECE(unique_8F00:8, 0x0:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000A6A8` `CMP EAX,0x1`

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

### `0x14000A6AB` `JBE 0x14000a6c3`

```text
unique_25100:1 = BOOL_OR(CF, ZF)
CBRANCH(ram[0x14000A6C3]:8, unique_25100:1)
```

### `0x14000A6AD` `MOVSXD RCX,R9D`

```text
RCX = INT_SEXT(R9D)
```

### `0x14000A6B0` `ADD RCX,qword ptr [RSI]`

```text
unique_23E00:8 = LOAD(ram, RSI)
CF = INT_CARRY(RCX, unique_23E00:8)
unique_23E00:8 = LOAD(ram, RSI)
OF = INT_SCARRY(RCX, unique_23E00:8)
unique_23E00:8 = LOAD(ram, RSI)
RCX = INT_ADD(RCX, unique_23E00:8)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A6B3` `MOV R8D,0x103`

```text
R8 = COPY(0x103:8)
```

### `0x14000A6B9` `MOV RDX,R12`

```text
RDX = COPY(R12)
```

### `0x14000A6BC` `CALL 0x14000ae50`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A6C1:8)
CALL(ram[0x14000AE50]:8)
```

### `0x14000A6C1` `JMP 0x14000a6f9`

```text
BRANCH(ram[0x14000A6F9]:8)
```

### `0x14000A6C3` `MOV RAX,qword ptr [RSP + 0x60]`

```text
unique_9D00:8 = INT_ADD(0x60:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000A6C8` `MOV RDX,qword ptr [RAX]`

```text
unique_23E00:8 = LOAD(ram, RAX)
RDX = COPY(unique_23E00:8)
```

### `0x14000A6CB` `CMP ECX,0x2`

```text
unique_78B00:4 = COPY(ECX)
CF = INT_LESS(unique_78B00:4, 0x2:4)
OF = INT_SBORROW(unique_78B00:4, 0x2:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x2:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A6CE` `JNZ 0x14000a6dd`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000A6DD]:8, unique_24F00:1)
```

### `0x14000A6D0` `MOV EAX,dword ptr [RSP + 0x94]`

```text
unique_A600:8 = INT_ADD(0x94:8, RSP)
unique_23D00:4 = LOAD(ram, unique_A600:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000A6D7` `MOV R8,qword ptr [RAX + RDX*0x1]`

```text
unique_9300:8 = INT_MULT(RDX, 0x1:8)
unique_9500:8 = INT_ADD(RAX, unique_9300:8)
unique_23E00:8 = LOAD(ram, unique_9500:8)
R8 = COPY(unique_23E00:8)
```

### `0x14000A6DB` `JMP 0x14000a6e8`

```text
BRANCH(ram[0x14000A6E8]:8)
```

### `0x14000A6DD` `MOV R8D,dword ptr [RSP + 0x94]`

```text
unique_A600:8 = INT_ADD(0x94:8, RSP)
unique_23D00:4 = LOAD(ram, unique_A600:8)
R8D = COPY(unique_23D00:4)
R8 = INT_ZEXT(R8D)
```

### `0x14000A6E5` `ADD R8,RDX`

```text
CF = INT_CARRY(R8, RDX)
OF = INT_SCARRY(R8, RDX)
R8 = INT_ADD(R8, RDX)
SF = INT_SLESS(R8, 0x0:8)
ZF = INT_EQUAL(R8, 0x0:8)
unique_58300:8 = INT_AND(R8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A6E8` `MOVSXD RCX,R9D`

```text
RCX = INT_SEXT(R9D)
```

### `0x14000A6EB` `ADD RCX,qword ptr [RSI]`

```text
unique_23E00:8 = LOAD(ram, RSI)
CF = INT_CARRY(RCX, unique_23E00:8)
unique_23E00:8 = LOAD(ram, RSI)
OF = INT_SCARRY(RCX, unique_23E00:8)
unique_23E00:8 = LOAD(ram, RSI)
RCX = INT_ADD(RCX, unique_23E00:8)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A6EE` `MOV R9D,0x103`

```text
R9 = COPY(0x103:8)
```

### `0x14000A6F4` `CALL 0x14000af00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A6F9:8)
CALL(ram[0x14000AF00]:8)
```

### `0x14000A6F9` `MOV RCX,qword ptr [RSP + 0x68]`

```text
unique_9D00:8 = INT_ADD(0x68:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000A6FE` `CALL 0x1400068f4`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A703:8)
CALL(ram[0x1400068F4]:8)
```

### `0x14000A703` `JMP 0x14000a720`

```text
BRANCH(ram[0x14000A720]:8)
```

### `0x14000A720` `JMP 0x14000a5c1`

```text
BRANCH(ram[0x14000A5C1]:8)
```

### `0x14000A725` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A72A:8)
CALL(ram[0x140007938]:8)
```

### `0x14000A72A` `CMP dword ptr [RAX + 0x30],0x0`

```text
unique_8F00:8 = INT_ADD(RAX, 0x30:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
unique_78B00:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_78B00:4, 0x0:4)
OF = INT_SBORROW(unique_78B00:4, 0x0:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x0:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A72E` `JLE 0x14000a738`

```text
unique_25D00:1 = INT_NOTEQUAL(OF, SF)
unique_25F00:1 = BOOL_OR(ZF, unique_25D00:1)
CBRANCH(ram[0x14000A738]:8, unique_25F00:1)
```

### `0x14000A730` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A735:8)
CALL(ram[0x140007938]:8)
```

### `0x14000A735` `DEC dword ptr [RAX + 0x30]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x30:8)
unique_D400:4 = LOAD(ram, unique_8F00:8)
OF = INT_SBORROW(unique_D400:4, 0x1:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_D400:4 = INT_SUB(unique_D400:4, 0x1:4)
STORE(ram, unique_8F00:8, unique_D400:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
SF = INT_SLESS(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
ZF = INT_EQUAL(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_58300:4 = INT_AND(unique_D400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A738` `MOV RCX,qword ptr [RSP + 0xe0]`

```text
unique_A600:8 = INT_ADD(0xE0:8, RSP)
unique_23E00:8 = LOAD(ram, unique_A600:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000A740` `XOR RCX,RSP`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
RCX = INT_XOR(RCX, RSP)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A743` `CALL 0x14000d790`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A748:8)
CALL(ram[0x14000D790]:8)
```

### `0x14000A748` `MOVAPS XMM6, xmmword ptr [RSP + 0xf0]`

```text
unique_A600:8 = INT_ADD(0xF0:8, RSP)
unique_D700:16 = LOAD(ram, unique_A600:8)
unique_10E300:16 = COPY(unique_D700:16)
XMM6_Da = COPY(unique_10E300:4)
XMM6_Db = COPY(unique_10E304:4)
XMM6_Dc = COPY(unique_10E308:4)
XMM6_Dd = COPY(unique_10E30C:4)
```

### `0x14000A750` `ADD RSP,0x100`

```text
CF = INT_CARRY(RSP, 0x100:8)
OF = INT_SCARRY(RSP, 0x100:8)
RSP = INT_ADD(RSP, 0x100:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A757` `POP R15`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R15 = COPY(unique_A7200:8)
```

### `0x14000A759` `POP R14`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R14 = COPY(unique_A7200:8)
```

### `0x14000A75B` `POP R13`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R13 = COPY(unique_A7200:8)
```

### `0x14000A75D` `POP R12`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R12 = COPY(unique_A7200:8)
```

### `0x14000A75F` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x14000A760` `POP RSI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RSI = COPY(unique_A7200:8)
```

### `0x14000A761` `POP RBX`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBX = COPY(unique_A7200:8)
```

### `0x14000A762` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x14000A763` `CALL 0x140002c58`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A768:8)
CALL(ram[0x140002C58]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_4` | [`int4`](types/int4.md) |
| Parameter `param_2` | `PdbFunctionType_8495` |
| Parameter `param_3` | `PdbFunctionType_8899` |
| Parameter `param_1` | `PdbSimplePointer_6` |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_14000A470/FUN_14000A470.h"
#include "types/builtins.h"
#include "types/pdb/FH4/FH4.h"
#include "types/pdb/_global/_global.h"
#include "types/pdb/vcrt/vcrt.h"
#include "functions/FUN_140002C58/FUN_140002C58.h"
#include "functions/FUN_1400068CC/FUN_1400068CC.h"
#include "functions/FUN_1400068F4/FUN_1400068F4.h"
#include "functions/FUN_140007938/FUN_140007938.h"
#include "functions/FUN_140007AB8/FUN_140007AB8.h"
#include "functions/FUN_14000A97C/FUN_14000A97C.h"
#include "functions/FUN_14000AA34/FUN_14000AA34.h"
#include "functions/FUN_14000AB04/FUN_14000AB04.h"
#include "functions/FUN_14000AE50/FUN_14000AE50.h"
#include "functions/FUN_14000AF00/FUN_14000AF00.h"
#include "functions/FUN_14000D790/FUN_14000D790.h"
#include "globals/data/_global/default.h"
#include "globals/rdata/FH4/default.h"

namespace __FrameHandler4 {

/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */

void_t __cdecl FrameUnwindToState_(uint8* param_1, ::_xDISPATCHER_CONTEXT* param_2, ::FH4::FuncInfo4* param_3, int4 param_4)

{
  int4 iVar1;
  vcrt::ptd* pvVar2;
  uint8 uVar3;
  uint4 *puVar4;
  FH4::UnwindMapEntry4::Type FVar5;
  int4 iVar6;
  FH4::UWMap4_* pFVar7;
  uint1* puVar8;
  undefined1 axStackY_138 [32];
  FH4::UWMap4::iterator local_108;
  int4 local_f8;
  int4 local_f4;
  int4 local_f0;
  FH4::UWMap4::iterator FStack_e8;
  uint8* local_d8;
  uint8 local_d0;
  uint8* local_c8;
  uint4 *local_c0;
  int8 *local_b8;
  uint4 local_b0;
  FH4::UnwindMapEntry4::Type FStack_ac;
  int4 iStack_a8;
  uint4 uStack_a4;
  FH4::UWMap4_ *local_a0;
  uint1 *local_98;
  FH4::UWMap4::iterator local_88;
  FH4::UWMap4_ FStack_78;
  uint8 local_58;

  local_58 = recode_global___security_cookie ^ reinterpret_cast<uint8>(axStackY_138);
  local_f0 = param_4;
  local_d8 = param_1;
  local_c8 = param_1;
  local_d0 = _GetImageBase();
  iVar1 = __FrameHandler4::StateFromControlPc(param_3,param_2);
  puVar4 = &param_2->ScopeIndex;
  local_c0 = puVar4;
  if (*puVar4 == 0) {
    pvVar2 = vcrt::getptd();
    if (pvVar2->_CatchStateInParent != -2) {
      pvVar2 = vcrt::getptd();
      iVar1 = pvVar2->_CatchStateInParent;
      pvVar2 = vcrt::getptd();
      pvVar2->_CatchStateInParent = -2;
    }
  }
  else {
    pvVar2 = vcrt::getptd();
    if (pvVar2->_CatchStateInParent != -2) {
                    /* WARNING: Subroutine does not return */
      abort();
    }
    iVar1 = *puVar4 - 2;
  }
  pvVar2 = vcrt::getptd();
  pvVar2->_ProcessingThrow = pvVar2->_ProcessingThrow + 1;
  local_b8 = &param_2->ImageBase;
  if (param_3->dispUnwindMap == 0) {
    FStack_78._numEntries = 0;
  }
  else {
    FStack_78._bufferStart = (uint1*)((int8)param_3->dispUnwindMap + *local_b8);
    uVar3 = (uint8)((uint4)*FStack_78._bufferStart & 0xf);
    FStack_78._bufferStart = FStack_78._bufferStart + -(int8)*(char *)(uVar3 + 0x140012dc8);
    FStack_78._numEntries =
         *(uint4 *)(FStack_78._bufferStart + -4) >> (*(uint1 *)(uVar3 + 0x140012dd8) & 0x1f);
  }
  local_108._UWMap = &FStack_78;
  FStack_e8._UWMap = &FStack_78;
  local_108._currEntry = FStack_78._bufferStart;
  FStack_e8._currEntry = FStack_78._bufferStart;
  FH4::UWMap4::getStartStop(&FStack_78,iVar1,param_4,&local_108,&FStack_e8);
  while( true ) {
    puVar8 = local_108._currEntry;
    local_a0 = &FStack_78;
    local_98 = FStack_78._bufferStart;
    if ((local_108._currEntry < FStack_78._bufferStart) ||
       (local_108._currEntry <= FStack_e8._currEntry)) break;
    FH4::UWMap4::ReadEntry(local_108._UWMap,&local_108._currEntry);
    pFVar7 = local_108._UWMap;
    local_b0 = ((local_108._UWMap)->_UWEntry).nextOffset;
    FVar5 = ((local_108._UWMap)->_UWEntry).type;
    iVar6 = ((local_108._UWMap)->_UWEntry).action;
    uStack_a4 = ((local_108._UWMap)->_UWEntry).object;
    local_88._UWMap = local_108._UWMap;
    local_88._currEntry = puVar8;
    local_108._currEntry = puVar8;
    FStack_ac = FVar5;
    iStack_a8 = iVar6;
    FH4::UWMap4::ReadEntry(local_108._UWMap,&local_108._currEntry);
    local_108._currEntry = puVar8 + -(uint8)(pFVar7->_UWEntry).nextOffset;
    iVar1 = FH4::UWMap4::getStateFromIterators(&FStack_e8,param_4,&local_88,iVar1,&local_108);
    local_f8 = 0;
    if (FVar5 != ::FH4::UnwindMapEntry4::Type::NoUW) {
      local_f8 = iVar6;
    }
    local_f4 = iVar1;
    if (local_f8 != 0) {
      *puVar4 = iVar1 + 2;
      if ((uint4)(FVar5 + static_cast<FH4::UnwindMapEntry4::Type>(0xffffffff)) < 2) {
        _CallSettingFrameEncoded();
      }
      else {
        _CallSettingFrame();
      }
      _SetImageBase(local_d0);
    }
  }
  pvVar2 = vcrt::getptd();
  if (0 < pvVar2->_ProcessingThrow) {
    pvVar2 = vcrt::getptd();
    pvVar2->_ProcessingThrow = pvVar2->_ProcessingThrow + -1;
  }
  return;
}
} // namespace __FrameHandler4
```
