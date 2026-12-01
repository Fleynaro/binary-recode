# Function `__FrameHandler4::UnwindNestedFrames` at `0x140006558`

## Function information

- **Entry address:** `0x140006558`
- **Name:** `__FrameHandler4::UnwindNestedFrames`
- **Namespace:** `__FrameHandler4`
- **Signature:** `void_t __cdecl UnwindNestedFrames(uint8* param_1, ::EHExceptionRecord_* param_2, ::_CONTEXT* param_3, uint8* param_4, void_t* param_5, ::FH4::FuncInfo4* param_6, int4 param_7, int4 param_8, ::FH4::HandlerType4* param_9, ::_xDISPATCHER_CONTEXT* param_10, uint1 param_11)`
- **Body ranges:** `0x140006558-0x140006676`
- **Body address count:** `287`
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

- [__security_check_cookie.md](__security_check_cookie.md) — `__security_check_cookie` at `0x14000D790`

### Calling functions

- [CatchIt___FrameHandler4.md](CatchIt___FrameHandler4.md) — `CatchIt___FrameHandler4` at `0x140008274`

</details>

## Low p-code

- **Original instructions:** `66`
- **P-code instructions (operations):** `273`

<details>
<summary>Expand low p-code</summary>

### `0x140006558` `PUSH RBP`

```text
unique_4F900:8 = COPY(RBP)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000655A` `LEA RBP,[RSP + -0x1f]`

```text
unique_9D00:8 = INT_ADD(0xFFFFFFFFFFFFFFE1:8, RSP)
RBP = COPY(unique_9D00:8)
```

### `0x14000655F` `SUB RSP,0xe0`

```text
CF = INT_LESS(RSP, 0xE0:8)
OF = INT_SBORROW(RSP, 0xE0:8)
RSP = INT_SUB(RSP, 0xE0:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006566` `MOV RAX,qword ptr [0x1400197e0]`

```text
RAX = COPY(ram[0x1400197E0]:8)
```

### `0x14000656D` `XOR RAX,RSP`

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

### `0x140006570` `MOV qword ptr [RBP + 0xf],RAX`

```text
unique_8F00:8 = INT_ADD(RBP, 0xF:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140006574` `MOV R10,qword ptr [RBP + 0x77]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x77:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
R10 = COPY(unique_23E00:8)
```

### `0x140006578` `LEA RAX,[0x140012df0]`

```text
RAX = COPY(0x140012DF0:8)
```

### `0x14000657F` `MOVUPS XMM0, xmmword ptr [RAX]`

```text
unique_D700:16 = LOAD(ram, RAX)
unique_10F400:16 = COPY(unique_D700:16)
XMM0_Da = COPY(unique_10F400:4)
XMM0_Db = COPY(unique_10F404:4)
XMM0_Dc = COPY(unique_10F408:4)
XMM0_Dd = COPY(unique_10F40C:4)
```

### `0x140006582` `MOV R11,RCX`

```text
R11 = COPY(RCX)
```

### `0x140006585` `LEA RCX,[RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
RCX = COPY(unique_9D00:8)
```

### `0x14000658A` `MOVUPS XMM1, xmmword ptr [RAX + 0x10]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x10:8)
unique_D700:16 = LOAD(ram, unique_8F00:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM1_Da = COPY(unique_10F400:4)
XMM1_Db = COPY(unique_10F404:4)
XMM1_Dc = COPY(unique_10F408:4)
XMM1_Dd = COPY(unique_10F40C:4)
```

### `0x14000658E` `MOVUPS xmmword ptr [RCX], XMM0`

```text
unique_D700:16 = COPY(XMM0)
STORE(ram, RCX, unique_D700:16)
```

### `0x140006591` `MOVUPS XMM0, xmmword ptr [RAX + 0x20]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x20:8)
unique_D700:16 = LOAD(ram, unique_8F00:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM0_Da = COPY(unique_10F400:4)
XMM0_Db = COPY(unique_10F404:4)
XMM0_Dc = COPY(unique_10F408:4)
XMM0_Dd = COPY(unique_10F40C:4)
```

### `0x140006595` `MOVUPS xmmword ptr [RCX + 0x10], XMM1`

```text
unique_8F00:8 = INT_ADD(RCX, 0x10:8)
unique_D700:16 = COPY(XMM1)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x140006599` `MOVUPS XMM1, xmmword ptr [RAX + 0x30]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x30:8)
unique_D700:16 = LOAD(ram, unique_8F00:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM1_Da = COPY(unique_10F400:4)
XMM1_Db = COPY(unique_10F404:4)
XMM1_Dc = COPY(unique_10F408:4)
XMM1_Dd = COPY(unique_10F40C:4)
```

### `0x14000659D` `MOVUPS xmmword ptr [RCX + 0x20], XMM0`

```text
unique_8F00:8 = INT_ADD(RCX, 0x20:8)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x1400065A1` `MOVUPS XMM0, xmmword ptr [RAX + 0x40]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x40:8)
unique_D700:16 = LOAD(ram, unique_8F00:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM0_Da = COPY(unique_10F400:4)
XMM0_Db = COPY(unique_10F404:4)
XMM0_Dc = COPY(unique_10F408:4)
XMM0_Dd = COPY(unique_10F40C:4)
```

### `0x1400065A5` `MOVUPS xmmword ptr [RCX + 0x30], XMM1`

```text
unique_8F00:8 = INT_ADD(RCX, 0x30:8)
unique_D700:16 = COPY(XMM1)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x1400065A9` `MOVUPS XMM1, xmmword ptr [RAX + 0x50]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x50:8)
unique_D700:16 = LOAD(ram, unique_8F00:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM1_Da = COPY(unique_10F400:4)
XMM1_Db = COPY(unique_10F404:4)
XMM1_Dc = COPY(unique_10F408:4)
XMM1_Dd = COPY(unique_10F40C:4)
```

### `0x1400065AD` `MOVUPS xmmword ptr [RCX + 0x40], XMM0`

```text
unique_8F00:8 = INT_ADD(RCX, 0x40:8)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x1400065B1` `MOVUPS XMM0, xmmword ptr [RAX + 0x60]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x60:8)
unique_D700:16 = LOAD(ram, unique_8F00:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM0_Da = COPY(unique_10F400:4)
XMM0_Db = COPY(unique_10F404:4)
XMM0_Dc = COPY(unique_10F408:4)
XMM0_Dd = COPY(unique_10F40C:4)
```

### `0x1400065B5` `MOVUPS xmmword ptr [RCX + 0x50], XMM1`

```text
unique_8F00:8 = INT_ADD(RCX, 0x50:8)
unique_D700:16 = COPY(XMM1)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x1400065B9` `MOVUPS XMM1, xmmword ptr [RAX + 0x80]`

```text
unique_9100:8 = INT_ADD(RAX, 0x80:8)
unique_D700:16 = LOAD(ram, unique_9100:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM1_Da = COPY(unique_10F400:4)
XMM1_Db = COPY(unique_10F404:4)
XMM1_Dc = COPY(unique_10F408:4)
XMM1_Dd = COPY(unique_10F40C:4)
```

### `0x1400065C0` `MOVUPS xmmword ptr [RCX + 0x60], XMM0`

```text
unique_8F00:8 = INT_ADD(RCX, 0x60:8)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x1400065C4` `MOVUPS XMM0, xmmword ptr [RAX + 0x70]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x70:8)
unique_D700:16 = LOAD(ram, unique_8F00:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM0_Da = COPY(unique_10F400:4)
XMM0_Db = COPY(unique_10F404:4)
XMM0_Dc = COPY(unique_10F408:4)
XMM0_Dd = COPY(unique_10F40C:4)
```

### `0x1400065C8` `MOV RAX,qword ptr [RAX + 0x90]`

```text
unique_9100:8 = INT_ADD(RAX, 0x90:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RAX = COPY(unique_23E00:8)
```

### `0x1400065CF` `MOVUPS xmmword ptr [RCX + 0x70], XMM0`

```text
unique_8F00:8 = INT_ADD(RCX, 0x70:8)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x1400065D3` `MOVUPS xmmword ptr [RCX + 0x80], XMM1`

```text
unique_9100:8 = INT_ADD(RCX, 0x80:8)
unique_D700:16 = COPY(XMM1)
STORE(ram, unique_9100:8, unique_D700:16)
```

### `0x1400065DA` `MOV qword ptr [RCX + 0x90],RAX`

```text
unique_9100:8 = INT_ADD(RCX, 0x90:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9100:8, unique_D500:8)
```

### `0x1400065E1` `LEA RAX,[0x140009e48]`

```text
RAX = COPY(0x140009E48:8)
```

### `0x1400065E8` `MOV qword ptr [RBP + -0x71],RAX`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFF8F:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x1400065EC` `MOV RAX,qword ptr [RBP + 0x4f]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x4F:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x1400065F0` `MOV qword ptr [RBP + -0x61],RAX`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFF9F:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x1400065F4` `MOVSXD RAX,dword ptr [RBP + 0x5f]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x5F:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RAX = INT_SEXT(unique_23D00:4)
```

### `0x1400065F8` `MOV qword ptr [RBP + -0x51],R8`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFAF:8)
unique_D500:8 = COPY(R8)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x1400065FC` `MOV R8,qword ptr [RBP + 0x6f]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x6F:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
R8 = COPY(unique_23E00:8)
```

### `0x140006600` `MOV qword ptr [RBP + -0x59],RAX`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFA7:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140006604` `MOVZX EAX,byte ptr [RBP + 0x7f]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x7F:8)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
EAX = INT_ZEXT(unique_23B00:1)
RAX = INT_ZEXT(EAX)
```

### `0x140006608` `MOV qword ptr [RBP + -0x39],RAX`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFC7:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000660C` `MOV RCX,qword ptr [R8 + 0x18]`

```text
unique_8F00:8 = INT_ADD(R8, 0x18:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x140006610` `MOV R8,qword ptr [R8 + 0x20]`

```text
unique_8F00:8 = INT_ADD(R8, 0x20:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
R8 = COPY(unique_23E00:8)
```

### `0x140006614` `ADD RCX,qword ptr [R10 + 0x8]`

```text
unique_8F00:8 = INT_ADD(R10, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
CF = INT_CARRY(RCX, unique_23E00:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
OF = INT_SCARRY(RCX, unique_23E00:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = INT_ADD(RCX, unique_23E00:8)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006618` `ADD R8,qword ptr [R10 + 0x8]`

```text
unique_8F00:8 = INT_ADD(R10, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
CF = INT_CARRY(R8, unique_23E00:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
OF = INT_SCARRY(R8, unique_23E00:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
R8 = INT_ADD(R8, unique_23E00:8)
SF = INT_SLESS(R8, 0x0:8)
ZF = INT_EQUAL(R8, 0x0:8)
unique_58300:8 = INT_AND(R8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000661C` `MOVSXD RAX,dword ptr [RBP + 0x67]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x67:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RAX = INT_SEXT(unique_23D00:4)
```

### `0x140006620` `MOV qword ptr [RBP + -0x19],RAX`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFE7:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140006624` `MOV RAX,qword ptr [R10 + 0x40]`

```text
unique_8F00:8 = INT_ADD(R10, 0x40:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x140006628` `MOV qword ptr [RSP + 0x28],RAX`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000662D` `MOV RAX,qword ptr [R10 + 0x28]`

```text
unique_8F00:8 = INT_ADD(R10, 0x28:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x140006631` `MOV qword ptr [RBP + -0x69],R9`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFF97:8)
unique_D500:8 = COPY(R9)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140006635` `XOR R9D,R9D`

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

### `0x140006638` `MOV qword ptr [RBP + -0x49],RCX`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFB7:8)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000663C` `MOV RCX,qword ptr [R11]`

```text
unique_23E00:8 = LOAD(ram, R11)
RCX = COPY(unique_23E00:8)
```

### `0x14000663F` `MOV qword ptr [RBP + -0x41],RDX`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFBF:8)
unique_D500:8 = COPY(RDX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140006643` `MOV RDX,qword ptr [R10]`

```text
unique_23E00:8 = LOAD(ram, R10)
RDX = COPY(unique_23E00:8)
```

### `0x140006646` `MOV qword ptr [RBP + -0x29],R8`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFD7:8)
unique_D500:8 = COPY(R8)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000664A` `LEA R8,[RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
R8 = COPY(unique_9D00:8)
```

### `0x14000664F` `MOV qword ptr [RSP + 0x20],RAX`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140006654` `MOV qword ptr [RBP + -0x31],0x19930520`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFCF:8)
unique_D500:8 = COPY(0x19930520:8)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000665C` `CALL qword ptr [0x14000e168]`

```text
unique_75000:8 = COPY(ram[0x14000E168]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140006662:8)
CALLIND(unique_75000:8)
```

### `0x140006662` `MOV RCX,qword ptr [RBP + 0xf]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xF:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x140006666` `XOR RCX,RSP`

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

### `0x140006669` `CALL 0x14000d790`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000666E:8)
CALL(ram[0x14000D790]:8)
```

### `0x14000666E` `ADD RSP,0xe0`

```text
CF = INT_CARRY(RSP, 0xE0:8)
OF = INT_SCARRY(RSP, 0xE0:8)
RSP = INT_ADD(RSP, 0xE0:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006675` `POP RBP`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBP = COPY(unique_A7200:8)
```

### `0x140006676` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_7`<br>Parameter `param_8` | [`int4`](types/int4.md) |
| Parameter `param_3` | `PdbFunctionType_4364` |
| Parameter `param_2` | `PdbFunctionType_7579` |
| Parameter `param_9` | `PdbFunctionType_8037` |
| Parameter `param_10` | `PdbFunctionType_8495` |
| Parameter `param_6` | `PdbFunctionType_8899` |
| Parameter `param_5` | `PdbVoidPointer` |
| Parameter `param_1`<br>Parameter `param_4` | `PdbSimplePointer_6` |
| Parameter `param_11` | [`uint1`](types/uint1.md) |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_140006558/FUN_140006558.h"
#include "types/builtins.h"
#include "types/pdb/FH4/FH4.h"
#include "types/pdb/_global/_global.h"
#include "functions/FUN_14000D790/FUN_14000D790.h"
#include "globals/data/_global/default.h"
#include "globals/rdata/_global/default.h"

namespace __FrameHandler4 {

/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void_t __cdecl UnwindNestedFrames(uint8* param_1, ::EHExceptionRecord_* param_2, ::_CONTEXT* param_3, uint8* param_4, void_t* param_5, ::FH4::FuncInfo4* param_6, int4 param_7, int4 param_8, ::FH4::HandlerType4* param_9, ::_xDISPATCHER_CONTEXT* param_10, uint1 param_11)

{
  undefined1 axStackY_e8 [32];
  _EXCEPTION_RECORD _Stack_b8;
  uint8 local_18;

  local_18 = recode_global___security_cookie ^ reinterpret_cast<uint8>(axStackY_e8);
  re::subpiece<0U, 8U>(_Stack_b8) = re::subpiece<0U, 8U>(ExceptionTemplate_);
  _Stack_b8.ExceptionRecord = ExceptionTemplate_.ExceptionRecord;
  _Stack_b8.ExceptionAddress = ExceptionTemplate_.ExceptionAddress;
  re::subpiece<24U, 8U>(_Stack_b8) = re::subpiece<24U, 8U>(ExceptionTemplate_);
  _Stack_b8.ExceptionInformation[10] = ExceptionTemplate_.ExceptionInformation[10];
  _Stack_b8.ExceptionInformation[0xc] = ExceptionTemplate_.ExceptionInformation[0xc];
  _Stack_b8.ExceptionInformation[0xd] = ExceptionTemplate_.ExceptionInformation[0xd];
  _Stack_b8.ExceptionInformation[0xe] = ExceptionTemplate_.ExceptionInformation[0xe];
  _Stack_b8.ExceptionInformation[0] = 0x140009e48;
  _Stack_b8.ExceptionInformation[2] = (uint8)param_5;
  _Stack_b8.ExceptionInformation[3] = (uint8)param_7;
  _Stack_b8.ExceptionInformation[7] = (uint8)param_11;
  _Stack_b8.ExceptionInformation[5] = param_9->continuationAddress[0] + param_10->ImageBase;
  _Stack_b8.ExceptionInformation[9] = param_9->continuationAddress[1] + param_10->ImageBase;
  _Stack_b8.ExceptionInformation[0xb] = (uint8)param_8;
  _Stack_b8.ExceptionInformation[8] = 0x19930520;
  _Stack_b8.ExceptionInformation[1] = (uint8)param_4;
  _Stack_b8.ExceptionInformation[4] = (uint8)param_3;
  _Stack_b8.ExceptionInformation[6] = (uint8)param_2;
  __imp_RtlUnwindEx((void_t*)*param_1,(void_t*)param_10->ControlPc,&_Stack_b8,
              static_cast<void_t*>(nullptr),param_10->ContextRecord,param_10->HistoryTable);
  return;
}
} // namespace __FrameHandler4
```
