# Function `_write_nolock` at `0x14000CE58`

## Function information

- **Entry address:** `0x14000CE58`
- **Name:** `_write_nolock`
- **Namespace:** `Global`
- **Signature:** `int4 __cdecl _write_nolock(int4 param_1, void_t* param_2, uint4 param_3, ::crt::cached_ptd_host_* param_4)`
- **Body ranges:** `0x14000CE58-0x14000D186`
- **Body address count:** `815`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `10`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [_invalid_parameter_internal.md](_invalid_parameter_internal.md) — `_invalid_parameter_internal` at `0x140002984`
- [acrt__errno_map_os_error_ptd.md](acrt__errno_map_os_error_ptd.md) — `errno_map_os_error_ptd` at `0x140002B74`
- [crt__cached_ptd_host__update_locale_slow.md](crt__cached_ptd_host__update_locale_slow.md) — `update_locale_slow` at `0x1400059B0`
- [_isatty.md](_isatty.md) — `_isatty` at `0x14000C048`
- [write_double_translated_ansi_nolock.md](write_double_translated_ansi_nolock.md) — `write_double_translated_ansi_nolock` at `0x14000C50C`
- [write_text_ansi_nolock.md](write_text_ansi_nolock.md) — `write_text_ansi_nolock` at `0x14000C9A0`
- [write_text_utf16le_nolock.md](write_text_utf16le_nolock.md) — `write_text_utf16le_nolock` at `0x14000CAA8`
- [write_text_utf8_nolock.md](write_text_utf8_nolock.md) — `write_text_utf8_nolock` at `0x14000CBC4`
- [_lseeki64_nolock_internal.md](_lseeki64_nolock_internal.md) — `_lseeki64_nolock_internal` at `0x14000D238`
- [_putwch_nolock.md](_putwch_nolock.md) — `_putwch_nolock` at `0x14000D52C`

### Calling functions

- [_write_internal.md](_write_internal.md) — `_write_internal` at `0x14000CD38`

</details>

## Low p-code

- **Original instructions:** `229`
- **P-code instructions (operations):** `1121`

<details>
<summary>Expand low p-code</summary>

### `0x14000CE58` `PUSH RBP`

```text
unique_4F900:8 = COPY(RBP)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000CE5A` `PUSH RBX`

```text
unique_4F900:8 = COPY(RBX)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000CE5B` `PUSH RSI`

```text
unique_4F900:8 = COPY(RSI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000CE5C` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000CE5D` `PUSH R12`

```text
unique_4F900:8 = COPY(R12)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000CE5F` `PUSH R13`

```text
unique_4F900:8 = COPY(R13)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000CE61` `PUSH R14`

```text
unique_4F900:8 = COPY(R14)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000CE63` `PUSH R15`

```text
unique_4F900:8 = COPY(R15)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000CE65` `MOV RBP,RSP`

```text
RBP = COPY(RSP)
```

### `0x14000CE68` `SUB RSP,0x68`

```text
CF = INT_LESS(RSP, 0x68:8)
OF = INT_SBORROW(RSP, 0x68:8)
RSP = INT_SUB(RSP, 0x68:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000CE6C` `XOR EDI,EDI`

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

### `0x14000CE6E` `MOV R14D,R8D`

```text
R14D = COPY(R8D)
R14 = INT_ZEXT(R14D)
```

### `0x14000CE71` `MOVSXD R13,ECX`

```text
R13 = INT_SEXT(ECX)
```

### `0x14000CE74` `MOV RBX,R9`

```text
RBX = COPY(R9)
```

### `0x14000CE77` `MOV RSI,RDX`

```text
RSI = COPY(RDX)
```

### `0x14000CE7A` `TEST R8D,R8D`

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

### `0x14000CE7D` `JZ 0x14000d174`

```text
CBRANCH(ram[0x14000D174]:8, ZF)
```

### `0x14000CE83` `TEST RDX,RDX`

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

### `0x14000CE86` `JNZ 0x14000cebf`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000CEBF]:8, unique_24F00:1)
```

### `0x14000CE88` `MOV byte ptr [R9 + 0x38],0x1`

```text
unique_8F00:8 = INT_ADD(R9, 0x38:8)
unique_D200:1 = COPY(0x1:1)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x14000CE8D` `XOR R8D,R8D`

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

### `0x14000CE90` `MOV dword ptr [R9 + 0x34],EDI`

```text
unique_8F00:8 = INT_ADD(R9, 0x34:8)
unique_D400:4 = COPY(EDI)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000CE94` `XOR EDX,EDX`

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

### `0x14000CE96` `MOV byte ptr [R9 + 0x30],0x1`

```text
unique_8F00:8 = INT_ADD(R9, 0x30:8)
unique_D200:1 = COPY(0x1:1)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x14000CE9B` `XOR ECX,ECX`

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

### `0x14000CE9D` `MOV dword ptr [R9 + 0x2c],0x16`

```text
unique_8F00:8 = INT_ADD(R9, 0x2C:8)
unique_D400:4 = COPY(0x16:4)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000CEA5` `XOR R9D,R9D`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R9D = INT_XOR(R9D, R9D)
R9 = INT_ZEXT(R9D)
SF = INT_SLESS(R9D, 0x0:4)
ZF = INT_EQUAL(R9D, 0x0:4)
unique_58300:4 = INT_AND(R9D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000CEA8` `MOV qword ptr [RSP + 0x28],RBX`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000CEAD` `MOV qword ptr [RSP + 0x20],RDI`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RDI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000CEB2` `CALL 0x140002984`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000CEB7:8)
CALL(ram[0x140002984]:8)
```

### `0x14000CEB7` `OR EAX,0xffffffff`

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

### `0x14000CEBA` `JMP 0x14000d176`

```text
BRANCH(ram[0x14000D176]:8)
```

### `0x14000CEBF` `MOV RAX,R13`

```text
RAX = COPY(R13)
```

### `0x14000CEC2` `LEA RCX,[0x14001a5d0]`

```text
RCX = COPY(0x14001A5D0:8)
```

### `0x14000CEC9` `AND EAX,0x3f`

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

### `0x14000CECC` `MOV R12,R13`

```text
R12 = COPY(R13)
```

### `0x14000CECF` `SAR R12,0x6`

```text
unique_C3A00:4 = INT_AND(0x6:4, 0x3F:4)
unique_C3B00:8 = COPY(R12)
R12 = INT_SRIGHT(R12, unique_C3A00:4)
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
unique_58A00:1 = INT_SLESS(R12, 0x0:8)
unique_58B00:1 = BOOL_NEGATE(unique_58800:1)
unique_58C00:1 = INT_AND(unique_58B00:1, SF)
unique_58D00:1 = INT_AND(unique_58800:1, unique_58A00:1)
SF = INT_OR(unique_58C00:1, unique_58D00:1)
unique_59000:1 = INT_EQUAL(R12, 0x0:8)
unique_59100:1 = BOOL_NEGATE(unique_58800:1)
unique_59200:1 = INT_AND(unique_59100:1, ZF)
unique_59300:1 = INT_AND(unique_58800:1, unique_59000:1)
ZF = INT_OR(unique_59200:1, unique_59300:1)
unique_59500:8 = INT_AND(R12, 0xFF:8)
unique_59600:1 = POPCOUNT(unique_59500:8)
unique_59700:1 = INT_AND(unique_59600:1, 0x1:1)
unique_59900:1 = INT_EQUAL(unique_59700:1, 0x0:1)
unique_59A00:1 = BOOL_NEGATE(unique_58800:1)
unique_59B00:1 = INT_AND(unique_59A00:1, PF)
unique_59C00:1 = INT_AND(unique_58800:1, unique_59900:1)
PF = INT_OR(unique_59B00:1, unique_59C00:1)
```

### `0x14000CED3` `LEA R15,[RAX + RAX*0x8]`

```text
unique_9300:8 = INT_MULT(RAX, 0x8:8)
unique_9500:8 = INT_ADD(RAX, unique_9300:8)
R15 = COPY(unique_9500:8)
```

### `0x14000CED7` `MOV RCX,qword ptr [RCX + R12*0x8]`

```text
unique_9300:8 = INT_MULT(R12, 0x8:8)
unique_9500:8 = INT_ADD(RCX, unique_9300:8)
unique_23E00:8 = LOAD(ram, unique_9500:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000CEDB` `MOV AL,byte ptr [RCX + R15*0x8 + 0x39]`

```text
unique_9E00:8 = INT_ADD(0x39:8, RCX)
unique_9F00:8 = INT_MULT(R15, 0x8:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_23B00:1 = LOAD(ram, unique_A100:8)
AL = COPY(unique_23B00:1)
```

### `0x14000CEE0` `MOV byte ptr [RBP + -0x38],AL`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFC8:8)
unique_D200:1 = COPY(AL)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x14000CEE3` `DEC AL`

```text
OF = INT_SBORROW(AL, 0x1:1)
AL = INT_SUB(AL, 0x1:1)
SF = INT_SLESS(AL, 0x0:1)
ZF = INT_EQUAL(AL, 0x0:1)
unique_58300:1 = INT_AND(AL, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000CEE5` `CMP AL,0x1`

```text
CF = INT_LESS(AL, 0x1:1)
OF = INT_SBORROW(AL, 0x1:1)
unique_77500:1 = INT_SUB(AL, 0x1:1)
SF = INT_SLESS(unique_77500:1, 0x0:1)
ZF = INT_EQUAL(unique_77500:1, 0x0:1)
unique_58300:1 = INT_AND(unique_77500:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000CEE7` `JA 0x14000cef2`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x14000CEF2]:8, unique_25400:1)
```

### `0x14000CEE9` `MOV EAX,R14D`

```text
EAX = COPY(R14D)
RAX = INT_ZEXT(EAX)
```

### `0x14000CEEC` `NOT EAX`

```text
EAX = INT_NEGATE(EAX)
RAX = INT_ZEXT(EAX)
```

### `0x14000CEEE` `TEST AL,0x1`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D1F00:1 = INT_AND(AL, 0x1:1)
SF = INT_SLESS(unique_D1F00:1, 0x0:1)
ZF = INT_EQUAL(unique_D1F00:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D1F00:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000CEF0` `JZ 0x14000ce88`

```text
CBRANCH(ram[0x14000CE88]:8, ZF)
```

### `0x14000CEF2` `TEST byte ptr [RCX + R15*0x8 + 0x38],0x20`

```text
unique_9E00:8 = INT_ADD(0x38:8, RCX)
unique_9F00:8 = INT_MULT(R15, 0x8:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_23B00:1 = LOAD(ram, unique_A100:8)
unique_D2700:1 = INT_AND(unique_23B00:1, 0x20:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000CEF8` `JZ 0x14000cf08`

```text
CBRANCH(ram[0x14000CF08]:8, ZF)
```

### `0x14000CEFA` `XOR EDX,EDX`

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

### `0x14000CEFC` `MOV ECX,R13D`

```text
ECX = COPY(R13D)
RCX = INT_ZEXT(ECX)
```

### `0x14000CEFF` `LEA R8D,[RDX + 0x2]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x2:8)
R8D = SUBPIECE(unique_8F00:8, 0x0:4)
R8 = INT_ZEXT(R8D)
```

### `0x14000CF03` `CALL 0x14000d238`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000CF08:8)
CALL(ram[0x14000D238]:8)
```

### `0x14000CF08` `MOV ECX,R13D`

```text
ECX = COPY(R13D)
RCX = INT_ZEXT(ECX)
```

### `0x14000CF0B` `MOV qword ptr [RBP + -0x20],RDI`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFE0:8)
unique_D500:8 = COPY(RDI)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000CF0F` `CALL 0x14000c048`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000CF14:8)
CALL(ram[0x14000C048]:8)
```

### `0x14000CF14` `XOR ECX,ECX`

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

### `0x14000CF16` `LEA R8,[0x14001a5d0]`

```text
R8 = COPY(0x14001A5D0:8)
```

### `0x14000CF1D` `TEST EAX,EAX`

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

### `0x14000CF1F` `JZ 0x14000d040`

```text
CBRANCH(ram[0x14000D040]:8, ZF)
```

### `0x14000CF25` `MOV RAX,qword ptr [R8 + R12*0x8]`

```text
unique_9300:8 = INT_MULT(R12, 0x8:8)
unique_9500:8 = INT_ADD(R8, unique_9300:8)
unique_23E00:8 = LOAD(ram, unique_9500:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000CF29` `CMP byte ptr [RAX + R15*0x8 + 0x38],CL`

```text
unique_9E00:8 = INT_ADD(0x38:8, RAX)
unique_9F00:8 = INT_MULT(R15, 0x8:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_23B00:1 = LOAD(ram, unique_A100:8)
unique_79100:1 = COPY(unique_23B00:1)
CF = INT_LESS(unique_79100:1, CL)
OF = INT_SBORROW(unique_79100:1, CL)
unique_79300:1 = INT_SUB(unique_79100:1, CL)
SF = INT_SLESS(unique_79300:1, 0x0:1)
ZF = INT_EQUAL(unique_79300:1, 0x0:1)
unique_58300:1 = INT_AND(unique_79300:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000CF2E` `JGE 0x14000d040`

```text
unique_25C00:1 = INT_EQUAL(OF, SF)
CBRANCH(ram[0x14000D040]:8, unique_25C00:1)
```

### `0x14000CF34` `CMP byte ptr [RBX + 0x28],CL`

```text
unique_8F00:8 = INT_ADD(RBX, 0x28:8)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
unique_79100:1 = COPY(unique_23B00:1)
CF = INT_LESS(unique_79100:1, CL)
OF = INT_SBORROW(unique_79100:1, CL)
unique_79300:1 = INT_SUB(unique_79100:1, CL)
SF = INT_SLESS(unique_79300:1, 0x0:1)
ZF = INT_EQUAL(unique_79300:1, 0x0:1)
unique_58300:1 = INT_AND(unique_79300:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000CF37` `JNZ 0x14000cf4a`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000CF4A]:8, unique_24F00:1)
```

### `0x14000CF39` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x14000CF3C` `CALL 0x1400059b0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000CF41:8)
CALL(ram[0x1400059B0]:8)
```

### `0x14000CF41` `XOR ECX,ECX`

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

### `0x14000CF43` `LEA R8,[0x14001a5d0]`

```text
R8 = COPY(0x14001A5D0:8)
```

### `0x14000CF4A` `MOV RAX,qword ptr [RBX + 0x18]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x18:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000CF4E` `CMP qword ptr [RAX + 0x138],RCX`

```text
unique_9100:8 = INT_ADD(RAX, 0x138:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
unique_79A00:8 = COPY(unique_23E00:8)
CF = INT_LESS(unique_79A00:8, RCX)
OF = INT_SBORROW(unique_79A00:8, RCX)
unique_79C00:8 = INT_SUB(unique_79A00:8, RCX)
SF = INT_SLESS(unique_79C00:8, 0x0:8)
ZF = INT_EQUAL(unique_79C00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79C00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000CF55` `JNZ 0x14000cf66`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000CF66]:8, unique_24F00:1)
```

### `0x14000CF57` `MOV RAX,qword ptr [R8 + R12*0x8]`

```text
unique_9300:8 = INT_MULT(R12, 0x8:8)
unique_9500:8 = INT_ADD(R8, unique_9300:8)
unique_23E00:8 = LOAD(ram, unique_9500:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000CF5B` `CMP byte ptr [RAX + R15*0x8 + 0x39],CL`

```text
unique_9E00:8 = INT_ADD(0x39:8, RAX)
unique_9F00:8 = INT_MULT(R15, 0x8:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_23B00:1 = LOAD(ram, unique_A100:8)
unique_79100:1 = COPY(unique_23B00:1)
CF = INT_LESS(unique_79100:1, CL)
OF = INT_SBORROW(unique_79100:1, CL)
unique_79300:1 = INT_SUB(unique_79100:1, CL)
SF = INT_SLESS(unique_79300:1, 0x0:1)
ZF = INT_EQUAL(unique_79300:1, 0x0:1)
unique_58300:1 = INT_AND(unique_79300:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000CF60` `JZ 0x14000d040`

```text
CBRANCH(ram[0x14000D040]:8, ZF)
```

### `0x14000CF66` `MOV dword ptr [RBP + -0x10],ECX`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFF0:8)
unique_D400:4 = COPY(ECX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000CF69` `LEA RDX,[RBP + -0x10]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFF0:8)
RDX = COPY(unique_8F00:8)
```

### `0x14000CF6D` `MOV RCX,qword ptr [R8 + R12*0x8]`

```text
unique_9300:8 = INT_MULT(R12, 0x8:8)
unique_9500:8 = INT_ADD(R8, unique_9300:8)
unique_23E00:8 = LOAD(ram, unique_9500:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000CF71` `MOV RCX,qword ptr [RCX + R15*0x8 + 0x28]`

```text
unique_9E00:8 = INT_ADD(0x28:8, RCX)
unique_9F00:8 = INT_MULT(R15, 0x8:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_23E00:8 = LOAD(ram, unique_A100:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000CF76` `CALL qword ptr [0x14000e1b8]`

```text
unique_75000:8 = COPY(ram[0x14000E1B8]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000CF7C:8)
CALLIND(unique_75000:8)
```

### `0x14000CF7C` `TEST EAX,EAX`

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

### `0x14000CF7E` `JZ 0x14000d039`

```text
CBRANCH(ram[0x14000D039]:8, ZF)
```

### `0x14000CF84` `MOVSX ECX,byte ptr [RBP + -0x38]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFC8:8)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
ECX = INT_SEXT(unique_23B00:1)
RCX = INT_ZEXT(ECX)
```

### `0x14000CF88` `TEST ECX,ECX`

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

### `0x14000CF8A` `JZ 0x14000d016`

```text
CBRANCH(ram[0x14000D016]:8, ZF)
```

### `0x14000CF90` `SUB ECX,0x1`

```text
CF = INT_LESS(ECX, 0x1:4)
OF = INT_SBORROW(ECX, 0x1:4)
ECX = INT_SUB(ECX, 0x1:4)
RCX = INT_ZEXT(ECX)
SF = INT_SLESS(ECX, 0x0:4)
ZF = INT_EQUAL(ECX, 0x0:4)
unique_58300:4 = INT_AND(ECX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000CF93` `JZ 0x14000cf9e`

```text
CBRANCH(ram[0x14000CF9E]:8, ZF)
```

### `0x14000CF95` `CMP ECX,0x1`

```text
unique_78B00:4 = COPY(ECX)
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

### `0x14000CF98` `JNZ 0x14000d0ee`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000D0EE]:8, unique_24F00:1)
```

### `0x14000CF9E` `LEA R12,[RSI + R14*0x1]`

```text
unique_9300:8 = INT_MULT(R14, 0x1:8)
unique_9500:8 = INT_ADD(RSI, unique_9300:8)
R12 = COPY(unique_9500:8)
```

### `0x14000CFA2` `MOV qword ptr [RBP + -0x30],RDI`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFD0:8)
unique_D500:8 = COPY(RDI)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000CFA6` `MOV R15,RSI`

```text
R15 = COPY(RSI)
```

### `0x14000CFA9` `CMP RSI,R12`

```text
unique_7A900:8 = COPY(R12)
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

### `0x14000CFAC` `JNC 0x14000d0e4`

```text
unique_24D00:1 = BOOL_NEGATE(CF)
CBRANCH(ram[0x14000D0E4]:8, unique_24D00:1)
```

### `0x14000CFB2` `MOV R14D,dword ptr [RBP + -0x2c]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFD4:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
R14D = COPY(unique_23D00:4)
R14 = INT_ZEXT(R14D)
```

### `0x14000CFB6` `MOVZX EAX,word ptr [R15]`

```text
unique_23C00:2 = LOAD(ram, R15)
EAX = INT_ZEXT(unique_23C00:2)
RAX = INT_ZEXT(EAX)
```

### `0x14000CFBA` `MOVZX ECX,AX`

```text
ECX = INT_ZEXT(AX)
RCX = INT_ZEXT(ECX)
```

### `0x14000CFBD` `MOV word ptr [RBP + -0x38],AX`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFC8:8)
unique_D300:2 = COPY(AX)
STORE(ram, unique_8F00:8, unique_D300:2)
```

### `0x14000CFC1` `CALL 0x14000d52c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000CFC6:8)
CALL(ram[0x14000D52C]:8)
```

### `0x14000CFC6` `MOVZX ECX,word ptr [RBP + -0x38]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFC8:8)
unique_23C00:2 = LOAD(ram, unique_8F00:8)
ECX = INT_ZEXT(unique_23C00:2)
RCX = INT_ZEXT(ECX)
```

### `0x14000CFCA` `CMP AX,CX`

```text
unique_7A000:2 = COPY(CX)
CF = INT_LESS(AX, unique_7A000:2)
OF = INT_SBORROW(AX, unique_7A000:2)
unique_7A200:2 = INT_SUB(AX, unique_7A000:2)
SF = INT_SLESS(unique_7A200:2, 0x0:2)
ZF = INT_EQUAL(unique_7A200:2, 0x0:2)
unique_58300:2 = INT_AND(unique_7A200:2, 0xFF:2)
unique_58400:1 = POPCOUNT(unique_58300:2)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000CFCD` `JNZ 0x14000d008`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000D008]:8, unique_24F00:1)
```

### `0x14000CFCF` `ADD R14D,0x2`

```text
CF = INT_CARRY(R14D, 0x2:4)
OF = INT_SCARRY(R14D, 0x2:4)
R14D = INT_ADD(R14D, 0x2:4)
R14 = INT_ZEXT(R14D)
SF = INT_SLESS(R14D, 0x0:4)
ZF = INT_EQUAL(R14D, 0x0:4)
unique_58300:4 = INT_AND(R14D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000CFD3` `MOV dword ptr [RBP + -0x2c],R14D`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFD4:8)
unique_D400:4 = COPY(R14D)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000CFD7` `CMP CX,0xa`

```text
unique_78800:2 = COPY(CX)
CF = INT_LESS(unique_78800:2, 0xA:2)
OF = INT_SBORROW(unique_78800:2, 0xA:2)
unique_78A00:2 = INT_SUB(unique_78800:2, 0xA:2)
SF = INT_SLESS(unique_78A00:2, 0x0:2)
ZF = INT_EQUAL(unique_78A00:2, 0x0:2)
unique_58300:2 = INT_AND(unique_78A00:2, 0xFF:2)
unique_58400:1 = POPCOUNT(unique_58300:2)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000CFDB` `JNZ 0x14000cffa`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000CFFA]:8, unique_24F00:1)
```

### `0x14000CFDD` `MOV ECX,0xd`

```text
RCX = COPY(0xD:8)
```

### `0x14000CFE2` `CALL 0x14000d52c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000CFE7:8)
CALL(ram[0x14000D52C]:8)
```

### `0x14000CFE7` `MOV ECX,0xd`

```text
RCX = COPY(0xD:8)
```

### `0x14000CFEC` `CMP AX,CX`

```text
unique_7A000:2 = COPY(CX)
CF = INT_LESS(AX, unique_7A000:2)
OF = INT_SBORROW(AX, unique_7A000:2)
unique_7A200:2 = INT_SUB(AX, unique_7A000:2)
SF = INT_SLESS(unique_7A200:2, 0x0:2)
ZF = INT_EQUAL(unique_7A200:2, 0x0:2)
unique_58300:2 = INT_AND(unique_7A200:2, 0xFF:2)
unique_58400:1 = POPCOUNT(unique_58300:2)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000CFEF` `JNZ 0x14000d008`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000D008]:8, unique_24F00:1)
```

### `0x14000CFF1` `INC R14D`

```text
OF = INT_SCARRY(R14D, 0x1:4)
R14D = INT_ADD(R14D, 0x1:4)
R14 = INT_ZEXT(R14D)
SF = INT_SLESS(R14D, 0x0:4)
ZF = INT_EQUAL(R14D, 0x0:4)
unique_58300:4 = INT_AND(R14D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000CFF4` `MOV dword ptr [RBP + -0x2c],R14D`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFD4:8)
unique_D400:4 = COPY(R14D)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000CFF8` `INC EDI`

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

### `0x14000CFFA` `ADD R15,0x2`

```text
CF = INT_CARRY(R15, 0x2:8)
OF = INT_SCARRY(R15, 0x2:8)
R15 = INT_ADD(R15, 0x2:8)
SF = INT_SLESS(R15, 0x0:8)
ZF = INT_EQUAL(R15, 0x0:8)
unique_58300:8 = INT_AND(R15, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000CFFE` `CMP R15,R12`

```text
unique_7A900:8 = COPY(R12)
CF = INT_LESS(R15, unique_7A900:8)
OF = INT_SBORROW(R15, unique_7A900:8)
unique_7AB00:8 = INT_SUB(R15, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D001` `JC 0x14000cfb6`

```text
CBRANCH(ram[0x14000CFB6]:8, CF)
```

### `0x14000D003` `JMP 0x14000d0e4`

```text
BRANCH(ram[0x14000D0E4]:8)
```

### `0x14000D008` `CALL qword ptr [0x14000e068]`

```text
unique_75000:8 = COPY(ram[0x14000E068]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000D00E:8)
CALLIND(unique_75000:8)
```

### `0x14000D00E` `MOV dword ptr [RBP + -0x30],EAX`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFD0:8)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000D011` `JMP 0x14000d0e4`

```text
BRANCH(ram[0x14000D0E4]:8)
```

### `0x14000D016` `MOV R9D,R14D`

```text
R9D = COPY(R14D)
R9 = INT_ZEXT(R9D)
```

### `0x14000D019` `MOV qword ptr [RSP + 0x20],RBX`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000D01E` `MOV R8,RSI`

```text
R8 = COPY(RSI)
```

### `0x14000D021` `LEA RCX,[RBP + -0x30]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFD0:8)
RCX = COPY(unique_8F00:8)
```

### `0x14000D025` `MOV EDX,R13D`

```text
EDX = COPY(R13D)
RDX = INT_ZEXT(EDX)
```

### `0x14000D028` `CALL 0x14000c50c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000D02D:8)
CALL(ram[0x14000C50C]:8)
```

### `0x14000D02D` `MOVSD XMM0, qword ptr [RAX]`

```text
unique_D500:8 = LOAD(ram, RAX)
XMM0_Qa = COPY(unique_D500:8)
XMM0_Qb = COPY(0x0:8)
```

### `0x14000D031` `MOV EDI,dword ptr [RAX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x8:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EDI = COPY(unique_23D00:4)
RDI = INT_ZEXT(EDI)
```

### `0x14000D034` `JMP 0x14000d0e9`

```text
BRANCH(ram[0x14000D0E9]:8)
```

### `0x14000D039` `LEA R8,[0x14001a5d0]`

```text
R8 = COPY(0x14001A5D0:8)
```

### `0x14000D040` `MOV RCX,R13`

```text
RCX = COPY(R13)
```

### `0x14000D043` `MOV RAX,R13`

```text
RAX = COPY(R13)
```

### `0x14000D046` `SAR RAX,0x6`

```text
unique_C3A00:4 = INT_AND(0x6:4, 0x3F:4)
unique_C3B00:8 = COPY(RAX)
RAX = INT_SRIGHT(RAX, unique_C3A00:4)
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

### `0x14000D04A` `AND ECX,0x3f`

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

### `0x14000D04D` `MOV RDX,qword ptr [R8 + RAX*0x8]`

```text
unique_9300:8 = INT_MULT(RAX, 0x8:8)
unique_9500:8 = INT_ADD(R8, unique_9300:8)
unique_23E00:8 = LOAD(ram, unique_9500:8)
RDX = COPY(unique_23E00:8)
```

### `0x14000D051` `LEA RCX,[RCX + RCX*0x8]`

```text
unique_9300:8 = INT_MULT(RCX, 0x8:8)
unique_9500:8 = INT_ADD(RCX, unique_9300:8)
RCX = COPY(unique_9500:8)
```

### `0x14000D055` `CMP byte ptr [RDX + RCX*0x8 + 0x38],DIL`

```text
unique_9E00:8 = INT_ADD(0x38:8, RDX)
unique_9F00:8 = INT_MULT(RCX, 0x8:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_23B00:1 = LOAD(ram, unique_A100:8)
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

### `0x14000D05A` `JGE 0x14000d0b1`

```text
unique_25C00:1 = INT_EQUAL(OF, SF)
CBRANCH(ram[0x14000D0B1]:8, unique_25C00:1)
```

### `0x14000D05C` `MOVSX ECX,byte ptr [RBP + -0x38]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFC8:8)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
ECX = INT_SEXT(unique_23B00:1)
RCX = INT_ZEXT(ECX)
```

### `0x14000D060` `TEST ECX,ECX`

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

### `0x14000D062` `JZ 0x14000d09a`

```text
CBRANCH(ram[0x14000D09A]:8, ZF)
```

### `0x14000D064` `SUB ECX,0x1`

```text
CF = INT_LESS(ECX, 0x1:4)
OF = INT_SBORROW(ECX, 0x1:4)
ECX = INT_SUB(ECX, 0x1:4)
RCX = INT_ZEXT(ECX)
SF = INT_SLESS(ECX, 0x0:4)
ZF = INT_EQUAL(ECX, 0x0:4)
unique_58300:4 = INT_AND(ECX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D067` `JZ 0x14000d086`

```text
CBRANCH(ram[0x14000D086]:8, ZF)
```

### `0x14000D069` `CMP ECX,0x1`

```text
unique_78B00:4 = COPY(ECX)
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

### `0x14000D06C` `JNZ 0x14000d0f5`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000D0F5]:8, unique_24F00:1)
```

### `0x14000D072` `MOV R9D,R14D`

```text
R9D = COPY(R14D)
R9 = INT_ZEXT(R9D)
```

### `0x14000D075` `LEA RCX,[RBP + -0x30]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFD0:8)
RCX = COPY(unique_8F00:8)
```

### `0x14000D079` `MOV R8,RSI`

```text
R8 = COPY(RSI)
```

### `0x14000D07C` `MOV EDX,R13D`

```text
EDX = COPY(R13D)
RDX = INT_ZEXT(EDX)
```

### `0x14000D07F` `CALL 0x14000caa8`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000D084:8)
CALL(ram[0x14000CAA8]:8)
```

### `0x14000D084` `JMP 0x14000d02d`

```text
BRANCH(ram[0x14000D02D]:8)
```

### `0x14000D086` `MOV R9D,R14D`

```text
R9D = COPY(R14D)
R9 = INT_ZEXT(R9D)
```

### `0x14000D089` `LEA RCX,[RBP + -0x30]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFD0:8)
RCX = COPY(unique_8F00:8)
```

### `0x14000D08D` `MOV R8,RSI`

```text
R8 = COPY(RSI)
```

### `0x14000D090` `MOV EDX,R13D`

```text
EDX = COPY(R13D)
RDX = INT_ZEXT(EDX)
```

### `0x14000D093` `CALL 0x14000cbc4`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000D098:8)
CALL(ram[0x14000CBC4]:8)
```

### `0x14000D098` `JMP 0x14000d02d`

```text
BRANCH(ram[0x14000D02D]:8)
```

### `0x14000D09A` `MOV R9D,R14D`

```text
R9D = COPY(R14D)
R9 = INT_ZEXT(R9D)
```

### `0x14000D09D` `LEA RCX,[RBP + -0x30]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFD0:8)
RCX = COPY(unique_8F00:8)
```

### `0x14000D0A1` `MOV R8,RSI`

```text
R8 = COPY(RSI)
```

### `0x14000D0A4` `MOV EDX,R13D`

```text
EDX = COPY(R13D)
RDX = INT_ZEXT(EDX)
```

### `0x14000D0A7` `CALL 0x14000c9a0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000D0AC:8)
CALL(ram[0x14000C9A0]:8)
```

### `0x14000D0AC` `JMP 0x14000d02d`

```text
BRANCH(ram[0x14000D02D]:8)
```

### `0x14000D0B1` `MOV RCX,qword ptr [RDX + RCX*0x8 + 0x28]`

```text
unique_9E00:8 = INT_ADD(0x28:8, RDX)
unique_9F00:8 = INT_MULT(RCX, 0x8:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_23E00:8 = LOAD(ram, unique_A100:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000D0B6` `LEA R9,[RBP + -0x2c]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFD4:8)
R9 = COPY(unique_8F00:8)
```

### `0x14000D0BA` `XOR EAX,EAX`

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

### `0x14000D0BC` `MOV RDX,RSI`

```text
RDX = COPY(RSI)
```

### `0x14000D0BF` `AND qword ptr [RSP + 0x20],RAX`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D500:8 = LOAD(ram, unique_9D00:8)
unique_D500:8 = INT_AND(unique_D500:8, RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
unique_D500:8 = LOAD(ram, unique_9D00:8)
SF = INT_SLESS(unique_D500:8, 0x0:8)
unique_D500:8 = LOAD(ram, unique_9D00:8)
ZF = INT_EQUAL(unique_D500:8, 0x0:8)
unique_D500:8 = LOAD(ram, unique_9D00:8)
unique_58300:8 = INT_AND(unique_D500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D0C4` `MOV R8D,R14D`

```text
R8D = COPY(R14D)
R8 = INT_ZEXT(R8D)
```

### `0x14000D0C7` `MOV qword ptr [RBP + -0x30],RAX`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFD0:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000D0CB` `MOV dword ptr [RBP + -0x28],EAX`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFD8:8)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000D0CE` `CALL qword ptr [0x14000e1a8]`

```text
unique_75000:8 = COPY(ram[0x14000E1A8]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000D0D4:8)
CALLIND(unique_75000:8)
```

### `0x14000D0D4` `TEST EAX,EAX`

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

### `0x14000D0D6` `JNZ 0x14000d0e1`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000D0E1]:8, unique_24F00:1)
```

### `0x14000D0D8` `CALL qword ptr [0x14000e068]`

```text
unique_75000:8 = COPY(ram[0x14000E068]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000D0DE:8)
CALLIND(unique_75000:8)
```

### `0x14000D0DE` `MOV dword ptr [RBP + -0x30],EAX`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFD0:8)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000D0E1` `MOV EDI,dword ptr [RBP + -0x28]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFD8:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EDI = COPY(unique_23D00:4)
RDI = INT_ZEXT(EDI)
```

### `0x14000D0E4` `MOVSD XMM0, qword ptr [RBP + -0x30]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFD0:8)
unique_D500:8 = LOAD(ram, unique_8F00:8)
XMM0_Qa = COPY(unique_D500:8)
XMM0_Qb = COPY(0x0:8)
```

### `0x14000D0E9` `MOVSD qword ptr [RBP + -0x20], XMM0`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFE0:8)
unique_D500:8 = COPY(XMM0_Qa)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000D0EE` `LEA R8,[0x14001a5d0]`

```text
R8 = COPY(0x14001A5D0:8)
```

### `0x14000D0F5` `MOV RAX,qword ptr [RBP + -0x20]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFE0:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000D0F9` `SHR RAX,0x20`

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

### `0x14000D0FD` `TEST EAX,EAX`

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

### `0x14000D0FF` `JNZ 0x14000d16d`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000D16D]:8, unique_24F00:1)
```

### `0x14000D101` `MOV EAX,dword ptr [RBP + -0x20]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFE0:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000D104` `TEST EAX,EAX`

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

### `0x14000D106` `JZ 0x14000d134`

```text
CBRANCH(ram[0x14000D134]:8, ZF)
```

### `0x14000D108` `CMP EAX,0x5`

```text
unique_78B00:4 = COPY(EAX)
CF = INT_LESS(unique_78B00:4, 0x5:4)
OF = INT_SBORROW(unique_78B00:4, 0x5:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x5:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D10B` `JNZ 0x14000d124`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000D124]:8, unique_24F00:1)
```

### `0x14000D10D` `MOV byte ptr [RBX + 0x30],0x1`

```text
unique_8F00:8 = INT_ADD(RBX, 0x30:8)
unique_D200:1 = COPY(0x1:1)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x14000D111` `MOV dword ptr [RBX + 0x2c],0x9`

```text
unique_8F00:8 = INT_ADD(RBX, 0x2C:8)
unique_D400:4 = COPY(0x9:4)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000D118` `MOV byte ptr [RBX + 0x38],0x1`

```text
unique_8F00:8 = INT_ADD(RBX, 0x38:8)
unique_D200:1 = COPY(0x1:1)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x14000D11C` `MOV dword ptr [RBX + 0x34],EAX`

```text
unique_8F00:8 = INT_ADD(RBX, 0x34:8)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000D11F` `JMP 0x14000ceb7`

```text
BRANCH(ram[0x14000CEB7]:8)
```

### `0x14000D124` `MOV ECX,dword ptr [RBP + -0x20]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFE0:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x14000D127` `MOV RDX,RBX`

```text
RDX = COPY(RBX)
```

### `0x14000D12A` `CALL 0x140002b74`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000D12F:8)
CALL(ram[0x140002B74]:8)
```

### `0x14000D12F` `JMP 0x14000ceb7`

```text
BRANCH(ram[0x14000CEB7]:8)
```

### `0x14000D134` `MOV RCX,R13`

```text
RCX = COPY(R13)
```

### `0x14000D137` `MOV RAX,R13`

```text
RAX = COPY(R13)
```

### `0x14000D13A` `SAR RAX,0x6`

```text
unique_C3A00:4 = INT_AND(0x6:4, 0x3F:4)
unique_C3B00:8 = COPY(RAX)
RAX = INT_SRIGHT(RAX, unique_C3A00:4)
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

### `0x14000D13E` `AND ECX,0x3f`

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

### `0x14000D141` `MOV RAX,qword ptr [R8 + RAX*0x8]`

```text
unique_9300:8 = INT_MULT(RAX, 0x8:8)
unique_9500:8 = INT_ADD(R8, unique_9300:8)
unique_23E00:8 = LOAD(ram, unique_9500:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000D145` `LEA RCX,[RCX + RCX*0x8]`

```text
unique_9300:8 = INT_MULT(RCX, 0x8:8)
unique_9500:8 = INT_ADD(RCX, unique_9300:8)
RCX = COPY(unique_9500:8)
```

### `0x14000D149` `TEST byte ptr [RAX + RCX*0x8 + 0x38],0x40`

```text
unique_9E00:8 = INT_ADD(0x38:8, RAX)
unique_9F00:8 = INT_MULT(RCX, 0x8:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_23B00:1 = LOAD(ram, unique_A100:8)
unique_D2700:1 = INT_AND(unique_23B00:1, 0x40:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D14E` `JZ 0x14000d155`

```text
CBRANCH(ram[0x14000D155]:8, ZF)
```

### `0x14000D150` `CMP byte ptr [RSI],0x1a`

```text
unique_23B00:1 = LOAD(ram, RSI)
unique_77C00:1 = COPY(unique_23B00:1)
CF = INT_LESS(unique_77C00:1, 0x1A:1)
OF = INT_SBORROW(unique_77C00:1, 0x1A:1)
unique_77E00:1 = INT_SUB(unique_77C00:1, 0x1A:1)
SF = INT_SLESS(unique_77E00:1, 0x0:1)
ZF = INT_EQUAL(unique_77E00:1, 0x0:1)
unique_58300:1 = INT_AND(unique_77E00:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D153` `JZ 0x14000d174`

```text
CBRANCH(ram[0x14000D174]:8, ZF)
```

### `0x14000D155` `AND dword ptr [RBX + 0x34],0x0`

```text
unique_8F00:8 = INT_ADD(RBX, 0x34:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_D400:4 = INT_AND(unique_D400:4, 0x0:4)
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

### `0x14000D159` `MOV byte ptr [RBX + 0x30],0x1`

```text
unique_8F00:8 = INT_ADD(RBX, 0x30:8)
unique_D200:1 = COPY(0x1:1)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x14000D15D` `MOV dword ptr [RBX + 0x2c],0x1c`

```text
unique_8F00:8 = INT_ADD(RBX, 0x2C:8)
unique_D400:4 = COPY(0x1C:4)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000D164` `MOV byte ptr [RBX + 0x38],0x1`

```text
unique_8F00:8 = INT_ADD(RBX, 0x38:8)
unique_D200:1 = COPY(0x1:1)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x14000D168` `JMP 0x14000ceb7`

```text
BRANCH(ram[0x14000CEB7]:8)
```

### `0x14000D16D` `MOV EAX,dword ptr [RBP + -0x1c]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFE4:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000D170` `SUB EAX,EDI`

```text
CF = INT_LESS(EAX, EDI)
OF = INT_SBORROW(EAX, EDI)
EAX = INT_SUB(EAX, EDI)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D172` `JMP 0x14000d176`

```text
BRANCH(ram[0x14000D176]:8)
```

### `0x14000D174` `XOR EAX,EAX`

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

### `0x14000D176` `ADD RSP,0x68`

```text
CF = INT_CARRY(RSP, 0x68:8)
OF = INT_SCARRY(RSP, 0x68:8)
RSP = INT_ADD(RSP, 0x68:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D17A` `POP R15`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R15 = COPY(unique_A7200:8)
```

### `0x14000D17C` `POP R14`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R14 = COPY(unique_A7200:8)
```

### `0x14000D17E` `POP R13`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R13 = COPY(unique_A7200:8)
```

### `0x14000D180` `POP R12`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R12 = COPY(unique_A7200:8)
```

### `0x14000D182` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x14000D183` `POP RSI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RSI = COPY(unique_A7200:8)
```

### `0x14000D184` `POP RBX`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBX = COPY(unique_A7200:8)
```

### `0x14000D185` `POP RBP`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBP = COPY(unique_A7200:8)
```

### `0x14000D186` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1`<br>Return type | [`int4`](types/int4.md) |
| Parameter `param_2` | `PdbFunctionType_4216` |
| Parameter `param_4` | `PdbFunctionType_4266` |
| Parameter `param_3` | [`uint4`](types/uint4.md) |

## Decompiled C

```c
#include "functions/FUN_14000CE58/FUN_14000CE58.h"
#include "types/builtins.h"
#include "types/pdb/crt/crt.h"
#include "functions/FUN_140002984/FUN_140002984.h"
#include "functions/FUN_140002B74/FUN_140002B74.h"
#include "functions/FUN_1400059B0/FUN_1400059B0.h"
#include "functions/FUN_14000C048/FUN_14000C048.h"
#include "functions/FUN_14000C50C/FUN_14000C50C.h"
#include "functions/FUN_14000C9A0/FUN_14000C9A0.h"
#include "functions/FUN_14000CAA8/FUN_14000CAA8.h"
#include "functions/FUN_14000CBC4/FUN_14000CBC4.h"
#include "functions/FUN_14000D238/FUN_14000D238.h"
#include "functions/FUN_14000D52C/FUN_14000D52C.h"
#include "globals/data/_global/default.h"


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int4 __cdecl _write_nolock(int4 param_1, void_t* param_2, uint4 param_3, ::crt::cached_ptd_host_* param_4)

{
  uint2 uVar1;
  uint4 uVar2;
  int4 iVar3;
  undefined4 xVar4;
  undefined8 * puVar5;
  int4 iVar6;
  int8 iVar7;
  uint8 uVar8;
  wchar_t *pwVar9;
  crt::lowio_text_mode cVar10;
  wchar_t wVar11;
  int4 iVar12;
  undefined8 xVar13;
  undefined8 local_70;
  int4 local_68;
  undefined8 local_60;
  undefined4 local_50 [4];

  iVar6 = 0;
  uVar8 = (uint8)param_3;
  if (param_3 == 0) {
    return 0;
  }
  if (param_2 == 0) {
code_r0x00014000ce88:
    (param_4->_current_doserrno)._valid = true;
    (param_4->_current_doserrno)._value = 0;
    (param_4->_current_errno)._valid = true;
    (param_4->_current_errno)._value = 0x16;
    _invalid_parameter_internal
              (static_cast<wchar_t*>(nullptr),static_cast<wchar_t*>(nullptr),
               static_cast<wchar_t*>(nullptr),0,0,param_4);
    return -1;
  }
  uVar2 = param_1 & 0x3f;
  iVar7 = (int8)param_1 >> 6;
  cVar10 = __pioinfo[iVar7][uVar2].textmode;
  if (((uint1)(cVar10 + static_cast<crt::lowio_text_mode>(0xff)) < 2) && ((~param_3 & 1) == 0))
  goto code_r0x00014000ce88;
  if ((__pioinfo[iVar7][uVar2].osfile & 0x20) != 0) {
    _lseeki64_nolock_internal(param_1,0,2,param_4);
  }
  local_60 = 0;
  iVar3 = _isatty(param_1);
  if ((iVar3 == 0) || (-1 < (char)__pioinfo[iVar7][uVar2].osfile)) {
code_r0x00014000d040:
    if (-1 < (char)__pioinfo[iVar7][param_1 & 0x3fU].osfile) {
      local_70 = 0;
      local_68 = 0;
      iVar3 = __imp_WriteFile((void_t*)__pioinfo[iVar7][param_1 & 0x3fU].osfhnd,param_2,param_3,
                        (void_t*)((int8)&local_70 + 4),static_cast<void_t*>(nullptr));
      iVar6 = local_68;
      xVar13 = local_70;
      if (iVar3 == 0) {
        xVar4 = __imp_GetLastError();
        local_70 = CONCAT44(re::subpiece<4U, 4U>(local_70),xVar4);
        iVar6 = local_68;
        xVar13 = local_70;
      }
      goto code_r0x00014000d0f5;
    }
    if (cVar10 == ::crt::lowio_text_mode::ansi) {
      puVar5 = write_text_ansi_nolock
                         (static_cast<undefined8 *>(static_cast<void *>(&local_70)),param_1,param_2
                          ,uVar8);
    }
    else if (cVar10 == ::crt::lowio_text_mode::utf8) {
      puVar5 = write_text_utf8_nolock
                         (static_cast<undefined8 *>(static_cast<void *>(&local_70)),param_1,
                          static_cast<wchar_t *>(param_2),param_3);
    }
    else {
      xVar13 = local_60;
      if (cVar10 != ::crt::lowio_text_mode::utf16le) goto code_r0x00014000d0f5;
      puVar5 = write_text_utf16le_nolock
                         (static_cast<undefined8 *>(static_cast<void *>(&local_70)),param_1,
                          static_cast<int2 *>(param_2),uVar8);
    }
  }
  else {
    if (param_4->_locale_status == ::crt::cached_ptd_host::locale_status::uninitialized) {
      crt::cached_ptd_host::update_locale_slow(param_4);
    }
    if ((((param_4->_locale_pointers).locinfo)->locale_name[2] == 0) &&
       (__pioinfo[iVar7][uVar2].textmode == ::crt::lowio_text_mode::ansi))
    goto code_r0x00014000d040;
    local_50[0] = 0;
    iVar3 = __imp_GetConsoleMode(__pioinfo[iVar7][uVar2].osfhnd,local_50);
    if (iVar3 == 0) goto code_r0x00014000d040;
    if (cVar10 != ::crt::lowio_text_mode::ansi) {
      if ((cVar10 == ::crt::lowio_text_mode::utf8) ||
         (xVar13 = local_60, cVar10 == ::crt::lowio_text_mode::utf16le)) {
        local_70 = 0;
        xVar13 = local_70;
        if (param_2 < (wchar_t *)((int8)param_2 + uVar8)) {
          re::subpiece<4U, 4U>(local_70) = 0;
          pwVar9 = static_cast<wchar_t *>(param_2);
          iVar3 = re::subpiece<4U, 4U>(local_70);
          do {
            wVar11 = *pwVar9;
            uVar1 = _putwch_nolock(wVar11);
            if (uVar1 != wVar11) {
code_r0x00014000d008:
              xVar4 = __imp_GetLastError();
              local_70 = CONCAT44(re::subpiece<4U, 4U>(local_70),xVar4);
              xVar13 = local_70;
              break;
            }
            local_70 = CONCAT44(iVar3 + 2,(undefined4)local_70);
            iVar12 = iVar3 + 2;
            if (wVar11 == 10) {
              uVar1 = _putwch_nolock(0xd);
              if (uVar1 != 0xd) goto code_r0x00014000d008;
              local_70 = CONCAT44(iVar3 + 3,(undefined4)local_70);
              iVar6 = iVar6 + 1;
              iVar12 = iVar3 + 3;
            }
            iVar3 = iVar12;
            pwVar9 = pwVar9 + 1;
            xVar13 = local_70;
          } while (pwVar9 < (wchar_t *)((int8)param_2 + uVar8));
        }
      }
      goto code_r0x00014000d0f5;
    }
    puVar5 = write_double_translated_ansi_nolock
                       (static_cast<undefined8 *>(static_cast<void *>(&local_70)),param_1,
                        static_cast<uint1 *>(param_2),uVar8,param_4);
  }
  iVar6 = *(int4 *)(puVar5 + 1);
  xVar13 = *puVar5;
code_r0x00014000d0f5:
  local_60 = xVar13;
  iVar3 = (int4)((uint8)local_60 >> 0x20);
  if (iVar3 != 0) {
    return iVar3 - iVar6;
  }
  if ((uint4)local_60 != 0) {
    if ((uint4)local_60 == 5) {
      (param_4->_current_errno)._valid = true;
      (param_4->_current_errno)._value = 9;
      (param_4->_current_doserrno)._valid = true;
      (param_4->_current_doserrno)._value = 5;
      return -1;
    }
    acrt::errno_map_os_error_ptd
              (static_cast<uint4>(reinterpret_cast<uint8>((uint4)local_60)),param_4);
    return -1;
  }
  if (((__pioinfo[iVar7][param_1 & 0x3f].osfile & 0x40) == 0) || (*(char *)param_2 != '\x1a')) {
    (param_4->_current_doserrno)._value = 0;
    (param_4->_current_errno)._valid = true;
    (param_4->_current_errno)._value = 0x1c;
    (param_4->_current_doserrno)._valid = true;
    return -1;
  }
  return 0;
}
```
