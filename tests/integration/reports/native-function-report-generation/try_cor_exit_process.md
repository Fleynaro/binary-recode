# Function `try_cor_exit_process` at `0x1400033A4`

## Function information

- **Entry address:** `0x1400033A4`
- **Name:** `try_cor_exit_process`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl try_cor_exit_process(uint4 param_1)`
- **Body ranges:** `0x1400033A4-0x140003407`
- **Body address count:** `100`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `2`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [guard__dispatch_icall.md](guard__dispatch_icall.md) — `dispatch_icall` at `0x14000D730`

### Calling functions

- [common__exit.md](common__exit.md) — `common::exit_` at `0x140003290`
- [exit_or_terminate_process.md](exit_or_terminate_process.md) — `exit_or_terminate_process` at `0x140003374`

</details>

## Low p-code

- **Original instructions:** `26`
- **P-code instructions (operations):** `115`

<details>
<summary>Expand low p-code</summary>

### `0x1400033A4` `PUSH RBX`

```text
unique_4F900:8 = COPY(RBX)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400033A6` `SUB RSP,0x30`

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

### `0x1400033AA` `MOV qword ptr [RSP + 0x20],-0x2`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(0xFFFFFFFFFFFFFFFE:8)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x1400033B3` `MOV EBX,ECX`

```text
EBX = COPY(ECX)
RBX = INT_ZEXT(EBX)
```

### `0x1400033B5` `AND qword ptr [RSP + 0x48],0x0`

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

### `0x1400033BB` `LEA R8,[RSP + 0x48]`

```text
unique_9D00:8 = INT_ADD(0x48:8, RSP)
R8 = COPY(unique_9D00:8)
```

### `0x1400033C0` `LEA RDX,[0x14000ec70]`

```text
RDX = COPY(0x14000EC70:8)
```

### `0x1400033C7` `XOR ECX,ECX`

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

### `0x1400033C9` `CALL qword ptr [0x14000e0b0]`

```text
unique_75000:8 = COPY(ram[0x14000E0B0]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400033CF:8)
CALLIND(unique_75000:8)
```

### `0x1400033CF` `MOV RCX,qword ptr [RSP + 0x48]`

```text
unique_9D00:8 = INT_ADD(0x48:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RCX = COPY(unique_23E00:8)
```

### `0x1400033D4` `TEST EAX,EAX`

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

### `0x1400033D6` `JZ 0x1400033f6`

```text
CBRANCH(ram[0x1400033F6]:8, ZF)
```

### `0x1400033D8` `LEA RDX,[0x14000ec88]`

```text
RDX = COPY(0x14000EC88:8)
```

### `0x1400033DF` `CALL qword ptr [0x14000e0b8]`

```text
unique_75000:8 = COPY(ram[0x14000E0B8]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400033E5:8)
CALLIND(unique_75000:8)
```

### `0x1400033E5` `TEST RAX,RAX`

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

### `0x1400033E8` `JZ 0x1400033f1`

```text
CBRANCH(ram[0x1400033F1]:8, ZF)
```

### `0x1400033EA` `MOV ECX,EBX`

```text
ECX = COPY(EBX)
RCX = INT_ZEXT(ECX)
```

### `0x1400033EC` `CALL 0x14000d730`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400033F1:8)
CALL(ram[0x14000D730]:8)
```

### `0x1400033F1` `MOV RCX,qword ptr [RSP + 0x48]`

```text
unique_9D00:8 = INT_ADD(0x48:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RCX = COPY(unique_23E00:8)
```

### `0x1400033F6` `TEST RCX,RCX`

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

### `0x1400033F9` `JZ 0x140003402`

```text
CBRANCH(ram[0x140003402]:8, ZF)
```

### `0x1400033FB` `CALL qword ptr [0x14000e0a0]`

```text
unique_75000:8 = COPY(ram[0x14000E0A0]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140003401:8)
CALLIND(unique_75000:8)
```

### `0x140003401` `NOP`

```text
<instruction has no p-code operations>
```

### `0x140003402` `ADD RSP,0x30`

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

### `0x140003406` `POP RBX`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBX = COPY(unique_A7200:8)
```

### `0x140003407` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1` | [`uint4`](types/uint4.md) |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_1400033A4/FUN_1400033A4.h"
#include "types/builtins.h"
#include "functions/FUN_14000D730/FUN_14000D730.h"


/* WARNING: Function: dispatch_icall replaced with injection: guard_dispatch_icall */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void_t __cdecl try_cor_exit_process(uint4 param_1)

{
  int4 iVar1;
  code *pcVar2;
  undefined8 in_R9;
  int8 local_res10 [3];

  local_res10[0] = 0;
  iVar1 = __imp_GetModuleHandleExW(0,L"mscoree.dll",local_res10,in_R9,0xfffffffffffffffe);
  if ((iVar1 != 0) &&
     (pcVar2 = (code *)__imp_GetProcAddress(local_res10[0],"CorExitProcess"), pcVar2 != 0)) {
    (*::re::unverified_call_target(reinterpret_cast<void (*)(uint4)>(pcVar2)))(param_1);
  }
  if (local_res10[0] != 0) {
    __imp_FreeLibrary();
  }
  return;
}
```
