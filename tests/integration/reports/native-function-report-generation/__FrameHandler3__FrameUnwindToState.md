# Function `__FrameHandler3::FrameUnwindToState_` at `0x14000A2E4`

## Function information

- **Entry address:** `0x14000A2E4`
- **Name:** `__FrameHandler3::FrameUnwindToState_`
- **Namespace:** `__FrameHandler3`
- **Signature:** `void_t __cdecl FrameUnwindToState_(uint8* param_1, ::_xDISPATCHER_CONTEXT* param_2, ::_s_FuncInfo* param_3, int4 param_4)`
- **Body ranges:** `0x14000A2E4-0x14000A3FF, 0x14000A41E-0x14000A466, 0x14000A468-0x14000A46C`
- **Body address count:** `362`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `7`
- **Calling functions:** `2`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [abort.md](abort.md) — `abort` at `0x140002C58`
- [_GetImageBase.md](_GetImageBase.md) — `_GetImageBase` at `0x1400068CC`
- [_SetImageBase.md](_SetImageBase.md) — `_SetImageBase` at `0x1400068F4`
- [vcrt__getptd.md](vcrt__getptd.md) — `getptd` at `0x140007938`
- [__FrameHandler3__GetCurrentState.md](__FrameHandler3__GetCurrentState.md) — `GetCurrentState` at `0x140007A14`
- [__FrameHandler3__SetState.md](__FrameHandler3__SetState.md) — `SetState` at `0x140007A68`
- [_CallSettingFrame.md](_CallSettingFrame.md) — `_CallSettingFrame` at `0x14000AE50`

### Calling functions

- [__FrameHandler3__FrameUnwindToEmptyState.md](__FrameHandler3__FrameUnwindToEmptyState.md) — `FrameUnwindToEmptyState` at `0x140006020`
- [__InternalCxxFrameHandler___FrameHandler3.md](__InternalCxxFrameHandler___FrameHandler3.md) — `__InternalCxxFrameHandler___FrameHandler3` at `0x1400094AC`

</details>

## Low p-code

- **Original instructions:** `104`
- **P-code instructions (operations):** `414`

<details>
<summary>Expand low p-code</summary>

### `0x14000A2E4` `MOV dword ptr [RSP + 0x20],R9D`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D400:4 = COPY(R9D)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x14000A2E9` `MOV qword ptr [RSP + 0x18],R8`

```text
unique_9D00:8 = INT_ADD(0x18:8, RSP)
unique_D500:8 = COPY(R8)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000A2EE` `MOV qword ptr [RSP + 0x8],RCX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000A2F3` `PUSH RBX`

```text
unique_4F900:8 = COPY(RBX)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000A2F4` `PUSH RSI`

```text
unique_4F900:8 = COPY(RSI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000A2F5` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000A2F6` `PUSH R12`

```text
unique_4F900:8 = COPY(R12)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000A2F8` `PUSH R13`

```text
unique_4F900:8 = COPY(R13)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000A2FA` `PUSH R14`

```text
unique_4F900:8 = COPY(R14)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000A2FC` `PUSH R15`

```text
unique_4F900:8 = COPY(R15)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000A2FE` `SUB RSP,0x30`

```text
CF = INT_LESS(RSP, 0x30:8)
OF = INT_SBORROW(RSP, 0x30:8)
RSP = INT_SUB(RSP, 0x30:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A302` `MOV R12D,R9D`

```text
R12D = COPY(R9D)
R12 = INT_ZEXT(R12D)
```

### `0x14000A305` `MOV RSI,R8`

```text
RSI = COPY(R8)
```

### `0x14000A308` `MOV RBX,RDX`

```text
RBX = COPY(RDX)
```

### `0x14000A30B` `MOV R15,RCX`

```text
R15 = COPY(RCX)
```

### `0x14000A30E` `CALL 0x1400068cc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A313:8)
CALL(ram[0x1400068CC]:8)
```

### `0x14000A313` `MOV R13,RAX`

```text
R13 = COPY(RAX)
```

### `0x14000A316` `MOV qword ptr [RSP + 0x28],RAX`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000A31B` `MOV R8,RSI`

```text
R8 = COPY(RSI)
```

### `0x14000A31E` `MOV RDX,RBX`

```text
RDX = COPY(RBX)
```

### `0x14000A321` `MOV RCX,R15`

```text
RCX = COPY(R15)
```

### `0x14000A324` `CALL 0x140007a14`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A329:8)
CALL(ram[0x140007A14]:8)
```

### `0x14000A329` `MOV EDI,EAX`

```text
EDI = COPY(EAX)
RDI = INT_ZEXT(EDI)
```

### `0x14000A32B` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A330:8)
CALL(ram[0x140007938]:8)
```

### `0x14000A330` `INC dword ptr [RAX + 0x30]`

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

### `0x14000A333` `CMP EDI,-0x1`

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

### `0x14000A336` `JZ 0x14000a427`

```text
CBRANCH(ram[0x14000A427]:8, ZF)
```

### `0x14000A33C` `CMP EDI,R12D`

```text
unique_7A300:4 = COPY(R12D)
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

### `0x14000A33F` `JLE 0x14000a427`

```text
unique_25D00:1 = INT_NOTEQUAL(OF, SF)
unique_25F00:1 = BOOL_OR(ZF, unique_25D00:1)
CBRANCH(ram[0x14000A427]:8, unique_25F00:1)
```

### `0x14000A345` `CMP EDI,-0x1`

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

### `0x14000A348` `JLE 0x14000a462`

```text
unique_25D00:1 = INT_NOTEQUAL(OF, SF)
unique_25F00:1 = BOOL_OR(ZF, unique_25D00:1)
CBRANCH(ram[0x14000A462]:8, unique_25F00:1)
```

### `0x14000A34E` `CMP EDI,dword ptr [RSI + 0x4]`

```text
unique_8F00:8 = INT_ADD(RSI, 0x4:8)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_7A600:4 = COPY(unique_D400:4)
CF = INT_LESS(EDI, unique_7A600:4)
OF = INT_SBORROW(EDI, unique_7A600:4)
unique_7A800:4 = INT_SUB(EDI, unique_7A600:4)
SF = INT_SLESS(unique_7A800:4, 0x0:4)
ZF = INT_EQUAL(unique_7A800:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A800:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A351` `JGE 0x14000a462`

```text
unique_25C00:1 = INT_EQUAL(OF, SF)
CBRANCH(ram[0x14000A462]:8, unique_25C00:1)
```

### `0x14000A357` `MOVSXD R14,EDI`

```text
R14 = INT_SEXT(EDI)
```

### `0x14000A35A` `CALL 0x1400068cc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A35F:8)
CALL(ram[0x1400068CC]:8)
```

### `0x14000A35F` `MOVSXD RCX,dword ptr [RSI + 0x8]`

```text
unique_8F00:8 = INT_ADD(RSI, 0x8:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RCX = INT_SEXT(unique_23D00:4)
```

### `0x14000A363` `LEA RAX,[RAX + R14*0x8]`

```text
unique_9300:8 = INT_MULT(R14, 0x8:8)
unique_9500:8 = INT_ADD(RAX, unique_9300:8)
RAX = COPY(unique_9500:8)
```

### `0x14000A367` `MOV EDI,dword ptr [RCX + RAX*0x1]`

```text
unique_9300:8 = INT_MULT(RAX, 0x1:8)
unique_9500:8 = INT_ADD(RCX, unique_9300:8)
unique_23D00:4 = LOAD(ram, unique_9500:8)
EDI = COPY(unique_23D00:4)
RDI = INT_ZEXT(EDI)
```

### `0x14000A36A` `MOV dword ptr [RSP + 0x20],EDI`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D400:4 = COPY(EDI)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x14000A36E` `CALL 0x1400068cc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A373:8)
CALL(ram[0x1400068CC]:8)
```

### `0x14000A373` `MOVSXD RCX,dword ptr [RSI + 0x8]`

```text
unique_8F00:8 = INT_ADD(RSI, 0x8:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RCX = INT_SEXT(unique_23D00:4)
```

### `0x14000A377` `LEA RAX,[RAX + R14*0x8]`

```text
unique_9300:8 = INT_MULT(R14, 0x8:8)
unique_9500:8 = INT_ADD(RAX, unique_9300:8)
RAX = COPY(unique_9500:8)
```

### `0x14000A37B` `CMP dword ptr [RCX + RAX*0x1 + 0x4],0x0`

```text
unique_9E00:8 = INT_ADD(0x4:8, RCX)
unique_9F00:8 = INT_MULT(RAX, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_23D00:4 = LOAD(ram, unique_A100:8)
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

### `0x14000A380` `JZ 0x14000a39e`

```text
CBRANCH(ram[0x14000A39E]:8, ZF)
```

### `0x14000A382` `CALL 0x1400068cc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A387:8)
CALL(ram[0x1400068CC]:8)
```

### `0x14000A387` `MOVSXD RCX,dword ptr [RSI + 0x8]`

```text
unique_8F00:8 = INT_ADD(RSI, 0x8:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RCX = INT_SEXT(unique_23D00:4)
```

### `0x14000A38B` `LEA RAX,[RAX + R14*0x8]`

```text
unique_9300:8 = INT_MULT(R14, 0x8:8)
unique_9500:8 = INT_ADD(RAX, unique_9300:8)
RAX = COPY(unique_9500:8)
```

### `0x14000A38F` `MOVSXD RBX,dword ptr [RCX + RAX*0x1 + 0x4]`

```text
unique_9E00:8 = INT_ADD(0x4:8, RCX)
unique_9F00:8 = INT_MULT(RAX, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_23D00:4 = LOAD(ram, unique_A100:8)
RBX = INT_SEXT(unique_23D00:4)
```

### `0x14000A394` `CALL 0x1400068cc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A399:8)
CALL(ram[0x1400068CC]:8)
```

### `0x14000A399` `ADD RAX,RBX`

```text
CF = INT_CARRY(RAX, RBX)
OF = INT_SCARRY(RAX, RBX)
RAX = INT_ADD(RAX, RBX)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A39C` `JMP 0x14000a3a0`

```text
BRANCH(ram[0x14000A3A0]:8)
```

### `0x14000A39E` `XOR EAX,EAX`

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

### `0x14000A3A0` `TEST RAX,RAX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RAX, RAX)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A3A3` `JZ 0x14000a3fe`

```text
CBRANCH(ram[0x14000A3FE]:8, ZF)
```

### `0x14000A3A5` `MOV R8D,EDI`

```text
R8D = COPY(EDI)
R8 = INT_ZEXT(R8D)
```

### `0x14000A3A8` `MOV RDX,RSI`

```text
RDX = COPY(RSI)
```

### `0x14000A3AB` `MOV RCX,R15`

```text
RCX = COPY(R15)
```

### `0x14000A3AE` `CALL 0x140007a68`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A3B3:8)
CALL(ram[0x140007A68]:8)
```

### `0x14000A3B3` `CALL 0x1400068cc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A3B8:8)
CALL(ram[0x1400068CC]:8)
```

### `0x14000A3B8` `MOVSXD RCX,dword ptr [RSI + 0x8]`

```text
unique_8F00:8 = INT_ADD(RSI, 0x8:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RCX = INT_SEXT(unique_23D00:4)
```

### `0x14000A3BC` `LEA RAX,[RAX + R14*0x8]`

```text
unique_9300:8 = INT_MULT(R14, 0x8:8)
unique_9500:8 = INT_ADD(RAX, unique_9300:8)
RAX = COPY(unique_9500:8)
```

### `0x14000A3C0` `CMP dword ptr [RCX + RAX*0x1 + 0x4],0x0`

```text
unique_9E00:8 = INT_ADD(0x4:8, RCX)
unique_9F00:8 = INT_MULT(RAX, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_23D00:4 = LOAD(ram, unique_A100:8)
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

### `0x14000A3C5` `JZ 0x14000a3e3`

```text
CBRANCH(ram[0x14000A3E3]:8, ZF)
```

### `0x14000A3C7` `CALL 0x1400068cc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A3CC:8)
CALL(ram[0x1400068CC]:8)
```

### `0x14000A3CC` `MOVSXD RCX,dword ptr [RSI + 0x8]`

```text
unique_8F00:8 = INT_ADD(RSI, 0x8:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RCX = INT_SEXT(unique_23D00:4)
```

### `0x14000A3D0` `LEA RAX,[RAX + R14*0x8]`

```text
unique_9300:8 = INT_MULT(R14, 0x8:8)
unique_9500:8 = INT_ADD(RAX, unique_9300:8)
RAX = COPY(unique_9500:8)
```

### `0x14000A3D4` `MOVSXD RBX,dword ptr [RCX + RAX*0x1 + 0x4]`

```text
unique_9E00:8 = INT_ADD(0x4:8, RCX)
unique_9F00:8 = INT_MULT(RAX, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_23D00:4 = LOAD(ram, unique_A100:8)
RBX = INT_SEXT(unique_23D00:4)
```

### `0x14000A3D9` `CALL 0x1400068cc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A3DE:8)
CALL(ram[0x1400068CC]:8)
```

### `0x14000A3DE` `ADD RAX,RBX`

```text
CF = INT_CARRY(RAX, RBX)
OF = INT_SCARRY(RAX, RBX)
RAX = INT_ADD(RAX, RBX)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A3E1` `JMP 0x14000a3e5`

```text
BRANCH(ram[0x14000A3E5]:8)
```

### `0x14000A3E3` `XOR EAX,EAX`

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

### `0x14000A3E5` `MOV R8D,0x103`

```text
R8 = COPY(0x103:8)
```

### `0x14000A3EB` `MOV RDX,R15`

```text
RDX = COPY(R15)
```

### `0x14000A3EE` `MOV RCX,RAX`

```text
RCX = COPY(RAX)
```

### `0x14000A3F1` `CALL 0x14000ae50`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A3F6:8)
CALL(ram[0x14000AE50]:8)
```

### `0x14000A3F6` `MOV RCX,R13`

```text
RCX = COPY(R13)
```

### `0x14000A3F9` `CALL 0x1400068f4`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A3FE:8)
CALL(ram[0x1400068F4]:8)
```

### `0x14000A3FE` `JMP 0x14000a41e`

```text
BRANCH(ram[0x14000A41E]:8)
```

### `0x14000A41E` `MOV dword ptr [RSP + 0x24],EDI`

```text
unique_9D00:8 = INT_ADD(0x24:8, RSP)
unique_D400:4 = COPY(EDI)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x14000A422` `JMP 0x14000a333`

```text
BRANCH(ram[0x14000A333]:8)
```

### `0x14000A427` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A42C:8)
CALL(ram[0x140007938]:8)
```

### `0x14000A42C` `CMP dword ptr [RAX + 0x30],0x0`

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

### `0x14000A430` `JLE 0x14000a43a`

```text
unique_25D00:1 = INT_NOTEQUAL(OF, SF)
unique_25F00:1 = BOOL_OR(ZF, unique_25D00:1)
CBRANCH(ram[0x14000A43A]:8, unique_25F00:1)
```

### `0x14000A432` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A437:8)
CALL(ram[0x140007938]:8)
```

### `0x14000A437` `DEC dword ptr [RAX + 0x30]`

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

### `0x14000A43A` `CMP EDI,-0x1`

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

### `0x14000A43D` `JZ 0x14000a444`

```text
CBRANCH(ram[0x14000A444]:8, ZF)
```

### `0x14000A43F` `CMP EDI,R12D`

```text
unique_7A300:4 = COPY(R12D)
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

### `0x14000A442` `JG 0x14000a468`

```text
unique_26000:1 = BOOL_NEGATE(ZF)
unique_26100:1 = INT_EQUAL(OF, SF)
unique_26300:1 = BOOL_AND(unique_26000:1, unique_26100:1)
CBRANCH(ram[0x14000A468]:8, unique_26300:1)
```

### `0x14000A444` `MOV R8D,EDI`

```text
R8D = COPY(EDI)
R8 = INT_ZEXT(R8D)
```

### `0x14000A447` `MOV RDX,RSI`

```text
RDX = COPY(RSI)
```

### `0x14000A44A` `MOV RCX,R15`

```text
RCX = COPY(R15)
```

### `0x14000A44D` `CALL 0x140007a68`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A452:8)
CALL(ram[0x140007A68]:8)
```

### `0x14000A452` `ADD RSP,0x30`

```text
CF = INT_CARRY(RSP, 0x30:8)
OF = INT_SCARRY(RSP, 0x30:8)
RSP = INT_ADD(RSP, 0x30:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A456` `POP R15`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R15 = COPY(unique_A7200:8)
```

### `0x14000A458` `POP R14`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R14 = COPY(unique_A7200:8)
```

### `0x14000A45A` `POP R13`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R13 = COPY(unique_A7200:8)
```

### `0x14000A45C` `POP R12`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R12 = COPY(unique_A7200:8)
```

### `0x14000A45E` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x14000A45F` `POP RSI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RSI = COPY(unique_A7200:8)
```

### `0x14000A460` `POP RBX`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBX = COPY(unique_A7200:8)
```

### `0x14000A461` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x14000A462` `CALL 0x140002c58`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A467:8)
CALL(ram[0x140002C58]:8)
```

### `0x14000A468` `CALL 0x140002c58`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A46D:8)
CALL(ram[0x140002C58]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_4` | [`int4`](types/int4.md) |
| Parameter `param_3` | `PdbFunctionType_8486` |
| Parameter `param_2` | `PdbFunctionType_8495` |
| Parameter `param_1` | `PdbSimplePointer_6` |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_14000A2E4/FUN_14000A2E4.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"
#include "types/pdb/vcrt/vcrt.h"
#include "functions/FUN_140002C58/FUN_140002C58.h"
#include "functions/FUN_1400068CC/FUN_1400068CC.h"
#include "functions/FUN_1400068F4/FUN_1400068F4.h"
#include "functions/FUN_140007938/FUN_140007938.h"
#include "functions/FUN_140007A14/FUN_140007A14.h"
#include "functions/FUN_140007A68/FUN_140007A68.h"
#include "functions/FUN_14000AE50/FUN_14000AE50.h"

namespace __FrameHandler3 {

void_t __cdecl FrameUnwindToState_(uint8* param_1, ::_xDISPATCHER_CONTEXT* param_2, ::_s_FuncInfo* param_3, int4 param_4)

{
  int4 iVar1;
  uint8 uVar2;
  vcrt::ptd* pvVar3;
  uint8 uVar4;
  int8 iVar5;
  int8 iVar6;
  int4 iVar7;

  uVar2 = _GetImageBase();
  iVar1 = FrameHandler3_ns::GetCurrentState(param_1,param_2,param_3);
  pvVar3 = vcrt::getptd();
  pvVar3->_ProcessingThrow = pvVar3->_ProcessingThrow + 1;
  while ((iVar1 != -1 && (param_4 < iVar1))) {
    if ((iVar1 < 0) || (param_3->maxState <= iVar1)) {
                    /* WARNING: Subroutine does not return */
      abort();
    }
    iVar6 = (int8)iVar1;
    uVar4 = _GetImageBase();
    iVar1 = *(int4 *)((int8)param_3->dispUnwindMap + uVar4 + iVar6 * 8);
    uVar4 = _GetImageBase();
    if (*(int4 *)((int8)param_3->dispUnwindMap + 4 + uVar4 + iVar6 * 8) == 0) {
      iVar5 = 0;
    }
    else {
      uVar4 = _GetImageBase();
      iVar7 = *(int4 *)((int8)param_3->dispUnwindMap + 4 + uVar4 + iVar6 * 8);
      uVar4 = _GetImageBase();
      iVar5 = uVar4 + (int8)iVar7;
    }
    if (iVar5 != 0) {
      FrameHandler3_ns::SetState(param_1,param_3,iVar1);
      uVar4 = _GetImageBase();
      if (*(int4 *)((int8)param_3->dispUnwindMap + 4 + uVar4 + iVar6 * 8) != 0) {
        _GetImageBase();
        _GetImageBase();
      }
      _CallSettingFrame();
      _SetImageBase(uVar2);
    }
  }
  pvVar3 = vcrt::getptd();
  if (0 < pvVar3->_ProcessingThrow) {
    pvVar3 = vcrt::getptd();
    pvVar3->_ProcessingThrow = pvVar3->_ProcessingThrow + -1;
  }
  if ((iVar1 != -1) && (param_4 < iVar1)) {
                    /* WARNING: Subroutine does not return */
    abort();
  }
  FrameHandler3_ns::SetState(param_1,param_3,iVar1);
  return;
}
} // namespace __FrameHandler3
```
