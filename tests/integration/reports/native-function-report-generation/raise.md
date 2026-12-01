# Function `raise` at `0x14000348C`

## Function information

- **Entry address:** `0x14000348C`
- **Name:** `raise`
- **Namespace:** `Global`
- **Signature:** `int4 __cdecl raise(int4 param_1)`
- **Body ranges:** `0x14000348C-0x1400036E5`
- **Body address count:** `602`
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

- [_invalid_parameter_noinfo.md](_invalid_parameter_noinfo.md) — `_invalid_parameter_noinfo` at `0x140002A3C`
- [_errno.md](_errno.md) — `_errno` at `0x140002BBC`
- [acrt__getptd.md](acrt__getptd.md) — `getptd` at `0x140002F28`
- [acrt__getptd_noexit.md](acrt__getptd_noexit.md) — `getptd_noexit` at `0x140002F88`
- [_exit.md](_exit.md) — `_exit` at `0x140003408`
- [acrt__lock.md](acrt__lock.md) — `lock` at `0x140003B74`
- [acrt__unlock.md](acrt__unlock.md) — `unlock` at `0x140003B90`
- [guard__dispatch_icall.md](guard__dispatch_icall.md) — `dispatch_icall` at `0x14000D730`

### Calling functions

- [abort.md](abort.md) — `abort` at `0x140002C58`

</details>

## Low p-code

- **Original instructions:** `173`
- **P-code instructions (operations):** `886`

<details>
<summary>Expand low p-code</summary>

### `0x14000348C` `MOV qword ptr [RSP + 0x18],RBX`

```text
unique_9D00:8 = INT_ADD(0x18:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140003491` `MOV qword ptr [RSP + 0x20],RSI`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140003496` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140003497` `PUSH R12`

```text
unique_4F900:8 = COPY(R12)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140003499` `PUSH R13`

```text
unique_4F900:8 = COPY(R13)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000349B` `PUSH R14`

```text
unique_4F900:8 = COPY(R14)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000349D` `PUSH R15`

```text
unique_4F900:8 = COPY(R15)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000349F` `SUB RSP,0x40`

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

### `0x1400034A3` `MOV EBX,ECX`

```text
EBX = COPY(ECX)
RBX = INT_ZEXT(EBX)
```

### `0x1400034A5` `XOR R15D,R15D`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R15D = INT_XOR(R15D, R15D)
R15 = INT_ZEXT(R15D)
SF = INT_SLESS(R15D, 0x0:4)
ZF = INT_EQUAL(R15D, 0x0:4)
unique_58300:4 = INT_AND(R15D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400034A8` `AND dword ptr [RSP + 0x78],R15D`

```text
unique_9D00:8 = INT_ADD(0x78:8, RSP)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D400:4 = LOAD(ram, unique_9D00:8)
unique_D400:4 = INT_AND(unique_D400:4, R15D)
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

### `0x1400034AD` `MOV R14B,0x1`

```text
R14B = COPY(0x1:1)
```

### `0x1400034B0` `MOV byte ptr [RSP + 0x70],R14B`

```text
unique_9D00:8 = INT_ADD(0x70:8, RSP)
unique_D200:1 = COPY(R14B)
STORE(ram, unique_9D00:8, unique_D200:1)
```

### `0x1400034B5` `MOV EDX,ECX`

```text
EDX = COPY(ECX)
RDX = INT_ZEXT(EDX)
```

### `0x1400034B7` `SUB EDX,0x2`

```text
CF = INT_LESS(EDX, 0x2:4)
OF = INT_SBORROW(EDX, 0x2:4)
EDX = INT_SUB(EDX, 0x2:4)
RDX = INT_ZEXT(EDX)
SF = INT_SLESS(EDX, 0x0:4)
ZF = INT_EQUAL(EDX, 0x0:4)
unique_58300:4 = INT_AND(EDX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400034BA` `JZ 0x1400034e3`

```text
CBRANCH(ram[0x1400034E3]:8, ZF)
```

### `0x1400034BC` `SUB EDX,0x2`

```text
CF = INT_LESS(EDX, 0x2:4)
OF = INT_SBORROW(EDX, 0x2:4)
EDX = INT_SUB(EDX, 0x2:4)
RDX = INT_ZEXT(EDX)
SF = INT_SLESS(EDX, 0x0:4)
ZF = INT_EQUAL(EDX, 0x0:4)
unique_58300:4 = INT_AND(EDX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400034BF` `JZ 0x140003513`

```text
CBRANCH(ram[0x140003513]:8, ZF)
```

### `0x1400034C1` `SUB EDX,0x2`

```text
CF = INT_LESS(EDX, 0x2:4)
OF = INT_SBORROW(EDX, 0x2:4)
EDX = INT_SUB(EDX, 0x2:4)
RDX = INT_ZEXT(EDX)
SF = INT_SLESS(EDX, 0x0:4)
ZF = INT_EQUAL(EDX, 0x0:4)
unique_58300:4 = INT_AND(EDX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400034C4` `JZ 0x1400034e3`

```text
CBRANCH(ram[0x1400034E3]:8, ZF)
```

### `0x1400034C6` `SUB EDX,0x2`

```text
CF = INT_LESS(EDX, 0x2:4)
OF = INT_SBORROW(EDX, 0x2:4)
EDX = INT_SUB(EDX, 0x2:4)
RDX = INT_ZEXT(EDX)
SF = INT_SLESS(EDX, 0x0:4)
ZF = INT_EQUAL(EDX, 0x0:4)
unique_58300:4 = INT_AND(EDX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400034C9` `JZ 0x140003513`

```text
CBRANCH(ram[0x140003513]:8, ZF)
```

### `0x1400034CB` `SUB EDX,0x3`

```text
CF = INT_LESS(EDX, 0x3:4)
OF = INT_SBORROW(EDX, 0x3:4)
EDX = INT_SUB(EDX, 0x3:4)
RDX = INT_ZEXT(EDX)
SF = INT_SLESS(EDX, 0x0:4)
ZF = INT_EQUAL(EDX, 0x0:4)
unique_58300:4 = INT_AND(EDX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400034CE` `JZ 0x140003513`

```text
CBRANCH(ram[0x140003513]:8, ZF)
```

### `0x1400034D0` `SUB EDX,0x4`

```text
CF = INT_LESS(EDX, 0x4:4)
OF = INT_SBORROW(EDX, 0x4:4)
EDX = INT_SUB(EDX, 0x4:4)
RDX = INT_ZEXT(EDX)
SF = INT_SLESS(EDX, 0x0:4)
ZF = INT_EQUAL(EDX, 0x0:4)
unique_58300:4 = INT_AND(EDX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400034D3` `JZ 0x1400034e3`

```text
CBRANCH(ram[0x1400034E3]:8, ZF)
```

### `0x1400034D5` `SUB EDX,0x6`

```text
CF = INT_LESS(EDX, 0x6:4)
OF = INT_SBORROW(EDX, 0x6:4)
EDX = INT_SUB(EDX, 0x6:4)
RDX = INT_ZEXT(EDX)
SF = INT_SLESS(EDX, 0x0:4)
ZF = INT_EQUAL(EDX, 0x0:4)
unique_58300:4 = INT_AND(EDX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400034D8` `JZ 0x1400034e3`

```text
CBRANCH(ram[0x1400034E3]:8, ZF)
```

### `0x1400034DA` `CMP EDX,0x1`

```text
unique_78B00:4 = COPY(EDX)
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

### `0x1400034DD` `JNZ 0x140003565`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140003565]:8, unique_24F00:1)
```

### `0x1400034E3` `SUB ECX,0x2`

```text
CF = INT_LESS(ECX, 0x2:4)
OF = INT_SBORROW(ECX, 0x2:4)
ECX = INT_SUB(ECX, 0x2:4)
RCX = INT_ZEXT(ECX)
SF = INT_SLESS(ECX, 0x0:4)
ZF = INT_EQUAL(ECX, 0x0:4)
unique_58300:4 = INT_AND(ECX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400034E6` `JZ 0x1400035a0`

```text
CBRANCH(ram[0x1400035A0]:8, ZF)
```

### `0x1400034EC` `SUB ECX,0x4`

```text
CF = INT_LESS(ECX, 0x4:4)
OF = INT_SBORROW(ECX, 0x4:4)
ECX = INT_SUB(ECX, 0x4:4)
RCX = INT_ZEXT(ECX)
SF = INT_SLESS(ECX, 0x0:4)
ZF = INT_EQUAL(ECX, 0x0:4)
unique_58300:4 = INT_AND(ECX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400034EF` `JZ 0x140003585`

```text
CBRANCH(ram[0x140003585]:8, ZF)
```

### `0x1400034F5` `SUB ECX,0x9`

```text
CF = INT_LESS(ECX, 0x9:4)
OF = INT_SBORROW(ECX, 0x9:4)
ECX = INT_SUB(ECX, 0x9:4)
RCX = INT_ZEXT(ECX)
SF = INT_SLESS(ECX, 0x0:4)
ZF = INT_EQUAL(ECX, 0x0:4)
unique_58300:4 = INT_AND(ECX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400034F8` `JZ 0x140003597`

```text
CBRANCH(ram[0x140003597]:8, ZF)
```

### `0x1400034FE` `SUB ECX,0x6`

```text
CF = INT_LESS(ECX, 0x6:4)
OF = INT_SBORROW(ECX, 0x6:4)
ECX = INT_SUB(ECX, 0x6:4)
RCX = INT_ZEXT(ECX)
SF = INT_SLESS(ECX, 0x0:4)
ZF = INT_EQUAL(ECX, 0x0:4)
unique_58300:4 = INT_AND(ECX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140003501` `JZ 0x14000358e`

```text
CBRANCH(ram[0x14000358E]:8, ZF)
```

### `0x140003507` `CMP ECX,0x1`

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

### `0x14000350A` `JZ 0x140003585`

```text
CBRANCH(ram[0x140003585]:8, ZF)
```

### `0x14000350C` `XOR EDI,EDI`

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

### `0x14000350E` `JMP 0x1400035a7`

```text
BRANCH(ram[0x1400035A7]:8)
```

### `0x140003513` `CALL 0x140002f88`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140003518:8)
CALL(ram[0x140002F88]:8)
```

### `0x140003518` `MOV R15,RAX`

```text
R15 = COPY(RAX)
```

### `0x14000351B` `TEST RAX,RAX`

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

### `0x14000351E` `JNZ 0x14000353d`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000353D]:8, unique_24F00:1)
```

### `0x140003520` `OR EAX,0xffffffff`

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

### `0x140003523` `LEA R11,[RSP + 0x40]`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
R11 = COPY(unique_9D00:8)
```

### `0x140003528` `MOV RBX,qword ptr [R11 + 0x40]`

```text
unique_8F00:8 = INT_ADD(R11, 0x40:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RBX = COPY(unique_23E00:8)
```

### `0x14000352C` `MOV RSI,qword ptr [R11 + 0x48]`

```text
unique_8F00:8 = INT_ADD(R11, 0x48:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RSI = COPY(unique_23E00:8)
```

### `0x140003530` `MOV RSP,R11`

```text
RSP = COPY(R11)
```

### `0x140003533` `POP R15`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R15 = COPY(unique_A7200:8)
```

### `0x140003535` `POP R14`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R14 = COPY(unique_A7200:8)
```

### `0x140003537` `POP R13`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R13 = COPY(unique_A7200:8)
```

### `0x140003539` `POP R12`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R12 = COPY(unique_A7200:8)
```

### `0x14000353B` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x14000353C` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x14000353D` `MOV RAX,qword ptr [RAX]`

```text
unique_23E00:8 = LOAD(ram, RAX)
RAX = COPY(unique_23E00:8)
```

### `0x140003540` `MOV RCX,qword ptr [0x14000f480]`

```text
RCX = COPY(ram[0x14000F480]:8)
```

### `0x140003547` `SHL RCX,0x4`

```text
unique_C7500:4 = INT_AND(0x4:4, 0x3F:4)
unique_C7600:8 = COPY(RCX)
RCX = INT_LEFT(RCX, unique_C7500:4)
unique_5B100:1 = INT_EQUAL(unique_C7500:4, 0x0:4)
unique_5B200:4 = INT_SUB(unique_C7500:4, 0x1:4)
unique_5B300:8 = INT_LEFT(unique_C7600:8, unique_5B200:4)
unique_5B400:1 = INT_SLESS(unique_5B300:8, 0x0:8)
unique_0:1 = COPY(unique_5B100:1)
unique_100:1 = INT_MULT(unique_0:1, CF)
unique_200:1 = BOOL_NEGATE(unique_5B100:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5B400:1)
CF = INT_OR(unique_100:1, unique_400:1)
unique_5B500:1 = INT_EQUAL(unique_C7500:4, 0x1:4)
unique_5B600:1 = INT_SLESS(RCX, 0x0:8)
unique_5B700:1 = INT_XOR(CF, unique_5B600:1)
unique_0:1 = COPY(unique_5B500:1)
unique_100:1 = INT_MULT(unique_0:1, unique_5B700:1)
unique_200:1 = BOOL_NEGATE(unique_5B500:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, OF)
OF = INT_OR(unique_100:1, unique_400:1)
unique_58800:1 = INT_NOTEQUAL(unique_C7500:4, 0x0:4)
unique_58A00:1 = INT_SLESS(RCX, 0x0:8)
unique_58B00:1 = BOOL_NEGATE(unique_58800:1)
unique_58C00:1 = INT_AND(unique_58B00:1, SF)
unique_58D00:1 = INT_AND(unique_58800:1, unique_58A00:1)
SF = INT_OR(unique_58C00:1, unique_58D00:1)
unique_59000:1 = INT_EQUAL(RCX, 0x0:8)
unique_59100:1 = BOOL_NEGATE(unique_58800:1)
unique_59200:1 = INT_AND(unique_59100:1, ZF)
unique_59300:1 = INT_AND(unique_58800:1, unique_59000:1)
ZF = INT_OR(unique_59200:1, unique_59300:1)
unique_59500:8 = INT_AND(RCX, 0xFF:8)
unique_59600:1 = POPCOUNT(unique_59500:8)
unique_59700:1 = INT_AND(unique_59600:1, 0x1:1)
unique_59900:1 = INT_EQUAL(unique_59700:1, 0x0:1)
unique_59A00:1 = BOOL_NEGATE(unique_58800:1)
unique_59B00:1 = INT_AND(unique_59A00:1, PF)
unique_59C00:1 = INT_AND(unique_58800:1, unique_59900:1)
PF = INT_OR(unique_59B00:1, unique_59C00:1)
```

### `0x14000354B` `ADD RCX,RAX`

```text
CF = INT_CARRY(RCX, RAX)
OF = INT_SCARRY(RCX, RAX)
RCX = INT_ADD(RCX, RAX)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000354E` `JMP 0x140003559`

```text
BRANCH(ram[0x140003559]:8)
```

### `0x140003550` `CMP dword ptr [RAX + 0x4],EBX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x4:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
unique_79700:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_79700:4, EBX)
OF = INT_SBORROW(unique_79700:4, EBX)
unique_79900:4 = INT_SUB(unique_79700:4, EBX)
SF = INT_SLESS(unique_79900:4, 0x0:4)
ZF = INT_EQUAL(unique_79900:4, 0x0:4)
unique_58300:4 = INT_AND(unique_79900:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140003553` `JZ 0x140003560`

```text
CBRANCH(ram[0x140003560]:8, ZF)
```

### `0x140003555` `ADD RAX,0x10`

```text
CF = INT_CARRY(RAX, 0x10:8)
OF = INT_SCARRY(RAX, 0x10:8)
RAX = INT_ADD(RAX, 0x10:8)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140003559` `CMP RAX,RCX`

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

### `0x14000355C` `JNZ 0x140003550`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140003550]:8, unique_24F00:1)
```

### `0x14000355E` `XOR EAX,EAX`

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

### `0x140003560` `TEST RAX,RAX`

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

### `0x140003563` `JNZ 0x140003577`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140003577]:8, unique_24F00:1)
```

### `0x140003565` `CALL 0x140002bbc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000356A:8)
CALL(ram[0x140002BBC]:8)
```

### `0x14000356A` `MOV dword ptr [RAX],0x16`

```text
unique_D400:4 = COPY(0x16:4)
STORE(ram, RAX, unique_D400:4)
```

### `0x140003570` `CALL 0x140002a3c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140003575:8)
CALL(ram[0x140002A3C]:8)
```

### `0x140003575` `JMP 0x140003520`

```text
BRANCH(ram[0x140003520]:8)
```

### `0x140003577` `LEA RDI,[RAX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x8:8)
RDI = COPY(unique_8F00:8)
```

### `0x14000357B` `XOR R14B,R14B`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R14B = INT_XOR(R14B, R14B)
SF = INT_SLESS(R14B, 0x0:1)
ZF = INT_EQUAL(R14B, 0x0:1)
unique_58300:1 = INT_AND(R14B, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000357E` `MOV byte ptr [RSP + 0x70],R14B`

```text
unique_9D00:8 = INT_ADD(0x70:8, RSP)
unique_D200:1 = COPY(R14B)
STORE(ram, unique_9D00:8, unique_D200:1)
```

### `0x140003583` `JMP 0x1400035a7`

```text
BRANCH(ram[0x1400035A7]:8)
```

### `0x140003585` `LEA RDI,[0x140019b28]`

```text
RDI = COPY(0x140019B28:8)
```

### `0x14000358C` `JMP 0x1400035a7`

```text
BRANCH(ram[0x1400035A7]:8)
```

### `0x14000358E` `LEA RDI,[0x140019b20]`

```text
RDI = COPY(0x140019B20:8)
```

### `0x140003595` `JMP 0x1400035a7`

```text
BRANCH(ram[0x1400035A7]:8)
```

### `0x140003597` `LEA RDI,[0x140019b30]`

```text
RDI = COPY(0x140019B30:8)
```

### `0x14000359E` `JMP 0x1400035a7`

```text
BRANCH(ram[0x1400035A7]:8)
```

### `0x1400035A0` `LEA RDI,[0x140019b18]`

```text
RDI = COPY(0x140019B18:8)
```

### `0x1400035A7` `XOR R13D,R13D`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R13D = INT_XOR(R13D, R13D)
R13 = INT_ZEXT(R13D)
SF = INT_SLESS(R13D, 0x0:4)
ZF = INT_EQUAL(R13D, 0x0:4)
unique_58300:4 = INT_AND(R13D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400035AA` `TEST R14B,R14B`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D2F00:1 = INT_AND(R14B, R14B)
SF = INT_SLESS(unique_D2F00:1, 0x0:1)
ZF = INT_EQUAL(unique_D2F00:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2F00:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400035AD` `JZ 0x1400035b9`

```text
CBRANCH(ram[0x1400035B9]:8, ZF)
```

### `0x1400035AF` `LEA ECX,[R13 + 0x3]`

```text
unique_8F00:8 = INT_ADD(R13, 0x3:8)
ECX = SUBPIECE(unique_8F00:8, 0x0:4)
RCX = INT_ZEXT(ECX)
```

### `0x1400035B3` `CALL 0x140003b74`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400035B8:8)
CALL(ram[0x140003B74]:8)
```

### `0x1400035B8` `NOP`

```text
<instruction has no p-code operations>
```

### `0x1400035B9` `MOV RSI,qword ptr [RDI]`

```text
unique_23E00:8 = LOAD(ram, RDI)
RSI = COPY(unique_23E00:8)
```

### `0x1400035BC` `TEST R14B,R14B`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D2F00:1 = INT_AND(R14B, R14B)
SF = INT_SLESS(unique_D2F00:1, 0x0:1)
ZF = INT_EQUAL(unique_D2F00:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2F00:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400035BF` `JZ 0x1400035d3`

```text
CBRANCH(ram[0x1400035D3]:8, ZF)
```

### `0x1400035C1` `MOV RAX,qword ptr [0x1400197e0]`

```text
RAX = COPY(ram[0x1400197E0]:8)
```

### `0x1400035C8` `MOV ECX,EAX`

```text
ECX = COPY(EAX)
RCX = INT_ZEXT(ECX)
```

### `0x1400035CA` `AND ECX,0x3f`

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

### `0x1400035CD` `XOR RSI,RAX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
RSI = INT_XOR(RSI, RAX)
SF = INT_SLESS(RSI, 0x0:8)
ZF = INT_EQUAL(RSI, 0x0:8)
unique_58300:8 = INT_AND(RSI, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400035D0` `ROR RSI,CL`

```text
unique_BFA00:1 = INT_AND(CL, 0x3F:1)
unique_BFB00:8 = INT_RIGHT(RSI, unique_BFA00:1)
unique_BFC00:1 = INT_SUB(0x40:1, unique_BFA00:1)
unique_BFD00:8 = INT_LEFT(RSI, unique_BFC00:1)
RSI = INT_OR(unique_BFB00:8, unique_BFD00:8)
unique_5AB00:1 = INT_EQUAL(unique_BFA00:1, 0x0:1)
unique_5AC00:1 = INT_SLESS(RSI, 0x0:8)
unique_0:1 = COPY(unique_5AB00:1)
unique_100:1 = INT_MULT(unique_0:1, CF)
unique_200:1 = BOOL_NEGATE(unique_5AB00:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5AC00:1)
CF = INT_OR(unique_100:1, unique_400:1)
unique_5AD00:1 = INT_EQUAL(unique_BFA00:1, 0x1:1)
unique_5AE00:8 = INT_LEFT(RSI, 0x1:4)
unique_5AF00:1 = INT_SLESS(unique_5AE00:8, 0x0:8)
unique_5B000:1 = INT_XOR(CF, unique_5AF00:1)
unique_0:1 = COPY(unique_5AD00:1)
unique_100:1 = INT_MULT(unique_0:1, unique_5B000:1)
unique_200:1 = BOOL_NEGATE(unique_5AD00:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, OF)
OF = INT_OR(unique_100:1, unique_400:1)
```

### `0x1400035D3` `CMP RSI,0x1`

```text
unique_78E00:8 = COPY(RSI)
CF = INT_LESS(unique_78E00:8, 0x1:8)
OF = INT_SBORROW(unique_78E00:8, 0x1:8)
unique_79000:8 = INT_SUB(unique_78E00:8, 0x1:8)
SF = INT_SLESS(unique_79000:8, 0x0:8)
ZF = INT_EQUAL(unique_79000:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79000:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400035D7` `JZ 0x140003668`

```text
CBRANCH(ram[0x140003668]:8, ZF)
```

### `0x1400035DD` `TEST RSI,RSI`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RSI, RSI)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400035E0` `JZ 0x1400036cf`

```text
CBRANCH(ram[0x1400036CF]:8, ZF)
```

### `0x1400035E6` `MOV R12D,0x910`

```text
R12 = COPY(0x910:8)
```

### `0x1400035EC` `CMP EBX,0xb`

```text
unique_78B00:4 = COPY(EBX)
CF = INT_LESS(unique_78B00:4, 0xB:4)
OF = INT_SBORROW(unique_78B00:4, 0xB:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0xB:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400035EF` `JA 0x140003626`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x140003626]:8, unique_25400:1)
```

### `0x1400035F1` `BT R12D,EBX`

```text
unique_68D00:4 = INT_AND(EBX, 0x1F:4)
unique_68E00:4 = INT_RIGHT(R12D, unique_68D00:4)
unique_68F00:4 = INT_AND(unique_68E00:4, 0x1:4)
CF = INT_NOTEQUAL(unique_68F00:4, 0x0:4)
```

### `0x1400035F5` `JNC 0x140003626`

```text
unique_24D00:1 = BOOL_NEGATE(CF)
CBRANCH(ram[0x140003626]:8, unique_24D00:1)
```

### `0x1400035F7` `MOV R13,qword ptr [R15 + 0x8]`

```text
unique_8F00:8 = INT_ADD(R15, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
R13 = COPY(unique_23E00:8)
```

### `0x1400035FB` `MOV qword ptr [RSP + 0x30],R13`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D500:8 = COPY(R13)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140003600` `AND qword ptr [R15 + 0x8],0x0`

```text
unique_8F00:8 = INT_ADD(R15, 0x8:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D500:8 = LOAD(ram, unique_8F00:8)
unique_D500:8 = INT_AND(unique_D500:8, 0x0:8)
STORE(ram, unique_8F00:8, unique_D500:8)
unique_D500:8 = LOAD(ram, unique_8F00:8)
SF = INT_SLESS(unique_D500:8, 0x0:8)
unique_D500:8 = LOAD(ram, unique_8F00:8)
ZF = INT_EQUAL(unique_D500:8, 0x0:8)
unique_D500:8 = LOAD(ram, unique_8F00:8)
unique_58300:8 = INT_AND(unique_D500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140003605` `CMP EBX,0x8`

```text
unique_78B00:4 = COPY(EBX)
CF = INT_LESS(unique_78B00:4, 0x8:4)
OF = INT_SBORROW(unique_78B00:4, 0x8:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x8:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140003608` `JNZ 0x14000365c`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000365C]:8, unique_24F00:1)
```

### `0x14000360A` `CALL 0x140002f28`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000360F:8)
CALL(ram[0x140002F28]:8)
```

### `0x14000360F` `MOV EAX,dword ptr [RAX + 0x10]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x10:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140003612` `MOV dword ptr [RSP + 0x78],EAX`

```text
unique_9D00:8 = INT_ADD(0x78:8, RSP)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140003616` `MOV dword ptr [RSP + 0x20],EAX`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x14000361A` `CALL 0x140002f28`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000361F:8)
CALL(ram[0x140002F28]:8)
```

### `0x14000361F` `MOV dword ptr [RAX + 0x10],0x8c`

```text
unique_8F00:8 = INT_ADD(RAX, 0x10:8)
unique_D400:4 = COPY(0x8C:4)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x140003626` `CMP EBX,0x8`

```text
unique_78B00:4 = COPY(EBX)
CF = INT_LESS(unique_78B00:4, 0x8:4)
OF = INT_SBORROW(unique_78B00:4, 0x8:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x8:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140003629` `JNZ 0x14000365c`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000365C]:8, unique_24F00:1)
```

### `0x14000362B` `MOV RAX,qword ptr [0x14000f488]`

```text
RAX = COPY(ram[0x14000F488]:8)
```

### `0x140003632` `SHL RAX,0x4`

```text
unique_C7500:4 = INT_AND(0x4:4, 0x3F:4)
unique_C7600:8 = COPY(RAX)
RAX = INT_LEFT(RAX, unique_C7500:4)
unique_5B100:1 = INT_EQUAL(unique_C7500:4, 0x0:4)
unique_5B200:4 = INT_SUB(unique_C7500:4, 0x1:4)
unique_5B300:8 = INT_LEFT(unique_C7600:8, unique_5B200:4)
unique_5B400:1 = INT_SLESS(unique_5B300:8, 0x0:8)
unique_0:1 = COPY(unique_5B100:1)
unique_100:1 = INT_MULT(unique_0:1, CF)
unique_200:1 = BOOL_NEGATE(unique_5B100:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5B400:1)
CF = INT_OR(unique_100:1, unique_400:1)
unique_5B500:1 = INT_EQUAL(unique_C7500:4, 0x1:4)
unique_5B600:1 = INT_SLESS(RAX, 0x0:8)
unique_5B700:1 = INT_XOR(CF, unique_5B600:1)
unique_0:1 = COPY(unique_5B500:1)
unique_100:1 = INT_MULT(unique_0:1, unique_5B700:1)
unique_200:1 = BOOL_NEGATE(unique_5B500:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, OF)
OF = INT_OR(unique_100:1, unique_400:1)
unique_58800:1 = INT_NOTEQUAL(unique_C7500:4, 0x0:4)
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

### `0x140003636` `ADD RAX,qword ptr [R15]`

```text
unique_23E00:8 = LOAD(ram, R15)
CF = INT_CARRY(RAX, unique_23E00:8)
unique_23E00:8 = LOAD(ram, R15)
OF = INT_SCARRY(RAX, unique_23E00:8)
unique_23E00:8 = LOAD(ram, R15)
RAX = INT_ADD(RAX, unique_23E00:8)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140003639` `MOV RCX,qword ptr [0x14000f490]`

```text
RCX = COPY(ram[0x14000F490]:8)
```

### `0x140003640` `SHL RCX,0x4`

```text
unique_C7500:4 = INT_AND(0x4:4, 0x3F:4)
unique_C7600:8 = COPY(RCX)
RCX = INT_LEFT(RCX, unique_C7500:4)
unique_5B100:1 = INT_EQUAL(unique_C7500:4, 0x0:4)
unique_5B200:4 = INT_SUB(unique_C7500:4, 0x1:4)
unique_5B300:8 = INT_LEFT(unique_C7600:8, unique_5B200:4)
unique_5B400:1 = INT_SLESS(unique_5B300:8, 0x0:8)
unique_0:1 = COPY(unique_5B100:1)
unique_100:1 = INT_MULT(unique_0:1, CF)
unique_200:1 = BOOL_NEGATE(unique_5B100:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5B400:1)
CF = INT_OR(unique_100:1, unique_400:1)
unique_5B500:1 = INT_EQUAL(unique_C7500:4, 0x1:4)
unique_5B600:1 = INT_SLESS(RCX, 0x0:8)
unique_5B700:1 = INT_XOR(CF, unique_5B600:1)
unique_0:1 = COPY(unique_5B500:1)
unique_100:1 = INT_MULT(unique_0:1, unique_5B700:1)
unique_200:1 = BOOL_NEGATE(unique_5B500:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, OF)
OF = INT_OR(unique_100:1, unique_400:1)
unique_58800:1 = INT_NOTEQUAL(unique_C7500:4, 0x0:4)
unique_58A00:1 = INT_SLESS(RCX, 0x0:8)
unique_58B00:1 = BOOL_NEGATE(unique_58800:1)
unique_58C00:1 = INT_AND(unique_58B00:1, SF)
unique_58D00:1 = INT_AND(unique_58800:1, unique_58A00:1)
SF = INT_OR(unique_58C00:1, unique_58D00:1)
unique_59000:1 = INT_EQUAL(RCX, 0x0:8)
unique_59100:1 = BOOL_NEGATE(unique_58800:1)
unique_59200:1 = INT_AND(unique_59100:1, ZF)
unique_59300:1 = INT_AND(unique_58800:1, unique_59000:1)
ZF = INT_OR(unique_59200:1, unique_59300:1)
unique_59500:8 = INT_AND(RCX, 0xFF:8)
unique_59600:1 = POPCOUNT(unique_59500:8)
unique_59700:1 = INT_AND(unique_59600:1, 0x1:1)
unique_59900:1 = INT_EQUAL(unique_59700:1, 0x0:1)
unique_59A00:1 = BOOL_NEGATE(unique_58800:1)
unique_59B00:1 = INT_AND(unique_59A00:1, PF)
unique_59C00:1 = INT_AND(unique_58800:1, unique_59900:1)
PF = INT_OR(unique_59B00:1, unique_59C00:1)
```

### `0x140003644` `ADD RCX,RAX`

```text
CF = INT_CARRY(RCX, RAX)
OF = INT_SCARRY(RCX, RAX)
RCX = INT_ADD(RCX, RAX)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140003647` `MOV qword ptr [RSP + 0x28],RAX`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000364C` `CMP RAX,RCX`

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

### `0x14000364F` `JZ 0x14000366e`

```text
CBRANCH(ram[0x14000366E]:8, ZF)
```

### `0x140003651` `AND qword ptr [RAX + 0x8],0x0`

```text
unique_8F00:8 = INT_ADD(RAX, 0x8:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D500:8 = LOAD(ram, unique_8F00:8)
unique_D500:8 = INT_AND(unique_D500:8, 0x0:8)
STORE(ram, unique_8F00:8, unique_D500:8)
unique_D500:8 = LOAD(ram, unique_8F00:8)
SF = INT_SLESS(unique_D500:8, 0x0:8)
unique_D500:8 = LOAD(ram, unique_8F00:8)
ZF = INT_EQUAL(unique_D500:8, 0x0:8)
unique_D500:8 = LOAD(ram, unique_8F00:8)
unique_58300:8 = INT_AND(unique_D500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140003656` `ADD RAX,0x10`

```text
CF = INT_CARRY(RAX, 0x10:8)
OF = INT_SCARRY(RAX, 0x10:8)
RAX = INT_ADD(RAX, 0x10:8)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000365A` `JMP 0x140003647`

```text
BRANCH(ram[0x140003647]:8)
```

### `0x14000365C` `MOV RAX,qword ptr [0x1400197e0]`

```text
RAX = COPY(ram[0x1400197E0]:8)
```

### `0x140003663` `MOV qword ptr [RDI],RAX`

```text
unique_D500:8 = COPY(RAX)
STORE(ram, RDI, unique_D500:8)
```

### `0x140003666` `JMP 0x14000366e`

```text
BRANCH(ram[0x14000366E]:8)
```

### `0x140003668` `MOV R12D,0x910`

```text
R12 = COPY(0x910:8)
```

### `0x14000366E` `TEST R14B,R14B`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D2F00:1 = INT_AND(R14B, R14B)
SF = INT_SLESS(unique_D2F00:1, 0x0:1)
ZF = INT_EQUAL(unique_D2F00:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2F00:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140003671` `JZ 0x14000367d`

```text
CBRANCH(ram[0x14000367D]:8, ZF)
```

### `0x140003673` `MOV ECX,0x3`

```text
RCX = COPY(0x3:8)
```

### `0x140003678` `CALL 0x140003b90`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000367D:8)
CALL(ram[0x140003B90]:8)
```

### `0x14000367D` `CMP RSI,0x1`

```text
unique_78E00:8 = COPY(RSI)
CF = INT_LESS(unique_78E00:8, 0x1:8)
OF = INT_SBORROW(unique_78E00:8, 0x1:8)
unique_79000:8 = INT_SUB(unique_78E00:8, 0x1:8)
SF = INT_SLESS(unique_79000:8, 0x0:8)
ZF = INT_EQUAL(unique_79000:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79000:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140003681` `JNZ 0x14000368a`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000368A]:8, unique_24F00:1)
```

### `0x140003683` `XOR EAX,EAX`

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

### `0x140003685` `JMP 0x140003523`

```text
BRANCH(ram[0x140003523]:8)
```

### `0x14000368A` `CMP EBX,0x8`

```text
unique_78B00:4 = COPY(EBX)
CF = INT_LESS(unique_78B00:4, 0x8:4)
OF = INT_SBORROW(unique_78B00:4, 0x8:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x8:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000368D` `JNZ 0x1400036a3`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x1400036A3]:8, unique_24F00:1)
```

### `0x14000368F` `CALL 0x140002f28`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140003694:8)
CALL(ram[0x140002F28]:8)
```

### `0x140003694` `MOV EDX,dword ptr [RAX + 0x10]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x10:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EDX = COPY(unique_23D00:4)
RDX = INT_ZEXT(EDX)
```

### `0x140003697` `MOV ECX,EBX`

```text
ECX = COPY(EBX)
RCX = INT_ZEXT(ECX)
```

### `0x140003699` `MOV RAX,RSI`

```text
RAX = COPY(RSI)
```

### `0x14000369C` `CALL 0x14000d730`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400036A1:8)
CALL(ram[0x14000D730]:8)
```

### `0x1400036A1` `JMP 0x1400036ad`

```text
BRANCH(ram[0x1400036AD]:8)
```

### `0x1400036A3` `MOV ECX,EBX`

```text
ECX = COPY(EBX)
RCX = INT_ZEXT(ECX)
```

### `0x1400036A5` `MOV RAX,RSI`

```text
RAX = COPY(RSI)
```

### `0x1400036A8` `CALL 0x14000d730`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400036AD:8)
CALL(ram[0x14000D730]:8)
```

### `0x1400036AD` `CMP EBX,0xb`

```text
unique_78B00:4 = COPY(EBX)
CF = INT_LESS(unique_78B00:4, 0xB:4)
OF = INT_SBORROW(unique_78B00:4, 0xB:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0xB:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400036B0` `JA 0x140003683`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x140003683]:8, unique_25400:1)
```

### `0x1400036B2` `BT R12D,EBX`

```text
unique_68D00:4 = INT_AND(EBX, 0x1F:4)
unique_68E00:4 = INT_RIGHT(R12D, unique_68D00:4)
unique_68F00:4 = INT_AND(unique_68E00:4, 0x1:4)
CF = INT_NOTEQUAL(unique_68F00:4, 0x0:4)
```

### `0x1400036B6` `JNC 0x140003683`

```text
unique_24D00:1 = BOOL_NEGATE(CF)
CBRANCH(ram[0x140003683]:8, unique_24D00:1)
```

### `0x1400036B8` `MOV qword ptr [R15 + 0x8],R13`

```text
unique_8F00:8 = INT_ADD(R15, 0x8:8)
unique_D500:8 = COPY(R13)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x1400036BC` `CMP EBX,0x8`

```text
unique_78B00:4 = COPY(EBX)
CF = INT_LESS(unique_78B00:4, 0x8:4)
OF = INT_SBORROW(unique_78B00:4, 0x8:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x8:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400036BF` `JNZ 0x140003683`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140003683]:8, unique_24F00:1)
```

### `0x1400036C1` `CALL 0x140002f28`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400036C6:8)
CALL(ram[0x140002F28]:8)
```

### `0x1400036C6` `MOV ECX,dword ptr [RSP + 0x78]`

```text
unique_9D00:8 = INT_ADD(0x78:8, RSP)
unique_23D00:4 = LOAD(ram, unique_9D00:8)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x1400036CA` `MOV dword ptr [RAX + 0x10],ECX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x10:8)
unique_D400:4 = COPY(ECX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x1400036CD` `JMP 0x140003683`

```text
BRANCH(ram[0x140003683]:8)
```

### `0x1400036CF` `TEST R14B,R14B`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D2F00:1 = INT_AND(R14B, R14B)
SF = INT_SLESS(unique_D2F00:1, 0x0:1)
ZF = INT_EQUAL(unique_D2F00:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2F00:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400036D2` `JZ 0x1400036dc`

```text
CBRANCH(ram[0x1400036DC]:8, ZF)
```

### `0x1400036D4` `LEA ECX,[RSI + 0x3]`

```text
unique_8F00:8 = INT_ADD(RSI, 0x3:8)
ECX = SUBPIECE(unique_8F00:8, 0x0:4)
RCX = INT_ZEXT(ECX)
```

### `0x1400036D7` `CALL 0x140003b90`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400036DC:8)
CALL(ram[0x140003B90]:8)
```

### `0x1400036DC` `MOV ECX,0x3`

```text
RCX = COPY(0x3:8)
```

### `0x1400036E1` `CALL 0x140003408`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400036E6:8)
CALL(ram[0x140003408]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1`<br>Return type | [`int4`](types/int4.md) |

## Decompiled C

```c
#include "functions/FUN_14000348C/FUN_14000348C.h"
#include "types/builtins.h"
#include "types/pdb/acrt/acrt.h"
#include "types/pdb/crt/crt.h"
#include "functions/FUN_140002A3C/FUN_140002A3C.h"
#include "functions/FUN_140002BBC/FUN_140002BBC.h"
#include "functions/FUN_140002F28/FUN_140002F28.h"
#include "functions/FUN_140002F88/FUN_140002F88.h"
#include "functions/FUN_140003408/FUN_140003408.h"
#include "functions/FUN_140003B74/FUN_140003B74.h"
#include "functions/FUN_140003B90/FUN_140003B90.h"
#include "functions/FUN_14000D730/FUN_14000D730.h"
#include "globals/data/_global/default.h"
#include "globals/rdata/acrt/default.h"


/* WARNING: Function: dispatch_icall replaced with injection: guard_dispatch_icall */

int4 __cdecl raise(int4 param_1)

{
  crt::signal_action_t* pcVar1;
  int4* piVar2;
  acrt::ptd* paVar3;
  acrt::ptd* paVar4;
  uint1 uVar5;
  crt::signal_action_t* pcVar6;
  PdbFunctionType_4414* pPVar7;
  PdbFunctionType_4414* *ppPVar8;
  _EXCEPTION_POINTERS* p_Var9;
  bool bVar10;
  int4 local_res10;

  paVar4 = 0;
  local_res10 = 0;
  bVar10 = true;
  if (param_1 == 2) {
code_r0x0001400034e3:
    if (param_1 == 2) {
      ppPVar8 = (PdbFunctionType_4414* *)0x140019b18;
    }
    else if (param_1 == 6) {
code_r0x000140003585:
      ppPVar8 = (PdbFunctionType_4414* *)0x140019b28;
    }
    else if (param_1 == 0xf) {
      ppPVar8 = (PdbFunctionType_4414* *)0x140019b30;
    }
    else if (param_1 == 0x15) {
      ppPVar8 = (PdbFunctionType_4414* *)0x140019b20;
    }
    else {
      if (param_1 == 0x16) goto code_r0x000140003585;
      ppPVar8 = 0;
    }
  }
  else {
    if (param_1 != 4) {
      if (param_1 != 6) {
        if ((param_1 == 8) || (param_1 == 0xb)) goto code_r0x000140003513;
        if ((param_1 != 0xf) && ((param_1 != 0x15 && (param_1 != 0x16)))) goto code_r0x000140003565;
      }
      goto code_r0x0001400034e3;
    }
code_r0x000140003513:
    paVar4 = acrt::getptd_noexit();
    if (paVar4 == 0) {
      return -1;
    }
    pcVar1 = paVar4->_pxcptacttab;
    pcVar6 = pcVar1 + acrt::signal_action_table_count;
    for (; pcVar1 != pcVar6; pcVar1 = pcVar1 + 1) {
      if (pcVar1->_signal_number == param_1) goto code_r0x000140003560;
    }
    pcVar1 = 0;
code_r0x000140003560:
    if (pcVar1 == 0) {
code_r0x000140003565:
      piVar2 = _errno();
      *piVar2 = 0x16;
      _invalid_parameter_noinfo();
      return -1;
    }
    ppPVar8 = &pcVar1->_action;
    bVar10 = false;
  }
  p_Var9 = 0;
  if (bVar10) {
    acrt::lock(::acrt::lock_id::__acrt_signal_lock);
  }
  pPVar7 = *ppPVar8;
  if (bVar10) {
    uVar5 = (uint1)recode_global___security_cookie & 0x3f;
    pPVar7 = (PdbFunctionType_4414*)
             ((reinterpret_cast<uint8>(pPVar7) ^ recode_global___security_cookie) >> uVar5 |
             (reinterpret_cast<uint8>(pPVar7) ^ recode_global___security_cookie) << 0x40 - uVar5);
  }
  if (pPVar7 == (PdbFunctionType_4414*)0x1) goto code_r0x00014000366e;
  if (pPVar7 == 0) {
    if (bVar10) {
      acrt::unlock(::acrt::lock_id::__acrt_signal_lock);
    }
                    /* WARNING: Subroutine does not return */
    _exit(3);
  }
  if (((uint4)param_1 < 0xc) && ((0x910U >> (param_1 & 0x1fU) & 1) != 0)) {
    p_Var9 = paVar4->_tpxcptinfoptrs;
    paVar4->_tpxcptinfoptrs = 0;
    if (param_1 == 8) {
      paVar3 = acrt::getptd();
      local_res10 = paVar3->_tfpecode;
      paVar3 = acrt::getptd();
      paVar3->_tfpecode = 0x8c;
      goto code_r0x000140003626;
    }
  }
  else {
code_r0x000140003626:
    if (param_1 == 8) {
      pcVar1 = paVar4->_pxcptacttab + acrt::signal_action_first_fpe_index;
      pcVar6 = pcVar1 + acrt::signal_action_fpe_count;
      for (; pcVar1 != pcVar6; pcVar1 = pcVar1 + 1) {
        pcVar1->_action = 0;
      }
      goto code_r0x00014000366e;
    }
  }
  *ppPVar8 = (PdbFunctionType_4414*)recode_global___security_cookie;
code_r0x00014000366e:
  if (bVar10) {
    acrt::unlock(::acrt::lock_id::__acrt_signal_lock);
  }
  if (pPVar7 != (PdbFunctionType_4414*)0x1) {
    if (param_1 == 8) {
      acrt::getptd();
      (*reinterpret_cast<void (*)(...)>(::re::unverified_call_target(pPVar7)))(8);
    }
    else {
      (*reinterpret_cast<void (*)(...)>(::re::unverified_call_target(pPVar7)))(param_1);
    }
    if ((((uint4)param_1 < 0xc) && ((0x910U >> (param_1 & 0x1fU) & 1) != 0)) &&
       (paVar4->_tpxcptinfoptrs = p_Var9, param_1 == 8)) {
      paVar4 = acrt::getptd();
      paVar4->_tfpecode = local_res10;
    }
  }
  return 0;
}
```
