# Function `acrt::WideCharToMultiByte` at `0x140005B68`

## Function information

- **Entry address:** `0x140005B68`
- **Name:** `acrt::WideCharToMultiByte`
- **Namespace:** `acrt`
- **Signature:** `int4 __cdecl WideCharToMultiByte(uint4 param_1, uint4 param_2, wchar_t* param_3, int4 param_4, int1* param_5, int4 param_6, int1* param_7, int4* param_8)`
- **Body ranges:** `0x140005B68-0x140005C45`
- **Body address count:** `222`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `0`
- **Calling functions:** `3`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- None

### Calling functions

- [acrt__LCMapStringA_stat.md](acrt__LCMapStringA_stat.md) — `acrt::LCMapStringA_stat` at `0x1400055C4`
- [write_double_translated_ansi_nolock.md](write_double_translated_ansi_nolock.md) — `write_double_translated_ansi_nolock` at `0x14000C50C`
- [write_text_utf8_nolock.md](write_text_utf8_nolock.md) — `write_text_utf8_nolock` at `0x14000CBC4`

</details>

## Low p-code

- **Original instructions:** `73`
- **P-code instructions (operations):** `324`

<details>
<summary>Expand low p-code</summary>

### `0x140005B68` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140005B6D` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140005B6E` `LEA EAX,[RCX + -0xfde8]`

```text
unique_9100:8 = INT_ADD(RCX, 0xFFFFFFFFFFFF0218:8)
EAX = SUBPIECE(unique_9100:8, 0x0:4)
RAX = INT_ZEXT(EAX)
```

### `0x140005B74` `MOV R11D,R9D`

```text
R11D = COPY(R9D)
R11 = INT_ZEXT(R11D)
```

### `0x140005B77` `CMP EAX,0x1`

```text
unique_78B00:4 = COPY(EAX)
CF = INT_LESS(unique_78B00:4, 0x1:4)
OF = INT_SBORROW(unique_78B00:4, 0x1:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x1:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005B7A` `MOV RBX,R8`

```text
RBX = COPY(R8)
```

### `0x140005B7D` `MOV EAX,0xdeac`

```text
RAX = COPY(0xDEAC:8)
```

### `0x140005B82` `SETBE R10B`

```text
unique_25100:1 = BOOL_OR(CF, ZF)
R10B = COPY(unique_25100:1)
```

### `0x140005B86` `XOR EDI,EDI`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EDI = INT_XOR(EDI, EDI)
RDI = INT_ZEXT(EDI)
SF = INT_SLESS(EDI, 0x0:4)
ZF = INT_EQUAL(EDI, 0x0:4)
unique_58300:4 = INT_AND(EDI, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005B88` `CMP ECX,EAX`

```text
unique_7A300:4 = COPY(EAX)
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

### `0x140005B8A` `JA 0x140005bcd`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x140005BCD]:8, unique_25400:1)
```

### `0x140005B8C` `JZ 0x140005c06`

```text
CBRANCH(ram[0x140005C06]:8, ZF)
```

### `0x140005B8E` `MOV EAX,0xc433`

```text
RAX = COPY(0xC433:8)
```

### `0x140005B93` `CMP ECX,EAX`

```text
unique_7A300:4 = COPY(EAX)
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

### `0x140005B95` `JA 0x140005bb6`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x140005BB6]:8, unique_25400:1)
```

### `0x140005B97` `JZ 0x140005c06`

```text
CBRANCH(ram[0x140005C06]:8, ZF)
```

### `0x140005B99` `MOV EAX,ECX`

```text
EAX = COPY(ECX)
RAX = INT_ZEXT(EAX)
```

### `0x140005B9B` `SUB EAX,0x2a`

```text
CF = INT_LESS(EAX, 0x2A:4)
OF = INT_SBORROW(EAX, 0x2A:4)
EAX = INT_SUB(EAX, 0x2A:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005B9E` `JZ 0x140005c06`

```text
CBRANCH(ram[0x140005C06]:8, ZF)
```

### `0x140005BA0` `SUB EAX,0xc402`

```text
CF = INT_LESS(EAX, 0xC402:4)
OF = INT_SBORROW(EAX, 0xC402:4)
EAX = INT_SUB(EAX, 0xC402:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005BA5` `JZ 0x140005c06`

```text
CBRANCH(ram[0x140005C06]:8, ZF)
```

### `0x140005BA7` `SUB EAX,0x1`

```text
CF = INT_LESS(EAX, 0x1:4)
OF = INT_SBORROW(EAX, 0x1:4)
EAX = INT_SUB(EAX, 0x1:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005BAA` `JZ 0x140005c06`

```text
CBRANCH(ram[0x140005C06]:8, ZF)
```

### `0x140005BAC` `SUB EAX,0x1`

```text
CF = INT_LESS(EAX, 0x1:4)
OF = INT_SBORROW(EAX, 0x1:4)
EAX = INT_SUB(EAX, 0x1:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005BAF` `JZ 0x140005c06`

```text
CBRANCH(ram[0x140005C06]:8, ZF)
```

### `0x140005BB1` `CMP EAX,0x3`

```text
unique_78B00:4 = COPY(EAX)
CF = INT_LESS(unique_78B00:4, 0x3:4)
OF = INT_SBORROW(unique_78B00:4, 0x3:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x3:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005BB4` `JMP 0x140005bfe`

```text
BRANCH(ram[0x140005BFE]:8)
```

### `0x140005BB6` `MOV EAX,ECX`

```text
EAX = COPY(ECX)
RAX = INT_ZEXT(EAX)
```

### `0x140005BB8` `SUB EAX,0xc435`

```text
CF = INT_LESS(EAX, 0xC435:4)
OF = INT_SBORROW(EAX, 0xC435:4)
EAX = INT_SUB(EAX, 0xC435:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005BBD` `JZ 0x140005c06`

```text
CBRANCH(ram[0x140005C06]:8, ZF)
```

### `0x140005BBF` `SUB EAX,0x1263`

```text
CF = INT_LESS(EAX, 0x1263:4)
OF = INT_SBORROW(EAX, 0x1263:4)
EAX = INT_SUB(EAX, 0x1263:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005BC4` `JZ 0x140005c06`

```text
CBRANCH(ram[0x140005C06]:8, ZF)
```

### `0x140005BC6` `SUB EAX,0x812`

```text
CF = INT_LESS(EAX, 0x812:4)
OF = INT_SBORROW(EAX, 0x812:4)
EAX = INT_SUB(EAX, 0x812:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005BCB` `JMP 0x140005bf9`

```text
BRANCH(ram[0x140005BF9]:8)
```

### `0x140005BCD` `MOV EAX,ECX`

```text
EAX = COPY(ECX)
RAX = INT_ZEXT(EAX)
```

### `0x140005BCF` `SUB EAX,0xdead`

```text
CF = INT_LESS(EAX, 0xDEAD:4)
OF = INT_SBORROW(EAX, 0xDEAD:4)
EAX = INT_SUB(EAX, 0xDEAD:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005BD4` `JZ 0x140005c06`

```text
CBRANCH(ram[0x140005C06]:8, ZF)
```

### `0x140005BD6` `SUB EAX,0x1`

```text
CF = INT_LESS(EAX, 0x1:4)
OF = INT_SBORROW(EAX, 0x1:4)
EAX = INT_SUB(EAX, 0x1:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005BD9` `JZ 0x140005c06`

```text
CBRANCH(ram[0x140005C06]:8, ZF)
```

### `0x140005BDB` `SUB EAX,0x1`

```text
CF = INT_LESS(EAX, 0x1:4)
OF = INT_SBORROW(EAX, 0x1:4)
EAX = INT_SUB(EAX, 0x1:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005BDE` `JZ 0x140005c06`

```text
CBRANCH(ram[0x140005C06]:8, ZF)
```

### `0x140005BE0` `SUB EAX,0x1`

```text
CF = INT_LESS(EAX, 0x1:4)
OF = INT_SBORROW(EAX, 0x1:4)
EAX = INT_SUB(EAX, 0x1:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005BE3` `JZ 0x140005c06`

```text
CBRANCH(ram[0x140005C06]:8, ZF)
```

### `0x140005BE5` `SUB EAX,0x1`

```text
CF = INT_LESS(EAX, 0x1:4)
OF = INT_SBORROW(EAX, 0x1:4)
EAX = INT_SUB(EAX, 0x1:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005BE8` `JZ 0x140005c06`

```text
CBRANCH(ram[0x140005C06]:8, ZF)
```

### `0x140005BEA` `SUB EAX,0x1`

```text
CF = INT_LESS(EAX, 0x1:4)
OF = INT_SBORROW(EAX, 0x1:4)
EAX = INT_SUB(EAX, 0x1:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005BED` `JZ 0x140005c06`

```text
CBRANCH(ram[0x140005C06]:8, ZF)
```

### `0x140005BEF` `SUB EAX,0x1`

```text
CF = INT_LESS(EAX, 0x1:4)
OF = INT_SBORROW(EAX, 0x1:4)
EAX = INT_SUB(EAX, 0x1:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005BF2` `JZ 0x140005c06`

```text
CBRANCH(ram[0x140005C06]:8, ZF)
```

### `0x140005BF4` `SUB EAX,0x1f35`

```text
CF = INT_LESS(EAX, 0x1F35:4)
OF = INT_SBORROW(EAX, 0x1F35:4)
EAX = INT_SUB(EAX, 0x1F35:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005BF9` `JZ 0x140005c06`

```text
CBRANCH(ram[0x140005C06]:8, ZF)
```

### `0x140005BFB` `CMP EAX,0x1`

```text
unique_78B00:4 = COPY(EAX)
CF = INT_LESS(unique_78B00:4, 0x1:4)
OF = INT_SBORROW(unique_78B00:4, 0x1:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x1:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005BFE` `JZ 0x140005c06`

```text
CBRANCH(ram[0x140005C06]:8, ZF)
```

### `0x140005C00` `BTR EDX,0x7`

```text
unique_70700:4 = INT_AND(0x7:4, 0x1F:4)
unique_70800:4 = INT_RIGHT(EDX, unique_70700:4)
unique_70A00:4 = INT_AND(unique_70800:4, 0x1:4)
CF = INT_NOTEQUAL(unique_70A00:4, 0x0:4)
unique_70C00:4 = INT_LEFT(0x1:4, unique_70700:4)
unique_70D00:4 = INT_NEGATE(unique_70C00:4)
EDX = INT_AND(EDX, unique_70D00:4)
RDX = INT_ZEXT(EDX)
```

### `0x140005C04` `JMP 0x140005c08`

```text
BRANCH(ram[0x140005C08]:8)
```

### `0x140005C06` `MOV EDX,EDI`

```text
EDX = COPY(EDI)
RDX = INT_ZEXT(EDX)
```

### `0x140005C08` `MOV RAX,qword ptr [RSP + 0x48]`

```text
unique_9D00:8 = INT_ADD(0x48:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RAX = COPY(unique_23E00:8)
```

### `0x140005C0D` `TEST R10B,R10B`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D2F00:1 = INT_AND(R10B, R10B)
SF = INT_SLESS(unique_D2F00:1, 0x0:1)
ZF = INT_EQUAL(unique_D2F00:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2F00:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005C10` `MOV R9,qword ptr [RSP + 0x40]`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
R9 = COPY(unique_23E00:8)
```

### `0x140005C15` `MOV R8,RAX`

```text
R8 = COPY(RAX)
```

### `0x140005C18` `CMOVNZ R8,RDI`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
unique_77200:8 = COPY(RDI)
unique_77300:1 = BOOL_NEGATE(unique_24F00:1)
CBRANCH(ram[0x140005C1C]:8, unique_77300:1)
R8 = COPY(unique_77200:8)
```

### `0x140005C1C` `CMOVNZ R9,RDI`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
unique_77200:8 = COPY(RDI)
unique_77300:1 = BOOL_NEGATE(unique_24F00:1)
CBRANCH(ram[0x140005C20]:8, unique_77300:1)
R9 = COPY(unique_77200:8)
```

### `0x140005C20` `JZ 0x140005c29`

```text
CBRANCH(ram[0x140005C29]:8, ZF)
```

### `0x140005C22` `TEST RAX,RAX`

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

### `0x140005C25` `JZ 0x140005c29`

```text
CBRANCH(ram[0x140005C29]:8, ZF)
```

### `0x140005C27` `MOV dword ptr [RAX],EDI`

```text
unique_D400:4 = COPY(EDI)
STORE(ram, RAX, unique_D400:4)
```

### `0x140005C29` `MOV qword ptr [RSP + 0x48],R8`

```text
unique_9D00:8 = INT_ADD(0x48:8, RSP)
unique_D500:8 = COPY(R8)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140005C2E` `MOV R8,RBX`

```text
R8 = COPY(RBX)
```

### `0x140005C31` `MOV qword ptr [RSP + 0x40],R9`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_D500:8 = COPY(R9)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140005C36` `MOV R9D,R11D`

```text
R9D = COPY(R11D)
R9 = INT_ZEXT(R9D)
```

### `0x140005C39` `MOV RBX,qword ptr [RSP + 0x10]`

```text
unique_9D00:8 = INT_ADD(0x10:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x140005C3E` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x140005C3F` `JMP qword ptr [0x14000e140]`

```text
BRANCHIND(ram[0x14000E140]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_4`<br>Parameter `param_6`<br>Return type | [`int4`](types/int4.md) |
| Parameter `param_7` | `PdbFunctionType_4178` |
| Parameter `param_3` | `PdbFunctionType_4254` |
| Parameter `param_5` | `PdbSimplePointer_9` |
| Parameter `param_8` | `PdbSimplePointer_11` |
| Parameter `param_1`<br>Parameter `param_2` | [`uint4`](types/uint4.md) |

## Decompiled C

```c
#include "functions/FUN_140005B68/FUN_140005B68.h"
#include "types/builtins.h"

namespace acrt {

int4 __cdecl WideCharToMultiByte(uint4 param_1, uint4 param_2, wchar_t* param_3, int4 param_4, int1* param_5, int4 param_6, int1* param_7, int4* param_8)

{
  int4 iVar1;
  int4* lpUsedDefaultChar;
  bool bVar2;

  if (param_1 < 0xdead) {
    if (param_1 != 0xdeac) {
      if (param_1 < 0xc434) {
        if ((((param_1 != 0xc433) && (param_1 != 0x2a)) && (param_1 != 0xc42c)) &&
           ((param_1 != 0xc42d && (param_1 != 0xc42e)))) {
          bVar2 = param_1 == 0xc431;
          goto code_r0x000140005bfe;
        }
      }
      else if ((param_1 != 0xc435) && (param_1 != 0xd698)) {
        iVar1 = param_1 - 0xdeaa;
        goto code_r0x000140005bf9;
      }
    }
  }
  else if ((((param_1 != 0xdead) && (param_1 != 0xdeae)) && (param_1 != 0xdeaf)) &&
          (((param_1 != 0xdeb0 && (param_1 != 0xdeb1)) &&
           ((param_1 != 0xdeb2 && (param_1 != 0xdeb3)))))) {
    iVar1 = param_1 - 65000;
code_r0x000140005bf9:
    if (iVar1 != 0) {
      bVar2 = iVar1 == 1;
code_r0x000140005bfe:
      if (!bVar2) {
        param_2 = param_2 & 0xffffff7f;
        goto code_r0x000140005c08;
      }
    }
  }
  param_2 = 0;
code_r0x000140005c08:
  lpUsedDefaultChar = param_8;
  if (param_1 - 65000 < 2) {
    lpUsedDefaultChar = 0;
    param_7 = 0;
    if (param_8 != 0) {
      *param_8 = 0;
    }
  }
  iVar1 = ::WideCharToMultiByte
                    (param_1,param_2,param_3,param_4,param_5,param_6,param_7,lpUsedDefaultChar);
  return iVar1;
}
} // namespace acrt
```
