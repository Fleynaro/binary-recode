# Function `acrt::initialize_stdio` at `0x14000BA58`

## Function information

- **Entry address:** `0x14000BA58`
- **Name:** `acrt::initialize_stdio`
- **Namespace:** `acrt`
- **Signature:** `int4 __cdecl initialize_stdio(void)`
- **Body ranges:** `0x14000BA58-0x14000BB77`
- **Body address count:** `288`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `3`
- **Calling functions:** `0`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [_free_base.md](_free_base.md) — `_free_base` at `0x140002C00`
- [_calloc_base.md](_calloc_base.md) — `_calloc_base` at `0x1400036F0`
- [acrt__InitializeCriticalSectionEx.md](acrt__InitializeCriticalSectionEx.md) — `InitializeCriticalSectionEx` at `0x140003DD8`

### Calling functions

- None

</details>

## Low p-code

- **Original instructions:** `72`
- **P-code instructions (operations):** `337`

<details>
<summary>Expand low p-code</summary>

### `0x14000BA58` `MOV RAX,RSP`

```text
RAX = COPY(RSP)
```

### `0x14000BA5B` `MOV qword ptr [RAX + 0x8],RBX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x8:8)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000BA5F` `MOV qword ptr [RAX + 0x10],RBP`

```text
unique_8F00:8 = INT_ADD(RAX, 0x10:8)
unique_D500:8 = COPY(RBP)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000BA63` `MOV qword ptr [RAX + 0x18],RSI`

```text
unique_8F00:8 = INT_ADD(RAX, 0x18:8)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000BA67` `MOV qword ptr [RAX + 0x20],RDI`

```text
unique_8F00:8 = INT_ADD(RAX, 0x20:8)
unique_D500:8 = COPY(RDI)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000BA6B` `PUSH R14`

```text
unique_4F900:8 = COPY(R14)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000BA6D` `SUB RSP,0x20`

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

### `0x14000BA71` `MOV EAX,dword ptr [0x14001a5b8]`

```text
EAX = COPY(ram[0x14001A5B8]:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000BA77` `XOR EBX,EBX`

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

### `0x14000BA79` `MOV EDI,0x3`

```text
RDI = COPY(0x3:8)
```

### `0x14000BA7E` `TEST EAX,EAX`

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

### `0x14000BA80` `JNZ 0x14000ba89`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000BA89]:8, unique_24F00:1)
```

### `0x14000BA82` `MOV EAX,0x200`

```text
RAX = COPY(0x200:8)
```

### `0x14000BA87` `JMP 0x14000ba8f`

```text
BRANCH(ram[0x14000BA8F]:8)
```

### `0x14000BA89` `CMP EAX,EDI`

```text
unique_7A300:4 = COPY(EDI)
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

### `0x14000BA8B` `JGE 0x14000ba95`

```text
unique_25C00:1 = INT_EQUAL(OF, SF)
CBRANCH(ram[0x14000BA95]:8, unique_25C00:1)
```

### `0x14000BA8D` `MOV EAX,EDI`

```text
EAX = COPY(EDI)
RAX = INT_ZEXT(EAX)
```

### `0x14000BA8F` `MOV dword ptr [0x14001a5b8],EAX`

```text
ram[0x14001A5B8]:4 = COPY(EAX)
```

### `0x14000BA95` `MOVSXD RCX,EAX`

```text
RCX = INT_SEXT(EAX)
```

### `0x14000BA98` `MOV EDX,0x8`

```text
RDX = COPY(0x8:8)
```

### `0x14000BA9D` `CALL 0x1400036f0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000BAA2:8)
CALL(ram[0x1400036F0]:8)
```

### `0x14000BAA2` `XOR ECX,ECX`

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

### `0x14000BAA4` `MOV qword ptr [0x14001a5c0],RAX`

```text
ram[0x14001A5C0]:8 = COPY(RAX)
```

### `0x14000BAAB` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000BAB0:8)
CALL(ram[0x140002C00]:8)
```

### `0x14000BAB0` `CMP qword ptr [0x14001a5c0],RBX`

```text
unique_79A00:8 = COPY(ram[0x14001A5C0]:8)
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

### `0x14000BAB7` `JNZ 0x14000bae8`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000BAE8]:8, unique_24F00:1)
```

### `0x14000BAB9` `MOV EDX,0x8`

```text
RDX = COPY(0x8:8)
```

### `0x14000BABE` `MOV dword ptr [0x14001a5b8],EDI`

```text
ram[0x14001A5B8]:4 = COPY(EDI)
```

### `0x14000BAC4` `MOV RCX,RDI`

```text
RCX = COPY(RDI)
```

### `0x14000BAC7` `CALL 0x1400036f0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000BACC:8)
CALL(ram[0x1400036F0]:8)
```

### `0x14000BACC` `XOR ECX,ECX`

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

### `0x14000BACE` `MOV qword ptr [0x14001a5c0],RAX`

```text
ram[0x14001A5C0]:8 = COPY(RAX)
```

### `0x14000BAD5` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000BADA:8)
CALL(ram[0x140002C00]:8)
```

### `0x14000BADA` `CMP qword ptr [0x14001a5c0],RBX`

```text
unique_79A00:8 = COPY(ram[0x14001A5C0]:8)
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

### `0x14000BAE1` `JNZ 0x14000bae8`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000BAE8]:8, unique_24F00:1)
```

### `0x14000BAE3` `OR EAX,0xffffffff`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EAX = INT_OR(EAX, 0xFFFFFFFF:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000BAE6` `JMP 0x14000bb5d`

```text
BRANCH(ram[0x14000BB5D]:8)
```

### `0x14000BAE8` `MOV RBP,RBX`

```text
RBP = COPY(RBX)
```

### `0x14000BAEB` `LEA RSI,[0x140019828]`

```text
RSI = COPY(0x140019828:8)
```

### `0x14000BAF2` `LEA R14,[0x140019810]`

```text
R14 = COPY(0x140019810:8)
```

### `0x14000BAF9` `LEA RCX,[R14 + 0x30]`

```text
unique_8F00:8 = INT_ADD(R14, 0x30:8)
RCX = COPY(unique_8F00:8)
```

### `0x14000BAFD` `XOR R8D,R8D`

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

### `0x14000BB00` `MOV EDX,0xfa0`

```text
RDX = COPY(0xFA0:8)
```

### `0x14000BB05` `CALL 0x140003dd8`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000BB0A:8)
CALL(ram[0x140003DD8]:8)
```

### `0x14000BB0A` `MOV RAX,qword ptr [0x14001a5c0]`

```text
RAX = COPY(ram[0x14001A5C0]:8)
```

### `0x14000BB11` `LEA R8,[0x14001a5d0]`

```text
R8 = COPY(0x14001A5D0:8)
```

### `0x14000BB18` `MOV RDX,RBP`

```text
RDX = COPY(RBP)
```

### `0x14000BB1B` `SAR RDX,0x6`

```text
unique_C3A00:4 = INT_AND(0x6:4, 0x3F:4)
unique_C3B00:8 = COPY(RDX)
RDX = INT_SRIGHT(RDX, unique_C3A00:4)
unique_5B800:1 = INT_EQUAL(unique_C3A00:4, 0x0:4)
unique_5B900:4 = INT_SUB(unique_C3A00:4, 0x1:4)
unique_5BA00:8 = INT_SRIGHT(unique_C3B00:8, unique_5B900:4)
unique_5BB00:8 = INT_AND(unique_5BA00:8, 0x1:8)
unique_5BC00:1 = INT_NOTEQUAL(unique_5BB00:8, 0x0:8)
unique_0:1 = COPY(unique_5B800:1)
unique_100:1 = INT_MULT(unique_0:1, CF)
unique_200:1 = BOOL_NEGATE(unique_5B800:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5BC00:1)
CF = INT_OR(unique_100:1, unique_400:1)
unique_5BD00:1 = INT_EQUAL(unique_C3A00:4, 0x1:4)
unique_0:1 = COPY(unique_5BD00:1)
unique_100:1 = INT_MULT(unique_0:1, 0x0:1)
unique_200:1 = BOOL_NEGATE(unique_5BD00:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, OF)
OF = INT_OR(unique_100:1, unique_400:1)
unique_58800:1 = INT_NOTEQUAL(unique_C3A00:4, 0x0:4)
unique_58A00:1 = INT_SLESS(RDX, 0x0:8)
unique_58B00:1 = BOOL_NEGATE(unique_58800:1)
unique_58C00:1 = INT_AND(unique_58B00:1, SF)
unique_58D00:1 = INT_AND(unique_58800:1, unique_58A00:1)
SF = INT_OR(unique_58C00:1, unique_58D00:1)
unique_59000:1 = INT_EQUAL(RDX, 0x0:8)
unique_59100:1 = BOOL_NEGATE(unique_58800:1)
unique_59200:1 = INT_AND(unique_59100:1, ZF)
unique_59300:1 = INT_AND(unique_58800:1, unique_59000:1)
ZF = INT_OR(unique_59200:1, unique_59300:1)
unique_59500:8 = INT_AND(RDX, 0xFF:8)
unique_59600:1 = POPCOUNT(unique_59500:8)
unique_59700:1 = INT_AND(unique_59600:1, 0x1:1)
unique_59900:1 = INT_EQUAL(unique_59700:1, 0x0:1)
unique_59A00:1 = BOOL_NEGATE(unique_58800:1)
unique_59B00:1 = INT_AND(unique_59A00:1, PF)
unique_59C00:1 = INT_AND(unique_58800:1, unique_59900:1)
PF = INT_OR(unique_59B00:1, unique_59C00:1)
```

### `0x14000BB1F` `MOV qword ptr [RBX + RAX*0x1],R14`

```text
unique_9300:8 = INT_MULT(RAX, 0x1:8)
unique_9500:8 = INT_ADD(RBX, unique_9300:8)
unique_D500:8 = COPY(R14)
STORE(ram, unique_9500:8, unique_D500:8)
```

### `0x14000BB23` `MOV RAX,RBP`

```text
RAX = COPY(RBP)
```

### `0x14000BB26` `AND EAX,0x3f`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EAX = INT_AND(EAX, 0x3F:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000BB29` `LEA RCX,[RAX + RAX*0x8]`

```text
unique_9300:8 = INT_MULT(RAX, 0x8:8)
unique_9500:8 = INT_ADD(RAX, unique_9300:8)
RCX = COPY(unique_9500:8)
```

### `0x14000BB2D` `MOV RAX,qword ptr [R8 + RDX*0x8]`

```text
unique_9300:8 = INT_MULT(RDX, 0x8:8)
unique_9500:8 = INT_ADD(R8, unique_9300:8)
unique_23E00:8 = LOAD(ram, unique_9500:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000BB31` `MOV RCX,qword ptr [RAX + RCX*0x8 + 0x28]`

```text
unique_9E00:8 = INT_ADD(0x28:8, RAX)
unique_9F00:8 = INT_MULT(RCX, 0x8:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_23E00:8 = LOAD(ram, unique_A100:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000BB36` `ADD RCX,0x2`

```text
CF = INT_CARRY(RCX, 0x2:8)
OF = INT_SCARRY(RCX, 0x2:8)
RCX = INT_ADD(RCX, 0x2:8)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000BB3A` `CMP RCX,0x2`

```text
unique_78E00:8 = COPY(RCX)
CF = INT_LESS(unique_78E00:8, 0x2:8)
OF = INT_SBORROW(unique_78E00:8, 0x2:8)
unique_79000:8 = INT_SUB(unique_78E00:8, 0x2:8)
SF = INT_SLESS(unique_79000:8, 0x0:8)
ZF = INT_EQUAL(unique_79000:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79000:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000BB3E` `JA 0x14000bb46`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x14000BB46]:8, unique_25400:1)
```

### `0x14000BB40` `MOV dword ptr [RSI],0xfffffffe`

```text
unique_D400:4 = COPY(0xFFFFFFFE:4)
STORE(ram, RSI, unique_D400:4)
```

### `0x14000BB46` `INC RBP`

```text
OF = INT_SCARRY(RBP, 0x1:8)
RBP = INT_ADD(RBP, 0x1:8)
SF = INT_SLESS(RBP, 0x0:8)
ZF = INT_EQUAL(RBP, 0x0:8)
unique_58300:8 = INT_AND(RBP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000BB49` `ADD R14,0x58`

```text
CF = INT_CARRY(R14, 0x58:8)
OF = INT_SCARRY(R14, 0x58:8)
R14 = INT_ADD(R14, 0x58:8)
SF = INT_SLESS(R14, 0x0:8)
ZF = INT_EQUAL(R14, 0x0:8)
unique_58300:8 = INT_AND(R14, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000BB4D` `ADD RBX,0x8`

```text
CF = INT_CARRY(RBX, 0x8:8)
OF = INT_SCARRY(RBX, 0x8:8)
RBX = INT_ADD(RBX, 0x8:8)
SF = INT_SLESS(RBX, 0x0:8)
ZF = INT_EQUAL(RBX, 0x0:8)
unique_58300:8 = INT_AND(RBX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000BB51` `ADD RSI,0x58`

```text
CF = INT_CARRY(RSI, 0x58:8)
OF = INT_SCARRY(RSI, 0x58:8)
RSI = INT_ADD(RSI, 0x58:8)
SF = INT_SLESS(RSI, 0x0:8)
ZF = INT_EQUAL(RSI, 0x0:8)
unique_58300:8 = INT_AND(RSI, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000BB55` `SUB RDI,0x1`

```text
CF = INT_LESS(RDI, 0x1:8)
OF = INT_SBORROW(RDI, 0x1:8)
RDI = INT_SUB(RDI, 0x1:8)
SF = INT_SLESS(RDI, 0x0:8)
ZF = INT_EQUAL(RDI, 0x0:8)
unique_58300:8 = INT_AND(RDI, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000BB59` `JNZ 0x14000baf9`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000BAF9]:8, unique_24F00:1)
```

### `0x14000BB5B` `XOR EAX,EAX`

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

### `0x14000BB5D` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x14000BB62` `MOV RBP,qword ptr [RSP + 0x38]`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBP = COPY(unique_23E00:8)
```

### `0x14000BB67` `MOV RSI,qword ptr [RSP + 0x40]`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RSI = COPY(unique_23E00:8)
```

### `0x14000BB6C` `MOV RDI,qword ptr [RSP + 0x48]`

```text
unique_9D00:8 = INT_ADD(0x48:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RDI = COPY(unique_23E00:8)
```

### `0x14000BB71` `ADD RSP,0x20`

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

### `0x14000BB75` `POP R14`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R14 = COPY(unique_A7200:8)
```

### `0x14000BB77` `RET`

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

## Decompiled C

```c
#include "functions/FUN_14000BA58/FUN_14000BA58.h"
#include "types/builtins.h"
#include "types/pdb/crt/crt.h"
#include "functions/FUN_140002C00/FUN_140002C00.h"
#include "functions/FUN_1400036F0/FUN_1400036F0.h"
#include "functions/FUN_140003DD8/FUN_140003DD8.h"
#include "globals/data/_global/default.h"

namespace acrt {

int4 __cdecl initialize_stdio(void)

{
  int8 iVar1;
  int8 iVar2;
  int4 *piVar3;
  int8 iVar4;
  crt::stdio_stream_data *pcVar5;

  iVar1 = 0;
  iVar4 = 3;
  if (_nstream == 0) {
    _nstream = 0x200;
  }
  else if (_nstream < 3) {
    _nstream = 3;
  }
  __piob = static_cast<crt::stdio_stream_data**>(_calloc_base((int8)_nstream,8));
  _free_base(static_cast<void_t*>(nullptr));
  if (__piob == 0) {
    _nstream = 3;
    __piob = static_cast<crt::stdio_stream_data**>(_calloc_base(3,8));
    _free_base(static_cast<void_t*>(nullptr));
    if (__piob == 0) {
      return -1;
    }
  }
  iVar2 = 0;
  piVar3 = &_iob[0]._file;
  pcVar5 = _iob;
  do {
    acrt::InitializeCriticalSectionEx(&pcVar5->_lock,4000,0);
    *(crt::stdio_stream_data **)(iVar1 + (int8)__piob) = pcVar5;
    if (__pioinfo[iVar2 >> 6][(uint4)iVar2 & 0x3f].osfhnd + 2U < 3) {
      *piVar3 = -2;
    }
    iVar2 = iVar2 + 1;
    pcVar5 = pcVar5 + 1;
    iVar1 = iVar1 + 8;
    piVar3 = piVar3 + 0x16;
    iVar4 = iVar4 + -1;
  } while (iVar4 != 0);
  return 0;
}
} // namespace acrt
```
