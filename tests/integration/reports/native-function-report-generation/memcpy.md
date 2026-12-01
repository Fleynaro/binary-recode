# Function `memcpy` at `0x1400072C0`

## Function information

- **Entry address:** `0x1400072C0`
- **Name:** `memcpy`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl memcpy(void)`
- **Body ranges:** `0x1400072C0-0x1400072EE, 0x1400072F0-0x14000732E, 0x140007330-0x14000736E, 0x140007370-0x1400073DE, 0x1400073E0-0x1400075BD, 0x1400075C0-0x1400076F0, 0x140007700-0x140007846, 0x140007850-0x140007892, 0x1400078A0-0x140007934`
- **Body address count:** `1610`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `0`
- **Calling functions:** `3`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- None

### Calling functions

- [BuildCatchObjectHelperInternal___FrameHandler3.md](BuildCatchObjectHelperInternal___FrameHandler3.md) — `BuildCatchObjectHelperInternal___FrameHandler3` at `0x140007C18`
- [BuildCatchObjectHelperInternal___FrameHandler4.md](BuildCatchObjectHelperInternal___FrameHandler4.md) — `BuildCatchObjectHelperInternal___FrameHandler4` at `0x140007E18`
- [write_double_translated_ansi_nolock.md](write_double_translated_ansi_nolock.md) — `write_double_translated_ansi_nolock` at `0x14000C50C`

</details>

## Low p-code

- **Original instructions:** `338`
- **P-code instructions (operations):** `1822`

<details>
<summary>Expand low p-code</summary>

### `0x1400072C0` `MOV RAX,RCX`

```text
RAX = COPY(RCX)
```

### `0x1400072C3` `LEA R10,[0x140000000]`

```text
R10 = COPY(0x140000000:8)
```

### `0x1400072CA` `CMP R8,0xf`

```text
unique_78E00:8 = COPY(R8)
CF = INT_LESS(unique_78E00:8, 0xF:8)
OF = INT_SBORROW(unique_78E00:8, 0xF:8)
unique_79000:8 = INT_SUB(unique_78E00:8, 0xF:8)
SF = INT_SLESS(unique_79000:8, 0x0:8)
ZF = INT_EQUAL(unique_79000:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79000:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400072CE` `JA 0x1400073e0`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x1400073E0]:8, unique_25400:1)
```

### `0x1400072D4` `NOP dword ptr [RAX + RAX*0x1]`

```text
unique_AB00:8 = INT_MULT(RAX, 0x1:8)
unique_AD00:8 = INT_ADD(RAX, unique_AB00:8)
```

### `0x1400072E0` `MOV R9D,dword ptr [R10 + R8*0x4 + 0x1d0b0]`

```text
unique_A700:8 = INT_ADD(0x1D0B0:8, R10)
unique_A800:8 = INT_MULT(R8, 0x4:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23D00:4 = LOAD(ram, unique_AA00:8)
R9D = COPY(unique_23D00:4)
R9 = INT_ZEXT(R9D)
```

### `0x1400072E8` `ADD R9,R10`

```text
CF = INT_CARRY(R9, R10)
OF = INT_SCARRY(R9, R10)
R9 = INT_ADD(R9, R10)
SF = INT_SLESS(R9, 0x0:8)
ZF = INT_EQUAL(R9, 0x0:8)
unique_58300:8 = INT_AND(R9, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400072EB` `JMP R9`

```text
BRANCHIND(R9)
```

### `0x1400072EE` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x1400072F0` `MOV R8,qword ptr [RDX]`

```text
unique_23E00:8 = LOAD(ram, RDX)
R8 = COPY(unique_23E00:8)
```

### `0x1400072F3` `MOV ECX,dword ptr [RDX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x8:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x1400072F6` `MOVZX R9D,word ptr [RDX + 0xc]`

```text
unique_8F00:8 = INT_ADD(RDX, 0xC:8)
unique_23C00:2 = LOAD(ram, unique_8F00:8)
R9D = INT_ZEXT(unique_23C00:2)
R9 = INT_ZEXT(R9D)
```

### `0x1400072FB` `MOVZX R10D,byte ptr [RDX + 0xe]`

```text
unique_8F00:8 = INT_ADD(RDX, 0xE:8)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
R10D = INT_ZEXT(unique_23B00:1)
R10 = INT_ZEXT(R10D)
```

### `0x140007300` `MOV qword ptr [RAX],R8`

```text
unique_D500:8 = COPY(R8)
STORE(ram, RAX, unique_D500:8)
```

### `0x140007303` `MOV dword ptr [RAX + 0x8],ECX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x8:8)
unique_D400:4 = COPY(ECX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x140007306` `MOV word ptr [RAX + 0xc],R9W`

```text
unique_8F00:8 = INT_ADD(RAX, 0xC:8)
unique_D300:2 = COPY(R9W)
STORE(ram, unique_8F00:8, unique_D300:2)
```

### `0x14000730B` `MOV byte ptr [RAX + 0xe],R10B`

```text
unique_8F00:8 = INT_ADD(RAX, 0xE:8)
unique_D200:1 = COPY(R10B)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x14000730F` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x140007310` `MOV R8,qword ptr [RDX]`

```text
unique_23E00:8 = LOAD(ram, RDX)
R8 = COPY(unique_23E00:8)
```

### `0x140007313` `MOVZX ECX,word ptr [RDX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x8:8)
unique_23C00:2 = LOAD(ram, unique_8F00:8)
ECX = INT_ZEXT(unique_23C00:2)
RCX = INT_ZEXT(ECX)
```

### `0x140007317` `MOVZX R9D,byte ptr [RDX + 0xa]`

```text
unique_8F00:8 = INT_ADD(RDX, 0xA:8)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
R9D = INT_ZEXT(unique_23B00:1)
R9 = INT_ZEXT(R9D)
```

### `0x14000731C` `MOV qword ptr [RAX],R8`

```text
unique_D500:8 = COPY(R8)
STORE(ram, RAX, unique_D500:8)
```

### `0x14000731F` `MOV word ptr [RAX + 0x8],CX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x8:8)
unique_D300:2 = COPY(CX)
STORE(ram, unique_8F00:8, unique_D300:2)
```

### `0x140007323` `MOV byte ptr [RAX + 0xa],R9B`

```text
unique_8F00:8 = INT_ADD(RAX, 0xA:8)
unique_D200:1 = COPY(R9B)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x140007327` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x140007328` `MOVZX ECX,word ptr [RDX]`

```text
unique_23C00:2 = LOAD(ram, RDX)
ECX = INT_ZEXT(unique_23C00:2)
RCX = INT_ZEXT(ECX)
```

### `0x14000732B` `MOV word ptr [RAX],CX`

```text
unique_D300:2 = COPY(CX)
STORE(ram, RAX, unique_D300:2)
```

### `0x14000732E` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x140007330` `MOV ECX,dword ptr [RDX]`

```text
unique_23D00:4 = LOAD(ram, RDX)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x140007332` `MOVZX R8D,word ptr [RDX + 0x4]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x4:8)
unique_23C00:2 = LOAD(ram, unique_8F00:8)
R8D = INT_ZEXT(unique_23C00:2)
R8 = INT_ZEXT(R8D)
```

### `0x140007337` `MOVZX R9D,byte ptr [RDX + 0x6]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x6:8)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
R9D = INT_ZEXT(unique_23B00:1)
R9 = INT_ZEXT(R9D)
```

### `0x14000733C` `MOV dword ptr [RAX],ECX`

```text
unique_D400:4 = COPY(ECX)
STORE(ram, RAX, unique_D400:4)
```

### `0x14000733E` `MOV word ptr [RAX + 0x4],R8W`

```text
unique_8F00:8 = INT_ADD(RAX, 0x4:8)
unique_D300:2 = COPY(R8W)
STORE(ram, unique_8F00:8, unique_D300:2)
```

### `0x140007343` `MOV byte ptr [RAX + 0x6],R9B`

```text
unique_8F00:8 = INT_ADD(RAX, 0x6:8)
unique_D200:1 = COPY(R9B)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x140007347` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x140007348` `MOV R8,qword ptr [RDX]`

```text
unique_23E00:8 = LOAD(ram, RDX)
R8 = COPY(unique_23E00:8)
```

### `0x14000734B` `MOV ECX,dword ptr [RDX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x8:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x14000734E` `MOVZX R9D,word ptr [RDX + 0xc]`

```text
unique_8F00:8 = INT_ADD(RDX, 0xC:8)
unique_23C00:2 = LOAD(ram, unique_8F00:8)
R9D = INT_ZEXT(unique_23C00:2)
R9 = INT_ZEXT(R9D)
```

### `0x140007353` `MOV qword ptr [RAX],R8`

```text
unique_D500:8 = COPY(R8)
STORE(ram, RAX, unique_D500:8)
```

### `0x140007356` `MOV dword ptr [RAX + 0x8],ECX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x8:8)
unique_D400:4 = COPY(ECX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x140007359` `MOV word ptr [RAX + 0xc],R9W`

```text
unique_8F00:8 = INT_ADD(RAX, 0xC:8)
unique_D300:2 = COPY(R9W)
STORE(ram, unique_8F00:8, unique_D300:2)
```

### `0x14000735E` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x14000735F` `MOVZX ECX,word ptr [RDX]`

```text
unique_23C00:2 = LOAD(ram, RDX)
ECX = INT_ZEXT(unique_23C00:2)
RCX = INT_ZEXT(ECX)
```

### `0x140007362` `MOVZX R8D,byte ptr [RDX + 0x2]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x2:8)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
R8D = INT_ZEXT(unique_23B00:1)
R8 = INT_ZEXT(R8D)
```

### `0x140007367` `MOV word ptr [RAX],CX`

```text
unique_D300:2 = COPY(CX)
STORE(ram, RAX, unique_D300:2)
```

### `0x14000736A` `MOV byte ptr [RAX + 0x2],R8B`

```text
unique_8F00:8 = INT_ADD(RAX, 0x2:8)
unique_D200:1 = COPY(R8B)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x14000736E` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x140007370` `MOV R8,qword ptr [RDX]`

```text
unique_23E00:8 = LOAD(ram, RDX)
R8 = COPY(unique_23E00:8)
```

### `0x140007373` `MOV ECX,dword ptr [RDX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x8:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x140007376` `MOVZX R9D,byte ptr [RDX + 0xc]`

```text
unique_8F00:8 = INT_ADD(RDX, 0xC:8)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
R9D = INT_ZEXT(unique_23B00:1)
R9 = INT_ZEXT(R9D)
```

### `0x14000737B` `MOV qword ptr [RAX],R8`

```text
unique_D500:8 = COPY(R8)
STORE(ram, RAX, unique_D500:8)
```

### `0x14000737E` `MOV dword ptr [RAX + 0x8],ECX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x8:8)
unique_D400:4 = COPY(ECX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x140007381` `MOV byte ptr [RAX + 0xc],R9B`

```text
unique_8F00:8 = INT_ADD(RAX, 0xC:8)
unique_D200:1 = COPY(R9B)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x140007385` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x140007386` `MOV R8,qword ptr [RDX]`

```text
unique_23E00:8 = LOAD(ram, RDX)
R8 = COPY(unique_23E00:8)
```

### `0x140007389` `MOVZX ECX,word ptr [RDX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x8:8)
unique_23C00:2 = LOAD(ram, unique_8F00:8)
ECX = INT_ZEXT(unique_23C00:2)
RCX = INT_ZEXT(ECX)
```

### `0x14000738D` `MOV qword ptr [RAX],R8`

```text
unique_D500:8 = COPY(R8)
STORE(ram, RAX, unique_D500:8)
```

### `0x140007390` `MOV word ptr [RAX + 0x8],CX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x8:8)
unique_D300:2 = COPY(CX)
STORE(ram, unique_8F00:8, unique_D300:2)
```

### `0x140007394` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x140007395` `MOV R8,qword ptr [RDX]`

```text
unique_23E00:8 = LOAD(ram, RDX)
R8 = COPY(unique_23E00:8)
```

### `0x140007398` `MOVZX ECX,byte ptr [RDX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x8:8)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
ECX = INT_ZEXT(unique_23B00:1)
RCX = INT_ZEXT(ECX)
```

### `0x14000739C` `MOV qword ptr [RAX],R8`

```text
unique_D500:8 = COPY(R8)
STORE(ram, RAX, unique_D500:8)
```

### `0x14000739F` `MOV byte ptr [RAX + 0x8],CL`

```text
unique_8F00:8 = INT_ADD(RAX, 0x8:8)
unique_D200:1 = COPY(CL)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x1400073A2` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x1400073A3` `MOV R8,qword ptr [RDX]`

```text
unique_23E00:8 = LOAD(ram, RDX)
R8 = COPY(unique_23E00:8)
```

### `0x1400073A6` `MOV ECX,dword ptr [RDX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x8:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x1400073A9` `MOV qword ptr [RAX],R8`

```text
unique_D500:8 = COPY(R8)
STORE(ram, RAX, unique_D500:8)
```

### `0x1400073AC` `MOV dword ptr [RAX + 0x8],ECX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x8:8)
unique_D400:4 = COPY(ECX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x1400073AF` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x1400073B0` `MOV ECX,dword ptr [RDX]`

```text
unique_23D00:4 = LOAD(ram, RDX)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x1400073B2` `MOVZX R8D,word ptr [RDX + 0x4]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x4:8)
unique_23C00:2 = LOAD(ram, unique_8F00:8)
R8D = INT_ZEXT(unique_23C00:2)
R8 = INT_ZEXT(R8D)
```

### `0x1400073B7` `MOV dword ptr [RAX],ECX`

```text
unique_D400:4 = COPY(ECX)
STORE(ram, RAX, unique_D400:4)
```

### `0x1400073B9` `MOV word ptr [RAX + 0x4],R8W`

```text
unique_8F00:8 = INT_ADD(RAX, 0x4:8)
unique_D300:2 = COPY(R8W)
STORE(ram, unique_8F00:8, unique_D300:2)
```

### `0x1400073BE` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x1400073BF` `MOV ECX,dword ptr [RDX]`

```text
unique_23D00:4 = LOAD(ram, RDX)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x1400073C1` `MOVZX R8D,byte ptr [RDX + 0x4]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x4:8)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
R8D = INT_ZEXT(unique_23B00:1)
R8 = INT_ZEXT(R8D)
```

### `0x1400073C6` `MOV dword ptr [RAX],ECX`

```text
unique_D400:4 = COPY(ECX)
STORE(ram, RAX, unique_D400:4)
```

### `0x1400073C8` `MOV byte ptr [RAX + 0x4],R8B`

```text
unique_8F00:8 = INT_ADD(RAX, 0x4:8)
unique_D200:1 = COPY(R8B)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x1400073CC` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x1400073CD` `MOV RCX,qword ptr [RDX]`

```text
unique_23E00:8 = LOAD(ram, RDX)
RCX = COPY(unique_23E00:8)
```

### `0x1400073D0` `MOV qword ptr [RAX],RCX`

```text
unique_D500:8 = COPY(RCX)
STORE(ram, RAX, unique_D500:8)
```

### `0x1400073D3` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x1400073D4` `MOVZX ECX,byte ptr [RDX]`

```text
unique_23B00:1 = LOAD(ram, RDX)
ECX = INT_ZEXT(unique_23B00:1)
RCX = INT_ZEXT(ECX)
```

### `0x1400073D7` `MOV byte ptr [RAX],CL`

```text
unique_D200:1 = COPY(CL)
STORE(ram, RAX, unique_D200:1)
```

### `0x1400073D9` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x1400073DA` `MOV ECX,dword ptr [RDX]`

```text
unique_23D00:4 = LOAD(ram, RDX)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x1400073DC` `MOV dword ptr [RAX],ECX`

```text
unique_D400:4 = COPY(ECX)
STORE(ram, RAX, unique_D400:4)
```

### `0x1400073DE` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x1400073E0` `CMP R8,0x20`

```text
unique_78E00:8 = COPY(R8)
CF = INT_LESS(unique_78E00:8, 0x20:8)
OF = INT_SBORROW(unique_78E00:8, 0x20:8)
unique_79000:8 = INT_SUB(unique_78E00:8, 0x20:8)
SF = INT_SLESS(unique_79000:8, 0x0:8)
ZF = INT_EQUAL(unique_79000:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79000:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400073E4` `JA 0x1400073fd`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x1400073FD]:8, unique_25400:1)
```

### `0x1400073E6` `MOVDQU XMM1, xmmword ptr [RDX]`

```text
unique_D700:16 = LOAD(ram, RDX)
XMM1 = COPY(unique_D700:16)
```

### `0x1400073EA` `MOVDQU XMM2, xmmword ptr [RDX + R8*0x1 + -0x10]`

```text
unique_9E00:8 = INT_ADD(0xFFFFFFFFFFFFFFF0:8, RDX)
unique_9F00:8 = INT_MULT(R8, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D700:16 = LOAD(ram, unique_A100:8)
XMM2 = COPY(unique_D700:16)
```

### `0x1400073F1` `MOVDQU xmmword ptr [RCX], XMM1`

```text
unique_D700:16 = COPY(XMM1)
STORE(ram, RCX, unique_D700:16)
```

### `0x1400073F5` `MOVDQU xmmword ptr [RCX + R8*0x1 + -0x10], XMM2`

```text
unique_9E00:8 = INT_ADD(0xFFFFFFFFFFFFFFF0:8, RCX)
unique_9F00:8 = INT_MULT(R8, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D700:16 = COPY(XMM2)
STORE(ram, unique_A100:8, unique_D700:16)
```

### `0x1400073FC` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x1400073FD` `CMP RDX,RCX`

```text
unique_7A900:8 = COPY(RCX)
CF = INT_LESS(RDX, unique_7A900:8)
OF = INT_SBORROW(RDX, unique_7A900:8)
unique_7AB00:8 = INT_SUB(RDX, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007400` `JNC 0x140007410`

```text
unique_24D00:1 = BOOL_NEGATE(CF)
CBRANCH(ram[0x140007410]:8, unique_24D00:1)
```

### `0x140007402` `LEA R9,[RDX + R8*0x1]`

```text
unique_9300:8 = INT_MULT(R8, 0x1:8)
unique_9500:8 = INT_ADD(RDX, unique_9300:8)
R9 = COPY(unique_9500:8)
```

### `0x140007406` `CMP RCX,R9`

```text
unique_7A900:8 = COPY(R9)
CF = INT_LESS(RCX, unique_7A900:8)
OF = INT_SBORROW(RCX, unique_7A900:8)
unique_7AB00:8 = INT_SUB(RCX, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007409` `JC 0x140007850`

```text
CBRANCH(ram[0x140007850]:8, CF)
```

### `0x14000740F` `NOP`

```text
<instruction has no p-code operations>
```

### `0x140007410` `CMP dword ptr [0x1400197f0],0x3`

```text
unique_78B00:4 = COPY(ram[0x1400197F0]:4)
CF = INT_LESS(unique_78B00:4, 0x3:4)
OF = INT_SBORROW(unique_78B00:4, 0x3:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x3:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007417` `JC 0x140007700`

```text
CBRANCH(ram[0x140007700]:8, CF)
```

### `0x14000741D` `CMP R8,0x2000`

```text
unique_78500:8 = COPY(R8)
CF = INT_LESS(unique_78500:8, 0x2000:8)
OF = INT_SBORROW(unique_78500:8, 0x2000:8)
unique_78700:8 = INT_SUB(unique_78500:8, 0x2000:8)
SF = INT_SLESS(unique_78700:8, 0x0:8)
ZF = INT_EQUAL(unique_78700:8, 0x0:8)
unique_58300:8 = INT_AND(unique_78700:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007424` `JBE 0x14000743c`

```text
unique_25100:1 = BOOL_OR(CF, ZF)
CBRANCH(ram[0x14000743C]:8, unique_25100:1)
```

### `0x140007426` `CMP R8,0x180000`

```text
unique_78500:8 = COPY(R8)
CF = INT_LESS(unique_78500:8, 0x180000:8)
OF = INT_SBORROW(unique_78500:8, 0x180000:8)
unique_78700:8 = INT_SUB(unique_78500:8, 0x180000:8)
SF = INT_SLESS(unique_78700:8, 0x0:8)
ZF = INT_EQUAL(unique_78700:8, 0x0:8)
unique_58300:8 = INT_AND(unique_78700:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000742D` `JA 0x14000743c`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x14000743C]:8, unique_25400:1)
```

### `0x14000742F` `TEST byte ptr [0x14001a5a4],0x2`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D2700:1 = INT_AND(ram[0x14001A5A4]:1, 0x2:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007436` `JNZ 0x1400072a0`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x1400072A0]:8, unique_24F00:1)
```

### `0x14000743C` `VMOVDQU YMM0, ymmword ptr [RDX]`

```text
unique_D800:32 = LOAD(ram, RDX)
ZMM0 = INT_ZEXT(unique_D800:32)
```

### `0x140007440` `VMOVDQU YMM5, ymmword ptr [RDX + R8*0x1 + -0x20]`

```text
unique_9E00:8 = INT_ADD(0xFFFFFFFFFFFFFFE0:8, RDX)
unique_9F00:8 = INT_MULT(R8, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D800:32 = LOAD(ram, unique_A100:8)
ZMM5 = INT_ZEXT(unique_D800:32)
```

### `0x140007447` `CMP R8,0x100`

```text
unique_78500:8 = COPY(R8)
CF = INT_LESS(unique_78500:8, 0x100:8)
OF = INT_SBORROW(unique_78500:8, 0x100:8)
unique_78700:8 = INT_SUB(unique_78500:8, 0x100:8)
SF = INT_SLESS(unique_78700:8, 0x0:8)
ZF = INT_EQUAL(unique_78700:8, 0x0:8)
unique_58300:8 = INT_AND(unique_78700:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000744E` `JBE 0x140007518`

```text
unique_25100:1 = BOOL_OR(CF, ZF)
CBRANCH(ram[0x140007518]:8, unique_25100:1)
```

### `0x140007454` `MOV R9,RCX`

```text
R9 = COPY(RCX)
```

### `0x140007457` `AND R9,0x1f`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R9 = INT_AND(R9, 0x1F:8)
SF = INT_SLESS(R9, 0x0:8)
ZF = INT_EQUAL(R9, 0x0:8)
unique_58300:8 = INT_AND(R9, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000745B` `SUB R9,0x20`

```text
CF = INT_LESS(R9, 0x20:8)
OF = INT_SBORROW(R9, 0x20:8)
R9 = INT_SUB(R9, 0x20:8)
SF = INT_SLESS(R9, 0x0:8)
ZF = INT_EQUAL(R9, 0x0:8)
unique_58300:8 = INT_AND(R9, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000745F` `SUB RCX,R9`

```text
CF = INT_LESS(RCX, R9)
OF = INT_SBORROW(RCX, R9)
RCX = INT_SUB(RCX, R9)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007462` `SUB RDX,R9`

```text
CF = INT_LESS(RDX, R9)
OF = INT_SBORROW(RDX, R9)
RDX = INT_SUB(RDX, R9)
SF = INT_SLESS(RDX, 0x0:8)
ZF = INT_EQUAL(RDX, 0x0:8)
unique_58300:8 = INT_AND(RDX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007465` `ADD R8,R9`

```text
CF = INT_CARRY(R8, R9)
OF = INT_SCARRY(R8, R9)
R8 = INT_ADD(R8, R9)
SF = INT_SLESS(R8, 0x0:8)
ZF = INT_EQUAL(R8, 0x0:8)
unique_58300:8 = INT_AND(R8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007468` `CMP R8,0x100`

```text
unique_78500:8 = COPY(R8)
CF = INT_LESS(unique_78500:8, 0x100:8)
OF = INT_SBORROW(unique_78500:8, 0x100:8)
unique_78700:8 = INT_SUB(unique_78500:8, 0x100:8)
SF = INT_SLESS(unique_78700:8, 0x0:8)
ZF = INT_EQUAL(unique_78700:8, 0x0:8)
unique_58300:8 = INT_AND(unique_78700:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000746F` `JBE 0x140007518`

```text
unique_25100:1 = BOOL_OR(CF, ZF)
CBRANCH(ram[0x140007518]:8, unique_25100:1)
```

### `0x140007475` `CMP R8,0x180000`

```text
unique_78500:8 = COPY(R8)
CF = INT_LESS(unique_78500:8, 0x180000:8)
OF = INT_SBORROW(unique_78500:8, 0x180000:8)
unique_78700:8 = INT_SUB(unique_78500:8, 0x180000:8)
SF = INT_SLESS(unique_78700:8, 0x0:8)
ZF = INT_EQUAL(unique_78700:8, 0x0:8)
unique_58300:8 = INT_AND(unique_78700:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000747C` `JA 0x1400075c0`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x1400075C0]:8, unique_25400:1)
```

### `0x140007482` `NOP dword ptr [RAX + RAX*0x1]`

```text
unique_AB00:8 = INT_MULT(RAX, 0x1:8)
unique_AD00:8 = INT_ADD(RAX, unique_AB00:8)
```

### `0x140007490` `VMOVDQU YMM1, ymmword ptr [RDX]`

```text
unique_D800:32 = LOAD(ram, RDX)
ZMM1 = INT_ZEXT(unique_D800:32)
```

### `0x140007494` `VMOVDQU YMM2, ymmword ptr [RDX + 0x20]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x20:8)
unique_D800:32 = LOAD(ram, unique_8F00:8)
ZMM2 = INT_ZEXT(unique_D800:32)
```

### `0x140007499` `VMOVDQU YMM3, ymmword ptr [RDX + 0x40]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x40:8)
unique_D800:32 = LOAD(ram, unique_8F00:8)
ZMM3 = INT_ZEXT(unique_D800:32)
```

### `0x14000749E` `VMOVDQU YMM4, ymmword ptr [RDX + 0x60]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x60:8)
unique_D800:32 = LOAD(ram, unique_8F00:8)
ZMM4 = INT_ZEXT(unique_D800:32)
```

### `0x1400074A3` `VMOVDQA ymmword ptr [RCX], YMM1`

```text
unique_D800:32 = COPY(YMM1)
STORE(ram, RCX, unique_D800:32)
```

### `0x1400074A7` `VMOVDQA ymmword ptr [RCX + 0x20], YMM2`

```text
unique_8F00:8 = INT_ADD(RCX, 0x20:8)
unique_D800:32 = COPY(YMM2)
STORE(ram, unique_8F00:8, unique_D800:32)
```

### `0x1400074AC` `VMOVDQA ymmword ptr [RCX + 0x40], YMM3`

```text
unique_8F00:8 = INT_ADD(RCX, 0x40:8)
unique_D800:32 = COPY(YMM3)
STORE(ram, unique_8F00:8, unique_D800:32)
```

### `0x1400074B1` `VMOVDQA ymmword ptr [RCX + 0x60], YMM4`

```text
unique_8F00:8 = INT_ADD(RCX, 0x60:8)
unique_D800:32 = COPY(YMM4)
STORE(ram, unique_8F00:8, unique_D800:32)
```

### `0x1400074B6` `VMOVDQU YMM1, ymmword ptr [RDX + 0x80]`

```text
unique_9100:8 = INT_ADD(RDX, 0x80:8)
unique_D800:32 = LOAD(ram, unique_9100:8)
ZMM1 = INT_ZEXT(unique_D800:32)
```

### `0x1400074BE` `VMOVDQU YMM2, ymmword ptr [RDX + 0xa0]`

```text
unique_9100:8 = INT_ADD(RDX, 0xA0:8)
unique_D800:32 = LOAD(ram, unique_9100:8)
ZMM2 = INT_ZEXT(unique_D800:32)
```

### `0x1400074C6` `VMOVDQU YMM3, ymmword ptr [RDX + 0xc0]`

```text
unique_9100:8 = INT_ADD(RDX, 0xC0:8)
unique_D800:32 = LOAD(ram, unique_9100:8)
ZMM3 = INT_ZEXT(unique_D800:32)
```

### `0x1400074CE` `VMOVDQU YMM4, ymmword ptr [RDX + 0xe0]`

```text
unique_9100:8 = INT_ADD(RDX, 0xE0:8)
unique_D800:32 = LOAD(ram, unique_9100:8)
ZMM4 = INT_ZEXT(unique_D800:32)
```

### `0x1400074D6` `VMOVDQA ymmword ptr [RCX + 0x80], YMM1`

```text
unique_9100:8 = INT_ADD(RCX, 0x80:8)
unique_D800:32 = COPY(YMM1)
STORE(ram, unique_9100:8, unique_D800:32)
```

### `0x1400074DE` `VMOVDQA ymmword ptr [RCX + 0xa0], YMM2`

```text
unique_9100:8 = INT_ADD(RCX, 0xA0:8)
unique_D800:32 = COPY(YMM2)
STORE(ram, unique_9100:8, unique_D800:32)
```

### `0x1400074E6` `VMOVDQA ymmword ptr [RCX + 0xc0], YMM3`

```text
unique_9100:8 = INT_ADD(RCX, 0xC0:8)
unique_D800:32 = COPY(YMM3)
STORE(ram, unique_9100:8, unique_D800:32)
```

### `0x1400074EE` `VMOVDQA ymmword ptr [RCX + 0xe0], YMM4`

```text
unique_9100:8 = INT_ADD(RCX, 0xE0:8)
unique_D800:32 = COPY(YMM4)
STORE(ram, unique_9100:8, unique_D800:32)
```

### `0x1400074F6` `ADD RCX,0x100`

```text
CF = INT_CARRY(RCX, 0x100:8)
OF = INT_SCARRY(RCX, 0x100:8)
RCX = INT_ADD(RCX, 0x100:8)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400074FD` `ADD RDX,0x100`

```text
CF = INT_CARRY(RDX, 0x100:8)
OF = INT_SCARRY(RDX, 0x100:8)
RDX = INT_ADD(RDX, 0x100:8)
SF = INT_SLESS(RDX, 0x0:8)
ZF = INT_EQUAL(RDX, 0x0:8)
unique_58300:8 = INT_AND(RDX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007504` `SUB R8,0x100`

```text
CF = INT_LESS(R8, 0x100:8)
OF = INT_SBORROW(R8, 0x100:8)
R8 = INT_SUB(R8, 0x100:8)
SF = INT_SLESS(R8, 0x0:8)
ZF = INT_EQUAL(R8, 0x0:8)
unique_58300:8 = INT_AND(R8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000750B` `CMP R8,0x100`

```text
unique_78500:8 = COPY(R8)
CF = INT_LESS(unique_78500:8, 0x100:8)
OF = INT_SBORROW(unique_78500:8, 0x100:8)
unique_78700:8 = INT_SUB(unique_78500:8, 0x100:8)
SF = INT_SLESS(unique_78700:8, 0x0:8)
ZF = INT_EQUAL(unique_78700:8, 0x0:8)
unique_58300:8 = INT_AND(unique_78700:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007512` `JNC 0x140007490`

```text
unique_24D00:1 = BOOL_NEGATE(CF)
CBRANCH(ram[0x140007490]:8, unique_24D00:1)
```

### `0x140007518` `LEA R9,[R8 + 0x1f]`

```text
unique_8F00:8 = INT_ADD(R8, 0x1F:8)
R9 = COPY(unique_8F00:8)
```

### `0x14000751C` `AND R9,-0x20`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R9 = INT_AND(R9, 0xFFFFFFFFFFFFFFE0:8)
SF = INT_SLESS(R9, 0x0:8)
ZF = INT_EQUAL(R9, 0x0:8)
unique_58300:8 = INT_AND(R9, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007520` `MOV R11,R9`

```text
R11 = COPY(R9)
```

### `0x140007523` `SHR R11,0x5`

```text
unique_CF800:4 = INT_AND(0x5:4, 0x3F:4)
unique_CF900:8 = COPY(R11)
R11 = INT_RIGHT(R11, unique_CF800:4)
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
unique_58A00:1 = INT_SLESS(R11, 0x0:8)
unique_58B00:1 = BOOL_NEGATE(unique_58800:1)
unique_58C00:1 = INT_AND(unique_58B00:1, SF)
unique_58D00:1 = INT_AND(unique_58800:1, unique_58A00:1)
SF = INT_OR(unique_58C00:1, unique_58D00:1)
unique_59000:1 = INT_EQUAL(R11, 0x0:8)
unique_59100:1 = BOOL_NEGATE(unique_58800:1)
unique_59200:1 = INT_AND(unique_59100:1, ZF)
unique_59300:1 = INT_AND(unique_58800:1, unique_59000:1)
ZF = INT_OR(unique_59200:1, unique_59300:1)
unique_59500:8 = INT_AND(R11, 0xFF:8)
unique_59600:1 = POPCOUNT(unique_59500:8)
unique_59700:1 = INT_AND(unique_59600:1, 0x1:1)
unique_59900:1 = INT_EQUAL(unique_59700:1, 0x0:1)
unique_59A00:1 = BOOL_NEGATE(unique_58800:1)
unique_59B00:1 = INT_AND(unique_59A00:1, PF)
unique_59C00:1 = INT_AND(unique_58800:1, unique_59900:1)
PF = INT_OR(unique_59B00:1, unique_59C00:1)
```

### `0x140007527` `MOV R11D,dword ptr [R10 + R11*0x4 + 0x1d0f0]`

```text
unique_A700:8 = INT_ADD(0x1D0F0:8, R10)
unique_A800:8 = INT_MULT(R11, 0x4:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23D00:4 = LOAD(ram, unique_AA00:8)
R11D = COPY(unique_23D00:4)
R11 = INT_ZEXT(R11D)
```

### `0x14000752F` `ADD R11,R10`

```text
CF = INT_CARRY(R11, R10)
OF = INT_SCARRY(R11, R10)
R11 = INT_ADD(R11, R10)
SF = INT_SLESS(R11, 0x0:8)
ZF = INT_EQUAL(R11, 0x0:8)
unique_58300:8 = INT_AND(R11, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007532` `JMP R11`

```text
BRANCHIND(R11)
```

### `0x140007535` `VMOVDQU YMM1, ymmword ptr [RDX + R9*0x1 + -0x100]`

```text
unique_A700:8 = INT_ADD(0xFFFFFFFFFFFFFF00:8, RDX)
unique_A800:8 = INT_MULT(R9, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_D800:32 = LOAD(ram, unique_AA00:8)
ZMM1 = INT_ZEXT(unique_D800:32)
```

### `0x14000753F` `VMOVDQU ymmword ptr [RCX + R9*0x1 + -0x100], YMM1`

```text
unique_A700:8 = INT_ADD(0xFFFFFFFFFFFFFF00:8, RCX)
unique_A800:8 = INT_MULT(R9, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_D800:32 = COPY(YMM1)
STORE(ram, unique_AA00:8, unique_D800:32)
```

### `0x140007549` `VMOVDQU YMM1, ymmword ptr [RDX + R9*0x1 + -0xe0]`

```text
unique_A700:8 = INT_ADD(0xFFFFFFFFFFFFFF20:8, RDX)
unique_A800:8 = INT_MULT(R9, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_D800:32 = LOAD(ram, unique_AA00:8)
ZMM1 = INT_ZEXT(unique_D800:32)
```

### `0x140007553` `VMOVDQU ymmword ptr [RCX + R9*0x1 + -0xe0], YMM1`

```text
unique_A700:8 = INT_ADD(0xFFFFFFFFFFFFFF20:8, RCX)
unique_A800:8 = INT_MULT(R9, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_D800:32 = COPY(YMM1)
STORE(ram, unique_AA00:8, unique_D800:32)
```

### `0x14000755D` `VMOVDQU YMM1, ymmword ptr [RDX + R9*0x1 + -0xc0]`

```text
unique_A700:8 = INT_ADD(0xFFFFFFFFFFFFFF40:8, RDX)
unique_A800:8 = INT_MULT(R9, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_D800:32 = LOAD(ram, unique_AA00:8)
ZMM1 = INT_ZEXT(unique_D800:32)
```

### `0x140007567` `VMOVDQU ymmword ptr [RCX + R9*0x1 + -0xc0], YMM1`

```text
unique_A700:8 = INT_ADD(0xFFFFFFFFFFFFFF40:8, RCX)
unique_A800:8 = INT_MULT(R9, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_D800:32 = COPY(YMM1)
STORE(ram, unique_AA00:8, unique_D800:32)
```

### `0x140007571` `VMOVDQU YMM1, ymmword ptr [RDX + R9*0x1 + -0xa0]`

```text
unique_A700:8 = INT_ADD(0xFFFFFFFFFFFFFF60:8, RDX)
unique_A800:8 = INT_MULT(R9, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_D800:32 = LOAD(ram, unique_AA00:8)
ZMM1 = INT_ZEXT(unique_D800:32)
```

### `0x14000757B` `VMOVDQU ymmword ptr [RCX + R9*0x1 + -0xa0], YMM1`

```text
unique_A700:8 = INT_ADD(0xFFFFFFFFFFFFFF60:8, RCX)
unique_A800:8 = INT_MULT(R9, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_D800:32 = COPY(YMM1)
STORE(ram, unique_AA00:8, unique_D800:32)
```

### `0x140007585` `VMOVDQU YMM1, ymmword ptr [RDX + R9*0x1 + -0x80]`

```text
unique_9E00:8 = INT_ADD(0xFFFFFFFFFFFFFF80:8, RDX)
unique_9F00:8 = INT_MULT(R9, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D800:32 = LOAD(ram, unique_A100:8)
ZMM1 = INT_ZEXT(unique_D800:32)
```

### `0x14000758C` `VMOVDQU ymmword ptr [RCX + R9*0x1 + -0x80], YMM1`

```text
unique_9E00:8 = INT_ADD(0xFFFFFFFFFFFFFF80:8, RCX)
unique_9F00:8 = INT_MULT(R9, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D800:32 = COPY(YMM1)
STORE(ram, unique_A100:8, unique_D800:32)
```

### `0x140007593` `VMOVDQU YMM1, ymmword ptr [RDX + R9*0x1 + -0x60]`

```text
unique_9E00:8 = INT_ADD(0xFFFFFFFFFFFFFFA0:8, RDX)
unique_9F00:8 = INT_MULT(R9, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D800:32 = LOAD(ram, unique_A100:8)
ZMM1 = INT_ZEXT(unique_D800:32)
```

### `0x14000759A` `VMOVDQU ymmword ptr [RCX + R9*0x1 + -0x60], YMM1`

```text
unique_9E00:8 = INT_ADD(0xFFFFFFFFFFFFFFA0:8, RCX)
unique_9F00:8 = INT_MULT(R9, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D800:32 = COPY(YMM1)
STORE(ram, unique_A100:8, unique_D800:32)
```

### `0x1400075A1` `VMOVDQU YMM1, ymmword ptr [RDX + R9*0x1 + -0x40]`

```text
unique_9E00:8 = INT_ADD(0xFFFFFFFFFFFFFFC0:8, RDX)
unique_9F00:8 = INT_MULT(R9, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D800:32 = LOAD(ram, unique_A100:8)
ZMM1 = INT_ZEXT(unique_D800:32)
```

### `0x1400075A8` `VMOVDQU ymmword ptr [RCX + R9*0x1 + -0x40], YMM1`

```text
unique_9E00:8 = INT_ADD(0xFFFFFFFFFFFFFFC0:8, RCX)
unique_9F00:8 = INT_MULT(R9, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D800:32 = COPY(YMM1)
STORE(ram, unique_A100:8, unique_D800:32)
```

### `0x1400075AF` `VMOVDQU ymmword ptr [RCX + R8*0x1 + -0x20], YMM5`

```text
unique_9E00:8 = INT_ADD(0xFFFFFFFFFFFFFFE0:8, RCX)
unique_9F00:8 = INT_MULT(R8, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D800:32 = COPY(YMM5)
STORE(ram, unique_A100:8, unique_D800:32)
```

### `0x1400075B6` `VMOVDQU ymmword ptr [RAX], YMM0`

```text
unique_D800:32 = COPY(YMM0)
STORE(ram, RAX, unique_D800:32)
```

### `0x1400075BA` `VZEROUPPER`

```text
YMM0_H = COPY(0x0:8)
YMM0_H = COPY(0x0:8)
register[0x1220]:8 = COPY(0x0:8)
register[0x1228]:8 = COPY(0x0:8)
register[0x1230]:8 = COPY(0x0:8)
register[0x1238]:8 = COPY(0x0:8)
YMM1_H = COPY(0x0:8)
YMM1_H = COPY(0x0:8)
register[0x1260]:8 = COPY(0x0:8)
register[0x1268]:8 = COPY(0x0:8)
register[0x1270]:8 = COPY(0x0:8)
register[0x1278]:8 = COPY(0x0:8)
YMM2_H = COPY(0x0:8)
YMM2_H = COPY(0x0:8)
register[0x12A0]:8 = COPY(0x0:8)
register[0x12A8]:8 = COPY(0x0:8)
register[0x12B0]:8 = COPY(0x0:8)
register[0x12B8]:8 = COPY(0x0:8)
YMM3_H = COPY(0x0:8)
YMM3_H = COPY(0x0:8)
register[0x12E0]:8 = COPY(0x0:8)
register[0x12E8]:8 = COPY(0x0:8)
register[0x12F0]:8 = COPY(0x0:8)
register[0x12F8]:8 = COPY(0x0:8)
YMM4_H = COPY(0x0:8)
YMM4_H = COPY(0x0:8)
register[0x1320]:8 = COPY(0x0:8)
register[0x1328]:8 = COPY(0x0:8)
register[0x1330]:8 = COPY(0x0:8)
register[0x1338]:8 = COPY(0x0:8)
YMM5_H = COPY(0x0:8)
YMM5_H = COPY(0x0:8)
register[0x1360]:8 = COPY(0x0:8)
register[0x1368]:8 = COPY(0x0:8)
register[0x1370]:8 = COPY(0x0:8)
register[0x1378]:8 = COPY(0x0:8)
YMM6_H = COPY(0x0:8)
YMM6_H = COPY(0x0:8)
register[0x13A0]:8 = COPY(0x0:8)
register[0x13A8]:8 = COPY(0x0:8)
register[0x13B0]:8 = COPY(0x0:8)
register[0x13B8]:8 = COPY(0x0:8)
YMM7_H = COPY(0x0:8)
YMM7_H = COPY(0x0:8)
register[0x13E0]:8 = COPY(0x0:8)
register[0x13E8]:8 = COPY(0x0:8)
register[0x13F0]:8 = COPY(0x0:8)
register[0x13F8]:8 = COPY(0x0:8)
YMM8_H = COPY(0x0:8)
YMM8_H = COPY(0x0:8)
register[0x1420]:8 = COPY(0x0:8)
register[0x1428]:8 = COPY(0x0:8)
register[0x1430]:8 = COPY(0x0:8)
register[0x1438]:8 = COPY(0x0:8)
YMM9_H = COPY(0x0:8)
YMM9_H = COPY(0x0:8)
register[0x1460]:8 = COPY(0x0:8)
register[0x1468]:8 = COPY(0x0:8)
register[0x1470]:8 = COPY(0x0:8)
register[0x1478]:8 = COPY(0x0:8)
YMM10_H = COPY(0x0:8)
YMM10_H = COPY(0x0:8)
register[0x14A0]:8 = COPY(0x0:8)
register[0x14A8]:8 = COPY(0x0:8)
register[0x14B0]:8 = COPY(0x0:8)
register[0x14B8]:8 = COPY(0x0:8)
YMM11_H = COPY(0x0:8)
YMM11_H = COPY(0x0:8)
register[0x14E0]:8 = COPY(0x0:8)
register[0x14E8]:8 = COPY(0x0:8)
register[0x14F0]:8 = COPY(0x0:8)
register[0x14F8]:8 = COPY(0x0:8)
YMM12_H = COPY(0x0:8)
YMM12_H = COPY(0x0:8)
register[0x1520]:8 = COPY(0x0:8)
register[0x1528]:8 = COPY(0x0:8)
register[0x1530]:8 = COPY(0x0:8)
register[0x1538]:8 = COPY(0x0:8)
YMM13_H = COPY(0x0:8)
YMM13_H = COPY(0x0:8)
register[0x1560]:8 = COPY(0x0:8)
register[0x1568]:8 = COPY(0x0:8)
register[0x1570]:8 = COPY(0x0:8)
register[0x1578]:8 = COPY(0x0:8)
YMM14_H = COPY(0x0:8)
YMM14_H = COPY(0x0:8)
register[0x15A0]:8 = COPY(0x0:8)
register[0x15A8]:8 = COPY(0x0:8)
register[0x15B0]:8 = COPY(0x0:8)
register[0x15B8]:8 = COPY(0x0:8)
YMM15_H = COPY(0x0:8)
YMM15_H = COPY(0x0:8)
register[0x15E0]:8 = COPY(0x0:8)
register[0x15E8]:8 = COPY(0x0:8)
register[0x15F0]:8 = COPY(0x0:8)
register[0x15F8]:8 = COPY(0x0:8)
```

### `0x1400075BD` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x1400075C0` `VMOVDQU YMM1, ymmword ptr [RDX]`

```text
unique_D800:32 = LOAD(ram, RDX)
ZMM1 = INT_ZEXT(unique_D800:32)
```

### `0x1400075C4` `VMOVDQU YMM2, ymmword ptr [RDX + 0x20]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x20:8)
unique_D800:32 = LOAD(ram, unique_8F00:8)
ZMM2 = INT_ZEXT(unique_D800:32)
```

### `0x1400075C9` `VMOVDQU YMM3, ymmword ptr [RDX + 0x40]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x40:8)
unique_D800:32 = LOAD(ram, unique_8F00:8)
ZMM3 = INT_ZEXT(unique_D800:32)
```

### `0x1400075CE` `VMOVDQU YMM4, ymmword ptr [RDX + 0x60]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x60:8)
unique_D800:32 = LOAD(ram, unique_8F00:8)
ZMM4 = INT_ZEXT(unique_D800:32)
```

### `0x1400075D3` `VMOVNTDQ ymmword ptr [RCX], YMM1`

```text
unique_D800:32 = CALLOTHER(0x14F:4, YMM1)
STORE(ram, RCX, unique_D800:32)
```

### `0x1400075D7` `VMOVNTDQ ymmword ptr [RCX + 0x20], YMM2`

```text
unique_8F00:8 = INT_ADD(RCX, 0x20:8)
unique_D800:32 = CALLOTHER(0x14F:4, YMM2)
STORE(ram, unique_8F00:8, unique_D800:32)
```

### `0x1400075DC` `VMOVNTDQ ymmword ptr [RCX + 0x40], YMM3`

```text
unique_8F00:8 = INT_ADD(RCX, 0x40:8)
unique_D800:32 = CALLOTHER(0x14F:4, YMM3)
STORE(ram, unique_8F00:8, unique_D800:32)
```

### `0x1400075E1` `VMOVNTDQ ymmword ptr [RCX + 0x60], YMM4`

```text
unique_8F00:8 = INT_ADD(RCX, 0x60:8)
unique_D800:32 = CALLOTHER(0x14F:4, YMM4)
STORE(ram, unique_8F00:8, unique_D800:32)
```

### `0x1400075E6` `VMOVDQU YMM1, ymmword ptr [RDX + 0x80]`

```text
unique_9100:8 = INT_ADD(RDX, 0x80:8)
unique_D800:32 = LOAD(ram, unique_9100:8)
ZMM1 = INT_ZEXT(unique_D800:32)
```

### `0x1400075EE` `VMOVDQU YMM2, ymmword ptr [RDX + 0xa0]`

```text
unique_9100:8 = INT_ADD(RDX, 0xA0:8)
unique_D800:32 = LOAD(ram, unique_9100:8)
ZMM2 = INT_ZEXT(unique_D800:32)
```

### `0x1400075F6` `VMOVDQU YMM3, ymmword ptr [RDX + 0xc0]`

```text
unique_9100:8 = INT_ADD(RDX, 0xC0:8)
unique_D800:32 = LOAD(ram, unique_9100:8)
ZMM3 = INT_ZEXT(unique_D800:32)
```

### `0x1400075FE` `VMOVDQU YMM4, ymmword ptr [RDX + 0xe0]`

```text
unique_9100:8 = INT_ADD(RDX, 0xE0:8)
unique_D800:32 = LOAD(ram, unique_9100:8)
ZMM4 = INT_ZEXT(unique_D800:32)
```

### `0x140007606` `VMOVNTDQ ymmword ptr [RCX + 0x80], YMM1`

```text
unique_9100:8 = INT_ADD(RCX, 0x80:8)
unique_D800:32 = CALLOTHER(0x14F:4, YMM1)
STORE(ram, unique_9100:8, unique_D800:32)
```

### `0x14000760E` `VMOVNTDQ ymmword ptr [RCX + 0xa0], YMM2`

```text
unique_9100:8 = INT_ADD(RCX, 0xA0:8)
unique_D800:32 = CALLOTHER(0x14F:4, YMM2)
STORE(ram, unique_9100:8, unique_D800:32)
```

### `0x140007616` `VMOVNTDQ ymmword ptr [RCX + 0xc0], YMM3`

```text
unique_9100:8 = INT_ADD(RCX, 0xC0:8)
unique_D800:32 = CALLOTHER(0x14F:4, YMM3)
STORE(ram, unique_9100:8, unique_D800:32)
```

### `0x14000761E` `VMOVNTDQ ymmword ptr [RCX + 0xe0], YMM4`

```text
unique_9100:8 = INT_ADD(RCX, 0xE0:8)
unique_D800:32 = CALLOTHER(0x14F:4, YMM4)
STORE(ram, unique_9100:8, unique_D800:32)
```

### `0x140007626` `ADD RCX,0x100`

```text
CF = INT_CARRY(RCX, 0x100:8)
OF = INT_SCARRY(RCX, 0x100:8)
RCX = INT_ADD(RCX, 0x100:8)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000762D` `ADD RDX,0x100`

```text
CF = INT_CARRY(RDX, 0x100:8)
OF = INT_SCARRY(RDX, 0x100:8)
RDX = INT_ADD(RDX, 0x100:8)
SF = INT_SLESS(RDX, 0x0:8)
ZF = INT_EQUAL(RDX, 0x0:8)
unique_58300:8 = INT_AND(RDX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007634` `SUB R8,0x100`

```text
CF = INT_LESS(R8, 0x100:8)
OF = INT_SBORROW(R8, 0x100:8)
R8 = INT_SUB(R8, 0x100:8)
SF = INT_SLESS(R8, 0x0:8)
ZF = INT_EQUAL(R8, 0x0:8)
unique_58300:8 = INT_AND(R8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000763B` `CMP R8,0x100`

```text
unique_78500:8 = COPY(R8)
CF = INT_LESS(unique_78500:8, 0x100:8)
OF = INT_SBORROW(unique_78500:8, 0x100:8)
unique_78700:8 = INT_SUB(unique_78500:8, 0x100:8)
SF = INT_SLESS(unique_78700:8, 0x0:8)
ZF = INT_EQUAL(unique_78700:8, 0x0:8)
unique_58300:8 = INT_AND(unique_78700:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007642` `JNC 0x1400075c0`

```text
unique_24D00:1 = BOOL_NEGATE(CF)
CBRANCH(ram[0x1400075C0]:8, unique_24D00:1)
```

### `0x140007648` `LEA R9,[R8 + 0x1f]`

```text
unique_8F00:8 = INT_ADD(R8, 0x1F:8)
R9 = COPY(unique_8F00:8)
```

### `0x14000764C` `AND R9,-0x20`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R9 = INT_AND(R9, 0xFFFFFFFFFFFFFFE0:8)
SF = INT_SLESS(R9, 0x0:8)
ZF = INT_EQUAL(R9, 0x0:8)
unique_58300:8 = INT_AND(R9, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007650` `MOV R11,R9`

```text
R11 = COPY(R9)
```

### `0x140007653` `SHR R11,0x5`

```text
unique_CF800:4 = INT_AND(0x5:4, 0x3F:4)
unique_CF900:8 = COPY(R11)
R11 = INT_RIGHT(R11, unique_CF800:4)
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
unique_58A00:1 = INT_SLESS(R11, 0x0:8)
unique_58B00:1 = BOOL_NEGATE(unique_58800:1)
unique_58C00:1 = INT_AND(unique_58B00:1, SF)
unique_58D00:1 = INT_AND(unique_58800:1, unique_58A00:1)
SF = INT_OR(unique_58C00:1, unique_58D00:1)
unique_59000:1 = INT_EQUAL(R11, 0x0:8)
unique_59100:1 = BOOL_NEGATE(unique_58800:1)
unique_59200:1 = INT_AND(unique_59100:1, ZF)
unique_59300:1 = INT_AND(unique_58800:1, unique_59000:1)
ZF = INT_OR(unique_59200:1, unique_59300:1)
unique_59500:8 = INT_AND(R11, 0xFF:8)
unique_59600:1 = POPCOUNT(unique_59500:8)
unique_59700:1 = INT_AND(unique_59600:1, 0x1:1)
unique_59900:1 = INT_EQUAL(unique_59700:1, 0x0:1)
unique_59A00:1 = BOOL_NEGATE(unique_58800:1)
unique_59B00:1 = INT_AND(unique_59A00:1, PF)
unique_59C00:1 = INT_AND(unique_58800:1, unique_59900:1)
PF = INT_OR(unique_59B00:1, unique_59C00:1)
```

### `0x140007657` `MOV R11D,dword ptr [R10 + R11*0x4 + 0x1d114]`

```text
unique_A700:8 = INT_ADD(0x1D114:8, R10)
unique_A800:8 = INT_MULT(R11, 0x4:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23D00:4 = LOAD(ram, unique_AA00:8)
R11D = COPY(unique_23D00:4)
R11 = INT_ZEXT(R11D)
```

### `0x14000765F` `ADD R11,R10`

```text
CF = INT_CARRY(R11, R10)
OF = INT_SCARRY(R11, R10)
R11 = INT_ADD(R11, R10)
SF = INT_SLESS(R11, 0x0:8)
ZF = INT_EQUAL(R11, 0x0:8)
unique_58300:8 = INT_AND(R11, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007662` `JMP R11`

```text
BRANCHIND(R11)
```

### `0x140007665` `VMOVDQU YMM1, ymmword ptr [RDX + R9*0x1 + -0x100]`

```text
unique_A700:8 = INT_ADD(0xFFFFFFFFFFFFFF00:8, RDX)
unique_A800:8 = INT_MULT(R9, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_D800:32 = LOAD(ram, unique_AA00:8)
ZMM1 = INT_ZEXT(unique_D800:32)
```

### `0x14000766F` `VMOVNTDQ ymmword ptr [RCX + R9*0x1 + -0x100], YMM1`

```text
unique_A700:8 = INT_ADD(0xFFFFFFFFFFFFFF00:8, RCX)
unique_A800:8 = INT_MULT(R9, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_D800:32 = CALLOTHER(0x14F:4, YMM1)
STORE(ram, unique_AA00:8, unique_D800:32)
```

### `0x140007679` `VMOVDQU YMM1, ymmword ptr [RDX + R9*0x1 + -0xe0]`

```text
unique_A700:8 = INT_ADD(0xFFFFFFFFFFFFFF20:8, RDX)
unique_A800:8 = INT_MULT(R9, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_D800:32 = LOAD(ram, unique_AA00:8)
ZMM1 = INT_ZEXT(unique_D800:32)
```

### `0x140007683` `VMOVNTDQ ymmword ptr [RCX + R9*0x1 + -0xe0], YMM1`

```text
unique_A700:8 = INT_ADD(0xFFFFFFFFFFFFFF20:8, RCX)
unique_A800:8 = INT_MULT(R9, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_D800:32 = CALLOTHER(0x14F:4, YMM1)
STORE(ram, unique_AA00:8, unique_D800:32)
```

### `0x14000768D` `VMOVDQU YMM1, ymmword ptr [RDX + R9*0x1 + -0xc0]`

```text
unique_A700:8 = INT_ADD(0xFFFFFFFFFFFFFF40:8, RDX)
unique_A800:8 = INT_MULT(R9, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_D800:32 = LOAD(ram, unique_AA00:8)
ZMM1 = INT_ZEXT(unique_D800:32)
```

### `0x140007697` `VMOVNTDQ ymmword ptr [RCX + R9*0x1 + -0xc0], YMM1`

```text
unique_A700:8 = INT_ADD(0xFFFFFFFFFFFFFF40:8, RCX)
unique_A800:8 = INT_MULT(R9, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_D800:32 = CALLOTHER(0x14F:4, YMM1)
STORE(ram, unique_AA00:8, unique_D800:32)
```

### `0x1400076A1` `VMOVDQU YMM1, ymmword ptr [RDX + R9*0x1 + -0xa0]`

```text
unique_A700:8 = INT_ADD(0xFFFFFFFFFFFFFF60:8, RDX)
unique_A800:8 = INT_MULT(R9, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_D800:32 = LOAD(ram, unique_AA00:8)
ZMM1 = INT_ZEXT(unique_D800:32)
```

### `0x1400076AB` `VMOVNTDQ ymmword ptr [RCX + R9*0x1 + -0xa0], YMM1`

```text
unique_A700:8 = INT_ADD(0xFFFFFFFFFFFFFF60:8, RCX)
unique_A800:8 = INT_MULT(R9, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_D800:32 = CALLOTHER(0x14F:4, YMM1)
STORE(ram, unique_AA00:8, unique_D800:32)
```

### `0x1400076B5` `VMOVDQU YMM1, ymmword ptr [RDX + R9*0x1 + -0x80]`

```text
unique_9E00:8 = INT_ADD(0xFFFFFFFFFFFFFF80:8, RDX)
unique_9F00:8 = INT_MULT(R9, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D800:32 = LOAD(ram, unique_A100:8)
ZMM1 = INT_ZEXT(unique_D800:32)
```

### `0x1400076BC` `VMOVNTDQ ymmword ptr [RCX + R9*0x1 + -0x80], YMM1`

```text
unique_9E00:8 = INT_ADD(0xFFFFFFFFFFFFFF80:8, RCX)
unique_9F00:8 = INT_MULT(R9, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D800:32 = CALLOTHER(0x14F:4, YMM1)
STORE(ram, unique_A100:8, unique_D800:32)
```

### `0x1400076C3` `VMOVDQU YMM1, ymmword ptr [RDX + R9*0x1 + -0x60]`

```text
unique_9E00:8 = INT_ADD(0xFFFFFFFFFFFFFFA0:8, RDX)
unique_9F00:8 = INT_MULT(R9, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D800:32 = LOAD(ram, unique_A100:8)
ZMM1 = INT_ZEXT(unique_D800:32)
```

### `0x1400076CA` `VMOVNTDQ ymmword ptr [RCX + R9*0x1 + -0x60], YMM1`

```text
unique_9E00:8 = INT_ADD(0xFFFFFFFFFFFFFFA0:8, RCX)
unique_9F00:8 = INT_MULT(R9, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D800:32 = CALLOTHER(0x14F:4, YMM1)
STORE(ram, unique_A100:8, unique_D800:32)
```

### `0x1400076D1` `VMOVDQU YMM1, ymmword ptr [RDX + R9*0x1 + -0x40]`

```text
unique_9E00:8 = INT_ADD(0xFFFFFFFFFFFFFFC0:8, RDX)
unique_9F00:8 = INT_MULT(R9, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D800:32 = LOAD(ram, unique_A100:8)
ZMM1 = INT_ZEXT(unique_D800:32)
```

### `0x1400076D8` `VMOVNTDQ ymmword ptr [RCX + R9*0x1 + -0x40], YMM1`

```text
unique_9E00:8 = INT_ADD(0xFFFFFFFFFFFFFFC0:8, RCX)
unique_9F00:8 = INT_MULT(R9, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D800:32 = CALLOTHER(0x14F:4, YMM1)
STORE(ram, unique_A100:8, unique_D800:32)
```

### `0x1400076DF` `VMOVDQU ymmword ptr [RCX + R8*0x1 + -0x20], YMM5`

```text
unique_9E00:8 = INT_ADD(0xFFFFFFFFFFFFFFE0:8, RCX)
unique_9F00:8 = INT_MULT(R8, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D800:32 = COPY(YMM5)
STORE(ram, unique_A100:8, unique_D800:32)
```

### `0x1400076E6` `VMOVDQU ymmword ptr [RAX], YMM0`

```text
unique_D800:32 = COPY(YMM0)
STORE(ram, RAX, unique_D800:32)
```

### `0x1400076EA` `SFENCE`

```text
<instruction has no p-code operations>
```

### `0x1400076ED` `VZEROUPPER`

```text
YMM0_H = COPY(0x0:8)
YMM0_H = COPY(0x0:8)
register[0x1220]:8 = COPY(0x0:8)
register[0x1228]:8 = COPY(0x0:8)
register[0x1230]:8 = COPY(0x0:8)
register[0x1238]:8 = COPY(0x0:8)
YMM1_H = COPY(0x0:8)
YMM1_H = COPY(0x0:8)
register[0x1260]:8 = COPY(0x0:8)
register[0x1268]:8 = COPY(0x0:8)
register[0x1270]:8 = COPY(0x0:8)
register[0x1278]:8 = COPY(0x0:8)
YMM2_H = COPY(0x0:8)
YMM2_H = COPY(0x0:8)
register[0x12A0]:8 = COPY(0x0:8)
register[0x12A8]:8 = COPY(0x0:8)
register[0x12B0]:8 = COPY(0x0:8)
register[0x12B8]:8 = COPY(0x0:8)
YMM3_H = COPY(0x0:8)
YMM3_H = COPY(0x0:8)
register[0x12E0]:8 = COPY(0x0:8)
register[0x12E8]:8 = COPY(0x0:8)
register[0x12F0]:8 = COPY(0x0:8)
register[0x12F8]:8 = COPY(0x0:8)
YMM4_H = COPY(0x0:8)
YMM4_H = COPY(0x0:8)
register[0x1320]:8 = COPY(0x0:8)
register[0x1328]:8 = COPY(0x0:8)
register[0x1330]:8 = COPY(0x0:8)
register[0x1338]:8 = COPY(0x0:8)
YMM5_H = COPY(0x0:8)
YMM5_H = COPY(0x0:8)
register[0x1360]:8 = COPY(0x0:8)
register[0x1368]:8 = COPY(0x0:8)
register[0x1370]:8 = COPY(0x0:8)
register[0x1378]:8 = COPY(0x0:8)
YMM6_H = COPY(0x0:8)
YMM6_H = COPY(0x0:8)
register[0x13A0]:8 = COPY(0x0:8)
register[0x13A8]:8 = COPY(0x0:8)
register[0x13B0]:8 = COPY(0x0:8)
register[0x13B8]:8 = COPY(0x0:8)
YMM7_H = COPY(0x0:8)
YMM7_H = COPY(0x0:8)
register[0x13E0]:8 = COPY(0x0:8)
register[0x13E8]:8 = COPY(0x0:8)
register[0x13F0]:8 = COPY(0x0:8)
register[0x13F8]:8 = COPY(0x0:8)
YMM8_H = COPY(0x0:8)
YMM8_H = COPY(0x0:8)
register[0x1420]:8 = COPY(0x0:8)
register[0x1428]:8 = COPY(0x0:8)
register[0x1430]:8 = COPY(0x0:8)
register[0x1438]:8 = COPY(0x0:8)
YMM9_H = COPY(0x0:8)
YMM9_H = COPY(0x0:8)
register[0x1460]:8 = COPY(0x0:8)
register[0x1468]:8 = COPY(0x0:8)
register[0x1470]:8 = COPY(0x0:8)
register[0x1478]:8 = COPY(0x0:8)
YMM10_H = COPY(0x0:8)
YMM10_H = COPY(0x0:8)
register[0x14A0]:8 = COPY(0x0:8)
register[0x14A8]:8 = COPY(0x0:8)
register[0x14B0]:8 = COPY(0x0:8)
register[0x14B8]:8 = COPY(0x0:8)
YMM11_H = COPY(0x0:8)
YMM11_H = COPY(0x0:8)
register[0x14E0]:8 = COPY(0x0:8)
register[0x14E8]:8 = COPY(0x0:8)
register[0x14F0]:8 = COPY(0x0:8)
register[0x14F8]:8 = COPY(0x0:8)
YMM12_H = COPY(0x0:8)
YMM12_H = COPY(0x0:8)
register[0x1520]:8 = COPY(0x0:8)
register[0x1528]:8 = COPY(0x0:8)
register[0x1530]:8 = COPY(0x0:8)
register[0x1538]:8 = COPY(0x0:8)
YMM13_H = COPY(0x0:8)
YMM13_H = COPY(0x0:8)
register[0x1560]:8 = COPY(0x0:8)
register[0x1568]:8 = COPY(0x0:8)
register[0x1570]:8 = COPY(0x0:8)
register[0x1578]:8 = COPY(0x0:8)
YMM14_H = COPY(0x0:8)
YMM14_H = COPY(0x0:8)
register[0x15A0]:8 = COPY(0x0:8)
register[0x15A8]:8 = COPY(0x0:8)
register[0x15B0]:8 = COPY(0x0:8)
register[0x15B8]:8 = COPY(0x0:8)
YMM15_H = COPY(0x0:8)
YMM15_H = COPY(0x0:8)
register[0x15E0]:8 = COPY(0x0:8)
register[0x15E8]:8 = COPY(0x0:8)
register[0x15F0]:8 = COPY(0x0:8)
register[0x15F8]:8 = COPY(0x0:8)
```

### `0x1400076F0` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x140007700` `CMP R8,0x800`

```text
unique_78500:8 = COPY(R8)
CF = INT_LESS(unique_78500:8, 0x800:8)
OF = INT_SBORROW(unique_78500:8, 0x800:8)
unique_78700:8 = INT_SUB(unique_78500:8, 0x800:8)
SF = INT_SLESS(unique_78700:8, 0x0:8)
ZF = INT_EQUAL(unique_78700:8, 0x0:8)
unique_58300:8 = INT_AND(unique_78700:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007707` `JBE 0x140007716`

```text
unique_25100:1 = BOOL_OR(CF, ZF)
CBRANCH(ram[0x140007716]:8, unique_25100:1)
```

### `0x140007709` `TEST byte ptr [0x14001a5a4],0x2`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D2700:1 = INT_AND(ram[0x14001A5A4]:1, 0x2:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007710` `JNZ 0x1400072a0`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x1400072A0]:8, unique_24F00:1)
```

### `0x140007716` `MOVDQU XMM0, xmmword ptr [RDX]`

```text
unique_D700:16 = LOAD(ram, RDX)
XMM0 = COPY(unique_D700:16)
```

### `0x14000771A` `MOVDQU XMM5, xmmword ptr [RDX + R8*0x1 + -0x10]`

```text
unique_9E00:8 = INT_ADD(0xFFFFFFFFFFFFFFF0:8, RDX)
unique_9F00:8 = INT_MULT(R8, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D700:16 = LOAD(ram, unique_A100:8)
XMM5 = COPY(unique_D700:16)
```

### `0x140007721` `CMP R8,0x80`

```text
unique_78500:8 = COPY(R8)
CF = INT_LESS(unique_78500:8, 0x80:8)
OF = INT_SBORROW(unique_78500:8, 0x80:8)
unique_78700:8 = INT_SUB(unique_78500:8, 0x80:8)
SF = INT_SLESS(unique_78700:8, 0x0:8)
ZF = INT_EQUAL(unique_78700:8, 0x0:8)
unique_58300:8 = INT_AND(unique_78700:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007728` `JBE 0x1400077bc`

```text
unique_25100:1 = BOOL_OR(CF, ZF)
CBRANCH(ram[0x1400077BC]:8, unique_25100:1)
```

### `0x14000772E` `MOV R9,RCX`

```text
R9 = COPY(RCX)
```

### `0x140007731` `AND R9,0xf`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R9 = INT_AND(R9, 0xF:8)
SF = INT_SLESS(R9, 0x0:8)
ZF = INT_EQUAL(R9, 0x0:8)
unique_58300:8 = INT_AND(R9, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007735` `SUB R9,0x10`

```text
CF = INT_LESS(R9, 0x10:8)
OF = INT_SBORROW(R9, 0x10:8)
R9 = INT_SUB(R9, 0x10:8)
SF = INT_SLESS(R9, 0x0:8)
ZF = INT_EQUAL(R9, 0x0:8)
unique_58300:8 = INT_AND(R9, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007739` `SUB RCX,R9`

```text
CF = INT_LESS(RCX, R9)
OF = INT_SBORROW(RCX, R9)
RCX = INT_SUB(RCX, R9)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000773C` `SUB RDX,R9`

```text
CF = INT_LESS(RDX, R9)
OF = INT_SBORROW(RDX, R9)
RDX = INT_SUB(RDX, R9)
SF = INT_SLESS(RDX, 0x0:8)
ZF = INT_EQUAL(RDX, 0x0:8)
unique_58300:8 = INT_AND(RDX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000773F` `ADD R8,R9`

```text
CF = INT_CARRY(R8, R9)
OF = INT_SCARRY(R8, R9)
R8 = INT_ADD(R8, R9)
SF = INT_SLESS(R8, 0x0:8)
ZF = INT_EQUAL(R8, 0x0:8)
unique_58300:8 = INT_AND(R8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007742` `CMP R8,0x80`

```text
unique_78500:8 = COPY(R8)
CF = INT_LESS(unique_78500:8, 0x80:8)
OF = INT_SBORROW(unique_78500:8, 0x80:8)
unique_78700:8 = INT_SUB(unique_78500:8, 0x80:8)
SF = INT_SLESS(unique_78700:8, 0x0:8)
ZF = INT_EQUAL(unique_78700:8, 0x0:8)
unique_58300:8 = INT_AND(unique_78700:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007749` `JBE 0x1400077bc`

```text
unique_25100:1 = BOOL_OR(CF, ZF)
CBRANCH(ram[0x1400077BC]:8, unique_25100:1)
```

### `0x14000774B` `NOP dword ptr [RAX + RAX*0x1]`

```text
unique_A200:8 = INT_MULT(RAX, 0x1:8)
unique_A400:8 = INT_ADD(RAX, unique_A200:8)
```

### `0x140007750` `MOVDQU XMM1, xmmword ptr [RDX]`

```text
unique_D700:16 = LOAD(ram, RDX)
XMM1 = COPY(unique_D700:16)
```

### `0x140007754` `MOVDQU XMM2, xmmword ptr [RDX + 0x10]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x10:8)
unique_D700:16 = LOAD(ram, unique_8F00:8)
XMM2 = COPY(unique_D700:16)
```

### `0x140007759` `MOVDQU XMM3, xmmword ptr [RDX + 0x20]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x20:8)
unique_D700:16 = LOAD(ram, unique_8F00:8)
XMM3 = COPY(unique_D700:16)
```

### `0x14000775E` `MOVDQU XMM4, xmmword ptr [RDX + 0x30]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x30:8)
unique_D700:16 = LOAD(ram, unique_8F00:8)
XMM4 = COPY(unique_D700:16)
```

### `0x140007763` `MOVDQA xmmword ptr [RCX], XMM1`

```text
unique_D700:16 = COPY(XMM1)
STORE(ram, RCX, unique_D700:16)
```

### `0x140007767` `MOVDQA xmmword ptr [RCX + 0x10], XMM2`

```text
unique_8F00:8 = INT_ADD(RCX, 0x10:8)
unique_D700:16 = COPY(XMM2)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x14000776C` `MOVDQA xmmword ptr [RCX + 0x20], XMM3`

```text
unique_8F00:8 = INT_ADD(RCX, 0x20:8)
unique_D700:16 = COPY(XMM3)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x140007771` `MOVDQA xmmword ptr [RCX + 0x30], XMM4`

```text
unique_8F00:8 = INT_ADD(RCX, 0x30:8)
unique_D700:16 = COPY(XMM4)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x140007776` `MOVDQU XMM1, xmmword ptr [RDX + 0x40]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x40:8)
unique_D700:16 = LOAD(ram, unique_8F00:8)
XMM1 = COPY(unique_D700:16)
```

### `0x14000777B` `MOVDQU XMM2, xmmword ptr [RDX + 0x50]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x50:8)
unique_D700:16 = LOAD(ram, unique_8F00:8)
XMM2 = COPY(unique_D700:16)
```

### `0x140007780` `MOVDQU XMM3, xmmword ptr [RDX + 0x60]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x60:8)
unique_D700:16 = LOAD(ram, unique_8F00:8)
XMM3 = COPY(unique_D700:16)
```

### `0x140007785` `MOVDQU XMM4, xmmword ptr [RDX + 0x70]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x70:8)
unique_D700:16 = LOAD(ram, unique_8F00:8)
XMM4 = COPY(unique_D700:16)
```

### `0x14000778A` `MOVDQA xmmword ptr [RCX + 0x40], XMM1`

```text
unique_8F00:8 = INT_ADD(RCX, 0x40:8)
unique_D700:16 = COPY(XMM1)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x14000778F` `MOVDQA xmmword ptr [RCX + 0x50], XMM2`

```text
unique_8F00:8 = INT_ADD(RCX, 0x50:8)
unique_D700:16 = COPY(XMM2)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x140007794` `MOVDQA xmmword ptr [RCX + 0x60], XMM3`

```text
unique_8F00:8 = INT_ADD(RCX, 0x60:8)
unique_D700:16 = COPY(XMM3)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x140007799` `MOVDQA xmmword ptr [RCX + 0x70], XMM4`

```text
unique_8F00:8 = INT_ADD(RCX, 0x70:8)
unique_D700:16 = COPY(XMM4)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x14000779E` `ADD RCX,0x80`

```text
CF = INT_CARRY(RCX, 0x80:8)
OF = INT_SCARRY(RCX, 0x80:8)
RCX = INT_ADD(RCX, 0x80:8)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400077A5` `ADD RDX,0x80`

```text
CF = INT_CARRY(RDX, 0x80:8)
OF = INT_SCARRY(RDX, 0x80:8)
RDX = INT_ADD(RDX, 0x80:8)
SF = INT_SLESS(RDX, 0x0:8)
ZF = INT_EQUAL(RDX, 0x0:8)
unique_58300:8 = INT_AND(RDX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400077AC` `SUB R8,0x80`

```text
CF = INT_LESS(R8, 0x80:8)
OF = INT_SBORROW(R8, 0x80:8)
R8 = INT_SUB(R8, 0x80:8)
SF = INT_SLESS(R8, 0x0:8)
ZF = INT_EQUAL(R8, 0x0:8)
unique_58300:8 = INT_AND(R8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400077B3` `CMP R8,0x80`

```text
unique_78500:8 = COPY(R8)
CF = INT_LESS(unique_78500:8, 0x80:8)
OF = INT_SBORROW(unique_78500:8, 0x80:8)
unique_78700:8 = INT_SUB(unique_78500:8, 0x80:8)
SF = INT_SLESS(unique_78700:8, 0x0:8)
ZF = INT_EQUAL(unique_78700:8, 0x0:8)
unique_58300:8 = INT_AND(unique_78700:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400077BA` `JNC 0x140007750`

```text
unique_24D00:1 = BOOL_NEGATE(CF)
CBRANCH(ram[0x140007750]:8, unique_24D00:1)
```

### `0x1400077BC` `LEA R9,[R8 + 0xf]`

```text
unique_8F00:8 = INT_ADD(R8, 0xF:8)
R9 = COPY(unique_8F00:8)
```

### `0x1400077C0` `AND R9,-0x10`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R9 = INT_AND(R9, 0xFFFFFFFFFFFFFFF0:8)
SF = INT_SLESS(R9, 0x0:8)
ZF = INT_EQUAL(R9, 0x0:8)
unique_58300:8 = INT_AND(R9, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400077C4` `MOV R11,R9`

```text
R11 = COPY(R9)
```

### `0x1400077C7` `SHR R11,0x4`

```text
unique_CF800:4 = INT_AND(0x4:4, 0x3F:4)
unique_CF900:8 = COPY(R11)
R11 = INT_RIGHT(R11, unique_CF800:4)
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
unique_58A00:1 = INT_SLESS(R11, 0x0:8)
unique_58B00:1 = BOOL_NEGATE(unique_58800:1)
unique_58C00:1 = INT_AND(unique_58B00:1, SF)
unique_58D00:1 = INT_AND(unique_58800:1, unique_58A00:1)
SF = INT_OR(unique_58C00:1, unique_58D00:1)
unique_59000:1 = INT_EQUAL(R11, 0x0:8)
unique_59100:1 = BOOL_NEGATE(unique_58800:1)
unique_59200:1 = INT_AND(unique_59100:1, ZF)
unique_59300:1 = INT_AND(unique_58800:1, unique_59000:1)
ZF = INT_OR(unique_59200:1, unique_59300:1)
unique_59500:8 = INT_AND(R11, 0xFF:8)
unique_59600:1 = POPCOUNT(unique_59500:8)
unique_59700:1 = INT_AND(unique_59600:1, 0x1:1)
unique_59900:1 = INT_EQUAL(unique_59700:1, 0x0:1)
unique_59A00:1 = BOOL_NEGATE(unique_58800:1)
unique_59B00:1 = INT_AND(unique_59A00:1, PF)
unique_59C00:1 = INT_AND(unique_58800:1, unique_59900:1)
PF = INT_OR(unique_59B00:1, unique_59C00:1)
```

### `0x1400077CB` `MOV R11D,dword ptr [R10 + R11*0x4 + 0x1d138]`

```text
unique_A700:8 = INT_ADD(0x1D138:8, R10)
unique_A800:8 = INT_MULT(R11, 0x4:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23D00:4 = LOAD(ram, unique_AA00:8)
R11D = COPY(unique_23D00:4)
R11 = INT_ZEXT(R11D)
```

### `0x1400077D3` `ADD R11,R10`

```text
CF = INT_CARRY(R11, R10)
OF = INT_SCARRY(R11, R10)
R11 = INT_ADD(R11, R10)
SF = INT_SLESS(R11, 0x0:8)
ZF = INT_EQUAL(R11, 0x0:8)
unique_58300:8 = INT_AND(R11, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400077D6` `JMP R11`

```text
BRANCHIND(R11)
```

### `0x1400077D9` `MOVDQU XMM1, xmmword ptr [RDX + R9*0x1 + -0x80]`

```text
unique_9E00:8 = INT_ADD(0xFFFFFFFFFFFFFF80:8, RDX)
unique_9F00:8 = INT_MULT(R9, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D700:16 = LOAD(ram, unique_A100:8)
XMM1 = COPY(unique_D700:16)
```

### `0x1400077E0` `MOVDQU xmmword ptr [RCX + R9*0x1 + -0x80], XMM1`

```text
unique_9E00:8 = INT_ADD(0xFFFFFFFFFFFFFF80:8, RCX)
unique_9F00:8 = INT_MULT(R9, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D700:16 = COPY(XMM1)
STORE(ram, unique_A100:8, unique_D700:16)
```

### `0x1400077E7` `MOVDQU XMM1, xmmword ptr [RDX + R9*0x1 + -0x70]`

```text
unique_9E00:8 = INT_ADD(0xFFFFFFFFFFFFFF90:8, RDX)
unique_9F00:8 = INT_MULT(R9, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D700:16 = LOAD(ram, unique_A100:8)
XMM1 = COPY(unique_D700:16)
```

### `0x1400077EE` `MOVDQU xmmword ptr [RCX + R9*0x1 + -0x70], XMM1`

```text
unique_9E00:8 = INT_ADD(0xFFFFFFFFFFFFFF90:8, RCX)
unique_9F00:8 = INT_MULT(R9, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D700:16 = COPY(XMM1)
STORE(ram, unique_A100:8, unique_D700:16)
```

### `0x1400077F5` `MOVDQU XMM1, xmmword ptr [RDX + R9*0x1 + -0x60]`

```text
unique_9E00:8 = INT_ADD(0xFFFFFFFFFFFFFFA0:8, RDX)
unique_9F00:8 = INT_MULT(R9, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D700:16 = LOAD(ram, unique_A100:8)
XMM1 = COPY(unique_D700:16)
```

### `0x1400077FC` `MOVDQU xmmword ptr [RCX + R9*0x1 + -0x60], XMM1`

```text
unique_9E00:8 = INT_ADD(0xFFFFFFFFFFFFFFA0:8, RCX)
unique_9F00:8 = INT_MULT(R9, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D700:16 = COPY(XMM1)
STORE(ram, unique_A100:8, unique_D700:16)
```

### `0x140007803` `MOVDQU XMM1, xmmword ptr [RDX + R9*0x1 + -0x50]`

```text
unique_9E00:8 = INT_ADD(0xFFFFFFFFFFFFFFB0:8, RDX)
unique_9F00:8 = INT_MULT(R9, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D700:16 = LOAD(ram, unique_A100:8)
XMM1 = COPY(unique_D700:16)
```

### `0x14000780A` `MOVDQU xmmword ptr [RCX + R9*0x1 + -0x50], XMM1`

```text
unique_9E00:8 = INT_ADD(0xFFFFFFFFFFFFFFB0:8, RCX)
unique_9F00:8 = INT_MULT(R9, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D700:16 = COPY(XMM1)
STORE(ram, unique_A100:8, unique_D700:16)
```

### `0x140007811` `MOVDQU XMM1, xmmword ptr [RDX + R9*0x1 + -0x40]`

```text
unique_9E00:8 = INT_ADD(0xFFFFFFFFFFFFFFC0:8, RDX)
unique_9F00:8 = INT_MULT(R9, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D700:16 = LOAD(ram, unique_A100:8)
XMM1 = COPY(unique_D700:16)
```

### `0x140007818` `MOVDQU xmmword ptr [RCX + R9*0x1 + -0x40], XMM1`

```text
unique_9E00:8 = INT_ADD(0xFFFFFFFFFFFFFFC0:8, RCX)
unique_9F00:8 = INT_MULT(R9, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D700:16 = COPY(XMM1)
STORE(ram, unique_A100:8, unique_D700:16)
```

### `0x14000781F` `MOVDQU XMM1, xmmword ptr [RDX + R9*0x1 + -0x30]`

```text
unique_9E00:8 = INT_ADD(0xFFFFFFFFFFFFFFD0:8, RDX)
unique_9F00:8 = INT_MULT(R9, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D700:16 = LOAD(ram, unique_A100:8)
XMM1 = COPY(unique_D700:16)
```

### `0x140007826` `MOVDQU xmmword ptr [RCX + R9*0x1 + -0x30], XMM1`

```text
unique_9E00:8 = INT_ADD(0xFFFFFFFFFFFFFFD0:8, RCX)
unique_9F00:8 = INT_MULT(R9, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D700:16 = COPY(XMM1)
STORE(ram, unique_A100:8, unique_D700:16)
```

### `0x14000782D` `MOVDQU XMM1, xmmword ptr [RDX + R9*0x1 + -0x20]`

```text
unique_9E00:8 = INT_ADD(0xFFFFFFFFFFFFFFE0:8, RDX)
unique_9F00:8 = INT_MULT(R9, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D700:16 = LOAD(ram, unique_A100:8)
XMM1 = COPY(unique_D700:16)
```

### `0x140007834` `MOVDQU xmmword ptr [RCX + R9*0x1 + -0x20], XMM1`

```text
unique_9E00:8 = INT_ADD(0xFFFFFFFFFFFFFFE0:8, RCX)
unique_9F00:8 = INT_MULT(R9, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D700:16 = COPY(XMM1)
STORE(ram, unique_A100:8, unique_D700:16)
```

### `0x14000783B` `MOVDQU xmmword ptr [RCX + R8*0x1 + -0x10], XMM5`

```text
unique_9E00:8 = INT_ADD(0xFFFFFFFFFFFFFFF0:8, RCX)
unique_9F00:8 = INT_MULT(R8, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D700:16 = COPY(XMM5)
STORE(ram, unique_A100:8, unique_D700:16)
```

### `0x140007842` `MOVDQU xmmword ptr [RAX], XMM0`

```text
unique_D700:16 = COPY(XMM0)
STORE(ram, RAX, unique_D700:16)
```

### `0x140007846` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x140007850` `MOV R11,RCX`

```text
R11 = COPY(RCX)
```

### `0x140007853` `MOV R10,RDX`

```text
R10 = COPY(RDX)
```

### `0x140007856` `SUB RDX,RCX`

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

### `0x140007859` `ADD RCX,R8`

```text
CF = INT_CARRY(RCX, R8)
OF = INT_SCARRY(RCX, R8)
RCX = INT_ADD(RCX, R8)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000785C` `MOVUPS XMM0, xmmword ptr [RCX + RDX*0x1 + -0x10]`

```text
unique_9E00:8 = INT_ADD(0xFFFFFFFFFFFFFFF0:8, RCX)
unique_9F00:8 = INT_MULT(RDX, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D700:16 = LOAD(ram, unique_A100:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM0_Da = COPY(unique_10F400:4)
XMM0_Db = COPY(unique_10F404:4)
XMM0_Dc = COPY(unique_10F408:4)
XMM0_Dd = COPY(unique_10F40C:4)
```

### `0x140007861` `SUB RCX,0x10`

```text
CF = INT_LESS(RCX, 0x10:8)
OF = INT_SBORROW(RCX, 0x10:8)
RCX = INT_SUB(RCX, 0x10:8)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007865` `SUB R8,0x10`

```text
CF = INT_LESS(R8, 0x10:8)
OF = INT_SBORROW(R8, 0x10:8)
R8 = INT_SUB(R8, 0x10:8)
SF = INT_SLESS(R8, 0x0:8)
ZF = INT_EQUAL(R8, 0x0:8)
unique_58300:8 = INT_AND(R8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007869` `TEST CL,0xf`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D2700:1 = INT_AND(CL, 0xF:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000786C` `JZ 0x140007885`

```text
CBRANCH(ram[0x140007885]:8, ZF)
```

### `0x14000786E` `MOV RAX,RCX`

```text
RAX = COPY(RCX)
```

### `0x140007871` `AND RCX,-0x10`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
RCX = INT_AND(RCX, 0xFFFFFFFFFFFFFFF0:8)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007875` `MOVUPS XMM1, XMM0`

```text
XMM1_Da = COPY(XMM0_Da)
XMM1_Db = COPY(XMM0_Db)
XMM1_Dc = COPY(XMM0_Dc)
XMM1_Dd = COPY(XMM0_Dd)
```

### `0x140007878` `MOVUPS XMM0, xmmword ptr [RCX + RDX*0x1]`

```text
unique_9300:8 = INT_MULT(RDX, 0x1:8)
unique_9500:8 = INT_ADD(RCX, unique_9300:8)
unique_D700:16 = LOAD(ram, unique_9500:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM0_Da = COPY(unique_10F400:4)
XMM0_Db = COPY(unique_10F404:4)
XMM0_Dc = COPY(unique_10F408:4)
XMM0_Dd = COPY(unique_10F40C:4)
```

### `0x14000787C` `MOVUPS xmmword ptr [RAX], XMM1`

```text
unique_D700:16 = COPY(XMM1)
STORE(ram, RAX, unique_D700:16)
```

### `0x14000787F` `MOV R8,RCX`

```text
R8 = COPY(RCX)
```

### `0x140007882` `SUB R8,R11`

```text
CF = INT_LESS(R8, R11)
OF = INT_SBORROW(R8, R11)
R8 = INT_SUB(R8, R11)
SF = INT_SLESS(R8, 0x0:8)
ZF = INT_EQUAL(R8, 0x0:8)
unique_58300:8 = INT_AND(R8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007885` `MOV R9,R8`

```text
R9 = COPY(R8)
```

### `0x140007888` `SHR R9,0x7`

```text
unique_CF800:4 = INT_AND(0x7:4, 0x3F:4)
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

### `0x14000788C` `JZ 0x1400078fd`

```text
CBRANCH(ram[0x1400078FD]:8, ZF)
```

### `0x14000788E` `MOVAPS xmmword ptr [RCX], XMM0`

```text
unique_D700:16 = COPY(XMM0)
STORE(ram, RCX, unique_D700:16)
```

### `0x140007891` `JMP 0x1400078a7`

```text
BRANCH(ram[0x1400078A7]:8)
```

### `0x1400078A0` `MOVAPS xmmword ptr [RCX + 0x10], XMM0`

```text
unique_8F00:8 = INT_ADD(RCX, 0x10:8)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x1400078A4` `MOVAPS xmmword ptr [RCX], XMM1`

```text
unique_D700:16 = COPY(XMM1)
STORE(ram, RCX, unique_D700:16)
```

### `0x1400078A7` `MOVUPS XMM0, xmmword ptr [RCX + RDX*0x1 + -0x10]`

```text
unique_9E00:8 = INT_ADD(0xFFFFFFFFFFFFFFF0:8, RCX)
unique_9F00:8 = INT_MULT(RDX, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D700:16 = LOAD(ram, unique_A100:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM0_Da = COPY(unique_10F400:4)
XMM0_Db = COPY(unique_10F404:4)
XMM0_Dc = COPY(unique_10F408:4)
XMM0_Dd = COPY(unique_10F40C:4)
```

### `0x1400078AC` `MOVUPS XMM1, xmmword ptr [RCX + RDX*0x1 + -0x20]`

```text
unique_9E00:8 = INT_ADD(0xFFFFFFFFFFFFFFE0:8, RCX)
unique_9F00:8 = INT_MULT(RDX, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D700:16 = LOAD(ram, unique_A100:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM1_Da = COPY(unique_10F400:4)
XMM1_Db = COPY(unique_10F404:4)
XMM1_Dc = COPY(unique_10F408:4)
XMM1_Dd = COPY(unique_10F40C:4)
```

### `0x1400078B1` `SUB RCX,0x80`

```text
CF = INT_LESS(RCX, 0x80:8)
OF = INT_SBORROW(RCX, 0x80:8)
RCX = INT_SUB(RCX, 0x80:8)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400078B8` `MOVAPS xmmword ptr [RCX + 0x70], XMM0`

```text
unique_8F00:8 = INT_ADD(RCX, 0x70:8)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x1400078BC` `MOVAPS xmmword ptr [RCX + 0x60], XMM1`

```text
unique_8F00:8 = INT_ADD(RCX, 0x60:8)
unique_D700:16 = COPY(XMM1)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x1400078C0` `MOVUPS XMM0, xmmword ptr [RCX + RDX*0x1 + 0x50]`

```text
unique_9E00:8 = INT_ADD(0x50:8, RCX)
unique_9F00:8 = INT_MULT(RDX, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D700:16 = LOAD(ram, unique_A100:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM0_Da = COPY(unique_10F400:4)
XMM0_Db = COPY(unique_10F404:4)
XMM0_Dc = COPY(unique_10F408:4)
XMM0_Dd = COPY(unique_10F40C:4)
```

### `0x1400078C5` `MOVUPS XMM1, xmmword ptr [RCX + RDX*0x1 + 0x40]`

```text
unique_9E00:8 = INT_ADD(0x40:8, RCX)
unique_9F00:8 = INT_MULT(RDX, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D700:16 = LOAD(ram, unique_A100:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM1_Da = COPY(unique_10F400:4)
XMM1_Db = COPY(unique_10F404:4)
XMM1_Dc = COPY(unique_10F408:4)
XMM1_Dd = COPY(unique_10F40C:4)
```

### `0x1400078CA` `DEC R9`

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

### `0x1400078CD` `MOVAPS xmmword ptr [RCX + 0x50], XMM0`

```text
unique_8F00:8 = INT_ADD(RCX, 0x50:8)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x1400078D1` `MOVAPS xmmword ptr [RCX + 0x40], XMM1`

```text
unique_8F00:8 = INT_ADD(RCX, 0x40:8)
unique_D700:16 = COPY(XMM1)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x1400078D5` `MOVUPS XMM0, xmmword ptr [RCX + RDX*0x1 + 0x30]`

```text
unique_9E00:8 = INT_ADD(0x30:8, RCX)
unique_9F00:8 = INT_MULT(RDX, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D700:16 = LOAD(ram, unique_A100:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM0_Da = COPY(unique_10F400:4)
XMM0_Db = COPY(unique_10F404:4)
XMM0_Dc = COPY(unique_10F408:4)
XMM0_Dd = COPY(unique_10F40C:4)
```

### `0x1400078DA` `MOVUPS XMM1, xmmword ptr [RCX + RDX*0x1 + 0x20]`

```text
unique_9E00:8 = INT_ADD(0x20:8, RCX)
unique_9F00:8 = INT_MULT(RDX, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D700:16 = LOAD(ram, unique_A100:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM1_Da = COPY(unique_10F400:4)
XMM1_Db = COPY(unique_10F404:4)
XMM1_Dc = COPY(unique_10F408:4)
XMM1_Dd = COPY(unique_10F40C:4)
```

### `0x1400078DF` `MOVAPS xmmword ptr [RCX + 0x30], XMM0`

```text
unique_8F00:8 = INT_ADD(RCX, 0x30:8)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x1400078E3` `MOVAPS xmmword ptr [RCX + 0x20], XMM1`

```text
unique_8F00:8 = INT_ADD(RCX, 0x20:8)
unique_D700:16 = COPY(XMM1)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x1400078E7` `MOVUPS XMM0, xmmword ptr [RCX + RDX*0x1 + 0x10]`

```text
unique_9E00:8 = INT_ADD(0x10:8, RCX)
unique_9F00:8 = INT_MULT(RDX, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D700:16 = LOAD(ram, unique_A100:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM0_Da = COPY(unique_10F400:4)
XMM0_Db = COPY(unique_10F404:4)
XMM0_Dc = COPY(unique_10F408:4)
XMM0_Dd = COPY(unique_10F40C:4)
```

### `0x1400078EC` `MOVUPS XMM1, xmmword ptr [RCX + RDX*0x1]`

```text
unique_9300:8 = INT_MULT(RDX, 0x1:8)
unique_9500:8 = INT_ADD(RCX, unique_9300:8)
unique_D700:16 = LOAD(ram, unique_9500:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM1_Da = COPY(unique_10F400:4)
XMM1_Db = COPY(unique_10F404:4)
XMM1_Dc = COPY(unique_10F408:4)
XMM1_Dd = COPY(unique_10F40C:4)
```

### `0x1400078F0` `JNZ 0x1400078a0`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x1400078A0]:8, unique_24F00:1)
```

### `0x1400078F2` `MOVAPS xmmword ptr [RCX + 0x10], XMM0`

```text
unique_8F00:8 = INT_ADD(RCX, 0x10:8)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x1400078F6` `AND R8,0x7f`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R8 = INT_AND(R8, 0x7F:8)
SF = INT_SLESS(R8, 0x0:8)
ZF = INT_EQUAL(R8, 0x0:8)
unique_58300:8 = INT_AND(R8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400078FA` `MOVAPS XMM0, XMM1`

```text
XMM0_Da = COPY(XMM1_Da)
XMM0_Db = COPY(XMM1_Db)
XMM0_Dc = COPY(XMM1_Dc)
XMM0_Dd = COPY(XMM1_Dd)
```

### `0x1400078FD` `MOV R9,R8`

```text
R9 = COPY(R8)
```

### `0x140007900` `SHR R9,0x4`

```text
unique_CF800:4 = INT_AND(0x4:4, 0x3F:4)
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

### `0x140007904` `JZ 0x140007920`

```text
CBRANCH(ram[0x140007920]:8, ZF)
```

### `0x140007906` `NOP dword ptr [RAX + RAX*0x1]`

```text
unique_AB00:8 = INT_MULT(RAX, 0x1:8)
unique_AD00:8 = INT_ADD(RAX, unique_AB00:8)
```

### `0x140007910` `MOVUPS xmmword ptr [RCX], XMM0`

```text
unique_D700:16 = COPY(XMM0)
STORE(ram, RCX, unique_D700:16)
```

### `0x140007913` `SUB RCX,0x10`

```text
CF = INT_LESS(RCX, 0x10:8)
OF = INT_SBORROW(RCX, 0x10:8)
RCX = INT_SUB(RCX, 0x10:8)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007917` `MOVUPS XMM0, xmmword ptr [RCX + RDX*0x1]`

```text
unique_9300:8 = INT_MULT(RDX, 0x1:8)
unique_9500:8 = INT_ADD(RCX, unique_9300:8)
unique_D700:16 = LOAD(ram, unique_9500:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM0_Da = COPY(unique_10F400:4)
XMM0_Db = COPY(unique_10F404:4)
XMM0_Dc = COPY(unique_10F408:4)
XMM0_Dd = COPY(unique_10F40C:4)
```

### `0x14000791B` `DEC R9`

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

### `0x14000791E` `JNZ 0x140007910`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140007910]:8, unique_24F00:1)
```

### `0x140007920` `AND R8,0xf`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R8 = INT_AND(R8, 0xF:8)
SF = INT_SLESS(R8, 0x0:8)
ZF = INT_EQUAL(R8, 0x0:8)
unique_58300:8 = INT_AND(R8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007924` `JZ 0x14000792e`

```text
CBRANCH(ram[0x14000792E]:8, ZF)
```

### `0x140007926` `MOVUPS XMM1, xmmword ptr [R10]`

```text
unique_D700:16 = LOAD(ram, R10)
unique_10F400:16 = COPY(unique_D700:16)
XMM1_Da = COPY(unique_10F400:4)
XMM1_Db = COPY(unique_10F404:4)
XMM1_Dc = COPY(unique_10F408:4)
XMM1_Dd = COPY(unique_10F40C:4)
```

### `0x14000792A` `MOVUPS xmmword ptr [R11], XMM1`

```text
unique_D700:16 = COPY(XMM1)
STORE(ram, R11, unique_D700:16)
```

### `0x14000792E` `MOVUPS xmmword ptr [RCX], XMM0`

```text
unique_D700:16 = COPY(XMM0)
STORE(ram, RCX, unique_D700:16)
```

### `0x140007931` `MOV RAX,R11`

```text
RAX = COPY(R11)
```

### `0x140007934` `RET`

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
#include "functions/FUN_1400072C0/FUN_1400072C0.h"
#include "types/builtins.h"
#include "functions/FUN_1400072A0/FUN_1400072A0.h"
#include "globals/data/_global/default.h"


/* WARNING (jumptable): Removing unreachable block (ram,0x000140007330) */
/* WARNING (jumptable): Removing unreachable block (ram,0x0001400072f0) */
/* WARNING (jumptable): Removing unreachable block (ram,0x000140007370) */

void_t __cdecl memcpy(void)

{
  undefined1 (*in_RCX) [32];
  undefined1 (*paxVar1) [32];
  undefined1 (*paxVar2) [32];
  undefined1 (*paxVar3) [16];
  undefined1 (*paxVar4) [16];
  undefined1 (*in_RDX) [32];
  undefined1 (*paxVar5) [32];
  uint8 in_R8;
  int8 iVar6;
  uint8 uVar7;
  uint8 uVar8;
  undefined1 axVar9 [16];
  undefined8 *pxVar10;
  undefined8 *pxVar11;
  undefined1 axVar12 [16];
  undefined1 axVar13 [16];
  undefined1 axVar14 [32];
  undefined1 axVar15 [32];
  undefined1 axVar16 [32];
  undefined1 axVar17 [32];
  undefined1 axVar18 [32];
  undefined1 axVar19 [32];
  undefined1 xVar20;
  undefined2 xVar21;
  undefined4 xVar22;
  undefined8 xVar23;
  undefined8 xVar24;
  undefined8 xVar25;
  undefined8 xVar26;
  undefined8 xVar27;
  undefined8 xVar28;
  undefined8 xVar29;
  undefined8 xVar30;
  undefined8 xVar31;
  undefined8 xVar32;
  undefined8 xVar33;

  switch(in_R8) {
  case 0:
    return;
  case 1:
    (*in_RCX)[0] = (*in_RDX)[0];
    return;
  case 2:
    *(undefined2 *)*in_RCX = *(undefined2 *)*in_RDX;
    return;
  case 3:
    xVar20 = (*in_RDX)[2];
    *(undefined2 *)*in_RCX = *(undefined2 *)*in_RDX;
    (*in_RCX)[2] = xVar20;
    return;
  case 4:
    *(undefined4 *)*in_RCX = *(undefined4 *)*in_RDX;
    return;
  case 5:
    xVar20 = (*in_RDX)[4];
    *(undefined4 *)*in_RCX = *(undefined4 *)*in_RDX;
    (*in_RCX)[4] = xVar20;
    return;
  case 6:
    xVar21 = *(undefined2 *)(*in_RDX + 4);
    *(undefined4 *)*in_RCX = *(undefined4 *)*in_RDX;
    *(undefined2 *)(*in_RCX + 4) = xVar21;
    return;
  case 7:
    xVar21 = *(undefined2 *)(*in_RDX + 4);
    xVar20 = (*in_RDX)[6];
    *(undefined4 *)*in_RCX = *(undefined4 *)*in_RDX;
    *(undefined2 *)(*in_RCX + 4) = xVar21;
    (*in_RCX)[6] = xVar20;
    return;
  case 8:
    *(undefined8 *)*in_RCX = *(undefined8 *)*in_RDX;
    return;
  case 9:
    xVar20 = (*in_RDX)[8];
    *(undefined8 *)*in_RCX = *(undefined8 *)*in_RDX;
    (*in_RCX)[8] = xVar20;
    return;
  case 10:
    xVar21 = *(undefined2 *)(*in_RDX + 8);
    *(undefined8 *)*in_RCX = *(undefined8 *)*in_RDX;
    *(undefined2 *)(*in_RCX + 8) = xVar21;
    return;
  case 0xb:
    xVar21 = *(undefined2 *)(*in_RDX + 8);
    xVar20 = (*in_RDX)[10];
    *(undefined8 *)*in_RCX = *(undefined8 *)*in_RDX;
    *(undefined2 *)(*in_RCX + 8) = xVar21;
    (*in_RCX)[10] = xVar20;
    return;
  case 0xc:
    xVar22 = *(undefined4 *)(*in_RDX + 8);
    *(undefined8 *)*in_RCX = *(undefined8 *)*in_RDX;
    *(undefined4 *)(*in_RCX + 8) = xVar22;
    return;
  case 0xd:
    xVar22 = *(undefined4 *)(*in_RDX + 8);
    xVar20 = (*in_RDX)[0xc];
    *(undefined8 *)*in_RCX = *(undefined8 *)*in_RDX;
    *(undefined4 *)(*in_RCX + 8) = xVar22;
    (*in_RCX)[0xc] = xVar20;
    return;
  case 0xe:
    xVar22 = *(undefined4 *)(*in_RDX + 8);
    xVar21 = *(undefined2 *)(*in_RDX + 0xc);
    *(undefined8 *)*in_RCX = *(undefined8 *)*in_RDX;
    *(undefined4 *)(*in_RCX + 8) = xVar22;
    *(undefined2 *)(*in_RCX + 0xc) = xVar21;
    return;
  case 0xf:
    xVar22 = *(undefined4 *)(*in_RDX + 8);
    xVar21 = *(undefined2 *)(*in_RDX + 0xc);
    xVar20 = (*in_RDX)[0xe];
    *(undefined8 *)*in_RCX = *(undefined8 *)*in_RDX;
    *(undefined4 *)(*in_RCX + 8) = xVar22;
    *(undefined2 *)(*in_RCX + 0xc) = xVar21;
    (*in_RCX)[0xe] = xVar20;
    return;
  }
  if (in_R8 < 0x21) {
    xVar23 = *(undefined8 *)(*in_RDX + 8);
    xVar24 = *(undefined8 *)(in_RDX[-1] + in_R8 + 0x10);
    xVar25 = *(undefined8 *)((int8)(in_RDX[-1] + in_R8 + 0x10) + 8);
    *(undefined8 *)*in_RCX = *(undefined8 *)*in_RDX;
    *(undefined8 *)(*in_RCX + 8) = xVar23;
    *(undefined8 *)(in_RCX[-1] + in_R8 + 0x10) = xVar24;
    *(undefined8 *)((int8)(in_RCX[-1] + in_R8 + 0x10) + 8) = xVar25;
    return;
  }
  if ((in_RDX < in_RCX) && (in_RCX < (undefined1 (*) [32])(*in_RDX + in_R8))) {
    iVar6 = (int8)in_RDX - (int8)in_RCX;
    axVar12 = *(undefined1 (*) [16])((int8)in_RCX + iVar6 + (in_R8 - 0x10));
    paxVar4 = (undefined1 (*) [16])(in_RCX[-1] + in_R8 + 0x10);
    uVar7 = in_R8 - 0x10;
    paxVar3 = paxVar4;
    axVar9 = axVar12;
    if ((reinterpret_cast<uint8>(paxVar4) & 0xf) != 0) {
      paxVar3 = (undefined1 (*) [16])(reinterpret_cast<uint8>(paxVar4) & 0xfffffffffffffff0);
      axVar9 = *(undefined1 (*) [16])((int8)paxVar3 + iVar6);
      *paxVar4 = axVar12;
      uVar7 = (int8)paxVar3 - (int8)in_RCX;
    }
    uVar8 = uVar7 >> 7;
    if (uVar8 != 0) {
      *paxVar3 = axVar9;
      paxVar4 = paxVar3;
      while( true ) {
        pxVar10 = (undefined8 *)((int8)paxVar4 + iVar6 + -0x10);
        xVar23 = pxVar10[1];
        pxVar11 = (undefined8 *)((int8)paxVar4 + iVar6 + -0x20);
        xVar24 = *pxVar11;
        xVar25 = pxVar11[1];
        paxVar3 = paxVar4 + -8;
        *(undefined8 *)paxVar4[-1] = *pxVar10;
        *(undefined8 *)(paxVar4[-1] + 8) = xVar23;
        *(undefined8 *)paxVar4[-2] = xVar24;
        *(undefined8 *)(paxVar4[-2] + 8) = xVar25;
        pxVar10 = (undefined8 *)((int8)paxVar4 + iVar6 + -0x30);
        xVar23 = pxVar10[1];
        pxVar11 = (undefined8 *)((int8)paxVar4 + iVar6 + -0x40);
        xVar24 = *pxVar11;
        xVar25 = pxVar11[1];
        uVar8 = uVar8 - 1;
        *(undefined8 *)paxVar4[-3] = *pxVar10;
        *(undefined8 *)(paxVar4[-3] + 8) = xVar23;
        *(undefined8 *)paxVar4[-4] = xVar24;
        *(undefined8 *)(paxVar4[-4] + 8) = xVar25;
        pxVar10 = (undefined8 *)((int8)paxVar4 + iVar6 + -0x50);
        xVar23 = pxVar10[1];
        pxVar11 = (undefined8 *)((int8)paxVar4 + iVar6 + -0x60);
        xVar24 = *pxVar11;
        xVar25 = pxVar11[1];
        *(undefined8 *)paxVar4[-5] = *pxVar10;
        *(undefined8 *)(paxVar4[-5] + 8) = xVar23;
        *(undefined8 *)paxVar4[-6] = xVar24;
        *(undefined8 *)(paxVar4[-6] + 8) = xVar25;
        pxVar10 = (undefined8 *)((int8)paxVar4 + iVar6 + -0x70);
        xVar23 = *pxVar10;
        xVar24 = pxVar10[1];
        axVar9 = *(undefined1 (*) [16])((int8)paxVar3 + iVar6);
        if (uVar8 == 0) break;
        *(undefined8 *)paxVar4[-7] = xVar23;
        *(undefined8 *)(paxVar4[-7] + 8) = xVar24;
        *paxVar3 = axVar9;
        paxVar4 = paxVar3;
      }
      *(undefined8 *)paxVar4[-7] = xVar23;
      *(undefined8 *)(paxVar4[-7] + 8) = xVar24;
      uVar7 = uVar7 & 0x7f;
    }
    for (uVar8 = uVar7 >> 4; uVar8 != 0; uVar8 = uVar8 - 1) {
      *paxVar3 = axVar9;
      paxVar3 = paxVar3 + -1;
      axVar9 = *(undefined1 (*) [16])((int8)paxVar3 + iVar6);
    }
    if ((uVar7 & 0xf) != 0) {
      xVar23 = *(undefined8 *)(*in_RDX + 8);
      *(undefined8 *)*in_RCX = *(undefined8 *)*in_RDX;
      *(undefined8 *)(*in_RCX + 8) = xVar23;
    }
    *paxVar3 = axVar9;
    return;
  }
  if ((uint4)__isa_available < 3) {
    if ((in_R8 < 0x801) || (((uint1)__favor & 2) == 0)) {
      xVar23 = *(undefined8 *)*in_RDX;
      xVar24 = *(undefined8 *)(*in_RDX + 8);
      xVar25 = *(undefined8 *)(in_RDX[-1] + in_R8 + 0x10);
      xVar26 = *(undefined8 *)((int8)(in_RDX[-1] + in_R8 + 0x10) + 8);
      paxVar1 = in_RCX;
      if (0x80 < in_R8) {
        iVar6 = (reinterpret_cast<uint8>(in_RCX) & 0xf) - 0x10;
        paxVar1 = (undefined1 (*) [32])((int8)in_RCX - iVar6);
        in_RDX = (undefined1 (*) [32])((int8)in_RDX - iVar6);
        in_R8 = in_R8 + iVar6;
        if (0x80 < in_R8) {
          do {
            xVar27 = *(undefined8 *)(*in_RDX + 8);
            xVar28 = *(undefined8 *)(*in_RDX + 0x10);
            xVar29 = *(undefined8 *)(*in_RDX + 0x18);
            xVar30 = *(undefined8 *)in_RDX[1];
            xVar31 = *(undefined8 *)(in_RDX[1] + 8);
            xVar32 = *(undefined8 *)(in_RDX[1] + 0x10);
            xVar33 = *(undefined8 *)(in_RDX[1] + 0x18);
            *(undefined8 *)*paxVar1 = *(undefined8 *)*in_RDX;
            *(undefined8 *)(*paxVar1 + 8) = xVar27;
            *(undefined8 *)(*paxVar1 + 0x10) = xVar28;
            *(undefined8 *)(*paxVar1 + 0x18) = xVar29;
            *(undefined8 *)paxVar1[1] = xVar30;
            *(undefined8 *)(paxVar1[1] + 8) = xVar31;
            *(undefined8 *)(paxVar1[1] + 0x10) = xVar32;
            *(undefined8 *)(paxVar1[1] + 0x18) = xVar33;
            axVar9 = *(undefined1 (*) [16])(in_RDX[2] + 0x10);
            axVar12 = *(undefined1 (*) [16])in_RDX[3];
            axVar13 = *(undefined1 (*) [16])(in_RDX[3] + 0x10);
            *(undefined1 (*) [16])paxVar1[2] = *(undefined1 (*) [16])in_RDX[2];
            *(undefined1 (*) [16])(paxVar1[2] + 0x10) = axVar9;
            *(undefined1 (*) [16])paxVar1[3] = axVar12;
            *(undefined1 (*) [16])(paxVar1[3] + 0x10) = axVar13;
            paxVar1 = paxVar1 + 4;
            in_RDX = in_RDX + 4;
            in_R8 = in_R8 - 0x80;
          } while (0x7f < in_R8);
        }
      }
      uVar7 = in_R8 + 0xf & 0xfffffffffffffff0;
      switch(in_R8) {
      case 0x71:
      case 0x72:
      case 0x73:
      case 0x74:
      case 0x75:
      case 0x76:
      case 0x77:
      case 0x78:
      case 0x79:
      case 0x7a:
      case 0x7b:
      case 0x7c:
      case 0x7d:
      case 0x7e:
      case 0x7f:
      case 0x80:
        xVar27 = *(undefined8 *)((int8)(in_RDX[-4] + uVar7) + 8);
        *(undefined8 *)(paxVar1[-4] + uVar7) = *(undefined8 *)(in_RDX[-4] + uVar7);
        *(undefined8 *)((int8)(paxVar1[-4] + uVar7) + 8) = xVar27;
      case 0x61:
      case 0x62:
      case 99:
      case 100:
      case 0x65:
      case 0x66:
      case 0x67:
      case 0x68:
      case 0x69:
      case 0x6a:
      case 0x6b:
      case 0x6c:
      case 0x6d:
      case 0x6e:
      case 0x6f:
      case 0x70:
        xVar27 = *(undefined8 *)((int8)(in_RDX[-4] + uVar7 + 0x10) + 8);
        *(undefined8 *)(paxVar1[-4] + uVar7 + 0x10) = *(undefined8 *)(in_RDX[-4] + uVar7 + 0x10);
        *(undefined8 *)((int8)(paxVar1[-4] + uVar7 + 0x10) + 8) = xVar27;
      case 0x51:
      case 0x52:
      case 0x53:
      case 0x54:
      case 0x55:
      case 0x56:
      case 0x57:
      case 0x58:
      case 0x59:
      case 0x5a:
      case 0x5b:
      case 0x5c:
      case 0x5d:
      case 0x5e:
      case 0x5f:
      case 0x60:
        xVar27 = *(undefined8 *)((int8)(in_RDX[-3] + uVar7) + 8);
        *(undefined8 *)(paxVar1[-3] + uVar7) = *(undefined8 *)(in_RDX[-3] + uVar7);
        *(undefined8 *)((int8)(paxVar1[-3] + uVar7) + 8) = xVar27;
      case 0x41:
      case 0x42:
      case 0x43:
      case 0x44:
      case 0x45:
      case 0x46:
      case 0x47:
      case 0x48:
      case 0x49:
      case 0x4a:
      case 0x4b:
      case 0x4c:
      case 0x4d:
      case 0x4e:
      case 0x4f:
      case 0x50:
        xVar27 = *(undefined8 *)((int8)(in_RDX[-3] + uVar7 + 0x10) + 8);
        *(undefined8 *)(paxVar1[-3] + uVar7 + 0x10) = *(undefined8 *)(in_RDX[-3] + uVar7 + 0x10);
        *(undefined8 *)((int8)(paxVar1[-3] + uVar7 + 0x10) + 8) = xVar27;
      case 0x31:
      case 0x32:
      case 0x33:
      case 0x34:
      case 0x35:
      case 0x36:
      case 0x37:
      case 0x38:
      case 0x39:
      case 0x3a:
      case 0x3b:
      case 0x3c:
      case 0x3d:
      case 0x3e:
      case 0x3f:
      case 0x40:
        xVar27 = *(undefined8 *)((int8)(in_RDX[-2] + uVar7) + 8);
        *(undefined8 *)(paxVar1[-2] + uVar7) = *(undefined8 *)(in_RDX[-2] + uVar7);
        *(undefined8 *)((int8)(paxVar1[-2] + uVar7) + 8) = xVar27;
      case 0x21:
      case 0x22:
      case 0x23:
      case 0x24:
      case 0x25:
      case 0x26:
      case 0x27:
      case 0x28:
      case 0x29:
      case 0x2a:
      case 0x2b:
      case 0x2c:
      case 0x2d:
      case 0x2e:
      case 0x2f:
      case 0x30:
        xVar27 = *(undefined8 *)((int8)(in_RDX[-2] + uVar7 + 0x10) + 8);
        *(undefined8 *)(paxVar1[-2] + uVar7 + 0x10) = *(undefined8 *)(in_RDX[-2] + uVar7 + 0x10);
        *(undefined8 *)((int8)(paxVar1[-2] + uVar7 + 0x10) + 8) = xVar27;
      case 0x11:
      case 0x12:
      case 0x13:
      case 0x14:
      case 0x15:
      case 0x16:
      case 0x17:
      case 0x18:
      case 0x19:
      case 0x1a:
      case 0x1b:
      case 0x1c:
      case 0x1d:
      case 0x1e:
      case 0x1f:
      case 0x20:
        xVar27 = *(undefined8 *)((int8)(in_RDX[-1] + uVar7) + 8);
        *(undefined8 *)(paxVar1[-1] + uVar7) = *(undefined8 *)(in_RDX[-1] + uVar7);
        *(undefined8 *)((int8)(paxVar1[-1] + uVar7) + 8) = xVar27;
      default:
        *(undefined8 *)(paxVar1[-1] + in_R8 + 0x10) = xVar25;
        *(undefined8 *)((int8)(paxVar1[-1] + in_R8 + 0x10) + 8) = xVar26;
      case 0:
        *(undefined8 *)*in_RCX = xVar23;
        *(undefined8 *)(*in_RCX + 8) = xVar24;
        return;
      }
    }
  }
  else if (((in_R8 < 0x2001) || (0x180000 < in_R8)) || (((uint1)__favor & 2) == 0)) {
    axVar14 = *in_RDX;
    axVar15 = *(undefined1 (*) [32])(in_RDX[-1] + in_R8);
    paxVar1 = in_RCX;
    if (0x100 < in_R8) {
      iVar6 = (reinterpret_cast<uint8>(in_RCX) & 0x1f) - 0x20;
      paxVar1 = (undefined1 (*) [32])((int8)in_RCX - iVar6);
      in_RDX = (undefined1 (*) [32])((int8)in_RDX - iVar6);
      in_R8 = in_R8 + iVar6;
      if (0x100 < in_R8) {
        if (0x180000 < in_R8) {
          do {
            uVar7 = in_R8;
            paxVar5 = in_RDX;
            paxVar2 = paxVar1;
            axVar16 = paxVar5[1];
            axVar17 = paxVar5[2];
            axVar18 = paxVar5[3];
            axVar19 = vmovntdq_avx(*paxVar5);
            *paxVar2 = axVar19;
            axVar16 = vmovntdq_avx(axVar16);
            paxVar2[1] = axVar16;
            axVar16 = vmovntdq_avx(axVar17);
            paxVar2[2] = axVar16;
            axVar16 = vmovntdq_avx(axVar18);
            paxVar2[3] = axVar16;
            axVar16 = paxVar5[5];
            axVar17 = paxVar5[6];
            axVar18 = paxVar5[7];
            axVar19 = vmovntdq_avx(paxVar5[4]);
            paxVar2[4] = axVar19;
            axVar16 = vmovntdq_avx(axVar16);
            paxVar2[5] = axVar16;
            axVar16 = vmovntdq_avx(axVar17);
            paxVar2[6] = axVar16;
            axVar16 = vmovntdq_avx(axVar18);
            paxVar2[7] = axVar16;
            paxVar1 = paxVar2 + 8;
            in_RDX = paxVar5 + 8;
            in_R8 = uVar7 - 0x100;
          } while (0xff < uVar7 - 0x100);
          uVar8 = uVar7 - 0xe1 & 0xffffffffffffffe0;
          switch(uVar7) {
          case 0x1e1:
          case 0x1e2:
          case 0x1e3:
          case 0x1e4:
          case 0x1e5:
          case 0x1e6:
          case 0x1e7:
          case 0x1e8:
          case 0x1e9:
          case 0x1ea:
          case 0x1eb:
          case 0x1ec:
          case 0x1ed:
          case 0x1ee:
          case 0x1ef:
          case 0x1f0:
          case 0x1f1:
          case 0x1f2:
          case 499:
          case 500:
          case 0x1f5:
          case 0x1f6:
          case 0x1f7:
          case 0x1f8:
          case 0x1f9:
          case 0x1fa:
          case 0x1fb:
          case 0x1fc:
          case 0x1fd:
          case 0x1fe:
          case 0x1ff:
            axVar16 = vmovntdq_avx(*(undefined1 (*) [32])(*paxVar5 + uVar8));
            *(undefined1 (*) [32])(*paxVar2 + uVar8) = axVar16;
          case 0x1c1:
          case 0x1c2:
          case 0x1c3:
          case 0x1c4:
          case 0x1c5:
          case 0x1c6:
          case 0x1c7:
          case 0x1c8:
          case 0x1c9:
          case 0x1ca:
          case 0x1cb:
          case 0x1cc:
          case 0x1cd:
          case 0x1ce:
          case 0x1cf:
          case 0x1d0:
          case 0x1d1:
          case 0x1d2:
          case 0x1d3:
          case 0x1d4:
          case 0x1d5:
          case 0x1d6:
          case 0x1d7:
          case 0x1d8:
          case 0x1d9:
          case 0x1da:
          case 0x1db:
          case 0x1dc:
          case 0x1dd:
          case 0x1de:
          case 0x1df:
          case 0x1e0:
            axVar16 = vmovntdq_avx(*(undefined1 (*) [32])(paxVar5[1] + uVar8));
            *(undefined1 (*) [32])(paxVar2[1] + uVar8) = axVar16;
          case 0x1a1:
          case 0x1a2:
          case 0x1a3:
          case 0x1a4:
          case 0x1a5:
          case 0x1a6:
          case 0x1a7:
          case 0x1a8:
          case 0x1a9:
          case 0x1aa:
          case 0x1ab:
          case 0x1ac:
          case 0x1ad:
          case 0x1ae:
          case 0x1af:
          case 0x1b0:
          case 0x1b1:
          case 0x1b2:
          case 0x1b3:
          case 0x1b4:
          case 0x1b5:
          case 0x1b6:
          case 0x1b7:
          case 0x1b8:
          case 0x1b9:
          case 0x1ba:
          case 0x1bb:
          case 0x1bc:
          case 0x1bd:
          case 0x1be:
          case 0x1bf:
          case 0x1c0:
            axVar16 = vmovntdq_avx(*(undefined1 (*) [32])(paxVar5[2] + uVar8));
            *(undefined1 (*) [32])(paxVar2[2] + uVar8) = axVar16;
          case 0x181:
          case 0x182:
          case 0x183:
          case 0x184:
          case 0x185:
          case 0x186:
          case 0x187:
          case 0x188:
          case 0x189:
          case 0x18a:
          case 0x18b:
          case 0x18c:
          case 0x18d:
          case 0x18e:
          case 399:
          case 400:
          case 0x191:
          case 0x192:
          case 0x193:
          case 0x194:
          case 0x195:
          case 0x196:
          case 0x197:
          case 0x198:
          case 0x199:
          case 0x19a:
          case 0x19b:
          case 0x19c:
          case 0x19d:
          case 0x19e:
          case 0x19f:
          case 0x1a0:
            axVar16 = vmovntdq_avx(*(undefined1 (*) [32])(paxVar5[3] + uVar8));
            *(undefined1 (*) [32])(paxVar2[3] + uVar8) = axVar16;
          case 0x161:
          case 0x162:
          case 0x163:
          case 0x164:
          case 0x165:
          case 0x166:
          case 0x167:
          case 0x168:
          case 0x169:
          case 0x16a:
          case 0x16b:
          case 0x16c:
          case 0x16d:
          case 0x16e:
          case 0x16f:
          case 0x170:
          case 0x171:
          case 0x172:
          case 0x173:
          case 0x174:
          case 0x175:
          case 0x176:
          case 0x177:
          case 0x178:
          case 0x179:
          case 0x17a:
          case 0x17b:
          case 0x17c:
          case 0x17d:
          case 0x17e:
          case 0x17f:
          case 0x180:
            axVar16 = vmovntdq_avx(*(undefined1 (*) [32])(paxVar5[4] + uVar8));
            *(undefined1 (*) [32])(paxVar2[4] + uVar8) = axVar16;
          case 0x141:
          case 0x142:
          case 0x143:
          case 0x144:
          case 0x145:
          case 0x146:
          case 0x147:
          case 0x148:
          case 0x149:
          case 0x14a:
          case 0x14b:
          case 0x14c:
          case 0x14d:
          case 0x14e:
          case 0x14f:
          case 0x150:
          case 0x151:
          case 0x152:
          case 0x153:
          case 0x154:
          case 0x155:
          case 0x156:
          case 0x157:
          case 0x158:
          case 0x159:
          case 0x15a:
          case 0x15b:
          case 0x15c:
          case 0x15d:
          case 0x15e:
          case 0x15f:
          case 0x160:
            axVar16 = vmovntdq_avx(*(undefined1 (*) [32])(paxVar5[5] + uVar8));
            *(undefined1 (*) [32])(paxVar2[5] + uVar8) = axVar16;
          case 0x121:
          case 0x122:
          case 0x123:
          case 0x124:
          case 0x125:
          case 0x126:
          case 0x127:
          case 0x128:
          case 0x129:
          case 0x12a:
          case 299:
          case 300:
          case 0x12d:
          case 0x12e:
          case 0x12f:
          case 0x130:
          case 0x131:
          case 0x132:
          case 0x133:
          case 0x134:
          case 0x135:
          case 0x136:
          case 0x137:
          case 0x138:
          case 0x139:
          case 0x13a:
          case 0x13b:
          case 0x13c:
          case 0x13d:
          case 0x13e:
          case 0x13f:
          case 0x140:
            axVar16 = vmovntdq_avx(*(undefined1 (*) [32])(paxVar5[6] + uVar8));
            *(undefined1 (*) [32])(paxVar2[6] + uVar8) = axVar16;
          default:
            *(undefined1 (*) [32])(paxVar2[-1] + uVar7) = axVar15;
          case 0x100:
            *in_RCX = axVar14;
            return;
          }
        }
        do {
          axVar16 = in_RDX[1];
          axVar17 = in_RDX[2];
          axVar18 = in_RDX[3];
          *paxVar1 = *in_RDX;
          paxVar1[1] = axVar16;
          paxVar1[2] = axVar17;
          paxVar1[3] = axVar18;
          axVar16 = in_RDX[5];
          axVar17 = in_RDX[6];
          axVar18 = in_RDX[7];
          paxVar1[4] = in_RDX[4];
          paxVar1[5] = axVar16;
          paxVar1[6] = axVar17;
          paxVar1[7] = axVar18;
          paxVar1 = paxVar1 + 8;
          in_RDX = in_RDX + 8;
          in_R8 = in_R8 - 0x100;
        } while (0xff < in_R8);
      }
    }
    uVar7 = in_R8 + 0x1f & 0xffffffffffffffe0;
    switch(in_R8) {
    case 0xe1:
    case 0xe2:
    case 0xe3:
    case 0xe4:
    case 0xe5:
    case 0xe6:
    case 0xe7:
    case 0xe8:
    case 0xe9:
    case 0xea:
    case 0xeb:
    case 0xec:
    case 0xed:
    case 0xee:
    case 0xef:
    case 0xf0:
    case 0xf1:
    case 0xf2:
    case 0xf3:
    case 0xf4:
    case 0xf5:
    case 0xf6:
    case 0xf7:
    case 0xf8:
    case 0xf9:
    case 0xfa:
    case 0xfb:
    case 0xfc:
    case 0xfd:
    case 0xfe:
    case 0xff:
    case 0x100:
      *(undefined1 (*) [32])(paxVar1[-8] + uVar7) = *(undefined1 (*) [32])(in_RDX[-8] + uVar7);
    case 0xc1:
    case 0xc2:
    case 0xc3:
    case 0xc4:
    case 0xc5:
    case 0xc6:
    case 199:
    case 200:
    case 0xc9:
    case 0xca:
    case 0xcb:
    case 0xcc:
    case 0xcd:
    case 0xce:
    case 0xcf:
    case 0xd0:
    case 0xd1:
    case 0xd2:
    case 0xd3:
    case 0xd4:
    case 0xd5:
    case 0xd6:
    case 0xd7:
    case 0xd8:
    case 0xd9:
    case 0xda:
    case 0xdb:
    case 0xdc:
    case 0xdd:
    case 0xde:
    case 0xdf:
    case 0xe0:
      *(undefined1 (*) [32])(paxVar1[-7] + uVar7) = *(undefined1 (*) [32])(in_RDX[-7] + uVar7);
    case 0xa1:
    case 0xa2:
    case 0xa3:
    case 0xa4:
    case 0xa5:
    case 0xa6:
    case 0xa7:
    case 0xa8:
    case 0xa9:
    case 0xaa:
    case 0xab:
    case 0xac:
    case 0xad:
    case 0xae:
    case 0xaf:
    case 0xb0:
    case 0xb1:
    case 0xb2:
    case 0xb3:
    case 0xb4:
    case 0xb5:
    case 0xb6:
    case 0xb7:
    case 0xb8:
    case 0xb9:
    case 0xba:
    case 0xbb:
    case 0xbc:
    case 0xbd:
    case 0xbe:
    case 0xbf:
    case 0xc0:
      *(undefined1 (*) [32])(paxVar1[-6] + uVar7) = *(undefined1 (*) [32])(in_RDX[-6] + uVar7);
    case 0x81:
    case 0x82:
    case 0x83:
    case 0x84:
    case 0x85:
    case 0x86:
    case 0x87:
    case 0x88:
    case 0x89:
    case 0x8a:
    case 0x8b:
    case 0x8c:
    case 0x8d:
    case 0x8e:
    case 0x8f:
    case 0x90:
    case 0x91:
    case 0x92:
    case 0x93:
    case 0x94:
    case 0x95:
    case 0x96:
    case 0x97:
    case 0x98:
    case 0x99:
    case 0x9a:
    case 0x9b:
    case 0x9c:
    case 0x9d:
    case 0x9e:
    case 0x9f:
    case 0xa0:
      *(undefined1 (*) [32])(paxVar1[-5] + uVar7) = *(undefined1 (*) [32])(in_RDX[-5] + uVar7);
    case 0x61:
    case 0x62:
    case 99:
    case 100:
    case 0x65:
    case 0x66:
    case 0x67:
    case 0x68:
    case 0x69:
    case 0x6a:
    case 0x6b:
    case 0x6c:
    case 0x6d:
    case 0x6e:
    case 0x6f:
    case 0x70:
    case 0x71:
    case 0x72:
    case 0x73:
    case 0x74:
    case 0x75:
    case 0x76:
    case 0x77:
    case 0x78:
    case 0x79:
    case 0x7a:
    case 0x7b:
    case 0x7c:
    case 0x7d:
    case 0x7e:
    case 0x7f:
    case 0x80:
      *(undefined1 (*) [32])(paxVar1[-4] + uVar7) = *(undefined1 (*) [32])(in_RDX[-4] + uVar7);
    case 0x41:
    case 0x42:
    case 0x43:
    case 0x44:
    case 0x45:
    case 0x46:
    case 0x47:
    case 0x48:
    case 0x49:
    case 0x4a:
    case 0x4b:
    case 0x4c:
    case 0x4d:
    case 0x4e:
    case 0x4f:
    case 0x50:
    case 0x51:
    case 0x52:
    case 0x53:
    case 0x54:
    case 0x55:
    case 0x56:
    case 0x57:
    case 0x58:
    case 0x59:
    case 0x5a:
    case 0x5b:
    case 0x5c:
    case 0x5d:
    case 0x5e:
    case 0x5f:
    case 0x60:
      *(undefined1 (*) [32])(paxVar1[-3] + uVar7) = *(undefined1 (*) [32])(in_RDX[-3] + uVar7);
    case 0x21:
    case 0x22:
    case 0x23:
    case 0x24:
    case 0x25:
    case 0x26:
    case 0x27:
    case 0x28:
    case 0x29:
    case 0x2a:
    case 0x2b:
    case 0x2c:
    case 0x2d:
    case 0x2e:
    case 0x2f:
    case 0x30:
    case 0x31:
    case 0x32:
    case 0x33:
    case 0x34:
    case 0x35:
    case 0x36:
    case 0x37:
    case 0x38:
    case 0x39:
    case 0x3a:
    case 0x3b:
    case 0x3c:
    case 0x3d:
    case 0x3e:
    case 0x3f:
    case 0x40:
      *(undefined1 (*) [32])(paxVar1[-2] + uVar7) = *(undefined1 (*) [32])(in_RDX[-2] + uVar7);
    default:
      *(undefined1 (*) [32])(paxVar1[-1] + in_R8) = axVar15;
    case 0:
      *in_RCX = axVar14;
      return;
    }
  }
  for (; in_R8 != 0; in_R8 = in_R8 - 1) {
    (*in_RCX)[0] = (*in_RDX)[0];
    in_RDX = (undefined1 (*) [32])(*in_RDX + 1);
    in_RCX = (undefined1 (*) [32])(*in_RCX + 1);
  }
  return;
}
```
