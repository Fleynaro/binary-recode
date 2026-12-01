# Function `write_text_utf8_nolock` at `0x14000CBC4`

## Function information

- **Entry address:** `0x14000CBC4`
- **Name:** `write_text_utf8_nolock`
- **Namespace:** `Global`
- **Signature:** `undefined8* write_text_utf8_nolock(undefined8* param_1, uint4 param_2, wchar_t* param_3, uint4 param_4)`
- **Body ranges:** `0x14000CBC4-0x14000CD37`
- **Body address count:** `372`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `unknown`

## Call relationships

- **Called functions:** `3`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [acrt__WideCharToMultiByte.md](acrt__WideCharToMultiByte.md) — `WideCharToMultiByte` at `0x140005B68`
- [__chkstk.md](__chkstk.md) — `__chkstk` at `0x14000B270`
- [__security_check_cookie.md](__security_check_cookie.md) — `__security_check_cookie` at `0x14000D790`

### Calling functions

- [_write_nolock.md](_write_nolock.md) — `_write_nolock` at `0x14000CE58`

</details>

## Low p-code

- **Original instructions:** `100`
- **P-code instructions (operations):** `511`

<details>
<summary>Expand low p-code</summary>

### `0x14000CBC4` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000CBC9` `MOV qword ptr [RSP + 0x18],RBP`

```text
unique_9D00:8 = INT_ADD(0x18:8, RSP)
unique_D500:8 = COPY(RBP)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000CBCE` `PUSH RSI`

```text
unique_4F900:8 = COPY(RSI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000CBCF` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000CBD0` `PUSH R12`

```text
unique_4F900:8 = COPY(R12)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000CBD2` `PUSH R14`

```text
unique_4F900:8 = COPY(R14)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000CBD4` `PUSH R15`

```text
unique_4F900:8 = COPY(R15)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000CBD6` `MOV EAX,0x1470`

```text
RAX = COPY(0x1470:8)
```

### `0x14000CBDB` `CALL 0x14000b270`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000CBE0:8)
CALL(ram[0x14000B270]:8)
```

### `0x14000CBE0` `SUB RSP,RAX`

```text
CF = INT_LESS(RSP, RAX)
OF = INT_SBORROW(RSP, RAX)
RSP = INT_SUB(RSP, RAX)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000CBE3` `MOV RAX,qword ptr [0x1400197e0]`

```text
RAX = COPY(ram[0x1400197E0]:8)
```

### `0x14000CBEA` `XOR RAX,RSP`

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

### `0x14000CBED` `MOV qword ptr [RSP + 0x1460],RAX`

```text
unique_A600:8 = INT_ADD(0x1460:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_A600:8, unique_D500:8)
```

### `0x14000CBF5` `MOVSXD R10,EDX`

```text
R10 = INT_SEXT(EDX)
```

### `0x14000CBF8` `MOV RBX,RCX`

```text
RBX = COPY(RCX)
```

### `0x14000CBFB` `MOV RAX,R10`

```text
RAX = COPY(R10)
```

### `0x14000CBFE` `MOV R14D,R9D`

```text
R14D = COPY(R9D)
R14 = INT_ZEXT(R14D)
```

### `0x14000CC01` `SAR RAX,0x6`

```text
unique_C3A00:4 = INT_AND(0x6:4, 0x3F:4)
unique_C3B00:8 = COPY(RAX)
RAX = INT_SRIGHT(RAX, unique_C3A00:4)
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

### `0x14000CC05` `LEA RCX,[0x14001a5d0]`

```text
RCX = COPY(0x14001A5D0:8)
```

### `0x14000CC0C` `AND R10D,0x3f`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R10D = INT_AND(R10D, 0x3F:4)
R10 = INT_ZEXT(R10D)
SF = INT_SLESS(R10D, 0x0:4)
ZF = INT_EQUAL(R10D, 0x0:4)
unique_58300:4 = INT_AND(R10D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000CC10` `ADD R14,R8`

```text
CF = INT_CARRY(R14, R8)
OF = INT_SCARRY(R14, R8)
R14 = INT_ADD(R14, R8)
SF = INT_SLESS(R14, 0x0:8)
ZF = INT_EQUAL(R14, 0x0:8)
unique_58300:8 = INT_AND(R14, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000CC13` `MOV R15,R8`

```text
R15 = COPY(R8)
```

### `0x14000CC16` `MOV RDI,R8`

```text
RDI = COPY(R8)
```

### `0x14000CC19` `MOV RAX,qword ptr [RCX + RAX*0x8]`

```text
unique_9300:8 = INT_MULT(RAX, 0x8:8)
unique_9500:8 = INT_ADD(RCX, unique_9300:8)
unique_23E00:8 = LOAD(ram, unique_9500:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000CC1D` `LEA RDX,[R10 + R10*0x8]`

```text
unique_9300:8 = INT_MULT(R10, 0x8:8)
unique_9500:8 = INT_ADD(R10, unique_9300:8)
RDX = COPY(unique_9500:8)
```

### `0x14000CC21` `MOV R12,qword ptr [RAX + RDX*0x8 + 0x28]`

```text
unique_9E00:8 = INT_ADD(0x28:8, RAX)
unique_9F00:8 = INT_MULT(RDX, 0x8:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_23E00:8 = LOAD(ram, unique_A100:8)
R12 = COPY(unique_23E00:8)
```

### `0x14000CC26` `XOR EAX,EAX`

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

### `0x14000CC28` `MOV qword ptr [RBX],RAX`

```text
unique_D500:8 = COPY(RAX)
STORE(ram, RBX, unique_D500:8)
```

### `0x14000CC2B` `MOV dword ptr [RBX + 0x8],EAX`

```text
unique_8F00:8 = INT_ADD(RBX, 0x8:8)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000CC2E` `CMP R8,R14`

```text
unique_7A900:8 = COPY(R14)
CF = INT_LESS(R8, unique_7A900:8)
OF = INT_SBORROW(R8, unique_7A900:8)
unique_7AB00:8 = INT_SUB(R8, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000CC31` `JNC 0x14000cd09`

```text
unique_24D00:1 = BOOL_NEGATE(CF)
CBRANCH(ram[0x14000CD09]:8, unique_24D00:1)
```

### `0x14000CC37` `LEA R9,[RSP + 0x50]`

```text
unique_9D00:8 = INT_ADD(0x50:8, RSP)
R9 = COPY(unique_9D00:8)
```

### `0x14000CC3C` `CMP RDI,R14`

```text
unique_7A900:8 = COPY(R14)
CF = INT_LESS(RDI, unique_7A900:8)
OF = INT_SBORROW(RDI, unique_7A900:8)
unique_7AB00:8 = INT_SUB(RDI, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000CC3F` `JNC 0x14000cc6d`

```text
unique_24D00:1 = BOOL_NEGATE(CF)
CBRANCH(ram[0x14000CC6D]:8, unique_24D00:1)
```

### `0x14000CC41` `MOVZX EAX,word ptr [RDI]`

```text
unique_23C00:2 = LOAD(ram, RDI)
EAX = INT_ZEXT(unique_23C00:2)
RAX = INT_ZEXT(EAX)
```

### `0x14000CC44` `ADD RDI,0x2`

```text
CF = INT_CARRY(RDI, 0x2:8)
OF = INT_SCARRY(RDI, 0x2:8)
RDI = INT_ADD(RDI, 0x2:8)
SF = INT_SLESS(RDI, 0x0:8)
ZF = INT_EQUAL(RDI, 0x0:8)
unique_58300:8 = INT_AND(RDI, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000CC48` `CMP AX,0xa`

```text
unique_78800:2 = COPY(AX)
CF = INT_LESS(unique_78800:2, 0xA:2)
OF = INT_SBORROW(unique_78800:2, 0xA:2)
unique_78A00:2 = INT_SUB(unique_78800:2, 0xA:2)
SF = INT_SLESS(unique_78A00:2, 0x0:2)
ZF = INT_EQUAL(unique_78A00:2, 0x0:2)
unique_58300:2 = INT_AND(unique_78A00:2, 0xFF:2)
unique_58400:1 = POPCOUNT(unique_58300:2)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000CC4C` `JNZ 0x14000cc58`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000CC58]:8, unique_24F00:1)
```

### `0x14000CC4E` `MOV word ptr [R9],0xd`

```text
unique_D300:2 = COPY(0xD:2)
STORE(ram, R9, unique_D300:2)
```

### `0x14000CC54` `ADD R9,0x2`

```text
CF = INT_CARRY(R9, 0x2:8)
OF = INT_SCARRY(R9, 0x2:8)
R9 = INT_ADD(R9, 0x2:8)
SF = INT_SLESS(R9, 0x0:8)
ZF = INT_EQUAL(R9, 0x0:8)
unique_58300:8 = INT_AND(R9, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000CC58` `MOV word ptr [R9],AX`

```text
unique_D300:2 = COPY(AX)
STORE(ram, R9, unique_D300:2)
```

### `0x14000CC5C` `ADD R9,0x2`

```text
CF = INT_CARRY(R9, 0x2:8)
OF = INT_SCARRY(R9, 0x2:8)
R9 = INT_ADD(R9, 0x2:8)
SF = INT_SLESS(R9, 0x0:8)
ZF = INT_EQUAL(R9, 0x0:8)
unique_58300:8 = INT_AND(R9, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000CC60` `LEA RAX,[RSP + 0x6f8]`

```text
unique_A600:8 = INT_ADD(0x6F8:8, RSP)
RAX = COPY(unique_A600:8)
```

### `0x14000CC68` `CMP R9,RAX`

```text
unique_7A900:8 = COPY(RAX)
CF = INT_LESS(R9, unique_7A900:8)
OF = INT_SBORROW(R9, unique_7A900:8)
unique_7AB00:8 = INT_SUB(R9, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000CC6B` `JC 0x14000cc3c`

```text
CBRANCH(ram[0x14000CC3C]:8, CF)
```

### `0x14000CC6D` `AND qword ptr [RSP + 0x38],0x0`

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

### `0x14000CC73` `LEA RAX,[RSP + 0x50]`

```text
unique_9D00:8 = INT_ADD(0x50:8, RSP)
RAX = COPY(unique_9D00:8)
```

### `0x14000CC78` `AND qword ptr [RSP + 0x30],0x0`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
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

### `0x14000CC7E` `LEA R8,[RSP + 0x50]`

```text
unique_9D00:8 = INT_ADD(0x50:8, RSP)
R8 = COPY(unique_9D00:8)
```

### `0x14000CC83` `SUB R9,RAX`

```text
CF = INT_LESS(R9, RAX)
OF = INT_SBORROW(R9, RAX)
R9 = INT_SUB(R9, RAX)
SF = INT_SLESS(R9, 0x0:8)
ZF = INT_EQUAL(R9, 0x0:8)
unique_58300:8 = INT_AND(R9, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000CC86` `MOV dword ptr [RSP + 0x28],0xd55`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D400:4 = COPY(0xD55:4)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x14000CC8E` `LEA RAX,[RSP + 0x700]`

```text
unique_A600:8 = INT_ADD(0x700:8, RSP)
RAX = COPY(unique_A600:8)
```

### `0x14000CC96` `SAR R9,0x1`

```text
unique_C3200:8 = INT_AND(R9, 0x1:8)
CF = INT_NOTEQUAL(unique_C3200:8, 0x0:8)
OF = COPY(0x0:1)
R9 = INT_SRIGHT(R9, 0x1:4)
SF = INT_SLESS(R9, 0x0:8)
ZF = INT_EQUAL(R9, 0x0:8)
unique_58300:8 = INT_AND(R9, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000CC99` `XOR EDX,EDX`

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

### `0x14000CC9B` `MOV qword ptr [RSP + 0x20],RAX`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000CCA0` `MOV ECX,0xfde9`

```text
RCX = COPY(0xFDE9:8)
```

### `0x14000CCA5` `CALL 0x140005b68`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000CCAA:8)
CALL(ram[0x140005B68]:8)
```

### `0x14000CCAA` `MOV EBP,EAX`

```text
EBP = COPY(EAX)
RBP = INT_ZEXT(EBP)
```

### `0x14000CCAC` `TEST EAX,EAX`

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

### `0x14000CCAE` `JZ 0x14000cd01`

```text
CBRANCH(ram[0x14000CD01]:8, ZF)
```

### `0x14000CCB0` `XOR ESI,ESI`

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

### `0x14000CCB2` `TEST EAX,EAX`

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

### `0x14000CCB4` `JZ 0x14000ccee`

```text
CBRANCH(ram[0x14000CCEE]:8, ZF)
```

### `0x14000CCB6` `AND dword ptr [RSP + 0x40],0x0`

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

### `0x14000CCBB` `LEA RDX,[RSP + 0x700]`

```text
unique_A600:8 = INT_ADD(0x700:8, RSP)
RDX = COPY(unique_A600:8)
```

### `0x14000CCC3` `AND qword ptr [RSP + 0x20],0x0`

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

### `0x14000CCC9` `LEA R9,[RSP + 0x40]`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
R9 = COPY(unique_9D00:8)
```

### `0x14000CCCE` `MOV ECX,ESI`

```text
ECX = COPY(ESI)
RCX = INT_ZEXT(ECX)
```

### `0x14000CCD0` `MOV R8D,EBP`

```text
R8D = COPY(EBP)
R8 = INT_ZEXT(R8D)
```

### `0x14000CCD3` `ADD RDX,RCX`

```text
CF = INT_CARRY(RDX, RCX)
OF = INT_SCARRY(RDX, RCX)
RDX = INT_ADD(RDX, RCX)
SF = INT_SLESS(RDX, 0x0:8)
ZF = INT_EQUAL(RDX, 0x0:8)
unique_58300:8 = INT_AND(RDX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000CCD6` `SUB R8D,ESI`

```text
CF = INT_LESS(R8D, ESI)
OF = INT_SBORROW(R8D, ESI)
R8D = INT_SUB(R8D, ESI)
R8 = INT_ZEXT(R8D)
SF = INT_SLESS(R8D, 0x0:4)
ZF = INT_EQUAL(R8D, 0x0:4)
unique_58300:4 = INT_AND(R8D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000CCD9` `MOV RCX,R12`

```text
RCX = COPY(R12)
```

### `0x14000CCDC` `CALL qword ptr [0x14000e1a8]`

```text
unique_75000:8 = COPY(ram[0x14000E1A8]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000CCE2:8)
CALLIND(unique_75000:8)
```

### `0x14000CCE2` `TEST EAX,EAX`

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

### `0x14000CCE4` `JZ 0x14000cd01`

```text
CBRANCH(ram[0x14000CD01]:8, ZF)
```

### `0x14000CCE6` `ADD ESI,dword ptr [RSP + 0x40]`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_23D00:4 = LOAD(ram, unique_9D00:8)
CF = INT_CARRY(ESI, unique_23D00:4)
unique_23D00:4 = LOAD(ram, unique_9D00:8)
OF = INT_SCARRY(ESI, unique_23D00:4)
unique_23D00:4 = LOAD(ram, unique_9D00:8)
ESI = INT_ADD(ESI, unique_23D00:4)
RSI = INT_ZEXT(ESI)
SF = INT_SLESS(ESI, 0x0:4)
ZF = INT_EQUAL(ESI, 0x0:4)
unique_58300:4 = INT_AND(ESI, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000CCEA` `CMP ESI,EBP`

```text
unique_7A300:4 = COPY(EBP)
CF = INT_LESS(ESI, unique_7A300:4)
OF = INT_SBORROW(ESI, unique_7A300:4)
unique_7A500:4 = INT_SUB(ESI, unique_7A300:4)
SF = INT_SLESS(unique_7A500:4, 0x0:4)
ZF = INT_EQUAL(unique_7A500:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A500:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000CCEC` `JC 0x14000ccb6`

```text
CBRANCH(ram[0x14000CCB6]:8, CF)
```

### `0x14000CCEE` `MOV EAX,EDI`

```text
EAX = COPY(EDI)
RAX = INT_ZEXT(EAX)
```

### `0x14000CCF0` `SUB EAX,R15D`

```text
CF = INT_LESS(EAX, R15D)
OF = INT_SBORROW(EAX, R15D)
EAX = INT_SUB(EAX, R15D)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000CCF3` `MOV dword ptr [RBX + 0x4],EAX`

```text
unique_8F00:8 = INT_ADD(RBX, 0x4:8)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000CCF6` `CMP RDI,R14`

```text
unique_7A900:8 = COPY(R14)
CF = INT_LESS(RDI, unique_7A900:8)
OF = INT_SBORROW(RDI, unique_7A900:8)
unique_7AB00:8 = INT_SUB(RDI, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000CCF9` `JC 0x14000cc37`

```text
CBRANCH(ram[0x14000CC37]:8, CF)
```

### `0x14000CCFF` `JMP 0x14000cd09`

```text
BRANCH(ram[0x14000CD09]:8)
```

### `0x14000CD01` `CALL qword ptr [0x14000e068]`

```text
unique_75000:8 = COPY(ram[0x14000E068]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000CD07:8)
CALLIND(unique_75000:8)
```

### `0x14000CD07` `MOV dword ptr [RBX],EAX`

```text
unique_D400:4 = COPY(EAX)
STORE(ram, RBX, unique_D400:4)
```

### `0x14000CD09` `MOV RAX,RBX`

```text
RAX = COPY(RBX)
```

### `0x14000CD0C` `MOV RCX,qword ptr [RSP + 0x1460]`

```text
unique_A600:8 = INT_ADD(0x1460:8, RSP)
unique_23E00:8 = LOAD(ram, unique_A600:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000CD14` `XOR RCX,RSP`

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

### `0x14000CD17` `CALL 0x14000d790`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000CD1C:8)
CALL(ram[0x14000D790]:8)
```

### `0x14000CD1C` `LEA R11,[RSP + 0x1470]`

```text
unique_A600:8 = INT_ADD(0x1470:8, RSP)
R11 = COPY(unique_A600:8)
```

### `0x14000CD24` `MOV RBX,qword ptr [R11 + 0x30]`

```text
unique_8F00:8 = INT_ADD(R11, 0x30:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RBX = COPY(unique_23E00:8)
```

### `0x14000CD28` `MOV RBP,qword ptr [R11 + 0x40]`

```text
unique_8F00:8 = INT_ADD(R11, 0x40:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RBP = COPY(unique_23E00:8)
```

### `0x14000CD2C` `MOV RSP,R11`

```text
RSP = COPY(R11)
```

### `0x14000CD2F` `POP R15`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R15 = COPY(unique_A7200:8)
```

### `0x14000CD31` `POP R14`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R14 = COPY(unique_A7200:8)
```

### `0x14000CD33` `POP R12`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R12 = COPY(unique_A7200:8)
```

### `0x14000CD35` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x14000CD36` `POP RSI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RSI = COPY(unique_A7200:8)
```

### `0x14000CD37` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

No current types are assigned to this function.

## Decompiled C

```c
#include "functions/FUN_14000CBC4/FUN_14000CBC4.h"
#include "types/builtins.h"
#include "functions/FUN_140005B68/FUN_140005B68.h"
#include "functions/FUN_14000B270/FUN_14000B270.h"
#include "functions/FUN_14000D790/FUN_14000D790.h"
#include "globals/data/_global/default.h"


/* WARNING: Function: __chkstk replaced with injection: alloca_probe */
/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined8 *
write_text_utf8_nolock(undefined8 *param_1,uint4 param_2,wchar_t *param_3,uint4 param_4)

{
  uint4 uVar1;
  int4 iVar2;
  undefined4 xVar3;
  uint4 uVar4;
  uint8 uVar5;
  wchar_t *pwVar6;
  wchar_t *pwVar7;
  wchar_t wVar8;
  void_t* hFile;
  undefined1 axStackY_1498 [32];
  int4 aiStack_1458 [4];
  wchar_t awStack_1448 [856];
  int1 aiStack_d98 [3424];
  uint8 uStack_38;

  uStack_38 = recode_global___security_cookie ^ reinterpret_cast<uint8>(axStackY_1498);
  hFile = (void_t*)__pioinfo[(int8)(int4)param_2 >> 6][param_2 & 0x3f].osfhnd;
  *param_1 = 0;
  *(undefined4 *)(param_1 + 1) = 0;
  pwVar6 = param_3;
  do {
    if ((wchar_t *)((uint8)param_4 + (int8)param_3) <= pwVar6) {
      return param_1;
    }
    pwVar7 = awStack_1448;
    do {
      if ((wchar_t *)((uint8)param_4 + (int8)param_3) <= pwVar6) break;
      wVar8 = *pwVar6;
      pwVar6 = pwVar6 + 1;
      if (wVar8 == 10) {
        *pwVar7 = 0xd;
        pwVar7 = pwVar7 + 1;
      }
      *pwVar7 = wVar8;
      pwVar7 = pwVar7 + 1;
    } while (pwVar7 < awStack_1448 + 0x354);
    uVar1 = acrt::WideCharToMultiByte
                      (0xfde9,0,awStack_1448,(int4)((int8)pwVar7 - (int8)awStack_1448 >> 1),
                       aiStack_d98,0xd55,static_cast<int1*>(nullptr),static_cast<int4*>(nullptr));
    if (uVar1 == 0) {
code_r0x00014000cd01:
      xVar3 = __imp_GetLastError();
      *(undefined4 *)param_1 = xVar3;
      return param_1;
    }
    uVar5 = 0;
    if (uVar1 != 0) {
      do {
        aiStack_1458[0] = 0;
        iVar2 = __imp_WriteFile(hFile,aiStack_d98 + uVar5,uVar1 - (int4)uVar5,aiStack_1458,
                          static_cast<void_t*>(nullptr));
        if (iVar2 == 0) goto code_r0x00014000cd01;
        uVar4 = (int4)uVar5 + aiStack_1458[0];
        uVar5 = (uint8)uVar4;
      } while (uVar4 < uVar1);
    }
    *(int4 *)((int8)param_1 + 4) = (int4)pwVar6 - (int4)param_3;
  } while( true );
}
```
