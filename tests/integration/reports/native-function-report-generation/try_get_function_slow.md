# Function `try_get_function_slow` at `0x140003BAC`

## Function information

- **Entry address:** `0x140003BAC`
- **Name:** `try_get_function_slow`
- **Namespace:** `Global`
- **Signature:** `void_t* try_get_function_slow(uint4 param_1, ::undefined8 param_2, uint4* param_3, uint4* param_4)`
- **Body ranges:** `0x140003BAC-0x140003D5C`
- **Body address count:** `433`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `unknown`

## Call relationships

- **Called functions:** `4`
- **Calling functions:** `3`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [abort.md](abort.md) — `abort` at `0x140002C58`
- [acrt__lock.md](acrt__lock.md) — `acrt::lock` at `0x140003B74`
- [acrt__unlock.md](acrt__unlock.md) — `acrt::unlock` at `0x140003B90`
- [wcsncmp.md](wcsncmp.md) — `wcsncmp` at `0x140004E40`

### Calling functions

- [acrt__AppPolicyGetProcessTerminationMethodInternal.md](acrt__AppPolicyGetProcessTerminationMethodInternal.md) — `acrt::AppPolicyGetProcessTerminationMethodInternal` at `0x140003D60`
- [acrt__LCMapStringEx.md](acrt__LCMapStringEx.md) — `acrt::LCMapStringEx` at `0x140003DE0`
- [acrt__LocaleNameToLCID.md](acrt__LocaleNameToLCID.md) — `acrt::LocaleNameToLCID` at `0x140003ED4`

</details>

## Low p-code

- **Original instructions:** `113`
- **P-code instructions (operations):** `447`

<details>
<summary>Expand low p-code</summary>

### `0x140003BAC` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140003BB1` `MOV qword ptr [RSP + 0x10],RBP`

```text
unique_9D00:8 = INT_ADD(0x10:8, RSP)
unique_D500:8 = COPY(RBP)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140003BB6` `MOV qword ptr [RSP + 0x20],RSI`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140003BBB` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140003BBC` `PUSH R12`

```text
unique_4F900:8 = COPY(R12)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140003BBE` `PUSH R13`

```text
unique_4F900:8 = COPY(R13)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140003BC0` `PUSH R14`

```text
unique_4F900:8 = COPY(R14)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140003BC2` `PUSH R15`

```text
unique_4F900:8 = COPY(R15)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140003BC4` `SUB RSP,0x20`

```text
CF = INT_LESS(RSP, 0x20:8)
OF = INT_SBORROW(RSP, 0x20:8)
RSP = INT_SUB(RSP, 0x20:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140003BC8` `OR RAX,-0x1`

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

### `0x140003BCC` `MOV R12D,ECX`

```text
R12D = COPY(ECX)
R12 = INT_ZEXT(R12D)
```

### `0x140003BCF` `MOV R14,R9`

```text
R14 = COPY(R9)
```

### `0x140003BD2` `MOV RSI,R8`

```text
RSI = COPY(R8)
```

### `0x140003BD5` `MOV R15,RDX`

```text
R15 = COPY(RDX)
```

### `0x140003BD8` `CMP R8,R9`

```text
unique_7A900:8 = COPY(R9)
CF = INT_LESS(R8, unique_7A900:8)
OF = INT_SBORROW(R8, unique_7A900:8)
unique_7AB00:8 = INT_SUB(R8, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140003BDB` `JZ 0x140003c9c`

```text
CBRANCH(ram[0x140003C9C]:8, ZF)
```

### `0x140003BE1` `LEA R13,[0x140000000]`

```text
R13 = COPY(0x140000000:8)
```

### `0x140003BE8` `MOV EDI,dword ptr [RSI]`

```text
unique_23D00:4 = LOAD(ram, RSI)
EDI = COPY(unique_23D00:4)
RDI = INT_ZEXT(EDI)
```

### `0x140003BEA` `MOV RBX,qword ptr [R13 + RDI*0x8 + 0x19da0]`

```text
unique_A700:8 = INT_ADD(0x19DA0:8, R13)
unique_A800:8 = INT_MULT(RDI, 0x8:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23E00:8 = LOAD(ram, unique_AA00:8)
RBX = COPY(unique_23E00:8)
```

### `0x140003BF2` `NOP`

```text
<instruction has no p-code operations>
```

### `0x140003BF3` `TEST RBX,RBX`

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

### `0x140003BF6` `JZ 0x140003c06`

```text
CBRANCH(ram[0x140003C06]:8, ZF)
```

### `0x140003BF8` `CMP RBX,RAX`

```text
unique_7A900:8 = COPY(RAX)
CF = INT_LESS(RBX, unique_7A900:8)
OF = INT_SBORROW(RBX, unique_7A900:8)
unique_7AB00:8 = INT_SUB(RBX, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140003BFB` `JNZ 0x140003d44`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140003D44]:8, unique_24F00:1)
```

### `0x140003C01` `JMP 0x140003c8f`

```text
BRANCH(ram[0x140003C8F]:8)
```

### `0x140003C06` `MOV RBP,qword ptr [R13 + RDI*0x8 + 0xeca0]`

```text
unique_A700:8 = INT_ADD(0xECA0:8, R13)
unique_A800:8 = INT_MULT(RDI, 0x8:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23E00:8 = LOAD(ram, unique_AA00:8)
RBP = COPY(unique_23E00:8)
```

### `0x140003C0E` `XOR EDX,EDX`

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

### `0x140003C10` `MOV RCX,RBP`

```text
RCX = COPY(RBP)
```

### `0x140003C13` `MOV R8D,0x800`

```text
R8 = COPY(0x800:8)
```

### `0x140003C19` `CALL qword ptr [0x14000e100]`

```text
unique_75000:8 = COPY(ram[0x14000E100]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140003C1F:8)
CALLIND(unique_75000:8)
```

### `0x140003C1F` `MOV RBX,RAX`

```text
RBX = COPY(RAX)
```

### `0x140003C22` `TEST RAX,RAX`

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

### `0x140003C25` `JNZ 0x140003d2b`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140003D2B]:8, unique_24F00:1)
```

### `0x140003C2B` `CALL qword ptr [0x14000e068]`

```text
unique_75000:8 = COPY(ram[0x14000E068]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140003C31:8)
CALLIND(unique_75000:8)
```

### `0x140003C31` `CMP EAX,0x57`

```text
unique_78B00:4 = COPY(EAX)
CF = INT_LESS(unique_78B00:4, 0x57:4)
OF = INT_SBORROW(unique_78B00:4, 0x57:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x57:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140003C34` `JNZ 0x140003c7f`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140003C7F]:8, unique_24F00:1)
```

### `0x140003C36` `LEA EBX,[RAX + -0x50]`

```text
unique_8F00:8 = INT_ADD(RAX, 0xFFFFFFFFFFFFFFB0:8)
EBX = SUBPIECE(unique_8F00:8, 0x0:4)
RBX = INT_ZEXT(EBX)
```

### `0x140003C39` `MOV RCX,RBP`

```text
RCX = COPY(RBP)
```

### `0x140003C3C` `MOV R8D,EBX`

```text
R8D = COPY(EBX)
R8 = INT_ZEXT(R8D)
```

### `0x140003C3F` `LEA RDX,[0x14000f2d8]`

```text
RDX = COPY(0x14000F2D8:8)
```

### `0x140003C46` `CALL 0x140004e40`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140003C4B:8)
CALL(ram[0x140004E40]:8)
```

### `0x140003C4B` `TEST EAX,EAX`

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

### `0x140003C4D` `JZ 0x140003c7f`

```text
CBRANCH(ram[0x140003C7F]:8, ZF)
```

### `0x140003C4F` `MOV R8D,EBX`

```text
R8D = COPY(EBX)
R8 = INT_ZEXT(R8D)
```

### `0x140003C52` `LEA RDX,[0x14000f2e8]`

```text
RDX = COPY(0x14000F2E8:8)
```

### `0x140003C59` `MOV RCX,RBP`

```text
RCX = COPY(RBP)
```

### `0x140003C5C` `CALL 0x140004e40`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140003C61:8)
CALL(ram[0x140004E40]:8)
```

### `0x140003C61` `TEST EAX,EAX`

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

### `0x140003C63` `JZ 0x140003c7f`

```text
CBRANCH(ram[0x140003C7F]:8, ZF)
```

### `0x140003C65` `XOR R8D,R8D`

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

### `0x140003C68` `XOR EDX,EDX`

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

### `0x140003C6A` `MOV RCX,RBP`

```text
RCX = COPY(RBP)
```

### `0x140003C6D` `CALL qword ptr [0x14000e100]`

```text
unique_75000:8 = COPY(ram[0x14000E100]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140003C73:8)
CALLIND(unique_75000:8)
```

### `0x140003C73` `MOV RBX,RAX`

```text
RBX = COPY(RAX)
```

### `0x140003C76` `TEST RAX,RAX`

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

### `0x140003C79` `JNZ 0x140003d2b`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140003D2B]:8, unique_24F00:1)
```

### `0x140003C7F` `OR RAX,-0x1`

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

### `0x140003C83` `XCHG qword ptr [R13 + RDI*0x8 + 0x19da0],RAX`

```text
CALLOTHER(0x11:4)
unique_A700:8 = INT_ADD(0x19DA0:8, R13)
unique_A800:8 = INT_MULT(RDI, 0x8:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_D500:8 = LOAD(ram, unique_AA00:8)
unique_19DC00:8 = COPY(unique_D500:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_AA00:8, unique_D500:8)
RAX = COPY(unique_19DC00:8)
CALLOTHER(0x12:4)
```

### `0x140003C8B` `OR RAX,-0x1`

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

### `0x140003C8F` `ADD RSI,0x4`

```text
CF = INT_CARRY(RSI, 0x4:8)
OF = INT_SCARRY(RSI, 0x4:8)
RSI = INT_ADD(RSI, 0x4:8)
SF = INT_SLESS(RSI, 0x0:8)
ZF = INT_EQUAL(RSI, 0x0:8)
unique_58300:8 = INT_AND(RSI, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140003C93` `CMP RSI,R14`

```text
unique_7A900:8 = COPY(R14)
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

### `0x140003C96` `JNZ 0x140003be8`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140003BE8]:8, unique_24F00:1)
```

### `0x140003C9C` `XOR EBX,EBX`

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

### `0x140003C9E` `MOV EDI,0xe`

```text
RDI = COPY(0xE:8)
```

### `0x140003CA3` `MOV ECX,EDI`

```text
ECX = COPY(EDI)
RCX = INT_ZEXT(ECX)
```

### `0x140003CA5` `CALL 0x140003b74`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140003CAA:8)
CALL(ram[0x140003B74]:8)
```

### `0x140003CAA` `AND dword ptr [RSP + 0x60],0x0`

```text
unique_9D00:8 = INT_ADD(0x60:8, RSP)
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

### `0x140003CAF` `LEA RSI,[0x14001c000]`

```text
RSI = COPY(0x14001C000:8)
```

### `0x140003CB6` `MOV EBP,0x100`

```text
RBP = COPY(0x100:8)
```

### `0x140003CBB` `LEA R9,[RSP + 0x60]`

```text
unique_9D00:8 = INT_ADD(0x60:8, RSP)
R9 = COPY(unique_9D00:8)
```

### `0x140003CC0` `MOV EDX,EBP`

```text
EDX = COPY(EBP)
RDX = INT_ZEXT(EDX)
```

### `0x140003CC2` `LEA R8D,[RDI + -0xa]`

```text
unique_8F00:8 = INT_ADD(RDI, 0xFFFFFFFFFFFFFFF6:8)
R8D = SUBPIECE(unique_8F00:8, 0x0:4)
R8 = INT_ZEXT(R8D)
```

### `0x140003CC6` `MOV RCX,RSI`

```text
RCX = COPY(RSI)
```

### `0x140003CC9` `CALL qword ptr [0x14000e0f8]`

```text
unique_75000:8 = COPY(ram[0x14000E0F8]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140003CCF:8)
CALLIND(unique_75000:8)
```

### `0x140003CCF` `TEST EAX,EAX`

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

### `0x140003CD1` `JZ 0x140003d58`

```text
CBRANCH(ram[0x140003D58]:8, ZF)
```

### `0x140003CD7` `TEST RBX,RBX`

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

### `0x140003CDA` `MOV RAX,RBX`

```text
RAX = COPY(RBX)
```

### `0x140003CDD` `MOV RCX,-0x1`

```text
RCX = COPY(0xFFFFFFFFFFFFFFFF:8)
```

### `0x140003CE4` `CMOVZ RAX,RCX`

```text
unique_77200:8 = COPY(RCX)
unique_77300:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140003CE8]:8, unique_77300:1)
RAX = COPY(unique_77200:8)
```

### `0x140003CE8` `XCHG qword ptr [RSI + R12*0x8],RAX`

```text
CALLOTHER(0x11:4)
unique_9300:8 = INT_MULT(R12, 0x8:8)
unique_9500:8 = INT_ADD(RSI, unique_9300:8)
unique_D500:8 = LOAD(ram, unique_9500:8)
unique_19DC00:8 = COPY(unique_D500:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9500:8, unique_D500:8)
RAX = COPY(unique_19DC00:8)
CALLOTHER(0x12:4)
```

### `0x140003CEC` `LEA R9,[RSP + 0x60]`

```text
unique_9D00:8 = INT_ADD(0x60:8, RSP)
R9 = COPY(unique_9D00:8)
```

### `0x140003CF1` `MOV EDX,EBP`

```text
EDX = COPY(EBP)
RDX = INT_ZEXT(EDX)
```

### `0x140003CF3` `LEA R8D,[RDI + -0xc]`

```text
unique_8F00:8 = INT_ADD(RDI, 0xFFFFFFFFFFFFFFF4:8)
R8D = SUBPIECE(unique_8F00:8, 0x0:4)
R8 = INT_ZEXT(R8D)
```

### `0x140003CF7` `MOV RCX,RSI`

```text
RCX = COPY(RSI)
```

### `0x140003CFA` `CALL qword ptr [0x14000e0f8]`

```text
unique_75000:8 = COPY(ram[0x14000E0F8]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140003D00:8)
CALLIND(unique_75000:8)
```

### `0x140003D00` `TEST EAX,EAX`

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

### `0x140003D02` `JZ 0x140003d58`

```text
CBRANCH(ram[0x140003D58]:8, ZF)
```

### `0x140003D04` `MOV ECX,EDI`

```text
ECX = COPY(EDI)
RCX = INT_ZEXT(ECX)
```

### `0x140003D06` `CALL 0x140003b90`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140003D0B:8)
CALL(ram[0x140003B90]:8)
```

### `0x140003D0B` `MOV RBP,qword ptr [RSP + 0x58]`

```text
unique_9D00:8 = INT_ADD(0x58:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBP = COPY(unique_23E00:8)
```

### `0x140003D10` `MOV RAX,RBX`

```text
RAX = COPY(RBX)
```

### `0x140003D13` `MOV RBX,qword ptr [RSP + 0x50]`

```text
unique_9D00:8 = INT_ADD(0x50:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x140003D18` `MOV RSI,qword ptr [RSP + 0x68]`

```text
unique_9D00:8 = INT_ADD(0x68:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RSI = COPY(unique_23E00:8)
```

### `0x140003D1D` `ADD RSP,0x20`

```text
CF = INT_CARRY(RSP, 0x20:8)
OF = INT_SCARRY(RSP, 0x20:8)
RSP = INT_ADD(RSP, 0x20:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140003D21` `POP R15`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R15 = COPY(unique_A7200:8)
```

### `0x140003D23` `POP R14`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R14 = COPY(unique_A7200:8)
```

### `0x140003D25` `POP R13`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R13 = COPY(unique_A7200:8)
```

### `0x140003D27` `POP R12`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R12 = COPY(unique_A7200:8)
```

### `0x140003D29` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x140003D2A` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x140003D2B` `MOV RAX,RBX`

```text
RAX = COPY(RBX)
```

### `0x140003D2E` `XCHG qword ptr [R13 + RDI*0x8 + 0x19da0],RAX`

```text
CALLOTHER(0x11:4)
unique_A700:8 = INT_ADD(0x19DA0:8, R13)
unique_A800:8 = INT_MULT(RDI, 0x8:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_D500:8 = LOAD(ram, unique_AA00:8)
unique_19DC00:8 = COPY(unique_D500:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_AA00:8, unique_D500:8)
RAX = COPY(unique_19DC00:8)
CALLOTHER(0x12:4)
```

### `0x140003D36` `TEST RAX,RAX`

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

### `0x140003D39` `JZ 0x140003d44`

```text
CBRANCH(ram[0x140003D44]:8, ZF)
```

### `0x140003D3B` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x140003D3E` `CALL qword ptr [0x14000e0a0]`

```text
unique_75000:8 = COPY(ram[0x14000E0A0]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140003D44:8)
CALLIND(unique_75000:8)
```

### `0x140003D44` `MOV RDX,R15`

```text
RDX = COPY(R15)
```

### `0x140003D47` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x140003D4A` `CALL qword ptr [0x14000e0b8]`

```text
unique_75000:8 = COPY(ram[0x14000E0B8]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140003D50:8)
CALLIND(unique_75000:8)
```

### `0x140003D50` `MOV RBX,RAX`

```text
RBX = COPY(RAX)
```

### `0x140003D53` `JMP 0x140003c9e`

```text
BRANCH(ram[0x140003C9E]:8)
```

### `0x140003D58` `CALL 0x140002c58`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140003D5D:8)
CALL(ram[0x140002C58]:8)
```

</details>

## Types

No current types are assigned to this function.

## Decompiled C

```c
#include "functions/FUN_140003BAC/FUN_140003BAC.h"
#include "types/builtins.h"
#include "functions/FUN_140002C58/FUN_140002C58.h"
#include "functions/FUN_140003B74/FUN_140003B74.h"
#include "functions/FUN_140003B90/FUN_140003B90.h"
#include "functions/FUN_140004E40/FUN_140004E40.h"
#include "globals/data/_global/default.h"
#include "globals/fptable/_global/default.h"


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void_t *try_get_function_slow(uint4 param_1, ::undefined8 param_2, uint4 *param_3, uint4 *param_4)

{
  int4 iVar1;
  HINSTANCE__* pHVar2;
  void_t* pvVar3;
  void_t* pvVar4;
  HINSTANCE__* pHVar5;
  uint4 uVar6;
  wchar_t* pwVar7;
  undefined4 local_res18 [2];

  do {
    if (param_3 == param_4) {
      pvVar4 = 0;
code_r0x000140003c9e:
      acrt::lock(::acrt::lock_id::__acrt_function_pointer_table_lock);
      local_res18[0] = 0;
      iVar1 = __imp_VirtualProtect(function_pointers_2,0x100,4,local_res18);
      if (iVar1 != 0) {
        pvVar3 = pvVar4;
        if (pvVar4 == 0) {
          pvVar3 = (void_t*)0xffffffffffffffff;
        }
        LOCK();
        function_pointers_2[param_1] = pvVar3;
        UNLOCK();
        iVar1 = __imp_VirtualProtect(function_pointers_2,0x100,2,local_res18);
        if (iVar1 != 0) {
          acrt::unlock(::acrt::lock_id::__acrt_function_pointer_table_lock);
          return pvVar4;
        }
      }
                    /* WARNING: Subroutine does not return */
      abort();
    }
    uVar6 = *param_3;
    pHVar2 = module_handles_[uVar6];
    if (pHVar2 == 0) {
      pwVar7 = module_names_[uVar6];
      pHVar2 = (HINSTANCE__*)__imp_LoadLibraryExW(pwVar7,0,0x800);
      if ((pHVar2 != 0) ||
         ((((iVar1 = __imp_GetLastError(), iVar1 == 0x57 &&
            (iVar1 = wcsncmp(pwVar7,const_cast<wchar_t*>(L"api-ms-"),7), iVar1 != 0)) &&
           (iVar1 = wcsncmp(pwVar7,const_cast<wchar_t*>(L"ext-ms-"),7), iVar1 != 0)) &&
          (pHVar2 = (HINSTANCE__*)__imp_LoadLibraryExW(pwVar7,0,0), pHVar2 != 0)))) {
        LOCK();
        pHVar5 = module_handles_[uVar6];
        module_handles_[uVar6] = pHVar2;
        UNLOCK();
        if (pHVar5 != 0) {
          __imp_FreeLibrary(pHVar2);
        }
        goto code_r0x000140003d44;
      }
      LOCK();
      module_handles_[uVar6] = (HINSTANCE__*)0xffffffffffffffff;
      UNLOCK();
    }
    else if (pHVar2 != (HINSTANCE__*)0xffffffffffffffff) {
code_r0x000140003d44:
      pvVar4 = (void_t*)__imp_GetProcAddress(pHVar2,param_2);
      goto code_r0x000140003c9e;
    }
    param_3 = param_3 + 1;
  } while( true );
}
```
