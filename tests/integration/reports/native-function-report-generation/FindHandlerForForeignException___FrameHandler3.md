# Function `FindHandlerForForeignException___FrameHandler3` at `0x140008D1C`

## Function information

- **Entry address:** `0x140008D1C`
- **Name:** `FindHandlerForForeignException___FrameHandler3`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl FindHandlerForForeignException___FrameHandler3(::EHExceptionRecord_* param_1, uint8* param_2, ::_CONTEXT* param_3, ::_xDISPATCHER_CONTEXT* param_4, ::_s_FuncInfo* param_5, int4 param_6, int4 param_7, uint8* param_8)`
- **Body ranges:** `0x140008D1C-0x140008F33`
- **Body address count:** `536`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `6`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [abort.md](abort.md) — `abort` at `0x140002C58`
- [_CallSETranslator___FrameHandler3.md](_CallSETranslator___FrameHandler3.md) — `_CallSETranslator___FrameHandler3_` at `0x140005DBC`
- [__FrameHandler3__GetRangeOfTrysToCheck.md](__FrameHandler3__GetRangeOfTrysToCheck.md) — `GetRangeOfTrysToCheck` at `0x1400061A8`
- [_GetImageBase.md](_GetImageBase.md) — `_GetImageBase` at `0x1400068CC`
- [vcrt__getptd.md](vcrt__getptd.md) — `getptd` at `0x140007938`
- [CatchIt___FrameHandler3.md](CatchIt___FrameHandler3.md) — `CatchIt___FrameHandler3` at `0x1400081A0`

### Calling functions

- [FindHandler___FrameHandler3.md](FindHandler___FrameHandler3.md) — `FindHandler___FrameHandler3` at `0x140008348`

</details>

## Low p-code

- **Original instructions:** `143`
- **P-code instructions (operations):** `660`

<details>
<summary>Expand low p-code</summary>

### `0x140008D1C` `MOV RAX,RSP`

```text
RAX = COPY(RSP)
```

### `0x140008D1F` `MOV qword ptr [RAX + 0x20],RBX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x20:8)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140008D23` `MOV qword ptr [RAX + 0x18],R8`

```text
unique_8F00:8 = INT_ADD(RAX, 0x18:8)
unique_D500:8 = COPY(R8)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140008D27` `MOV qword ptr [RAX + 0x10],RDX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x10:8)
unique_D500:8 = COPY(RDX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140008D2B` `PUSH RBP`

```text
unique_4F900:8 = COPY(RBP)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140008D2C` `PUSH RSI`

```text
unique_4F900:8 = COPY(RSI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140008D2D` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140008D2E` `PUSH R12`

```text
unique_4F900:8 = COPY(R12)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140008D30` `PUSH R13`

```text
unique_4F900:8 = COPY(R13)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140008D32` `PUSH R14`

```text
unique_4F900:8 = COPY(R14)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140008D34` `PUSH R15`

```text
unique_4F900:8 = COPY(R15)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140008D36` `LEA RBP,[RAX + -0x3f]`

```text
unique_8F00:8 = INT_ADD(RAX, 0xFFFFFFFFFFFFFFC1:8)
RBP = COPY(unique_8F00:8)
```

### `0x140008D3A` `SUB RSP,0xc0`

```text
CF = INT_LESS(RSP, 0xC0:8)
OF = INT_SBORROW(RSP, 0xC0:8)
RSP = INT_SUB(RSP, 0xC0:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140008D41` `CMP dword ptr [RCX],0x80000003`

```text
unique_23D00:4 = LOAD(ram, RCX)
unique_78200:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_78200:4, 0x80000003:4)
OF = INT_SBORROW(unique_78200:4, 0x80000003:4)
unique_78400:4 = INT_SUB(unique_78200:4, 0x80000003:4)
SF = INT_SLESS(unique_78400:4, 0x0:4)
ZF = INT_EQUAL(unique_78400:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140008D47` `MOV RSI,R9`

```text
RSI = COPY(R9)
```

### `0x140008D4A` `MOV R15,R8`

```text
R15 = COPY(R8)
```

### `0x140008D4D` `MOV R14,RCX`

```text
R14 = COPY(RCX)
```

### `0x140008D50` `JZ 0x140008dc0`

```text
CBRANCH(ram[0x140008DC0]:8, ZF)
```

### `0x140008D52` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140008D57:8)
CALL(ram[0x140007938]:8)
```

### `0x140008D57` `MOV R12D,dword ptr [RBP + 0x6f]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x6F:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
R12D = COPY(unique_23D00:4)
R12 = INT_ZEXT(R12D)
```

### `0x140008D5B` `MOV RDI,qword ptr [RBP + 0x67]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x67:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RDI = COPY(unique_23E00:8)
```

### `0x140008D5F` `CMP qword ptr [RAX + 0x10],0x0`

```text
unique_8F00:8 = INT_ADD(RAX, 0x10:8)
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

### `0x140008D64` `JZ 0x140008ddb`

```text
CBRANCH(ram[0x140008DDB]:8, ZF)
```

### `0x140008D66` `XOR ECX,ECX`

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

### `0x140008D68` `CALL qword ptr [0x14000e170]`

```text
unique_75000:8 = COPY(ram[0x14000E170]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140008D6E:8)
CALLIND(unique_75000:8)
```

### `0x140008D6E` `MOV RBX,RAX`

```text
RBX = COPY(RAX)
```

### `0x140008D71` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140008D76:8)
CALL(ram[0x140007938]:8)
```

### `0x140008D76` `CMP qword ptr [RAX + 0x10],RBX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x10:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
unique_79A00:8 = COPY(unique_23E00:8)
CF = INT_LESS(unique_79A00:8, RBX)
OF = INT_SBORROW(unique_79A00:8, RBX)
unique_79C00:8 = INT_SUB(unique_79A00:8, RBX)
SF = INT_SLESS(unique_79C00:8, 0x0:8)
ZF = INT_EQUAL(unique_79C00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79C00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140008D7A` `JZ 0x140008ddb`

```text
CBRANCH(ram[0x140008DDB]:8, ZF)
```

### `0x140008D7C` `CMP dword ptr [R14],0xe0434f4d`

```text
unique_23D00:4 = LOAD(ram, R14)
unique_78200:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_78200:4, 0xE0434F4D:4)
OF = INT_SBORROW(unique_78200:4, 0xE0434F4D:4)
unique_78400:4 = INT_SUB(unique_78200:4, 0xE0434F4D:4)
SF = INT_SLESS(unique_78400:4, 0x0:4)
ZF = INT_EQUAL(unique_78400:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140008D83` `JZ 0x140008ddb`

```text
CBRANCH(ram[0x140008DDB]:8, ZF)
```

### `0x140008D85` `CMP dword ptr [R14],0xe0434352`

```text
unique_23D00:4 = LOAD(ram, R14)
unique_78200:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_78200:4, 0xE0434352:4)
OF = INT_SBORROW(unique_78200:4, 0xE0434352:4)
unique_78400:4 = INT_SUB(unique_78200:4, 0xE0434352:4)
SF = INT_SLESS(unique_78400:4, 0x0:4)
ZF = INT_EQUAL(unique_78400:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140008D8C` `MOV R13D,dword ptr [RBP + 0x77]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x77:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
R13D = COPY(unique_23D00:4)
R13 = INT_ZEXT(R13D)
```

### `0x140008D90` `JZ 0x140008ddf`

```text
CBRANCH(ram[0x140008DDF]:8, ZF)
```

### `0x140008D92` `MOV RAX,qword ptr [RBP + 0x7f]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x7F:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x140008D96` `MOV R9,RSI`

```text
R9 = COPY(RSI)
```

### `0x140008D99` `MOV RDX,qword ptr [RBP + 0x4f]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x4F:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RDX = COPY(unique_23E00:8)
```

### `0x140008D9D` `MOV R8,R15`

```text
R8 = COPY(R15)
```

### `0x140008DA0` `MOV dword ptr [RSP + 0x38],R12D`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_D400:4 = COPY(R12D)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140008DA5` `MOV RCX,R14`

```text
RCX = COPY(R14)
```

### `0x140008DA8` `MOV qword ptr [RSP + 0x30],RAX`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140008DAD` `MOV dword ptr [RSP + 0x28],R13D`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D400:4 = COPY(R13D)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140008DB2` `MOV qword ptr [RSP + 0x20],RDI`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RDI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140008DB7` `CALL 0x140005dbc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140008DBC:8)
CALL(ram[0x140005DBC]:8)
```

### `0x140008DBC` `TEST EAX,EAX`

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

### `0x140008DBE` `JZ 0x140008ddf`

```text
CBRANCH(ram[0x140008DDF]:8, ZF)
```

### `0x140008DC0` `MOV RBX,qword ptr [RSP + 0x118]`

```text
unique_A600:8 = INT_ADD(0x118:8, RSP)
unique_23E00:8 = LOAD(ram, unique_A600:8)
RBX = COPY(unique_23E00:8)
```

### `0x140008DC8` `ADD RSP,0xc0`

```text
CF = INT_CARRY(RSP, 0xC0:8)
OF = INT_SCARRY(RSP, 0xC0:8)
RSP = INT_ADD(RSP, 0xC0:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140008DCF` `POP R15`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R15 = COPY(unique_A7200:8)
```

### `0x140008DD1` `POP R14`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R14 = COPY(unique_A7200:8)
```

### `0x140008DD3` `POP R13`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R13 = COPY(unique_A7200:8)
```

### `0x140008DD5` `POP R12`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R12 = COPY(unique_A7200:8)
```

### `0x140008DD7` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x140008DD8` `POP RSI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RSI = COPY(unique_A7200:8)
```

### `0x140008DD9` `POP RBP`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBP = COPY(unique_A7200:8)
```

### `0x140008DDA` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x140008DDB` `MOV R13D,dword ptr [RBP + 0x77]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x77:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
R13D = COPY(unique_23D00:4)
R13 = INT_ZEXT(R13D)
```

### `0x140008DDF` `MOV RAX,qword ptr [RSI + 0x8]`

```text
unique_8F00:8 = INT_ADD(RSI, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x140008DE3` `MOV qword ptr [RBP + -0x51],RAX`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFAF:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140008DE7` `MOV qword ptr [RBP + -0x59],RDI`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFA7:8)
unique_D500:8 = COPY(RDI)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140008DEB` `CMP dword ptr [RDI + 0xc],0x0`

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

### `0x140008DEF` `JBE 0x140008f2f`

```text
unique_25100:1 = BOOL_OR(CF, ZF)
CBRANCH(ram[0x140008F2F]:8, unique_25100:1)
```

### `0x140008DF5` `MOV dword ptr [RSP + 0x28],R13D`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D400:4 = COPY(R13D)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140008DFA` `LEA RDX,[RBP + -0x59]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFA7:8)
RDX = COPY(unique_8F00:8)
```

### `0x140008DFE` `MOV R9,RSI`

```text
R9 = COPY(RSI)
```

### `0x140008E01` `MOV qword ptr [RSP + 0x20],RDI`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RDI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140008E06` `MOV R8D,R12D`

```text
R8D = COPY(R12D)
R8 = INT_ZEXT(R8D)
```

### `0x140008E09` `LEA RCX,[RBP + -0x21]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFDF:8)
RCX = COPY(unique_8F00:8)
```

### `0x140008E0D` `CALL 0x1400061a8`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140008E12:8)
CALL(ram[0x1400061A8]:8)
```

### `0x140008E12` `MOVUPS XMM0, xmmword ptr [RBP + -0x21]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFDF:8)
unique_D700:16 = LOAD(ram, unique_8F00:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM0_Da = COPY(unique_10F400:4)
XMM0_Db = COPY(unique_10F404:4)
XMM0_Dc = COPY(unique_10F408:4)
XMM0_Dd = COPY(unique_10F40C:4)
```

### `0x140008E16` `MOVDQU xmmword ptr [RBP + -0x49], XMM0`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFB7:8)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x140008E1B` `PSRLDQ XMM0, 0x8`

```text
unique_160600:4 = INT_MULT(0x8:4, 0x8:4)
XMM0 = INT_RIGHT(XMM0, unique_160600:4)
```

### `0x140008E20` `MOVD EAX, XMM0`

```text
EAX = SUBPIECE(XMM0, 0x0:4)
RAX = INT_ZEXT(EAX)
```

### `0x140008E24` `CMP EAX,dword ptr [RBP + -0x9]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFF7:8)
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

### `0x140008E27` `JNC 0x140008dc0`

```text
unique_24D00:1 = BOOL_NEGATE(CF)
CBRANCH(ram[0x140008DC0]:8, unique_24D00:1)
```

### `0x140008E29` `MOV R9,qword ptr [RBP + -0x21]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFDF:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
R9 = COPY(unique_23E00:8)
```

### `0x140008E2D` `MOV R15D,dword ptr [RBP + -0x41]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFBF:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
R15D = COPY(unique_23D00:4)
R15 = INT_ZEXT(R15D)
```

### `0x140008E31` `MOV qword ptr [RBP + 0x47],R9`

```text
unique_8F00:8 = INT_ADD(RBP, 0x47:8)
unique_D500:8 = COPY(R9)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140008E35` `MOV RAX,qword ptr [RBP + -0x49]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFB7:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x140008E39` `MOV RAX,qword ptr [RAX]`

```text
unique_23E00:8 = LOAD(ram, RAX)
RAX = COPY(unique_23E00:8)
```

### `0x140008E3C` `MOVSXD RDX,dword ptr [RAX + 0x10]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x10:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RDX = INT_SEXT(unique_23D00:4)
```

### `0x140008E40` `MOV EAX,R15D`

```text
EAX = COPY(R15D)
RAX = INT_ZEXT(EAX)
```

### `0x140008E43` `LEA RCX,[RAX + RAX*0x4]`

```text
unique_9300:8 = INT_MULT(RAX, 0x4:8)
unique_9500:8 = INT_ADD(RAX, unique_9300:8)
RCX = COPY(unique_9500:8)
```

### `0x140008E47` `MOV RAX,qword ptr [R9 + 0x8]`

```text
unique_8F00:8 = INT_ADD(R9, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x140008E4B` `LEA R8,[RDX + RCX*0x4]`

```text
unique_9300:8 = INT_MULT(RCX, 0x4:8)
unique_9500:8 = INT_ADD(RDX, unique_9300:8)
R8 = COPY(unique_9500:8)
```

### `0x140008E4F` `MOVUPS XMM0, xmmword ptr [R8 + RAX*0x1]`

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

### `0x140008E54` `MOVSXD RDX,dword ptr [R8 + RAX*0x1 + 0x10]`

```text
unique_9E00:8 = INT_ADD(0x10:8, R8)
unique_9F00:8 = INT_MULT(RAX, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_23D00:4 = LOAD(ram, unique_A100:8)
RDX = INT_SEXT(unique_23D00:4)
```

### `0x140008E59` `MOV dword ptr [RBP + -0x29],EDX`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFD7:8)
unique_D400:4 = COPY(EDX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x140008E5C` `MOVD EAX, XMM0`

```text
EAX = SUBPIECE(XMM0, 0x0:4)
RAX = INT_ZEXT(EAX)
```

### `0x140008E60` `MOVUPS xmmword ptr [RBP + -0x39], XMM0`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFC7:8)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x140008E64` `CMP EAX,R12D`

```text
unique_7A300:4 = COPY(R12D)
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

### `0x140008E67` `JG 0x140008f15`

```text
unique_26000:1 = BOOL_NEGATE(ZF)
unique_26100:1 = INT_EQUAL(OF, SF)
unique_26300:1 = BOOL_AND(unique_26000:1, unique_26100:1)
CBRANCH(ram[0x140008F15]:8, unique_26300:1)
```

### `0x140008E6D` `MOV RAX,qword ptr [RBP + -0x39]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFC7:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x140008E71` `SHR RAX,0x20`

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

### `0x140008E75` `CMP R12D,EAX`

```text
unique_7A300:4 = COPY(EAX)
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

### `0x140008E78` `JG 0x140008f15`

```text
unique_26000:1 = BOOL_NEGATE(ZF)
unique_26100:1 = INT_EQUAL(OF, SF)
unique_26300:1 = BOOL_AND(unique_26000:1, unique_26100:1)
CBRANCH(ram[0x140008F15]:8, unique_26300:1)
```

### `0x140008E7E` `MOV RAX,qword ptr [RBP + -0x31]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFCF:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x140008E82` `MOV RBX,qword ptr [RSI + 0x8]`

```text
unique_8F00:8 = INT_ADD(RSI, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RBX = COPY(unique_23E00:8)
```

### `0x140008E86` `SHR RAX,0x20`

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

### `0x140008E8A` `ADD RBX,-0x14`

```text
CF = INT_CARRY(RBX, 0xFFFFFFFFFFFFFFEC:8)
OF = INT_SCARRY(RBX, 0xFFFFFFFFFFFFFFEC:8)
RBX = INT_ADD(RBX, 0xFFFFFFFFFFFFFFEC:8)
SF = INT_SLESS(RBX, 0x0:8)
ZF = INT_EQUAL(RBX, 0x0:8)
unique_58300:8 = INT_AND(RBX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140008E8E` `LEA RCX,[RAX + RAX*0x4]`

```text
unique_9300:8 = INT_MULT(RAX, 0x4:8)
unique_9500:8 = INT_ADD(RAX, unique_9300:8)
RCX = COPY(unique_9500:8)
```

### `0x140008E92` `LEA RDX,[RDX + RCX*0x4]`

```text
unique_9300:8 = INT_MULT(RCX, 0x4:8)
unique_9500:8 = INT_ADD(RDX, unique_9300:8)
RDX = COPY(unique_9500:8)
```

### `0x140008E96` `ADD RBX,RDX`

```text
CF = INT_CARRY(RBX, RDX)
OF = INT_SCARRY(RBX, RDX)
RBX = INT_ADD(RBX, RDX)
SF = INT_SLESS(RBX, 0x0:8)
ZF = INT_EQUAL(RBX, 0x0:8)
unique_58300:8 = INT_AND(RBX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140008E99` `CMP dword ptr [RBX + 0x4],0x0`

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

### `0x140008E9D` `JZ 0x140008ecc`

```text
CBRANCH(ram[0x140008ECC]:8, ZF)
```

### `0x140008E9F` `MOVSXD R13,dword ptr [RBX + 0x4]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x4:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
R13 = INT_SEXT(unique_23D00:4)
```

### `0x140008EA3` `CALL 0x1400068cc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140008EA8:8)
CALL(ram[0x1400068CC]:8)
```

### `0x140008EA8` `ADD RAX,R13`

```text
CF = INT_CARRY(RAX, R13)
OF = INT_SCARRY(RAX, R13)
RAX = INT_ADD(RAX, R13)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140008EAB` `JZ 0x140008ec8`

```text
CBRANCH(ram[0x140008EC8]:8, ZF)
```

### `0x140008EAD` `TEST R13D,R13D`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3300:4 = INT_AND(R13D, R13D)
SF = INT_SLESS(unique_D3300:4, 0x0:4)
ZF = INT_EQUAL(unique_D3300:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D3300:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140008EB0` `JZ 0x140008ec0`

```text
CBRANCH(ram[0x140008EC0]:8, ZF)
```

### `0x140008EB2` `CALL 0x1400068cc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140008EB7:8)
CALL(ram[0x1400068CC]:8)
```

### `0x140008EB7` `MOVSXD RCX,dword ptr [RBX + 0x4]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x4:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RCX = INT_SEXT(unique_23D00:4)
```

### `0x140008EBB` `ADD RAX,RCX`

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

### `0x140008EBE` `JMP 0x140008ec2`

```text
BRANCH(ram[0x140008EC2]:8)
```

### `0x140008EC0` `XOR EAX,EAX`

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

### `0x140008EC2` `CMP byte ptr [RAX + 0x10],0x0`

```text
unique_8F00:8 = INT_ADD(RAX, 0x10:8)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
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

### `0x140008EC6` `JNZ 0x140008f15`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140008F15]:8, unique_24F00:1)
```

### `0x140008EC8` `MOV R13D,dword ptr [RBP + 0x77]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x77:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
R13D = COPY(unique_23D00:4)
R13 = INT_ZEXT(R13D)
```

### `0x140008ECC` `TEST byte ptr [RBX],0x40`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_23B00:1 = LOAD(ram, RBX)
unique_D2700:1 = INT_AND(unique_23B00:1, 0x40:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140008ECF` `JNZ 0x140008f15`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140008F15]:8, unique_24F00:1)
```

### `0x140008ED1` `MOV RAX,qword ptr [RBP + 0x7f]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x7F:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x140008ED5` `MOV R9,RSI`

```text
R9 = COPY(RSI)
```

### `0x140008ED8` `MOV R8,qword ptr [RBP + 0x57]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x57:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
R8 = COPY(unique_23E00:8)
```

### `0x140008EDC` `MOV RCX,R14`

```text
RCX = COPY(R14)
```

### `0x140008EDF` `MOV RDX,qword ptr [RBP + 0x4f]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x4F:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RDX = COPY(unique_23E00:8)
```

### `0x140008EE3` `MOV byte ptr [RSP + 0x58],0x0`

```text
unique_9D00:8 = INT_ADD(0x58:8, RSP)
unique_D200:1 = COPY(0x0:1)
STORE(ram, unique_9D00:8, unique_D200:1)
```

### `0x140008EE8` `MOV byte ptr [RSP + 0x50],0x1`

```text
unique_9D00:8 = INT_ADD(0x50:8, RSP)
unique_D200:1 = COPY(0x1:1)
STORE(ram, unique_9D00:8, unique_D200:1)
```

### `0x140008EED` `MOV qword ptr [RSP + 0x48],RAX`

```text
unique_9D00:8 = INT_ADD(0x48:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140008EF2` `LEA RAX,[RBP + -0x39]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFC7:8)
RAX = COPY(unique_8F00:8)
```

### `0x140008EF6` `MOV dword ptr [RSP + 0x40],R13D`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_D400:4 = COPY(R13D)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140008EFB` `MOV qword ptr [RSP + 0x38],RAX`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140008F00` `AND qword ptr [RSP + 0x30],0x0`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D500:8 = LOAD(ram, unique_9D00:8)
unique_D500:8 = INT_AND(unique_D500:8, 0x0:8)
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

### `0x140008F06` `MOV qword ptr [RSP + 0x28],RBX`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140008F0B` `MOV qword ptr [RSP + 0x20],RDI`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RDI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140008F10` `CALL 0x1400081a0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140008F15:8)
CALL(ram[0x1400081A0]:8)
```

### `0x140008F15` `MOV R13D,dword ptr [RBP + 0x77]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x77:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
R13D = COPY(unique_23D00:4)
R13 = INT_ZEXT(R13D)
```

### `0x140008F19` `INC R15D`

```text
OF = INT_SCARRY(R15D, 0x1:4)
R15D = INT_ADD(R15D, 0x1:4)
R15 = INT_ZEXT(R15D)
SF = INT_SLESS(R15D, 0x0:4)
ZF = INT_EQUAL(R15D, 0x0:4)
unique_58300:4 = INT_AND(R15D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140008F1C` `MOV R9,qword ptr [RBP + 0x47]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x47:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
R9 = COPY(unique_23E00:8)
```

### `0x140008F20` `CMP R15D,dword ptr [RBP + -0x9]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFF7:8)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_7A600:4 = COPY(unique_D400:4)
CF = INT_LESS(R15D, unique_7A600:4)
OF = INT_SBORROW(R15D, unique_7A600:4)
unique_7A800:4 = INT_SUB(R15D, unique_7A600:4)
SF = INT_SLESS(unique_7A800:4, 0x0:4)
ZF = INT_EQUAL(unique_7A800:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A800:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140008F24` `JC 0x140008e35`

```text
CBRANCH(ram[0x140008E35]:8, CF)
```

### `0x140008F2A` `JMP 0x140008dc0`

```text
BRANCH(ram[0x140008DC0]:8)
```

### `0x140008F2F` `CALL 0x140002c58`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140008F34:8)
CALL(ram[0x140002C58]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_6`<br>Parameter `param_7` | [`int4`](types/int4.md) |
| Parameter `param_3` | `PdbFunctionType_4364` |
| Parameter `param_1` | `PdbFunctionType_7579` |
| Parameter `param_5` | `PdbFunctionType_8486` |
| Parameter `param_4` | `PdbFunctionType_8495` |
| Parameter `param_2`<br>Parameter `param_8` | `PdbSimplePointer_6` |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_140008D1C/FUN_140008D1C.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"
#include "types/pdb/vcrt/vcrt.h"
#include "functions/FUN_140002C58/FUN_140002C58.h"
#include "functions/FUN_140005DBC/FUN_140005DBC.h"
#include "functions/FUN_1400061A8/FUN_1400061A8.h"
#include "functions/FUN_1400068CC/FUN_1400068CC.h"
#include "functions/FUN_140007938/FUN_140007938.h"
#include "functions/FUN_1400081A0/FUN_1400081A0.h"


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void_t __cdecl FindHandlerForForeignException___FrameHandler3(::EHExceptionRecord_* param_1, uint8* param_2, ::_CONTEXT* param_3, ::_xDISPATCHER_CONTEXT* param_4, ::_s_FuncInfo* param_5, int4 param_6, int4 param_7, uint8* param_8)

{
  int4 iVar1;
  vcrt::ptd* pvVar2;
  void_t* pvVar3;
  uint8 uVar4;
  int8 iVar5;
  _s_HandlerType* p_Var6;
  uint4 uVar7;
  int4 *piVar8;
  int8 iVar9;
  __FrameHandler3::TryBlockMap_ _Stack_98;
  undefined4 local_88;
  undefined4 xStack_84;
  uint4 uStack_80;
  undefined4 xStack_7c;
  _s_TryBlockMapEntry _Stack_78;
  std::pair___FrameHandler3_TryBlockMap_iterator___FrameHandler3_TryBlockMap_iterator sStack_60;

  if (param_1->ExceptionCode != 0x80000003) {
    pvVar2 = vcrt::getptd();
    if (pvVar2->_translator != 0) {
      pvVar3 = (void_t*)__imp_EncodePointer(0);
      pvVar2 = vcrt::getptd();
      if ((((pvVar2->_translator != pvVar3) && (param_1->ExceptionCode != 0xe0434f4d)) &&
          (param_1->ExceptionCode != 0xe0434352)) &&
         (iVar1 = _CallSETranslator___FrameHandler3_
                            (param_1,param_2,param_3,param_4,param_5,param_7,param_8,param_6),
         iVar1 != 0)) {
        return;
      }
    }
    _Stack_98._imageBase = param_4->ImageBase;
    _Stack_98._pFuncInfo = param_5;
    if (param_5->nTryBlocks == 0) {
                    /* WARNING: Subroutine does not return */
      abort();
    }
    FrameHandler3_ns::GetRangeOfTrysToCheck(&sStack_60,&_Stack_98,param_6,param_4,param_5,param_7);
    local_88 = re::subpiece<0U, 4U>(sStack_60.first._tryBlockMap);
    xStack_84 = re::subpiece<4U, 4U>(sStack_60.first._tryBlockMap);
    uStack_80 = sStack_60.first._index;
    xStack_7c = re::subpiece<12U, 4U>(sStack_60.first);
    if (sStack_60.first._index < sStack_60.second._index) {
      uVar7 = sStack_60.first._index;
      do {
        iVar9 = *(int8 *)(CONCAT44(re::subpiece<4U, 4U>(sStack_60.first._tryBlockMap),
                                   re::subpiece<0U, 4U>(sStack_60.first._tryBlockMap)) + 8);
        iVar5 = (int8)*(int4 *)(*(int8 *)CONCAT44(xStack_84,local_88) + 0x10) + (uint8)uVar7 * 0x14
        ;
        piVar8 = (int4 *)(iVar5 + iVar9);
        _Stack_78.tryLow = *piVar8;
        _Stack_78.tryHigh = piVar8[1];
        _Stack_78.catchHigh = (int4)*(uint8 *)(piVar8 + 2);
        _Stack_78.nCatches = piVar8[3];
        _Stack_78.dispHandlerArray = *(int4 *)(iVar5 + 0x10 + iVar9);
        if ((_Stack_78.tryLow <= param_6) &&
           (param_6 <= (int4)((uint8)*(undefined8 *)piVar8 >> 0x20))) {
          p_Var6 = (_s_HandlerType*)
                   (param_4->ImageBase + -0x14 +
                   (int8)_Stack_78.dispHandlerArray + (*(uint8 *)(piVar8 + 2) >> 0x20) * 0x14);
          if (p_Var6->dispType != 0) {
            iVar1 = p_Var6->dispType;
            uVar4 = _GetImageBase();
            if (uVar4 + (int8)iVar1 != 0) {
              if (iVar1 == 0) {
                iVar5 = 0;
              }
              else {
                uVar4 = _GetImageBase();
                iVar5 = uVar4 + (int8)p_Var6->dispType;
              }
              if (*(char *)(iVar5 + 0x10) != '\0') goto code_r0x000140008f15;
            }
          }
          if ((p_Var6->adjectives & 0x40) == 0) {
            CatchIt___FrameHandler3
                      (param_1,param_2,param_3,param_4,param_5,p_Var6,
                       static_cast<_s_CatchableType*>(nullptr),&_Stack_78,param_7,param_8,1,0);
          }
        }
code_r0x000140008f15:
        uVar7 = uVar7 + 1;
      } while (uVar7 < sStack_60.second._index);
    }
  }
  return;
}
```
