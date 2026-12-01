# Function `_lambda_f03950bc5685219e0bcd2087efbe011e::operator_` at `0x1400051F4`

## Function information

- **Entry address:** `0x1400051F4`
- **Name:** `_lambda_f03950bc5685219e0bcd2087efbe011e::operator_`
- **Namespace:** `_lambda_f03950bc5685219e0bcd2087efbe011e`
- **Signature:** `int4 __thiscall operator_(::_execute_onexit_table::__l2::_lambda_f03950bc5685219e0bcd2087efbe011e* this)`
- **Body ranges:** `0x1400051F4-0x140005308`
- **Body address count:** `277`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__thiscall`

## Call relationships

- **Called functions:** `2`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [_free_base.md](_free_base.md) — `_free_base` at `0x140002C00`
- [guard__dispatch_icall.md](guard__dispatch_icall.md) — `dispatch_icall` at `0x14000D730`

### Calling functions

- [crt__seh_guarded_call_int__operator_lambda_7777bce6b2f8c936911f934f8298dc43_lambda_f03950bc5685219e0bcd2087efbe011e___la__6CD87D8FFEAA8EED.md](crt__seh_guarded_call_int__operator_lambda_7777bce6b2f8c936911f934f8298dc43_lambda_f03950bc5685219e0bcd2087efbe011e___la__6CD87D8FFEAA8EED.md) — `crt::seh_guarded_call_int::operator_lambda_7777bce6b2f8c936911f934f8298dc43_lambda_f03950bc5685219e0bcd2087efbe011e___lambda_3883c3dff614d5e0c5f61bb1ac94921c__` at `0x1400051B8`

</details>

## Low p-code

- **Original instructions:** `84`
- **P-code instructions (operations):** `429`

<details>
<summary>Expand low p-code</summary>

### `0x1400051F4` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x1400051F9` `MOV qword ptr [RSP + 0x10],RBP`

```text
unique_9D00:8 = INT_ADD(0x10:8, RSP)
unique_D500:8 = COPY(RBP)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x1400051FE` `MOV qword ptr [RSP + 0x18],RSI`

```text
unique_9D00:8 = INT_ADD(0x18:8, RSP)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140005203` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140005204` `PUSH R14`

```text
unique_4F900:8 = COPY(R14)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140005206` `PUSH R15`

```text
unique_4F900:8 = COPY(R15)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140005208` `SUB RSP,0x20`

```text
CF = INT_LESS(RSP, 0x20:8)
OF = INT_SBORROW(RSP, 0x20:8)
RSP = INT_SUB(RSP, 0x20:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000520C` `MOV RAX,qword ptr [RCX]`

```text
unique_23E00:8 = LOAD(ram, RCX)
RAX = COPY(unique_23E00:8)
```

### `0x14000520F` `MOV RSI,RCX`

```text
RSI = COPY(RCX)
```

### `0x140005212` `MOV RDX,qword ptr [RAX]`

```text
unique_23E00:8 = LOAD(ram, RAX)
RDX = COPY(unique_23E00:8)
```

### `0x140005215` `TEST RDX,RDX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RDX, RDX)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005218` `JNZ 0x140005222`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140005222]:8, unique_24F00:1)
```

### `0x14000521A` `OR EAX,0xffffffff`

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

### `0x14000521D` `JMP 0x1400052f0`

```text
BRANCH(ram[0x1400052F0]:8)
```

### `0x140005222` `MOV R8,qword ptr [0x1400197e0]`

```text
R8 = COPY(ram[0x1400197E0]:8)
```

### `0x140005229` `MOV ECX,R8D`

```text
ECX = COPY(R8D)
RCX = INT_ZEXT(ECX)
```

### `0x14000522C` `MOV RDI,R8`

```text
RDI = COPY(R8)
```

### `0x14000522F` `XOR RDI,qword ptr [RDX]`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_23E00:8 = LOAD(ram, RDX)
RDI = INT_XOR(RDI, unique_23E00:8)
SF = INT_SLESS(RDI, 0x0:8)
ZF = INT_EQUAL(RDI, 0x0:8)
unique_58300:8 = INT_AND(RDI, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005232` `AND ECX,0x3f`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
ECX = INT_AND(ECX, 0x3F:4)
RCX = INT_ZEXT(ECX)
SF = INT_SLESS(ECX, 0x0:4)
ZF = INT_EQUAL(ECX, 0x0:4)
unique_58300:4 = INT_AND(ECX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005235` `ROR RDI,CL`

```text
unique_BFA00:1 = INT_AND(CL, 0x3F:1)
unique_BFB00:8 = INT_RIGHT(RDI, unique_BFA00:1)
unique_BFC00:1 = INT_SUB(0x40:1, unique_BFA00:1)
unique_BFD00:8 = INT_LEFT(RDI, unique_BFC00:1)
RDI = INT_OR(unique_BFB00:8, unique_BFD00:8)
unique_5AB00:1 = INT_EQUAL(unique_BFA00:1, 0x0:1)
unique_5AC00:1 = INT_SLESS(RDI, 0x0:8)
unique_0:1 = COPY(unique_5AB00:1)
unique_100:1 = INT_MULT(unique_0:1, CF)
unique_200:1 = BOOL_NEGATE(unique_5AB00:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5AC00:1)
CF = INT_OR(unique_100:1, unique_400:1)
unique_5AD00:1 = INT_EQUAL(unique_BFA00:1, 0x1:1)
unique_5AE00:8 = INT_LEFT(RDI, 0x1:4)
unique_5AF00:1 = INT_SLESS(unique_5AE00:8, 0x0:8)
unique_5B000:1 = INT_XOR(CF, unique_5AF00:1)
unique_0:1 = COPY(unique_5AD00:1)
unique_100:1 = INT_MULT(unique_0:1, unique_5B000:1)
unique_200:1 = BOOL_NEGATE(unique_5AD00:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, OF)
OF = INT_OR(unique_100:1, unique_400:1)
```

### `0x140005238` `MOV RBX,R8`

```text
RBX = COPY(R8)
```

### `0x14000523B` `XOR RBX,qword ptr [RDX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x8:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RBX = INT_XOR(RBX, unique_23E00:8)
SF = INT_SLESS(RBX, 0x0:8)
ZF = INT_EQUAL(RBX, 0x0:8)
unique_58300:8 = INT_AND(RBX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000523F` `ROR RBX,CL`

```text
unique_BFA00:1 = INT_AND(CL, 0x3F:1)
unique_BFB00:8 = INT_RIGHT(RBX, unique_BFA00:1)
unique_BFC00:1 = INT_SUB(0x40:1, unique_BFA00:1)
unique_BFD00:8 = INT_LEFT(RBX, unique_BFC00:1)
RBX = INT_OR(unique_BFB00:8, unique_BFD00:8)
unique_5AB00:1 = INT_EQUAL(unique_BFA00:1, 0x0:1)
unique_5AC00:1 = INT_SLESS(RBX, 0x0:8)
unique_0:1 = COPY(unique_5AB00:1)
unique_100:1 = INT_MULT(unique_0:1, CF)
unique_200:1 = BOOL_NEGATE(unique_5AB00:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5AC00:1)
CF = INT_OR(unique_100:1, unique_400:1)
unique_5AD00:1 = INT_EQUAL(unique_BFA00:1, 0x1:1)
unique_5AE00:8 = INT_LEFT(RBX, 0x1:4)
unique_5AF00:1 = INT_SLESS(unique_5AE00:8, 0x0:8)
unique_5B000:1 = INT_XOR(CF, unique_5AF00:1)
unique_0:1 = COPY(unique_5AD00:1)
unique_100:1 = INT_MULT(unique_0:1, unique_5B000:1)
unique_200:1 = BOOL_NEGATE(unique_5AD00:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, OF)
OF = INT_OR(unique_100:1, unique_400:1)
```

### `0x140005242` `LEA RAX,[RDI + -0x1]`

```text
unique_8F00:8 = INT_ADD(RDI, 0xFFFFFFFFFFFFFFFF:8)
RAX = COPY(unique_8F00:8)
```

### `0x140005246` `CMP RAX,-0x3`

```text
unique_78E00:8 = COPY(RAX)
CF = INT_LESS(unique_78E00:8, 0xFFFFFFFFFFFFFFFD:8)
OF = INT_SBORROW(unique_78E00:8, 0xFFFFFFFFFFFFFFFD:8)
unique_79000:8 = INT_SUB(unique_78E00:8, 0xFFFFFFFFFFFFFFFD:8)
SF = INT_SLESS(unique_79000:8, 0x0:8)
ZF = INT_EQUAL(unique_79000:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79000:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000524A` `JA 0x1400052ee`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x1400052EE]:8, unique_25400:1)
```

### `0x140005250` `MOV ECX,R8D`

```text
ECX = COPY(R8D)
RCX = INT_ZEXT(ECX)
```

### `0x140005253` `MOV R14,R8`

```text
R14 = COPY(R8)
```

### `0x140005256` `AND ECX,0x3f`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
ECX = INT_AND(ECX, 0x3F:4)
RCX = INT_ZEXT(ECX)
SF = INT_SLESS(ECX, 0x0:4)
ZF = INT_EQUAL(ECX, 0x0:4)
unique_58300:4 = INT_AND(ECX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005259` `MOV R15,RDI`

```text
R15 = COPY(RDI)
```

### `0x14000525C` `MOV RBP,RBX`

```text
RBP = COPY(RBX)
```

### `0x14000525F` `SUB RBX,0x8`

```text
CF = INT_LESS(RBX, 0x8:8)
OF = INT_SBORROW(RBX, 0x8:8)
RBX = INT_SUB(RBX, 0x8:8)
SF = INT_SLESS(RBX, 0x0:8)
ZF = INT_EQUAL(RBX, 0x0:8)
unique_58300:8 = INT_AND(RBX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005263` `CMP RBX,RDI`

```text
unique_7A900:8 = COPY(RDI)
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

### `0x140005266` `JC 0x1400052bc`

```text
CBRANCH(ram[0x1400052BC]:8, CF)
```

### `0x140005268` `MOV RAX,qword ptr [RBX]`

```text
unique_23E00:8 = LOAD(ram, RBX)
RAX = COPY(unique_23E00:8)
```

### `0x14000526B` `CMP RAX,R14`

```text
unique_7A900:8 = COPY(R14)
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

### `0x14000526E` `JZ 0x14000525f`

```text
CBRANCH(ram[0x14000525F]:8, ZF)
```

### `0x140005270` `XOR RAX,R8`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
RAX = INT_XOR(RAX, R8)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005273` `MOV qword ptr [RBX],R14`

```text
unique_D500:8 = COPY(R14)
STORE(ram, RBX, unique_D500:8)
```

### `0x140005276` `ROR RAX,CL`

```text
unique_BFA00:1 = INT_AND(CL, 0x3F:1)
unique_BFB00:8 = INT_RIGHT(RAX, unique_BFA00:1)
unique_BFC00:1 = INT_SUB(0x40:1, unique_BFA00:1)
unique_BFD00:8 = INT_LEFT(RAX, unique_BFC00:1)
RAX = INT_OR(unique_BFB00:8, unique_BFD00:8)
unique_5AB00:1 = INT_EQUAL(unique_BFA00:1, 0x0:1)
unique_5AC00:1 = INT_SLESS(RAX, 0x0:8)
unique_0:1 = COPY(unique_5AB00:1)
unique_100:1 = INT_MULT(unique_0:1, CF)
unique_200:1 = BOOL_NEGATE(unique_5AB00:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5AC00:1)
CF = INT_OR(unique_100:1, unique_400:1)
unique_5AD00:1 = INT_EQUAL(unique_BFA00:1, 0x1:1)
unique_5AE00:8 = INT_LEFT(RAX, 0x1:4)
unique_5AF00:1 = INT_SLESS(unique_5AE00:8, 0x0:8)
unique_5B000:1 = INT_XOR(CF, unique_5AF00:1)
unique_0:1 = COPY(unique_5AD00:1)
unique_100:1 = INT_MULT(unique_0:1, unique_5B000:1)
unique_200:1 = BOOL_NEGATE(unique_5AD00:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, OF)
OF = INT_OR(unique_100:1, unique_400:1)
```

### `0x140005279` `CALL 0x14000d730`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000527E:8)
CALL(ram[0x14000D730]:8)
```

### `0x14000527E` `MOV R8,qword ptr [0x1400197e0]`

```text
R8 = COPY(ram[0x1400197E0]:8)
```

### `0x140005285` `MOV RAX,qword ptr [RSI]`

```text
unique_23E00:8 = LOAD(ram, RSI)
RAX = COPY(unique_23E00:8)
```

### `0x140005288` `MOV ECX,R8D`

```text
ECX = COPY(R8D)
RCX = INT_ZEXT(ECX)
```

### `0x14000528B` `AND ECX,0x3f`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
ECX = INT_AND(ECX, 0x3F:4)
RCX = INT_ZEXT(ECX)
SF = INT_SLESS(ECX, 0x0:4)
ZF = INT_EQUAL(ECX, 0x0:4)
unique_58300:4 = INT_AND(ECX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000528E` `MOV R9,R8`

```text
R9 = COPY(R8)
```

### `0x140005291` `MOV RDX,qword ptr [RAX]`

```text
unique_23E00:8 = LOAD(ram, RAX)
RDX = COPY(unique_23E00:8)
```

### `0x140005294` `MOV RAX,R8`

```text
RAX = COPY(R8)
```

### `0x140005297` `XOR R9,qword ptr [RDX]`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_23E00:8 = LOAD(ram, RDX)
R9 = INT_XOR(R9, unique_23E00:8)
SF = INT_SLESS(R9, 0x0:8)
ZF = INT_EQUAL(R9, 0x0:8)
unique_58300:8 = INT_AND(R9, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000529A` `XOR RAX,qword ptr [RDX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x8:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = INT_XOR(RAX, unique_23E00:8)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000529E` `ROR R9,CL`

```text
unique_BFA00:1 = INT_AND(CL, 0x3F:1)
unique_BFB00:8 = INT_RIGHT(R9, unique_BFA00:1)
unique_BFC00:1 = INT_SUB(0x40:1, unique_BFA00:1)
unique_BFD00:8 = INT_LEFT(R9, unique_BFC00:1)
R9 = INT_OR(unique_BFB00:8, unique_BFD00:8)
unique_5AB00:1 = INT_EQUAL(unique_BFA00:1, 0x0:1)
unique_5AC00:1 = INT_SLESS(R9, 0x0:8)
unique_0:1 = COPY(unique_5AB00:1)
unique_100:1 = INT_MULT(unique_0:1, CF)
unique_200:1 = BOOL_NEGATE(unique_5AB00:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5AC00:1)
CF = INT_OR(unique_100:1, unique_400:1)
unique_5AD00:1 = INT_EQUAL(unique_BFA00:1, 0x1:1)
unique_5AE00:8 = INT_LEFT(R9, 0x1:4)
unique_5AF00:1 = INT_SLESS(unique_5AE00:8, 0x0:8)
unique_5B000:1 = INT_XOR(CF, unique_5AF00:1)
unique_0:1 = COPY(unique_5AD00:1)
unique_100:1 = INT_MULT(unique_0:1, unique_5B000:1)
unique_200:1 = BOOL_NEGATE(unique_5AD00:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, OF)
OF = INT_OR(unique_100:1, unique_400:1)
```

### `0x1400052A1` `ROR RAX,CL`

```text
unique_BFA00:1 = INT_AND(CL, 0x3F:1)
unique_BFB00:8 = INT_RIGHT(RAX, unique_BFA00:1)
unique_BFC00:1 = INT_SUB(0x40:1, unique_BFA00:1)
unique_BFD00:8 = INT_LEFT(RAX, unique_BFC00:1)
RAX = INT_OR(unique_BFB00:8, unique_BFD00:8)
unique_5AB00:1 = INT_EQUAL(unique_BFA00:1, 0x0:1)
unique_5AC00:1 = INT_SLESS(RAX, 0x0:8)
unique_0:1 = COPY(unique_5AB00:1)
unique_100:1 = INT_MULT(unique_0:1, CF)
unique_200:1 = BOOL_NEGATE(unique_5AB00:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5AC00:1)
CF = INT_OR(unique_100:1, unique_400:1)
unique_5AD00:1 = INT_EQUAL(unique_BFA00:1, 0x1:1)
unique_5AE00:8 = INT_LEFT(RAX, 0x1:4)
unique_5AF00:1 = INT_SLESS(unique_5AE00:8, 0x0:8)
unique_5B000:1 = INT_XOR(CF, unique_5AF00:1)
unique_0:1 = COPY(unique_5AD00:1)
unique_100:1 = INT_MULT(unique_0:1, unique_5B000:1)
unique_200:1 = BOOL_NEGATE(unique_5AD00:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, OF)
OF = INT_OR(unique_100:1, unique_400:1)
```

### `0x1400052A4` `CMP R9,R15`

```text
unique_7A900:8 = COPY(R15)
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

### `0x1400052A7` `JNZ 0x1400052ae`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x1400052AE]:8, unique_24F00:1)
```

### `0x1400052A9` `CMP RAX,RBP`

```text
unique_7A900:8 = COPY(RBP)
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

### `0x1400052AC` `JZ 0x14000525f`

```text
CBRANCH(ram[0x14000525F]:8, ZF)
```

### `0x1400052AE` `MOV R15,R9`

```text
R15 = COPY(R9)
```

### `0x1400052B1` `MOV RDI,R9`

```text
RDI = COPY(R9)
```

### `0x1400052B4` `MOV RBP,RAX`

```text
RBP = COPY(RAX)
```

### `0x1400052B7` `MOV RBX,RAX`

```text
RBX = COPY(RAX)
```

### `0x1400052BA` `JMP 0x14000525f`

```text
BRANCH(ram[0x14000525F]:8)
```

### `0x1400052BC` `CMP RDI,-0x1`

```text
unique_78E00:8 = COPY(RDI)
CF = INT_LESS(unique_78E00:8, 0xFFFFFFFFFFFFFFFF:8)
OF = INT_SBORROW(unique_78E00:8, 0xFFFFFFFFFFFFFFFF:8)
unique_79000:8 = INT_SUB(unique_78E00:8, 0xFFFFFFFFFFFFFFFF:8)
SF = INT_SLESS(unique_79000:8, 0x0:8)
ZF = INT_EQUAL(unique_79000:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79000:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400052C0` `JZ 0x1400052d1`

```text
CBRANCH(ram[0x1400052D1]:8, ZF)
```

### `0x1400052C2` `MOV RCX,RDI`

```text
RCX = COPY(RDI)
```

### `0x1400052C5` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400052CA:8)
CALL(ram[0x140002C00]:8)
```

### `0x1400052CA` `MOV R8,qword ptr [0x1400197e0]`

```text
R8 = COPY(ram[0x1400197E0]:8)
```

### `0x1400052D1` `MOV RAX,qword ptr [RSI]`

```text
unique_23E00:8 = LOAD(ram, RSI)
RAX = COPY(unique_23E00:8)
```

### `0x1400052D4` `MOV RCX,qword ptr [RAX]`

```text
unique_23E00:8 = LOAD(ram, RAX)
RCX = COPY(unique_23E00:8)
```

### `0x1400052D7` `MOV qword ptr [RCX],R8`

```text
unique_D500:8 = COPY(R8)
STORE(ram, RCX, unique_D500:8)
```

### `0x1400052DA` `MOV RAX,qword ptr [RSI]`

```text
unique_23E00:8 = LOAD(ram, RSI)
RAX = COPY(unique_23E00:8)
```

### `0x1400052DD` `MOV RCX,qword ptr [RAX]`

```text
unique_23E00:8 = LOAD(ram, RAX)
RCX = COPY(unique_23E00:8)
```

### `0x1400052E0` `MOV qword ptr [RCX + 0x8],R8`

```text
unique_8F00:8 = INT_ADD(RCX, 0x8:8)
unique_D500:8 = COPY(R8)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x1400052E4` `MOV RAX,qword ptr [RSI]`

```text
unique_23E00:8 = LOAD(ram, RSI)
RAX = COPY(unique_23E00:8)
```

### `0x1400052E7` `MOV RCX,qword ptr [RAX]`

```text
unique_23E00:8 = LOAD(ram, RAX)
RCX = COPY(unique_23E00:8)
```

### `0x1400052EA` `MOV qword ptr [RCX + 0x10],R8`

```text
unique_8F00:8 = INT_ADD(RCX, 0x10:8)
unique_D500:8 = COPY(R8)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x1400052EE` `XOR EAX,EAX`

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

### `0x1400052F0` `MOV RBX,qword ptr [RSP + 0x40]`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x1400052F5` `MOV RBP,qword ptr [RSP + 0x48]`

```text
unique_9D00:8 = INT_ADD(0x48:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBP = COPY(unique_23E00:8)
```

### `0x1400052FA` `MOV RSI,qword ptr [RSP + 0x50]`

```text
unique_9D00:8 = INT_ADD(0x50:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RSI = COPY(unique_23E00:8)
```

### `0x1400052FF` `ADD RSP,0x20`

```text
CF = INT_CARRY(RSP, 0x20:8)
OF = INT_SCARRY(RSP, 0x20:8)
RSP = INT_ADD(RSP, 0x20:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005303` `POP R15`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R15 = COPY(unique_A7200:8)
```

### `0x140005305` `POP R14`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R14 = COPY(unique_A7200:8)
```

### `0x140005307` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x140005308` `RET`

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
| Parameter `this` | `PdbSignaturePointer_33` |

## Decompiled C

```c
#include "functions/FUN_1400051F4/FUN_1400051F4.h"
#include "types/builtins.h"
#include "functions/FUN_140002C00/FUN_140002C00.h"
#include "functions/FUN_14000D730/FUN_14000D730.h"
#include "globals/data/_global/default.h"


/* WARNING: Function: dispatch_icall replaced with injection: guard_dispatch_icall */

int4 __thiscall _lambda_f03950bc5685219e0bcd2087efbe011e::operator_(::_execute_onexit_table::__l2::_lambda_f03950bc5685219e0bcd2087efbe011e* this_)

{
  int4 iVar1;
  uint8 *puVar2;
  uint1 uVar3;
  int1 iVar4;
  uint4 uVar5;
  uint8 *puVar6;
  uint8 *puVar7;
  uint8 uVar8;
  uint8 *puVar9;
  PdbFunctionType_4196** ppPVar10;
  uint8 uVar11;
  uint8 *puVar12;
  uint8 *puVar13;
  _onexit_table_t* p_Var14;
  uint8 uVar15;

  uVar15 = recode_global___security_cookie;
  p_Var14 = *this_->table;
  if (p_Var14 == 0) {
    iVar1 = -1;
  }
  else {
    uVar8 = recode_global___security_cookie ^ reinterpret_cast<uint8>(p_Var14->_first);
    uVar3 = (uint1)recode_global___security_cookie & 0x3f;
    puVar9 = (uint8 *)(uVar8 >> uVar3 | uVar8 << 0x40 - uVar3);
    uVar8 = recode_global___security_cookie ^ reinterpret_cast<uint8>(p_Var14->_last);
    puVar6 = (uint8 *)(uVar8 >> uVar3 | uVar8 << 0x40 - uVar3);
    if ((int8)puVar9 - 1U < 0xfffffffffffffffe) {
      uVar5 = (uint4)recode_global___security_cookie & 0x3f;
      puVar7 = puVar6;
      ppPVar10 = (PdbFunctionType_4196**)recode_global___security_cookie;
      puVar13 = puVar9;
      while (puVar6 = puVar6 + -1, puVar9 <= puVar6) {
        if (*puVar6 != uVar15) {
          uVar8 = *puVar6 ^ reinterpret_cast<uint8>(ppPVar10);
          *puVar6 = uVar15;
          (*::re::unverified_call_target
                      (reinterpret_cast<void (*)(void)>
                                 ((code *)(uVar8 >> (int1)uVar5 | uVar8 << 0x40 - (int1)uVar5))))();
          uVar5 = (uint4)recode_global___security_cookie & 0x3f;
          uVar11 = recode_global___security_cookie ^ reinterpret_cast<uint8>((*this_->table)->_first);
          uVar8 = recode_global___security_cookie ^ reinterpret_cast<uint8>((*this_->table)->_last);
          iVar4 = (int1)uVar5;
          puVar12 = (uint8 *)(uVar11 >> iVar4 | uVar11 << 0x40 - iVar4);
          puVar2 = (uint8 *)(uVar8 >> iVar4 | uVar8 << 0x40 - iVar4);
          ppPVar10 = (PdbFunctionType_4196**)recode_global___security_cookie;
          if ((puVar12 != puVar13) || (puVar2 != puVar7)) {
            puVar6 = puVar2;
            puVar7 = puVar2;
            puVar9 = puVar12;
            puVar13 = puVar12;
          }
        }
      }
      if (puVar9 != (uint8 *)0xffffffffffffffff) {
        _free_base(puVar9);
        ppPVar10 = (PdbFunctionType_4196**)recode_global___security_cookie;
      }
      (*this_->table)->_first = ppPVar10;
      (*this_->table)->_last = ppPVar10;
      (*this_->table)->_end = ppPVar10;
    }
    iVar1 = 0;
  }
  return iVar1;
}
```
