# Function `common::exit_` at `0x140003290`

## Function information

- **Entry address:** `0x140003290`
- **Name:** `common::exit_`
- **Namespace:** `common`
- **Signature:** `void_t __cdecl exit_(int4 param_1, ::crt::exit_cleanup_mode param_2, ::crt::exit_return_mode param_3)`
- **Body ranges:** `0x140003290-0x140003371`
- **Body address count:** `226`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `5`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [crt__seh_guarded_call_void__operator_lambda_d80eeec6fff315bfe5c115232f3240e3_lambda_6e4b09c48022b2350581041d5f6b0c4c___l__674983331B1D8E86.md](crt__seh_guarded_call_void__operator_lambda_d80eeec6fff315bfe5c115232f3240e3_lambda_6e4b09c48022b2350581041d5f6b0c4c___l__674983331B1D8E86.md) — `crt::seh_guarded_call_void::operator_lambda_d80eeec6fff315bfe5c115232f3240e3_lambda_6e4b09c48022b2350581041d5f6b0c4c___lambda_2358e3775559c9db80273638284d5e45__` at `0x140003198`
- [exit_or_terminate_process.md](exit_or_terminate_process.md) — `exit_or_terminate_process` at `0x140003374`
- [try_cor_exit_process.md](try_cor_exit_process.md) — `try_cor_exit_process` at `0x1400033A4`
- [acrt__app_verifier_enabled.md](acrt__app_verifier_enabled.md) — `app_verifier_enabled` at `0x140005370`
- [acrt__get_process_end_policy.md](acrt__get_process_end_policy.md) — `get_process_end_policy_` at `0x1400053A4`

### Calling functions

- [_exit.md](_exit.md) — `_exit` at `0x140003408`

</details>

## Low p-code

- **Original instructions:** `64`
- **P-code instructions (operations):** `273`

<details>
<summary>Expand low p-code</summary>

### `0x140003290` `MOV dword ptr [RSP + 0x18],R8D`

```text
unique_9D00:8 = INT_ADD(0x18:8, RSP)
unique_D400:4 = COPY(R8D)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140003295` `MOV dword ptr [RSP + 0x10],EDX`

```text
unique_9D00:8 = INT_ADD(0x10:8, RSP)
unique_D400:4 = COPY(EDX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140003299` `PUSH RBP`

```text
unique_4F900:8 = COPY(RBP)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000329A` `MOV RBP,RSP`

```text
RBP = COPY(RSP)
```

### `0x14000329D` `SUB RSP,0x50`

```text
CF = INT_LESS(RSP, 0x50:8)
OF = INT_SBORROW(RSP, 0x50:8)
RSP = INT_SUB(RSP, 0x50:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400032A1` `MOV qword ptr [RBP + -0x20],-0x2`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFE0:8)
unique_D500:8 = COPY(0xFFFFFFFFFFFFFFFE:8)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x1400032A9` `MOV qword ptr [RSP + 0x60],RBX`

```text
unique_9D00:8 = INT_ADD(0x60:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x1400032AE` `MOV EBX,ECX`

```text
EBX = COPY(ECX)
RBX = INT_ZEXT(EBX)
```

### `0x1400032B0` `TEST R8D,R8D`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3300:4 = INT_AND(R8D, R8D)
SF = INT_SLESS(unique_D3300:4, 0x0:4)
ZF = INT_EQUAL(unique_D3300:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D3300:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400032B3` `JNZ 0x1400032ff`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x1400032FF]:8, unique_24F00:1)
```

### `0x1400032B5` `XOR ECX,ECX`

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

### `0x1400032B7` `CALL qword ptr [0x14000e0a8]`

```text
unique_75000:8 = COPY(ram[0x14000E0A8]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400032BD:8)
CALLIND(unique_75000:8)
```

### `0x1400032BD` `TEST RAX,RAX`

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

### `0x1400032C0` `JZ 0x1400032ff`

```text
CBRANCH(ram[0x1400032FF]:8, ZF)
```

### `0x1400032C2` `MOV ECX,0x5a4d`

```text
RCX = COPY(0x5A4D:8)
```

### `0x1400032C7` `CMP word ptr [RAX],CX`

```text
unique_23C00:2 = LOAD(ram, RAX)
unique_79400:2 = COPY(unique_23C00:2)
CF = INT_LESS(unique_79400:2, CX)
OF = INT_SBORROW(unique_79400:2, CX)
unique_79600:2 = INT_SUB(unique_79400:2, CX)
SF = INT_SLESS(unique_79600:2, 0x0:2)
ZF = INT_EQUAL(unique_79600:2, 0x0:2)
unique_58300:2 = INT_AND(unique_79600:2, 0xFF:2)
unique_58400:1 = POPCOUNT(unique_58300:2)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400032CA` `JNZ 0x1400032ff`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x1400032FF]:8, unique_24F00:1)
```

### `0x1400032CC` `MOVSXD RCX,dword ptr [RAX + 0x3c]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x3C:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RCX = INT_SEXT(unique_23D00:4)
```

### `0x1400032D0` `ADD RCX,RAX`

```text
CF = INT_CARRY(RCX, RAX)
OF = INT_SCARRY(RCX, RAX)
RCX = INT_ADD(RCX, RAX)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400032D3` `CMP dword ptr [RCX],0x4550`

```text
unique_23D00:4 = LOAD(ram, RCX)
unique_78200:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_78200:4, 0x4550:4)
OF = INT_SBORROW(unique_78200:4, 0x4550:4)
unique_78400:4 = INT_SUB(unique_78200:4, 0x4550:4)
SF = INT_SLESS(unique_78400:4, 0x0:4)
ZF = INT_EQUAL(unique_78400:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400032D9` `JNZ 0x1400032ff`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x1400032FF]:8, unique_24F00:1)
```

### `0x1400032DB` `MOV EAX,0x20b`

```text
RAX = COPY(0x20B:8)
```

### `0x1400032E0` `CMP word ptr [RCX + 0x18],AX`

```text
unique_8F00:8 = INT_ADD(RCX, 0x18:8)
unique_23C00:2 = LOAD(ram, unique_8F00:8)
unique_79400:2 = COPY(unique_23C00:2)
CF = INT_LESS(unique_79400:2, AX)
OF = INT_SBORROW(unique_79400:2, AX)
unique_79600:2 = INT_SUB(unique_79400:2, AX)
SF = INT_SLESS(unique_79600:2, 0x0:2)
ZF = INT_EQUAL(unique_79600:2, 0x0:2)
unique_58300:2 = INT_AND(unique_79600:2, 0xFF:2)
unique_58400:1 = POPCOUNT(unique_58300:2)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400032E4` `JNZ 0x1400032ff`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x1400032FF]:8, unique_24F00:1)
```

### `0x1400032E6` `CMP dword ptr [RCX + 0x84],0xe`

```text
unique_9100:8 = INT_ADD(RCX, 0x84:8)
unique_23D00:4 = LOAD(ram, unique_9100:8)
unique_78B00:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_78B00:4, 0xE:4)
OF = INT_SBORROW(unique_78B00:4, 0xE:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0xE:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400032ED` `JBE 0x1400032ff`

```text
unique_25100:1 = BOOL_OR(CF, ZF)
CBRANCH(ram[0x1400032FF]:8, unique_25100:1)
```

### `0x1400032EF` `CMP dword ptr [RCX + 0xf8],0x0`

```text
unique_9100:8 = INT_ADD(RCX, 0xF8:8)
unique_23D00:4 = LOAD(ram, unique_9100:8)
unique_78B00:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_78B00:4, 0x0:4)
OF = INT_SBORROW(unique_78B00:4, 0x0:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x0:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400032F6` `JZ 0x1400032ff`

```text
CBRANCH(ram[0x1400032FF]:8, ZF)
```

### `0x1400032F8` `MOV ECX,EBX`

```text
ECX = COPY(EBX)
RCX = INT_ZEXT(ECX)
```

### `0x1400032FA` `CALL 0x1400033a4`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400032FF:8)
CALL(ram[0x1400033A4]:8)
```

### `0x1400032FF` `MOV byte ptr [RBP + 0x28],0x0`

```text
unique_8F00:8 = INT_ADD(RBP, 0x28:8)
unique_D200:1 = COPY(0x0:1)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x140003303` `LEA RAX,[RBP + 0x18]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x18:8)
RAX = COPY(unique_8F00:8)
```

### `0x140003307` `MOV qword ptr [RBP + -0x18],RAX`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFE8:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000330B` `LEA RAX,[RBP + 0x20]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x20:8)
RAX = COPY(unique_8F00:8)
```

### `0x14000330F` `MOV qword ptr [RBP + -0x10],RAX`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFF0:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140003313` `LEA RAX,[RBP + 0x28]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x28:8)
RAX = COPY(unique_8F00:8)
```

### `0x140003317` `MOV qword ptr [RBP + -0x8],RAX`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFF8:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000331B` `MOV EAX,0x2`

```text
RAX = COPY(0x2:8)
```

### `0x140003320` `MOV dword ptr [RBP + -0x2c],EAX`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFD4:8)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x140003323` `MOV dword ptr [RBP + -0x28],EAX`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFD8:8)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x140003326` `LEA R9,[RBP + -0x2c]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFD4:8)
R9 = COPY(unique_8F00:8)
```

### `0x14000332A` `LEA R8,[RBP + -0x18]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFE8:8)
R8 = COPY(unique_8F00:8)
```

### `0x14000332E` `LEA RDX,[RBP + -0x28]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFD8:8)
RDX = COPY(unique_8F00:8)
```

### `0x140003332` `LEA RCX,[RBP + -0x30]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFD0:8)
RCX = COPY(unique_8F00:8)
```

### `0x140003336` `CALL 0x140003198`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000333B:8)
CALL(ram[0x140003198]:8)
```

### `0x14000333B` `NOP`

```text
<instruction has no p-code operations>
```

### `0x14000333C` `CMP dword ptr [RBP + 0x20],0x0`

```text
unique_8F00:8 = INT_ADD(RBP, 0x20:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
unique_78B00:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_78B00:4, 0x0:4)
OF = INT_SBORROW(unique_78B00:4, 0x0:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x0:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140003340` `JNZ 0x140003360`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140003360]:8, unique_24F00:1)
```

### `0x140003342` `CALL 0x1400053a4`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140003347:8)
CALL(ram[0x1400053A4]:8)
```

### `0x140003347` `CMP EAX,0x1`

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

### `0x14000334A` `JNZ 0x140003350`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140003350]:8, unique_24F00:1)
```

### `0x14000334C` `XOR DL,DL`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
DL = INT_XOR(DL, DL)
SF = INT_SLESS(DL, 0x0:1)
ZF = INT_EQUAL(DL, 0x0:1)
unique_58300:1 = INT_AND(DL, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000334E` `JMP 0x14000335a`

```text
BRANCH(ram[0x14000335A]:8)
```

### `0x140003350` `CALL 0x140005370`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140003355:8)
CALL(ram[0x140005370]:8)
```

### `0x140003355` `TEST AL,AL`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D2F00:1 = INT_AND(AL, AL)
SF = INT_SLESS(unique_D2F00:1, 0x0:1)
ZF = INT_EQUAL(unique_D2F00:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2F00:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140003357` `SETZ DL`

```text
DL = COPY(ZF)
```

### `0x14000335A` `CMP dword ptr [RBP + 0x20],0x0`

```text
unique_8F00:8 = INT_ADD(RBP, 0x20:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
unique_78B00:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_78B00:4, 0x0:4)
OF = INT_SBORROW(unique_78B00:4, 0x0:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x0:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000335E` `JZ 0x14000336b`

```text
CBRANCH(ram[0x14000336B]:8, ZF)
```

### `0x140003360` `MOV RBX,qword ptr [RSP + 0x60]`

```text
unique_9D00:8 = INT_ADD(0x60:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x140003365` `ADD RSP,0x50`

```text
CF = INT_CARRY(RSP, 0x50:8)
OF = INT_SCARRY(RSP, 0x50:8)
RSP = INT_ADD(RSP, 0x50:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140003369` `POP RBP`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBP = COPY(unique_A7200:8)
```

### `0x14000336A` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x14000336B` `MOV ECX,EBX`

```text
ECX = COPY(EBX)
RCX = INT_ZEXT(ECX)
```

### `0x14000336D` `CALL 0x140003374`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140003372:8)
CALL(ram[0x140003374]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1` | [`int4`](types/int4.md) |
| Parameter `param_2` | [`crt::exit_cleanup_mode`](types/exit_cleanup_mode.md) |
| Parameter `param_3` | [`crt::exit_return_mode`](types/exit_return_mode.md) |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_140003290/FUN_140003290.h"
#include "types/builtins.h"
#include "types/pdb/crt/crt.h"
#include "functions/FUN_140003198/FUN_140003198.h"
#include "functions/FUN_140003374/FUN_140003374.h"
#include "functions/FUN_1400033A4/FUN_1400033A4.h"
#include "functions/FUN_140005370/FUN_140005370.h"
#include "functions/FUN_1400053A4/FUN_1400053A4.h"

namespace common {

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void_t __cdecl exit_(int4 param_1, ::crt::exit_cleanup_mode param_2, ::crt::exit_return_mode param_3)

{
  bool bVar1;
  process_end_policy pVar2;
  int2 *piVar3;
  int4 *piVar4;
  crt::exit_cleanup_mode local_res10 [2];
  crt::exit_return_mode local_res18 [2];
  bool local_res20 [8];
  crt::seh_guarded_call_void_ local_38 [4];
  acrt::lock_and_call::__l2::_lambda_2358e3775559c9db80273638284d5e45 local_34;
  acrt::lock_and_call::__l2::_lambda_d80eeec6fff315bfe5c115232f3240e3 local_30 [2];
  undefined8 local_28;
  common::exit::__l2::_lambda_6e4b09c48022b2350581041d5f6b0c4c cStack_20;

  local_28 = 0xfffffffffffffffe;
  local_res10[0] = param_2;
  local_res18[0] = param_3;
  if ((((param_3 == ::crt::exit_return_mode::_crt_exit_terminate_process) &&
       (piVar3 = (int2 *)__imp_GetModuleHandleW(0), piVar3 != 0)) && (*piVar3 == 0x5a4d)) &&
     (((piVar4 = (int4 *)((int8)*(int4 *)(piVar3 + 0x1e) + (int8)piVar3), *piVar4 == 0x4550 &&
       ((int2)piVar4[6] == 0x20b)) && ((0xe < (uint4)piVar4[0x21] && (piVar4[0x3e] != 0)))))) {
    try_cor_exit_process(param_1);
  }
  local_res20[0] = false;
  cStack_20.cleanup_mode = local_res10;
  cStack_20.return_mode = local_res18;
  cStack_20.crt_uninitialization_required = local_res20;
  local_34.lock_id = ::acrt::lock_id::__acrt_exit_lock;
  local_30[0].lock_id = ::acrt::lock_id::__acrt_exit_lock;
  crt::seh_guarded_call_void::operator_lambda_d80eeec6fff315bfe5c115232f3240e3_lambda_6e4b09c48022b2350581041d5f6b0c4c___lambda_2358e3775559c9db80273638284d5e45__
            (local_38,local_30,&cStack_20,&local_34);
  if (local_res18[0] == ::crt::exit_return_mode::_crt_exit_terminate_process) {
    pVar2 = acrt::get_process_end_policy_();
    if (pVar2 == ::process_end_policy::process_end_policy_exit_process) {
      bVar1 = false;
    }
    else {
      bVar1 = acrt::app_verifier_enabled();
      bVar1 = !bVar1;
    }
    if (local_res18[0] == ::crt::exit_return_mode::_crt_exit_terminate_process) {
                    /* WARNING: Subroutine does not return */
      exit_or_terminate_process(param_1,bVar1);
    }
  }
  return;
}
} // namespace common
```
