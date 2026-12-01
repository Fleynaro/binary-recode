# Function `__report_gsfailure` at `0x14000B060`

## Function information

- **Entry address:** `0x14000B060`
- **Name:** `__report_gsfailure`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl __report_gsfailure(uint8 param_1)`
- **Body ranges:** `0x14000B060-0x14000B1D1`
- **Body address count:** `370`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `true`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `0`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- None

### Calling functions

- [__security_check_cookie.md](__security_check_cookie.md) — `__security_check_cookie` at `0x14000D790`

</details>

## Low p-code

- **Original instructions:** `61`
- **P-code instructions (operations):** `200`

<details>
<summary>Expand low p-code</summary>

### `0x14000B060` `MOV qword ptr [RSP + 0x8],RCX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000B065` `SUB RSP,0x88`

```text
CF = INT_LESS(RSP, 0x88:8)
OF = INT_SBORROW(RSP, 0x88:8)
RSP = INT_SUB(RSP, 0x88:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B06C` `MOV qword ptr [RSP + 0x48],0x0`

```text
unique_9D00:8 = INT_ADD(0x48:8, RSP)
unique_D500:8 = COPY(0x0:8)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000B075` `MOV qword ptr [RSP + 0x58],0x0`

```text
unique_9D00:8 = INT_ADD(0x58:8, RSP)
unique_D500:8 = COPY(0x0:8)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000B07E` `MOV qword ptr [RSP + 0x40],0x0`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_D500:8 = COPY(0x0:8)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000B087` `MOV qword ptr [RSP + 0x60],0x0`

```text
unique_9D00:8 = INT_ADD(0x60:8, RSP)
unique_D500:8 = COPY(0x0:8)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000B090` `MOV qword ptr [RSP + 0x50],0x0`

```text
unique_9D00:8 = INT_ADD(0x50:8, RSP)
unique_D500:8 = COPY(0x0:8)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000B099` `LEA RCX,[0x14001a0d0]`

```text
RCX = COPY(0x14001A0D0:8)
```

### `0x14000B0A0` `CALL qword ptr [0x14000e038]`

```text
unique_75000:8 = COPY(ram[0x14000E038]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000B0A6:8)
CALLIND(unique_75000:8)
```

### `0x14000B0A6` `MOV RAX,qword ptr [0x14001a1c8]`

```text
RAX = COPY(ram[0x14001A1C8]:8)
```

### `0x14000B0AD` `MOV qword ptr [RSP + 0x48],RAX`

```text
unique_9D00:8 = INT_ADD(0x48:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000B0B2` `XOR R8D,R8D`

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

### `0x14000B0B5` `LEA RDX,[RSP + 0x50]`

```text
unique_9D00:8 = INT_ADD(0x50:8, RSP)
RDX = COPY(unique_9D00:8)
```

### `0x14000B0BA` `MOV RCX,qword ptr [RSP + 0x48]`

```text
unique_9D00:8 = INT_ADD(0x48:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000B0BF` `CALL qword ptr [0x14000e040]`

```text
unique_75000:8 = COPY(ram[0x14000E040]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000B0C5:8)
CALLIND(unique_75000:8)
```

### `0x14000B0C5` `MOV qword ptr [RSP + 0x40],RAX`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000B0CA` `CMP qword ptr [RSP + 0x40],0x0`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
unique_78E00:8 = COPY(unique_23E00:8)
CF = INT_LESS(unique_78E00:8, 0x0:8)
OF = INT_SBORROW(unique_78E00:8, 0x0:8)
unique_79000:8 = INT_SUB(unique_78E00:8, 0x0:8)
SF = INT_SLESS(unique_79000:8, 0x0:8)
ZF = INT_EQUAL(unique_79000:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79000:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B0D0` `JZ 0x14000b114`

```text
CBRANCH(ram[0x14000B114]:8, ZF)
```

### `0x14000B0D2` `MOV qword ptr [RSP + 0x38],0x0`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_D500:8 = COPY(0x0:8)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000B0DB` `LEA RAX,[RSP + 0x58]`

```text
unique_9D00:8 = INT_ADD(0x58:8, RSP)
RAX = COPY(unique_9D00:8)
```

### `0x14000B0E0` `MOV qword ptr [RSP + 0x30],RAX`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000B0E5` `LEA RAX,[RSP + 0x60]`

```text
unique_9D00:8 = INT_ADD(0x60:8, RSP)
RAX = COPY(unique_9D00:8)
```

### `0x14000B0EA` `MOV qword ptr [RSP + 0x28],RAX`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000B0EF` `LEA RAX,[0x14001a0d0]`

```text
RAX = COPY(0x14001A0D0:8)
```

### `0x14000B0F6` `MOV qword ptr [RSP + 0x20],RAX`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000B0FB` `MOV R9,qword ptr [RSP + 0x40]`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
R9 = COPY(unique_23E00:8)
```

### `0x14000B100` `MOV R8,qword ptr [RSP + 0x48]`

```text
unique_9D00:8 = INT_ADD(0x48:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
R8 = COPY(unique_23E00:8)
```

### `0x14000B105` `MOV RDX,qword ptr [RSP + 0x50]`

```text
unique_9D00:8 = INT_ADD(0x50:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RDX = COPY(unique_23E00:8)
```

### `0x14000B10A` `XOR ECX,ECX`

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

### `0x14000B10C` `CALL qword ptr [0x14000e048]`

```text
unique_75000:8 = COPY(ram[0x14000E048]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000B112:8)
CALLIND(unique_75000:8)
```

### `0x14000B112` `JMP 0x14000b136`

```text
BRANCH(ram[0x14000B136]:8)
```

### `0x14000B114` `MOV RAX,qword ptr [RSP + 0x88]`

```text
unique_A600:8 = INT_ADD(0x88:8, RSP)
unique_23E00:8 = LOAD(ram, unique_A600:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000B11C` `MOV qword ptr [0x14001a1c8],RAX`

```text
ram[0x14001A1C8]:8 = COPY(RAX)
```

### `0x14000B123` `LEA RAX,[RSP + 0x88]`

```text
unique_A600:8 = INT_ADD(0x88:8, RSP)
RAX = COPY(unique_A600:8)
```

### `0x14000B12B` `ADD RAX,0x8`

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

### `0x14000B12F` `MOV qword ptr [0x14001a168],RAX`

```text
ram[0x14001A168]:8 = COPY(RAX)
```

### `0x14000B136` `MOV RAX,qword ptr [0x14001a1c8]`

```text
RAX = COPY(ram[0x14001A1C8]:8)
```

### `0x14000B13D` `MOV qword ptr [0x14001a040],RAX`

```text
ram[0x14001A040]:8 = COPY(RAX)
```

### `0x14000B144` `MOV RAX,qword ptr [RSP + 0x90]`

```text
unique_A600:8 = INT_ADD(0x90:8, RSP)
unique_23E00:8 = LOAD(ram, unique_A600:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000B14C` `MOV qword ptr [0x14001a150],RAX`

```text
ram[0x14001A150]:8 = COPY(RAX)
```

### `0x14000B153` `MOV dword ptr [0x14001a030],0xc0000409`

```text
ram[0x14001A030]:4 = COPY(0xC0000409:4)
```

### `0x14000B15D` `MOV dword ptr [0x14001a034],0x1`

```text
ram[0x14001A034]:4 = COPY(0x1:4)
```

### `0x14000B167` `MOV dword ptr [0x14001a048],0x1`

```text
ram[0x14001A048]:4 = COPY(0x1:4)
```

### `0x14000B171` `MOV EAX,0x8`

```text
RAX = COPY(0x8:8)
```

### `0x14000B176` `IMUL RAX,RAX,0x0`

```text
unique_94100:16 = INT_SEXT(RAX)
unique_94200:16 = INT_SEXT(0x0:8)
unique_94400:16 = INT_MULT(unique_94100:16, unique_94200:16)
RAX = INT_MULT(RAX, 0x0:8)
unique_94700:8 = SUBPIECE(unique_94400:16, 0x8:4)
unique_5A200:16 = INT_SEXT(RAX)
CF = INT_NOTEQUAL(unique_5A200:16, unique_94400:16)
OF = COPY(CF)
```

### `0x14000B17A` `LEA RCX,[0x14001a050]`

```text
RCX = COPY(0x14001A050:8)
```

### `0x14000B181` `MOV qword ptr [RCX + RAX*0x1],0x2`

```text
unique_9300:8 = INT_MULT(RAX, 0x1:8)
unique_9500:8 = INT_ADD(RCX, unique_9300:8)
unique_D500:8 = COPY(0x2:8)
STORE(ram, unique_9500:8, unique_D500:8)
```

### `0x14000B189` `MOV RAX,qword ptr [0x1400197e0]`

```text
RAX = COPY(ram[0x1400197E0]:8)
```

### `0x14000B190` `MOV qword ptr [RSP + 0x68],RAX`

```text
unique_9D00:8 = INT_ADD(0x68:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000B195` `MOV RAX,qword ptr [0x1400197e8]`

```text
RAX = COPY(ram[0x1400197E8]:8)
```

### `0x14000B19C` `MOV qword ptr [RSP + 0x70],RAX`

```text
unique_9D00:8 = INT_ADD(0x70:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000B1A1` `XOR ECX,ECX`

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

### `0x14000B1A3` `CALL qword ptr [0x14000e060]`

```text
unique_75000:8 = COPY(ram[0x14000E060]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000B1A9:8)
CALLIND(unique_75000:8)
```

### `0x14000B1A9` `LEA RCX,[0x140013de8]`

```text
RCX = COPY(0x140013DE8:8)
```

### `0x14000B1B0` `CALL qword ptr [0x14000e058]`

```text
unique_75000:8 = COPY(ram[0x14000E058]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000B1B6:8)
CALLIND(unique_75000:8)
```

### `0x14000B1B6` `CALL qword ptr [0x14000e078]`

```text
unique_75000:8 = COPY(ram[0x14000E078]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000B1BC:8)
CALLIND(unique_75000:8)
```

### `0x14000B1BC` `MOV EDX,0xc0000409`

```text
RDX = COPY(0xC0000409:8)
```

### `0x14000B1C1` `MOV RCX,RAX`

```text
RCX = COPY(RAX)
```

### `0x14000B1C4` `CALL qword ptr [0x14000e080]`

```text
unique_75000:8 = COPY(ram[0x14000E080]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000B1CA:8)
CALLIND(unique_75000:8)
```

### `0x14000B1CA` `ADD RSP,0x88`

```text
CF = INT_CARRY(RSP, 0x88:8)
OF = INT_SCARRY(RSP, 0x88:8)
RSP = INT_ADD(RSP, 0x88:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B1D1` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1` | [`uint8`](types/uint8.md) |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_14000B060/FUN_14000B060.h"
#include "types/builtins.h"
#include "globals/data/GS/default.h"
#include "globals/data/_global/default.h"
#include "globals/rdata/GS/default.h"


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

[[noreturn]] void_t __cdecl __report_gsfailure(uint8 param_1)

{
  void_t* FunctionEntry;
  undefined8 xVar1;
  uint8 ControlPc;
  uint8 local_res0;
  uint8 local_res8 [4];
  uint8 auStack_38 [4];
  uint8 local_18;

  auStack_38[1] = 0;
  auStack_38[2] = 0;
  auStack_38[0] = 0;
  local_res8[0] = param_1;
  __imp_RtlCaptureContext(0x14001a0d0);
  ControlPc = GS::ContextRecord.Rip;
  FunctionEntry = (void_t*)__imp_RtlLookupFunctionEntry(GS::ContextRecord.Rip,auStack_38,0);
  if (FunctionEntry == 0) {
    GS::ContextRecord.Rsp = (uint8)local_res8;
    GS::ContextRecord.Rip = local_res0;
  }
  else {
    __imp_RtlVirtualUnwind(0,auStack_38[0],ControlPc,FunctionEntry,(void_t*)0x14001a0d0,auStack_38 + 2,
                     auStack_38 + 1,static_cast<void_t*>(nullptr));
  }
  GS::ExceptionRecord.ExceptionAddress = (void_t*)GS::ContextRecord.Rip;
  GS::ContextRecord.Rcx = local_res8[0];
  GS::ExceptionRecord.ExceptionCode = 0xc0000409;
  GS::ExceptionRecord.ExceptionFlags = 1;
  GS::ExceptionRecord.NumberParameters = 1;
  GS::ExceptionRecord.ExceptionInformation[0] = 2;
  auStack_38[3] = recode_global___security_cookie;
  local_18 = __security_cookie_complement;
  __imp_SetUnhandledExceptionFilter(0);
  __imp_UnhandledExceptionFilter(0x140013de8);
  xVar1 = __imp_GetCurrentProcess();
                    /* WARNING: Subroutine does not return */
  __imp_TerminateProcess(xVar1,0xc0000409);
}
```
