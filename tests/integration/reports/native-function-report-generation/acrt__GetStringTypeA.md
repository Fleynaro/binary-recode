# Function `acrt::GetStringTypeA` at `0x140004E74`

## Function information

- **Entry address:** `0x140004E74`
- **Name:** `acrt::GetStringTypeA`
- **Namespace:** `acrt`
- **Signature:** `int4 __cdecl GetStringTypeA(::crt::locale::pointers* param_1, uint4 param_2, int1* param_3, int4 param_4, uint2* param_5, int4 param_6, int4 param_7)`
- **Body ranges:** `0x140004E74-0x140005002`
- **Body address count:** `399`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `7`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [_free_base.md](_free_base.md) — `_free_base` at `0x140002C00`
- [_LocaleUpdate___LocaleUpdate.md](_LocaleUpdate___LocaleUpdate.md) — `_LocaleUpdate` at `0x140004108`
- [_malloc_base.md](_malloc_base.md) — `_malloc_base` at `0x140004DE0`
- [acrt__MultiByteToWideChar.md](acrt__MultiByteToWideChar.md) — `acrt::MultiByteToWideChar` at `0x140005004`
- [memset.md](memset.md) — `memset` at `0x140006AA0`
- [__chkstk.md](__chkstk.md) — `__chkstk` at `0x14000B270`
- [__security_check_cookie.md](__security_check_cookie.md) — `__security_check_cookie` at `0x14000D790`

### Calling functions

- [setSBUpLow.md](setSBUpLow.md) — `setSBUpLow` at `0x1400042BC`

</details>

## Low p-code

- **Original instructions:** `114`
- **P-code instructions (operations):** `526`

<details>
<summary>Expand low p-code</summary>

### `0x140004E74` `PUSH RBP`

```text
unique_4F900:8 = COPY(RBP)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140004E76` `PUSH R12`

```text
unique_4F900:8 = COPY(R12)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140004E78` `PUSH R13`

```text
unique_4F900:8 = COPY(R13)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140004E7A` `PUSH R14`

```text
unique_4F900:8 = COPY(R14)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140004E7C` `PUSH R15`

```text
unique_4F900:8 = COPY(R15)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140004E7E` `SUB RSP,0x60`

```text
CF = INT_LESS(RSP, 0x60:8)
OF = INT_SBORROW(RSP, 0x60:8)
RSP = INT_SUB(RSP, 0x60:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004E82` `LEA RBP,[RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
RBP = COPY(unique_9D00:8)
```

### `0x140004E87` `MOV qword ptr [RBP + 0x60],RBX`

```text
unique_8F00:8 = INT_ADD(RBP, 0x60:8)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140004E8B` `MOV qword ptr [RBP + 0x68],RSI`

```text
unique_8F00:8 = INT_ADD(RBP, 0x68:8)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140004E8F` `MOV qword ptr [RBP + 0x70],RDI`

```text
unique_8F00:8 = INT_ADD(RBP, 0x70:8)
unique_D500:8 = COPY(RDI)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140004E93` `MOV RAX,qword ptr [0x1400197e0]`

```text
RAX = COPY(ram[0x1400197E0]:8)
```

### `0x140004E9A` `XOR RAX,RBP`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
RAX = INT_XOR(RAX, RBP)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004E9D` `MOV qword ptr [RBP + 0x28],RAX`

```text
unique_8F00:8 = INT_ADD(RBP, 0x28:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140004EA1` `MOV R13D,EDX`

```text
R13D = COPY(EDX)
R13 = INT_ZEXT(R13D)
```

### `0x140004EA4` `MOV R15D,R9D`

```text
R15D = COPY(R9D)
R15 = INT_ZEXT(R15D)
```

### `0x140004EA7` `MOV RDX,RCX`

```text
RDX = COPY(RCX)
```

### `0x140004EAA` `MOV R12,R8`

```text
R12 = COPY(R8)
```

### `0x140004EAD` `LEA RCX,[RBP + 0x8]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x8:8)
RCX = COPY(unique_8F00:8)
```

### `0x140004EB1` `CALL 0x140004108`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004EB6:8)
CALL(ram[0x140004108]:8)
```

### `0x140004EB6` `MOV EDI,dword ptr [RBP + 0x88]`

```text
unique_9100:8 = INT_ADD(RBP, 0x88:8)
unique_23D00:4 = LOAD(ram, unique_9100:8)
EDI = COPY(unique_23D00:4)
RDI = INT_ZEXT(EDI)
```

### `0x140004EBC` `TEST EDI,EDI`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3300:4 = INT_AND(EDI, EDI)
SF = INT_SLESS(unique_D3300:4, 0x0:4)
ZF = INT_EQUAL(unique_D3300:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D3300:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004EBE` `JNZ 0x140004ec7`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140004EC7]:8, unique_24F00:1)
```

### `0x140004EC0` `MOV RAX,qword ptr [RBP + 0x10]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x10:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x140004EC4` `MOV EDI,dword ptr [RAX + 0xc]`

```text
unique_8F00:8 = INT_ADD(RAX, 0xC:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EDI = COPY(unique_23D00:4)
RDI = INT_ZEXT(EDI)
```

### `0x140004EC7` `NEG dword ptr [RBP + 0x90]`

```text
unique_9100:8 = INT_ADD(RBP, 0x90:8)
unique_D400:4 = LOAD(ram, unique_9100:8)
CF = INT_NOTEQUAL(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_9100:8)
OF = INT_SBORROW(0x0:4, unique_D400:4)
unique_D400:4 = LOAD(ram, unique_9100:8)
unique_D400:4 = INT_2COMP(unique_D400:4)
STORE(ram, unique_9100:8, unique_D400:4)
unique_D400:4 = LOAD(ram, unique_9100:8)
SF = INT_SLESS(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_9100:8)
ZF = INT_EQUAL(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_9100:8)
unique_58300:4 = INT_AND(unique_D400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004ECD` `MOV R9D,R15D`

```text
R9D = COPY(R15D)
R9 = INT_ZEXT(R9D)
```

### `0x140004ED0` `MOV R8,R12`

```text
R8 = COPY(R12)
```

### `0x140004ED3` `MOV ECX,EDI`

```text
ECX = COPY(EDI)
RCX = INT_ZEXT(ECX)
```

### `0x140004ED5` `SBB EDX,EDX`

```text
unique_57700:4 = INT_ZEXT(CF)
CF = INT_LESS(EDX, EDX)
OF = INT_SBORROW(EDX, EDX)
unique_57B00:4 = INT_SUB(EDX, EDX)
unique_57C00:1 = INT_LESS(unique_57B00:4, unique_57700:4)
CF = BOOL_OR(CF, unique_57C00:1)
unique_57E00:1 = INT_SBORROW(unique_57B00:4, unique_57700:4)
OF = BOOL_XOR(OF, unique_57E00:1)
EDX = INT_SUB(unique_57B00:4, unique_57700:4)
RDX = INT_ZEXT(EDX)
SF = INT_SLESS(EDX, 0x0:4)
ZF = INT_EQUAL(EDX, 0x0:4)
unique_58300:4 = INT_AND(EDX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004ED7` `AND dword ptr [RSP + 0x28],0x0`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D400:4 = LOAD(ram, unique_9D00:8)
unique_D400:4 = INT_AND(unique_D400:4, 0x0:4)
STORE(ram, unique_9D00:8, unique_D400:4)
unique_D400:4 = LOAD(ram, unique_9D00:8)
SF = INT_SLESS(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_9D00:8)
ZF = INT_EQUAL(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_9D00:8)
unique_58300:4 = INT_AND(unique_D400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004EDC` `AND qword ptr [RSP + 0x20],0x0`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D500:8 = LOAD(ram, unique_9D00:8)
unique_D500:8 = INT_AND(unique_D500:8, 0x0:8)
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

### `0x140004EE2` `AND EDX,0x8`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EDX = INT_AND(EDX, 0x8:4)
RDX = INT_ZEXT(EDX)
SF = INT_SLESS(EDX, 0x0:4)
ZF = INT_EQUAL(EDX, 0x0:4)
unique_58300:4 = INT_AND(EDX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004EE5` `INC EDX`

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

### `0x140004EE7` `CALL 0x140005004`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004EEC:8)
CALL(ram[0x140005004]:8)
```

### `0x140004EEC` `MOVSXD R14,EAX`

```text
R14 = INT_SEXT(EAX)
```

### `0x140004EEF` `TEST EAX,EAX`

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

### `0x140004EF1` `JNZ 0x140004efa`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140004EFA]:8, unique_24F00:1)
```

### `0x140004EF3` `XOR EDI,EDI`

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

### `0x140004EF5` `JMP 0x140004fca`

```text
BRANCH(ram[0x140004FCA]:8)
```

### `0x140004EFA` `MOV RSI,R14`

```text
RSI = COPY(R14)
```

### `0x140004EFD` `ADD RSI,RSI`

```text
CF = INT_CARRY(RSI, RSI)
OF = INT_SCARRY(RSI, RSI)
RSI = INT_ADD(RSI, RSI)
SF = INT_SLESS(RSI, 0x0:8)
ZF = INT_EQUAL(RSI, 0x0:8)
unique_58300:8 = INT_AND(RSI, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004F00` `LEA RAX,[RSI + 0x10]`

```text
unique_8F00:8 = INT_ADD(RSI, 0x10:8)
RAX = COPY(unique_8F00:8)
```

### `0x140004F04` `CMP RSI,RAX`

```text
unique_7A900:8 = COPY(RAX)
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

### `0x140004F07` `SBB RCX,RCX`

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

### `0x140004F0A` `AND RCX,RAX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
RCX = INT_AND(RCX, RAX)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004F0D` `JZ 0x140004fb0`

```text
CBRANCH(ram[0x140004FB0]:8, ZF)
```

### `0x140004F13` `CMP RCX,0x400`

```text
unique_78500:8 = COPY(RCX)
CF = INT_LESS(unique_78500:8, 0x400:8)
OF = INT_SBORROW(unique_78500:8, 0x400:8)
unique_78700:8 = INT_SUB(unique_78500:8, 0x400:8)
SF = INT_SLESS(unique_78700:8, 0x0:8)
ZF = INT_EQUAL(unique_78700:8, 0x0:8)
unique_58300:8 = INT_AND(unique_78700:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004F1A` `JA 0x140004f4d`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x140004F4D]:8, unique_25400:1)
```

### `0x140004F1C` `LEA RAX,[RCX + 0xf]`

```text
unique_8F00:8 = INT_ADD(RCX, 0xF:8)
RAX = COPY(unique_8F00:8)
```

### `0x140004F20` `CMP RAX,RCX`

```text
unique_7A900:8 = COPY(RCX)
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

### `0x140004F23` `JA 0x140004f2f`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x140004F2F]:8, unique_25400:1)
```

### `0x140004F25` `MOV RAX,0xffffffffffffff0`

```text
RAX = COPY(0xFFFFFFFFFFFFFF0:8)
```

### `0x140004F2F` `AND RAX,-0x10`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
RAX = INT_AND(RAX, 0xFFFFFFFFFFFFFFF0:8)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004F33` `CALL 0x14000b270`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004F38:8)
CALL(ram[0x14000B270]:8)
```

### `0x140004F38` `SUB RSP,RAX`

```text
CF = INT_LESS(RSP, RAX)
OF = INT_SBORROW(RSP, RAX)
RSP = INT_SUB(RSP, RAX)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004F3B` `LEA RBX,[RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
RBX = COPY(unique_9D00:8)
```

### `0x140004F40` `TEST RBX,RBX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RBX, RBX)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004F43` `JZ 0x140004fb2`

```text
CBRANCH(ram[0x140004FB2]:8, ZF)
```

### `0x140004F45` `MOV dword ptr [RBX],0xcccc`

```text
unique_D400:4 = COPY(0xCCCC:4)
STORE(ram, RBX, unique_D400:4)
```

### `0x140004F4B` `JMP 0x140004f60`

```text
BRANCH(ram[0x140004F60]:8)
```

### `0x140004F4D` `CALL 0x140004de0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004F52:8)
CALL(ram[0x140004DE0]:8)
```

### `0x140004F52` `MOV RBX,RAX`

```text
RBX = COPY(RAX)
```

### `0x140004F55` `TEST RAX,RAX`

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

### `0x140004F58` `JZ 0x140004f64`

```text
CBRANCH(ram[0x140004F64]:8, ZF)
```

### `0x140004F5A` `MOV dword ptr [RAX],0xdddd`

```text
unique_D400:4 = COPY(0xDDDD:4)
STORE(ram, RAX, unique_D400:4)
```

### `0x140004F60` `ADD RBX,0x10`

```text
CF = INT_CARRY(RBX, 0x10:8)
OF = INT_SCARRY(RBX, 0x10:8)
RBX = INT_ADD(RBX, 0x10:8)
SF = INT_SLESS(RBX, 0x0:8)
ZF = INT_EQUAL(RBX, 0x0:8)
unique_58300:8 = INT_AND(RBX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004F64` `TEST RBX,RBX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RBX, RBX)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004F67` `JZ 0x140004fb2`

```text
CBRANCH(ram[0x140004FB2]:8, ZF)
```

### `0x140004F69` `MOV R8,RSI`

```text
R8 = COPY(RSI)
```

### `0x140004F6C` `XOR EDX,EDX`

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

### `0x140004F6E` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x140004F71` `CALL 0x140006aa0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004F76:8)
CALL(ram[0x140006AA0]:8)
```

### `0x140004F76` `MOV R9D,R15D`

```text
R9D = COPY(R15D)
R9 = INT_ZEXT(R9D)
```

### `0x140004F79` `MOV dword ptr [RSP + 0x28],R14D`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D400:4 = COPY(R14D)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140004F7E` `MOV R8,R12`

```text
R8 = COPY(R12)
```

### `0x140004F81` `MOV qword ptr [RSP + 0x20],RBX`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140004F86` `MOV EDX,0x1`

```text
RDX = COPY(0x1:8)
```

### `0x140004F8B` `MOV ECX,EDI`

```text
ECX = COPY(EDI)
RCX = INT_ZEXT(ECX)
```

### `0x140004F8D` `CALL 0x140005004`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004F92:8)
CALL(ram[0x140005004]:8)
```

### `0x140004F92` `TEST EAX,EAX`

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

### `0x140004F94` `JZ 0x140004fb2`

```text
CBRANCH(ram[0x140004FB2]:8, ZF)
```

### `0x140004F96` `MOV R9,qword ptr [RBP + 0x80]`

```text
unique_9100:8 = INT_ADD(RBP, 0x80:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
R9 = COPY(unique_23E00:8)
```

### `0x140004F9D` `MOV R8D,EAX`

```text
R8D = COPY(EAX)
R8 = INT_ZEXT(R8D)
```

### `0x140004FA0` `MOV RDX,RBX`

```text
RDX = COPY(RBX)
```

### `0x140004FA3` `MOV ECX,R13D`

```text
ECX = COPY(R13D)
RCX = INT_ZEXT(ECX)
```

### `0x140004FA6` `CALL qword ptr [0x14000e130]`

```text
unique_75000:8 = COPY(ram[0x14000E130]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004FAC:8)
CALLIND(unique_75000:8)
```

### `0x140004FAC` `MOV EDI,EAX`

```text
EDI = COPY(EAX)
RDI = INT_ZEXT(EDI)
```

### `0x140004FAE` `JMP 0x140004fb9`

```text
BRANCH(ram[0x140004FB9]:8)
```

### `0x140004FB0` `XOR EBX,EBX`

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

### `0x140004FB2` `XOR EDI,EDI`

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

### `0x140004FB4` `TEST RBX,RBX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RBX, RBX)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004FB7` `JZ 0x140004fca`

```text
CBRANCH(ram[0x140004FCA]:8, ZF)
```

### `0x140004FB9` `LEA RCX,[RBX + -0x10]`

```text
unique_8F00:8 = INT_ADD(RBX, 0xFFFFFFFFFFFFFFF0:8)
RCX = COPY(unique_8F00:8)
```

### `0x140004FBD` `CMP dword ptr [RCX],0xdddd`

```text
unique_23D00:4 = LOAD(ram, RCX)
unique_78200:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_78200:4, 0xDDDD:4)
OF = INT_SBORROW(unique_78200:4, 0xDDDD:4)
unique_78400:4 = INT_SUB(unique_78200:4, 0xDDDD:4)
SF = INT_SLESS(unique_78400:4, 0x0:4)
ZF = INT_EQUAL(unique_78400:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004FC3` `JNZ 0x140004fca`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140004FCA]:8, unique_24F00:1)
```

### `0x140004FC5` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004FCA:8)
CALL(ram[0x140002C00]:8)
```

### `0x140004FCA` `CMP byte ptr [RBP + 0x20],0x0`

```text
unique_8F00:8 = INT_ADD(RBP, 0x20:8)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
unique_77C00:1 = COPY(unique_23B00:1)
CF = INT_LESS(unique_77C00:1, 0x0:1)
OF = INT_SBORROW(unique_77C00:1, 0x0:1)
unique_77E00:1 = INT_SUB(unique_77C00:1, 0x0:1)
SF = INT_SLESS(unique_77E00:1, 0x0:1)
ZF = INT_EQUAL(unique_77E00:1, 0x0:1)
unique_58300:1 = INT_AND(unique_77E00:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004FCE` `JZ 0x140004fdb`

```text
CBRANCH(ram[0x140004FDB]:8, ZF)
```

### `0x140004FD0` `MOV RAX,qword ptr [RBP + 0x8]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x140004FD4` `AND dword ptr [RAX + 0x3a8],0xfffffffd`

```text
unique_9100:8 = INT_ADD(RAX, 0x3A8:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D400:4 = LOAD(ram, unique_9100:8)
unique_D400:4 = INT_AND(unique_D400:4, 0xFFFFFFFD:4)
STORE(ram, unique_9100:8, unique_D400:4)
unique_D400:4 = LOAD(ram, unique_9100:8)
SF = INT_SLESS(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_9100:8)
ZF = INT_EQUAL(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_9100:8)
unique_58300:4 = INT_AND(unique_D400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004FDB` `MOV EAX,EDI`

```text
EAX = COPY(EDI)
RAX = INT_ZEXT(EAX)
```

### `0x140004FDD` `MOV RCX,qword ptr [RBP + 0x28]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x28:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x140004FE1` `XOR RCX,RBP`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
RCX = INT_XOR(RCX, RBP)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004FE4` `CALL 0x14000d790`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004FE9:8)
CALL(ram[0x14000D790]:8)
```

### `0x140004FE9` `MOV RBX,qword ptr [RBP + 0x60]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x60:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RBX = COPY(unique_23E00:8)
```

### `0x140004FED` `MOV RSI,qword ptr [RBP + 0x68]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x68:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RSI = COPY(unique_23E00:8)
```

### `0x140004FF1` `MOV RDI,qword ptr [RBP + 0x70]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x70:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RDI = COPY(unique_23E00:8)
```

### `0x140004FF5` `LEA RSP,[RBP + 0x30]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x30:8)
RSP = COPY(unique_8F00:8)
```

### `0x140004FF9` `POP R15`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R15 = COPY(unique_A7200:8)
```

### `0x140004FFB` `POP R14`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R14 = COPY(unique_A7200:8)
```

### `0x140004FFD` `POP R13`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R13 = COPY(unique_A7200:8)
```

### `0x140004FFF` `POP R12`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R12 = COPY(unique_A7200:8)
```

### `0x140005001` `POP RBP`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBP = COPY(unique_A7200:8)
```

### `0x140005002` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_4`<br>Parameter `param_6`<br>Parameter `param_7`<br>Return type | [`int4`](types/int4.md) |
| Parameter `param_3` | `PdbFunctionType_4178` |
| Parameter `param_1` | `PdbFunctionType_4466` |
| Parameter `param_5` | `PdbSimplePointer_4` |
| Parameter `param_2` | [`uint4`](types/uint4.md) |

## Decompiled C

```c
#include "functions/FUN_140004E74/FUN_140004E74.h"
#include "types/builtins.h"
#include "types/pdb/crt/locale/locale.h"
#include "functions/FUN_140002C00/FUN_140002C00.h"
#include "functions/FUN_140004108/FUN_140004108.h"
#include "functions/FUN_140004DE0/FUN_140004DE0.h"
#include "functions/FUN_140005004/FUN_140005004.h"
#include "functions/FUN_140006AA0/FUN_140006AA0.h"
#include "functions/FUN_14000B270/FUN_14000B270.h"
#include "functions/FUN_14000D790/FUN_14000D790.h"
#include "globals/data/_global/default.h"

namespace acrt {

/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */
/* WARNING: Function: __chkstk replaced with injection: alloca_probe */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int4 __cdecl GetStringTypeA(::crt::locale::pointers* param_1, uint4 param_2, int1* param_3, int4 param_4, uint2* param_5, int4 param_6, int4 param_7)

{
  int4 iVar1;
  uint8 uVar2;
  undefined4 *pxVar3;
  uint8 uVar4;
  undefined4 *pxVar5;
  undefined1 *pxVar6;
  undefined1 *pxVar7;
  undefined1 axStackY_88 [32];
  undefined4 local_58 [2];
  _LocaleUpdate_ _Stack_50;
  uint8 local_30;

  local_30 = recode_global___security_cookie ^ reinterpret_cast<uint8>(local_58);
  LocaleUpdate_ns::_LocaleUpdate(&_Stack_50,param_1);
  if (param_6 == 0) {
    param_6 = ((_Stack_50._locale_pointers.locinfo)->_public)._locale_lc_codepage;
  }
  iVar1 = acrt::MultiByteToWideChar(param_6,(-(uint4)(param_7 != 0) & 8) + 1,param_3,param_4,
                              static_cast<wchar_t*>(nullptr),0);
  if (iVar1 == 0) {
    iVar1 = 0;
    goto code_r0x000140004fca;
  }
  uVar4 = (int8)iVar1 * 2 + 0x10;
  uVar4 = -(uint8)((uint8)((int8)iVar1 * 2) < uVar4) & uVar4;
  if (uVar4 == 0) {
    pxVar5 = 0;
code_r0x000140004fb2:
    iVar1 = 0;
    if (pxVar5 == 0) goto code_r0x000140004fca;
  }
  else {
    if (uVar4 < 0x401) {
      uVar2 = uVar4 + 0xf;
      if (uVar2 <= uVar4) {
        uVar2 = 0xffffffffffffff0;
      }
      pxVar6 = axStackY_88 + -(uVar2 & 0xfffffffffffffff0);
      pxVar3 = (undefined4 *)((int8)local_58 + -(uVar2 & 0xfffffffffffffff0));
      pxVar5 = 0;
      if (pxVar3 == 0) goto code_r0x000140004fb2;
      *pxVar3 = 0xcccc;
code_r0x000140004f60:
      pxVar5 = pxVar3 + 4;
      pxVar7 = pxVar6;
    }
    else {
      pxVar3 = static_cast<undefined4 *>(_malloc_base(uVar4));
      pxVar7 = axStackY_88;
      pxVar6 = axStackY_88;
      pxVar5 = 0;
      if (pxVar3 != 0) {
        *pxVar3 = 0xdddd;
        goto code_r0x000140004f60;
      }
    }
    if (pxVar5 == 0) goto code_r0x000140004fb2;
    memset();
    *(int4 *)(pxVar7 + 0x28) = iVar1;
    *(undefined4 **)(pxVar7 + 0x20) = pxVar5;
    iVar1 = acrt::MultiByteToWideChar(param_6,1,param_3,param_4,*(wchar_t* *)(pxVar7 + 0x20),
                                *(int4 *)(pxVar7 + 0x28));
    if (iVar1 == 0) goto code_r0x000140004fb2;
    iVar1 = __imp_GetStringTypeW(param_2,pxVar5,iVar1,param_5);
  }
  if (pxVar5[-4] == 0xdddd) {
    _free_base(pxVar5 + -4);
  }
code_r0x000140004fca:
  if (_Stack_50._updated != false) {
    (_Stack_50._ptd)->_own_locale = (_Stack_50._ptd)->_own_locale & 0xfffffffd;
  }
  return iVar1;
}
} // namespace acrt
```
