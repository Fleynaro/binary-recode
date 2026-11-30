# Function `acrt::initialize_fma3` at `0x14000D250`

## Function information

- **Entry address:** `0x14000D250`
- **Name:** `acrt::initialize_fma3`
- **Namespace:** `acrt`
- **Signature:** `::undefined8 initialize_fma3(void)`
- **Body ranges:** `0x14000D250-0x14000D301`
- **Body address count:** `178`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `unknown`

## Call relationships

- **Called functions:** `0`
- **Calling functions:** `0`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- None

### Calling functions

- None

</details>

## Low p-code

- **Original instructions:** `50`
- **P-code instructions (operations):** `522`

<details>
<summary>Expand low p-code</summary>

### `0x14000D250` `PUSH RBX`

```text
unique_4F900:8 = COPY(RBX)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000D252` `SUB RSP,0x10`

```text
CF = INT_LESS(RSP, 0x10:8)
OF = INT_SBORROW(RSP, 0x10:8)
RSP = INT_SUB(RSP, 0x10:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D256` `XOR ECX,ECX`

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

### `0x14000D258` `XOR R8D,R8D`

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

### `0x14000D25B` `MOV EAX,0x1`

```text
RAX = COPY(0x1:8)
```

### `0x14000D260` `MOV dword ptr [0x14001a9dc],R8D`

```text
ram[0x14001A9DC]:4 = COPY(R8D)
```

### `0x14000D267` `CPUID`

```text
unique_7C900:8 = COPY(0x0:8)
unique_7CA00:1 = INT_EQUAL(EAX, 0x0:4)
CBRANCH(0x21:4, unique_7CA00:1)
unique_7CB00:1 = INT_EQUAL(EAX, 0x1:4)
CBRANCH(0x21:4, unique_7CB00:1)
unique_7CC00:1 = INT_EQUAL(EAX, 0x2:4)
CBRANCH(0x21:4, unique_7CC00:1)
unique_7CD00:1 = INT_EQUAL(EAX, 0x3:4)
CBRANCH(0x21:4, unique_7CD00:1)
unique_7CE00:1 = INT_EQUAL(EAX, 0x4:4)
CBRANCH(0x21:4, unique_7CE00:1)
unique_7CF00:1 = INT_EQUAL(EAX, 0x5:4)
CBRANCH(0x21:4, unique_7CF00:1)
unique_7D000:1 = INT_EQUAL(EAX, 0x6:4)
CBRANCH(0x21:4, unique_7D000:1)
unique_7D100:1 = INT_EQUAL(EAX, 0x7:4)
CBRANCH(0x21:4, unique_7D100:1)
unique_7D200:1 = INT_EQUAL(EAX, 0x9:4)
CBRANCH(0x21:4, unique_7D200:1)
unique_7D300:1 = INT_EQUAL(EAX, 0xA:4)
CBRANCH(0x21:4, unique_7D300:1)
unique_7D400:1 = INT_EQUAL(EAX, 0xB:4)
CBRANCH(0x21:4, unique_7D400:1)
unique_7D500:1 = INT_EQUAL(EAX, 0xD:4)
CBRANCH(0x21:4, unique_7D500:1)
unique_7D600:1 = INT_EQUAL(EAX, 0xF:4)
CBRANCH(0x21:4, unique_7D600:1)
unique_7D700:1 = INT_EQUAL(EAX, 0x80000002:4)
CBRANCH(0x21:4, unique_7D700:1)
unique_7D800:1 = INT_EQUAL(EAX, 0x80000003:4)
CBRANCH(0x21:4, unique_7D800:1)
unique_7D900:1 = INT_EQUAL(EAX, 0x80000004:4)
CBRANCH(0x21:4, unique_7D900:1)
unique_7C900:8 = CALLOTHER(0x2D:4, EAX)
BRANCH(0x21:4)
unique_7C900:8 = CALLOTHER(0x2E:4, EAX)
BRANCH(0x1F:4)
unique_7C900:8 = CALLOTHER(0x2F:4, EAX)
BRANCH(0x1D:4)
unique_7C900:8 = CALLOTHER(0x30:4, EAX)
BRANCH(0x1B:4)
unique_7C900:8 = CALLOTHER(0x31:4, EAX)
BRANCH(0x19:4)
unique_7C900:8 = CALLOTHER(0x32:4, EAX)
BRANCH(0x17:4)
unique_7C900:8 = CALLOTHER(0x33:4, EAX)
BRANCH(0x15:4)
unique_7C900:8 = CALLOTHER(0x34:4, EAX)
BRANCH(0x13:4)
unique_7C900:8 = CALLOTHER(0x35:4, EAX)
BRANCH(0x11:4)
unique_7C900:8 = CALLOTHER(0x36:4, EAX)
BRANCH(0xF:4)
unique_7C900:8 = CALLOTHER(0x37:4, EAX)
BRANCH(0xD:4)
unique_7C900:8 = CALLOTHER(0x38:4, EAX)
BRANCH(0xB:4)
unique_7C900:8 = CALLOTHER(0x39:4, EAX)
BRANCH(0x9:4)
unique_7C900:8 = CALLOTHER(0x3A:4, EAX)
BRANCH(0x7:4)
unique_7C900:8 = CALLOTHER(0x3B:4, EAX)
BRANCH(0x5:4)
unique_7C900:8 = CALLOTHER(0x3C:4, EAX)
BRANCH(0x3:4)
unique_7C900:8 = CALLOTHER(0x3D:4, EAX)
BRANCH(0x1:4)
unique_7EB00:4 = LOAD(ram, unique_7C900:8)
RAX = INT_ZEXT(unique_7EB00:4)
unique_7ED00:8 = INT_ADD(unique_7C900:8, 0x4:8)
unique_7EE00:4 = LOAD(ram, unique_7ED00:8)
RBX = INT_ZEXT(unique_7EE00:4)
unique_7F000:8 = INT_ADD(unique_7C900:8, 0x8:8)
unique_7F100:4 = LOAD(ram, unique_7F000:8)
RDX = INT_ZEXT(unique_7F100:4)
unique_7F300:8 = INT_ADD(unique_7C900:8, 0xC:8)
unique_7F400:4 = LOAD(ram, unique_7F300:8)
RCX = INT_ZEXT(unique_7F400:4)
```

### `0x14000D269` `MOV dword ptr [RSP + 0x8],ECX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D400:4 = COPY(ECX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x14000D26D` `AND ECX,0x18001000`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
ECX = INT_AND(ECX, 0x18001000:4)
RCX = INT_ZEXT(ECX)
SF = INT_SLESS(ECX, 0x0:4)
ZF = INT_EQUAL(ECX, 0x0:4)
unique_58300:4 = INT_AND(ECX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D273` `MOV dword ptr [RSP],EAX`

```text
unique_D400:4 = COPY(EAX)
STORE(ram, RSP, unique_D400:4)
```

### `0x14000D276` `MOV dword ptr [RSP + 0x4],EBX`

```text
unique_9D00:8 = INT_ADD(0x4:8, RSP)
unique_D400:4 = COPY(EBX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x14000D27A` `MOV dword ptr [RSP + 0xc],EDX`

```text
unique_9D00:8 = INT_ADD(0xC:8, RSP)
unique_D400:4 = COPY(EDX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x14000D27E` `CMP ECX,0x18001000`

```text
unique_78200:4 = COPY(ECX)
CF = INT_LESS(unique_78200:4, 0x18001000:4)
OF = INT_SBORROW(unique_78200:4, 0x18001000:4)
unique_78400:4 = INT_SUB(unique_78200:4, 0x18001000:4)
SF = INT_SLESS(unique_78400:4, 0x0:4)
ZF = INT_EQUAL(unique_78400:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D284` `JNZ 0x14000d2b8`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000D2B8]:8, unique_24F00:1)
```

### `0x14000D286` `XOR ECX,ECX`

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

### `0x14000D288` `XGETBV`

```text
unique_D9800:1 = INT_EQUAL(ECX, 0x1:4)
unique_D9A00:8 = CALLOTHER(0x74:4, unique_D9800:1)
unique_D9B00:8 = INT_ZEXT(unique_D9800:1)
unique_D9C00:8 = INT_MULT(unique_D9B00:8, XCR0)
unique_D9D00:1 = BOOL_NEGATE(unique_D9800:1)
unique_D9E00:8 = INT_ZEXT(unique_D9D00:1)
unique_D9F00:8 = INT_AND(XCR0, unique_D9A00:8)
unique_DA000:8 = INT_MULT(unique_D9E00:8, unique_D9F00:8)
unique_DA200:8 = INT_ADD(unique_D9C00:8, unique_DA000:8)
unique_DA400:8 = INT_RIGHT(unique_DA200:8, 0x20:4)
EDX = SUBPIECE(unique_DA400:8, 0x0:4)
EAX = SUBPIECE(unique_DA200:8, 0x0:4)
```

### `0x14000D28B` `SHL RDX,0x20`

```text
unique_C7500:4 = INT_AND(0x20:4, 0x3F:4)
unique_C7600:8 = COPY(RDX)
RDX = INT_LEFT(RDX, unique_C7500:4)
unique_5B100:1 = INT_EQUAL(unique_C7500:4, 0x0:4)
unique_5B200:4 = INT_SUB(unique_C7500:4, 0x1:4)
unique_5B300:8 = INT_LEFT(unique_C7600:8, unique_5B200:4)
unique_5B400:1 = INT_SLESS(unique_5B300:8, 0x0:8)
unique_0:1 = COPY(unique_5B100:1)
unique_100:1 = INT_MULT(unique_0:1, CF)
unique_200:1 = BOOL_NEGATE(unique_5B100:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5B400:1)
CF = INT_OR(unique_100:1, unique_400:1)
unique_5B500:1 = INT_EQUAL(unique_C7500:4, 0x1:4)
unique_5B600:1 = INT_SLESS(RDX, 0x0:8)
unique_5B700:1 = INT_XOR(CF, unique_5B600:1)
unique_0:1 = COPY(unique_5B500:1)
unique_100:1 = INT_MULT(unique_0:1, unique_5B700:1)
unique_200:1 = BOOL_NEGATE(unique_5B500:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, OF)
OF = INT_OR(unique_100:1, unique_400:1)
unique_58800:1 = INT_NOTEQUAL(unique_C7500:4, 0x0:4)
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

### `0x14000D28F` `OR RDX,RAX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
RDX = INT_OR(RDX, RAX)
SF = INT_SLESS(RDX, 0x0:8)
ZF = INT_EQUAL(RDX, 0x0:8)
unique_58300:8 = INT_AND(RDX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D292` `MOV qword ptr [RSP + 0x20],RDX`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RDX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000D297` `MOV RAX,qword ptr [RSP + 0x20]`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000D29C` `AND AL,0x6`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
AL = INT_AND(AL, 0x6:1)
SF = INT_SLESS(AL, 0x0:1)
ZF = INT_EQUAL(AL, 0x0:1)
unique_58300:1 = INT_AND(AL, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D29E` `CMP AL,0x6`

```text
CF = INT_LESS(AL, 0x6:1)
OF = INT_SBORROW(AL, 0x6:1)
unique_77500:1 = INT_SUB(AL, 0x6:1)
SF = INT_SLESS(unique_77500:1, 0x0:1)
ZF = INT_EQUAL(unique_77500:1, 0x0:1)
unique_58300:1 = INT_AND(unique_77500:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D2A0` `JNZ 0x14000d2b1`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000D2B1]:8, unique_24F00:1)
```

### `0x14000D2A2` `MOV R8D,0x1`

```text
R8 = COPY(0x1:8)
```

### `0x14000D2A8` `MOV dword ptr [0x14001a9dc],R8D`

```text
ram[0x14001A9DC]:4 = COPY(R8D)
```

### `0x14000D2AF` `JMP 0x14000d2b8`

```text
BRANCH(ram[0x14000D2B8]:8)
```

### `0x14000D2B1` `MOV R8D,dword ptr [0x14001a9dc]`

```text
R8D = COPY(ram[0x14001A9DC]:4)
R8 = INT_ZEXT(R8D)
```

### `0x14000D2B8` `XOR EAX,EAX`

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

### `0x14000D2BA` `TEST R8B,0x1`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D2700:1 = INT_AND(R8B, 0x1:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D2BE` `JZ 0x14000d2f5`

```text
CBRANCH(ram[0x14000D2F5]:8, ZF)
```

### `0x14000D2C0` `XOR ECX,ECX`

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

### `0x14000D2C2` `CPUID`

```text
unique_7C900:8 = COPY(0x0:8)
unique_7CA00:1 = INT_EQUAL(EAX, 0x0:4)
CBRANCH(0x21:4, unique_7CA00:1)
unique_7CB00:1 = INT_EQUAL(EAX, 0x1:4)
CBRANCH(0x21:4, unique_7CB00:1)
unique_7CC00:1 = INT_EQUAL(EAX, 0x2:4)
CBRANCH(0x21:4, unique_7CC00:1)
unique_7CD00:1 = INT_EQUAL(EAX, 0x3:4)
CBRANCH(0x21:4, unique_7CD00:1)
unique_7CE00:1 = INT_EQUAL(EAX, 0x4:4)
CBRANCH(0x21:4, unique_7CE00:1)
unique_7CF00:1 = INT_EQUAL(EAX, 0x5:4)
CBRANCH(0x21:4, unique_7CF00:1)
unique_7D000:1 = INT_EQUAL(EAX, 0x6:4)
CBRANCH(0x21:4, unique_7D000:1)
unique_7D100:1 = INT_EQUAL(EAX, 0x7:4)
CBRANCH(0x21:4, unique_7D100:1)
unique_7D200:1 = INT_EQUAL(EAX, 0x9:4)
CBRANCH(0x21:4, unique_7D200:1)
unique_7D300:1 = INT_EQUAL(EAX, 0xA:4)
CBRANCH(0x21:4, unique_7D300:1)
unique_7D400:1 = INT_EQUAL(EAX, 0xB:4)
CBRANCH(0x21:4, unique_7D400:1)
unique_7D500:1 = INT_EQUAL(EAX, 0xD:4)
CBRANCH(0x21:4, unique_7D500:1)
unique_7D600:1 = INT_EQUAL(EAX, 0xF:4)
CBRANCH(0x21:4, unique_7D600:1)
unique_7D700:1 = INT_EQUAL(EAX, 0x80000002:4)
CBRANCH(0x21:4, unique_7D700:1)
unique_7D800:1 = INT_EQUAL(EAX, 0x80000003:4)
CBRANCH(0x21:4, unique_7D800:1)
unique_7D900:1 = INT_EQUAL(EAX, 0x80000004:4)
CBRANCH(0x21:4, unique_7D900:1)
unique_7C900:8 = CALLOTHER(0x2D:4, EAX)
BRANCH(0x21:4)
unique_7C900:8 = CALLOTHER(0x2E:4, EAX)
BRANCH(0x1F:4)
unique_7C900:8 = CALLOTHER(0x2F:4, EAX)
BRANCH(0x1D:4)
unique_7C900:8 = CALLOTHER(0x30:4, EAX)
BRANCH(0x1B:4)
unique_7C900:8 = CALLOTHER(0x31:4, EAX)
BRANCH(0x19:4)
unique_7C900:8 = CALLOTHER(0x32:4, EAX)
BRANCH(0x17:4)
unique_7C900:8 = CALLOTHER(0x33:4, EAX)
BRANCH(0x15:4)
unique_7C900:8 = CALLOTHER(0x34:4, EAX)
BRANCH(0x13:4)
unique_7C900:8 = CALLOTHER(0x35:4, EAX)
BRANCH(0x11:4)
unique_7C900:8 = CALLOTHER(0x36:4, EAX)
BRANCH(0xF:4)
unique_7C900:8 = CALLOTHER(0x37:4, EAX)
BRANCH(0xD:4)
unique_7C900:8 = CALLOTHER(0x38:4, EAX)
BRANCH(0xB:4)
unique_7C900:8 = CALLOTHER(0x39:4, EAX)
BRANCH(0x9:4)
unique_7C900:8 = CALLOTHER(0x3A:4, EAX)
BRANCH(0x7:4)
unique_7C900:8 = CALLOTHER(0x3B:4, EAX)
BRANCH(0x5:4)
unique_7C900:8 = CALLOTHER(0x3C:4, EAX)
BRANCH(0x3:4)
unique_7C900:8 = CALLOTHER(0x3D:4, EAX)
BRANCH(0x1:4)
unique_7EB00:4 = LOAD(ram, unique_7C900:8)
RAX = INT_ZEXT(unique_7EB00:4)
unique_7ED00:8 = INT_ADD(unique_7C900:8, 0x4:8)
unique_7EE00:4 = LOAD(ram, unique_7ED00:8)
RBX = INT_ZEXT(unique_7EE00:4)
unique_7F000:8 = INT_ADD(unique_7C900:8, 0x8:8)
unique_7F100:4 = LOAD(ram, unique_7F000:8)
RDX = INT_ZEXT(unique_7F100:4)
unique_7F300:8 = INT_ADD(unique_7C900:8, 0xC:8)
unique_7F400:4 = LOAD(ram, unique_7F300:8)
RCX = INT_ZEXT(unique_7F400:4)
```

### `0x14000D2C4` `CMP EAX,0x7`

```text
unique_78B00:4 = COPY(EAX)
CF = INT_LESS(unique_78B00:4, 0x7:4)
OF = INT_SBORROW(unique_78B00:4, 0x7:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x7:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D2C7` `JL 0x14000d2f3`

```text
unique_25A00:1 = INT_NOTEQUAL(OF, SF)
CBRANCH(ram[0x14000D2F3]:8, unique_25A00:1)
```

### `0x14000D2C9` `XOR ECX,ECX`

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

### `0x14000D2CB` `MOV EAX,0x7`

```text
RAX = COPY(0x7:8)
```

### `0x14000D2D0` `CPUID`

```text
unique_7C900:8 = COPY(0x0:8)
unique_7CA00:1 = INT_EQUAL(EAX, 0x0:4)
CBRANCH(0x21:4, unique_7CA00:1)
unique_7CB00:1 = INT_EQUAL(EAX, 0x1:4)
CBRANCH(0x21:4, unique_7CB00:1)
unique_7CC00:1 = INT_EQUAL(EAX, 0x2:4)
CBRANCH(0x21:4, unique_7CC00:1)
unique_7CD00:1 = INT_EQUAL(EAX, 0x3:4)
CBRANCH(0x21:4, unique_7CD00:1)
unique_7CE00:1 = INT_EQUAL(EAX, 0x4:4)
CBRANCH(0x21:4, unique_7CE00:1)
unique_7CF00:1 = INT_EQUAL(EAX, 0x5:4)
CBRANCH(0x21:4, unique_7CF00:1)
unique_7D000:1 = INT_EQUAL(EAX, 0x6:4)
CBRANCH(0x21:4, unique_7D000:1)
unique_7D100:1 = INT_EQUAL(EAX, 0x7:4)
CBRANCH(0x21:4, unique_7D100:1)
unique_7D200:1 = INT_EQUAL(EAX, 0x9:4)
CBRANCH(0x21:4, unique_7D200:1)
unique_7D300:1 = INT_EQUAL(EAX, 0xA:4)
CBRANCH(0x21:4, unique_7D300:1)
unique_7D400:1 = INT_EQUAL(EAX, 0xB:4)
CBRANCH(0x21:4, unique_7D400:1)
unique_7D500:1 = INT_EQUAL(EAX, 0xD:4)
CBRANCH(0x21:4, unique_7D500:1)
unique_7D600:1 = INT_EQUAL(EAX, 0xF:4)
CBRANCH(0x21:4, unique_7D600:1)
unique_7D700:1 = INT_EQUAL(EAX, 0x80000002:4)
CBRANCH(0x21:4, unique_7D700:1)
unique_7D800:1 = INT_EQUAL(EAX, 0x80000003:4)
CBRANCH(0x21:4, unique_7D800:1)
unique_7D900:1 = INT_EQUAL(EAX, 0x80000004:4)
CBRANCH(0x21:4, unique_7D900:1)
unique_7C900:8 = CALLOTHER(0x2D:4, EAX)
BRANCH(0x21:4)
unique_7C900:8 = CALLOTHER(0x2E:4, EAX)
BRANCH(0x1F:4)
unique_7C900:8 = CALLOTHER(0x2F:4, EAX)
BRANCH(0x1D:4)
unique_7C900:8 = CALLOTHER(0x30:4, EAX)
BRANCH(0x1B:4)
unique_7C900:8 = CALLOTHER(0x31:4, EAX)
BRANCH(0x19:4)
unique_7C900:8 = CALLOTHER(0x32:4, EAX)
BRANCH(0x17:4)
unique_7C900:8 = CALLOTHER(0x33:4, EAX)
BRANCH(0x15:4)
unique_7C900:8 = CALLOTHER(0x34:4, EAX)
BRANCH(0x13:4)
unique_7C900:8 = CALLOTHER(0x35:4, EAX)
BRANCH(0x11:4)
unique_7C900:8 = CALLOTHER(0x36:4, EAX)
BRANCH(0xF:4)
unique_7C900:8 = CALLOTHER(0x37:4, EAX)
BRANCH(0xD:4)
unique_7C900:8 = CALLOTHER(0x38:4, EAX)
BRANCH(0xB:4)
unique_7C900:8 = CALLOTHER(0x39:4, EAX)
BRANCH(0x9:4)
unique_7C900:8 = CALLOTHER(0x3A:4, EAX)
BRANCH(0x7:4)
unique_7C900:8 = CALLOTHER(0x3B:4, EAX)
BRANCH(0x5:4)
unique_7C900:8 = CALLOTHER(0x3C:4, EAX)
BRANCH(0x3:4)
unique_7C900:8 = CALLOTHER(0x3D:4, EAX)
BRANCH(0x1:4)
unique_7EB00:4 = LOAD(ram, unique_7C900:8)
RAX = INT_ZEXT(unique_7EB00:4)
unique_7ED00:8 = INT_ADD(unique_7C900:8, 0x4:8)
unique_7EE00:4 = LOAD(ram, unique_7ED00:8)
RBX = INT_ZEXT(unique_7EE00:4)
unique_7F000:8 = INT_ADD(unique_7C900:8, 0x8:8)
unique_7F100:4 = LOAD(ram, unique_7F000:8)
RDX = INT_ZEXT(unique_7F100:4)
unique_7F300:8 = INT_ADD(unique_7C900:8, 0xC:8)
unique_7F400:4 = LOAD(ram, unique_7F300:8)
RCX = INT_ZEXT(unique_7F400:4)
```

### `0x14000D2D2` `XOR EAX,EAX`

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

### `0x14000D2D4` `TEST BL,0x20`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D2700:1 = INT_AND(BL, 0x20:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D2D7` `JZ 0x14000d2f5`

```text
CBRANCH(ram[0x14000D2F5]:8, ZF)
```

### `0x14000D2D9` `MOV dword ptr [0x14001a9dc],0x3`

```text
ram[0x14001A9DC]:4 = COPY(0x3:4)
```

### `0x14000D2E3` `MOV dword ptr [0x14001a9d8],0x3`

```text
ram[0x14001A9D8]:4 = COPY(0x3:4)
```

### `0x14000D2ED` `ADD RSP,0x10`

```text
CF = INT_CARRY(RSP, 0x10:8)
OF = INT_SCARRY(RSP, 0x10:8)
RSP = INT_ADD(RSP, 0x10:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D2F1` `POP RBX`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBX = COPY(unique_A7200:8)
```

### `0x14000D2F2` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x14000D2F3` `XOR EAX,EAX`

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

### `0x14000D2F5` `MOV dword ptr [0x14001a9d8],R8D`

```text
ram[0x14001A9D8]:4 = COPY(R8D)
```

### `0x14000D2FC` `ADD RSP,0x10`

```text
CF = INT_CARRY(RSP, 0x10:8)
OF = INT_SCARRY(RSP, 0x10:8)
RSP = INT_ADD(RSP, 0x10:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D300` `POP RBX`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBX = COPY(unique_A7200:8)
```

### `0x14000D301` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

No current types are assigned to this function.

## Decompiled C

```c
#include "functions/FUN_14000D250/FUN_14000D250.h"
#include "types/builtins.h"
#include "globals/data/_global/default.h"

namespace acrt {

/* WARNING: Removing unreachable block (ram,0x00014000d2d0) */
/* WARNING: Removing unreachable block (ram,0x00014000d2c2) */
/* WARNING: Removing unreachable block (ram,0x00014000d267) */

::undefined8 initialize_fma3(void)

{
  uint1 in_register_00000600;
  int8 iVar1;
  int4 *piVar2;
  undefined8 xVar3;

  __use_fma3_lib = 0;
  __fma3_is_available = 0;
  iVar1 = cpuid_Version_info(1);
  if ((*(uint4 *)(iVar1 + 0xc) & 0x18001000) == 0x18001000) {
    xVar3 = xinuse(0);
    if ((in_register_00000600 & (uint1)xVar3 & 6) == 6) {
      __use_fma3_lib = 1;
      __fma3_is_available = 1;
    }
    else {
      __use_fma3_lib = 0;
    }
  }
  if ((__use_fma3_lib != 0) && (piVar2 = (int4 *)cpuid_basic_info(0), 6 < *piVar2)) {
    iVar1 = cpuid_Extended_Feature_Enumeration_info(7);
    if ((*(uint4 *)(iVar1 + 4) & 0x20) != 0) {
      __fma3_is_available = 3;
      __use_fma3_lib = 3;
      return 0;
    }
  }
  return 0;
}
} // namespace acrt
```
