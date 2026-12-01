# Function `_write_internal` at `0x14000CD38`

## Function information

- **Entry address:** `0x14000CD38`
- **Name:** `_write_internal`
- **Namespace:** `Global`
- **Signature:** `int4 __cdecl _write_internal(int4 param_1, void_t* param_2, uint4 param_3, ::crt::cached_ptd_host_* param_4)`
- **Body ranges:** `0x14000CD38-0x14000CE54`
- **Body address count:** `285`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `4`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [_invalid_parameter_internal.md](_invalid_parameter_internal.md) — `_invalid_parameter_internal` at `0x140002984`
- [acrt__lowio_lock_fh.md](acrt__lowio_lock_fh.md) — `lowio_lock_fh` at `0x14000C0A8`
- [acrt__lowio_unlock_fh.md](acrt__lowio_unlock_fh.md) — `lowio_unlock_fh` at `0x14000C0D0`
- [_write_nolock.md](_write_nolock.md) — `_write_nolock` at `0x14000CE58`

### Calling functions

- [acrt__stdio__flush_nolock.md](acrt__stdio__flush_nolock.md) — `flush_nolock` at `0x14000BE9C`

</details>

## Low p-code

- **Original instructions:** `79`
- **P-code instructions (operations):** `404`

<details>
<summary>Expand low p-code</summary>

### `0x14000CD38` `MOV qword ptr [RSP + 0x18],RBX`

```text
unique_9D00:8 = INT_ADD(0x18:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000CD3D` `MOV qword ptr [RSP + 0x10],RDX`

```text
unique_9D00:8 = INT_ADD(0x10:8, RSP)
unique_D500:8 = COPY(RDX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000CD42` `MOV dword ptr [RSP + 0x8],ECX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D400:4 = COPY(ECX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x14000CD46` `PUSH RSI`

```text
unique_4F900:8 = COPY(RSI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000CD47` `PUSH R12`

```text
unique_4F900:8 = COPY(R12)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000CD49` `PUSH R13`

```text
unique_4F900:8 = COPY(R13)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000CD4B` `PUSH R14`

```text
unique_4F900:8 = COPY(R14)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000CD4D` `PUSH R15`

```text
unique_4F900:8 = COPY(R15)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000CD4F` `SUB RSP,0x30`

```text
CF = INT_LESS(RSP, 0x30:8)
OF = INT_SBORROW(RSP, 0x30:8)
RSP = INT_SUB(RSP, 0x30:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000CD53` `MOV RBX,R9`

```text
RBX = COPY(R9)
```

### `0x14000CD56` `MOV R13D,R8D`

```text
R13D = COPY(R8D)
R13 = INT_ZEXT(R13D)
```

### `0x14000CD59` `MOVSXD RSI,ECX`

```text
RSI = INT_SEXT(ECX)
```

### `0x14000CD5C` `CMP ESI,-0x2`

```text
unique_78B00:4 = COPY(ESI)
CF = INT_LESS(unique_78B00:4, 0xFFFFFFFE:4)
OF = INT_SBORROW(unique_78B00:4, 0xFFFFFFFE:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0xFFFFFFFE:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000CD5F` `JNZ 0x14000cd8e`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000CD8E]:8, unique_24F00:1)
```

### `0x14000CD61` `MOV byte ptr [R9 + 0x38],0x1`

```text
unique_8F00:8 = INT_ADD(R9, 0x38:8)
unique_D200:1 = COPY(0x1:1)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x14000CD66` `AND dword ptr [R9 + 0x34],0x0`

```text
unique_8F00:8 = INT_ADD(R9, 0x34:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_D400:4 = INT_AND(unique_D400:4, 0x0:4)
STORE(ram, unique_8F00:8, unique_D400:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
SF = INT_SLESS(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
ZF = INT_EQUAL(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_58300:4 = INT_AND(unique_D400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000CD6B` `MOV byte ptr [R9 + 0x30],0x1`

```text
unique_8F00:8 = INT_ADD(R9, 0x30:8)
unique_D200:1 = COPY(0x1:1)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x14000CD70` `MOV dword ptr [R9 + 0x2c],0x9`

```text
unique_8F00:8 = INT_ADD(R9, 0x2C:8)
unique_D400:4 = COPY(0x9:4)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000CD78` `OR EAX,0xffffffff`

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

### `0x14000CD7B` `MOV RBX,qword ptr [RSP + 0x70]`

```text
unique_9D00:8 = INT_ADD(0x70:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x14000CD80` `ADD RSP,0x30`

```text
CF = INT_CARRY(RSP, 0x30:8)
OF = INT_SCARRY(RSP, 0x30:8)
RSP = INT_ADD(RSP, 0x30:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000CD84` `POP R15`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R15 = COPY(unique_A7200:8)
```

### `0x14000CD86` `POP R14`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R14 = COPY(unique_A7200:8)
```

### `0x14000CD88` `POP R13`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R13 = COPY(unique_A7200:8)
```

### `0x14000CD8A` `POP R12`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R12 = COPY(unique_A7200:8)
```

### `0x14000CD8C` `POP RSI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RSI = COPY(unique_A7200:8)
```

### `0x14000CD8D` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x14000CD8E` `TEST ECX,ECX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3300:4 = INT_AND(ECX, ECX)
SF = INT_SLESS(unique_D3300:4, 0x0:4)
ZF = INT_EQUAL(unique_D3300:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D3300:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000CD90` `JS 0x14000cda1`

```text
CBRANCH(ram[0x14000CDA1]:8, SF)
```

### `0x14000CD92` `CMP ESI,dword ptr [0x14001a9d0]`

```text
unique_7A600:4 = COPY(ram[0x14001A9D0]:4)
CF = INT_LESS(ESI, unique_7A600:4)
OF = INT_SBORROW(ESI, unique_7A600:4)
unique_7A800:4 = INT_SUB(ESI, unique_7A600:4)
SF = INT_SLESS(unique_7A800:4, 0x0:4)
ZF = INT_EQUAL(unique_7A800:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A800:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000CD98` `JNC 0x14000cda1`

```text
unique_24D00:1 = BOOL_NEGATE(CF)
CBRANCH(ram[0x14000CDA1]:8, unique_24D00:1)
```

### `0x14000CD9A` `MOV EAX,0x1`

```text
RAX = COPY(0x1:8)
```

### `0x14000CD9F` `JMP 0x14000cda3`

```text
BRANCH(ram[0x14000CDA3]:8)
```

### `0x14000CDA1` `XOR EAX,EAX`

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

### `0x14000CDA3` `TEST EAX,EAX`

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

### `0x14000CDA5` `JNZ 0x14000cdda`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000CDDA]:8, unique_24F00:1)
```

### `0x14000CDA7` `MOV byte ptr [R9 + 0x38],0x1`

```text
unique_8F00:8 = INT_ADD(R9, 0x38:8)
unique_D200:1 = COPY(0x1:1)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x14000CDAC` `AND dword ptr [R9 + 0x34],0x0`

```text
unique_8F00:8 = INT_ADD(R9, 0x34:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_D400:4 = INT_AND(unique_D400:4, 0x0:4)
STORE(ram, unique_8F00:8, unique_D400:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
SF = INT_SLESS(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
ZF = INT_EQUAL(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_58300:4 = INT_AND(unique_D400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000CDB1` `MOV byte ptr [R9 + 0x30],0x1`

```text
unique_8F00:8 = INT_ADD(R9, 0x30:8)
unique_D200:1 = COPY(0x1:1)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x14000CDB6` `MOV dword ptr [R9 + 0x2c],0x9`

```text
unique_8F00:8 = INT_ADD(R9, 0x2C:8)
unique_D400:4 = COPY(0x9:4)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000CDBE` `MOV qword ptr [RSP + 0x28],RBX`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000CDC3` `AND qword ptr [RSP + 0x20],0x0`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D500:8 = LOAD(ram, unique_9D00:8)
unique_D500:8 = INT_AND(unique_D500:8, 0x0:8)
STORE(ram, unique_9D00:8, unique_D500:8)
unique_D500:8 = LOAD(ram, unique_9D00:8)
SF = INT_SLESS(unique_D500:8, 0x0:8)
unique_D500:8 = LOAD(ram, unique_9D00:8)
ZF = INT_EQUAL(unique_D500:8, 0x0:8)
unique_D500:8 = LOAD(ram, unique_9D00:8)
unique_58300:8 = INT_AND(unique_D500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000CDC9` `XOR R9D,R9D`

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

### `0x14000CDCC` `XOR R8D,R8D`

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

### `0x14000CDCF` `XOR EDX,EDX`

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

### `0x14000CDD1` `XOR ECX,ECX`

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

### `0x14000CDD3` `CALL 0x140002984`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000CDD8:8)
CALL(ram[0x140002984]:8)
```

### `0x14000CDD8` `JMP 0x14000cd78`

```text
BRANCH(ram[0x14000CD78]:8)
```

### `0x14000CDDA` `MOV RAX,RSI`

```text
RAX = COPY(RSI)
```

### `0x14000CDDD` `MOV R15,RSI`

```text
R15 = COPY(RSI)
```

### `0x14000CDE0` `SAR R15,0x6`

```text
unique_C3A00:4 = INT_AND(0x6:4, 0x3F:4)
unique_C3B00:8 = COPY(R15)
R15 = INT_SRIGHT(R15, unique_C3A00:4)
unique_5B800:1 = INT_EQUAL(unique_C3A00:4, 0x0:4)
unique_5B900:4 = INT_SUB(unique_C3A00:4, 0x1:4)
unique_5BA00:8 = INT_SRIGHT(unique_C3B00:8, unique_5B900:4)
unique_5BB00:8 = INT_AND(unique_5BA00:8, 0x1:8)
unique_5BC00:1 = INT_NOTEQUAL(unique_5BB00:8, 0x0:8)
unique_0:1 = COPY(unique_5B800:1)
unique_100:1 = INT_MULT(unique_0:1, CF)
unique_200:1 = BOOL_NEGATE(unique_5B800:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5BC00:1)
CF = INT_OR(unique_100:1, unique_400:1)
unique_5BD00:1 = INT_EQUAL(unique_C3A00:4, 0x1:4)
unique_0:1 = COPY(unique_5BD00:1)
unique_100:1 = INT_MULT(unique_0:1, 0x0:1)
unique_200:1 = BOOL_NEGATE(unique_5BD00:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, OF)
OF = INT_OR(unique_100:1, unique_400:1)
unique_58800:1 = INT_NOTEQUAL(unique_C3A00:4, 0x0:4)
unique_58A00:1 = INT_SLESS(R15, 0x0:8)
unique_58B00:1 = BOOL_NEGATE(unique_58800:1)
unique_58C00:1 = INT_AND(unique_58B00:1, SF)
unique_58D00:1 = INT_AND(unique_58800:1, unique_58A00:1)
SF = INT_OR(unique_58C00:1, unique_58D00:1)
unique_59000:1 = INT_EQUAL(R15, 0x0:8)
unique_59100:1 = BOOL_NEGATE(unique_58800:1)
unique_59200:1 = INT_AND(unique_59100:1, ZF)
unique_59300:1 = INT_AND(unique_58800:1, unique_59000:1)
ZF = INT_OR(unique_59200:1, unique_59300:1)
unique_59500:8 = INT_AND(R15, 0xFF:8)
unique_59600:1 = POPCOUNT(unique_59500:8)
unique_59700:1 = INT_AND(unique_59600:1, 0x1:1)
unique_59900:1 = INT_EQUAL(unique_59700:1, 0x0:1)
unique_59A00:1 = BOOL_NEGATE(unique_58800:1)
unique_59B00:1 = INT_AND(unique_59A00:1, PF)
unique_59C00:1 = INT_AND(unique_58800:1, unique_59900:1)
PF = INT_OR(unique_59B00:1, unique_59C00:1)
```

### `0x14000CDE4` `LEA RCX,[0x14001a5d0]`

```text
RCX = COPY(0x14001A5D0:8)
```

### `0x14000CDEB` `AND EAX,0x3f`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EAX = INT_AND(EAX, 0x3F:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000CDEE` `LEA R12,[RAX + RAX*0x8]`

```text
unique_9300:8 = INT_MULT(RAX, 0x8:8)
unique_9500:8 = INT_ADD(RAX, unique_9300:8)
R12 = COPY(unique_9500:8)
```

### `0x14000CDF2` `MOV RAX,qword ptr [RCX + R15*0x8]`

```text
unique_9300:8 = INT_MULT(R15, 0x8:8)
unique_9500:8 = INT_ADD(RCX, unique_9300:8)
unique_23E00:8 = LOAD(ram, unique_9500:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000CDF6` `TEST byte ptr [RAX + R12*0x8 + 0x38],0x1`

```text
unique_9E00:8 = INT_ADD(0x38:8, RAX)
unique_9F00:8 = INT_MULT(R12, 0x8:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_23B00:1 = LOAD(ram, unique_A100:8)
unique_D2700:1 = INT_AND(unique_23B00:1, 0x1:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000CDFC` `JZ 0x14000cda7`

```text
CBRANCH(ram[0x14000CDA7]:8, ZF)
```

### `0x14000CDFE` `MOV ECX,ESI`

```text
ECX = COPY(ESI)
RCX = INT_ZEXT(ECX)
```

### `0x14000CE00` `CALL 0x14000c0a8`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000CE05:8)
CALL(ram[0x14000C0A8]:8)
```

### `0x14000CE05` `OR R14D,0xffffffff`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R14D = INT_OR(R14D, 0xFFFFFFFF:4)
R14 = INT_ZEXT(R14D)
SF = INT_SLESS(R14D, 0x0:4)
ZF = INT_EQUAL(R14D, 0x0:4)
unique_58300:4 = INT_AND(R14D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000CE09` `LEA RAX,[0x14001a5d0]`

```text
RAX = COPY(0x14001A5D0:8)
```

### `0x14000CE10` `MOV RAX,qword ptr [RAX + R15*0x8]`

```text
unique_9300:8 = INT_MULT(R15, 0x8:8)
unique_9500:8 = INT_ADD(RAX, unique_9300:8)
unique_23E00:8 = LOAD(ram, unique_9500:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000CE14` `TEST byte ptr [RAX + R12*0x8 + 0x38],0x1`

```text
unique_9E00:8 = INT_ADD(0x38:8, RAX)
unique_9F00:8 = INT_MULT(R12, 0x8:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_23B00:1 = LOAD(ram, unique_A100:8)
unique_D2700:1 = INT_AND(unique_23B00:1, 0x1:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000CE1A` `JNZ 0x14000ce31`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000CE31]:8, unique_24F00:1)
```

### `0x14000CE1C` `MOV byte ptr [RBX + 0x30],0x1`

```text
unique_8F00:8 = INT_ADD(RBX, 0x30:8)
unique_D200:1 = COPY(0x1:1)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x14000CE20` `MOV dword ptr [RBX + 0x2c],0x9`

```text
unique_8F00:8 = INT_ADD(RBX, 0x2C:8)
unique_D400:4 = COPY(0x9:4)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000CE27` `MOV byte ptr [RBX + 0x38],0x1`

```text
unique_8F00:8 = INT_ADD(RBX, 0x38:8)
unique_D200:1 = COPY(0x1:1)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x14000CE2B` `AND dword ptr [RBX + 0x34],0x0`

```text
unique_8F00:8 = INT_ADD(RBX, 0x34:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_D400:4 = INT_AND(unique_D400:4, 0x0:4)
STORE(ram, unique_8F00:8, unique_D400:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
SF = INT_SLESS(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
ZF = INT_EQUAL(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_58300:4 = INT_AND(unique_D400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000CE2F` `JMP 0x14000ce46`

```text
BRANCH(ram[0x14000CE46]:8)
```

### `0x14000CE31` `MOV R9,RBX`

```text
R9 = COPY(RBX)
```

### `0x14000CE34` `MOV R8D,R13D`

```text
R8D = COPY(R13D)
R8 = INT_ZEXT(R8D)
```

### `0x14000CE37` `MOV RDX,qword ptr [RSP + 0x68]`

```text
unique_9D00:8 = INT_ADD(0x68:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RDX = COPY(unique_23E00:8)
```

### `0x14000CE3C` `MOV ECX,ESI`

```text
ECX = COPY(ESI)
RCX = INT_ZEXT(ECX)
```

### `0x14000CE3E` `CALL 0x14000ce58`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000CE43:8)
CALL(ram[0x14000CE58]:8)
```

### `0x14000CE43` `MOV R14D,EAX`

```text
R14D = COPY(EAX)
R14 = INT_ZEXT(R14D)
```

### `0x14000CE46` `MOV ECX,ESI`

```text
ECX = COPY(ESI)
RCX = INT_ZEXT(ECX)
```

### `0x14000CE48` `CALL 0x14000c0d0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000CE4D:8)
CALL(ram[0x14000C0D0]:8)
```

### `0x14000CE4D` `MOV EAX,R14D`

```text
EAX = COPY(R14D)
RAX = INT_ZEXT(EAX)
```

### `0x14000CE50` `JMP 0x14000cd7b`

```text
BRANCH(ram[0x14000CD7B]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1`<br>Return type | [`int4`](types/int4.md) |
| Parameter `param_2` | `PdbFunctionType_4216` |
| Parameter `param_4` | `PdbFunctionType_4266` |
| Parameter `param_3` | [`uint4`](types/uint4.md) |

## Decompiled C

```c
#include "functions/FUN_14000CD38/FUN_14000CD38.h"
#include "types/builtins.h"
#include "types/pdb/crt/crt.h"
#include "functions/FUN_140002984/FUN_140002984.h"
#include "functions/FUN_14000C0A8/FUN_14000C0A8.h"
#include "functions/FUN_14000C0D0/FUN_14000C0D0.h"
#include "functions/FUN_14000CE58/FUN_14000CE58.h"
#include "globals/data/_global/default.h"


int4 __cdecl _write_internal(int4 param_1, void_t* param_2, uint4 param_3, ::crt::cached_ptd_host_* param_4)

{
  int4 iVar1;
  bool bVar2;

  if (param_1 == -2) {
    (param_4->_current_doserrno)._valid = true;
    (param_4->_current_doserrno)._value = 0;
    (param_4->_current_errno)._valid = true;
    (param_4->_current_errno)._value = 9;
  }
  else {
    if ((param_1 < 0) || ((uint4)_nhandle <= (uint4)param_1)) {
      bVar2 = false;
    }
    else {
      bVar2 = true;
    }
    if (bVar2) {
      if ((__pioinfo[(int8)param_1 >> 6][param_1 & 0x3fU].osfile & 1) != 0) {
        acrt::lowio_lock_fh(param_1);
        iVar1 = -1;
        if ((__pioinfo[(int8)param_1 >> 6][param_1 & 0x3fU].osfile & 1) == 0) {
          (param_4->_current_errno)._valid = true;
          (param_4->_current_errno)._value = 9;
          (param_4->_current_doserrno)._valid = true;
          (param_4->_current_doserrno)._value = 0;
        }
        else {
          iVar1 = _write_nolock(param_1,param_2,param_3,param_4);
        }
        acrt::lowio_unlock_fh(param_1);
        return iVar1;
      }
    }
    (param_4->_current_doserrno)._valid = true;
    (param_4->_current_doserrno)._value = 0;
    (param_4->_current_errno)._valid = true;
    (param_4->_current_errno)._value = 9;
    _invalid_parameter_internal
              (static_cast<wchar_t*>(nullptr),static_cast<wchar_t*>(nullptr),
               static_cast<wchar_t*>(nullptr),0,0,param_4);
  }
  return -1;
}
```
