# Function `_mbtowc_internal` at `0x14000B4C0`

## Function information

- **Entry address:** `0x14000B4C0`
- **Name:** `_mbtowc_internal`
- **Namespace:** `Global`
- **Signature:** `int4 __cdecl _mbtowc_internal(wchar_t* param_1, int1* param_2, uint8 param_3, ::crt::cached_ptd_host_* param_4)`
- **Body ranges:** `0x14000B4C0-0x14000B637`
- **Body address count:** `376`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `3`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [acrt__MultiByteToWideChar.md](acrt__MultiByteToWideChar.md) — `MultiByteToWideChar` at `0x140005004`
- [crt__cached_ptd_host__update_locale_slow.md](crt__cached_ptd_host__update_locale_slow.md) — `update_locale_slow` at `0x1400059B0`
- [crt__mbstring____mbrtowc_utf8.md](crt__mbstring____mbrtowc_utf8.md) — `crt::mbstring::__mbrtowc_utf8` at `0x14000B830`

### Calling functions

- [write_double_translated_ansi_nolock.md](write_double_translated_ansi_nolock.md) — `write_double_translated_ansi_nolock` at `0x14000C50C`

</details>

## Low p-code

- **Original instructions:** `103`
- **P-code instructions (operations):** `408`

<details>
<summary>Expand low p-code</summary>

### `0x14000B4C0` `MOV RAX,RSP`

```text
RAX = COPY(RSP)
```

### `0x14000B4C3` `MOV qword ptr [RAX + 0x8],RBX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x8:8)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000B4C7` `MOV qword ptr [RAX + 0x10],RBP`

```text
unique_8F00:8 = INT_ADD(RAX, 0x10:8)
unique_D500:8 = COPY(RBP)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000B4CB` `MOV qword ptr [RAX + 0x18],RSI`

```text
unique_8F00:8 = INT_ADD(RAX, 0x18:8)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000B4CF` `MOV qword ptr [RAX + 0x20],RDI`

```text
unique_8F00:8 = INT_ADD(RAX, 0x20:8)
unique_D500:8 = COPY(RDI)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000B4D3` `PUSH R14`

```text
unique_4F900:8 = COPY(R14)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000B4D5` `SUB RSP,0x30`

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

### `0x14000B4D9` `XOR R14D,R14D`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R14D = INT_XOR(R14D, R14D)
R14 = INT_ZEXT(R14D)
SF = INT_SLESS(R14D, 0x0:4)
ZF = INT_EQUAL(R14D, 0x0:4)
unique_58300:4 = INT_AND(R14D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B4DC` `MOV RBX,R9`

```text
RBX = COPY(R9)
```

### `0x14000B4DF` `MOV RBP,R8`

```text
RBP = COPY(R8)
```

### `0x14000B4E2` `MOV RSI,RDX`

```text
RSI = COPY(RDX)
```

### `0x14000B4E5` `MOV RDI,RCX`

```text
RDI = COPY(RCX)
```

### `0x14000B4E8` `TEST RDX,RDX`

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

### `0x14000B4EB` `JZ 0x14000b614`

```text
CBRANCH(ram[0x14000B614]:8, ZF)
```

### `0x14000B4F1` `TEST R8,R8`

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

### `0x14000B4F4` `JZ 0x14000b614`

```text
CBRANCH(ram[0x14000B614]:8, ZF)
```

### `0x14000B4FA` `CMP byte ptr [RDX],R14B`

```text
unique_23B00:1 = LOAD(ram, RDX)
unique_79100:1 = COPY(unique_23B00:1)
CF = INT_LESS(unique_79100:1, R14B)
OF = INT_SBORROW(unique_79100:1, R14B)
unique_79300:1 = INT_SUB(unique_79100:1, R14B)
SF = INT_SLESS(unique_79300:1, 0x0:1)
ZF = INT_EQUAL(unique_79300:1, 0x0:1)
unique_58300:1 = INT_AND(unique_79300:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B4FD` `JNZ 0x14000b511`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000B511]:8, unique_24F00:1)
```

### `0x14000B4FF` `TEST RCX,RCX`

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

### `0x14000B502` `JZ 0x14000b61b`

```text
CBRANCH(ram[0x14000B61B]:8, ZF)
```

### `0x14000B508` `MOV word ptr [RCX],R14W`

```text
unique_D300:2 = COPY(R14W)
STORE(ram, RCX, unique_D300:2)
```

### `0x14000B50C` `JMP 0x14000b61b`

```text
BRANCH(ram[0x14000B61B]:8)
```

### `0x14000B511` `CMP byte ptr [R9 + 0x28],R14B`

```text
unique_8F00:8 = INT_ADD(R9, 0x28:8)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
unique_79100:1 = COPY(unique_23B00:1)
CF = INT_LESS(unique_79100:1, R14B)
OF = INT_SBORROW(unique_79100:1, R14B)
unique_79300:1 = INT_SUB(unique_79100:1, R14B)
SF = INT_SLESS(unique_79300:1, 0x0:1)
ZF = INT_EQUAL(unique_79300:1, 0x0:1)
unique_58300:1 = INT_AND(unique_79300:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B515` `JNZ 0x14000b51f`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000B51F]:8, unique_24F00:1)
```

### `0x14000B517` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x14000B51A` `CALL 0x1400059b0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000B51F:8)
CALL(ram[0x1400059B0]:8)
```

### `0x14000B51F` `MOV RDX,qword ptr [RBX + 0x18]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x18:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RDX = COPY(unique_23E00:8)
```

### `0x14000B523` `MOV R10D,dword ptr [RDX + 0xc]`

```text
unique_8F00:8 = INT_ADD(RDX, 0xC:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
R10D = COPY(unique_23D00:4)
R10 = INT_ZEXT(R10D)
```

### `0x14000B527` `CMP R10D,0xfde9`

```text
unique_78200:4 = COPY(R10D)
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

### `0x14000B52E` `JNZ 0x14000b557`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000B557]:8, unique_24F00:1)
```

### `0x14000B530` `LEA R9,[0x14001a5a8]`

```text
R9 = COPY(0x14001A5A8:8)
```

### `0x14000B537` `MOV qword ptr [RSP + 0x20],RBX`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000B53C` `MOV R8,RBP`

```text
R8 = COPY(RBP)
```

### `0x14000B53F` `MOV RDX,RSI`

```text
RDX = COPY(RSI)
```

### `0x14000B542` `MOV RCX,RDI`

```text
RCX = COPY(RDI)
```

### `0x14000B545` `CALL 0x14000b830`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000B54A:8)
CALL(ram[0x14000B830]:8)
```

### `0x14000B54A` `OR ECX,0xffffffff`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
ECX = INT_OR(ECX, 0xFFFFFFFF:4)
RCX = INT_ZEXT(ECX)
SF = INT_SLESS(ECX, 0x0:4)
ZF = INT_EQUAL(ECX, 0x0:4)
unique_58300:4 = INT_AND(ECX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B54D` `TEST EAX,EAX`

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

### `0x14000B54F` `CMOVS EAX,ECX`

```text
unique_77000:4 = COPY(ECX)
RAX = INT_ZEXT(EAX)
unique_77100:1 = BOOL_NEGATE(SF)
CBRANCH(ram[0x14000B552]:8, unique_77100:1)
EAX = COPY(unique_77000:4)
```

### `0x14000B552` `JMP 0x14000b61d`

```text
BRANCH(ram[0x14000B61D]:8)
```

### `0x14000B557` `CMP qword ptr [RDX + 0x138],R14`

```text
unique_9100:8 = INT_ADD(RDX, 0x138:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
unique_79A00:8 = COPY(unique_23E00:8)
CF = INT_LESS(unique_79A00:8, R14)
OF = INT_SBORROW(unique_79A00:8, R14)
unique_79C00:8 = INT_SUB(unique_79A00:8, R14)
SF = INT_SLESS(unique_79C00:8, 0x0:8)
ZF = INT_EQUAL(unique_79C00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79C00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B55E` `JNZ 0x14000b574`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000B574]:8, unique_24F00:1)
```

### `0x14000B560` `TEST RDI,RDI`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RDI, RDI)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B563` `JZ 0x14000b60d`

```text
CBRANCH(ram[0x14000B60D]:8, ZF)
```

### `0x14000B569` `MOVZX EAX,byte ptr [RSI]`

```text
unique_23B00:1 = LOAD(ram, RSI)
EAX = INT_ZEXT(unique_23B00:1)
RAX = INT_ZEXT(EAX)
```

### `0x14000B56C` `MOV word ptr [RDI],AX`

```text
unique_D300:2 = COPY(AX)
STORE(ram, RDI, unique_D300:2)
```

### `0x14000B56F` `JMP 0x14000b60d`

```text
BRANCH(ram[0x14000B60D]:8)
```

### `0x14000B574` `MOVZX ECX,byte ptr [RSI]`

```text
unique_23B00:1 = LOAD(ram, RSI)
ECX = INT_ZEXT(unique_23B00:1)
RCX = INT_ZEXT(ECX)
```

### `0x14000B577` `MOV RAX,qword ptr [RDX]`

```text
unique_23E00:8 = LOAD(ram, RDX)
RAX = COPY(unique_23E00:8)
```

### `0x14000B57A` `CMP word ptr [RAX + RCX*0x2],R14W`

```text
unique_9300:8 = INT_MULT(RCX, 0x2:8)
unique_9500:8 = INT_ADD(RAX, unique_9300:8)
unique_23C00:2 = LOAD(ram, unique_9500:8)
unique_79400:2 = COPY(unique_23C00:2)
CF = INT_LESS(unique_79400:2, R14W)
OF = INT_SBORROW(unique_79400:2, R14W)
unique_79600:2 = INT_SUB(unique_79400:2, R14W)
SF = INT_SLESS(unique_79600:2, 0x0:2)
ZF = INT_EQUAL(unique_79600:2, 0x0:2)
unique_58300:2 = INT_AND(unique_79600:2, 0xFF:2)
unique_58400:1 = POPCOUNT(unique_58300:2)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B57F` `JGE 0x14000b5e2`

```text
unique_25C00:1 = INT_EQUAL(OF, SF)
CBRANCH(ram[0x14000B5E2]:8, unique_25C00:1)
```

### `0x14000B581` `MOV R9D,dword ptr [RDX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x8:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
R9D = COPY(unique_23D00:4)
R9 = INT_ZEXT(R9D)
```

### `0x14000B585` `CMP R9D,0x1`

```text
unique_78B00:4 = COPY(R9D)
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

### `0x14000B589` `JLE 0x14000b5b6`

```text
unique_25D00:1 = INT_NOTEQUAL(OF, SF)
unique_25F00:1 = BOOL_OR(ZF, unique_25D00:1)
CBRANCH(ram[0x14000B5B6]:8, unique_25F00:1)
```

### `0x14000B58B` `CMP EBP,R9D`

```text
unique_7A300:4 = COPY(R9D)
CF = INT_LESS(EBP, unique_7A300:4)
OF = INT_SBORROW(EBP, unique_7A300:4)
unique_7A500:4 = INT_SUB(EBP, unique_7A300:4)
SF = INT_SLESS(unique_7A500:4, 0x0:4)
ZF = INT_EQUAL(unique_7A500:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A500:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B58E` `JL 0x14000b5b6`

```text
unique_25A00:1 = INT_NOTEQUAL(OF, SF)
CBRANCH(ram[0x14000B5B6]:8, unique_25A00:1)
```

### `0x14000B590` `MOV EAX,R14D`

```text
EAX = COPY(R14D)
RAX = INT_ZEXT(EAX)
```

### `0x14000B593` `TEST RDI,RDI`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RDI, RDI)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B596` `MOV R8,RSI`

```text
R8 = COPY(RSI)
```

### `0x14000B599` `MOV EDX,0x9`

```text
RDX = COPY(0x9:8)
```

### `0x14000B59E` `SETNZ AL`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
AL = COPY(unique_24F00:1)
```

### `0x14000B5A1` `MOV ECX,R10D`

```text
ECX = COPY(R10D)
RCX = INT_ZEXT(ECX)
```

### `0x14000B5A4` `MOV dword ptr [RSP + 0x28],EAX`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x14000B5A8` `MOV qword ptr [RSP + 0x20],RDI`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RDI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000B5AD` `CALL 0x140005004`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000B5B2:8)
CALL(ram[0x140005004]:8)
```

### `0x14000B5B2` `TEST EAX,EAX`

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

### `0x14000B5B4` `JNZ 0x14000b5c9`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000B5C9]:8, unique_24F00:1)
```

### `0x14000B5B6` `MOV RAX,qword ptr [RBX + 0x18]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x18:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000B5BA` `MOVSXD RCX,dword ptr [RAX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x8:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RCX = INT_SEXT(unique_23D00:4)
```

### `0x14000B5BE` `CMP RBP,RCX`

```text
unique_7A900:8 = COPY(RCX)
CF = INT_LESS(RBP, unique_7A900:8)
OF = INT_SBORROW(RBP, unique_7A900:8)
unique_7AB00:8 = INT_SUB(RBP, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B5C1` `JC 0x14000b5d2`

```text
CBRANCH(ram[0x14000B5D2]:8, CF)
```

### `0x14000B5C3` `CMP byte ptr [RSI + 0x1],R14B`

```text
unique_8F00:8 = INT_ADD(RSI, 0x1:8)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
unique_79100:1 = COPY(unique_23B00:1)
CF = INT_LESS(unique_79100:1, R14B)
OF = INT_SBORROW(unique_79100:1, R14B)
unique_79300:1 = INT_SUB(unique_79100:1, R14B)
SF = INT_SLESS(unique_79300:1, 0x0:1)
ZF = INT_EQUAL(unique_79300:1, 0x0:1)
unique_58300:1 = INT_AND(unique_79300:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B5C7` `JZ 0x14000b5d2`

```text
CBRANCH(ram[0x14000B5D2]:8, ZF)
```

### `0x14000B5C9` `MOV RAX,qword ptr [RBX + 0x18]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x18:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000B5CD` `MOV EAX,dword ptr [RAX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x8:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000B5D0` `JMP 0x14000b61d`

```text
BRANCH(ram[0x14000B61D]:8)
```

### `0x14000B5D2` `MOV byte ptr [RBX + 0x30],0x1`

```text
unique_8F00:8 = INT_ADD(RBX, 0x30:8)
unique_D200:1 = COPY(0x1:1)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x14000B5D6` `OR EAX,0xffffffff`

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

### `0x14000B5D9` `MOV dword ptr [RBX + 0x2c],0x2a`

```text
unique_8F00:8 = INT_ADD(RBX, 0x2C:8)
unique_D400:4 = COPY(0x2A:4)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000B5E0` `JMP 0x14000b61d`

```text
BRANCH(ram[0x14000B61D]:8)
```

### `0x14000B5E2` `MOV EAX,R14D`

```text
EAX = COPY(R14D)
RAX = INT_ZEXT(EAX)
```

### `0x14000B5E5` `MOV R9D,0x1`

```text
R9 = COPY(0x1:8)
```

### `0x14000B5EB` `TEST RDI,RDI`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RDI, RDI)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B5EE` `MOV R8,RSI`

```text
R8 = COPY(RSI)
```

### `0x14000B5F1` `MOV ECX,R10D`

```text
ECX = COPY(R10D)
RCX = INT_ZEXT(ECX)
```

### `0x14000B5F4` `SETNZ AL`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
AL = COPY(unique_24F00:1)
```

### `0x14000B5F7` `MOV dword ptr [RSP + 0x28],EAX`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x14000B5FB` `LEA EDX,[R9 + 0x8]`

```text
unique_8F00:8 = INT_ADD(R9, 0x8:8)
EDX = SUBPIECE(unique_8F00:8, 0x0:4)
RDX = INT_ZEXT(EDX)
```

### `0x14000B5FF` `MOV qword ptr [RSP + 0x20],RDI`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RDI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000B604` `CALL 0x140005004`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000B609:8)
CALL(ram[0x140005004]:8)
```

### `0x14000B609` `TEST EAX,EAX`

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

### `0x14000B60B` `JZ 0x14000b5d2`

```text
CBRANCH(ram[0x14000B5D2]:8, ZF)
```

### `0x14000B60D` `MOV EAX,0x1`

```text
RAX = COPY(0x1:8)
```

### `0x14000B612` `JMP 0x14000b61d`

```text
BRANCH(ram[0x14000B61D]:8)
```

### `0x14000B614` `MOV qword ptr [0x14001a5a8],R14`

```text
ram[0x14001A5A8]:8 = COPY(R14)
```

### `0x14000B61B` `XOR EAX,EAX`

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

### `0x14000B61D` `MOV RBX,qword ptr [RSP + 0x40]`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x14000B622` `MOV RBP,qword ptr [RSP + 0x48]`

```text
unique_9D00:8 = INT_ADD(0x48:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBP = COPY(unique_23E00:8)
```

### `0x14000B627` `MOV RSI,qword ptr [RSP + 0x50]`

```text
unique_9D00:8 = INT_ADD(0x50:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RSI = COPY(unique_23E00:8)
```

### `0x14000B62C` `MOV RDI,qword ptr [RSP + 0x58]`

```text
unique_9D00:8 = INT_ADD(0x58:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RDI = COPY(unique_23E00:8)
```

### `0x14000B631` `ADD RSP,0x30`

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

### `0x14000B635` `POP R14`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R14 = COPY(unique_A7200:8)
```

### `0x14000B637` `RET`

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
| Parameter `param_2` | `PdbFunctionType_4178` |
| Parameter `param_4` | `PdbFunctionType_4266` |
| Parameter `param_1` | `PdbSimplePointer_10` |
| Parameter `param_3` | [`uint8`](types/uint8.md) |

## Decompiled C

```c
#include "functions/FUN_14000B4C0/FUN_14000B4C0.h"
#include "types/builtins.h"
#include "types/pdb/crt/crt.h"
#include "types/pdb/crt/locale/locale.h"
#include "functions/FUN_140005004/FUN_140005004.h"
#include "functions/FUN_1400059B0/FUN_1400059B0.h"
#include "functions/FUN_14000B830/FUN_14000B830.h"
#include "globals/data/_global/default.h"


int4 __cdecl _mbtowc_internal(wchar_t* param_1, int1* param_2, uint8 param_3, ::crt::cached_ptd_host_* param_4)

{
  int4 iVar1;
  uint8 uVar2;
  uint4 uVar3;
  crt::locale::data* pcVar4;

  if ((param_2 == 0) || (param_3 == 0)) {
    internal_state._Wchar = 0;
    internal_state._Byte = 0;
    internal_state._State = 0;
  }
  else {
    if (*param_2 != 0) {
      if (param_4->_locale_status == ::crt::cached_ptd_host::locale_status::uninitialized) {
        crt::cached_ptd_host::update_locale_slow(param_4);
      }
      pcVar4 = (param_4->_locale_pointers).locinfo;
      uVar3 = (pcVar4->_public)._locale_lc_codepage;
      if (uVar3 == 0xfde9) {
        uVar2 = crt::mbstring::__mbrtowc_utf8
                          (param_1,param_2,param_3,(_Mbstatet*)0x14001a5a8,param_4);
        iVar1 = (int4)uVar2;
        if (iVar1 < 0) {
          iVar1 = -1;
        }
        return iVar1;
      }
      if (pcVar4->locale_name[2] == 0) {
        if (param_1 != 0) {
          *param_1 = (uint2)(uint1)*param_2;
        }
        return 1;
      }
      if ((int2)(pcVar4->_public)._locale_pctype[(uint1)*param_2] < 0) {
        iVar1 = (pcVar4->_public)._locale_mb_cur_max;
        if ((((1 < iVar1) && (iVar1 <= (int4)param_3)) &&
            (iVar1 = acrt::MultiByteToWideChar(uVar3,9,param_2,iVar1,param_1,(uint4)(param_1 != 0)),
            iVar1 != 0)) ||
           (((uint8)(int8)(((param_4->_locale_pointers).locinfo)->_public)._locale_mb_cur_max <=
             param_3 && (param_2[1] != 0)))) {
          return (((param_4->_locale_pointers).locinfo)->_public)._locale_mb_cur_max;
        }
      }
      else {
        iVar1 = acrt::MultiByteToWideChar(uVar3,9,param_2,1,param_1,(uint4)(param_1 != 0));
        if (iVar1 != 0) {
          return 1;
        }
      }
      (param_4->_current_errno)._valid = true;
      (param_4->_current_errno)._value = 0x2a;
      return -1;
    }
    if (param_1 != 0) {
      *param_1 = 0;
    }
  }
  return 0;
}
```
