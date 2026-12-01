# Function `crt::mbstring::__mbsrtowcs_utf8` at `0x14000B878`

## Function information

- **Entry address:** `0x14000B878`
- **Name:** `crt::mbstring::__mbsrtowcs_utf8`
- **Namespace:** `crt::mbstring`
- **Signature:** `uint8 __cdecl __mbsrtowcs_utf8(wchar_t* param_1, int1** param_2, uint8 param_3, ::_Mbstatet* param_4, ::crt::cached_ptd_host_* param_5)`
- **Body ranges:** `0x14000B878-0x14000BA2C`
- **Body address count:** `437`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [crt__mbstring____mbrtoc32_utf8.md](crt__mbstring____mbrtoc32_utf8.md) — `crt::mbstring::__mbrtoc32_utf8` at `0x14000B670`

### Calling functions

- [write_double_translated_ansi_nolock.md](write_double_translated_ansi_nolock.md) — `write_double_translated_ansi_nolock` at `0x14000C50C`

</details>

## Low p-code

- **Original instructions:** `123`
- **P-code instructions (operations):** `589`

<details>
<summary>Expand low p-code</summary>

### `0x14000B878` `MOV qword ptr [RSP + 0x10],RBX`

```text
unique_9D00:8 = INT_ADD(0x10:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000B87D` `MOV qword ptr [RSP + 0x18],RBP`

```text
unique_9D00:8 = INT_ADD(0x18:8, RSP)
unique_D500:8 = COPY(RBP)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000B882` `MOV qword ptr [RSP + 0x20],RSI`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000B887` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000B888` `PUSH R12`

```text
unique_4F900:8 = COPY(R12)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000B88A` `PUSH R13`

```text
unique_4F900:8 = COPY(R13)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000B88C` `PUSH R14`

```text
unique_4F900:8 = COPY(R14)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000B88E` `PUSH R15`

```text
unique_4F900:8 = COPY(R15)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000B890` `SUB RSP,0x30`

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

### `0x14000B894` `MOV RDI,qword ptr [RDX]`

```text
unique_23E00:8 = LOAD(ram, RDX)
RDI = COPY(unique_23E00:8)
```

### `0x14000B897` `XOR R13D,R13D`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R13D = INT_XOR(R13D, R13D)
R13 = INT_ZEXT(R13D)
SF = INT_SLESS(R13D, 0x0:4)
ZF = INT_EQUAL(R13D, 0x0:4)
unique_58300:4 = INT_AND(R13D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B89A` `MOV R12,R9`

```text
R12 = COPY(R9)
```

### `0x14000B89D` `MOV RSI,R8`

```text
RSI = COPY(R8)
```

### `0x14000B8A0` `MOV R14,RDX`

```text
R14 = COPY(RDX)
```

### `0x14000B8A3` `MOV RBP,RCX`

```text
RBP = COPY(RCX)
```

### `0x14000B8A6` `TEST RCX,RCX`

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

### `0x14000B8A9` `JZ 0x14000b99a`

```text
CBRANCH(ram[0x14000B99A]:8, ZF)
```

### `0x14000B8AF` `MOV RBX,RCX`

```text
RBX = COPY(RCX)
```

### `0x14000B8B2` `TEST R8,R8`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(R8, R8)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B8B5` `JZ 0x14000b96e`

```text
CBRANCH(ram[0x14000B96E]:8, ZF)
```

### `0x14000B8BB` `MOV R15,qword ptr [RSP + 0x80]`

```text
unique_A600:8 = INT_ADD(0x80:8, RSP)
unique_23E00:8 = LOAD(ram, unique_A600:8)
R15 = COPY(unique_23E00:8)
```

### `0x14000B8C3` `CMP byte ptr [RDI],R13B`

```text
unique_23B00:1 = LOAD(ram, RDI)
unique_79100:1 = COPY(unique_23B00:1)
CF = INT_LESS(unique_79100:1, R13B)
OF = INT_SBORROW(unique_79100:1, R13B)
unique_79300:1 = INT_SUB(unique_79100:1, R13B)
SF = INT_SLESS(unique_79300:1, 0x0:1)
ZF = INT_EQUAL(unique_79300:1, 0x0:1)
unique_58300:1 = INT_AND(unique_79300:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B8C6` `JNZ 0x14000b8d0`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000B8D0]:8, unique_24F00:1)
```

### `0x14000B8C8` `MOV R8D,0x1`

```text
R8 = COPY(0x1:8)
```

### `0x14000B8CE` `JMP 0x14000b8ed`

```text
BRANCH(ram[0x14000B8ED]:8)
```

### `0x14000B8D0` `CMP byte ptr [RDI + 0x1],R13B`

```text
unique_8F00:8 = INT_ADD(RDI, 0x1:8)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
unique_79100:1 = COPY(unique_23B00:1)
CF = INT_LESS(unique_79100:1, R13B)
OF = INT_SBORROW(unique_79100:1, R13B)
unique_79300:1 = INT_SUB(unique_79100:1, R13B)
SF = INT_SLESS(unique_79300:1, 0x0:1)
ZF = INT_EQUAL(unique_79300:1, 0x0:1)
unique_58300:1 = INT_AND(unique_79300:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B8D4` `JNZ 0x14000b8de`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000B8DE]:8, unique_24F00:1)
```

### `0x14000B8D6` `MOV R8D,0x2`

```text
R8 = COPY(0x2:8)
```

### `0x14000B8DC` `JMP 0x14000b8ed`

```text
BRANCH(ram[0x14000B8ED]:8)
```

### `0x14000B8DE` `MOV AL,byte ptr [RDI + 0x2]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x2:8)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
AL = COPY(unique_23B00:1)
```

### `0x14000B8E1` `NEG AL`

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

### `0x14000B8E3` `SBB R8,R8`

```text
unique_57700:8 = INT_ZEXT(CF)
CF = INT_LESS(R8, R8)
OF = INT_SBORROW(R8, R8)
unique_57B00:8 = INT_SUB(R8, R8)
unique_57C00:1 = INT_LESS(unique_57B00:8, unique_57700:8)
CF = BOOL_OR(CF, unique_57C00:1)
unique_57E00:1 = INT_SBORROW(unique_57B00:8, unique_57700:8)
OF = BOOL_XOR(OF, unique_57E00:1)
R8 = INT_SUB(unique_57B00:8, unique_57700:8)
SF = INT_SLESS(R8, 0x0:8)
ZF = INT_EQUAL(R8, 0x0:8)
unique_58300:8 = INT_AND(R8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B8E6` `NEG R8`

```text
CF = INT_NOTEQUAL(R8, 0x0:8)
OF = INT_SBORROW(0x0:8, R8)
R8 = INT_2COMP(R8)
SF = INT_SLESS(R8, 0x0:8)
ZF = INT_EQUAL(R8, 0x0:8)
unique_58300:8 = INT_AND(R8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B8E9` `ADD R8,0x3`

```text
CF = INT_CARRY(R8, 0x3:8)
OF = INT_SCARRY(R8, 0x3:8)
R8 = INT_ADD(R8, 0x3:8)
SF = INT_SLESS(R8, 0x0:8)
ZF = INT_EQUAL(R8, 0x0:8)
unique_58300:8 = INT_AND(R8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B8ED` `MOV R9,R12`

```text
R9 = COPY(R12)
```

### `0x14000B8F0` `MOV dword ptr [RSP + 0x60],R13D`

```text
unique_9D00:8 = INT_ADD(0x60:8, RSP)
unique_D400:4 = COPY(R13D)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x14000B8F5` `MOV RDX,RDI`

```text
RDX = COPY(RDI)
```

### `0x14000B8F8` `MOV qword ptr [RSP + 0x20],R15`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(R15)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000B8FD` `LEA RCX,[RSP + 0x60]`

```text
unique_9D00:8 = INT_ADD(0x60:8, RSP)
RCX = COPY(unique_9D00:8)
```

### `0x14000B902` `CALL 0x14000b670`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000B907:8)
CALL(ram[0x14000B670]:8)
```

### `0x14000B907` `MOV RDX,RAX`

```text
RDX = COPY(RAX)
```

### `0x14000B90A` `CMP RAX,-0x1`

```text
unique_78E00:8 = COPY(RAX)
CF = INT_LESS(unique_78E00:8, 0xFFFFFFFFFFFFFFFF:8)
OF = INT_SBORROW(unique_78E00:8, 0xFFFFFFFFFFFFFFFF:8)
unique_79000:8 = INT_SUB(unique_78E00:8, 0xFFFFFFFFFFFFFFFF:8)
SF = INT_SLESS(unique_79000:8, 0x0:8)
ZF = INT_EQUAL(unique_79000:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79000:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B90E` `JZ 0x14000b988`

```text
CBRANCH(ram[0x14000B988]:8, ZF)
```

### `0x14000B910` `TEST RAX,RAX`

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

### `0x14000B913` `JZ 0x14000b97f`

```text
CBRANCH(ram[0x14000B97F]:8, ZF)
```

### `0x14000B915` `MOV ECX,dword ptr [RSP + 0x60]`

```text
unique_9D00:8 = INT_ADD(0x60:8, RSP)
unique_23D00:4 = LOAD(ram, unique_9D00:8)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x14000B919` `CMP ECX,0xffff`

```text
unique_78200:4 = COPY(ECX)
CF = INT_LESS(unique_78200:4, 0xFFFF:4)
OF = INT_SBORROW(unique_78200:4, 0xFFFF:4)
unique_78400:4 = INT_SUB(unique_78200:4, 0xFFFF:4)
SF = INT_SLESS(unique_78400:4, 0x0:4)
ZF = INT_EQUAL(unique_78400:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B91F` `JBE 0x14000b95a`

```text
unique_25100:1 = BOOL_OR(CF, ZF)
CBRANCH(ram[0x14000B95A]:8, unique_25100:1)
```

### `0x14000B921` `CMP RSI,0x1`

```text
unique_78E00:8 = COPY(RSI)
CF = INT_LESS(unique_78E00:8, 0x1:8)
OF = INT_SBORROW(unique_78E00:8, 0x1:8)
unique_79000:8 = INT_SUB(unique_78E00:8, 0x1:8)
SF = INT_SLESS(unique_79000:8, 0x0:8)
ZF = INT_EQUAL(unique_79000:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79000:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B925` `JBE 0x14000b96e`

```text
unique_25100:1 = BOOL_OR(CF, ZF)
CBRANCH(ram[0x14000B96E]:8, unique_25100:1)
```

### `0x14000B927` `ADD ECX,0xffff0000`

```text
CF = INT_CARRY(ECX, 0xFFFF0000:4)
OF = INT_SCARRY(ECX, 0xFFFF0000:4)
ECX = INT_ADD(ECX, 0xFFFF0000:4)
RCX = INT_ZEXT(ECX)
SF = INT_SLESS(ECX, 0x0:4)
ZF = INT_EQUAL(ECX, 0x0:4)
unique_58300:4 = INT_AND(ECX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B92D` `MOV R8D,0xd800`

```text
R8 = COPY(0xD800:8)
```

### `0x14000B933` `MOV EAX,ECX`

```text
EAX = COPY(ECX)
RAX = INT_ZEXT(EAX)
```

### `0x14000B935` `MOV dword ptr [RSP + 0x60],ECX`

```text
unique_9D00:8 = INT_ADD(0x60:8, RSP)
unique_D400:4 = COPY(ECX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x14000B939` `SHR EAX,0xa`

```text
unique_CEC00:4 = INT_AND(0xA:4, 0x1F:4)
unique_CED00:4 = COPY(EAX)
EAX = INT_RIGHT(EAX, unique_CEC00:4)
RAX = INT_ZEXT(EAX)
unique_5BE00:1 = INT_EQUAL(unique_CEC00:4, 0x0:4)
unique_5BF00:4 = INT_SUB(unique_CEC00:4, 0x1:4)
unique_5C000:4 = INT_RIGHT(unique_CED00:4, unique_5BF00:4)
unique_5C100:4 = INT_AND(unique_5C000:4, 0x1:4)
unique_5C200:1 = INT_NOTEQUAL(unique_5C100:4, 0x0:4)
unique_0:1 = COPY(unique_5BE00:1)
unique_100:1 = INT_MULT(unique_0:1, CF)
unique_200:1 = BOOL_NEGATE(unique_5BE00:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5C200:1)
CF = INT_OR(unique_100:1, unique_400:1)
unique_5C300:1 = INT_EQUAL(unique_CEC00:4, 0x1:4)
unique_5C400:1 = INT_SLESS(unique_CED00:4, 0x0:4)
unique_0:1 = COPY(unique_5C300:1)
unique_100:1 = INT_MULT(unique_0:1, 0x0:1)
unique_200:1 = BOOL_NEGATE(unique_5C300:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5C400:1)
OF = INT_OR(unique_100:1, unique_400:1)
unique_58800:1 = INT_NOTEQUAL(unique_CEC00:4, 0x0:4)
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

### `0x14000B93C` `DEC RSI`

```text
OF = INT_SBORROW(RSI, 0x1:8)
RSI = INT_SUB(RSI, 0x1:8)
SF = INT_SLESS(RSI, 0x0:8)
ZF = INT_EQUAL(RSI, 0x0:8)
unique_58300:8 = INT_AND(RSI, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B93F` `OR AX,R8W`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
AX = INT_OR(AX, R8W)
SF = INT_SLESS(AX, 0x0:2)
ZF = INT_EQUAL(AX, 0x0:2)
unique_58300:2 = INT_AND(AX, 0xFF:2)
unique_58400:1 = POPCOUNT(unique_58300:2)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B943` `MOV word ptr [RBX],AX`

```text
unique_D300:2 = COPY(AX)
STORE(ram, RBX, unique_D300:2)
```

### `0x14000B946` `MOV EAX,0x3ff`

```text
RAX = COPY(0x3FF:8)
```

### `0x14000B94B` `AND CX,AX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
CX = INT_AND(CX, AX)
SF = INT_SLESS(CX, 0x0:2)
ZF = INT_EQUAL(CX, 0x0:2)
unique_58300:2 = INT_AND(CX, 0xFF:2)
unique_58400:1 = POPCOUNT(unique_58300:2)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B94E` `ADD RBX,0x2`

```text
CF = INT_CARRY(RBX, 0x2:8)
OF = INT_SCARRY(RBX, 0x2:8)
RBX = INT_ADD(RBX, 0x2:8)
SF = INT_SLESS(RBX, 0x0:8)
ZF = INT_EQUAL(RBX, 0x0:8)
unique_58300:8 = INT_AND(RBX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B952` `MOV EAX,0xdc00`

```text
RAX = COPY(0xDC00:8)
```

### `0x14000B957` `OR CX,AX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
CX = INT_OR(CX, AX)
SF = INT_SLESS(CX, 0x0:2)
ZF = INT_EQUAL(CX, 0x0:2)
unique_58300:2 = INT_AND(CX, 0xFF:2)
unique_58400:1 = POPCOUNT(unique_58300:2)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B95A` `MOV word ptr [RBX],CX`

```text
unique_D300:2 = COPY(CX)
STORE(ram, RBX, unique_D300:2)
```

### `0x14000B95D` `ADD RDI,RDX`

```text
CF = INT_CARRY(RDI, RDX)
OF = INT_SCARRY(RDI, RDX)
RDI = INT_ADD(RDI, RDX)
SF = INT_SLESS(RDI, 0x0:8)
ZF = INT_EQUAL(RDI, 0x0:8)
unique_58300:8 = INT_AND(RDI, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B960` `ADD RBX,0x2`

```text
CF = INT_CARRY(RBX, 0x2:8)
OF = INT_SCARRY(RBX, 0x2:8)
RBX = INT_ADD(RBX, 0x2:8)
SF = INT_SLESS(RBX, 0x0:8)
ZF = INT_EQUAL(RBX, 0x0:8)
unique_58300:8 = INT_AND(RBX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B964` `SUB RSI,0x1`

```text
CF = INT_LESS(RSI, 0x1:8)
OF = INT_SBORROW(RSI, 0x1:8)
RSI = INT_SUB(RSI, 0x1:8)
SF = INT_SLESS(RSI, 0x0:8)
ZF = INT_EQUAL(RSI, 0x0:8)
unique_58300:8 = INT_AND(RSI, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B968` `JNZ 0x14000b8c3`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000B8C3]:8, unique_24F00:1)
```

### `0x14000B96E` `SUB RBX,RBP`

```text
CF = INT_LESS(RBX, RBP)
OF = INT_SBORROW(RBX, RBP)
RBX = INT_SUB(RBX, RBP)
SF = INT_SLESS(RBX, 0x0:8)
ZF = INT_EQUAL(RBX, 0x0:8)
unique_58300:8 = INT_AND(RBX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B971` `MOV qword ptr [R14],RDI`

```text
unique_D500:8 = COPY(RDI)
STORE(ram, R14, unique_D500:8)
```

### `0x14000B974` `SAR RBX,0x1`

```text
unique_C3200:8 = INT_AND(RBX, 0x1:8)
CF = INT_NOTEQUAL(unique_C3200:8, 0x0:8)
OF = COPY(0x0:1)
RBX = INT_SRIGHT(RBX, 0x1:4)
SF = INT_SLESS(RBX, 0x0:8)
ZF = INT_EQUAL(RBX, 0x0:8)
unique_58300:8 = INT_AND(RBX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B977` `MOV RAX,RBX`

```text
RAX = COPY(RBX)
```

### `0x14000B97A` `JMP 0x14000ba10`

```text
BRANCH(ram[0x14000BA10]:8)
```

### `0x14000B97F` `MOV RDI,R13`

```text
RDI = COPY(R13)
```

### `0x14000B982` `MOV word ptr [RBX],R13W`

```text
unique_D300:2 = COPY(R13W)
STORE(ram, RBX, unique_D300:2)
```

### `0x14000B986` `JMP 0x14000b96e`

```text
BRANCH(ram[0x14000B96E]:8)
```

### `0x14000B988` `MOV qword ptr [R14],RDI`

```text
unique_D500:8 = COPY(RDI)
STORE(ram, R14, unique_D500:8)
```

### `0x14000B98B` `MOV byte ptr [R15 + 0x30],0x1`

```text
unique_8F00:8 = INT_ADD(R15, 0x30:8)
unique_D200:1 = COPY(0x1:1)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x14000B990` `MOV dword ptr [R15 + 0x2c],0x2a`

```text
unique_8F00:8 = INT_ADD(R15, 0x2C:8)
unique_D400:4 = COPY(0x2A:4)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000B998` `JMP 0x14000ba0c`

```text
BRANCH(ram[0x14000BA0C]:8)
```

### `0x14000B99A` `MOV RSI,qword ptr [RSP + 0x80]`

```text
unique_A600:8 = INT_ADD(0x80:8, RSP)
unique_23E00:8 = LOAD(ram, unique_A600:8)
RSI = COPY(unique_23E00:8)
```

### `0x14000B9A2` `MOV RBX,R13`

```text
RBX = COPY(R13)
```

### `0x14000B9A5` `CMP byte ptr [RDI],R13B`

```text
unique_23B00:1 = LOAD(ram, RDI)
unique_79100:1 = COPY(unique_23B00:1)
CF = INT_LESS(unique_79100:1, R13B)
OF = INT_SBORROW(unique_79100:1, R13B)
unique_79300:1 = INT_SUB(unique_79100:1, R13B)
SF = INT_SLESS(unique_79300:1, 0x0:1)
ZF = INT_EQUAL(unique_79300:1, 0x0:1)
unique_58300:1 = INT_AND(unique_79300:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B9A8` `JNZ 0x14000b9b2`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000B9B2]:8, unique_24F00:1)
```

### `0x14000B9AA` `MOV R8D,0x1`

```text
R8 = COPY(0x1:8)
```

### `0x14000B9B0` `JMP 0x14000b9cf`

```text
BRANCH(ram[0x14000B9CF]:8)
```

### `0x14000B9B2` `CMP byte ptr [RDI + 0x1],R13B`

```text
unique_8F00:8 = INT_ADD(RDI, 0x1:8)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
unique_79100:1 = COPY(unique_23B00:1)
CF = INT_LESS(unique_79100:1, R13B)
OF = INT_SBORROW(unique_79100:1, R13B)
unique_79300:1 = INT_SUB(unique_79100:1, R13B)
SF = INT_SLESS(unique_79300:1, 0x0:1)
ZF = INT_EQUAL(unique_79300:1, 0x0:1)
unique_58300:1 = INT_AND(unique_79300:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B9B6` `JNZ 0x14000b9c0`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000B9C0]:8, unique_24F00:1)
```

### `0x14000B9B8` `MOV R8D,0x2`

```text
R8 = COPY(0x2:8)
```

### `0x14000B9BE` `JMP 0x14000b9cf`

```text
BRANCH(ram[0x14000B9CF]:8)
```

### `0x14000B9C0` `MOV AL,byte ptr [RDI + 0x2]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x2:8)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
AL = COPY(unique_23B00:1)
```

### `0x14000B9C3` `NEG AL`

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

### `0x14000B9C5` `SBB R8,R8`

```text
unique_57700:8 = INT_ZEXT(CF)
CF = INT_LESS(R8, R8)
OF = INT_SBORROW(R8, R8)
unique_57B00:8 = INT_SUB(R8, R8)
unique_57C00:1 = INT_LESS(unique_57B00:8, unique_57700:8)
CF = BOOL_OR(CF, unique_57C00:1)
unique_57E00:1 = INT_SBORROW(unique_57B00:8, unique_57700:8)
OF = BOOL_XOR(OF, unique_57E00:1)
R8 = INT_SUB(unique_57B00:8, unique_57700:8)
SF = INT_SLESS(R8, 0x0:8)
ZF = INT_EQUAL(R8, 0x0:8)
unique_58300:8 = INT_AND(R8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B9C8` `NEG R8`

```text
CF = INT_NOTEQUAL(R8, 0x0:8)
OF = INT_SBORROW(0x0:8, R8)
R8 = INT_2COMP(R8)
SF = INT_SLESS(R8, 0x0:8)
ZF = INT_EQUAL(R8, 0x0:8)
unique_58300:8 = INT_AND(R8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B9CB` `ADD R8,0x3`

```text
CF = INT_CARRY(R8, 0x3:8)
OF = INT_SCARRY(R8, 0x3:8)
R8 = INT_ADD(R8, 0x3:8)
SF = INT_SLESS(R8, 0x0:8)
ZF = INT_EQUAL(R8, 0x0:8)
unique_58300:8 = INT_AND(R8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B9CF` `MOV R9,R12`

```text
R9 = COPY(R12)
```

### `0x14000B9D2` `MOV qword ptr [RSP + 0x20],RSI`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000B9D7` `MOV RDX,RDI`

```text
RDX = COPY(RDI)
```

### `0x14000B9DA` `XOR ECX,ECX`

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

### `0x14000B9DC` `CALL 0x14000b670`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000B9E1:8)
CALL(ram[0x14000B670]:8)
```

### `0x14000B9E1` `CMP RAX,-0x1`

```text
unique_78E00:8 = COPY(RAX)
CF = INT_LESS(unique_78E00:8, 0xFFFFFFFFFFFFFFFF:8)
OF = INT_SBORROW(unique_78E00:8, 0xFFFFFFFFFFFFFFFF:8)
unique_79000:8 = INT_SUB(unique_78E00:8, 0xFFFFFFFFFFFFFFFF:8)
SF = INT_SLESS(unique_79000:8, 0x0:8)
ZF = INT_EQUAL(unique_79000:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79000:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B9E5` `JZ 0x14000ba01`

```text
CBRANCH(ram[0x14000BA01]:8, ZF)
```

### `0x14000B9E7` `TEST RAX,RAX`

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

### `0x14000B9EA` `JZ 0x14000b977`

```text
CBRANCH(ram[0x14000B977]:8, ZF)
```

### `0x14000B9EC` `LEA RCX,[RBX + 0x1]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x1:8)
RCX = COPY(unique_8F00:8)
```

### `0x14000B9F0` `ADD RDI,RAX`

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

### `0x14000B9F3` `CMP RAX,0x4`

```text
unique_78E00:8 = COPY(RAX)
CF = INT_LESS(unique_78E00:8, 0x4:8)
OF = INT_SBORROW(unique_78E00:8, 0x4:8)
unique_79000:8 = INT_SUB(unique_78E00:8, 0x4:8)
SF = INT_SLESS(unique_79000:8, 0x0:8)
ZF = INT_EQUAL(unique_79000:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79000:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B9F7` `CMOVNZ RCX,RBX`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
unique_77200:8 = COPY(RBX)
unique_77300:1 = BOOL_NEGATE(unique_24F00:1)
CBRANCH(ram[0x14000B9FB]:8, unique_77300:1)
RCX = COPY(unique_77200:8)
```

### `0x14000B9FB` `LEA RBX,[RCX + 0x1]`

```text
unique_8F00:8 = INT_ADD(RCX, 0x1:8)
RBX = COPY(unique_8F00:8)
```

### `0x14000B9FF` `JMP 0x14000b9a5`

```text
BRANCH(ram[0x14000B9A5]:8)
```

### `0x14000BA01` `MOV byte ptr [RSI + 0x30],0x1`

```text
unique_8F00:8 = INT_ADD(RSI, 0x30:8)
unique_D200:1 = COPY(0x1:1)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x14000BA05` `MOV dword ptr [RSI + 0x2c],0x2a`

```text
unique_8F00:8 = INT_ADD(RSI, 0x2C:8)
unique_D400:4 = COPY(0x2A:4)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000BA0C` `OR RAX,-0x1`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
RAX = INT_OR(RAX, 0xFFFFFFFFFFFFFFFF:8)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000BA10` `MOV RBX,qword ptr [RSP + 0x68]`

```text
unique_9D00:8 = INT_ADD(0x68:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x14000BA15` `MOV RBP,qword ptr [RSP + 0x70]`

```text
unique_9D00:8 = INT_ADD(0x70:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBP = COPY(unique_23E00:8)
```

### `0x14000BA1A` `MOV RSI,qword ptr [RSP + 0x78]`

```text
unique_9D00:8 = INT_ADD(0x78:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RSI = COPY(unique_23E00:8)
```

### `0x14000BA1F` `ADD RSP,0x30`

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

### `0x14000BA23` `POP R15`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R15 = COPY(unique_A7200:8)
```

### `0x14000BA25` `POP R14`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R14 = COPY(unique_A7200:8)
```

### `0x14000BA27` `POP R13`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R13 = COPY(unique_A7200:8)
```

### `0x14000BA29` `POP R12`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R12 = COPY(unique_A7200:8)
```

### `0x14000BA2B` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x14000BA2C` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_4` | `PdbFunctionType_10892` |
| Parameter `param_5` | `PdbFunctionType_4266` |
| Parameter `param_2` | `PdbFunctionType_7459` |
| Parameter `param_1` | `PdbSimplePointer_10` |
| Parameter `param_3`<br>Return type | [`uint8`](types/uint8.md) |

## Decompiled C

```c
#include "functions/FUN_14000B878/FUN_14000B878.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"
#include "types/pdb/crt/crt.h"
#include "functions/FUN_14000B670/FUN_14000B670.h"

namespace crt {
namespace mbstring {

uint8 __cdecl __mbsrtowcs_utf8(wchar_t* param_1, int1** param_2, uint8 param_3, ::_Mbstatet* param_4, ::crt::cached_ptd_host_* param_5)

{
  uint8 uVar1;
  uint2 *puVar2;
  int1* piVar3;
  uint8 uVar4;
  uint8 uVar5;
  char32_t local_res8 [2];

  piVar3 = *param_2;
  puVar2 = static_cast<uint2 *>(static_cast<void *>(param_1));
  if (param_1 == 0) {
    uVar4 = 0;
    while( true ) {
      if (*piVar3 == 0) {
        uVar5 = 1;
      }
      else if (piVar3[1] == 0) {
        uVar5 = 2;
      }
      else {
        uVar5 = (uint8)(piVar3[2] != 0) + 3;
      }
      uVar5 = crt::mbstring::__mbrtoc32_utf8(static_cast<char32_t*>(nullptr),piVar3,uVar5,param_4,param_5);
      if (uVar5 == 0xffffffffffffffff) {
        (param_5->_current_errno)._valid = true;
        (param_5->_current_errno)._value = 0x2a;
        return 0xffffffffffffffff;
      }
      if (uVar5 == 0) break;
      piVar3 = piVar3 + uVar5;
      uVar1 = uVar4 + 1;
      if (uVar5 != 4) {
        uVar1 = uVar4;
      }
      uVar4 = uVar1 + 1;
    }
  }
  else {
    for (; param_3 != 0; param_3 = param_3 - 1) {
      if (*piVar3 == 0) {
        uVar4 = 1;
      }
      else if (piVar3[1] == 0) {
        uVar4 = 2;
      }
      else {
        uVar4 = (uint8)(piVar3[2] != 0) + 3;
      }
      local_res8[0] = 0;
      uVar4 = crt::mbstring::__mbrtoc32_utf8(local_res8,piVar3,uVar4,param_4,param_5);
      if (uVar4 == 0xffffffffffffffff) {
        *param_2 = piVar3;
        (param_5->_current_errno)._valid = true;
        (param_5->_current_errno)._value = 0x2a;
        return 0xffffffffffffffff;
      }
      if (uVar4 == 0) {
        piVar3 = 0;
        *puVar2 = 0;
        break;
      }
      if (0xffff < local_res8[0]) {
        if (param_3 < 2) break;
        param_3 = param_3 - 1;
        *puVar2 = (uint2)(local_res8[0] - 0x10000 >> 10) | 0xd800;
        puVar2 = puVar2 + 1;
        local_res8[0] = (char32_t)((uint2)(local_res8[0] - 0x10000) & 0x3ff | 0xdc00);
      }
      *puVar2 = (uint2)local_res8[0];
      piVar3 = piVar3 + uVar4;
      puVar2 = puVar2 + 1;
    }
    *param_2 = piVar3;
    uVar4 = (int8)puVar2 - (int8)param_1 >> 1;
  }
  return uVar4;
}
} // namespace mbstring
} // namespace crt
```
