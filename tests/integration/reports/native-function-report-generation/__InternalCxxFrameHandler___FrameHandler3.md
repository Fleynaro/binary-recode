# Function `__InternalCxxFrameHandler___FrameHandler3` at `0x1400094AC`

## Function information

- **Entry address:** `0x1400094AC`
- **Name:** `__InternalCxxFrameHandler___FrameHandler3`
- **Namespace:** `Global`
- **Signature:** `::_EXCEPTION_DISPOSITION __cdecl __InternalCxxFrameHandler___FrameHandler3(::EHExceptionRecord_* param_1, uint8* param_2, ::_CONTEXT* param_3, ::_xDISPATCHER_CONTEXT* param_4, ::_s_FuncInfo* param_5, int4 param_6, uint8* param_7, uint1 param_8)`
- **Body ranges:** `0x1400094AC-0x1400096E1`
- **Body address count:** `566`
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
- [__FrameHandler3__FrameUnwindToEmptyState.md](__FrameHandler3__FrameUnwindToEmptyState.md) — `FrameUnwindToEmptyState` at `0x140006020`
- [_GetImageBase.md](_GetImageBase.md) — `_GetImageBase` at `0x1400068CC`
- [_GetThrowImageBase.md](_GetThrowImageBase.md) — `_GetThrowImageBase` at `0x1400068E0`
- [vcrt__getptd.md](vcrt__getptd.md) — `getptd` at `0x140007938`
- [__FrameHandler3__StateFromIp.md](__FrameHandler3__StateFromIp.md) — `StateFromIp` at `0x140007AC0`
- [FindHandler___FrameHandler3.md](FindHandler___FrameHandler3.md) — `FindHandler___FrameHandler3` at `0x140008348`
- [__FrameHandler3__FrameUnwindToState.md](__FrameHandler3__FrameUnwindToState.md) — `FrameUnwindToState_` at `0x14000A2E4`
- [__except_validate_context_record.md](__except_validate_context_record.md) — `__except_validate_context_record` at `0x14000AC14`

### Calling functions

- [__InternalCxxFrameHandlerWrapper___FrameHandler3.md](__InternalCxxFrameHandlerWrapper___FrameHandler3.md) — `__InternalCxxFrameHandlerWrapper___FrameHandler3` at `0x140009978`

</details>

## Low p-code

- **Original instructions:** `143`
- **P-code instructions (operations):** `632`

<details>
<summary>Expand low p-code</summary>

### `0x1400094AC` `MOV RAX,RSP`

```text
RAX = COPY(RSP)
```

### `0x1400094AF` `MOV qword ptr [RAX + 0x8],RBX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x8:8)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x1400094B3` `MOV qword ptr [RAX + 0x10],RBP`

```text
unique_8F00:8 = INT_ADD(RAX, 0x10:8)
unique_D500:8 = COPY(RBP)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x1400094B7` `MOV qword ptr [RAX + 0x18],RSI`

```text
unique_8F00:8 = INT_ADD(RAX, 0x18:8)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x1400094BB` `MOV qword ptr [RAX + 0x20],RDI`

```text
unique_8F00:8 = INT_ADD(RAX, 0x20:8)
unique_D500:8 = COPY(RDI)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x1400094BF` `PUSH R14`

```text
unique_4F900:8 = COPY(R14)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400094C1` `SUB RSP,0x50`

```text
CF = INT_LESS(RSP, 0x50:8)
OF = INT_SBORROW(RSP, 0x50:8)
RSP = INT_SUB(RSP, 0x50:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400094C5` `MOV RDI,RCX`

```text
RDI = COPY(RCX)
```

### `0x1400094C8` `MOV RSI,R9`

```text
RSI = COPY(R9)
```

### `0x1400094CB` `MOV RCX,R8`

```text
RCX = COPY(R8)
```

### `0x1400094CE` `MOV R14,R8`

```text
R14 = COPY(R8)
```

### `0x1400094D1` `MOV RBP,RDX`

```text
RBP = COPY(RDX)
```

### `0x1400094D4` `CALL 0x14000ac14`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400094D9:8)
CALL(ram[0x14000AC14]:8)
```

### `0x1400094D9` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400094DE:8)
CALL(ram[0x140007938]:8)
```

### `0x1400094DE` `MOV RBX,qword ptr [RSP + 0x80]`

```text
unique_A600:8 = INT_ADD(0x80:8, RSP)
unique_23E00:8 = LOAD(ram, unique_A600:8)
RBX = COPY(unique_23E00:8)
```

### `0x1400094E6` `MOV ECX,0x80000029`

```text
RCX = COPY(0x80000029:8)
```

### `0x1400094EB` `MOV EDX,0x80000026`

```text
RDX = COPY(0x80000026:8)
```

### `0x1400094F0` `CMP dword ptr [RAX + 0x40],0x0`

```text
unique_8F00:8 = INT_ADD(RAX, 0x40:8)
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

### `0x1400094F4` `JNZ 0x14000952e`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000952E]:8, unique_24F00:1)
```

### `0x1400094F6` `CMP dword ptr [RDI],0xe06d7363`

```text
unique_23D00:4 = LOAD(ram, RDI)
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

### `0x1400094FC` `JZ 0x14000952e`

```text
CBRANCH(ram[0x14000952E]:8, ZF)
```

### `0x1400094FE` `CMP dword ptr [RDI],ECX`

```text
unique_23D00:4 = LOAD(ram, RDI)
unique_79700:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_79700:4, ECX)
OF = INT_SBORROW(unique_79700:4, ECX)
unique_79900:4 = INT_SUB(unique_79700:4, ECX)
SF = INT_SLESS(unique_79900:4, 0x0:4)
ZF = INT_EQUAL(unique_79900:4, 0x0:4)
unique_58300:4 = INT_AND(unique_79900:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140009500` `JNZ 0x140009512`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140009512]:8, unique_24F00:1)
```

### `0x140009502` `CMP dword ptr [RDI + 0x18],0xf`

```text
unique_8F00:8 = INT_ADD(RDI, 0x18:8)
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

### `0x140009506` `JNZ 0x140009516`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140009516]:8, unique_24F00:1)
```

### `0x140009508` `CMP qword ptr [RDI + 0x60],0x19930520`

```text
unique_8F00:8 = INT_ADD(RDI, 0x60:8)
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

### `0x140009510` `JZ 0x14000952e`

```text
CBRANCH(ram[0x14000952E]:8, ZF)
```

### `0x140009512` `CMP dword ptr [RDI],EDX`

```text
unique_23D00:4 = LOAD(ram, RDI)
unique_79700:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_79700:4, EDX)
OF = INT_SBORROW(unique_79700:4, EDX)
unique_79900:4 = INT_SUB(unique_79700:4, EDX)
SF = INT_SLESS(unique_79900:4, 0x0:4)
ZF = INT_EQUAL(unique_79900:4, 0x0:4)
unique_58300:4 = INT_AND(unique_79900:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140009514` `JZ 0x14000952e`

```text
CBRANCH(ram[0x14000952E]:8, ZF)
```

### `0x140009516` `MOV EAX,dword ptr [RBX]`

```text
unique_23D00:4 = LOAD(ram, RBX)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140009518` `AND EAX,0x1fffffff`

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

### `0x14000951D` `CMP EAX,0x19930522`

```text
CF = INT_LESS(EAX, 0x19930522:4)
OF = INT_SBORROW(EAX, 0x19930522:4)
unique_77900:4 = INT_SUB(EAX, 0x19930522:4)
SF = INT_SLESS(unique_77900:4, 0x0:4)
ZF = INT_EQUAL(unique_77900:4, 0x0:4)
unique_58300:4 = INT_AND(unique_77900:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140009522` `JC 0x14000952e`

```text
CBRANCH(ram[0x14000952E]:8, CF)
```

### `0x140009524` `TEST byte ptr [RBX + 0x24],0x1`

```text
unique_8F00:8 = INT_ADD(RBX, 0x24:8)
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

### `0x140009528` `JNZ 0x1400096bd`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x1400096BD]:8, unique_24F00:1)
```

### `0x14000952E` `TEST byte ptr [RDI + 0x4],0x66`

```text
unique_8F00:8 = INT_ADD(RDI, 0x4:8)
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

### `0x140009532` `JZ 0x1400095c6`

```text
CBRANCH(ram[0x1400095C6]:8, ZF)
```

### `0x140009538` `CMP dword ptr [RBX + 0x4],0x0`

```text
unique_8F00:8 = INT_ADD(RBX, 0x4:8)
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

### `0x14000953C` `JZ 0x1400096bd`

```text
CBRANCH(ram[0x1400096BD]:8, ZF)
```

### `0x140009542` `CMP dword ptr [RSP + 0x88],0x0`

```text
unique_A600:8 = INT_ADD(0x88:8, RSP)
unique_23D00:4 = LOAD(ram, unique_A600:8)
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

### `0x14000954A` `JNZ 0x1400096bd`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x1400096BD]:8, unique_24F00:1)
```

### `0x140009550` `TEST byte ptr [RDI + 0x4],0x20`

```text
unique_8F00:8 = INT_ADD(RDI, 0x4:8)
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

### `0x140009554` `JZ 0x1400095b3`

```text
CBRANCH(ram[0x1400095B3]:8, ZF)
```

### `0x140009556` `CMP dword ptr [RDI],EDX`

```text
unique_23D00:4 = LOAD(ram, RDI)
unique_79700:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_79700:4, EDX)
OF = INT_SBORROW(unique_79700:4, EDX)
unique_79900:4 = INT_SUB(unique_79700:4, EDX)
SF = INT_SLESS(unique_79900:4, 0x0:4)
ZF = INT_EQUAL(unique_79900:4, 0x0:4)
unique_58300:4 = INT_AND(unique_79900:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140009558` `JNZ 0x140009591`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140009591]:8, unique_24F00:1)
```

### `0x14000955A` `MOV R8,qword ptr [RSI + 0x20]`

```text
unique_8F00:8 = INT_ADD(RSI, 0x20:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
R8 = COPY(unique_23E00:8)
```

### `0x14000955E` `MOV RDX,RSI`

```text
RDX = COPY(RSI)
```

### `0x140009561` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x140009564` `CALL 0x140007ac0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140009569:8)
CALL(ram[0x140007AC0]:8)
```

### `0x140009569` `CMP EAX,-0x1`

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

### `0x14000956C` `JL 0x1400096dd`

```text
unique_25A00:1 = INT_NOTEQUAL(OF, SF)
CBRANCH(ram[0x1400096DD]:8, unique_25A00:1)
```

### `0x140009572` `CMP EAX,dword ptr [RBX + 0x4]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x4:8)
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

### `0x140009575` `JGE 0x1400096dd`

```text
unique_25C00:1 = INT_EQUAL(OF, SF)
CBRANCH(ram[0x1400096DD]:8, unique_25C00:1)
```

### `0x14000957B` `MOV R9D,EAX`

```text
R9D = COPY(EAX)
R9 = INT_ZEXT(R9D)
```

### `0x14000957E` `MOV RCX,RBP`

```text
RCX = COPY(RBP)
```

### `0x140009581` `MOV RDX,RSI`

```text
RDX = COPY(RSI)
```

### `0x140009584` `MOV R8,RBX`

```text
R8 = COPY(RBX)
```

### `0x140009587` `CALL 0x14000a2e4`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000958C:8)
CALL(ram[0x14000A2E4]:8)
```

### `0x14000958C` `JMP 0x1400096bd`

```text
BRANCH(ram[0x1400096BD]:8)
```

### `0x140009591` `CMP dword ptr [RDI],ECX`

```text
unique_23D00:4 = LOAD(ram, RDI)
unique_79700:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_79700:4, ECX)
OF = INT_SBORROW(unique_79700:4, ECX)
unique_79900:4 = INT_SUB(unique_79700:4, ECX)
SF = INT_SLESS(unique_79900:4, 0x0:4)
ZF = INT_EQUAL(unique_79900:4, 0x0:4)
unique_58300:4 = INT_AND(unique_79900:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140009593` `JNZ 0x1400095b3`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x1400095B3]:8, unique_24F00:1)
```

### `0x140009595` `MOV R9D,dword ptr [RDI + 0x38]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x38:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
R9D = COPY(unique_23D00:4)
R9 = INT_ZEXT(R9D)
```

### `0x140009599` `CMP R9D,-0x1`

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

### `0x14000959D` `JL 0x1400096dd`

```text
unique_25A00:1 = INT_NOTEQUAL(OF, SF)
CBRANCH(ram[0x1400096DD]:8, unique_25A00:1)
```

### `0x1400095A3` `CMP R9D,dword ptr [RBX + 0x4]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x4:8)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_7A600:4 = COPY(unique_D400:4)
CF = INT_LESS(R9D, unique_7A600:4)
OF = INT_SBORROW(R9D, unique_7A600:4)
unique_7A800:4 = INT_SUB(R9D, unique_7A600:4)
SF = INT_SLESS(unique_7A800:4, 0x0:4)
ZF = INT_EQUAL(unique_7A800:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A800:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400095A7` `JGE 0x1400096dd`

```text
unique_25C00:1 = INT_EQUAL(OF, SF)
CBRANCH(ram[0x1400096DD]:8, unique_25C00:1)
```

### `0x1400095AD` `MOV RCX,qword ptr [RDI + 0x28]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x28:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x1400095B1` `JMP 0x140009581`

```text
BRANCH(ram[0x140009581]:8)
```

### `0x1400095B3` `MOV R8,RBX`

```text
R8 = COPY(RBX)
```

### `0x1400095B6` `MOV RDX,RSI`

```text
RDX = COPY(RSI)
```

### `0x1400095B9` `MOV RCX,RBP`

```text
RCX = COPY(RBP)
```

### `0x1400095BC` `CALL 0x140006020`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400095C1:8)
CALL(ram[0x140006020]:8)
```

### `0x1400095C1` `JMP 0x1400096bd`

```text
BRANCH(ram[0x1400096BD]:8)
```

### `0x1400095C6` `CMP dword ptr [RBX + 0xc],0x0`

```text
unique_8F00:8 = INT_ADD(RBX, 0xC:8)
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

### `0x1400095CA` `JNZ 0x14000960e`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000960E]:8, unique_24F00:1)
```

### `0x1400095CC` `MOV EAX,dword ptr [RBX]`

```text
unique_23D00:4 = LOAD(ram, RBX)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x1400095CE` `AND EAX,0x1fffffff`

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

### `0x1400095D3` `CMP EAX,0x19930521`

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

### `0x1400095D8` `JC 0x1400095ee`

```text
CBRANCH(ram[0x1400095EE]:8, CF)
```

### `0x1400095DA` `CMP dword ptr [RBX + 0x20],0x0`

```text
unique_8F00:8 = INT_ADD(RBX, 0x20:8)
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

### `0x1400095DE` `JZ 0x1400095ee`

```text
CBRANCH(ram[0x1400095EE]:8, ZF)
```

### `0x1400095E0` `CALL 0x1400068cc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400095E5:8)
CALL(ram[0x1400068CC]:8)
```

### `0x1400095E5` `MOVSXD RCX,dword ptr [RBX + 0x20]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x20:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RCX = INT_SEXT(unique_23D00:4)
```

### `0x1400095E9` `ADD RAX,RCX`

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

### `0x1400095EC` `JNZ 0x14000960e`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000960E]:8, unique_24F00:1)
```

### `0x1400095EE` `MOV EAX,dword ptr [RBX]`

```text
unique_23D00:4 = LOAD(ram, RBX)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x1400095F0` `AND EAX,0x1fffffff`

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

### `0x1400095F5` `CMP EAX,0x19930522`

```text
CF = INT_LESS(EAX, 0x19930522:4)
OF = INT_SBORROW(EAX, 0x19930522:4)
unique_77900:4 = INT_SUB(EAX, 0x19930522:4)
SF = INT_SLESS(unique_77900:4, 0x0:4)
ZF = INT_EQUAL(unique_77900:4, 0x0:4)
unique_58300:4 = INT_AND(unique_77900:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400095FA` `JC 0x1400096bd`

```text
CBRANCH(ram[0x1400096BD]:8, CF)
```

### `0x140009600` `MOV EAX,dword ptr [RBX + 0x24]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x24:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140009603` `SHR EAX,0x2`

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

### `0x140009606` `TEST AL,0x1`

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

### `0x140009608` `JZ 0x1400096bd`

```text
CBRANCH(ram[0x1400096BD]:8, ZF)
```

### `0x14000960E` `CMP dword ptr [RDI],0xe06d7363`

```text
unique_23D00:4 = LOAD(ram, RDI)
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

### `0x140009614` `JNZ 0x140009684`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140009684]:8, unique_24F00:1)
```

### `0x140009616` `CMP dword ptr [RDI + 0x18],0x3`

```text
unique_8F00:8 = INT_ADD(RDI, 0x18:8)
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

### `0x14000961A` `JC 0x140009684`

```text
CBRANCH(ram[0x140009684]:8, CF)
```

### `0x14000961C` `CMP dword ptr [RDI + 0x20],0x19930522`

```text
unique_8F00:8 = INT_ADD(RDI, 0x20:8)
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

### `0x140009623` `JBE 0x140009684`

```text
unique_25100:1 = BOOL_OR(CF, ZF)
CBRANCH(ram[0x140009684]:8, unique_25100:1)
```

### `0x140009625` `MOV RAX,qword ptr [RDI + 0x30]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x30:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x140009629` `CMP dword ptr [RAX + 0x8],0x0`

```text
unique_8F00:8 = INT_ADD(RAX, 0x8:8)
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

### `0x14000962D` `JZ 0x140009684`

```text
CBRANCH(ram[0x140009684]:8, ZF)
```

### `0x14000962F` `CALL 0x1400068e0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140009634:8)
CALL(ram[0x1400068E0]:8)
```

### `0x140009634` `MOV RCX,qword ptr [RDI + 0x30]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x30:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x140009638` `MOV R10,RAX`

```text
R10 = COPY(RAX)
```

### `0x14000963B` `MOVSXD RDX,dword ptr [RCX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RCX, 0x8:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RDX = INT_SEXT(unique_23D00:4)
```

### `0x14000963F` `ADD R10,RDX`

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

### `0x140009642` `JZ 0x140009684`

```text
CBRANCH(ram[0x140009684]:8, ZF)
```

### `0x140009644` `MOVZX ECX,byte ptr [RSP + 0x98]`

```text
unique_A600:8 = INT_ADD(0x98:8, RSP)
unique_23B00:1 = LOAD(ram, unique_A600:8)
ECX = INT_ZEXT(unique_23B00:1)
RCX = INT_ZEXT(ECX)
```

### `0x14000964C` `MOV R9,RSI`

```text
R9 = COPY(RSI)
```

### `0x14000964F` `MOV EAX,dword ptr [RSP + 0x88]`

```text
unique_A600:8 = INT_ADD(0x88:8, RSP)
unique_23D00:4 = LOAD(ram, unique_A600:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140009656` `MOV R8,R14`

```text
R8 = COPY(R14)
```

### `0x140009659` `MOV dword ptr [RSP + 0x38],ECX`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_D400:4 = COPY(ECX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x14000965D` `MOV RDX,RBP`

```text
RDX = COPY(RBP)
```

### `0x140009660` `MOV RCX,qword ptr [RSP + 0x90]`

```text
unique_A600:8 = INT_ADD(0x90:8, RSP)
unique_23E00:8 = LOAD(ram, unique_A600:8)
RCX = COPY(unique_23E00:8)
```

### `0x140009668` `MOV qword ptr [RSP + 0x30],RCX`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000966D` `MOV RCX,RDI`

```text
RCX = COPY(RDI)
```

### `0x140009670` `MOV dword ptr [RSP + 0x28],EAX`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140009674` `MOV RAX,R10`

```text
RAX = COPY(R10)
```

### `0x140009677` `MOV qword ptr [RSP + 0x20],RBX`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000967C` `CALL qword ptr [0x14000e1f0]`

```text
unique_75000:8 = COPY(ram[0x14000E1F0]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140009682:8)
CALLIND(unique_75000:8)
```

### `0x140009682` `JMP 0x1400096c2`

```text
BRANCH(ram[0x1400096C2]:8)
```

### `0x140009684` `MOV RAX,qword ptr [RSP + 0x90]`

```text
unique_A600:8 = INT_ADD(0x90:8, RSP)
unique_23E00:8 = LOAD(ram, unique_A600:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000968C` `MOV R9,RSI`

```text
R9 = COPY(RSI)
```

### `0x14000968F` `MOV qword ptr [RSP + 0x38],RAX`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140009694` `MOV R8,R14`

```text
R8 = COPY(R14)
```

### `0x140009697` `MOV EAX,dword ptr [RSP + 0x88]`

```text
unique_A600:8 = INT_ADD(0x88:8, RSP)
unique_23D00:4 = LOAD(ram, unique_A600:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000969E` `MOV RDX,RBP`

```text
RDX = COPY(RBP)
```

### `0x1400096A1` `MOV dword ptr [RSP + 0x30],EAX`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x1400096A5` `MOV RCX,RDI`

```text
RCX = COPY(RDI)
```

### `0x1400096A8` `MOV AL,byte ptr [RSP + 0x98]`

```text
unique_A600:8 = INT_ADD(0x98:8, RSP)
unique_23B00:1 = LOAD(ram, unique_A600:8)
AL = COPY(unique_23B00:1)
```

### `0x1400096AF` `MOV byte ptr [RSP + 0x28],AL`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D200:1 = COPY(AL)
STORE(ram, unique_9D00:8, unique_D200:1)
```

### `0x1400096B3` `MOV qword ptr [RSP + 0x20],RBX`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x1400096B8` `CALL 0x140008348`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400096BD:8)
CALL(ram[0x140008348]:8)
```

### `0x1400096BD` `MOV EAX,0x1`

```text
RAX = COPY(0x1:8)
```

### `0x1400096C2` `MOV RBX,qword ptr [RSP + 0x60]`

```text
unique_9D00:8 = INT_ADD(0x60:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x1400096C7` `MOV RBP,qword ptr [RSP + 0x68]`

```text
unique_9D00:8 = INT_ADD(0x68:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBP = COPY(unique_23E00:8)
```

### `0x1400096CC` `MOV RSI,qword ptr [RSP + 0x70]`

```text
unique_9D00:8 = INT_ADD(0x70:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RSI = COPY(unique_23E00:8)
```

### `0x1400096D1` `MOV RDI,qword ptr [RSP + 0x78]`

```text
unique_9D00:8 = INT_ADD(0x78:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RDI = COPY(unique_23E00:8)
```

### `0x1400096D6` `ADD RSP,0x50`

```text
CF = INT_CARRY(RSP, 0x50:8)
OF = INT_SCARRY(RSP, 0x50:8)
RSP = INT_ADD(RSP, 0x50:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400096DA` `POP R14`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R14 = COPY(unique_A7200:8)
```

### `0x1400096DC` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x1400096DD` `CALL 0x140002c58`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400096E2:8)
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
| Parameter `param_5` | `PdbFunctionType_8486` |
| Parameter `param_4` | `PdbFunctionType_8495` |
| Parameter `param_2`<br>Parameter `param_7` | `PdbSimplePointer_6` |
| Parameter `param_8` | [`uint1`](types/uint1.md) |

## Decompiled C

```c
#include "functions/FUN_1400094AC/FUN_1400094AC.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"
#include "types/pdb/vcrt/vcrt.h"
#include "functions/FUN_140002C58/FUN_140002C58.h"
#include "functions/FUN_140006020/FUN_140006020.h"
#include "functions/FUN_1400068CC/FUN_1400068CC.h"
#include "functions/FUN_1400068E0/FUN_1400068E0.h"
#include "functions/FUN_140007938/FUN_140007938.h"
#include "functions/FUN_140007AC0/FUN_140007AC0.h"
#include "functions/FUN_140008348/FUN_140008348.h"
#include "functions/FUN_14000A2E4/FUN_14000A2E4.h"
#include "functions/FUN_14000AC14/FUN_14000AC14.h"
#include "globals/rdata/guard/default.h"


::_EXCEPTION_DISPOSITION __cdecl __InternalCxxFrameHandler___FrameHandler3(::EHExceptionRecord_* param_1, uint8* param_2, ::_CONTEXT* param_3, ::_xDISPATCHER_CONTEXT* param_4, ::_s_FuncInfo* param_5, int4 param_6, uint8* param_7, uint1 param_8)

{
  int4 iVar1;
  _EXCEPTION_DISPOSITION _Var2;
  vcrt::ptd* pvVar3;
  uint8 uVar4;
  undefined8 local_20;
  undefined4 xVar5;

  xVar5 = (undefined4)((uint8)local_20 >> 0x20);
  __except_validate_context_record(param_3);
  pvVar3 = vcrt::getptd();
  if ((pvVar3->_cxxReThrow == 0) && (param_1->ExceptionCode != 0xe06d7363)) {
    if (param_1->ExceptionCode == 0x80000029) {
      if (param_1->NumberParameters == 0xf) {
        if (*(int8 *)&param_1[1].params == 0x19930520) goto code_r0x00014000952e;
        goto code_r0x000140009512;
      }
    }
    else {
code_r0x000140009512:
      if (param_1->ExceptionCode == 0x80000026) goto code_r0x00014000952e;
    }
    if ((0x19930521 < param_5->magicNumber) && ((param_5->EHFlags & 1) != 0)) {
      return ::_EXCEPTION_DISPOSITION::ExceptionContinueSearch;
    }
  }
code_r0x00014000952e:
  if ((param_1->ExceptionFlags & 0x66) == 0) {
    if ((param_5->nTryBlocks == 0) &&
       (((param_5->magicNumber < 0x19930521 || (param_5->dispESTypeList == 0)) ||
        (uVar4 = _GetImageBase(), uVar4 + (int8)param_5->dispESTypeList == 0)))) {
      if (param_5->magicNumber < 0x19930522) {
        return ::_EXCEPTION_DISPOSITION::ExceptionContinueSearch;
      }
      if (((uint4)param_5->EHFlags >> 2 & 1) == 0) {
        return ::_EXCEPTION_DISPOSITION::ExceptionContinueSearch;
      }
    }
    if (((param_1->ExceptionCode == 0xe06d7363) && (2 < param_1->NumberParameters)) &&
       ((0x19930522 < (param_1->params).magicNumber &&
        ((((param_1->params).pThrowInfo)->pForwardCompat != 0 &&
         (uVar4 = _GetThrowImageBase(),
         uVar4 + (int8)((param_1->params).pThrowInfo)->pForwardCompat != 0)))))) {
      _Var2 = (*::re::unverified_call_target
                          (reinterpret_cast
                           <_EXCEPTION_DISPOSITION
                            (*)(EHExceptionRecord_*,uint8*,_CONTEXT*,_xDISPATCHER_CONTEXT*,
                                _s_FuncInfo*,int4,uint8*,uint8)>(guard::dispatch_icall_fptr)))
                        (param_1,param_2,param_3,param_4,param_5,param_6,param_7,
                         CONCAT44(xVar5,(uint4)param_8));
      return _Var2;
    }
    FindHandler___FrameHandler3(param_1,param_2,param_3,param_4,param_5,param_8,param_6,param_7);
    return ::_EXCEPTION_DISPOSITION::ExceptionContinueSearch;
  }
  if (param_5->maxState == 0) {
    return ::_EXCEPTION_DISPOSITION::ExceptionContinueSearch;
  }
  if (param_6 != 0) {
    return ::_EXCEPTION_DISPOSITION::ExceptionContinueSearch;
  }
  if ((param_1->ExceptionFlags & 0x20) == 0) {
code_r0x0001400095b3:
    __FrameHandler3::FrameUnwindToEmptyState(param_2,param_4,param_5);
  }
  else {
    if (param_1->ExceptionCode == 0x80000026) {
      iVar1 = __FrameHandler3::StateFromIp(param_5,param_4,param_4->TargetIp);
      if ((iVar1 < -1) || (param_5->maxState <= iVar1)) {
code_r0x0001400096dd:
                    /* WARNING: Subroutine does not return */
        abort();
      }
    }
    else {
      if (param_1->ExceptionCode != 0x80000029) goto code_r0x0001400095b3;
      iVar1 = *(int4 *)&(param_1->params).pThrowImageBase;
      if ((iVar1 < -1) || (param_5->maxState <= iVar1)) goto code_r0x0001400096dd;
      param_2 = static_cast<uint8*>((param_1->params).pExceptionObject);
    }
    __FrameHandler3::FrameUnwindToState_(param_2,param_4,param_5,iVar1);
  }
  return ::_EXCEPTION_DISPOSITION::ExceptionContinueSearch;
}
```
