# Function `BuildCatchObjectHelperInternal___FrameHandler4` at `0x140007E18`

## Function information

- **Entry address:** `0x140007E18`
- **Name:** `BuildCatchObjectHelperInternal___FrameHandler4`
- **Namespace:** `Global`
- **Signature:** `int4 __cdecl BuildCatchObjectHelperInternal___FrameHandler4(::EHExceptionRecord_* param_1, void_t* param_2, ::FH4::HandlerType4* param_3, ::_s_CatchableType* param_4)`
- **Body ranges:** `0x140007E18-0x140008011`
- **Body address count:** `506`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `5`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [abort.md](abort.md) — `abort` at `0x140002C58`
- [_GetImageBase.md](_GetImageBase.md) — `_GetImageBase` at `0x1400068CC`
- [_GetThrowImageBase.md](_GetThrowImageBase.md) — `_GetThrowImageBase` at `0x1400068E0`
- [__AdjustPointer.md](__AdjustPointer.md) — `__AdjustPointer` at `0x140006ECC`
- [memcpy.md](memcpy.md) — `memcpy` at `0x1400072C0`

### Calling functions

- [BuildCatchObjectInternal___FrameHandler4.md](BuildCatchObjectInternal___FrameHandler4.md) — `BuildCatchObjectInternal___FrameHandler4` at `0x1400080DC`

</details>

## Low p-code

- **Original instructions:** `145`
- **P-code instructions (operations):** `614`

<details>
<summary>Expand low p-code</summary>

### `0x140007E18` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140007E1D` `MOV qword ptr [RSP + 0x10],RSI`

```text
unique_9D00:8 = INT_ADD(0x10:8, RSP)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140007E22` `MOV qword ptr [RSP + 0x18],RDI`

```text
unique_9D00:8 = INT_ADD(0x18:8, RSP)
unique_D500:8 = COPY(RDI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140007E27` `PUSH R13`

```text
unique_4F900:8 = COPY(R13)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140007E29` `PUSH R14`

```text
unique_4F900:8 = COPY(R14)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140007E2B` `PUSH R15`

```text
unique_4F900:8 = COPY(R15)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140007E2D` `SUB RSP,0x30`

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

### `0x140007E31` `MOV R14,R9`

```text
R14 = COPY(R9)
```

### `0x140007E34` `MOV RBX,R8`

```text
RBX = COPY(R8)
```

### `0x140007E37` `MOV RSI,RDX`

```text
RSI = COPY(RDX)
```

### `0x140007E3A` `MOV R13,RCX`

```text
R13 = COPY(RCX)
```

### `0x140007E3D` `XOR EDI,EDI`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EDI = INT_XOR(EDI, EDI)
RDI = INT_ZEXT(EDI)
SF = INT_SLESS(EDI, 0x0:4)
ZF = INT_EQUAL(EDI, 0x0:4)
unique_58300:4 = INT_AND(EDI, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007E3F` `CMP dword ptr [R8 + 0x8],EDI`

```text
unique_8F00:8 = INT_ADD(R8, 0x8:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
unique_79700:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_79700:4, EDI)
OF = INT_SBORROW(unique_79700:4, EDI)
unique_79900:4 = INT_SUB(unique_79700:4, EDI)
SF = INT_SLESS(unique_79900:4, 0x0:4)
ZF = INT_EQUAL(unique_79900:4, 0x0:4)
unique_58300:4 = INT_AND(unique_79900:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007E43` `JZ 0x140007e54`

```text
CBRANCH(ram[0x140007E54]:8, ZF)
```

### `0x140007E45` `MOVSXD R15,dword ptr [R8 + 0x8]`

```text
unique_8F00:8 = INT_ADD(R8, 0x8:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
R15 = INT_SEXT(unique_23D00:4)
```

### `0x140007E49` `CALL 0x1400068cc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140007E4E:8)
CALL(ram[0x1400068CC]:8)
```

### `0x140007E4E` `LEA RDX,[R15 + RAX*0x1]`

```text
unique_9300:8 = INT_MULT(RAX, 0x1:8)
unique_9500:8 = INT_ADD(R15, unique_9300:8)
RDX = COPY(unique_9500:8)
```

### `0x140007E52` `JMP 0x140007e5a`

```text
BRANCH(ram[0x140007E5A]:8)
```

### `0x140007E54` `MOV RDX,RDI`

```text
RDX = COPY(RDI)
```

### `0x140007E57` `MOV R15D,EDI`

```text
R15D = COPY(EDI)
R15 = INT_ZEXT(R15D)
```

### `0x140007E5A` `TEST RDX,RDX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RDX, RDX)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007E5D` `JZ 0x140007fdd`

```text
CBRANCH(ram[0x140007FDD]:8, ZF)
```

### `0x140007E63` `TEST R15D,R15D`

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

### `0x140007E66` `JZ 0x140007e79`

```text
CBRANCH(ram[0x140007E79]:8, ZF)
```

### `0x140007E68` `CALL 0x1400068cc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140007E6D:8)
CALL(ram[0x1400068CC]:8)
```

### `0x140007E6D` `MOV RCX,RAX`

```text
RCX = COPY(RAX)
```

### `0x140007E70` `MOVSXD RAX,dword ptr [RBX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x8:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RAX = INT_SEXT(unique_23D00:4)
```

### `0x140007E74` `ADD RCX,RAX`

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

### `0x140007E77` `JMP 0x140007e7c`

```text
BRANCH(ram[0x140007E7C]:8)
```

### `0x140007E79` `MOV RCX,RDI`

```text
RCX = COPY(RDI)
```

### `0x140007E7C` `CMP byte ptr [RCX + 0x10],DIL`

```text
unique_8F00:8 = INT_ADD(RCX, 0x10:8)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
unique_79100:1 = COPY(unique_23B00:1)
CF = INT_LESS(unique_79100:1, DIL)
OF = INT_SBORROW(unique_79100:1, DIL)
unique_79300:1 = INT_SUB(unique_79100:1, DIL)
SF = INT_SLESS(unique_79300:1, 0x0:1)
ZF = INT_EQUAL(unique_79300:1, 0x0:1)
unique_58300:1 = INT_AND(unique_79300:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007E80` `JZ 0x140007fdd`

```text
CBRANCH(ram[0x140007FDD]:8, ZF)
```

### `0x140007E86` `CMP dword ptr [RBX + 0xc],EDI`

```text
unique_8F00:8 = INT_ADD(RBX, 0xC:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
unique_79700:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_79700:4, EDI)
OF = INT_SBORROW(unique_79700:4, EDI)
unique_79900:4 = INT_SUB(unique_79700:4, EDI)
SF = INT_SLESS(unique_79900:4, 0x0:4)
ZF = INT_EQUAL(unique_79900:4, 0x0:4)
unique_58300:4 = INT_AND(unique_79900:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007E89` `JNZ 0x140007e94`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140007E94]:8, unique_24F00:1)
```

### `0x140007E8B` `CMP dword ptr [RBX + 0x4],EDI`

```text
unique_8F00:8 = INT_ADD(RBX, 0x4:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
unique_79700:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_79700:4, EDI)
OF = INT_SBORROW(unique_79700:4, EDI)
unique_79900:4 = INT_SUB(unique_79700:4, EDI)
SF = INT_SLESS(unique_79900:4, 0x0:4)
ZF = INT_EQUAL(unique_79900:4, 0x0:4)
unique_58300:4 = INT_AND(unique_79900:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007E8E` `JGE 0x140007fdd`

```text
unique_25C00:1 = INT_EQUAL(OF, SF)
CBRANCH(ram[0x140007FDD]:8, unique_25C00:1)
```

### `0x140007E94` `CMP dword ptr [RBX + 0x4],EDI`

```text
unique_8F00:8 = INT_ADD(RBX, 0x4:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
unique_79700:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_79700:4, EDI)
OF = INT_SBORROW(unique_79700:4, EDI)
unique_79900:4 = INT_SUB(unique_79700:4, EDI)
SF = INT_SLESS(unique_79900:4, 0x0:4)
ZF = INT_EQUAL(unique_79900:4, 0x0:4)
unique_58300:4 = INT_AND(unique_79900:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007E97` `JL 0x140007ea2`

```text
unique_25A00:1 = INT_NOTEQUAL(OF, SF)
CBRANCH(ram[0x140007EA2]:8, unique_25A00:1)
```

### `0x140007E99` `MOV EAX,dword ptr [RBX + 0xc]`

```text
unique_8F00:8 = INT_ADD(RBX, 0xC:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140007E9C` `ADD RAX,qword ptr [RSI]`

```text
unique_23E00:8 = LOAD(ram, RSI)
CF = INT_CARRY(RAX, unique_23E00:8)
unique_23E00:8 = LOAD(ram, RSI)
OF = INT_SCARRY(RAX, unique_23E00:8)
unique_23E00:8 = LOAD(ram, RSI)
RAX = INT_ADD(RAX, unique_23E00:8)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007E9F` `MOV RSI,RAX`

```text
RSI = COPY(RAX)
```

### `0x140007EA2` `TEST byte ptr [RBX + 0x4],0x80`

```text
unique_8F00:8 = INT_ADD(RBX, 0x4:8)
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

### `0x140007EA6` `JZ 0x140007eda`

```text
CBRANCH(ram[0x140007EDA]:8, ZF)
```

### `0x140007EA8` `TEST byte ptr [R14],0x10`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_23B00:1 = LOAD(ram, R14)
unique_D2700:1 = INT_AND(unique_23B00:1, 0x10:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007EAC` `JZ 0x140007eda`

```text
CBRANCH(ram[0x140007EDA]:8, ZF)
```

### `0x140007EAE` `MOV RAX,qword ptr [0x140019ec0]`

```text
RAX = COPY(ram[0x140019EC0]:8)
```

### `0x140007EB5` `TEST RAX,RAX`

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

### `0x140007EB8` `JZ 0x140007eda`

```text
CBRANCH(ram[0x140007EDA]:8, ZF)
```

### `0x140007EBA` `CALL qword ptr [0x14000e1f0]`

```text
unique_75000:8 = COPY(ram[0x14000E1F0]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140007EC0:8)
CALLIND(unique_75000:8)
```

### `0x140007EC0` `TEST RAX,RAX`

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

### `0x140007EC3` `JZ 0x140007ff9`

```text
CBRANCH(ram[0x140007FF9]:8, ZF)
```

### `0x140007EC9` `TEST RSI,RSI`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RSI, RSI)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007ECC` `JZ 0x140007ff9`

```text
CBRANCH(ram[0x140007FF9]:8, ZF)
```

### `0x140007ED2` `MOV qword ptr [RSI],RAX`

```text
unique_D500:8 = COPY(RAX)
STORE(ram, RSI, unique_D500:8)
```

### `0x140007ED5` `MOV RCX,RAX`

```text
RCX = COPY(RAX)
```

### `0x140007ED8` `JMP 0x140007f3a`

```text
BRANCH(ram[0x140007F3A]:8)
```

### `0x140007EDA` `TEST byte ptr [RBX + 0x4],0x8`

```text
unique_8F00:8 = INT_ADD(RBX, 0x4:8)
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

### `0x140007EDE` `JZ 0x140007efb`

```text
CBRANCH(ram[0x140007EFB]:8, ZF)
```

### `0x140007EE0` `MOV RCX,qword ptr [R13 + 0x28]`

```text
unique_8F00:8 = INT_ADD(R13, 0x28:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x140007EE4` `TEST RCX,RCX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RCX, RCX)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007EE7` `JZ 0x140007ffe`

```text
CBRANCH(ram[0x140007FFE]:8, ZF)
```

### `0x140007EED` `TEST RSI,RSI`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RSI, RSI)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007EF0` `JZ 0x140007ffe`

```text
CBRANCH(ram[0x140007FFE]:8, ZF)
```

### `0x140007EF6` `MOV qword ptr [RSI],RCX`

```text
unique_D500:8 = COPY(RCX)
STORE(ram, RSI, unique_D500:8)
```

### `0x140007EF9` `JMP 0x140007f3a`

```text
BRANCH(ram[0x140007F3A]:8)
```

### `0x140007EFB` `TEST byte ptr [R14],0x1`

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

### `0x140007EFF` `JZ 0x140007f4b`

```text
CBRANCH(ram[0x140007F4B]:8, ZF)
```

### `0x140007F01` `MOV RDX,qword ptr [R13 + 0x28]`

```text
unique_8F00:8 = INT_ADD(R13, 0x28:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RDX = COPY(unique_23E00:8)
```

### `0x140007F05` `TEST RDX,RDX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RDX, RDX)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007F08` `JZ 0x140008003`

```text
CBRANCH(ram[0x140008003]:8, ZF)
```

### `0x140007F0E` `TEST RSI,RSI`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RSI, RSI)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007F11` `JZ 0x140008003`

```text
CBRANCH(ram[0x140008003]:8, ZF)
```

### `0x140007F17` `MOVSXD R8,dword ptr [R14 + 0x14]`

```text
unique_8F00:8 = INT_ADD(R14, 0x14:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
R8 = INT_SEXT(unique_23D00:4)
```

### `0x140007F1B` `MOV RCX,RSI`

```text
RCX = COPY(RSI)
```

### `0x140007F1E` `CALL 0x1400072c0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140007F23:8)
CALL(ram[0x1400072C0]:8)
```

### `0x140007F23` `CMP dword ptr [R14 + 0x14],0x8`

```text
unique_8F00:8 = INT_ADD(R14, 0x14:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
unique_78B00:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_78B00:4, 0x8:4)
OF = INT_SBORROW(unique_78B00:4, 0x8:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x8:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007F28` `JNZ 0x140007fd9`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140007FD9]:8, unique_24F00:1)
```

### `0x140007F2E` `CMP qword ptr [RSI],RDI`

```text
unique_23E00:8 = LOAD(ram, RSI)
unique_79A00:8 = COPY(unique_23E00:8)
CF = INT_LESS(unique_79A00:8, RDI)
OF = INT_SBORROW(unique_79A00:8, RDI)
unique_79C00:8 = INT_SUB(unique_79A00:8, RDI)
SF = INT_SLESS(unique_79C00:8, 0x0:8)
ZF = INT_EQUAL(unique_79C00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79C00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007F31` `JZ 0x140007fd9`

```text
CBRANCH(ram[0x140007FD9]:8, ZF)
```

### `0x140007F37` `MOV RCX,qword ptr [RSI]`

```text
unique_23E00:8 = LOAD(ram, RSI)
RCX = COPY(unique_23E00:8)
```

### `0x140007F3A` `LEA RDX,[R14 + 0x8]`

```text
unique_8F00:8 = INT_ADD(R14, 0x8:8)
RDX = COPY(unique_8F00:8)
```

### `0x140007F3E` `CALL 0x140006ecc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140007F43:8)
CALL(ram[0x140006ECC]:8)
```

### `0x140007F43` `MOV qword ptr [RSI],RAX`

```text
unique_D500:8 = COPY(RAX)
STORE(ram, RSI, unique_D500:8)
```

### `0x140007F46` `JMP 0x140007fd9`

```text
BRANCH(ram[0x140007FD9]:8)
```

### `0x140007F4B` `CMP dword ptr [R14 + 0x18],EDI`

```text
unique_8F00:8 = INT_ADD(R14, 0x18:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
unique_79700:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_79700:4, EDI)
OF = INT_SBORROW(unique_79700:4, EDI)
unique_79900:4 = INT_SUB(unique_79700:4, EDI)
SF = INT_SLESS(unique_79900:4, 0x0:4)
ZF = INT_EQUAL(unique_79900:4, 0x0:4)
unique_58300:4 = INT_AND(unique_79900:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007F4F` `JZ 0x140007f60`

```text
CBRANCH(ram[0x140007F60]:8, ZF)
```

### `0x140007F51` `MOVSXD RBX,dword ptr [R14 + 0x18]`

```text
unique_8F00:8 = INT_ADD(R14, 0x18:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RBX = INT_SEXT(unique_23D00:4)
```

### `0x140007F55` `CALL 0x1400068e0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140007F5A:8)
CALL(ram[0x1400068E0]:8)
```

### `0x140007F5A` `LEA RCX,[RBX + RAX*0x1]`

```text
unique_9300:8 = INT_MULT(RAX, 0x1:8)
unique_9500:8 = INT_ADD(RBX, unique_9300:8)
RCX = COPY(unique_9500:8)
```

### `0x140007F5E` `JMP 0x140007f65`

```text
BRANCH(ram[0x140007F65]:8)
```

### `0x140007F60` `MOV RCX,RDI`

```text
RCX = COPY(RDI)
```

### `0x140007F63` `MOV EBX,EDI`

```text
EBX = COPY(EDI)
RBX = INT_ZEXT(EBX)
```

### `0x140007F65` `TEST RCX,RCX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RCX, RCX)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007F68` `JNZ 0x140007f9e`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140007F9E]:8, unique_24F00:1)
```

### `0x140007F6A` `CMP qword ptr [R13 + 0x28],RDI`

```text
unique_8F00:8 = INT_ADD(R13, 0x28:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
unique_79A00:8 = COPY(unique_23E00:8)
CF = INT_LESS(unique_79A00:8, RDI)
OF = INT_SBORROW(unique_79A00:8, RDI)
unique_79C00:8 = INT_SUB(unique_79A00:8, RDI)
SF = INT_SLESS(unique_79C00:8, 0x0:8)
ZF = INT_EQUAL(unique_79C00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79C00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007F6E` `JZ 0x140008008`

```text
CBRANCH(ram[0x140008008]:8, ZF)
```

### `0x140007F74` `TEST RSI,RSI`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RSI, RSI)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007F77` `JZ 0x140008008`

```text
CBRANCH(ram[0x140008008]:8, ZF)
```

### `0x140007F7D` `MOVSXD RBX,dword ptr [R14 + 0x14]`

```text
unique_8F00:8 = INT_ADD(R14, 0x14:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RBX = INT_SEXT(unique_23D00:4)
```

### `0x140007F81` `LEA RDX,[R14 + 0x8]`

```text
unique_8F00:8 = INT_ADD(R14, 0x8:8)
RDX = COPY(unique_8F00:8)
```

### `0x140007F85` `MOV RCX,qword ptr [R13 + 0x28]`

```text
unique_8F00:8 = INT_ADD(R13, 0x28:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x140007F89` `CALL 0x140006ecc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140007F8E:8)
CALL(ram[0x140006ECC]:8)
```

### `0x140007F8E` `MOV RDX,RAX`

```text
RDX = COPY(RAX)
```

### `0x140007F91` `MOV R8,RBX`

```text
R8 = COPY(RBX)
```

### `0x140007F94` `MOV RCX,RSI`

```text
RCX = COPY(RSI)
```

### `0x140007F97` `CALL 0x1400072c0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140007F9C:8)
CALL(ram[0x1400072C0]:8)
```

### `0x140007F9C` `JMP 0x140007fd9`

```text
BRANCH(ram[0x140007FD9]:8)
```

### `0x140007F9E` `CMP qword ptr [R13 + 0x28],RDI`

```text
unique_8F00:8 = INT_ADD(R13, 0x28:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
unique_79A00:8 = COPY(unique_23E00:8)
CF = INT_LESS(unique_79A00:8, RDI)
OF = INT_SBORROW(unique_79A00:8, RDI)
unique_79C00:8 = INT_SUB(unique_79A00:8, RDI)
SF = INT_SLESS(unique_79C00:8, 0x0:8)
ZF = INT_EQUAL(unique_79C00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79C00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007FA2` `JZ 0x14000800d`

```text
CBRANCH(ram[0x14000800D]:8, ZF)
```

### `0x140007FA4` `TEST RSI,RSI`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RSI, RSI)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007FA7` `JZ 0x14000800d`

```text
CBRANCH(ram[0x14000800D]:8, ZF)
```

### `0x140007FA9` `TEST EBX,EBX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3300:4 = INT_AND(EBX, EBX)
SF = INT_SLESS(unique_D3300:4, 0x0:4)
ZF = INT_EQUAL(unique_D3300:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D3300:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007FAB` `JZ 0x140007fbe`

```text
CBRANCH(ram[0x140007FBE]:8, ZF)
```

### `0x140007FAD` `CALL 0x1400068e0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140007FB2:8)
CALL(ram[0x1400068E0]:8)
```

### `0x140007FB2` `MOV RCX,RAX`

```text
RCX = COPY(RAX)
```

### `0x140007FB5` `MOVSXD RAX,dword ptr [R14 + 0x18]`

```text
unique_8F00:8 = INT_ADD(R14, 0x18:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RAX = INT_SEXT(unique_23D00:4)
```

### `0x140007FB9` `ADD RCX,RAX`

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

### `0x140007FBC` `JMP 0x140007fc1`

```text
BRANCH(ram[0x140007FC1]:8)
```

### `0x140007FBE` `MOV RCX,RDI`

```text
RCX = COPY(RDI)
```

### `0x140007FC1` `TEST RCX,RCX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RCX, RCX)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007FC4` `JZ 0x14000800d`

```text
CBRANCH(ram[0x14000800D]:8, ZF)
```

### `0x140007FC6` `MOV AL,byte ptr [R14]`

```text
unique_23B00:1 = LOAD(ram, R14)
AL = COPY(unique_23B00:1)
```

### `0x140007FC9` `AND AL,0x4`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
AL = INT_AND(AL, 0x4:1)
SF = INT_SLESS(AL, 0x0:1)
ZF = INT_EQUAL(AL, 0x0:1)
unique_58300:1 = INT_AND(AL, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007FCB` `NEG AL`

```text
CF = INT_NOTEQUAL(AL, 0x0:1)
OF = INT_SBORROW(0x0:1, AL)
AL = INT_2COMP(AL)
SF = INT_SLESS(AL, 0x0:1)
ZF = INT_EQUAL(AL, 0x0:1)
unique_58300:1 = INT_AND(AL, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007FCD` `SBB ECX,ECX`

```text
unique_57700:4 = INT_ZEXT(CF)
CF = INT_LESS(ECX, ECX)
OF = INT_SBORROW(ECX, ECX)
unique_57B00:4 = INT_SUB(ECX, ECX)
unique_57C00:1 = INT_LESS(unique_57B00:4, unique_57700:4)
CF = BOOL_OR(CF, unique_57C00:1)
unique_57E00:1 = INT_SBORROW(unique_57B00:4, unique_57700:4)
OF = BOOL_XOR(OF, unique_57E00:1)
ECX = INT_SUB(unique_57B00:4, unique_57700:4)
RCX = INT_ZEXT(ECX)
SF = INT_SLESS(ECX, 0x0:4)
ZF = INT_EQUAL(ECX, 0x0:4)
unique_58300:4 = INT_AND(ECX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007FCF` `NEG ECX`

```text
CF = INT_NOTEQUAL(ECX, 0x0:4)
OF = INT_SBORROW(0x0:4, ECX)
ECX = INT_2COMP(ECX)
SF = INT_SLESS(ECX, 0x0:4)
ZF = INT_EQUAL(ECX, 0x0:4)
unique_58300:4 = INT_AND(ECX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
RCX = INT_ZEXT(ECX)
```

### `0x140007FD1` `INC ECX`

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

### `0x140007FD3` `MOV EDI,ECX`

```text
EDI = COPY(ECX)
RDI = INT_ZEXT(EDI)
```

### `0x140007FD5` `MOV dword ptr [RSP + 0x20],ECX`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D400:4 = COPY(ECX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140007FD9` `MOV EAX,EDI`

```text
EAX = COPY(EDI)
RAX = INT_ZEXT(EAX)
```

### `0x140007FDB` `JMP 0x140007fdf`

```text
BRANCH(ram[0x140007FDF]:8)
```

### `0x140007FDD` `XOR EAX,EAX`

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

### `0x140007FDF` `MOV RBX,qword ptr [RSP + 0x50]`

```text
unique_9D00:8 = INT_ADD(0x50:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x140007FE4` `MOV RSI,qword ptr [RSP + 0x58]`

```text
unique_9D00:8 = INT_ADD(0x58:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RSI = COPY(unique_23E00:8)
```

### `0x140007FE9` `MOV RDI,qword ptr [RSP + 0x60]`

```text
unique_9D00:8 = INT_ADD(0x60:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RDI = COPY(unique_23E00:8)
```

### `0x140007FEE` `ADD RSP,0x30`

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

### `0x140007FF2` `POP R15`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R15 = COPY(unique_A7200:8)
```

### `0x140007FF4` `POP R14`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R14 = COPY(unique_A7200:8)
```

### `0x140007FF6` `POP R13`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R13 = COPY(unique_A7200:8)
```

### `0x140007FF8` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x140007FF9` `CALL 0x140002c58`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140007FFE:8)
CALL(ram[0x140002C58]:8)
```

### `0x140007FFE` `CALL 0x140002c58`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140008003:8)
CALL(ram[0x140002C58]:8)
```

### `0x140008003` `CALL 0x140002c58`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140008008:8)
CALL(ram[0x140002C58]:8)
```

### `0x140008008` `CALL 0x140002c58`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000800D:8)
CALL(ram[0x140002C58]:8)
```

### `0x14000800D` `CALL 0x140002c58`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140008012:8)
CALL(ram[0x140002C58]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | [`int4`](types/int4.md) |
| Parameter `param_1` | `PdbFunctionType_7579` |
| Parameter `param_3` | `PdbFunctionType_8037` |
| Parameter `param_4` | `PdbFunctionType_8523` |
| Parameter `param_2` | `PdbVoidPointer` |

## Decompiled C

```c
#include "functions/FUN_140007E18/FUN_140007E18.h"
#include "types/builtins.h"
#include "types/pdb/FH4/FH4.h"
#include "types/pdb/_global/_global.h"
#include "functions/FUN_140002C58/FUN_140002C58.h"
#include "functions/FUN_1400068CC/FUN_1400068CC.h"
#include "functions/FUN_1400068E0/FUN_1400068E0.h"
#include "functions/FUN_140006ECC/FUN_140006ECC.h"
#include "functions/FUN_1400072C0/FUN_1400072C0.h"
#include "globals/data/_global/default.h"
#include "globals/rdata/guard/default.h"


int4 __cdecl BuildCatchObjectHelperInternal___FrameHandler4(::EHExceptionRecord_* param_1, void_t* param_2, ::FH4::HandlerType4* param_3, ::_s_CatchableType* param_4)

{
  uint8 uVar1;
  void_t* pvVar2;
  int8 iVar3;
  int4 iVar4;

  if (param_3->dispType == 0) {
    iVar3 = 0;
    iVar4 = 0;
  }
  else {
    iVar4 = param_3->dispType;
    uVar1 = _GetImageBase();
    iVar3 = (int8)iVar4 + uVar1;
  }
  if (iVar3 == 0) {
    return 0;
  }
  if (iVar4 == 0) {
    iVar3 = 0;
  }
  else {
    uVar1 = _GetImageBase();
    iVar3 = uVar1 + (int8)param_3->dispType;
  }
  if (*(char *)(iVar3 + 0x10) == '\0') {
    return 0;
  }
  if ((param_3->dispCatchObj == 0) && (-1 < (int4)param_3->adjectives)) {
    return 0;
  }
  if (-1 < (int4)param_3->adjectives) {
    param_2 = (void_t*)((uint8)param_3->dispCatchObj + *(int8 *)param_2);
  }
  if ((((param_3->adjectives & 0x80) == 0) || ((param_4->properties & 0x10) == 0)) ||
     (__WinRTOutOfMemoryExceptionCallback == 0)) {
    if ((param_3->adjectives & 8) == 0) {
      if ((param_4->properties & 1) == 0) {
        if (param_4->copyFunction == 0) {
          iVar3 = 0;
          iVar4 = 0;
        }
        else {
          iVar4 = param_4->copyFunction;
          uVar1 = _GetThrowImageBase();
          iVar3 = (int8)iVar4 + uVar1;
        }
        if (iVar3 == 0) {
          if (((param_1->params).pExceptionObject == 0) || (param_2 == 0)) {
                    /* WARNING: Subroutine does not return */
            abort();
          }
          __AdjustPointer((param_1->params).pExceptionObject,&param_4->thisDisplacement);
          memcpy();
          return 0;
        }
        if (((param_1->params).pExceptionObject != 0) && (param_2 != 0)) {
          if (iVar4 == 0) {
            iVar3 = 0;
          }
          else {
            uVar1 = _GetThrowImageBase();
            iVar3 = uVar1 + (int8)param_4->copyFunction;
          }
          if (iVar3 != 0) {
            return (uint4)((param_4->properties & 4) != 0) + 1;
          }
        }
                    /* WARNING: Subroutine does not return */
        abort();
      }
      if (((param_1->params).pExceptionObject == 0) || (param_2 == 0)) {
                    /* WARNING: Subroutine does not return */
        abort();
      }
      memcpy();
      if (param_4->sizeOrOffset != 8) {
        return 0;
      }
      if (*(int8 *)param_2 == 0) {
        return 0;
      }
      pvVar2 = *(void_t* *)param_2;
    }
    else {
      pvVar2 = (param_1->params).pExceptionObject;
      if ((pvVar2 == 0) || (param_2 == 0)) {
                    /* WARNING: Subroutine does not return */
        abort();
      }
      *(void_t* *)param_2 = pvVar2;
    }
  }
  else {
    pvVar2 = (void_t*)(*::re::unverified_call_target
                                  (reinterpret_cast<undefined8 (*)(void)>
                                             (guard::dispatch_icall_fptr)))();
    if ((pvVar2 == 0) || (param_2 == 0)) {
                    /* WARNING: Subroutine does not return */
      abort();
    }
    *(void_t* *)param_2 = pvVar2;
  }
  pvVar2 = __AdjustPointer(pvVar2,&param_4->thisDisplacement);
  *(void_t* *)param_2 = pvVar2;
  return 0;
}
```
