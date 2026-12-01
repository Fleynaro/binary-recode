# Function `FindHandlerForForeignException___FrameHandler4` at `0x140008F38`

## Function information

- **Entry address:** `0x140008F38`
- **Name:** `FindHandlerForForeignException___FrameHandler4`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl FindHandlerForForeignException___FrameHandler4(::EHExceptionRecord_* param_1, uint8* param_2, ::_CONTEXT* param_3, ::_xDISPATCHER_CONTEXT* param_4, ::FH4::FuncInfo4* param_5, int4 param_6, int4 param_7, uint8* param_8)`
- **Body ranges:** `0x140008F38-0x140009225`
- **Body address count:** `750`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `10`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [abort.md](abort.md) — `abort` at `0x140002C58`
- [_CallSETranslator___FrameHandler4.md](_CallSETranslator___FrameHandler4.md) — `_CallSETranslator___FrameHandler4_` at `0x140005E10`
- [__FrameHandler4__GetRangeOfTrysToCheck.md](__FrameHandler4__GetRangeOfTrysToCheck.md) — `GetRangeOfTrysToCheck` at `0x1400062E8`
- [_GetImageBase.md](_GetImageBase.md) — `_GetImageBase` at `0x1400068CC`
- [vcrt__getptd.md](vcrt__getptd.md) — `getptd` at `0x140007938`
- [CatchIt___FrameHandler4.md](CatchIt___FrameHandler4.md) — `CatchIt___FrameHandler4` at `0x140008274`
- [FH4__HandlerMap4__HandlerMap4.md](FH4__HandlerMap4__HandlerMap4.md) — `HandlerMap4` at `0x1400099DC`
- [FH4__TryBlockMap4__TryBlockMap4.md](FH4__TryBlockMap4__TryBlockMap4.md) — `TryBlockMap4` at `0x140009A58`
- [FH4__HandlerMap4__DecompHandler.md](FH4__HandlerMap4__DecompHandler.md) — `DecompHandler` at `0x14000A098`
- [__security_check_cookie.md](__security_check_cookie.md) — `__security_check_cookie` at `0x14000D790`

### Calling functions

- [FindHandler___FrameHandler4.md](FindHandler___FrameHandler4.md) — `FindHandler___FrameHandler4` at `0x140008820`

</details>

## Low p-code

- **Original instructions:** `188`
- **P-code instructions (operations):** `921`

<details>
<summary>Expand low p-code</summary>

### `0x140008F38` `PUSH RBP`

```text
unique_4F900:8 = COPY(RBP)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140008F3A` `PUSH RBX`

```text
unique_4F900:8 = COPY(RBX)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140008F3B` `PUSH RSI`

```text
unique_4F900:8 = COPY(RSI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140008F3C` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140008F3D` `PUSH R12`

```text
unique_4F900:8 = COPY(R12)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140008F3F` `PUSH R13`

```text
unique_4F900:8 = COPY(R13)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140008F41` `PUSH R14`

```text
unique_4F900:8 = COPY(R14)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140008F43` `PUSH R15`

```text
unique_4F900:8 = COPY(R15)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140008F45` `LEA RBP,[RSP + -0x38]`

```text
unique_9D00:8 = INT_ADD(0xFFFFFFFFFFFFFFC8:8, RSP)
RBP = COPY(unique_9D00:8)
```

### `0x140008F4A` `SUB RSP,0x138`

```text
CF = INT_LESS(RSP, 0x138:8)
OF = INT_SBORROW(RSP, 0x138:8)
RSP = INT_SUB(RSP, 0x138:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140008F51` `MOV RAX,qword ptr [0x1400197e0]`

```text
RAX = COPY(ram[0x1400197E0]:8)
```

### `0x140008F58` `XOR RAX,RSP`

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

### `0x140008F5B` `MOV qword ptr [RBP + 0x28],RAX`

```text
unique_8F00:8 = INT_ADD(RBP, 0x28:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140008F5F` `CMP dword ptr [RCX],0x80000003`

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

### `0x140008F65` `MOV RDI,R9`

```text
RDI = COPY(R9)
```

### `0x140008F68` `MOV RAX,qword ptr [RBP + 0xb8]`

```text
unique_9100:8 = INT_ADD(RBP, 0xB8:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RAX = COPY(unique_23E00:8)
```

### `0x140008F6F` `MOV R13,RDX`

```text
R13 = COPY(RDX)
```

### `0x140008F72` `MOV R14,qword ptr [RBP + 0xa0]`

```text
unique_9100:8 = INT_ADD(RBP, 0xA0:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
R14 = COPY(unique_23E00:8)
```

### `0x140008F79` `MOV RSI,RCX`

```text
RSI = COPY(RCX)
```

### `0x140008F7C` `MOV qword ptr [RSP + 0x70],RAX`

```text
unique_9D00:8 = INT_ADD(0x70:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140008F81` `MOV qword ptr [RSP + 0x78],R8`

```text
unique_9D00:8 = INT_ADD(0x78:8, RSP)
unique_D500:8 = COPY(R8)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140008F86` `JZ 0x140009201`

```text
CBRANCH(ram[0x140009201]:8, ZF)
```

### `0x140008F8C` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140008F91:8)
CALL(ram[0x140007938]:8)
```

### `0x140008F91` `MOV R12D,dword ptr [RBP + 0xb0]`

```text
unique_9100:8 = INT_ADD(RBP, 0xB0:8)
unique_23D00:4 = LOAD(ram, unique_9100:8)
R12D = COPY(unique_23D00:4)
R12 = INT_ZEXT(R12D)
```

### `0x140008F98` `MOV R15D,dword ptr [RBP + 0xa8]`

```text
unique_9100:8 = INT_ADD(RBP, 0xA8:8)
unique_23D00:4 = LOAD(ram, unique_9100:8)
R15D = COPY(unique_23D00:4)
R15 = INT_ZEXT(R15D)
```

### `0x140008F9F` `CMP qword ptr [RAX + 0x10],0x0`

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

### `0x140008FA4` `JZ 0x140009000`

```text
CBRANCH(ram[0x140009000]:8, ZF)
```

### `0x140008FA6` `XOR ECX,ECX`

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

### `0x140008FA8` `CALL qword ptr [0x14000e170]`

```text
unique_75000:8 = COPY(ram[0x14000E170]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140008FAE:8)
CALLIND(unique_75000:8)
```

### `0x140008FAE` `MOV RBX,RAX`

```text
RBX = COPY(RAX)
```

### `0x140008FB1` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140008FB6:8)
CALL(ram[0x140007938]:8)
```

### `0x140008FB6` `CMP qword ptr [RAX + 0x10],RBX`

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

### `0x140008FBA` `JZ 0x140009000`

```text
CBRANCH(ram[0x140009000]:8, ZF)
```

### `0x140008FBC` `CMP dword ptr [RSI],0xe0434f4d`

```text
unique_23D00:4 = LOAD(ram, RSI)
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

### `0x140008FC2` `JZ 0x140009000`

```text
CBRANCH(ram[0x140009000]:8, ZF)
```

### `0x140008FC4` `CMP dword ptr [RSI],0xe0434352`

```text
unique_23D00:4 = LOAD(ram, RSI)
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

### `0x140008FCA` `JZ 0x140009000`

```text
CBRANCH(ram[0x140009000]:8, ZF)
```

### `0x140008FCC` `MOV RAX,qword ptr [RSP + 0x70]`

```text
unique_9D00:8 = INT_ADD(0x70:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RAX = COPY(unique_23E00:8)
```

### `0x140008FD1` `MOV R9,RDI`

```text
R9 = COPY(RDI)
```

### `0x140008FD4` `MOV R8,qword ptr [RSP + 0x78]`

```text
unique_9D00:8 = INT_ADD(0x78:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
R8 = COPY(unique_23E00:8)
```

### `0x140008FD9` `MOV RDX,R13`

```text
RDX = COPY(R13)
```

### `0x140008FDC` `MOV dword ptr [RSP + 0x38],R15D`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_D400:4 = COPY(R15D)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140008FE1` `MOV RCX,RSI`

```text
RCX = COPY(RSI)
```

### `0x140008FE4` `MOV qword ptr [RSP + 0x30],RAX`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140008FE9` `MOV dword ptr [RSP + 0x28],R12D`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D400:4 = COPY(R12D)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140008FEE` `MOV qword ptr [RSP + 0x20],R14`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(R14)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140008FF3` `CALL 0x140005e10`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140008FF8:8)
CALL(ram[0x140005E10]:8)
```

### `0x140008FF8` `TEST EAX,EAX`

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

### `0x140008FFA` `JNZ 0x140009201`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140009201]:8, unique_24F00:1)
```

### `0x140009000` `MOV R8,qword ptr [RDI + 0x8]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
R8 = COPY(unique_23E00:8)
```

### `0x140009004` `LEA RCX,[RBP]`

```text
RCX = COPY(RBP)
```

### `0x140009008` `MOV RDX,R14`

```text
RDX = COPY(R14)
```

### `0x14000900B` `CALL 0x140009a58`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140009010:8)
CALL(ram[0x140009A58]:8)
```

### `0x140009010` `CMP dword ptr [RBP],0x0`

```text
unique_23D00:4 = LOAD(ram, RBP)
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

### `0x140009014` `JBE 0x140009221`

```text
unique_25100:1 = BOOL_OR(CF, ZF)
CBRANCH(ram[0x140009221]:8, unique_25100:1)
```

### `0x14000901A` `MOV dword ptr [RSP + 0x28],R12D`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D400:4 = COPY(R12D)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x14000901F` `LEA RDX,[RBP]`

```text
RDX = COPY(RBP)
```

### `0x140009023` `MOV R9,RDI`

```text
R9 = COPY(RDI)
```

### `0x140009026` `MOV qword ptr [RSP + 0x20],R14`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(R14)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000902B` `MOV R8D,R15D`

```text
R8D = COPY(R15D)
R8 = INT_ZEXT(R8D)
```

### `0x14000902E` `LEA RCX,[RBP + -0x70]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFF90:8)
RCX = COPY(unique_8F00:8)
```

### `0x140009032` `CALL 0x1400062e8`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140009037:8)
CALL(ram[0x1400062E8]:8)
```

### `0x140009037` `MOVUPS XMM0, xmmword ptr [RBP + -0x70]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFF90:8)
unique_D700:16 = LOAD(ram, unique_8F00:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM0_Da = COPY(unique_10F400:4)
XMM0_Db = COPY(unique_10F404:4)
XMM0_Dc = COPY(unique_10F408:4)
XMM0_Dd = COPY(unique_10F40C:4)
```

### `0x14000903B` `MOVDQU xmmword ptr [RBP + -0x80], XMM0`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFF80:8)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x140009040` `PSRLDQ XMM0, 0x8`

```text
unique_160600:4 = INT_MULT(0x8:4, 0x8:4)
XMM0 = INT_RIGHT(XMM0, unique_160600:4)
```

### `0x140009045` `MOVD EAX, XMM0`

```text
EAX = SUBPIECE(XMM0, 0x0:4)
RAX = INT_ZEXT(EAX)
```

### `0x140009049` `CMP EAX,dword ptr [RBP + -0x58]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFA8:8)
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

### `0x14000904C` `JNC 0x140009201`

```text
unique_24D00:1 = BOOL_NEGATE(CF)
CBRANCH(ram[0x140009201]:8, unique_24D00:1)
```

### `0x140009052` `MOV R8,qword ptr [RBP + -0x70]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFF90:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
R8 = COPY(unique_23E00:8)
```

### `0x140009056` `LEA R9,[0x140000000]`

```text
R9 = COPY(0x140000000:8)
```

### `0x14000905D` `MOV EAX,dword ptr [RBP + -0x78]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFF88:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140009060` `MOV qword ptr [RSP + 0x68],R8`

```text
unique_9D00:8 = INT_ADD(0x68:8, RSP)
unique_D500:8 = COPY(R8)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140009065` `MOV dword ptr [RSP + 0x60],EAX`

```text
unique_9D00:8 = INT_ADD(0x60:8, RSP)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140009069` `MOVUPS XMM0, xmmword ptr [R8 + 0x18]`

```text
unique_8F00:8 = INT_ADD(R8, 0x18:8)
unique_D700:16 = LOAD(ram, unique_8F00:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM0_Da = COPY(unique_10F400:4)
XMM0_Db = COPY(unique_10F404:4)
XMM0_Dc = COPY(unique_10F408:4)
XMM0_Dd = COPY(unique_10F40C:4)
```

### `0x14000906E` `MOVQ RAX, XMM0`

```text
RAX = SUBPIECE(XMM0, 0x0:4)
```

### `0x140009073` `MOVUPS xmmword ptr [RBP + -0x80], XMM0`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFF80:8)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x140009077` `CMP EAX,R15D`

```text
unique_7A300:4 = COPY(R15D)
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

### `0x14000907A` `JG 0x140009167`

```text
unique_26000:1 = BOOL_NEGATE(ZF)
unique_26100:1 = INT_EQUAL(OF, SF)
unique_26300:1 = BOOL_AND(unique_26000:1, unique_26100:1)
CBRANCH(ram[0x140009167]:8, unique_26300:1)
```

### `0x140009080` `SHR RAX,0x20`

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

### `0x140009084` `CMP R15D,EAX`

```text
unique_7A300:4 = COPY(EAX)
CF = INT_LESS(R15D, unique_7A300:4)
OF = INT_SBORROW(R15D, unique_7A300:4)
unique_7A500:4 = INT_SUB(R15D, unique_7A300:4)
SF = INT_SLESS(unique_7A500:4, 0x0:4)
ZF = INT_EQUAL(unique_7A500:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A500:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140009087` `JG 0x140009167`

```text
unique_26000:1 = BOOL_NEGATE(ZF)
unique_26100:1 = INT_EQUAL(OF, SF)
unique_26300:1 = BOOL_AND(unique_26000:1, unique_26100:1)
CBRANCH(ram[0x140009167]:8, unique_26300:1)
```

### `0x14000908D` `MOV RAX,qword ptr [RDI + 0x10]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x10:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x140009091` `LEA RDX,[RBP + -0x80]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFF80:8)
RDX = COPY(unique_8F00:8)
```

### `0x140009095` `MOV R8,qword ptr [RDI + 0x8]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
R8 = COPY(unique_23E00:8)
```

### `0x140009099` `LEA RCX,[RBP + -0x50]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFB0:8)
RCX = COPY(unique_8F00:8)
```

### `0x14000909D` `MOV R9D,dword ptr [RAX]`

```text
unique_23D00:4 = LOAD(ram, RAX)
R9D = COPY(unique_23D00:4)
R9 = INT_ZEXT(R9D)
```

### `0x1400090A0` `CALL 0x1400099dc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400090A5:8)
CALL(ram[0x1400099DC]:8)
```

### `0x1400090A5` `MOV RAX,qword ptr [RBP + -0x40]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFC0:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x1400090A9` `LEA RCX,[RBP + -0x50]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFB0:8)
RCX = COPY(unique_8F00:8)
```

### `0x1400090AD` `MOV qword ptr [RBP + -0x48],RAX`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFB8:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x1400090B1` `CALL 0x14000a098`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400090B6:8)
CALL(ram[0x14000A098]:8)
```

### `0x1400090B6` `MOV RAX,qword ptr [RBP + -0x40]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFC0:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x1400090BA` `LEA RCX,[RBP + -0x50]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFB0:8)
RCX = COPY(unique_8F00:8)
```

### `0x1400090BE` `MOV EBX,dword ptr [RBP + -0x50]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFB0:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EBX = COPY(unique_23D00:4)
RBX = INT_ZEXT(EBX)
```

### `0x1400090C1` `MOV qword ptr [RBP + -0x48],RAX`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFB8:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x1400090C5` `CALL 0x14000a098`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400090CA:8)
CALL(ram[0x14000A098]:8)
```

### `0x1400090CA` `SUB EBX,0x1`

```text
CF = INT_LESS(EBX, 0x1:4)
OF = INT_SBORROW(EBX, 0x1:4)
EBX = INT_SUB(EBX, 0x1:4)
RBX = INT_ZEXT(EBX)
SF = INT_SLESS(EBX, 0x0:4)
ZF = INT_EQUAL(EBX, 0x0:4)
unique_58300:4 = INT_AND(EBX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400090CD` `JZ 0x1400090de`

```text
CBRANCH(ram[0x1400090DE]:8, ZF)
```

### `0x1400090CF` `LEA RCX,[RBP + -0x50]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFB0:8)
RCX = COPY(unique_8F00:8)
```

### `0x1400090D3` `CALL 0x14000a098`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400090D8:8)
CALL(ram[0x14000A098]:8)
```

### `0x1400090D8` `SUB RBX,0x1`

```text
CF = INT_LESS(RBX, 0x1:8)
OF = INT_SBORROW(RBX, 0x1:8)
RBX = INT_SUB(RBX, 0x1:8)
SF = INT_SLESS(RBX, 0x0:8)
ZF = INT_EQUAL(RBX, 0x0:8)
unique_58300:8 = INT_AND(RBX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400090DC` `JNZ 0x1400090cf`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x1400090CF]:8, unique_24F00:1)
```

### `0x1400090DE` `CMP dword ptr [RBP + -0x30],0x0`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFD0:8)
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

### `0x1400090E2` `JZ 0x14000910c`

```text
CBRANCH(ram[0x14000910C]:8, ZF)
```

### `0x1400090E4` `CALL 0x1400068cc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400090E9:8)
CALL(ram[0x1400068CC]:8)
```

### `0x1400090E9` `MOVSXD RDX,dword ptr [RBP + -0x30]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFD0:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RDX = INT_SEXT(unique_23D00:4)
```

### `0x1400090ED` `ADD RAX,RDX`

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

### `0x1400090F0` `JZ 0x14000910c`

```text
CBRANCH(ram[0x14000910C]:8, ZF)
```

### `0x1400090F2` `TEST EDX,EDX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3300:4 = INT_AND(EDX, EDX)
SF = INT_SLESS(unique_D3300:4, 0x0:4)
ZF = INT_EQUAL(unique_D3300:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D3300:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400090F4` `JZ 0x140009104`

```text
CBRANCH(ram[0x140009104]:8, ZF)
```

### `0x1400090F6` `CALL 0x1400068cc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400090FB:8)
CALL(ram[0x1400068CC]:8)
```

### `0x1400090FB` `MOVSXD RCX,dword ptr [RBP + -0x30]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFD0:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RCX = INT_SEXT(unique_23D00:4)
```

### `0x1400090FF` `ADD RAX,RCX`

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

### `0x140009102` `JMP 0x140009106`

```text
BRANCH(ram[0x140009106]:8)
```

### `0x140009104` `XOR EAX,EAX`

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

### `0x140009106` `CMP byte ptr [RAX + 0x10],0x0`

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

### `0x14000910A` `JNZ 0x14000915b`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000915B]:8, unique_24F00:1)
```

### `0x14000910C` `TEST byte ptr [RBP + -0x34],0x40`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFCC:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
unique_D2700:1 = INT_AND(unique_23B00:1, 0x40:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140009110` `JNZ 0x14000915b`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000915B]:8, unique_24F00:1)
```

### `0x140009112` `MOV RAX,qword ptr [RSP + 0x70]`

```text
unique_9D00:8 = INT_ADD(0x70:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RAX = COPY(unique_23E00:8)
```

### `0x140009117` `MOV R9,RDI`

```text
R9 = COPY(RDI)
```

### `0x14000911A` `MOV R8,qword ptr [RSP + 0x78]`

```text
unique_9D00:8 = INT_ADD(0x78:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
R8 = COPY(unique_23E00:8)
```

### `0x14000911F` `MOV RDX,R13`

```text
RDX = COPY(R13)
```

### `0x140009122` `MOV byte ptr [RSP + 0x58],0x0`

```text
unique_9D00:8 = INT_ADD(0x58:8, RSP)
unique_D200:1 = COPY(0x0:1)
STORE(ram, unique_9D00:8, unique_D200:1)
```

### `0x140009127` `MOV RCX,RSI`

```text
RCX = COPY(RSI)
```

### `0x14000912A` `MOV byte ptr [RSP + 0x50],0x1`

```text
unique_9D00:8 = INT_ADD(0x50:8, RSP)
unique_D200:1 = COPY(0x1:1)
STORE(ram, unique_9D00:8, unique_D200:1)
```

### `0x14000912F` `MOV qword ptr [RSP + 0x48],RAX`

```text
unique_9D00:8 = INT_ADD(0x48:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140009134` `LEA RAX,[RBP + -0x80]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFF80:8)
RAX = COPY(unique_8F00:8)
```

### `0x140009138` `MOV dword ptr [RSP + 0x40],R12D`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_D400:4 = COPY(R12D)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x14000913D` `MOV qword ptr [RSP + 0x38],RAX`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140009142` `LEA RAX,[RBP + -0x38]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFC8:8)
RAX = COPY(unique_8F00:8)
```

### `0x140009146` `AND qword ptr [RSP + 0x30],0x0`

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

### `0x14000914C` `MOV qword ptr [RSP + 0x28],RAX`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140009151` `MOV qword ptr [RSP + 0x20],R14`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(R14)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140009156` `CALL 0x140008274`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000915B:8)
CALL(ram[0x140008274]:8)
```

### `0x14000915B` `MOV R8,qword ptr [RSP + 0x68]`

```text
unique_9D00:8 = INT_ADD(0x68:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
R8 = COPY(unique_23E00:8)
```

### `0x140009160` `LEA R9,[0x140000000]`

```text
R9 = COPY(0x140000000:8)
```

### `0x140009167` `MOV RDX,qword ptr [R8 + 0x8]`

```text
unique_8F00:8 = INT_ADD(R8, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RDX = COPY(unique_23E00:8)
```

### `0x14000916B` `MOVZX ECX,byte ptr [RDX]`

```text
unique_23B00:1 = LOAD(ram, RDX)
ECX = INT_ZEXT(unique_23B00:1)
RCX = INT_ZEXT(ECX)
```

### `0x14000916E` `AND ECX,0xf`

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

### `0x140009171` `MOVSX RAX,byte ptr [RCX + R9*0x1 + 0x12dc8]`

```text
unique_A700:8 = INT_ADD(0x12DC8:8, RCX)
unique_A800:8 = INT_MULT(R9, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
RAX = INT_SEXT(unique_23B00:1)
```

### `0x14000917A` `MOV CL,byte ptr [RCX + R9*0x1 + 0x12dd8]`

```text
unique_A700:8 = INT_ADD(0x12DD8:8, RCX)
unique_A800:8 = INT_MULT(R9, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
CL = COPY(unique_23B00:1)
```

### `0x140009182` `SUB RDX,RAX`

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

### `0x140009185` `MOV EAX,dword ptr [RDX + -0x4]`

```text
unique_8F00:8 = INT_ADD(RDX, 0xFFFFFFFFFFFFFFFC:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140009188` `SHR EAX,CL`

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

### `0x14000918A` `MOV qword ptr [R8 + 0x8],RDX`

```text
unique_8F00:8 = INT_ADD(R8, 0x8:8)
unique_D500:8 = COPY(RDX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000918E` `MOV dword ptr [R8 + 0x18],EAX`

```text
unique_8F00:8 = INT_ADD(R8, 0x18:8)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x140009192` `MOVZX ECX,byte ptr [RDX]`

```text
unique_23B00:1 = LOAD(ram, RDX)
ECX = INT_ZEXT(unique_23B00:1)
RCX = INT_ZEXT(ECX)
```

### `0x140009195` `AND ECX,0xf`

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

### `0x140009198` `MOVSX RAX,byte ptr [RCX + R9*0x1 + 0x12dc8]`

```text
unique_A700:8 = INT_ADD(0x12DC8:8, RCX)
unique_A800:8 = INT_MULT(R9, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
RAX = INT_SEXT(unique_23B00:1)
```

### `0x1400091A1` `MOV CL,byte ptr [RCX + R9*0x1 + 0x12dd8]`

```text
unique_A700:8 = INT_ADD(0x12DD8:8, RCX)
unique_A800:8 = INT_MULT(R9, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
CL = COPY(unique_23B00:1)
```

### `0x1400091A9` `SUB RDX,RAX`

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

### `0x1400091AC` `MOV EAX,dword ptr [RDX + -0x4]`

```text
unique_8F00:8 = INT_ADD(RDX, 0xFFFFFFFFFFFFFFFC:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x1400091AF` `SHR EAX,CL`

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

### `0x1400091B1` `MOV qword ptr [R8 + 0x8],RDX`

```text
unique_8F00:8 = INT_ADD(R8, 0x8:8)
unique_D500:8 = COPY(RDX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x1400091B5` `MOV dword ptr [R8 + 0x1c],EAX`

```text
unique_8F00:8 = INT_ADD(R8, 0x1C:8)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x1400091B9` `MOVZX ECX,byte ptr [RDX]`

```text
unique_23B00:1 = LOAD(ram, RDX)
ECX = INT_ZEXT(unique_23B00:1)
RCX = INT_ZEXT(ECX)
```

### `0x1400091BC` `AND ECX,0xf`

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

### `0x1400091BF` `MOVSX RAX,byte ptr [RCX + R9*0x1 + 0x12dc8]`

```text
unique_A700:8 = INT_ADD(0x12DC8:8, RCX)
unique_A800:8 = INT_MULT(R9, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
RAX = INT_SEXT(unique_23B00:1)
```

### `0x1400091C8` `MOV CL,byte ptr [RCX + R9*0x1 + 0x12dd8]`

```text
unique_A700:8 = INT_ADD(0x12DD8:8, RCX)
unique_A800:8 = INT_MULT(R9, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
CL = COPY(unique_23B00:1)
```

### `0x1400091D0` `SUB RDX,RAX`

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

### `0x1400091D3` `MOV EAX,dword ptr [RDX + -0x4]`

```text
unique_8F00:8 = INT_ADD(RDX, 0xFFFFFFFFFFFFFFFC:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x1400091D6` `SHR EAX,CL`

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

### `0x1400091D8` `MOV dword ptr [R8 + 0x20],EAX`

```text
unique_8F00:8 = INT_ADD(R8, 0x20:8)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x1400091DC` `LEA RAX,[RDX + 0x4]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x4:8)
RAX = COPY(unique_8F00:8)
```

### `0x1400091E0` `MOV qword ptr [R8 + 0x8],RDX`

```text
unique_8F00:8 = INT_ADD(R8, 0x8:8)
unique_D500:8 = COPY(RDX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x1400091E4` `MOV ECX,dword ptr [RDX]`

```text
unique_23D00:4 = LOAD(ram, RDX)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x1400091E6` `MOV dword ptr [R8 + 0x24],ECX`

```text
unique_8F00:8 = INT_ADD(R8, 0x24:8)
unique_D400:4 = COPY(ECX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x1400091EA` `MOV ECX,dword ptr [RSP + 0x60]`

```text
unique_9D00:8 = INT_ADD(0x60:8, RSP)
unique_23D00:4 = LOAD(ram, unique_9D00:8)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x1400091EE` `INC ECX`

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

### `0x1400091F0` `MOV qword ptr [R8 + 0x8],RAX`

```text
unique_8F00:8 = INT_ADD(R8, 0x8:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x1400091F4` `MOV dword ptr [RSP + 0x60],ECX`

```text
unique_9D00:8 = INT_ADD(0x60:8, RSP)
unique_D400:4 = COPY(ECX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x1400091F8` `CMP ECX,dword ptr [RBP + -0x58]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFA8:8)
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

### `0x1400091FB` `JC 0x140009069`

```text
CBRANCH(ram[0x140009069]:8, CF)
```

### `0x140009201` `MOV RCX,qword ptr [RBP + 0x28]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x28:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x140009205` `XOR RCX,RSP`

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

### `0x140009208` `CALL 0x14000d790`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000920D:8)
CALL(ram[0x14000D790]:8)
```

### `0x14000920D` `ADD RSP,0x138`

```text
CF = INT_CARRY(RSP, 0x138:8)
OF = INT_SCARRY(RSP, 0x138:8)
RSP = INT_ADD(RSP, 0x138:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140009214` `POP R15`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R15 = COPY(unique_A7200:8)
```

### `0x140009216` `POP R14`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R14 = COPY(unique_A7200:8)
```

### `0x140009218` `POP R13`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R13 = COPY(unique_A7200:8)
```

### `0x14000921A` `POP R12`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R12 = COPY(unique_A7200:8)
```

### `0x14000921C` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x14000921D` `POP RSI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RSI = COPY(unique_A7200:8)
```

### `0x14000921E` `POP RBX`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBX = COPY(unique_A7200:8)
```

### `0x14000921F` `POP RBP`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBP = COPY(unique_A7200:8)
```

### `0x140009220` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x140009221` `CALL 0x140002c58`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140009226:8)
CALL(ram[0x140002C58]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_6`<br>Parameter `param_7` | [`int4`](types/int4.md) |
| Parameter `param_3` | `PdbFunctionType_4364` |
| Parameter `param_1` | `PdbFunctionType_7579` |
| Parameter `param_4` | `PdbFunctionType_8495` |
| Parameter `param_5` | `PdbFunctionType_8899` |
| Parameter `param_2`<br>Parameter `param_8` | `PdbSimplePointer_6` |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_140008F38/FUN_140008F38.h"
#include "types/builtins.h"
#include "types/pdb/FH4/FH4.h"
#include "types/pdb/_global/_global.h"
#include "types/pdb/vcrt/vcrt.h"
#include "functions/FUN_140002C58/FUN_140002C58.h"
#include "functions/FUN_140005E10/FUN_140005E10.h"
#include "functions/FUN_1400062E8/FUN_1400062E8.h"
#include "functions/FUN_1400068CC/FUN_1400068CC.h"
#include "functions/FUN_140007938/FUN_140007938.h"
#include "functions/FUN_140008274/FUN_140008274.h"
#include "functions/FUN_1400099DC/FUN_1400099DC.h"
#include "functions/FUN_140009A58/FUN_140009A58.h"
#include "functions/FUN_14000A098/FUN_14000A098.h"
#include "functions/FUN_14000D790/FUN_14000D790.h"
#include "globals/data/_global/default.h"
#include "globals/rdata/FH4/default.h"


/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void_t __cdecl FindHandlerForForeignException___FrameHandler4(::EHExceptionRecord_* param_1, uint8* param_2, ::_CONTEXT* param_3, ::_xDISPATCHER_CONTEXT* param_4, ::FH4::FuncInfo4* param_5, int4 param_6, int4 param_7, uint8* param_8)

{
  int4 iVar1;
  vcrt::ptd* pvVar2;
  void_t* pvVar3;
  int8 iVar4;
  uint1 *puVar5;
  uint1 *puVar6;
  uint8 uVar7;
  uint1 uVar8;
  uint4 uVar9;
  int8 iVar10;
  undefined1 axStackY_178 [32];
  uint4 local_118;
  FH4::TryBlockMapEntry4 local_f8;
  std::pair_FH4_TryBlockMap4_iterator_FH4_TryBlockMap4_iterator sStack_e8;
  FH4::HandlerMap4_ FStack_c8;
  FH4::TryBlockMap4_ local_78;
  uint8 local_50;

  local_50 = recode_global___security_cookie ^ reinterpret_cast<uint8>(axStackY_178);
  if (param_1->ExceptionCode != 0x80000003) {
    pvVar2 = vcrt::getptd();
    if (pvVar2->_translator != 0) {
      pvVar3 = (void_t*)__imp_EncodePointer(0);
      pvVar2 = vcrt::getptd();
      if ((((pvVar2->_translator != pvVar3) && (param_1->ExceptionCode != 0xe0434f4d)) &&
          (param_1->ExceptionCode != 0xe0434352)) &&
         (iVar1 = _CallSETranslator___FrameHandler4_
                            (param_1,param_2,param_3,param_4,param_5,param_7,param_8,param_6),
         iVar1 != 0)) {
        return;
      }
    }
    FH4::TryBlockMap4::TryBlockMap4(&local_78,param_5,param_4->ImageBase);
    if (local_78._numTryBlocks == 0) {
                    /* WARNING: Subroutine does not return */
      abort();
    }
    __FrameHandler4::GetRangeOfTrysToCheck(&sStack_e8,&local_78,param_6,param_4,param_5,param_7);
    if (sStack_e8.first._currBlock < sStack_e8.second._currBlock) {
      iVar10 = CONCAT44(re::subpiece<4U, 4U>(sStack_e8.first._tryBlockMap),re::subpiece<0U, 4U>(sStack_e8.first._tryBlockMap));
      local_118 = sStack_e8.first._currBlock;
      do {
        local_f8.tryLow = *(int4 *)(iVar10 + 0x18);
        local_f8.tryHigh = *(int4 *)(iVar10 + 0x1c);
        local_f8.catchHigh = *(int4 *)(iVar10 + 0x20);
        local_f8.dispHandlerArray = *(int4 *)(iVar10 + 0x24);
        if ((local_f8.tryLow <= param_6) && (param_6 <= local_f8.tryHigh)) {
          FH4::HandlerMap4::HandlerMap4
                    (&FStack_c8,&local_f8,param_4->ImageBase,param_4->FunctionEntry->BeginAddress);
          FStack_c8._buffer = FStack_c8._bufferStart;
          FH4::HandlerMap4::DecompHandler(&FStack_c8);
          uVar9 = FStack_c8._numHandlers;
          FStack_c8._buffer = FStack_c8._bufferStart;
          FH4::HandlerMap4::DecompHandler(&FStack_c8);
          uVar7 = (uint8)(uVar9 - 1);
          if (uVar9 - 1 != 0) {
            do {
              FH4::HandlerMap4::DecompHandler(&FStack_c8);
              uVar7 = uVar7 - 1;
            } while (uVar7 != 0);
          }
          if ((FStack_c8._handler.dispType != 0) &&
             (uVar7 = _GetImageBase(), uVar7 + (int8)FStack_c8._handler.dispType != 0)) {
            if (FStack_c8._handler.dispType == 0) {
              iVar4 = 0;
            }
            else {
              uVar7 = _GetImageBase();
              iVar4 = uVar7 + (int8)FStack_c8._handler.dispType;
            }
            if (*(char *)(iVar4 + 0x10) != '\0') goto code_r0x000140009167;
          }
          if (((uint1)FStack_c8._handler.adjectives & 0x40) == 0) {
            CatchIt___FrameHandler4
                      (param_1,param_2,param_3,param_4,param_5,&FStack_c8._handler,
                       static_cast<_s_CatchableType*>(nullptr),&local_f8,param_7,param_8,1,0);
          }
        }
code_r0x000140009167:
        uVar7 = (uint8)((uint4)**(uint1 **)(iVar10 + 8) & 0xf);
        uVar8 = *(uint1 *)(uVar7 + 0x140012dd8);
        puVar5 = *(uint1 **)(iVar10 + 8) + -(int8)*(char *)(uVar7 + 0x140012dc8);
        uVar9 = *(uint4 *)(puVar5 + -4);
        *(uint1 **)(iVar10 + 8) = puVar5;
        *(uint4 *)(iVar10 + 0x18) = uVar9 >> (uVar8 & 0x1f);
        uVar8 = *(uint1 *)((uint8)((uint4)*puVar5 & 0xf) + 0x140012dd8);
        puVar5 = puVar5 + -(int8)*(char *)((uint8)((uint4)*puVar5 & 0xf) + 0x140012dc8);
        uVar9 = *(uint4 *)(puVar5 + -4);
        *(uint1 **)(iVar10 + 8) = puVar5;
        *(uint4 *)(iVar10 + 0x1c) = uVar9 >> (uVar8 & 0x1f);
        puVar6 = puVar5 + -(int8)*(char *)((uint8)((uint4)*puVar5 & 0xf) + 0x140012dc8);
        *(uint4 *)(iVar10 + 0x20) =
             *(uint4 *)(puVar6 + -4) >>
             (*(uint1 *)((uint8)((uint4)*puVar5 & 0xf) + 0x140012dd8) & 0x1f);
        *(uint1 **)(iVar10 + 8) = puVar6;
        *(undefined4 *)(iVar10 + 0x24) = *(undefined4 *)puVar6;
        local_118 = local_118 + 1;
        *(uint1 **)(iVar10 + 8) = puVar6 + 4;
      } while (local_118 < sStack_e8.second._currBlock);
    }
  }
  return;
}
```
