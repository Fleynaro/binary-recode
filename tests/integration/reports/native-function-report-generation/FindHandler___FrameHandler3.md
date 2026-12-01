# Function `FindHandler___FrameHandler3` at `0x140008348`

## Function information

- **Entry address:** `0x140008348`
- **Name:** `FindHandler___FrameHandler3`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl FindHandler___FrameHandler3(::EHExceptionRecord_* param_1, uint8* param_2, ::_CONTEXT* param_3, ::_xDISPATCHER_CONTEXT* param_4, ::_s_FuncInfo* param_5, uint1 param_6, int4 param_7, uint8* param_8)`
- **Body ranges:** `0x140008348-0x1400087F2, 0x1400087F4-0x1400087F8, 0x1400087FA-0x140008815, 0x140008817-0x14000881B`
- **Body address count:** `1233`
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
- [__FrameHandler3__ExecutionInCatch.md](__FrameHandler3__ExecutionInCatch.md) — `ExecutionInCatch` at `0x140005FEC`
- [__FrameHandler3__GetEstablisherFrame.md](__FrameHandler3__GetEstablisherFrame.md) — `GetEstablisherFrame` at `0x1400060B8`
- [__FrameHandler3__GetRangeOfTrysToCheck.md](__FrameHandler3__GetRangeOfTrysToCheck.md) — `GetRangeOfTrysToCheck` at `0x1400061A8`
- [__FrameHandler3__UnwindNestedFrames.md](__FrameHandler3__UnwindNestedFrames.md) — `UnwindNestedFrames` at `0x140006454`
- [_GetImageBase.md](_GetImageBase.md) — `_GetImageBase` at `0x1400068CC`
- [_GetThrowImageBase.md](_GetThrowImageBase.md) — `_GetThrowImageBase` at `0x1400068E0`
- [_SetThrowImageBase.md](_SetThrowImageBase.md) — `_SetThrowImageBase` at `0x14000690C`
- [__DestructExceptionObject.md](__DestructExceptionObject.md) — `__DestructExceptionObject` at `0x140006E28`
- [vcrt__getptd.md](vcrt__getptd.md) — `getptd` at `0x140007938`
- [CatchIt___FrameHandler3.md](CatchIt___FrameHandler3.md) — `CatchIt___FrameHandler3` at `0x1400081A0`
- [FindHandlerForForeignException___FrameHandler3.md](FindHandlerForForeignException___FrameHandler3.md) — `FindHandlerForForeignException___FrameHandler3` at `0x140008D1C`
- [TypeMatchHelper___FrameHandler3.md](TypeMatchHelper___FrameHandler3.md) — `TypeMatchHelper___FrameHandler3` at `0x140009228`
- [std__bad__exception__exception__140009B6C.md](std__bad__exception__exception__140009B6C.md) — `exception_` at `0x140009B6C`
- [__FrameHandler3__GetHandlerSearchState.md](__FrameHandler3__GetHandlerSearchState.md) — `GetHandlerSearchState` at `0x14000A76C`
- [IsInExceptionSpec.md](IsInExceptionSpec.md) — `IsInExceptionSpec` at `0x14000A804`
- [Is_bad_exception_allowed.md](Is_bad_exception_allowed.md) — `Is_bad_exception_allowed` at `0x14000A8F4`
- [__security_check_cookie.md](__security_check_cookie.md) — `__security_check_cookie` at `0x14000D790`

### Calling functions

- [__InternalCxxFrameHandler___FrameHandler3.md](__InternalCxxFrameHandler___FrameHandler3.md) — `__InternalCxxFrameHandler___FrameHandler3` at `0x1400094AC`

</details>

## Low p-code

- **Original instructions:** `310`
- **P-code instructions (operations):** `1423`

<details>
<summary>Expand low p-code</summary>

### `0x140008348` `PUSH RBP`

```text
unique_4F900:8 = COPY(RBP)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000834A` `PUSH RBX`

```text
unique_4F900:8 = COPY(RBX)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000834B` `PUSH RSI`

```text
unique_4F900:8 = COPY(RSI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000834C` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000834D` `PUSH R12`

```text
unique_4F900:8 = COPY(R12)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000834F` `PUSH R13`

```text
unique_4F900:8 = COPY(R13)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140008351` `PUSH R14`

```text
unique_4F900:8 = COPY(R14)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140008353` `PUSH R15`

```text
unique_4F900:8 = COPY(R15)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140008355` `LEA RBP,[RSP + -0x28]`

```text
unique_9D00:8 = INT_ADD(0xFFFFFFFFFFFFFFD8:8, RSP)
RBP = COPY(unique_9D00:8)
```

### `0x14000835A` `SUB RSP,0x128`

```text
CF = INT_LESS(RSP, 0x128:8)
OF = INT_SBORROW(RSP, 0x128:8)
RSP = INT_SUB(RSP, 0x128:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140008361` `MOV RAX,qword ptr [0x1400197e0]`

```text
RAX = COPY(ram[0x1400197E0]:8)
```

### `0x140008368` `XOR RAX,RSP`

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

### `0x14000836B` `MOV qword ptr [RBP + 0x10],RAX`

```text
unique_8F00:8 = INT_ADD(RBP, 0x10:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000836F` `MOV RDI,qword ptr [RBP + 0x90]`

```text
unique_9100:8 = INT_ADD(RBP, 0x90:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RDI = COPY(unique_23E00:8)
```

### `0x140008376` `MOV R12,RDX`

```text
R12 = COPY(RDX)
```

### `0x140008379` `MOV R13,qword ptr [RBP + 0xa8]`

```text
unique_9100:8 = INT_ADD(RBP, 0xA8:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
R13 = COPY(unique_23E00:8)
```

### `0x140008380` `MOV R15,R8`

```text
R15 = COPY(R8)
```

### `0x140008383` `MOV qword ptr [RSP + 0x68],R8`

```text
unique_9D00:8 = INT_ADD(0x68:8, RSP)
unique_D500:8 = COPY(R8)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140008388` `MOV RBX,RCX`

```text
RBX = COPY(RCX)
```

### `0x14000838B` `MOV qword ptr [RSP + 0x78],RDX`

```text
unique_9D00:8 = INT_ADD(0x78:8, RSP)
unique_D500:8 = COPY(RDX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140008390` `MOV R8,RDI`

```text
R8 = COPY(RDI)
```

### `0x140008393` `MOV RCX,R12`

```text
RCX = COPY(R12)
```

### `0x140008396` `MOV qword ptr [RBP + -0x68],R13`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFF98:8)
unique_D500:8 = COPY(R13)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000839A` `MOV RDX,R9`

```text
RDX = COPY(R9)
```

### `0x14000839D` `MOV byte ptr [RSP + 0x60],0x0`

```text
unique_9D00:8 = INT_ADD(0x60:8, RSP)
unique_D200:1 = COPY(0x0:1)
STORE(ram, unique_9D00:8, unique_D200:1)
```

### `0x1400083A2` `MOV RSI,R9`

```text
RSI = COPY(R9)
```

### `0x1400083A5` `CALL 0x14000a76c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400083AA:8)
CALL(ram[0x14000A76C]:8)
```

### `0x1400083AA` `MOV R14D,EAX`

```text
R14D = COPY(EAX)
R14 = INT_ZEXT(R14D)
```

### `0x1400083AD` `CMP EAX,-0x1`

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

### `0x1400083B0` `JL 0x140008817`

```text
unique_25A00:1 = INT_NOTEQUAL(OF, SF)
CBRANCH(ram[0x140008817]:8, unique_25A00:1)
```

### `0x1400083B6` `CMP EAX,dword ptr [RDI + 0x4]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x4:8)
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

### `0x1400083B9` `JGE 0x140008817`

```text
unique_25C00:1 = INT_EQUAL(OF, SF)
CBRANCH(ram[0x140008817]:8, unique_25C00:1)
```

### `0x1400083BF` `CMP dword ptr [RBX],0xe06d7363`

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

### `0x1400083C5` `JNZ 0x140008494`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140008494]:8, unique_24F00:1)
```

### `0x1400083CB` `CMP dword ptr [RBX + 0x18],0x4`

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

### `0x1400083CF` `JNZ 0x140008494`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140008494]:8, unique_24F00:1)
```

### `0x1400083D5` `MOV EAX,dword ptr [RBX + 0x20]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x20:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x1400083D8` `SUB EAX,0x19930520`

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

### `0x1400083DD` `CMP EAX,0x2`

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

### `0x1400083E0` `JA 0x140008494`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x140008494]:8, unique_25400:1)
```

### `0x1400083E6` `CMP qword ptr [RBX + 0x30],0x0`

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

### `0x1400083EB` `JNZ 0x140008494`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140008494]:8, unique_24F00:1)
```

### `0x1400083F1` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400083F6:8)
CALL(ram[0x140007938]:8)
```

### `0x1400083F6` `CMP qword ptr [RAX + 0x20],0x0`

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

### `0x1400083FB` `JZ 0x1400087b0`

```text
CBRANCH(ram[0x1400087B0]:8, ZF)
```

### `0x140008401` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140008406:8)
CALL(ram[0x140007938]:8)
```

### `0x140008406` `MOV RBX,qword ptr [RAX + 0x20]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x20:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RBX = COPY(unique_23E00:8)
```

### `0x14000840A` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000840F:8)
CALL(ram[0x140007938]:8)
```

### `0x14000840F` `MOV RCX,qword ptr [RBX + 0x38]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x38:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x140008413` `MOV byte ptr [RSP + 0x60],0x1`

```text
unique_9D00:8 = INT_ADD(0x60:8, RSP)
unique_D200:1 = COPY(0x1:1)
STORE(ram, unique_9D00:8, unique_D200:1)
```

### `0x140008418` `MOV R15,qword ptr [RAX + 0x28]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x28:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
R15 = COPY(unique_23E00:8)
```

### `0x14000841C` `MOV qword ptr [RSP + 0x68],R15`

```text
unique_9D00:8 = INT_ADD(0x68:8, RSP)
unique_D500:8 = COPY(R15)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140008421` `CALL 0x14000690c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140008426:8)
CALL(ram[0x14000690C]:8)
```

### `0x140008426` `CMP dword ptr [RBX],0xe06d7363`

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

### `0x14000842C` `JNZ 0x14000844c`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000844C]:8, unique_24F00:1)
```

### `0x14000842E` `CMP dword ptr [RBX + 0x18],0x4`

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

### `0x140008432` `JNZ 0x14000844c`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000844C]:8, unique_24F00:1)
```

### `0x140008434` `MOV EAX,dword ptr [RBX + 0x20]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x20:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140008437` `SUB EAX,0x19930520`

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

### `0x14000843C` `CMP EAX,0x2`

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

### `0x14000843F` `JA 0x14000844c`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x14000844C]:8, unique_25400:1)
```

### `0x140008441` `CMP qword ptr [RBX + 0x30],0x0`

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

### `0x140008446` `JZ 0x140008817`

```text
CBRANCH(ram[0x140008817]:8, ZF)
```

### `0x14000844C` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140008451:8)
CALL(ram[0x140007938]:8)
```

### `0x140008451` `CMP qword ptr [RAX + 0x38],0x0`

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

### `0x140008456` `JZ 0x140008494`

```text
CBRANCH(ram[0x140008494]:8, ZF)
```

### `0x140008458` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000845D:8)
CALL(ram[0x140007938]:8)
```

### `0x14000845D` `MOV R15,qword ptr [RAX + 0x38]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x38:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
R15 = COPY(unique_23E00:8)
```

### `0x140008461` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140008466:8)
CALL(ram[0x140007938]:8)
```

### `0x140008466` `MOV RDX,R15`

```text
RDX = COPY(R15)
```

### `0x140008469` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x14000846C` `AND qword ptr [RAX + 0x38],0x0`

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

### `0x140008471` `CALL 0x14000a804`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140008476:8)
CALL(ram[0x14000A804]:8)
```

### `0x140008476` `TEST AL,AL`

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

### `0x140008478` `JNZ 0x14000848f`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000848F]:8, unique_24F00:1)
```

### `0x14000847A` `MOV RCX,R15`

```text
RCX = COPY(R15)
```

### `0x14000847D` `CALL 0x14000a8f4`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140008482:8)
CALL(ram[0x14000A8F4]:8)
```

### `0x140008482` `TEST AL,AL`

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

### `0x140008484` `JZ 0x1400087f4`

```text
CBRANCH(ram[0x1400087F4]:8, ZF)
```

### `0x14000848A` `JMP 0x1400087d0`

```text
BRANCH(ram[0x1400087D0]:8)
```

### `0x14000848F` `MOV R15,qword ptr [RSP + 0x68]`

```text
unique_9D00:8 = INT_ADD(0x68:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
R15 = COPY(unique_23E00:8)
```

### `0x140008494` `MOV RAX,qword ptr [RSI + 0x8]`

```text
unique_8F00:8 = INT_ADD(RSI, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x140008498` `MOV qword ptr [RBP + -0x40],RAX`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFC0:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000849C` `MOV qword ptr [RBP + -0x48],RDI`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFB8:8)
unique_D500:8 = COPY(RDI)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x1400084A0` `CMP dword ptr [RBX],0xe06d7363`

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

### `0x1400084A6` `JNZ 0x140008767`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140008767]:8, unique_24F00:1)
```

### `0x1400084AC` `CMP dword ptr [RBX + 0x18],0x4`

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

### `0x1400084B0` `JNZ 0x140008767`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140008767]:8, unique_24F00:1)
```

### `0x1400084B6` `MOV EAX,dword ptr [RBX + 0x20]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x20:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x1400084B9` `SUB EAX,0x19930520`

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

### `0x1400084BE` `CMP EAX,0x2`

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

### `0x1400084C1` `JA 0x140008767`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x140008767]:8, unique_25400:1)
```

### `0x1400084C7` `XOR R15D,R15D`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R15D = INT_XOR(R15D, R15D)
R15 = INT_ZEXT(R15D)
SF = INT_SLESS(R15D, 0x0:4)
ZF = INT_EQUAL(R15D, 0x0:4)
unique_58300:4 = INT_AND(R15D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400084CA` `CMP dword ptr [RDI + 0xc],R15D`

```text
unique_8F00:8 = INT_ADD(RDI, 0xC:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
unique_79700:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_79700:4, R15D)
OF = INT_SBORROW(unique_79700:4, R15D)
unique_79900:4 = INT_SUB(unique_79700:4, R15D)
SF = INT_SLESS(unique_79900:4, 0x0:4)
ZF = INT_EQUAL(unique_79900:4, 0x0:4)
unique_58300:4 = INT_AND(unique_79900:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400084CE` `JBE 0x140008698`

```text
unique_25100:1 = BOOL_OR(CF, ZF)
CBRANCH(ram[0x140008698]:8, unique_25100:1)
```

### `0x1400084D4` `MOV EAX,dword ptr [RBP + 0xa0]`

```text
unique_9100:8 = INT_ADD(RBP, 0xA0:8)
unique_23D00:4 = LOAD(ram, unique_9100:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x1400084DA` `LEA RDX,[RBP + -0x48]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFB8:8)
RDX = COPY(unique_8F00:8)
```

### `0x1400084DE` `MOV dword ptr [RSP + 0x28],EAX`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x1400084E2` `LEA RCX,[RBP + -0x28]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFD8:8)
RCX = COPY(unique_8F00:8)
```

### `0x1400084E6` `MOV R9,RSI`

```text
R9 = COPY(RSI)
```

### `0x1400084E9` `MOV qword ptr [RSP + 0x20],RDI`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RDI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x1400084EE` `MOV R8D,R14D`

```text
R8D = COPY(R14D)
R8 = INT_ZEXT(R8D)
```

### `0x1400084F1` `CALL 0x1400061a8`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400084F6:8)
CALL(ram[0x1400061A8]:8)
```

### `0x1400084F6` `MOVUPS XMM0, xmmword ptr [RBP + -0x28]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFD8:8)
unique_D700:16 = LOAD(ram, unique_8F00:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM0_Da = COPY(unique_10F400:4)
XMM0_Db = COPY(unique_10F404:4)
XMM0_Dc = COPY(unique_10F408:4)
XMM0_Dd = COPY(unique_10F40C:4)
```

### `0x1400084FA` `MOVDQU xmmword ptr [RBP + -0x38], XMM0`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFC8:8)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x1400084FF` `PSRLDQ XMM0, 0x8`

```text
unique_160600:4 = INT_MULT(0x8:4, 0x8:4)
XMM0 = INT_RIGHT(XMM0, unique_160600:4)
```

### `0x140008504` `MOVD EAX, XMM0`

```text
EAX = SUBPIECE(XMM0, 0x0:4)
RAX = INT_ZEXT(EAX)
```

### `0x140008508` `CMP EAX,dword ptr [RBP + -0x10]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFF0:8)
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

### `0x14000850B` `JNC 0x140008698`

```text
unique_24D00:1 = BOOL_NEGATE(CF)
CBRANCH(ram[0x140008698]:8, unique_24D00:1)
```

### `0x140008511` `MOV R9,qword ptr [RBP + -0x28]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFD8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
R9 = COPY(unique_23E00:8)
```

### `0x140008515` `MOV R13D,dword ptr [RBP + -0x30]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFD0:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
R13D = COPY(unique_23D00:4)
R13 = INT_ZEXT(R13D)
```

### `0x140008519` `MOV qword ptr [RBP + -0x80],R9`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFF80:8)
unique_D500:8 = COPY(R9)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000851D` `MOV RAX,qword ptr [RBP + -0x38]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFC8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x140008521` `MOV RAX,qword ptr [RAX]`

```text
unique_23E00:8 = LOAD(ram, RAX)
RAX = COPY(unique_23E00:8)
```

### `0x140008524` `MOVSXD RDX,dword ptr [RAX + 0x10]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x10:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RDX = INT_SEXT(unique_23D00:4)
```

### `0x140008528` `MOV EAX,R13D`

```text
EAX = COPY(R13D)
RAX = INT_ZEXT(EAX)
```

### `0x14000852B` `LEA RCX,[RAX + RAX*0x4]`

```text
unique_9300:8 = INT_MULT(RAX, 0x4:8)
unique_9500:8 = INT_ADD(RAX, unique_9300:8)
RCX = COPY(unique_9500:8)
```

### `0x14000852F` `MOV RAX,qword ptr [R9 + 0x8]`

```text
unique_8F00:8 = INT_ADD(R9, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x140008533` `LEA R8,[RDX + RCX*0x4]`

```text
unique_9300:8 = INT_MULT(RCX, 0x4:8)
unique_9500:8 = INT_ADD(RDX, unique_9300:8)
R8 = COPY(unique_9500:8)
```

### `0x140008537` `MOVUPS XMM0, xmmword ptr [R8 + RAX*0x1]`

```text
unique_9300:8 = INT_MULT(RAX, 0x1:8)
unique_9500:8 = INT_ADD(R8, unique_9300:8)
unique_D700:16 = LOAD(ram, unique_9500:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM0_Da = COPY(unique_10F400:4)
XMM0_Db = COPY(unique_10F404:4)
XMM0_Dc = COPY(unique_10F408:4)
XMM0_Dd = COPY(unique_10F40C:4)
```

### `0x14000853C` `MOVSXD RCX,dword ptr [R8 + RAX*0x1 + 0x10]`

```text
unique_9E00:8 = INT_ADD(0x10:8, R8)
unique_9F00:8 = INT_MULT(RAX, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_23D00:4 = LOAD(ram, unique_A100:8)
RCX = INT_SEXT(unique_23D00:4)
```

### `0x140008541` `MOV dword ptr [RBP + -0x50],ECX`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFB0:8)
unique_D400:4 = COPY(ECX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x140008544` `MOVD EAX, XMM0`

```text
EAX = SUBPIECE(XMM0, 0x0:4)
RAX = INT_ZEXT(EAX)
```

### `0x140008548` `MOVUPS xmmword ptr [RBP + -0x60], XMM0`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFA0:8)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x14000854C` `CMP EAX,R14D`

```text
unique_7A300:4 = COPY(R14D)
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

### `0x14000854F` `JG 0x14000868b`

```text
unique_26000:1 = BOOL_NEGATE(ZF)
unique_26100:1 = INT_EQUAL(OF, SF)
unique_26300:1 = BOOL_AND(unique_26000:1, unique_26100:1)
CBRANCH(ram[0x14000868B]:8, unique_26300:1)
```

### `0x140008555` `MOV RAX,qword ptr [RBP + -0x60]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFA0:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x140008559` `SHR RAX,0x20`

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

### `0x14000855D` `CMP R14D,EAX`

```text
unique_7A300:4 = COPY(EAX)
CF = INT_LESS(R14D, unique_7A300:4)
OF = INT_SBORROW(R14D, unique_7A300:4)
unique_7A500:4 = INT_SUB(R14D, unique_7A300:4)
SF = INT_SLESS(unique_7A500:4, 0x0:4)
ZF = INT_EQUAL(unique_7A500:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A500:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140008560` `JG 0x14000868b`

```text
unique_26000:1 = BOOL_NEGATE(ZF)
unique_26100:1 = INT_EQUAL(OF, SF)
unique_26300:1 = BOOL_AND(unique_26000:1, unique_26100:1)
CBRANCH(ram[0x14000868B]:8, unique_26300:1)
```

### `0x140008566` `MOV R12D,R15D`

```text
R12D = COPY(R15D)
R12 = INT_ZEXT(R12D)
```

### `0x140008569` `MOV RDX,RCX`

```text
RDX = COPY(RCX)
```

### `0x14000856C` `ADD RDX,qword ptr [RSI + 0x8]`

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

### `0x140008570` `MOV R15,qword ptr [RBP + -0x58]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFA8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
R15 = COPY(unique_23E00:8)
```

### `0x140008574` `SHR R15,0x20`

```text
unique_CF800:4 = INT_AND(0x20:4, 0x3F:4)
unique_CF900:8 = COPY(R15)
R15 = INT_RIGHT(R15, unique_CF800:4)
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
unique_58A00:1 = INT_SLESS(R15, 0x0:8)
unique_58B00:1 = BOOL_NEGATE(unique_58800:1)
unique_58C00:1 = INT_AND(unique_58B00:1, SF)
unique_58D00:1 = INT_AND(unique_58800:1, unique_58A00:1)
SF = INT_OR(unique_58C00:1, unique_58D00:1)
unique_59000:1 = INT_EQUAL(R15, 0x0:8)
unique_59100:1 = BOOL_NEGATE(unique_58800:1)
unique_59200:1 = INT_AND(unique_59100:1, ZF)
unique_59300:1 = INT_AND(unique_58800:1, unique_59000:1)
ZF = INT_OR(unique_59200:1, unique_59300:1)
unique_59500:8 = INT_AND(R15, 0xFF:8)
unique_59600:1 = POPCOUNT(unique_59500:8)
unique_59700:1 = INT_AND(unique_59600:1, 0x1:1)
unique_59900:1 = INT_EQUAL(unique_59700:1, 0x0:1)
unique_59A00:1 = BOOL_NEGATE(unique_58800:1)
unique_59B00:1 = INT_AND(unique_59A00:1, PF)
unique_59C00:1 = INT_AND(unique_58800:1, unique_59900:1)
PF = INT_OR(unique_59B00:1, unique_59C00:1)
```

### `0x140008578` `MOV qword ptr [RBP + -0x70],RDX`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFF90:8)
unique_D500:8 = COPY(RDX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000857C` `TEST R15D,R15D`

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

### `0x14000857F` `JZ 0x140008678`

```text
CBRANCH(ram[0x140008678]:8, ZF)
```

### `0x140008585` `MOV EAX,R12D`

```text
EAX = COPY(R12D)
RAX = INT_ZEXT(EAX)
```

### `0x140008588` `LEA RCX,[RAX + RAX*0x4]`

```text
unique_9300:8 = INT_MULT(RAX, 0x4:8)
unique_9500:8 = INT_ADD(RAX, unique_9300:8)
RCX = COPY(unique_9500:8)
```

### `0x14000858C` `MOVUPS XMM0, xmmword ptr [RDX + RCX*0x4]`

```text
unique_9300:8 = INT_MULT(RCX, 0x4:8)
unique_9500:8 = INT_ADD(RDX, unique_9300:8)
unique_D700:16 = LOAD(ram, unique_9500:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM0_Da = COPY(unique_10F400:4)
XMM0_Db = COPY(unique_10F404:4)
XMM0_Dc = COPY(unique_10F408:4)
XMM0_Dd = COPY(unique_10F40C:4)
```

### `0x140008590` `MOVUPS xmmword ptr [RBP + -0x8], XMM0`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFF8:8)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x140008594` `MOV EAX,dword ptr [RDX + RCX*0x4 + 0x10]`

```text
unique_9E00:8 = INT_ADD(0x10:8, RDX)
unique_9F00:8 = INT_MULT(RCX, 0x4:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_23D00:4 = LOAD(ram, unique_A100:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140008598` `MOV dword ptr [RBP + 0x8],EAX`

```text
unique_8F00:8 = INT_ADD(RBP, 0x8:8)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000859B` `CALL 0x1400068e0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400085A0:8)
CALL(ram[0x1400068E0]:8)
```

### `0x1400085A0` `MOV RCX,qword ptr [RBX + 0x30]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x30:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x1400085A4` `ADD RAX,0x4`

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

### `0x1400085A8` `MOVSXD RDX,dword ptr [RCX + 0xc]`

```text
unique_8F00:8 = INT_ADD(RCX, 0xC:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RDX = INT_SEXT(unique_23D00:4)
```

### `0x1400085AC` `ADD RAX,RDX`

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

### `0x1400085AF` `MOV qword ptr [RSP + 0x70],RAX`

```text
unique_9D00:8 = INT_ADD(0x70:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x1400085B4` `CALL 0x1400068e0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400085B9:8)
CALL(ram[0x1400068E0]:8)
```

### `0x1400085B9` `MOV RCX,qword ptr [RBX + 0x30]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x30:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x1400085BD` `MOVSXD RDX,dword ptr [RCX + 0xc]`

```text
unique_8F00:8 = INT_ADD(RCX, 0xC:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RDX = INT_SEXT(unique_23D00:4)
```

### `0x1400085C1` `MOV ECX,dword ptr [RAX + RDX*0x1]`

```text
unique_9300:8 = INT_MULT(RDX, 0x1:8)
unique_9500:8 = INT_ADD(RAX, unique_9300:8)
unique_23D00:4 = LOAD(ram, unique_9500:8)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x1400085C4` `MOV dword ptr [RSP + 0x64],ECX`

```text
unique_9D00:8 = INT_ADD(0x64:8, RSP)
unique_D400:4 = COPY(ECX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x1400085C8` `TEST ECX,ECX`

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

### `0x1400085CA` `JLE 0x140008608`

```text
unique_25D00:1 = INT_NOTEQUAL(OF, SF)
unique_25F00:1 = BOOL_OR(ZF, unique_25D00:1)
CBRANCH(ram[0x140008608]:8, unique_25F00:1)
```

### `0x1400085CC` `CALL 0x1400068e0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400085D1:8)
CALL(ram[0x1400068E0]:8)
```

### `0x1400085D1` `MOV RCX,qword ptr [RSP + 0x70]`

```text
unique_9D00:8 = INT_ADD(0x70:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RCX = COPY(unique_23E00:8)
```

### `0x1400085D6` `MOV R8,qword ptr [RBX + 0x30]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x30:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
R8 = COPY(unique_23E00:8)
```

### `0x1400085DA` `MOVSXD RCX,dword ptr [RCX]`

```text
unique_23D00:4 = LOAD(ram, RCX)
RCX = INT_SEXT(unique_23D00:4)
```

### `0x1400085DD` `ADD RAX,RCX`

```text
CF = INT_CARRY(RAX, RCX)
OF = INT_SCARRY(RAX, RCX)
RAX = INT_ADD(RAX, RCX)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400085E0` `LEA RCX,[RBP + -0x8]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFF8:8)
RCX = COPY(unique_8F00:8)
```

### `0x1400085E4` `MOV RDX,RAX`

```text
RDX = COPY(RAX)
```

### `0x1400085E7` `MOV qword ptr [RBP + -0x78],RAX`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFF88:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x1400085EB` `CALL 0x140009228`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400085F0:8)
CALL(ram[0x140009228]:8)
```

### `0x1400085F0` `TEST EAX,EAX`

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

### `0x1400085F2` `JNZ 0x140008619`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140008619]:8, unique_24F00:1)
```

### `0x1400085F4` `MOV EAX,dword ptr [RSP + 0x64]`

```text
unique_9D00:8 = INT_ADD(0x64:8, RSP)
unique_23D00:4 = LOAD(ram, unique_9D00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x1400085F8` `ADD qword ptr [RSP + 0x70],0x4`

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

### `0x1400085FE` `DEC EAX`

```text
OF = INT_SBORROW(EAX, 0x1:4)
EAX = INT_SUB(EAX, 0x1:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140008600` `MOV dword ptr [RSP + 0x64],EAX`

```text
unique_9D00:8 = INT_ADD(0x64:8, RSP)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140008604` `TEST EAX,EAX`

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

### `0x140008606` `JG 0x1400085cc`

```text
unique_26000:1 = BOOL_NEGATE(ZF)
unique_26100:1 = INT_EQUAL(OF, SF)
unique_26300:1 = BOOL_AND(unique_26000:1, unique_26100:1)
CBRANCH(ram[0x1400085CC]:8, unique_26300:1)
```

### `0x140008608` `INC R12D`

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

### `0x14000860B` `CMP R12D,R15D`

```text
unique_7A300:4 = COPY(R15D)
CF = INT_LESS(R12D, unique_7A300:4)
OF = INT_SBORROW(R12D, unique_7A300:4)
unique_7A500:4 = INT_SUB(R12D, unique_7A300:4)
SF = INT_SLESS(unique_7A500:4, 0x0:4)
ZF = INT_EQUAL(unique_7A500:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A500:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000860E` `JZ 0x14000867f`

```text
CBRANCH(ram[0x14000867F]:8, ZF)
```

### `0x140008610` `MOV RDX,qword ptr [RBP + -0x70]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFF90:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RDX = COPY(unique_23E00:8)
```

### `0x140008614` `JMP 0x140008585`

```text
BRANCH(ram[0x140008585]:8)
```

### `0x140008619` `MOV AL,byte ptr [RBP + 0x98]`

```text
unique_9100:8 = INT_ADD(RBP, 0x98:8)
unique_23B00:1 = LOAD(ram, unique_9100:8)
AL = COPY(unique_23B00:1)
```

### `0x14000861F` `MOV R9,RSI`

```text
R9 = COPY(RSI)
```

### `0x140008622` `MOV R12,qword ptr [RSP + 0x78]`

```text
unique_9D00:8 = INT_ADD(0x78:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
R12 = COPY(unique_23E00:8)
```

### `0x140008627` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x14000862A` `MOV R8,qword ptr [RSP + 0x68]`

```text
unique_9D00:8 = INT_ADD(0x68:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
R8 = COPY(unique_23E00:8)
```

### `0x14000862F` `MOV RDX,R12`

```text
RDX = COPY(R12)
```

### `0x140008632` `MOV byte ptr [RSP + 0x58],AL`

```text
unique_9D00:8 = INT_ADD(0x58:8, RSP)
unique_D200:1 = COPY(AL)
STORE(ram, unique_9D00:8, unique_D200:1)
```

### `0x140008636` `MOV AL,byte ptr [RSP + 0x60]`

```text
unique_9D00:8 = INT_ADD(0x60:8, RSP)
unique_23B00:1 = LOAD(ram, unique_9D00:8)
AL = COPY(unique_23B00:1)
```

### `0x14000863A` `MOV byte ptr [RSP + 0x50],AL`

```text
unique_9D00:8 = INT_ADD(0x50:8, RSP)
unique_D200:1 = COPY(AL)
STORE(ram, unique_9D00:8, unique_D200:1)
```

### `0x14000863E` `MOV RAX,qword ptr [RBP + -0x68]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFF98:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x140008642` `MOV qword ptr [RSP + 0x48],RAX`

```text
unique_9D00:8 = INT_ADD(0x48:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140008647` `MOV EAX,dword ptr [RBP + 0xa0]`

```text
unique_9100:8 = INT_ADD(RBP, 0xA0:8)
unique_23D00:4 = LOAD(ram, unique_9100:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000864D` `MOV dword ptr [RSP + 0x40],EAX`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140008651` `LEA RAX,[RBP + -0x60]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFA0:8)
RAX = COPY(unique_8F00:8)
```

### `0x140008655` `MOV qword ptr [RSP + 0x38],RAX`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000865A` `MOV RAX,qword ptr [RBP + -0x78]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFF88:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000865E` `MOV qword ptr [RSP + 0x30],RAX`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140008663` `LEA RAX,[RBP + -0x8]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFF8:8)
RAX = COPY(unique_8F00:8)
```

### `0x140008667` `MOV qword ptr [RSP + 0x28],RAX`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000866C` `MOV qword ptr [RSP + 0x20],RDI`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RDI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140008671` `CALL 0x1400081a0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140008676:8)
CALL(ram[0x1400081A0]:8)
```

### `0x140008676` `JMP 0x140008684`

```text
BRANCH(ram[0x140008684]:8)
```

### `0x140008678` `MOV R12,qword ptr [RSP + 0x78]`

```text
unique_9D00:8 = INT_ADD(0x78:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
R12 = COPY(unique_23E00:8)
```

### `0x14000867D` `JMP 0x140008688`

```text
BRANCH(ram[0x140008688]:8)
```

### `0x14000867F` `MOV R12,qword ptr [RSP + 0x78]`

```text
unique_9D00:8 = INT_ADD(0x78:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
R12 = COPY(unique_23E00:8)
```

### `0x140008684` `MOV R9,qword ptr [RBP + -0x80]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFF80:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
R9 = COPY(unique_23E00:8)
```

### `0x140008688` `XOR R15D,R15D`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R15D = INT_XOR(R15D, R15D)
R15 = INT_ZEXT(R15D)
SF = INT_SLESS(R15D, 0x0:4)
ZF = INT_EQUAL(R15D, 0x0:4)
unique_58300:4 = INT_AND(R15D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000868B` `INC R13D`

```text
OF = INT_SCARRY(R13D, 0x1:4)
R13D = INT_ADD(R13D, 0x1:4)
R13 = INT_ZEXT(R13D)
SF = INT_SLESS(R13D, 0x0:4)
ZF = INT_EQUAL(R13D, 0x0:4)
unique_58300:4 = INT_AND(R13D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000868E` `CMP R13D,dword ptr [RBP + -0x10]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFF0:8)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_7A600:4 = COPY(unique_D400:4)
CF = INT_LESS(R13D, unique_7A600:4)
OF = INT_SBORROW(R13D, unique_7A600:4)
unique_7A800:4 = INT_SUB(R13D, unique_7A600:4)
SF = INT_SLESS(unique_7A800:4, 0x0:4)
ZF = INT_EQUAL(unique_7A800:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A800:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140008692` `JC 0x14000851d`

```text
CBRANCH(ram[0x14000851D]:8, CF)
```

### `0x140008698` `MOV EAX,dword ptr [RDI]`

```text
unique_23D00:4 = LOAD(ram, RDI)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000869A` `AND EAX,0x1fffffff`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EAX = INT_AND(EAX, 0x1FFFFFFF:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000869F` `CMP EAX,0x19930521`

```text
CF = INT_LESS(EAX, 0x19930521:4)
OF = INT_SBORROW(EAX, 0x19930521:4)
unique_77900:4 = INT_SUB(EAX, 0x19930521:4)
SF = INT_SLESS(unique_77900:4, 0x0:4)
ZF = INT_EQUAL(unique_77900:4, 0x0:4)
unique_58300:4 = INT_AND(unique_77900:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400086A4` `JC 0x1400087a4`

```text
CBRANCH(ram[0x1400087A4]:8, CF)
```

### `0x1400086AA` `CMP dword ptr [RDI + 0x20],R15D`

```text
unique_8F00:8 = INT_ADD(RDI, 0x20:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
unique_79700:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_79700:4, R15D)
OF = INT_SBORROW(unique_79700:4, R15D)
unique_79900:4 = INT_SUB(unique_79700:4, R15D)
SF = INT_SLESS(unique_79900:4, 0x0:4)
ZF = INT_EQUAL(unique_79900:4, 0x0:4)
unique_58300:4 = INT_AND(unique_79900:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400086AE` `JZ 0x1400086be`

```text
CBRANCH(ram[0x1400086BE]:8, ZF)
```

### `0x1400086B0` `CALL 0x1400068cc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400086B5:8)
CALL(ram[0x1400068CC]:8)
```

### `0x1400086B5` `MOVSXD RCX,dword ptr [RDI + 0x20]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x20:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RCX = INT_SEXT(unique_23D00:4)
```

### `0x1400086B9` `ADD RAX,RCX`

```text
CF = INT_CARRY(RAX, RCX)
OF = INT_SCARRY(RAX, RCX)
RAX = INT_ADD(RAX, RCX)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400086BC` `JNZ 0x1400086df`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x1400086DF]:8, unique_24F00:1)
```

### `0x1400086BE` `MOV EAX,dword ptr [RDI + 0x24]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x24:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x1400086C1` `SHR EAX,0x2`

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

### `0x1400086C4` `TEST AL,0x1`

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

### `0x1400086C6` `JZ 0x1400087a4`

```text
CBRANCH(ram[0x1400087A4]:8, ZF)
```

### `0x1400086CC` `MOV RDX,RDI`

```text
RDX = COPY(RDI)
```

### `0x1400086CF` `MOV RCX,RSI`

```text
RCX = COPY(RSI)
```

### `0x1400086D2` `CALL 0x140005fec`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400086D7:8)
CALL(ram[0x140005FEC]:8)
```

### `0x1400086D7` `TEST AL,AL`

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

### `0x1400086D9` `JNZ 0x1400087a4`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x1400087A4]:8, unique_24F00:1)
```

### `0x1400086DF` `MOV EAX,dword ptr [RDI + 0x24]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x24:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x1400086E2` `SHR EAX,0x2`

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

### `0x1400086E5` `TEST AL,0x1`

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

### `0x1400086E7` `JNZ 0x1400087fa`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x1400087FA]:8, unique_24F00:1)
```

### `0x1400086ED` `CMP dword ptr [RDI + 0x20],R15D`

```text
unique_8F00:8 = INT_ADD(RDI, 0x20:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
unique_79700:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_79700:4, R15D)
OF = INT_SBORROW(unique_79700:4, R15D)
unique_79900:4 = INT_SUB(unique_79700:4, R15D)
SF = INT_SLESS(unique_79900:4, 0x0:4)
ZF = INT_EQUAL(unique_79900:4, 0x0:4)
unique_58300:4 = INT_AND(unique_79900:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400086F1` `JZ 0x140008704`

```text
CBRANCH(ram[0x140008704]:8, ZF)
```

### `0x1400086F3` `CALL 0x1400068cc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400086F8:8)
CALL(ram[0x1400068CC]:8)
```

### `0x1400086F8` `MOV RDX,RAX`

```text
RDX = COPY(RAX)
```

### `0x1400086FB` `MOVSXD RAX,dword ptr [RDI + 0x20]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x20:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RAX = INT_SEXT(unique_23D00:4)
```

### `0x1400086FF` `ADD RDX,RAX`

```text
CF = INT_CARRY(RDX, RAX)
OF = INT_SCARRY(RDX, RAX)
RDX = INT_ADD(RDX, RAX)
SF = INT_SLESS(RDX, 0x0:8)
ZF = INT_EQUAL(RDX, 0x0:8)
unique_58300:8 = INT_AND(RDX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140008702` `JMP 0x140008707`

```text
BRANCH(ram[0x140008707]:8)
```

### `0x140008704` `MOV RDX,R15`

```text
RDX = COPY(R15)
```

### `0x140008707` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x14000870A` `CALL 0x14000a804`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000870F:8)
CALL(ram[0x14000A804]:8)
```

### `0x14000870F` `TEST AL,AL`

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

### `0x140008711` `JNZ 0x1400087a4`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x1400087A4]:8, unique_24F00:1)
```

### `0x140008717` `LEA R9,[RBP + -0x78]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFF88:8)
R9 = COPY(unique_8F00:8)
```

### `0x14000871B` `MOV R8,RDI`

```text
R8 = COPY(RDI)
```

### `0x14000871E` `MOV RDX,RSI`

```text
RDX = COPY(RSI)
```

### `0x140008721` `MOV RCX,R12`

```text
RCX = COPY(R12)
```

### `0x140008724` `CALL 0x1400060b8`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140008729:8)
CALL(ram[0x1400060B8]:8)
```

### `0x140008729` `MOV CL,byte ptr [RBP + 0x98]`

```text
unique_9100:8 = INT_ADD(RBP, 0x98:8)
unique_23B00:1 = LOAD(ram, unique_9100:8)
CL = COPY(unique_23B00:1)
```

### `0x14000872F` `MOV R9,RAX`

```text
R9 = COPY(RAX)
```

### `0x140008732` `MOV R8,qword ptr [RSP + 0x68]`

```text
unique_9D00:8 = INT_ADD(0x68:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
R8 = COPY(unique_23E00:8)
```

### `0x140008737` `MOV RDX,RBX`

```text
RDX = COPY(RBX)
```

### `0x14000873A` `MOV byte ptr [RSP + 0x50],CL`

```text
unique_9D00:8 = INT_ADD(0x50:8, RSP)
unique_D200:1 = COPY(CL)
STORE(ram, unique_9D00:8, unique_D200:1)
```

### `0x14000873E` `OR ECX,0xffffffff`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
ECX = INT_OR(ECX, 0xFFFFFFFF:4)
RCX = INT_ZEXT(ECX)
SF = INT_SLESS(ECX, 0x0:4)
ZF = INT_EQUAL(ECX, 0x0:4)
unique_58300:4 = INT_AND(ECX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140008741` `MOV qword ptr [RSP + 0x48],RSI`

```text
unique_9D00:8 = INT_ADD(0x48:8, RSP)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140008746` `MOV qword ptr [RSP + 0x40],R15`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_D500:8 = COPY(R15)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000874B` `MOV dword ptr [RSP + 0x38],ECX`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_D400:4 = COPY(ECX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x14000874F` `MOV dword ptr [RSP + 0x30],ECX`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D400:4 = COPY(ECX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140008753` `MOV RCX,R12`

```text
RCX = COPY(R12)
```

### `0x140008756` `MOV qword ptr [RSP + 0x28],RDI`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D500:8 = COPY(RDI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000875B` `MOV qword ptr [RSP + 0x20],R15`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(R15)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140008760` `CALL 0x140006454`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140008765:8)
CALL(ram[0x140006454]:8)
```

### `0x140008765` `JMP 0x1400087a4`

```text
BRANCH(ram[0x1400087A4]:8)
```

### `0x140008767` `CMP dword ptr [RDI + 0xc],0x0`

```text
unique_8F00:8 = INT_ADD(RDI, 0xC:8)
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

### `0x14000876B` `JBE 0x1400087a4`

```text
unique_25100:1 = BOOL_OR(CF, ZF)
CBRANCH(ram[0x1400087A4]:8, unique_25100:1)
```

### `0x14000876D` `CMP byte ptr [RBP + 0x98],0x0`

```text
unique_9100:8 = INT_ADD(RBP, 0x98:8)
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

### `0x140008774` `JNZ 0x140008817`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140008817]:8, unique_24F00:1)
```

### `0x14000877A` `MOV EAX,dword ptr [RBP + 0xa0]`

```text
unique_9100:8 = INT_ADD(RBP, 0xA0:8)
unique_23D00:4 = LOAD(ram, unique_9100:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140008780` `MOV R9,RSI`

```text
R9 = COPY(RSI)
```

### `0x140008783` `MOV qword ptr [RSP + 0x38],R13`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_D500:8 = COPY(R13)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140008788` `MOV R8,R15`

```text
R8 = COPY(R15)
```

### `0x14000878B` `MOV dword ptr [RSP + 0x30],EAX`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x14000878F` `MOV RDX,R12`

```text
RDX = COPY(R12)
```

### `0x140008792` `MOV dword ptr [RSP + 0x28],R14D`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D400:4 = COPY(R14D)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140008797` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x14000879A` `MOV qword ptr [RSP + 0x20],RDI`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RDI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000879F` `CALL 0x140008d1c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400087A4:8)
CALL(ram[0x140008D1C]:8)
```

### `0x1400087A4` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400087A9:8)
CALL(ram[0x140007938]:8)
```

### `0x1400087A9` `CMP qword ptr [RAX + 0x38],0x0`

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

### `0x1400087AE` `JNZ 0x140008817`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140008817]:8, unique_24F00:1)
```

### `0x1400087B0` `MOV RCX,qword ptr [RBP + 0x10]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x10:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x1400087B4` `XOR RCX,RSP`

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

### `0x1400087B7` `CALL 0x14000d790`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400087BC:8)
CALL(ram[0x14000D790]:8)
```

### `0x1400087BC` `ADD RSP,0x128`

```text
CF = INT_CARRY(RSP, 0x128:8)
OF = INT_SCARRY(RSP, 0x128:8)
RSP = INT_ADD(RSP, 0x128:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400087C3` `POP R15`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R15 = COPY(unique_A7200:8)
```

### `0x1400087C5` `POP R14`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R14 = COPY(unique_A7200:8)
```

### `0x1400087C7` `POP R13`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R13 = COPY(unique_A7200:8)
```

### `0x1400087C9` `POP R12`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R12 = COPY(unique_A7200:8)
```

### `0x1400087CB` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x1400087CC` `POP RSI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RSI = COPY(unique_A7200:8)
```

### `0x1400087CD` `POP RBX`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBX = COPY(unique_A7200:8)
```

### `0x1400087CE` `POP RBP`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBP = COPY(unique_A7200:8)
```

### `0x1400087CF` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x1400087D0` `MOV DL,0x1`

```text
DL = COPY(0x1:1)
```

### `0x1400087D2` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x1400087D5` `CALL 0x140006e28`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400087DA:8)
CALL(ram[0x140006E28]:8)
```

### `0x1400087DA` `LEA RCX,[RBP + -0x8]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFF8:8)
RCX = COPY(unique_8F00:8)
```

### `0x1400087DE` `CALL 0x140009b6c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400087E3:8)
CALL(ram[0x140009B6C]:8)
```

### `0x1400087E3` `LEA RDX,[0x1400178d0]`

```text
RDX = COPY(0x1400178D0:8)
```

### `0x1400087EA` `LEA RCX,[RBP + -0x8]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFF8:8)
RCX = COPY(unique_8F00:8)
```

### `0x1400087EE` `CALL 0x140005d1c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400087F3:8)
CALL(ram[0x140005D1C]:8)
```

### `0x1400087F4` `CALL 0x140005350`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400087F9:8)
CALL(ram[0x140005350]:8)
```

### `0x1400087FA` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400087FF:8)
CALL(ram[0x140007938]:8)
```

### `0x1400087FF` `MOV qword ptr [RAX + 0x20],RBX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x20:8)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140008803` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140008808:8)
CALL(ram[0x140007938]:8)
```

### `0x140008808` `MOV RCX,qword ptr [RSP + 0x68]`

```text
unique_9D00:8 = INT_ADD(0x68:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000880D` `MOV qword ptr [RAX + 0x28],RCX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x28:8)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140008811` `CALL 0x140005350`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140008816:8)
CALL(ram[0x140005350]:8)
```

### `0x140008817` `CALL 0x140002c58`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000881C:8)
CALL(ram[0x140002C58]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_7` | [`int4`](types/int4.md) |
| Parameter `param_3` | `PdbFunctionType_4364` |
| Parameter `param_1` | `PdbFunctionType_7579` |
| Parameter `param_5` | `PdbFunctionType_8486` |
| Parameter `param_4` | `PdbFunctionType_8495` |
| Parameter `param_2`<br>Parameter `param_8` | `PdbSimplePointer_6` |
| Parameter `param_6` | [`uint1`](types/uint1.md) |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_140008348/FUN_140008348.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"
#include "types/pdb/vcrt/vcrt.h"
#include "functions/FUN_140002C58/FUN_140002C58.h"
#include "functions/FUN_140005350/FUN_140005350.h"
#include "functions/FUN_140005D1C/FUN_140005D1C.h"
#include "functions/FUN_140005FEC/FUN_140005FEC.h"
#include "functions/FUN_1400060B8/FUN_1400060B8.h"
#include "functions/FUN_1400061A8/FUN_1400061A8.h"
#include "functions/FUN_140006454/FUN_140006454.h"
#include "functions/FUN_1400068CC/FUN_1400068CC.h"
#include "functions/FUN_1400068E0/FUN_1400068E0.h"
#include "functions/FUN_14000690C/FUN_14000690C.h"
#include "functions/FUN_140006E28/FUN_140006E28.h"
#include "functions/FUN_140007938/FUN_140007938.h"
#include "functions/FUN_1400081A0/FUN_1400081A0.h"
#include "functions/FUN_140008D1C/FUN_140008D1C.h"
#include "functions/FUN_140009228/FUN_140009228.h"
#include "functions/FUN_140009B6C/FUN_140009B6C.h"
#include "functions/FUN_14000A76C/FUN_14000A76C.h"
#include "functions/FUN_14000A804/FUN_14000A804.h"
#include "functions/FUN_14000A8F4/FUN_14000A8F4.h"
#include "functions/FUN_14000D790/FUN_14000D790.h"
#include "globals/data/_global/default.h"


/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */

void_t __cdecl FindHandler___FrameHandler3(::EHExceptionRecord_* param_1, uint8* param_2, ::_CONTEXT* param_3, ::_xDISPATCHER_CONTEXT* param_4, ::_s_FuncInfo* param_5, uint1 param_6, int4 param_7, uint8* param_8)

{
  uint1 uVar1;
  bool bVar2;
  int4 iVar3;
  int4 iVar4;
  int4 iVar5;
  vcrt::ptd* pvVar6;
  uint8 uVar7;
  int4 *piVar8;
  uint8 uVar9;
  uint8* puVar10;
  _s_ESTypeList* p_Var11;
  uint4 uVar12;
  uint4 uVar13;
  uint4 uVar14;
  int8 iVar15;
  undefined8 *pxVar16;
  int8 iVar17;
  undefined1 axStackY_168 [32];
  uint1 local_108;
  _CONTEXT* local_100;
  _s_CatchableType* local_e0;
  int8 local_d8;
  uint8* local_d0;
  _s_TryBlockMapEntry _Stack_c8;
  __FrameHandler3::TryBlockMap_ _Stack_b0;
  undefined4 local_a0;
  undefined4 xStack_9c;
  uint4 uStack_98;
  undefined4 xStack_94;
  std::pair___FrameHandler3_TryBlockMap_iterator___FrameHandler3_TryBlockMap_iterator sStack_90;
  std::bad::exception_ sStack_70;
  uint8 local_58;

  local_58 = recode_global___security_cookie ^ reinterpret_cast<uint8>(axStackY_168);
  local_d0 = param_8;
  local_108 = 0;
  iVar3 = FrameHandler3_ns::GetHandlerSearchState(param_2,param_4,param_5);
  if ((-2 < iVar3) && (iVar3 < param_5->maxState)) {
    local_100 = param_3;
    if ((param_1->ExceptionCode == 0xe06d7363) &&
       (((param_1->NumberParameters == 4 && ((param_1->params).magicNumber + 0xe66cfae0 < 3)) &&
        ((param_1->params).pThrowInfo == 0)))) {
      pvVar6 = vcrt::getptd();
      if (pvVar6->_curexception == 0) {
        return;
      }
      pvVar6 = vcrt::getptd();
      param_1 = static_cast<EHExceptionRecord_*>(pvVar6->_curexception);
      pvVar6 = vcrt::getptd();
      local_108 = 1;
      local_100 = static_cast<_CONTEXT*>(pvVar6->_curcontext);
      _SetThrowImageBase((uint8)(param_1->params).pThrowImageBase);
      if (((param_1->ExceptionCode == 0xe06d7363) && (param_1->NumberParameters == 4)) &&
         (((param_1->params).magicNumber + 0xe66cfae0 < 3 && ((param_1->params).pThrowInfo == 0))))
      goto code_r0x000140008817;
      pvVar6 = vcrt::getptd();
      if (pvVar6->_curexcspec != 0) {
        pvVar6 = vcrt::getptd();
        p_Var11 = static_cast<_s_ESTypeList*>(pvVar6->_curexcspec);
        pvVar6 = vcrt::getptd();
        pvVar6->_curexcspec = 0;
        uVar1 = IsInExceptionSpec(param_1,p_Var11);
        if (uVar1 == 0) {
          uVar1 = Is_bad_exception_allowed(p_Var11);
          if (uVar1 == 0) {
                    /* WARNING: Subroutine does not return */
            terminate();
          }
          __DestructExceptionObject(param_1,1);
          std_::bad::exception::exception_(&sStack_70);
                    /* WARNING: Subroutine does not return */
          _CxxThrowException(&sStack_70,(_s__ThrowInfo*)0x1400178d0);
        }
      }
    }
    _Stack_b0._imageBase = param_4->ImageBase;
    _Stack_b0._pFuncInfo = param_5;
    if (((param_1->ExceptionCode == 0xe06d7363) && (param_1->NumberParameters == 4)) &&
       ((param_1->params).magicNumber + 0xe66cfae0 < 3)) {
      if (param_5->nTryBlocks != 0) {
        FrameHandler3_ns::GetRangeOfTrysToCheck(&sStack_90,&_Stack_b0,iVar3,param_4,param_5,param_7);
        local_a0 = re::subpiece<0U, 4U>(sStack_90.first._tryBlockMap);
        xStack_9c = re::subpiece<4U, 4U>(sStack_90.first._tryBlockMap);
        uStack_98 = sStack_90.first._index;
        xStack_94 = re::subpiece<12U, 4U>(sStack_90.first);
        if (sStack_90.first._index < sStack_90.second._index) {
          uVar13 = sStack_90.first._index;
          do {
            uVar9 = 0;
            iVar17 = *(int8 *)(CONCAT44(re::subpiece<4U, 4U>(sStack_90.first._tryBlockMap),
                                        re::subpiece<0U, 4U>(sStack_90.first._tryBlockMap)) + 8);
            iVar15 = (int8)*(int4 *)(*(int8 *)CONCAT44(xStack_9c,local_a0) + 0x10) +
                     (uint8)uVar13 * 0x14;
            piVar8 = (int4 *)(iVar15 + iVar17);
            _Stack_c8.tryLow = *piVar8;
            _Stack_c8.tryHigh = piVar8[1];
            _Stack_c8.catchHigh = piVar8[2];
            _Stack_c8.nCatches = piVar8[3];
            _Stack_c8.dispHandlerArray = *(int4 *)(iVar15 + 0x10 + iVar17);
            if ((_Stack_c8.tryLow <= iVar3) &&
               (iVar3 <= (int4)((uint8)*(undefined8 *)piVar8 >> 0x20))) {
              local_d8 = (int8)_Stack_c8.dispHandlerArray + param_4->ImageBase;
              uVar14 = (uint4)((uint8)*(undefined8 *)(piVar8 + 2) >> 0x20);
              if (uVar14 != 0) {
                do {
                  pxVar16 = (undefined8 *)(local_d8 + uVar9 * 0x14);
                  re::subpiece<0U, 8U>(sStack_70) = *pxVar16;
                  sStack_70._Data._What = (int1*)pxVar16[1];
                  re::subpiece<8U, 4U>(sStack_70._Data) = *(undefined4 *)(local_d8 + 0x10 + uVar9 * 0x14);
                  uVar7 = _GetThrowImageBase();
                  piVar8 = (int4 *)(uVar7 + 4 +
                                   (int8)((param_1->params).pThrowInfo)->pCatchableTypeArray);
                  uVar7 = _GetThrowImageBase();
                  for (iVar5 = *(int4 *)(uVar7 + (int8)((param_1->params).pThrowInfo)->
                                                       pCatchableTypeArray); 0 < iVar5;
                      iVar5 = iVar5 + -1) {
                    uVar7 = _GetThrowImageBase();
                    local_e0 = (_s_CatchableType*)(uVar7 + (int8)*piVar8);
                    iVar4 = TypeMatchHelper___FrameHandler3
                                      ((_s_HandlerType*)&sStack_70,local_e0,
                                       (param_1->params).pThrowInfo);
                    if (iVar4 != 0) {
                      CatchIt___FrameHandler3
                                (param_1,param_2,local_100,param_4,param_5,
                                 (_s_HandlerType*)&sStack_70,local_e0,&_Stack_c8,param_7,
                                 local_d0,local_108,param_6);
                      goto code_r0x00014000868b;
                    }
                    piVar8 = piVar8 + 1;
                  }
                  uVar12 = (int4)uVar9 + 1;
                  uVar9 = (uint8)uVar12;
                } while (uVar12 != uVar14);
              }
            }
code_r0x00014000868b:
            uVar13 = uVar13 + 1;
          } while (uVar13 < sStack_90.second._index);
        }
      }
      if ((0x19930520 < param_5->magicNumber) &&
         (((param_5->dispESTypeList != 0 &&
           (uVar9 = _GetImageBase(), uVar9 + (int8)param_5->dispESTypeList != 0)) ||
          ((((uint4)param_5->EHFlags >> 2 & 1) != 0 &&
           (bVar2 = FrameHandler3_ns::ExecutionInCatch(param_4,param_5), !bVar2)))))) {
        if (((uint4)param_5->EHFlags >> 2 & 1) != 0) {
          pvVar6 = vcrt::getptd();
          pvVar6->_curexception = param_1;
          pvVar6 = vcrt::getptd();
          pvVar6->_curcontext = local_100;
                    /* WARNING: Subroutine does not return */
          terminate();
        }
        if (param_5->dispESTypeList == 0) {
          p_Var11 = 0;
        }
        else {
          uVar9 = _GetImageBase();
          p_Var11 = (_s_ESTypeList*)(uVar9 + (int8)param_5->dispESTypeList);
        }
        uVar1 = IsInExceptionSpec(param_1,p_Var11);
        if (uVar1 == 0) {
          puVar10 = FrameHandler3_ns::GetEstablisherFrame
                              (param_2,param_4,param_5,(uint8*)&local_e0);
          FrameHandler3_ns::UnwindNestedFrames
                    (param_2,param_1,local_100,puVar10,static_cast<void_t*>(nullptr),param_5,-1,-1
                     ,static_cast<_s_HandlerType*>(nullptr),param_4,param_6);
        }
      }
    }
    else if (param_5->nTryBlocks != 0) {
      if (param_6 != 0) goto code_r0x000140008817;
      FindHandlerForForeignException___FrameHandler3
                (param_1,param_2,local_100,param_4,param_5,iVar3,param_7,param_8);
    }
    pvVar6 = vcrt::getptd();
    if (pvVar6->_curexcspec == 0) {
      return;
    }
  }
code_r0x000140008817:
                    /* WARNING: Subroutine does not return */
  abort();
}
```
