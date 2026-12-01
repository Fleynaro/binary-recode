# Function `write_text_ansi_nolock` at `0x14000C9A0`

## Function information

- **Entry address:** `0x14000C9A0`
- **Name:** `write_text_ansi_nolock`
- **Namespace:** `Global`
- **Signature:** `undefined8* write_text_ansi_nolock(undefined8* param_1, uint4 param_2, char* param_3, uint8 param_4)`
- **Body ranges:** `0x14000C9A0-0x14000CAA6`
- **Body address count:** `263`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `unknown`

## Call relationships

- **Called functions:** `2`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [__chkstk.md](__chkstk.md) — `__chkstk` at `0x14000B270`
- [__security_check_cookie.md](__security_check_cookie.md) — `__security_check_cookie` at `0x14000D790`

### Calling functions

- [_write_nolock.md](_write_nolock.md) — `_write_nolock` at `0x14000CE58`

</details>

## Low p-code

- **Original instructions:** `75`
- **P-code instructions (operations):** `382`

<details>
<summary>Expand low p-code</summary>

### `0x14000C9A0` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000C9A5` `MOV qword ptr [RSP + 0x18],RBP`

```text
unique_9D00:8 = INT_ADD(0x18:8, RSP)
unique_D500:8 = COPY(RBP)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000C9AA` `PUSH RSI`

```text
unique_4F900:8 = COPY(RSI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000C9AB` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000C9AC` `PUSH R14`

```text
unique_4F900:8 = COPY(R14)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000C9AE` `MOV EAX,0x1450`

```text
RAX = COPY(0x1450:8)
```

### `0x14000C9B3` `CALL 0x14000b270`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000C9B8:8)
CALL(ram[0x14000B270]:8)
```

### `0x14000C9B8` `SUB RSP,RAX`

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

### `0x14000C9BB` `MOV RAX,qword ptr [0x1400197e0]`

```text
RAX = COPY(ram[0x1400197E0]:8)
```

### `0x14000C9C2` `XOR RAX,RSP`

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

### `0x14000C9C5` `MOV qword ptr [RSP + 0x1440],RAX`

```text
unique_A600:8 = INT_ADD(0x1440:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_A600:8, unique_D500:8)
```

### `0x14000C9CD` `MOVSXD R10,EDX`

```text
R10 = INT_SEXT(EDX)
```

### `0x14000C9D0` `MOV RDI,RCX`

```text
RDI = COPY(RCX)
```

### `0x14000C9D3` `MOV RAX,R10`

```text
RAX = COPY(R10)
```

### `0x14000C9D6` `MOV EBP,R9D`

```text
EBP = COPY(R9D)
RBP = INT_ZEXT(EBP)
```

### `0x14000C9D9` `SAR RAX,0x6`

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

### `0x14000C9DD` `LEA RCX,[0x14001a5d0]`

```text
RCX = COPY(0x14001A5D0:8)
```

### `0x14000C9E4` `AND R10D,0x3f`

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

### `0x14000C9E8` `ADD RBP,R8`

```text
CF = INT_CARRY(RBP, R8)
OF = INT_SCARRY(RBP, R8)
RBP = INT_ADD(RBP, R8)
SF = INT_SLESS(RBP, 0x0:8)
ZF = INT_EQUAL(RBP, 0x0:8)
unique_58300:8 = INT_AND(RBP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C9EB` `MOV RSI,R8`

```text
RSI = COPY(R8)
```

### `0x14000C9EE` `MOV RAX,qword ptr [RCX + RAX*0x8]`

```text
unique_9300:8 = INT_MULT(RAX, 0x8:8)
unique_9500:8 = INT_ADD(RCX, unique_9300:8)
unique_23E00:8 = LOAD(ram, unique_9500:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000C9F2` `LEA RDX,[R10 + R10*0x8]`

```text
unique_9300:8 = INT_MULT(R10, 0x8:8)
unique_9500:8 = INT_ADD(R10, unique_9300:8)
RDX = COPY(unique_9500:8)
```

### `0x14000C9F6` `MOV R14,qword ptr [RAX + RDX*0x8 + 0x28]`

```text
unique_9E00:8 = INT_ADD(0x28:8, RAX)
unique_9F00:8 = INT_MULT(RDX, 0x8:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_23E00:8 = LOAD(ram, unique_A100:8)
R14 = COPY(unique_23E00:8)
```

### `0x14000C9FB` `XOR EAX,EAX`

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

### `0x14000C9FD` `MOV qword ptr [RDI],RAX`

```text
unique_D500:8 = COPY(RAX)
STORE(ram, RDI, unique_D500:8)
```

### `0x14000CA00` `MOV dword ptr [RDI + 0x8],EAX`

```text
unique_8F00:8 = INT_ADD(RDI, 0x8:8)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000CA03` `CMP R8,RBP`

```text
unique_7A900:8 = COPY(RBP)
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

### `0x14000CA06` `JNC 0x14000ca7c`

```text
unique_24D00:1 = BOOL_NEGATE(CF)
CBRANCH(ram[0x14000CA7C]:8, unique_24D00:1)
```

### `0x14000CA08` `LEA RBX,[RSP + 0x40]`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
RBX = COPY(unique_9D00:8)
```

### `0x14000CA0D` `CMP RSI,RBP`

```text
unique_7A900:8 = COPY(RBP)
CF = INT_LESS(RSI, unique_7A900:8)
OF = INT_SBORROW(RSI, unique_7A900:8)
unique_7AB00:8 = INT_SUB(RSI, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000CA10` `JNC 0x14000ca36`

```text
unique_24D00:1 = BOOL_NEGATE(CF)
CBRANCH(ram[0x14000CA36]:8, unique_24D00:1)
```

### `0x14000CA12` `MOV AL,byte ptr [RSI]`

```text
unique_23B00:1 = LOAD(ram, RSI)
AL = COPY(unique_23B00:1)
```

### `0x14000CA14` `INC RSI`

```text
OF = INT_SCARRY(RSI, 0x1:8)
RSI = INT_ADD(RSI, 0x1:8)
SF = INT_SLESS(RSI, 0x0:8)
ZF = INT_EQUAL(RSI, 0x0:8)
unique_58300:8 = INT_AND(RSI, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000CA17` `CMP AL,0xa`

```text
CF = INT_LESS(AL, 0xA:1)
OF = INT_SBORROW(AL, 0xA:1)
unique_77500:1 = INT_SUB(AL, 0xA:1)
SF = INT_SLESS(unique_77500:1, 0x0:1)
ZF = INT_EQUAL(unique_77500:1, 0x0:1)
unique_58300:1 = INT_AND(unique_77500:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000CA19` `JNZ 0x14000ca24`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000CA24]:8, unique_24F00:1)
```

### `0x14000CA1B` `INC dword ptr [RDI + 0x8]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x8:8)
unique_D400:4 = LOAD(ram, unique_8F00:8)
OF = INT_SCARRY(unique_D400:4, 0x1:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_D400:4 = INT_ADD(unique_D400:4, 0x1:4)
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

### `0x14000CA1E` `MOV byte ptr [RBX],0xd`

```text
unique_D200:1 = COPY(0xD:1)
STORE(ram, RBX, unique_D200:1)
```

### `0x14000CA21` `INC RBX`

```text
OF = INT_SCARRY(RBX, 0x1:8)
RBX = INT_ADD(RBX, 0x1:8)
SF = INT_SLESS(RBX, 0x0:8)
ZF = INT_EQUAL(RBX, 0x0:8)
unique_58300:8 = INT_AND(RBX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000CA24` `MOV byte ptr [RBX],AL`

```text
unique_D200:1 = COPY(AL)
STORE(ram, RBX, unique_D200:1)
```

### `0x14000CA26` `INC RBX`

```text
OF = INT_SCARRY(RBX, 0x1:8)
RBX = INT_ADD(RBX, 0x1:8)
SF = INT_SLESS(RBX, 0x0:8)
ZF = INT_EQUAL(RBX, 0x0:8)
unique_58300:8 = INT_AND(RBX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000CA29` `LEA RAX,[RSP + 0x143f]`

```text
unique_A600:8 = INT_ADD(0x143F:8, RSP)
RAX = COPY(unique_A600:8)
```

### `0x14000CA31` `CMP RBX,RAX`

```text
unique_7A900:8 = COPY(RAX)
CF = INT_LESS(RBX, unique_7A900:8)
OF = INT_SBORROW(RBX, unique_7A900:8)
unique_7AB00:8 = INT_SUB(RBX, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000CA34` `JC 0x14000ca0d`

```text
CBRANCH(ram[0x14000CA0D]:8, CF)
```

### `0x14000CA36` `AND dword ptr [RSP + 0x30],0x0`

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

### `0x14000CA3B` `LEA RAX,[RSP + 0x40]`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
RAX = COPY(unique_9D00:8)
```

### `0x14000CA40` `AND qword ptr [RSP + 0x20],0x0`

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

### `0x14000CA46` `LEA R9,[RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
R9 = COPY(unique_9D00:8)
```

### `0x14000CA4B` `SUB EBX,EAX`

```text
CF = INT_LESS(EBX, EAX)
OF = INT_SBORROW(EBX, EAX)
EBX = INT_SUB(EBX, EAX)
RBX = INT_ZEXT(EBX)
SF = INT_SLESS(EBX, 0x0:4)
ZF = INT_EQUAL(EBX, 0x0:4)
unique_58300:4 = INT_AND(EBX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000CA4D` `LEA RDX,[RSP + 0x40]`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
RDX = COPY(unique_9D00:8)
```

### `0x14000CA52` `MOV R8D,EBX`

```text
R8D = COPY(EBX)
R8 = INT_ZEXT(R8D)
```

### `0x14000CA55` `MOV RCX,R14`

```text
RCX = COPY(R14)
```

### `0x14000CA58` `CALL qword ptr [0x14000e1a8]`

```text
unique_75000:8 = COPY(ram[0x14000E1A8]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000CA5E:8)
CALLIND(unique_75000:8)
```

### `0x14000CA5E` `TEST EAX,EAX`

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

### `0x14000CA60` `JZ 0x14000ca74`

```text
CBRANCH(ram[0x14000CA74]:8, ZF)
```

### `0x14000CA62` `MOV EAX,dword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23D00:4 = LOAD(ram, unique_9D00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000CA66` `ADD dword ptr [RDI + 0x4],EAX`

```text
unique_8F00:8 = INT_ADD(RDI, 0x4:8)
unique_D400:4 = LOAD(ram, unique_8F00:8)
CF = INT_CARRY(unique_D400:4, EAX)
unique_D400:4 = LOAD(ram, unique_8F00:8)
OF = INT_SCARRY(unique_D400:4, EAX)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_D400:4 = INT_ADD(unique_D400:4, EAX)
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

### `0x14000CA69` `CMP EAX,EBX`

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

### `0x14000CA6B` `JC 0x14000ca7c`

```text
CBRANCH(ram[0x14000CA7C]:8, CF)
```

### `0x14000CA6D` `CMP RSI,RBP`

```text
unique_7A900:8 = COPY(RBP)
CF = INT_LESS(RSI, unique_7A900:8)
OF = INT_SBORROW(RSI, unique_7A900:8)
unique_7AB00:8 = INT_SUB(RSI, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000CA70` `JC 0x14000ca08`

```text
CBRANCH(ram[0x14000CA08]:8, CF)
```

### `0x14000CA72` `JMP 0x14000ca7c`

```text
BRANCH(ram[0x14000CA7C]:8)
```

### `0x14000CA74` `CALL qword ptr [0x14000e068]`

```text
unique_75000:8 = COPY(ram[0x14000E068]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000CA7A:8)
CALLIND(unique_75000:8)
```

### `0x14000CA7A` `MOV dword ptr [RDI],EAX`

```text
unique_D400:4 = COPY(EAX)
STORE(ram, RDI, unique_D400:4)
```

### `0x14000CA7C` `MOV RAX,RDI`

```text
RAX = COPY(RDI)
```

### `0x14000CA7F` `MOV RCX,qword ptr [RSP + 0x1440]`

```text
unique_A600:8 = INT_ADD(0x1440:8, RSP)
unique_23E00:8 = LOAD(ram, unique_A600:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000CA87` `XOR RCX,RSP`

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

### `0x14000CA8A` `CALL 0x14000d790`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000CA8F:8)
CALL(ram[0x14000D790]:8)
```

### `0x14000CA8F` `LEA R11,[RSP + 0x1450]`

```text
unique_A600:8 = INT_ADD(0x1450:8, RSP)
R11 = COPY(unique_A600:8)
```

### `0x14000CA97` `MOV RBX,qword ptr [R11 + 0x20]`

```text
unique_8F00:8 = INT_ADD(R11, 0x20:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RBX = COPY(unique_23E00:8)
```

### `0x14000CA9B` `MOV RBP,qword ptr [R11 + 0x30]`

```text
unique_8F00:8 = INT_ADD(R11, 0x30:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RBP = COPY(unique_23E00:8)
```

### `0x14000CA9F` `MOV RSP,R11`

```text
RSP = COPY(R11)
```

### `0x14000CAA2` `POP R14`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R14 = COPY(unique_A7200:8)
```

### `0x14000CAA4` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x14000CAA5` `POP RSI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RSI = COPY(unique_A7200:8)
```

### `0x14000CAA6` `RET`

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
#include "functions/FUN_14000C9A0/FUN_14000C9A0.h"
#include "types/builtins.h"
#include "functions/FUN_14000B270/FUN_14000B270.h"
#include "functions/FUN_14000D790/FUN_14000D790.h"
#include "globals/data/_global/default.h"


/* WARNING: Function: __chkstk replaced with injection: alloca_probe */
/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined8 * write_text_ansi_nolock(undefined8 *param_1,uint4 param_2,char *param_3,uint8 param_4)

{
  int4 iVar1;
  undefined4 xVar2;
  uint4 nNumberOfBytesToWrite;
  char *pcVar3;
  char *pcVar4;
  char cVar5;
  void_t* hFile;
  undefined1 axStackY_1468 [32];
  uint4 auStack_1438 [4];
  char acStack_1428 [5120];
  uint8 uStack_28;

  uStack_28 = recode_global___security_cookie ^ reinterpret_cast<uint8>(axStackY_1468);
  pcVar4 = param_3 + (param_4 & 0xffffffff);
  hFile = (void_t*)__pioinfo[(int8)(int4)param_2 >> 6][param_2 & 0x3f].osfhnd;
  *param_1 = 0;
  *(undefined4 *)(param_1 + 1) = 0;
  do {
    if (pcVar4 <= param_3) {
      return param_1;
    }
    pcVar3 = acStack_1428;
    do {
      if (pcVar4 <= param_3) break;
      cVar5 = *param_3;
      param_3 = param_3 + 1;
      if (cVar5 == '\n') {
        *(int4 *)(param_1 + 1) = *(int4 *)(param_1 + 1) + 1;
        *pcVar3 = '\r';
        pcVar3 = pcVar3 + 1;
      }
      *pcVar3 = cVar5;
      pcVar3 = pcVar3 + 1;
    } while (pcVar3 < acStack_1428 + 0x13ff);
    auStack_1438[0] = 0;
    nNumberOfBytesToWrite = (int4)pcVar3 - (int4)acStack_1428;
    iVar1 = __imp_WriteFile(hFile,acStack_1428,nNumberOfBytesToWrite,auStack_1438,
                      static_cast<void_t*>(nullptr));
    if (iVar1 == 0) {
      xVar2 = __imp_GetLastError();
      *(undefined4 *)param_1 = xVar2;
      return param_1;
    }
    *(int4 *)((int8)param_1 + 4) = *(int4 *)((int8)param_1 + 4) + auStack_1438[0];
    if (auStack_1438[0] < nNumberOfBytesToWrite) {
      return param_1;
    }
  } while( true );
}
```
