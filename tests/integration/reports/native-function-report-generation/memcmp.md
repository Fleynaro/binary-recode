# Function `memcmp` at `0x140007170`

## Function information

- **Entry address:** `0x140007170`
- **Name:** `memcmp`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl memcmp(void)`
- **Body ranges:** `0x140007170-0x1400071B8, 0x1400071BA-0x140007236`
- **Body address count:** `198`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `0`
- **Calling functions:** `0`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- None

### Calling functions

- None

</details>

## Low p-code

- **Original instructions:** `68`
- **P-code instructions (operations):** `565`

<details>
<summary>Expand low p-code</summary>

### `0x140007170` `SUB RDX,RCX`

```text
CF = INT_LESS(RDX, RCX)
OF = INT_SBORROW(RDX, RCX)
RDX = INT_SUB(RDX, RCX)
SF = INT_SLESS(RDX, 0x0:8)
ZF = INT_EQUAL(RDX, 0x0:8)
unique_58300:8 = INT_AND(RDX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007173` `CMP R8,0x8`

```text
unique_78E00:8 = COPY(R8)
CF = INT_LESS(unique_78E00:8, 0x8:8)
OF = INT_SBORROW(unique_78E00:8, 0x8:8)
unique_79000:8 = INT_SUB(unique_78E00:8, 0x8:8)
SF = INT_SLESS(unique_79000:8, 0x0:8)
ZF = INT_EQUAL(unique_79000:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79000:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007177` `JC 0x14000719b`

```text
CBRANCH(ram[0x14000719B]:8, CF)
```

### `0x140007179` `TEST CL,0x7`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D2700:1 = INT_AND(CL, 0x7:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000717C` `JZ 0x140007192`

```text
CBRANCH(ram[0x140007192]:8, ZF)
```

### `0x14000717E` `NOP`

```text
<instruction has no p-code operations>
```

### `0x140007180` `MOV AL,byte ptr [RCX]`

```text
unique_23B00:1 = LOAD(ram, RCX)
AL = COPY(unique_23B00:1)
```

### `0x140007182` `CMP AL,byte ptr [RCX + RDX*0x1]`

```text
unique_9300:8 = INT_MULT(RDX, 0x1:8)
unique_9500:8 = INT_ADD(RCX, unique_9300:8)
unique_23B00:1 = LOAD(ram, unique_9500:8)
unique_79D00:1 = COPY(unique_23B00:1)
CF = INT_LESS(AL, unique_79D00:1)
OF = INT_SBORROW(AL, unique_79D00:1)
unique_79F00:1 = INT_SUB(AL, unique_79D00:1)
SF = INT_SLESS(unique_79F00:1, 0x0:1)
ZF = INT_EQUAL(unique_79F00:1, 0x0:1)
unique_58300:1 = INT_AND(unique_79F00:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007185` `JNZ 0x1400071b3`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x1400071B3]:8, unique_24F00:1)
```

### `0x140007187` `INC RCX`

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

### `0x14000718A` `DEC R8`

```text
OF = INT_SBORROW(R8, 0x1:8)
R8 = INT_SUB(R8, 0x1:8)
SF = INT_SLESS(R8, 0x0:8)
ZF = INT_EQUAL(R8, 0x0:8)
unique_58300:8 = INT_AND(R8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000718D` `TEST CL,0x7`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D2700:1 = INT_AND(CL, 0x7:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007190` `JNZ 0x140007180`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140007180]:8, unique_24F00:1)
```

### `0x140007192` `MOV R9,R8`

```text
R9 = COPY(R8)
```

### `0x140007195` `SHR R9,0x3`

```text
unique_CF800:4 = INT_AND(0x3:4, 0x3F:4)
unique_CF900:8 = COPY(R9)
R9 = INT_RIGHT(R9, unique_CF800:4)
unique_5BE00:1 = INT_EQUAL(unique_CF800:4, 0x0:4)
unique_5BF00:4 = INT_SUB(unique_CF800:4, 0x1:4)
unique_5C000:8 = INT_RIGHT(unique_CF900:8, unique_5BF00:4)
unique_5C100:8 = INT_AND(unique_5C000:8, 0x1:8)
unique_5C200:1 = INT_NOTEQUAL(unique_5C100:8, 0x0:8)
unique_0:1 = COPY(unique_5BE00:1)
unique_100:1 = INT_MULT(unique_0:1, CF)
unique_200:1 = BOOL_NEGATE(unique_5BE00:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5C200:1)
CF = INT_OR(unique_100:1, unique_400:1)
unique_5C300:1 = INT_EQUAL(unique_CF800:4, 0x1:4)
unique_5C400:1 = INT_SLESS(unique_CF900:8, 0x0:8)
unique_0:1 = COPY(unique_5C300:1)
unique_100:1 = INT_MULT(unique_0:1, 0x0:1)
unique_200:1 = BOOL_NEGATE(unique_5C300:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5C400:1)
OF = INT_OR(unique_100:1, unique_400:1)
unique_58800:1 = INT_NOTEQUAL(unique_CF800:4, 0x0:4)
unique_58A00:1 = INT_SLESS(R9, 0x0:8)
unique_58B00:1 = BOOL_NEGATE(unique_58800:1)
unique_58C00:1 = INT_AND(unique_58B00:1, SF)
unique_58D00:1 = INT_AND(unique_58800:1, unique_58A00:1)
SF = INT_OR(unique_58C00:1, unique_58D00:1)
unique_59000:1 = INT_EQUAL(R9, 0x0:8)
unique_59100:1 = BOOL_NEGATE(unique_58800:1)
unique_59200:1 = INT_AND(unique_59100:1, ZF)
unique_59300:1 = INT_AND(unique_58800:1, unique_59000:1)
ZF = INT_OR(unique_59200:1, unique_59300:1)
unique_59500:8 = INT_AND(R9, 0xFF:8)
unique_59600:1 = POPCOUNT(unique_59500:8)
unique_59700:1 = INT_AND(unique_59600:1, 0x1:1)
unique_59900:1 = INT_EQUAL(unique_59700:1, 0x0:1)
unique_59A00:1 = BOOL_NEGATE(unique_58800:1)
unique_59B00:1 = INT_AND(unique_59A00:1, PF)
unique_59C00:1 = INT_AND(unique_58800:1, unique_59900:1)
PF = INT_OR(unique_59B00:1, unique_59C00:1)
```

### `0x140007199` `JNZ 0x1400071ba`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x1400071BA]:8, unique_24F00:1)
```

### `0x14000719B` `TEST R8,R8`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(R8, R8)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000719E` `JZ 0x1400071af`

```text
CBRANCH(ram[0x1400071AF]:8, ZF)
```

### `0x1400071A0` `MOV AL,byte ptr [RCX]`

```text
unique_23B00:1 = LOAD(ram, RCX)
AL = COPY(unique_23B00:1)
```

### `0x1400071A2` `CMP AL,byte ptr [RCX + RDX*0x1]`

```text
unique_9300:8 = INT_MULT(RDX, 0x1:8)
unique_9500:8 = INT_ADD(RCX, unique_9300:8)
unique_23B00:1 = LOAD(ram, unique_9500:8)
unique_79D00:1 = COPY(unique_23B00:1)
CF = INT_LESS(AL, unique_79D00:1)
OF = INT_SBORROW(AL, unique_79D00:1)
unique_79F00:1 = INT_SUB(AL, unique_79D00:1)
SF = INT_SLESS(unique_79F00:1, 0x0:1)
ZF = INT_EQUAL(unique_79F00:1, 0x0:1)
unique_58300:1 = INT_AND(unique_79F00:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400071A5` `JNZ 0x1400071b3`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x1400071B3]:8, unique_24F00:1)
```

### `0x1400071A7` `INC RCX`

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

### `0x1400071AA` `DEC R8`

```text
OF = INT_SBORROW(R8, 0x1:8)
R8 = INT_SUB(R8, 0x1:8)
SF = INT_SLESS(R8, 0x0:8)
ZF = INT_EQUAL(R8, 0x0:8)
unique_58300:8 = INT_AND(R8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400071AD` `JNZ 0x1400071a0`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x1400071A0]:8, unique_24F00:1)
```

### `0x1400071AF` `XOR RAX,RAX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
RAX = INT_XOR(RAX, RAX)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400071B2` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x1400071B3` `SBB EAX,EAX`

```text
unique_57700:4 = INT_ZEXT(CF)
CF = INT_LESS(EAX, EAX)
OF = INT_SBORROW(EAX, EAX)
unique_57B00:4 = INT_SUB(EAX, EAX)
unique_57C00:1 = INT_LESS(unique_57B00:4, unique_57700:4)
CF = BOOL_OR(CF, unique_57C00:1)
unique_57E00:1 = INT_SBORROW(unique_57B00:4, unique_57700:4)
OF = BOOL_XOR(OF, unique_57E00:1)
EAX = INT_SUB(unique_57B00:4, unique_57700:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400071B5` `SBB EAX,-0x1`

```text
unique_57700:4 = INT_ZEXT(CF)
CF = INT_LESS(EAX, 0xFFFFFFFF:4)
OF = INT_SBORROW(EAX, 0xFFFFFFFF:4)
unique_57B00:4 = INT_SUB(EAX, 0xFFFFFFFF:4)
unique_57C00:1 = INT_LESS(unique_57B00:4, unique_57700:4)
CF = BOOL_OR(CF, unique_57C00:1)
unique_57E00:1 = INT_SBORROW(unique_57B00:4, unique_57700:4)
OF = BOOL_XOR(OF, unique_57E00:1)
EAX = INT_SUB(unique_57B00:4, unique_57700:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400071B8` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x1400071BA` `SHR R9,0x2`

```text
unique_CF800:4 = INT_AND(0x2:4, 0x3F:4)
unique_CF900:8 = COPY(R9)
R9 = INT_RIGHT(R9, unique_CF800:4)
unique_5BE00:1 = INT_EQUAL(unique_CF800:4, 0x0:4)
unique_5BF00:4 = INT_SUB(unique_CF800:4, 0x1:4)
unique_5C000:8 = INT_RIGHT(unique_CF900:8, unique_5BF00:4)
unique_5C100:8 = INT_AND(unique_5C000:8, 0x1:8)
unique_5C200:1 = INT_NOTEQUAL(unique_5C100:8, 0x0:8)
unique_0:1 = COPY(unique_5BE00:1)
unique_100:1 = INT_MULT(unique_0:1, CF)
unique_200:1 = BOOL_NEGATE(unique_5BE00:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5C200:1)
CF = INT_OR(unique_100:1, unique_400:1)
unique_5C300:1 = INT_EQUAL(unique_CF800:4, 0x1:4)
unique_5C400:1 = INT_SLESS(unique_CF900:8, 0x0:8)
unique_0:1 = COPY(unique_5C300:1)
unique_100:1 = INT_MULT(unique_0:1, 0x0:1)
unique_200:1 = BOOL_NEGATE(unique_5C300:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5C400:1)
OF = INT_OR(unique_100:1, unique_400:1)
unique_58800:1 = INT_NOTEQUAL(unique_CF800:4, 0x0:4)
unique_58A00:1 = INT_SLESS(R9, 0x0:8)
unique_58B00:1 = BOOL_NEGATE(unique_58800:1)
unique_58C00:1 = INT_AND(unique_58B00:1, SF)
unique_58D00:1 = INT_AND(unique_58800:1, unique_58A00:1)
SF = INT_OR(unique_58C00:1, unique_58D00:1)
unique_59000:1 = INT_EQUAL(R9, 0x0:8)
unique_59100:1 = BOOL_NEGATE(unique_58800:1)
unique_59200:1 = INT_AND(unique_59100:1, ZF)
unique_59300:1 = INT_AND(unique_58800:1, unique_59000:1)
ZF = INT_OR(unique_59200:1, unique_59300:1)
unique_59500:8 = INT_AND(R9, 0xFF:8)
unique_59600:1 = POPCOUNT(unique_59500:8)
unique_59700:1 = INT_AND(unique_59600:1, 0x1:1)
unique_59900:1 = INT_EQUAL(unique_59700:1, 0x0:1)
unique_59A00:1 = BOOL_NEGATE(unique_58800:1)
unique_59B00:1 = INT_AND(unique_59A00:1, PF)
unique_59C00:1 = INT_AND(unique_58800:1, unique_59900:1)
PF = INT_OR(unique_59B00:1, unique_59C00:1)
```

### `0x1400071BE` `JZ 0x1400071f7`

```text
CBRANCH(ram[0x1400071F7]:8, ZF)
```

### `0x1400071C0` `MOV RAX,qword ptr [RCX]`

```text
unique_23E00:8 = LOAD(ram, RCX)
RAX = COPY(unique_23E00:8)
```

### `0x1400071C3` `CMP RAX,qword ptr [RCX + RDX*0x1]`

```text
unique_9300:8 = INT_MULT(RDX, 0x1:8)
unique_9500:8 = INT_ADD(RCX, unique_9300:8)
unique_23E00:8 = LOAD(ram, unique_9500:8)
unique_7A900:8 = COPY(unique_23E00:8)
CF = INT_LESS(RAX, unique_7A900:8)
OF = INT_SBORROW(RAX, unique_7A900:8)
unique_7AB00:8 = INT_SUB(RAX, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400071C7` `JNZ 0x140007224`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140007224]:8, unique_24F00:1)
```

### `0x1400071C9` `MOV RAX,qword ptr [RCX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RCX, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x1400071CD` `CMP RAX,qword ptr [RCX + RDX*0x1 + 0x8]`

```text
unique_9E00:8 = INT_ADD(0x8:8, RCX)
unique_9F00:8 = INT_MULT(RDX, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_23E00:8 = LOAD(ram, unique_A100:8)
unique_7A900:8 = COPY(unique_23E00:8)
CF = INT_LESS(RAX, unique_7A900:8)
OF = INT_SBORROW(RAX, unique_7A900:8)
unique_7AB00:8 = INT_SUB(RAX, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400071D2` `JNZ 0x140007220`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140007220]:8, unique_24F00:1)
```

### `0x1400071D4` `MOV RAX,qword ptr [RCX + 0x10]`

```text
unique_8F00:8 = INT_ADD(RCX, 0x10:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x1400071D8` `CMP RAX,qword ptr [RCX + RDX*0x1 + 0x10]`

```text
unique_9E00:8 = INT_ADD(0x10:8, RCX)
unique_9F00:8 = INT_MULT(RDX, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_23E00:8 = LOAD(ram, unique_A100:8)
unique_7A900:8 = COPY(unique_23E00:8)
CF = INT_LESS(RAX, unique_7A900:8)
OF = INT_SBORROW(RAX, unique_7A900:8)
unique_7AB00:8 = INT_SUB(RAX, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400071DD` `JNZ 0x14000721c`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000721C]:8, unique_24F00:1)
```

### `0x1400071DF` `MOV RAX,qword ptr [RCX + 0x18]`

```text
unique_8F00:8 = INT_ADD(RCX, 0x18:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x1400071E3` `CMP RAX,qword ptr [RCX + RDX*0x1 + 0x18]`

```text
unique_9E00:8 = INT_ADD(0x18:8, RCX)
unique_9F00:8 = INT_MULT(RDX, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_23E00:8 = LOAD(ram, unique_A100:8)
unique_7A900:8 = COPY(unique_23E00:8)
CF = INT_LESS(RAX, unique_7A900:8)
OF = INT_SBORROW(RAX, unique_7A900:8)
unique_7AB00:8 = INT_SUB(RAX, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400071E8` `JNZ 0x140007218`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140007218]:8, unique_24F00:1)
```

### `0x1400071EA` `ADD RCX,0x20`

```text
CF = INT_CARRY(RCX, 0x20:8)
OF = INT_SCARRY(RCX, 0x20:8)
RCX = INT_ADD(RCX, 0x20:8)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400071EE` `DEC R9`

```text
OF = INT_SBORROW(R9, 0x1:8)
R9 = INT_SUB(R9, 0x1:8)
SF = INT_SLESS(R9, 0x0:8)
ZF = INT_EQUAL(R9, 0x0:8)
unique_58300:8 = INT_AND(R9, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400071F1` `JNZ 0x1400071c0`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x1400071C0]:8, unique_24F00:1)
```

### `0x1400071F3` `AND R8,0x1f`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R8 = INT_AND(R8, 0x1F:8)
SF = INT_SLESS(R8, 0x0:8)
ZF = INT_EQUAL(R8, 0x0:8)
unique_58300:8 = INT_AND(R8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400071F7` `MOV R9,R8`

```text
R9 = COPY(R8)
```

### `0x1400071FA` `SHR R9,0x3`

```text
unique_CF800:4 = INT_AND(0x3:4, 0x3F:4)
unique_CF900:8 = COPY(R9)
R9 = INT_RIGHT(R9, unique_CF800:4)
unique_5BE00:1 = INT_EQUAL(unique_CF800:4, 0x0:4)
unique_5BF00:4 = INT_SUB(unique_CF800:4, 0x1:4)
unique_5C000:8 = INT_RIGHT(unique_CF900:8, unique_5BF00:4)
unique_5C100:8 = INT_AND(unique_5C000:8, 0x1:8)
unique_5C200:1 = INT_NOTEQUAL(unique_5C100:8, 0x0:8)
unique_0:1 = COPY(unique_5BE00:1)
unique_100:1 = INT_MULT(unique_0:1, CF)
unique_200:1 = BOOL_NEGATE(unique_5BE00:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5C200:1)
CF = INT_OR(unique_100:1, unique_400:1)
unique_5C300:1 = INT_EQUAL(unique_CF800:4, 0x1:4)
unique_5C400:1 = INT_SLESS(unique_CF900:8, 0x0:8)
unique_0:1 = COPY(unique_5C300:1)
unique_100:1 = INT_MULT(unique_0:1, 0x0:1)
unique_200:1 = BOOL_NEGATE(unique_5C300:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5C400:1)
OF = INT_OR(unique_100:1, unique_400:1)
unique_58800:1 = INT_NOTEQUAL(unique_CF800:4, 0x0:4)
unique_58A00:1 = INT_SLESS(R9, 0x0:8)
unique_58B00:1 = BOOL_NEGATE(unique_58800:1)
unique_58C00:1 = INT_AND(unique_58B00:1, SF)
unique_58D00:1 = INT_AND(unique_58800:1, unique_58A00:1)
SF = INT_OR(unique_58C00:1, unique_58D00:1)
unique_59000:1 = INT_EQUAL(R9, 0x0:8)
unique_59100:1 = BOOL_NEGATE(unique_58800:1)
unique_59200:1 = INT_AND(unique_59100:1, ZF)
unique_59300:1 = INT_AND(unique_58800:1, unique_59000:1)
ZF = INT_OR(unique_59200:1, unique_59300:1)
unique_59500:8 = INT_AND(R9, 0xFF:8)
unique_59600:1 = POPCOUNT(unique_59500:8)
unique_59700:1 = INT_AND(unique_59600:1, 0x1:1)
unique_59900:1 = INT_EQUAL(unique_59700:1, 0x0:1)
unique_59A00:1 = BOOL_NEGATE(unique_58800:1)
unique_59B00:1 = INT_AND(unique_59A00:1, PF)
unique_59C00:1 = INT_AND(unique_58800:1, unique_59900:1)
PF = INT_OR(unique_59B00:1, unique_59C00:1)
```

### `0x1400071FE` `JZ 0x14000719b`

```text
CBRANCH(ram[0x14000719B]:8, ZF)
```

### `0x140007200` `MOV RAX,qword ptr [RCX]`

```text
unique_23E00:8 = LOAD(ram, RCX)
RAX = COPY(unique_23E00:8)
```

### `0x140007203` `CMP RAX,qword ptr [RCX + RDX*0x1]`

```text
unique_9300:8 = INT_MULT(RDX, 0x1:8)
unique_9500:8 = INT_ADD(RCX, unique_9300:8)
unique_23E00:8 = LOAD(ram, unique_9500:8)
unique_7A900:8 = COPY(unique_23E00:8)
CF = INT_LESS(RAX, unique_7A900:8)
OF = INT_SBORROW(RAX, unique_7A900:8)
unique_7AB00:8 = INT_SUB(RAX, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007207` `JNZ 0x140007224`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140007224]:8, unique_24F00:1)
```

### `0x140007209` `ADD RCX,0x8`

```text
CF = INT_CARRY(RCX, 0x8:8)
OF = INT_SCARRY(RCX, 0x8:8)
RCX = INT_ADD(RCX, 0x8:8)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000720D` `DEC R9`

```text
OF = INT_SBORROW(R9, 0x1:8)
R9 = INT_SUB(R9, 0x1:8)
SF = INT_SLESS(R9, 0x0:8)
ZF = INT_EQUAL(R9, 0x0:8)
unique_58300:8 = INT_AND(R9, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007210` `JNZ 0x140007200`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140007200]:8, unique_24F00:1)
```

### `0x140007212` `AND R8,0x7`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R8 = INT_AND(R8, 0x7:8)
SF = INT_SLESS(R8, 0x0:8)
ZF = INT_EQUAL(R8, 0x0:8)
unique_58300:8 = INT_AND(R8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007216` `JMP 0x14000719b`

```text
BRANCH(ram[0x14000719B]:8)
```

### `0x140007218` `ADD RCX,0x8`

```text
CF = INT_CARRY(RCX, 0x8:8)
OF = INT_SCARRY(RCX, 0x8:8)
RCX = INT_ADD(RCX, 0x8:8)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000721C` `ADD RCX,0x8`

```text
CF = INT_CARRY(RCX, 0x8:8)
OF = INT_SCARRY(RCX, 0x8:8)
RCX = INT_ADD(RCX, 0x8:8)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007220` `ADD RCX,0x8`

```text
CF = INT_CARRY(RCX, 0x8:8)
OF = INT_SCARRY(RCX, 0x8:8)
RCX = INT_ADD(RCX, 0x8:8)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007224` `MOV RCX,qword ptr [RDX + RCX*0x1]`

```text
unique_9300:8 = INT_MULT(RCX, 0x1:8)
unique_9500:8 = INT_ADD(RDX, unique_9300:8)
unique_23E00:8 = LOAD(ram, unique_9500:8)
RCX = COPY(unique_23E00:8)
```

### `0x140007228` `BSWAP RAX`

```text
unique_66800:8 = INT_AND(RAX, 0xFF00000000000000:8)
unique_66A00:8 = INT_RIGHT(unique_66800:8, 0x38:4)
unique_66B00:8 = INT_AND(RAX, 0xFF000000000000:8)
unique_66C00:8 = INT_RIGHT(unique_66B00:8, 0x28:4)
unique_66A00:8 = INT_OR(unique_66A00:8, unique_66C00:8)
unique_66E00:8 = INT_AND(RAX, 0xFF0000000000:8)
unique_66F00:8 = INT_RIGHT(unique_66E00:8, 0x18:4)
unique_66A00:8 = INT_OR(unique_66A00:8, unique_66F00:8)
unique_67100:8 = INT_AND(RAX, 0xFF00000000:8)
unique_67200:8 = INT_RIGHT(unique_67100:8, 0x8:4)
unique_66A00:8 = INT_OR(unique_66A00:8, unique_67200:8)
unique_67400:8 = INT_AND(RAX, 0xFF000000:8)
unique_67500:8 = INT_LEFT(unique_67400:8, 0x8:4)
unique_66A00:8 = INT_OR(unique_66A00:8, unique_67500:8)
unique_67700:8 = INT_AND(RAX, 0xFF0000:8)
unique_67800:8 = INT_LEFT(unique_67700:8, 0x18:4)
unique_66A00:8 = INT_OR(unique_66A00:8, unique_67800:8)
unique_67A00:8 = INT_AND(RAX, 0xFF00:8)
unique_67B00:8 = INT_LEFT(unique_67A00:8, 0x28:4)
unique_66A00:8 = INT_OR(unique_66A00:8, unique_67B00:8)
unique_67D00:8 = INT_AND(RAX, 0xFF:8)
unique_67E00:8 = INT_LEFT(unique_67D00:8, 0x38:4)
RAX = INT_OR(unique_66A00:8, unique_67E00:8)
```

### `0x14000722B` `BSWAP RCX`

```text
unique_66800:8 = INT_AND(RCX, 0xFF00000000000000:8)
unique_66A00:8 = INT_RIGHT(unique_66800:8, 0x38:4)
unique_66B00:8 = INT_AND(RCX, 0xFF000000000000:8)
unique_66C00:8 = INT_RIGHT(unique_66B00:8, 0x28:4)
unique_66A00:8 = INT_OR(unique_66A00:8, unique_66C00:8)
unique_66E00:8 = INT_AND(RCX, 0xFF0000000000:8)
unique_66F00:8 = INT_RIGHT(unique_66E00:8, 0x18:4)
unique_66A00:8 = INT_OR(unique_66A00:8, unique_66F00:8)
unique_67100:8 = INT_AND(RCX, 0xFF00000000:8)
unique_67200:8 = INT_RIGHT(unique_67100:8, 0x8:4)
unique_66A00:8 = INT_OR(unique_66A00:8, unique_67200:8)
unique_67400:8 = INT_AND(RCX, 0xFF000000:8)
unique_67500:8 = INT_LEFT(unique_67400:8, 0x8:4)
unique_66A00:8 = INT_OR(unique_66A00:8, unique_67500:8)
unique_67700:8 = INT_AND(RCX, 0xFF0000:8)
unique_67800:8 = INT_LEFT(unique_67700:8, 0x18:4)
unique_66A00:8 = INT_OR(unique_66A00:8, unique_67800:8)
unique_67A00:8 = INT_AND(RCX, 0xFF00:8)
unique_67B00:8 = INT_LEFT(unique_67A00:8, 0x28:4)
unique_66A00:8 = INT_OR(unique_66A00:8, unique_67B00:8)
unique_67D00:8 = INT_AND(RCX, 0xFF:8)
unique_67E00:8 = INT_LEFT(unique_67D00:8, 0x38:4)
RCX = INT_OR(unique_66A00:8, unique_67E00:8)
```

### `0x14000722E` `CMP RAX,RCX`

```text
unique_7A900:8 = COPY(RCX)
CF = INT_LESS(RAX, unique_7A900:8)
OF = INT_SBORROW(RAX, unique_7A900:8)
unique_7AB00:8 = INT_SUB(RAX, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007231` `SBB EAX,EAX`

```text
unique_57700:4 = INT_ZEXT(CF)
CF = INT_LESS(EAX, EAX)
OF = INT_SBORROW(EAX, EAX)
unique_57B00:4 = INT_SUB(EAX, EAX)
unique_57C00:1 = INT_LESS(unique_57B00:4, unique_57700:4)
CF = BOOL_OR(CF, unique_57C00:1)
unique_57E00:1 = INT_SBORROW(unique_57B00:4, unique_57700:4)
OF = BOOL_XOR(OF, unique_57E00:1)
EAX = INT_SUB(unique_57B00:4, unique_57700:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007233` `SBB EAX,-0x1`

```text
unique_57700:4 = INT_ZEXT(CF)
CF = INT_LESS(EAX, 0xFFFFFFFF:4)
OF = INT_SBORROW(EAX, 0xFFFFFFFF:4)
unique_57B00:4 = INT_SUB(EAX, 0xFFFFFFFF:4)
unique_57C00:1 = INT_LESS(unique_57B00:4, unique_57700:4)
CF = BOOL_OR(CF, unique_57C00:1)
unique_57E00:1 = INT_SBORROW(unique_57B00:4, unique_57700:4)
OF = BOOL_XOR(OF, unique_57E00:1)
EAX = INT_SUB(unique_57B00:4, unique_57700:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007236` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_140007170/FUN_140007170.h"
#include "types/builtins.h"


void_t __cdecl memcmp(void)

{
  int8 *in_RCX;
  int8 in_RDX;
  int8 iVar1;
  uint8 in_R8;
  uint8 uVar2;

  iVar1 = in_RDX - (int8)in_RCX;
  if (7 < in_R8) {
    for (; (reinterpret_cast<uint8>(in_RCX) & 7) != 0; in_RCX = (int8 *)((int8)in_RCX + 1)) {
      if ((char)*in_RCX != *(char *)((int8)in_RCX + iVar1)) {
        return;
      }
      in_R8 = in_R8 - 1;
    }
    if (in_R8 >> 3 != 0) {
      uVar2 = in_R8 >> 5;
      if (uVar2 != 0) {
        do {
          if (*in_RCX != *(int8 *)((int8)in_RCX + iVar1)) {
            return;
          }
          if (in_RCX[1] != *(int8 *)((int8)in_RCX + iVar1 + 8)) {
            return;
          }
          if (in_RCX[2] != *(int8 *)((int8)in_RCX + iVar1 + 0x10)) {
            return;
          }
          if (in_RCX[3] != *(int8 *)((int8)in_RCX + iVar1 + 0x18)) {
            return;
          }
          in_RCX = in_RCX + 4;
          uVar2 = uVar2 - 1;
        } while (uVar2 != 0);
        in_R8 = in_R8 & 0x1f;
      }
      uVar2 = in_R8 >> 3;
      if (uVar2 != 0) {
        do {
          if (*in_RCX != *(int8 *)((int8)in_RCX + iVar1)) {
            return;
          }
          in_RCX = in_RCX + 1;
          uVar2 = uVar2 - 1;
        } while (uVar2 != 0);
        in_R8 = in_R8 & 7;
      }
    }
  }
  while( true ) {
    if (in_R8 == 0) {
      return;
    }
    if ((char)*in_RCX != *(char *)((int8)in_RCX + iVar1)) break;
    in_RCX = (int8 *)((int8)in_RCX + 1);
    in_R8 = in_R8 - 1;
  }
  return;
}
```
