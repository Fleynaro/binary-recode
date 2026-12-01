# Function `_setmbcp_nolock` at `0x140004858`

## Function information

- **Entry address:** `0x140004858`
- **Name:** `_setmbcp_nolock`
- **Namespace:** `Global`
- **Signature:** `int4 __cdecl _setmbcp_nolock(int4 param_1, ::crt::multibyte_data* param_2)`
- **Body ranges:** `0x140004858-0x140004B1F`
- **Body address count:** `712`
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

- [getSystemCP.md](getSystemCP.md) — `getSystemCP` at `0x1400041A4`
- [setSBCS.md](setSBCS.md) — `setSBCS` at `0x140004224`
- [setSBUpLow.md](setSBUpLow.md) — `setSBUpLow` at `0x1400042BC`
- [memset.md](memset.md) — `memset` at `0x140006AA0`
- [__security_check_cookie.md](__security_check_cookie.md) — `__security_check_cookie` at `0x14000D790`

### Calling functions

- [setmbcp_internal.md](setmbcp_internal.md) — `setmbcp_internal_` at `0x1400044B4`

</details>

## Low p-code

- **Original instructions:** `197`
- **P-code instructions (operations):** `918`

<details>
<summary>Expand low p-code</summary>

### `0x140004858` `MOV qword ptr [RSP + 0x18],RBX`

```text
unique_9D00:8 = INT_ADD(0x18:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000485D` `MOV qword ptr [RSP + 0x20],RBP`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RBP)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140004862` `PUSH RSI`

```text
unique_4F900:8 = COPY(RSI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140004863` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140004864` `PUSH R12`

```text
unique_4F900:8 = COPY(R12)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140004866` `PUSH R14`

```text
unique_4F900:8 = COPY(R14)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140004868` `PUSH R15`

```text
unique_4F900:8 = COPY(R15)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000486A` `SUB RSP,0x40`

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

### `0x14000486E` `MOV RAX,qword ptr [0x1400197e0]`

```text
RAX = COPY(ram[0x1400197E0]:8)
```

### `0x140004875` `XOR RAX,RSP`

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

### `0x140004878` `MOV qword ptr [RSP + 0x38],RAX`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000487D` `XORPS XMM0, XMM0`

```text
XMM0_Da = INT_XOR(XMM0_Da, XMM0_Da)
XMM0_Db = INT_XOR(XMM0_Db, XMM0_Db)
XMM0_Dc = INT_XOR(XMM0_Dc, XMM0_Dc)
XMM0_Dd = INT_XOR(XMM0_Dd, XMM0_Dd)
```

### `0x140004880` `XOR EAX,EAX`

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

### `0x140004882` `MOVUPS xmmword ptr [RSP + 0x20], XMM0`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_9D00:8, unique_D700:16)
```

### `0x140004887` `MOV dword ptr [RSP + 0x30],EAX`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x14000488B` `MOV RSI,RDX`

```text
RSI = COPY(RDX)
```

### `0x14000488E` `CALL 0x1400041a4`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004893:8)
CALL(ram[0x1400041A4]:8)
```

### `0x140004893` `XOR EBX,EBX`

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

### `0x140004895` `MOV EDI,EAX`

```text
EDI = COPY(EAX)
RDI = INT_ZEXT(EDI)
```

### `0x140004897` `TEST EAX,EAX`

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

### `0x140004899` `JZ 0x140004af0`

```text
CBRANCH(ram[0x140004AF0]:8, ZF)
```

### `0x14000489F` `LEA R12,[0x140019630]`

```text
R12 = COPY(0x140019630:8)
```

### `0x1400048A6` `MOV R14D,EBX`

```text
R14D = COPY(EBX)
R14 = INT_ZEXT(R14D)
```

### `0x1400048A9` `MOV RAX,R12`

```text
RAX = COPY(R12)
```

### `0x1400048AC` `LEA EBP,[RBX + 0x1]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x1:8)
EBP = SUBPIECE(unique_8F00:8, 0x0:4)
RBP = INT_ZEXT(EBP)
```

### `0x1400048AF` `CMP dword ptr [RAX],EDI`

```text
unique_23D00:4 = LOAD(ram, RAX)
unique_79700:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_79700:4, EDI)
OF = INT_SBORROW(unique_79700:4, EDI)
unique_79900:4 = INT_SUB(unique_79700:4, EDI)
SF = INT_SLESS(unique_79900:4, 0x0:4)
ZF = INT_EQUAL(unique_79900:4, 0x0:4)
unique_58300:4 = INT_AND(unique_79900:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400048B1` `JZ 0x1400049fd`

```text
CBRANCH(ram[0x1400049FD]:8, ZF)
```

### `0x1400048B7` `ADD R14D,EBP`

```text
CF = INT_CARRY(R14D, EBP)
OF = INT_SCARRY(R14D, EBP)
R14D = INT_ADD(R14D, EBP)
R14 = INT_ZEXT(R14D)
SF = INT_SLESS(R14D, 0x0:4)
ZF = INT_EQUAL(R14D, 0x0:4)
unique_58300:4 = INT_AND(R14D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400048BA` `ADD RAX,0x30`

```text
CF = INT_CARRY(RAX, 0x30:8)
OF = INT_SCARRY(RAX, 0x30:8)
RAX = INT_ADD(RAX, 0x30:8)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400048BE` `CMP R14D,0x5`

```text
unique_78B00:4 = COPY(R14D)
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

### `0x1400048C2` `JC 0x1400048af`

```text
CBRANCH(ram[0x1400048AF]:8, CF)
```

### `0x1400048C4` `CMP EDI,0xfde8`

```text
unique_78200:4 = COPY(EDI)
CF = INT_LESS(unique_78200:4, 0xFDE8:4)
OF = INT_SBORROW(unique_78200:4, 0xFDE8:4)
unique_78400:4 = INT_SUB(unique_78200:4, 0xFDE8:4)
SF = INT_SLESS(unique_78400:4, 0x0:4)
ZF = INT_EQUAL(unique_78400:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400048CA` `JZ 0x1400049f5`

```text
CBRANCH(ram[0x1400049F5]:8, ZF)
```

### `0x1400048D0` `MOVZX ECX,DI`

```text
ECX = INT_ZEXT(DI)
RCX = INT_ZEXT(ECX)
```

### `0x1400048D3` `CALL qword ptr [0x14000e110]`

```text
unique_75000:8 = COPY(ram[0x14000E110]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400048D9:8)
CALLIND(unique_75000:8)
```

### `0x1400048D9` `TEST EAX,EAX`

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

### `0x1400048DB` `JZ 0x1400049f5`

```text
CBRANCH(ram[0x1400049F5]:8, ZF)
```

### `0x1400048E1` `MOV EAX,0xfde9`

```text
RAX = COPY(0xFDE9:8)
```

### `0x1400048E6` `CMP EDI,EAX`

```text
unique_7A300:4 = COPY(EAX)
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

### `0x1400048E8` `JNZ 0x140004910`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140004910]:8, unique_24F00:1)
```

### `0x1400048EA` `MOV qword ptr [RSI + 0x4],RAX`

```text
unique_8F00:8 = INT_ADD(RSI, 0x4:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x1400048EE` `MOV qword ptr [RSI + 0x220],RBX`

```text
unique_9100:8 = INT_ADD(RSI, 0x220:8)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9100:8, unique_D500:8)
```

### `0x1400048F5` `MOV dword ptr [RSI + 0x18],EBX`

```text
unique_8F00:8 = INT_ADD(RSI, 0x18:8)
unique_D400:4 = COPY(EBX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x1400048F8` `MOV word ptr [RSI + 0x1c],BX`

```text
unique_8F00:8 = INT_ADD(RSI, 0x1C:8)
unique_D300:2 = COPY(BX)
STORE(ram, unique_8F00:8, unique_D300:2)
```

### `0x1400048FC` `LEA RDI,[RSI + 0xc]`

```text
unique_8F00:8 = INT_ADD(RSI, 0xC:8)
RDI = COPY(unique_8F00:8)
```

### `0x140004900` `MOVZX EAX,BX`

```text
EAX = INT_ZEXT(BX)
RAX = INT_ZEXT(EAX)
```

### `0x140004903` `MOV ECX,0x6`

```text
RCX = COPY(0x6:8)
```

### `0x140004908` `STOSW.REP RDI`

```text
unique_26800:1 = INT_EQUAL(RCX, 0x0:8)
CBRANCH(ram[0x14000490B]:8, unique_26800:1)
RCX = INT_SUB(RCX, 0x1:8)
unique_22900:8 = COPY(RDI)
unique_22A00:8 = INT_ADD(RDI, 0x2:8)
unique_22B00:8 = INT_ZEXT(DF)
unique_22C00:8 = INT_MULT(0x4:8, unique_22B00:8)
RDI = INT_SUB(unique_22A00:8, unique_22C00:8)
unique_22E00:2 = COPY(AX)
STORE(ram, unique_22900:8, unique_22E00:2)
BRANCH(ram[0x140004908]:8)
```

### `0x14000490B` `JMP 0x140004ae6`

```text
BRANCH(ram[0x140004AE6]:8)
```

### `0x140004910` `LEA RDX,[RSP + 0x20]`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
RDX = COPY(unique_9D00:8)
```

### `0x140004915` `MOV ECX,EDI`

```text
ECX = COPY(EDI)
RCX = INT_ZEXT(ECX)
```

### `0x140004917` `CALL qword ptr [0x14000e128]`

```text
unique_75000:8 = COPY(ram[0x14000E128]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000491D:8)
CALLIND(unique_75000:8)
```

### `0x14000491D` `TEST EAX,EAX`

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

### `0x14000491F` `JZ 0x1400049e9`

```text
CBRANCH(ram[0x1400049E9]:8, ZF)
```

### `0x140004925` `LEA RCX,[RSI + 0x18]`

```text
unique_8F00:8 = INT_ADD(RSI, 0x18:8)
RCX = COPY(unique_8F00:8)
```

### `0x140004929` `XOR EDX,EDX`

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

### `0x14000492B` `MOV R8D,0x101`

```text
R8 = COPY(0x101:8)
```

### `0x140004931` `CALL 0x140006aa0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004936:8)
CALL(ram[0x140006AA0]:8)
```

### `0x140004936` `CMP dword ptr [RSP + 0x20],0x2`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_23D00:4 = LOAD(ram, unique_9D00:8)
unique_78B00:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_78B00:4, 0x2:4)
OF = INT_SBORROW(unique_78B00:4, 0x2:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x2:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000493B` `MOV dword ptr [RSI + 0x4],EDI`

```text
unique_8F00:8 = INT_ADD(RSI, 0x4:8)
unique_D400:4 = COPY(EDI)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000493E` `MOV qword ptr [RSI + 0x220],RBX`

```text
unique_9100:8 = INT_ADD(RSI, 0x220:8)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9100:8, unique_D500:8)
```

### `0x140004945` `JNZ 0x1400049df`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x1400049DF]:8, unique_24F00:1)
```

### `0x14000494B` `LEA RCX,[RSP + 0x26]`

```text
unique_9D00:8 = INT_ADD(0x26:8, RSP)
RCX = COPY(unique_9D00:8)
```

### `0x140004950` `CMP byte ptr [RSP + 0x26],BL`

```text
unique_9D00:8 = INT_ADD(0x26:8, RSP)
unique_23B00:1 = LOAD(ram, unique_9D00:8)
unique_79100:1 = COPY(unique_23B00:1)
CF = INT_LESS(unique_79100:1, BL)
OF = INT_SBORROW(unique_79100:1, BL)
unique_79300:1 = INT_SUB(unique_79100:1, BL)
SF = INT_SLESS(unique_79300:1, 0x0:1)
ZF = INT_EQUAL(unique_79300:1, 0x0:1)
unique_58300:1 = INT_AND(unique_79300:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004954` `JZ 0x140004982`

```text
CBRANCH(ram[0x140004982]:8, ZF)
```

### `0x140004956` `CMP byte ptr [RCX + 0x1],BL`

```text
unique_8F00:8 = INT_ADD(RCX, 0x1:8)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
unique_79100:1 = COPY(unique_23B00:1)
CF = INT_LESS(unique_79100:1, BL)
OF = INT_SBORROW(unique_79100:1, BL)
unique_79300:1 = INT_SUB(unique_79100:1, BL)
SF = INT_SLESS(unique_79300:1, 0x0:1)
ZF = INT_EQUAL(unique_79300:1, 0x0:1)
unique_58300:1 = INT_AND(unique_79300:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004959` `JZ 0x140004982`

```text
CBRANCH(ram[0x140004982]:8, ZF)
```

### `0x14000495B` `MOVZX EAX,byte ptr [RCX + 0x1]`

```text
unique_8F00:8 = INT_ADD(RCX, 0x1:8)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
EAX = INT_ZEXT(unique_23B00:1)
RAX = INT_ZEXT(EAX)
```

### `0x14000495F` `MOVZX EDX,byte ptr [RCX]`

```text
unique_23B00:1 = LOAD(ram, RCX)
EDX = INT_ZEXT(unique_23B00:1)
RDX = INT_ZEXT(EDX)
```

### `0x140004962` `CMP EDX,EAX`

```text
unique_7A300:4 = COPY(EAX)
CF = INT_LESS(EDX, unique_7A300:4)
OF = INT_SBORROW(EDX, unique_7A300:4)
unique_7A500:4 = INT_SUB(EDX, unique_7A300:4)
SF = INT_SLESS(unique_7A500:4, 0x0:4)
ZF = INT_EQUAL(unique_7A500:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A500:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004964` `JA 0x14000497a`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x14000497A]:8, unique_25400:1)
```

### `0x140004966` `SUB EAX,EDX`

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

### `0x140004968` `LEA EDI,[RDX + 0x1]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x1:8)
EDI = SUBPIECE(unique_8F00:8, 0x0:4)
RDI = INT_ZEXT(EDI)
```

### `0x14000496B` `LEA EDX,[RAX + RBP*0x1]`

```text
unique_9300:8 = INT_MULT(RBP, 0x1:8)
unique_9500:8 = INT_ADD(RAX, unique_9300:8)
EDX = SUBPIECE(unique_9500:8, 0x0:4)
RDX = INT_ZEXT(EDX)
```

### `0x14000496E` `OR byte ptr [RDI + RSI*0x1 + 0x18],0x4`

```text
unique_9E00:8 = INT_ADD(0x18:8, RDI)
unique_9F00:8 = INT_MULT(RSI, 0x1:8)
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

### `0x140004973` `ADD EDI,EBP`

```text
CF = INT_CARRY(EDI, EBP)
OF = INT_SCARRY(EDI, EBP)
EDI = INT_ADD(EDI, EBP)
RDI = INT_ZEXT(EDI)
SF = INT_SLESS(EDI, 0x0:4)
ZF = INT_EQUAL(EDI, 0x0:4)
unique_58300:4 = INT_AND(EDI, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004975` `SUB RDX,RBP`

```text
CF = INT_LESS(RDX, RBP)
OF = INT_SBORROW(RDX, RBP)
RDX = INT_SUB(RDX, RBP)
SF = INT_SLESS(RDX, 0x0:8)
ZF = INT_EQUAL(RDX, 0x0:8)
unique_58300:8 = INT_AND(RDX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004978` `JNZ 0x14000496e`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000496E]:8, unique_24F00:1)
```

### `0x14000497A` `ADD RCX,0x2`

```text
CF = INT_CARRY(RCX, 0x2:8)
OF = INT_SCARRY(RCX, 0x2:8)
RCX = INT_ADD(RCX, 0x2:8)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000497E` `CMP byte ptr [RCX],BL`

```text
unique_23B00:1 = LOAD(ram, RCX)
unique_79100:1 = COPY(unique_23B00:1)
CF = INT_LESS(unique_79100:1, BL)
OF = INT_SBORROW(unique_79100:1, BL)
unique_79300:1 = INT_SUB(unique_79100:1, BL)
SF = INT_SLESS(unique_79300:1, 0x0:1)
ZF = INT_EQUAL(unique_79300:1, 0x0:1)
unique_58300:1 = INT_AND(unique_79300:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004980` `JNZ 0x140004956`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140004956]:8, unique_24F00:1)
```

### `0x140004982` `LEA RAX,[RSI + 0x1a]`

```text
unique_8F00:8 = INT_ADD(RSI, 0x1A:8)
RAX = COPY(unique_8F00:8)
```

### `0x140004986` `MOV ECX,0xfe`

```text
RCX = COPY(0xFE:8)
```

### `0x14000498B` `OR byte ptr [RAX],0x8`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D200:1 = LOAD(ram, RAX)
unique_D200:1 = INT_OR(unique_D200:1, 0x8:1)
STORE(ram, RAX, unique_D200:1)
unique_D200:1 = LOAD(ram, RAX)
SF = INT_SLESS(unique_D200:1, 0x0:1)
unique_D200:1 = LOAD(ram, RAX)
ZF = INT_EQUAL(unique_D200:1, 0x0:1)
unique_D200:1 = LOAD(ram, RAX)
unique_58300:1 = INT_AND(unique_D200:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000498E` `ADD RAX,RBP`

```text
CF = INT_CARRY(RAX, RBP)
OF = INT_SCARRY(RAX, RBP)
RAX = INT_ADD(RAX, RBP)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004991` `SUB RCX,RBP`

```text
CF = INT_LESS(RCX, RBP)
OF = INT_SBORROW(RCX, RBP)
RCX = INT_SUB(RCX, RBP)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004994` `JNZ 0x14000498b`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000498B]:8, unique_24F00:1)
```

### `0x140004996` `MOV ECX,dword ptr [RSI + 0x4]`

```text
unique_8F00:8 = INT_ADD(RSI, 0x4:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x140004999` `SUB ECX,0x3a4`

```text
CF = INT_LESS(ECX, 0x3A4:4)
OF = INT_SBORROW(ECX, 0x3A4:4)
ECX = INT_SUB(ECX, 0x3A4:4)
RCX = INT_ZEXT(ECX)
SF = INT_SLESS(ECX, 0x0:4)
ZF = INT_EQUAL(ECX, 0x0:4)
unique_58300:4 = INT_AND(ECX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000499F` `JZ 0x1400049cf`

```text
CBRANCH(ram[0x1400049CF]:8, ZF)
```

### `0x1400049A1` `SUB ECX,0x4`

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

### `0x1400049A4` `JZ 0x1400049c6`

```text
CBRANCH(ram[0x1400049C6]:8, ZF)
```

### `0x1400049A6` `SUB ECX,0xd`

```text
CF = INT_LESS(ECX, 0xD:4)
OF = INT_SBORROW(ECX, 0xD:4)
ECX = INT_SUB(ECX, 0xD:4)
RCX = INT_ZEXT(ECX)
SF = INT_SLESS(ECX, 0x0:4)
ZF = INT_EQUAL(ECX, 0x0:4)
unique_58300:4 = INT_AND(ECX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400049A9` `JZ 0x1400049bd`

```text
CBRANCH(ram[0x1400049BD]:8, ZF)
```

### `0x1400049AB` `CMP ECX,EBP`

```text
unique_7A300:4 = COPY(EBP)
CF = INT_LESS(ECX, unique_7A300:4)
OF = INT_SBORROW(ECX, unique_7A300:4)
unique_7A500:4 = INT_SUB(ECX, unique_7A300:4)
SF = INT_SLESS(unique_7A500:4, 0x0:4)
ZF = INT_EQUAL(unique_7A500:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A500:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400049AD` `JZ 0x1400049b4`

```text
CBRANCH(ram[0x1400049B4]:8, ZF)
```

### `0x1400049AF` `MOV RAX,RBX`

```text
RAX = COPY(RBX)
```

### `0x1400049B2` `JMP 0x1400049d6`

```text
BRANCH(ram[0x1400049D6]:8)
```

### `0x1400049B4` `MOV RAX,qword ptr [0x14000f370]`

```text
RAX = COPY(ram[0x14000F370]:8)
```

### `0x1400049BB` `JMP 0x1400049d6`

```text
BRANCH(ram[0x1400049D6]:8)
```

### `0x1400049BD` `MOV RAX,qword ptr [0x14000f368]`

```text
RAX = COPY(ram[0x14000F368]:8)
```

### `0x1400049C4` `JMP 0x1400049d6`

```text
BRANCH(ram[0x1400049D6]:8)
```

### `0x1400049C6` `MOV RAX,qword ptr [0x14000f360]`

```text
RAX = COPY(ram[0x14000F360]:8)
```

### `0x1400049CD` `JMP 0x1400049d6`

```text
BRANCH(ram[0x1400049D6]:8)
```

### `0x1400049CF` `MOV RAX,qword ptr [0x14000f358]`

```text
RAX = COPY(ram[0x14000F358]:8)
```

### `0x1400049D6` `MOV qword ptr [RSI + 0x220],RAX`

```text
unique_9100:8 = INT_ADD(RSI, 0x220:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9100:8, unique_D500:8)
```

### `0x1400049DD` `JMP 0x1400049e1`

```text
BRANCH(ram[0x1400049E1]:8)
```

### `0x1400049DF` `MOV EBP,EBX`

```text
EBP = COPY(EBX)
RBP = INT_ZEXT(EBP)
```

### `0x1400049E1` `MOV dword ptr [RSI + 0x8],EBP`

```text
unique_8F00:8 = INT_ADD(RSI, 0x8:8)
unique_D400:4 = COPY(EBP)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x1400049E4` `JMP 0x1400048fc`

```text
BRANCH(ram[0x1400048FC]:8)
```

### `0x1400049E9` `CMP dword ptr [0x140019e70],EBX`

```text
unique_79700:4 = COPY(ram[0x140019E70]:4)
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

### `0x1400049EF` `JNZ 0x140004af0`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140004AF0]:8, unique_24F00:1)
```

### `0x1400049F5` `OR EAX,0xffffffff`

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

### `0x1400049F8` `JMP 0x140004afa`

```text
BRANCH(ram[0x140004AFA]:8)
```

### `0x1400049FD` `LEA RCX,[RSI + 0x18]`

```text
unique_8F00:8 = INT_ADD(RSI, 0x18:8)
RCX = COPY(unique_8F00:8)
```

### `0x140004A01` `XOR EDX,EDX`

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

### `0x140004A03` `MOV R8D,0x101`

```text
R8 = COPY(0x101:8)
```

### `0x140004A09` `CALL 0x140006aa0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004A0E:8)
CALL(ram[0x140006AA0]:8)
```

### `0x140004A0E` `MOV EAX,R14D`

```text
EAX = COPY(R14D)
RAX = INT_ZEXT(EAX)
```

### `0x140004A11` `LEA R9,[R12 + 0x10]`

```text
unique_9D00:8 = INT_ADD(0x10:8, R12)
R9 = COPY(unique_9D00:8)
```

### `0x140004A16` `LEA R15,[0x140019620]`

```text
R15 = COPY(0x140019620:8)
```

### `0x140004A1D` `MOV R14D,0x4`

```text
R14 = COPY(0x4:8)
```

### `0x140004A23` `LEA R11,[RAX + RAX*0x2]`

```text
unique_9300:8 = INT_MULT(RAX, 0x2:8)
unique_9500:8 = INT_ADD(RAX, unique_9300:8)
R11 = COPY(unique_9500:8)
```

### `0x140004A27` `SHL R11,0x4`

```text
unique_C7500:4 = INT_AND(0x4:4, 0x3F:4)
unique_C7600:8 = COPY(R11)
R11 = INT_LEFT(R11, unique_C7500:4)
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
unique_5B600:1 = INT_SLESS(R11, 0x0:8)
unique_5B700:1 = INT_XOR(CF, unique_5B600:1)
unique_0:1 = COPY(unique_5B500:1)
unique_100:1 = INT_MULT(unique_0:1, unique_5B700:1)
unique_200:1 = BOOL_NEGATE(unique_5B500:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, OF)
OF = INT_OR(unique_100:1, unique_400:1)
unique_58800:1 = INT_NOTEQUAL(unique_C7500:4, 0x0:4)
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

### `0x140004A2B` `ADD R9,R11`

```text
CF = INT_CARRY(R9, R11)
OF = INT_SCARRY(R9, R11)
R9 = INT_ADD(R9, R11)
SF = INT_SLESS(R9, 0x0:8)
ZF = INT_EQUAL(R9, 0x0:8)
unique_58300:8 = INT_AND(R9, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004A2E` `MOV RDX,R9`

```text
RDX = COPY(R9)
```

### `0x140004A31` `CMP byte ptr [R9],BL`

```text
unique_23B00:1 = LOAD(ram, R9)
unique_79100:1 = COPY(unique_23B00:1)
CF = INT_LESS(unique_79100:1, BL)
OF = INT_SBORROW(unique_79100:1, BL)
unique_79300:1 = INT_SUB(unique_79100:1, BL)
SF = INT_SLESS(unique_79300:1, 0x0:1)
ZF = INT_EQUAL(unique_79300:1, 0x0:1)
unique_58300:1 = INT_AND(unique_79300:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004A34` `JZ 0x140004a74`

```text
CBRANCH(ram[0x140004A74]:8, ZF)
```

### `0x140004A36` `CMP byte ptr [RDX + 0x1],BL`

```text
unique_8F00:8 = INT_ADD(RDX, 0x1:8)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
unique_79100:1 = COPY(unique_23B00:1)
CF = INT_LESS(unique_79100:1, BL)
OF = INT_SBORROW(unique_79100:1, BL)
unique_79300:1 = INT_SUB(unique_79100:1, BL)
SF = INT_SLESS(unique_79300:1, 0x0:1)
ZF = INT_EQUAL(unique_79300:1, 0x0:1)
unique_58300:1 = INT_AND(unique_79300:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004A39` `JZ 0x140004a74`

```text
CBRANCH(ram[0x140004A74]:8, ZF)
```

### `0x140004A3B` `MOVZX R8D,byte ptr [RDX]`

```text
unique_23B00:1 = LOAD(ram, RDX)
R8D = INT_ZEXT(unique_23B00:1)
R8 = INT_ZEXT(R8D)
```

### `0x140004A3F` `MOVZX EAX,byte ptr [RDX + 0x1]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x1:8)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
EAX = INT_ZEXT(unique_23B00:1)
RAX = INT_ZEXT(EAX)
```

### `0x140004A43` `CMP R8D,EAX`

```text
unique_7A300:4 = COPY(EAX)
CF = INT_LESS(R8D, unique_7A300:4)
OF = INT_SBORROW(R8D, unique_7A300:4)
unique_7A500:4 = INT_SUB(R8D, unique_7A300:4)
SF = INT_SLESS(unique_7A500:4, 0x0:4)
ZF = INT_EQUAL(unique_7A500:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A500:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004A46` `JA 0x140004a6c`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x140004A6C]:8, unique_25400:1)
```

### `0x140004A48` `LEA R10D,[R8 + 0x1]`

```text
unique_8F00:8 = INT_ADD(R8, 0x1:8)
R10D = SUBPIECE(unique_8F00:8, 0x0:4)
R10 = INT_ZEXT(R10D)
```

### `0x140004A4C` `CMP R10D,0x101`

```text
unique_78200:4 = COPY(R10D)
CF = INT_LESS(unique_78200:4, 0x101:4)
OF = INT_SBORROW(unique_78200:4, 0x101:4)
unique_78400:4 = INT_SUB(unique_78200:4, 0x101:4)
SF = INT_SLESS(unique_78400:4, 0x0:4)
ZF = INT_EQUAL(unique_78400:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004A53` `JNC 0x140004a6c`

```text
unique_24D00:1 = BOOL_NEGATE(CF)
CBRANCH(ram[0x140004A6C]:8, unique_24D00:1)
```

### `0x140004A55` `MOV AL,byte ptr [R15]`

```text
unique_23B00:1 = LOAD(ram, R15)
AL = COPY(unique_23B00:1)
```

### `0x140004A58` `ADD R8D,EBP`

```text
CF = INT_CARRY(R8D, EBP)
OF = INT_SCARRY(R8D, EBP)
R8D = INT_ADD(R8D, EBP)
R8 = INT_ZEXT(R8D)
SF = INT_SLESS(R8D, 0x0:4)
ZF = INT_EQUAL(R8D, 0x0:4)
unique_58300:4 = INT_AND(R8D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004A5B` `OR byte ptr [R10 + RSI*0x1 + 0x18],AL`

```text
unique_9E00:8 = INT_ADD(0x18:8, R10)
unique_9F00:8 = INT_MULT(RSI, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D200:1 = LOAD(ram, unique_A100:8)
unique_D200:1 = INT_OR(unique_D200:1, AL)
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

### `0x140004A60` `ADD R10D,EBP`

```text
CF = INT_CARRY(R10D, EBP)
OF = INT_SCARRY(R10D, EBP)
R10D = INT_ADD(R10D, EBP)
R10 = INT_ZEXT(R10D)
SF = INT_SLESS(R10D, 0x0:4)
ZF = INT_EQUAL(R10D, 0x0:4)
unique_58300:4 = INT_AND(R10D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004A63` `MOVZX EAX,byte ptr [RDX + 0x1]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x1:8)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
EAX = INT_ZEXT(unique_23B00:1)
RAX = INT_ZEXT(EAX)
```

### `0x140004A67` `CMP R8D,EAX`

```text
unique_7A300:4 = COPY(EAX)
CF = INT_LESS(R8D, unique_7A300:4)
OF = INT_SBORROW(R8D, unique_7A300:4)
unique_7A500:4 = INT_SUB(R8D, unique_7A300:4)
SF = INT_SLESS(unique_7A500:4, 0x0:4)
ZF = INT_EQUAL(unique_7A500:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A500:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004A6A` `JBE 0x140004a4c`

```text
unique_25100:1 = BOOL_OR(CF, ZF)
CBRANCH(ram[0x140004A4C]:8, unique_25100:1)
```

### `0x140004A6C` `ADD RDX,0x2`

```text
CF = INT_CARRY(RDX, 0x2:8)
OF = INT_SCARRY(RDX, 0x2:8)
RDX = INT_ADD(RDX, 0x2:8)
SF = INT_SLESS(RDX, 0x0:8)
ZF = INT_EQUAL(RDX, 0x0:8)
unique_58300:8 = INT_AND(RDX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004A70` `CMP byte ptr [RDX],BL`

```text
unique_23B00:1 = LOAD(ram, RDX)
unique_79100:1 = COPY(unique_23B00:1)
CF = INT_LESS(unique_79100:1, BL)
OF = INT_SBORROW(unique_79100:1, BL)
unique_79300:1 = INT_SUB(unique_79100:1, BL)
SF = INT_SLESS(unique_79300:1, 0x0:1)
ZF = INT_EQUAL(unique_79300:1, 0x0:1)
unique_58300:1 = INT_AND(unique_79300:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004A72` `JNZ 0x140004a36`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140004A36]:8, unique_24F00:1)
```

### `0x140004A74` `ADD R9,0x8`

```text
CF = INT_CARRY(R9, 0x8:8)
OF = INT_SCARRY(R9, 0x8:8)
R9 = INT_ADD(R9, 0x8:8)
SF = INT_SLESS(R9, 0x0:8)
ZF = INT_EQUAL(R9, 0x0:8)
unique_58300:8 = INT_AND(R9, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004A78` `ADD R15,RBP`

```text
CF = INT_CARRY(R15, RBP)
OF = INT_SCARRY(R15, RBP)
R15 = INT_ADD(R15, RBP)
SF = INT_SLESS(R15, 0x0:8)
ZF = INT_EQUAL(R15, 0x0:8)
unique_58300:8 = INT_AND(R15, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004A7B` `SUB R14,RBP`

```text
CF = INT_LESS(R14, RBP)
OF = INT_SBORROW(R14, RBP)
R14 = INT_SUB(R14, RBP)
SF = INT_SLESS(R14, 0x0:8)
ZF = INT_EQUAL(R14, 0x0:8)
unique_58300:8 = INT_AND(R14, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004A7E` `JNZ 0x140004a2e`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140004A2E]:8, unique_24F00:1)
```

### `0x140004A80` `MOV dword ptr [RSI + 0x4],EDI`

```text
unique_8F00:8 = INT_ADD(RSI, 0x4:8)
unique_D400:4 = COPY(EDI)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x140004A83` `MOV dword ptr [RSI + 0x8],EBP`

```text
unique_8F00:8 = INT_ADD(RSI, 0x8:8)
unique_D400:4 = COPY(EBP)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x140004A86` `SUB EDI,0x3a4`

```text
CF = INT_LESS(EDI, 0x3A4:4)
OF = INT_SBORROW(EDI, 0x3A4:4)
EDI = INT_SUB(EDI, 0x3A4:4)
RDI = INT_ZEXT(EDI)
SF = INT_SLESS(EDI, 0x0:4)
ZF = INT_EQUAL(EDI, 0x0:4)
unique_58300:4 = INT_AND(EDI, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004A8C` `JZ 0x140004ab7`

```text
CBRANCH(ram[0x140004AB7]:8, ZF)
```

### `0x140004A8E` `SUB EDI,0x4`

```text
CF = INT_LESS(EDI, 0x4:4)
OF = INT_SBORROW(EDI, 0x4:4)
EDI = INT_SUB(EDI, 0x4:4)
RDI = INT_ZEXT(EDI)
SF = INT_SLESS(EDI, 0x0:4)
ZF = INT_EQUAL(EDI, 0x0:4)
unique_58300:4 = INT_AND(EDI, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004A91` `JZ 0x140004aae`

```text
CBRANCH(ram[0x140004AAE]:8, ZF)
```

### `0x140004A93` `SUB EDI,0xd`

```text
CF = INT_LESS(EDI, 0xD:4)
OF = INT_SBORROW(EDI, 0xD:4)
EDI = INT_SUB(EDI, 0xD:4)
RDI = INT_ZEXT(EDI)
SF = INT_SLESS(EDI, 0x0:4)
ZF = INT_EQUAL(EDI, 0x0:4)
unique_58300:4 = INT_AND(EDI, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004A96` `JZ 0x140004aa5`

```text
CBRANCH(ram[0x140004AA5]:8, ZF)
```

### `0x140004A98` `CMP EDI,EBP`

```text
unique_7A300:4 = COPY(EBP)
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

### `0x140004A9A` `JNZ 0x140004abe`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140004ABE]:8, unique_24F00:1)
```

### `0x140004A9C` `MOV RBX,qword ptr [0x14000f370]`

```text
RBX = COPY(ram[0x14000F370]:8)
```

### `0x140004AA3` `JMP 0x140004abe`

```text
BRANCH(ram[0x140004ABE]:8)
```

### `0x140004AA5` `MOV RBX,qword ptr [0x14000f368]`

```text
RBX = COPY(ram[0x14000F368]:8)
```

### `0x140004AAC` `JMP 0x140004abe`

```text
BRANCH(ram[0x140004ABE]:8)
```

### `0x140004AAE` `MOV RBX,qword ptr [0x14000f360]`

```text
RBX = COPY(ram[0x14000F360]:8)
```

### `0x140004AB5` `JMP 0x140004abe`

```text
BRANCH(ram[0x140004ABE]:8)
```

### `0x140004AB7` `MOV RBX,qword ptr [0x14000f358]`

```text
RBX = COPY(ram[0x14000F358]:8)
```

### `0x140004ABE` `SUB R11,RSI`

```text
CF = INT_LESS(R11, RSI)
OF = INT_SBORROW(R11, RSI)
R11 = INT_SUB(R11, RSI)
SF = INT_SLESS(R11, 0x0:8)
ZF = INT_EQUAL(R11, 0x0:8)
unique_58300:8 = INT_AND(R11, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004AC1` `MOV qword ptr [RSI + 0x220],RBX`

```text
unique_9100:8 = INT_ADD(RSI, 0x220:8)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9100:8, unique_D500:8)
```

### `0x140004AC8` `LEA RDX,[RSI + 0xc]`

```text
unique_8F00:8 = INT_ADD(RSI, 0xC:8)
RDX = COPY(unique_8F00:8)
```

### `0x140004ACC` `MOV ECX,0x6`

```text
RCX = COPY(0x6:8)
```

### `0x140004AD1` `LEA RDI,[R11 + R12*0x1]`

```text
unique_9300:8 = INT_MULT(R12, 0x1:8)
unique_9500:8 = INT_ADD(R11, unique_9300:8)
RDI = COPY(unique_9500:8)
```

### `0x140004AD5` `MOVZX EAX,word ptr [RDI + RDX*0x1 + -0x8]`

```text
unique_9E00:8 = INT_ADD(0xFFFFFFFFFFFFFFF8:8, RDI)
unique_9F00:8 = INT_MULT(RDX, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_23C00:2 = LOAD(ram, unique_A100:8)
EAX = INT_ZEXT(unique_23C00:2)
RAX = INT_ZEXT(EAX)
```

### `0x140004ADA` `MOV word ptr [RDX],AX`

```text
unique_D300:2 = COPY(AX)
STORE(ram, RDX, unique_D300:2)
```

### `0x140004ADD` `LEA RDX,[RDX + 0x2]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x2:8)
RDX = COPY(unique_8F00:8)
```

### `0x140004AE1` `SUB RCX,RBP`

```text
CF = INT_LESS(RCX, RBP)
OF = INT_SBORROW(RCX, RBP)
RCX = INT_SUB(RCX, RBP)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004AE4` `JNZ 0x140004ad5`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140004AD5]:8, unique_24F00:1)
```

### `0x140004AE6` `MOV RCX,RSI`

```text
RCX = COPY(RSI)
```

### `0x140004AE9` `CALL 0x1400042bc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004AEE:8)
CALL(ram[0x1400042BC]:8)
```

### `0x140004AEE` `JMP 0x140004af8`

```text
BRANCH(ram[0x140004AF8]:8)
```

### `0x140004AF0` `MOV RCX,RSI`

```text
RCX = COPY(RSI)
```

### `0x140004AF3` `CALL 0x140004224`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004AF8:8)
CALL(ram[0x140004224]:8)
```

### `0x140004AF8` `XOR EAX,EAX`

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

### `0x140004AFA` `MOV RCX,qword ptr [RSP + 0x38]`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RCX = COPY(unique_23E00:8)
```

### `0x140004AFF` `XOR RCX,RSP`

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

### `0x140004B02` `CALL 0x14000d790`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004B07:8)
CALL(ram[0x14000D790]:8)
```

### `0x140004B07` `LEA R11,[RSP + 0x40]`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
R11 = COPY(unique_9D00:8)
```

### `0x140004B0C` `MOV RBX,qword ptr [R11 + 0x40]`

```text
unique_8F00:8 = INT_ADD(R11, 0x40:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RBX = COPY(unique_23E00:8)
```

### `0x140004B10` `MOV RBP,qword ptr [R11 + 0x48]`

```text
unique_8F00:8 = INT_ADD(R11, 0x48:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RBP = COPY(unique_23E00:8)
```

### `0x140004B14` `MOV RSP,R11`

```text
RSP = COPY(R11)
```

### `0x140004B17` `POP R15`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R15 = COPY(unique_A7200:8)
```

### `0x140004B19` `POP R14`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R14 = COPY(unique_A7200:8)
```

### `0x140004B1B` `POP R12`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R12 = COPY(unique_A7200:8)
```

### `0x140004B1D` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x140004B1E` `POP RSI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RSI = COPY(unique_A7200:8)
```

### `0x140004B1F` `RET`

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
| Parameter `param_2` | `PdbFunctionType_4227` |

## Decompiled C

```c
#include "functions/FUN_140004858/FUN_140004858.h"
#include "types/builtins.h"
#include "types/pdb/crt/crt.h"
#include "functions/FUN_1400041A4/FUN_1400041A4.h"
#include "functions/FUN_140004224/FUN_140004224.h"
#include "functions/FUN_1400042BC/FUN_1400042BC.h"
#include "functions/FUN_140006AA0/FUN_140006AA0.h"
#include "functions/FUN_14000D790/FUN_14000D790.h"
#include "globals/data/_global/default.h"


/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int4 __cdecl _setmbcp_nolock(int4 param_1, ::crt::multibyte_data* param_2)

{
  uint4 uVar1;
  int4 iVar2;
  code_page_info *pcVar3;
  wchar_t* pwVar4;
  int8 iVar5;
  uint1 *puVar6;
  uint8 uVar7;
  uint1 (*pauVar8) [8];
  uint2 *puVar9;
  int4 iVar10;
  uint4 uVar11;
  uint1 (*pauVar12) [8];
  uint4 uVar13;
  uint4 uVar14;
  int1 *piVar15;
  uint1 uVar16;
  undefined1 axStack_68 [32];
  undefined8 local_48;
  uint1 local_38 [16];
  uint8 local_30;

  local_30 = recode_global___security_cookie ^ reinterpret_cast<uint8>(axStack_68);
  local_48 = 0;
  local_38[0] = 0;
  local_38[1] = 0;
  local_38[2] = 0;
  local_38[3] = 0;
  local_38[4] = 0;
  local_38[5] = 0;
  local_38[6] = 0;
  local_38[7] = 0;
  local_38[8] = 0;
  local_38[9] = 0;
  local_38[10] = 0;
  local_38[0xb] = 0;
  uVar1 = getSystemCP(param_1);
  if (uVar1 == 0) {
code_r0x000140004af0:
    setSBCS(param_2);
    return 0;
  }
  uVar14 = 0;
  pcVar3 = __rgcode_page_info;
  iVar10 = 1;
  do {
    if (pcVar3->code_page == uVar1) {
      memset();
      piVar15 = __rgctypeflag;
      iVar5 = 4;
      pauVar12 = __rgcode_page_info[uVar14].rgrange;
      do {
        uVar16 = (*pauVar12)[0];
        pauVar8 = pauVar12;
        while ((uVar16 != 0 && ((*pauVar8)[1] != 0))) {
          uVar16 = (*pauVar8)[0];
          uVar11 = (uint4)uVar16;
          if (uVar16 <= (*pauVar8)[1]) {
            uVar13 = (uint4)uVar16;
            do {
              uVar13 = uVar13 + 1;
              if (0x100 < uVar13) break;
              uVar11 = uVar11 + 1;
              param_2->mbctype[uVar13] = param_2->mbctype[uVar13] | *piVar15;
            } while (uVar11 <= (*pauVar8)[1]);
          }
          pauVar8 = (uint1 (*) [8])(*pauVar8 + 2);
          uVar16 = (*pauVar8)[0];
        }
        pauVar12 = pauVar12 + 1;
        piVar15 = piVar15 + 1;
        iVar5 = iVar5 + -1;
      } while (iVar5 != 0);
      param_2->mbcodepage = uVar1;
      param_2->ismbcodepage = 1;
      if (uVar1 == 0x3a4) {
        pwVar4 = _mb_locale_names[0];
      }
      else if (uVar1 == 0x3a8) {
        pwVar4 = _mb_locale_names[1];
      }
      else if (uVar1 == 0x3b5) {
        pwVar4 = _mb_locale_names[2];
      }
      else {
        pwVar4 = 0;
        if (uVar1 == 0x3b6) {
          pwVar4 = _mb_locale_names[3];
        }
      }
      param_2->mblocalename = pwVar4;
      puVar9 = param_2->mbulinfo;
      iVar5 = 6;
      do {
        *puVar9 = *(uint2 *)(((uint8)uVar14 * 0x30 - (int8)param_2) + 0x140019628 + (int8)puVar9);
        puVar9 = puVar9 + 1;
        iVar5 = iVar5 + -1;
      } while (iVar5 != 0);
      goto code_r0x000140004ae6;
    }
    uVar14 = uVar14 + 1;
    pcVar3 = pcVar3 + 1;
  } while (uVar14 < 5);
  if ((uVar1 == 65000) || (iVar2 = __imp_IsValidCodePage(uVar1 & 0xffff), iVar2 == 0)) {
    return -1;
  }
  if (uVar1 == 0xfde9) {
    param_2->mbcodepage = 0xfde9;
    param_2->ismbcodepage = 0;
    param_2->mblocalename = 0;
    param_2->mbctype[0] = 0;
    param_2->mbctype[1] = 0;
    param_2->mbctype[2] = 0;
    param_2->mbctype[3] = 0;
    param_2->mbctype[4] = 0;
    param_2->mbctype[5] = 0;
  }
  else {
    iVar2 = __imp_GetCPInfo(uVar1,&local_48);
    if (iVar2 == 0) {
      if (fSystemSet == 0) {
        return -1;
      }
      goto code_r0x000140004af0;
    }
    memset();
    param_2->mbcodepage = uVar1;
    param_2->mblocalename = 0;
    if ((int4)local_48 == 2) {
      puVar6 = (uint1 *)((int8)&local_48 + 6);
      uVar16 = re::subpiece<6U, 1U>(local_48);
      while ((uVar16 != 0 && (puVar6[1] != 0))) {
        uVar16 = *puVar6;
        if ((uint4)uVar16 <= (uint4)puVar6[1]) {
          uVar1 = (uint4)uVar16;
          uVar7 = (uint8)(((uint4)puVar6[1] - (uint4)uVar16) + 1);
          do {
            uVar1 = uVar1 + 1;
            param_2->mbctype[uVar1] = param_2->mbctype[uVar1] | 4;
            uVar7 = uVar7 - 1;
          } while (uVar7 != 0);
        }
        puVar6 = puVar6 + 2;
        uVar16 = *puVar6;
      }
      puVar6 = param_2->mbctype + 2;
      iVar5 = 0xfe;
      do {
        *puVar6 = *puVar6 | 8;
        puVar6 = puVar6 + 1;
        iVar5 = iVar5 + -1;
      } while (iVar5 != 0);
      iVar2 = param_2->mbcodepage;
      if (iVar2 == 0x3a4) {
        pwVar4 = _mb_locale_names[0];
      }
      else if (iVar2 == 0x3a8) {
        pwVar4 = _mb_locale_names[1];
      }
      else if (iVar2 == 0x3b5) {
        pwVar4 = _mb_locale_names[2];
      }
      else if (iVar2 == 0x3b6) {
        pwVar4 = _mb_locale_names[3];
      }
      else {
        pwVar4 = 0;
      }
      param_2->mblocalename = pwVar4;
    }
    else {
      iVar10 = 0;
    }
    param_2->ismbcodepage = iVar10;
  }
  puVar9 = param_2->mbulinfo;
  for (iVar5 = 6; iVar5 != 0; iVar5 = iVar5 + -1) {
    *puVar9 = 0;
    puVar9 = puVar9 + 1;
  }
code_r0x000140004ae6:
  setSBUpLow(param_2);
  return 0;
}
```
