# Function `write_double_translated_ansi_nolock` at `0x14000C50C`

## Function information

- **Entry address:** `0x14000C50C`
- **Name:** `write_double_translated_ansi_nolock`
- **Namespace:** `Global`
- **Signature:** `undefined8* write_double_translated_ansi_nolock(undefined8* param_1, uint4 param_2, uint1* param_3, uint8 param_4, crt::cached_ptd_host_* param_5)`
- **Body ranges:** `0x14000C50C-0x14000C99E`
- **Body address count:** `1171`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `unknown`

## Call relationships

- **Called functions:** `6`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [crt__cached_ptd_host__update_locale_slow.md](crt__cached_ptd_host__update_locale_slow.md) — `update_locale_slow` at `0x1400059B0`
- [acrt__WideCharToMultiByte.md](acrt__WideCharToMultiByte.md) — `WideCharToMultiByte` at `0x140005B68`
- [memcpy.md](memcpy.md) — `memcpy` at `0x1400072C0`
- [_mbtowc_internal.md](_mbtowc_internal.md) — `_mbtowc_internal` at `0x14000B4C0`
- [crt__mbstring____mbsrtowcs_utf8.md](crt__mbstring____mbsrtowcs_utf8.md) — `__mbsrtowcs_utf8` at `0x14000B878`
- [__security_check_cookie.md](__security_check_cookie.md) — `__security_check_cookie` at `0x14000D790`

### Calling functions

- [_write_nolock.md](_write_nolock.md) — `_write_nolock` at `0x14000CE58`

</details>

## Low p-code

- **Original instructions:** `304`
- **P-code instructions (operations):** `1400`

<details>
<summary>Expand low p-code</summary>

### `0x14000C50C` `MOV RAX,RSP`

```text
RAX = COPY(RSP)
```

### `0x14000C50F` `PUSH RBP`

```text
unique_4F900:8 = COPY(RBP)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000C510` `PUSH RSI`

```text
unique_4F900:8 = COPY(RSI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000C511` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000C512` `PUSH R12`

```text
unique_4F900:8 = COPY(R12)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000C514` `PUSH R13`

```text
unique_4F900:8 = COPY(R13)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000C516` `PUSH R14`

```text
unique_4F900:8 = COPY(R14)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000C518` `PUSH R15`

```text
unique_4F900:8 = COPY(R15)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000C51A` `LEA RBP,[RAX + -0x57]`

```text
unique_8F00:8 = INT_ADD(RAX, 0xFFFFFFFFFFFFFFA9:8)
RBP = COPY(unique_8F00:8)
```

### `0x14000C51E` `SUB RSP,0xd0`

```text
CF = INT_LESS(RSP, 0xD0:8)
OF = INT_SBORROW(RSP, 0xD0:8)
RSP = INT_SUB(RSP, 0xD0:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C525` `MOV qword ptr [RBP + -0x9],-0x2`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFF7:8)
unique_D500:8 = COPY(0xFFFFFFFFFFFFFFFE:8)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000C52D` `MOV qword ptr [RAX + 0x8],RBX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x8:8)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000C531` `MOV RAX,qword ptr [0x1400197e0]`

```text
RAX = COPY(ram[0x1400197E0]:8)
```

### `0x14000C538` `XOR RAX,RSP`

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

### `0x14000C53B` `MOV qword ptr [RBP + 0x17],RAX`

```text
unique_8F00:8 = INT_ADD(RBP, 0x17:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000C53F` `MOV RSI,R8`

```text
RSI = COPY(R8)
```

### `0x14000C542` `MOV qword ptr [RBP + -0x41],R8`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFBF:8)
unique_D500:8 = COPY(R8)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000C546` `MOVSXD R14,EDX`

```text
R14 = INT_SEXT(EDX)
```

### `0x14000C549` `MOV RBX,RCX`

```text
RBX = COPY(RCX)
```

### `0x14000C54C` `MOV RAX,qword ptr [RBP + 0x7f]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x7F:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000C550` `MOV qword ptr [RBP + -0x59],RAX`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFA7:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000C554` `MOV RAX,R14`

```text
RAX = COPY(R14)
```

### `0x14000C557` `MOV R13,R14`

```text
R13 = COPY(R14)
```

### `0x14000C55A` `SAR R13,0x6`

```text
unique_C3A00:4 = INT_AND(0x6:4, 0x3F:4)
unique_C3B00:8 = COPY(R13)
R13 = INT_SRIGHT(R13, unique_C3A00:4)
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
unique_58A00:1 = INT_SLESS(R13, 0x0:8)
unique_58B00:1 = BOOL_NEGATE(unique_58800:1)
unique_58C00:1 = INT_AND(unique_58B00:1, SF)
unique_58D00:1 = INT_AND(unique_58800:1, unique_58A00:1)
SF = INT_OR(unique_58C00:1, unique_58D00:1)
unique_59000:1 = INT_EQUAL(R13, 0x0:8)
unique_59100:1 = BOOL_NEGATE(unique_58800:1)
unique_59200:1 = INT_AND(unique_59100:1, ZF)
unique_59300:1 = INT_AND(unique_58800:1, unique_59000:1)
ZF = INT_OR(unique_59200:1, unique_59300:1)
unique_59500:8 = INT_AND(R13, 0xFF:8)
unique_59600:1 = POPCOUNT(unique_59500:8)
unique_59700:1 = INT_AND(unique_59600:1, 0x1:1)
unique_59900:1 = INT_EQUAL(unique_59700:1, 0x0:1)
unique_59A00:1 = BOOL_NEGATE(unique_58800:1)
unique_59B00:1 = INT_AND(unique_59A00:1, PF)
unique_59C00:1 = INT_AND(unique_58800:1, unique_59900:1)
PF = INT_OR(unique_59B00:1, unique_59C00:1)
```

### `0x14000C55E` `MOV qword ptr [RBP + -0x39],R13`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFC7:8)
unique_D500:8 = COPY(R13)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000C562` `LEA RCX,[0x140000000]`

```text
RCX = COPY(0x140000000:8)
```

### `0x14000C569` `AND EAX,0x3f`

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

### `0x14000C56C` `LEA R15,[RAX + RAX*0x8]`

```text
unique_9300:8 = INT_MULT(RAX, 0x8:8)
unique_9500:8 = INT_ADD(RAX, unique_9300:8)
R15 = COPY(unique_9500:8)
```

### `0x14000C570` `MOV RAX,qword ptr [RCX + R13*0x8 + 0x1a5d0]`

```text
unique_A700:8 = INT_ADD(0x1A5D0:8, RCX)
unique_A800:8 = INT_MULT(R13, 0x8:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23E00:8 = LOAD(ram, unique_AA00:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000C578` `MOV RAX,qword ptr [RAX + R15*0x8 + 0x28]`

```text
unique_9E00:8 = INT_ADD(0x28:8, RAX)
unique_9F00:8 = INT_MULT(R15, 0x8:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_23E00:8 = LOAD(ram, unique_A100:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000C57D` `MOV qword ptr [RBP + -0x19],RAX`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFE7:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000C581` `MOV R12D,R9D`

```text
R12D = COPY(R9D)
R12 = INT_ZEXT(R12D)
```

### `0x14000C584` `ADD R12,R8`

```text
CF = INT_CARRY(R12, R8)
OF = INT_SCARRY(R12, R8)
R12 = INT_ADD(R12, R8)
SF = INT_SLESS(R12, 0x0:8)
ZF = INT_EQUAL(R12, 0x0:8)
unique_58300:8 = INT_AND(R12, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C587` `MOV qword ptr [RBP + -0x61],R12`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFF9F:8)
unique_D500:8 = COPY(R12)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000C58B` `CALL qword ptr [0x14000e1b0]`

```text
unique_75000:8 = COPY(ram[0x14000E1B0]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000C591:8)
CALLIND(unique_75000:8)
```

### `0x14000C591` `MOV dword ptr [RBP + -0x49],EAX`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFB7:8)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000C594` `XOR EDI,EDI`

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

### `0x14000C596` `MOV R10,qword ptr [RBP + -0x59]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFA7:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
R10 = COPY(unique_23E00:8)
```

### `0x14000C59A` `CMP byte ptr [R10 + 0x28],DIL`

```text
unique_8F00:8 = INT_ADD(R10, 0x28:8)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
unique_79100:1 = COPY(unique_23B00:1)
CF = INT_LESS(unique_79100:1, DIL)
OF = INT_SBORROW(unique_79100:1, DIL)
unique_79300:1 = INT_SUB(unique_79100:1, DIL)
SF = INT_SLESS(unique_79300:1, 0x0:1)
ZF = INT_EQUAL(unique_79300:1, 0x0:1)
unique_58300:1 = INT_AND(unique_79300:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C59E` `JNZ 0x14000c5ac`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000C5AC]:8, unique_24F00:1)
```

### `0x14000C5A0` `MOV RCX,R10`

```text
RCX = COPY(R10)
```

### `0x14000C5A3` `CALL 0x1400059b0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000C5A8:8)
CALL(ram[0x1400059B0]:8)
```

### `0x14000C5A8` `MOV R10,qword ptr [RBP + -0x59]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFA7:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
R10 = COPY(unique_23E00:8)
```

### `0x14000C5AC` `MOV RCX,qword ptr [R10 + 0x18]`

```text
unique_8F00:8 = INT_ADD(R10, 0x18:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000C5B0` `MOV ECX,dword ptr [RCX + 0xc]`

```text
unique_8F00:8 = INT_ADD(RCX, 0xC:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x14000C5B3` `MOV dword ptr [RBP + -0x45],ECX`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFBB:8)
unique_D400:4 = COPY(ECX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000C5B6` `XOR EAX,EAX`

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

### `0x14000C5B8` `MOV qword ptr [RBX],RAX`

```text
unique_D500:8 = COPY(RAX)
STORE(ram, RBX, unique_D500:8)
```

### `0x14000C5BB` `MOV dword ptr [RBX + 0x8],EAX`

```text
unique_8F00:8 = INT_ADD(RBX, 0x8:8)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000C5BE` `CMP qword ptr [RBP + -0x41],R12`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFBF:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
unique_79A00:8 = COPY(unique_23E00:8)
CF = INT_LESS(unique_79A00:8, R12)
OF = INT_SBORROW(unique_79A00:8, R12)
unique_79C00:8 = INT_SUB(unique_79A00:8, R12)
SF = INT_SLESS(unique_79C00:8, 0x0:8)
ZF = INT_EQUAL(unique_79C00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79C00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C5C2` `JNC 0x14000c975`

```text
unique_24D00:1 = BOOL_NEGATE(CF)
CBRANCH(ram[0x14000C975]:8, unique_24D00:1)
```

### `0x14000C5C8` `MOV R11,R14`

```text
R11 = COPY(R14)
```

### `0x14000C5CB` `SAR R11,0x6`

```text
unique_C3A00:4 = INT_AND(0x6:4, 0x3F:4)
unique_C3B00:8 = COPY(R11)
R11 = INT_SRIGHT(R11, unique_C3A00:4)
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
unique_58A00:1 = INT_SLESS(R11, 0x0:8)
unique_58B00:1 = BOOL_NEGATE(unique_58800:1)
unique_58C00:1 = INT_AND(unique_58B00:1, SF)
unique_58D00:1 = INT_AND(unique_58800:1, unique_58A00:1)
SF = INT_OR(unique_58C00:1, unique_58D00:1)
unique_59000:1 = INT_EQUAL(R11, 0x0:8)
unique_59100:1 = BOOL_NEGATE(unique_58800:1)
unique_59200:1 = INT_AND(unique_59100:1, ZF)
unique_59300:1 = INT_AND(unique_58800:1, unique_59000:1)
ZF = INT_OR(unique_59200:1, unique_59300:1)
unique_59500:8 = INT_AND(R11, 0xFF:8)
unique_59600:1 = POPCOUNT(unique_59500:8)
unique_59700:1 = INT_AND(unique_59600:1, 0x1:1)
unique_59900:1 = INT_EQUAL(unique_59700:1, 0x0:1)
unique_59A00:1 = BOOL_NEGATE(unique_58800:1)
unique_59B00:1 = INT_AND(unique_59A00:1, PF)
unique_59C00:1 = INT_AND(unique_58800:1, unique_59900:1)
PF = INT_OR(unique_59B00:1, unique_59C00:1)
```

### `0x14000C5CF` `MOV qword ptr [RBP + -0x11],R11`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFEF:8)
unique_D500:8 = COPY(R11)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000C5D3` `MOV EDX,EDI`

```text
EDX = COPY(EDI)
RDX = INT_ZEXT(EDX)
```

### `0x14000C5D5` `MOV AL,byte ptr [RSI]`

```text
unique_23B00:1 = LOAD(ram, RSI)
AL = COPY(unique_23B00:1)
```

### `0x14000C5D7` `MOV byte ptr [RBP + -0x71],AL`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFF8F:8)
unique_D200:1 = COPY(AL)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x14000C5DA` `MOV dword ptr [RBP + -0x6d],EDI`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFF93:8)
unique_D400:4 = COPY(EDI)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000C5DD` `MOV R12D,0x1`

```text
R12 = COPY(0x1:8)
```

### `0x14000C5E3` `CMP ECX,0xfde9`

```text
unique_78200:4 = COPY(ECX)
CF = INT_LESS(unique_78200:4, 0xFDE9:4)
OF = INT_SBORROW(unique_78200:4, 0xFDE9:4)
unique_78400:4 = INT_SUB(unique_78200:4, 0xFDE9:4)
SF = INT_SLESS(unique_78400:4, 0x0:4)
ZF = INT_EQUAL(unique_78400:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C5E9` `JNZ 0x14000c77c`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000C77C]:8, unique_24F00:1)
```

### `0x14000C5EF` `MOV EDX,EDI`

```text
EDX = COPY(EDI)
RDX = INT_ZEXT(EDX)
```

### `0x14000C5F1` `MOV R14,RDI`

```text
R14 = COPY(RDI)
```

### `0x14000C5F4` `LEA R12,[0x140000000]`

```text
R12 = COPY(0x140000000:8)
```

### `0x14000C5FB` `LEA RCX,[0x3e + R15*0x8]`

```text
unique_9600:8 = INT_MULT(R15, 0x8:8)
unique_9800:8 = INT_ADD(0x3E:8, unique_9600:8)
RCX = COPY(unique_9800:8)
```

### `0x14000C603` `ADD RCX,qword ptr [R12 + R11*0x8 + 0x1a5d0]`

```text
unique_A700:8 = INT_ADD(0x1A5D0:8, R12)
unique_A800:8 = INT_MULT(R11, 0x8:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23E00:8 = LOAD(ram, unique_AA00:8)
CF = INT_CARRY(RCX, unique_23E00:8)
unique_23E00:8 = LOAD(ram, unique_AA00:8)
OF = INT_SCARRY(RCX, unique_23E00:8)
unique_23E00:8 = LOAD(ram, unique_AA00:8)
RCX = INT_ADD(RCX, unique_23E00:8)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C60B` `CMP byte ptr [RCX],DIL`

```text
unique_23B00:1 = LOAD(ram, RCX)
unique_79100:1 = COPY(unique_23B00:1)
CF = INT_LESS(unique_79100:1, DIL)
OF = INT_SBORROW(unique_79100:1, DIL)
unique_79300:1 = INT_SUB(unique_79100:1, DIL)
SF = INT_SLESS(unique_79300:1, 0x0:1)
ZF = INT_EQUAL(unique_79300:1, 0x0:1)
unique_58300:1 = INT_AND(unique_79300:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C60E` `JZ 0x14000c61e`

```text
CBRANCH(ram[0x14000C61E]:8, ZF)
```

### `0x14000C610` `INC EDX`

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

### `0x14000C612` `INC R14`

```text
OF = INT_SCARRY(R14, 0x1:8)
R14 = INT_ADD(R14, 0x1:8)
SF = INT_SLESS(R14, 0x0:8)
ZF = INT_EQUAL(R14, 0x0:8)
unique_58300:8 = INT_AND(R14, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C615` `INC RCX`

```text
OF = INT_SCARRY(RCX, 0x1:8)
RCX = INT_ADD(RCX, 0x1:8)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C618` `CMP R14,0x5`

```text
unique_78E00:8 = COPY(R14)
CF = INT_LESS(unique_78E00:8, 0x5:8)
OF = INT_SBORROW(unique_78E00:8, 0x5:8)
unique_79000:8 = INT_SUB(unique_78E00:8, 0x5:8)
SF = INT_SLESS(unique_79000:8, 0x0:8)
ZF = INT_EQUAL(unique_79000:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79000:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C61C` `JL 0x14000c60b`

```text
unique_25A00:1 = INT_NOTEQUAL(OF, SF)
CBRANCH(ram[0x14000C60B]:8, unique_25A00:1)
```

### `0x14000C61E` `TEST R14,R14`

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

### `0x14000C621` `JLE 0x14000c712`

```text
unique_25D00:1 = INT_NOTEQUAL(OF, SF)
unique_25F00:1 = BOOL_OR(ZF, unique_25D00:1)
CBRANCH(ram[0x14000C712]:8, unique_25F00:1)
```

### `0x14000C627` `MOV RAX,qword ptr [R12 + R13*0x8 + 0x1a5d0]`

```text
unique_A700:8 = INT_ADD(0x1A5D0:8, R12)
unique_A800:8 = INT_MULT(R13, 0x8:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23E00:8 = LOAD(ram, unique_AA00:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000C62F` `MOVZX ECX,byte ptr [RAX + R15*0x8 + 0x3e]`

```text
unique_9E00:8 = INT_ADD(0x3E:8, RAX)
unique_9F00:8 = INT_MULT(R15, 0x8:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_23B00:1 = LOAD(ram, unique_A100:8)
ECX = INT_ZEXT(unique_23B00:1)
RCX = INT_ZEXT(ECX)
```

### `0x14000C635` `MOVSX R12D,byte ptr [RCX + R12*0x1 + 0x19920]`

```text
unique_A700:8 = INT_ADD(0x19920:8, RCX)
unique_A800:8 = INT_MULT(R12, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
R12D = INT_SEXT(unique_23B00:1)
R12 = INT_ZEXT(R12D)
```

### `0x14000C63E` `INC R12D`

```text
OF = INT_SCARRY(R12D, 0x1:4)
R12D = INT_ADD(R12D, 0x1:4)
R12 = INT_ZEXT(R12D)
SF = INT_SLESS(R12D, 0x0:4)
ZF = INT_EQUAL(R12D, 0x0:4)
unique_58300:4 = INT_AND(R12D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C641` `MOV EAX,R12D`

```text
EAX = COPY(R12D)
RAX = INT_ZEXT(EAX)
```

### `0x14000C644` `SUB EAX,EDX`

```text
CF = INT_LESS(EAX, EDX)
OF = INT_SBORROW(EAX, EDX)
EAX = INT_SUB(EAX, EDX)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C646` `MOV dword ptr [RBP + -0x51],EAX`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFAF:8)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000C649` `MOV R8,qword ptr [RBP + -0x61]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFF9F:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
R8 = COPY(unique_23E00:8)
```

### `0x14000C64D` `SUB R8,RSI`

```text
CF = INT_LESS(R8, RSI)
OF = INT_SBORROW(R8, RSI)
R8 = INT_SUB(R8, RSI)
SF = INT_SLESS(R8, 0x0:8)
ZF = INT_EQUAL(R8, 0x0:8)
unique_58300:8 = INT_AND(R8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C650` `MOVSXD R9,EAX`

```text
R9 = INT_SEXT(EAX)
```

### `0x14000C653` `CMP R9,R8`

```text
unique_7A900:8 = COPY(R8)
CF = INT_LESS(R9, unique_7A900:8)
OF = INT_SBORROW(R9, unique_7A900:8)
unique_7AB00:8 = INT_SUB(R9, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C656` `JG 0x14000c8e9`

```text
unique_26000:1 = BOOL_NEGATE(ZF)
unique_26100:1 = INT_EQUAL(OF, SF)
unique_26300:1 = BOOL_AND(unique_26000:1, unique_26100:1)
CBRANCH(ram[0x14000C8E9]:8, unique_26300:1)
```

### `0x14000C65C` `MOV RCX,RDI`

```text
RCX = COPY(RDI)
```

### `0x14000C65F` `LEA R8,[0x140000000]`

```text
R8 = COPY(0x140000000:8)
```

### `0x14000C666` `LEA RDX,[0x3e + R15*0x8]`

```text
unique_9600:8 = INT_MULT(R15, 0x8:8)
unique_9800:8 = INT_ADD(0x3E:8, unique_9600:8)
RDX = COPY(unique_9800:8)
```

### `0x14000C66E` `ADD RDX,qword ptr [R8 + R11*0x8 + 0x1a5d0]`

```text
unique_A700:8 = INT_ADD(0x1A5D0:8, R8)
unique_A800:8 = INT_MULT(R11, 0x8:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23E00:8 = LOAD(ram, unique_AA00:8)
CF = INT_CARRY(RDX, unique_23E00:8)
unique_23E00:8 = LOAD(ram, unique_AA00:8)
OF = INT_SCARRY(RDX, unique_23E00:8)
unique_23E00:8 = LOAD(ram, unique_AA00:8)
RDX = INT_ADD(RDX, unique_23E00:8)
SF = INT_SLESS(RDX, 0x0:8)
ZF = INT_EQUAL(RDX, 0x0:8)
unique_58300:8 = INT_AND(RDX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C676` `MOV AL,byte ptr [RDX]`

```text
unique_23B00:1 = LOAD(ram, RDX)
AL = COPY(unique_23B00:1)
```

### `0x14000C678` `MOV byte ptr [RBP + RCX*0x1 + -0x1],AL`

```text
unique_9E00:8 = INT_ADD(0xFFFFFFFFFFFFFFFF:8, RBP)
unique_9F00:8 = INT_MULT(RCX, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D200:1 = COPY(AL)
STORE(ram, unique_A100:8, unique_D200:1)
```

### `0x14000C67C` `INC RCX`

```text
OF = INT_SCARRY(RCX, 0x1:8)
RCX = INT_ADD(RCX, 0x1:8)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C67F` `INC RDX`

```text
OF = INT_SCARRY(RDX, 0x1:8)
RDX = INT_ADD(RDX, 0x1:8)
SF = INT_SLESS(RDX, 0x0:8)
ZF = INT_EQUAL(RDX, 0x0:8)
unique_58300:8 = INT_AND(RDX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C682` `CMP RCX,R14`

```text
unique_7A900:8 = COPY(R14)
CF = INT_LESS(RCX, unique_7A900:8)
OF = INT_SBORROW(RCX, unique_7A900:8)
unique_7AB00:8 = INT_SUB(RCX, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C685` `JL 0x14000c676`

```text
unique_25A00:1 = INT_NOTEQUAL(OF, SF)
CBRANCH(ram[0x14000C676]:8, unique_25A00:1)
```

### `0x14000C687` `TEST R9,R9`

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

### `0x14000C68A` `JLE 0x14000c6a9`

```text
unique_25D00:1 = INT_NOTEQUAL(OF, SF)
unique_25F00:1 = BOOL_OR(ZF, unique_25D00:1)
CBRANCH(ram[0x14000C6A9]:8, unique_25F00:1)
```

### `0x14000C68C` `LEA RCX,[RBP + -0x1]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFFF:8)
RCX = COPY(unique_8F00:8)
```

### `0x14000C690` `ADD RCX,R14`

```text
CF = INT_CARRY(RCX, R14)
OF = INT_SCARRY(RCX, R14)
RCX = INT_ADD(RCX, R14)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C693` `MOV R8,R9`

```text
R8 = COPY(R9)
```

### `0x14000C696` `MOV RDX,RSI`

```text
RDX = COPY(RSI)
```

### `0x14000C699` `CALL 0x1400072c0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000C69E:8)
CALL(ram[0x1400072C0]:8)
```

### `0x14000C69E` `MOV R10,qword ptr [RBP + -0x59]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFA7:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
R10 = COPY(unique_23E00:8)
```

### `0x14000C6A2` `LEA R8,[0x140000000]`

```text
R8 = COPY(0x140000000:8)
```

### `0x14000C6A9` `MOV RDX,RDI`

```text
RDX = COPY(RDI)
```

### `0x14000C6AC` `LEA RCX,[RDX + R15*0x8]`

```text
unique_9300:8 = INT_MULT(R15, 0x8:8)
unique_9500:8 = INT_ADD(RDX, unique_9300:8)
RCX = COPY(unique_9500:8)
```

### `0x14000C6B0` `MOV RAX,qword ptr [R8 + R13*0x8 + 0x1a5d0]`

```text
unique_A700:8 = INT_ADD(0x1A5D0:8, R8)
unique_A800:8 = INT_MULT(R13, 0x8:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23E00:8 = LOAD(ram, unique_AA00:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000C6B8` `MOV byte ptr [RCX + RAX*0x1 + 0x3e],DIL`

```text
unique_9E00:8 = INT_ADD(0x3E:8, RCX)
unique_9F00:8 = INT_MULT(RAX, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D200:1 = COPY(DIL)
STORE(ram, unique_A100:8, unique_D200:1)
```

### `0x14000C6BD` `INC RDX`

```text
OF = INT_SCARRY(RDX, 0x1:8)
RDX = INT_ADD(RDX, 0x1:8)
SF = INT_SLESS(RDX, 0x0:8)
ZF = INT_EQUAL(RDX, 0x0:8)
unique_58300:8 = INT_AND(RDX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C6C0` `CMP RDX,R14`

```text
unique_7A900:8 = COPY(R14)
CF = INT_LESS(RDX, unique_7A900:8)
OF = INT_SBORROW(RDX, unique_7A900:8)
unique_7AB00:8 = INT_SUB(RDX, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C6C3` `JL 0x14000c6ac`

```text
unique_25A00:1 = INT_NOTEQUAL(OF, SF)
CBRANCH(ram[0x14000C6AC]:8, unique_25A00:1)
```

### `0x14000C6C5` `MOV qword ptr [RBP + -0x31],RDI`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFCF:8)
unique_D500:8 = COPY(RDI)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000C6C9` `LEA RAX,[RBP + -0x1]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFFF:8)
RAX = COPY(unique_8F00:8)
```

### `0x14000C6CD` `MOV qword ptr [RBP + -0x29],RAX`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFD7:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000C6D1` `MOV EAX,EDI`

```text
EAX = COPY(EDI)
RAX = INT_ZEXT(EAX)
```

### `0x14000C6D3` `CMP R12D,0x4`

```text
unique_78B00:4 = COPY(R12D)
CF = INT_LESS(unique_78B00:4, 0x4:4)
OF = INT_SBORROW(unique_78B00:4, 0x4:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x4:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C6D7` `SETZ AL`

```text
AL = COPY(ZF)
```

### `0x14000C6DA` `INC EAX`

```text
OF = INT_SCARRY(EAX, 0x1:4)
EAX = INT_ADD(EAX, 0x1:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C6DC` `MOV R12D,EAX`

```text
R12D = COPY(EAX)
R12 = INT_ZEXT(R12D)
```

### `0x14000C6DF` `MOV R8D,EAX`

```text
R8D = COPY(EAX)
R8 = INT_ZEXT(R8D)
```

### `0x14000C6E2` `MOV qword ptr [RSP + 0x20],R10`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(R10)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000C6E7` `LEA R9,[RBP + -0x31]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFCF:8)
R9 = COPY(unique_8F00:8)
```

### `0x14000C6EB` `LEA RDX,[RBP + -0x29]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFD7:8)
RDX = COPY(unique_8F00:8)
```

### `0x14000C6EF` `LEA RCX,[RBP + -0x6d]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFF93:8)
RCX = COPY(unique_8F00:8)
```

### `0x14000C6F3` `CALL 0x14000b878`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000C6F8:8)
CALL(ram[0x14000B878]:8)
```

### `0x14000C6F8` `CMP RAX,-0x1`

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

### `0x14000C6FC` `JZ 0x14000c975`

```text
CBRANCH(ram[0x14000C975]:8, ZF)
```

### `0x14000C702` `MOV EAX,dword ptr [RBP + -0x51]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFAF:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000C705` `DEC EAX`

```text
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

### `0x14000C707` `MOVSXD RCX,EAX`

```text
RCX = INT_SEXT(EAX)
```

### `0x14000C70A` `ADD RSI,RCX`

```text
CF = INT_CARRY(RSI, RCX)
OF = INT_SCARRY(RSI, RCX)
RSI = INT_ADD(RSI, RCX)
SF = INT_SLESS(RSI, 0x0:8)
ZF = INT_EQUAL(RSI, 0x0:8)
unique_58300:8 = INT_AND(RSI, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C70D` `JMP 0x14000c814`

```text
BRANCH(ram[0x14000C814]:8)
```

### `0x14000C712` `MOVZX EAX,byte ptr [RSI]`

```text
unique_23B00:1 = LOAD(ram, RSI)
EAX = INT_ZEXT(unique_23B00:1)
RAX = INT_ZEXT(EAX)
```

### `0x14000C715` `MOVSX R13,byte ptr [RAX + R12*0x1 + 0x19920]`

```text
unique_A700:8 = INT_ADD(0x19920:8, RAX)
unique_A800:8 = INT_MULT(R12, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
R13 = INT_SEXT(unique_23B00:1)
```

### `0x14000C71E` `LEA ECX,[R13 + 0x1]`

```text
unique_8F00:8 = INT_ADD(R13, 0x1:8)
ECX = SUBPIECE(unique_8F00:8, 0x0:4)
RCX = INT_ZEXT(ECX)
```

### `0x14000C722` `MOV R9,qword ptr [RBP + -0x61]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFF9F:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
R9 = COPY(unique_23E00:8)
```

### `0x14000C726` `SUB R9,RSI`

```text
CF = INT_LESS(R9, RSI)
OF = INT_SBORROW(R9, RSI)
R9 = INT_SUB(R9, RSI)
SF = INT_SLESS(R9, 0x0:8)
ZF = INT_EQUAL(R9, 0x0:8)
unique_58300:8 = INT_AND(R9, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C729` `MOVSXD RAX,ECX`

```text
RAX = INT_SEXT(ECX)
```

### `0x14000C72C` `CMP RAX,R9`

```text
unique_7A900:8 = COPY(R9)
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

### `0x14000C72F` `JG 0x14000c91f`

```text
unique_26000:1 = BOOL_NEGATE(ZF)
unique_26100:1 = INT_EQUAL(OF, SF)
unique_26300:1 = BOOL_AND(unique_26000:1, unique_26100:1)
CBRANCH(ram[0x14000C91F]:8, unique_26300:1)
```

### `0x14000C735` `MOV qword ptr [RBP + -0x51],RDI`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFAF:8)
unique_D500:8 = COPY(RDI)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000C739` `MOV qword ptr [RBP + -0x21],RSI`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFDF:8)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000C73D` `MOV EAX,EDI`

```text
EAX = COPY(EDI)
RAX = INT_ZEXT(EAX)
```

### `0x14000C73F` `CMP ECX,0x4`

```text
unique_78B00:4 = COPY(ECX)
CF = INT_LESS(unique_78B00:4, 0x4:4)
OF = INT_SBORROW(unique_78B00:4, 0x4:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x4:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C742` `SETZ AL`

```text
AL = COPY(ZF)
```

### `0x14000C745` `INC EAX`

```text
OF = INT_SCARRY(EAX, 0x1:4)
EAX = INT_ADD(EAX, 0x1:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C747` `MOV R14D,EAX`

```text
R14D = COPY(EAX)
R14 = INT_ZEXT(R14D)
```

### `0x14000C74A` `MOV R8D,EAX`

```text
R8D = COPY(EAX)
R8 = INT_ZEXT(R8D)
```

### `0x14000C74D` `MOV qword ptr [RSP + 0x20],R10`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(R10)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000C752` `LEA R9,[RBP + -0x51]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFAF:8)
R9 = COPY(unique_8F00:8)
```

### `0x14000C756` `LEA RDX,[RBP + -0x21]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFDF:8)
RDX = COPY(unique_8F00:8)
```

### `0x14000C75A` `LEA RCX,[RBP + -0x6d]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFF93:8)
RCX = COPY(unique_8F00:8)
```

### `0x14000C75E` `CALL 0x14000b878`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000C763:8)
CALL(ram[0x14000B878]:8)
```

### `0x14000C763` `CMP RAX,-0x1`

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

### `0x14000C767` `JZ 0x14000c975`

```text
CBRANCH(ram[0x14000C975]:8, ZF)
```

### `0x14000C76D` `ADD RSI,R13`

```text
CF = INT_CARRY(RSI, R13)
OF = INT_SCARRY(RSI, R13)
RSI = INT_ADD(RSI, R13)
SF = INT_SLESS(RSI, 0x0:8)
ZF = INT_EQUAL(RSI, 0x0:8)
unique_58300:8 = INT_AND(RSI, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C770` `MOV R12D,R14D`

```text
R12D = COPY(R14D)
R12 = INT_ZEXT(R12D)
```

### `0x14000C773` `MOV R13,qword ptr [RBP + -0x39]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFC7:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
R13 = COPY(unique_23E00:8)
```

### `0x14000C777` `JMP 0x14000c814`

```text
BRANCH(ram[0x14000C814]:8)
```

### `0x14000C77C` `LEA R11,[0x140000000]`

```text
R11 = COPY(0x140000000:8)
```

### `0x14000C783` `MOV R8,qword ptr [R11 + R13*0x8 + 0x1a5d0]`

```text
unique_A700:8 = INT_ADD(0x1A5D0:8, R11)
unique_A800:8 = INT_MULT(R13, 0x8:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23E00:8 = LOAD(ram, unique_AA00:8)
R8 = COPY(unique_23E00:8)
```

### `0x14000C78B` `MOV CL,byte ptr [R8 + R15*0x8 + 0x3d]`

```text
unique_9E00:8 = INT_ADD(0x3D:8, R8)
unique_9F00:8 = INT_MULT(R15, 0x8:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_23B00:1 = LOAD(ram, unique_A100:8)
CL = COPY(unique_23B00:1)
```

### `0x14000C790` `TEST CL,0x4`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D2700:1 = INT_AND(CL, 0x4:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C793` `JZ 0x14000c7b6`

```text
CBRANCH(ram[0x14000C7B6]:8, ZF)
```

### `0x14000C795` `MOV AL,byte ptr [R8 + R15*0x8 + 0x3e]`

```text
unique_9E00:8 = INT_ADD(0x3E:8, R8)
unique_9F00:8 = INT_MULT(R15, 0x8:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_23B00:1 = LOAD(ram, unique_A100:8)
AL = COPY(unique_23B00:1)
```

### `0x14000C79A` `MOV byte ptr [RBP + 0x7],AL`

```text
unique_8F00:8 = INT_ADD(RBP, 0x7:8)
unique_D200:1 = COPY(AL)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x14000C79D` `MOV AL,byte ptr [RSI]`

```text
unique_23B00:1 = LOAD(ram, RSI)
AL = COPY(unique_23B00:1)
```

### `0x14000C79F` `MOV byte ptr [RBP + 0x8],AL`

```text
unique_8F00:8 = INT_ADD(RBP, 0x8:8)
unique_D200:1 = COPY(AL)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x14000C7A2` `AND CL,0xfb`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
CL = INT_AND(CL, 0xFB:1)
SF = INT_SLESS(CL, 0x0:1)
ZF = INT_EQUAL(CL, 0x0:1)
unique_58300:1 = INT_AND(CL, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C7A5` `MOV byte ptr [R8 + R15*0x8 + 0x3d],CL`

```text
unique_9E00:8 = INT_ADD(0x3D:8, R8)
unique_9F00:8 = INT_MULT(R15, 0x8:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D200:1 = COPY(CL)
STORE(ram, unique_A100:8, unique_D200:1)
```

### `0x14000C7AA` `MOV R8D,0x2`

```text
R8 = COPY(0x2:8)
```

### `0x14000C7B0` `LEA RDX,[RBP + 0x7]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x7:8)
RDX = COPY(unique_8F00:8)
```

### `0x14000C7B4` `JMP 0x14000c7ff`

```text
BRANCH(ram[0x14000C7FF]:8)
```

### `0x14000C7B6` `MOVZX R9D,byte ptr [RSI]`

```text
unique_23B00:1 = LOAD(ram, RSI)
R9D = INT_ZEXT(unique_23B00:1)
R9 = INT_ZEXT(R9D)
```

### `0x14000C7BA` `MOV RAX,qword ptr [R10 + 0x18]`

```text
unique_8F00:8 = INT_ADD(R10, 0x18:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000C7BE` `MOV RCX,qword ptr [RAX]`

```text
unique_23E00:8 = LOAD(ram, RAX)
RCX = COPY(unique_23E00:8)
```

### `0x14000C7C1` `CMP word ptr [RCX + R9*0x2],DI`

```text
unique_9300:8 = INT_MULT(R9, 0x2:8)
unique_9500:8 = INT_ADD(RCX, unique_9300:8)
unique_23C00:2 = LOAD(ram, unique_9500:8)
unique_79400:2 = COPY(unique_23C00:2)
CF = INT_LESS(unique_79400:2, DI)
OF = INT_SBORROW(unique_79400:2, DI)
unique_79600:2 = INT_SUB(unique_79400:2, DI)
SF = INT_SLESS(unique_79600:2, 0x0:2)
ZF = INT_EQUAL(unique_79600:2, 0x0:2)
unique_58300:2 = INT_AND(unique_79600:2, 0xFF:2)
unique_58400:1 = POPCOUNT(unique_58300:2)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C7C6` `JGE 0x14000c7f9`

```text
unique_25C00:1 = INT_EQUAL(OF, SF)
CBRANCH(ram[0x14000C7F9]:8, unique_25C00:1)
```

### `0x14000C7C8` `LEA R14,[RSI + 0x1]`

```text
unique_8F00:8 = INT_ADD(RSI, 0x1:8)
R14 = COPY(unique_8F00:8)
```

### `0x14000C7CC` `CMP R14,qword ptr [RBP + -0x61]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFF9F:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
unique_7A900:8 = COPY(unique_23E00:8)
CF = INT_LESS(R14, unique_7A900:8)
OF = INT_SBORROW(R14, unique_7A900:8)
unique_7AB00:8 = INT_SUB(R14, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C7D0` `JNC 0x14000c952`

```text
unique_24D00:1 = BOOL_NEGATE(CF)
CBRANCH(ram[0x14000C952]:8, unique_24D00:1)
```

### `0x14000C7D6` `MOV R9,R10`

```text
R9 = COPY(R10)
```

### `0x14000C7D9` `MOV R8D,0x2`

```text
R8 = COPY(0x2:8)
```

### `0x14000C7DF` `MOV RDX,RSI`

```text
RDX = COPY(RSI)
```

### `0x14000C7E2` `LEA RCX,[RBP + -0x6d]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFF93:8)
RCX = COPY(unique_8F00:8)
```

### `0x14000C7E6` `CALL 0x14000b4c0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000C7EB:8)
CALL(ram[0x14000B4C0]:8)
```

### `0x14000C7EB` `CMP EAX,-0x1`

```text
unique_78B00:4 = COPY(EAX)
CF = INT_LESS(unique_78B00:4, 0xFFFFFFFF:4)
OF = INT_SBORROW(unique_78B00:4, 0xFFFFFFFF:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0xFFFFFFFF:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C7EE` `JZ 0x14000c975`

```text
CBRANCH(ram[0x14000C975]:8, ZF)
```

### `0x14000C7F4` `MOV RSI,R14`

```text
RSI = COPY(R14)
```

### `0x14000C7F7` `JMP 0x14000c814`

```text
BRANCH(ram[0x14000C814]:8)
```

### `0x14000C7F9` `MOV R8,R12`

```text
R8 = COPY(R12)
```

### `0x14000C7FC` `MOV RDX,RSI`

```text
RDX = COPY(RSI)
```

### `0x14000C7FF` `MOV R9,R10`

```text
R9 = COPY(R10)
```

### `0x14000C802` `LEA RCX,[RBP + -0x6d]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFF93:8)
RCX = COPY(unique_8F00:8)
```

### `0x14000C806` `CALL 0x14000b4c0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000C80B:8)
CALL(ram[0x14000B4C0]:8)
```

### `0x14000C80B` `CMP EAX,-0x1`

```text
unique_78B00:4 = COPY(EAX)
CF = INT_LESS(unique_78B00:4, 0xFFFFFFFF:4)
OF = INT_SBORROW(unique_78B00:4, 0xFFFFFFFF:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0xFFFFFFFF:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C80E` `JZ 0x14000c975`

```text
CBRANCH(ram[0x14000C975]:8, ZF)
```

### `0x14000C814` `INC RSI`

```text
OF = INT_SCARRY(RSI, 0x1:8)
RSI = INT_ADD(RSI, 0x1:8)
SF = INT_SLESS(RSI, 0x0:8)
ZF = INT_EQUAL(RSI, 0x0:8)
unique_58300:8 = INT_AND(RSI, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C817` `MOV qword ptr [RSP + 0x38],RDI`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_D500:8 = COPY(RDI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000C81C` `MOV qword ptr [RSP + 0x30],RDI`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D500:8 = COPY(RDI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000C821` `MOV dword ptr [RSP + 0x28],0x5`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D400:4 = COPY(0x5:4)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x14000C829` `LEA RAX,[RBP + 0xf]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xF:8)
RAX = COPY(unique_8F00:8)
```

### `0x14000C82D` `MOV qword ptr [RSP + 0x20],RAX`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000C832` `MOV R9D,R12D`

```text
R9D = COPY(R12D)
R9 = INT_ZEXT(R9D)
```

### `0x14000C835` `LEA R8,[RBP + -0x6d]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFF93:8)
R8 = COPY(unique_8F00:8)
```

### `0x14000C839` `XOR EDX,EDX`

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

### `0x14000C83B` `MOV ECX,dword ptr [RBP + -0x49]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFB7:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x14000C83E` `CALL 0x140005b68`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000C843:8)
CALL(ram[0x140005B68]:8)
```

### `0x14000C843` `MOV R14D,EAX`

```text
R14D = COPY(EAX)
R14 = INT_ZEXT(R14D)
```

### `0x14000C846` `TEST EAX,EAX`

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

### `0x14000C848` `JZ 0x14000c975`

```text
CBRANCH(ram[0x14000C975]:8, ZF)
```

### `0x14000C84E` `MOV dword ptr [RBP + -0x69],EDI`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFF97:8)
unique_D400:4 = COPY(EDI)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000C851` `MOV qword ptr [RSP + 0x20],RDI`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RDI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000C856` `LEA R9,[RBP + -0x69]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFF97:8)
R9 = COPY(unique_8F00:8)
```

### `0x14000C85A` `MOV R8D,EAX`

```text
R8D = COPY(EAX)
R8 = INT_ZEXT(R8D)
```

### `0x14000C85D` `LEA RDX,[RBP + 0xf]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xF:8)
RDX = COPY(unique_8F00:8)
```

### `0x14000C861` `MOV R12,qword ptr [RBP + -0x19]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFE7:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
R12 = COPY(unique_23E00:8)
```

### `0x14000C865` `MOV RCX,R12`

```text
RCX = COPY(R12)
```

### `0x14000C868` `CALL qword ptr [0x14000e1a8]`

```text
unique_75000:8 = COPY(ram[0x14000E1A8]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000C86E:8)
CALLIND(unique_75000:8)
```

### `0x14000C86E` `TEST EAX,EAX`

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

### `0x14000C870` `JZ 0x14000c96d`

```text
CBRANCH(ram[0x14000C96D]:8, ZF)
```

### `0x14000C876` `MOV EDX,dword ptr [RBX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x8:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EDX = COPY(unique_23D00:4)
RDX = INT_ZEXT(EDX)
```

### `0x14000C879` `SUB EDX,dword ptr [RBP + -0x41]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFBF:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
CF = INT_LESS(EDX, unique_23D00:4)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
OF = INT_SBORROW(EDX, unique_23D00:4)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EDX = INT_SUB(EDX, unique_23D00:4)
RDX = INT_ZEXT(EDX)
SF = INT_SLESS(EDX, 0x0:4)
ZF = INT_EQUAL(EDX, 0x0:4)
unique_58300:4 = INT_AND(EDX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C87C` `ADD EDX,ESI`

```text
CF = INT_CARRY(EDX, ESI)
OF = INT_SCARRY(EDX, ESI)
EDX = INT_ADD(EDX, ESI)
RDX = INT_ZEXT(EDX)
SF = INT_SLESS(EDX, 0x0:4)
ZF = INT_EQUAL(EDX, 0x0:4)
unique_58300:4 = INT_AND(EDX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C87E` `MOV dword ptr [RBX + 0x4],EDX`

```text
unique_8F00:8 = INT_ADD(RBX, 0x4:8)
unique_D400:4 = COPY(EDX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000C881` `CMP dword ptr [RBP + -0x69],R14D`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFF97:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
unique_79700:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_79700:4, R14D)
OF = INT_SBORROW(unique_79700:4, R14D)
unique_79900:4 = INT_SUB(unique_79700:4, R14D)
SF = INT_SLESS(unique_79900:4, 0x0:4)
ZF = INT_EQUAL(unique_79900:4, 0x0:4)
unique_58300:4 = INT_AND(unique_79900:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C885` `JC 0x14000c975`

```text
CBRANCH(ram[0x14000C975]:8, CF)
```

### `0x14000C88B` `CMP byte ptr [RBP + -0x71],0xa`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFF8F:8)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
unique_77C00:1 = COPY(unique_23B00:1)
CF = INT_LESS(unique_77C00:1, 0xA:1)
OF = INT_SBORROW(unique_77C00:1, 0xA:1)
unique_77E00:1 = INT_SUB(unique_77C00:1, 0xA:1)
SF = INT_SLESS(unique_77E00:1, 0x0:1)
ZF = INT_EQUAL(unique_77E00:1, 0x0:1)
unique_58300:1 = INT_AND(unique_77E00:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C88F` `JNZ 0x14000c8cf`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000C8CF]:8, unique_24F00:1)
```

### `0x14000C891` `MOV EAX,0xd`

```text
RAX = COPY(0xD:8)
```

### `0x14000C896` `MOV word ptr [RBP + -0x71],AX`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFF8F:8)
unique_D300:2 = COPY(AX)
STORE(ram, unique_8F00:8, unique_D300:2)
```

### `0x14000C89A` `MOV qword ptr [RSP + 0x20],RDI`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RDI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000C89F` `LEA R9,[RBP + -0x69]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFF97:8)
R9 = COPY(unique_8F00:8)
```

### `0x14000C8A3` `LEA R8D,[RAX + -0xc]`

```text
unique_8F00:8 = INT_ADD(RAX, 0xFFFFFFFFFFFFFFF4:8)
R8D = SUBPIECE(unique_8F00:8, 0x0:4)
R8 = INT_ZEXT(R8D)
```

### `0x14000C8A7` `LEA RDX,[RBP + -0x71]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFF8F:8)
RDX = COPY(unique_8F00:8)
```

### `0x14000C8AB` `MOV RCX,R12`

```text
RCX = COPY(R12)
```

### `0x14000C8AE` `CALL qword ptr [0x14000e1a8]`

```text
unique_75000:8 = COPY(ram[0x14000E1A8]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000C8B4:8)
CALLIND(unique_75000:8)
```

### `0x14000C8B4` `TEST EAX,EAX`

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

### `0x14000C8B6` `JZ 0x14000c96d`

```text
CBRANCH(ram[0x14000C96D]:8, ZF)
```

### `0x14000C8BC` `CMP dword ptr [RBP + -0x69],0x1`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFF97:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
unique_78B00:4 = COPY(unique_23D00:4)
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

### `0x14000C8C0` `JC 0x14000c975`

```text
CBRANCH(ram[0x14000C975]:8, CF)
```

### `0x14000C8C6` `INC dword ptr [RBX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x8:8)
unique_D400:4 = LOAD(ram, unique_8F00:8)
OF = INT_SCARRY(unique_D400:4, 0x1:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_D400:4 = INT_ADD(unique_D400:4, 0x1:4)
STORE(ram, unique_8F00:8, unique_D400:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
SF = INT_SLESS(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
ZF = INT_EQUAL(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_58300:4 = INT_AND(unique_D400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C8C9` `INC dword ptr [RBX + 0x4]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x4:8)
unique_D400:4 = LOAD(ram, unique_8F00:8)
OF = INT_SCARRY(unique_D400:4, 0x1:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_D400:4 = INT_ADD(unique_D400:4, 0x1:4)
STORE(ram, unique_8F00:8, unique_D400:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
SF = INT_SLESS(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
ZF = INT_EQUAL(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_58300:4 = INT_AND(unique_D400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C8CC` `MOV EDX,dword ptr [RBX + 0x4]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x4:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EDX = COPY(unique_23D00:4)
RDX = INT_ZEXT(EDX)
```

### `0x14000C8CF` `CMP RSI,qword ptr [RBP + -0x61]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFF9F:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
unique_7A900:8 = COPY(unique_23E00:8)
CF = INT_LESS(RSI, unique_7A900:8)
OF = INT_SBORROW(RSI, unique_7A900:8)
unique_7AB00:8 = INT_SUB(RSI, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C8D3` `JNC 0x14000c975`

```text
unique_24D00:1 = BOOL_NEGATE(CF)
CBRANCH(ram[0x14000C975]:8, unique_24D00:1)
```

### `0x14000C8D9` `MOV R10,qword ptr [RBP + -0x59]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFA7:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
R10 = COPY(unique_23E00:8)
```

### `0x14000C8DD` `MOV R11,qword ptr [RBP + -0x11]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFEF:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
R11 = COPY(unique_23E00:8)
```

### `0x14000C8E1` `MOV ECX,dword ptr [RBP + -0x45]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFBB:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x14000C8E4` `JMP 0x14000c5d5`

```text
BRANCH(ram[0x14000C5D5]:8)
```

### `0x14000C8E9` `TEST R8,R8`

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

### `0x14000C8EC` `JLE 0x14000c919`

```text
unique_25D00:1 = INT_NOTEQUAL(OF, SF)
unique_25F00:1 = BOOL_OR(ZF, unique_25D00:1)
CBRANCH(ram[0x14000C919]:8, unique_25F00:1)
```

### `0x14000C8EE` `SUB RSI,R14`

```text
CF = INT_LESS(RSI, R14)
OF = INT_SBORROW(RSI, R14)
RSI = INT_SUB(RSI, R14)
SF = INT_SLESS(RSI, 0x0:8)
ZF = INT_EQUAL(RSI, 0x0:8)
unique_58300:8 = INT_AND(RSI, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C8F1` `LEA R9,[0x140000000]`

```text
R9 = COPY(0x140000000:8)
```

### `0x14000C8F8` `LEA RDX,[R14 + R15*0x8]`

```text
unique_9300:8 = INT_MULT(R15, 0x8:8)
unique_9500:8 = INT_ADD(R14, unique_9300:8)
RDX = COPY(unique_9500:8)
```

### `0x14000C8FC` `MOV RCX,qword ptr [R9 + R13*0x8 + 0x1a5d0]`

```text
unique_A700:8 = INT_ADD(0x1A5D0:8, R9)
unique_A800:8 = INT_MULT(R13, 0x8:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23E00:8 = LOAD(ram, unique_AA00:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000C904` `MOV AL,byte ptr [RSI + R14*0x1]`

```text
unique_9300:8 = INT_MULT(R14, 0x1:8)
unique_9500:8 = INT_ADD(RSI, unique_9300:8)
unique_23B00:1 = LOAD(ram, unique_9500:8)
AL = COPY(unique_23B00:1)
```

### `0x14000C908` `MOV byte ptr [RDX + RCX*0x1 + 0x3e],AL`

```text
unique_9E00:8 = INT_ADD(0x3E:8, RDX)
unique_9F00:8 = INT_MULT(RCX, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D200:1 = COPY(AL)
STORE(ram, unique_A100:8, unique_D200:1)
```

### `0x14000C90C` `INC EDI`

```text
OF = INT_SCARRY(EDI, 0x1:4)
EDI = INT_ADD(EDI, 0x1:4)
RDI = INT_ZEXT(EDI)
SF = INT_SLESS(EDI, 0x0:4)
ZF = INT_EQUAL(EDI, 0x0:4)
unique_58300:4 = INT_AND(EDI, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C90E` `INC R14`

```text
OF = INT_SCARRY(R14, 0x1:8)
R14 = INT_ADD(R14, 0x1:8)
SF = INT_SLESS(R14, 0x0:8)
ZF = INT_EQUAL(R14, 0x0:8)
unique_58300:8 = INT_AND(R14, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C911` `MOVSXD RAX,EDI`

```text
RAX = INT_SEXT(EDI)
```

### `0x14000C914` `CMP RAX,R8`

```text
unique_7A900:8 = COPY(R8)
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

### `0x14000C917` `JL 0x14000c8f8`

```text
unique_25A00:1 = INT_NOTEQUAL(OF, SF)
CBRANCH(ram[0x14000C8F8]:8, unique_25A00:1)
```

### `0x14000C919` `ADD dword ptr [RBX + 0x4],R8D`

```text
unique_8F00:8 = INT_ADD(RBX, 0x4:8)
unique_D400:4 = LOAD(ram, unique_8F00:8)
CF = INT_CARRY(unique_D400:4, R8D)
unique_D400:4 = LOAD(ram, unique_8F00:8)
OF = INT_SCARRY(unique_D400:4, R8D)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_D400:4 = INT_ADD(unique_D400:4, R8D)
STORE(ram, unique_8F00:8, unique_D400:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
SF = INT_SLESS(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
ZF = INT_EQUAL(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_58300:4 = INT_AND(unique_D400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C91D` `JMP 0x14000c975`

```text
BRANCH(ram[0x14000C975]:8)
```

### `0x14000C91F` `TEST R9,R9`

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

### `0x14000C922` `JLE 0x14000c94c`

```text
unique_25D00:1 = INT_NOTEQUAL(OF, SF)
unique_25F00:1 = BOOL_OR(ZF, unique_25D00:1)
CBRANCH(ram[0x14000C94C]:8, unique_25F00:1)
```

### `0x14000C924` `MOV R8,RDI`

```text
R8 = COPY(RDI)
```

### `0x14000C927` `MOV R10,qword ptr [RBP + -0x39]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFC7:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
R10 = COPY(unique_23E00:8)
```

### `0x14000C92B` `LEA RDX,[R8 + R15*0x8]`

```text
unique_9300:8 = INT_MULT(R15, 0x8:8)
unique_9500:8 = INT_ADD(R8, unique_9300:8)
RDX = COPY(unique_9500:8)
```

### `0x14000C92F` `MOV RCX,qword ptr [R12 + R10*0x8 + 0x1a5d0]`

```text
unique_A700:8 = INT_ADD(0x1A5D0:8, R12)
unique_A800:8 = INT_MULT(R10, 0x8:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23E00:8 = LOAD(ram, unique_AA00:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000C937` `MOV AL,byte ptr [R8 + RSI*0x1]`

```text
unique_9300:8 = INT_MULT(RSI, 0x1:8)
unique_9500:8 = INT_ADD(R8, unique_9300:8)
unique_23B00:1 = LOAD(ram, unique_9500:8)
AL = COPY(unique_23B00:1)
```

### `0x14000C93B` `MOV byte ptr [RDX + RCX*0x1 + 0x3e],AL`

```text
unique_9E00:8 = INT_ADD(0x3E:8, RDX)
unique_9F00:8 = INT_MULT(RCX, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D200:1 = COPY(AL)
STORE(ram, unique_A100:8, unique_D200:1)
```

### `0x14000C93F` `INC EDI`

```text
OF = INT_SCARRY(EDI, 0x1:4)
EDI = INT_ADD(EDI, 0x1:4)
RDI = INT_ZEXT(EDI)
SF = INT_SLESS(EDI, 0x0:4)
ZF = INT_EQUAL(EDI, 0x0:4)
unique_58300:4 = INT_AND(EDI, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C941` `INC R8`

```text
OF = INT_SCARRY(R8, 0x1:8)
R8 = INT_ADD(R8, 0x1:8)
SF = INT_SLESS(R8, 0x0:8)
ZF = INT_EQUAL(R8, 0x0:8)
unique_58300:8 = INT_AND(R8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C944` `MOVSXD RAX,EDI`

```text
RAX = INT_SEXT(EDI)
```

### `0x14000C947` `CMP RAX,R9`

```text
unique_7A900:8 = COPY(R9)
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

### `0x14000C94A` `JL 0x14000c92b`

```text
unique_25A00:1 = INT_NOTEQUAL(OF, SF)
CBRANCH(ram[0x14000C92B]:8, unique_25A00:1)
```

### `0x14000C94C` `ADD dword ptr [RBX + 0x4],R9D`

```text
unique_8F00:8 = INT_ADD(RBX, 0x4:8)
unique_D400:4 = LOAD(ram, unique_8F00:8)
CF = INT_CARRY(unique_D400:4, R9D)
unique_D400:4 = LOAD(ram, unique_8F00:8)
OF = INT_SCARRY(unique_D400:4, R9D)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_D400:4 = INT_ADD(unique_D400:4, R9D)
STORE(ram, unique_8F00:8, unique_D400:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
SF = INT_SLESS(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
ZF = INT_EQUAL(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_58300:4 = INT_AND(unique_D400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C950` `JMP 0x14000c975`

```text
BRANCH(ram[0x14000C975]:8)
```

### `0x14000C952` `MOV byte ptr [R8 + R15*0x8 + 0x3e],R9B`

```text
unique_9E00:8 = INT_ADD(0x3E:8, R8)
unique_9F00:8 = INT_MULT(R15, 0x8:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D200:1 = COPY(R9B)
STORE(ram, unique_A100:8, unique_D200:1)
```

### `0x14000C957` `MOV RAX,qword ptr [R11 + R13*0x8 + 0x1a5d0]`

```text
unique_A700:8 = INT_ADD(0x1A5D0:8, R11)
unique_A800:8 = INT_MULT(R13, 0x8:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23E00:8 = LOAD(ram, unique_AA00:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000C95F` `OR byte ptr [RAX + R15*0x8 + 0x3d],0x4`

```text
unique_9E00:8 = INT_ADD(0x3D:8, RAX)
unique_9F00:8 = INT_MULT(R15, 0x8:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D200:1 = LOAD(ram, unique_A100:8)
unique_D200:1 = INT_OR(unique_D200:1, 0x4:1)
STORE(ram, unique_A100:8, unique_D200:1)
unique_D200:1 = LOAD(ram, unique_A100:8)
SF = INT_SLESS(unique_D200:1, 0x0:1)
unique_D200:1 = LOAD(ram, unique_A100:8)
ZF = INT_EQUAL(unique_D200:1, 0x0:1)
unique_D200:1 = LOAD(ram, unique_A100:8)
unique_58300:1 = INT_AND(unique_D200:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C965` `LEA EAX,[RDX + 0x1]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x1:8)
EAX = SUBPIECE(unique_8F00:8, 0x0:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000C968` `MOV dword ptr [RBX + 0x4],EAX`

```text
unique_8F00:8 = INT_ADD(RBX, 0x4:8)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000C96B` `JMP 0x14000c975`

```text
BRANCH(ram[0x14000C975]:8)
```

### `0x14000C96D` `CALL qword ptr [0x14000e068]`

```text
unique_75000:8 = COPY(ram[0x14000E068]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000C973:8)
CALLIND(unique_75000:8)
```

### `0x14000C973` `MOV dword ptr [RBX],EAX`

```text
unique_D400:4 = COPY(EAX)
STORE(ram, RBX, unique_D400:4)
```

### `0x14000C975` `MOV RAX,RBX`

```text
RAX = COPY(RBX)
```

### `0x14000C978` `MOV RCX,qword ptr [RBP + 0x17]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x17:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000C97C` `XOR RCX,RSP`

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

### `0x14000C97F` `CALL 0x14000d790`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000C984:8)
CALL(ram[0x14000D790]:8)
```

### `0x14000C984` `MOV RBX,qword ptr [RSP + 0x110]`

```text
unique_A600:8 = INT_ADD(0x110:8, RSP)
unique_23E00:8 = LOAD(ram, unique_A600:8)
RBX = COPY(unique_23E00:8)
```

### `0x14000C98C` `ADD RSP,0xd0`

```text
CF = INT_CARRY(RSP, 0xD0:8)
OF = INT_SCARRY(RSP, 0xD0:8)
RSP = INT_ADD(RSP, 0xD0:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C993` `POP R15`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R15 = COPY(unique_A7200:8)
```

### `0x14000C995` `POP R14`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R14 = COPY(unique_A7200:8)
```

### `0x14000C997` `POP R13`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R13 = COPY(unique_A7200:8)
```

### `0x14000C999` `POP R12`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R12 = COPY(unique_A7200:8)
```

### `0x14000C99B` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x14000C99C` `POP RSI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RSI = COPY(unique_A7200:8)
```

### `0x14000C99D` `POP RBP`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBP = COPY(unique_A7200:8)
```

### `0x14000C99E` `RET`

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
#include "functions/FUN_14000C50C/FUN_14000C50C.h"
#include "types/builtins.h"
#include "types/pdb/crt/crt.h"
#include "functions/FUN_1400059B0/FUN_1400059B0.h"
#include "functions/FUN_140005B68/FUN_140005B68.h"
#include "functions/FUN_1400072C0/FUN_1400072C0.h"
#include "functions/FUN_14000B4C0/FUN_14000B4C0.h"
#include "functions/FUN_14000B878/FUN_14000B878.h"
#include "functions/FUN_14000D790/FUN_14000D790.h"
#include "globals/data/_global/default.h"


/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined8 *
write_double_translated_ansi_nolock
          (undefined8 *param_1,uint4 param_2,uint1 *param_3,uint8 param_4,
          crt::cached_ptd_host_* param_5)

{
  uint4 uVar1;
  undefined4 xVar2;
  uint8 uVar3;
  int1 *piVar4;
  int4 iVar5;
  uint1 *puVar6;
  int4 iVar7;
  int8 iVar8;
  int4 iVar9;
  int8 iVar10;
  int8 iVar11;
  int8 iVar12;
  char cVar13;
  crt::lowio_handle_data* pcVar14;
  void_t* hFile;
  undefined1 axStackY_108 [32];
  undefined2 local_c8 [2];
  wchar_t local_c4 [2];
  uint4 local_c0 [2];
  uint1 *local_b8;
  crt::cached_ptd_host_* local_b0;
  _Mbstatet local_a8;
  uint4 local_a0;
  uint4 local_9c;
  uint1 *local_98;
  int8 local_90;
  _Mbstatet local_88;
  int1 *local_80;
  uint1 *local_78;
  void_t* local_70;
  int8 local_68;
  undefined8 local_60;
  int1 local_58 [8];
  uint1 local_50;
  uint1 local_4f;
  int1 local_48 [8];
  uint8 local_40;

  local_60 = 0xfffffffffffffffe;
  local_40 = recode_global___security_cookie ^ reinterpret_cast<uint8>(axStackY_108);
  local_b0 = param_5;
  iVar10 = (int8)(int4)param_2 >> 6;
  param_2 = param_2 & 0x3f;
  local_70 = (void_t*)__pioinfo[iVar10][param_2].osfhnd;
  local_b8 = param_3 + (param_4 & 0xffffffff);
  local_98 = param_3;
  local_90 = iVar10;
  local_a0 = __imp_GetConsoleOutputCP();
  iVar7 = 0;
  if (local_b0->_locale_status == ::crt::cached_ptd_host::locale_status::uninitialized) {
    crt::cached_ptd_host::update_locale_slow(local_b0);
  }
  local_9c = (((local_b0->_locale_pointers).locinfo)->_public)._locale_lc_codepage;
  *param_1 = 0;
  *(undefined4 *)(param_1 + 1) = 0;
  if (param_3 + (param_4 & 0xffffffff) <= local_98) {
    return param_1;
  }
  iVar5 = 0;
  local_68 = iVar10;
  do {
    local_c8[0] = CONCAT11(re::subpiece<1U, 1U>(local_c8[0]),*param_3);
    local_c4[0] = 0;
    local_c4[1] = 0;
    uVar1 = 1;
    if (local_9c == 0xfde9) {
      iVar5 = 0;
      iVar11 = 0;
      piVar4 = __pioinfo[local_68][param_2].mbBuffer;
      do {
        if (*piVar4 == 0) break;
        iVar5 = iVar5 + 1;
        iVar11 = iVar11 + 1;
        piVar4 = piVar4 + 1;
      } while (iVar11 < 5);
      if (iVar11 < 1) {
        cVar13 = *(char *)((uint8)*param_3 + 0x140019920);
        iVar5 = (int4)cVar13 + 1;
        iVar10 = (int8)local_b8 - (int8)param_3;
        if (iVar10 < iVar5) {
          if (0 < iVar10) {
            iVar11 = 0;
            do {
              __pioinfo[local_90][param_2].mbBuffer[iVar11] = param_3[iVar11];
              iVar7 = iVar7 + 1;
              iVar11 = iVar11 + 1;
            } while (iVar7 < iVar10);
          }
          *(int4 *)((int8)param_1 + 4) = *(int4 *)((int8)param_1 + 4) + (int4)iVar10;
          return param_1;
        }
        local_a8._Wchar = 0;
        local_a8._Byte = 0;
        local_a8._State = 0;
        uVar1 = (uint4)(iVar5 == 4) + 1;
        local_78 = param_3;
        uVar3 = crt::mbstring::__mbsrtowcs_utf8
                          (local_c4,(int1**)&local_78,(uint8)uVar1,&local_a8,local_b0);
        if (uVar3 == 0xffffffffffffffff) {
          return param_1;
        }
        puVar6 = param_3 + cVar13;
        iVar10 = local_90;
      }
      else {
        iVar9 = (int4)*(char *)((uint8)(uint1)__pioinfo[iVar10][param_2].mbBuffer[0] + 0x140019920)
                + 1;
        uVar1 = iVar9 - iVar5;
        local_a8._Wchar = uVar1;
        iVar8 = (int8)local_b8 - (int8)param_3;
        if (iVar8 < (int4)uVar1) {
          if (0 < iVar8) {
            iVar12 = iVar11;
            do {
              __pioinfo[iVar10][param_2].mbBuffer[iVar12] = param_3[iVar12 - iVar11];
              iVar7 = iVar7 + 1;
              iVar12 = iVar12 + 1;
            } while (iVar7 < iVar8);
          }
          *(int4 *)((int8)param_1 + 4) = *(int4 *)((int8)param_1 + 4) + (int4)iVar8;
          return param_1;
        }
        iVar8 = 0;
        piVar4 = __pioinfo[local_68][param_2].mbBuffer;
        do {
          local_58[iVar8] = *piVar4;
          iVar8 = iVar8 + 1;
          piVar4 = piVar4 + 1;
        } while (iVar8 < iVar11);
        if (0 < (int8)(int4)uVar1) {
          memcpy();
        }
        iVar8 = 0;
        do {
          __pioinfo[iVar10][param_2].mbBuffer[iVar8] = 0;
          iVar8 = iVar8 + 1;
        } while (iVar8 < iVar11);
        local_88._Wchar = 0;
        local_88._Byte = 0;
        local_88._State = 0;
        local_80 = local_58;
        uVar1 = (uint4)(iVar9 == 4) + 1;
        uVar3 = crt::mbstring::__mbsrtowcs_utf8
                          (local_c4,static_cast<int1**>(static_cast<void *>(&local_80)),
                           (uint8)uVar1,&local_88,local_b0);
        if (uVar3 == 0xffffffffffffffff) {
          return param_1;
        }
        puVar6 = param_3 + (int4)(local_a8._Wchar - 1);
      }
    }
    else {
      pcVar14 = __pioinfo[iVar10];
      if (pcVar14[param_2].dbcsBufferUsed == 0) {
        if ((int2)(((local_b0->_locale_pointers).locinfo)->_public)._locale_pctype[*param_3] < 0)
        {
          puVar6 = param_3 + 1;
          if (local_b8 <= puVar6) {
            pcVar14[param_2].mbBuffer[0] = *param_3;
            __pioinfo[iVar10][param_2].dbcsBufferUsed = 1;
            *(int4 *)((int8)param_1 + 4) = iVar5 + 1;
            return param_1;
          }
          iVar5 = _mbtowc_internal(local_c4,(int1*)param_3,2,local_b0);
          if (iVar5 == -1) {
            return param_1;
          }
          goto code_r0x00014000c814;
        }
        uVar3 = 1;
        puVar6 = param_3;
      }
      else {
        local_50 = pcVar14[param_2].mbBuffer[0];
        local_4f = *param_3;
        pcVar14[param_2].field_0x3d = pcVar14[param_2].field_0x3d & 0xfb;
        uVar3 = 2;
        puVar6 = &local_50;
      }
      iVar5 = _mbtowc_internal(local_c4,(int1*)puVar6,uVar3,local_b0);
      puVar6 = param_3;
      if (iVar5 == -1) {
        return param_1;
      }
    }
code_r0x00014000c814:
    param_3 = puVar6 + 1;
    uVar1 = acrt::WideCharToMultiByte
                      (local_a0,0,local_c4,uVar1,local_48,5,static_cast<int1*>(nullptr),
                       static_cast<int4*>(nullptr));
    hFile = local_70;
    if (uVar1 == 0) {
      return param_1;
    }
    local_c0[0] = 0;
    iVar5 = __imp_WriteFile(local_70,local_48,uVar1,local_c0,static_cast<void_t*>(nullptr));
    if (iVar5 == 0) {
code_r0x00014000c96d:
      xVar2 = __imp_GetLastError();
      *(undefined4 *)param_1 = xVar2;
      return param_1;
    }
    iVar5 = (*(int4 *)(param_1 + 1) - (int4)local_98) + (int4)param_3;
    *(int4 *)((int8)param_1 + 4) = iVar5;
    if (local_c0[0] < uVar1) {
      return param_1;
    }
    if ((char)local_c8[0] == '\n') {
      local_c8[0] = 0xd;
      iVar5 = __imp_WriteFile(hFile,local_c8,1,local_c0,static_cast<void_t*>(nullptr));
      if (iVar5 == 0) goto code_r0x00014000c96d;
      if (local_c0[0] == 0) {
        return param_1;
      }
      *(int4 *)(param_1 + 1) = *(int4 *)(param_1 + 1) + 1;
      *(int4 *)((int8)param_1 + 4) = *(int4 *)((int8)param_1 + 4) + 1;
      iVar5 = *(int4 *)((int8)param_1 + 4);
    }
    if (local_b8 <= param_3) {
      return param_1;
    }
  } while( true );
}
```
