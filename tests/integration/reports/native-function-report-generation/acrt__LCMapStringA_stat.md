# Function `acrt::LCMapStringA_stat` at `0x1400055C4`

## Function information

- **Entry address:** `0x1400055C4`
- **Name:** `acrt::LCMapStringA_stat`
- **Namespace:** `acrt`
- **Signature:** `int4 __cdecl LCMapStringA_stat(::crt::locale::pointers* param_1, wchar_t* param_2, uint4 param_3, int1* param_4, int4 param_5, int1* param_6, int4 param_7, int4 param_8, int4 param_9)`
- **Body ranges:** `0x1400055C4-0x1400058F4`
- **Body address count:** `817`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `8`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [_free_base.md](_free_base.md) — `_free_base` at `0x140002C00`
- [acrt__LCMapStringEx.md](acrt__LCMapStringEx.md) — `LCMapStringEx` at `0x140003DE0`
- [_malloc_base.md](_malloc_base.md) — `_malloc_base` at `0x140004DE0`
- [acrt__MultiByteToWideChar.md](acrt__MultiByteToWideChar.md) — `MultiByteToWideChar` at `0x140005004`
- [__strncnt.md](__strncnt.md) — `__strncnt` at `0x140005B50`
- [acrt__WideCharToMultiByte.md](acrt__WideCharToMultiByte.md) — `acrt::WideCharToMultiByte` at `0x140005B68`
- [__chkstk.md](__chkstk.md) — `__chkstk` at `0x14000B270`
- [__security_check_cookie.md](__security_check_cookie.md) — `__security_check_cookie` at `0x14000D790`

### Calling functions

- [acrt__LCMapStringA.md](acrt__LCMapStringA.md) — `acrt::LCMapStringA` at `0x1400058F8`

</details>

## Low p-code

- **Original instructions:** `228`
- **P-code instructions (operations):** `966`

<details>
<summary>Expand low p-code</summary>

### `0x1400055C4` `PUSH RBP`

```text
unique_4F900:8 = COPY(RBP)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400055C6` `PUSH R12`

```text
unique_4F900:8 = COPY(R12)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400055C8` `PUSH R13`

```text
unique_4F900:8 = COPY(R13)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400055CA` `PUSH R14`

```text
unique_4F900:8 = COPY(R14)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400055CC` `PUSH R15`

```text
unique_4F900:8 = COPY(R15)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400055CE` `SUB RSP,0x60`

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

### `0x1400055D2` `LEA RBP,[RSP + 0x50]`

```text
unique_9D00:8 = INT_ADD(0x50:8, RSP)
RBP = COPY(unique_9D00:8)
```

### `0x1400055D7` `MOV qword ptr [RBP + 0x40],RBX`

```text
unique_8F00:8 = INT_ADD(RBP, 0x40:8)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x1400055DB` `MOV qword ptr [RBP + 0x48],RSI`

```text
unique_8F00:8 = INT_ADD(RBP, 0x48:8)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x1400055DF` `MOV qword ptr [RBP + 0x50],RDI`

```text
unique_8F00:8 = INT_ADD(RBP, 0x50:8)
unique_D500:8 = COPY(RDI)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x1400055E3` `MOV RAX,qword ptr [0x1400197e0]`

```text
RAX = COPY(ram[0x1400197E0]:8)
```

### `0x1400055EA` `XOR RAX,RBP`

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

### `0x1400055ED` `MOV qword ptr [RBP + 0x8],RAX`

```text
unique_8F00:8 = INT_ADD(RBP, 0x8:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x1400055F1` `MOVSXD RDI,dword ptr [RBP + 0x60]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x60:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RDI = INT_SEXT(unique_23D00:4)
```

### `0x1400055F5` `MOV RSI,R9`

```text
RSI = COPY(R9)
```

### `0x1400055F8` `MOV R12D,R8D`

```text
R12D = COPY(R8D)
R12 = INT_ZEXT(R12D)
```

### `0x1400055FB` `MOV R13,RDX`

```text
R13 = COPY(RDX)
```

### `0x1400055FE` `MOV RBX,RCX`

```text
RBX = COPY(RCX)
```

### `0x140005601` `TEST EDI,EDI`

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

### `0x140005603` `JLE 0x140005619`

```text
unique_25D00:1 = INT_NOTEQUAL(OF, SF)
unique_25F00:1 = BOOL_OR(ZF, unique_25D00:1)
CBRANCH(ram[0x140005619]:8, unique_25F00:1)
```

### `0x140005605` `MOV RDX,RDI`

```text
RDX = COPY(RDI)
```

### `0x140005608` `MOV RCX,R9`

```text
RCX = COPY(R9)
```

### `0x14000560B` `CALL 0x140005b50`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140005610:8)
CALL(ram[0x140005B50]:8)
```

### `0x140005610` `CMP EAX,EDI`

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

### `0x140005612` `LEA EDI,[RAX + 0x1]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x1:8)
EDI = SUBPIECE(unique_8F00:8, 0x0:4)
RDI = INT_ZEXT(EDI)
```

### `0x140005615` `JL 0x140005619`

```text
unique_25A00:1 = INT_NOTEQUAL(OF, SF)
CBRANCH(ram[0x140005619]:8, unique_25A00:1)
```

### `0x140005617` `MOV EDI,EAX`

```text
EDI = COPY(EAX)
RDI = INT_ZEXT(EDI)
```

### `0x140005619` `MOV R14D,dword ptr [RBP + 0x78]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x78:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
R14D = COPY(unique_23D00:4)
R14 = INT_ZEXT(R14D)
```

### `0x14000561D` `TEST R14D,R14D`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3300:4 = INT_AND(R14D, R14D)
SF = INT_SLESS(unique_D3300:4, 0x0:4)
ZF = INT_EQUAL(unique_D3300:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D3300:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005620` `JNZ 0x140005629`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140005629]:8, unique_24F00:1)
```

### `0x140005622` `MOV RAX,qword ptr [RBX]`

```text
unique_23E00:8 = LOAD(ram, RBX)
RAX = COPY(unique_23E00:8)
```

### `0x140005625` `MOV R14D,dword ptr [RAX + 0xc]`

```text
unique_8F00:8 = INT_ADD(RAX, 0xC:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
R14D = COPY(unique_23D00:4)
R14 = INT_ZEXT(R14D)
```

### `0x140005629` `NEG dword ptr [RBP + 0x80]`

```text
unique_9100:8 = INT_ADD(RBP, 0x80:8)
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

### `0x14000562F` `MOV R9D,EDI`

```text
R9D = COPY(EDI)
R9 = INT_ZEXT(R9D)
```

### `0x140005632` `MOV R8,RSI`

```text
R8 = COPY(RSI)
```

### `0x140005635` `MOV ECX,R14D`

```text
ECX = COPY(R14D)
RCX = INT_ZEXT(ECX)
```

### `0x140005638` `SBB EDX,EDX`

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

### `0x14000563A` `AND dword ptr [RSP + 0x28],0x0`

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

### `0x14000563F` `AND qword ptr [RSP + 0x20],0x0`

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

### `0x140005645` `AND EDX,0x8`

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

### `0x140005648` `INC EDX`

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

### `0x14000564A` `CALL 0x140005004`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000564F:8)
CALL(ram[0x140005004]:8)
```

### `0x14000564F` `XOR EDX,EDX`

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

### `0x140005651` `MOVSXD R15,EAX`

```text
R15 = INT_SEXT(EAX)
```

### `0x140005654` `TEST EAX,EAX`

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

### `0x140005656` `JZ 0x1400058cf`

```text
CBRANCH(ram[0x1400058CF]:8, ZF)
```

### `0x14000565C` `MOV RAX,R15`

```text
RAX = COPY(R15)
```

### `0x14000565F` `ADD RAX,RAX`

```text
CF = INT_CARRY(RAX, RAX)
OF = INT_SCARRY(RAX, RAX)
RAX = INT_ADD(RAX, RAX)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005662` `LEA RCX,[RAX + 0x10]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x10:8)
RCX = COPY(unique_8F00:8)
```

### `0x140005666` `CMP RAX,RCX`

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

### `0x140005669` `SBB RAX,RAX`

```text
unique_57700:8 = INT_ZEXT(CF)
CF = INT_LESS(RAX, RAX)
OF = INT_SBORROW(RAX, RAX)
unique_57B00:8 = INT_SUB(RAX, RAX)
unique_57C00:1 = INT_LESS(unique_57B00:8, unique_57700:8)
CF = BOOL_OR(CF, unique_57C00:1)
unique_57E00:1 = INT_SBORROW(unique_57B00:8, unique_57700:8)
OF = BOOL_XOR(OF, unique_57E00:1)
RAX = INT_SUB(unique_57B00:8, unique_57700:8)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000566C` `AND RAX,RCX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
RAX = INT_AND(RAX, RCX)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000566F` `JZ 0x1400058b2`

```text
CBRANCH(ram[0x1400058B2]:8, ZF)
```

### `0x140005675` `MOV R8,0xffffffffffffff0`

```text
R8 = COPY(0xFFFFFFFFFFFFFF0:8)
```

### `0x14000567F` `CMP RAX,0x400`

```text
CF = INT_LESS(RAX, 0x400:8)
OF = INT_SBORROW(RAX, 0x400:8)
unique_77B00:8 = INT_SUB(RAX, 0x400:8)
SF = INT_SLESS(unique_77B00:8, 0x0:8)
ZF = INT_EQUAL(unique_77B00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_77B00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005685` `JA 0x1400056b8`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x1400056B8]:8, unique_25400:1)
```

### `0x140005687` `LEA RCX,[RAX + 0xf]`

```text
unique_8F00:8 = INT_ADD(RAX, 0xF:8)
RCX = COPY(unique_8F00:8)
```

### `0x14000568B` `CMP RCX,RAX`

```text
unique_7A900:8 = COPY(RAX)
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

### `0x14000568E` `JA 0x140005693`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x140005693]:8, unique_25400:1)
```

### `0x140005690` `MOV RCX,R8`

```text
RCX = COPY(R8)
```

### `0x140005693` `AND RCX,-0x10`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
RCX = INT_AND(RCX, 0xFFFFFFFFFFFFFFF0:8)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005697` `MOV RAX,RCX`

```text
RAX = COPY(RCX)
```

### `0x14000569A` `CALL 0x14000b270`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000569F:8)
CALL(ram[0x14000B270]:8)
```

### `0x14000569F` `SUB RSP,RCX`

```text
CF = INT_LESS(RSP, RCX)
OF = INT_SBORROW(RSP, RCX)
RSP = INT_SUB(RSP, RCX)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400056A2` `LEA RBX,[RSP + 0x50]`

```text
unique_9D00:8 = INT_ADD(0x50:8, RSP)
RBX = COPY(unique_9D00:8)
```

### `0x1400056A7` `TEST RBX,RBX`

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

### `0x1400056AA` `JZ 0x1400058b5`

```text
CBRANCH(ram[0x1400058B5]:8, ZF)
```

### `0x1400056B0` `MOV dword ptr [RBX],0xcccc`

```text
unique_D400:4 = COPY(0xCCCC:4)
STORE(ram, RBX, unique_D400:4)
```

### `0x1400056B6` `JMP 0x1400056d0`

```text
BRANCH(ram[0x1400056D0]:8)
```

### `0x1400056B8` `MOV RCX,RAX`

```text
RCX = COPY(RAX)
```

### `0x1400056BB` `CALL 0x140004de0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400056C0:8)
CALL(ram[0x140004DE0]:8)
```

### `0x1400056C0` `XOR EDX,EDX`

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

### `0x1400056C2` `MOV RBX,RAX`

```text
RBX = COPY(RAX)
```

### `0x1400056C5` `TEST RAX,RAX`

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

### `0x1400056C8` `JZ 0x1400056d4`

```text
CBRANCH(ram[0x1400056D4]:8, ZF)
```

### `0x1400056CA` `MOV dword ptr [RAX],0xdddd`

```text
unique_D400:4 = COPY(0xDDDD:4)
STORE(ram, RAX, unique_D400:4)
```

### `0x1400056D0` `ADD RBX,0x10`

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

### `0x1400056D4` `TEST RBX,RBX`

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

### `0x1400056D7` `JZ 0x1400058b5`

```text
CBRANCH(ram[0x1400058B5]:8, ZF)
```

### `0x1400056DD` `MOV dword ptr [RSP + 0x28],R15D`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D400:4 = COPY(R15D)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x1400056E2` `MOV R9D,EDI`

```text
R9D = COPY(EDI)
R9 = INT_ZEXT(R9D)
```

### `0x1400056E5` `MOV R8,RSI`

```text
R8 = COPY(RSI)
```

### `0x1400056E8` `MOV qword ptr [RSP + 0x20],RBX`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x1400056ED` `MOV EDX,0x1`

```text
RDX = COPY(0x1:8)
```

### `0x1400056F2` `MOV ECX,R14D`

```text
ECX = COPY(R14D)
RCX = INT_ZEXT(ECX)
```

### `0x1400056F5` `CALL 0x140005004`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400056FA:8)
CALL(ram[0x140005004]:8)
```

### `0x1400056FA` `XOR EDX,EDX`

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

### `0x1400056FC` `TEST EAX,EAX`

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

### `0x1400056FE` `JZ 0x1400058b5`

```text
CBRANCH(ram[0x1400058B5]:8, ZF)
```

### `0x140005704` `MOV qword ptr [RSP + 0x40],RDX`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_D500:8 = COPY(RDX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140005709` `MOV R9D,R15D`

```text
R9D = COPY(R15D)
R9 = INT_ZEXT(R9D)
```

### `0x14000570C` `MOV qword ptr [RSP + 0x38],RDX`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_D500:8 = COPY(RDX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140005711` `MOV R8,RBX`

```text
R8 = COPY(RBX)
```

### `0x140005714` `MOV qword ptr [RSP + 0x30],RDX`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D500:8 = COPY(RDX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140005719` `MOV RCX,R13`

```text
RCX = COPY(R13)
```

### `0x14000571C` `MOV dword ptr [RSP + 0x28],EDX`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D400:4 = COPY(EDX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140005720` `MOV qword ptr [RSP + 0x20],RDX`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RDX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140005725` `MOV EDX,R12D`

```text
EDX = COPY(R12D)
RDX = INT_ZEXT(EDX)
```

### `0x140005728` `CALL 0x140003de0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000572D:8)
CALL(ram[0x140003DE0]:8)
```

### `0x14000572D` `XOR EDX,EDX`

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

### `0x14000572F` `MOVSXD RSI,EAX`

```text
RSI = INT_SEXT(EAX)
```

### `0x140005732` `TEST EAX,EAX`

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

### `0x140005734` `JZ 0x1400058b5`

```text
CBRANCH(ram[0x1400058B5]:8, ZF)
```

### `0x14000573A` `MOV R8D,0x400`

```text
R8 = COPY(0x400:8)
```

### `0x140005740` `TEST R8D,R12D`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3300:4 = INT_AND(R8D, R12D)
SF = INT_SLESS(unique_D3300:4, 0x0:4)
ZF = INT_EQUAL(unique_D3300:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D3300:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005743` `JZ 0x140005796`

```text
CBRANCH(ram[0x140005796]:8, ZF)
```

### `0x140005745` `MOV EAX,dword ptr [RBP + 0x70]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x70:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140005748` `TEST EAX,EAX`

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

### `0x14000574A` `JZ 0x1400058bc`

```text
CBRANCH(ram[0x1400058BC]:8, ZF)
```

### `0x140005750` `CMP ESI,EAX`

```text
unique_7A300:4 = COPY(EAX)
CF = INT_LESS(ESI, unique_7A300:4)
OF = INT_SBORROW(ESI, unique_7A300:4)
unique_7A500:4 = INT_SUB(ESI, unique_7A300:4)
SF = INT_SLESS(unique_7A500:4, 0x0:4)
ZF = INT_EQUAL(unique_7A500:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A500:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005752` `JG 0x1400058b5`

```text
unique_26000:1 = BOOL_NEGATE(ZF)
unique_26100:1 = INT_EQUAL(OF, SF)
unique_26300:1 = BOOL_AND(unique_26000:1, unique_26100:1)
CBRANCH(ram[0x1400058B5]:8, unique_26300:1)
```

### `0x140005758` `MOV qword ptr [RSP + 0x40],RDX`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_D500:8 = COPY(RDX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000575D` `MOV R9D,R15D`

```text
R9D = COPY(R15D)
R9 = INT_ZEXT(R9D)
```

### `0x140005760` `MOV qword ptr [RSP + 0x38],RDX`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_D500:8 = COPY(RDX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140005765` `MOV R8,RBX`

```text
R8 = COPY(RBX)
```

### `0x140005768` `MOV qword ptr [RSP + 0x30],RDX`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D500:8 = COPY(RDX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000576D` `MOV RCX,R13`

```text
RCX = COPY(R13)
```

### `0x140005770` `MOV dword ptr [RSP + 0x28],EAX`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140005774` `MOV EDX,R12D`

```text
EDX = COPY(R12D)
RDX = INT_ZEXT(EDX)
```

### `0x140005777` `MOV RAX,qword ptr [RBP + 0x68]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x68:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000577B` `MOV qword ptr [RSP + 0x20],RAX`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140005780` `CALL 0x140003de0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140005785:8)
CALL(ram[0x140003DE0]:8)
```

### `0x140005785` `XOR EDX,EDX`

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

### `0x140005787` `MOV ESI,EAX`

```text
ESI = COPY(EAX)
RSI = INT_ZEXT(ESI)
```

### `0x140005789` `TEST EAX,EAX`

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

### `0x14000578B` `JNZ 0x1400058bc`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x1400058BC]:8, unique_24F00:1)
```

### `0x140005791` `JMP 0x1400058b5`

```text
BRANCH(ram[0x1400058B5]:8)
```

### `0x140005796` `MOV RCX,RSI`

```text
RCX = COPY(RSI)
```

### `0x140005799` `ADD RCX,RCX`

```text
CF = INT_CARRY(RCX, RCX)
OF = INT_SCARRY(RCX, RCX)
RCX = INT_ADD(RCX, RCX)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000579C` `LEA RAX,[RCX + 0x10]`

```text
unique_8F00:8 = INT_ADD(RCX, 0x10:8)
RAX = COPY(unique_8F00:8)
```

### `0x1400057A0` `CMP RCX,RAX`

```text
unique_7A900:8 = COPY(RAX)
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

### `0x1400057A3` `SBB RCX,RCX`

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

### `0x1400057A6` `AND RCX,RAX`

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

### `0x1400057A9` `JZ 0x140005895`

```text
CBRANCH(ram[0x140005895]:8, ZF)
```

### `0x1400057AF` `CMP RCX,R8`

```text
unique_7A900:8 = COPY(R8)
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

### `0x1400057B2` `JA 0x1400057e9`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x1400057E9]:8, unique_25400:1)
```

### `0x1400057B4` `LEA RAX,[RCX + 0xf]`

```text
unique_8F00:8 = INT_ADD(RCX, 0xF:8)
RAX = COPY(unique_8F00:8)
```

### `0x1400057B8` `CMP RAX,RCX`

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

### `0x1400057BB` `JA 0x1400057c7`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x1400057C7]:8, unique_25400:1)
```

### `0x1400057BD` `MOV RAX,0xffffffffffffff0`

```text
RAX = COPY(0xFFFFFFFFFFFFFF0:8)
```

### `0x1400057C7` `AND RAX,-0x10`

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

### `0x1400057CB` `CALL 0x14000b270`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400057D0:8)
CALL(ram[0x14000B270]:8)
```

### `0x1400057D0` `SUB RSP,RAX`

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

### `0x1400057D3` `LEA RDI,[RSP + 0x50]`

```text
unique_9D00:8 = INT_ADD(0x50:8, RSP)
RDI = COPY(unique_9D00:8)
```

### `0x1400057D8` `TEST RDI,RDI`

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

### `0x1400057DB` `JZ 0x1400058ae`

```text
CBRANCH(ram[0x1400058AE]:8, ZF)
```

### `0x1400057E1` `MOV dword ptr [RDI],0xcccc`

```text
unique_D400:4 = COPY(0xCCCC:4)
STORE(ram, RDI, unique_D400:4)
```

### `0x1400057E7` `JMP 0x1400057fe`

```text
BRANCH(ram[0x1400057FE]:8)
```

### `0x1400057E9` `CALL 0x140004de0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400057EE:8)
CALL(ram[0x140004DE0]:8)
```

### `0x1400057EE` `XOR EDX,EDX`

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

### `0x1400057F0` `MOV RDI,RAX`

```text
RDI = COPY(RAX)
```

### `0x1400057F3` `TEST RAX,RAX`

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

### `0x1400057F6` `JZ 0x140005802`

```text
CBRANCH(ram[0x140005802]:8, ZF)
```

### `0x1400057F8` `MOV dword ptr [RAX],0xdddd`

```text
unique_D400:4 = COPY(0xDDDD:4)
STORE(ram, RAX, unique_D400:4)
```

### `0x1400057FE` `ADD RDI,0x10`

```text
CF = INT_CARRY(RDI, 0x10:8)
OF = INT_SCARRY(RDI, 0x10:8)
RDI = INT_ADD(RDI, 0x10:8)
SF = INT_SLESS(RDI, 0x0:8)
ZF = INT_EQUAL(RDI, 0x0:8)
unique_58300:8 = INT_AND(RDI, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005802` `TEST RDI,RDI`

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

### `0x140005805` `JZ 0x1400058ae`

```text
CBRANCH(ram[0x1400058AE]:8, ZF)
```

### `0x14000580B` `MOV qword ptr [RSP + 0x40],RDX`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_D500:8 = COPY(RDX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140005810` `MOV R9D,R15D`

```text
R9D = COPY(R15D)
R9 = INT_ZEXT(R9D)
```

### `0x140005813` `MOV qword ptr [RSP + 0x38],RDX`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_D500:8 = COPY(RDX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140005818` `MOV R8,RBX`

```text
R8 = COPY(RBX)
```

### `0x14000581B` `MOV qword ptr [RSP + 0x30],RDX`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D500:8 = COPY(RDX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140005820` `MOV RCX,R13`

```text
RCX = COPY(R13)
```

### `0x140005823` `MOV dword ptr [RSP + 0x28],ESI`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D400:4 = COPY(ESI)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140005827` `MOV EDX,R12D`

```text
EDX = COPY(R12D)
RDX = INT_ZEXT(EDX)
```

### `0x14000582A` `MOV qword ptr [RSP + 0x20],RDI`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RDI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000582F` `CALL 0x140003de0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140005834:8)
CALL(ram[0x140003DE0]:8)
```

### `0x140005834` `XOR EDX,EDX`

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

### `0x140005836` `TEST EAX,EAX`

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

### `0x140005838` `JZ 0x140005898`

```text
CBRANCH(ram[0x140005898]:8, ZF)
```

### `0x14000583A` `MOV EAX,dword ptr [RBP + 0x70]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x70:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000583D` `MOV R9D,ESI`

```text
R9D = COPY(ESI)
R9 = INT_ZEXT(R9D)
```

### `0x140005840` `MOV qword ptr [RSP + 0x38],RDX`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_D500:8 = COPY(RDX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140005845` `MOV R8,RDI`

```text
R8 = COPY(RDI)
```

### `0x140005848` `MOV qword ptr [RSP + 0x30],RDX`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D500:8 = COPY(RDX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000584D` `MOV ECX,R14D`

```text
ECX = COPY(R14D)
RCX = INT_ZEXT(ECX)
```

### `0x140005850` `TEST EAX,EAX`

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

### `0x140005852` `JNZ 0x14000586a`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000586A]:8, unique_24F00:1)
```

### `0x140005854` `MOV dword ptr [RSP + 0x28],EDX`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D400:4 = COPY(EDX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140005858` `MOV qword ptr [RSP + 0x20],RDX`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RDX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000585D` `CALL 0x140005b68`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140005862:8)
CALL(ram[0x140005B68]:8)
```

### `0x140005862` `MOV ESI,EAX`

```text
ESI = COPY(EAX)
RSI = INT_ZEXT(ESI)
```

### `0x140005864` `TEST EAX,EAX`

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

### `0x140005866` `JNZ 0x140005882`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140005882]:8, unique_24F00:1)
```

### `0x140005868` `JMP 0x140005898`

```text
BRANCH(ram[0x140005898]:8)
```

### `0x14000586A` `MOV dword ptr [RSP + 0x28],EAX`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x14000586E` `MOV RAX,qword ptr [RBP + 0x68]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x68:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x140005872` `MOV qword ptr [RSP + 0x20],RAX`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140005877` `CALL 0x140005b68`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000587C:8)
CALL(ram[0x140005B68]:8)
```

### `0x14000587C` `MOV ESI,EAX`

```text
ESI = COPY(EAX)
RSI = INT_ZEXT(ESI)
```

### `0x14000587E` `TEST EAX,EAX`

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

### `0x140005880` `JZ 0x14000589d`

```text
CBRANCH(ram[0x14000589D]:8, ZF)
```

### `0x140005882` `LEA RCX,[RDI + -0x10]`

```text
unique_8F00:8 = INT_ADD(RDI, 0xFFFFFFFFFFFFFFF0:8)
RCX = COPY(unique_8F00:8)
```

### `0x140005886` `CMP dword ptr [RCX],0xdddd`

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

### `0x14000588C` `JNZ 0x1400058bc`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x1400058BC]:8, unique_24F00:1)
```

### `0x14000588E` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140005893:8)
CALL(ram[0x140002C00]:8)
```

### `0x140005893` `JMP 0x1400058bc`

```text
BRANCH(ram[0x1400058BC]:8)
```

### `0x140005895` `MOV RDI,RDX`

```text
RDI = COPY(RDX)
```

### `0x140005898` `TEST RDI,RDI`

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

### `0x14000589B` `JZ 0x1400058ae`

```text
CBRANCH(ram[0x1400058AE]:8, ZF)
```

### `0x14000589D` `LEA RCX,[RDI + -0x10]`

```text
unique_8F00:8 = INT_ADD(RDI, 0xFFFFFFFFFFFFFFF0:8)
RCX = COPY(unique_8F00:8)
```

### `0x1400058A1` `CMP dword ptr [RCX],0xdddd`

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

### `0x1400058A7` `JNZ 0x1400058ae`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x1400058AE]:8, unique_24F00:1)
```

### `0x1400058A9` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400058AE:8)
CALL(ram[0x140002C00]:8)
```

### `0x1400058AE` `XOR ESI,ESI`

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

### `0x1400058B0` `JMP 0x1400058bc`

```text
BRANCH(ram[0x1400058BC]:8)
```

### `0x1400058B2` `MOV RBX,RDX`

```text
RBX = COPY(RDX)
```

### `0x1400058B5` `MOV ESI,EDX`

```text
ESI = COPY(EDX)
RSI = INT_ZEXT(ESI)
```

### `0x1400058B7` `TEST RBX,RBX`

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

### `0x1400058BA` `JZ 0x1400058cd`

```text
CBRANCH(ram[0x1400058CD]:8, ZF)
```

### `0x1400058BC` `LEA RCX,[RBX + -0x10]`

```text
unique_8F00:8 = INT_ADD(RBX, 0xFFFFFFFFFFFFFFF0:8)
RCX = COPY(unique_8F00:8)
```

### `0x1400058C0` `CMP dword ptr [RCX],0xdddd`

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

### `0x1400058C6` `JNZ 0x1400058cd`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x1400058CD]:8, unique_24F00:1)
```

### `0x1400058C8` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400058CD:8)
CALL(ram[0x140002C00]:8)
```

### `0x1400058CD` `MOV EAX,ESI`

```text
EAX = COPY(ESI)
RAX = INT_ZEXT(EAX)
```

### `0x1400058CF` `MOV RCX,qword ptr [RBP + 0x8]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x1400058D3` `XOR RCX,RBP`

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

### `0x1400058D6` `CALL 0x14000d790`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400058DB:8)
CALL(ram[0x14000D790]:8)
```

### `0x1400058DB` `MOV RBX,qword ptr [RBP + 0x40]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x40:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RBX = COPY(unique_23E00:8)
```

### `0x1400058DF` `MOV RSI,qword ptr [RBP + 0x48]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x48:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RSI = COPY(unique_23E00:8)
```

### `0x1400058E3` `MOV RDI,qword ptr [RBP + 0x50]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x50:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RDI = COPY(unique_23E00:8)
```

### `0x1400058E7` `LEA RSP,[RBP + 0x10]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x10:8)
RSP = COPY(unique_8F00:8)
```

### `0x1400058EB` `POP R15`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R15 = COPY(unique_A7200:8)
```

### `0x1400058ED` `POP R14`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R14 = COPY(unique_A7200:8)
```

### `0x1400058EF` `POP R13`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R13 = COPY(unique_A7200:8)
```

### `0x1400058F1` `POP R12`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R12 = COPY(unique_A7200:8)
```

### `0x1400058F3` `POP RBP`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBP = COPY(unique_A7200:8)
```

### `0x1400058F4` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_5`<br>Parameter `param_7`<br>Parameter `param_8`<br>Parameter `param_9`<br>Return type | [`int4`](types/int4.md) |
| Parameter `param_4` | `PdbFunctionType_4178` |
| Parameter `param_2` | `PdbFunctionType_4254` |
| Parameter `param_1` | `PdbFunctionType_4466` |
| Parameter `param_6` | `PdbSimplePointer_9` |
| Parameter `param_3` | [`uint4`](types/uint4.md) |

## Decompiled C

```c
#include "functions/FUN_1400055C4/FUN_1400055C4.h"
#include "types/builtins.h"
#include "types/pdb/crt/locale/locale.h"
#include "functions/FUN_140002C00/FUN_140002C00.h"
#include "functions/FUN_140003DE0/FUN_140003DE0.h"
#include "functions/FUN_140004DE0/FUN_140004DE0.h"
#include "functions/FUN_140005004/FUN_140005004.h"
#include "functions/FUN_140005B50/FUN_140005B50.h"
#include "functions/FUN_140005B68/FUN_140005B68.h"
#include "functions/FUN_14000B270/FUN_14000B270.h"
#include "functions/FUN_14000D790/FUN_14000D790.h"
#include "globals/data/_global/default.h"

namespace acrt {

/* WARNING: Function: __chkstk replaced with injection: alloca_probe */
/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */

int4 __cdecl LCMapStringA_stat(::crt::locale::pointers* param_1, wchar_t* param_2, uint4 param_3, int1* param_4, int4 param_5, int1* param_6, int4 param_7, int4 param_8, int4 param_9)

{
  int4 iVar1;
  int4 iVar2;
  uint8 uVar3;
  undefined4 *pxVar4;
  uint8 uVar5;
  wchar_t* pwVar6;
  undefined1 *pxVar7;
  undefined1 *pxVar8;
  wchar_t* pwVar9;
  undefined1 axStackY_88 [32];
  undefined4 local_38 [2];
  uint8 local_30;

  local_30 = recode_global___security_cookie ^ reinterpret_cast<uint8>(local_38);
  iVar2 = param_5;
  if (0 < param_5) {
    uVar3 = __strncnt(param_4,(int8)param_5);
    iVar1 = (int4)uVar3;
    iVar2 = iVar1 + 1;
    if (param_5 <= iVar1) {
      iVar2 = iVar1;
    }
  }
  if (param_8 == 0) {
    param_8 = (param_1->locinfo->_public)._locale_lc_codepage;
  }
  iVar1 = acrt::MultiByteToWideChar(param_8,(-(uint4)(param_9 != 0) & 8) + 1,param_4,iVar2,
                              static_cast<wchar_t*>(nullptr),0);
  if (iVar1 == 0) {
    return 0;
  }
  uVar3 = (int8)iVar1 * 2 + 0x10;
  uVar3 = -(uint8)((uint8)((int8)iVar1 * 2) < uVar3) & uVar3;
  if (uVar3 == 0) {
    pwVar6 = 0;
  }
  else {
    if (uVar3 < 0x401) {
      uVar5 = uVar3 + 0xf;
      if (uVar5 <= uVar3) {
        uVar5 = 0xffffffffffffff0;
      }
      pxVar7 = axStackY_88 + -(uVar5 & 0xfffffffffffffff0);
      pxVar4 = (undefined4 *)((int8)local_38 + -(uVar5 & 0xfffffffffffffff0));
      pwVar6 = 0;
      if (pxVar4 == 0) goto code_r0x0001400058b5;
      *pxVar4 = 0xcccc;
code_r0x0001400056d0:
      pwVar6 = (wchar_t*)(pxVar4 + 4);
      pxVar8 = pxVar7;
    }
    else {
      pxVar4 = static_cast<undefined4 *>(_malloc_base(uVar3));
      pxVar8 = axStackY_88;
      pxVar7 = axStackY_88;
      pwVar6 = 0;
      if (pxVar4 != 0) {
        *pxVar4 = 0xdddd;
        goto code_r0x0001400056d0;
      }
    }
    if (pwVar6 != 0) {
      *(int4 *)(pxVar8 + 0x28) = iVar1;
      *(wchar_t* *)(pxVar8 + 0x20) = pwVar6;
      iVar2 = acrt::MultiByteToWideChar(param_8,1,param_4,iVar2,*(wchar_t* *)(pxVar8 + 0x20),
                                  *(int4 *)(pxVar8 + 0x28));
      if (iVar2 != 0) {
        *(undefined8 *)(pxVar8 + 0x40) = 0;
        *(undefined8 *)(pxVar8 + 0x38) = 0;
        *(undefined8 *)(pxVar8 + 0x30) = 0;
        *(undefined4 *)(pxVar8 + 0x28) = 0;
        *(undefined8 *)(pxVar8 + 0x20) = 0;
        iVar2 = acrt::LCMapStringEx(param_2,param_3,pwVar6,iVar1,*(wchar_t* *)(pxVar8 + 0x20),
                              *(int4 *)(pxVar8 + 0x28),*(_nlsversioninfo* *)(pxVar8 + 0x30),
                              *(void_t* *)(pxVar8 + 0x38),*(int8 *)(pxVar8 + 0x40));
        if (iVar2 != 0) {
          if ((param_3 & 0x400) == 0) {
            uVar3 = (int8)iVar2 * 2 + 0x10;
            uVar3 = -(uint8)((uint8)((int8)iVar2 * 2) < uVar3) & uVar3;
            if (uVar3 == 0) {
              pwVar9 = 0;
              goto code_r0x000140005898;
            }
            if (uVar3 < 0x401) {
              uVar5 = uVar3 + 0xf;
              if (uVar5 <= uVar3) {
                uVar5 = 0xffffffffffffff0;
              }
              pxVar4 = (undefined4 *)(pxVar8 + -(uVar5 & 0xfffffffffffffff0) + 0x50);
              if (pxVar4 != 0) {
                *pxVar4 = 0xcccc;
                pxVar8 = pxVar8 + -(uVar5 & 0xfffffffffffffff0);
code_r0x0001400057fe:
                pwVar9 = (wchar_t*)(pxVar4 + 4);
                goto code_r0x000140005802;
              }
            }
            else {
              pxVar4 = static_cast<undefined4 *>(_malloc_base(uVar3));
              pwVar9 = 0;
              if (pxVar4 != 0) {
                *pxVar4 = 0xdddd;
                goto code_r0x0001400057fe;
              }
code_r0x000140005802:
              if (pwVar9 != 0) {
                *(undefined8 *)(pxVar8 + 0x40) = 0;
                *(undefined8 *)(pxVar8 + 0x38) = 0;
                *(undefined8 *)(pxVar8 + 0x30) = 0;
                *(int4 *)(pxVar8 + 0x28) = iVar2;
                *(wchar_t* *)(pxVar8 + 0x20) = pwVar9;
                iVar1 = acrt::LCMapStringEx(param_2,param_3,pwVar6,iVar1,*(wchar_t* *)(pxVar8 + 0x20),
                                      *(int4 *)(pxVar8 + 0x28),*(_nlsversioninfo* *)(pxVar8 + 0x30),
                                      *(void_t* *)(pxVar8 + 0x38),*(int8 *)(pxVar8 + 0x40));
                if (iVar1 == 0) {
code_r0x000140005898:
                  if (pwVar9 == 0) goto code_r0x0001400058ae;
                }
                else {
                  *(undefined8 *)(pxVar8 + 0x38) = 0;
                  *(undefined8 *)(pxVar8 + 0x30) = 0;
                  if (param_7 == 0) {
                    *(undefined4 *)(pxVar8 + 0x28) = 0;
                    *(undefined8 *)(pxVar8 + 0x20) = 0;
                    iVar2 = acrt::WideCharToMultiByte(param_8,0,pwVar9,iVar2,*(int1* *)(pxVar8 + 0x20),
                                                *(int4 *)(pxVar8 + 0x28),*(int1* *)(pxVar8 + 0x30),
                                                *(int4* *)(pxVar8 + 0x38));
                    if (iVar2 != 0) goto code_r0x000140005882;
                    goto code_r0x000140005898;
                  }
                  *(int4 *)(pxVar8 + 0x28) = param_7;
                  *(int1* *)(pxVar8 + 0x20) = param_6;
                  iVar2 = acrt::WideCharToMultiByte(param_8,0,pwVar9,iVar2,*(int1* *)(pxVar8 + 0x20),
                                              *(int4 *)(pxVar8 + 0x28),*(int1* *)(pxVar8 + 0x30),
                                              *(int4* *)(pxVar8 + 0x38));
                  if (iVar2 != 0) {
code_r0x000140005882:
                    if (*(int4 *)(pwVar9 + -8) == 0xdddd) {
                      _free_base(pwVar9 + -8);
                    }
                    goto code_r0x0001400058bc;
                  }
                }
                if (*(int4 *)(pwVar9 + -8) == 0xdddd) {
                  _free_base(pwVar9 + -8);
                }
              }
            }
code_r0x0001400058ae:
            iVar2 = 0;
            goto code_r0x0001400058bc;
          }
          if (param_7 == 0) goto code_r0x0001400058bc;
          if (iVar2 <= param_7) {
            *(undefined8 *)(pxVar8 + 0x40) = 0;
            *(undefined8 *)(pxVar8 + 0x38) = 0;
            *(undefined8 *)(pxVar8 + 0x30) = 0;
            *(int4 *)(pxVar8 + 0x28) = param_7;
            *(int1* *)(pxVar8 + 0x20) = param_6;
            iVar2 = acrt::LCMapStringEx(param_2,param_3,pwVar6,iVar1,*(wchar_t* *)(pxVar8 + 0x20),
                                  *(int4 *)(pxVar8 + 0x28),*(_nlsversioninfo* *)(pxVar8 + 0x30),
                                  *(void_t* *)(pxVar8 + 0x38),*(int8 *)(pxVar8 + 0x40));
            if (iVar2 != 0) goto code_r0x0001400058bc;
          }
        }
      }
    }
  }
code_r0x0001400058b5:
  iVar2 = 0;
  if (pwVar6 == 0) {
    return 0;
  }
code_r0x0001400058bc:
  if (*(int4 *)(pwVar6 + -8) == 0xdddd) {
    _free_base(pwVar6 + -8);
  }
  return iVar2;
}
} // namespace acrt
```
