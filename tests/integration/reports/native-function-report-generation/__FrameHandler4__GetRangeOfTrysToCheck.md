# Function `__FrameHandler4::GetRangeOfTrysToCheck` at `0x1400062E8`

## Function information

- **Entry address:** `0x1400062E8`
- **Name:** `__FrameHandler4::GetRangeOfTrysToCheck`
- **Namespace:** `__FrameHandler4`
- **Signature:** `::std_::pair_FH4_TryBlockMap4_iterator_FH4_TryBlockMap4_iterator __cdecl GetRangeOfTrysToCheck(::FH4::TryBlockMap4_* param_1, int4 param_2, ::_xDISPATCHER_CONTEXT* param_3, ::FH4::FuncInfo4* param_4, int4 param_5)`
- **Body ranges:** `0x1400062E8-0x140006450`
- **Body address count:** `361`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `2`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [FH4__TryBlockMap4__setBuffer.md](FH4__TryBlockMap4__setBuffer.md) — `setBuffer` at `0x140006678`

### Calling functions

- [FindHandler___FrameHandler4.md](FindHandler___FrameHandler4.md) — `FindHandler___FrameHandler4` at `0x140008820`
- [FindHandlerForForeignException___FrameHandler4.md](FindHandlerForForeignException___FrameHandler4.md) — `FindHandlerForForeignException___FrameHandler4` at `0x140008F38`

</details>

## Low p-code

- **Original instructions:** `93`
- **P-code instructions (operations):** `558`

<details>
<summary>Expand low p-code</summary>

### `0x1400062E8` `MOV RAX,RSP`

```text
RAX = COPY(RSP)
```

### `0x1400062EB` `MOV qword ptr [RAX + 0x8],RBX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x8:8)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x1400062EF` `MOV qword ptr [RAX + 0x10],RBP`

```text
unique_8F00:8 = INT_ADD(RAX, 0x10:8)
unique_D500:8 = COPY(RBP)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x1400062F3` `MOV qword ptr [RAX + 0x18],RSI`

```text
unique_8F00:8 = INT_ADD(RAX, 0x18:8)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x1400062F7` `MOV qword ptr [RAX + 0x20],RDI`

```text
unique_8F00:8 = INT_ADD(RAX, 0x20:8)
unique_D500:8 = COPY(RDI)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x1400062FB` `PUSH R14`

```text
unique_4F900:8 = COPY(R14)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400062FD` `SUB RSP,0x60`

```text
CF = INT_LESS(RSP, 0x60:8)
OF = INT_SBORROW(RSP, 0x60:8)
RSP = INT_SUB(RSP, 0x60:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006301` `MOV qword ptr [RSP + 0x20],RDX`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RDX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140006306` `MOV RDI,RDX`

```text
RDI = COPY(RDX)
```

### `0x140006309` `MOVAPS xmmword ptr [RAX + -0x18], XMM6`

```text
unique_8F00:8 = INT_ADD(RAX, 0xFFFFFFFFFFFFFFE8:8)
unique_D700:16 = COPY(XMM6)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x14000630D` `MOV RBP,RCX`

```text
RBP = COPY(RCX)
```

### `0x140006310` `MOV qword ptr [RSP + 0x30],RDX`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D500:8 = COPY(RDX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140006315` `XOR EBX,EBX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EBX = INT_XOR(EBX, EBX)
RBX = INT_ZEXT(EBX)
SF = INT_SLESS(EBX, 0x0:4)
ZF = INT_EQUAL(EBX, 0x0:4)
unique_58300:4 = INT_AND(EBX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006317` `MOV dword ptr [RSP + 0x28],EBX`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D400:4 = COPY(EBX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x14000631B` `LEA RDX,[RAX + -0x28]`

```text
unique_8F00:8 = INT_ADD(RAX, 0xFFFFFFFFFFFFFFD8:8)
RDX = COPY(unique_8F00:8)
```

### `0x14000631F` `MOVAPS XMM6, xmmword ptr [RSP + 0x20]`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D700:16 = LOAD(ram, unique_9D00:8)
unique_10E300:16 = COPY(unique_D700:16)
XMM6_Da = COPY(unique_10E300:4)
XMM6_Db = COPY(unique_10E304:4)
XMM6_Dc = COPY(unique_10E308:4)
XMM6_Dd = COPY(unique_10E30C:4)
```

### `0x140006324` `MOV RCX,RDI`

```text
RCX = COPY(RDI)
```

### `0x140006327` `MOVDQA xmmword ptr [RAX + -0x28], XMM6`

```text
unique_8F00:8 = INT_ADD(RAX, 0xFFFFFFFFFFFFFFD8:8)
unique_D700:16 = COPY(XMM6)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x14000632C` `MOV R14D,R8D`

```text
R14D = COPY(R8D)
R14 = INT_ZEXT(R14D)
```

### `0x14000632F` `XOR ESI,ESI`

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

### `0x140006331` `CALL 0x140006678`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140006336:8)
CALL(ram[0x140006678]:8)
```

### `0x140006336` `MOV R9D,dword ptr [RDI]`

```text
unique_23D00:4 = LOAD(ram, RDI)
R9D = COPY(unique_23D00:4)
R9 = INT_ZEXT(R9D)
```

### `0x140006339` `XOR EDX,EDX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EDX = INT_XOR(EDX, EDX)
RDX = INT_ZEXT(EDX)
SF = INT_SLESS(EDX, 0x0:4)
ZF = INT_EQUAL(EDX, 0x0:4)
unique_58300:4 = INT_AND(EDX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000633B` `TEST R9D,R9D`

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

### `0x14000633E` `JZ 0x140006406`

```text
CBRANCH(ram[0x140006406]:8, ZF)
```

### `0x140006344` `MOV R8,qword ptr [RDI + 0x8]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
R8 = COPY(unique_23E00:8)
```

### `0x140006348` `LEA R10,[0x140000000]`

```text
R10 = COPY(0x140000000:8)
```

### `0x14000634F` `MOV RAX,qword ptr [RDI + 0x18]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x18:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x140006353` `MOV ECX,EBX`

```text
ECX = COPY(EBX)
RCX = INT_ZEXT(ECX)
```

### `0x140006355` `CMP R14D,EAX`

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

### `0x140006358` `JL 0x140006375`

```text
unique_25A00:1 = INT_NOTEQUAL(OF, SF)
CBRANCH(ram[0x140006375]:8, unique_25A00:1)
```

### `0x14000635A` `SHR RAX,0x20`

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

### `0x14000635E` `CMP R14D,EAX`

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

### `0x140006361` `JG 0x140006375`

```text
unique_26000:1 = BOOL_NEGATE(ZF)
unique_26100:1 = INT_EQUAL(OF, SF)
unique_26300:1 = BOOL_AND(unique_26000:1, unique_26100:1)
CBRANCH(ram[0x140006375]:8, unique_26300:1)
```

### `0x140006363` `TEST ECX,ECX`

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

### `0x140006365` `MOV EBX,EDX`

```text
EBX = COPY(EDX)
RBX = INT_ZEXT(EBX)
```

### `0x140006367` `MOV ESI,EDX`

```text
ESI = COPY(EDX)
RSI = INT_ZEXT(ESI)
```

### `0x140006369` `CMOVZ EBX,ECX`

```text
unique_77000:4 = COPY(ECX)
RBX = INT_ZEXT(EBX)
unique_77100:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000636C]:8, unique_77100:1)
EBX = COPY(unique_77000:4)
```

### `0x14000636C` `MOV dword ptr [RSP + 0x28],EBX`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D400:4 = COPY(EBX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140006370` `MOVAPS XMM6, xmmword ptr [RSP + 0x20]`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D700:16 = LOAD(ram, unique_9D00:8)
unique_10E300:16 = COPY(unique_D700:16)
XMM6_Da = COPY(unique_10E300:4)
XMM6_Db = COPY(unique_10E304:4)
XMM6_Dc = COPY(unique_10E308:4)
XMM6_Dd = COPY(unique_10E30C:4)
```

### `0x140006375` `MOVZX ECX,byte ptr [R8]`

```text
unique_23B00:1 = LOAD(ram, R8)
ECX = INT_ZEXT(unique_23B00:1)
RCX = INT_ZEXT(ECX)
```

### `0x140006379` `INC EDX`

```text
OF = INT_SCARRY(EDX, 0x1:4)
EDX = INT_ADD(EDX, 0x1:4)
RDX = INT_ZEXT(EDX)
SF = INT_SLESS(EDX, 0x0:4)
ZF = INT_EQUAL(EDX, 0x0:4)
unique_58300:4 = INT_AND(EDX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000637B` `AND ECX,0xf`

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

### `0x14000637E` `MOVSX RAX,byte ptr [RCX + R10*0x1 + 0x12dc8]`

```text
unique_A700:8 = INT_ADD(0x12DC8:8, RCX)
unique_A800:8 = INT_MULT(R10, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
RAX = INT_SEXT(unique_23B00:1)
```

### `0x140006387` `MOV CL,byte ptr [RCX + R10*0x1 + 0x12dd8]`

```text
unique_A700:8 = INT_ADD(0x12DD8:8, RCX)
unique_A800:8 = INT_MULT(R10, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
CL = COPY(unique_23B00:1)
```

### `0x14000638F` `SUB R8,RAX`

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

### `0x140006392` `MOV EAX,dword ptr [R8 + -0x4]`

```text
unique_8F00:8 = INT_ADD(R8, 0xFFFFFFFFFFFFFFFC:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140006396` `SHR EAX,CL`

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

### `0x140006398` `MOV qword ptr [RDI + 0x8],R8`

```text
unique_8F00:8 = INT_ADD(RDI, 0x8:8)
unique_D500:8 = COPY(R8)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000639C` `MOV dword ptr [RDI + 0x18],EAX`

```text
unique_8F00:8 = INT_ADD(RDI, 0x18:8)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000639F` `MOVZX ECX,byte ptr [R8]`

```text
unique_23B00:1 = LOAD(ram, R8)
ECX = INT_ZEXT(unique_23B00:1)
RCX = INT_ZEXT(ECX)
```

### `0x1400063A3` `AND ECX,0xf`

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

### `0x1400063A6` `MOVSX RAX,byte ptr [RCX + R10*0x1 + 0x12dc8]`

```text
unique_A700:8 = INT_ADD(0x12DC8:8, RCX)
unique_A800:8 = INT_MULT(R10, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
RAX = INT_SEXT(unique_23B00:1)
```

### `0x1400063AF` `MOV CL,byte ptr [RCX + R10*0x1 + 0x12dd8]`

```text
unique_A700:8 = INT_ADD(0x12DD8:8, RCX)
unique_A800:8 = INT_MULT(R10, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
CL = COPY(unique_23B00:1)
```

### `0x1400063B7` `SUB R8,RAX`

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

### `0x1400063BA` `MOV EAX,dword ptr [R8 + -0x4]`

```text
unique_8F00:8 = INT_ADD(R8, 0xFFFFFFFFFFFFFFFC:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x1400063BE` `SHR EAX,CL`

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

### `0x1400063C0` `MOV qword ptr [RDI + 0x8],R8`

```text
unique_8F00:8 = INT_ADD(RDI, 0x8:8)
unique_D500:8 = COPY(R8)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x1400063C4` `MOV dword ptr [RDI + 0x1c],EAX`

```text
unique_8F00:8 = INT_ADD(RDI, 0x1C:8)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x1400063C7` `MOVZX ECX,byte ptr [R8]`

```text
unique_23B00:1 = LOAD(ram, R8)
ECX = INT_ZEXT(unique_23B00:1)
RCX = INT_ZEXT(ECX)
```

### `0x1400063CB` `AND ECX,0xf`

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

### `0x1400063CE` `MOVSX RAX,byte ptr [RCX + R10*0x1 + 0x12dc8]`

```text
unique_A700:8 = INT_ADD(0x12DC8:8, RCX)
unique_A800:8 = INT_MULT(R10, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
RAX = INT_SEXT(unique_23B00:1)
```

### `0x1400063D7` `MOV CL,byte ptr [RCX + R10*0x1 + 0x12dd8]`

```text
unique_A700:8 = INT_ADD(0x12DD8:8, RCX)
unique_A800:8 = INT_MULT(R10, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
CL = COPY(unique_23B00:1)
```

### `0x1400063DF` `SUB R8,RAX`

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

### `0x1400063E2` `MOV EAX,dword ptr [R8 + -0x4]`

```text
unique_8F00:8 = INT_ADD(R8, 0xFFFFFFFFFFFFFFFC:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x1400063E6` `SHR EAX,CL`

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

### `0x1400063E8` `MOV qword ptr [RDI + 0x8],R8`

```text
unique_8F00:8 = INT_ADD(RDI, 0x8:8)
unique_D500:8 = COPY(R8)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x1400063EC` `MOV dword ptr [RDI + 0x20],EAX`

```text
unique_8F00:8 = INT_ADD(RDI, 0x20:8)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x1400063EF` `MOV EAX,dword ptr [R8]`

```text
unique_23D00:4 = LOAD(ram, R8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x1400063F2` `ADD R8,0x4`

```text
CF = INT_CARRY(R8, 0x4:8)
OF = INT_SCARRY(R8, 0x4:8)
R8 = INT_ADD(R8, 0x4:8)
SF = INT_SLESS(R8, 0x0:8)
ZF = INT_EQUAL(R8, 0x0:8)
unique_58300:8 = INT_AND(R8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400063F6` `MOV qword ptr [RDI + 0x8],R8`

```text
unique_8F00:8 = INT_ADD(RDI, 0x8:8)
unique_D500:8 = COPY(R8)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x1400063FA` `MOV dword ptr [RDI + 0x24],EAX`

```text
unique_8F00:8 = INT_ADD(RDI, 0x24:8)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x1400063FD` `CMP EDX,R9D`

```text
unique_7A300:4 = COPY(R9D)
CF = INT_LESS(EDX, unique_7A300:4)
OF = INT_SBORROW(EDX, unique_7A300:4)
unique_7A500:4 = INT_SUB(EDX, unique_7A300:4)
SF = INT_SLESS(unique_7A500:4, 0x0:4)
ZF = INT_EQUAL(unique_7A500:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A500:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006400` `JNZ 0x14000634f`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000634F]:8, unique_24F00:1)
```

### `0x140006406` `INC ESI`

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

### `0x140006408` `MOVDQA xmmword ptr [RSP + 0x40], XMM6`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_D700:16 = COPY(XMM6)
STORE(ram, unique_9D00:8, unique_D700:16)
```

### `0x14000640E` `LEA RDX,[RSP + 0x40]`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
RDX = COPY(unique_9D00:8)
```

### `0x140006413` `MOV dword ptr [RSP + 0x38],ESI`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_D400:4 = COPY(ESI)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140006417` `MOV RCX,RDI`

```text
RCX = COPY(RDI)
```

### `0x14000641A` `CALL 0x140006678`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000641F:8)
CALL(ram[0x140006678]:8)
```

### `0x14000641F` `MOVUPS XMM0, xmmword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D700:16 = LOAD(ram, unique_9D00:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM0_Da = COPY(unique_10F400:4)
XMM0_Db = COPY(unique_10F404:4)
XMM0_Dc = COPY(unique_10F408:4)
XMM0_Dd = COPY(unique_10F40C:4)
```

### `0x140006424` `LEA R11,[RSP + 0x60]`

```text
unique_9D00:8 = INT_ADD(0x60:8, RSP)
R11 = COPY(unique_9D00:8)
```

### `0x140006429` `MOV RAX,RBP`

```text
RAX = COPY(RBP)
```

### `0x14000642C` `MOV RBX,qword ptr [R11 + 0x10]`

```text
unique_8F00:8 = INT_ADD(R11, 0x10:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RBX = COPY(unique_23E00:8)
```

### `0x140006430` `MOV RSI,qword ptr [R11 + 0x20]`

```text
unique_8F00:8 = INT_ADD(R11, 0x20:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RSI = COPY(unique_23E00:8)
```

### `0x140006434` `MOV RDI,qword ptr [R11 + 0x28]`

```text
unique_8F00:8 = INT_ADD(R11, 0x28:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RDI = COPY(unique_23E00:8)
```

### `0x140006438` `MOVDQU xmmword ptr [RBP], XMM6`

```text
unique_D700:16 = COPY(XMM6)
STORE(ram, RBP, unique_D700:16)
```

### `0x14000643D` `MOVAPS XMM6, xmmword ptr [RSP + 0x50]`

```text
unique_9D00:8 = INT_ADD(0x50:8, RSP)
unique_D700:16 = LOAD(ram, unique_9D00:8)
unique_10E300:16 = COPY(unique_D700:16)
XMM6_Da = COPY(unique_10E300:4)
XMM6_Db = COPY(unique_10E304:4)
XMM6_Dc = COPY(unique_10E308:4)
XMM6_Dd = COPY(unique_10E30C:4)
```

### `0x140006442` `MOVDQU xmmword ptr [RBP + 0x10], XMM0`

```text
unique_8F00:8 = INT_ADD(RBP, 0x10:8)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x140006447` `MOV RBP,qword ptr [R11 + 0x18]`

```text
unique_8F00:8 = INT_ADD(R11, 0x18:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RBP = COPY(unique_23E00:8)
```

### `0x14000644B` `MOV RSP,R11`

```text
RSP = COPY(R11)
```

### `0x14000644E` `POP R14`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R14 = COPY(unique_A7200:8)
```

### `0x140006450` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_2`<br>Parameter `param_5` | [`int4`](types/int4.md) |
| Return type | [`std::pair_FH4_TryBlockMap4_iterator_FH4_TryBlockMap4_iterator`](types/pair_fh4_tryblockmap4_iterator_fh4_tryblockmap4_iterator.md) |
| Parameter `param_1` | `PdbFunctionType_7894` |
| Parameter `param_3` | `PdbFunctionType_8495` |
| Parameter `param_4` | `PdbFunctionType_8899` |

## Decompiled C

```c
#include "functions/FUN_1400062E8/FUN_1400062E8.h"
#include "types/builtins.h"
#include "types/pdb/FH4/FH4.h"
#include "types/pdb/_global/_global.h"
#include "functions/FUN_140006678/FUN_140006678.h"
#include "globals/rdata/FH4/default.h"

namespace __FrameHandler4 {

::std_::pair_FH4_TryBlockMap4_iterator_FH4_TryBlockMap4_iterator* __cdecl GetRangeOfTrysToCheck(::std_::pair_FH4_TryBlockMap4_iterator_FH4_TryBlockMap4_iterator* __return_storage_ptr__, ::FH4::TryBlockMap4_* param_1, int4 param_2, ::_xDISPATCHER_CONTEXT* param_3, ::FH4::FuncInfo4* param_4, int4 param_5)

{
  uint4 uVar1;
  uint4 uVar2;
  uint4 uVar3;
  uint1* puVar4;
  uint4 uVar5;
  uint1 uVar6;
  uint4 uVar7;
  uint4 uVar8;
  int4 iVar9;
  undefined4 xVar10;
  undefined4 xVar11;
  undefined4 xStack_3c;
  undefined4 xStack_2c;
  FH4::TryBlockMap4::iterator local_28 [2];

  uVar2 = 0;
  uVar5 = 0;
  local_28[0]._currBlock = 0;
  uVar3 = 0;
  local_28[0]._tryBlockMap = param_1;
  FH4::TryBlockMap4::setBuffer(param_1,local_28);
  uVar7 = param_1->_numTryBlocks;
  uVar1 = 0;
  if (uVar7 != 0) {
    puVar4 = param_1->_buffer;
    uVar3 = 0;
    do {
      xVar10 = (param_1->_tryBlock).tryLow;
      xVar11 = (param_1->_tryBlock).tryHigh;
      if (((int4)xVar10 <= param_2) && (param_2 <= (int4)xVar11)) {
        uVar5 = uVar1;
        if (uVar2 == 0) {
          uVar5 = uVar2;
        }
        uVar2 = uVar5;
        uVar3 = uVar1;
      }
      uVar1 = uVar1 + 1;
      uVar6 = *(uint1 *)((uint8)((uint4)*puVar4 & 0xf) + 0x140012dd8);
      puVar4 = puVar4 + -(int8)*(char *)((uint8)((uint4)*puVar4 & 0xf) + 0x140012dc8);
      uVar8 = *(uint4 *)(puVar4 + -4);
      param_1->_buffer = puVar4;
      (param_1->_tryBlock).tryLow = uVar8 >> (uVar6 & 0x1f);
      uVar6 = *(uint1 *)((uint8)((uint4)*puVar4 & 0xf) + 0x140012dd8);
      puVar4 = puVar4 + -(int8)*(char *)((uint8)((uint4)*puVar4 & 0xf) + 0x140012dc8);
      uVar8 = *(uint4 *)(puVar4 + -4);
      param_1->_buffer = puVar4;
      (param_1->_tryBlock).tryHigh = uVar8 >> (uVar6 & 0x1f);
      uVar6 = *(uint1 *)((uint8)((uint4)*puVar4 & 0xf) + 0x140012dd8);
      puVar4 = puVar4 + -(int8)*(char *)((uint8)((uint4)*puVar4 & 0xf) + 0x140012dc8);
      uVar8 = *(uint4 *)(puVar4 + -4);
      param_1->_buffer = puVar4;
      (param_1->_tryBlock).catchHigh = uVar8 >> (uVar6 & 0x1f);
      iVar9 = *(int4 *)puVar4;
      puVar4 = puVar4 + 4;
      param_1->_buffer = puVar4;
      (param_1->_tryBlock).dispHandlerArray = iVar9;
    } while (uVar1 != uVar7);
  }
  local_28[0]._currBlock = uVar5;
  local_28[0]._tryBlockMap = param_1;
  FH4::TryBlockMap4::setBuffer(param_1,local_28);
  (__return_storage_ptr__->first)._tryBlockMap = param_1;
  (__return_storage_ptr__->first)._currBlock = uVar5;
  *(undefined4 *)&(__return_storage_ptr__->first).field_0xc = xStack_3c;
  (__return_storage_ptr__->second)._tryBlockMap = param_1;
  *(uint8 *)&(__return_storage_ptr__->second)._currBlock = CONCAT44(xStack_2c,uVar3 + 1);
  return __return_storage_ptr__;
}
} // namespace __FrameHandler4
```
