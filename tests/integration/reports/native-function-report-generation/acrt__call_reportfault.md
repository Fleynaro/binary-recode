# Function `acrt::call_reportfault` at `0x140002778`

## Function information

- **Entry address:** `0x140002778`
- **Name:** `acrt::call_reportfault`
- **Namespace:** `acrt`
- **Signature:** `void_t __cdecl call_reportfault(int4 param_1, uint4 param_2, uint4 param_3)`
- **Body ranges:** `0x140002778-0x1400028E4`
- **Body address count:** `365`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `3`
- **Calling functions:** `2`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [memset.md](memset.md) — `memset` at `0x140006AA0`
- [crt__debugger_hook.md](crt__debugger_hook.md) — `debugger_hook` at `0x14000B250`
- [__security_check_cookie.md](__security_check_cookie.md) — `__security_check_cookie` at `0x14000D790`

### Calling functions

- [_invoke_watson.md](_invoke_watson.md) — `_invoke_watson` at `0x140002A5C`
- [abort.md](abort.md) — `abort` at `0x140002C58`

</details>

## Low p-code

- **Original instructions:** `86`
- **P-code instructions (operations):** `366`

<details>
<summary>Expand low p-code</summary>

### `0x140002778` `MOV qword ptr [RSP + 0x10],RBX`

```text
unique_9D00:8 = INT_ADD(0x10:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000277D` `MOV qword ptr [RSP + 0x18],RSI`

```text
unique_9D00:8 = INT_ADD(0x18:8, RSP)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140002782` `PUSH RBP`

```text
unique_4F900:8 = COPY(RBP)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140002783` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140002784` `PUSH R14`

```text
unique_4F900:8 = COPY(R14)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140002786` `LEA RBP,[RSP + -0x4f0]`

```text
unique_A600:8 = INT_ADD(0xFFFFFFFFFFFFFB10:8, RSP)
RBP = COPY(unique_A600:8)
```

### `0x14000278E` `SUB RSP,0x5f0`

```text
CF = INT_LESS(RSP, 0x5F0:8)
OF = INT_SBORROW(RSP, 0x5F0:8)
RSP = INT_SUB(RSP, 0x5F0:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002795` `MOV RAX,qword ptr [0x1400197e0]`

```text
RAX = COPY(ram[0x1400197E0]:8)
```

### `0x14000279C` `XOR RAX,RSP`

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

### `0x14000279F` `MOV qword ptr [RBP + 0x4e0],RAX`

```text
unique_9100:8 = INT_ADD(RBP, 0x4E0:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9100:8, unique_D500:8)
```

### `0x1400027A6` `MOV EDI,R8D`

```text
EDI = COPY(R8D)
RDI = INT_ZEXT(EDI)
```

### `0x1400027A9` `MOV ESI,EDX`

```text
ESI = COPY(EDX)
RSI = INT_ZEXT(ESI)
```

### `0x1400027AB` `MOV EBX,ECX`

```text
EBX = COPY(ECX)
RBX = INT_ZEXT(EBX)
```

### `0x1400027AD` `CMP ECX,-0x1`

```text
unique_78B00:4 = COPY(ECX)
CF = INT_LESS(unique_78B00:4, 0xFFFFFFFF:4)
OF = INT_SBORROW(unique_78B00:4, 0xFFFFFFFF:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0xFFFFFFFF:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400027B0` `JZ 0x1400027b7`

```text
CBRANCH(ram[0x1400027B7]:8, ZF)
```

### `0x1400027B2` `CALL 0x14000b250`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400027B7:8)
CALL(ram[0x14000B250]:8)
```

### `0x1400027B7` `XOR EDX,EDX`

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

### `0x1400027B9` `LEA RCX,[RSP + 0x70]`

```text
unique_9D00:8 = INT_ADD(0x70:8, RSP)
RCX = COPY(unique_9D00:8)
```

### `0x1400027BE` `MOV R8D,0x98`

```text
R8 = COPY(0x98:8)
```

### `0x1400027C4` `CALL 0x140006aa0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400027C9:8)
CALL(ram[0x140006AA0]:8)
```

### `0x1400027C9` `XOR EDX,EDX`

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

### `0x1400027CB` `LEA RCX,[RBP + 0x10]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x10:8)
RCX = COPY(unique_8F00:8)
```

### `0x1400027CF` `MOV R8D,0x4d0`

```text
R8 = COPY(0x4D0:8)
```

### `0x1400027D5` `CALL 0x140006aa0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400027DA:8)
CALL(ram[0x140006AA0]:8)
```

### `0x1400027DA` `AND qword ptr [RSP + 0x48],0x0`

```text
unique_9D00:8 = INT_ADD(0x48:8, RSP)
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

### `0x1400027E0` `LEA RAX,[RSP + 0x70]`

```text
unique_9D00:8 = INT_ADD(0x70:8, RSP)
RAX = COPY(unique_9D00:8)
```

### `0x1400027E5` `AND qword ptr [RSP + 0x40],0x0`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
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

### `0x1400027EB` `LEA RCX,[RBP + 0x10]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x10:8)
RCX = COPY(unique_8F00:8)
```

### `0x1400027EF` `AND qword ptr [RSP + 0x50],0x0`

```text
unique_9D00:8 = INT_ADD(0x50:8, RSP)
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

### `0x1400027F5` `MOV qword ptr [RSP + 0x58],RAX`

```text
unique_9D00:8 = INT_ADD(0x58:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x1400027FA` `LEA RAX,[RBP + 0x10]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x10:8)
RAX = COPY(unique_8F00:8)
```

### `0x1400027FE` `MOV qword ptr [RSP + 0x60],RAX`

```text
unique_9D00:8 = INT_ADD(0x60:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140002803` `CALL qword ptr [0x14000e038]`

```text
unique_75000:8 = COPY(ram[0x14000E038]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002809:8)
CALLIND(unique_75000:8)
```

### `0x140002809` `MOV R14,qword ptr [RBP + 0x108]`

```text
unique_9100:8 = INT_ADD(RBP, 0x108:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
R14 = COPY(unique_23E00:8)
```

### `0x140002810` `LEA RDX,[RSP + 0x40]`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
RDX = COPY(unique_9D00:8)
```

### `0x140002815` `MOV RCX,R14`

```text
RCX = COPY(R14)
```

### `0x140002818` `XOR R8D,R8D`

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

### `0x14000281B` `CALL qword ptr [0x14000e040]`

```text
unique_75000:8 = COPY(ram[0x14000E040]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002821:8)
CALLIND(unique_75000:8)
```

### `0x140002821` `TEST RAX,RAX`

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

### `0x140002824` `JZ 0x14000285c`

```text
CBRANCH(ram[0x14000285C]:8, ZF)
```

### `0x140002826` `AND qword ptr [RSP + 0x38],0x0`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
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

### `0x14000282C` `LEA RCX,[RSP + 0x48]`

```text
unique_9D00:8 = INT_ADD(0x48:8, RSP)
RCX = COPY(unique_9D00:8)
```

### `0x140002831` `MOV RDX,qword ptr [RSP + 0x40]`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RDX = COPY(unique_23E00:8)
```

### `0x140002836` `MOV R9,RAX`

```text
R9 = COPY(RAX)
```

### `0x140002839` `MOV qword ptr [RSP + 0x30],RCX`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000283E` `MOV R8,R14`

```text
R8 = COPY(R14)
```

### `0x140002841` `LEA RCX,[RSP + 0x50]`

```text
unique_9D00:8 = INT_ADD(0x50:8, RSP)
RCX = COPY(unique_9D00:8)
```

### `0x140002846` `MOV qword ptr [RSP + 0x28],RCX`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000284B` `LEA RCX,[RBP + 0x10]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x10:8)
RCX = COPY(unique_8F00:8)
```

### `0x14000284F` `MOV qword ptr [RSP + 0x20],RCX`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140002854` `XOR ECX,ECX`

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

### `0x140002856` `CALL qword ptr [0x14000e048]`

```text
unique_75000:8 = COPY(ram[0x14000E048]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000285C:8)
CALLIND(unique_75000:8)
```

### `0x14000285C` `MOV RAX,qword ptr [RBP + 0x508]`

```text
unique_9100:8 = INT_ADD(RBP, 0x508:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RAX = COPY(unique_23E00:8)
```

### `0x140002863` `MOV qword ptr [RBP + 0x108],RAX`

```text
unique_9100:8 = INT_ADD(RBP, 0x108:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9100:8, unique_D500:8)
```

### `0x14000286A` `LEA RAX,[RBP + 0x508]`

```text
unique_9100:8 = INT_ADD(RBP, 0x508:8)
RAX = COPY(unique_9100:8)
```

### `0x140002871` `ADD RAX,0x8`

```text
CF = INT_CARRY(RAX, 0x8:8)
OF = INT_SCARRY(RAX, 0x8:8)
RAX = INT_ADD(RAX, 0x8:8)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002875` `MOV dword ptr [RSP + 0x70],ESI`

```text
unique_9D00:8 = INT_ADD(0x70:8, RSP)
unique_D400:4 = COPY(ESI)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140002879` `MOV qword ptr [RBP + 0xa8],RAX`

```text
unique_9100:8 = INT_ADD(RBP, 0xA8:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9100:8, unique_D500:8)
```

### `0x140002880` `MOV RAX,qword ptr [RBP + 0x508]`

```text
unique_9100:8 = INT_ADD(RBP, 0x508:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RAX = COPY(unique_23E00:8)
```

### `0x140002887` `MOV qword ptr [RBP + -0x80],RAX`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFF80:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000288B` `MOV dword ptr [RSP + 0x74],EDI`

```text
unique_9D00:8 = INT_ADD(0x74:8, RSP)
unique_D400:4 = COPY(EDI)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x14000288F` `CALL qword ptr [0x14000e050]`

```text
unique_75000:8 = COPY(ram[0x14000E050]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002895:8)
CALLIND(unique_75000:8)
```

### `0x140002895` `XOR ECX,ECX`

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

### `0x140002897` `MOV EDI,EAX`

```text
EDI = COPY(EAX)
RDI = INT_ZEXT(EDI)
```

### `0x140002899` `CALL qword ptr [0x14000e060]`

```text
unique_75000:8 = COPY(ram[0x14000E060]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000289F:8)
CALLIND(unique_75000:8)
```

### `0x14000289F` `LEA RCX,[RSP + 0x58]`

```text
unique_9D00:8 = INT_ADD(0x58:8, RSP)
RCX = COPY(unique_9D00:8)
```

### `0x1400028A4` `CALL qword ptr [0x14000e058]`

```text
unique_75000:8 = COPY(ram[0x14000E058]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400028AA:8)
CALLIND(unique_75000:8)
```

### `0x1400028AA` `TEST EAX,EAX`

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

### `0x1400028AC` `JNZ 0x1400028be`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x1400028BE]:8, unique_24F00:1)
```

### `0x1400028AE` `TEST EDI,EDI`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3300:4 = INT_AND(EDI, EDI)
SF = INT_SLESS(unique_D3300:4, 0x0:4)
ZF = INT_EQUAL(unique_D3300:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D3300:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400028B0` `JNZ 0x1400028be`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x1400028BE]:8, unique_24F00:1)
```

### `0x1400028B2` `CMP EBX,-0x1`

```text
unique_78B00:4 = COPY(EBX)
CF = INT_LESS(unique_78B00:4, 0xFFFFFFFF:4)
OF = INT_SBORROW(unique_78B00:4, 0xFFFFFFFF:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0xFFFFFFFF:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400028B5` `JZ 0x1400028be`

```text
CBRANCH(ram[0x1400028BE]:8, ZF)
```

### `0x1400028B7` `MOV ECX,EBX`

```text
ECX = COPY(EBX)
RCX = INT_ZEXT(ECX)
```

### `0x1400028B9` `CALL 0x14000b250`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400028BE:8)
CALL(ram[0x14000B250]:8)
```

### `0x1400028BE` `MOV RCX,qword ptr [RBP + 0x4e0]`

```text
unique_9100:8 = INT_ADD(RBP, 0x4E0:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RCX = COPY(unique_23E00:8)
```

### `0x1400028C5` `XOR RCX,RSP`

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

### `0x1400028C8` `CALL 0x14000d790`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400028CD:8)
CALL(ram[0x14000D790]:8)
```

### `0x1400028CD` `LEA R11,[RSP + 0x5f0]`

```text
unique_A600:8 = INT_ADD(0x5F0:8, RSP)
R11 = COPY(unique_A600:8)
```

### `0x1400028D5` `MOV RBX,qword ptr [R11 + 0x28]`

```text
unique_8F00:8 = INT_ADD(R11, 0x28:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RBX = COPY(unique_23E00:8)
```

### `0x1400028D9` `MOV RSI,qword ptr [R11 + 0x30]`

```text
unique_8F00:8 = INT_ADD(R11, 0x30:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RSI = COPY(unique_23E00:8)
```

### `0x1400028DD` `MOV RSP,R11`

```text
RSP = COPY(R11)
```

### `0x1400028E0` `POP R14`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R14 = COPY(unique_A7200:8)
```

### `0x1400028E2` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x1400028E3` `POP RBP`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBP = COPY(unique_A7200:8)
```

### `0x1400028E4` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1` | [`int4`](types/int4.md) |
| Parameter `param_2`<br>Parameter `param_3` | [`uint4`](types/uint4.md) |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_140002778/FUN_140002778.h"
#include "types/builtins.h"
#include "functions/FUN_140006AA0/FUN_140006AA0.h"
#include "functions/FUN_14000B250/FUN_14000B250.h"
#include "functions/FUN_14000D790/FUN_14000D790.h"
#include "globals/data/_global/default.h"

namespace acrt {

/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void_t __cdecl call_reportfault(int4 param_1, uint4 param_2, uint4 param_3)

{
  int4 iVar1;
  int4 iVar2;
  void_t* FunctionEntry;
  undefined1 axStackX_8 [8];
  undefined1 axStackY_608 [32];
  uint8 auStack_5c8 [3];
  uint4 *local_5b0;
  undefined1 *local_5a8;
  uint4 local_598;
  uint4 local_594;
  undefined1 local_4f8 [152];
  undefined1 *local_460;
  uint8 local_400;
  uint8 local_28;

  local_28 = recode_global___security_cookie ^ reinterpret_cast<uint8>(axStackY_608);
  if (param_1 != -1) {
    crt::debugger_hook(param_1);
  }
  memset();
  memset();
  auStack_5c8[1] = 0;
  local_5b0 = &local_598;
  auStack_5c8[0] = 0;
  auStack_5c8[2] = 0;
  local_5a8 = local_4f8;
  __imp_RtlCaptureContext(local_4f8);
  FunctionEntry = (void_t*)__imp_RtlLookupFunctionEntry(local_400,auStack_5c8,0);
  if (FunctionEntry != 0) {
    __imp_RtlVirtualUnwind(0,auStack_5c8[0],local_400,FunctionEntry,local_4f8,auStack_5c8 + 2,
                     auStack_5c8 + 1,static_cast<void_t*>(nullptr));
  }
  local_460 = axStackX_8;
  local_598 = param_2;
  local_594 = param_3;
  iVar1 = __imp_IsDebuggerPresent();
  __imp_SetUnhandledExceptionFilter(0);
  iVar2 = __imp_UnhandledExceptionFilter(&local_5b0);
  if (((iVar2 == 0) && (iVar1 == 0)) && (param_1 != -1)) {
    crt::debugger_hook(param_1);
  }
  return;
}
} // namespace acrt
```
