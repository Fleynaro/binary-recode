# Function `IsInExceptionSpec` at `0x14000A804`

## Function information

- **Entry address:** `0x14000A804`
- **Name:** `IsInExceptionSpec`
- **Namespace:** `Global`
- **Signature:** `uint1 __cdecl IsInExceptionSpec(::EHExceptionRecord_* param_1, ::_s_ESTypeList* param_2)`
- **Body ranges:** `0x14000A804-0x14000A8EF`
- **Body address count:** `236`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `4`
- **Calling functions:** `2`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [abort.md](abort.md) — `abort` at `0x140002C58`
- [_GetImageBase.md](_GetImageBase.md) — `_GetImageBase` at `0x1400068CC`
- [_GetThrowImageBase.md](_GetThrowImageBase.md) — `_GetThrowImageBase` at `0x1400068E0`
- [TypeMatchHelper___FrameHandler3.md](TypeMatchHelper___FrameHandler3.md) — `TypeMatchHelper___FrameHandler3` at `0x140009228`

### Calling functions

- [FindHandler___FrameHandler3.md](FindHandler___FrameHandler3.md) — `FindHandler___FrameHandler3` at `0x140008348`
- [FindHandler___FrameHandler4.md](FindHandler___FrameHandler4.md) — `FindHandler___FrameHandler4` at `0x140008820`

</details>

## Low p-code

- **Original instructions:** `69`
- **P-code instructions (operations):** `295`

<details>
<summary>Expand low p-code</summary>

### `0x14000A804` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000A809` `MOV qword ptr [RSP + 0x18],RBP`

```text
unique_9D00:8 = INT_ADD(0x18:8, RSP)
unique_D500:8 = COPY(RBP)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000A80E` `MOV qword ptr [RSP + 0x20],RSI`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000A813` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000A814` `PUSH R12`

```text
unique_4F900:8 = COPY(R12)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000A816` `PUSH R13`

```text
unique_4F900:8 = COPY(R13)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000A818` `PUSH R14`

```text
unique_4F900:8 = COPY(R14)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000A81A` `PUSH R15`

```text
unique_4F900:8 = COPY(R15)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000A81C` `SUB RSP,0x20`

```text
CF = INT_LESS(RSP, 0x20:8)
OF = INT_SBORROW(RSP, 0x20:8)
RSP = INT_SUB(RSP, 0x20:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A820` `MOV RBP,RDX`

```text
RBP = COPY(RDX)
```

### `0x14000A823` `MOV R13,RCX`

```text
R13 = COPY(RCX)
```

### `0x14000A826` `TEST RDX,RDX`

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

### `0x14000A829` `JZ 0x14000a8eb`

```text
CBRANCH(ram[0x14000A8EB]:8, ZF)
```

### `0x14000A82F` `XOR R15B,R15B`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R15B = INT_XOR(R15B, R15B)
SF = INT_SLESS(R15B, 0x0:1)
ZF = INT_EQUAL(R15B, 0x0:1)
unique_58300:1 = INT_AND(R15B, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A832` `XOR ESI,ESI`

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

### `0x14000A834` `CMP dword ptr [RDX],ESI`

```text
unique_23D00:4 = LOAD(ram, RDX)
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

### `0x14000A836` `JLE 0x14000a8cb`

```text
unique_25D00:1 = INT_NOTEQUAL(OF, SF)
unique_25F00:1 = BOOL_OR(ZF, unique_25D00:1)
CBRANCH(ram[0x14000A8CB]:8, unique_25F00:1)
```

### `0x14000A83C` `CALL 0x1400068e0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A841:8)
CALL(ram[0x1400068E0]:8)
```

### `0x14000A841` `MOV RDX,RAX`

```text
RDX = COPY(RAX)
```

### `0x14000A844` `MOV RAX,qword ptr [R13 + 0x30]`

```text
unique_8F00:8 = INT_ADD(R13, 0x30:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000A848` `MOVSXD R12,dword ptr [RAX + 0xc]`

```text
unique_8F00:8 = INT_ADD(RAX, 0xC:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
R12 = INT_SEXT(unique_23D00:4)
```

### `0x14000A84C` `ADD R12,0x4`

```text
CF = INT_CARRY(R12, 0x4:8)
OF = INT_SCARRY(R12, 0x4:8)
R12 = INT_ADD(R12, 0x4:8)
SF = INT_SLESS(R12, 0x0:8)
ZF = INT_EQUAL(R12, 0x0:8)
unique_58300:8 = INT_AND(R12, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A850` `ADD R12,RDX`

```text
CF = INT_CARRY(R12, RDX)
OF = INT_SCARRY(R12, RDX)
R12 = INT_ADD(R12, RDX)
SF = INT_SLESS(R12, 0x0:8)
ZF = INT_EQUAL(R12, 0x0:8)
unique_58300:8 = INT_AND(R12, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A853` `CALL 0x1400068e0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A858:8)
CALL(ram[0x1400068E0]:8)
```

### `0x14000A858` `MOV RDX,RAX`

```text
RDX = COPY(RAX)
```

### `0x14000A85B` `MOV RAX,qword ptr [R13 + 0x30]`

```text
unique_8F00:8 = INT_ADD(R13, 0x30:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000A85F` `MOVSXD RCX,dword ptr [RAX + 0xc]`

```text
unique_8F00:8 = INT_ADD(RAX, 0xC:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RCX = INT_SEXT(unique_23D00:4)
```

### `0x14000A863` `MOV R14D,dword ptr [RDX + RCX*0x1]`

```text
unique_9300:8 = INT_MULT(RCX, 0x1:8)
unique_9500:8 = INT_ADD(RDX, unique_9300:8)
unique_23D00:4 = LOAD(ram, unique_9500:8)
R14D = COPY(unique_23D00:4)
R14 = INT_ZEXT(R14D)
```

### `0x14000A867` `TEST R14D,R14D`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3300:4 = INT_AND(R14D, R14D)
SF = INT_SLESS(unique_D3300:4, 0x0:4)
ZF = INT_EQUAL(unique_D3300:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D3300:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A86A` `JLE 0x14000a8c0`

```text
unique_25D00:1 = INT_NOTEQUAL(OF, SF)
unique_25F00:1 = BOOL_OR(ZF, unique_25D00:1)
CBRANCH(ram[0x14000A8C0]:8, unique_25F00:1)
```

### `0x14000A86C` `MOVSXD RAX,ESI`

```text
RAX = INT_SEXT(ESI)
```

### `0x14000A86F` `LEA RAX,[RAX + RAX*0x4]`

```text
unique_9300:8 = INT_MULT(RAX, 0x4:8)
unique_9500:8 = INT_ADD(RAX, unique_9300:8)
RAX = COPY(unique_9500:8)
```

### `0x14000A873` `MOV qword ptr [RSP + 0x58],RAX`

```text
unique_9D00:8 = INT_ADD(0x58:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000A878` `CALL 0x1400068e0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A87D:8)
CALL(ram[0x1400068E0]:8)
```

### `0x14000A87D` `MOV RBX,qword ptr [R13 + 0x30]`

```text
unique_8F00:8 = INT_ADD(R13, 0x30:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RBX = COPY(unique_23E00:8)
```

### `0x14000A881` `MOV RDI,RAX`

```text
RDI = COPY(RAX)
```

### `0x14000A884` `MOVSXD RAX,dword ptr [R12]`

```text
unique_23D00:4 = LOAD(ram, R12)
RAX = INT_SEXT(unique_23D00:4)
```

### `0x14000A888` `ADD RDI,RAX`

```text
CF = INT_CARRY(RDI, RAX)
OF = INT_SCARRY(RDI, RAX)
RDI = INT_ADD(RDI, RAX)
SF = INT_SLESS(RDI, 0x0:8)
ZF = INT_EQUAL(RDI, 0x0:8)
unique_58300:8 = INT_AND(RDI, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A88B` `CALL 0x1400068cc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A890:8)
CALL(ram[0x1400068CC]:8)
```

### `0x14000A890` `MOV RDX,qword ptr [RSP + 0x58]`

```text
unique_9D00:8 = INT_ADD(0x58:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RDX = COPY(unique_23E00:8)
```

### `0x14000A895` `MOV R8,RBX`

```text
R8 = COPY(RBX)
```

### `0x14000A898` `MOVSXD RCX,dword ptr [RBP + 0x4]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x4:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RCX = INT_SEXT(unique_23D00:4)
```

### `0x14000A89C` `LEA RAX,[RAX + RDX*0x4]`

```text
unique_9300:8 = INT_MULT(RDX, 0x4:8)
unique_9500:8 = INT_ADD(RAX, unique_9300:8)
RAX = COPY(unique_9500:8)
```

### `0x14000A8A0` `MOV RDX,RDI`

```text
RDX = COPY(RDI)
```

### `0x14000A8A3` `ADD RCX,RAX`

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

### `0x14000A8A6` `CALL 0x140009228`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A8AB:8)
CALL(ram[0x140009228]:8)
```

### `0x14000A8AB` `TEST EAX,EAX`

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

### `0x14000A8AD` `JNZ 0x14000a8bd`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000A8BD]:8, unique_24F00:1)
```

### `0x14000A8AF` `DEC R14D`

```text
OF = INT_SBORROW(R14D, 0x1:4)
R14D = INT_SUB(R14D, 0x1:4)
R14 = INT_ZEXT(R14D)
SF = INT_SLESS(R14D, 0x0:4)
ZF = INT_EQUAL(R14D, 0x0:4)
unique_58300:4 = INT_AND(R14D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A8B2` `ADD R12,0x4`

```text
CF = INT_CARRY(R12, 0x4:8)
OF = INT_SCARRY(R12, 0x4:8)
R12 = INT_ADD(R12, 0x4:8)
SF = INT_SLESS(R12, 0x0:8)
ZF = INT_EQUAL(R12, 0x0:8)
unique_58300:8 = INT_AND(R12, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A8B6` `TEST R14D,R14D`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3300:4 = INT_AND(R14D, R14D)
SF = INT_SLESS(unique_D3300:4, 0x0:4)
ZF = INT_EQUAL(unique_D3300:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D3300:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A8B9` `JG 0x14000a878`

```text
unique_26000:1 = BOOL_NEGATE(ZF)
unique_26100:1 = INT_EQUAL(OF, SF)
unique_26300:1 = BOOL_AND(unique_26000:1, unique_26100:1)
CBRANCH(ram[0x14000A878]:8, unique_26300:1)
```

### `0x14000A8BB` `JMP 0x14000a8c0`

```text
BRANCH(ram[0x14000A8C0]:8)
```

### `0x14000A8BD` `MOV R15B,0x1`

```text
R15B = COPY(0x1:1)
```

### `0x14000A8C0` `INC ESI`

```text
OF = INT_SCARRY(ESI, 0x1:4)
ESI = INT_ADD(ESI, 0x1:4)
RSI = INT_ZEXT(ESI)
SF = INT_SLESS(ESI, 0x0:4)
ZF = INT_EQUAL(ESI, 0x0:4)
unique_58300:4 = INT_AND(ESI, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A8C2` `CMP ESI,dword ptr [RBP]`

```text
unique_D400:4 = LOAD(ram, RBP)
unique_7A600:4 = COPY(unique_D400:4)
CF = INT_LESS(ESI, unique_7A600:4)
OF = INT_SBORROW(ESI, unique_7A600:4)
unique_7A800:4 = INT_SUB(ESI, unique_7A600:4)
SF = INT_SLESS(unique_7A800:4, 0x0:4)
ZF = INT_EQUAL(unique_7A800:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A800:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A8C5` `JL 0x14000a83c`

```text
unique_25A00:1 = INT_NOTEQUAL(OF, SF)
CBRANCH(ram[0x14000A83C]:8, unique_25A00:1)
```

### `0x14000A8CB` `MOV RBX,qword ptr [RSP + 0x50]`

```text
unique_9D00:8 = INT_ADD(0x50:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x14000A8D0` `MOV AL,R15B`

```text
AL = COPY(R15B)
```

### `0x14000A8D3` `MOV RBP,qword ptr [RSP + 0x60]`

```text
unique_9D00:8 = INT_ADD(0x60:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBP = COPY(unique_23E00:8)
```

### `0x14000A8D8` `MOV RSI,qword ptr [RSP + 0x68]`

```text
unique_9D00:8 = INT_ADD(0x68:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RSI = COPY(unique_23E00:8)
```

### `0x14000A8DD` `ADD RSP,0x20`

```text
CF = INT_CARRY(RSP, 0x20:8)
OF = INT_SCARRY(RSP, 0x20:8)
RSP = INT_ADD(RSP, 0x20:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A8E1` `POP R15`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R15 = COPY(unique_A7200:8)
```

### `0x14000A8E3` `POP R14`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R14 = COPY(unique_A7200:8)
```

### `0x14000A8E5` `POP R13`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R13 = COPY(unique_A7200:8)
```

### `0x14000A8E7` `POP R12`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R12 = COPY(unique_A7200:8)
```

### `0x14000A8E9` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x14000A8EA` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x14000A8EB` `CALL 0x140002c58`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A8F0:8)
CALL(ram[0x140002C58]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1` | `PdbFunctionType_7579` |
| Parameter `param_2` | `PdbFunctionType_8548` |
| Return type | [`uint1`](types/uint1.md) |

## Decompiled C

```c
#include "functions/FUN_14000A804/FUN_14000A804.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"
#include "functions/FUN_140002C58/FUN_140002C58.h"
#include "functions/FUN_1400068CC/FUN_1400068CC.h"
#include "functions/FUN_1400068E0/FUN_1400068E0.h"
#include "functions/FUN_140009228/FUN_140009228.h"


uint1 __cdecl IsInExceptionSpec(::EHExceptionRecord_* param_1, ::_s_ESTypeList* param_2)

{
  int4 iVar1;
  uint8 uVar2;
  uint8 uVar3;
  int4 iVar4;
  int4 *piVar5;
  int4 iVar6;
  uint1 uVar7;
  _s_ThrowInfo* p_Var8;

  if (param_2 == 0) {
                    /* WARNING: Subroutine does not return */
    abort();
  }
  uVar7 = 0;
  iVar4 = 0;
  if (0 < param_2->nCount) {
    do {
      uVar2 = _GetThrowImageBase();
      piVar5 = (int4 *)((int8)((param_1->params).pThrowInfo)->pCatchableTypeArray + 4 + uVar2);
      uVar2 = _GetThrowImageBase();
      iVar6 = *(int4 *)(uVar2 + (int8)((param_1->params).pThrowInfo)->pCatchableTypeArray);
      if (0 < iVar6) {
        do {
          uVar2 = _GetThrowImageBase();
          p_Var8 = (param_1->params).pThrowInfo;
          iVar1 = *piVar5;
          uVar3 = _GetImageBase();
          iVar1 = TypeMatchHelper___FrameHandler3
                            ((_s_HandlerType*)
                             ((int8)param_2->dispTypeArray + uVar3 + (int8)iVar4 * 0x14),
                             (_s_CatchableType*)(uVar2 + (int8)iVar1),p_Var8);
          if (iVar1 != 0) {
            uVar7 = 1;
            break;
          }
          iVar6 = iVar6 + -1;
          piVar5 = piVar5 + 1;
        } while (0 < iVar6);
      }
      iVar4 = iVar4 + 1;
    } while (iVar4 < param_2->nCount);
  }
  return uVar7;
}
```
