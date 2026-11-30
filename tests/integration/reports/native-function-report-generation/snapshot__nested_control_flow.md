# Function `snapshot::nested_control_flow` at `0x140001720`

## Function information

- **Entry address:** `0x140001720`
- **Name:** `snapshot::nested_control_flow`
- **Namespace:** `snapshot`
- **Signature:** `uint4 __cdecl nested_control_flow(uint4 param_1)`
- **Body ranges:** `0x140001720-0x14000182B`
- **Body address count:** `268`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [snapshot__nested_leaf.md](snapshot__nested_leaf.md) — `snapshot::nested_leaf` at `0x1400016D0`

### Calling functions

- [fixture_entry.md](fixture_entry.md) — `fixture_entry` at `0x140001C30`

</details>

## Low p-code

- **Original instructions:** `91`
- **P-code instructions (operations):** `448`

<details>
<summary>Expand low p-code</summary>

### `0x140001720` `MOV qword ptr [RSP + 0x10],RBX`

```text
unique_9D00:8 = INT_ADD(0x10:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140001725` `MOV qword ptr [RSP + 0x18],RBP`

```text
unique_9D00:8 = INT_ADD(0x18:8, RSP)
unique_D500:8 = COPY(RBP)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000172A` `MOV qword ptr [RSP + 0x20],RSI`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000172F` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140001730` `PUSH R12`

```text
unique_4F900:8 = COPY(R12)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140001732` `PUSH R13`

```text
unique_4F900:8 = COPY(R13)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140001734` `PUSH R14`

```text
unique_4F900:8 = COPY(R14)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140001736` `PUSH R15`

```text
unique_4F900:8 = COPY(R15)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140001738` `SUB RSP,0x20`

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

### `0x14000173C` `MOV R13D,0x1`

```text
R13 = COPY(0x1:8)
```

### `0x140001742` `MOV R14D,ECX`

```text
R14D = COPY(ECX)
R14 = INT_ZEXT(R14D)
```

### `0x140001745` `SUB R13D,ECX`

```text
CF = INT_LESS(R13D, ECX)
OF = INT_SBORROW(R13D, ECX)
R13D = INT_SUB(R13D, ECX)
R13 = INT_ZEXT(R13D)
SF = INT_SLESS(R13D, 0x0:4)
ZF = INT_EQUAL(R13D, 0x0:4)
unique_58300:4 = INT_AND(R13D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001748` `MOV EBX,ECX`

```text
EBX = COPY(ECX)
RBX = INT_ZEXT(EBX)
```

### `0x14000174A` `MOV dword ptr [RSP + 0x50],R13D`

```text
unique_9D00:8 = INT_ADD(0x50:8, RSP)
unique_D400:4 = COPY(R13D)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x14000174F` `MOV EBP,ECX`

```text
EBP = COPY(ECX)
RBP = INT_ZEXT(EBP)
```

### `0x140001751` `TEST BPL,0x1`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D2700:1 = INT_AND(BPL, 0x1:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001755` `JZ 0x1400017c0`

```text
CBRANCH(ram[0x1400017C0]:8, ZF)
```

### `0x140001757` `MOV EDX,R13D`

```text
EDX = COPY(R13D)
RDX = INT_ZEXT(EDX)
```

### `0x14000175A` `MOV ESI,EBP`

```text
ESI = COPY(EBP)
RSI = INT_ZEXT(ESI)
```

### `0x14000175C` `SUB ESI,R14D`

```text
CF = INT_LESS(ESI, R14D)
OF = INT_SBORROW(ESI, R14D)
ESI = INT_SUB(ESI, R14D)
RSI = INT_ZEXT(ESI)
SF = INT_SLESS(ESI, 0x0:4)
ZF = INT_EQUAL(ESI, 0x0:4)
unique_58300:4 = INT_AND(ESI, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000175F` `ADD EDX,EBP`

```text
CF = INT_CARRY(EDX, EBP)
OF = INT_SCARRY(EDX, EBP)
EDX = INT_ADD(EDX, EBP)
RDX = INT_ZEXT(EDX)
SF = INT_SLESS(EDX, 0x0:4)
ZF = INT_EQUAL(EDX, 0x0:4)
unique_58300:4 = INT_AND(EDX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001761` `LEA ECX,[RSI + RBX*0x1]`

```text
unique_9300:8 = INT_MULT(RBX, 0x1:8)
unique_9500:8 = INT_ADD(RSI, unique_9300:8)
ECX = SUBPIECE(unique_9500:8, 0x0:4)
RCX = INT_ZEXT(ECX)
```

### `0x140001764` `CALL 0x1400016d0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001769:8)
CALL(ram[0x1400016D0]:8)
```

### `0x140001769` `MOV R15D,EAX`

```text
R15D = COPY(EAX)
R15 = INT_ZEXT(R15D)
```

### `0x14000176C` `LEA R13,[0x140015b00]`

```text
R13 = COPY(0x140015B00:8)
```

### `0x140001773` `SUB R15D,R14D`

```text
CF = INT_LESS(R15D, R14D)
OF = INT_SBORROW(R15D, R14D)
R15D = INT_SUB(R15D, R14D)
R15 = INT_ZEXT(R15D)
SF = INT_SLESS(R15D, 0x0:4)
ZF = INT_EQUAL(R15D, 0x0:4)
unique_58300:4 = INT_AND(R15D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001776` `MOV R12D,EAX`

```text
R12D = COPY(EAX)
R12 = INT_ZEXT(R12D)
```

### `0x140001779` `SUB ESI,R14D`

```text
CF = INT_LESS(ESI, R14D)
OF = INT_SBORROW(ESI, R14D)
ESI = INT_SUB(ESI, R14D)
RSI = INT_ZEXT(ESI)
SF = INT_SLESS(ESI, 0x0:4)
ZF = INT_EQUAL(ESI, 0x0:4)
unique_58300:4 = INT_AND(ESI, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000177C` `MOV EDI,R14D`

```text
EDI = COPY(R14D)
RDI = INT_ZEXT(EDI)
```

### `0x14000177F` `NOP`

```text
<instruction has no p-code operations>
```

### `0x140001780` `LEA ECX,[R15 + RDI*0x1]`

```text
unique_9300:8 = INT_MULT(RDI, 0x1:8)
unique_9500:8 = INT_ADD(R15, unique_9300:8)
ECX = SUBPIECE(unique_9500:8, 0x0:4)
RCX = INT_ZEXT(ECX)
```

### `0x140001784` `ADD ECX,EBX`

```text
CF = INT_CARRY(ECX, EBX)
OF = INT_SCARRY(ECX, EBX)
ECX = INT_ADD(ECX, EBX)
RCX = INT_ZEXT(ECX)
SF = INT_SLESS(ECX, 0x0:4)
ZF = INT_EQUAL(ECX, 0x0:4)
unique_58300:4 = INT_AND(ECX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001786` `TEST CL,0x2`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D2700:1 = INT_AND(CL, 0x2:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001789` `JZ 0x14000179e`

```text
CBRANCH(ram[0x14000179E]:8, ZF)
```

### `0x14000178B` `MOV ECX,EDI`

```text
ECX = COPY(EDI)
RCX = INT_ZEXT(ECX)
```

### `0x14000178D` `MOV EDX,EDI`

```text
EDX = COPY(EDI)
RDX = INT_ZEXT(EDX)
```

### `0x14000178F` `SUB ECX,R14D`

```text
CF = INT_LESS(ECX, R14D)
OF = INT_SBORROW(ECX, R14D)
ECX = INT_SUB(ECX, R14D)
RCX = INT_ZEXT(ECX)
SF = INT_SLESS(ECX, 0x0:4)
ZF = INT_EQUAL(ECX, 0x0:4)
unique_58300:4 = INT_AND(ECX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001792` `XOR ECX,R12D`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
ECX = INT_XOR(ECX, R12D)
RCX = INT_ZEXT(ECX)
SF = INT_SLESS(ECX, 0x0:4)
ZF = INT_EQUAL(ECX, 0x0:4)
unique_58300:4 = INT_AND(ECX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001795` `CALL 0x1400016d0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000179A:8)
CALL(ram[0x1400016D0]:8)
```

### `0x14000179A` `ADD EBX,EAX`

```text
CF = INT_CARRY(EBX, EAX)
OF = INT_SCARRY(EBX, EAX)
EBX = INT_ADD(EBX, EAX)
RBX = INT_ZEXT(EBX)
SF = INT_SLESS(EBX, 0x0:4)
ZF = INT_EQUAL(EBX, 0x0:4)
unique_58300:4 = INT_AND(EBX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000179C` `JMP 0x1400017ad`

```text
BRANCH(ram[0x1400017AD]:8)
```

### `0x14000179E` `LEA EAX,[RSI + RDI*0x1]`

```text
unique_9300:8 = INT_MULT(RDI, 0x1:8)
unique_9500:8 = INT_ADD(RSI, unique_9300:8)
EAX = SUBPIECE(unique_9500:8, 0x0:4)
RAX = INT_ZEXT(EAX)
```

### `0x1400017A1` `AND EAX,0x3`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EAX = INT_AND(EAX, 0x3:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400017A4` `MOV RAX,qword ptr [R13 + RAX*0x8]`

```text
unique_A200:8 = INT_MULT(RAX, 0x8:8)
unique_A400:8 = INT_ADD(R13, unique_A200:8)
unique_23E00:8 = LOAD(ram, unique_A400:8)
RAX = COPY(unique_23E00:8)
```

### `0x1400017A9` `CALL RAX`

```text
unique_75000:8 = COPY(RAX)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400017AB:8)
CALLIND(unique_75000:8)
```

### `0x1400017AB` `XOR EBX,EAX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EBX = INT_XOR(EBX, EAX)
RBX = INT_ZEXT(EBX)
SF = INT_SLESS(EBX, 0x0:4)
ZF = INT_EQUAL(EBX, 0x0:4)
unique_58300:4 = INT_AND(EBX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400017AD` `INC EDI`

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

### `0x1400017AF` `MOV EAX,EDI`

```text
EAX = COPY(EDI)
RAX = INT_ZEXT(EAX)
```

### `0x1400017B1` `SUB EAX,R14D`

```text
CF = INT_LESS(EAX, R14D)
OF = INT_SBORROW(EAX, R14D)
EAX = INT_SUB(EAX, R14D)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400017B4` `CMP EAX,0x3`

```text
unique_78B00:4 = COPY(EAX)
CF = INT_LESS(unique_78B00:4, 0x3:4)
OF = INT_SBORROW(unique_78B00:4, 0x3:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x3:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400017B7` `JC 0x140001780`

```text
CBRANCH(ram[0x140001780]:8, CF)
```

### `0x1400017B9` `MOV R13D,dword ptr [RSP + 0x50]`

```text
unique_9D00:8 = INT_ADD(0x50:8, RSP)
unique_23D00:4 = LOAD(ram, unique_9D00:8)
R13D = COPY(unique_23D00:4)
R13 = INT_ZEXT(R13D)
```

### `0x1400017BE` `JMP 0x1400017ee`

```text
BRANCH(ram[0x1400017EE]:8)
```

### `0x1400017C0` `XOR ESI,ESI`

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

### `0x1400017C2` `MOV EDI,0x1`

```text
RDI = COPY(0x1:8)
```

### `0x1400017C7` `TEST EBX,EDI`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3300:4 = INT_AND(EBX, EDI)
SF = INT_SLESS(unique_D3300:4, 0x0:4)
ZF = INT_EQUAL(unique_D3300:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D3300:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400017C9` `JZ 0x1400017d9`

```text
CBRANCH(ram[0x1400017D9]:8, ZF)
```

### `0x1400017CB` `LEA EDX,[RSI + 0x2]`

```text
unique_8F00:8 = INT_ADD(RSI, 0x2:8)
EDX = SUBPIECE(unique_8F00:8, 0x0:4)
RDX = INT_ZEXT(EDX)
```

### `0x1400017CE` `MOV ECX,EBP`

```text
ECX = COPY(EBP)
RCX = INT_ZEXT(ECX)
```

### `0x1400017D0` `CALL 0x1400016d0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400017D5:8)
CALL(ram[0x1400016D0]:8)
```

### `0x1400017D5` `ADD EBX,EAX`

```text
CF = INT_CARRY(EBX, EAX)
OF = INT_SCARRY(EBX, EAX)
EBX = INT_ADD(EBX, EAX)
RBX = INT_ZEXT(EBX)
SF = INT_SLESS(EBX, 0x0:4)
ZF = INT_EQUAL(EBX, 0x0:4)
unique_58300:4 = INT_AND(EBX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400017D7` `JMP 0x1400017e5`

```text
BRANCH(ram[0x1400017E5]:8)
```

### `0x1400017D9` `LEA ECX,[RSI + RBX*0x1]`

```text
unique_9300:8 = INT_MULT(RBX, 0x1:8)
unique_9500:8 = INT_ADD(RSI, unique_9300:8)
ECX = SUBPIECE(unique_9500:8, 0x0:4)
RCX = INT_ZEXT(ECX)
```

### `0x1400017DC` `MOV EDX,EBP`

```text
EDX = COPY(EBP)
RDX = INT_ZEXT(EDX)
```

### `0x1400017DE` `CALL 0x1400016d0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400017E3:8)
CALL(ram[0x1400016D0]:8)
```

### `0x1400017E3` `XOR EBX,EAX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EBX = INT_XOR(EBX, EAX)
RBX = INT_ZEXT(EBX)
SF = INT_SLESS(EBX, 0x0:4)
ZF = INT_EQUAL(EBX, 0x0:4)
unique_58300:4 = INT_AND(EBX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400017E5` `INC ESI`

```text
OF = INT_SCARRY(ESI, 0x1:4)
ESI = INT_ADD(ESI, 0x1:4)
RSI = INT_ZEXT(ESI)
SF = INT_SLESS(ESI, 0x0:4)
ZF = INT_EQUAL(ESI, 0x0:4)
unique_58300:4 = INT_AND(ESI, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400017E7` `ROL EDI,0x1`

```text
CF = INT_SLESS(EDI, 0x0:4)
unique_B8600:4 = INT_LEFT(EDI, 0x1:4)
unique_B8700:4 = INT_ZEXT(CF)
EDI = INT_OR(unique_B8600:4, unique_B8700:4)
unique_B8900:1 = INT_SLESS(EDI, 0x0:4)
OF = INT_XOR(CF, unique_B8900:1)
RDI = INT_ZEXT(EDI)
```

### `0x1400017E9` `CMP ESI,0x2`

```text
unique_78B00:4 = COPY(ESI)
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

### `0x1400017EC` `JC 0x1400017c7`

```text
CBRANCH(ram[0x1400017C7]:8, CF)
```

### `0x1400017EE` `MOV EAX,R14D`

```text
EAX = COPY(R14D)
RAX = INT_ZEXT(EAX)
```

### `0x1400017F1` `CMP EBX,0x80000000`

```text
unique_78200:4 = COPY(EBX)
CF = INT_LESS(unique_78200:4, 0x80000000:4)
OF = INT_SBORROW(unique_78200:4, 0x80000000:4)
unique_78400:4 = INT_SUB(unique_78200:4, 0x80000000:4)
SF = INT_SLESS(unique_78400:4, 0x0:4)
ZF = INT_EQUAL(unique_78400:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400017F7` `JBE 0x1400017fe`

```text
unique_25100:1 = BOOL_OR(CF, ZF)
CBRANCH(ram[0x1400017FE]:8, unique_25100:1)
```

### `0x1400017F9` `SHR EBX,0x1`

```text
unique_CE300:4 = INT_AND(EBX, 0x1:4)
CF = INT_NOTEQUAL(unique_CE300:4, 0x0:4)
OF = INT_SLESS(EBX, 0x0:4)
EBX = INT_RIGHT(EBX, 0x1:4)
RBX = INT_ZEXT(EBX)
SF = INT_SLESS(EBX, 0x0:4)
ZF = INT_EQUAL(EBX, 0x0:4)
unique_58300:4 = INT_AND(EBX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400017FB` `XOR EBX,R14D`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EBX = INT_XOR(EBX, R14D)
RBX = INT_ZEXT(EBX)
SF = INT_SLESS(EBX, 0x0:4)
ZF = INT_EQUAL(EBX, 0x0:4)
unique_58300:4 = INT_AND(EBX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400017FE` `INC EBP`

```text
OF = INT_SCARRY(EBP, 0x1:4)
EBP = INT_ADD(EBP, 0x1:4)
RBP = INT_ZEXT(EBP)
SF = INT_SLESS(EBP, 0x0:4)
ZF = INT_EQUAL(EBP, 0x0:4)
unique_58300:4 = INT_AND(EBP, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001800` `MOV ECX,EBP`

```text
ECX = COPY(EBP)
RCX = INT_ZEXT(ECX)
```

### `0x140001802` `SUB ECX,EAX`

```text
CF = INT_LESS(ECX, EAX)
OF = INT_SBORROW(ECX, EAX)
ECX = INT_SUB(ECX, EAX)
RCX = INT_ZEXT(ECX)
SF = INT_SLESS(ECX, 0x0:4)
ZF = INT_EQUAL(ECX, 0x0:4)
unique_58300:4 = INT_AND(ECX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001804` `CMP ECX,0x3`

```text
unique_78B00:4 = COPY(ECX)
CF = INT_LESS(unique_78B00:4, 0x3:4)
OF = INT_SBORROW(unique_78B00:4, 0x3:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x3:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001807` `JC 0x140001751`

```text
CBRANCH(ram[0x140001751]:8, CF)
```

### `0x14000180D` `MOV RBP,qword ptr [RSP + 0x60]`

```text
unique_9D00:8 = INT_ADD(0x60:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBP = COPY(unique_23E00:8)
```

### `0x140001812` `MOV EAX,EBX`

```text
EAX = COPY(EBX)
RAX = INT_ZEXT(EAX)
```

### `0x140001814` `MOV RBX,qword ptr [RSP + 0x58]`

```text
unique_9D00:8 = INT_ADD(0x58:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x140001819` `MOV RSI,qword ptr [RSP + 0x68]`

```text
unique_9D00:8 = INT_ADD(0x68:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RSI = COPY(unique_23E00:8)
```

### `0x14000181E` `ADD RSP,0x20`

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

### `0x140001822` `POP R15`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R15 = COPY(unique_A7200:8)
```

### `0x140001824` `POP R14`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R14 = COPY(unique_A7200:8)
```

### `0x140001826` `POP R13`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R13 = COPY(unique_A7200:8)
```

### `0x140001828` `POP R12`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R12 = COPY(unique_A7200:8)
```

### `0x14000182A` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x14000182B` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1`<br>Return type | [`uint4`](types/uint4.md) |

## Decompiled C

```c
#include "functions/FUN_140001720/FUN_140001720.h"
#include "types/builtins.h"
#include "functions/FUN_1400016D0/FUN_1400016D0.h"
#include "globals/rdata/engine/default.h"

namespace snapshot {

uint4 __cdecl nested_control_flow(uint4 param_1)

{
  uint4 uVar1;
  uint4 uVar2;
  uint4 uVar3;
  uint4 uVar4;
  uint4 uVar5;

  uVar4 = param_1;
  uVar3 = param_1;
  do {
    if ((uVar4 & 1) == 0) {
      uVar1 = 0;
      uVar5 = 1;
      do {
        if ((uVar3 & uVar5) == 0) {
          uVar2 = snapshot::nested_leaf(uVar1 + uVar3,uVar4);
          uVar3 = uVar3 ^ uVar2;
        }
        else {
          uVar2 = snapshot::nested_leaf(uVar4,uVar1 + 2);
          uVar3 = uVar3 + uVar2;
        }
        uVar1 = uVar1 + 1;
        uVar5 = uVar5 << 1 | (uint4)((int4)uVar5 < 0);
      } while (uVar1 < 2);
    }
    else {
      uVar1 = snapshot::nested_leaf((uVar4 - param_1) + uVar3,(1 - param_1) + uVar4);
      uVar5 = param_1;
      do {
        uVar2 = (uVar1 - param_1) + uVar5 + uVar3;
        if ((uVar2 & 2) == 0) {
          uVar2 = (*_rdataengine[((uVar4 - param_1) - param_1) + uVar5 & 3])(uVar2);
          uVar3 = uVar3 ^ uVar2;
        }
        else {
          uVar2 = snapshot::nested_leaf(uVar5 - param_1 ^ uVar1,uVar5);
          uVar3 = uVar3 + uVar2;
        }
        uVar5 = uVar5 + 1;
      } while (uVar5 - param_1 < 3);
    }
    if (0x80000000 < uVar3) {
      uVar3 = uVar3 >> 1 ^ param_1;
    }
    uVar4 = uVar4 + 1;
  } while (uVar4 - param_1 < 3);
  return uVar3;
}
} // namespace snapshot
```
