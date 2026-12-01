# Function `__FrameHandler4::CxxCallCatchBlock_` at `0x140009E48`

## Function information

- **Entry address:** `0x140009E48`
- **Name:** `__FrameHandler4::CxxCallCatchBlock_`
- **Namespace:** `__FrameHandler4`
- **Signature:** `void_t* __cdecl CxxCallCatchBlock_(::_EXCEPTION_RECORD* param_1)`
- **Body ranges:** `0x140009E48-0x140009F94, 0x14000A011-0x14000A095`
- **Body address count:** `466`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `9`
- **Calling functions:** `0`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [abort.md](abort.md) — `abort` at `0x140002C58`
- [_CreateFrameInfo.md](_CreateFrameInfo.md) — `_CreateFrameInfo` at `0x14000683C`
- [_FindAndUnlinkFrame.md](_FindAndUnlinkFrame.md) — `_FindAndUnlinkFrame` at `0x140006878`
- [__DestructExceptionObject.md](__DestructExceptionObject.md) — `__DestructExceptionObject` at `0x140006E28`
- [_IsExceptionObjectToBeDestroyed.md](_IsExceptionObjectToBeDestroyed.md) — `_IsExceptionObjectToBeDestroyed` at `0x140006E9C`
- [vcrt__getptd.md](vcrt__getptd.md) — `getptd` at `0x140007938`
- [__except_validate_context_record.md](__except_validate_context_record.md) — `__except_validate_context_record` at `0x14000AC14`
- [_CallSettingFrame_LookupContinuationIndex.md](_CallSettingFrame_LookupContinuationIndex.md) — `_CallSettingFrame_LookupContinuationIndex` at `0x14000AEA0`
- [_CallSettingFrame_NotifyContinuationAddr.md](_CallSettingFrame_NotifyContinuationAddr.md) — `_CallSettingFrame_NotifyContinuationAddr` at `0x14000AED0`

### Calling functions

- None

</details>

## Low p-code

- **Original instructions:** `115`
- **P-code instructions (operations):** `498`

<details>
<summary>Expand low p-code</summary>

### `0x140009E48` `MOV RAX,RSP`

```text
RAX = COPY(RSP)
```

### `0x140009E4B` `PUSH RBX`

```text
unique_4F900:8 = COPY(RBX)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140009E4C` `PUSH RSI`

```text
unique_4F900:8 = COPY(RSI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140009E4D` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140009E4E` `PUSH R12`

```text
unique_4F900:8 = COPY(R12)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140009E50` `PUSH R13`

```text
unique_4F900:8 = COPY(R13)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140009E52` `PUSH R15`

```text
unique_4F900:8 = COPY(R15)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140009E54` `SUB RSP,0xa8`

```text
CF = INT_LESS(RSP, 0xA8:8)
OF = INT_SBORROW(RSP, 0xA8:8)
RSP = INT_SUB(RSP, 0xA8:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140009E5B` `MOV RDI,RCX`

```text
RDI = COPY(RCX)
```

### `0x140009E5E` `XOR R12D,R12D`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R12D = INT_XOR(R12D, R12D)
R12 = INT_ZEXT(R12D)
SF = INT_SLESS(R12D, 0x0:4)
ZF = INT_EQUAL(R12D, 0x0:4)
unique_58300:4 = INT_AND(R12D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140009E61` `MOV dword ptr [RSP + 0x20],R12D`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D400:4 = COPY(R12D)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140009E66` `AND dword ptr [RSP + 0xf0],R12D`

```text
unique_A600:8 = INT_ADD(0xF0:8, RSP)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D400:4 = LOAD(ram, unique_A600:8)
unique_D400:4 = INT_AND(unique_D400:4, R12D)
STORE(ram, unique_A600:8, unique_D400:4)
unique_D400:4 = LOAD(ram, unique_A600:8)
SF = INT_SLESS(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_A600:8)
ZF = INT_EQUAL(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_A600:8)
unique_58300:4 = INT_AND(unique_D400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140009E6E` `AND qword ptr [RSP + 0x28],R12`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D500:8 = LOAD(ram, unique_9D00:8)
unique_D500:8 = INT_AND(unique_D500:8, R12)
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

### `0x140009E73` `AND qword ptr [RSP + 0x40],R12`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D500:8 = LOAD(ram, unique_9D00:8)
unique_D500:8 = INT_AND(unique_D500:8, R12)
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

### `0x140009E78` `MOV byte ptr [RAX + -0x80],R12B`

```text
unique_8F00:8 = INT_ADD(RAX, 0xFFFFFFFFFFFFFF80:8)
unique_D200:1 = COPY(R12B)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x140009E7C` `AND dword ptr [RAX + -0x7c],R12D`

```text
unique_8F00:8 = INT_ADD(RAX, 0xFFFFFFFFFFFFFF84:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_D400:4 = INT_AND(unique_D400:4, R12D)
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

### `0x140009E80` `AND dword ptr [RAX + -0x78],R12D`

```text
unique_8F00:8 = INT_ADD(RAX, 0xFFFFFFFFFFFFFF88:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_D400:4 = INT_AND(unique_D400:4, R12D)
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

### `0x140009E84` `AND dword ptr [RAX + -0x74],R12D`

```text
unique_8F00:8 = INT_ADD(RAX, 0xFFFFFFFFFFFFFF8C:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_D400:4 = INT_AND(unique_D400:4, R12D)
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

### `0x140009E88` `AND dword ptr [RAX + -0x70],R12D`

```text
unique_8F00:8 = INT_ADD(RAX, 0xFFFFFFFFFFFFFF90:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_D400:4 = INT_AND(unique_D400:4, R12D)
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

### `0x140009E8C` `AND dword ptr [RAX + -0x6c],R12D`

```text
unique_8F00:8 = INT_ADD(RAX, 0xFFFFFFFFFFFFFF94:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_D400:4 = INT_AND(unique_D400:4, R12D)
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

### `0x140009E90` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140009E95:8)
CALL(ram[0x140007938]:8)
```

### `0x140009E95` `MOV RAX,qword ptr [RAX + 0x28]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x28:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x140009E99` `MOV qword ptr [RSP + 0x38],RAX`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140009E9E` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140009EA3:8)
CALL(ram[0x140007938]:8)
```

### `0x140009EA3` `MOV RAX,qword ptr [RAX + 0x20]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x20:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x140009EA7` `MOV qword ptr [RSP + 0x30],RAX`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140009EAC` `MOV RSI,qword ptr [RDI + 0x50]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x50:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RSI = COPY(unique_23E00:8)
```

### `0x140009EB0` `MOV qword ptr [RSP + 0xf8],RSI`

```text
unique_A600:8 = INT_ADD(0xF8:8, RSP)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_A600:8, unique_D500:8)
```

### `0x140009EB8` `MOV RBX,qword ptr [RDI + 0x40]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x40:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RBX = COPY(unique_23E00:8)
```

### `0x140009EBC` `MOV RAX,qword ptr [RDI + 0x30]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x30:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x140009EC0` `MOV qword ptr [RSP + 0x50],RAX`

```text
unique_9D00:8 = INT_ADD(0x50:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140009EC5` `MOV R15,qword ptr [RDI + 0x28]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x28:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
R15 = COPY(unique_23E00:8)
```

### `0x140009EC9` `MOV RAX,qword ptr [RDI + 0x48]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x48:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x140009ECD` `MOV qword ptr [RSP + 0x70],RAX`

```text
unique_9D00:8 = INT_ADD(0x70:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140009ED2` `MOV RAX,qword ptr [RDI + 0x68]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x68:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x140009ED6` `MOV qword ptr [RSP + 0x78],RAX`

```text
unique_9D00:8 = INT_ADD(0x78:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140009EDB` `MOV EAX,dword ptr [RDI + 0x78]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x78:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140009EDE` `MOV dword ptr [RSP + 0xe8],EAX`

```text
unique_A600:8 = INT_ADD(0xE8:8, RSP)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_A600:8, unique_D400:4)
```

### `0x140009EE5` `MOV EAX,dword ptr [RDI + 0x38]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x38:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140009EE8` `MOV dword ptr [RSP + 0xe0],EAX`

```text
unique_A600:8 = INT_ADD(0xE0:8, RSP)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_A600:8, unique_D400:4)
```

### `0x140009EEF` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x140009EF2` `CALL 0x14000ac14`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140009EF7:8)
CALL(ram[0x14000AC14]:8)
```

### `0x140009EF7` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140009EFC:8)
CALL(ram[0x140007938]:8)
```

### `0x140009EFC` `MOV qword ptr [RAX + 0x20],RSI`

```text
unique_8F00:8 = INT_ADD(RAX, 0x20:8)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140009F00` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140009F05:8)
CALL(ram[0x140007938]:8)
```

### `0x140009F05` `MOV qword ptr [RAX + 0x28],RBX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x28:8)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140009F09` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140009F0E:8)
CALL(ram[0x140007938]:8)
```

### `0x140009F0E` `MOV RDX,qword ptr [RAX + 0x20]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x20:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RDX = COPY(unique_23E00:8)
```

### `0x140009F12` `MOV RDX,qword ptr [RDX + 0x28]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x28:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RDX = COPY(unique_23E00:8)
```

### `0x140009F16` `LEA RCX,[RSP + 0x88]`

```text
unique_A600:8 = INT_ADD(0x88:8, RSP)
RCX = COPY(unique_A600:8)
```

### `0x140009F1E` `CALL 0x14000683c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140009F23:8)
CALL(ram[0x14000683C]:8)
```

### `0x140009F23` `MOV R13,RAX`

```text
R13 = COPY(RAX)
```

### `0x140009F26` `MOV qword ptr [RSP + 0x48],RAX`

```text
unique_9D00:8 = INT_ADD(0x48:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140009F2B` `CMP qword ptr [RDI + 0x58],R12`

```text
unique_8F00:8 = INT_ADD(RDI, 0x58:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
unique_79A00:8 = COPY(unique_23E00:8)
CF = INT_LESS(unique_79A00:8, R12)
OF = INT_SBORROW(unique_79A00:8, R12)
unique_79C00:8 = INT_SUB(unique_79A00:8, R12)
SF = INT_SLESS(unique_79C00:8, 0x0:8)
ZF = INT_EQUAL(unique_79C00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79C00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140009F2F` `JZ 0x140009f4a`

```text
CBRANCH(ram[0x140009F4A]:8, ZF)
```

### `0x140009F31` `MOV dword ptr [RSP + 0xf0],0x1`

```text
unique_A600:8 = INT_ADD(0xF0:8, RSP)
unique_D400:4 = COPY(0x1:4)
STORE(ram, unique_A600:8, unique_D400:4)
```

### `0x140009F3C` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140009F41:8)
CALL(ram[0x140007938]:8)
```

### `0x140009F41` `MOV RCX,qword ptr [RAX + 0x70]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x70:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x140009F45` `MOV qword ptr [RSP + 0x40],RCX`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140009F4A` `MOV R8D,0x100`

```text
R8 = COPY(0x100:8)
```

### `0x140009F50` `MOV RDX,R15`

```text
RDX = COPY(R15)
```

### `0x140009F53` `MOV RCX,qword ptr [RSP + 0x50]`

```text
unique_9D00:8 = INT_ADD(0x50:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RCX = COPY(unique_23E00:8)
```

### `0x140009F58` `CALL 0x14000aea0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140009F5D:8)
CALL(ram[0x14000AEA0]:8)
```

### `0x140009F5D` `MOV RBX,RAX`

```text
RBX = COPY(RAX)
```

### `0x140009F60` `MOV qword ptr [RSP + 0x28],RAX`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140009F65` `CMP RAX,0x2`

```text
unique_78E00:8 = COPY(RAX)
CF = INT_LESS(unique_78E00:8, 0x2:8)
OF = INT_SBORROW(unique_78E00:8, 0x2:8)
unique_79000:8 = INT_SUB(unique_78E00:8, 0x2:8)
SF = INT_SLESS(unique_79000:8, 0x0:8)
ZF = INT_EQUAL(unique_79000:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79000:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140009F69` `JGE 0x140009f7e`

```text
unique_25C00:1 = INT_EQUAL(OF, SF)
CBRANCH(ram[0x140009F7E]:8, unique_25C00:1)
```

### `0x140009F6B` `MOV RBX,qword ptr [RSP + RAX*0x8 + 0x70]`

```text
unique_9E00:8 = INT_ADD(0x70:8, RSP)
unique_9F00:8 = INT_MULT(RAX, 0x8:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_23E00:8 = LOAD(ram, unique_A100:8)
RBX = COPY(unique_23E00:8)
```

### `0x140009F70` `TEST RBX,RBX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RBX, RBX)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140009F73` `JZ 0x14000a091`

```text
CBRANCH(ram[0x14000A091]:8, ZF)
```

### `0x140009F79` `MOV qword ptr [RSP + 0x28],RBX`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140009F7E` `MOV RDX,R15`

```text
RDX = COPY(R15)
```

### `0x140009F81` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x140009F84` `CALL 0x14000aed0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140009F89:8)
CALL(ram[0x14000AED0]:8)
```

### `0x140009F89` `MOV RDI,qword ptr [RSP + 0x38]`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RDI = COPY(unique_23E00:8)
```

### `0x140009F8E` `MOV R15,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
R15 = COPY(unique_23E00:8)
```

### `0x140009F93` `JMP 0x14000a011`

```text
BRANCH(ram[0x14000A011]:8)
```

### `0x14000A011` `MOV RCX,R13`

```text
RCX = COPY(R13)
```

### `0x14000A014` `CALL 0x140006878`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A019:8)
CALL(ram[0x140006878]:8)
```

### `0x14000A019` `TEST R12D,R12D`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3300:4 = INT_AND(R12D, R12D)
SF = INT_SLESS(unique_D3300:4, 0x0:4)
ZF = INT_EQUAL(unique_D3300:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D3300:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A01C` `JNZ 0x14000a050`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000A050]:8, unique_24F00:1)
```

### `0x14000A01E` `CMP dword ptr [RSI],0xe06d7363`

```text
unique_23D00:4 = LOAD(ram, RSI)
unique_78200:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_78200:4, 0xE06D7363:4)
OF = INT_SBORROW(unique_78200:4, 0xE06D7363:4)
unique_78400:4 = INT_SUB(unique_78200:4, 0xE06D7363:4)
SF = INT_SLESS(unique_78400:4, 0x0:4)
ZF = INT_EQUAL(unique_78400:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A024` `JNZ 0x14000a050`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000A050]:8, unique_24F00:1)
```

### `0x14000A026` `CMP dword ptr [RSI + 0x18],0x4`

```text
unique_8F00:8 = INT_ADD(RSI, 0x18:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
unique_78B00:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_78B00:4, 0x4:4)
OF = INT_SBORROW(unique_78B00:4, 0x4:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x4:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A02A` `JNZ 0x14000a050`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000A050]:8, unique_24F00:1)
```

### `0x14000A02C` `MOV EAX,dword ptr [RSI + 0x20]`

```text
unique_8F00:8 = INT_ADD(RSI, 0x20:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000A02F` `SUB EAX,0x19930520`

```text
CF = INT_LESS(EAX, 0x19930520:4)
OF = INT_SBORROW(EAX, 0x19930520:4)
EAX = INT_SUB(EAX, 0x19930520:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A034` `CMP EAX,0x2`

```text
unique_78B00:4 = COPY(EAX)
CF = INT_LESS(unique_78B00:4, 0x2:4)
OF = INT_SBORROW(unique_78B00:4, 0x2:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x2:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A037` `JA 0x14000a050`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x14000A050]:8, unique_25400:1)
```

### `0x14000A039` `MOV RCX,qword ptr [RSI + 0x28]`

```text
unique_8F00:8 = INT_ADD(RSI, 0x28:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000A03D` `CALL 0x140006e9c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A042:8)
CALL(ram[0x140006E9C]:8)
```

### `0x14000A042` `TEST EAX,EAX`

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

### `0x14000A044` `JZ 0x14000a050`

```text
CBRANCH(ram[0x14000A050]:8, ZF)
```

### `0x14000A046` `MOV DL,0x1`

```text
DL = COPY(0x1:1)
```

### `0x14000A048` `MOV RCX,RSI`

```text
RCX = COPY(RSI)
```

### `0x14000A04B` `CALL 0x140006e28`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A050:8)
CALL(ram[0x140006E28]:8)
```

### `0x14000A050` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A055:8)
CALL(ram[0x140007938]:8)
```

### `0x14000A055` `MOV qword ptr [RAX + 0x20],R15`

```text
unique_8F00:8 = INT_ADD(RAX, 0x20:8)
unique_D500:8 = COPY(R15)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000A059` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A05E:8)
CALL(ram[0x140007938]:8)
```

### `0x14000A05E` `MOV qword ptr [RAX + 0x28],RDI`

```text
unique_8F00:8 = INT_ADD(RAX, 0x28:8)
unique_D500:8 = COPY(RDI)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000A062` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A067:8)
CALL(ram[0x140007938]:8)
```

### `0x14000A067` `MOV ECX,dword ptr [RSP + 0xe0]`

```text
unique_A600:8 = INT_ADD(0xE0:8, RSP)
unique_23D00:4 = LOAD(ram, unique_A600:8)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x14000A06E` `MOV dword ptr [RAX + 0x78],ECX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x78:8)
unique_D400:4 = COPY(ECX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000A071` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A076:8)
CALL(ram[0x140007938]:8)
```

### `0x14000A076` `MOV dword ptr [RAX + 0x78],0xfffffffe`

```text
unique_8F00:8 = INT_ADD(RAX, 0x78:8)
unique_D400:4 = COPY(0xFFFFFFFE:4)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000A07D` `MOV RAX,RBX`

```text
RAX = COPY(RBX)
```

### `0x14000A080` `ADD RSP,0xa8`

```text
CF = INT_CARRY(RSP, 0xA8:8)
OF = INT_SCARRY(RSP, 0xA8:8)
RSP = INT_ADD(RSP, 0xA8:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A087` `POP R15`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R15 = COPY(unique_A7200:8)
```

### `0x14000A089` `POP R13`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R13 = COPY(unique_A7200:8)
```

### `0x14000A08B` `POP R12`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R12 = COPY(unique_A7200:8)
```

### `0x14000A08D` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x14000A08E` `POP RSI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RSI = COPY(unique_A7200:8)
```

### `0x14000A08F` `POP RBX`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBX = COPY(unique_A7200:8)
```

### `0x14000A090` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x14000A091` `CALL 0x140002c58`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A096:8)
CALL(ram[0x140002C58]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1` | `PdbFunctionType_4457` |
| Return type | `PdbVoidPointer` |

## Decompiled C

```c
#include "functions/FUN_140009E48/FUN_140009E48.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"
#include "types/pdb/vcrt/vcrt.h"
#include "functions/FUN_140002C58/FUN_140002C58.h"
#include "functions/FUN_14000683C/FUN_14000683C.h"
#include "functions/FUN_140006878/FUN_140006878.h"
#include "functions/FUN_140006E28/FUN_140006E28.h"
#include "functions/FUN_140006E9C/FUN_140006E9C.h"
#include "functions/FUN_140007938/FUN_140007938.h"
#include "functions/FUN_14000AC14/FUN_14000AC14.h"
#include "functions/FUN_14000AEA0/FUN_14000AEA0.h"
#include "functions/FUN_14000AED0/FUN_14000AED0.h"

namespace __FrameHandler4 {

void_t* __cdecl CxxCallCatchBlock_(::_EXCEPTION_RECORD* param_1)

{
  int4 iVar1;
  vcrt::ptd* pvVar2;
  FrameInfo* pFVar3;
  void_t* extraout_RAX;
  void_t* pvVar4;
  void_t* pvVar5;
  void_t* pvVar6;
  EHExceptionRecord_* pEVar7;
  _CONTEXT* p_Var8;
  uint8 uVar9;
  uint8 auStack_68 [3];
  FrameInfo local_50 [2];

  pvVar2 = vcrt::getptd();
  pvVar5 = pvVar2->_curcontext;
  pvVar2 = vcrt::getptd();
  pvVar6 = pvVar2->_curexception;
  pEVar7 = (EHExceptionRecord_*)param_1->ExceptionInformation[6];
  p_Var8 = (_CONTEXT*)param_1->ExceptionInformation[4];
  auStack_68[0] = param_1->ExceptionInformation[5];
  auStack_68[1] = param_1->ExceptionInformation[9];
  uVar9 = param_1->ExceptionInformation[3];
  __except_validate_context_record(p_Var8);
  pvVar2 = vcrt::getptd();
  pvVar2->_curexception = pEVar7;
  pvVar2 = vcrt::getptd();
  pvVar2->_curcontext = p_Var8;
  pvVar2 = vcrt::getptd();
  pFVar3 = _CreateFrameInfo(local_50,*(void_t* *)((int8)pvVar2->_curexception + 0x28));
  if (param_1->ExceptionInformation[7] != 0) {
    vcrt::getptd();
  }
  _CallSettingFrame_LookupContinuationIndex();
  pvVar4 = extraout_RAX;
  if (((int8)extraout_RAX < 2) && (pvVar4 = (void_t*)auStack_68[(int8)extraout_RAX], pvVar4 == 0)) {
                    /* WARNING: Subroutine does not return */
    abort();
  }
  _CallSettingFrame_NotifyContinuationAddr();
  _FindAndUnlinkFrame(pFVar3);
  if ((((pEVar7->ExceptionCode == 0xe06d7363) && (pEVar7->NumberParameters == 4)) &&
      ((pEVar7->params).magicNumber + 0xe66cfae0 < 3)) &&
     (iVar1 = _IsExceptionObjectToBeDestroyed((pEVar7->params).pExceptionObject), iVar1 != 0)) {
    __DestructExceptionObject(pEVar7,1);
  }
  pvVar2 = vcrt::getptd();
  pvVar2->_curexception = pvVar6;
  pvVar2 = vcrt::getptd();
  pvVar2->_curcontext = pvVar5;
  pvVar2 = vcrt::getptd();
  pvVar2->_CatchStateInParent = (int4)uVar9;
  pvVar2 = vcrt::getptd();
  pvVar2->_CatchStateInParent = -2;
  return pvVar4;
}
} // namespace __FrameHandler4
```
