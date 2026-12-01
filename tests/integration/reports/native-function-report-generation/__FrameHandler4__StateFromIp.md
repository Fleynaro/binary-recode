# Function `__FrameHandler4::StateFromIp` at `0x140007B28`

## Function information

- **Entry address:** `0x140007B28`
- **Name:** `__FrameHandler4::StateFromIp`
- **Namespace:** `__FrameHandler4`
- **Signature:** `int4 __cdecl StateFromIp(::FH4::FuncInfo4* param_1, ::_xDISPATCHER_CONTEXT* param_2, uint8 param_3)`
- **Body ranges:** `0x140007B28-0x140007C14`
- **Body address count:** `237`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `0`
- **Calling functions:** `2`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- None

### Calling functions

- [__FrameHandler4__StateFromControlPc.md](__FrameHandler4__StateFromControlPc.md) — `__FrameHandler4::StateFromControlPc` at `0x140007AB8`
- [__InternalCxxFrameHandler___FrameHandler4.md](__InternalCxxFrameHandler___FrameHandler4.md) — `__InternalCxxFrameHandler___FrameHandler4` at `0x1400096E4`

</details>

## Low p-code

- **Original instructions:** `64`
- **P-code instructions (operations):** `437`

<details>
<summary>Expand low p-code</summary>

### `0x140007B28` `MOV RAX,RSP`

```text
RAX = COPY(RSP)
```

### `0x140007B2B` `MOV qword ptr [RAX + 0x8],RBX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x8:8)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140007B2F` `MOV qword ptr [RAX + 0x10],RBP`

```text
unique_8F00:8 = INT_ADD(RAX, 0x10:8)
unique_D500:8 = COPY(RBP)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140007B33` `MOV qword ptr [RAX + 0x18],RSI`

```text
unique_8F00:8 = INT_ADD(RAX, 0x18:8)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140007B37` `MOV qword ptr [RAX + 0x20],RDI`

```text
unique_8F00:8 = INT_ADD(RAX, 0x20:8)
unique_D500:8 = COPY(RDI)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140007B3B` `PUSH R14`

```text
unique_4F900:8 = COPY(R14)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140007B3D` `OR EBP,0xffffffff`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EBP = INT_OR(EBP, 0xFFFFFFFF:4)
RBP = INT_ZEXT(EBP)
SF = INT_SLESS(EBP, 0x0:4)
ZF = INT_EQUAL(EBP, 0x0:4)
unique_58300:4 = INT_AND(EBP, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007B40` `MOV RBX,R8`

```text
RBX = COPY(R8)
```

### `0x140007B43` `CMP dword ptr [RCX + 0x10],0x0`

```text
unique_8F00:8 = INT_ADD(RCX, 0x10:8)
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

### `0x140007B47` `MOV R10,RDX`

```text
R10 = COPY(RDX)
```

### `0x140007B4A` `JZ 0x140007bfc`

```text
CBRANCH(ram[0x140007BFC]:8, ZF)
```

### `0x140007B50` `MOVSXD R9,dword ptr [RCX + 0x10]`

```text
unique_8F00:8 = INT_ADD(RCX, 0x10:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
R9 = INT_SEXT(unique_23D00:4)
```

### `0x140007B54` `LEA R14,[0x140000000]`

```text
R14 = COPY(0x140000000:8)
```

### `0x140007B5B` `MOV RDI,qword ptr [RDX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RDI = COPY(unique_23E00:8)
```

### `0x140007B5F` `XOR ESI,ESI`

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

### `0x140007B61` `ADD R9,RDI`

```text
CF = INT_CARRY(R9, RDI)
OF = INT_SCARRY(R9, RDI)
R9 = INT_ADD(R9, RDI)
SF = INT_SLESS(R9, 0x0:8)
ZF = INT_EQUAL(R9, 0x0:8)
unique_58300:8 = INT_AND(R9, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007B64` `XOR R8D,R8D`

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

### `0x140007B67` `MOV EDX,EBP`

```text
EDX = COPY(EBP)
RDX = INT_ZEXT(EDX)
```

### `0x140007B69` `MOVZX ECX,byte ptr [R9]`

```text
unique_23B00:1 = LOAD(ram, R9)
ECX = INT_ZEXT(unique_23B00:1)
RCX = INT_ZEXT(ECX)
```

### `0x140007B6D` `AND ECX,0xf`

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

### `0x140007B70` `MOVSX RAX,byte ptr [RCX + R14*0x1 + 0x12dc8]`

```text
unique_A700:8 = INT_ADD(0x12DC8:8, RCX)
unique_A800:8 = INT_MULT(R14, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
RAX = INT_SEXT(unique_23B00:1)
```

### `0x140007B79` `MOV CL,byte ptr [RCX + R14*0x1 + 0x12dd8]`

```text
unique_A700:8 = INT_ADD(0x12DD8:8, RCX)
unique_A800:8 = INT_MULT(R14, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
CL = COPY(unique_23B00:1)
```

### `0x140007B81` `SUB R9,RAX`

```text
CF = INT_LESS(R9, RAX)
OF = INT_SBORROW(R9, RAX)
R9 = INT_SUB(R9, RAX)
SF = INT_SLESS(R9, 0x0:8)
ZF = INT_EQUAL(R9, 0x0:8)
unique_58300:8 = INT_AND(R9, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007B84` `MOV R11D,dword ptr [R9 + -0x4]`

```text
unique_8F00:8 = INT_ADD(R9, 0xFFFFFFFFFFFFFFFC:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
R11D = COPY(unique_23D00:4)
R11 = INT_ZEXT(R11D)
```

### `0x140007B88` `SHR R11D,CL`

```text
unique_CE800:1 = INT_AND(CL, 0x1F:1)
unique_CE900:4 = COPY(R11D)
R11D = INT_RIGHT(R11D, unique_CE800:1)
R11 = INT_ZEXT(R11D)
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
unique_58A00:1 = INT_SLESS(R11D, 0x0:4)
unique_58B00:1 = BOOL_NEGATE(unique_58800:1)
unique_58C00:1 = INT_AND(unique_58B00:1, SF)
unique_58D00:1 = INT_AND(unique_58800:1, unique_58A00:1)
SF = INT_OR(unique_58C00:1, unique_58D00:1)
unique_59000:1 = INT_EQUAL(R11D, 0x0:4)
unique_59100:1 = BOOL_NEGATE(unique_58800:1)
unique_59200:1 = INT_AND(unique_59100:1, ZF)
unique_59300:1 = INT_AND(unique_58800:1, unique_59000:1)
ZF = INT_OR(unique_59200:1, unique_59300:1)
unique_59500:4 = INT_AND(R11D, 0xFF:4)
unique_59600:1 = POPCOUNT(unique_59500:4)
unique_59700:1 = INT_AND(unique_59600:1, 0x1:1)
unique_59900:1 = INT_EQUAL(unique_59700:1, 0x0:1)
unique_59A00:1 = BOOL_NEGATE(unique_58800:1)
unique_59B00:1 = INT_AND(unique_59A00:1, PF)
unique_59C00:1 = INT_AND(unique_58800:1, unique_59900:1)
PF = INT_OR(unique_59B00:1, unique_59C00:1)
```

### `0x140007B8B` `TEST R11D,R11D`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3300:4 = INT_AND(R11D, R11D)
SF = INT_SLESS(unique_D3300:4, 0x0:4)
ZF = INT_EQUAL(unique_D3300:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D3300:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007B8E` `JZ 0x140007bfc`

```text
CBRANCH(ram[0x140007BFC]:8, ZF)
```

### `0x140007B90` `MOV RAX,qword ptr [R10 + 0x10]`

```text
unique_8F00:8 = INT_ADD(R10, 0x10:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x140007B94` `MOV R10D,dword ptr [RAX]`

```text
unique_23D00:4 = LOAD(ram, RAX)
R10D = COPY(unique_23D00:4)
R10 = INT_ZEXT(R10D)
```

### `0x140007B97` `MOVZX ECX,byte ptr [R9]`

```text
unique_23B00:1 = LOAD(ram, R9)
ECX = INT_ZEXT(unique_23B00:1)
RCX = INT_ZEXT(ECX)
```

### `0x140007B9B` `AND ECX,0xf`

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

### `0x140007B9E` `MOVSX RAX,byte ptr [RCX + R14*0x1 + 0x12dc8]`

```text
unique_A700:8 = INT_ADD(0x12DC8:8, RCX)
unique_A800:8 = INT_MULT(R14, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
RAX = INT_SEXT(unique_23B00:1)
```

### `0x140007BA7` `MOV CL,byte ptr [RCX + R14*0x1 + 0x12dd8]`

```text
unique_A700:8 = INT_ADD(0x12DD8:8, RCX)
unique_A800:8 = INT_MULT(R14, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
CL = COPY(unique_23B00:1)
```

### `0x140007BAF` `SUB R9,RAX`

```text
CF = INT_LESS(R9, RAX)
OF = INT_SBORROW(R9, RAX)
R9 = INT_SUB(R9, RAX)
SF = INT_SLESS(R9, 0x0:8)
ZF = INT_EQUAL(R9, 0x0:8)
unique_58300:8 = INT_AND(R9, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007BB2` `MOV EAX,dword ptr [R9 + -0x4]`

```text
unique_8F00:8 = INT_ADD(R9, 0xFFFFFFFFFFFFFFFC:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140007BB6` `SHR EAX,CL`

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

### `0x140007BB8` `ADD ESI,EAX`

```text
CF = INT_CARRY(ESI, EAX)
OF = INT_SCARRY(ESI, EAX)
ESI = INT_ADD(ESI, EAX)
RSI = INT_ZEXT(ESI)
SF = INT_SLESS(ESI, 0x0:4)
ZF = INT_EQUAL(ESI, 0x0:4)
unique_58300:4 = INT_AND(ESI, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007BBA` `MOV EAX,ESI`

```text
EAX = COPY(ESI)
RAX = INT_ZEXT(EAX)
```

### `0x140007BBC` `ADD RAX,R10`

```text
CF = INT_CARRY(RAX, R10)
OF = INT_SCARRY(RAX, R10)
RAX = INT_ADD(RAX, R10)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007BBF` `ADD RAX,RDI`

```text
CF = INT_CARRY(RAX, RDI)
OF = INT_SCARRY(RAX, RDI)
RAX = INT_ADD(RAX, RDI)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007BC2` `CMP RBX,RAX`

```text
unique_7A900:8 = COPY(RAX)
CF = INT_LESS(RBX, unique_7A900:8)
OF = INT_SBORROW(RBX, unique_7A900:8)
unique_7AB00:8 = INT_SUB(RBX, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007BC5` `JC 0x140007bf2`

```text
CBRANCH(ram[0x140007BF2]:8, CF)
```

### `0x140007BC7` `MOVZX ECX,byte ptr [R9]`

```text
unique_23B00:1 = LOAD(ram, R9)
ECX = INT_ZEXT(unique_23B00:1)
RCX = INT_ZEXT(ECX)
```

### `0x140007BCB` `INC R8D`

```text
OF = INT_SCARRY(R8D, 0x1:4)
R8D = INT_ADD(R8D, 0x1:4)
R8 = INT_ZEXT(R8D)
SF = INT_SLESS(R8D, 0x0:4)
ZF = INT_EQUAL(R8D, 0x0:4)
unique_58300:4 = INT_AND(R8D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007BCE` `AND ECX,0xf`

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

### `0x140007BD1` `MOVSX RAX,byte ptr [RCX + R14*0x1 + 0x12dc8]`

```text
unique_A700:8 = INT_ADD(0x12DC8:8, RCX)
unique_A800:8 = INT_MULT(R14, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
RAX = INT_SEXT(unique_23B00:1)
```

### `0x140007BDA` `MOV CL,byte ptr [RCX + R14*0x1 + 0x12dd8]`

```text
unique_A700:8 = INT_ADD(0x12DD8:8, RCX)
unique_A800:8 = INT_MULT(R14, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
CL = COPY(unique_23B00:1)
```

### `0x140007BE2` `SUB R9,RAX`

```text
CF = INT_LESS(R9, RAX)
OF = INT_SBORROW(R9, RAX)
R9 = INT_SUB(R9, RAX)
SF = INT_SLESS(R9, 0x0:8)
ZF = INT_EQUAL(R9, 0x0:8)
unique_58300:8 = INT_AND(R9, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007BE5` `MOV EDX,dword ptr [R9 + -0x4]`

```text
unique_8F00:8 = INT_ADD(R9, 0xFFFFFFFFFFFFFFFC:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EDX = COPY(unique_23D00:4)
RDX = INT_ZEXT(EDX)
```

### `0x140007BE9` `SHR EDX,CL`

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

### `0x140007BEB` `DEC EDX`

```text
OF = INT_SBORROW(EDX, 0x1:4)
EDX = INT_SUB(EDX, 0x1:4)
RDX = INT_ZEXT(EDX)
SF = INT_SLESS(EDX, 0x0:4)
ZF = INT_EQUAL(EDX, 0x0:4)
unique_58300:4 = INT_AND(EDX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007BED` `CMP R8D,R11D`

```text
unique_7A300:4 = COPY(R11D)
CF = INT_LESS(R8D, unique_7A300:4)
OF = INT_SBORROW(R8D, unique_7A300:4)
unique_7A500:4 = INT_SUB(R8D, unique_7A300:4)
SF = INT_SLESS(unique_7A500:4, 0x0:4)
ZF = INT_EQUAL(unique_7A500:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A500:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007BF0` `JC 0x140007b97`

```text
CBRANCH(ram[0x140007B97]:8, CF)
```

### `0x140007BF2` `TEST R8D,R8D`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3300:4 = INT_AND(R8D, R8D)
SF = INT_SLESS(unique_D3300:4, 0x0:4)
ZF = INT_EQUAL(unique_D3300:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D3300:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007BF5` `CMOVZ EDX,EBP`

```text
unique_77000:4 = COPY(EBP)
RDX = INT_ZEXT(EDX)
unique_77100:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140007BF8]:8, unique_77100:1)
EDX = COPY(unique_77000:4)
```

### `0x140007BF8` `MOV EAX,EDX`

```text
EAX = COPY(EDX)
RAX = INT_ZEXT(EAX)
```

### `0x140007BFA` `JMP 0x140007bfe`

```text
BRANCH(ram[0x140007BFE]:8)
```

### `0x140007BFC` `MOV EAX,EBP`

```text
EAX = COPY(EBP)
RAX = INT_ZEXT(EAX)
```

### `0x140007BFE` `MOV RBX,qword ptr [RSP + 0x10]`

```text
unique_9D00:8 = INT_ADD(0x10:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x140007C03` `MOV RBP,qword ptr [RSP + 0x18]`

```text
unique_9D00:8 = INT_ADD(0x18:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBP = COPY(unique_23E00:8)
```

### `0x140007C08` `MOV RSI,qword ptr [RSP + 0x20]`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RSI = COPY(unique_23E00:8)
```

### `0x140007C0D` `MOV RDI,qword ptr [RSP + 0x28]`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RDI = COPY(unique_23E00:8)
```

### `0x140007C12` `POP R14`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R14 = COPY(unique_A7200:8)
```

### `0x140007C14` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | [`int4`](types/int4.md) |
| Parameter `param_2` | `PdbFunctionType_8495` |
| Parameter `param_1` | `PdbFunctionType_8899` |
| Parameter `param_3` | [`uint8`](types/uint8.md) |

## Decompiled C

```c
#include "functions/FUN_140007B28/FUN_140007B28.h"
#include "types/builtins.h"
#include "types/pdb/FH4/FH4.h"
#include "types/pdb/_global/_global.h"
#include "globals/rdata/FH4/default.h"

namespace __FrameHandler4 {

int4 __cdecl StateFromIp(::FH4::FuncInfo4* param_1, ::_xDISPATCHER_CONTEXT* param_2, uint8 param_3)

{
  uint8 uVar1;
  int4 iVar2;
  uint4 uVar3;
  uint4 uVar4;
  uint1 *puVar5;
  uint1 *puVar6;
  uint4 uVar7;

  if (param_1->dispIPtoStateMap != 0) {
    uVar3 = 0;
    puVar5 = (uint1 *)((int8)param_1->dispIPtoStateMap + param_2->ImageBase);
    uVar4 = 0;
    iVar2 = -1;
    uVar1 = (uint8)((uint4)*puVar5 & 0xf);
    puVar5 = puVar5 + -(int8)*(char *)(uVar1 + 0x140012dc8);
    uVar7 = *(uint4 *)(puVar5 + -4) >> (*(uint1 *)(uVar1 + 0x140012dd8) & 0x1f);
    if (uVar7 != 0) {
      do {
        puVar6 = puVar5 + -(int8)*(char *)((uint8)((uint4)*puVar5 & 0xf) + 0x140012dc8);
        uVar3 = uVar3 + (*(uint4 *)(puVar6 + -4) >>
                        (*(uint1 *)((uint8)((uint4)*puVar5 & 0xf) + 0x140012dd8) & 0x1f));
        if (param_3 < (uint8)uVar3 + (uint8)param_2->FunctionEntry->BeginAddress +
                      param_2->ImageBase) break;
        uVar4 = uVar4 + 1;
        puVar5 = puVar6 + -(int8)*(char *)((uint8)((uint4)*puVar6 & 0xf) + 0x140012dc8);
        iVar2 = (*(uint4 *)(puVar5 + -4) >>
                (*(uint1 *)((uint8)((uint4)*puVar6 & 0xf) + 0x140012dd8) & 0x1f)) - 1;
      } while (uVar4 < uVar7);
      if (uVar4 == 0) {
        iVar2 = -1;
      }
      return iVar2;
    }
  }
  return -1;
}
} // namespace __FrameHandler4
```
