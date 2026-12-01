# Function `crt::seh_guarded_call_void::operator_lambda_842d9ff0dc9ef11c61343bbaebe7f885_lambda_c5860995281e5c4ce005b3de8f5874ee___lambda_d90129c13df834fdcbf8d2b88dafcf2d__` at `0x14000BCBC`

## Function information

- **Entry address:** `0x14000BCBC`
- **Name:** `crt::seh_guarded_call_void::operator_lambda_842d9ff0dc9ef11c61343bbaebe7f885_lambda_c5860995281e5c4ce005b3de8f5874ee___lambda_d90129c13df834fdcbf8d2b88dafcf2d__`
- **Namespace:** `crt::seh_guarded_call_void`
- **Signature:** `void_t operator_lambda_842d9ff0dc9ef11c61343bbaebe7f885_lambda_c5860995281e5c4ce005b3de8f5874ee___lambda_d90129c13df834fdcbf8d2b88dafcf2d__(::undefined8 param_1, undefined8* param_2, undefined8* param_3, undefined8* param_4)`
- **Body ranges:** `0x14000BCBC-0x14000BD57`
- **Body address count:** `156`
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

- [_lock_file.md](_lock_file.md) — `_lock_file` at `0x14000BBD4`
- [_unlock_file.md](_unlock_file.md) — `_unlock_file` at `0x14000BBE0`
- [_fflush_nolock.md](_fflush_nolock.md) — `_fflush_nolock` at `0x14000BF28`

### Calling functions

- [crt__seh_guarded_call_void__operator_lambda_886d6c58226a84441f68b9f2b8217b83_lambda_ab61a845afdef5b7c387490eaf3616ee___l__502652DA6186CC96.md](crt__seh_guarded_call_void__operator_lambda_886d6c58226a84441f68b9f2b8217b83_lambda_ab61a845afdef5b7c387490eaf3616ee___l__502652DA6186CC96.md) — `crt::seh_guarded_call_void::operator_lambda_886d6c58226a84441f68b9f2b8217b83_lambda_ab61a845afdef5b7c387490eaf3616ee___lambda_f7f22ab5edc0698d5f6905b0d3f44752__` at `0x14000BD58`

</details>

## Low p-code

- **Original instructions:** `56`
- **P-code instructions (operations):** `275`

<details>
<summary>Expand low p-code</summary>

### `0x14000BCBC` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000BCC1` `MOV qword ptr [RSP + 0x20],R9`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(R9)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000BCC6` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000BCC7` `SUB RSP,0x20`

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

### `0x14000BCCB` `MOV RDI,R9`

```text
RDI = COPY(R9)
```

### `0x14000BCCE` `MOV RBX,R8`

```text
RBX = COPY(R8)
```

### `0x14000BCD1` `MOV RCX,qword ptr [RDX]`

```text
unique_23E00:8 = LOAD(ram, RDX)
RCX = COPY(unique_23E00:8)
```

### `0x14000BCD4` `CALL 0x14000bbd4`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000BCD9:8)
CALL(ram[0x14000BBD4]:8)
```

### `0x14000BCD9` `NOP`

```text
<instruction has no p-code operations>
```

### `0x14000BCDA` `MOV RDX,qword ptr [RBX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RDX = COPY(unique_23E00:8)
```

### `0x14000BCDE` `MOV RAX,qword ptr [RBX]`

```text
unique_23E00:8 = LOAD(ram, RBX)
RAX = COPY(unique_23E00:8)
```

### `0x14000BCE1` `MOV RCX,qword ptr [RAX]`

```text
unique_23E00:8 = LOAD(ram, RAX)
RCX = COPY(unique_23E00:8)
```

### `0x14000BCE4` `TEST RCX,RCX`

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

### `0x14000BCE7` `JZ 0x14000bd45`

```text
CBRANCH(ram[0x14000BD45]:8, ZF)
```

### `0x14000BCE9` `MOV ECX,dword ptr [RCX + 0x14]`

```text
unique_8F00:8 = INT_ADD(RCX, 0x14:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x14000BCEC` `NOP`

```text
<instruction has no p-code operations>
```

### `0x14000BCED` `MOV EAX,ECX`

```text
EAX = COPY(ECX)
RAX = INT_ZEXT(EAX)
```

### `0x14000BCEF` `SHR EAX,0xd`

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

### `0x14000BCF2` `TEST AL,0x1`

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

### `0x14000BCF4` `JZ 0x14000bd45`

```text
CBRANCH(ram[0x14000BD45]:8, ZF)
```

### `0x14000BCF6` `MOV EAX,ECX`

```text
EAX = COPY(ECX)
RAX = INT_ZEXT(EAX)
```

### `0x14000BCF8` `AND AL,0x3`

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

### `0x14000BCFA` `CMP AL,0x2`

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

### `0x14000BCFC` `JNZ 0x14000bd03`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000BD03]:8, unique_24F00:1)
```

### `0x14000BCFE` `TEST CL,0xc0`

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

### `0x14000BD01` `JNZ 0x14000bd0d`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000BD0D]:8, unique_24F00:1)
```

### `0x14000BD03` `BT ECX,0xb`

```text
unique_6AA00:4 = INT_AND(0xB:4, 0x1F:4)
unique_6AB00:4 = INT_RIGHT(ECX, unique_6AA00:4)
unique_6AC00:4 = INT_AND(unique_6AB00:4, 0x1:4)
CF = INT_NOTEQUAL(unique_6AC00:4, 0x0:4)
```

### `0x14000BD07` `JC 0x14000bd0d`

```text
CBRANCH(ram[0x14000BD0D]:8, CF)
```

### `0x14000BD09` `INC dword ptr [RDX]`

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

### `0x14000BD0B` `JMP 0x14000bd45`

```text
BRANCH(ram[0x14000BD45]:8)
```

### `0x14000BD0D` `MOV RAX,qword ptr [RBX + 0x10]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x10:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000BD11` `CMP byte ptr [RAX],0x0`

```text
unique_23B00:1 = LOAD(ram, RAX)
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

### `0x14000BD14` `JNZ 0x14000bd26`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000BD26]:8, unique_24F00:1)
```

### `0x14000BD16` `MOV RAX,qword ptr [RBX]`

```text
unique_23E00:8 = LOAD(ram, RBX)
RAX = COPY(unique_23E00:8)
```

### `0x14000BD19` `MOV RCX,qword ptr [RAX]`

```text
unique_23E00:8 = LOAD(ram, RAX)
RCX = COPY(unique_23E00:8)
```

### `0x14000BD1C` `MOV EAX,dword ptr [RCX + 0x14]`

```text
unique_8F00:8 = INT_ADD(RCX, 0x14:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000BD1F` `NOP`

```text
<instruction has no p-code operations>
```

### `0x14000BD20` `SHR EAX,0x1`

```text
unique_CE300:4 = INT_AND(EAX, 0x1:4)
CF = INT_NOTEQUAL(unique_CE300:4, 0x0:4)
OF = INT_SLESS(EAX, 0x0:4)
EAX = INT_RIGHT(EAX, 0x1:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000BD22` `TEST AL,0x1`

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

### `0x14000BD24` `JZ 0x14000bd45`

```text
CBRANCH(ram[0x14000BD45]:8, ZF)
```

### `0x14000BD26` `MOV RCX,qword ptr [RBX]`

```text
unique_23E00:8 = LOAD(ram, RBX)
RCX = COPY(unique_23E00:8)
```

### `0x14000BD29` `MOV RCX,qword ptr [RCX]`

```text
unique_23E00:8 = LOAD(ram, RCX)
RCX = COPY(unique_23E00:8)
```

### `0x14000BD2C` `CALL 0x14000bf28`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000BD31:8)
CALL(ram[0x14000BF28]:8)
```

### `0x14000BD31` `CMP EAX,-0x1`

```text
unique_78B00:4 = COPY(EAX)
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

### `0x14000BD34` `JZ 0x14000bd3e`

```text
CBRANCH(ram[0x14000BD3E]:8, ZF)
```

### `0x14000BD36` `MOV RAX,qword ptr [RBX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000BD3A` `INC dword ptr [RAX]`

```text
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
```

### `0x14000BD3C` `JMP 0x14000bd45`

```text
BRANCH(ram[0x14000BD45]:8)
```

### `0x14000BD3E` `MOV RAX,qword ptr [RBX + 0x18]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x18:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000BD42` `OR dword ptr [RAX],0xffffffff`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D400:4 = LOAD(ram, RAX)
unique_D400:4 = INT_OR(unique_D400:4, 0xFFFFFFFF:4)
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
```

### `0x14000BD45` `MOV RCX,qword ptr [RDI]`

```text
unique_23E00:8 = LOAD(ram, RDI)
RCX = COPY(unique_23E00:8)
```

### `0x14000BD48` `CALL 0x14000bbe0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000BD4D:8)
CALL(ram[0x14000BBE0]:8)
```

### `0x14000BD4D` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x14000BD52` `ADD RSP,0x20`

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

### `0x14000BD56` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x14000BD57` `RET`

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
#include "functions/FUN_14000BCBC/FUN_14000BCBC.h"
#include "types/builtins.h"
#include "functions/FUN_14000BBD4/FUN_14000BBD4.h"
#include "functions/FUN_14000BBE0/FUN_14000BBE0.h"
#include "functions/FUN_14000BF28/FUN_14000BF28.h"

namespace crt {
namespace seh_guarded_call_void {

void_t operator_lambda_842d9ff0dc9ef11c61343bbaebe7f885_lambda_c5860995281e5c4ce005b3de8f5874ee___lambda_d90129c13df834fdcbf8d2b88dafcf2d__(::undefined8 param_1, undefined8 *param_2, undefined8 *param_3, undefined8 *param_4)

{
  int4 iVar1;
  uint4 uVar2;

  _lock_file((_iobuf*)*param_2);
  if ((*(int8 *)*param_3 != 0) &&
     (uVar2 = *(uint4 *)(*(int8 *)*param_3 + 0x14), (uVar2 >> 0xd & 1) != 0)) {
    if (((((uint1)uVar2 & 3) == 2) && ((uVar2 & 0xc0) != 0)) || ((uVar2 >> 0xb & 1) != 0)) {
      if ((*(char *)param_3[2] != '\0') || ((*(uint4 *)(*(int8 *)*param_3 + 0x14) >> 1 & 1) != 0)) {
        iVar1 = _fflush_nolock(*(_iobuf* *)*param_3);
        if (iVar1 == -1) {
          *(undefined4 *)param_3[3] = 0xffffffff;
        }
        else {
          *(int4 *)param_3[1] = *(int4 *)param_3[1] + 1;
        }
      }
    }
    else {
      *(int4 *)param_3[1] = *(int4 *)param_3[1] + 1;
    }
  }
  _unlock_file((_iobuf*)*param_4);
  return;
}
} // namespace seh_guarded_call_void
} // namespace crt
```
