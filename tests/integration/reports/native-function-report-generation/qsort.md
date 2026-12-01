# Function `qsort` at `0x1400022B0`

## Function information

- **Entry address:** `0x1400022B0`
- **Name:** `qsort`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl qsort(void_t* param_1, uint8 param_2, uint8 param_3, ::PdbFunctionType_4219 param_4)`
- **Body ranges:** `0x1400022B0-0x1400024FB, 0x140002500-0x140002647`
- **Body address count:** `916`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `5`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [_invalid_parameter_noinfo.md](_invalid_parameter_noinfo.md) — `_invalid_parameter_noinfo` at `0x140002A3C`
- [_errno.md](_errno.md) — `_errno` at `0x140002BBC`
- [guard__check_icall.md](guard__check_icall.md) — `guard::check_icall` at `0x140002BE0`
- [memset.md](memset.md) — `memset` at `0x140006AA0`
- [__security_check_cookie.md](__security_check_cookie.md) — `__security_check_cookie` at `0x14000D790`

### Calling functions

- [snapshot__static_qsort.md](snapshot__static_qsort.md) — `static_qsort` at `0x140001630`

</details>

## Low p-code

- **Original instructions:** `263`
- **P-code instructions (operations):** `1109`

<details>
<summary>Expand low p-code</summary>

### `0x1400022B0` `PUSH R12`

```text
unique_4F900:8 = COPY(R12)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400022B2` `PUSH R13`

```text
unique_4F900:8 = COPY(R13)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400022B4` `PUSH R14`

```text
unique_4F900:8 = COPY(R14)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400022B6` `PUSH R15`

```text
unique_4F900:8 = COPY(R15)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400022B8` `SUB RSP,0x448`

```text
CF = INT_LESS(RSP, 0x448:8)
OF = INT_SBORROW(RSP, 0x448:8)
RSP = INT_SUB(RSP, 0x448:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400022BF` `MOV RAX,qword ptr [0x1400197e0]`

```text
RAX = COPY(ram[0x1400197E0]:8)
```

### `0x1400022C6` `XOR RAX,RSP`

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

### `0x1400022C9` `MOV qword ptr [RSP + 0x410],RAX`

```text
unique_A600:8 = INT_ADD(0x410:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_A600:8, unique_D500:8)
```

### `0x1400022D1` `MOV R12,R9`

```text
R12 = COPY(R9)
```

### `0x1400022D4` `MOV R14,R8`

```text
R14 = COPY(R8)
```

### `0x1400022D7` `MOV R15,RDX`

```text
R15 = COPY(RDX)
```

### `0x1400022DA` `MOV R13,RCX`

```text
R13 = COPY(RCX)
```

### `0x1400022DD` `TEST RCX,RCX`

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

### `0x1400022E0` `JNZ 0x1400022fc`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x1400022FC]:8, unique_24F00:1)
```

### `0x1400022E2` `TEST RDX,RDX`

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

### `0x1400022E5` `JZ 0x1400022fc`

```text
CBRANCH(ram[0x1400022FC]:8, ZF)
```

### `0x1400022E7` `CALL 0x140002bbc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400022EC:8)
CALL(ram[0x140002BBC]:8)
```

### `0x1400022EC` `MOV dword ptr [RAX],0x16`

```text
unique_D400:4 = COPY(0x16:4)
STORE(ram, RAX, unique_D400:4)
```

### `0x1400022F2` `CALL 0x140002a3c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400022F7:8)
CALL(ram[0x140002A3C]:8)
```

### `0x1400022F7` `JMP 0x140002628`

```text
BRANCH(ram[0x140002628]:8)
```

### `0x1400022FC` `TEST R14,R14`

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

### `0x1400022FF` `JZ 0x1400022e7`

```text
CBRANCH(ram[0x1400022E7]:8, ZF)
```

### `0x140002301` `TEST R12,R12`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(R12, R12)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002304` `JZ 0x1400022e7`

```text
CBRANCH(ram[0x1400022E7]:8, ZF)
```

### `0x140002306` `MOV RCX,R12`

```text
RCX = COPY(R12)
```

### `0x140002309` `CALL 0x140002be0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000230E:8)
CALL(ram[0x140002BE0]:8)
```

### `0x14000230E` `XOR EDX,EDX`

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

### `0x140002310` `LEA RCX,[RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
RCX = COPY(unique_9D00:8)
```

### `0x140002315` `MOV R8D,0x1f0`

```text
R8 = COPY(0x1F0:8)
```

### `0x14000231B` `CALL 0x140006aa0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002320:8)
CALL(ram[0x140006AA0]:8)
```

### `0x140002320` `XOR EDX,EDX`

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

### `0x140002322` `LEA RCX,[RSP + 0x220]`

```text
unique_A600:8 = INT_ADD(0x220:8, RSP)
RCX = COPY(unique_A600:8)
```

### `0x14000232A` `MOV R8D,0x1f0`

```text
R8 = COPY(0x1F0:8)
```

### `0x140002330` `CALL 0x140006aa0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002335:8)
CALL(ram[0x140006AA0]:8)
```

### `0x140002335` `CMP R15,0x2`

```text
unique_78E00:8 = COPY(R15)
CF = INT_LESS(unique_78E00:8, 0x2:8)
OF = INT_SBORROW(unique_78E00:8, 0x2:8)
unique_79000:8 = INT_SUB(unique_78E00:8, 0x2:8)
SF = INT_SLESS(unique_79000:8, 0x0:8)
ZF = INT_EQUAL(unique_79000:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79000:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002339` `JC 0x140002628`

```text
CBRANCH(ram[0x140002628]:8, CF)
```

### `0x14000233F` `DEC R15`

```text
OF = INT_SBORROW(R15, 0x1:8)
R15 = INT_SUB(R15, 0x1:8)
SF = INT_SLESS(R15, 0x0:8)
ZF = INT_EQUAL(R15, 0x0:8)
unique_58300:8 = INT_AND(R15, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002342` `MOV qword ptr [RSP + 0x440],RBX`

```text
unique_A600:8 = INT_ADD(0x440:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_A600:8, unique_D500:8)
```

### `0x14000234A` `IMUL R15,R14`

```text
unique_92C00:16 = INT_SEXT(R15)
unique_92D00:16 = INT_SEXT(R14)
unique_92F00:16 = INT_MULT(unique_92C00:16, unique_92D00:16)
R15 = INT_MULT(R15, R14)
unique_93200:8 = SUBPIECE(unique_92F00:16, 0x8:4)
unique_5A200:16 = INT_SEXT(R15)
CF = INT_NOTEQUAL(unique_5A200:16, unique_92F00:16)
OF = COPY(CF)
```

### `0x14000234E` `MOV qword ptr [RSP + 0x438],RBP`

```text
unique_A600:8 = INT_ADD(0x438:8, RSP)
unique_D500:8 = COPY(RBP)
STORE(ram, unique_A600:8, unique_D500:8)
```

### `0x140002356` `ADD R15,R13`

```text
CF = INT_CARRY(R15, R13)
OF = INT_SCARRY(R15, R13)
R15 = INT_ADD(R15, R13)
SF = INT_SLESS(R15, 0x0:8)
ZF = INT_EQUAL(R15, 0x0:8)
unique_58300:8 = INT_AND(R15, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002359` `MOV qword ptr [RSP + 0x430],RSI`

```text
unique_A600:8 = INT_ADD(0x430:8, RSP)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_A600:8, unique_D500:8)
```

### `0x140002361` `XOR ECX,ECX`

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

### `0x140002363` `MOV qword ptr [RSP + 0x428],RDI`

```text
unique_A600:8 = INT_ADD(0x428:8, RSP)
unique_D500:8 = COPY(RDI)
STORE(ram, unique_A600:8, unique_D500:8)
```

### `0x14000236B` `MOV qword ptr [RSP + 0x20],RCX`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140002370` `XOR EDX,EDX`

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

### `0x140002372` `MOV RAX,R15`

```text
RAX = COPY(R15)
```

### `0x140002375` `SUB RAX,R13`

```text
CF = INT_LESS(RAX, R13)
OF = INT_SBORROW(RAX, R13)
RAX = INT_SUB(RAX, R13)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002378` `DIV R14`

```text
unique_83F00:16 = INT_ZEXT(R14)
unique_84000:16 = INT_ZEXT(RDX)
unique_84100:16 = INT_LEFT(unique_84000:16, 0x40:4)
unique_84200:16 = INT_ZEXT(RAX)
unique_84400:16 = INT_OR(unique_84100:16, unique_84200:16)
unique_84600:16 = INT_DIV(unique_84400:16, unique_83F00:16)
RAX = SUBPIECE(unique_84600:16, 0x0:4)
unique_84900:16 = INT_REM(unique_84400:16, unique_83F00:16)
RDX = SUBPIECE(unique_84900:16, 0x0:4)
```

### `0x14000237B` `LEA RBX,[RAX + 0x1]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x1:8)
RBX = COPY(unique_8F00:8)
```

### `0x14000237F` `CMP RBX,0x8`

```text
unique_78E00:8 = COPY(RBX)
CF = INT_LESS(unique_78E00:8, 0x8:8)
OF = INT_SBORROW(unique_78E00:8, 0x8:8)
unique_79000:8 = INT_SUB(unique_78E00:8, 0x8:8)
SF = INT_SLESS(unique_79000:8, 0x0:8)
ZF = INT_EQUAL(unique_79000:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79000:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002383` `JA 0x140002414`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x140002414]:8, unique_25400:1)
```

### `0x140002389` `CMP R15,R13`

```text
unique_7A900:8 = COPY(R13)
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

### `0x14000238C` `JBE 0x1400023f3`

```text
unique_25100:1 = BOOL_OR(CF, ZF)
CBRANCH(ram[0x1400023F3]:8, unique_25100:1)
```

### `0x14000238E` `LEA RSI,[R14 + R13*0x1]`

```text
unique_9300:8 = INT_MULT(R13, 0x1:8)
unique_9500:8 = INT_ADD(R14, unique_9300:8)
RSI = COPY(unique_9500:8)
```

### `0x140002392` `MOV RBX,R13`

```text
RBX = COPY(R13)
```

### `0x140002395` `MOV RDI,RSI`

```text
RDI = COPY(RSI)
```

### `0x140002398` `CMP RSI,R15`

```text
unique_7A900:8 = COPY(R15)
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

### `0x14000239B` `JA 0x1400023bd`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x1400023BD]:8, unique_25400:1)
```

### `0x14000239D` `NOP dword ptr [RAX]`

```text
<instruction has no p-code operations>
```

### `0x1400023A0` `MOV RDX,RBX`

```text
RDX = COPY(RBX)
```

### `0x1400023A3` `MOV RCX,RDI`

```text
RCX = COPY(RDI)
```

### `0x1400023A6` `CALL R12`

```text
unique_75000:8 = COPY(R12)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400023A9:8)
CALLIND(unique_75000:8)
```

### `0x1400023A9` `TEST EAX,EAX`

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

### `0x1400023AB` `MOV RCX,RDI`

```text
RCX = COPY(RDI)
```

### `0x1400023AE` `CMOVLE RCX,RBX`

```text
unique_25D00:1 = INT_NOTEQUAL(OF, SF)
unique_25F00:1 = BOOL_OR(ZF, unique_25D00:1)
unique_77200:8 = COPY(RBX)
unique_77300:1 = BOOL_NEGATE(unique_25F00:1)
CBRANCH(ram[0x1400023B2]:8, unique_77300:1)
RCX = COPY(unique_77200:8)
```

### `0x1400023B2` `ADD RDI,R14`

```text
CF = INT_CARRY(RDI, R14)
OF = INT_SCARRY(RDI, R14)
RDI = INT_ADD(RDI, R14)
SF = INT_SLESS(RDI, 0x0:8)
ZF = INT_EQUAL(RDI, 0x0:8)
unique_58300:8 = INT_AND(RDI, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400023B5` `MOV RBX,RCX`

```text
RBX = COPY(RCX)
```

### `0x1400023B8` `CMP RDI,R15`

```text
unique_7A900:8 = COPY(R15)
CF = INT_LESS(RDI, unique_7A900:8)
OF = INT_SBORROW(RDI, unique_7A900:8)
unique_7AB00:8 = INT_SUB(RDI, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400023BB` `JBE 0x1400023a0`

```text
unique_25100:1 = BOOL_OR(CF, ZF)
CBRANCH(ram[0x1400023A0]:8, unique_25100:1)
```

### `0x1400023BD` `MOV R8,R14`

```text
R8 = COPY(R14)
```

### `0x1400023C0` `MOV RDX,R15`

```text
RDX = COPY(R15)
```

### `0x1400023C3` `CMP RBX,R15`

```text
unique_7A900:8 = COPY(R15)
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

### `0x1400023C6` `JZ 0x1400023e6`

```text
CBRANCH(ram[0x1400023E6]:8, ZF)
```

### `0x1400023C8` `SUB RBX,R15`

```text
CF = INT_LESS(RBX, R15)
OF = INT_SBORROW(RBX, R15)
RBX = INT_SUB(RBX, R15)
SF = INT_SLESS(RBX, 0x0:8)
ZF = INT_EQUAL(RBX, 0x0:8)
unique_58300:8 = INT_AND(RBX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400023CB` `NOP dword ptr [RAX + RAX*0x1]`

```text
unique_A200:8 = INT_MULT(RAX, 0x1:8)
unique_A400:8 = INT_ADD(RAX, unique_A200:8)
```

### `0x1400023D0` `MOVZX EAX,byte ptr [RDX]`

```text
unique_23B00:1 = LOAD(ram, RDX)
EAX = INT_ZEXT(unique_23B00:1)
RAX = INT_ZEXT(EAX)
```

### `0x1400023D3` `MOVZX ECX,byte ptr [RBX + RDX*0x1]`

```text
unique_9300:8 = INT_MULT(RDX, 0x1:8)
unique_9500:8 = INT_ADD(RBX, unique_9300:8)
unique_23B00:1 = LOAD(ram, unique_9500:8)
ECX = INT_ZEXT(unique_23B00:1)
RCX = INT_ZEXT(ECX)
```

### `0x1400023D7` `MOV byte ptr [RBX + RDX*0x1],AL`

```text
unique_9300:8 = INT_MULT(RDX, 0x1:8)
unique_9500:8 = INT_ADD(RBX, unique_9300:8)
unique_D200:1 = COPY(AL)
STORE(ram, unique_9500:8, unique_D200:1)
```

### `0x1400023DA` `MOV byte ptr [RDX],CL`

```text
unique_D200:1 = COPY(CL)
STORE(ram, RDX, unique_D200:1)
```

### `0x1400023DC` `LEA RDX,[RDX + 0x1]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x1:8)
RDX = COPY(unique_8F00:8)
```

### `0x1400023E0` `SUB R8,0x1`

```text
CF = INT_LESS(R8, 0x1:8)
OF = INT_SBORROW(R8, 0x1:8)
R8 = INT_SUB(R8, 0x1:8)
SF = INT_SLESS(R8, 0x0:8)
ZF = INT_EQUAL(R8, 0x0:8)
unique_58300:8 = INT_AND(R8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400023E4` `JNZ 0x1400023d0`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x1400023D0]:8, unique_24F00:1)
```

### `0x1400023E6` `SUB R15,R14`

```text
CF = INT_LESS(R15, R14)
OF = INT_SBORROW(R15, R14)
R15 = INT_SUB(R15, R14)
SF = INT_SLESS(R15, 0x0:8)
ZF = INT_EQUAL(R15, 0x0:8)
unique_58300:8 = INT_AND(R15, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400023E9` `CMP R15,R13`

```text
unique_7A900:8 = COPY(R13)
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

### `0x1400023EC` `JA 0x140002392`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x140002392]:8, unique_25400:1)
```

### `0x1400023EE` `MOV RCX,qword ptr [RSP + 0x20]`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RCX = COPY(unique_23E00:8)
```

### `0x1400023F3` `SUB RCX,0x1`

```text
CF = INT_LESS(RCX, 0x1:8)
OF = INT_SBORROW(RCX, 0x1:8)
RCX = INT_SUB(RCX, 0x1:8)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400023F7` `MOV qword ptr [RSP + 0x20],RCX`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x1400023FC` `JS 0x140002608`

```text
CBRANCH(ram[0x140002608]:8, SF)
```

### `0x140002402` `MOV R13,qword ptr [RSP + RCX*0x8 + 0x30]`

```text
unique_9E00:8 = INT_ADD(0x30:8, RSP)
unique_9F00:8 = INT_MULT(RCX, 0x8:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_23E00:8 = LOAD(ram, unique_A100:8)
R13 = COPY(unique_23E00:8)
```

### `0x140002407` `MOV R15,qword ptr [RSP + RCX*0x8 + 0x220]`

```text
unique_A700:8 = INT_ADD(0x220:8, RSP)
unique_A800:8 = INT_MULT(RCX, 0x8:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23E00:8 = LOAD(ram, unique_AA00:8)
R15 = COPY(unique_23E00:8)
```

### `0x14000240F` `JMP 0x140002370`

```text
BRANCH(ram[0x140002370]:8)
```

### `0x140002414` `SHR RBX,0x1`

```text
unique_CEF00:8 = INT_AND(RBX, 0x1:8)
CF = INT_NOTEQUAL(unique_CEF00:8, 0x0:8)
OF = INT_SLESS(RBX, 0x0:8)
RBX = INT_RIGHT(RBX, 0x1:4)
SF = INT_SLESS(RBX, 0x0:8)
ZF = INT_EQUAL(RBX, 0x0:8)
unique_58300:8 = INT_AND(RBX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002417` `MOV RCX,R13`

```text
RCX = COPY(R13)
```

### `0x14000241A` `IMUL RBX,R14`

```text
unique_92C00:16 = INT_SEXT(RBX)
unique_92D00:16 = INT_SEXT(R14)
unique_92F00:16 = INT_MULT(unique_92C00:16, unique_92D00:16)
RBX = INT_MULT(RBX, R14)
unique_93200:8 = SUBPIECE(unique_92F00:16, 0x8:4)
unique_5A200:16 = INT_SEXT(RBX)
CF = INT_NOTEQUAL(unique_5A200:16, unique_92F00:16)
OF = COPY(CF)
```

### `0x14000241E` `LEA RDI,[RBX + R13*0x1]`

```text
unique_9300:8 = INT_MULT(R13, 0x1:8)
unique_9500:8 = INT_ADD(RBX, unique_9300:8)
RDI = COPY(unique_9500:8)
```

### `0x140002422` `MOV RDX,RDI`

```text
RDX = COPY(RDI)
```

### `0x140002425` `CALL R12`

```text
unique_75000:8 = COPY(R12)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002428:8)
CALLIND(unique_75000:8)
```

### `0x140002428` `TEST EAX,EAX`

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

### `0x14000242A` `JLE 0x14000245b`

```text
unique_25D00:1 = INT_NOTEQUAL(OF, SF)
unique_25F00:1 = BOOL_OR(ZF, unique_25D00:1)
CBRANCH(ram[0x14000245B]:8, unique_25F00:1)
```

### `0x14000242C` `MOV R9,R14`

```text
R9 = COPY(R14)
```

### `0x14000242F` `MOV R8,RDI`

```text
R8 = COPY(RDI)
```

### `0x140002432` `CMP R13,RDI`

```text
unique_7A900:8 = COPY(RDI)
CF = INT_LESS(R13, unique_7A900:8)
OF = INT_SBORROW(R13, unique_7A900:8)
unique_7AB00:8 = INT_SUB(R13, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002435` `JZ 0x14000245b`

```text
CBRANCH(ram[0x14000245B]:8, ZF)
```

### `0x140002437` `NOP word ptr [RAX + RAX*0x1]`

```text
unique_AB00:8 = INT_MULT(RAX, 0x1:8)
unique_AD00:8 = INT_ADD(RAX, unique_AB00:8)
```

### `0x140002440` `MOVZX EAX,byte ptr [R8]`

```text
unique_23B00:1 = LOAD(ram, R8)
EAX = INT_ZEXT(unique_23B00:1)
RAX = INT_ZEXT(EAX)
```

### `0x140002444` `MOV RDX,R8`

```text
RDX = COPY(R8)
```

### `0x140002447` `SUB RDX,RBX`

```text
CF = INT_LESS(RDX, RBX)
OF = INT_SBORROW(RDX, RBX)
RDX = INT_SUB(RDX, RBX)
SF = INT_SLESS(RDX, 0x0:8)
ZF = INT_EQUAL(RDX, 0x0:8)
unique_58300:8 = INT_AND(RDX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000244A` `MOVZX ECX,byte ptr [RDX]`

```text
unique_23B00:1 = LOAD(ram, RDX)
ECX = INT_ZEXT(unique_23B00:1)
RCX = INT_ZEXT(ECX)
```

### `0x14000244D` `MOV byte ptr [RDX],AL`

```text
unique_D200:1 = COPY(AL)
STORE(ram, RDX, unique_D200:1)
```

### `0x14000244F` `MOV byte ptr [R8],CL`

```text
unique_D200:1 = COPY(CL)
STORE(ram, R8, unique_D200:1)
```

### `0x140002452` `INC R8`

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

### `0x140002455` `SUB R9,0x1`

```text
CF = INT_LESS(R9, 0x1:8)
OF = INT_SBORROW(R9, 0x1:8)
R9 = INT_SUB(R9, 0x1:8)
SF = INT_SLESS(R9, 0x0:8)
ZF = INT_EQUAL(R9, 0x0:8)
unique_58300:8 = INT_AND(R9, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002459` `JNZ 0x140002440`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140002440]:8, unique_24F00:1)
```

### `0x14000245B` `MOV RDX,R15`

```text
RDX = COPY(R15)
```

### `0x14000245E` `MOV RCX,R13`

```text
RCX = COPY(R13)
```

### `0x140002461` `CALL R12`

```text
unique_75000:8 = COPY(R12)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002464:8)
CALLIND(unique_75000:8)
```

### `0x140002464` `TEST EAX,EAX`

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

### `0x140002466` `JLE 0x140002498`

```text
unique_25D00:1 = INT_NOTEQUAL(OF, SF)
unique_25F00:1 = BOOL_OR(ZF, unique_25D00:1)
CBRANCH(ram[0x140002498]:8, unique_25F00:1)
```

### `0x140002468` `MOV R8,R14`

```text
R8 = COPY(R14)
```

### `0x14000246B` `MOV RDX,R15`

```text
RDX = COPY(R15)
```

### `0x14000246E` `CMP R13,R15`

```text
unique_7A900:8 = COPY(R15)
CF = INT_LESS(R13, unique_7A900:8)
OF = INT_SBORROW(R13, unique_7A900:8)
unique_7AB00:8 = INT_SUB(R13, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002471` `JZ 0x140002498`

```text
CBRANCH(ram[0x140002498]:8, ZF)
```

### `0x140002473` `MOV R9,R13`

```text
R9 = COPY(R13)
```

### `0x140002476` `SUB R9,R15`

```text
CF = INT_LESS(R9, R15)
OF = INT_SBORROW(R9, R15)
R9 = INT_SUB(R9, R15)
SF = INT_SLESS(R9, 0x0:8)
ZF = INT_EQUAL(R9, 0x0:8)
unique_58300:8 = INT_AND(R9, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002479` `NOP dword ptr [RAX]`

```text
<instruction has no p-code operations>
```

### `0x140002480` `MOVZX EAX,byte ptr [RDX]`

```text
unique_23B00:1 = LOAD(ram, RDX)
EAX = INT_ZEXT(unique_23B00:1)
RAX = INT_ZEXT(EAX)
```

### `0x140002483` `MOVZX ECX,byte ptr [R9 + RDX*0x1]`

```text
unique_9300:8 = INT_MULT(RDX, 0x1:8)
unique_9500:8 = INT_ADD(R9, unique_9300:8)
unique_23B00:1 = LOAD(ram, unique_9500:8)
ECX = INT_ZEXT(unique_23B00:1)
RCX = INT_ZEXT(ECX)
```

### `0x140002488` `MOV byte ptr [R9 + RDX*0x1],AL`

```text
unique_9300:8 = INT_MULT(RDX, 0x1:8)
unique_9500:8 = INT_ADD(R9, unique_9300:8)
unique_D200:1 = COPY(AL)
STORE(ram, unique_9500:8, unique_D200:1)
```

### `0x14000248C` `MOV byte ptr [RDX],CL`

```text
unique_D200:1 = COPY(CL)
STORE(ram, RDX, unique_D200:1)
```

### `0x14000248E` `LEA RDX,[RDX + 0x1]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x1:8)
RDX = COPY(unique_8F00:8)
```

### `0x140002492` `SUB R8,0x1`

```text
CF = INT_LESS(R8, 0x1:8)
OF = INT_SBORROW(R8, 0x1:8)
R8 = INT_SUB(R8, 0x1:8)
SF = INT_SLESS(R8, 0x0:8)
ZF = INT_EQUAL(R8, 0x0:8)
unique_58300:8 = INT_AND(R8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002496` `JNZ 0x140002480`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140002480]:8, unique_24F00:1)
```

### `0x140002498` `MOV RDX,R15`

```text
RDX = COPY(R15)
```

### `0x14000249B` `MOV RCX,RDI`

```text
RCX = COPY(RDI)
```

### `0x14000249E` `CALL R12`

```text
unique_75000:8 = COPY(R12)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400024A1:8)
CALLIND(unique_75000:8)
```

### `0x1400024A1` `TEST EAX,EAX`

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

### `0x1400024A3` `JLE 0x1400024d8`

```text
unique_25D00:1 = INT_NOTEQUAL(OF, SF)
unique_25F00:1 = BOOL_OR(ZF, unique_25D00:1)
CBRANCH(ram[0x1400024D8]:8, unique_25F00:1)
```

### `0x1400024A5` `MOV R8,R14`

```text
R8 = COPY(R14)
```

### `0x1400024A8` `MOV RDX,R15`

```text
RDX = COPY(R15)
```

### `0x1400024AB` `CMP RDI,R15`

```text
unique_7A900:8 = COPY(R15)
CF = INT_LESS(RDI, unique_7A900:8)
OF = INT_SBORROW(RDI, unique_7A900:8)
unique_7AB00:8 = INT_SUB(RDI, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400024AE` `JZ 0x1400024d8`

```text
CBRANCH(ram[0x1400024D8]:8, ZF)
```

### `0x1400024B0` `MOV R9,RDI`

```text
R9 = COPY(RDI)
```

### `0x1400024B3` `SUB R9,R15`

```text
CF = INT_LESS(R9, R15)
OF = INT_SBORROW(R9, R15)
R9 = INT_SUB(R9, R15)
SF = INT_SLESS(R9, 0x0:8)
ZF = INT_EQUAL(R9, 0x0:8)
unique_58300:8 = INT_AND(R9, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400024B6` `NOP dword ptr [RAX + RAX*0x1]`

```text
unique_AB00:8 = INT_MULT(RAX, 0x1:8)
unique_AD00:8 = INT_ADD(RAX, unique_AB00:8)
```

### `0x1400024C0` `MOVZX EAX,byte ptr [RDX]`

```text
unique_23B00:1 = LOAD(ram, RDX)
EAX = INT_ZEXT(unique_23B00:1)
RAX = INT_ZEXT(EAX)
```

### `0x1400024C3` `MOVZX ECX,byte ptr [R9 + RDX*0x1]`

```text
unique_9300:8 = INT_MULT(RDX, 0x1:8)
unique_9500:8 = INT_ADD(R9, unique_9300:8)
unique_23B00:1 = LOAD(ram, unique_9500:8)
ECX = INT_ZEXT(unique_23B00:1)
RCX = INT_ZEXT(ECX)
```

### `0x1400024C8` `MOV byte ptr [R9 + RDX*0x1],AL`

```text
unique_9300:8 = INT_MULT(RDX, 0x1:8)
unique_9500:8 = INT_ADD(R9, unique_9300:8)
unique_D200:1 = COPY(AL)
STORE(ram, unique_9500:8, unique_D200:1)
```

### `0x1400024CC` `MOV byte ptr [RDX],CL`

```text
unique_D200:1 = COPY(CL)
STORE(ram, RDX, unique_D200:1)
```

### `0x1400024CE` `LEA RDX,[RDX + 0x1]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x1:8)
RDX = COPY(unique_8F00:8)
```

### `0x1400024D2` `SUB R8,0x1`

```text
CF = INT_LESS(R8, 0x1:8)
OF = INT_SBORROW(R8, 0x1:8)
R8 = INT_SUB(R8, 0x1:8)
SF = INT_SLESS(R8, 0x0:8)
ZF = INT_EQUAL(R8, 0x0:8)
unique_58300:8 = INT_AND(R8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400024D6` `JNZ 0x1400024c0`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x1400024C0]:8, unique_24F00:1)
```

### `0x1400024D8` `MOV RBX,R13`

```text
RBX = COPY(R13)
```

### `0x1400024DB` `MOV RSI,R15`

```text
RSI = COPY(R15)
```

### `0x1400024DE` `NOP`

```text
<instruction has no p-code operations>
```

### `0x1400024E0` `CMP RDI,RBX`

```text
unique_7A900:8 = COPY(RBX)
CF = INT_LESS(RDI, unique_7A900:8)
OF = INT_SBORROW(RDI, unique_7A900:8)
unique_7AB00:8 = INT_SUB(RDI, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400024E3` `JBE 0x140002500`

```text
unique_25100:1 = BOOL_OR(CF, ZF)
CBRANCH(ram[0x140002500]:8, unique_25100:1)
```

### `0x1400024E5` `ADD RBX,R14`

```text
CF = INT_CARRY(RBX, R14)
OF = INT_SCARRY(RBX, R14)
RBX = INT_ADD(RBX, R14)
SF = INT_SLESS(RBX, 0x0:8)
ZF = INT_EQUAL(RBX, 0x0:8)
unique_58300:8 = INT_AND(RBX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400024E8` `CMP RBX,RDI`

```text
unique_7A900:8 = COPY(RDI)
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

### `0x1400024EB` `JNC 0x140002500`

```text
unique_24D00:1 = BOOL_NEGATE(CF)
CBRANCH(ram[0x140002500]:8, unique_24D00:1)
```

### `0x1400024ED` `MOV RDX,RDI`

```text
RDX = COPY(RDI)
```

### `0x1400024F0` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x1400024F3` `CALL R12`

```text
unique_75000:8 = COPY(R12)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400024F6:8)
CALLIND(unique_75000:8)
```

### `0x1400024F6` `TEST EAX,EAX`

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

### `0x1400024F8` `JLE 0x1400024e5`

```text
unique_25D00:1 = INT_NOTEQUAL(OF, SF)
unique_25F00:1 = BOOL_OR(ZF, unique_25D00:1)
CBRANCH(ram[0x1400024E5]:8, unique_25F00:1)
```

### `0x1400024FA` `JMP 0x140002515`

```text
BRANCH(ram[0x140002515]:8)
```

### `0x140002500` `ADD RBX,R14`

```text
CF = INT_CARRY(RBX, R14)
OF = INT_SCARRY(RBX, R14)
RBX = INT_ADD(RBX, R14)
SF = INT_SLESS(RBX, 0x0:8)
ZF = INT_EQUAL(RBX, 0x0:8)
unique_58300:8 = INT_AND(RBX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002503` `CMP RBX,R15`

```text
unique_7A900:8 = COPY(R15)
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

### `0x140002506` `JA 0x140002515`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x140002515]:8, unique_25400:1)
```

### `0x140002508` `MOV RDX,RDI`

```text
RDX = COPY(RDI)
```

### `0x14000250B` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x14000250E` `CALL R12`

```text
unique_75000:8 = COPY(R12)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002511:8)
CALLIND(unique_75000:8)
```

### `0x140002511` `TEST EAX,EAX`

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

### `0x140002513` `JLE 0x140002500`

```text
unique_25D00:1 = INT_NOTEQUAL(OF, SF)
unique_25F00:1 = BOOL_OR(ZF, unique_25D00:1)
CBRANCH(ram[0x140002500]:8, unique_25F00:1)
```

### `0x140002515` `MOV RBP,RSI`

```text
RBP = COPY(RSI)
```

### `0x140002518` `SUB RSI,R14`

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

### `0x14000251B` `CMP RSI,RDI`

```text
unique_7A900:8 = COPY(RDI)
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

### `0x14000251E` `JBE 0x14000252d`

```text
unique_25100:1 = BOOL_OR(CF, ZF)
CBRANCH(ram[0x14000252D]:8, unique_25100:1)
```

### `0x140002520` `MOV RDX,RDI`

```text
RDX = COPY(RDI)
```

### `0x140002523` `MOV RCX,RSI`

```text
RCX = COPY(RSI)
```

### `0x140002526` `CALL R12`

```text
unique_75000:8 = COPY(R12)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002529:8)
CALLIND(unique_75000:8)
```

### `0x140002529` `TEST EAX,EAX`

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

### `0x14000252B` `JG 0x140002515`

```text
unique_26000:1 = BOOL_NEGATE(ZF)
unique_26100:1 = INT_EQUAL(OF, SF)
unique_26300:1 = BOOL_AND(unique_26000:1, unique_26100:1)
CBRANCH(ram[0x140002515]:8, unique_26300:1)
```

### `0x14000252D` `CMP RSI,RBX`

```text
unique_7A900:8 = COPY(RBX)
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

### `0x140002530` `JC 0x14000256a`

```text
CBRANCH(ram[0x14000256A]:8, CF)
```

### `0x140002532` `MOV R8,R14`

```text
R8 = COPY(R14)
```

### `0x140002535` `MOV RDX,RSI`

```text
RDX = COPY(RSI)
```

### `0x140002538` `JZ 0x140002558`

```text
CBRANCH(ram[0x140002558]:8, ZF)
```

### `0x14000253A` `MOV R9,RBX`

```text
R9 = COPY(RBX)
```

### `0x14000253D` `SUB R9,RSI`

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

### `0x140002540` `MOVZX EAX,byte ptr [RDX]`

```text
unique_23B00:1 = LOAD(ram, RDX)
EAX = INT_ZEXT(unique_23B00:1)
RAX = INT_ZEXT(EAX)
```

### `0x140002543` `MOVZX ECX,byte ptr [R9 + RDX*0x1]`

```text
unique_9300:8 = INT_MULT(RDX, 0x1:8)
unique_9500:8 = INT_ADD(R9, unique_9300:8)
unique_23B00:1 = LOAD(ram, unique_9500:8)
ECX = INT_ZEXT(unique_23B00:1)
RCX = INT_ZEXT(ECX)
```

### `0x140002548` `MOV byte ptr [R9 + RDX*0x1],AL`

```text
unique_9300:8 = INT_MULT(RDX, 0x1:8)
unique_9500:8 = INT_ADD(R9, unique_9300:8)
unique_D200:1 = COPY(AL)
STORE(ram, unique_9500:8, unique_D200:1)
```

### `0x14000254C` `MOV byte ptr [RDX],CL`

```text
unique_D200:1 = COPY(CL)
STORE(ram, RDX, unique_D200:1)
```

### `0x14000254E` `LEA RDX,[RDX + 0x1]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x1:8)
RDX = COPY(unique_8F00:8)
```

### `0x140002552` `SUB R8,0x1`

```text
CF = INT_LESS(R8, 0x1:8)
OF = INT_SBORROW(R8, 0x1:8)
R8 = INT_SUB(R8, 0x1:8)
SF = INT_SLESS(R8, 0x0:8)
ZF = INT_EQUAL(R8, 0x0:8)
unique_58300:8 = INT_AND(R8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002556` `JNZ 0x140002540`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140002540]:8, unique_24F00:1)
```

### `0x140002558` `CMP RDI,RSI`

```text
unique_7A900:8 = COPY(RSI)
CF = INT_LESS(RDI, unique_7A900:8)
OF = INT_SBORROW(RDI, unique_7A900:8)
unique_7AB00:8 = INT_SUB(RDI, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000255B` `MOV RAX,RBX`

```text
RAX = COPY(RBX)
```

### `0x14000255E` `CMOVNZ RAX,RDI`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
unique_77200:8 = COPY(RDI)
unique_77300:1 = BOOL_NEGATE(unique_24F00:1)
CBRANCH(ram[0x140002562]:8, unique_77300:1)
RAX = COPY(unique_77200:8)
```

### `0x140002562` `MOV RDI,RAX`

```text
RDI = COPY(RAX)
```

### `0x140002565` `JMP 0x1400024e0`

```text
BRANCH(ram[0x1400024E0]:8)
```

### `0x14000256A` `CMP RDI,RBP`

```text
unique_7A900:8 = COPY(RBP)
CF = INT_LESS(RDI, unique_7A900:8)
OF = INT_SBORROW(RDI, unique_7A900:8)
unique_7AB00:8 = INT_SUB(RDI, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000256D` `JNC 0x140002587`

```text
unique_24D00:1 = BOOL_NEGATE(CF)
CBRANCH(ram[0x140002587]:8, unique_24D00:1)
```

### `0x14000256F` `NOP`

```text
<instruction has no p-code operations>
```

### `0x140002570` `SUB RBP,R14`

```text
CF = INT_LESS(RBP, R14)
OF = INT_SBORROW(RBP, R14)
RBP = INT_SUB(RBP, R14)
SF = INT_SLESS(RBP, 0x0:8)
ZF = INT_EQUAL(RBP, 0x0:8)
unique_58300:8 = INT_AND(RBP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002573` `CMP RBP,RDI`

```text
unique_7A900:8 = COPY(RDI)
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

### `0x140002576` `JBE 0x140002587`

```text
unique_25100:1 = BOOL_OR(CF, ZF)
CBRANCH(ram[0x140002587]:8, unique_25100:1)
```

### `0x140002578` `MOV RDX,RDI`

```text
RDX = COPY(RDI)
```

### `0x14000257B` `MOV RCX,RBP`

```text
RCX = COPY(RBP)
```

### `0x14000257E` `CALL R12`

```text
unique_75000:8 = COPY(R12)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002581:8)
CALLIND(unique_75000:8)
```

### `0x140002581` `TEST EAX,EAX`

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

### `0x140002583` `JZ 0x140002570`

```text
CBRANCH(ram[0x140002570]:8, ZF)
```

### `0x140002585` `JMP 0x14000259c`

```text
BRANCH(ram[0x14000259C]:8)
```

### `0x140002587` `SUB RBP,R14`

```text
CF = INT_LESS(RBP, R14)
OF = INT_SBORROW(RBP, R14)
RBP = INT_SUB(RBP, R14)
SF = INT_SLESS(RBP, 0x0:8)
ZF = INT_EQUAL(RBP, 0x0:8)
unique_58300:8 = INT_AND(RBP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000258A` `CMP RBP,R13`

```text
unique_7A900:8 = COPY(R13)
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

### `0x14000258D` `JBE 0x14000259c`

```text
unique_25100:1 = BOOL_OR(CF, ZF)
CBRANCH(ram[0x14000259C]:8, unique_25100:1)
```

### `0x14000258F` `MOV RDX,RDI`

```text
RDX = COPY(RDI)
```

### `0x140002592` `MOV RCX,RBP`

```text
RCX = COPY(RBP)
```

### `0x140002595` `CALL R12`

```text
unique_75000:8 = COPY(R12)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002598:8)
CALLIND(unique_75000:8)
```

### `0x140002598` `TEST EAX,EAX`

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

### `0x14000259A` `JZ 0x140002587`

```text
CBRANCH(ram[0x140002587]:8, ZF)
```

### `0x14000259C` `MOV RCX,R15`

```text
RCX = COPY(R15)
```

### `0x14000259F` `MOV RAX,RBP`

```text
RAX = COPY(RBP)
```

### `0x1400025A2` `SUB RCX,RBX`

```text
CF = INT_LESS(RCX, RBX)
OF = INT_SBORROW(RCX, RBX)
RCX = INT_SUB(RCX, RBX)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400025A5` `SUB RAX,R13`

```text
CF = INT_LESS(RAX, R13)
OF = INT_SBORROW(RAX, R13)
RAX = INT_SUB(RAX, R13)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400025A8` `CMP RAX,RCX`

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

### `0x1400025AB` `MOV RCX,qword ptr [RSP + 0x20]`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RCX = COPY(unique_23E00:8)
```

### `0x1400025B0` `JL 0x1400025dd`

```text
unique_25A00:1 = INT_NOTEQUAL(OF, SF)
CBRANCH(ram[0x1400025DD]:8, unique_25A00:1)
```

### `0x1400025B2` `CMP R13,RBP`

```text
unique_7A900:8 = COPY(RBP)
CF = INT_LESS(R13, unique_7A900:8)
OF = INT_SBORROW(R13, unique_7A900:8)
unique_7AB00:8 = INT_SUB(R13, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400025B5` `JNC 0x1400025cc`

```text
unique_24D00:1 = BOOL_NEGATE(CF)
CBRANCH(ram[0x1400025CC]:8, unique_24D00:1)
```

### `0x1400025B7` `MOV qword ptr [RSP + RCX*0x8 + 0x30],R13`

```text
unique_9E00:8 = INT_ADD(0x30:8, RSP)
unique_9F00:8 = INT_MULT(RCX, 0x8:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D500:8 = COPY(R13)
STORE(ram, unique_A100:8, unique_D500:8)
```

### `0x1400025BC` `MOV qword ptr [RSP + RCX*0x8 + 0x220],RBP`

```text
unique_A700:8 = INT_ADD(0x220:8, RSP)
unique_A800:8 = INT_MULT(RCX, 0x8:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_D500:8 = COPY(RBP)
STORE(ram, unique_AA00:8, unique_D500:8)
```

### `0x1400025C4` `INC RCX`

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

### `0x1400025C7` `MOV qword ptr [RSP + 0x20],RCX`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x1400025CC` `CMP RBX,R15`

```text
unique_7A900:8 = COPY(R15)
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

### `0x1400025CF` `JNC 0x1400023f3`

```text
unique_24D00:1 = BOOL_NEGATE(CF)
CBRANCH(ram[0x1400023F3]:8, unique_24D00:1)
```

### `0x1400025D5` `MOV R13,RBX`

```text
R13 = COPY(RBX)
```

### `0x1400025D8` `JMP 0x140002370`

```text
BRANCH(ram[0x140002370]:8)
```

### `0x1400025DD` `CMP RBX,R15`

```text
unique_7A900:8 = COPY(R15)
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

### `0x1400025E0` `JNC 0x1400025f7`

```text
unique_24D00:1 = BOOL_NEGATE(CF)
CBRANCH(ram[0x1400025F7]:8, unique_24D00:1)
```

### `0x1400025E2` `MOV qword ptr [RSP + RCX*0x8 + 0x30],RBX`

```text
unique_9E00:8 = INT_ADD(0x30:8, RSP)
unique_9F00:8 = INT_MULT(RCX, 0x8:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_A100:8, unique_D500:8)
```

### `0x1400025E7` `MOV qword ptr [RSP + RCX*0x8 + 0x220],R15`

```text
unique_A700:8 = INT_ADD(0x220:8, RSP)
unique_A800:8 = INT_MULT(RCX, 0x8:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_D500:8 = COPY(R15)
STORE(ram, unique_AA00:8, unique_D500:8)
```

### `0x1400025EF` `INC RCX`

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

### `0x1400025F2` `MOV qword ptr [RSP + 0x20],RCX`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x1400025F7` `CMP R13,RBP`

```text
unique_7A900:8 = COPY(RBP)
CF = INT_LESS(R13, unique_7A900:8)
OF = INT_SBORROW(R13, unique_7A900:8)
unique_7AB00:8 = INT_SUB(R13, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400025FA` `JNC 0x1400023f3`

```text
unique_24D00:1 = BOOL_NEGATE(CF)
CBRANCH(ram[0x1400023F3]:8, unique_24D00:1)
```

### `0x140002600` `MOV R15,RBP`

```text
R15 = COPY(RBP)
```

### `0x140002603` `JMP 0x140002370`

```text
BRANCH(ram[0x140002370]:8)
```

### `0x140002608` `MOV RSI,qword ptr [RSP + 0x430]`

```text
unique_A600:8 = INT_ADD(0x430:8, RSP)
unique_23E00:8 = LOAD(ram, unique_A600:8)
RSI = COPY(unique_23E00:8)
```

### `0x140002610` `MOV RBP,qword ptr [RSP + 0x438]`

```text
unique_A600:8 = INT_ADD(0x438:8, RSP)
unique_23E00:8 = LOAD(ram, unique_A600:8)
RBP = COPY(unique_23E00:8)
```

### `0x140002618` `MOV RBX,qword ptr [RSP + 0x440]`

```text
unique_A600:8 = INT_ADD(0x440:8, RSP)
unique_23E00:8 = LOAD(ram, unique_A600:8)
RBX = COPY(unique_23E00:8)
```

### `0x140002620` `MOV RDI,qword ptr [RSP + 0x428]`

```text
unique_A600:8 = INT_ADD(0x428:8, RSP)
unique_23E00:8 = LOAD(ram, unique_A600:8)
RDI = COPY(unique_23E00:8)
```

### `0x140002628` `MOV RCX,qword ptr [RSP + 0x410]`

```text
unique_A600:8 = INT_ADD(0x410:8, RSP)
unique_23E00:8 = LOAD(ram, unique_A600:8)
RCX = COPY(unique_23E00:8)
```

### `0x140002630` `XOR RCX,RSP`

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

### `0x140002633` `CALL 0x14000d790`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002638:8)
CALL(ram[0x14000D790]:8)
```

### `0x140002638` `ADD RSP,0x448`

```text
CF = INT_CARRY(RSP, 0x448:8)
OF = INT_SCARRY(RSP, 0x448:8)
RSP = INT_ADD(RSP, 0x448:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000263F` `POP R15`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R15 = COPY(unique_A7200:8)
```

### `0x140002641` `POP R14`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R14 = COPY(unique_A7200:8)
```

### `0x140002643` `POP R13`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R13 = COPY(unique_A7200:8)
```

### `0x140002645` `POP R12`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R12 = COPY(unique_A7200:8)
```

### `0x140002647` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_4` | `PdbFunctionType_4232` |
| Parameter `param_1` | `PdbVoidPointer` |
| Parameter `param_2`<br>Parameter `param_3` | [`uint8`](types/uint8.md) |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_1400022B0/FUN_1400022B0.h"
#include "types/builtins.h"
#include "functions/FUN_140002A3C/FUN_140002A3C.h"
#include "functions/FUN_140002BBC/FUN_140002BBC.h"
#include "functions/FUN_140002BE0/FUN_140002BE0.h"
#include "functions/FUN_140006AA0/FUN_140006AA0.h"
#include "functions/FUN_14000D790/FUN_14000D790.h"
#include "globals/data/_global/default.h"


/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */

void_t __cdecl qsort(void_t* param_1, uint8 param_2, uint8 param_3, ::PdbFunctionType_4219 param_4)

{
  int4 iVar1;
  int4* piVar2;
  undefined1 *pxVar3;
  int8 iVar4;
  undefined1 *pxVar5;
  undefined1 *pxVar6;
  undefined1 *pxVar7;
  uint8 uVar8;
  undefined1 *pxVar9;
  undefined1 xVar10;
  undefined1 axStack_468 [32];
  int8 local_448;
  undefined8 local_438 [62];
  undefined8 local_248 [62];
  uint8 local_58;

  local_58 = recode_global___security_cookie ^ reinterpret_cast<uint8>(axStack_468);
  if ((((param_1 == 0) && (param_2 != 0)) || (param_3 == 0)) || (param_4 == 0)) {
    piVar2 = _errno();
    *piVar2 = 0x16;
    _invalid_parameter_noinfo();
  }
  else {
    guard::check_icall((uint8)param_4);
    memset();
    memset();
    if (1 < param_2) {
      local_448 = 0;
      pxVar9 = (undefined1 *)((param_2 - 1) * param_3 + (int8)param_1);
code_r0x000140002370:
      uVar8 = (uint8)((int8)pxVar9 - (int8)param_1) / param_3 + 1;
      if (8 < uVar8) {
        iVar4 = (uVar8 >> 1) * param_3;
        pxVar3 = (undefined1 *)((int8)param_1 + iVar4);
        iVar1 = (*param_4)(param_1,pxVar3);
        if (0 < iVar1) {
          pxVar5 = pxVar3;
          uVar8 = param_3;
          if (param_1 != pxVar3) {
            do {
              xVar10 = pxVar5[-iVar4];
              pxVar5[-iVar4] = *pxVar5;
              *pxVar5 = xVar10;
              uVar8 = uVar8 - 1;
              pxVar5 = pxVar5 + 1;
            } while (uVar8 != 0);
          }
        }
        iVar1 = (*param_4)(param_1,pxVar9);
        if ((0 < iVar1) && (param_1 != pxVar9)) {
          pxVar5 = pxVar9;
          uVar8 = param_3;
          do {
            xVar10 = pxVar5[(int8)param_1 - (int8)pxVar9];
            pxVar5[(int8)param_1 - (int8)pxVar9] = *pxVar5;
            *pxVar5 = xVar10;
            pxVar5 = pxVar5 + 1;
            uVar8 = uVar8 - 1;
          } while (uVar8 != 0);
        }
        iVar1 = (*param_4)(pxVar3,pxVar9);
        if ((0 < iVar1) && (pxVar3 != pxVar9)) {
          pxVar5 = pxVar9;
          uVar8 = param_3;
          do {
            xVar10 = pxVar5[(int8)pxVar3 - (int8)pxVar9];
            pxVar5[(int8)pxVar3 - (int8)pxVar9] = *pxVar5;
            *pxVar5 = xVar10;
            pxVar5 = pxVar5 + 1;
            uVar8 = uVar8 - 1;
          } while (uVar8 != 0);
        }
        pxVar5 = static_cast<undefined1 *>(param_1);
        pxVar7 = pxVar9;
        do {
          if (pxVar5 < pxVar3) {
            do {
              pxVar5 = pxVar5 + param_3;
              if (pxVar3 <= pxVar5) goto code_r0x000140002500;
              iVar1 = (*param_4)(pxVar5,pxVar3);
            } while (iVar1 < 1);
          }
          else {
code_r0x000140002500:
            do {
              pxVar5 = pxVar5 + param_3;
              if (pxVar9 < pxVar5) break;
              iVar1 = (*param_4)(pxVar5,pxVar3);
            } while (iVar1 < 1);
          }
          do {
            pxVar6 = pxVar7;
            pxVar7 = pxVar6 + -param_3;
            if (pxVar7 <= pxVar3) break;
            iVar1 = (*param_4)(pxVar7,pxVar3);
          } while (0 < iVar1);
          if (pxVar7 < pxVar5) goto code_r0x00014000256a;
          if (pxVar7 != pxVar5) {
            pxVar6 = pxVar7;
            uVar8 = param_3;
            do {
              xVar10 = pxVar6[(int8)pxVar5 - (int8)pxVar7];
              pxVar6[(int8)pxVar5 - (int8)pxVar7] = *pxVar6;
              *pxVar6 = xVar10;
              pxVar6 = pxVar6 + 1;
              uVar8 = uVar8 - 1;
            } while (uVar8 != 0);
          }
          pxVar6 = pxVar5;
          if (pxVar3 != pxVar7) {
            pxVar6 = pxVar3;
          }
          pxVar3 = pxVar6;
        } while( true );
      }
      pxVar5 = static_cast<undefined1 *>(param_1);
      pxVar3 = static_cast<undefined1 *>(param_1);
      if (param_1 < pxVar9) {
        do {
          while( true ) {
            pxVar7 = pxVar5;
            pxVar3 = pxVar3 + param_3;
            if (pxVar9 < pxVar3) break;
            iVar1 = (*param_4)(pxVar3,pxVar7);
            pxVar5 = pxVar3;
            if (iVar1 < 1) {
              pxVar5 = pxVar7;
            }
          }
          if (pxVar7 != pxVar9) {
            pxVar3 = pxVar9;
            uVar8 = param_3;
            do {
              xVar10 = pxVar3[(int8)pxVar7 - (int8)pxVar9];
              pxVar3[(int8)pxVar7 - (int8)pxVar9] = *pxVar3;
              *pxVar3 = xVar10;
              pxVar3 = pxVar3 + 1;
              uVar8 = uVar8 - 1;
            } while (uVar8 != 0);
          }
          pxVar9 = pxVar9 + -param_3;
          pxVar5 = static_cast<undefined1 *>(param_1);
          pxVar3 = static_cast<undefined1 *>(param_1);
        } while (param_1 < pxVar9);
      }
      goto code_r0x0001400023f3;
    }
  }
  return;
code_r0x00014000256a:
  if (pxVar3 < pxVar6) {
    do {
      pxVar6 = pxVar6 + -param_3;
      if (pxVar6 <= pxVar3) goto code_r0x000140002587;
      iVar1 = (*param_4)(pxVar6,pxVar3);
    } while (iVar1 == 0);
  }
  else {
code_r0x000140002587:
    do {
      pxVar6 = pxVar6 + -param_3;
      if (pxVar6 <= param_1) break;
      iVar1 = (*param_4)(pxVar6,pxVar3);
    } while (iVar1 == 0);
  }
  if ((int8)pxVar6 - (int8)param_1 < (int8)pxVar9 - (int8)pxVar5) {
    if (pxVar5 < pxVar9) {
      local_438[local_448] = reinterpret_cast<undefined8>(pxVar5);
      local_248[local_448] = reinterpret_cast<undefined8>(pxVar9);
      local_448 = local_448 + 1;
    }
    if (param_1 < pxVar6) {
      pxVar9 = pxVar6;
      goto code_r0x000140002370;
    }
  }
  else {
    if (param_1 < pxVar6) {
      local_438[local_448] = reinterpret_cast<undefined8>(param_1);
      local_248[local_448] = reinterpret_cast<undefined8>(pxVar6);
      local_448 = local_448 + 1;
    }
    if (pxVar5 < pxVar9) {
      param_1 = pxVar5;
      goto code_r0x000140002370;
    }
  }
code_r0x0001400023f3:
  local_448 = local_448 + -1;
  if (local_448 < 0) {
    return;
  }
  param_1 = (undefined1 *)local_438[local_448];
  pxVar9 = (undefined1 *)local_248[local_448];
  goto code_r0x000140002370;
}
```
