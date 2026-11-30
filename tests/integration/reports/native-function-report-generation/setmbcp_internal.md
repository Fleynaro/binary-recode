# Function `setmbcp_internal_` at `0x1400044B4`

## Function information

- **Entry address:** `0x1400044B4`
- **Name:** `setmbcp_internal_`
- **Namespace:** `Global`
- **Signature:** `int4 __cdecl setmbcp_internal_(int4 param_1, bool param_2, ::acrt::ptd* param_3, ::crt::multibyte_data** param_4)`
- **Body ranges:** `0x1400044B4-0x140004722`
- **Body address count:** `623`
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

- [_errno.md](_errno.md) — `_errno` at `0x140002BBC`
- [_free_base.md](_free_base.md) — `_free_base` at `0x140002C00`
- [acrt__set_locale_changed.md](acrt__set_locale_changed.md) — `set_locale_changed` at `0x1400030F0`
- [crt__seh_guarded_call_void__operator_lambda_efdfa57d1f175319df784efa44bb7b81_lambda_5f0a4c1567f8adc6734073e5d1e1b35c___l__8E919DACE4C44628.md](crt__seh_guarded_call_void__operator_lambda_efdfa57d1f175319df784efa44bb7b81_lambda_5f0a4c1567f8adc6734073e5d1e1b35c___l__8E919DACE4C44628.md) — `operator_lambda_efdfa57d1f175319df784efa44bb7b81_lambda_5f0a4c1567f8adc6734073e5d1e1b35c___lambda_2e8a7d3640ea6ccb4c2413664c2db6fd__` at `0x140003F38`
- [getSystemCP.md](getSystemCP.md) — `getSystemCP` at `0x1400041A4`
- [update_thread_multibyte_data_internal.md](update_thread_multibyte_data_internal.md) — `update_thread_multibyte_data_internal_` at `0x140004724`
- [_setmbcp_nolock.md](_setmbcp_nolock.md) — `_setmbcp_nolock` at `0x140004858`
- [_malloc_base.md](_malloc_base.md) — `_malloc_base` at `0x140004DE0`

### Calling functions

- [acrt__initialize_multibyte.md](acrt__initialize_multibyte.md) — `acrt::initialize_multibyte` at `0x1400047DC`

</details>

## Low p-code

- **Original instructions:** `157`
- **P-code instructions (operations):** `636`

<details>
<summary>Expand low p-code</summary>

### `0x1400044B4` `MOV RAX,RSP`

```text
RAX = COPY(RSP)
```

### `0x1400044B7` `MOV qword ptr [RAX + 0x8],RBX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x8:8)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x1400044BB` `MOV qword ptr [RAX + 0x10],RSI`

```text
unique_8F00:8 = INT_ADD(RAX, 0x10:8)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x1400044BF` `MOV qword ptr [RAX + 0x20],R9`

```text
unique_8F00:8 = INT_ADD(RAX, 0x20:8)
unique_D500:8 = COPY(R9)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x1400044C3` `MOV qword ptr [RAX + 0x18],R8`

```text
unique_8F00:8 = INT_ADD(RAX, 0x18:8)
unique_D500:8 = COPY(R8)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x1400044C7` `PUSH RBP`

```text
unique_4F900:8 = COPY(RBP)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400044C8` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400044C9` `PUSH R14`

```text
unique_4F900:8 = COPY(R14)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400044CB` `LEA RBP,[RAX + -0x188]`

```text
unique_9100:8 = INT_ADD(RAX, 0xFFFFFFFFFFFFFE78:8)
RBP = COPY(unique_9100:8)
```

### `0x1400044D2` `SUB RSP,0x270`

```text
CF = INT_LESS(RSP, 0x270:8)
OF = INT_SBORROW(RSP, 0x270:8)
RSP = INT_SUB(RSP, 0x270:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400044D9` `MOV R14B,DL`

```text
R14B = COPY(DL)
```

### `0x1400044DC` `MOV EBX,ECX`

```text
EBX = COPY(ECX)
RBX = INT_ZEXT(EBX)
```

### `0x1400044DE` `MOV RDX,R9`

```text
RDX = COPY(R9)
```

### `0x1400044E1` `MOV RCX,R8`

```text
RCX = COPY(R8)
```

### `0x1400044E4` `CALL 0x140004724`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400044E9:8)
CALL(ram[0x140004724]:8)
```

### `0x1400044E9` `MOV ECX,EBX`

```text
ECX = COPY(EBX)
RCX = INT_ZEXT(ECX)
```

### `0x1400044EB` `CALL 0x1400041a4`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400044F0:8)
CALL(ram[0x1400041A4]:8)
```

### `0x1400044F0` `MOV RCX,qword ptr [RBP + 0x1a0]`

```text
unique_9100:8 = INT_ADD(RBP, 0x1A0:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RCX = COPY(unique_23E00:8)
```

### `0x1400044F7` `MOV EDI,EAX`

```text
EDI = COPY(EAX)
RDI = INT_ZEXT(EDI)
```

### `0x1400044F9` `MOV R8,qword ptr [RCX + 0x88]`

```text
unique_9100:8 = INT_ADD(RCX, 0x88:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
R8 = COPY(unique_23E00:8)
```

### `0x140004500` `CMP EAX,dword ptr [R8 + 0x4]`

```text
unique_8F00:8 = INT_ADD(R8, 0x4:8)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_7A600:4 = COPY(unique_D400:4)
CF = INT_LESS(EAX, unique_7A600:4)
OF = INT_SBORROW(EAX, unique_7A600:4)
unique_7A800:4 = INT_SUB(EAX, unique_7A600:4)
SF = INT_SLESS(unique_7A800:4, 0x0:4)
ZF = INT_EQUAL(unique_7A800:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A800:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004504` `JNZ 0x14000450d`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000450D]:8, unique_24F00:1)
```

### `0x140004506` `XOR EAX,EAX`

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

### `0x140004508` `JMP 0x14000470b`

```text
BRANCH(ram[0x14000470B]:8)
```

### `0x14000450D` `MOV ECX,0x228`

```text
RCX = COPY(0x228:8)
```

### `0x140004512` `CALL 0x140004de0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004517:8)
CALL(ram[0x140004DE0]:8)
```

### `0x140004517` `MOV RBX,RAX`

```text
RBX = COPY(RAX)
```

### `0x14000451A` `TEST RAX,RAX`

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

### `0x14000451D` `JNZ 0x14000452e`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000452E]:8, unique_24F00:1)
```

### `0x14000451F` `XOR ECX,ECX`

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

### `0x140004521` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004526:8)
CALL(ram[0x140002C00]:8)
```

### `0x140004526` `OR EAX,0xffffffff`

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

### `0x140004529` `JMP 0x14000470b`

```text
BRANCH(ram[0x14000470B]:8)
```

### `0x14000452E` `MOV RAX,qword ptr [RBP + 0x1a0]`

```text
unique_9100:8 = INT_ADD(RBP, 0x1A0:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RAX = COPY(unique_23E00:8)
```

### `0x140004535` `LEA RCX,[RSP + 0x40]`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
RCX = COPY(unique_9D00:8)
```

### `0x14000453A` `MOV EDX,0x4`

```text
RDX = COPY(0x4:8)
```

### `0x14000453F` `MOV R8D,EDX`

```text
R8D = COPY(EDX)
R8 = INT_ZEXT(R8D)
```

### `0x140004542` `MOV RAX,qword ptr [RAX + 0x88]`

```text
unique_9100:8 = INT_ADD(RAX, 0x88:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RAX = COPY(unique_23E00:8)
```

### `0x140004549` `LEA R9D,[RDX + 0x7c]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x7C:8)
R9D = SUBPIECE(unique_8F00:8, 0x0:4)
R9 = INT_ZEXT(R9D)
```

### `0x14000454D` `MOVUPS XMM0, xmmword ptr [RAX]`

```text
unique_D700:16 = LOAD(ram, RAX)
unique_10F400:16 = COPY(unique_D700:16)
XMM0_Da = COPY(unique_10F400:4)
XMM0_Db = COPY(unique_10F404:4)
XMM0_Dc = COPY(unique_10F408:4)
XMM0_Dd = COPY(unique_10F40C:4)
```

### `0x140004550` `MOVUPS XMM1, xmmword ptr [RAX + 0x10]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x10:8)
unique_D700:16 = LOAD(ram, unique_8F00:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM1_Da = COPY(unique_10F400:4)
XMM1_Db = COPY(unique_10F404:4)
XMM1_Dc = COPY(unique_10F408:4)
XMM1_Dd = COPY(unique_10F40C:4)
```

### `0x140004554` `MOVUPS xmmword ptr [RCX], XMM0`

```text
unique_D700:16 = COPY(XMM0)
STORE(ram, RCX, unique_D700:16)
```

### `0x140004557` `MOVUPS XMM0, xmmword ptr [RAX + 0x20]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x20:8)
unique_D700:16 = LOAD(ram, unique_8F00:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM0_Da = COPY(unique_10F400:4)
XMM0_Db = COPY(unique_10F404:4)
XMM0_Dc = COPY(unique_10F408:4)
XMM0_Dd = COPY(unique_10F40C:4)
```

### `0x14000455B` `MOVUPS xmmword ptr [RCX + 0x10], XMM1`

```text
unique_8F00:8 = INT_ADD(RCX, 0x10:8)
unique_D700:16 = COPY(XMM1)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x14000455F` `MOVUPS XMM1, xmmword ptr [RAX + 0x30]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x30:8)
unique_D700:16 = LOAD(ram, unique_8F00:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM1_Da = COPY(unique_10F400:4)
XMM1_Db = COPY(unique_10F404:4)
XMM1_Dc = COPY(unique_10F408:4)
XMM1_Dd = COPY(unique_10F40C:4)
```

### `0x140004563` `MOVUPS xmmword ptr [RCX + 0x20], XMM0`

```text
unique_8F00:8 = INT_ADD(RCX, 0x20:8)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x140004567` `MOVUPS XMM0, xmmword ptr [RAX + 0x40]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x40:8)
unique_D700:16 = LOAD(ram, unique_8F00:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM0_Da = COPY(unique_10F400:4)
XMM0_Db = COPY(unique_10F404:4)
XMM0_Dc = COPY(unique_10F408:4)
XMM0_Dd = COPY(unique_10F40C:4)
```

### `0x14000456B` `MOVUPS xmmword ptr [RCX + 0x30], XMM1`

```text
unique_8F00:8 = INT_ADD(RCX, 0x30:8)
unique_D700:16 = COPY(XMM1)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x14000456F` `MOVUPS XMM1, xmmword ptr [RAX + 0x50]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x50:8)
unique_D700:16 = LOAD(ram, unique_8F00:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM1_Da = COPY(unique_10F400:4)
XMM1_Db = COPY(unique_10F404:4)
XMM1_Dc = COPY(unique_10F408:4)
XMM1_Dd = COPY(unique_10F40C:4)
```

### `0x140004573` `MOVUPS xmmword ptr [RCX + 0x40], XMM0`

```text
unique_8F00:8 = INT_ADD(RCX, 0x40:8)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x140004577` `MOVUPS XMM0, xmmword ptr [RAX + 0x60]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x60:8)
unique_D700:16 = LOAD(ram, unique_8F00:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM0_Da = COPY(unique_10F400:4)
XMM0_Db = COPY(unique_10F404:4)
XMM0_Dc = COPY(unique_10F408:4)
XMM0_Dd = COPY(unique_10F40C:4)
```

### `0x14000457B` `MOVUPS xmmword ptr [RCX + 0x50], XMM1`

```text
unique_8F00:8 = INT_ADD(RCX, 0x50:8)
unique_D700:16 = COPY(XMM1)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x14000457F` `MOVUPS XMM1, xmmword ptr [RAX + 0x70]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x70:8)
unique_D700:16 = LOAD(ram, unique_8F00:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM1_Da = COPY(unique_10F400:4)
XMM1_Db = COPY(unique_10F404:4)
XMM1_Dc = COPY(unique_10F408:4)
XMM1_Dd = COPY(unique_10F40C:4)
```

### `0x140004583` `ADD RAX,R9`

```text
CF = INT_CARRY(RAX, R9)
OF = INT_SCARRY(RAX, R9)
RAX = INT_ADD(RAX, R9)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004586` `MOVUPS xmmword ptr [RCX + 0x60], XMM0`

```text
unique_8F00:8 = INT_ADD(RCX, 0x60:8)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x14000458A` `ADD RCX,R9`

```text
CF = INT_CARRY(RCX, R9)
OF = INT_SCARRY(RCX, R9)
RCX = INT_ADD(RCX, R9)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000458D` `MOVUPS xmmword ptr [RCX + -0x10], XMM1`

```text
unique_8F00:8 = INT_ADD(RCX, 0xFFFFFFFFFFFFFFF0:8)
unique_D700:16 = COPY(XMM1)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x140004591` `SUB R8,0x1`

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

### `0x140004595` `JNZ 0x14000454d`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000454D]:8, unique_24F00:1)
```

### `0x140004597` `MOVUPS XMM0, xmmword ptr [RAX]`

```text
unique_D700:16 = LOAD(ram, RAX)
unique_10F400:16 = COPY(unique_D700:16)
XMM0_Da = COPY(unique_10F400:4)
XMM0_Db = COPY(unique_10F404:4)
XMM0_Dc = COPY(unique_10F408:4)
XMM0_Dd = COPY(unique_10F40C:4)
```

### `0x14000459A` `MOVUPS XMM1, xmmword ptr [RAX + 0x10]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x10:8)
unique_D700:16 = LOAD(ram, unique_8F00:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM1_Da = COPY(unique_10F400:4)
XMM1_Db = COPY(unique_10F404:4)
XMM1_Dc = COPY(unique_10F408:4)
XMM1_Dd = COPY(unique_10F40C:4)
```

### `0x14000459E` `MOV RAX,qword ptr [RAX + 0x20]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x20:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x1400045A2` `MOVUPS xmmword ptr [RCX], XMM0`

```text
unique_D700:16 = COPY(XMM0)
STORE(ram, RCX, unique_D700:16)
```

### `0x1400045A5` `MOVUPS xmmword ptr [RCX + 0x10], XMM1`

```text
unique_8F00:8 = INT_ADD(RCX, 0x10:8)
unique_D700:16 = COPY(XMM1)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x1400045A9` `MOV qword ptr [RCX + 0x20],RAX`

```text
unique_8F00:8 = INT_ADD(RCX, 0x20:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x1400045AD` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x1400045B0` `LEA RAX,[RSP + 0x40]`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
RAX = COPY(unique_9D00:8)
```

### `0x1400045B5` `MOVUPS XMM0, xmmword ptr [RAX]`

```text
unique_D700:16 = LOAD(ram, RAX)
unique_10F400:16 = COPY(unique_D700:16)
XMM0_Da = COPY(unique_10F400:4)
XMM0_Db = COPY(unique_10F404:4)
XMM0_Dc = COPY(unique_10F408:4)
XMM0_Dd = COPY(unique_10F40C:4)
```

### `0x1400045B8` `MOVUPS XMM1, xmmword ptr [RAX + 0x10]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x10:8)
unique_D700:16 = LOAD(ram, unique_8F00:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM1_Da = COPY(unique_10F400:4)
XMM1_Db = COPY(unique_10F404:4)
XMM1_Dc = COPY(unique_10F408:4)
XMM1_Dd = COPY(unique_10F40C:4)
```

### `0x1400045BC` `MOVUPS xmmword ptr [RCX], XMM0`

```text
unique_D700:16 = COPY(XMM0)
STORE(ram, RCX, unique_D700:16)
```

### `0x1400045BF` `MOVUPS XMM0, xmmword ptr [RAX + 0x20]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x20:8)
unique_D700:16 = LOAD(ram, unique_8F00:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM0_Da = COPY(unique_10F400:4)
XMM0_Db = COPY(unique_10F404:4)
XMM0_Dc = COPY(unique_10F408:4)
XMM0_Dd = COPY(unique_10F40C:4)
```

### `0x1400045C3` `MOVUPS xmmword ptr [RCX + 0x10], XMM1`

```text
unique_8F00:8 = INT_ADD(RCX, 0x10:8)
unique_D700:16 = COPY(XMM1)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x1400045C7` `MOVUPS XMM1, xmmword ptr [RAX + 0x30]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x30:8)
unique_D700:16 = LOAD(ram, unique_8F00:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM1_Da = COPY(unique_10F400:4)
XMM1_Db = COPY(unique_10F404:4)
XMM1_Dc = COPY(unique_10F408:4)
XMM1_Dd = COPY(unique_10F40C:4)
```

### `0x1400045CB` `MOVUPS xmmword ptr [RCX + 0x20], XMM0`

```text
unique_8F00:8 = INT_ADD(RCX, 0x20:8)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x1400045CF` `MOVUPS XMM0, xmmword ptr [RAX + 0x40]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x40:8)
unique_D700:16 = LOAD(ram, unique_8F00:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM0_Da = COPY(unique_10F400:4)
XMM0_Db = COPY(unique_10F404:4)
XMM0_Dc = COPY(unique_10F408:4)
XMM0_Dd = COPY(unique_10F40C:4)
```

### `0x1400045D3` `MOVUPS xmmword ptr [RCX + 0x30], XMM1`

```text
unique_8F00:8 = INT_ADD(RCX, 0x30:8)
unique_D700:16 = COPY(XMM1)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x1400045D7` `MOVUPS XMM1, xmmword ptr [RAX + 0x50]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x50:8)
unique_D700:16 = LOAD(ram, unique_8F00:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM1_Da = COPY(unique_10F400:4)
XMM1_Db = COPY(unique_10F404:4)
XMM1_Dc = COPY(unique_10F408:4)
XMM1_Dd = COPY(unique_10F40C:4)
```

### `0x1400045DB` `MOVUPS xmmword ptr [RCX + 0x40], XMM0`

```text
unique_8F00:8 = INT_ADD(RCX, 0x40:8)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x1400045DF` `MOVUPS XMM0, xmmword ptr [RAX + 0x60]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x60:8)
unique_D700:16 = LOAD(ram, unique_8F00:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM0_Da = COPY(unique_10F400:4)
XMM0_Db = COPY(unique_10F404:4)
XMM0_Dc = COPY(unique_10F408:4)
XMM0_Dd = COPY(unique_10F40C:4)
```

### `0x1400045E3` `MOVUPS xmmword ptr [RCX + 0x50], XMM1`

```text
unique_8F00:8 = INT_ADD(RCX, 0x50:8)
unique_D700:16 = COPY(XMM1)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x1400045E7` `MOVUPS XMM1, xmmword ptr [RAX + 0x70]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x70:8)
unique_D700:16 = LOAD(ram, unique_8F00:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM1_Da = COPY(unique_10F400:4)
XMM1_Db = COPY(unique_10F404:4)
XMM1_Dc = COPY(unique_10F408:4)
XMM1_Dd = COPY(unique_10F40C:4)
```

### `0x1400045EB` `ADD RAX,R9`

```text
CF = INT_CARRY(RAX, R9)
OF = INT_SCARRY(RAX, R9)
RAX = INT_ADD(RAX, R9)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400045EE` `MOVUPS xmmword ptr [RCX + 0x60], XMM0`

```text
unique_8F00:8 = INT_ADD(RCX, 0x60:8)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x1400045F2` `ADD RCX,R9`

```text
CF = INT_CARRY(RCX, R9)
OF = INT_SCARRY(RCX, R9)
RCX = INT_ADD(RCX, R9)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400045F5` `MOVUPS xmmword ptr [RCX + -0x10], XMM1`

```text
unique_8F00:8 = INT_ADD(RCX, 0xFFFFFFFFFFFFFFF0:8)
unique_D700:16 = COPY(XMM1)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x1400045F9` `SUB RDX,0x1`

```text
CF = INT_LESS(RDX, 0x1:8)
OF = INT_SBORROW(RDX, 0x1:8)
RDX = INT_SUB(RDX, 0x1:8)
SF = INT_SLESS(RDX, 0x0:8)
ZF = INT_EQUAL(RDX, 0x0:8)
unique_58300:8 = INT_AND(RDX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400045FD` `JNZ 0x1400045b5`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x1400045B5]:8, unique_24F00:1)
```

### `0x1400045FF` `MOVUPS XMM0, xmmword ptr [RAX]`

```text
unique_D700:16 = LOAD(ram, RAX)
unique_10F400:16 = COPY(unique_D700:16)
XMM0_Da = COPY(unique_10F400:4)
XMM0_Db = COPY(unique_10F404:4)
XMM0_Dc = COPY(unique_10F408:4)
XMM0_Dd = COPY(unique_10F40C:4)
```

### `0x140004602` `MOVUPS XMM1, xmmword ptr [RAX + 0x10]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x10:8)
unique_D700:16 = LOAD(ram, unique_8F00:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM1_Da = COPY(unique_10F400:4)
XMM1_Db = COPY(unique_10F404:4)
XMM1_Dc = COPY(unique_10F408:4)
XMM1_Dd = COPY(unique_10F40C:4)
```

### `0x140004606` `MOV RAX,qword ptr [RAX + 0x20]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x20:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000460A` `MOVUPS xmmword ptr [RCX], XMM0`

```text
unique_D700:16 = COPY(XMM0)
STORE(ram, RCX, unique_D700:16)
```

### `0x14000460D` `MOVUPS xmmword ptr [RCX + 0x10], XMM1`

```text
unique_8F00:8 = INT_ADD(RCX, 0x10:8)
unique_D700:16 = COPY(XMM1)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x140004611` `MOV qword ptr [RCX + 0x20],RAX`

```text
unique_8F00:8 = INT_ADD(RCX, 0x20:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140004615` `MOV ECX,EDI`

```text
ECX = COPY(EDI)
RCX = INT_ZEXT(ECX)
```

### `0x140004617` `AND dword ptr [RBX],EDX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D400:4 = LOAD(ram, RBX)
unique_D400:4 = INT_AND(unique_D400:4, EDX)
STORE(ram, RBX, unique_D400:4)
unique_D400:4 = LOAD(ram, RBX)
SF = INT_SLESS(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, RBX)
ZF = INT_EQUAL(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, RBX)
unique_58300:4 = INT_AND(unique_D400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004619` `MOV RDX,RBX`

```text
RDX = COPY(RBX)
```

### `0x14000461C` `CALL 0x140004858`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004621:8)
CALL(ram[0x140004858]:8)
```

### `0x140004621` `OR EDI,0xffffffff`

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

### `0x140004624` `MOV ESI,EAX`

```text
ESI = COPY(EAX)
RSI = INT_ZEXT(ESI)
```

### `0x140004626` `CMP EAX,EDI`

```text
unique_7A300:4 = COPY(EDI)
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

### `0x140004628` `JNZ 0x140004644`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140004644]:8, unique_24F00:1)
```

### `0x14000462A` `CALL 0x140002bbc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000462F:8)
CALL(ram[0x140002BBC]:8)
```

### `0x14000462F` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x140004632` `MOV dword ptr [RAX],0x16`

```text
unique_D400:4 = COPY(0x16:4)
STORE(ram, RAX, unique_D400:4)
```

### `0x140004638` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000463D:8)
CALL(ram[0x140002C00]:8)
```

### `0x14000463D` `MOV EAX,EDI`

```text
EAX = COPY(EDI)
RAX = INT_ZEXT(EAX)
```

### `0x14000463F` `JMP 0x14000470b`

```text
BRANCH(ram[0x14000470B]:8)
```

### `0x140004644` `TEST R14B,R14B`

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

### `0x140004647` `JNZ 0x14000464e`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000464E]:8, unique_24F00:1)
```

### `0x140004649` `CALL 0x1400030f0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000464E:8)
CALL(ram[0x1400030F0]:8)
```

### `0x14000464E` `MOV RAX,qword ptr [RBP + 0x1a0]`

```text
unique_9100:8 = INT_ADD(RBP, 0x1A0:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RAX = COPY(unique_23E00:8)
```

### `0x140004655` `MOV RCX,qword ptr [RAX + 0x88]`

```text
unique_9100:8 = INT_ADD(RAX, 0x88:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000465C` `MOV EAX,EDI`

```text
EAX = COPY(EDI)
RAX = INT_ZEXT(EAX)
```

### `0x14000465E` `XADD.LOCK dword ptr [RCX],EAX`

```text
CALLOTHER(0x11:4)
unique_D400:4 = LOAD(ram, RCX)
CF = INT_CARRY(unique_D400:4, EAX)
unique_D400:4 = LOAD(ram, RCX)
OF = INT_SCARRY(unique_D400:4, EAX)
unique_D400:4 = LOAD(ram, RCX)
unique_19D600:4 = INT_ADD(unique_D400:4, EAX)
unique_D400:4 = LOAD(ram, RCX)
EAX = COPY(unique_D400:4)
unique_D400:4 = COPY(unique_19D600:4)
STORE(ram, RCX, unique_D400:4)
SF = INT_SLESS(unique_19D600:4, 0x0:4)
ZF = INT_EQUAL(unique_19D600:4, 0x0:4)
unique_58300:4 = INT_AND(unique_19D600:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
CALLOTHER(0x12:4)
```

### `0x140004662` `ADD EAX,EDI`

```text
CF = INT_CARRY(EAX, EDI)
OF = INT_SCARRY(EAX, EDI)
EAX = INT_ADD(EAX, EDI)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004664` `JNZ 0x140004685`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140004685]:8, unique_24F00:1)
```

### `0x140004666` `MOV RAX,qword ptr [RBP + 0x1a0]`

```text
unique_9100:8 = INT_ADD(RBP, 0x1A0:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000466D` `MOV RCX,qword ptr [RAX + 0x88]`

```text
unique_9100:8 = INT_ADD(RAX, 0x88:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RCX = COPY(unique_23E00:8)
```

### `0x140004674` `LEA RAX,[0x1400191e0]`

```text
RAX = COPY(0x1400191E0:8)
```

### `0x14000467B` `CMP RCX,RAX`

```text
unique_7A900:8 = COPY(RAX)
CF = INT_LESS(RCX, unique_7A900:8)
OF = INT_SBORROW(RCX, unique_7A900:8)
unique_7AB00:8 = INT_SUB(RCX, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000467E` `JZ 0x140004685`

```text
CBRANCH(ram[0x140004685]:8, ZF)
```

### `0x140004680` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004685:8)
CALL(ram[0x140002C00]:8)
```

### `0x140004685` `MOV dword ptr [RBX],0x1`

```text
unique_D400:4 = COPY(0x1:4)
STORE(ram, RBX, unique_D400:4)
```

### `0x14000468B` `MOV RAX,qword ptr [RBP + 0x1a0]`

```text
unique_9100:8 = INT_ADD(RBP, 0x1A0:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RAX = COPY(unique_23E00:8)
```

### `0x140004692` `MOV qword ptr [RAX + 0x88],RBX`

```text
unique_9100:8 = INT_ADD(RAX, 0x88:8)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9100:8, unique_D500:8)
```

### `0x140004699` `MOV RAX,qword ptr [RBP + 0x1a0]`

```text
unique_9100:8 = INT_ADD(RBP, 0x1A0:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RAX = COPY(unique_23E00:8)
```

### `0x1400046A0` `MOV ECX,dword ptr [RAX + 0x3a8]`

```text
unique_9100:8 = INT_ADD(RAX, 0x3A8:8)
unique_23D00:4 = LOAD(ram, unique_9100:8)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x1400046A6` `TEST dword ptr [0x1400197c0],ECX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3300:4 = INT_AND(ram[0x1400197C0]:4, ECX)
SF = INT_SLESS(unique_D3300:4, 0x0:4)
ZF = INT_EQUAL(unique_D3300:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D3300:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400046AC` `JNZ 0x140004702`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140004702]:8, unique_24F00:1)
```

### `0x1400046AE` `LEA RAX,[RBP + 0x1a0]`

```text
unique_9100:8 = INT_ADD(RBP, 0x1A0:8)
RAX = COPY(unique_9100:8)
```

### `0x1400046B5` `MOV qword ptr [RSP + 0x30],RAX`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x1400046BA` `LEA R9,[RSP + 0x24]`

```text
unique_9D00:8 = INT_ADD(0x24:8, RSP)
R9 = COPY(unique_9D00:8)
```

### `0x1400046BF` `LEA RAX,[RBP + 0x1a8]`

```text
unique_9100:8 = INT_ADD(RBP, 0x1A8:8)
RAX = COPY(unique_9100:8)
```

### `0x1400046C6` `MOV qword ptr [RSP + 0x38],RAX`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x1400046CB` `LEA R8,[RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
R8 = COPY(unique_9D00:8)
```

### `0x1400046D0` `MOV EAX,0x5`

```text
RAX = COPY(0x5:8)
```

### `0x1400046D5` `LEA RDX,[RSP + 0x28]`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
RDX = COPY(unique_9D00:8)
```

### `0x1400046DA` `LEA RCX,[RSP + 0x20]`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
RCX = COPY(unique_9D00:8)
```

### `0x1400046DF` `MOV dword ptr [RSP + 0x24],EAX`

```text
unique_9D00:8 = INT_ADD(0x24:8, RSP)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x1400046E3` `MOV dword ptr [RSP + 0x28],EAX`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x1400046E7` `CALL 0x140003f38`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400046EC:8)
CALL(ram[0x140003F38]:8)
```

### `0x1400046EC` `TEST R14B,R14B`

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

### `0x1400046EF` `JZ 0x140004702`

```text
CBRANCH(ram[0x140004702]:8, ZF)
```

### `0x1400046F1` `MOV RAX,qword ptr [RBP + 0x1a8]`

```text
unique_9100:8 = INT_ADD(RBP, 0x1A8:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RAX = COPY(unique_23E00:8)
```

### `0x1400046F8` `MOV RCX,qword ptr [RAX]`

```text
unique_23E00:8 = LOAD(ram, RAX)
RCX = COPY(unique_23E00:8)
```

### `0x1400046FB` `MOV qword ptr [0x1400191d0],RCX`

```text
ram[0x1400191D0]:8 = COPY(RCX)
```

### `0x140004702` `XOR ECX,ECX`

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

### `0x140004704` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004709:8)
CALL(ram[0x140002C00]:8)
```

### `0x140004709` `MOV EAX,ESI`

```text
EAX = COPY(ESI)
RAX = INT_ZEXT(EAX)
```

### `0x14000470B` `LEA R11,[RSP + 0x270]`

```text
unique_A600:8 = INT_ADD(0x270:8, RSP)
R11 = COPY(unique_A600:8)
```

### `0x140004713` `MOV RBX,qword ptr [R11 + 0x20]`

```text
unique_8F00:8 = INT_ADD(R11, 0x20:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RBX = COPY(unique_23E00:8)
```

### `0x140004717` `MOV RSI,qword ptr [R11 + 0x28]`

```text
unique_8F00:8 = INT_ADD(R11, 0x28:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RSI = COPY(unique_23E00:8)
```

### `0x14000471B` `MOV RSP,R11`

```text
RSP = COPY(R11)
```

### `0x14000471E` `POP R14`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R14 = COPY(unique_A7200:8)
```

### `0x140004720` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x140004721` `POP RBP`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBP = COPY(unique_A7200:8)
```

### `0x140004722` `RET`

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
| Parameter `param_2` | [`bool`](types/bool.md) |
| Parameter `param_3` | `PdbFunctionType_4687` |
| Parameter `param_4` | `PdbFunctionType_6378` |

## Decompiled C

```c
#include "functions/FUN_1400044B4/FUN_1400044B4.h"
#include "types/builtins.h"
#include "types/pdb/acrt/acrt.h"
#include "types/pdb/crt/crt.h"
#include "functions/FUN_140002BBC/FUN_140002BBC.h"
#include "functions/FUN_140002C00/FUN_140002C00.h"
#include "functions/FUN_1400030F0/FUN_1400030F0.h"
#include "functions/FUN_140003F38/FUN_140003F38.h"
#include "functions/FUN_1400041A4/FUN_1400041A4.h"
#include "functions/FUN_140004724/FUN_140004724.h"
#include "functions/FUN_140004858/FUN_140004858.h"
#include "functions/FUN_140004DE0/FUN_140004DE0.h"
#include "globals/data/_global/default.h"
#include "globals/data/acrt/default.h"


int4 __cdecl setmbcp_internal_(int4 param_1, bool param_2, ::acrt::ptd* param_3, ::crt::multibyte_data** param_4)

{
  int4 iVar1;
  crt::multibyte_data* pcVar2;
  crt::multibyte_data* pcVar3;
  undefined8 *pxVar4;
  int4* piVar5;
  crt::multibyte_data* pcVar6;
  int8 iVar7;
  int8 iVar8;
  int4 iVar9;
  undefined8 xVar10;
  undefined8 xVar11;
  undefined8 xVar12;
  undefined8 xVar13;
  undefined8 xVar14;
  undefined8 *pxVar15;
  acrt::ptd* local_res18;
  crt::multibyte_data** local_res20;
  crt::seh_guarded_call_void_ local_268 [4];
  acrt::lock_and_call::__l2::_lambda_2e8a7d3640ea6ccb4c2413664c2db6fd local_264;
  acrt::lock_and_call::__l2::_lambda_efdfa57d1f175319df784efa44bb7b81 local_260 [2];
  setmbcp_internal::__l2::_lambda_5f0a4c1567f8adc6734073e5d1e1b35c sStack_258;
  undefined8 local_248 [70];

  local_res18 = param_3;
  local_res20 = param_4;
  update_thread_multibyte_data_internal_(param_3,param_4);
  iVar1 = getSystemCP(param_1);
  if (iVar1 == local_res18->_multibyte_info->mbcodepage) {
    iVar1 = 0;
  }
  else {
    pcVar2 = static_cast<crt::multibyte_data*>(_malloc_base(0x228));
    if (pcVar2 == 0) {
      _free_base(static_cast<void_t*>(nullptr));
      iVar1 = -1;
    }
    else {
      iVar7 = 4;
      iVar8 = 4;
      pcVar6 = local_res18->_multibyte_info;
      pxVar15 = local_248;
      do {
        pxVar4 = pxVar15;
        pcVar3 = pcVar6;
        xVar10 = *(undefined8 *)&pcVar3->ismbcodepage;
        xVar11 = *(undefined8 *)(pcVar3->mbulinfo + 2);
        xVar12 = *(undefined8 *)pcVar3->mbctype;
        *pxVar4 = *(undefined8 *)pcVar3;
        pxVar4[1] = xVar10;
        xVar10 = *(undefined8 *)(pcVar3->mbctype + 8);
        xVar13 = *(undefined8 *)(pcVar3->mbctype + 0x10);
        pxVar4[2] = xVar11;
        pxVar4[3] = xVar12;
        xVar11 = *(undefined8 *)(pcVar3->mbctype + 0x18);
        xVar12 = *(undefined8 *)(pcVar3->mbctype + 0x20);
        pxVar4[4] = xVar10;
        pxVar4[5] = xVar13;
        xVar10 = *(undefined8 *)(pcVar3->mbctype + 0x28);
        xVar13 = *(undefined8 *)(pcVar3->mbctype + 0x30);
        pxVar4[6] = xVar11;
        pxVar4[7] = xVar12;
        xVar11 = *(undefined8 *)(pcVar3->mbctype + 0x38);
        xVar12 = *(undefined8 *)(pcVar3->mbctype + 0x40);
        pxVar4[8] = xVar10;
        pxVar4[9] = xVar13;
        xVar10 = *(undefined8 *)(pcVar3->mbctype + 0x48);
        xVar13 = *(undefined8 *)(pcVar3->mbctype + 0x50);
        pxVar4[10] = xVar11;
        pxVar4[0xb] = xVar12;
        xVar11 = *(undefined8 *)(pcVar3->mbctype + 0x58);
        xVar12 = *(undefined8 *)(pcVar3->mbctype + 0x60);
        pxVar4[0xc] = xVar10;
        pxVar4[0xd] = xVar13;
        pxVar4[0xe] = xVar11;
        pxVar4[0xf] = xVar12;
        iVar8 = iVar8 + -1;
        pcVar6 = (crt::multibyte_data*)(pcVar3->mbctype + 0x68);
        pxVar15 = pxVar4 + 0x10;
      } while (iVar8 != 0);
      xVar11 = *(undefined8 *)(pcVar3->mbctype + 0x70);
      xVar12 = *(undefined8 *)(pcVar3->mbctype + 0x78);
      xVar13 = *(undefined8 *)(pcVar3->mbctype + 0x80);
      xVar10 = *(undefined8 *)(pcVar3->mbctype + 0x88);
      pxVar4[0x10] = *(undefined8 *)(pcVar3->mbctype + 0x68);
      pxVar4[0x11] = xVar11;
      pxVar4[0x12] = xVar12;
      pxVar4[0x13] = xVar13;
      pxVar4[0x14] = xVar10;
      pxVar15 = local_248;
      pcVar6 = pcVar2;
      do {
        pcVar3 = pcVar6;
        pxVar4 = pxVar15;
        xVar10 = *pxVar4;
        xVar11 = pxVar4[1];
        xVar12 = pxVar4[2];
        xVar13 = pxVar4[3];
        pcVar3->refcount = (int4)xVar10;
        pcVar3->mbcodepage = (int4)((uint8)xVar10 >> 0x20);
        pcVar3->ismbcodepage = (int4)xVar11;
        pcVar3->mbulinfo[0] = (int2)((uint8)xVar11 >> 0x20);
        pcVar3->mbulinfo[1] = (int2)((uint8)xVar11 >> 0x30);
        xVar10 = pxVar4[4];
        xVar11 = pxVar4[5];
        *(undefined8 *)(pcVar3->mbulinfo + 2) = xVar12;
        *(undefined8 *)pcVar3->mbctype = xVar13;
        xVar12 = pxVar4[6];
        xVar13 = pxVar4[7];
        *(undefined8 *)(pcVar3->mbctype + 8) = xVar10;
        *(undefined8 *)(pcVar3->mbctype + 0x10) = xVar11;
        xVar10 = pxVar4[8];
        xVar11 = pxVar4[9];
        *(undefined8 *)(pcVar3->mbctype + 0x18) = xVar12;
        *(undefined8 *)(pcVar3->mbctype + 0x20) = xVar13;
        xVar12 = pxVar4[10];
        xVar13 = pxVar4[0xb];
        *(undefined8 *)(pcVar3->mbctype + 0x28) = xVar10;
        *(undefined8 *)(pcVar3->mbctype + 0x30) = xVar11;
        xVar10 = pxVar4[0xc];
        xVar11 = pxVar4[0xd];
        *(undefined8 *)(pcVar3->mbctype + 0x38) = xVar12;
        *(undefined8 *)(pcVar3->mbctype + 0x40) = xVar13;
        xVar12 = pxVar4[0xe];
        xVar13 = pxVar4[0xf];
        *(undefined8 *)(pcVar3->mbctype + 0x48) = xVar10;
        *(undefined8 *)(pcVar3->mbctype + 0x50) = xVar11;
        pcVar6 = (crt::multibyte_data*)(pcVar3->mbctype + 0x68);
        *(undefined8 *)(pcVar3->mbctype + 0x58) = xVar12;
        *(undefined8 *)(pcVar3->mbctype + 0x60) = xVar13;
        iVar7 = iVar7 + -1;
        pxVar15 = pxVar4 + 0x10;
      } while (iVar7 != 0);
      xVar11 = pxVar4[0x10];
      xVar12 = pxVar4[0x11];
      xVar13 = pxVar4[0x12];
      xVar14 = pxVar4[0x13];
      xVar10 = pxVar4[0x14];
      pcVar6->refcount = (int4)xVar11;
      pcVar6->mbcodepage = (int4)((uint8)xVar11 >> 0x20);
      *(undefined8 *)(pcVar3->mbctype + 0x70) = xVar12;
      *(undefined8 *)(pcVar3->mbctype + 0x78) = xVar13;
      *(undefined8 *)(pcVar3->mbctype + 0x80) = xVar14;
      *(undefined8 *)(pcVar3->mbctype + 0x88) = xVar10;
      pcVar2->refcount = 0;
      iVar1 = _setmbcp_nolock(iVar1,pcVar2);
      if (iVar1 == -1) {
        piVar5 = _errno();
        *piVar5 = 0x16;
        _free_base(pcVar2);
        iVar1 = -1;
      }
      else {
        if (!param_2) {
          acrt::set_locale_changed();
        }
        pcVar6 = local_res18->_multibyte_info;
        LOCK();
        iVar9 = pcVar6->refcount;
        pcVar6->refcount = pcVar6->refcount + -1;
        UNLOCK();
        if ((iVar9 == 1) && (local_res18->_multibyte_info != (crt::multibyte_data*)0x1400191e0)) {
          _free_base(local_res18->_multibyte_info);
        }
        pcVar2->refcount = 1;
        local_res18->_multibyte_info = pcVar2;
        if ((__globallocalestatus & local_res18->_own_locale) == 0) {
          sStack_258.ptd = &local_res18;
          sStack_258.current_multibyte_data = &local_res20;
          local_264.lock_id = ::acrt::lock_id::__acrt_multibyte_cp_lock;
          local_260[0].lock_id = ::acrt::lock_id::__acrt_multibyte_cp_lock;
          crt::seh_guarded_call_void::operator_lambda_efdfa57d1f175319df784efa44bb7b81_lambda_5f0a4c1567f8adc6734073e5d1e1b35c___lambda_2e8a7d3640ea6ccb4c2413664c2db6fd__
                    (local_268,local_260,&sStack_258,&local_264);
          if (param_2) {
            acrt::initial_locale_pointers.mbcinfo = *local_res20;
          }
        }
        _free_base(static_cast<void_t*>(nullptr));
      }
    }
  }
  return iVar1;
}
```
