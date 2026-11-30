# Function `_fflush_nolock` at `0x14000BF28`

## Function information

- **Entry address:** `0x14000BF28`
- **Name:** `_fflush_nolock`
- **Namespace:** `Global`
- **Signature:** `int4 __cdecl _fflush_nolock(::_iobuf* param_1)`
- **Body ranges:** `0x14000BF28-0x14000BFF9`
- **Body address count:** `210`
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

- [crt__cached_ptd_host__get_raw_ptd.md](crt__cached_ptd_host__get_raw_ptd.md) — `get_raw_ptd` at `0x140002658`
- [_fileno.md](_fileno.md) — `_fileno` at `0x14000BA30`
- [common__flush_all.md](common__flush_all.md) — `common::flush_all_` at `0x14000BE3C`
- [acrt__stdio__flush_nolock.md](acrt__stdio__flush_nolock.md) — `acrt::stdio::flush_nolock` at `0x14000BE9C`
- [_commit.md](_commit.md) — `_commit_` at `0x14000C478`

### Calling functions

- [crt__seh_guarded_call_void__operator_lambda_842d9ff0dc9ef11c61343bbaebe7f885_lambda_c5860995281e5c4ce005b3de8f5874ee___l__1B162F63AC84C615.md](crt__seh_guarded_call_void__operator_lambda_842d9ff0dc9ef11c61343bbaebe7f885_lambda_c5860995281e5c4ce005b3de8f5874ee___l__1B162F63AC84C615.md) — `crt::seh_guarded_call_void::operator_lambda_842d9ff0dc9ef11c61343bbaebe7f885_lambda_c5860995281e5c4ce005b3de8f5874ee___lambda_d90129c13df834fdcbf8d2b88dafcf2d__` at `0x14000BCBC`

</details>

## Low p-code

- **Original instructions:** `62`
- **P-code instructions (operations):** `315`

<details>
<summary>Expand low p-code</summary>

### `0x14000BF28` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000BF2D` `MOV qword ptr [RSP + 0x10],RDI`

```text
unique_9D00:8 = INT_ADD(0x10:8, RSP)
unique_D500:8 = COPY(RDI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000BF32` `PUSH RBP`

```text
unique_4F900:8 = COPY(RBP)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000BF33` `MOV RBP,RSP`

```text
RBP = COPY(RSP)
```

### `0x14000BF36` `SUB RSP,0x60`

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

### `0x14000BF3A` `AND qword ptr [RBP + -0x40],0x0`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFC0:8)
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

### `0x14000BF3F` `MOV RBX,RCX`

```text
RBX = COPY(RCX)
```

### `0x14000BF42` `CMP dword ptr [0x140019aec],0x0`

```text
unique_78B00:4 = COPY(ram[0x140019AEC]:4)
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

### `0x14000BF49` `MOV byte ptr [RBP + -0x30],0x0`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFD0:8)
unique_D200:1 = COPY(0x0:1)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x14000BF4D` `MOV byte ptr [RBP + -0x18],0x0`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFE8:8)
unique_D200:1 = COPY(0x0:1)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x14000BF51` `MOV byte ptr [RBP + -0x10],0x0`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFF0:8)
unique_D200:1 = COPY(0x0:1)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x14000BF55` `MOV byte ptr [RBP + -0x8],0x0`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFF8:8)
unique_D200:1 = COPY(0x0:1)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x14000BF59` `JNZ 0x14000bf6b`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000BF6B]:8, unique_24F00:1)
```

### `0x14000BF5B` `MOVUPS XMM0, xmmword ptr [0x1400191c8]`

```text
unique_10F400:16 = COPY(ram[0x1400191C8]:16)
XMM0_Da = COPY(unique_10F400:4)
XMM0_Db = COPY(unique_10F404:4)
XMM0_Dc = COPY(unique_10F408:4)
XMM0_Dd = COPY(unique_10F40C:4)
```

### `0x14000BF62` `MOV byte ptr [RBP + -0x18],0x1`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFE8:8)
unique_D200:1 = COPY(0x1:1)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x14000BF66` `MOVDQU xmmword ptr [RBP + -0x28], XMM0`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFD8:8)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x14000BF6B` `TEST RBX,RBX`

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

### `0x14000BF6E` `JNZ 0x14000bf7b`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000BF7B]:8, unique_24F00:1)
```

### `0x14000BF70` `XOR ECX,ECX`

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

### `0x14000BF72` `CALL 0x14000be3c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000BF77:8)
CALL(ram[0x14000BE3C]:8)
```

### `0x14000BF77` `MOV EDI,EAX`

```text
EDI = COPY(EAX)
RDI = INT_ZEXT(EDI)
```

### `0x14000BF79` `JMP 0x14000bfad`

```text
BRANCH(ram[0x14000BFAD]:8)
```

### `0x14000BF7B` `LEA RDX,[RBP + -0x40]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFC0:8)
RDX = COPY(unique_8F00:8)
```

### `0x14000BF7F` `CALL 0x14000be9c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000BF84:8)
CALL(ram[0x14000BE9C]:8)
```

### `0x14000BF84` `TEST EAX,EAX`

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

### `0x14000BF86` `JZ 0x14000bf8d`

```text
CBRANCH(ram[0x14000BF8D]:8, ZF)
```

### `0x14000BF88` `OR EDI,0xffffffff`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EDI = INT_OR(EDI, 0xFFFFFFFF:4)
RDI = INT_ZEXT(EDI)
SF = INT_SLESS(EDI, 0x0:4)
ZF = INT_EQUAL(EDI, 0x0:4)
unique_58300:4 = INT_AND(EDI, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000BF8B` `JMP 0x14000bfad`

```text
BRANCH(ram[0x14000BFAD]:8)
```

### `0x14000BF8D` `MOV EAX,dword ptr [RBX + 0x14]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x14:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000BF90` `NOP`

```text
<instruction has no p-code operations>
```

### `0x14000BF91` `SHR EAX,0xb`

```text
unique_CEC00:4 = INT_AND(0xB:4, 0x1F:4)
unique_CED00:4 = COPY(EAX)
EAX = INT_RIGHT(EAX, unique_CEC00:4)
RAX = INT_ZEXT(EAX)
unique_5BE00:1 = INT_EQUAL(unique_CEC00:4, 0x0:4)
unique_5BF00:4 = INT_SUB(unique_CEC00:4, 0x1:4)
unique_5C000:4 = INT_RIGHT(unique_CED00:4, unique_5BF00:4)
unique_5C100:4 = INT_AND(unique_5C000:4, 0x1:4)
unique_5C200:1 = INT_NOTEQUAL(unique_5C100:4, 0x0:4)
unique_0:1 = COPY(unique_5BE00:1)
unique_100:1 = INT_MULT(unique_0:1, CF)
unique_200:1 = BOOL_NEGATE(unique_5BE00:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5C200:1)
CF = INT_OR(unique_100:1, unique_400:1)
unique_5C300:1 = INT_EQUAL(unique_CEC00:4, 0x1:4)
unique_5C400:1 = INT_SLESS(unique_CED00:4, 0x0:4)
unique_0:1 = COPY(unique_5C300:1)
unique_100:1 = INT_MULT(unique_0:1, 0x0:1)
unique_200:1 = BOOL_NEGATE(unique_5C300:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5C400:1)
OF = INT_OR(unique_100:1, unique_400:1)
unique_58800:1 = INT_NOTEQUAL(unique_CEC00:4, 0x0:4)
unique_58A00:1 = INT_SLESS(EAX, 0x0:4)
unique_58B00:1 = BOOL_NEGATE(unique_58800:1)
unique_58C00:1 = INT_AND(unique_58B00:1, SF)
unique_58D00:1 = INT_AND(unique_58800:1, unique_58A00:1)
SF = INT_OR(unique_58C00:1, unique_58D00:1)
unique_59000:1 = INT_EQUAL(EAX, 0x0:4)
unique_59100:1 = BOOL_NEGATE(unique_58800:1)
unique_59200:1 = INT_AND(unique_59100:1, ZF)
unique_59300:1 = INT_AND(unique_58800:1, unique_59000:1)
ZF = INT_OR(unique_59200:1, unique_59300:1)
unique_59500:4 = INT_AND(EAX, 0xFF:4)
unique_59600:1 = POPCOUNT(unique_59500:4)
unique_59700:1 = INT_AND(unique_59600:1, 0x1:1)
unique_59900:1 = INT_EQUAL(unique_59700:1, 0x0:1)
unique_59A00:1 = BOOL_NEGATE(unique_58800:1)
unique_59B00:1 = INT_AND(unique_59A00:1, PF)
unique_59C00:1 = INT_AND(unique_58800:1, unique_59900:1)
PF = INT_OR(unique_59B00:1, unique_59C00:1)
```

### `0x14000BF94` `TEST AL,0x1`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D1F00:1 = INT_AND(AL, 0x1:1)
SF = INT_SLESS(unique_D1F00:1, 0x0:1)
ZF = INT_EQUAL(unique_D1F00:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D1F00:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000BF96` `JZ 0x14000bfab`

```text
CBRANCH(ram[0x14000BFAB]:8, ZF)
```

### `0x14000BF98` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x14000BF9B` `CALL 0x14000ba30`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000BFA0:8)
CALL(ram[0x14000BA30]:8)
```

### `0x14000BFA0` `MOV ECX,EAX`

```text
ECX = COPY(EAX)
RCX = INT_ZEXT(ECX)
```

### `0x14000BFA2` `CALL 0x14000c478`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000BFA7:8)
CALL(ram[0x14000C478]:8)
```

### `0x14000BFA7` `TEST EAX,EAX`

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

### `0x14000BFA9` `JNZ 0x14000bf88`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000BF88]:8, unique_24F00:1)
```

### `0x14000BFAB` `XOR EDI,EDI`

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

### `0x14000BFAD` `CMP byte ptr [RBP + -0x18],0x2`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFE8:8)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
unique_77C00:1 = COPY(unique_23B00:1)
CF = INT_LESS(unique_77C00:1, 0x2:1)
OF = INT_SBORROW(unique_77C00:1, 0x2:1)
unique_77E00:1 = INT_SUB(unique_77C00:1, 0x2:1)
SF = INT_SLESS(unique_77E00:1, 0x0:1)
ZF = INT_EQUAL(unique_77E00:1, 0x0:1)
unique_58300:1 = INT_AND(unique_77E00:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000BFB1` `JNZ 0x14000bfbe`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000BFBE]:8, unique_24F00:1)
```

### `0x14000BFB3` `MOV RAX,qword ptr [RBP + -0x40]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFC0:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000BFB7` `AND dword ptr [RAX + 0x3a8],0xfffffffd`

```text
unique_9100:8 = INT_ADD(RAX, 0x3A8:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D400:4 = LOAD(ram, unique_9100:8)
unique_D400:4 = INT_AND(unique_D400:4, 0xFFFFFFFD:4)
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

### `0x14000BFBE` `CMP byte ptr [RBP + -0x10],0x0`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFF0:8)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
unique_77C00:1 = COPY(unique_23B00:1)
CF = INT_LESS(unique_77C00:1, 0x0:1)
OF = INT_SBORROW(unique_77C00:1, 0x0:1)
unique_77E00:1 = INT_SUB(unique_77C00:1, 0x0:1)
SF = INT_SLESS(unique_77E00:1, 0x0:1)
ZF = INT_EQUAL(unique_77E00:1, 0x0:1)
unique_58300:1 = INT_AND(unique_77E00:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000BFC2` `JZ 0x14000bfd3`

```text
CBRANCH(ram[0x14000BFD3]:8, ZF)
```

### `0x14000BFC4` `MOV EBX,dword ptr [RBP + -0x14]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFEC:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EBX = COPY(unique_23D00:4)
RBX = INT_ZEXT(EBX)
```

### `0x14000BFC7` `LEA RCX,[RBP + -0x40]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFC0:8)
RCX = COPY(unique_8F00:8)
```

### `0x14000BFCB` `CALL 0x140002658`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000BFD0:8)
CALL(ram[0x140002658]:8)
```

### `0x14000BFD0` `MOV dword ptr [RAX + 0x20],EBX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x20:8)
unique_D400:4 = COPY(EBX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000BFD3` `CMP byte ptr [RBP + -0x8],0x0`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFF8:8)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
unique_77C00:1 = COPY(unique_23B00:1)
CF = INT_LESS(unique_77C00:1, 0x0:1)
OF = INT_SBORROW(unique_77C00:1, 0x0:1)
unique_77E00:1 = INT_SUB(unique_77C00:1, 0x0:1)
SF = INT_SLESS(unique_77E00:1, 0x0:1)
ZF = INT_EQUAL(unique_77E00:1, 0x0:1)
unique_58300:1 = INT_AND(unique_77E00:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000BFD7` `JZ 0x14000bfe8`

```text
CBRANCH(ram[0x14000BFE8]:8, ZF)
```

### `0x14000BFD9` `MOV EBX,dword ptr [RBP + -0xc]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFF4:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EBX = COPY(unique_23D00:4)
RBX = INT_ZEXT(EBX)
```

### `0x14000BFDC` `LEA RCX,[RBP + -0x40]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFC0:8)
RCX = COPY(unique_8F00:8)
```

### `0x14000BFE0` `CALL 0x140002658`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000BFE5:8)
CALL(ram[0x140002658]:8)
```

### `0x14000BFE5` `MOV dword ptr [RAX + 0x24],EBX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x24:8)
unique_D400:4 = COPY(EBX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000BFE8` `MOV RBX,qword ptr [RSP + 0x70]`

```text
unique_9D00:8 = INT_ADD(0x70:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x14000BFED` `MOV EAX,EDI`

```text
EAX = COPY(EDI)
RAX = INT_ZEXT(EAX)
```

### `0x14000BFEF` `MOV RDI,qword ptr [RSP + 0x78]`

```text
unique_9D00:8 = INT_ADD(0x78:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RDI = COPY(unique_23E00:8)
```

### `0x14000BFF4` `ADD RSP,0x60`

```text
CF = INT_CARRY(RSP, 0x60:8)
OF = INT_SCARRY(RSP, 0x60:8)
RSP = INT_ADD(RSP, 0x60:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000BFF8` `POP RBP`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBP = COPY(unique_A7200:8)
```

### `0x14000BFF9` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | [`int4`](types/int4.md) |
| Parameter `param_1` | `PdbFunctionType_11068` |

## Decompiled C

```c
#include "functions/FUN_14000BF28/FUN_14000BF28.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"
#include "types/pdb/acrt/acrt.h"
#include "types/pdb/crt/crt.h"
#include "functions/FUN_140002658/FUN_140002658.h"
#include "functions/FUN_14000BA30/FUN_14000BA30.h"
#include "functions/FUN_14000BE3C/FUN_14000BE3C.h"
#include "functions/FUN_14000BE9C/FUN_14000BE9C.h"
#include "functions/FUN_14000C478/FUN_14000C478.h"
#include "globals/data/acrt/default.h"
#include "globals/data/acrt/locale/default.h"


int4 __cdecl _fflush_nolock(::_iobuf* param_1)

{
  int4 iVar1;
  acrt::ptd* paVar2;
  crt::cached_ptd_host_ cStack_48;

  cStack_48._ptd = 0;
  cStack_48._locale_status = acrt::locale::changed_data == 0;
  cStack_48._current_global_state_index_valid = false;
  cStack_48._current_errno._valid = false;
  cStack_48._current_doserrno._valid = false;
  if ((bool)cStack_48._locale_status) {
    cStack_48._locale_pointers = acrt::initial_locale_pointers;
  }
  if (param_1 == 0) {
    iVar1 = common::flush_all_(false);
    goto code_r0x00014000bfad;
  }
  iVar1 = acrt::stdio::flush_nolock(param_1,&cStack_48);
  if (iVar1 == 0) {
    if ((*(uint4 *)((int8)&param_1[2]._Placeholder + 4) >> 0xb & 1) != 0) {
      iVar1 = _fileno(param_1);
      iVar1 = _commit_(iVar1);
      if (iVar1 != 0) goto code_r0x00014000bf88;
    }
    iVar1 = 0;
  }
  else {
code_r0x00014000bf88:
    iVar1 = -1;
  }
code_r0x00014000bfad:
  if (cStack_48._locale_status == ::crt::cached_ptd_host::locale_status::updated_via_ptd) {
    (cStack_48._ptd)->_own_locale = (cStack_48._ptd)->_own_locale & 0xfffffffd;
  }
  if (cStack_48._current_errno._valid != false) {
    paVar2 = crt::cached_ptd_host::get_raw_ptd(&cStack_48);
    paVar2->_terrno = cStack_48._current_errno._value;
  }
  if (cStack_48._current_doserrno._valid != false) {
    paVar2 = crt::cached_ptd_host::get_raw_ptd(&cStack_48);
    paVar2->_tdoserrno = cStack_48._current_doserrno._value;
  }
  return iVar1;
}
```
