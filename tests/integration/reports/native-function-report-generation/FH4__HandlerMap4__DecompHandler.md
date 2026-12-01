# Function `FH4::HandlerMap4::DecompHandler` at `0x14000A098`

## Function information

- **Entry address:** `0x14000A098`
- **Name:** `FH4::HandlerMap4::DecompHandler`
- **Namespace:** `FH4::HandlerMap4`
- **Signature:** `void_t __thiscall DecompHandler(::FH4::HandlerMap4_* this)`
- **Body ranges:** `0x14000A098-0x14000A22B`
- **Body address count:** `404`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__thiscall`

## Call relationships

- **Called functions:** `0`
- **Calling functions:** `3`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- None

### Calling functions

- [FindHandler___FrameHandler4.md](FindHandler___FrameHandler4.md) — `FindHandler___FrameHandler4` at `0x140008820`
- [FindHandlerForForeignException___FrameHandler4.md](FindHandlerForForeignException___FrameHandler4.md) — `FindHandlerForForeignException___FrameHandler4` at `0x140008F38`
- [FH4__HandlerMap4__HandlerMap4.md](FH4__HandlerMap4__HandlerMap4.md) — `FH4::HandlerMap4::HandlerMap4` at `0x1400099DC`

</details>

## Low p-code

- **Original instructions:** `107`
- **P-code instructions (operations):** `668`

<details>
<summary>Expand low p-code</summary>

### `0x14000A098` `XOR EAX,EAX`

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

### `0x14000A09A` `LEA R11,[0x140000000]`

```text
R11 = COPY(0x140000000:8)
```

### `0x14000A0A1` `MOV byte ptr [RCX + 0x18],AL`

```text
unique_8F00:8 = INT_ADD(RCX, 0x18:8)
unique_D200:1 = COPY(AL)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x14000A0A4` `XORPS XMM0, XMM0`

```text
XMM0_Da = INT_XOR(XMM0_Da, XMM0_Da)
XMM0_Db = INT_XOR(XMM0_Db, XMM0_Db)
XMM0_Dc = INT_XOR(XMM0_Dc, XMM0_Dc)
XMM0_Dd = INT_XOR(XMM0_Dd, XMM0_Dd)
```

### `0x14000A0A7` `MOV qword ptr [RCX + 0x1c],RAX`

```text
unique_8F00:8 = INT_ADD(RCX, 0x1C:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000A0AB` `MOV R8,RCX`

```text
R8 = COPY(RCX)
```

### `0x14000A0AE` `MOV qword ptr [RCX + 0x24],RAX`

```text
unique_8F00:8 = INT_ADD(RCX, 0x24:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000A0B2` `MOVUPS xmmword ptr [RCX + 0x30], XMM0`

```text
unique_8F00:8 = INT_ADD(RCX, 0x30:8)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x14000A0B6` `MOV RAX,qword ptr [RCX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RCX, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000A0BA` `MOV R9B,byte ptr [RAX]`

```text
unique_23B00:1 = LOAD(ram, RAX)
R9B = COPY(unique_23B00:1)
```

### `0x14000A0BD` `LEA RDX,[RAX + 0x1]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x1:8)
RDX = COPY(unique_8F00:8)
```

### `0x14000A0C1` `MOV byte ptr [RCX + 0x18],R9B`

```text
unique_8F00:8 = INT_ADD(RCX, 0x18:8)
unique_D200:1 = COPY(R9B)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x14000A0C5` `MOV qword ptr [RCX + 0x8],RDX`

```text
unique_8F00:8 = INT_ADD(RCX, 0x8:8)
unique_D500:8 = COPY(RDX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000A0C9` `TEST R9B,0x1`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D2700:1 = INT_AND(R9B, 0x1:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A0CD` `JZ 0x14000a0f6`

```text
CBRANCH(ram[0x14000A0F6]:8, ZF)
```

### `0x14000A0CF` `MOVZX ECX,byte ptr [RDX]`

```text
unique_23B00:1 = LOAD(ram, RDX)
ECX = INT_ZEXT(unique_23B00:1)
RCX = INT_ZEXT(ECX)
```

### `0x14000A0D2` `AND ECX,0xf`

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

### `0x14000A0D5` `MOVSX RAX,byte ptr [RCX + R11*0x1 + 0x12dc8]`

```text
unique_A700:8 = INT_ADD(0x12DC8:8, RCX)
unique_A800:8 = INT_MULT(R11, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
RAX = INT_SEXT(unique_23B00:1)
```

### `0x14000A0DE` `MOV CL,byte ptr [RCX + R11*0x1 + 0x12dd8]`

```text
unique_A700:8 = INT_ADD(0x12DD8:8, RCX)
unique_A800:8 = INT_MULT(R11, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
CL = COPY(unique_23B00:1)
```

### `0x14000A0E6` `SUB RDX,RAX`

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

### `0x14000A0E9` `MOV EAX,dword ptr [RDX + -0x4]`

```text
unique_8F00:8 = INT_ADD(RDX, 0xFFFFFFFFFFFFFFFC:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000A0EC` `SHR EAX,CL`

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

### `0x14000A0EE` `MOV dword ptr [R8 + 0x1c],EAX`

```text
unique_8F00:8 = INT_ADD(R8, 0x1C:8)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000A0F2` `MOV qword ptr [R8 + 0x8],RDX`

```text
unique_8F00:8 = INT_ADD(R8, 0x8:8)
unique_D500:8 = COPY(RDX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000A0F6` `TEST R9B,0x2`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D2700:1 = INT_AND(R9B, 0x2:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A0FA` `JZ 0x14000a10a`

```text
CBRANCH(ram[0x14000A10A]:8, ZF)
```

### `0x14000A0FC` `MOV EAX,dword ptr [RDX]`

```text
unique_23D00:4 = LOAD(ram, RDX)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000A0FE` `ADD RDX,0x4`

```text
CF = INT_CARRY(RDX, 0x4:8)
OF = INT_SCARRY(RDX, 0x4:8)
RDX = INT_ADD(RDX, 0x4:8)
SF = INT_SLESS(RDX, 0x0:8)
ZF = INT_EQUAL(RDX, 0x0:8)
unique_58300:8 = INT_AND(RDX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A102` `MOV qword ptr [R8 + 0x8],RDX`

```text
unique_8F00:8 = INT_ADD(R8, 0x8:8)
unique_D500:8 = COPY(RDX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000A106` `MOV dword ptr [R8 + 0x20],EAX`

```text
unique_8F00:8 = INT_ADD(R8, 0x20:8)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000A10A` `TEST R9B,0x4`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D2700:1 = INT_AND(R9B, 0x4:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A10E` `JZ 0x14000a137`

```text
CBRANCH(ram[0x14000A137]:8, ZF)
```

### `0x14000A110` `MOVZX ECX,byte ptr [RDX]`

```text
unique_23B00:1 = LOAD(ram, RDX)
ECX = INT_ZEXT(unique_23B00:1)
RCX = INT_ZEXT(ECX)
```

### `0x14000A113` `AND ECX,0xf`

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

### `0x14000A116` `MOVSX RAX,byte ptr [RCX + R11*0x1 + 0x12dc8]`

```text
unique_A700:8 = INT_ADD(0x12DC8:8, RCX)
unique_A800:8 = INT_MULT(R11, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
RAX = INT_SEXT(unique_23B00:1)
```

### `0x14000A11F` `MOV CL,byte ptr [RCX + R11*0x1 + 0x12dd8]`

```text
unique_A700:8 = INT_ADD(0x12DD8:8, RCX)
unique_A800:8 = INT_MULT(R11, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
CL = COPY(unique_23B00:1)
```

### `0x14000A127` `SUB RDX,RAX`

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

### `0x14000A12A` `MOV EAX,dword ptr [RDX + -0x4]`

```text
unique_8F00:8 = INT_ADD(RDX, 0xFFFFFFFFFFFFFFFC:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000A12D` `SHR EAX,CL`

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

### `0x14000A12F` `MOV dword ptr [R8 + 0x24],EAX`

```text
unique_8F00:8 = INT_ADD(R8, 0x24:8)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000A133` `MOV qword ptr [R8 + 0x8],RDX`

```text
unique_8F00:8 = INT_ADD(R8, 0x8:8)
unique_D500:8 = COPY(RDX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000A137` `MOV EAX,dword ptr [RDX]`

```text
unique_23D00:4 = LOAD(ram, RDX)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000A139` `LEA R10,[RDX + 0x4]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x4:8)
R10 = COPY(unique_8F00:8)
```

### `0x14000A13D` `MOV dword ptr [R8 + 0x28],EAX`

```text
unique_8F00:8 = INT_ADD(R8, 0x28:8)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000A141` `MOV CL,0x30`

```text
CL = COPY(0x30:1)
```

### `0x14000A143` `MOV AL,R9B`

```text
AL = COPY(R9B)
```

### `0x14000A146` `MOV qword ptr [R8 + 0x8],R10`

```text
unique_8F00:8 = INT_ADD(R8, 0x8:8)
unique_D500:8 = COPY(R10)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000A14A` `AND AL,CL`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
AL = INT_AND(AL, CL)
SF = INT_SLESS(AL, 0x0:1)
ZF = INT_EQUAL(AL, 0x0:1)
unique_58300:1 = INT_AND(AL, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A14C` `TEST R9B,0x8`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D2700:1 = INT_AND(R9B, 0x8:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A150` `JZ 0x14000a192`

```text
CBRANCH(ram[0x14000A192]:8, ZF)
```

### `0x14000A152` `CMP AL,0x10`

```text
CF = INT_LESS(AL, 0x10:1)
OF = INT_SBORROW(AL, 0x10:1)
unique_77500:1 = INT_SUB(AL, 0x10:1)
SF = INT_SLESS(unique_77500:1, 0x0:1)
ZF = INT_EQUAL(unique_77500:1, 0x0:1)
unique_58300:1 = INT_AND(unique_77500:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A154` `JNZ 0x14000a166`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000A166]:8, unique_24F00:1)
```

### `0x14000A156` `MOVSXD RCX,dword ptr [R10]`

```text
unique_23D00:4 = LOAD(ram, R10)
RCX = INT_SEXT(unique_23D00:4)
```

### `0x14000A159` `LEA RAX,[R10 + 0x4]`

```text
unique_8F00:8 = INT_ADD(R10, 0x4:8)
RAX = COPY(unique_8F00:8)
```

### `0x14000A15D` `MOV qword ptr [R8 + 0x8],RAX`

```text
unique_8F00:8 = INT_ADD(R8, 0x8:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000A161` `MOV qword ptr [R8 + 0x30],RCX`

```text
unique_8F00:8 = INT_ADD(R8, 0x30:8)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000A165` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x14000A166` `AND R9B,CL`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R9B = INT_AND(R9B, CL)
SF = INT_SLESS(R9B, 0x0:1)
ZF = INT_EQUAL(R9B, 0x0:1)
unique_58300:1 = INT_AND(R9B, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A169` `CMP R9B,0x20`

```text
unique_77C00:1 = COPY(R9B)
CF = INT_LESS(unique_77C00:1, 0x20:1)
OF = INT_SBORROW(unique_77C00:1, 0x20:1)
unique_77E00:1 = INT_SUB(unique_77C00:1, 0x20:1)
SF = INT_SLESS(unique_77E00:1, 0x0:1)
ZF = INT_EQUAL(unique_77E00:1, 0x0:1)
unique_58300:1 = INT_AND(unique_77E00:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A16D` `JNZ 0x14000a22b`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000A22B]:8, unique_24F00:1)
```

### `0x14000A173` `MOVSXD RAX,dword ptr [R10]`

```text
unique_23D00:4 = LOAD(ram, R10)
RAX = INT_SEXT(unique_23D00:4)
```

### `0x14000A176` `LEA RDX,[R10 + 0x4]`

```text
unique_8F00:8 = INT_ADD(R10, 0x4:8)
RDX = COPY(unique_8F00:8)
```

### `0x14000A17A` `MOV qword ptr [R8 + 0x8],RDX`

```text
unique_8F00:8 = INT_ADD(R8, 0x8:8)
unique_D500:8 = COPY(RDX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000A17E` `MOV qword ptr [R8 + 0x30],RAX`

```text
unique_8F00:8 = INT_ADD(R8, 0x30:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000A182` `LEA RAX,[RDX + 0x4]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x4:8)
RAX = COPY(unique_8F00:8)
```

### `0x14000A186` `MOVSXD RCX,dword ptr [RDX]`

```text
unique_23D00:4 = LOAD(ram, RDX)
RCX = INT_SEXT(unique_23D00:4)
```

### `0x14000A189` `MOV qword ptr [R8 + 0x8],RAX`

```text
unique_8F00:8 = INT_ADD(R8, 0x8:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000A18D` `JMP 0x14000a227`

```text
BRANCH(ram[0x14000A227]:8)
```

### `0x14000A192` `CMP AL,0x10`

```text
CF = INT_LESS(AL, 0x10:1)
OF = INT_SBORROW(AL, 0x10:1)
unique_77500:1 = INT_SUB(AL, 0x10:1)
SF = INT_SLESS(unique_77500:1, 0x0:1)
ZF = INT_EQUAL(unique_77500:1, 0x0:1)
unique_58300:1 = INT_AND(unique_77500:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A194` `JNZ 0x14000a1c6`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000A1C6]:8, unique_24F00:1)
```

### `0x14000A196` `MOVZX ECX,byte ptr [R10]`

```text
unique_23B00:1 = LOAD(ram, R10)
ECX = INT_ZEXT(unique_23B00:1)
RCX = INT_ZEXT(ECX)
```

### `0x14000A19A` `AND ECX,0xf`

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

### `0x14000A19D` `MOVSX RAX,byte ptr [RCX + R11*0x1 + 0x12dc8]`

```text
unique_A700:8 = INT_ADD(0x12DC8:8, RCX)
unique_A800:8 = INT_MULT(R11, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
RAX = INT_SEXT(unique_23B00:1)
```

### `0x14000A1A6` `MOV CL,byte ptr [RCX + R11*0x1 + 0x12dd8]`

```text
unique_A700:8 = INT_ADD(0x12DD8:8, RCX)
unique_A800:8 = INT_MULT(R11, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
CL = COPY(unique_23B00:1)
```

### `0x14000A1AE` `SUB R10,RAX`

```text
CF = INT_LESS(R10, RAX)
OF = INT_SBORROW(R10, RAX)
R10 = INT_SUB(R10, RAX)
SF = INT_SLESS(R10, 0x0:8)
ZF = INT_EQUAL(R10, 0x0:8)
unique_58300:8 = INT_AND(R10, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A1B1` `MOV EAX,dword ptr [R8 + 0x48]`

```text
unique_8F00:8 = INT_ADD(R8, 0x48:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000A1B5` `MOV EDX,dword ptr [R10 + -0x4]`

```text
unique_8F00:8 = INT_ADD(R10, 0xFFFFFFFFFFFFFFFC:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EDX = COPY(unique_23D00:4)
RDX = INT_ZEXT(EDX)
```

### `0x14000A1B9` `SHR EDX,CL`

```text
unique_CE800:1 = INT_AND(CL, 0x1F:1)
unique_CE900:4 = COPY(EDX)
EDX = INT_RIGHT(EDX, unique_CE800:1)
RDX = INT_ZEXT(EDX)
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
unique_58A00:1 = INT_SLESS(EDX, 0x0:4)
unique_58B00:1 = BOOL_NEGATE(unique_58800:1)
unique_58C00:1 = INT_AND(unique_58B00:1, SF)
unique_58D00:1 = INT_AND(unique_58800:1, unique_58A00:1)
SF = INT_OR(unique_58C00:1, unique_58D00:1)
unique_59000:1 = INT_EQUAL(EDX, 0x0:4)
unique_59100:1 = BOOL_NEGATE(unique_58800:1)
unique_59200:1 = INT_AND(unique_59100:1, ZF)
unique_59300:1 = INT_AND(unique_58800:1, unique_59000:1)
ZF = INT_OR(unique_59200:1, unique_59300:1)
unique_59500:4 = INT_AND(EDX, 0xFF:4)
unique_59600:1 = POPCOUNT(unique_59500:4)
unique_59700:1 = INT_AND(unique_59600:1, 0x1:1)
unique_59900:1 = INT_EQUAL(unique_59700:1, 0x0:1)
unique_59A00:1 = BOOL_NEGATE(unique_58800:1)
unique_59B00:1 = INT_AND(unique_59A00:1, PF)
unique_59C00:1 = INT_AND(unique_58800:1, unique_59900:1)
PF = INT_OR(unique_59B00:1, unique_59C00:1)
```

### `0x14000A1BB` `ADD EAX,EDX`

```text
CF = INT_CARRY(EAX, EDX)
OF = INT_SCARRY(EAX, EDX)
EAX = INT_ADD(EAX, EDX)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A1BD` `MOV qword ptr [R8 + 0x8],R10`

```text
unique_8F00:8 = INT_ADD(R8, 0x8:8)
unique_D500:8 = COPY(R10)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000A1C1` `MOV qword ptr [R8 + 0x30],RAX`

```text
unique_8F00:8 = INT_ADD(R8, 0x30:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000A1C5` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x14000A1C6` `AND R9B,CL`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R9B = INT_AND(R9B, CL)
SF = INT_SLESS(R9B, 0x0:1)
ZF = INT_EQUAL(R9B, 0x0:1)
unique_58300:1 = INT_AND(R9B, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A1C9` `CMP R9B,0x20`

```text
unique_77C00:1 = COPY(R9B)
CF = INT_LESS(unique_77C00:1, 0x20:1)
OF = INT_SBORROW(unique_77C00:1, 0x20:1)
unique_77E00:1 = INT_SUB(unique_77C00:1, 0x20:1)
SF = INT_SLESS(unique_77E00:1, 0x0:1)
ZF = INT_EQUAL(unique_77E00:1, 0x0:1)
unique_58300:1 = INT_AND(unique_77E00:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A1CD` `JNZ 0x14000a22b`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000A22B]:8, unique_24F00:1)
```

### `0x14000A1CF` `MOVZX ECX,byte ptr [R10]`

```text
unique_23B00:1 = LOAD(ram, R10)
ECX = INT_ZEXT(unique_23B00:1)
RCX = INT_ZEXT(ECX)
```

### `0x14000A1D3` `MOV EDX,dword ptr [R8 + 0x48]`

```text
unique_8F00:8 = INT_ADD(R8, 0x48:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EDX = COPY(unique_23D00:4)
RDX = INT_ZEXT(EDX)
```

### `0x14000A1D7` `AND ECX,0xf`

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

### `0x14000A1DA` `MOVSX RAX,byte ptr [RCX + R11*0x1 + 0x12dc8]`

```text
unique_A700:8 = INT_ADD(0x12DC8:8, RCX)
unique_A800:8 = INT_MULT(R11, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
RAX = INT_SEXT(unique_23B00:1)
```

### `0x14000A1E3` `MOV CL,byte ptr [RCX + R11*0x1 + 0x12dd8]`

```text
unique_A700:8 = INT_ADD(0x12DD8:8, RCX)
unique_A800:8 = INT_MULT(R11, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
CL = COPY(unique_23B00:1)
```

### `0x14000A1EB` `SUB R10,RAX`

```text
CF = INT_LESS(R10, RAX)
OF = INT_SBORROW(R10, RAX)
R10 = INT_SUB(R10, RAX)
SF = INT_SLESS(R10, 0x0:8)
ZF = INT_EQUAL(R10, 0x0:8)
unique_58300:8 = INT_AND(R10, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A1EE` `MOV EAX,dword ptr [R10 + -0x4]`

```text
unique_8F00:8 = INT_ADD(R10, 0xFFFFFFFFFFFFFFFC:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000A1F2` `SHR EAX,CL`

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

### `0x14000A1F4` `MOV qword ptr [R8 + 0x8],R10`

```text
unique_8F00:8 = INT_ADD(R8, 0x8:8)
unique_D500:8 = COPY(R10)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000A1F8` `LEA ECX,[RDX + RAX*0x1]`

```text
unique_9300:8 = INT_MULT(RAX, 0x1:8)
unique_9500:8 = INT_ADD(RDX, unique_9300:8)
ECX = SUBPIECE(unique_9500:8, 0x0:4)
RCX = INT_ZEXT(ECX)
```

### `0x14000A1FB` `MOV qword ptr [R8 + 0x30],RCX`

```text
unique_8F00:8 = INT_ADD(R8, 0x30:8)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000A1FF` `MOVZX ECX,byte ptr [R10]`

```text
unique_23B00:1 = LOAD(ram, R10)
ECX = INT_ZEXT(unique_23B00:1)
RCX = INT_ZEXT(ECX)
```

### `0x14000A203` `AND ECX,0xf`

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

### `0x14000A206` `MOVSX RAX,byte ptr [RCX + R11*0x1 + 0x12dc8]`

```text
unique_A700:8 = INT_ADD(0x12DC8:8, RCX)
unique_A800:8 = INT_MULT(R11, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
RAX = INT_SEXT(unique_23B00:1)
```

### `0x14000A20F` `MOV CL,byte ptr [RCX + R11*0x1 + 0x12dd8]`

```text
unique_A700:8 = INT_ADD(0x12DD8:8, RCX)
unique_A800:8 = INT_MULT(R11, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
CL = COPY(unique_23B00:1)
```

### `0x14000A217` `SUB R10,RAX`

```text
CF = INT_LESS(R10, RAX)
OF = INT_SBORROW(R10, RAX)
R10 = INT_SUB(R10, RAX)
SF = INT_SLESS(R10, 0x0:8)
ZF = INT_EQUAL(R10, 0x0:8)
unique_58300:8 = INT_AND(R10, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A21A` `MOV EAX,dword ptr [R10 + -0x4]`

```text
unique_8F00:8 = INT_ADD(R10, 0xFFFFFFFFFFFFFFFC:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000A21E` `SHR EAX,CL`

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

### `0x14000A220` `MOV qword ptr [R8 + 0x8],R10`

```text
unique_8F00:8 = INT_ADD(R8, 0x8:8)
unique_D500:8 = COPY(R10)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000A224` `LEA ECX,[RDX + RAX*0x1]`

```text
unique_9300:8 = INT_MULT(RAX, 0x1:8)
unique_9500:8 = INT_ADD(RDX, unique_9300:8)
ECX = SUBPIECE(unique_9500:8, 0x0:4)
RCX = INT_ZEXT(ECX)
```

### `0x14000A227` `MOV qword ptr [R8 + 0x38],RCX`

```text
unique_8F00:8 = INT_ADD(R8, 0x38:8)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000A22B` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `this` | `PdbSignaturePointer_37` |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_14000A098/FUN_14000A098.h"
#include "types/builtins.h"
#include "types/pdb/FH4/FH4.h"
#include "globals/rdata/FH4/default.h"


void_t __thiscall FH4::HandlerMap4::DecompHandler(::FH4::HandlerMap4_* this_)

{
  uint8 uVar1;
  FH4::HandlerTypeHeader_ *pFVar2;
  FH4::HandlerTypeHeader_ *pFVar3;
  FH4::HandlerTypeHeader_ FVar4;
  FH4::HandlerTypeHeader_ FVar5;
  uint1 uVar6;
  int4 iVar7;
  uint4 uVar8;

  (this_->_handler).header = FH4::HandlerTypeHeader_{};
  (this_->_handler).adjectives = 0;
  (this_->_handler).dispType = 0;
  (this_->_handler).dispCatchObj = 0;
  (this_->_handler).dispOfHandler = 0;
  (this_->_handler).continuationAddress[0] = 0;
  (this_->_handler).continuationAddress[1] = 0;
  FVar4 = *(FH4::HandlerTypeHeader_ *)this_->_buffer;
  pFVar2 = (FH4::HandlerTypeHeader_ *)this_->_buffer + 1;
  (this_->_handler).header = FVar4;
  this_->_buffer = (uint1*)pFVar2;
  if (((uint1)FVar4 & 1) != 0) {
    FVar5 = *pFVar2;
    pFVar2 = pFVar2 + -(int8)*(char *)((uint8)((uint4)(uint1)FVar5 & 0xf) + 0x140012dc8);
    (this_->_handler).adjectives =
         *(uint4 *)(pFVar2 + -4) >>
         (*(uint1 *)((uint8)((uint4)(uint1)FVar5 & 0xf) + 0x140012dd8) & 0x1f);
    this_->_buffer = (uint1*)pFVar2;
  }
  if (((uint1)FVar4 & 2) != 0) {
    iVar7 = *(int4 *)pFVar2;
    pFVar2 = pFVar2 + 4;
    this_->_buffer = (uint1*)pFVar2;
    (this_->_handler).dispType = iVar7;
  }
  if (((uint1)FVar4 & 4) != 0) {
    FVar5 = *pFVar2;
    pFVar2 = pFVar2 + -(int8)*(char *)((uint8)((uint4)(uint1)FVar5 & 0xf) + 0x140012dc8);
    (this_->_handler).dispCatchObj =
         *(uint4 *)(pFVar2 + -4) >>
         (*(uint1 *)((uint8)((uint4)(uint1)FVar5 & 0xf) + 0x140012dd8) & 0x1f);
    this_->_buffer = (uint1*)pFVar2;
  }
  pFVar3 = pFVar2 + 4;
  (this_->_handler).dispOfHandler = *(int4 *)pFVar2;
  this_->_buffer = (uint1*)pFVar3;
  if (((uint1)FVar4 & 8) == 0) {
    if (((uint1)FVar4 & 0x30) == 0x10) {
      uVar6 = *(uint1 *)((uint8)((uint4)(uint1)*pFVar3 & 0xf) + 0x140012dd8);
      uVar8 = *(uint4 *)(pFVar3 + -(int8)*(char *)((uint8)((uint4)(uint1)*pFVar3 & 0xf) +
                                                  0x140012dc8) + -4);
      this_->_buffer =
           (uint1*)(pFVar3 + -(int8)*(char *)((uint8)((uint4)(uint1)*pFVar3 & 0xf) + 0x140012dc8));
      (this_->_handler).continuationAddress[0] =
           (uint8)(this_->_functionStart + (uVar8 >> (uVar6 & 0x1f)));
      return;
    }
    if (((uint1)FVar4 & 0x30) != 0x20) {
      return;
    }
    iVar7 = this_->_functionStart;
    uVar6 = *(uint1 *)((uint8)((uint4)(uint1)*pFVar3 & 0xf) + 0x140012dd8);
    pFVar3 = pFVar3 + -(int8)*(char *)((uint8)((uint4)(uint1)*pFVar3 & 0xf) + 0x140012dc8);
    uVar8 = *(uint4 *)(pFVar3 + -4);
    this_->_buffer = (uint1*)pFVar3;
    (this_->_handler).continuationAddress[0] = (uint8)(iVar7 + (uVar8 >> (uVar6 & 0x1f)));
    uVar6 = *(uint1 *)((uint8)((uint4)(uint1)*pFVar3 & 0xf) + 0x140012dd8);
    uVar8 = *(uint4 *)(pFVar3 + -(int8)*(char *)((uint8)((uint4)(uint1)*pFVar3 & 0xf) + 0x140012dc8)
                      + -4);
    this_->_buffer =
         (uint1*)(pFVar3 + -(int8)*(char *)((uint8)((uint4)(uint1)*pFVar3 & 0xf) + 0x140012dc8));
    uVar1 = (uint8)(iVar7 + (uVar8 >> (uVar6 & 0x1f)));
  }
  else {
    if (((uint1)FVar4 & 0x30) == 0x10) {
      iVar7 = *(int4 *)pFVar3;
      this_->_buffer = (uint1*)(pFVar2 + 8);
      (this_->_handler).continuationAddress[0] = (int8)iVar7;
      return;
    }
    if (((uint1)FVar4 & 0x30) != 0x20) {
      return;
    }
    iVar7 = *(int4 *)pFVar3;
    this_->_buffer = (uint1*)(pFVar2 + 8);
    (this_->_handler).continuationAddress[0] = (int8)iVar7;
    uVar1 = (uint8)*(int4 *)(pFVar2 + 8);
    this_->_buffer = (uint1*)(pFVar2 + 0xc);
  }
  (this_->_handler).continuationAddress[1] = uVar1;
  return;
}
```
