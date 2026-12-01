# Function `__FrameHandler3::CxxCallCatchBlock_` at `0x140009C5C`

## Function information

- **Entry address:** `0x140009C5C`
- **Name:** `__FrameHandler3::CxxCallCatchBlock_`
- **Namespace:** `__FrameHandler3`
- **Signature:** `void_t* __cdecl CxxCallCatchBlock_(::_EXCEPTION_RECORD* param_1)`
- **Body ranges:** `0x140009C5C-0x140009D55, 0x140009DCE-0x140009E45`
- **Body address count:** `370`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `7`
- **Calling functions:** `0`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [_CreateFrameInfo.md](_CreateFrameInfo.md) — `_CreateFrameInfo` at `0x14000683C`
- [_FindAndUnlinkFrame.md](_FindAndUnlinkFrame.md) — `_FindAndUnlinkFrame` at `0x140006878`
- [__DestructExceptionObject.md](__DestructExceptionObject.md) — `__DestructExceptionObject` at `0x140006E28`
- [_IsExceptionObjectToBeDestroyed.md](_IsExceptionObjectToBeDestroyed.md) — `_IsExceptionObjectToBeDestroyed` at `0x140006E9C`
- [vcrt__getptd.md](vcrt__getptd.md) — `getptd` at `0x140007938`
- [__except_validate_context_record.md](__except_validate_context_record.md) — `__except_validate_context_record` at `0x14000AC14`
- [_CallSettingFrame.md](_CallSettingFrame.md) — `_CallSettingFrame` at `0x14000AE50`

### Calling functions

- None

</details>

## Low p-code

- **Original instructions:** `93`
- **P-code instructions (operations):** `364`

<details>
<summary>Expand low p-code</summary>

### `0x140009C5C` `PUSH RBX`

```text
unique_4F900:8 = COPY(RBX)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140009C5E` `PUSH RSI`

```text
unique_4F900:8 = COPY(RSI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140009C5F` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140009C60` `PUSH R12`

```text
unique_4F900:8 = COPY(R12)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140009C62` `PUSH R13`

```text
unique_4F900:8 = COPY(R13)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140009C64` `PUSH R14`

```text
unique_4F900:8 = COPY(R14)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140009C66` `PUSH R15`

```text
unique_4F900:8 = COPY(R15)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140009C68` `SUB RSP,0x70`

```text
CF = INT_LESS(RSP, 0x70:8)
OF = INT_SBORROW(RSP, 0x70:8)
RSP = INT_SUB(RSP, 0x70:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140009C6C` `MOV RDI,RCX`

```text
RDI = COPY(RCX)
```

### `0x140009C6F` `XOR R15D,R15D`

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

### `0x140009C72` `MOV dword ptr [RSP + 0x20],R15D`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D400:4 = COPY(R15D)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140009C77` `AND dword ptr [RSP + 0xb0],R15D`

```text
unique_A600:8 = INT_ADD(0xB0:8, RSP)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D400:4 = LOAD(ram, unique_A600:8)
unique_D400:4 = INT_AND(unique_D400:4, R15D)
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

### `0x140009C7F` `AND qword ptr [RSP + 0x28],R15`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D500:8 = LOAD(ram, unique_9D00:8)
unique_D500:8 = INT_AND(unique_D500:8, R15)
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

### `0x140009C84` `AND qword ptr [RSP + 0xc8],R15`

```text
unique_A600:8 = INT_ADD(0xC8:8, RSP)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D500:8 = LOAD(ram, unique_A600:8)
unique_D500:8 = INT_AND(unique_D500:8, R15)
STORE(ram, unique_A600:8, unique_D500:8)
unique_D500:8 = LOAD(ram, unique_A600:8)
SF = INT_SLESS(unique_D500:8, 0x0:8)
unique_D500:8 = LOAD(ram, unique_A600:8)
ZF = INT_EQUAL(unique_D500:8, 0x0:8)
unique_D500:8 = LOAD(ram, unique_A600:8)
unique_58300:8 = INT_AND(unique_D500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140009C8C` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140009C91:8)
CALL(ram[0x140007938]:8)
```

### `0x140009C91` `MOV R13,qword ptr [RAX + 0x28]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x28:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
R13 = COPY(unique_23E00:8)
```

### `0x140009C95` `MOV qword ptr [RSP + 0x40],R13`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_D500:8 = COPY(R13)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140009C9A` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140009C9F:8)
CALL(ram[0x140007938]:8)
```

### `0x140009C9F` `MOV RAX,qword ptr [RAX + 0x20]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x20:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x140009CA3` `MOV qword ptr [RSP + 0xc0],RAX`

```text
unique_A600:8 = INT_ADD(0xC0:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_A600:8, unique_D500:8)
```

### `0x140009CAB` `MOV RSI,qword ptr [RDI + 0x50]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x50:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RSI = COPY(unique_23E00:8)
```

### `0x140009CAF` `MOV qword ptr [RSP + 0xb8],RSI`

```text
unique_A600:8 = INT_ADD(0xB8:8, RSP)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_A600:8, unique_D500:8)
```

### `0x140009CB7` `MOV RAX,qword ptr [RDI + 0x48]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x48:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x140009CBB` `MOV qword ptr [RSP + 0x30],RAX`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140009CC0` `MOV RBX,qword ptr [RDI + 0x40]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x40:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RBX = COPY(unique_23E00:8)
```

### `0x140009CC4` `MOV RAX,qword ptr [RDI + 0x30]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x30:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x140009CC8` `MOV qword ptr [RSP + 0x48],RAX`

```text
unique_9D00:8 = INT_ADD(0x48:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140009CCD` `MOV R14,qword ptr [RDI + 0x28]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x28:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
R14 = COPY(unique_23E00:8)
```

### `0x140009CD1` `MOV qword ptr [RSP + 0x50],R14`

```text
unique_9D00:8 = INT_ADD(0x50:8, RSP)
unique_D500:8 = COPY(R14)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140009CD6` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x140009CD9` `CALL 0x14000ac14`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140009CDE:8)
CALL(ram[0x14000AC14]:8)
```

### `0x140009CDE` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140009CE3:8)
CALL(ram[0x140007938]:8)
```

### `0x140009CE3` `MOV qword ptr [RAX + 0x20],RSI`

```text
unique_8F00:8 = INT_ADD(RAX, 0x20:8)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140009CE7` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140009CEC:8)
CALL(ram[0x140007938]:8)
```

### `0x140009CEC` `MOV qword ptr [RAX + 0x28],RBX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x28:8)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140009CF0` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140009CF5:8)
CALL(ram[0x140007938]:8)
```

### `0x140009CF5` `MOV RDX,qword ptr [RAX + 0x20]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x20:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RDX = COPY(unique_23E00:8)
```

### `0x140009CF9` `MOV RDX,qword ptr [RDX + 0x28]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x28:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RDX = COPY(unique_23E00:8)
```

### `0x140009CFD` `LEA RCX,[RSP + 0x60]`

```text
unique_9D00:8 = INT_ADD(0x60:8, RSP)
RCX = COPY(unique_9D00:8)
```

### `0x140009D02` `CALL 0x14000683c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140009D07:8)
CALL(ram[0x14000683C]:8)
```

### `0x140009D07` `MOV R12,RAX`

```text
R12 = COPY(RAX)
```

### `0x140009D0A` `MOV qword ptr [RSP + 0x38],RAX`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140009D0F` `CMP qword ptr [RDI + 0x58],R15`

```text
unique_8F00:8 = INT_ADD(RDI, 0x58:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
unique_79A00:8 = COPY(unique_23E00:8)
CF = INT_LESS(unique_79A00:8, R15)
OF = INT_SBORROW(unique_79A00:8, R15)
unique_79C00:8 = INT_SUB(unique_79A00:8, R15)
SF = INT_SLESS(unique_79C00:8, 0x0:8)
ZF = INT_EQUAL(unique_79C00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79C00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140009D13` `JZ 0x140009d31`

```text
CBRANCH(ram[0x140009D31]:8, ZF)
```

### `0x140009D15` `MOV dword ptr [RSP + 0xb0],0x1`

```text
unique_A600:8 = INT_ADD(0xB0:8, RSP)
unique_D400:4 = COPY(0x1:4)
STORE(ram, unique_A600:8, unique_D400:4)
```

### `0x140009D20` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140009D25:8)
CALL(ram[0x140007938]:8)
```

### `0x140009D25` `MOV RCX,qword ptr [RAX + 0x70]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x70:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x140009D29` `MOV qword ptr [RSP + 0xc8],RCX`

```text
unique_A600:8 = INT_ADD(0xC8:8, RSP)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_A600:8, unique_D500:8)
```

### `0x140009D31` `MOV R8D,0x100`

```text
R8 = COPY(0x100:8)
```

### `0x140009D37` `MOV RDX,R14`

```text
RDX = COPY(R14)
```

### `0x140009D3A` `MOV RCX,qword ptr [RSP + 0x48]`

```text
unique_9D00:8 = INT_ADD(0x48:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RCX = COPY(unique_23E00:8)
```

### `0x140009D3F` `CALL 0x14000ae50`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140009D44:8)
CALL(ram[0x14000AE50]:8)
```

### `0x140009D44` `MOV RBX,RAX`

```text
RBX = COPY(RAX)
```

### `0x140009D47` `MOV qword ptr [RSP + 0x28],RAX`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140009D4C` `MOV RDI,qword ptr [RSP + 0xc0]`

```text
unique_A600:8 = INT_ADD(0xC0:8, RSP)
unique_23E00:8 = LOAD(ram, unique_A600:8)
RDI = COPY(unique_23E00:8)
```

### `0x140009D54` `JMP 0x140009dce`

```text
BRANCH(ram[0x140009DCE]:8)
```

### `0x140009DCE` `MOV RCX,R12`

```text
RCX = COPY(R12)
```

### `0x140009DD1` `CALL 0x140006878`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140009DD6:8)
CALL(ram[0x140006878]:8)
```

### `0x140009DD6` `TEST R15D,R15D`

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

### `0x140009DD9` `JNZ 0x140009e0d`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140009E0D]:8, unique_24F00:1)
```

### `0x140009DDB` `CMP dword ptr [RSI],0xe06d7363`

```text
unique_23D00:4 = LOAD(ram, RSI)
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

### `0x140009DE1` `JNZ 0x140009e0d`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140009E0D]:8, unique_24F00:1)
```

### `0x140009DE3` `CMP dword ptr [RSI + 0x18],0x4`

```text
unique_8F00:8 = INT_ADD(RSI, 0x18:8)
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

### `0x140009DE7` `JNZ 0x140009e0d`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140009E0D]:8, unique_24F00:1)
```

### `0x140009DE9` `MOV EAX,dword ptr [RSI + 0x20]`

```text
unique_8F00:8 = INT_ADD(RSI, 0x20:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140009DEC` `SUB EAX,0x19930520`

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

### `0x140009DF1` `CMP EAX,0x2`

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

### `0x140009DF4` `JA 0x140009e0d`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x140009E0D]:8, unique_25400:1)
```

### `0x140009DF6` `MOV RCX,qword ptr [RSI + 0x28]`

```text
unique_8F00:8 = INT_ADD(RSI, 0x28:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x140009DFA` `CALL 0x140006e9c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140009DFF:8)
CALL(ram[0x140006E9C]:8)
```

### `0x140009DFF` `TEST EAX,EAX`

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

### `0x140009E01` `JZ 0x140009e0d`

```text
CBRANCH(ram[0x140009E0D]:8, ZF)
```

### `0x140009E03` `MOV DL,0x1`

```text
DL = COPY(0x1:1)
```

### `0x140009E05` `MOV RCX,RSI`

```text
RCX = COPY(RSI)
```

### `0x140009E08` `CALL 0x140006e28`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140009E0D:8)
CALL(ram[0x140006E28]:8)
```

### `0x140009E0D` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140009E12:8)
CALL(ram[0x140007938]:8)
```

### `0x140009E12` `MOV qword ptr [RAX + 0x20],RDI`

```text
unique_8F00:8 = INT_ADD(RAX, 0x20:8)
unique_D500:8 = COPY(RDI)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140009E16` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140009E1B:8)
CALL(ram[0x140007938]:8)
```

### `0x140009E1B` `MOV qword ptr [RAX + 0x28],R13`

```text
unique_8F00:8 = INT_ADD(RAX, 0x28:8)
unique_D500:8 = COPY(R13)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140009E1F` `MOV RAX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RAX = COPY(unique_23E00:8)
```

### `0x140009E24` `MOVSXD RCX,dword ptr [RAX + 0x1c]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x1C:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RCX = INT_SEXT(unique_23D00:4)
```

### `0x140009E28` `MOV RAX,qword ptr [R14]`

```text
unique_23E00:8 = LOAD(ram, R14)
RAX = COPY(unique_23E00:8)
```

### `0x140009E2B` `MOV qword ptr [RCX + RAX*0x1],-0x2`

```text
unique_9300:8 = INT_MULT(RAX, 0x1:8)
unique_9500:8 = INT_ADD(RCX, unique_9300:8)
unique_D500:8 = COPY(0xFFFFFFFFFFFFFFFE:8)
STORE(ram, unique_9500:8, unique_D500:8)
```

### `0x140009E33` `MOV RAX,RBX`

```text
RAX = COPY(RBX)
```

### `0x140009E36` `ADD RSP,0x70`

```text
CF = INT_CARRY(RSP, 0x70:8)
OF = INT_SCARRY(RSP, 0x70:8)
RSP = INT_ADD(RSP, 0x70:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140009E3A` `POP R15`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R15 = COPY(unique_A7200:8)
```

### `0x140009E3C` `POP R14`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R14 = COPY(unique_A7200:8)
```

### `0x140009E3E` `POP R13`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R13 = COPY(unique_A7200:8)
```

### `0x140009E40` `POP R12`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R12 = COPY(unique_A7200:8)
```

### `0x140009E42` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x140009E43` `POP RSI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RSI = COPY(unique_A7200:8)
```

### `0x140009E44` `POP RBX`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBX = COPY(unique_A7200:8)
```

### `0x140009E45` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1` | `PdbFunctionType_4457` |
| Return type | `PdbVoidPointer` |

## Decompiled C

```c
#include "functions/FUN_140009C5C/FUN_140009C5C.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"
#include "types/pdb/vcrt/vcrt.h"
#include "functions/FUN_14000683C/FUN_14000683C.h"
#include "functions/FUN_140006878/FUN_140006878.h"
#include "functions/FUN_140006E28/FUN_140006E28.h"
#include "functions/FUN_140006E9C/FUN_140006E9C.h"
#include "functions/FUN_140007938/FUN_140007938.h"
#include "functions/FUN_14000AC14/FUN_14000AC14.h"
#include "functions/FUN_14000AE50/FUN_14000AE50.h"

namespace __FrameHandler3 {

void_t* __cdecl CxxCallCatchBlock_(::_EXCEPTION_RECORD* param_1)

{
  int4 iVar1;
  vcrt::ptd* pvVar2;
  FrameInfo* pFVar3;
  void_t* extraout_RAX;
  void_t* pvVar4;
  void_t* pvVar5;
  EHExceptionRecord_* pEVar6;
  uint8 uVar7;
  _CONTEXT* p_Var8;
  int8 *piVar9;
  FrameInfo local_48;

  pvVar2 = vcrt::getptd();
  pvVar4 = pvVar2->_curcontext;
  pvVar2 = vcrt::getptd();
  pvVar5 = pvVar2->_curexception;
  pEVar6 = (EHExceptionRecord_*)param_1->ExceptionInformation[6];
  uVar7 = param_1->ExceptionInformation[5];
  p_Var8 = (_CONTEXT*)param_1->ExceptionInformation[4];
  piVar9 = (int8 *)param_1->ExceptionInformation[1];
  __except_validate_context_record(p_Var8);
  pvVar2 = vcrt::getptd();
  pvVar2->_curexception = pEVar6;
  pvVar2 = vcrt::getptd();
  pvVar2->_curcontext = p_Var8;
  pvVar2 = vcrt::getptd();
  pFVar3 = _CreateFrameInfo(&local_48,*(void_t* *)((int8)pvVar2->_curexception + 0x28));
  if (param_1->ExceptionInformation[7] != 0) {
    vcrt::getptd();
  }
  _CallSettingFrame();
  _FindAndUnlinkFrame(pFVar3);
  if ((((pEVar6->ExceptionCode == 0xe06d7363) && (pEVar6->NumberParameters == 4)) &&
      ((pEVar6->params).magicNumber + 0xe66cfae0 < 3)) &&
     (iVar1 = _IsExceptionObjectToBeDestroyed((pEVar6->params).pExceptionObject), iVar1 != 0)) {
    __DestructExceptionObject(pEVar6,1);
  }
  pvVar2 = vcrt::getptd();
  pvVar2->_curexception = pvVar5;
  pvVar2 = vcrt::getptd();
  pvVar2->_curcontext = pvVar4;
  *(undefined8 *)((int8)*(int4 *)(uVar7 + 0x1c) + *piVar9) = 0xfffffffffffffffe;
  return extraout_RAX;
}
} // namespace __FrameHandler3
```
