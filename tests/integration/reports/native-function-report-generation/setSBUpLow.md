# Function `setSBUpLow` at `0x1400042BC`

## Function information

- **Entry address:** `0x1400042BC`
- **Name:** `setSBUpLow`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl setSBUpLow(::crt::multibyte_data* param_1)`
- **Body ranges:** `0x1400042BC-0x1400044B0`
- **Body address count:** `501`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `3`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [acrt__GetStringTypeA.md](acrt__GetStringTypeA.md) — `acrt::GetStringTypeA` at `0x140004E74`
- [acrt__LCMapStringA.md](acrt__LCMapStringA.md) — `LCMapStringA` at `0x1400058F8`
- [__security_check_cookie.md](__security_check_cookie.md) — `__security_check_cookie` at `0x14000D790`

### Calling functions

- [_setmbcp_nolock.md](_setmbcp_nolock.md) — `_setmbcp_nolock` at `0x140004858`

</details>

## Low p-code

- **Original instructions:** `132`
- **P-code instructions (operations):** `635`

<details>
<summary>Expand low p-code</summary>

### `0x1400042BC` `MOV qword ptr [RSP + 0x10],RBX`

```text
unique_9D00:8 = INT_ADD(0x10:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x1400042C1` `MOV qword ptr [RSP + 0x18],RDI`

```text
unique_9D00:8 = INT_ADD(0x18:8, RSP)
unique_D500:8 = COPY(RDI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x1400042C6` `PUSH RBP`

```text
unique_4F900:8 = COPY(RBP)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400042C7` `LEA RBP,[RSP + -0x680]`

```text
unique_A600:8 = INT_ADD(0xFFFFFFFFFFFFF980:8, RSP)
RBP = COPY(unique_A600:8)
```

### `0x1400042CF` `SUB RSP,0x780`

```text
CF = INT_LESS(RSP, 0x780:8)
OF = INT_SBORROW(RSP, 0x780:8)
RSP = INT_SUB(RSP, 0x780:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400042D6` `MOV RAX,qword ptr [0x1400197e0]`

```text
RAX = COPY(ram[0x1400197E0]:8)
```

### `0x1400042DD` `XOR RAX,RSP`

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

### `0x1400042E0` `MOV qword ptr [RBP + 0x670],RAX`

```text
unique_9100:8 = INT_ADD(RBP, 0x670:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9100:8, unique_D500:8)
```

### `0x1400042E7` `XOR EAX,EAX`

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

### `0x1400042E9` `MOV RDI,RCX`

```text
RDI = COPY(RCX)
```

### `0x1400042EC` `MOV ECX,dword ptr [RCX + 0x4]`

```text
unique_8F00:8 = INT_ADD(RCX, 0x4:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x1400042EF` `XORPS XMM0, XMM0`

```text
XMM0_Da = INT_XOR(XMM0_Da, XMM0_Da)
XMM0_Db = INT_XOR(XMM0_Db, XMM0_Db)
XMM0_Dc = INT_XOR(XMM0_Dc, XMM0_Dc)
XMM0_Dd = INT_XOR(XMM0_Dd, XMM0_Dd)
```

### `0x1400042F2` `MOV dword ptr [RSP + 0x60],EAX`

```text
unique_9D00:8 = INT_ADD(0x60:8, RSP)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x1400042F6` `MOVUPS xmmword ptr [RSP + 0x50], XMM0`

```text
unique_9D00:8 = INT_ADD(0x50:8, RSP)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_9D00:8, unique_D700:16)
```

### `0x1400042FB` `CMP ECX,0xfde9`

```text
unique_78200:4 = COPY(ECX)
CF = INT_LESS(unique_78200:4, 0xFDE9:4)
OF = INT_SBORROW(unique_78200:4, 0xFDE9:4)
unique_78400:4 = INT_SUB(unique_78200:4, 0xFDE9:4)
SF = INT_SLESS(unique_78400:4, 0x0:4)
ZF = INT_EQUAL(unique_78400:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004301` `JZ 0x14000444e`

```text
CBRANCH(ram[0x14000444E]:8, ZF)
```

### `0x140004307` `LEA RDX,[RSP + 0x50]`

```text
unique_9D00:8 = INT_ADD(0x50:8, RSP)
RDX = COPY(unique_9D00:8)
```

### `0x14000430C` `CALL qword ptr [0x14000e128]`

```text
unique_75000:8 = COPY(ram[0x14000E128]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004312:8)
CALLIND(unique_75000:8)
```

### `0x140004312` `TEST EAX,EAX`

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

### `0x140004314` `JZ 0x14000444e`

```text
CBRANCH(ram[0x14000444E]:8, ZF)
```

### `0x14000431A` `XOR EAX,EAX`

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

### `0x14000431C` `LEA RCX,[RSP + 0x70]`

```text
unique_9D00:8 = INT_ADD(0x70:8, RSP)
RCX = COPY(unique_9D00:8)
```

### `0x140004321` `MOV EBX,0x100`

```text
RBX = COPY(0x100:8)
```

### `0x140004326` `MOV byte ptr [RCX],AL`

```text
unique_D200:1 = COPY(AL)
STORE(ram, RCX, unique_D200:1)
```

### `0x140004328` `INC EAX`

```text
OF = INT_SCARRY(EAX, 0x1:4)
EAX = INT_ADD(EAX, 0x1:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000432A` `INC RCX`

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

### `0x14000432D` `CMP EAX,EBX`

```text
unique_7A300:4 = COPY(EBX)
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

### `0x14000432F` `JC 0x140004326`

```text
CBRANCH(ram[0x140004326]:8, CF)
```

### `0x140004331` `MOV AL,byte ptr [RSP + 0x56]`

```text
unique_9D00:8 = INT_ADD(0x56:8, RSP)
unique_23B00:1 = LOAD(ram, unique_9D00:8)
AL = COPY(unique_23B00:1)
```

### `0x140004335` `LEA RDX,[RSP + 0x56]`

```text
unique_9D00:8 = INT_ADD(0x56:8, RSP)
RDX = COPY(unique_9D00:8)
```

### `0x14000433A` `MOV byte ptr [RSP + 0x70],0x20`

```text
unique_9D00:8 = INT_ADD(0x70:8, RSP)
unique_D200:1 = COPY(0x20:1)
STORE(ram, unique_9D00:8, unique_D200:1)
```

### `0x14000433F` `JMP 0x140004361`

```text
BRANCH(ram[0x140004361]:8)
```

### `0x140004341` `MOVZX R8D,byte ptr [RDX + 0x1]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x1:8)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
R8D = INT_ZEXT(unique_23B00:1)
R8 = INT_ZEXT(R8D)
```

### `0x140004346` `MOVZX ECX,AL`

```text
ECX = INT_ZEXT(AL)
RCX = INT_ZEXT(ECX)
```

### `0x140004349` `JMP 0x140004356`

```text
BRANCH(ram[0x140004356]:8)
```

### `0x14000434B` `CMP ECX,EBX`

```text
unique_7A300:4 = COPY(EBX)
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

### `0x14000434D` `JNC 0x14000435b`

```text
unique_24D00:1 = BOOL_NEGATE(CF)
CBRANCH(ram[0x14000435B]:8, unique_24D00:1)
```

### `0x14000434F` `MOV byte ptr [RSP + RCX*0x1 + 0x70],0x20`

```text
unique_9E00:8 = INT_ADD(0x70:8, RSP)
unique_9F00:8 = INT_MULT(RCX, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D200:1 = COPY(0x20:1)
STORE(ram, unique_A100:8, unique_D200:1)
```

### `0x140004354` `INC ECX`

```text
OF = INT_SCARRY(ECX, 0x1:4)
ECX = INT_ADD(ECX, 0x1:4)
RCX = INT_ZEXT(ECX)
SF = INT_SLESS(ECX, 0x0:4)
ZF = INT_EQUAL(ECX, 0x0:4)
unique_58300:4 = INT_AND(ECX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004356` `CMP ECX,R8D`

```text
unique_7A300:4 = COPY(R8D)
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

### `0x140004359` `JBE 0x14000434b`

```text
unique_25100:1 = BOOL_OR(CF, ZF)
CBRANCH(ram[0x14000434B]:8, unique_25100:1)
```

### `0x14000435B` `ADD RDX,0x2`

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

### `0x14000435F` `MOV AL,byte ptr [RDX]`

```text
unique_23B00:1 = LOAD(ram, RDX)
AL = COPY(unique_23B00:1)
```

### `0x140004361` `TEST AL,AL`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D2F00:1 = INT_AND(AL, AL)
SF = INT_SLESS(unique_D2F00:1, 0x0:1)
ZF = INT_EQUAL(unique_D2F00:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2F00:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004363` `JNZ 0x140004341`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140004341]:8, unique_24F00:1)
```

### `0x140004365` `MOV EAX,dword ptr [RDI + 0x4]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x4:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140004368` `LEA R8,[RSP + 0x70]`

```text
unique_9D00:8 = INT_ADD(0x70:8, RSP)
R8 = COPY(unique_9D00:8)
```

### `0x14000436D` `AND dword ptr [RSP + 0x30],0x0`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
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

### `0x140004372` `MOV R9D,EBX`

```text
R9D = COPY(EBX)
R9 = INT_ZEXT(R9D)
```

### `0x140004375` `MOV dword ptr [RSP + 0x28],EAX`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140004379` `MOV EDX,0x1`

```text
RDX = COPY(0x1:8)
```

### `0x14000437E` `LEA RAX,[RBP + 0x270]`

```text
unique_9100:8 = INT_ADD(RBP, 0x270:8)
RAX = COPY(unique_9100:8)
```

### `0x140004385` `XOR ECX,ECX`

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

### `0x140004387` `MOV qword ptr [RSP + 0x20],RAX`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000438C` `CALL 0x140004e74`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004391:8)
CALL(ram[0x140004E74]:8)
```

### `0x140004391` `AND dword ptr [RSP + 0x40],0x0`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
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

### `0x140004396` `LEA R9,[RSP + 0x70]`

```text
unique_9D00:8 = INT_ADD(0x70:8, RSP)
R9 = COPY(unique_9D00:8)
```

### `0x14000439B` `MOV EAX,dword ptr [RDI + 0x4]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x4:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000439E` `MOV R8D,EBX`

```text
R8D = COPY(EBX)
R8 = INT_ZEXT(R8D)
```

### `0x1400043A1` `MOV RDX,qword ptr [RDI + 0x220]`

```text
unique_9100:8 = INT_ADD(RDI, 0x220:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RDX = COPY(unique_23E00:8)
```

### `0x1400043A8` `XOR ECX,ECX`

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

### `0x1400043AA` `MOV dword ptr [RSP + 0x38],EAX`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x1400043AE` `LEA RAX,[RBP + 0x70]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x70:8)
RAX = COPY(unique_8F00:8)
```

### `0x1400043B2` `MOV dword ptr [RSP + 0x30],EBX`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D400:4 = COPY(EBX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x1400043B6` `MOV qword ptr [RSP + 0x28],RAX`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x1400043BB` `MOV dword ptr [RSP + 0x20],EBX`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D400:4 = COPY(EBX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x1400043BF` `CALL 0x1400058f8`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400043C4:8)
CALL(ram[0x1400058F8]:8)
```

### `0x1400043C4` `AND dword ptr [RSP + 0x40],0x0`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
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

### `0x1400043C9` `LEA R9,[RSP + 0x70]`

```text
unique_9D00:8 = INT_ADD(0x70:8, RSP)
R9 = COPY(unique_9D00:8)
```

### `0x1400043CE` `MOV EAX,dword ptr [RDI + 0x4]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x4:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x1400043D1` `MOV R8D,0x200`

```text
R8 = COPY(0x200:8)
```

### `0x1400043D7` `MOV RDX,qword ptr [RDI + 0x220]`

```text
unique_9100:8 = INT_ADD(RDI, 0x220:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RDX = COPY(unique_23E00:8)
```

### `0x1400043DE` `XOR ECX,ECX`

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

### `0x1400043E0` `MOV dword ptr [RSP + 0x38],EAX`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x1400043E4` `LEA RAX,[RBP + 0x170]`

```text
unique_9100:8 = INT_ADD(RBP, 0x170:8)
RAX = COPY(unique_9100:8)
```

### `0x1400043EB` `MOV dword ptr [RSP + 0x30],EBX`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D400:4 = COPY(EBX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x1400043EF` `MOV qword ptr [RSP + 0x28],RAX`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x1400043F4` `MOV dword ptr [RSP + 0x20],EBX`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D400:4 = COPY(EBX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x1400043F8` `CALL 0x1400058f8`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400043FD:8)
CALL(ram[0x1400058F8]:8)
```

### `0x1400043FD` `LEA R8,[RBP + 0x70]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x70:8)
R8 = COPY(unique_8F00:8)
```

### `0x140004401` `SUB R8,RDI`

```text
CF = INT_LESS(R8, RDI)
OF = INT_SBORROW(R8, RDI)
R8 = INT_SUB(R8, RDI)
SF = INT_SLESS(R8, 0x0:8)
ZF = INT_EQUAL(R8, 0x0:8)
unique_58300:8 = INT_AND(R8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004404` `LEA R9,[RBP + 0x170]`

```text
unique_9100:8 = INT_ADD(RBP, 0x170:8)
R9 = COPY(unique_9100:8)
```

### `0x14000440B` `SUB R9,RDI`

```text
CF = INT_LESS(R9, RDI)
OF = INT_SBORROW(R9, RDI)
R9 = INT_SUB(R9, RDI)
SF = INT_SLESS(R9, 0x0:8)
ZF = INT_EQUAL(R9, 0x0:8)
unique_58300:8 = INT_AND(R9, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000440E` `LEA RDX,[RBP + 0x270]`

```text
unique_9100:8 = INT_ADD(RBP, 0x270:8)
RDX = COPY(unique_9100:8)
```

### `0x140004415` `LEA RAX,[RDI + 0x19]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x19:8)
RAX = COPY(unique_8F00:8)
```

### `0x140004419` `TEST byte ptr [RDX],0x1`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_23B00:1 = LOAD(ram, RDX)
unique_D2700:1 = INT_AND(unique_23B00:1, 0x1:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000441C` `JZ 0x140004428`

```text
CBRANCH(ram[0x140004428]:8, ZF)
```

### `0x14000441E` `OR byte ptr [RAX],0x10`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D200:1 = LOAD(ram, RAX)
unique_D200:1 = INT_OR(unique_D200:1, 0x10:1)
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

### `0x140004421` `MOV CL,byte ptr [R8 + RAX*0x1 + -0x19]`

```text
unique_9E00:8 = INT_ADD(0xFFFFFFFFFFFFFFE7:8, R8)
unique_9F00:8 = INT_MULT(RAX, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_23B00:1 = LOAD(ram, unique_A100:8)
CL = COPY(unique_23B00:1)
```

### `0x140004426` `JMP 0x140004439`

```text
BRANCH(ram[0x140004439]:8)
```

### `0x140004428` `TEST byte ptr [RDX],0x2`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_23B00:1 = LOAD(ram, RDX)
unique_D2700:1 = INT_AND(unique_23B00:1, 0x2:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000442B` `JZ 0x140004437`

```text
CBRANCH(ram[0x140004437]:8, ZF)
```

### `0x14000442D` `OR byte ptr [RAX],0x20`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D200:1 = LOAD(ram, RAX)
unique_D200:1 = INT_OR(unique_D200:1, 0x20:1)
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

### `0x140004430` `MOV CL,byte ptr [RAX + R9*0x1 + -0x19]`

```text
unique_9E00:8 = INT_ADD(0xFFFFFFFFFFFFFFE7:8, RAX)
unique_9F00:8 = INT_MULT(R9, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_23B00:1 = LOAD(ram, unique_A100:8)
CL = COPY(unique_23B00:1)
```

### `0x140004435` `JMP 0x140004439`

```text
BRANCH(ram[0x140004439]:8)
```

### `0x140004437` `XOR CL,CL`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
CL = INT_XOR(CL, CL)
SF = INT_SLESS(CL, 0x0:1)
ZF = INT_EQUAL(CL, 0x0:1)
unique_58300:1 = INT_AND(CL, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004439` `MOV byte ptr [RAX + 0x100],CL`

```text
unique_9100:8 = INT_ADD(RAX, 0x100:8)
unique_D200:1 = COPY(CL)
STORE(ram, unique_9100:8, unique_D200:1)
```

### `0x14000443F` `ADD RDX,0x2`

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

### `0x140004443` `INC RAX`

```text
OF = INT_SCARRY(RAX, 0x1:8)
RAX = INT_ADD(RAX, 0x1:8)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004446` `SUB RBX,0x1`

```text
CF = INT_LESS(RBX, 0x1:8)
OF = INT_SBORROW(RBX, 0x1:8)
RBX = INT_SUB(RBX, 0x1:8)
SF = INT_SLESS(RBX, 0x0:8)
ZF = INT_EQUAL(RBX, 0x0:8)
unique_58300:8 = INT_AND(RBX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000444A` `JNZ 0x140004419`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140004419]:8, unique_24F00:1)
```

### `0x14000444C` `JMP 0x14000448d`

```text
BRANCH(ram[0x14000448D]:8)
```

### `0x14000444E` `XOR EDX,EDX`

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

### `0x140004450` `LEA RCX,[RDI + 0x19]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x19:8)
RCX = COPY(unique_8F00:8)
```

### `0x140004454` `MOV EBX,0x100`

```text
RBX = COPY(0x100:8)
```

### `0x140004459` `LEA R8D,[RDX + -0x61]`

```text
unique_8F00:8 = INT_ADD(RDX, 0xFFFFFFFFFFFFFF9F:8)
R8D = SUBPIECE(unique_8F00:8, 0x0:4)
R8 = INT_ZEXT(R8D)
```

### `0x14000445D` `LEA EAX,[R8 + 0x20]`

```text
unique_8F00:8 = INT_ADD(R8, 0x20:8)
EAX = SUBPIECE(unique_8F00:8, 0x0:4)
RAX = INT_ZEXT(EAX)
```

### `0x140004461` `CMP EAX,0x19`

```text
unique_78B00:4 = COPY(EAX)
CF = INT_LESS(unique_78B00:4, 0x19:4)
OF = INT_SBORROW(unique_78B00:4, 0x19:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x19:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004464` `JA 0x14000446e`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x14000446E]:8, unique_25400:1)
```

### `0x140004466` `OR byte ptr [RCX],0x10`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D200:1 = LOAD(ram, RCX)
unique_D200:1 = INT_OR(unique_D200:1, 0x10:1)
STORE(ram, RCX, unique_D200:1)
unique_D200:1 = LOAD(ram, RCX)
SF = INT_SLESS(unique_D200:1, 0x0:1)
unique_D200:1 = LOAD(ram, RCX)
ZF = INT_EQUAL(unique_D200:1, 0x0:1)
unique_D200:1 = LOAD(ram, RCX)
unique_58300:1 = INT_AND(unique_D200:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004469` `LEA EAX,[RDX + 0x20]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x20:8)
EAX = SUBPIECE(unique_8F00:8, 0x0:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000446C` `JMP 0x14000447e`

```text
BRANCH(ram[0x14000447E]:8)
```

### `0x14000446E` `CMP R8D,0x19`

```text
unique_78B00:4 = COPY(R8D)
CF = INT_LESS(unique_78B00:4, 0x19:4)
OF = INT_SBORROW(unique_78B00:4, 0x19:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x19:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004472` `JA 0x14000447c`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x14000447C]:8, unique_25400:1)
```

### `0x140004474` `OR byte ptr [RCX],0x20`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D200:1 = LOAD(ram, RCX)
unique_D200:1 = INT_OR(unique_D200:1, 0x20:1)
STORE(ram, RCX, unique_D200:1)
unique_D200:1 = LOAD(ram, RCX)
SF = INT_SLESS(unique_D200:1, 0x0:1)
unique_D200:1 = LOAD(ram, RCX)
ZF = INT_EQUAL(unique_D200:1, 0x0:1)
unique_D200:1 = LOAD(ram, RCX)
unique_58300:1 = INT_AND(unique_D200:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004477` `LEA EAX,[RDX + -0x20]`

```text
unique_8F00:8 = INT_ADD(RDX, 0xFFFFFFFFFFFFFFE0:8)
EAX = SUBPIECE(unique_8F00:8, 0x0:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000447A` `JMP 0x14000447e`

```text
BRANCH(ram[0x14000447E]:8)
```

### `0x14000447C` `XOR AL,AL`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
AL = INT_XOR(AL, AL)
SF = INT_SLESS(AL, 0x0:1)
ZF = INT_EQUAL(AL, 0x0:1)
unique_58300:1 = INT_AND(AL, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000447E` `MOV byte ptr [RCX + 0x100],AL`

```text
unique_9100:8 = INT_ADD(RCX, 0x100:8)
unique_D200:1 = COPY(AL)
STORE(ram, unique_9100:8, unique_D200:1)
```

### `0x140004484` `INC EDX`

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

### `0x140004486` `INC RCX`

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

### `0x140004489` `CMP EDX,EBX`

```text
unique_7A300:4 = COPY(EBX)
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

### `0x14000448B` `JC 0x140004459`

```text
CBRANCH(ram[0x140004459]:8, CF)
```

### `0x14000448D` `MOV RCX,qword ptr [RBP + 0x670]`

```text
unique_9100:8 = INT_ADD(RBP, 0x670:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RCX = COPY(unique_23E00:8)
```

### `0x140004494` `XOR RCX,RSP`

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

### `0x140004497` `CALL 0x14000d790`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000449C:8)
CALL(ram[0x14000D790]:8)
```

### `0x14000449C` `LEA R11,[RSP + 0x780]`

```text
unique_A600:8 = INT_ADD(0x780:8, RSP)
R11 = COPY(unique_A600:8)
```

### `0x1400044A4` `MOV RBX,qword ptr [R11 + 0x18]`

```text
unique_8F00:8 = INT_ADD(R11, 0x18:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RBX = COPY(unique_23E00:8)
```

### `0x1400044A8` `MOV RDI,qword ptr [R11 + 0x20]`

```text
unique_8F00:8 = INT_ADD(R11, 0x20:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RDI = COPY(unique_23E00:8)
```

### `0x1400044AC` `MOV RSP,R11`

```text
RSP = COPY(R11)
```

### `0x1400044AF` `POP RBP`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBP = COPY(unique_A7200:8)
```

### `0x1400044B0` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1` | `PdbFunctionType_4227` |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_1400042BC/FUN_1400042BC.h"
#include "types/builtins.h"
#include "types/pdb/crt/crt.h"
#include "types/pdb/crt/locale/locale.h"
#include "functions/FUN_140004E74/FUN_140004E74.h"
#include "functions/FUN_1400058F8/FUN_1400058F8.h"
#include "functions/FUN_14000D790/FUN_14000D790.h"
#include "globals/data/_global/default.h"


/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void_t __cdecl setSBUpLow(::crt::multibyte_data* param_1)

{
  uint1 uVar1;
  int4 iVar2;
  uint4 uVar3;
  int1 *piVar4;
  uint8 uVar5;
  uint1 *puVar6;
  uint2 *puVar7;
  int8 iVar8;
  uint1 uVar9;
  undefined1 axStackY_788 [32];
  undefined8 local_738;
  uint1 local_728 [24];
  int1 local_718 [232];
  uint1 auStack_630 [24];
  int1 local_618 [232];
  uint1 auStack_530 [24];
  int1 local_518 [256];
  uint2 local_418 [512];
  uint8 local_18;

  local_18 = recode_global___security_cookie ^ reinterpret_cast<uint8>(axStackY_788);
  local_728[8] = 0;
  local_728[9] = 0;
  local_728[10] = 0;
  local_728[0xb] = 0;
  local_738 = 0;
  local_728[0] = 0;
  local_728[1] = 0;
  local_728[2] = 0;
  local_728[3] = 0;
  local_728[4] = 0;
  local_728[5] = 0;
  local_728[6] = 0;
  local_728[7] = 0;
  if ((param_1->mbcodepage == 0xfde9) || (iVar2 = __imp_GetCPInfo(), iVar2 == 0)) {
    uVar3 = 0;
    puVar6 = param_1->mbctype;
    do {
      puVar6 = puVar6 + 1;
      if (uVar3 - 0x41 < 0x1a) {
        *puVar6 = *puVar6 | 0x10;
        uVar1 = (char)uVar3 + 0x20;
      }
      else if (uVar3 - 0x61 < 0x1a) {
        *puVar6 = *puVar6 | 0x20;
        uVar1 = (char)uVar3 - 0x20;
      }
      else {
        uVar1 = 0;
      }
      puVar6[0x100] = uVar1;
      uVar3 = uVar3 + 1;
    } while (uVar3 < 0x100);
  }
  else {
    uVar3 = 0;
    piVar4 = local_718;
    iVar8 = 0x100;
    do {
      *piVar4 = (int1)uVar3;
      uVar3 = uVar3 + 1;
      piVar4 = piVar4 + 1;
    } while (uVar3 < 0x100);
    puVar6 = (uint1 *)((int8)&local_738 + 6);
    local_718[0] = 0x20;
    uVar1 = re::subpiece<6U, 1U>(local_738);
    while (uVar1 != 0) {
      uVar9 = puVar6[1];
      uVar5 = (uint8)uVar1;
      while ((uVar3 = (uint4)uVar5, uVar3 <= uVar9 && (uVar3 < 0x100))) {
        local_718[uVar5] = 0x20;
        uVar5 = (uint8)(uVar3 + 1);
      }
      puVar6 = puVar6 + 2;
      uVar1 = *puVar6;
    }
    acrt::GetStringTypeA
              (static_cast<crt::locale::pointers*>(nullptr),1,local_718,0x100,local_418,
               param_1->mbcodepage,0);
    acrt::LCMapStringA(static_cast<crt::locale::pointers*>(nullptr),param_1->mblocalename,0x100,
                       local_718,0x100,local_618,0x100,param_1->mbcodepage,0);
    acrt::LCMapStringA(static_cast<crt::locale::pointers*>(nullptr),param_1->mblocalename,0x200,
                       local_718,0x100,local_518,0x100,param_1->mbcodepage,0);
    puVar7 = local_418;
    puVar6 = param_1->mbctype;
    do {
      puVar6 = puVar6 + 1;
      if ((*puVar7 & 1) == 0) {
        if ((*puVar7 & 2) == 0) {
          uVar1 = 0;
        }
        else {
          *puVar6 = *puVar6 | 0x20;
          uVar1 = puVar6[(int8)(local_618 + (0xe7 - (int8)param_1))];
        }
      }
      else {
        *puVar6 = *puVar6 | 0x10;
        uVar1 = puVar6[(int8)(local_718 + (0xe7 - (int8)param_1))];
      }
      puVar6[0x100] = uVar1;
      puVar7 = puVar7 + 1;
      iVar8 = iVar8 + -1;
    } while (iVar8 != 0);
  }
  return;
}
```
