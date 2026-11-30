# Function `try_get_function` at `0x14000AC4C`

## Function information

- **Entry address:** `0x14000AC4C`
- **Name:** `try_get_function`
- **Namespace:** `Global`
- **Signature:** `void_t* try_get_function(uint4 param_1, ::undefined8 param_2, uint4* param_3, uint4* param_4)`
- **Body ranges:** `0x14000AC4C-0x14000AD99`
- **Body address count:** `334`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `unknown`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `2`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [wcsncmp.md](wcsncmp.md) — `wcsncmp` at `0x140004E40`

### Calling functions

- [vcrt__FlsGetValue.md](vcrt__FlsGetValue.md) — `vcrt::FlsGetValue` at `0x14000AD9C`
- [vcrt__FlsSetValue.md](vcrt__FlsSetValue.md) — `vcrt::FlsSetValue` at `0x14000ADE4`

</details>

## Low p-code

- **Original instructions:** `88`
- **P-code instructions (operations):** `369`

<details>
<summary>Expand low p-code</summary>

### `0x14000AC4C` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000AC51` `MOV qword ptr [RSP + 0x10],RBP`

```text
unique_9D00:8 = INT_ADD(0x10:8, RSP)
unique_D500:8 = COPY(RBP)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000AC56` `MOV qword ptr [RSP + 0x18],RSI`

```text
unique_9D00:8 = INT_ADD(0x18:8, RSP)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000AC5B` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000AC5C` `PUSH R12`

```text
unique_4F900:8 = COPY(R12)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000AC5E` `PUSH R13`

```text
unique_4F900:8 = COPY(R13)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000AC60` `PUSH R14`

```text
unique_4F900:8 = COPY(R14)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000AC62` `PUSH R15`

```text
unique_4F900:8 = COPY(R15)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000AC64` `SUB RSP,0x20`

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

### `0x14000AC68` `MOV EDI,ECX`

```text
EDI = COPY(ECX)
RDI = INT_ZEXT(EDI)
```

### `0x14000AC6A` `LEA R15,[0x140000000]`

```text
R15 = COPY(0x140000000:8)
```

### `0x14000AC71` `OR R14,-0x1`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R14 = INT_OR(R14, 0xFFFFFFFFFFFFFFFF:8)
SF = INT_SLESS(R14, 0x0:8)
ZF = INT_EQUAL(R14, 0x0:8)
unique_58300:8 = INT_AND(R14, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000AC75` `MOV R12,R9`

```text
R12 = COPY(R9)
```

### `0x14000AC78` `MOV RBP,R8`

```text
RBP = COPY(R8)
```

### `0x14000AC7B` `MOV R13,RDX`

```text
R13 = COPY(RDX)
```

### `0x14000AC7E` `MOV RAX,qword ptr [R15 + RDI*0x8 + 0x19f68]`

```text
unique_A700:8 = INT_ADD(0x19F68:8, R15)
unique_A800:8 = INT_MULT(RDI, 0x8:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23E00:8 = LOAD(ram, unique_AA00:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000AC86` `NOP`

```text
<instruction has no p-code operations>
```

### `0x14000AC87` `CMP RAX,R14`

```text
unique_7A900:8 = COPY(R14)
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

### `0x14000AC8A` `JZ 0x14000ad7b`

```text
CBRANCH(ram[0x14000AD7B]:8, ZF)
```

### `0x14000AC90` `TEST RAX,RAX`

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

### `0x14000AC93` `JNZ 0x14000ad7d`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000AD7D]:8, unique_24F00:1)
```

### `0x14000AC99` `CMP R8,R9`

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

### `0x14000AC9C` `JZ 0x14000ad73`

```text
CBRANCH(ram[0x14000AD73]:8, ZF)
```

### `0x14000ACA2` `MOV ESI,dword ptr [RBP]`

```text
unique_23D00:4 = LOAD(ram, RBP)
ESI = COPY(unique_23D00:4)
RSI = INT_ZEXT(ESI)
```

### `0x14000ACA5` `MOV RBX,qword ptr [R15 + RSI*0x8 + 0x19f50]`

```text
unique_A700:8 = INT_ADD(0x19F50:8, R15)
unique_A800:8 = INT_MULT(RSI, 0x8:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23E00:8 = LOAD(ram, unique_AA00:8)
RBX = COPY(unique_23E00:8)
```

### `0x14000ACAD` `NOP`

```text
<instruction has no p-code operations>
```

### `0x14000ACAE` `TEST RBX,RBX`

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

### `0x14000ACB1` `JZ 0x14000acbe`

```text
CBRANCH(ram[0x14000ACBE]:8, ZF)
```

### `0x14000ACB3` `CMP RBX,R14`

```text
unique_7A900:8 = COPY(R14)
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

### `0x14000ACB6` `JNZ 0x14000ad55`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000AD55]:8, unique_24F00:1)
```

### `0x14000ACBC` `JMP 0x14000ad29`

```text
BRANCH(ram[0x14000AD29]:8)
```

### `0x14000ACBE` `MOV R15,qword ptr [R15 + RSI*0x8 + 0x12f88]`

```text
unique_A700:8 = INT_ADD(0x12F88:8, R15)
unique_A800:8 = INT_MULT(RSI, 0x8:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23E00:8 = LOAD(ram, unique_AA00:8)
R15 = COPY(unique_23E00:8)
```

### `0x14000ACC6` `XOR EDX,EDX`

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

### `0x14000ACC8` `MOV RCX,R15`

```text
RCX = COPY(R15)
```

### `0x14000ACCB` `MOV R8D,0x800`

```text
R8 = COPY(0x800:8)
```

### `0x14000ACD1` `CALL qword ptr [0x14000e100]`

```text
unique_75000:8 = COPY(ram[0x14000E100]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000ACD7:8)
CALLIND(unique_75000:8)
```

### `0x14000ACD7` `MOV RBX,RAX`

```text
RBX = COPY(RAX)
```

### `0x14000ACDA` `TEST RAX,RAX`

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

### `0x14000ACDD` `JNZ 0x14000ad35`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000AD35]:8, unique_24F00:1)
```

### `0x14000ACDF` `CALL qword ptr [0x14000e068]`

```text
unique_75000:8 = COPY(ram[0x14000E068]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000ACE5:8)
CALLIND(unique_75000:8)
```

### `0x14000ACE5` `CMP EAX,0x57`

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

### `0x14000ACE8` `JNZ 0x14000ad17`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000AD17]:8, unique_24F00:1)
```

### `0x14000ACEA` `LEA R8D,[RBX + 0x7]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x7:8)
R8D = SUBPIECE(unique_8F00:8, 0x0:4)
R8 = INT_ZEXT(R8D)
```

### `0x14000ACEE` `MOV RCX,R15`

```text
RCX = COPY(R15)
```

### `0x14000ACF1` `LEA RDX,[0x14000f2d8]`

```text
RDX = COPY(0x14000F2D8:8)
```

### `0x14000ACF8` `CALL 0x140004e40`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000ACFD:8)
CALL(ram[0x140004E40]:8)
```

### `0x14000ACFD` `TEST EAX,EAX`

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

### `0x14000ACFF` `JZ 0x14000ad17`

```text
CBRANCH(ram[0x14000AD17]:8, ZF)
```

### `0x14000AD01` `XOR R8D,R8D`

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

### `0x14000AD04` `XOR EDX,EDX`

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

### `0x14000AD06` `MOV RCX,R15`

```text
RCX = COPY(R15)
```

### `0x14000AD09` `CALL qword ptr [0x14000e100]`

```text
unique_75000:8 = COPY(ram[0x14000E100]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000AD0F:8)
CALLIND(unique_75000:8)
```

### `0x14000AD0F` `MOV RBX,RAX`

```text
RBX = COPY(RAX)
```

### `0x14000AD12` `TEST RAX,RAX`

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

### `0x14000AD15` `JNZ 0x14000ad35`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000AD35]:8, unique_24F00:1)
```

### `0x14000AD17` `MOV RAX,R14`

```text
RAX = COPY(R14)
```

### `0x14000AD1A` `LEA R15,[0x140000000]`

```text
R15 = COPY(0x140000000:8)
```

### `0x14000AD21` `XCHG qword ptr [R15 + RSI*0x8 + 0x19f50],RAX`

```text
CALLOTHER(0x11:4)
unique_A700:8 = INT_ADD(0x19F50:8, R15)
unique_A800:8 = INT_MULT(RSI, 0x8:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_D500:8 = LOAD(ram, unique_AA00:8)
unique_19DC00:8 = COPY(unique_D500:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_AA00:8, unique_D500:8)
RAX = COPY(unique_19DC00:8)
CALLOTHER(0x12:4)
```

### `0x14000AD29` `ADD RBP,0x4`

```text
CF = INT_CARRY(RBP, 0x4:8)
OF = INT_SCARRY(RBP, 0x4:8)
RBP = INT_ADD(RBP, 0x4:8)
SF = INT_SLESS(RBP, 0x0:8)
ZF = INT_EQUAL(RBP, 0x0:8)
unique_58300:8 = INT_AND(RBP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000AD2D` `CMP RBP,R12`

```text
unique_7A900:8 = COPY(R12)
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

### `0x14000AD30` `JMP 0x14000ac9c`

```text
BRANCH(ram[0x14000AC9C]:8)
```

### `0x14000AD35` `MOV RAX,RBX`

```text
RAX = COPY(RBX)
```

### `0x14000AD38` `LEA R15,[0x140000000]`

```text
R15 = COPY(0x140000000:8)
```

### `0x14000AD3F` `XCHG qword ptr [R15 + RSI*0x8 + 0x19f50],RAX`

```text
CALLOTHER(0x11:4)
unique_A700:8 = INT_ADD(0x19F50:8, R15)
unique_A800:8 = INT_MULT(RSI, 0x8:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_D500:8 = LOAD(ram, unique_AA00:8)
unique_19DC00:8 = COPY(unique_D500:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_AA00:8, unique_D500:8)
RAX = COPY(unique_19DC00:8)
CALLOTHER(0x12:4)
```

### `0x14000AD47` `TEST RAX,RAX`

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

### `0x14000AD4A` `JZ 0x14000ad55`

```text
CBRANCH(ram[0x14000AD55]:8, ZF)
```

### `0x14000AD4C` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x14000AD4F` `CALL qword ptr [0x14000e0a0]`

```text
unique_75000:8 = COPY(ram[0x14000E0A0]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000AD55:8)
CALLIND(unique_75000:8)
```

### `0x14000AD55` `MOV RDX,R13`

```text
RDX = COPY(R13)
```

### `0x14000AD58` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x14000AD5B` `CALL qword ptr [0x14000e0b8]`

```text
unique_75000:8 = COPY(ram[0x14000E0B8]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000AD61:8)
CALLIND(unique_75000:8)
```

### `0x14000AD61` `TEST RAX,RAX`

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

### `0x14000AD64` `JZ 0x14000ad73`

```text
CBRANCH(ram[0x14000AD73]:8, ZF)
```

### `0x14000AD66` `MOV RCX,RAX`

```text
RCX = COPY(RAX)
```

### `0x14000AD69` `XCHG qword ptr [R15 + RDI*0x8 + 0x19f68],RCX`

```text
CALLOTHER(0x11:4)
unique_A700:8 = INT_ADD(0x19F68:8, R15)
unique_A800:8 = INT_MULT(RDI, 0x8:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_D500:8 = LOAD(ram, unique_AA00:8)
unique_19DC00:8 = COPY(unique_D500:8)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_AA00:8, unique_D500:8)
RCX = COPY(unique_19DC00:8)
CALLOTHER(0x12:4)
```

### `0x14000AD71` `JMP 0x14000ad7d`

```text
BRANCH(ram[0x14000AD7D]:8)
```

### `0x14000AD73` `XCHG qword ptr [R15 + RDI*0x8 + 0x19f68],R14`

```text
CALLOTHER(0x11:4)
unique_A700:8 = INT_ADD(0x19F68:8, R15)
unique_A800:8 = INT_MULT(RDI, 0x8:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_D500:8 = LOAD(ram, unique_AA00:8)
unique_19DC00:8 = COPY(unique_D500:8)
unique_D500:8 = COPY(R14)
STORE(ram, unique_AA00:8, unique_D500:8)
R14 = COPY(unique_19DC00:8)
CALLOTHER(0x12:4)
```

### `0x14000AD7B` `XOR EAX,EAX`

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

### `0x14000AD7D` `MOV RBX,qword ptr [RSP + 0x50]`

```text
unique_9D00:8 = INT_ADD(0x50:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x14000AD82` `MOV RBP,qword ptr [RSP + 0x58]`

```text
unique_9D00:8 = INT_ADD(0x58:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBP = COPY(unique_23E00:8)
```

### `0x14000AD87` `MOV RSI,qword ptr [RSP + 0x60]`

```text
unique_9D00:8 = INT_ADD(0x60:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RSI = COPY(unique_23E00:8)
```

### `0x14000AD8C` `ADD RSP,0x20`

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

### `0x14000AD90` `POP R15`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R15 = COPY(unique_A7200:8)
```

### `0x14000AD92` `POP R14`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R14 = COPY(unique_A7200:8)
```

### `0x14000AD94` `POP R13`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R13 = COPY(unique_A7200:8)
```

### `0x14000AD96` `POP R12`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R12 = COPY(unique_A7200:8)
```

### `0x14000AD98` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x14000AD99` `RET`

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
#include "functions/FUN_14000AC4C/FUN_14000AC4C.h"
#include "types/builtins.h"
#include "functions/FUN_140004E40/FUN_140004E40.h"
#include "globals/data/_global/default.h"


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void_t *try_get_function(uint4 param_1, ::undefined8 param_2, uint4 *param_3, uint4 *param_4)

{
  int4 iVar1;
  HINSTANCE__* pHVar2;
  void_t* pvVar3;
  HINSTANCE__* pHVar4;
  uint4 uVar5;
  wchar_t* pwVar6;

  pvVar3 = function_pointers_[param_1];
  if (pvVar3 != (void_t*)0xffffffffffffffff) {
    if (pvVar3 != 0) {
      return pvVar3;
    }
    for (; param_3 != param_4; param_3 = param_3 + 1) {
      uVar5 = *param_3;
      pHVar2 = module_handles_2[uVar5];
      if (pHVar2 == 0) {
        pwVar6 = module_names_2[uVar5];
        pHVar2 = (HINSTANCE__*)__imp_LoadLibraryExW(pwVar6,0,0x800);
        if ((pHVar2 != 0) ||
           (((iVar1 = __imp_GetLastError(), iVar1 == 0x57 &&
             (iVar1 = wcsncmp(pwVar6,const_cast<wchar_t*>(L"api-ms-"),7), iVar1 != 0)) &&
            (pHVar2 = (HINSTANCE__*)__imp_LoadLibraryExW(pwVar6,0,0), pHVar2 != 0)))) {
          LOCK();
          pHVar4 = module_handles_2[uVar5];
          module_handles_2[uVar5] = pHVar2;
          UNLOCK();
          if (pHVar4 != 0) {
            __imp_FreeLibrary(pHVar2);
          }
          goto code_r0x00014000ad55;
        }
        LOCK();
        module_handles_2[uVar5] = (HINSTANCE__*)0xffffffffffffffff;
        UNLOCK();
      }
      else if (pHVar2 != (HINSTANCE__*)0xffffffffffffffff) {
code_r0x00014000ad55:
        pvVar3 = (void_t*)__imp_GetProcAddress(pHVar2,param_2);
        if (pvVar3 != 0) {
          LOCK();
          function_pointers_[param_1] = pvVar3;
          UNLOCK();
          return pvVar3;
        }
        break;
      }
    }
    LOCK();
    function_pointers_[param_1] = (void_t*)0xffffffffffffffff;
    UNLOCK();
  }
  return 0;
}
```
