# Function `crt::seh_guarded_call_void::operator_lambda_efdfa57d1f175319df784efa44bb7b81_lambda_5f0a4c1567f8adc6734073e5d1e1b35c___lambda_2e8a7d3640ea6ccb4c2413664c2db6fd__` at `0x140003F38`

## Function information

- **Entry address:** `0x140003F38`
- **Name:** `crt::seh_guarded_call_void::operator_lambda_efdfa57d1f175319df784efa44bb7b81_lambda_5f0a4c1567f8adc6734073e5d1e1b35c___lambda_2e8a7d3640ea6ccb4c2413664c2db6fd__`
- **Namespace:** `crt::seh_guarded_call_void`
- **Signature:** `void_t __thiscall operator_lambda_efdfa57d1f175319df784efa44bb7b81_lambda_5f0a4c1567f8adc6734073e5d1e1b35c___lambda_2e8a7d3640ea6ccb4c2413664c2db6fd__(::crt::seh_guarded_call_void_* this, ::acrt::lock_and_call::__l2::_lambda_efdfa57d1f175319df784efa44bb7b81* param_1, ::setmbcp_internal_ns::__l2::_lambda_5f0a4c1567f8adc6734073e5d1e1b35c* param_2, ::acrt::lock_and_call::__l2::_lambda_2e8a7d3640ea6ccb4c2413664c2db6fd* param_3)`
- **Body ranges:** `0x140003F38-0x140004105`
- **Body address count:** `462`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__thiscall`

## Call relationships

- **Called functions:** `6`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [_invalid_parameter_noinfo.md](_invalid_parameter_noinfo.md) — `_invalid_parameter_noinfo` at `0x140002A3C`
- [_errno.md](_errno.md) — `_errno` at `0x140002BBC`
- [_free_base.md](_free_base.md) — `_free_base` at `0x140002C00`
- [acrt__lock.md](acrt__lock.md) — `acrt::lock` at `0x140003B74`
- [acrt__unlock.md](acrt__unlock.md) — `acrt::unlock` at `0x140003B90`
- [memset.md](memset.md) — `memset` at `0x140006AA0`

### Calling functions

- [setmbcp_internal.md](setmbcp_internal.md) — `setmbcp_internal_` at `0x1400044B4`

</details>

## Low p-code

- **Original instructions:** `122`
- **P-code instructions (operations):** `518`

<details>
<summary>Expand low p-code</summary>

### `0x140003F38` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140003F3D` `MOV qword ptr [RSP + 0x20],R9`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(R9)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140003F42` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140003F43` `SUB RSP,0x40`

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

### `0x140003F47` `MOV RDI,R9`

```text
RDI = COPY(R9)
```

### `0x140003F4A` `MOV RBX,R8`

```text
RBX = COPY(R8)
```

### `0x140003F4D` `MOV ECX,dword ptr [RDX]`

```text
unique_23D00:4 = LOAD(ram, RDX)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x140003F4F` `CALL 0x140003b74`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140003F54:8)
CALL(ram[0x140003B74]:8)
```

### `0x140003F54` `NOP`

```text
<instruction has no p-code operations>
```

### `0x140003F55` `MOV RAX,qword ptr [RBX]`

```text
unique_23E00:8 = LOAD(ram, RBX)
RAX = COPY(unique_23E00:8)
```

### `0x140003F58` `MOV RCX,qword ptr [RAX]`

```text
unique_23E00:8 = LOAD(ram, RAX)
RCX = COPY(unique_23E00:8)
```

### `0x140003F5B` `MOV RAX,qword ptr [RCX + 0x88]`

```text
unique_9100:8 = INT_ADD(RCX, 0x88:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RAX = COPY(unique_23E00:8)
```

### `0x140003F62` `ADD RAX,0x18`

```text
CF = INT_CARRY(RAX, 0x18:8)
OF = INT_SCARRY(RAX, 0x18:8)
RAX = INT_ADD(RAX, 0x18:8)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140003F66` `MOV qword ptr [RSP + 0x58],RAX`

```text
unique_9D00:8 = INT_ADD(0x58:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140003F6B` `MOV RCX,qword ptr [0x140019e58]`

```text
RCX = COPY(ram[0x140019E58]:8)
```

### `0x140003F72` `MOV qword ptr [RSP + 0x20],RCX`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140003F77` `TEST RCX,RCX`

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

### `0x140003F7A` `JZ 0x140003feb`

```text
CBRANCH(ram[0x140003FEB]:8, ZF)
```

### `0x140003F7C` `TEST RAX,RAX`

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

### `0x140003F7F` `JZ 0x140003fde`

```text
CBRANCH(ram[0x140003FDE]:8, ZF)
```

### `0x140003F81` `MOV R8D,0x2`

```text
R8 = COPY(0x2:8)
```

### `0x140003F87` `MOV R9D,R8D`

```text
R9D = COPY(R8D)
R9 = INT_ZEXT(R9D)
```

### `0x140003F8A` `LEA EDX,[R8 + 0x7e]`

```text
unique_8F00:8 = INT_ADD(R8, 0x7E:8)
EDX = SUBPIECE(unique_8F00:8, 0x0:4)
RDX = INT_ZEXT(EDX)
```

### `0x140003F8E` `MOVUPS XMM0, xmmword ptr [RAX]`

```text
unique_D700:16 = LOAD(ram, RAX)
unique_10F400:16 = COPY(unique_D700:16)
XMM0_Da = COPY(unique_10F400:4)
XMM0_Db = COPY(unique_10F404:4)
XMM0_Dc = COPY(unique_10F408:4)
XMM0_Dd = COPY(unique_10F40C:4)
```

### `0x140003F91` `MOVUPS xmmword ptr [RCX], XMM0`

```text
unique_D700:16 = COPY(XMM0)
STORE(ram, RCX, unique_D700:16)
```

### `0x140003F94` `MOVUPS XMM1, xmmword ptr [RAX + 0x10]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x10:8)
unique_D700:16 = LOAD(ram, unique_8F00:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM1_Da = COPY(unique_10F400:4)
XMM1_Db = COPY(unique_10F404:4)
XMM1_Dc = COPY(unique_10F408:4)
XMM1_Dd = COPY(unique_10F40C:4)
```

### `0x140003F98` `MOVUPS xmmword ptr [RCX + 0x10], XMM1`

```text
unique_8F00:8 = INT_ADD(RCX, 0x10:8)
unique_D700:16 = COPY(XMM1)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x140003F9C` `MOVUPS XMM0, xmmword ptr [RAX + 0x20]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x20:8)
unique_D700:16 = LOAD(ram, unique_8F00:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM0_Da = COPY(unique_10F400:4)
XMM0_Db = COPY(unique_10F404:4)
XMM0_Dc = COPY(unique_10F408:4)
XMM0_Dd = COPY(unique_10F40C:4)
```

### `0x140003FA0` `MOVUPS xmmword ptr [RCX + 0x20], XMM0`

```text
unique_8F00:8 = INT_ADD(RCX, 0x20:8)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x140003FA4` `MOVUPS XMM1, xmmword ptr [RAX + 0x30]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x30:8)
unique_D700:16 = LOAD(ram, unique_8F00:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM1_Da = COPY(unique_10F400:4)
XMM1_Db = COPY(unique_10F404:4)
XMM1_Dc = COPY(unique_10F408:4)
XMM1_Dd = COPY(unique_10F40C:4)
```

### `0x140003FA8` `MOVUPS xmmword ptr [RCX + 0x30], XMM1`

```text
unique_8F00:8 = INT_ADD(RCX, 0x30:8)
unique_D700:16 = COPY(XMM1)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x140003FAC` `MOVUPS XMM0, xmmword ptr [RAX + 0x40]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x40:8)
unique_D700:16 = LOAD(ram, unique_8F00:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM0_Da = COPY(unique_10F400:4)
XMM0_Db = COPY(unique_10F404:4)
XMM0_Dc = COPY(unique_10F408:4)
XMM0_Dd = COPY(unique_10F40C:4)
```

### `0x140003FB0` `MOVUPS xmmword ptr [RCX + 0x40], XMM0`

```text
unique_8F00:8 = INT_ADD(RCX, 0x40:8)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x140003FB4` `MOVUPS XMM1, xmmword ptr [RAX + 0x50]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x50:8)
unique_D700:16 = LOAD(ram, unique_8F00:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM1_Da = COPY(unique_10F400:4)
XMM1_Db = COPY(unique_10F404:4)
XMM1_Dc = COPY(unique_10F408:4)
XMM1_Dd = COPY(unique_10F40C:4)
```

### `0x140003FB8` `MOVUPS xmmword ptr [RCX + 0x50], XMM1`

```text
unique_8F00:8 = INT_ADD(RCX, 0x50:8)
unique_D700:16 = COPY(XMM1)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x140003FBC` `MOVUPS XMM0, xmmword ptr [RAX + 0x60]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x60:8)
unique_D700:16 = LOAD(ram, unique_8F00:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM0_Da = COPY(unique_10F400:4)
XMM0_Db = COPY(unique_10F404:4)
XMM0_Dc = COPY(unique_10F408:4)
XMM0_Dd = COPY(unique_10F40C:4)
```

### `0x140003FC0` `MOVUPS xmmword ptr [RCX + 0x60], XMM0`

```text
unique_8F00:8 = INT_ADD(RCX, 0x60:8)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x140003FC4` `ADD RCX,RDX`

```text
CF = INT_CARRY(RCX, RDX)
OF = INT_SCARRY(RCX, RDX)
RCX = INT_ADD(RCX, RDX)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140003FC7` `MOVUPS XMM1, xmmword ptr [RAX + 0x70]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x70:8)
unique_D700:16 = LOAD(ram, unique_8F00:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM1_Da = COPY(unique_10F400:4)
XMM1_Db = COPY(unique_10F404:4)
XMM1_Dc = COPY(unique_10F408:4)
XMM1_Dd = COPY(unique_10F40C:4)
```

### `0x140003FCB` `MOVUPS xmmword ptr [RCX + -0x10], XMM1`

```text
unique_8F00:8 = INT_ADD(RCX, 0xFFFFFFFFFFFFFFF0:8)
unique_D700:16 = COPY(XMM1)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x140003FCF` `ADD RAX,RDX`

```text
CF = INT_CARRY(RAX, RDX)
OF = INT_SCARRY(RAX, RDX)
RAX = INT_ADD(RAX, RDX)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140003FD2` `SUB R9,0x1`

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

### `0x140003FD6` `JNZ 0x140003f8e`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140003F8E]:8, unique_24F00:1)
```

### `0x140003FD8` `MOV AL,byte ptr [RAX]`

```text
unique_23B00:1 = LOAD(ram, RAX)
AL = COPY(unique_23B00:1)
```

### `0x140003FDA` `MOV byte ptr [RCX],AL`

```text
unique_D200:1 = COPY(AL)
STORE(ram, RCX, unique_D200:1)
```

### `0x140003FDC` `JMP 0x140004005`

```text
BRANCH(ram[0x140004005]:8)
```

### `0x140003FDE` `XOR EDX,EDX`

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

### `0x140003FE0` `MOV R8D,0x101`

```text
R8 = COPY(0x101:8)
```

### `0x140003FE6` `CALL 0x140006aa0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140003FEB:8)
CALL(ram[0x140006AA0]:8)
```

### `0x140003FEB` `CALL 0x140002bbc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140003FF0:8)
CALL(ram[0x140002BBC]:8)
```

### `0x140003FF0` `MOV dword ptr [RAX],0x16`

```text
unique_D400:4 = COPY(0x16:4)
STORE(ram, RAX, unique_D400:4)
```

### `0x140003FF6` `CALL 0x140002a3c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140003FFB:8)
CALL(ram[0x140002A3C]:8)
```

### `0x140003FFB` `MOV R8D,0x2`

```text
R8 = COPY(0x2:8)
```

### `0x140004001` `LEA EDX,[R8 + 0x7e]`

```text
unique_8F00:8 = INT_ADD(R8, 0x7E:8)
EDX = SUBPIECE(unique_8F00:8, 0x0:4)
RDX = INT_ZEXT(EDX)
```

### `0x140004005` `MOV RAX,qword ptr [RBX]`

```text
unique_23E00:8 = LOAD(ram, RBX)
RAX = COPY(unique_23E00:8)
```

### `0x140004008` `MOV RCX,qword ptr [RAX]`

```text
unique_23E00:8 = LOAD(ram, RAX)
RCX = COPY(unique_23E00:8)
```

### `0x14000400B` `MOV RAX,qword ptr [RCX + 0x88]`

```text
unique_9100:8 = INT_ADD(RCX, 0x88:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RAX = COPY(unique_23E00:8)
```

### `0x140004012` `ADD RAX,0x119`

```text
CF = INT_CARRY(RAX, 0x119:8)
OF = INT_SCARRY(RAX, 0x119:8)
RAX = INT_ADD(RAX, 0x119:8)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004018` `MOV qword ptr [RSP + 0x28],RAX`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000401D` `MOV RCX,qword ptr [0x140019e60]`

```text
RCX = COPY(ram[0x140019E60]:8)
```

### `0x140004024` `MOV qword ptr [RSP + 0x30],RCX`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140004029` `TEST RCX,RCX`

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

### `0x14000402C` `JZ 0x14000408c`

```text
CBRANCH(ram[0x14000408C]:8, ZF)
```

### `0x14000402E` `TEST RAX,RAX`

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

### `0x140004031` `JZ 0x14000407f`

```text
CBRANCH(ram[0x14000407F]:8, ZF)
```

### `0x140004033` `MOVUPS XMM0, xmmword ptr [RAX]`

```text
unique_D700:16 = LOAD(ram, RAX)
unique_10F400:16 = COPY(unique_D700:16)
XMM0_Da = COPY(unique_10F400:4)
XMM0_Db = COPY(unique_10F404:4)
XMM0_Dc = COPY(unique_10F408:4)
XMM0_Dd = COPY(unique_10F40C:4)
```

### `0x140004036` `MOVUPS xmmword ptr [RCX], XMM0`

```text
unique_D700:16 = COPY(XMM0)
STORE(ram, RCX, unique_D700:16)
```

### `0x140004039` `MOVUPS XMM1, xmmword ptr [RAX + 0x10]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x10:8)
unique_D700:16 = LOAD(ram, unique_8F00:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM1_Da = COPY(unique_10F400:4)
XMM1_Db = COPY(unique_10F404:4)
XMM1_Dc = COPY(unique_10F408:4)
XMM1_Dd = COPY(unique_10F40C:4)
```

### `0x14000403D` `MOVUPS xmmword ptr [RCX + 0x10], XMM1`

```text
unique_8F00:8 = INT_ADD(RCX, 0x10:8)
unique_D700:16 = COPY(XMM1)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x140004041` `MOVUPS XMM0, xmmword ptr [RAX + 0x20]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x20:8)
unique_D700:16 = LOAD(ram, unique_8F00:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM0_Da = COPY(unique_10F400:4)
XMM0_Db = COPY(unique_10F404:4)
XMM0_Dc = COPY(unique_10F408:4)
XMM0_Dd = COPY(unique_10F40C:4)
```

### `0x140004045` `MOVUPS xmmword ptr [RCX + 0x20], XMM0`

```text
unique_8F00:8 = INT_ADD(RCX, 0x20:8)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x140004049` `MOVUPS XMM1, xmmword ptr [RAX + 0x30]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x30:8)
unique_D700:16 = LOAD(ram, unique_8F00:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM1_Da = COPY(unique_10F400:4)
XMM1_Db = COPY(unique_10F404:4)
XMM1_Dc = COPY(unique_10F408:4)
XMM1_Dd = COPY(unique_10F40C:4)
```

### `0x14000404D` `MOVUPS xmmword ptr [RCX + 0x30], XMM1`

```text
unique_8F00:8 = INT_ADD(RCX, 0x30:8)
unique_D700:16 = COPY(XMM1)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x140004051` `MOVUPS XMM0, xmmword ptr [RAX + 0x40]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x40:8)
unique_D700:16 = LOAD(ram, unique_8F00:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM0_Da = COPY(unique_10F400:4)
XMM0_Db = COPY(unique_10F404:4)
XMM0_Dc = COPY(unique_10F408:4)
XMM0_Dd = COPY(unique_10F40C:4)
```

### `0x140004055` `MOVUPS xmmword ptr [RCX + 0x40], XMM0`

```text
unique_8F00:8 = INT_ADD(RCX, 0x40:8)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x140004059` `MOVUPS XMM1, xmmword ptr [RAX + 0x50]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x50:8)
unique_D700:16 = LOAD(ram, unique_8F00:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM1_Da = COPY(unique_10F400:4)
XMM1_Db = COPY(unique_10F404:4)
XMM1_Dc = COPY(unique_10F408:4)
XMM1_Dd = COPY(unique_10F40C:4)
```

### `0x14000405D` `MOVUPS xmmword ptr [RCX + 0x50], XMM1`

```text
unique_8F00:8 = INT_ADD(RCX, 0x50:8)
unique_D700:16 = COPY(XMM1)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x140004061` `MOVUPS XMM0, xmmword ptr [RAX + 0x60]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x60:8)
unique_D700:16 = LOAD(ram, unique_8F00:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM0_Da = COPY(unique_10F400:4)
XMM0_Db = COPY(unique_10F404:4)
XMM0_Dc = COPY(unique_10F408:4)
XMM0_Dd = COPY(unique_10F40C:4)
```

### `0x140004065` `MOVUPS xmmword ptr [RCX + 0x60], XMM0`

```text
unique_8F00:8 = INT_ADD(RCX, 0x60:8)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x140004069` `ADD RCX,RDX`

```text
CF = INT_CARRY(RCX, RDX)
OF = INT_SCARRY(RCX, RDX)
RCX = INT_ADD(RCX, RDX)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000406C` `MOVUPS XMM1, xmmword ptr [RAX + 0x70]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x70:8)
unique_D700:16 = LOAD(ram, unique_8F00:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM1_Da = COPY(unique_10F400:4)
XMM1_Db = COPY(unique_10F404:4)
XMM1_Dc = COPY(unique_10F408:4)
XMM1_Dd = COPY(unique_10F40C:4)
```

### `0x140004070` `MOVUPS xmmword ptr [RCX + -0x10], XMM1`

```text
unique_8F00:8 = INT_ADD(RCX, 0xFFFFFFFFFFFFFFF0:8)
unique_D700:16 = COPY(XMM1)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x140004074` `ADD RAX,RDX`

```text
CF = INT_CARRY(RAX, RDX)
OF = INT_SCARRY(RAX, RDX)
RAX = INT_ADD(RAX, RDX)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004077` `SUB R8,0x1`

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

### `0x14000407B` `JNZ 0x140004033`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140004033]:8, unique_24F00:1)
```

### `0x14000407D` `JMP 0x14000409c`

```text
BRANCH(ram[0x14000409C]:8)
```

### `0x14000407F` `XOR EDX,EDX`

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

### `0x140004081` `MOV R8D,0x100`

```text
R8 = COPY(0x100:8)
```

### `0x140004087` `CALL 0x140006aa0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000408C:8)
CALL(ram[0x140006AA0]:8)
```

### `0x14000408C` `CALL 0x140002bbc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004091:8)
CALL(ram[0x140002BBC]:8)
```

### `0x140004091` `MOV dword ptr [RAX],0x16`

```text
unique_D400:4 = COPY(0x16:4)
STORE(ram, RAX, unique_D400:4)
```

### `0x140004097` `CALL 0x140002a3c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000409C:8)
CALL(ram[0x140002A3C]:8)
```

### `0x14000409C` `MOV RAX,qword ptr [RBX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x1400040A0` `MOV RCX,qword ptr [RAX]`

```text
unique_23E00:8 = LOAD(ram, RAX)
RCX = COPY(unique_23E00:8)
```

### `0x1400040A3` `MOV RDX,qword ptr [RCX]`

```text
unique_23E00:8 = LOAD(ram, RCX)
RDX = COPY(unique_23E00:8)
```

### `0x1400040A6` `OR EAX,0xffffffff`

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

### `0x1400040A9` `XADD.LOCK dword ptr [RDX],EAX`

```text
CALLOTHER(0x11:4)
unique_D400:4 = LOAD(ram, RDX)
CF = INT_CARRY(unique_D400:4, EAX)
unique_D400:4 = LOAD(ram, RDX)
OF = INT_SCARRY(unique_D400:4, EAX)
unique_D400:4 = LOAD(ram, RDX)
unique_19D600:4 = INT_ADD(unique_D400:4, EAX)
unique_D400:4 = LOAD(ram, RDX)
EAX = COPY(unique_D400:4)
unique_D400:4 = COPY(unique_19D600:4)
STORE(ram, RDX, unique_D400:4)
SF = INT_SLESS(unique_19D600:4, 0x0:4)
ZF = INT_EQUAL(unique_19D600:4, 0x0:4)
unique_58300:4 = INT_AND(unique_19D600:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
CALLOTHER(0x12:4)
```

### `0x1400040AD` `CMP EAX,0x1`

```text
unique_78B00:4 = COPY(EAX)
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

### `0x1400040B0` `JNZ 0x1400040cd`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x1400040CD]:8, unique_24F00:1)
```

### `0x1400040B2` `MOV RAX,qword ptr [RBX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x1400040B6` `MOV RCX,qword ptr [RAX]`

```text
unique_23E00:8 = LOAD(ram, RAX)
RCX = COPY(unique_23E00:8)
```

### `0x1400040B9` `LEA RAX,[0x1400191e0]`

```text
RAX = COPY(0x1400191E0:8)
```

### `0x1400040C0` `CMP qword ptr [RCX],RAX`

```text
unique_23E00:8 = LOAD(ram, RCX)
unique_79A00:8 = COPY(unique_23E00:8)
CF = INT_LESS(unique_79A00:8, RAX)
OF = INT_SBORROW(unique_79A00:8, RAX)
unique_79C00:8 = INT_SUB(unique_79A00:8, RAX)
SF = INT_SLESS(unique_79C00:8, 0x0:8)
ZF = INT_EQUAL(unique_79C00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79C00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400040C3` `JZ 0x1400040cd`

```text
CBRANCH(ram[0x1400040CD]:8, ZF)
```

### `0x1400040C5` `MOV RCX,qword ptr [RCX]`

```text
unique_23E00:8 = LOAD(ram, RCX)
RCX = COPY(unique_23E00:8)
```

### `0x1400040C8` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400040CD:8)
CALL(ram[0x140002C00]:8)
```

### `0x1400040CD` `MOV RAX,qword ptr [RBX]`

```text
unique_23E00:8 = LOAD(ram, RBX)
RAX = COPY(unique_23E00:8)
```

### `0x1400040D0` `MOV RDX,qword ptr [RAX]`

```text
unique_23E00:8 = LOAD(ram, RAX)
RDX = COPY(unique_23E00:8)
```

### `0x1400040D3` `MOV RAX,qword ptr [RBX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x1400040D7` `MOV RCX,qword ptr [RAX]`

```text
unique_23E00:8 = LOAD(ram, RAX)
RCX = COPY(unique_23E00:8)
```

### `0x1400040DA` `MOV RAX,qword ptr [RDX + 0x88]`

```text
unique_9100:8 = INT_ADD(RDX, 0x88:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RAX = COPY(unique_23E00:8)
```

### `0x1400040E1` `MOV qword ptr [RCX],RAX`

```text
unique_D500:8 = COPY(RAX)
STORE(ram, RCX, unique_D500:8)
```

### `0x1400040E4` `MOV RAX,qword ptr [RBX]`

```text
unique_23E00:8 = LOAD(ram, RBX)
RAX = COPY(unique_23E00:8)
```

### `0x1400040E7` `MOV RCX,qword ptr [RAX]`

```text
unique_23E00:8 = LOAD(ram, RAX)
RCX = COPY(unique_23E00:8)
```

### `0x1400040EA` `MOV RAX,qword ptr [RCX + 0x88]`

```text
unique_9100:8 = INT_ADD(RCX, 0x88:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RAX = COPY(unique_23E00:8)
```

### `0x1400040F1` `INC.LOCK dword ptr [RAX]`

```text
CALLOTHER(0x11:4)
unique_D400:4 = LOAD(ram, RAX)
OF = INT_SCARRY(unique_D400:4, 0x1:4)
unique_D400:4 = LOAD(ram, RAX)
unique_D400:4 = INT_ADD(unique_D400:4, 0x1:4)
STORE(ram, RAX, unique_D400:4)
unique_D400:4 = LOAD(ram, RAX)
SF = INT_SLESS(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, RAX)
ZF = INT_EQUAL(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, RAX)
unique_58300:4 = INT_AND(unique_D400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
CALLOTHER(0x12:4)
```

### `0x1400040F4` `MOV ECX,dword ptr [RDI]`

```text
unique_23D00:4 = LOAD(ram, RDI)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x1400040F6` `CALL 0x140003b90`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400040FB:8)
CALL(ram[0x140003B90]:8)
```

### `0x1400040FB` `MOV RBX,qword ptr [RSP + 0x50]`

```text
unique_9D00:8 = INT_ADD(0x50:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x140004100` `ADD RSP,0x40`

```text
CF = INT_CARRY(RSP, 0x40:8)
OF = INT_SCARRY(RSP, 0x40:8)
RSP = INT_ADD(RSP, 0x40:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004104` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x140004105` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `this` | `PdbSignaturePointer_13` |
| Parameter `param_2` | `PdbSignaturePointer_26` |
| Parameter `param_3` | `PdbSignaturePointer_27` |
| Parameter `param_1` | `PdbSignaturePointer_28` |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_140003F38/FUN_140003F38.h"
#include "types/builtins.h"
#include "types/pdb/crt/crt.h"
#include "functions/FUN_140002A3C/FUN_140002A3C.h"
#include "functions/FUN_140002BBC/FUN_140002BBC.h"
#include "functions/FUN_140002C00/FUN_140002C00.h"
#include "functions/FUN_140003B74/FUN_140003B74.h"
#include "functions/FUN_140003B90/FUN_140003B90.h"
#include "functions/FUN_140006AA0/FUN_140006AA0.h"
#include "globals/data/_global/default.h"
#include "globals/data/acrt/default.h"


void_t __thiscall crt::seh_guarded_call_void::operator_lambda_efdfa57d1f175319df784efa44bb7b81_lambda_5f0a4c1567f8adc6734073e5d1e1b35c___lambda_2e8a7d3640ea6ccb4c2413664c2db6fd__(::crt::seh_guarded_call_void_* this_, ::acrt::lock_and_call::__l2::_lambda_efdfa57d1f175319df784efa44bb7b81* param_1, ::setmbcp_internal_ns::__l2::_lambda_5f0a4c1567f8adc6734073e5d1e1b35c* param_2, ::acrt::lock_and_call::__l2::_lambda_2e8a7d3640ea6ccb4c2413664c2db6fd* param_3)

{
  uint1 *puVar1;
  int4* piVar2;
  uint1 *puVar3;
  uint1 *puVar4;
  undefined8 *pxVar5;
  int8 iVar6;
  int4 iVar7;
  crt::multibyte_data* pcVar8;
  undefined8 xVar9;

  acrt::lock(param_1->lock_id);
  puVar1 = (*param_2->ptd)->_multibyte_info->mbctype;
  if (reinterpret_cast<uint1 *>(_mbctype) == 0) {
code_r0x000140003feb:
    piVar2 = _errno();
    *piVar2 = 0x16;
    _invalid_parameter_noinfo();
  }
  else {
    if (puVar1 == 0) {
      memset();
      goto code_r0x000140003feb;
    }
    iVar6 = 2;
    puVar3 = reinterpret_cast<uint1 *>(_mbctype);
    do {
      xVar9 = *(undefined8 *)(puVar1 + 8);
      *(undefined8 *)puVar3 = *(undefined8 *)puVar1;
      *(undefined8 *)(puVar3 + 8) = xVar9;
      xVar9 = *(undefined8 *)(puVar1 + 0x18);
      *(undefined8 *)(puVar3 + 0x10) = *(undefined8 *)(puVar1 + 0x10);
      *(undefined8 *)(puVar3 + 0x18) = xVar9;
      xVar9 = *(undefined8 *)(puVar1 + 0x28);
      *(undefined8 *)(puVar3 + 0x20) = *(undefined8 *)(puVar1 + 0x20);
      *(undefined8 *)(puVar3 + 0x28) = xVar9;
      xVar9 = *(undefined8 *)(puVar1 + 0x38);
      *(undefined8 *)(puVar3 + 0x30) = *(undefined8 *)(puVar1 + 0x30);
      *(undefined8 *)(puVar3 + 0x38) = xVar9;
      xVar9 = *(undefined8 *)(puVar1 + 0x48);
      *(undefined8 *)(puVar3 + 0x40) = *(undefined8 *)(puVar1 + 0x40);
      *(undefined8 *)(puVar3 + 0x48) = xVar9;
      xVar9 = *(undefined8 *)(puVar1 + 0x58);
      *(undefined8 *)(puVar3 + 0x50) = *(undefined8 *)(puVar1 + 0x50);
      *(undefined8 *)(puVar3 + 0x58) = xVar9;
      xVar9 = *(undefined8 *)(puVar1 + 0x68);
      *(undefined8 *)(puVar3 + 0x60) = *(undefined8 *)(puVar1 + 0x60);
      *(undefined8 *)(puVar3 + 0x68) = xVar9;
      puVar4 = puVar3 + 0x80;
      xVar9 = *(undefined8 *)(puVar1 + 0x78);
      *(undefined8 *)(puVar3 + 0x70) = *(undefined8 *)(puVar1 + 0x70);
      *(undefined8 *)(puVar3 + 0x78) = xVar9;
      puVar1 = puVar1 + 0x80;
      iVar6 = iVar6 + -1;
      puVar3 = puVar4;
    } while (iVar6 != 0);
    *puVar4 = *puVar1;
  }
  iVar6 = 2;
  puVar1 = (*param_2->ptd)->_multibyte_info->mbcasemap;
  if (reinterpret_cast<undefined8 *>(_mbcasemap) != 0) {
    pxVar5 = reinterpret_cast<undefined8 *>(_mbcasemap);
    if (puVar1 != 0) {
      do {
        xVar9 = *(undefined8 *)(puVar1 + 8);
        *pxVar5 = *(undefined8 *)puVar1;
        pxVar5[1] = xVar9;
        xVar9 = *(undefined8 *)(puVar1 + 0x18);
        pxVar5[2] = *(undefined8 *)(puVar1 + 0x10);
        pxVar5[3] = xVar9;
        xVar9 = *(undefined8 *)(puVar1 + 0x28);
        pxVar5[4] = *(undefined8 *)(puVar1 + 0x20);
        pxVar5[5] = xVar9;
        xVar9 = *(undefined8 *)(puVar1 + 0x38);
        pxVar5[6] = *(undefined8 *)(puVar1 + 0x30);
        pxVar5[7] = xVar9;
        xVar9 = *(undefined8 *)(puVar1 + 0x48);
        pxVar5[8] = *(undefined8 *)(puVar1 + 0x40);
        pxVar5[9] = xVar9;
        xVar9 = *(undefined8 *)(puVar1 + 0x58);
        pxVar5[10] = *(undefined8 *)(puVar1 + 0x50);
        pxVar5[0xb] = xVar9;
        xVar9 = *(undefined8 *)(puVar1 + 0x68);
        pxVar5[0xc] = *(undefined8 *)(puVar1 + 0x60);
        pxVar5[0xd] = xVar9;
        xVar9 = *(undefined8 *)(puVar1 + 0x78);
        pxVar5[0xe] = *(undefined8 *)(puVar1 + 0x70);
        pxVar5[0xf] = xVar9;
        puVar1 = puVar1 + 0x80;
        iVar6 = iVar6 + -1;
        pxVar5 = pxVar5 + 0x10;
      } while (iVar6 != 0);
      goto code_r0x00014000409c;
    }
    memset();
  }
  piVar2 = _errno();
  *piVar2 = 0x16;
  _invalid_parameter_noinfo();
code_r0x00014000409c:
  pcVar8 = **param_2->current_multibyte_data;
  LOCK();
  iVar7 = pcVar8->refcount;
  pcVar8->refcount = pcVar8->refcount + -1;
  UNLOCK();
  if ((iVar7 == 1) && (**param_2->current_multibyte_data != (crt::multibyte_data*)0x1400191e0)) {
    _free_base(**param_2->current_multibyte_data);
  }
  **param_2->current_multibyte_data = (*param_2->ptd)->_multibyte_info;
  pcVar8 = (*param_2->ptd)->_multibyte_info;
  LOCK();
  pcVar8->refcount = pcVar8->refcount + 1;
  UNLOCK();
  acrt::unlock(param_3->lock_id);
  return;
}
```
