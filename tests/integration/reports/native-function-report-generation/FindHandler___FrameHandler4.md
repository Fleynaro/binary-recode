# Function `FindHandler___FrameHandler4` at `0x140008820`

## Function information

- **Entry address:** `0x140008820`
- **Name:** `FindHandler___FrameHandler4`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl FindHandler___FrameHandler4(::EHExceptionRecord_* param_1, uint8* param_2, ::_CONTEXT* param_3, ::_xDISPATCHER_CONTEXT* param_4, ::FH4::FuncInfo4* param_5, uint1 param_6, int4 param_7, uint8* param_8)`
- **Body ranges:** `0x140008820-0x140008CF5, 0x140008CF7-0x140008CFB, 0x140008CFD-0x140008D13, 0x140008D15-0x140008D19`
- **Body address count:** `1271`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `20`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [abort.md](abort.md) — `abort` at `0x140002C58`
- [terminate.md](terminate.md) — `terminate` at `0x140005350`
- [_CxxThrowException.md](_CxxThrowException.md) — `_CxxThrowException` at `0x140005D1C`
- [__FrameHandler4__ExecutionInCatch.md](__FrameHandler4__ExecutionInCatch.md) — `ExecutionInCatch` at `0x140006018`
- [__FrameHandler4__GetRangeOfTrysToCheck.md](__FrameHandler4__GetRangeOfTrysToCheck.md) — `GetRangeOfTrysToCheck` at `0x1400062E8`
- [_GetThrowImageBase.md](_GetThrowImageBase.md) — `_GetThrowImageBase` at `0x1400068E0`
- [_SetThrowImageBase.md](_SetThrowImageBase.md) — `_SetThrowImageBase` at `0x14000690C`
- [__DestructExceptionObject.md](__DestructExceptionObject.md) — `__DestructExceptionObject` at `0x140006E28`
- [vcrt__getptd.md](vcrt__getptd.md) — `getptd` at `0x140007938`
- [__FrameHandler4__StateFromControlPc.md](__FrameHandler4__StateFromControlPc.md) — `StateFromControlPc` at `0x140007AB8`
- [CatchIt___FrameHandler4.md](CatchIt___FrameHandler4.md) — `CatchIt___FrameHandler4` at `0x140008274`
- [FindHandlerForForeignException___FrameHandler4.md](FindHandlerForForeignException___FrameHandler4.md) — `FindHandlerForForeignException___FrameHandler4` at `0x140008F38`
- [TypeMatchHelper___FrameHandler4.md](TypeMatchHelper___FrameHandler4.md) — `TypeMatchHelper___FrameHandler4` at `0x140009368`
- [FH4__HandlerMap4__HandlerMap4.md](FH4__HandlerMap4__HandlerMap4.md) — `HandlerMap4` at `0x1400099DC`
- [FH4__TryBlockMap4__TryBlockMap4.md](FH4__TryBlockMap4__TryBlockMap4.md) — `TryBlockMap4` at `0x140009A58`
- [std__bad__exception__exception__140009B6C.md](std__bad__exception__exception__140009B6C.md) — `exception_` at `0x140009B6C`
- [FH4__HandlerMap4__DecompHandler.md](FH4__HandlerMap4__DecompHandler.md) — `DecompHandler` at `0x14000A098`
- [IsInExceptionSpec.md](IsInExceptionSpec.md) — `IsInExceptionSpec` at `0x14000A804`
- [Is_bad_exception_allowed.md](Is_bad_exception_allowed.md) — `Is_bad_exception_allowed` at `0x14000A8F4`
- [__security_check_cookie.md](__security_check_cookie.md) — `__security_check_cookie` at `0x14000D790`

### Calling functions

- [__InternalCxxFrameHandler___FrameHandler4.md](__InternalCxxFrameHandler___FrameHandler4.md) — `__InternalCxxFrameHandler___FrameHandler4` at `0x1400096E4`

</details>

## Low p-code

- **Original instructions:** `311`
- **P-code instructions (operations):** `1536`

<details>
<summary>Expand low p-code</summary>

### `0x140008820` `PUSH RBP`

```text
unique_4F900:8 = COPY(RBP)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140008822` `PUSH RBX`

```text
unique_4F900:8 = COPY(RBX)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140008823` `PUSH RSI`

```text
unique_4F900:8 = COPY(RSI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140008824` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140008825` `PUSH R12`

```text
unique_4F900:8 = COPY(R12)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140008827` `PUSH R13`

```text
unique_4F900:8 = COPY(R13)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140008829` `PUSH R14`

```text
unique_4F900:8 = COPY(R14)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000882B` `PUSH R15`

```text
unique_4F900:8 = COPY(R15)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000882D` `LEA RBP,[RSP + -0x88]`

```text
unique_A600:8 = INT_ADD(0xFFFFFFFFFFFFFF78:8, RSP)
RBP = COPY(unique_A600:8)
```

### `0x140008835` `SUB RSP,0x188`

```text
CF = INT_LESS(RSP, 0x188:8)
OF = INT_SBORROW(RSP, 0x188:8)
RSP = INT_SUB(RSP, 0x188:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000883C` `MOV RAX,qword ptr [0x1400197e0]`

```text
RAX = COPY(ram[0x1400197E0]:8)
```

### `0x140008843` `XOR RAX,RSP`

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

### `0x140008846` `MOV qword ptr [RBP + 0x70],RAX`

```text
unique_8F00:8 = INT_ADD(RBP, 0x70:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000884A` `MOV R14,qword ptr [RBP + 0xf0]`

```text
unique_9100:8 = INT_ADD(RBP, 0xF0:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
R14 = COPY(unique_23E00:8)
```

### `0x140008851` `MOV R15,RDX`

```text
R15 = COPY(RDX)
```

### `0x140008854` `MOV R12,qword ptr [RBP + 0x108]`

```text
unique_9100:8 = INT_ADD(RBP, 0x108:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
R12 = COPY(unique_23E00:8)
```

### `0x14000885B` `MOV RBX,RCX`

```text
RBX = COPY(RCX)
```

### `0x14000885E` `MOV qword ptr [RSP + 0x78],RDX`

```text
unique_9D00:8 = INT_ADD(0x78:8, RSP)
unique_D500:8 = COPY(RDX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140008863` `MOV RCX,R14`

```text
RCX = COPY(R14)
```

### `0x140008866` `MOV RDX,R9`

```text
RDX = COPY(R9)
```

### `0x140008869` `MOV qword ptr [RBP + -0x60],R12`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFA0:8)
unique_D500:8 = COPY(R12)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000886D` `MOV RSI,R9`

```text
RSI = COPY(R9)
```

### `0x140008870` `MOV byte ptr [RSP + 0x60],0x0`

```text
unique_9D00:8 = INT_ADD(0x60:8, RSP)
unique_D200:1 = COPY(0x0:1)
STORE(ram, unique_9D00:8, unique_D200:1)
```

### `0x140008875` `MOV R13,R8`

```text
R13 = COPY(R8)
```

### `0x140008878` `CALL 0x140007ab8`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000887D:8)
CALL(ram[0x140007AB8]:8)
```

### `0x14000887D` `CMP dword ptr [RSI + 0x48],0x0`

```text
unique_8F00:8 = INT_ADD(RSI, 0x48:8)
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

### `0x140008881` `MOV EDI,EAX`

```text
EDI = COPY(EAX)
RDI = INT_ZEXT(EDI)
```

### `0x140008883` `JZ 0x14000889c`

```text
CBRANCH(ram[0x14000889C]:8, ZF)
```

### `0x140008885` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000888A:8)
CALL(ram[0x140007938]:8)
```

### `0x14000888A` `CMP dword ptr [RAX + 0x78],-0x2`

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

### `0x14000888E` `JNZ 0x140008d15`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140008D15]:8, unique_24F00:1)
```

### `0x140008894` `MOV EDI,dword ptr [RSI + 0x48]`

```text
unique_8F00:8 = INT_ADD(RSI, 0x48:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EDI = COPY(unique_23D00:4)
RDI = INT_ZEXT(EDI)
```

### `0x140008897` `SUB EDI,0x2`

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

### `0x14000889A` `JMP 0x1400088bb`

```text
BRANCH(ram[0x1400088BB]:8)
```

### `0x14000889C` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400088A1:8)
CALL(ram[0x140007938]:8)
```

### `0x1400088A1` `CMP dword ptr [RAX + 0x78],-0x2`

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

### `0x1400088A5` `JZ 0x1400088bb`

```text
CBRANCH(ram[0x1400088BB]:8, ZF)
```

### `0x1400088A7` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400088AC:8)
CALL(ram[0x140007938]:8)
```

### `0x1400088AC` `MOV EDI,dword ptr [RAX + 0x78]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x78:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EDI = COPY(unique_23D00:4)
RDI = INT_ZEXT(EDI)
```

### `0x1400088AF` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400088B4:8)
CALL(ram[0x140007938]:8)
```

### `0x1400088B4` `MOV dword ptr [RAX + 0x78],0xfffffffe`

```text
unique_8F00:8 = INT_ADD(RAX, 0x78:8)
unique_D400:4 = COPY(0xFFFFFFFE:4)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x1400088BB` `CMP EDI,-0x1`

```text
unique_78B00:4 = COPY(EDI)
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

### `0x1400088BE` `JL 0x140008d15`

```text
unique_25A00:1 = INT_NOTEQUAL(OF, SF)
CBRANCH(ram[0x140008D15]:8, unique_25A00:1)
```

### `0x1400088C4` `CMP dword ptr [R14 + 0x8],0x0`

```text
unique_8F00:8 = INT_ADD(R14, 0x8:8)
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

### `0x1400088C9` `LEA R8,[0x140000000]`

```text
R8 = COPY(0x140000000:8)
```

### `0x1400088D0` `JZ 0x1400088fb`

```text
CBRANCH(ram[0x1400088FB]:8, ZF)
```

### `0x1400088D2` `MOVSXD RDX,dword ptr [R14 + 0x8]`

```text
unique_8F00:8 = INT_ADD(R14, 0x8:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RDX = INT_SEXT(unique_23D00:4)
```

### `0x1400088D6` `ADD RDX,qword ptr [RSI + 0x8]`

```text
unique_8F00:8 = INT_ADD(RSI, 0x8:8)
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

### `0x1400088DA` `MOVZX ECX,byte ptr [RDX]`

```text
unique_23B00:1 = LOAD(ram, RDX)
ECX = INT_ZEXT(unique_23B00:1)
RCX = INT_ZEXT(ECX)
```

### `0x1400088DD` `AND ECX,0xf`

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

### `0x1400088E0` `MOVSX RAX,byte ptr [RCX + R8*0x1 + 0x12dc8]`

```text
unique_A700:8 = INT_ADD(0x12DC8:8, RCX)
unique_A800:8 = INT_MULT(R8, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
RAX = INT_SEXT(unique_23B00:1)
```

### `0x1400088E9` `MOV CL,byte ptr [RCX + R8*0x1 + 0x12dd8]`

```text
unique_A700:8 = INT_ADD(0x12DD8:8, RCX)
unique_A800:8 = INT_MULT(R8, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
CL = COPY(unique_23B00:1)
```

### `0x1400088F1` `SUB RDX,RAX`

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

### `0x1400088F4` `MOV EAX,dword ptr [RDX + -0x4]`

```text
unique_8F00:8 = INT_ADD(RDX, 0xFFFFFFFFFFFFFFFC:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x1400088F7` `SHR EAX,CL`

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

### `0x1400088F9` `JMP 0x1400088fd`

```text
BRANCH(ram[0x1400088FD]:8)
```

### `0x1400088FB` `XOR EAX,EAX`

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

### `0x1400088FD` `CMP EDI,EAX`

```text
unique_7A300:4 = COPY(EAX)
CF = INT_LESS(EDI, unique_7A300:4)
OF = INT_SBORROW(EDI, unique_7A300:4)
unique_7A500:4 = INT_SUB(EDI, unique_7A300:4)
SF = INT_SLESS(unique_7A500:4, 0x0:4)
ZF = INT_EQUAL(unique_7A500:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A500:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400088FF` `JGE 0x140008d15`

```text
unique_25C00:1 = INT_EQUAL(OF, SF)
CBRANCH(ram[0x140008D15]:8, unique_25C00:1)
```

### `0x140008905` `CMP dword ptr [RBX],0xe06d7363`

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

### `0x14000890B` `JNZ 0x1400089d5`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x1400089D5]:8, unique_24F00:1)
```

### `0x140008911` `CMP dword ptr [RBX + 0x18],0x4`

```text
unique_8F00:8 = INT_ADD(RBX, 0x18:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
unique_78B00:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_78B00:4, 0x4:4)
OF = INT_SBORROW(unique_78B00:4, 0x4:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x4:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140008915` `JNZ 0x1400089d5`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x1400089D5]:8, unique_24F00:1)
```

### `0x14000891B` `MOV EAX,dword ptr [RBX + 0x20]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x20:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000891E` `SUB EAX,0x19930520`

```text
CF = INT_LESS(EAX, 0x19930520:4)
OF = INT_SBORROW(EAX, 0x19930520:4)
EAX = INT_SUB(EAX, 0x19930520:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140008923` `CMP EAX,0x2`

```text
unique_78B00:4 = COPY(EAX)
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

### `0x140008926` `JA 0x1400089d5`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x1400089D5]:8, unique_25400:1)
```

### `0x14000892C` `CMP qword ptr [RBX + 0x30],0x0`

```text
unique_8F00:8 = INT_ADD(RBX, 0x30:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
unique_78E00:8 = COPY(unique_23E00:8)
CF = INT_LESS(unique_78E00:8, 0x0:8)
OF = INT_SBORROW(unique_78E00:8, 0x0:8)
unique_79000:8 = INT_SUB(unique_78E00:8, 0x0:8)
SF = INT_SLESS(unique_79000:8, 0x0:8)
ZF = INT_EQUAL(unique_79000:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79000:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140008931` `JNZ 0x1400089d5`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x1400089D5]:8, unique_24F00:1)
```

### `0x140008937` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000893C:8)
CALL(ram[0x140007938]:8)
```

### `0x14000893C` `CMP qword ptr [RAX + 0x20],0x0`

```text
unique_8F00:8 = INT_ADD(RAX, 0x20:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
unique_78E00:8 = COPY(unique_23E00:8)
CF = INT_LESS(unique_78E00:8, 0x0:8)
OF = INT_SBORROW(unique_78E00:8, 0x0:8)
unique_79000:8 = INT_SUB(unique_78E00:8, 0x0:8)
SF = INT_SLESS(unique_79000:8, 0x0:8)
ZF = INT_EQUAL(unique_79000:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79000:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140008941` `JZ 0x140008cb3`

```text
CBRANCH(ram[0x140008CB3]:8, ZF)
```

### `0x140008947` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000894C:8)
CALL(ram[0x140007938]:8)
```

### `0x14000894C` `MOV RBX,qword ptr [RAX + 0x20]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x20:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RBX = COPY(unique_23E00:8)
```

### `0x140008950` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140008955:8)
CALL(ram[0x140007938]:8)
```

### `0x140008955` `MOV RCX,qword ptr [RBX + 0x38]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x38:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x140008959` `MOV byte ptr [RSP + 0x60],0x1`

```text
unique_9D00:8 = INT_ADD(0x60:8, RSP)
unique_D200:1 = COPY(0x1:1)
STORE(ram, unique_9D00:8, unique_D200:1)
```

### `0x14000895E` `MOV R13,qword ptr [RAX + 0x28]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x28:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
R13 = COPY(unique_23E00:8)
```

### `0x140008962` `CALL 0x14000690c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140008967:8)
CALL(ram[0x14000690C]:8)
```

### `0x140008967` `CMP dword ptr [RBX],0xe06d7363`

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

### `0x14000896D` `JNZ 0x14000898d`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000898D]:8, unique_24F00:1)
```

### `0x14000896F` `CMP dword ptr [RBX + 0x18],0x4`

```text
unique_8F00:8 = INT_ADD(RBX, 0x18:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
unique_78B00:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_78B00:4, 0x4:4)
OF = INT_SBORROW(unique_78B00:4, 0x4:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x4:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140008973` `JNZ 0x14000898d`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000898D]:8, unique_24F00:1)
```

### `0x140008975` `MOV EAX,dword ptr [RBX + 0x20]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x20:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140008978` `SUB EAX,0x19930520`

```text
CF = INT_LESS(EAX, 0x19930520:4)
OF = INT_SBORROW(EAX, 0x19930520:4)
EAX = INT_SUB(EAX, 0x19930520:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000897D` `CMP EAX,0x2`

```text
unique_78B00:4 = COPY(EAX)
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

### `0x140008980` `JA 0x14000898d`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x14000898D]:8, unique_25400:1)
```

### `0x140008982` `CMP qword ptr [RBX + 0x30],0x0`

```text
unique_8F00:8 = INT_ADD(RBX, 0x30:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
unique_78E00:8 = COPY(unique_23E00:8)
CF = INT_LESS(unique_78E00:8, 0x0:8)
OF = INT_SBORROW(unique_78E00:8, 0x0:8)
unique_79000:8 = INT_SUB(unique_78E00:8, 0x0:8)
SF = INT_SLESS(unique_79000:8, 0x0:8)
ZF = INT_EQUAL(unique_79000:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79000:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140008987` `JZ 0x140008d15`

```text
CBRANCH(ram[0x140008D15]:8, ZF)
```

### `0x14000898D` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140008992:8)
CALL(ram[0x140007938]:8)
```

### `0x140008992` `CMP qword ptr [RAX + 0x38],0x0`

```text
unique_8F00:8 = INT_ADD(RAX, 0x38:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
unique_78E00:8 = COPY(unique_23E00:8)
CF = INT_LESS(unique_78E00:8, 0x0:8)
OF = INT_SBORROW(unique_78E00:8, 0x0:8)
unique_79000:8 = INT_SUB(unique_78E00:8, 0x0:8)
SF = INT_SLESS(unique_79000:8, 0x0:8)
ZF = INT_EQUAL(unique_79000:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79000:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140008997` `JZ 0x1400089d5`

```text
CBRANCH(ram[0x1400089D5]:8, ZF)
```

### `0x140008999` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000899E:8)
CALL(ram[0x140007938]:8)
```

### `0x14000899E` `MOV R15,qword ptr [RAX + 0x38]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x38:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
R15 = COPY(unique_23E00:8)
```

### `0x1400089A2` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400089A7:8)
CALL(ram[0x140007938]:8)
```

### `0x1400089A7` `MOV RDX,R15`

```text
RDX = COPY(R15)
```

### `0x1400089AA` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x1400089AD` `AND qword ptr [RAX + 0x38],0x0`

```text
unique_8F00:8 = INT_ADD(RAX, 0x38:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D500:8 = LOAD(ram, unique_8F00:8)
unique_D500:8 = INT_AND(unique_D500:8, 0x0:8)
STORE(ram, unique_8F00:8, unique_D500:8)
unique_D500:8 = LOAD(ram, unique_8F00:8)
SF = INT_SLESS(unique_D500:8, 0x0:8)
unique_D500:8 = LOAD(ram, unique_8F00:8)
ZF = INT_EQUAL(unique_D500:8, 0x0:8)
unique_D500:8 = LOAD(ram, unique_8F00:8)
unique_58300:8 = INT_AND(unique_D500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400089B2` `CALL 0x14000a804`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400089B7:8)
CALL(ram[0x14000A804]:8)
```

### `0x1400089B7` `TEST AL,AL`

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

### `0x1400089B9` `JNZ 0x1400089d0`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x1400089D0]:8, unique_24F00:1)
```

### `0x1400089BB` `MOV RCX,R15`

```text
RCX = COPY(R15)
```

### `0x1400089BE` `CALL 0x14000a8f4`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400089C3:8)
CALL(ram[0x14000A8F4]:8)
```

### `0x1400089C3` `TEST AL,AL`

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

### `0x1400089C5` `JZ 0x140008cf7`

```text
CBRANCH(ram[0x140008CF7]:8, ZF)
```

### `0x1400089CB` `JMP 0x140008cd3`

```text
BRANCH(ram[0x140008CD3]:8)
```

### `0x1400089D0` `MOV R15,qword ptr [RSP + 0x78]`

```text
unique_9D00:8 = INT_ADD(0x78:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
R15 = COPY(unique_23E00:8)
```

### `0x1400089D5` `MOV R8,qword ptr [RSI + 0x8]`

```text
unique_8F00:8 = INT_ADD(RSI, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
R8 = COPY(unique_23E00:8)
```

### `0x1400089D9` `LEA RCX,[RBP + -0x10]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFF0:8)
RCX = COPY(unique_8F00:8)
```

### `0x1400089DD` `MOV RDX,R14`

```text
RDX = COPY(R14)
```

### `0x1400089E0` `CALL 0x140009a58`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400089E5:8)
CALL(ram[0x140009A58]:8)
```

### `0x1400089E5` `CMP dword ptr [RBX],0xe06d7363`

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

### `0x1400089EB` `JNZ 0x140008c6b`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140008C6B]:8, unique_24F00:1)
```

### `0x1400089F1` `CMP dword ptr [RBX + 0x18],0x4`

```text
unique_8F00:8 = INT_ADD(RBX, 0x18:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
unique_78B00:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_78B00:4, 0x4:4)
OF = INT_SBORROW(unique_78B00:4, 0x4:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x4:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400089F5` `JNZ 0x140008c6b`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140008C6B]:8, unique_24F00:1)
```

### `0x1400089FB` `MOV EAX,dword ptr [RBX + 0x20]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x20:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x1400089FE` `SUB EAX,0x19930520`

```text
CF = INT_LESS(EAX, 0x19930520:4)
OF = INT_SBORROW(EAX, 0x19930520:4)
EAX = INT_SUB(EAX, 0x19930520:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140008A03` `CMP EAX,0x2`

```text
unique_78B00:4 = COPY(EAX)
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

### `0x140008A06` `JA 0x140008c6b`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x140008C6B]:8, unique_25400:1)
```

### `0x140008A0C` `CMP dword ptr [RBP + -0x10],0x0`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFF0:8)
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

### `0x140008A10` `JBE 0x140008c50`

```text
unique_25100:1 = BOOL_OR(CF, ZF)
CBRANCH(ram[0x140008C50]:8, unique_25100:1)
```

### `0x140008A16` `MOV EAX,dword ptr [RBP + 0x100]`

```text
unique_9100:8 = INT_ADD(RBP, 0x100:8)
unique_23D00:4 = LOAD(ram, unique_9100:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140008A1C` `LEA RDX,[RBP + -0x10]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFF0:8)
RDX = COPY(unique_8F00:8)
```

### `0x140008A20` `MOV dword ptr [RSP + 0x28],EAX`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140008A24` `LEA RCX,[RBP + -0x58]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFA8:8)
RCX = COPY(unique_8F00:8)
```

### `0x140008A28` `MOV R9,RSI`

```text
R9 = COPY(RSI)
```

### `0x140008A2B` `MOV qword ptr [RSP + 0x20],R14`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(R14)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140008A30` `MOV R8D,EDI`

```text
R8D = COPY(EDI)
R8 = INT_ZEXT(R8D)
```

### `0x140008A33` `CALL 0x1400062e8`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140008A38:8)
CALL(ram[0x1400062E8]:8)
```

### `0x140008A38` `MOVUPS XMM0, xmmword ptr [RBP + -0x58]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFA8:8)
unique_D700:16 = LOAD(ram, unique_8F00:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM0_Da = COPY(unique_10F400:4)
XMM0_Db = COPY(unique_10F404:4)
XMM0_Dc = COPY(unique_10F408:4)
XMM0_Dd = COPY(unique_10F40C:4)
```

### `0x140008A3C` `MOVDQU xmmword ptr [RBP + -0x78], XMM0`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFF88:8)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x140008A41` `PSRLDQ XMM0, 0x8`

```text
unique_160600:4 = INT_MULT(0x8:4, 0x8:4)
XMM0 = INT_RIGHT(XMM0, unique_160600:4)
```

### `0x140008A46` `MOVD EAX, XMM0`

```text
EAX = SUBPIECE(XMM0, 0x0:4)
RAX = INT_ZEXT(EAX)
```

### `0x140008A4A` `CMP EAX,dword ptr [RBP + -0x40]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFC0:8)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_7A600:4 = COPY(unique_D400:4)
CF = INT_LESS(EAX, unique_7A600:4)
OF = INT_SBORROW(EAX, unique_7A600:4)
unique_7A800:4 = INT_SUB(EAX, unique_7A600:4)
SF = INT_SLESS(unique_7A800:4, 0x0:4)
ZF = INT_EQUAL(unique_7A800:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A800:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140008A4D` `JNC 0x140008c50`

```text
unique_24D00:1 = BOOL_NEGATE(CF)
CBRANCH(ram[0x140008C50]:8, unique_24D00:1)
```

### `0x140008A53` `MOV R15,qword ptr [RBP + -0x58]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFA8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
R15 = COPY(unique_23E00:8)
```

### `0x140008A57` `MOV EAX,dword ptr [RBP + -0x70]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFF90:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140008A5A` `MOV qword ptr [RBP + -0x80],R15`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFF80:8)
unique_D500:8 = COPY(R15)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140008A5E` `MOV dword ptr [RSP + 0x68],EAX`

```text
unique_9D00:8 = INT_ADD(0x68:8, RSP)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140008A62` `MOVUPS XMM0, xmmword ptr [R15 + 0x18]`

```text
unique_8F00:8 = INT_ADD(R15, 0x18:8)
unique_D700:16 = LOAD(ram, unique_8F00:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM0_Da = COPY(unique_10F400:4)
XMM0_Db = COPY(unique_10F404:4)
XMM0_Dc = COPY(unique_10F408:4)
XMM0_Dd = COPY(unique_10F40C:4)
```

### `0x140008A67` `MOVQ RAX, XMM0`

```text
RAX = SUBPIECE(XMM0, 0x0:4)
```

### `0x140008A6C` `MOVUPS xmmword ptr [RBP + -0x78], XMM0`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFF88:8)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x140008A70` `CMP EAX,EDI`

```text
unique_7A300:4 = COPY(EDI)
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

### `0x140008A72` `JG 0x140008bab`

```text
unique_26000:1 = BOOL_NEGATE(ZF)
unique_26100:1 = INT_EQUAL(OF, SF)
unique_26300:1 = BOOL_AND(unique_26000:1, unique_26100:1)
CBRANCH(ram[0x140008BAB]:8, unique_26300:1)
```

### `0x140008A78` `SHR RAX,0x20`

```text
unique_CF800:4 = INT_AND(0x20:4, 0x3F:4)
unique_CF900:8 = COPY(RAX)
RAX = INT_RIGHT(RAX, unique_CF800:4)
unique_5BE00:1 = INT_EQUAL(unique_CF800:4, 0x0:4)
unique_5BF00:4 = INT_SUB(unique_CF800:4, 0x1:4)
unique_5C000:8 = INT_RIGHT(unique_CF900:8, unique_5BF00:4)
unique_5C100:8 = INT_AND(unique_5C000:8, 0x1:8)
unique_5C200:1 = INT_NOTEQUAL(unique_5C100:8, 0x0:8)
unique_0:1 = COPY(unique_5BE00:1)
unique_100:1 = INT_MULT(unique_0:1, CF)
unique_200:1 = BOOL_NEGATE(unique_5BE00:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5C200:1)
CF = INT_OR(unique_100:1, unique_400:1)
unique_5C300:1 = INT_EQUAL(unique_CF800:4, 0x1:4)
unique_5C400:1 = INT_SLESS(unique_CF900:8, 0x0:8)
unique_0:1 = COPY(unique_5C300:1)
unique_100:1 = INT_MULT(unique_0:1, 0x0:1)
unique_200:1 = BOOL_NEGATE(unique_5C300:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5C400:1)
OF = INT_OR(unique_100:1, unique_400:1)
unique_58800:1 = INT_NOTEQUAL(unique_CF800:4, 0x0:4)
unique_58A00:1 = INT_SLESS(RAX, 0x0:8)
unique_58B00:1 = BOOL_NEGATE(unique_58800:1)
unique_58C00:1 = INT_AND(unique_58B00:1, SF)
unique_58D00:1 = INT_AND(unique_58800:1, unique_58A00:1)
SF = INT_OR(unique_58C00:1, unique_58D00:1)
unique_59000:1 = INT_EQUAL(RAX, 0x0:8)
unique_59100:1 = BOOL_NEGATE(unique_58800:1)
unique_59200:1 = INT_AND(unique_59100:1, ZF)
unique_59300:1 = INT_AND(unique_58800:1, unique_59000:1)
ZF = INT_OR(unique_59200:1, unique_59300:1)
unique_59500:8 = INT_AND(RAX, 0xFF:8)
unique_59600:1 = POPCOUNT(unique_59500:8)
unique_59700:1 = INT_AND(unique_59600:1, 0x1:1)
unique_59900:1 = INT_EQUAL(unique_59700:1, 0x0:1)
unique_59A00:1 = BOOL_NEGATE(unique_58800:1)
unique_59B00:1 = INT_AND(unique_59A00:1, PF)
unique_59C00:1 = INT_AND(unique_58800:1, unique_59900:1)
PF = INT_OR(unique_59B00:1, unique_59C00:1)
```

### `0x140008A7C` `CMP EDI,EAX`

```text
unique_7A300:4 = COPY(EAX)
CF = INT_LESS(EDI, unique_7A300:4)
OF = INT_SBORROW(EDI, unique_7A300:4)
unique_7A500:4 = INT_SUB(EDI, unique_7A300:4)
SF = INT_SLESS(unique_7A500:4, 0x0:4)
ZF = INT_EQUAL(unique_7A500:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A500:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140008A7E` `JG 0x140008bab`

```text
unique_26000:1 = BOOL_NEGATE(ZF)
unique_26100:1 = INT_EQUAL(OF, SF)
unique_26300:1 = BOOL_AND(unique_26000:1, unique_26100:1)
CBRANCH(ram[0x140008BAB]:8, unique_26300:1)
```

### `0x140008A84` `MOV RAX,qword ptr [RSI + 0x10]`

```text
unique_8F00:8 = INT_ADD(RSI, 0x10:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x140008A88` `LEA RDX,[RBP + -0x78]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFF88:8)
RDX = COPY(unique_8F00:8)
```

### `0x140008A8C` `MOV R8,qword ptr [RSI + 0x8]`

```text
unique_8F00:8 = INT_ADD(RSI, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
R8 = COPY(unique_23E00:8)
```

### `0x140008A90` `LEA RCX,[RBP + 0x20]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x20:8)
RCX = COPY(unique_8F00:8)
```

### `0x140008A94` `MOV R9D,dword ptr [RAX]`

```text
unique_23D00:4 = LOAD(ram, RAX)
R9D = COPY(unique_23D00:4)
R9 = INT_ZEXT(R9D)
```

### `0x140008A97` `CALL 0x1400099dc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140008A9C:8)
CALL(ram[0x1400099DC]:8)
```

### `0x140008A9C` `MOV EAX,dword ptr [RBP + 0x20]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x20:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140008A9F` `XOR R12D,R12D`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R12D = INT_XOR(R12D, R12D)
R12 = INT_ZEXT(R12D)
SF = INT_SLESS(R12D, 0x0:4)
ZF = INT_EQUAL(R12D, 0x0:4)
unique_58300:4 = INT_AND(R12D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140008AA2` `MOV dword ptr [RSP + 0x64],R12D`

```text
unique_9D00:8 = INT_ADD(0x64:8, RSP)
unique_D400:4 = COPY(R12D)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140008AA7` `MOV dword ptr [RSP + 0x6c],EAX`

```text
unique_9D00:8 = INT_ADD(0x6C:8, RSP)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140008AAB` `TEST EAX,EAX`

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

### `0x140008AAD` `JZ 0x140008bab`

```text
CBRANCH(ram[0x140008BAB]:8, ZF)
```

### `0x140008AB3` `MOVUPS XMM0, xmmword ptr [RBP + 0x38]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x38:8)
unique_D700:16 = LOAD(ram, unique_8F00:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM0_Da = COPY(unique_10F400:4)
XMM0_Db = COPY(unique_10F404:4)
XMM0_Dc = COPY(unique_10F408:4)
XMM0_Dd = COPY(unique_10F40C:4)
```

### `0x140008AB7` `MOVUPS XMM1, xmmword ptr [RBP + 0x48]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x48:8)
unique_D700:16 = LOAD(ram, unique_8F00:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM1_Da = COPY(unique_10F400:4)
XMM1_Db = COPY(unique_10F404:4)
XMM1_Dc = COPY(unique_10F408:4)
XMM1_Dd = COPY(unique_10F40C:4)
```

### `0x140008ABB` `MOVUPS xmmword ptr [RBP + -0x38], XMM0`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFC8:8)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x140008ABF` `MOVSD XMM0, qword ptr [RBP + 0x58]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x58:8)
unique_D500:8 = LOAD(ram, unique_8F00:8)
XMM0_Qa = COPY(unique_D500:8)
XMM0_Qb = COPY(0x0:8)
```

### `0x140008AC4` `MOVSD qword ptr [RBP + -0x18], XMM0`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFE8:8)
unique_D500:8 = COPY(XMM0_Qa)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140008AC9` `MOVUPS xmmword ptr [RBP + -0x28], XMM1`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFD8:8)
unique_D700:16 = COPY(XMM1)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x140008ACD` `CALL 0x1400068e0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140008AD2:8)
CALL(ram[0x1400068E0]:8)
```

### `0x140008AD2` `MOV RCX,qword ptr [RBX + 0x30]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x30:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x140008AD6` `ADD RAX,0x4`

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

### `0x140008ADA` `MOVSXD RDX,dword ptr [RCX + 0xc]`

```text
unique_8F00:8 = INT_ADD(RCX, 0xC:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RDX = INT_SEXT(unique_23D00:4)
```

### `0x140008ADE` `ADD RAX,RDX`

```text
CF = INT_CARRY(RAX, RDX)
OF = INT_SCARRY(RAX, RDX)
RAX = INT_ADD(RAX, RDX)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140008AE1` `MOV qword ptr [RSP + 0x70],RAX`

```text
unique_9D00:8 = INT_ADD(0x70:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140008AE6` `CALL 0x1400068e0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140008AEB:8)
CALL(ram[0x1400068E0]:8)
```

### `0x140008AEB` `MOV RCX,qword ptr [RBX + 0x30]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x30:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x140008AEF` `MOVSXD RDX,dword ptr [RCX + 0xc]`

```text
unique_8F00:8 = INT_ADD(RCX, 0xC:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RDX = INT_SEXT(unique_23D00:4)
```

### `0x140008AF3` `MOV R15D,dword ptr [RAX + RDX*0x1]`

```text
unique_9300:8 = INT_MULT(RDX, 0x1:8)
unique_9500:8 = INT_ADD(RAX, unique_9300:8)
unique_23D00:4 = LOAD(ram, unique_9500:8)
R15D = COPY(unique_23D00:4)
R15 = INT_ZEXT(R15D)
```

### `0x140008AF7` `TEST R15D,R15D`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3300:4 = INT_AND(R15D, R15D)
SF = INT_SLESS(unique_D3300:4, 0x0:4)
ZF = INT_EQUAL(unique_D3300:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D3300:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140008AFA` `JLE 0x140008b36`

```text
unique_25D00:1 = INT_NOTEQUAL(OF, SF)
unique_25F00:1 = BOOL_OR(ZF, unique_25D00:1)
CBRANCH(ram[0x140008B36]:8, unique_25F00:1)
```

### `0x140008AFC` `CALL 0x1400068e0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140008B01:8)
CALL(ram[0x1400068E0]:8)
```

### `0x140008B01` `MOV R8,qword ptr [RBX + 0x30]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x30:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
R8 = COPY(unique_23E00:8)
```

### `0x140008B05` `MOV R12,RAX`

```text
R12 = COPY(RAX)
```

### `0x140008B08` `MOV RAX,qword ptr [RSP + 0x70]`

```text
unique_9D00:8 = INT_ADD(0x70:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RAX = COPY(unique_23E00:8)
```

### `0x140008B0D` `MOVSXD RCX,dword ptr [RAX]`

```text
unique_23D00:4 = LOAD(ram, RAX)
RCX = INT_SEXT(unique_23D00:4)
```

### `0x140008B10` `ADD R12,RCX`

```text
CF = INT_CARRY(R12, RCX)
OF = INT_SCARRY(R12, RCX)
R12 = INT_ADD(R12, RCX)
SF = INT_SLESS(R12, 0x0:8)
ZF = INT_EQUAL(R12, 0x0:8)
unique_58300:8 = INT_AND(R12, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140008B13` `LEA RCX,[RBP + -0x38]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFC8:8)
RCX = COPY(unique_8F00:8)
```

### `0x140008B17` `MOV RDX,R12`

```text
RDX = COPY(R12)
```

### `0x140008B1A` `CALL 0x140009368`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140008B1F:8)
CALL(ram[0x140009368]:8)
```

### `0x140008B1F` `TEST EAX,EAX`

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

### `0x140008B21` `JNZ 0x140008b53`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140008B53]:8, unique_24F00:1)
```

### `0x140008B23` `ADD qword ptr [RSP + 0x70],0x4`

```text
unique_9D00:8 = INT_ADD(0x70:8, RSP)
unique_D500:8 = LOAD(ram, unique_9D00:8)
CF = INT_CARRY(unique_D500:8, 0x4:8)
unique_D500:8 = LOAD(ram, unique_9D00:8)
OF = INT_SCARRY(unique_D500:8, 0x4:8)
unique_D500:8 = LOAD(ram, unique_9D00:8)
unique_D500:8 = INT_ADD(unique_D500:8, 0x4:8)
STORE(ram, unique_9D00:8, unique_D500:8)
unique_D500:8 = LOAD(ram, unique_9D00:8)
SF = INT_SLESS(unique_D500:8, 0x0:8)
unique_D500:8 = LOAD(ram, unique_9D00:8)
ZF = INT_EQUAL(unique_D500:8, 0x0:8)
unique_D500:8 = LOAD(ram, unique_9D00:8)
unique_58300:8 = INT_AND(unique_D500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140008B29` `DEC R15D`

```text
OF = INT_SBORROW(R15D, 0x1:4)
R15D = INT_SUB(R15D, 0x1:4)
R15 = INT_ZEXT(R15D)
SF = INT_SLESS(R15D, 0x0:4)
ZF = INT_EQUAL(R15D, 0x0:4)
unique_58300:4 = INT_AND(R15D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140008B2C` `TEST R15D,R15D`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3300:4 = INT_AND(R15D, R15D)
SF = INT_SLESS(unique_D3300:4, 0x0:4)
ZF = INT_EQUAL(unique_D3300:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D3300:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140008B2F` `JG 0x140008afc`

```text
unique_26000:1 = BOOL_NEGATE(ZF)
unique_26100:1 = INT_EQUAL(OF, SF)
unique_26300:1 = BOOL_AND(unique_26000:1, unique_26100:1)
CBRANCH(ram[0x140008AFC]:8, unique_26300:1)
```

### `0x140008B31` `MOV R12D,dword ptr [RSP + 0x64]`

```text
unique_9D00:8 = INT_ADD(0x64:8, RSP)
unique_23D00:4 = LOAD(ram, unique_9D00:8)
R12D = COPY(unique_23D00:4)
R12 = INT_ZEXT(R12D)
```

### `0x140008B36` `LEA RCX,[RBP + 0x20]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x20:8)
RCX = COPY(unique_8F00:8)
```

### `0x140008B3A` `CALL 0x14000a098`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140008B3F:8)
CALL(ram[0x14000A098]:8)
```

### `0x140008B3F` `INC R12D`

```text
OF = INT_SCARRY(R12D, 0x1:4)
R12D = INT_ADD(R12D, 0x1:4)
R12 = INT_ZEXT(R12D)
SF = INT_SLESS(R12D, 0x0:4)
ZF = INT_EQUAL(R12D, 0x0:4)
unique_58300:4 = INT_AND(R12D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140008B42` `MOV dword ptr [RSP + 0x64],R12D`

```text
unique_9D00:8 = INT_ADD(0x64:8, RSP)
unique_D400:4 = COPY(R12D)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140008B47` `CMP R12D,dword ptr [RSP + 0x6c]`

```text
unique_9D00:8 = INT_ADD(0x6C:8, RSP)
unique_D400:4 = LOAD(ram, unique_9D00:8)
unique_7A600:4 = COPY(unique_D400:4)
CF = INT_LESS(R12D, unique_7A600:4)
OF = INT_SBORROW(R12D, unique_7A600:4)
unique_7A800:4 = INT_SUB(R12D, unique_7A600:4)
SF = INT_SLESS(unique_7A800:4, 0x0:4)
ZF = INT_EQUAL(unique_7A800:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A800:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140008B4C` `JZ 0x140008ba7`

```text
CBRANCH(ram[0x140008BA7]:8, ZF)
```

### `0x140008B4E` `JMP 0x140008ab3`

```text
BRANCH(ram[0x140008AB3]:8)
```

### `0x140008B53` `MOV AL,byte ptr [RBP + 0xf8]`

```text
unique_9100:8 = INT_ADD(RBP, 0xF8:8)
unique_23B00:1 = LOAD(ram, unique_9100:8)
AL = COPY(unique_23B00:1)
```

### `0x140008B59` `MOV R9,RSI`

```text
R9 = COPY(RSI)
```

### `0x140008B5C` `MOV RDX,qword ptr [RSP + 0x78]`

```text
unique_9D00:8 = INT_ADD(0x78:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RDX = COPY(unique_23E00:8)
```

### `0x140008B61` `MOV R8,R13`

```text
R8 = COPY(R13)
```

### `0x140008B64` `MOV byte ptr [RSP + 0x58],AL`

```text
unique_9D00:8 = INT_ADD(0x58:8, RSP)
unique_D200:1 = COPY(AL)
STORE(ram, unique_9D00:8, unique_D200:1)
```

### `0x140008B68` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x140008B6B` `MOV AL,byte ptr [RSP + 0x60]`

```text
unique_9D00:8 = INT_ADD(0x60:8, RSP)
unique_23B00:1 = LOAD(ram, unique_9D00:8)
AL = COPY(unique_23B00:1)
```

### `0x140008B6F` `MOV byte ptr [RSP + 0x50],AL`

```text
unique_9D00:8 = INT_ADD(0x50:8, RSP)
unique_D200:1 = COPY(AL)
STORE(ram, unique_9D00:8, unique_D200:1)
```

### `0x140008B73` `MOV RAX,qword ptr [RBP + -0x60]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFA0:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x140008B77` `MOV qword ptr [RSP + 0x48],RAX`

```text
unique_9D00:8 = INT_ADD(0x48:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140008B7C` `MOV EAX,dword ptr [RBP + 0x100]`

```text
unique_9100:8 = INT_ADD(RBP, 0x100:8)
unique_23D00:4 = LOAD(ram, unique_9100:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140008B82` `MOV dword ptr [RSP + 0x40],EAX`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140008B86` `LEA RAX,[RBP + -0x78]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFF88:8)
RAX = COPY(unique_8F00:8)
```

### `0x140008B8A` `MOV qword ptr [RSP + 0x38],RAX`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140008B8F` `LEA RAX,[RBP + -0x38]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFC8:8)
RAX = COPY(unique_8F00:8)
```

### `0x140008B93` `MOV qword ptr [RSP + 0x30],R12`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D500:8 = COPY(R12)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140008B98` `MOV qword ptr [RSP + 0x28],RAX`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140008B9D` `MOV qword ptr [RSP + 0x20],R14`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(R14)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140008BA2` `CALL 0x140008274`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140008BA7:8)
CALL(ram[0x140008274]:8)
```

### `0x140008BA7` `MOV R15,qword ptr [RBP + -0x80]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFF80:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
R15 = COPY(unique_23E00:8)
```

### `0x140008BAB` `MOV R8,qword ptr [R15 + 0x8]`

```text
unique_8F00:8 = INT_ADD(R15, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
R8 = COPY(unique_23E00:8)
```

### `0x140008BAF` `LEA RDX,[0x140000000]`

```text
RDX = COPY(0x140000000:8)
```

### `0x140008BB6` `MOVZX ECX,byte ptr [R8]`

```text
unique_23B00:1 = LOAD(ram, R8)
ECX = INT_ZEXT(unique_23B00:1)
RCX = INT_ZEXT(ECX)
```

### `0x140008BBA` `AND ECX,0xf`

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

### `0x140008BBD` `MOVSX RAX,byte ptr [RCX + RDX*0x1 + 0x12dc8]`

```text
unique_A700:8 = INT_ADD(0x12DC8:8, RCX)
unique_A800:8 = INT_MULT(RDX, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
RAX = INT_SEXT(unique_23B00:1)
```

### `0x140008BC6` `MOV CL,byte ptr [RCX + RDX*0x1 + 0x12dd8]`

```text
unique_A700:8 = INT_ADD(0x12DD8:8, RCX)
unique_A800:8 = INT_MULT(RDX, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
CL = COPY(unique_23B00:1)
```

### `0x140008BCD` `SUB R8,RAX`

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

### `0x140008BD0` `MOV EAX,dword ptr [R8 + -0x4]`

```text
unique_8F00:8 = INT_ADD(R8, 0xFFFFFFFFFFFFFFFC:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140008BD4` `SHR EAX,CL`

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

### `0x140008BD6` `MOV qword ptr [R15 + 0x8],R8`

```text
unique_8F00:8 = INT_ADD(R15, 0x8:8)
unique_D500:8 = COPY(R8)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140008BDA` `MOV dword ptr [R15 + 0x18],EAX`

```text
unique_8F00:8 = INT_ADD(R15, 0x18:8)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x140008BDE` `MOVZX ECX,byte ptr [R8]`

```text
unique_23B00:1 = LOAD(ram, R8)
ECX = INT_ZEXT(unique_23B00:1)
RCX = INT_ZEXT(ECX)
```

### `0x140008BE2` `AND ECX,0xf`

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

### `0x140008BE5` `MOVSX RAX,byte ptr [RCX + RDX*0x1 + 0x12dc8]`

```text
unique_A700:8 = INT_ADD(0x12DC8:8, RCX)
unique_A800:8 = INT_MULT(RDX, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
RAX = INT_SEXT(unique_23B00:1)
```

### `0x140008BEE` `MOV CL,byte ptr [RCX + RDX*0x1 + 0x12dd8]`

```text
unique_A700:8 = INT_ADD(0x12DD8:8, RCX)
unique_A800:8 = INT_MULT(RDX, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
CL = COPY(unique_23B00:1)
```

### `0x140008BF5` `SUB R8,RAX`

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

### `0x140008BF8` `MOV EAX,dword ptr [R8 + -0x4]`

```text
unique_8F00:8 = INT_ADD(R8, 0xFFFFFFFFFFFFFFFC:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140008BFC` `SHR EAX,CL`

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

### `0x140008BFE` `MOV qword ptr [R15 + 0x8],R8`

```text
unique_8F00:8 = INT_ADD(R15, 0x8:8)
unique_D500:8 = COPY(R8)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140008C02` `MOV dword ptr [R15 + 0x1c],EAX`

```text
unique_8F00:8 = INT_ADD(R15, 0x1C:8)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x140008C06` `MOVZX ECX,byte ptr [R8]`

```text
unique_23B00:1 = LOAD(ram, R8)
ECX = INT_ZEXT(unique_23B00:1)
RCX = INT_ZEXT(ECX)
```

### `0x140008C0A` `AND ECX,0xf`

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

### `0x140008C0D` `MOVSX RAX,byte ptr [RCX + RDX*0x1 + 0x12dc8]`

```text
unique_A700:8 = INT_ADD(0x12DC8:8, RCX)
unique_A800:8 = INT_MULT(RDX, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
RAX = INT_SEXT(unique_23B00:1)
```

### `0x140008C16` `MOV CL,byte ptr [RCX + RDX*0x1 + 0x12dd8]`

```text
unique_A700:8 = INT_ADD(0x12DD8:8, RCX)
unique_A800:8 = INT_MULT(RDX, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
CL = COPY(unique_23B00:1)
```

### `0x140008C1D` `SUB R8,RAX`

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

### `0x140008C20` `MOV EAX,dword ptr [R8 + -0x4]`

```text
unique_8F00:8 = INT_ADD(R8, 0xFFFFFFFFFFFFFFFC:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140008C24` `SHR EAX,CL`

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

### `0x140008C26` `MOV ECX,dword ptr [RSP + 0x68]`

```text
unique_9D00:8 = INT_ADD(0x68:8, RSP)
unique_23D00:4 = LOAD(ram, unique_9D00:8)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x140008C2A` `MOV dword ptr [R15 + 0x20],EAX`

```text
unique_8F00:8 = INT_ADD(R15, 0x20:8)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x140008C2E` `INC ECX`

```text
OF = INT_SCARRY(ECX, 0x1:4)
ECX = INT_ADD(ECX, 0x1:4)
RCX = INT_ZEXT(ECX)
SF = INT_SLESS(ECX, 0x0:4)
ZF = INT_EQUAL(ECX, 0x0:4)
unique_58300:4 = INT_AND(ECX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140008C30` `MOV qword ptr [R15 + 0x8],R8`

```text
unique_8F00:8 = INT_ADD(R15, 0x8:8)
unique_D500:8 = COPY(R8)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140008C34` `LEA RAX,[R8 + 0x4]`

```text
unique_8F00:8 = INT_ADD(R8, 0x4:8)
RAX = COPY(unique_8F00:8)
```

### `0x140008C38` `MOV EDX,dword ptr [R8]`

```text
unique_23D00:4 = LOAD(ram, R8)
EDX = COPY(unique_23D00:4)
RDX = INT_ZEXT(EDX)
```

### `0x140008C3B` `MOV qword ptr [R15 + 0x8],RAX`

```text
unique_8F00:8 = INT_ADD(R15, 0x8:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140008C3F` `MOV dword ptr [R15 + 0x24],EDX`

```text
unique_8F00:8 = INT_ADD(R15, 0x24:8)
unique_D400:4 = COPY(EDX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x140008C43` `MOV dword ptr [RSP + 0x68],ECX`

```text
unique_9D00:8 = INT_ADD(0x68:8, RSP)
unique_D400:4 = COPY(ECX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140008C47` `CMP ECX,dword ptr [RBP + -0x40]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFC0:8)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_7A600:4 = COPY(unique_D400:4)
CF = INT_LESS(ECX, unique_7A600:4)
OF = INT_SBORROW(ECX, unique_7A600:4)
unique_7A800:4 = INT_SUB(ECX, unique_7A600:4)
SF = INT_SLESS(unique_7A800:4, 0x0:4)
ZF = INT_EQUAL(unique_7A800:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A800:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140008C4A` `JC 0x140008a62`

```text
CBRANCH(ram[0x140008A62]:8, CF)
```

### `0x140008C50` `TEST byte ptr [R14],0x40`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_23B00:1 = LOAD(ram, R14)
unique_D2700:1 = INT_AND(unique_23B00:1, 0x40:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140008C54` `JZ 0x140008ca7`

```text
CBRANCH(ram[0x140008CA7]:8, ZF)
```

### `0x140008C56` `MOV RDX,R14`

```text
RDX = COPY(R14)
```

### `0x140008C59` `MOV RCX,RSI`

```text
RCX = COPY(RSI)
```

### `0x140008C5C` `CALL 0x140006018`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140008C61:8)
CALL(ram[0x140006018]:8)
```

### `0x140008C61` `TEST AL,AL`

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

### `0x140008C63` `JZ 0x140008cfd`

```text
CBRANCH(ram[0x140008CFD]:8, ZF)
```

### `0x140008C69` `JMP 0x140008ca7`

```text
BRANCH(ram[0x140008CA7]:8)
```

### `0x140008C6B` `CMP dword ptr [RBP + -0x10],0x0`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFF0:8)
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

### `0x140008C6F` `JBE 0x140008ca7`

```text
unique_25100:1 = BOOL_OR(CF, ZF)
CBRANCH(ram[0x140008CA7]:8, unique_25100:1)
```

### `0x140008C71` `CMP byte ptr [RBP + 0xf8],0x0`

```text
unique_9100:8 = INT_ADD(RBP, 0xF8:8)
unique_23B00:1 = LOAD(ram, unique_9100:8)
unique_77C00:1 = COPY(unique_23B00:1)
CF = INT_LESS(unique_77C00:1, 0x0:1)
OF = INT_SBORROW(unique_77C00:1, 0x0:1)
unique_77E00:1 = INT_SUB(unique_77C00:1, 0x0:1)
SF = INT_SLESS(unique_77E00:1, 0x0:1)
ZF = INT_EQUAL(unique_77E00:1, 0x0:1)
unique_58300:1 = INT_AND(unique_77E00:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140008C78` `JNZ 0x140008d15`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140008D15]:8, unique_24F00:1)
```

### `0x140008C7E` `MOV EAX,dword ptr [RBP + 0x100]`

```text
unique_9100:8 = INT_ADD(RBP, 0x100:8)
unique_23D00:4 = LOAD(ram, unique_9100:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140008C84` `MOV R9,RSI`

```text
R9 = COPY(RSI)
```

### `0x140008C87` `MOV qword ptr [RSP + 0x38],R12`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_D500:8 = COPY(R12)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140008C8C` `MOV R8,R13`

```text
R8 = COPY(R13)
```

### `0x140008C8F` `MOV dword ptr [RSP + 0x30],EAX`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140008C93` `MOV RDX,R15`

```text
RDX = COPY(R15)
```

### `0x140008C96` `MOV dword ptr [RSP + 0x28],EDI`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D400:4 = COPY(EDI)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140008C9A` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x140008C9D` `MOV qword ptr [RSP + 0x20],R14`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(R14)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140008CA2` `CALL 0x140008f38`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140008CA7:8)
CALL(ram[0x140008F38]:8)
```

### `0x140008CA7` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140008CAC:8)
CALL(ram[0x140007938]:8)
```

### `0x140008CAC` `CMP qword ptr [RAX + 0x38],0x0`

```text
unique_8F00:8 = INT_ADD(RAX, 0x38:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
unique_78E00:8 = COPY(unique_23E00:8)
CF = INT_LESS(unique_78E00:8, 0x0:8)
OF = INT_SBORROW(unique_78E00:8, 0x0:8)
unique_79000:8 = INT_SUB(unique_78E00:8, 0x0:8)
SF = INT_SLESS(unique_79000:8, 0x0:8)
ZF = INT_EQUAL(unique_79000:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79000:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140008CB1` `JNZ 0x140008d15`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140008D15]:8, unique_24F00:1)
```

### `0x140008CB3` `MOV RCX,qword ptr [RBP + 0x70]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x70:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x140008CB7` `XOR RCX,RSP`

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

### `0x140008CBA` `CALL 0x14000d790`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140008CBF:8)
CALL(ram[0x14000D790]:8)
```

### `0x140008CBF` `ADD RSP,0x188`

```text
CF = INT_CARRY(RSP, 0x188:8)
OF = INT_SCARRY(RSP, 0x188:8)
RSP = INT_ADD(RSP, 0x188:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140008CC6` `POP R15`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R15 = COPY(unique_A7200:8)
```

### `0x140008CC8` `POP R14`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R14 = COPY(unique_A7200:8)
```

### `0x140008CCA` `POP R13`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R13 = COPY(unique_A7200:8)
```

### `0x140008CCC` `POP R12`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R12 = COPY(unique_A7200:8)
```

### `0x140008CCE` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x140008CCF` `POP RSI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RSI = COPY(unique_A7200:8)
```

### `0x140008CD0` `POP RBX`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBX = COPY(unique_A7200:8)
```

### `0x140008CD1` `POP RBP`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBP = COPY(unique_A7200:8)
```

### `0x140008CD2` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x140008CD3` `MOV DL,0x1`

```text
DL = COPY(0x1:1)
```

### `0x140008CD5` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x140008CD8` `CALL 0x140006e28`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140008CDD:8)
CALL(ram[0x140006E28]:8)
```

### `0x140008CDD` `LEA RCX,[RBP + -0x78]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFF88:8)
RCX = COPY(unique_8F00:8)
```

### `0x140008CE1` `CALL 0x140009b6c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140008CE6:8)
CALL(ram[0x140009B6C]:8)
```

### `0x140008CE6` `LEA RDX,[0x1400178d0]`

```text
RDX = COPY(0x1400178D0:8)
```

### `0x140008CED` `LEA RCX,[RBP + -0x78]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFF88:8)
RCX = COPY(unique_8F00:8)
```

### `0x140008CF1` `CALL 0x140005d1c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140008CF6:8)
CALL(ram[0x140005D1C]:8)
```

### `0x140008CF7` `CALL 0x140005350`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140008CFC:8)
CALL(ram[0x140005350]:8)
```

### `0x140008CFD` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140008D02:8)
CALL(ram[0x140007938]:8)
```

### `0x140008D02` `MOV qword ptr [RAX + 0x20],RBX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x20:8)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140008D06` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140008D0B:8)
CALL(ram[0x140007938]:8)
```

### `0x140008D0B` `MOV qword ptr [RAX + 0x28],R13`

```text
unique_8F00:8 = INT_ADD(RAX, 0x28:8)
unique_D500:8 = COPY(R13)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140008D0F` `CALL 0x140005350`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140008D14:8)
CALL(ram[0x140005350]:8)
```

### `0x140008D15` `CALL 0x140002c58`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140008D1A:8)
CALL(ram[0x140002C58]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_7` | [`int4`](types/int4.md) |
| Parameter `param_3` | `PdbFunctionType_4364` |
| Parameter `param_1` | `PdbFunctionType_7579` |
| Parameter `param_4` | `PdbFunctionType_8495` |
| Parameter `param_5` | `PdbFunctionType_8899` |
| Parameter `param_2`<br>Parameter `param_8` | `PdbSimplePointer_6` |
| Parameter `param_6` | [`uint1`](types/uint1.md) |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_140008820/FUN_140008820.h"
#include "types/builtins.h"
#include "types/pdb/FH4/FH4.h"
#include "types/pdb/_global/_global.h"
#include "types/pdb/vcrt/vcrt.h"
#include "functions/FUN_140002C58/FUN_140002C58.h"
#include "functions/FUN_140005350/FUN_140005350.h"
#include "functions/FUN_140005D1C/FUN_140005D1C.h"
#include "functions/FUN_140006018/FUN_140006018.h"
#include "functions/FUN_1400062E8/FUN_1400062E8.h"
#include "functions/FUN_1400068E0/FUN_1400068E0.h"
#include "functions/FUN_14000690C/FUN_14000690C.h"
#include "functions/FUN_140006E28/FUN_140006E28.h"
#include "functions/FUN_140007938/FUN_140007938.h"
#include "functions/FUN_140007AB8/FUN_140007AB8.h"
#include "functions/FUN_140008274/FUN_140008274.h"
#include "functions/FUN_140008F38/FUN_140008F38.h"
#include "functions/FUN_140009368/FUN_140009368.h"
#include "functions/FUN_1400099DC/FUN_1400099DC.h"
#include "functions/FUN_140009A58/FUN_140009A58.h"
#include "functions/FUN_140009B6C/FUN_140009B6C.h"
#include "functions/FUN_14000A098/FUN_14000A098.h"
#include "functions/FUN_14000A804/FUN_14000A804.h"
#include "functions/FUN_14000A8F4/FUN_14000A8F4.h"
#include "functions/FUN_14000D790/FUN_14000D790.h"
#include "globals/data/_global/default.h"
#include "globals/rdata/FH4/default.h"


/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */

void_t __cdecl FindHandler___FrameHandler4(::EHExceptionRecord_* param_1, uint8* param_2, ::_CONTEXT* param_3, ::_xDISPATCHER_CONTEXT* param_4, ::FH4::FuncInfo4* param_5, uint1 param_6, int4 param_7, uint8* param_8)

{
  uint1 uVar1;
  bool bVar2;
  int4 iVar3;
  uint4 uVar4;
  int4 iVar5;
  vcrt::ptd* pvVar6;
  uint8 uVar7;
  int4 *piVar8;
  uint1 *puVar9;
  uint1 *puVar10;
  int4 iVar11;
  int4 iVar12;
  undefined4 xVar13;
  _s_ESTypeList* p_Var14;
  int8 iVar15;
  undefined1 axStackY_1c8 [32];
  uint1 local_168;
  uint4 local_164;
  uint4 local_160;
  std::bad::exception_ local_140;
  uint8* local_128;
  std::pair_FH4_TryBlockMap4_iterator_FH4_TryBlockMap4_iterator sStack_120;
  FH4::HandlerType4 FStack_100;
  FH4::TryBlockMap4_ local_d8;
  FH4::HandlerMap4_ FStack_a8;
  uint8 local_58;

  local_58 = recode_global___security_cookie ^ reinterpret_cast<uint8>(axStackY_1c8);
  local_128 = param_8;
  local_168 = 0;
  iVar3 = __FrameHandler4::StateFromControlPc(param_5,param_4);
  if (param_4->ScopeIndex == 0) {
    pvVar6 = vcrt::getptd();
    if (pvVar6->_CatchStateInParent != -2) {
      pvVar6 = vcrt::getptd();
      iVar3 = pvVar6->_CatchStateInParent;
      pvVar6 = vcrt::getptd();
      pvVar6->_CatchStateInParent = -2;
    }
  }
  else {
    pvVar6 = vcrt::getptd();
    if (pvVar6->_CatchStateInParent != -2) goto code_r0x000140008d15;
    iVar3 = param_4->ScopeIndex - 2;
  }
  if (-2 < iVar3) {
    if (param_5->dispUnwindMap == 0) {
      uVar4 = 0;
    }
    else {
      puVar9 = (uint1 *)((int8)param_5->dispUnwindMap + param_4->ImageBase);
      uVar7 = (uint8)((uint4)*puVar9 & 0xf);
      uVar4 = *(uint4 *)(puVar9 + (-4 - (int8)*(char *)(uVar7 + 0x140012dc8))) >>
              (*(uint1 *)(uVar7 + 0x140012dd8) & 0x1f);
    }
    if (iVar3 < (int4)uVar4) {
      if ((((param_1->ExceptionCode == 0xe06d7363) && (param_1->NumberParameters == 4)) &&
          ((param_1->params).magicNumber + 0xe66cfae0 < 3)) && ((param_1->params).pThrowInfo == 0))
      {
        pvVar6 = vcrt::getptd();
        if (pvVar6->_curexception == 0) {
          return;
        }
        pvVar6 = vcrt::getptd();
        param_1 = static_cast<EHExceptionRecord_*>(pvVar6->_curexception);
        pvVar6 = vcrt::getptd();
        local_168 = 1;
        param_3 = static_cast<_CONTEXT*>(pvVar6->_curcontext);
        _SetThrowImageBase((uint8)(param_1->params).pThrowImageBase);
        if (((param_1->ExceptionCode == 0xe06d7363) && (param_1->NumberParameters == 4)) &&
           (((param_1->params).magicNumber + 0xe66cfae0 < 3 && ((param_1->params).pThrowInfo == 0)))
           ) goto code_r0x000140008d15;
        pvVar6 = vcrt::getptd();
        if (pvVar6->_curexcspec != 0) {
          pvVar6 = vcrt::getptd();
          p_Var14 = static_cast<_s_ESTypeList*>(pvVar6->_curexcspec);
          pvVar6 = vcrt::getptd();
          pvVar6->_curexcspec = 0;
          uVar1 = IsInExceptionSpec(param_1,p_Var14);
          if (uVar1 == 0) {
            uVar1 = Is_bad_exception_allowed(p_Var14);
            if (uVar1 == 0) {
                    /* WARNING: Subroutine does not return */
              terminate();
            }
            __DestructExceptionObject(param_1,1);
            std_::bad::exception::exception_(&local_140);
                    /* WARNING: Subroutine does not return */
            _CxxThrowException(&local_140,(_s__ThrowInfo*)0x1400178d0);
          }
        }
      }
      FH4::TryBlockMap4::TryBlockMap4(&local_d8,param_5,param_4->ImageBase);
      if (((param_1->ExceptionCode == 0xe06d7363) && (param_1->NumberParameters == 4)) &&
         ((param_1->params).magicNumber + 0xe66cfae0 < 3)) {
        if (local_d8._numTryBlocks != 0) {
          __FrameHandler4::GetRangeOfTrysToCheck
                    (&sStack_120,&local_d8,iVar3,param_4,param_5,param_7);
          re::subpiece<0U, 4U>(local_140) = (int4)sStack_120.first._tryBlockMap;
          re::subpiece<4U, 4U>(local_140) = re::subpiece<4U, 4U>(sStack_120.first._tryBlockMap);
          re::subpiece<0U, 4U>(local_140._Data._What) = sStack_120.first._currBlock;
          re::subpiece<4U, 4U>(local_140._Data._What) = re::subpiece<12U, 4U>(sStack_120.first);
          if (sStack_120.first._currBlock < sStack_120.second._currBlock) {
            iVar15 = CONCAT44(re::subpiece<4U, 4U>(sStack_120.first._tryBlockMap),
                              (int4)sStack_120.first._tryBlockMap);
            local_160 = sStack_120.first._currBlock;
            do {
              re::subpiece<0U, 4U>(local_140) = *(int4 *)(iVar15 + 0x18);
              re::subpiece<4U, 4U>(local_140) = *(int4 *)(iVar15 + 0x1c);
              re::subpiece<0U, 4U>(local_140._Data._What) = *(uint4 *)(iVar15 + 0x20);
              re::subpiece<4U, 4U>(local_140._Data._What) = *(undefined4 *)(iVar15 + 0x24);
              if (((int4)re::subpiece<0U, 4U>(local_140) <= iVar3) && (iVar3 <= (int4)re::subpiece<4U, 4U>(local_140))) {
                FH4::HandlerMap4::HandlerMap4
                          (&FStack_a8,(FH4::TryBlockMapEntry4*)&local_140,param_4->ImageBase,
                           param_4->FunctionEntry->BeginAddress);
                uVar4 = FStack_a8._numHandlers;
                local_164 = 0;
                if (FStack_a8._numHandlers != 0) {
                  do {
                    FStack_100.header = FStack_a8._handler.header;
                    re::subpiece<1U, 3U>(FStack_100) = re::subpiece<1U, 3U>(FStack_a8._handler);
                    FStack_100.adjectives = FStack_a8._handler.adjectives;
                    FStack_100.dispType = FStack_a8._handler.dispType;
                    FStack_100.dispCatchObj = FStack_a8._handler.dispCatchObj;
                    FStack_100.continuationAddress[1] = FStack_a8._handler.continuationAddress[1];
                    FStack_100.dispOfHandler = FStack_a8._handler.dispOfHandler;
                    re::subpiece<20U, 4U>(FStack_100) = re::subpiece<20U, 4U>(FStack_a8._handler);
                    FStack_100.continuationAddress[0] = FStack_a8._handler.continuationAddress[0];
                    uVar7 = _GetThrowImageBase();
                    piVar8 = (int4 *)(uVar7 + 4 +
                                     (int8)((param_1->params).pThrowInfo)->pCatchableTypeArray);
                    uVar7 = _GetThrowImageBase();
                    for (iVar11 = *(int4 *)(uVar7 + (int8)((param_1->params).pThrowInfo)->
                                                          pCatchableTypeArray); 0 < iVar11;
                        iVar11 = iVar11 + -1) {
                      uVar7 = _GetThrowImageBase();
                      iVar12 = *piVar8;
                      iVar5 = TypeMatchHelper___FrameHandler4
                                        (&FStack_100,(_s_CatchableType*)(uVar7 + (int8)iVar12),
                                         (param_1->params).pThrowInfo);
                      if (iVar5 != 0) {
                        CatchIt___FrameHandler4
                                  (param_1,param_2,param_3,param_4,param_5,&FStack_100,
                                   (_s_CatchableType*)(uVar7 + (int8)iVar12),
                                   (FH4::TryBlockMapEntry4*)&local_140,param_7,local_128,
                                   local_168,param_6);
                        goto code_r0x000140008bab;
                      }
                      piVar8 = piVar8 + 1;
                    }
                    FH4::HandlerMap4::DecompHandler(&FStack_a8);
                    local_164 = local_164 + 1;
                  } while (local_164 != uVar4);
                }
              }
code_r0x000140008bab:
              uVar7 = (uint8)((uint4)**(uint1 **)(iVar15 + 8) & 0xf);
              uVar1 = *(uint1 *)(uVar7 + 0x140012dd8);
              puVar9 = *(uint1 **)(iVar15 + 8) + -(int8)*(char *)(uVar7 + 0x140012dc8);
              uVar4 = *(uint4 *)(puVar9 + -4);
              *(uint1 **)(iVar15 + 8) = puVar9;
              *(uint4 *)(iVar15 + 0x18) = uVar4 >> (uVar1 & 0x1f);
              uVar1 = *(uint1 *)((uint8)((uint4)*puVar9 & 0xf) + 0x140012dd8);
              puVar9 = puVar9 + -(int8)*(char *)((uint8)((uint4)*puVar9 & 0xf) + 0x140012dc8);
              uVar4 = *(uint4 *)(puVar9 + -4);
              *(uint1 **)(iVar15 + 8) = puVar9;
              *(uint4 *)(iVar15 + 0x1c) = uVar4 >> (uVar1 & 0x1f);
              puVar10 = puVar9 + -(int8)*(char *)((uint8)((uint4)*puVar9 & 0xf) + 0x140012dc8);
              *(uint4 *)(iVar15 + 0x20) =
                   *(uint4 *)(puVar10 + -4) >>
                   (*(uint1 *)((uint8)((uint4)*puVar9 & 0xf) + 0x140012dd8) & 0x1f);
              local_160 = local_160 + 1;
              *(uint1 **)(iVar15 + 8) = puVar10;
              xVar13 = *(undefined4 *)puVar10;
              *(uint1 **)(iVar15 + 8) = puVar10 + 4;
              *(undefined4 *)(iVar15 + 0x24) = xVar13;
            } while (local_160 < sStack_120.second._currBlock);
          }
        }
        if ((((uint1)param_5->header & 0x40) != 0) &&
           (bVar2 = __FrameHandler4::ExecutionInCatch(param_4,param_5), !bVar2)) {
          pvVar6 = vcrt::getptd();
          pvVar6->_curexception = param_1;
          pvVar6 = vcrt::getptd();
          pvVar6->_curcontext = param_3;
                    /* WARNING: Subroutine does not return */
          terminate();
        }
      }
      else if (local_d8._numTryBlocks != 0) {
        if (param_6 != 0) goto code_r0x000140008d15;
        FindHandlerForForeignException___FrameHandler4
                  (param_1,param_2,param_3,param_4,param_5,iVar3,param_7,param_8);
      }
      pvVar6 = vcrt::getptd();
      if (pvVar6->_curexcspec == 0) {
        return;
      }
    }
  }
code_r0x000140008d15:
                    /* WARNING: Subroutine does not return */
  abort();
}
```
