# Function `crt::mbstring::__mbrtoc32_utf8` at `0x14000B670`

## Function information

- **Entry address:** `0x14000B670`
- **Name:** `crt::mbstring::__mbrtoc32_utf8`
- **Namespace:** `crt::mbstring`
- **Signature:** `uint8 __cdecl __mbrtoc32_utf8(char32_t* param_1, int1* param_2, uint8 param_3, ::_Mbstatet* param_4, ::crt::cached_ptd_host_* param_5)`
- **Body ranges:** `0x14000B670-0x14000B82C`
- **Body address count:** `445`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `4`
- **Calling functions:** `2`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [crt__mbstring____mblen_utf8.md](crt__mbstring____mblen_utf8.md) — `crt::mbstring::__mblen_utf8` at `0x14000B638`
- [crt__mbstring__reset_and_return.md](crt__mbstring__reset_and_return.md) — `crt::mbstring::reset_and_return` at `0x14000BBEC`
- [crt__mbstring__return_illegal_sequence.md](crt__mbstring__return_illegal_sequence.md) — `crt::mbstring::return_illegal_sequence` at `0x14000BBF4`
- [__security_check_cookie.md](__security_check_cookie.md) — `__security_check_cookie` at `0x14000D790`

### Calling functions

- [crt__mbstring____mbrtowc_utf8.md](crt__mbstring____mbrtowc_utf8.md) — `crt::mbstring::__mbrtowc_utf8` at `0x14000B830`
- [crt__mbstring____mbsrtowcs_utf8.md](crt__mbstring____mbsrtowcs_utf8.md) — `crt::mbstring::__mbsrtowcs_utf8` at `0x14000B878`

</details>

## Low p-code

- **Original instructions:** `130`
- **P-code instructions (operations):** `674`

<details>
<summary>Expand low p-code</summary>

### `0x14000B670` `PUSH RBX`

```text
unique_4F900:8 = COPY(RBX)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000B672` `PUSH RBP`

```text
unique_4F900:8 = COPY(RBP)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000B673` `PUSH RSI`

```text
unique_4F900:8 = COPY(RSI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000B674` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000B675` `PUSH R12`

```text
unique_4F900:8 = COPY(R12)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000B677` `PUSH R14`

```text
unique_4F900:8 = COPY(R14)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000B679` `PUSH R15`

```text
unique_4F900:8 = COPY(R15)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000B67B` `SUB RSP,0x40`

```text
CF = INT_LESS(RSP, 0x40:8)
OF = INT_SBORROW(RSP, 0x40:8)
RSP = INT_SUB(RSP, 0x40:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B67F` `MOV RAX,qword ptr [0x1400197e0]`

```text
RAX = COPY(ram[0x1400197E0]:8)
```

### `0x14000B686` `XOR RAX,RSP`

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

### `0x14000B689` `MOV qword ptr [RSP + 0x30],RAX`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000B68E` `MOV RSI,qword ptr [RSP + 0xa0]`

```text
unique_A600:8 = INT_ADD(0xA0:8, RSP)
unique_23E00:8 = LOAD(ram, unique_A600:8)
RSI = COPY(unique_23E00:8)
```

### `0x14000B696` `LEA RBX,[0x14001a5b0]`

```text
RBX = COPY(0x14001A5B0:8)
```

### `0x14000B69D` `XOR R12D,R12D`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R12D = INT_XOR(R12D, R12D)
R12 = INT_ZEXT(R12D)
SF = INT_SLESS(R12D, 0x0:4)
ZF = INT_EQUAL(R12D, 0x0:4)
unique_58300:4 = INT_AND(R12D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B6A0` `LEA RDI,[0x140013802]`

```text
RDI = COPY(0x140013802:8)
```

### `0x14000B6A7` `TEST R9,R9`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(R9, R9)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B6AA` `MOV RAX,RDX`

```text
RAX = COPY(RDX)
```

### `0x14000B6AD` `MOV R15,RDX`

```text
R15 = COPY(RDX)
```

### `0x14000B6B0` `CMOVNZ RBX,R9`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
unique_77200:8 = COPY(R9)
unique_77300:1 = BOOL_NEGATE(unique_24F00:1)
CBRANCH(ram[0x14000B6B4]:8, unique_77300:1)
RBX = COPY(unique_77200:8)
```

### `0x14000B6B4` `TEST RDX,RDX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RDX, RDX)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B6B7` `LEA EBP,[R12 + 0x1]`

```text
unique_9D00:8 = INT_ADD(0x1:8, R12)
EBP = SUBPIECE(unique_9D00:8, 0x0:4)
RBP = INT_ZEXT(EBP)
```

### `0x14000B6BC` `CMOVNZ RBP,R8`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
unique_77200:8 = COPY(R8)
unique_77300:1 = BOOL_NEGATE(unique_24F00:1)
CBRANCH(ram[0x14000B6C0]:8, unique_77300:1)
RBP = COPY(unique_77200:8)
```

### `0x14000B6C0` `CMOVNZ RDI,RDX`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
unique_77200:8 = COPY(RDX)
unique_77300:1 = BOOL_NEGATE(unique_24F00:1)
CBRANCH(ram[0x14000B6C4]:8, unique_77300:1)
RDI = COPY(unique_77200:8)
```

### `0x14000B6C4` `NEG RAX`

```text
CF = INT_NOTEQUAL(RAX, 0x0:8)
OF = INT_SBORROW(0x0:8, RAX)
RAX = INT_2COMP(RAX)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B6C7` `SBB R14,R14`

```text
unique_57700:8 = INT_ZEXT(CF)
CF = INT_LESS(R14, R14)
OF = INT_SBORROW(R14, R14)
unique_57B00:8 = INT_SUB(R14, R14)
unique_57C00:1 = INT_LESS(unique_57B00:8, unique_57700:8)
CF = BOOL_OR(CF, unique_57C00:1)
unique_57E00:1 = INT_SBORROW(unique_57B00:8, unique_57700:8)
OF = BOOL_XOR(OF, unique_57E00:1)
R14 = INT_SUB(unique_57B00:8, unique_57700:8)
SF = INT_SLESS(R14, 0x0:8)
ZF = INT_EQUAL(R14, 0x0:8)
unique_58300:8 = INT_AND(R14, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B6CA` `AND R14,RCX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R14 = INT_AND(R14, RCX)
SF = INT_SLESS(R14, 0x0:8)
ZF = INT_EQUAL(R14, 0x0:8)
unique_58300:8 = INT_AND(R14, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B6CD` `TEST RBP,RBP`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RBP, RBP)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B6D0` `JNZ 0x14000b6de`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000B6DE]:8, unique_24F00:1)
```

### `0x14000B6D2` `MOV RAX,-0x2`

```text
RAX = COPY(0xFFFFFFFFFFFFFFFE:8)
```

### `0x14000B6D9` `JMP 0x14000b811`

```text
BRANCH(ram[0x14000B811]:8)
```

### `0x14000B6DE` `CMP word ptr [RBX + 0x6],R12W`

```text
unique_8F00:8 = INT_ADD(RBX, 0x6:8)
unique_23C00:2 = LOAD(ram, unique_8F00:8)
unique_79400:2 = COPY(unique_23C00:2)
CF = INT_LESS(unique_79400:2, R12W)
OF = INT_SBORROW(unique_79400:2, R12W)
unique_79600:2 = INT_SUB(unique_79400:2, R12W)
SF = INT_SLESS(unique_79600:2, 0x0:2)
ZF = INT_EQUAL(unique_79600:2, 0x0:2)
unique_58300:2 = INT_AND(unique_79600:2, 0xFF:2)
unique_58400:1 = POPCOUNT(unique_58300:2)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B6E3` `JNZ 0x14000b734`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000B734]:8, unique_24F00:1)
```

### `0x14000B6E5` `MOV RCX,RDI`

```text
RCX = COPY(RDI)
```

### `0x14000B6E8` `CALL 0x14000b638`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000B6ED:8)
CALL(ram[0x14000B638]:8)
```

### `0x14000B6ED` `MOVSXD R8,EAX`

```text
R8 = INT_SEXT(EAX)
```

### `0x14000B6F0` `MOVZX EAX,byte ptr [RDI]`

```text
unique_23B00:1 = LOAD(ram, RDI)
EAX = INT_ZEXT(unique_23B00:1)
RAX = INT_ZEXT(EAX)
```

### `0x14000B6F3` `INC RDI`

```text
OF = INT_SCARRY(RDI, 0x1:8)
RDI = INT_ADD(RDI, 0x1:8)
SF = INT_SLESS(RDI, 0x0:8)
ZF = INT_EQUAL(RDI, 0x0:8)
unique_58300:8 = INT_AND(RDI, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B6F6` `CMP R8D,0x1`

```text
unique_78B00:4 = COPY(R8D)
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

### `0x14000B6FA` `JBE 0x14000b724`

```text
unique_25100:1 = BOOL_OR(CF, ZF)
CBRANCH(ram[0x14000B724]:8, unique_25100:1)
```

### `0x14000B6FC` `LEA ECX,[R8 + -0x2]`

```text
unique_8F00:8 = INT_ADD(R8, 0xFFFFFFFFFFFFFFFE:8)
ECX = SUBPIECE(unique_8F00:8, 0x0:4)
RCX = INT_ZEXT(ECX)
```

### `0x14000B700` `CMP ECX,0x2`

```text
unique_78B00:4 = COPY(ECX)
CF = INT_LESS(unique_78B00:4, 0x2:4)
OF = INT_SBORROW(unique_78B00:4, 0x2:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x2:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B703` `JA 0x14000b806`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x14000B806]:8, unique_25400:1)
```

### `0x14000B709` `MOVZX EDX,R8B`

```text
EDX = INT_ZEXT(R8B)
RDX = INT_ZEXT(EDX)
```

### `0x14000B70D` `MOV ECX,0x7`

```text
RCX = COPY(0x7:8)
```

### `0x14000B712` `SUB ECX,EDX`

```text
CF = INT_LESS(ECX, EDX)
OF = INT_SBORROW(ECX, EDX)
ECX = INT_SUB(ECX, EDX)
RCX = INT_ZEXT(ECX)
SF = INT_SLESS(ECX, 0x0:4)
ZF = INT_EQUAL(ECX, 0x0:4)
unique_58300:4 = INT_AND(ECX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B714` `MOV R9B,R8B`

```text
R9B = COPY(R8B)
```

### `0x14000B717` `MOV EDX,0x1`

```text
RDX = COPY(0x1:8)
```

### `0x14000B71C` `SHL EDX,CL`

```text
unique_C6500:1 = INT_AND(CL, 0x1F:1)
unique_C6600:4 = COPY(EDX)
EDX = INT_LEFT(EDX, unique_C6500:1)
RDX = INT_ZEXT(EDX)
unique_5B100:1 = INT_EQUAL(unique_C6500:1, 0x0:1)
unique_5B200:1 = INT_SUB(unique_C6500:1, 0x1:1)
unique_5B300:4 = INT_LEFT(unique_C6600:4, unique_5B200:1)
unique_5B400:1 = INT_SLESS(unique_5B300:4, 0x0:4)
unique_0:1 = COPY(unique_5B100:1)
unique_100:1 = INT_MULT(unique_0:1, CF)
unique_200:1 = BOOL_NEGATE(unique_5B100:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5B400:1)
CF = INT_OR(unique_100:1, unique_400:1)
unique_5B500:1 = INT_EQUAL(unique_C6500:1, 0x1:1)
unique_5B600:1 = INT_SLESS(EDX, 0x0:4)
unique_5B700:1 = INT_XOR(CF, unique_5B600:1)
unique_0:1 = COPY(unique_5B500:1)
unique_100:1 = INT_MULT(unique_0:1, unique_5B700:1)
unique_200:1 = BOOL_NEGATE(unique_5B500:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, OF)
OF = INT_OR(unique_100:1, unique_400:1)
unique_58800:1 = INT_NOTEQUAL(unique_C6500:1, 0x0:1)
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

### `0x14000B71E` `DEC EDX`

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

### `0x14000B720` `AND EDX,EAX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EDX = INT_AND(EDX, EAX)
RDX = INT_ZEXT(EDX)
SF = INT_SLESS(EDX, 0x0:4)
ZF = INT_EQUAL(EDX, 0x0:4)
unique_58300:4 = INT_AND(EDX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B722` `JMP 0x14000b75d`

```text
BRANCH(ram[0x14000B75D]:8)
```

### `0x14000B724` `TEST R14,R14`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(R14, R14)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B727` `JZ 0x14000b72c`

```text
CBRANCH(ram[0x14000B72C]:8, ZF)
```

### `0x14000B729` `MOV dword ptr [R14],EAX`

```text
unique_D400:4 = COPY(EAX)
STORE(ram, R14, unique_D400:4)
```

### `0x14000B72C` `MOV RAX,R8`

```text
RAX = COPY(R8)
```

### `0x14000B72F` `JMP 0x14000b811`

```text
BRANCH(ram[0x14000B811]:8)
```

### `0x14000B734` `MOV R8B,byte ptr [RBX + 0x4]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x4:8)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
R8B = COPY(unique_23B00:1)
```

### `0x14000B738` `MOV EDX,dword ptr [RBX]`

```text
unique_23D00:4 = LOAD(ram, RBX)
EDX = COPY(unique_23D00:4)
RDX = INT_ZEXT(EDX)
```

### `0x14000B73A` `MOV R9B,byte ptr [RBX + 0x6]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x6:8)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
R9B = COPY(unique_23B00:1)
```

### `0x14000B73E` `LEA EAX,[R8 + -0x2]`

```text
unique_8F00:8 = INT_ADD(R8, 0xFFFFFFFFFFFFFFFE:8)
EAX = SUBPIECE(unique_8F00:8, 0x0:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000B742` `CMP AL,0x2`

```text
CF = INT_LESS(AL, 0x2:1)
OF = INT_SBORROW(AL, 0x2:1)
unique_77500:1 = INT_SUB(AL, 0x2:1)
SF = INT_SLESS(unique_77500:1, 0x0:1)
ZF = INT_EQUAL(unique_77500:1, 0x0:1)
unique_58300:1 = INT_AND(unique_77500:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B744` `JA 0x14000b806`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x14000B806]:8, unique_25400:1)
```

### `0x14000B74A` `CMP R9B,0x1`

```text
unique_77C00:1 = COPY(R9B)
CF = INT_LESS(unique_77C00:1, 0x1:1)
OF = INT_SBORROW(unique_77C00:1, 0x1:1)
unique_77E00:1 = INT_SUB(unique_77C00:1, 0x1:1)
SF = INT_SLESS(unique_77E00:1, 0x0:1)
ZF = INT_EQUAL(unique_77E00:1, 0x0:1)
unique_58300:1 = INT_AND(unique_77E00:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B74E` `JC 0x14000b806`

```text
CBRANCH(ram[0x14000B806]:8, CF)
```

### `0x14000B754` `CMP R9B,R8B`

```text
unique_79D00:1 = COPY(R8B)
CF = INT_LESS(R9B, unique_79D00:1)
OF = INT_SBORROW(R9B, unique_79D00:1)
unique_79F00:1 = INT_SUB(R9B, unique_79D00:1)
SF = INT_SLESS(unique_79F00:1, 0x0:1)
ZF = INT_EQUAL(unique_79F00:1, 0x0:1)
unique_58300:1 = INT_AND(unique_79F00:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B757` `JNC 0x14000b806`

```text
unique_24D00:1 = BOOL_NEGATE(CF)
CBRANCH(ram[0x14000B806]:8, unique_24D00:1)
```

### `0x14000B75D` `MOVZX R11D,R9B`

```text
R11D = INT_ZEXT(R9B)
R11 = INT_ZEXT(R11D)
```

### `0x14000B761` `CMP R11,RBP`

```text
unique_7A900:8 = COPY(RBP)
CF = INT_LESS(R11, unique_7A900:8)
OF = INT_SBORROW(R11, unique_7A900:8)
unique_7AB00:8 = INT_SUB(R11, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B764` `MOV R10D,R11D`

```text
R10D = COPY(R11D)
R10 = INT_ZEXT(R10D)
```

### `0x14000B767` `CMOVNC R10,RBP`

```text
unique_24D00:1 = BOOL_NEGATE(CF)
unique_77200:8 = COPY(RBP)
unique_77300:1 = BOOL_NEGATE(unique_24D00:1)
CBRANCH(ram[0x14000B76B]:8, unique_77300:1)
R10 = COPY(unique_77200:8)
```

### `0x14000B76B` `JMP 0x14000b78b`

```text
BRANCH(ram[0x14000B78B]:8)
```

### `0x14000B76D` `MOVZX ECX,byte ptr [RDI]`

```text
unique_23B00:1 = LOAD(ram, RDI)
ECX = INT_ZEXT(unique_23B00:1)
RCX = INT_ZEXT(ECX)
```

### `0x14000B770` `INC RDI`

```text
OF = INT_SCARRY(RDI, 0x1:8)
RDI = INT_ADD(RDI, 0x1:8)
SF = INT_SLESS(RDI, 0x0:8)
ZF = INT_EQUAL(RDI, 0x0:8)
unique_58300:8 = INT_AND(RDI, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B773` `MOV AL,CL`

```text
AL = COPY(CL)
```

### `0x14000B775` `AND AL,0xc0`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
AL = INT_AND(AL, 0xC0:1)
SF = INT_SLESS(AL, 0x0:1)
ZF = INT_EQUAL(AL, 0x0:1)
unique_58300:1 = INT_AND(AL, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B777` `CMP AL,0x80`

```text
CF = INT_LESS(AL, 0x80:1)
OF = INT_SBORROW(AL, 0x80:1)
unique_77500:1 = INT_SUB(AL, 0x80:1)
SF = INT_SLESS(unique_77500:1, 0x0:1)
ZF = INT_EQUAL(unique_77500:1, 0x0:1)
unique_58300:1 = INT_AND(unique_77500:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B779` `JNZ 0x14000b806`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000B806]:8, unique_24F00:1)
```

### `0x14000B77F` `MOV EAX,EDX`

```text
EAX = COPY(EDX)
RAX = INT_ZEXT(EAX)
```

### `0x14000B781` `AND ECX,0x3f`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
ECX = INT_AND(ECX, 0x3F:4)
RCX = INT_ZEXT(ECX)
SF = INT_SLESS(ECX, 0x0:4)
ZF = INT_EQUAL(ECX, 0x0:4)
unique_58300:4 = INT_AND(ECX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B784` `SHL EAX,0x6`

```text
unique_C6900:4 = INT_AND(0x6:4, 0x1F:4)
unique_C6A00:4 = COPY(EAX)
EAX = INT_LEFT(EAX, unique_C6900:4)
RAX = INT_ZEXT(EAX)
unique_5B100:1 = INT_EQUAL(unique_C6900:4, 0x0:4)
unique_5B200:4 = INT_SUB(unique_C6900:4, 0x1:4)
unique_5B300:4 = INT_LEFT(unique_C6A00:4, unique_5B200:4)
unique_5B400:1 = INT_SLESS(unique_5B300:4, 0x0:4)
unique_0:1 = COPY(unique_5B100:1)
unique_100:1 = INT_MULT(unique_0:1, CF)
unique_200:1 = BOOL_NEGATE(unique_5B100:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5B400:1)
CF = INT_OR(unique_100:1, unique_400:1)
unique_5B500:1 = INT_EQUAL(unique_C6900:4, 0x1:4)
unique_5B600:1 = INT_SLESS(EAX, 0x0:4)
unique_5B700:1 = INT_XOR(CF, unique_5B600:1)
unique_0:1 = COPY(unique_5B500:1)
unique_100:1 = INT_MULT(unique_0:1, unique_5B700:1)
unique_200:1 = BOOL_NEGATE(unique_5B500:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, OF)
OF = INT_OR(unique_100:1, unique_400:1)
unique_58800:1 = INT_NOTEQUAL(unique_C6900:4, 0x0:4)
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

### `0x14000B787` `MOV EDX,ECX`

```text
EDX = COPY(ECX)
RDX = INT_ZEXT(EDX)
```

### `0x14000B789` `OR EDX,EAX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EDX = INT_OR(EDX, EAX)
RDX = INT_ZEXT(EDX)
SF = INT_SLESS(EDX, 0x0:4)
ZF = INT_EQUAL(EDX, 0x0:4)
unique_58300:4 = INT_AND(EDX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B78B` `MOV RAX,RDI`

```text
RAX = COPY(RDI)
```

### `0x14000B78E` `SUB RAX,R15`

```text
CF = INT_LESS(RAX, R15)
OF = INT_SBORROW(RAX, R15)
RAX = INT_SUB(RAX, R15)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B791` `CMP RAX,R10`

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

### `0x14000B794` `JC 0x14000b76d`

```text
CBRANCH(ram[0x14000B76D]:8, CF)
```

### `0x14000B796` `CMP R10,R11`

```text
unique_7A900:8 = COPY(R11)
CF = INT_LESS(R10, unique_7A900:8)
OF = INT_SBORROW(R10, unique_7A900:8)
unique_7AB00:8 = INT_SUB(R10, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B799` `JNC 0x14000b7b5`

```text
unique_24D00:1 = BOOL_NEGATE(CF)
CBRANCH(ram[0x14000B7B5]:8, unique_24D00:1)
```

### `0x14000B79B` `MOVZX EAX,R8B`

```text
EAX = INT_ZEXT(R8B)
RAX = INT_ZEXT(EAX)
```

### `0x14000B79F` `SUB R9B,R10B`

```text
CF = INT_LESS(R9B, R10B)
OF = INT_SBORROW(R9B, R10B)
R9B = INT_SUB(R9B, R10B)
SF = INT_SLESS(R9B, 0x0:1)
ZF = INT_EQUAL(R9B, 0x0:1)
unique_58300:1 = INT_AND(R9B, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B7A2` `MOV word ptr [RBX + 0x4],AX`

```text
unique_8F00:8 = INT_ADD(RBX, 0x4:8)
unique_D300:2 = COPY(AX)
STORE(ram, unique_8F00:8, unique_D300:2)
```

### `0x14000B7A6` `MOVZX EAX,R9B`

```text
EAX = INT_ZEXT(R9B)
RAX = INT_ZEXT(EAX)
```

### `0x14000B7AA` `MOV word ptr [RBX + 0x6],AX`

```text
unique_8F00:8 = INT_ADD(RBX, 0x6:8)
unique_D300:2 = COPY(AX)
STORE(ram, unique_8F00:8, unique_D300:2)
```

### `0x14000B7AE` `MOV dword ptr [RBX],EDX`

```text
unique_D400:4 = COPY(EDX)
STORE(ram, RBX, unique_D400:4)
```

### `0x14000B7B0` `JMP 0x14000b6d2`

```text
BRANCH(ram[0x14000B6D2]:8)
```

### `0x14000B7B5` `LEA EAX,[RDX + -0xd800]`

```text
unique_9100:8 = INT_ADD(RDX, 0xFFFFFFFFFFFF2800:8)
EAX = SUBPIECE(unique_9100:8, 0x0:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000B7BB` `CMP EAX,0x7ff`

```text
CF = INT_LESS(EAX, 0x7FF:4)
OF = INT_SBORROW(EAX, 0x7FF:4)
unique_77900:4 = INT_SUB(EAX, 0x7FF:4)
SF = INT_SLESS(unique_77900:4, 0x0:4)
ZF = INT_EQUAL(unique_77900:4, 0x0:4)
unique_58300:4 = INT_AND(unique_77900:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B7C0` `JBE 0x14000b806`

```text
unique_25100:1 = BOOL_OR(CF, ZF)
CBRANCH(ram[0x14000B806]:8, unique_25100:1)
```

### `0x14000B7C2` `CMP EDX,0x110000`

```text
unique_78200:4 = COPY(EDX)
CF = INT_LESS(unique_78200:4, 0x110000:4)
OF = INT_SBORROW(unique_78200:4, 0x110000:4)
unique_78400:4 = INT_SUB(unique_78200:4, 0x110000:4)
SF = INT_SLESS(unique_78400:4, 0x0:4)
ZF = INT_EQUAL(unique_78400:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B7C8` `JNC 0x14000b806`

```text
unique_24D00:1 = BOOL_NEGATE(CF)
CBRANCH(ram[0x14000B806]:8, unique_24D00:1)
```

### `0x14000B7CA` `MOVZX EAX,R8B`

```text
EAX = INT_ZEXT(R8B)
RAX = INT_ZEXT(EAX)
```

### `0x14000B7CE` `MOV dword ptr [RSP + 0x20],0x80`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D400:4 = COPY(0x80:4)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x14000B7D6` `MOV dword ptr [RSP + 0x24],0x800`

```text
unique_9D00:8 = INT_ADD(0x24:8, RSP)
unique_D400:4 = COPY(0x800:4)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x14000B7DE` `MOV dword ptr [RSP + 0x28],0x10000`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D400:4 = COPY(0x10000:4)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x14000B7E6` `CMP EDX,dword ptr [RSP + RAX*0x4 + 0x18]`

```text
unique_9E00:8 = INT_ADD(0x18:8, RSP)
unique_9F00:8 = INT_MULT(RAX, 0x4:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D400:4 = LOAD(ram, unique_A100:8)
unique_7A600:4 = COPY(unique_D400:4)
CF = INT_LESS(EDX, unique_7A600:4)
OF = INT_SBORROW(EDX, unique_7A600:4)
unique_7A800:4 = INT_SUB(EDX, unique_7A600:4)
SF = INT_SLESS(unique_7A800:4, 0x0:4)
ZF = INT_EQUAL(unique_7A800:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A800:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B7EA` `JC 0x14000b806`

```text
CBRANCH(ram[0x14000B806]:8, CF)
```

### `0x14000B7EC` `TEST R14,R14`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(R14, R14)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B7EF` `JZ 0x14000b7f4`

```text
CBRANCH(ram[0x14000B7F4]:8, ZF)
```

### `0x14000B7F1` `MOV dword ptr [R14],EDX`

```text
unique_D400:4 = COPY(EDX)
STORE(ram, R14, unique_D400:4)
```

### `0x14000B7F4` `NEG EDX`

```text
CF = INT_NOTEQUAL(EDX, 0x0:4)
OF = INT_SBORROW(0x0:4, EDX)
EDX = INT_2COMP(EDX)
SF = INT_SLESS(EDX, 0x0:4)
ZF = INT_EQUAL(EDX, 0x0:4)
unique_58300:4 = INT_AND(EDX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
RDX = INT_ZEXT(EDX)
```

### `0x14000B7F6` `MOV RDX,RBX`

```text
RDX = COPY(RBX)
```

### `0x14000B7F9` `SBB RCX,RCX`

```text
unique_57700:8 = INT_ZEXT(CF)
CF = INT_LESS(RCX, RCX)
OF = INT_SBORROW(RCX, RCX)
unique_57B00:8 = INT_SUB(RCX, RCX)
unique_57C00:1 = INT_LESS(unique_57B00:8, unique_57700:8)
CF = BOOL_OR(CF, unique_57C00:1)
unique_57E00:1 = INT_SBORROW(unique_57B00:8, unique_57700:8)
OF = BOOL_XOR(OF, unique_57E00:1)
RCX = INT_SUB(unique_57B00:8, unique_57700:8)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B7FC` `AND RCX,R11`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
RCX = INT_AND(RCX, R11)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B7FF` `CALL 0x14000bbec`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000B804:8)
CALL(ram[0x14000BBEC]:8)
```

### `0x14000B804` `JMP 0x14000b811`

```text
BRANCH(ram[0x14000B811]:8)
```

### `0x14000B806` `MOV RDX,RSI`

```text
RDX = COPY(RSI)
```

### `0x14000B809` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x14000B80C` `CALL 0x14000bbf4`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000B811:8)
CALL(ram[0x14000BBF4]:8)
```

### `0x14000B811` `MOV RCX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000B816` `XOR RCX,RSP`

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

### `0x14000B819` `CALL 0x14000d790`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000B81E:8)
CALL(ram[0x14000D790]:8)
```

### `0x14000B81E` `ADD RSP,0x40`

```text
CF = INT_CARRY(RSP, 0x40:8)
OF = INT_SCARRY(RSP, 0x40:8)
RSP = INT_ADD(RSP, 0x40:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B822` `POP R15`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R15 = COPY(unique_A7200:8)
```

### `0x14000B824` `POP R14`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R14 = COPY(unique_A7200:8)
```

### `0x14000B826` `POP R12`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R12 = COPY(unique_A7200:8)
```

### `0x14000B828` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x14000B829` `POP RSI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RSI = COPY(unique_A7200:8)
```

### `0x14000B82A` `POP RBP`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBP = COPY(unique_A7200:8)
```

### `0x14000B82B` `POP RBX`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBX = COPY(unique_A7200:8)
```

### `0x14000B82C` `RET`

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
| Parameter `param_2` | `PdbFunctionType_4178` |
| Parameter `param_5` | `PdbFunctionType_4266` |
| Parameter `param_1` | `PdbSimplePointer_13` |
| Parameter `param_3`<br>Return type | [`uint8`](types/uint8.md) |

## Decompiled C

```c
#include "functions/FUN_14000B670/FUN_14000B670.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"
#include "types/pdb/crt/crt.h"
#include "functions/FUN_14000B638/FUN_14000B638.h"
#include "functions/FUN_14000BBEC/FUN_14000BBEC.h"
#include "functions/FUN_14000BBF4/FUN_14000BBF4.h"
#include "functions/FUN_14000D790/FUN_14000D790.h"
#include "globals/data/_global/default.h"

namespace crt {
namespace mbstring {

/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */

uint8 __cdecl __mbrtoc32_utf8(char32_t* param_1, int1* param_2, uint8 param_3, ::_Mbstatet* param_4, ::crt::cached_ptd_host_* param_5)

{
  uint4 uVar1;
  uint8 uVar2;
  _Mbstatet* p_Var3;
  uint1 *puVar4;
  uint1 uVar5;
  uint8 uVar6;
  uint8 uVar7;
  uint8 uVar8;
  uint4 *puVar9;
  uint1 uVar10;
  undefined1 axStack_78 [24];
  uint4 auStack_60 [6];
  uint8 local_48;

  local_48 = recode_global___security_cookie ^ reinterpret_cast<uint8>(axStack_78);
  p_Var3 = (_Mbstatet*)0x14001a5b0;
  if (param_4 != 0) {
    p_Var3 = param_4;
  }
  puVar4 = reinterpret_cast<uint1*>(const_cast<char*>(""));
  uVar2 = 1;
  if (param_2 != 0) {
    puVar4 = (uint1 *)param_2;
    uVar2 = param_3;
  }
  puVar9 = (uint4 *)(-(uint8)(param_2 != 0) & reinterpret_cast<uint8>(param_1));
  if (uVar2 == 0) {
code_r0x00014000b6d2:
    uVar2 = 0xfffffffffffffffe;
  }
  else {
    if (p_Var3->_State == 0) {
      uVar1 = crt::mbstring::__mblen_utf8((int1*)puVar4);
      uVar6 = (uint8)(int4)uVar1;
      uVar10 = *puVar4;
      puVar4 = puVar4 + 1;
      if (uVar1 < 2) {
        if (puVar9 != 0) {
          *puVar9 = (uint4)uVar10;
        }
        return uVar6;
      }
      if (uVar1 - 2 < 3) {
        uVar5 = (uint1)uVar1;
        uVar1 = (1LL << (7 - uVar5 & 0x1f)) - 1U & (uint4)uVar10;
code_r0x00014000b75d:
        uVar8 = (uint8)uVar5;
        uVar7 = uVar8;
        if (uVar2 <= uVar8) {
          uVar7 = uVar2;
        }
        while ((uint8)((int8)puVar4 - (int8)param_2) < uVar7) {
          uVar10 = *puVar4;
          puVar4 = puVar4 + 1;
          if ((uVar10 & 0xc0) != 0x80) goto code_r0x00014000b806;
          uVar1 = (uint4)uVar10 & 0x3f | uVar1 << 6;
        }
        if (uVar7 < uVar8) {
          p_Var3->_Byte = (uint2)uVar6 & 0xff;
          p_Var3->_State = (uint2)(uVar5 - (char)uVar7);
          p_Var3->_Wchar = uVar1;
          goto code_r0x00014000b6d2;
        }
        if ((0x7ff < uVar1 - 0xd800) && (uVar1 < 0x110000)) {
          auStack_60[2] = 0x80;
          auStack_60[3] = 0x800;
          auStack_60[4] = 0x10000;
          if (auStack_60[uVar6 & 0xff] <= uVar1) {
            if (puVar9 != 0) {
              *puVar9 = uVar1;
            }
            uVar2 = crt::mbstring::reset_and_return(-(uint8)(uVar1 != 0) & uVar8,p_Var3);
            return uVar2;
          }
        }
      }
    }
    else {
      uVar10 = (uint1)p_Var3->_Byte;
      uVar6 = (uint8)uVar10;
      uVar1 = p_Var3->_Wchar;
      uVar5 = (uint1)p_Var3->_State;
      if (((uVar10 - 2 < 3) && (uVar5 != 0)) && (uVar5 < uVar10)) goto code_r0x00014000b75d;
    }
code_r0x00014000b806:
    uVar2 = crt::mbstring::return_illegal_sequence(p_Var3,param_5);
  }
  return uVar2;
}
} // namespace mbstring
} // namespace crt
```
