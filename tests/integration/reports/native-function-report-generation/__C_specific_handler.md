# Function `__C_specific_handler` at `0x140006F64`

## Function information

- **Entry address:** `0x140006F64`
- **Name:** `__C_specific_handler`
- **Namespace:** `Global`
- **Signature:** `::_EXCEPTION_DISPOSITION __cdecl __C_specific_handler(::_EXCEPTION_RECORD* param_1, void_t* param_2, ::_CONTEXT* param_3, ::_DISPATCHER_CONTEXT* param_4)`
- **Body ranges:** `0x140006F64-0x14000715A`
- **Body address count:** `503`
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

- [_NLG_Notify.md](_NLG_Notify.md) — `_NLG_Notify` at `0x14000ABE0`
- [__NLG_Return2.md](__NLG_Return2.md) — `__NLG_Return2` at `0x14000AC10`
- [__except_validate_context_record.md](__except_validate_context_record.md) — `__except_validate_context_record` at `0x14000AC14`
- [_IsNonwritableInCurrentImage.md](_IsNonwritableInCurrentImage.md) — `_IsNonwritableInCurrentImage` at `0x14000B310`

### Calling functions

- [__C_specific_handler_noexcept.md](__C_specific_handler_noexcept.md) — `__C_specific_handler_noexcept` at `0x140007238`
- [GS__HandlerCheck_SEH.md](GS__HandlerCheck_SEH.md) — `HandlerCheck_SEH` at `0x14000B38C`

</details>

## Low p-code

- **Original instructions:** `144`
- **P-code instructions (operations):** `670`

<details>
<summary>Expand low p-code</summary>

### `0x140006F64` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140006F69` `MOV qword ptr [RSP + 0x10],RBP`

```text
unique_9D00:8 = INT_ADD(0x10:8, RSP)
unique_D500:8 = COPY(RBP)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140006F6E` `MOV qword ptr [RSP + 0x18],RSI`

```text
unique_9D00:8 = INT_ADD(0x18:8, RSP)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140006F73` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140006F74` `PUSH R12`

```text
unique_4F900:8 = COPY(R12)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140006F76` `PUSH R13`

```text
unique_4F900:8 = COPY(R13)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140006F78` `PUSH R14`

```text
unique_4F900:8 = COPY(R14)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140006F7A` `PUSH R15`

```text
unique_4F900:8 = COPY(R15)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140006F7C` `SUB RSP,0x40`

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

### `0x140006F80` `MOV RBP,RCX`

```text
RBP = COPY(RCX)
```

### `0x140006F83` `MOV R15,R9`

```text
R15 = COPY(R9)
```

### `0x140006F86` `MOV RCX,R8`

```text
RCX = COPY(R8)
```

### `0x140006F89` `MOV RSI,R8`

```text
RSI = COPY(R8)
```

### `0x140006F8C` `MOV R13,RDX`

```text
R13 = COPY(RDX)
```

### `0x140006F8F` `CALL 0x14000ac14`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140006F94:8)
CALL(ram[0x14000AC14]:8)
```

### `0x140006F94` `MOV R12,qword ptr [R15 + 0x8]`

```text
unique_8F00:8 = INT_ADD(R15, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
R12 = COPY(unique_23E00:8)
```

### `0x140006F98` `MOV R14,qword ptr [R15]`

```text
unique_23E00:8 = LOAD(ram, R15)
R14 = COPY(unique_23E00:8)
```

### `0x140006F9B` `MOV RBX,qword ptr [R15 + 0x38]`

```text
unique_8F00:8 = INT_ADD(R15, 0x38:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RBX = COPY(unique_23E00:8)
```

### `0x140006F9F` `SUB R14,R12`

```text
CF = INT_LESS(R14, R12)
OF = INT_SBORROW(R14, R12)
R14 = INT_SUB(R14, R12)
SF = INT_SLESS(R14, 0x0:8)
ZF = INT_EQUAL(R14, 0x0:8)
unique_58300:8 = INT_AND(R14, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006FA2` `TEST byte ptr [RBP + 0x4],0x66`

```text
unique_8F00:8 = INT_ADD(RBP, 0x4:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
unique_D2700:1 = INT_AND(unique_23B00:1, 0x66:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006FA6` `MOV EDI,dword ptr [R15 + 0x48]`

```text
unique_8F00:8 = INT_ADD(R15, 0x48:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EDI = COPY(unique_23D00:4)
RDI = INT_ZEXT(EDI)
```

### `0x140006FAA` `JNZ 0x14000708c`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000708C]:8, unique_24F00:1)
```

### `0x140006FB0` `MOV qword ptr [RSP + 0x30],RBP`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D500:8 = COPY(RBP)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140006FB5` `MOV qword ptr [RSP + 0x38],RSI`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140006FBA` `CMP EDI,dword ptr [RBX]`

```text
unique_D400:4 = LOAD(ram, RBX)
unique_7A600:4 = COPY(unique_D400:4)
CF = INT_LESS(EDI, unique_7A600:4)
OF = INT_SBORROW(EDI, unique_7A600:4)
unique_7A800:4 = INT_SUB(EDI, unique_7A600:4)
SF = INT_SLESS(unique_7A800:4, 0x0:4)
ZF = INT_EQUAL(unique_7A800:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A800:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006FBC` `JNC 0x140007138`

```text
unique_24D00:1 = BOOL_NEGATE(CF)
CBRANCH(ram[0x140007138]:8, unique_24D00:1)
```

### `0x140006FC2` `MOV ESI,EDI`

```text
ESI = COPY(EDI)
RSI = INT_ZEXT(ESI)
```

### `0x140006FC4` `ADD RSI,RSI`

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

### `0x140006FC7` `MOV EAX,dword ptr [RBX + RSI*0x8 + 0x4]`

```text
unique_9E00:8 = INT_ADD(0x4:8, RBX)
unique_9F00:8 = INT_MULT(RSI, 0x8:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_23D00:4 = LOAD(ram, unique_A100:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140006FCB` `CMP R14,RAX`

```text
unique_7A900:8 = COPY(RAX)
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

### `0x140006FCE` `JC 0x14000707e`

```text
CBRANCH(ram[0x14000707E]:8, CF)
```

### `0x140006FD4` `MOV EAX,dword ptr [RBX + RSI*0x8 + 0x8]`

```text
unique_9E00:8 = INT_ADD(0x8:8, RBX)
unique_9F00:8 = INT_MULT(RSI, 0x8:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_23D00:4 = LOAD(ram, unique_A100:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140006FD8` `CMP R14,RAX`

```text
unique_7A900:8 = COPY(RAX)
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

### `0x140006FDB` `JNC 0x14000707e`

```text
unique_24D00:1 = BOOL_NEGATE(CF)
CBRANCH(ram[0x14000707E]:8, unique_24D00:1)
```

### `0x140006FE1` `CMP dword ptr [RBX + RSI*0x8 + 0x10],0x0`

```text
unique_9E00:8 = INT_ADD(0x10:8, RBX)
unique_9F00:8 = INT_MULT(RSI, 0x8:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_23D00:4 = LOAD(ram, unique_A100:8)
unique_78B00:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_78B00:4, 0x0:4)
OF = INT_SBORROW(unique_78B00:4, 0x0:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x0:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006FE6` `JZ 0x14000707e`

```text
CBRANCH(ram[0x14000707E]:8, ZF)
```

### `0x140006FEC` `CMP dword ptr [RBX + RSI*0x8 + 0xc],0x1`

```text
unique_9E00:8 = INT_ADD(0xC:8, RBX)
unique_9F00:8 = INT_MULT(RSI, 0x8:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_23D00:4 = LOAD(ram, unique_A100:8)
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

### `0x140006FF1` `JZ 0x14000700a`

```text
CBRANCH(ram[0x14000700A]:8, ZF)
```

### `0x140006FF3` `MOV EAX,dword ptr [RBX + RSI*0x8 + 0xc]`

```text
unique_9E00:8 = INT_ADD(0xC:8, RBX)
unique_9F00:8 = INT_MULT(RSI, 0x8:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_23D00:4 = LOAD(ram, unique_A100:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140006FF7` `LEA RCX,[RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
RCX = COPY(unique_9D00:8)
```

### `0x140006FFC` `ADD RAX,R12`

```text
CF = INT_CARRY(RAX, R12)
OF = INT_SCARRY(RAX, R12)
RAX = INT_ADD(RAX, R12)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006FFF` `MOV RDX,R13`

```text
RDX = COPY(R13)
```

### `0x140007002` `CALL RAX`

```text
unique_75000:8 = COPY(RAX)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140007004:8)
CALLIND(unique_75000:8)
```

### `0x140007004` `TEST EAX,EAX`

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

### `0x140007006` `JS 0x140007085`

```text
CBRANCH(ram[0x140007085]:8, SF)
```

### `0x140007008` `JLE 0x14000707e`

```text
unique_25D00:1 = INT_NOTEQUAL(OF, SF)
unique_25F00:1 = BOOL_OR(ZF, unique_25D00:1)
CBRANCH(ram[0x14000707E]:8, unique_25F00:1)
```

### `0x14000700A` `CMP dword ptr [RBP],0xe06d7363`

```text
unique_23D00:4 = LOAD(ram, RBP)
unique_78200:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_78200:4, 0xE06D7363:4)
OF = INT_SBORROW(unique_78200:4, 0xE06D7363:4)
unique_78400:4 = INT_SUB(unique_78200:4, 0xE06D7363:4)
SF = INT_SLESS(unique_78400:4, 0x0:4)
ZF = INT_EQUAL(unique_78400:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007011` `JNZ 0x14000703b`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000703B]:8, unique_24F00:1)
```

### `0x140007013` `CMP qword ptr [0x140012f28],0x0`

```text
unique_78E00:8 = COPY(ram[0x140012F28]:8)
CF = INT_LESS(unique_78E00:8, 0x0:8)
OF = INT_SBORROW(unique_78E00:8, 0x0:8)
unique_79000:8 = INT_SUB(unique_78E00:8, 0x0:8)
SF = INT_SLESS(unique_79000:8, 0x0:8)
ZF = INT_EQUAL(unique_79000:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79000:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000701B` `JZ 0x14000703b`

```text
CBRANCH(ram[0x14000703B]:8, ZF)
```

### `0x14000701D` `LEA RCX,[0x140012f28]`

```text
RCX = COPY(0x140012F28:8)
```

### `0x140007024` `CALL 0x14000b310`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140007029:8)
CALL(ram[0x14000B310]:8)
```

### `0x140007029` `TEST EAX,EAX`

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

### `0x14000702B` `JZ 0x14000703b`

```text
CBRANCH(ram[0x14000703B]:8, ZF)
```

### `0x14000702D` `MOV EDX,0x1`

```text
RDX = COPY(0x1:8)
```

### `0x140007032` `MOV RCX,RBP`

```text
RCX = COPY(RBP)
```

### `0x140007035` `CALL qword ptr [0x140012f28]`

```text
unique_75000:8 = COPY(ram[0x140012F28]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000703B:8)
CALLIND(unique_75000:8)
```

### `0x14000703B` `MOV ECX,dword ptr [RBX + RSI*0x8 + 0x10]`

```text
unique_9E00:8 = INT_ADD(0x10:8, RBX)
unique_9F00:8 = INT_MULT(RSI, 0x8:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_23D00:4 = LOAD(ram, unique_A100:8)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x14000703F` `MOV R8D,0x1`

```text
R8 = COPY(0x1:8)
```

### `0x140007045` `ADD RCX,R12`

```text
CF = INT_CARRY(RCX, R12)
OF = INT_SCARRY(RCX, R12)
RCX = INT_ADD(RCX, R12)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007048` `MOV RDX,R13`

```text
RDX = COPY(R13)
```

### `0x14000704B` `CALL 0x14000abe0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140007050:8)
CALL(ram[0x14000ABE0]:8)
```

### `0x140007050` `MOV RAX,qword ptr [R15 + 0x40]`

```text
unique_8F00:8 = INT_ADD(R15, 0x40:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x140007054` `MOV R8,RBP`

```text
R8 = COPY(RBP)
```

### `0x140007057` `MOV EDX,dword ptr [RBX + RSI*0x8 + 0x10]`

```text
unique_9E00:8 = INT_ADD(0x10:8, RBX)
unique_9F00:8 = INT_MULT(RSI, 0x8:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_23D00:4 = LOAD(ram, unique_A100:8)
EDX = COPY(unique_23D00:4)
RDX = INT_ZEXT(EDX)
```

### `0x14000705B` `MOV RCX,R13`

```text
RCX = COPY(R13)
```

### `0x14000705E` `MOV R9D,dword ptr [RBP]`

```text
unique_23D00:4 = LOAD(ram, RBP)
R9D = COPY(unique_23D00:4)
R9 = INT_ZEXT(R9D)
```

### `0x140007062` `ADD RDX,R12`

```text
CF = INT_CARRY(RDX, R12)
OF = INT_SCARRY(RDX, R12)
RDX = INT_ADD(RDX, R12)
SF = INT_SLESS(RDX, 0x0:8)
ZF = INT_EQUAL(RDX, 0x0:8)
unique_58300:8 = INT_AND(RDX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007065` `MOV qword ptr [RSP + 0x28],RAX`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000706A` `MOV RAX,qword ptr [R15 + 0x28]`

```text
unique_8F00:8 = INT_ADD(R15, 0x28:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000706E` `MOV qword ptr [RSP + 0x20],RAX`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140007073` `CALL qword ptr [0x14000e168]`

```text
unique_75000:8 = COPY(ram[0x14000E168]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140007079:8)
CALLIND(unique_75000:8)
```

### `0x140007079` `CALL 0x14000ac10`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000707E:8)
CALL(ram[0x14000AC10]:8)
```

### `0x14000707E` `INC EDI`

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

### `0x140007080` `JMP 0x140006fba`

```text
BRANCH(ram[0x140006FBA]:8)
```

### `0x140007085` `XOR EAX,EAX`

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

### `0x140007087` `JMP 0x14000713d`

```text
BRANCH(ram[0x14000713D]:8)
```

### `0x14000708C` `MOV RSI,qword ptr [R15 + 0x20]`

```text
unique_8F00:8 = INT_ADD(R15, 0x20:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RSI = COPY(unique_23E00:8)
```

### `0x140007090` `SUB RSI,R12`

```text
CF = INT_LESS(RSI, R12)
OF = INT_SBORROW(RSI, R12)
RSI = INT_SUB(RSI, R12)
SF = INT_SLESS(RSI, 0x0:8)
ZF = INT_EQUAL(RSI, 0x0:8)
unique_58300:8 = INT_AND(RSI, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007093` `JMP 0x14000712e`

```text
BRANCH(ram[0x14000712E]:8)
```

### `0x140007098` `MOV ECX,EDI`

```text
ECX = COPY(EDI)
RCX = INT_ZEXT(ECX)
```

### `0x14000709A` `ADD RCX,RCX`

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

### `0x14000709D` `MOV EAX,dword ptr [RBX + RCX*0x8 + 0x4]`

```text
unique_9E00:8 = INT_ADD(0x4:8, RBX)
unique_9F00:8 = INT_MULT(RCX, 0x8:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_23D00:4 = LOAD(ram, unique_A100:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x1400070A1` `CMP R14,RAX`

```text
unique_7A900:8 = COPY(RAX)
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

### `0x1400070A4` `JC 0x14000712c`

```text
CBRANCH(ram[0x14000712C]:8, CF)
```

### `0x1400070AA` `MOV EAX,dword ptr [RBX + RCX*0x8 + 0x8]`

```text
unique_9E00:8 = INT_ADD(0x8:8, RBX)
unique_9F00:8 = INT_MULT(RCX, 0x8:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_23D00:4 = LOAD(ram, unique_A100:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x1400070AE` `CMP R14,RAX`

```text
unique_7A900:8 = COPY(RAX)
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

### `0x1400070B1` `JNC 0x14000712c`

```text
unique_24D00:1 = BOOL_NEGATE(CF)
CBRANCH(ram[0x14000712C]:8, unique_24D00:1)
```

### `0x1400070B3` `MOV R10D,dword ptr [RBP + 0x4]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x4:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
R10D = COPY(unique_23D00:4)
R10 = INT_ZEXT(R10D)
```

### `0x1400070B7` `AND R10D,0x20`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R10D = INT_AND(R10D, 0x20:4)
R10 = INT_ZEXT(R10D)
SF = INT_SLESS(R10D, 0x0:4)
ZF = INT_EQUAL(R10D, 0x0:4)
unique_58300:4 = INT_AND(R10D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400070BB` `JZ 0x140007101`

```text
CBRANCH(ram[0x140007101]:8, ZF)
```

### `0x1400070BD` `XOR R9D,R9D`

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

### `0x1400070C0` `TEST EDX,EDX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3300:4 = INT_AND(EDX, EDX)
SF = INT_SLESS(unique_D3300:4, 0x0:4)
ZF = INT_EQUAL(unique_D3300:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D3300:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400070C2` `JZ 0x1400070fc`

```text
CBRANCH(ram[0x1400070FC]:8, ZF)
```

### `0x1400070C4` `MOV R8D,R9D`

```text
R8D = COPY(R9D)
R8 = INT_ZEXT(R8D)
```

### `0x1400070C7` `ADD R8,R8`

```text
CF = INT_CARRY(R8, R8)
OF = INT_SCARRY(R8, R8)
R8 = INT_ADD(R8, R8)
SF = INT_SLESS(R8, 0x0:8)
ZF = INT_EQUAL(R8, 0x0:8)
unique_58300:8 = INT_AND(R8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400070CA` `MOV EAX,dword ptr [RBX + R8*0x8 + 0x4]`

```text
unique_9E00:8 = INT_ADD(0x4:8, RBX)
unique_9F00:8 = INT_MULT(R8, 0x8:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_23D00:4 = LOAD(ram, unique_A100:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x1400070CF` `CMP RSI,RAX`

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

### `0x1400070D2` `JC 0x1400070f4`

```text
CBRANCH(ram[0x1400070F4]:8, CF)
```

### `0x1400070D4` `MOV EAX,dword ptr [RBX + R8*0x8 + 0x8]`

```text
unique_9E00:8 = INT_ADD(0x8:8, RBX)
unique_9F00:8 = INT_MULT(R8, 0x8:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_23D00:4 = LOAD(ram, unique_A100:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x1400070D9` `CMP RSI,RAX`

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

### `0x1400070DC` `JNC 0x1400070f4`

```text
unique_24D00:1 = BOOL_NEGATE(CF)
CBRANCH(ram[0x1400070F4]:8, unique_24D00:1)
```

### `0x1400070DE` `MOV EAX,dword ptr [RBX + RCX*0x8 + 0x10]`

```text
unique_9E00:8 = INT_ADD(0x10:8, RBX)
unique_9F00:8 = INT_MULT(RCX, 0x8:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_23D00:4 = LOAD(ram, unique_A100:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x1400070E2` `CMP dword ptr [RBX + R8*0x8 + 0x10],EAX`

```text
unique_9E00:8 = INT_ADD(0x10:8, RBX)
unique_9F00:8 = INT_MULT(R8, 0x8:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_23D00:4 = LOAD(ram, unique_A100:8)
unique_79700:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_79700:4, EAX)
OF = INT_SBORROW(unique_79700:4, EAX)
unique_79900:4 = INT_SUB(unique_79700:4, EAX)
SF = INT_SLESS(unique_79900:4, 0x0:4)
ZF = INT_EQUAL(unique_79900:4, 0x0:4)
unique_58300:4 = INT_AND(unique_79900:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400070E7` `JNZ 0x1400070f4`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x1400070F4]:8, unique_24F00:1)
```

### `0x1400070E9` `MOV EAX,dword ptr [RBX + RCX*0x8 + 0xc]`

```text
unique_9E00:8 = INT_ADD(0xC:8, RBX)
unique_9F00:8 = INT_MULT(RCX, 0x8:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_23D00:4 = LOAD(ram, unique_A100:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x1400070ED` `CMP dword ptr [RBX + R8*0x8 + 0xc],EAX`

```text
unique_9E00:8 = INT_ADD(0xC:8, RBX)
unique_9F00:8 = INT_MULT(R8, 0x8:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_23D00:4 = LOAD(ram, unique_A100:8)
unique_79700:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_79700:4, EAX)
OF = INT_SBORROW(unique_79700:4, EAX)
unique_79900:4 = INT_SUB(unique_79700:4, EAX)
SF = INT_SLESS(unique_79900:4, 0x0:4)
ZF = INT_EQUAL(unique_79900:4, 0x0:4)
unique_58300:4 = INT_AND(unique_79900:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400070F2` `JZ 0x1400070fc`

```text
CBRANCH(ram[0x1400070FC]:8, ZF)
```

### `0x1400070F4` `INC R9D`

```text
OF = INT_SCARRY(R9D, 0x1:4)
R9D = INT_ADD(R9D, 0x1:4)
R9 = INT_ZEXT(R9D)
SF = INT_SLESS(R9D, 0x0:4)
ZF = INT_EQUAL(R9D, 0x0:4)
unique_58300:4 = INT_AND(R9D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400070F7` `CMP R9D,EDX`

```text
unique_7A300:4 = COPY(EDX)
CF = INT_LESS(R9D, unique_7A300:4)
OF = INT_SBORROW(R9D, unique_7A300:4)
unique_7A500:4 = INT_SUB(R9D, unique_7A300:4)
SF = INT_SLESS(unique_7A500:4, 0x0:4)
ZF = INT_EQUAL(unique_7A500:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A500:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400070FA` `JC 0x1400070c4`

```text
CBRANCH(ram[0x1400070C4]:8, CF)
```

### `0x1400070FC` `CMP R9D,EDX`

```text
unique_7A300:4 = COPY(EDX)
CF = INT_LESS(R9D, unique_7A300:4)
OF = INT_SBORROW(R9D, unique_7A300:4)
unique_7A500:4 = INT_SUB(R9D, unique_7A300:4)
SF = INT_SLESS(unique_7A500:4, 0x0:4)
ZF = INT_EQUAL(unique_7A500:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A500:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400070FF` `JNZ 0x140007138`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140007138]:8, unique_24F00:1)
```

### `0x140007101` `MOV EAX,dword ptr [RBX + RCX*0x8 + 0x10]`

```text
unique_9E00:8 = INT_ADD(0x10:8, RBX)
unique_9F00:8 = INT_MULT(RCX, 0x8:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_23D00:4 = LOAD(ram, unique_A100:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140007105` `TEST EAX,EAX`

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

### `0x140007107` `JZ 0x140007115`

```text
CBRANCH(ram[0x140007115]:8, ZF)
```

### `0x140007109` `CMP RSI,RAX`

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

### `0x14000710C` `JNZ 0x14000712c`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000712C]:8, unique_24F00:1)
```

### `0x14000710E` `TEST R10D,R10D`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3300:4 = INT_AND(R10D, R10D)
SF = INT_SLESS(unique_D3300:4, 0x0:4)
ZF = INT_EQUAL(unique_D3300:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D3300:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007111` `JNZ 0x140007138`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140007138]:8, unique_24F00:1)
```

### `0x140007113` `JMP 0x14000712c`

```text
BRANCH(ram[0x14000712C]:8)
```

### `0x140007115` `LEA EAX,[RDI + 0x1]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x1:8)
EAX = SUBPIECE(unique_8F00:8, 0x0:4)
RAX = INT_ZEXT(EAX)
```

### `0x140007118` `MOV RDX,R13`

```text
RDX = COPY(R13)
```

### `0x14000711B` `MOV dword ptr [R15 + 0x48],EAX`

```text
unique_8F00:8 = INT_ADD(R15, 0x48:8)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000711F` `MOV R8D,dword ptr [RBX + RCX*0x8 + 0xc]`

```text
unique_9E00:8 = INT_ADD(0xC:8, RBX)
unique_9F00:8 = INT_MULT(RCX, 0x8:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_23D00:4 = LOAD(ram, unique_A100:8)
R8D = COPY(unique_23D00:4)
R8 = INT_ZEXT(R8D)
```

### `0x140007124` `MOV CL,0x1`

```text
CL = COPY(0x1:1)
```

### `0x140007126` `ADD R8,R12`

```text
CF = INT_CARRY(R8, R12)
OF = INT_SCARRY(R8, R12)
R8 = INT_ADD(R8, R12)
SF = INT_SLESS(R8, 0x0:8)
ZF = INT_EQUAL(R8, 0x0:8)
unique_58300:8 = INT_AND(R8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007129` `CALL R8`

```text
unique_75000:8 = COPY(R8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000712C:8)
CALLIND(unique_75000:8)
```

### `0x14000712C` `INC EDI`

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

### `0x14000712E` `MOV EDX,dword ptr [RBX]`

```text
unique_23D00:4 = LOAD(ram, RBX)
EDX = COPY(unique_23D00:4)
RDX = INT_ZEXT(EDX)
```

### `0x140007130` `CMP EDI,EDX`

```text
unique_7A300:4 = COPY(EDX)
CF = INT_LESS(EDI, unique_7A300:4)
OF = INT_SBORROW(EDI, unique_7A300:4)
unique_7A500:4 = INT_SUB(EDI, unique_7A300:4)
SF = INT_SLESS(unique_7A500:4, 0x0:4)
ZF = INT_EQUAL(unique_7A500:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A500:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007132` `JC 0x140007098`

```text
CBRANCH(ram[0x140007098]:8, CF)
```

### `0x140007138` `MOV EAX,0x1`

```text
RAX = COPY(0x1:8)
```

### `0x14000713D` `LEA R11,[RSP + 0x40]`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
R11 = COPY(unique_9D00:8)
```

### `0x140007142` `MOV RBX,qword ptr [R11 + 0x30]`

```text
unique_8F00:8 = INT_ADD(R11, 0x30:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RBX = COPY(unique_23E00:8)
```

### `0x140007146` `MOV RBP,qword ptr [R11 + 0x38]`

```text
unique_8F00:8 = INT_ADD(R11, 0x38:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RBP = COPY(unique_23E00:8)
```

### `0x14000714A` `MOV RSI,qword ptr [R11 + 0x40]`

```text
unique_8F00:8 = INT_ADD(R11, 0x40:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RSI = COPY(unique_23E00:8)
```

### `0x14000714E` `MOV RSP,R11`

```text
RSP = COPY(R11)
```

### `0x140007151` `POP R15`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R15 = COPY(unique_A7200:8)
```

### `0x140007153` `POP R14`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R14 = COPY(unique_A7200:8)
```

### `0x140007155` `POP R13`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R13 = COPY(unique_A7200:8)
```

### `0x140007157` `POP R12`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R12 = COPY(unique_A7200:8)
```

### `0x140007159` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x14000715A` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | [`_EXCEPTION_DISPOSITION`](types/_exception_disposition.md) |
| Parameter `param_3` | `PdbFunctionType_4364` |
| Parameter `param_1` | `PdbFunctionType_4457` |
| Parameter `param_4` | `PdbFunctionType_7787` |
| Parameter `param_2` | `PdbVoidPointer` |

## Decompiled C

```c
#include "functions/FUN_140006F64/FUN_140006F64.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"
#include "functions/FUN_14000ABE0/FUN_14000ABE0.h"
#include "functions/FUN_14000AC10/FUN_14000AC10.h"
#include "functions/FUN_14000AC14/FUN_14000AC14.h"
#include "functions/FUN_14000B310/FUN_14000B310.h"


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

::_EXCEPTION_DISPOSITION __cdecl __C_specific_handler(::_EXCEPTION_RECORD* param_1, void_t* param_2, ::_CONTEXT* param_3, ::_DISPATCHER_CONTEXT* param_4)

{
  int4 iVar1;
  uint8 uVar2;
  uint8 uVar3;
  uint4 uVar4;
  uint4 uVar5;
  uint8 uVar6;
  uint4 uVar7;
  uint8 uVar8;
  uint4 uVar9;
  uint8 uVar10;
  uint4 *puVar11;
  _EXCEPTION_RECORD* local_38;
  _CONTEXT* local_30;

  __except_validate_context_record(param_3);
  uVar10 = param_4->ImageBase;
  puVar11 = static_cast<uint4 *>(param_4->HandlerData);
  uVar8 = param_4->ControlPc - uVar10;
  uVar4 = param_4->ScopeIndex;
  if ((param_1->ExceptionFlags & 0x66) == 0) {
    local_38 = param_1;
    local_30 = param_3;
    for (; uVar4 < *puVar11; uVar4 = uVar4 + 1) {
      uVar3 = (uint8)uVar4;
      if (((puVar11[uVar3 * 4 + 1] <= uVar8) && (uVar8 < puVar11[uVar3 * 4 + 2])) &&
         (puVar11[uVar3 * 4 + 4] != 0)) {
        if (puVar11[uVar3 * 4 + 3] != 1) {
          iVar1 = (*::re::unverified_call_target
                              (reinterpret_cast<int4 (*)(_EXCEPTION_RECORD* *,void_t *)>
                                         ((code *)(puVar11[uVar3 * 4 + 3] + uVar10))))
                            (&local_38,param_2);
          if (iVar1 < 0) {
            return ::_EXCEPTION_DISPOSITION::ExceptionContinueExecution;
          }
          if (iVar1 < 1) goto code_r0x00014000707e;
        }
        if (((param_1->ExceptionCode == 0xe06d7363) && (_pDestructExceptionObject != 0)) &&
           (iVar1 = _IsNonwritableInCurrentImage((void_t *)0x140012f28), iVar1 != 0)) {
          (*reinterpret_cast<void (*)(...)>(::re::unverified_call_target(_pDestructExceptionObject)))(param_1,1);
        }
        _NLG_Notify();
        __imp_RtlUnwindEx(param_2,(void_t *)(puVar11[uVar3 * 4 + 4] + uVar10),param_1,
                    (void_t *)(uint8)param_1->ExceptionCode,param_4->ContextRecord,
                    param_4->HistoryTable);
        __NLG_Return2();
      }
code_r0x00014000707e:
    }
  }
  else {
    uVar3 = param_4->TargetIp - uVar10;
    for (; uVar9 = *puVar11, uVar4 < uVar9; uVar4 = uVar4 + 1) {
      uVar2 = (uint8)uVar4;
      if ((puVar11[uVar2 * 4 + 1] <= uVar8) && (uVar8 < puVar11[uVar2 * 4 + 2])) {
        uVar7 = param_1->ExceptionFlags & 0x20;
        if (uVar7 != 0) {
          uVar6 = 0;
          if (uVar9 != 0) {
            do {
              if ((((puVar11[uVar6 * 4 + 1] <= uVar3) && (uVar3 < puVar11[uVar6 * 4 + 2])) &&
                  (puVar11[uVar6 * 4 + 4] == puVar11[uVar2 * 4 + 4])) &&
                 (puVar11[uVar6 * 4 + 3] == puVar11[uVar2 * 4 + 3])) break;
              uVar5 = (int4)uVar6 + 1;
              uVar6 = (uint8)uVar5;
            } while (uVar5 < uVar9);
          }
          if ((uint4)uVar6 != uVar9) {
            return ::_EXCEPTION_DISPOSITION::ExceptionContinueSearch;
          }
        }
        if (puVar11[uVar2 * 4 + 4] == 0) {
          param_4->ScopeIndex = uVar4 + 1;
          (*::re::unverified_call_target
                      (reinterpret_cast<void (*)(uint8,void_t *)>
                                 ((code *)(puVar11[uVar2 * 4 + 3] + uVar10))))
                    (CONCAT71((unkint7)(uVar2 * 2 >> 8),1),param_2);
        }
        else if ((uVar3 == puVar11[uVar2 * 4 + 4]) && (uVar7 != 0)) {
          return ::_EXCEPTION_DISPOSITION::ExceptionContinueSearch;
        }
      }
    }
  }
  return ::_EXCEPTION_DISPOSITION::ExceptionContinueSearch;
}
```
