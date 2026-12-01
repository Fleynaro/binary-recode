# Function `crt::seh_guarded_call_void::operator_lambda_886d6c58226a84441f68b9f2b8217b83_lambda_ab61a845afdef5b7c387490eaf3616ee___lambda_f7f22ab5edc0698d5f6905b0d3f44752__` at `0x14000BD58`

## Function information

- **Entry address:** `0x14000BD58`
- **Name:** `crt::seh_guarded_call_void::operator_lambda_886d6c58226a84441f68b9f2b8217b83_lambda_ab61a845afdef5b7c387490eaf3616ee___lambda_f7f22ab5edc0698d5f6905b0d3f44752__`
- **Namespace:** `crt::seh_guarded_call_void`
- **Signature:** `void_t __thiscall operator_lambda_886d6c58226a84441f68b9f2b8217b83_lambda_ab61a845afdef5b7c387490eaf3616ee___lambda_f7f22ab5edc0698d5f6905b0d3f44752__(::crt::seh_guarded_call_void_* this, ::acrt::lock_and_call::__l2::_lambda_886d6c58226a84441f68b9f2b8217b83* param_1, ::common::flush_all::__l2::_lambda_ab61a845afdef5b7c387490eaf3616ee* param_2, ::acrt::lock_and_call::__l2::_lambda_f7f22ab5edc0698d5f6905b0d3f44752* param_3)`
- **Body ranges:** `0x14000BD58-0x14000BE38`
- **Body address count:** `225`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__thiscall`

## Call relationships

- **Called functions:** `3`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [acrt__lock.md](acrt__lock.md) — `lock` at `0x140003B74`
- [acrt__unlock.md](acrt__unlock.md) — `unlock` at `0x140003B90`
- [crt__seh_guarded_call_void__operator_lambda_842d9ff0dc9ef11c61343bbaebe7f885_lambda_c5860995281e5c4ce005b3de8f5874ee___l__1B162F63AC84C615.md](crt__seh_guarded_call_void__operator_lambda_842d9ff0dc9ef11c61343bbaebe7f885_lambda_c5860995281e5c4ce005b3de8f5874ee___l__1B162F63AC84C615.md) — `crt::seh_guarded_call_void::operator_lambda_842d9ff0dc9ef11c61343bbaebe7f885_lambda_c5860995281e5c4ce005b3de8f5874ee___lambda_d90129c13df834fdcbf8d2b88dafcf2d__` at `0x14000BCBC`

### Calling functions

- [common__flush_all.md](common__flush_all.md) — `common::flush_all_` at `0x14000BE3C`

</details>

## Low p-code

- **Original instructions:** `64`
- **P-code instructions (operations):** `264`

<details>
<summary>Expand low p-code</summary>

### `0x14000BD58` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000BD5D` `MOV qword ptr [RSP + 0x20],R9`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(R9)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000BD62` `PUSH RSI`

```text
unique_4F900:8 = COPY(RSI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000BD63` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000BD64` `PUSH R14`

```text
unique_4F900:8 = COPY(R14)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000BD66` `SUB RSP,0x60`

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

### `0x14000BD6A` `MOV RDI,R9`

```text
RDI = COPY(R9)
```

### `0x14000BD6D` `MOV RSI,R8`

```text
RSI = COPY(R8)
```

### `0x14000BD70` `MOV ECX,dword ptr [RDX]`

```text
unique_23D00:4 = LOAD(ram, RDX)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x14000BD72` `CALL 0x140003b74`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000BD77:8)
CALL(ram[0x140003B74]:8)
```

### `0x14000BD77` `NOP`

```text
<instruction has no p-code operations>
```

### `0x14000BD78` `MOV RBX,qword ptr [0x14001a5c0]`

```text
RBX = COPY(ram[0x14001A5C0]:8)
```

### `0x14000BD7F` `MOVSXD RAX,dword ptr [0x14001a5b8]`

```text
RAX = INT_SEXT(ram[0x14001A5B8]:4)
```

### `0x14000BD86` `LEA R14,[RBX + RAX*0x8]`

```text
unique_9300:8 = INT_MULT(RAX, 0x8:8)
unique_9500:8 = INT_ADD(RBX, unique_9300:8)
R14 = COPY(unique_9500:8)
```

### `0x14000BD8A` `MOV qword ptr [RSP + 0x38],RBX`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000BD8F` `CMP RBX,R14`

```text
unique_7A900:8 = COPY(R14)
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

### `0x14000BD92` `JZ 0x14000be21`

```text
CBRANCH(ram[0x14000BE21]:8, ZF)
```

### `0x14000BD98` `MOV RCX,qword ptr [RBX]`

```text
unique_23E00:8 = LOAD(ram, RBX)
RCX = COPY(unique_23E00:8)
```

### `0x14000BD9B` `MOV qword ptr [RSP + 0x20],RCX`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000BDA0` `MOV RDX,qword ptr [RSI]`

```text
unique_23E00:8 = LOAD(ram, RSI)
RDX = COPY(unique_23E00:8)
```

### `0x14000BDA3` `TEST RCX,RCX`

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

### `0x14000BDA6` `JZ 0x14000bdca`

```text
CBRANCH(ram[0x14000BDCA]:8, ZF)
```

### `0x14000BDA8` `MOV ECX,dword ptr [RCX + 0x14]`

```text
unique_8F00:8 = INT_ADD(RCX, 0x14:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x14000BDAB` `NOP`

```text
<instruction has no p-code operations>
```

### `0x14000BDAC` `MOV EAX,ECX`

```text
EAX = COPY(ECX)
RAX = INT_ZEXT(EAX)
```

### `0x14000BDAE` `SHR EAX,0xd`

```text
unique_CEC00:4 = INT_AND(0xD:4, 0x1F:4)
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

### `0x14000BDB1` `TEST AL,0x1`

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

### `0x14000BDB3` `JZ 0x14000bdca`

```text
CBRANCH(ram[0x14000BDCA]:8, ZF)
```

### `0x14000BDB5` `MOV EAX,ECX`

```text
EAX = COPY(ECX)
RAX = INT_ZEXT(EAX)
```

### `0x14000BDB7` `AND AL,0x3`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
AL = INT_AND(AL, 0x3:1)
SF = INT_SLESS(AL, 0x0:1)
ZF = INT_EQUAL(AL, 0x0:1)
unique_58300:1 = INT_AND(AL, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000BDB9` `CMP AL,0x2`

```text
CF = INT_LESS(AL, 0x2:1)
OF = INT_SBORROW(AL, 0x2:1)
unique_77500:1 = INT_SUB(AL, 0x2:1)
SF = INT_SLESS(unique_77500:1, 0x0:1)
ZF = INT_EQUAL(unique_77500:1, 0x0:1)
unique_58300:1 = INT_AND(unique_77500:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000BDBB` `JNZ 0x14000bdc2`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000BDC2]:8, unique_24F00:1)
```

### `0x14000BDBD` `TEST CL,0xc0`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D2700:1 = INT_AND(CL, 0xC0:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000BDC0` `JNZ 0x14000bdd0`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000BDD0]:8, unique_24F00:1)
```

### `0x14000BDC2` `BT ECX,0xb`

```text
unique_6AA00:4 = INT_AND(0xB:4, 0x1F:4)
unique_6AB00:4 = INT_RIGHT(ECX, unique_6AA00:4)
unique_6AC00:4 = INT_AND(unique_6AB00:4, 0x1:4)
CF = INT_NOTEQUAL(unique_6AC00:4, 0x0:4)
```

### `0x14000BDC6` `JC 0x14000bdd0`

```text
CBRANCH(ram[0x14000BDD0]:8, CF)
```

### `0x14000BDC8` `INC dword ptr [RDX]`

```text
unique_D400:4 = LOAD(ram, RDX)
OF = INT_SCARRY(unique_D400:4, 0x1:4)
unique_D400:4 = LOAD(ram, RDX)
unique_D400:4 = INT_ADD(unique_D400:4, 0x1:4)
STORE(ram, RDX, unique_D400:4)
unique_D400:4 = LOAD(ram, RDX)
SF = INT_SLESS(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, RDX)
ZF = INT_EQUAL(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, RDX)
unique_58300:4 = INT_AND(unique_D400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000BDCA` `ADD RBX,0x8`

```text
CF = INT_CARRY(RBX, 0x8:8)
OF = INT_SCARRY(RBX, 0x8:8)
RBX = INT_ADD(RBX, 0x8:8)
SF = INT_SLESS(RBX, 0x0:8)
ZF = INT_EQUAL(RBX, 0x0:8)
unique_58300:8 = INT_AND(RBX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000BDCE` `JMP 0x14000bd8a`

```text
BRANCH(ram[0x14000BD8A]:8)
```

### `0x14000BDD0` `MOV RDX,qword ptr [RSI + 0x10]`

```text
unique_8F00:8 = INT_ADD(RSI, 0x10:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RDX = COPY(unique_23E00:8)
```

### `0x14000BDD4` `MOV RCX,qword ptr [RSI + 0x8]`

```text
unique_8F00:8 = INT_ADD(RSI, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000BDD8` `MOV RAX,qword ptr [RSI]`

```text
unique_23E00:8 = LOAD(ram, RSI)
RAX = COPY(unique_23E00:8)
```

### `0x14000BDDB` `LEA R8,[RSP + 0x20]`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
R8 = COPY(unique_9D00:8)
```

### `0x14000BDE0` `MOV qword ptr [RSP + 0x40],R8`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_D500:8 = COPY(R8)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000BDE5` `MOV qword ptr [RSP + 0x48],RAX`

```text
unique_9D00:8 = INT_ADD(0x48:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000BDEA` `MOV qword ptr [RSP + 0x50],RCX`

```text
unique_9D00:8 = INT_ADD(0x50:8, RSP)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000BDEF` `MOV qword ptr [RSP + 0x58],RDX`

```text
unique_9D00:8 = INT_ADD(0x58:8, RSP)
unique_D500:8 = COPY(RDX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000BDF4` `MOV RAX,qword ptr [RSP + 0x20]`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000BDF9` `MOV qword ptr [RSP + 0x28],RAX`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000BDFE` `MOV qword ptr [RSP + 0x30],RAX`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000BE03` `LEA R9,[RSP + 0x28]`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
R9 = COPY(unique_9D00:8)
```

### `0x14000BE08` `LEA R8,[RSP + 0x40]`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
R8 = COPY(unique_9D00:8)
```

### `0x14000BE0D` `LEA RDX,[RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
RDX = COPY(unique_9D00:8)
```

### `0x14000BE12` `LEA RCX,[RSP + 0x88]`

```text
unique_A600:8 = INT_ADD(0x88:8, RSP)
RCX = COPY(unique_A600:8)
```

### `0x14000BE1A` `CALL 0x14000bcbc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000BE1F:8)
CALL(ram[0x14000BCBC]:8)
```

### `0x14000BE1F` `JMP 0x14000bdca`

```text
BRANCH(ram[0x14000BDCA]:8)
```

### `0x14000BE21` `MOV ECX,dword ptr [RDI]`

```text
unique_23D00:4 = LOAD(ram, RDI)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x14000BE23` `CALL 0x140003b90`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000BE28:8)
CALL(ram[0x140003B90]:8)
```

### `0x14000BE28` `MOV RBX,qword ptr [RSP + 0x80]`

```text
unique_A600:8 = INT_ADD(0x80:8, RSP)
unique_23E00:8 = LOAD(ram, unique_A600:8)
RBX = COPY(unique_23E00:8)
```

### `0x14000BE30` `ADD RSP,0x60`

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

### `0x14000BE34` `POP R14`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R14 = COPY(unique_A7200:8)
```

### `0x14000BE36` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x14000BE37` `POP RSI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RSI = COPY(unique_A7200:8)
```

### `0x14000BE38` `RET`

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
| Parameter `param_1` | `PdbSignaturePointer_45` |
| Parameter `param_2` | `PdbSignaturePointer_46` |
| Parameter `param_3` | `PdbSignaturePointer_47` |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_14000BD58/FUN_14000BD58.h"
#include "types/builtins.h"
#include "types/pdb/crt/crt.h"
#include "functions/FUN_140003B74/FUN_140003B74.h"
#include "functions/FUN_140003B90/FUN_140003B90.h"
#include "functions/FUN_14000BCBC/FUN_14000BCBC.h"
#include "globals/data/_global/default.h"


void_t __thiscall crt::seh_guarded_call_void::operator_lambda_886d6c58226a84441f68b9f2b8217b83_lambda_ab61a845afdef5b7c387490eaf3616ee___lambda_f7f22ab5edc0698d5f6905b0d3f44752__(::crt::seh_guarded_call_void_* this_, ::acrt::lock_and_call::__l2::_lambda_886d6c58226a84441f68b9f2b8217b83* param_1, ::common::flush_all::__l2::_lambda_ab61a845afdef5b7c387490eaf3616ee* param_2, ::acrt::lock_and_call::__l2::_lambda_f7f22ab5edc0698d5f6905b0d3f44752* param_3)

{
  crt::stdio_stream_data** ppcVar1;
  crt::stdio_stream_data** ppcVar2;
  uint4 uVar3;
  undefined1 local_res10 [16];
  acrt::lock_and_call::__l2::_lambda_f7f22ab5edc0698d5f6905b0d3f44752* local_res20;
  crt::stdio_stream_data* local_58;
  crt::stdio_stream_data* local_50;
  crt::stdio_stream_data* local_48;
  crt::stdio_stream_data** local_40;
  crt::stdio_stream_data* *local_38;
  int4* local_30;
  bool* local_28;
  int4* local_20;

  local_res20 = param_3;
  acrt::lock(param_1->lock_id);
  ppcVar2 = __piob + _nstream;
  for (ppcVar1 = __piob; local_40 = ppcVar1, ppcVar1 != ppcVar2; ppcVar1 = ppcVar1 + 1) {
    local_58 = *ppcVar1;
    if ((local_58 != 0) && (uVar3 = local_58->_flags, (uVar3 >> 0xd & 1) != 0)) {
      if (((((uint1)uVar3 & 3) == 2) && ((uVar3 & 0xc0) != 0)) || ((uVar3 >> 0xb & 1) != 0)) {
        local_20 = param_2->error;
        local_28 = param_2->flush_read_mode_streams;
        local_30 = param_2->count;
        local_38 = &local_58;
        local_50 = local_58;
        local_48 = local_58;
        crt::seh_guarded_call_void::operator_lambda_842d9ff0dc9ef11c61343bbaebe7f885_lambda_c5860995281e5c4ce005b3de8f5874ee___lambda_d90129c13df834fdcbf8d2b88dafcf2d__
                  (reinterpret_cast<undefined8>(local_res10),
                   static_cast<undefined8 *>(static_cast<void *>(&local_48)),
                   static_cast<undefined8 *>(static_cast<void *>(&local_38)),
                   static_cast<undefined8 *>(static_cast<void *>(&local_50)));
      }
      else {
        *param_2->count = *param_2->count + 1;
      }
    }
  }
  acrt::unlock(param_3->lock_id);
  return;
}
```
