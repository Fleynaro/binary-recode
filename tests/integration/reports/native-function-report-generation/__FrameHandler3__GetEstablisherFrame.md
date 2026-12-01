# Function `__FrameHandler3::GetEstablisherFrame` at `0x1400060B8`

## Function information

- **Entry address:** `0x1400060B8`
- **Name:** `__FrameHandler3::GetEstablisherFrame`
- **Namespace:** `__FrameHandler3`
- **Signature:** `uint8* __cdecl GetEstablisherFrame(uint8* param_1, ::_xDISPATCHER_CONTEXT* param_2, ::_s_FuncInfo* param_3, uint8* param_4)`
- **Body ranges:** `0x1400060B8-0x140006183`
- **Body address count:** `204`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `6`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [__FrameHandler3__StateFromControlPc.md](__FrameHandler3__StateFromControlPc.md) — `StateFromControlPc` at `0x140007AB0`

### Calling functions

- [__FrameHandler3__FrameUnwindToEmptyState.md](__FrameHandler3__FrameUnwindToEmptyState.md) — `__FrameHandler3::FrameUnwindToEmptyState` at `0x140006020`
- [__FrameHandler3__GetUnwindTryBlock.md](__FrameHandler3__GetUnwindTryBlock.md) — `GetUnwindTryBlock` at `0x140007A3C`
- [__FrameHandler3__SetUnwindTryBlock.md](__FrameHandler3__SetUnwindTryBlock.md) — `SetUnwindTryBlock` at `0x140007A74`
- [CatchIt___FrameHandler3.md](CatchIt___FrameHandler3.md) — `CatchIt___FrameHandler3` at `0x1400081A0`
- [FindHandler___FrameHandler3.md](FindHandler___FrameHandler3.md) — `FindHandler___FrameHandler3` at `0x140008348`
- [__FrameHandler3__GetHandlerSearchState.md](__FrameHandler3__GetHandlerSearchState.md) — `GetHandlerSearchState` at `0x14000A76C`

</details>

## Low p-code

- **Original instructions:** `66`
- **P-code instructions (operations):** `288`

<details>
<summary>Expand low p-code</summary>

### `0x1400060B8` `MOV qword ptr [RSP + 0x10],RBX`

```text
unique_9D00:8 = INT_ADD(0x10:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x1400060BD` `MOV qword ptr [RSP + 0x18],RBP`

```text
unique_9D00:8 = INT_ADD(0x18:8, RSP)
unique_D500:8 = COPY(RBP)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x1400060C2` `PUSH RSI`

```text
unique_4F900:8 = COPY(RSI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400060C3` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400060C4` `PUSH R12`

```text
unique_4F900:8 = COPY(R12)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400060C6` `PUSH R14`

```text
unique_4F900:8 = COPY(R14)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400060C8` `PUSH R15`

```text
unique_4F900:8 = COPY(R15)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400060CA` `SUB RSP,0x20`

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

### `0x1400060CE` `MOV ESI,dword ptr [R8 + 0xc]`

```text
unique_8F00:8 = INT_ADD(R8, 0xC:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
ESI = COPY(unique_23D00:4)
RSI = INT_ZEXT(ESI)
```

### `0x1400060D2` `MOV R12,RCX`

```text
R12 = COPY(RCX)
```

### `0x1400060D5` `MOV RCX,R8`

```text
RCX = COPY(R8)
```

### `0x1400060D8` `MOV RDI,R9`

```text
RDI = COPY(R9)
```

### `0x1400060DB` `MOV R14,R8`

```text
R14 = COPY(R8)
```

### `0x1400060DE` `MOV R15,RDX`

```text
R15 = COPY(RDX)
```

### `0x1400060E1` `CALL 0x140007ab0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400060E6:8)
CALL(ram[0x140007AB0]:8)
```

### `0x1400060E6` `MOV R10,qword ptr [R12]`

```text
unique_23E00:8 = LOAD(ram, R12)
R10 = COPY(unique_23E00:8)
```

### `0x1400060EA` `MOV EBP,EAX`

```text
EBP = COPY(EAX)
RBP = INT_ZEXT(EBP)
```

### `0x1400060EC` `MOV qword ptr [RDI],R10`

```text
unique_D500:8 = COPY(R10)
STORE(ram, RDI, unique_D500:8)
```

### `0x1400060EF` `TEST ESI,ESI`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3300:4 = INT_AND(ESI, ESI)
SF = INT_SLESS(unique_D3300:4, 0x0:4)
ZF = INT_EQUAL(unique_D3300:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D3300:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400060F1` `JZ 0x14000616a`

```text
CBRANCH(ram[0x14000616A]:8, ZF)
```

### `0x1400060F3` `MOVSXD RAX,dword ptr [R14 + 0x10]`

```text
unique_8F00:8 = INT_ADD(R14, 0x10:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RAX = INT_SEXT(unique_23D00:4)
```

### `0x1400060F7` `LEA ECX,[RSI + -0x1]`

```text
unique_8F00:8 = INT_ADD(RSI, 0xFFFFFFFFFFFFFFFF:8)
ECX = SUBPIECE(unique_8F00:8, 0x0:4)
RCX = INT_ZEXT(ECX)
```

### `0x1400060FA` `MOV ESI,ECX`

```text
ESI = COPY(ECX)
RSI = INT_ZEXT(ESI)
```

### `0x1400060FC` `LEA RCX,[RCX + RCX*0x4]`

```text
unique_9300:8 = INT_MULT(RCX, 0x4:8)
unique_9500:8 = INT_ADD(RCX, unique_9300:8)
RCX = COPY(unique_9500:8)
```

### `0x140006100` `LEA RBX,[RAX + RCX*0x4]`

```text
unique_9300:8 = INT_MULT(RCX, 0x4:8)
unique_9500:8 = INT_ADD(RAX, unique_9300:8)
RBX = COPY(unique_9500:8)
```

### `0x140006104` `ADD RBX,qword ptr [R15 + 0x8]`

```text
unique_8F00:8 = INT_ADD(R15, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
CF = INT_CARRY(RBX, unique_23E00:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
OF = INT_SCARRY(RBX, unique_23E00:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RBX = INT_ADD(RBX, unique_23E00:8)
SF = INT_SLESS(RBX, 0x0:8)
ZF = INT_EQUAL(RBX, 0x0:8)
unique_58300:8 = INT_AND(RBX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006108` `CMP EBP,dword ptr [RBX + 0x4]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x4:8)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_7A600:4 = COPY(unique_D400:4)
CF = INT_LESS(EBP, unique_7A600:4)
OF = INT_SBORROW(EBP, unique_7A600:4)
unique_7A800:4 = INT_SUB(EBP, unique_7A600:4)
SF = INT_SLESS(unique_7A800:4, 0x0:4)
ZF = INT_EQUAL(unique_7A800:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A800:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000610B` `JLE 0x1400060ef`

```text
unique_25D00:1 = INT_NOTEQUAL(OF, SF)
unique_25F00:1 = BOOL_OR(ZF, unique_25D00:1)
CBRANCH(ram[0x1400060EF]:8, unique_25F00:1)
```

### `0x14000610D` `CMP EBP,dword ptr [RBX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x8:8)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_7A600:4 = COPY(unique_D400:4)
CF = INT_LESS(EBP, unique_7A600:4)
OF = INT_SBORROW(EBP, unique_7A600:4)
unique_7A800:4 = INT_SUB(EBP, unique_7A600:4)
SF = INT_SLESS(unique_7A800:4, 0x0:4)
ZF = INT_EQUAL(unique_7A800:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A800:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006110` `JG 0x1400060ef`

```text
unique_26000:1 = BOOL_NEGATE(ZF)
unique_26100:1 = INT_EQUAL(OF, SF)
unique_26300:1 = BOOL_AND(unique_26000:1, unique_26100:1)
CBRANCH(ram[0x1400060EF]:8, unique_26300:1)
```

### `0x140006112` `MOV RCX,qword ptr [R15]`

```text
unique_23E00:8 = LOAD(ram, R15)
RCX = COPY(unique_23E00:8)
```

### `0x140006115` `LEA RDX,[RSP + 0x50]`

```text
unique_9D00:8 = INT_ADD(0x50:8, RSP)
RDX = COPY(unique_9D00:8)
```

### `0x14000611A` `XOR R8D,R8D`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R8D = INT_XOR(R8D, R8D)
R8 = INT_ZEXT(R8D)
SF = INT_SLESS(R8D, 0x0:4)
ZF = INT_EQUAL(R8D, 0x0:4)
unique_58300:4 = INT_AND(R8D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000611D` `CALL qword ptr [0x14000e040]`

```text
unique_75000:8 = COPY(ram[0x14000E040]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140006123:8)
CALLIND(unique_75000:8)
```

### `0x140006123` `MOVSXD R8,dword ptr [RBX + 0x10]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x10:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
R8 = INT_SEXT(unique_23D00:4)
```

### `0x140006127` `XOR ECX,ECX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
ECX = INT_XOR(ECX, ECX)
RCX = INT_ZEXT(ECX)
SF = INT_SLESS(ECX, 0x0:4)
ZF = INT_EQUAL(ECX, 0x0:4)
unique_58300:4 = INT_AND(ECX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006129` `ADD R8,qword ptr [RSP + 0x50]`

```text
unique_9D00:8 = INT_ADD(0x50:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
CF = INT_CARRY(R8, unique_23E00:8)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
OF = INT_SCARRY(R8, unique_23E00:8)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
R8 = INT_ADD(R8, unique_23E00:8)
SF = INT_SLESS(R8, 0x0:8)
ZF = INT_EQUAL(R8, 0x0:8)
unique_58300:8 = INT_AND(R8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000612E` `MOV R9D,dword ptr [RBX + 0xc]`

```text
unique_8F00:8 = INT_ADD(RBX, 0xC:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
R9D = COPY(unique_23D00:4)
R9 = INT_ZEXT(R9D)
```

### `0x140006132` `MOV R10D,dword ptr [RAX]`

```text
unique_23D00:4 = LOAD(ram, RAX)
R10D = COPY(unique_23D00:4)
R10 = INT_ZEXT(R10D)
```

### `0x140006135` `TEST R9D,R9D`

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

### `0x140006138` `JZ 0x140006151`

```text
CBRANCH(ram[0x140006151]:8, ZF)
```

### `0x14000613A` `LEA RDX,[R8 + 0xc]`

```text
unique_8F00:8 = INT_ADD(R8, 0xC:8)
RDX = COPY(unique_8F00:8)
```

### `0x14000613E` `MOVSXD RAX,dword ptr [RDX]`

```text
unique_23D00:4 = LOAD(ram, RDX)
RAX = INT_SEXT(unique_23D00:4)
```

### `0x140006141` `CMP RAX,R10`

```text
unique_7A900:8 = COPY(R10)
CF = INT_LESS(RAX, unique_7A900:8)
OF = INT_SBORROW(RAX, unique_7A900:8)
unique_7AB00:8 = INT_SUB(RAX, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006144` `JZ 0x140006151`

```text
CBRANCH(ram[0x140006151]:8, ZF)
```

### `0x140006146` `INC ECX`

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

### `0x140006148` `ADD RDX,0x14`

```text
CF = INT_CARRY(RDX, 0x14:8)
OF = INT_SCARRY(RDX, 0x14:8)
RDX = INT_ADD(RDX, 0x14:8)
SF = INT_SLESS(RDX, 0x0:8)
ZF = INT_EQUAL(RDX, 0x0:8)
unique_58300:8 = INT_AND(RDX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000614C` `CMP ECX,R9D`

```text
unique_7A300:4 = COPY(R9D)
CF = INT_LESS(ECX, unique_7A300:4)
OF = INT_SBORROW(ECX, unique_7A300:4)
unique_7A500:4 = INT_SUB(ECX, unique_7A300:4)
SF = INT_SLESS(unique_7A500:4, 0x0:4)
ZF = INT_EQUAL(unique_7A500:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A500:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000614F` `JC 0x14000613e`

```text
CBRANCH(ram[0x14000613E]:8, CF)
```

### `0x140006151` `CMP ECX,R9D`

```text
unique_7A300:4 = COPY(R9D)
CF = INT_LESS(ECX, unique_7A300:4)
OF = INT_SBORROW(ECX, unique_7A300:4)
unique_7A500:4 = INT_SUB(ECX, unique_7A300:4)
SF = INT_SLESS(unique_7A500:4, 0x0:4)
ZF = INT_EQUAL(unique_7A500:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A500:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006154` `JNC 0x1400060ef`

```text
unique_24D00:1 = BOOL_NEGATE(CF)
CBRANCH(ram[0x1400060EF]:8, unique_24D00:1)
```

### `0x140006156` `MOV RAX,qword ptr [R12]`

```text
unique_23E00:8 = LOAD(ram, R12)
RAX = COPY(unique_23E00:8)
```

### `0x14000615A` `LEA RCX,[RCX + RCX*0x4]`

```text
unique_9300:8 = INT_MULT(RCX, 0x4:8)
unique_9500:8 = INT_ADD(RCX, unique_9300:8)
RCX = COPY(unique_9500:8)
```

### `0x14000615E` `MOVSXD RCX,dword ptr [R8 + RCX*0x4 + 0x10]`

```text
unique_9E00:8 = INT_ADD(0x10:8, R8)
unique_9F00:8 = INT_MULT(RCX, 0x4:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_23D00:4 = LOAD(ram, unique_A100:8)
RCX = INT_SEXT(unique_23D00:4)
```

### `0x140006163` `MOV RCX,qword ptr [RCX + RAX*0x1]`

```text
unique_9300:8 = INT_MULT(RAX, 0x1:8)
unique_9500:8 = INT_ADD(RCX, unique_9300:8)
unique_23E00:8 = LOAD(ram, unique_9500:8)
RCX = COPY(unique_23E00:8)
```

### `0x140006167` `MOV qword ptr [RDI],RCX`

```text
unique_D500:8 = COPY(RCX)
STORE(ram, RDI, unique_D500:8)
```

### `0x14000616A` `MOV RBX,qword ptr [RSP + 0x58]`

```text
unique_9D00:8 = INT_ADD(0x58:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x14000616F` `MOV RAX,RDI`

```text
RAX = COPY(RDI)
```

### `0x140006172` `MOV RBP,qword ptr [RSP + 0x60]`

```text
unique_9D00:8 = INT_ADD(0x60:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBP = COPY(unique_23E00:8)
```

### `0x140006177` `ADD RSP,0x20`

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

### `0x14000617B` `POP R15`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R15 = COPY(unique_A7200:8)
```

### `0x14000617D` `POP R14`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R14 = COPY(unique_A7200:8)
```

### `0x14000617F` `POP R12`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R12 = COPY(unique_A7200:8)
```

### `0x140006181` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x140006182` `POP RSI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RSI = COPY(unique_A7200:8)
```

### `0x140006183` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_3` | `PdbFunctionType_8486` |
| Parameter `param_2` | `PdbFunctionType_8495` |
| Parameter `param_1`<br>Parameter `param_4`<br>Return type | `PdbSimplePointer_6` |

## Decompiled C

```c
#include "functions/FUN_1400060B8/FUN_1400060B8.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"
#include "functions/FUN_140007AB0/FUN_140007AB0.h"

namespace __FrameHandler3 {

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

uint8* __cdecl GetEstablisherFrame(uint8* param_1, ::_xDISPATCHER_CONTEXT* param_2, ::_s_FuncInfo* param_3, uint8* param_4)

{
  int4 iVar1;
  uint4 *puVar2;
  uint4 uVar3;
  uint8 uVar4;
  int4 *piVar5;
  int8 iVar6;
  uint4 uVar7;
  int8 iVar8;
  uint4 uVar9;
  int8 local_res8;

  uVar7 = param_3->nTryBlocks;
  iVar1 = FrameHandler3_ns::StateFromControlPc(param_3,param_2);
  *param_4 = *param_1;
  do {
    do {
      if (uVar7 == 0) {
        return param_4;
      }
      uVar7 = uVar7 - 1;
      iVar6 = (int8)param_3->dispTryBlockMap + (uint8)uVar7 * 0x14 + param_2->ImageBase;
    } while ((iVar1 <= *(int4 *)(iVar6 + 4)) || (*(int4 *)(iVar6 + 8) < iVar1));
    puVar2 = (uint4 *)__imp_RtlLookupFunctionEntry(param_2->ControlPc,&local_res8,0);
    uVar4 = 0;
    iVar8 = *(int4 *)(iVar6 + 0x10) + local_res8;
    uVar9 = *(uint4 *)(iVar6 + 0xc);
    if (uVar9 != 0) {
      piVar5 = (int4 *)(iVar8 + 0xc);
      do {
        if ((int8)*piVar5 == (uint8)*puVar2) break;
        uVar3 = (int4)uVar4 + 1;
        uVar4 = (uint8)uVar3;
        piVar5 = piVar5 + 5;
      } while (uVar3 < uVar9);
    }
    if ((uint4)uVar4 < uVar9) {
      *param_4 = *(uint8 *)((int8)*(int4 *)(iVar8 + 0x10 + uVar4 * 0x14) + *param_1);
      return param_4;
    }
  } while( true );
}
} // namespace __FrameHandler3
```
