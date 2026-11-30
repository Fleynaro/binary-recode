# Function `acrt::free_locale` at `0x1400037F4`

## Function information

- **Entry address:** `0x1400037F4`
- **Name:** `acrt::free_locale`
- **Namespace:** `acrt`
- **Signature:** `void_t __cdecl free_locale(::crt::locale::data* param_1)`
- **Body ranges:** `0x1400037F4-0x140003969`
- **Body address count:** `374`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `4`
- **Calling functions:** `2`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [_free_base.md](_free_base.md) — `_free_base` at `0x140002C00`
- [acrt__locale__free_lc_time_if_unreferenced.md](acrt__locale__free_lc_time_if_unreferenced.md) — `acrt::locale::free_lc_time_if_unreferenced` at `0x140003994`
- [acrt__locale__free_monetary.md](acrt__locale__free_monetary.md) — `free_monetary` at `0x140004B20`
- [acrt__locale__free_numeric.md](acrt__locale__free_numeric.md) — `free_numeric` at `0x140004C2C`

### Calling functions

- [replace_current_thread_locale_nolock.md](replace_current_thread_locale_nolock.md) — `replace_current_thread_locale_nolock` at `0x140002EC0`
- [_updatetlocinfoEx_nolock.md](_updatetlocinfoEx_nolock.md) — `_updatetlocinfoEx_nolock` at `0x140003B0C`

</details>

## Low p-code

- **Original instructions:** `89`
- **P-code instructions (operations):** `386`

<details>
<summary>Expand low p-code</summary>

### `0x1400037F4` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x1400037F9` `MOV qword ptr [RSP + 0x10],RBP`

```text
unique_9D00:8 = INT_ADD(0x10:8, RSP)
unique_D500:8 = COPY(RBP)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x1400037FE` `MOV qword ptr [RSP + 0x18],RSI`

```text
unique_9D00:8 = INT_ADD(0x18:8, RSP)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140003803` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140003804` `SUB RSP,0x20`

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

### `0x140003808` `MOV RAX,qword ptr [RCX + 0xf8]`

```text
unique_9100:8 = INT_ADD(RCX, 0xF8:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000380F` `MOV RBX,RCX`

```text
RBX = COPY(RCX)
```

### `0x140003812` `TEST RAX,RAX`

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

### `0x140003815` `JZ 0x140003890`

```text
CBRANCH(ram[0x140003890]:8, ZF)
```

### `0x140003817` `LEA RCX,[0x140019720]`

```text
RCX = COPY(0x140019720:8)
```

### `0x14000381E` `CMP RAX,RCX`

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

### `0x140003821` `JZ 0x140003890`

```text
CBRANCH(ram[0x140003890]:8, ZF)
```

### `0x140003823` `MOV RAX,qword ptr [RBX + 0xe0]`

```text
unique_9100:8 = INT_ADD(RBX, 0xE0:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000382A` `TEST RAX,RAX`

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

### `0x14000382D` `JZ 0x140003890`

```text
CBRANCH(ram[0x140003890]:8, ZF)
```

### `0x14000382F` `CMP dword ptr [RAX],0x0`

```text
unique_23D00:4 = LOAD(ram, RAX)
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

### `0x140003832` `JNZ 0x140003890`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140003890]:8, unique_24F00:1)
```

### `0x140003834` `MOV RCX,qword ptr [RBX + 0xf0]`

```text
unique_9100:8 = INT_ADD(RBX, 0xF0:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000383B` `TEST RCX,RCX`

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

### `0x14000383E` `JZ 0x140003856`

```text
CBRANCH(ram[0x140003856]:8, ZF)
```

### `0x140003840` `CMP dword ptr [RCX],0x0`

```text
unique_23D00:4 = LOAD(ram, RCX)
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

### `0x140003843` `JNZ 0x140003856`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140003856]:8, unique_24F00:1)
```

### `0x140003845` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000384A:8)
CALL(ram[0x140002C00]:8)
```

### `0x14000384A` `MOV RCX,qword ptr [RBX + 0xf8]`

```text
unique_9100:8 = INT_ADD(RBX, 0xF8:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RCX = COPY(unique_23E00:8)
```

### `0x140003851` `CALL 0x140004b20`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140003856:8)
CALL(ram[0x140004B20]:8)
```

### `0x140003856` `MOV RCX,qword ptr [RBX + 0xe8]`

```text
unique_9100:8 = INT_ADD(RBX, 0xE8:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000385D` `TEST RCX,RCX`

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

### `0x140003860` `JZ 0x140003878`

```text
CBRANCH(ram[0x140003878]:8, ZF)
```

### `0x140003862` `CMP dword ptr [RCX],0x0`

```text
unique_23D00:4 = LOAD(ram, RCX)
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

### `0x140003865` `JNZ 0x140003878`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140003878]:8, unique_24F00:1)
```

### `0x140003867` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000386C:8)
CALL(ram[0x140002C00]:8)
```

### `0x14000386C` `MOV RCX,qword ptr [RBX + 0xf8]`

```text
unique_9100:8 = INT_ADD(RBX, 0xF8:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RCX = COPY(unique_23E00:8)
```

### `0x140003873` `CALL 0x140004c2c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140003878:8)
CALL(ram[0x140004C2C]:8)
```

### `0x140003878` `MOV RCX,qword ptr [RBX + 0xe0]`

```text
unique_9100:8 = INT_ADD(RBX, 0xE0:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000387F` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140003884:8)
CALL(ram[0x140002C00]:8)
```

### `0x140003884` `MOV RCX,qword ptr [RBX + 0xf8]`

```text
unique_9100:8 = INT_ADD(RBX, 0xF8:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000388B` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140003890:8)
CALL(ram[0x140002C00]:8)
```

### `0x140003890` `MOV RAX,qword ptr [RBX + 0x100]`

```text
unique_9100:8 = INT_ADD(RBX, 0x100:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RAX = COPY(unique_23E00:8)
```

### `0x140003897` `TEST RAX,RAX`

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

### `0x14000389A` `JZ 0x1400038e3`

```text
CBRANCH(ram[0x1400038E3]:8, ZF)
```

### `0x14000389C` `CMP dword ptr [RAX],0x0`

```text
unique_23D00:4 = LOAD(ram, RAX)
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

### `0x14000389F` `JNZ 0x1400038e3`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x1400038E3]:8, unique_24F00:1)
```

### `0x1400038A1` `MOV RCX,qword ptr [RBX + 0x108]`

```text
unique_9100:8 = INT_ADD(RBX, 0x108:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RCX = COPY(unique_23E00:8)
```

### `0x1400038A8` `SUB RCX,0xfe`

```text
CF = INT_LESS(RCX, 0xFE:8)
OF = INT_SBORROW(RCX, 0xFE:8)
RCX = INT_SUB(RCX, 0xFE:8)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400038AF` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400038B4:8)
CALL(ram[0x140002C00]:8)
```

### `0x1400038B4` `MOV RCX,qword ptr [RBX + 0x110]`

```text
unique_9100:8 = INT_ADD(RBX, 0x110:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RCX = COPY(unique_23E00:8)
```

### `0x1400038BB` `MOV EDI,0x80`

```text
RDI = COPY(0x80:8)
```

### `0x1400038C0` `SUB RCX,RDI`

```text
CF = INT_LESS(RCX, RDI)
OF = INT_SBORROW(RCX, RDI)
RCX = INT_SUB(RCX, RDI)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400038C3` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400038C8:8)
CALL(ram[0x140002C00]:8)
```

### `0x1400038C8` `MOV RCX,qword ptr [RBX + 0x118]`

```text
unique_9100:8 = INT_ADD(RBX, 0x118:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RCX = COPY(unique_23E00:8)
```

### `0x1400038CF` `SUB RCX,RDI`

```text
CF = INT_LESS(RCX, RDI)
OF = INT_SBORROW(RCX, RDI)
RCX = INT_SUB(RCX, RDI)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400038D2` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400038D7:8)
CALL(ram[0x140002C00]:8)
```

### `0x1400038D7` `MOV RCX,qword ptr [RBX + 0x100]`

```text
unique_9100:8 = INT_ADD(RBX, 0x100:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RCX = COPY(unique_23E00:8)
```

### `0x1400038DE` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400038E3:8)
CALL(ram[0x140002C00]:8)
```

### `0x1400038E3` `MOV RCX,qword ptr [RBX + 0x120]`

```text
unique_9100:8 = INT_ADD(RBX, 0x120:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RCX = COPY(unique_23E00:8)
```

### `0x1400038EA` `CALL 0x140003994`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400038EF:8)
CALL(ram[0x140003994]:8)
```

### `0x1400038EF` `LEA RSI,[RBX + 0x128]`

```text
unique_9100:8 = INT_ADD(RBX, 0x128:8)
RSI = COPY(unique_9100:8)
```

### `0x1400038F6` `MOV EBP,0x6`

```text
RBP = COPY(0x6:8)
```

### `0x1400038FB` `LEA RDI,[RBX + 0x38]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x38:8)
RDI = COPY(unique_8F00:8)
```

### `0x1400038FF` `LEA RAX,[0x1400191d8]`

```text
RAX = COPY(0x1400191D8:8)
```

### `0x140003906` `CMP qword ptr [RDI + -0x10],RAX`

```text
unique_8F00:8 = INT_ADD(RDI, 0xFFFFFFFFFFFFFFF0:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
unique_79A00:8 = COPY(unique_23E00:8)
CF = INT_LESS(unique_79A00:8, RAX)
OF = INT_SBORROW(unique_79A00:8, RAX)
unique_79C00:8 = INT_SUB(unique_79A00:8, RAX)
SF = INT_SLESS(unique_79C00:8, 0x0:8)
ZF = INT_EQUAL(unique_79C00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79C00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000390A` `JZ 0x140003926`

```text
CBRANCH(ram[0x140003926]:8, ZF)
```

### `0x14000390C` `MOV RCX,qword ptr [RDI]`

```text
unique_23E00:8 = LOAD(ram, RDI)
RCX = COPY(unique_23E00:8)
```

### `0x14000390F` `TEST RCX,RCX`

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

### `0x140003912` `JZ 0x140003926`

```text
CBRANCH(ram[0x140003926]:8, ZF)
```

### `0x140003914` `CMP dword ptr [RCX],0x0`

```text
unique_23D00:4 = LOAD(ram, RCX)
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

### `0x140003917` `JNZ 0x140003926`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140003926]:8, unique_24F00:1)
```

### `0x140003919` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000391E:8)
CALL(ram[0x140002C00]:8)
```

### `0x14000391E` `MOV RCX,qword ptr [RSI]`

```text
unique_23E00:8 = LOAD(ram, RSI)
RCX = COPY(unique_23E00:8)
```

### `0x140003921` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140003926:8)
CALL(ram[0x140002C00]:8)
```

### `0x140003926` `CMP qword ptr [RDI + -0x18],0x0`

```text
unique_8F00:8 = INT_ADD(RDI, 0xFFFFFFFFFFFFFFE8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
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

### `0x14000392B` `JZ 0x140003940`

```text
CBRANCH(ram[0x140003940]:8, ZF)
```

### `0x14000392D` `MOV RCX,qword ptr [RDI + -0x8]`

```text
unique_8F00:8 = INT_ADD(RDI, 0xFFFFFFFFFFFFFFF8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x140003931` `TEST RCX,RCX`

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

### `0x140003934` `JZ 0x140003940`

```text
CBRANCH(ram[0x140003940]:8, ZF)
```

### `0x140003936` `CMP dword ptr [RCX],0x0`

```text
unique_23D00:4 = LOAD(ram, RCX)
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

### `0x140003939` `JNZ 0x140003940`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140003940]:8, unique_24F00:1)
```

### `0x14000393B` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140003940:8)
CALL(ram[0x140002C00]:8)
```

### `0x140003940` `ADD RSI,0x8`

```text
CF = INT_CARRY(RSI, 0x8:8)
OF = INT_SCARRY(RSI, 0x8:8)
RSI = INT_ADD(RSI, 0x8:8)
SF = INT_SLESS(RSI, 0x0:8)
ZF = INT_EQUAL(RSI, 0x0:8)
unique_58300:8 = INT_AND(RSI, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140003944` `ADD RDI,0x20`

```text
CF = INT_CARRY(RDI, 0x20:8)
OF = INT_SCARRY(RDI, 0x20:8)
RDI = INT_ADD(RDI, 0x20:8)
SF = INT_SLESS(RDI, 0x0:8)
ZF = INT_EQUAL(RDI, 0x0:8)
unique_58300:8 = INT_AND(RDI, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140003948` `SUB RBP,0x1`

```text
CF = INT_LESS(RBP, 0x1:8)
OF = INT_SBORROW(RBP, 0x1:8)
RBP = INT_SUB(RBP, 0x1:8)
SF = INT_SLESS(RBP, 0x0:8)
ZF = INT_EQUAL(RBP, 0x0:8)
unique_58300:8 = INT_AND(RBP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000394C` `JNZ 0x1400038ff`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x1400038FF]:8, unique_24F00:1)
```

### `0x14000394E` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x140003951` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x140003956` `MOV RBP,qword ptr [RSP + 0x38]`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBP = COPY(unique_23E00:8)
```

### `0x14000395B` `MOV RSI,qword ptr [RSP + 0x40]`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RSI = COPY(unique_23E00:8)
```

### `0x140003960` `ADD RSP,0x20`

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

### `0x140003964` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x140003965` `JMP 0x140002c00`

```text
BRANCH(ram[0x140002C00]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1` | `PdbFunctionType_4221` |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_1400037F4/FUN_1400037F4.h"
#include "types/builtins.h"
#include "types/pdb/crt/locale/locale.h"
#include "functions/FUN_140002C00/FUN_140002C00.h"
#include "functions/FUN_140003994/FUN_140003994.h"
#include "functions/FUN_140004B20/FUN_140004B20.h"
#include "functions/FUN_140004C2C/FUN_140004C2C.h"
#include "globals/data/acrt/default.h"

namespace acrt {

void_t __cdecl free_locale(::crt::locale::data* param_1)

{
  int8 iVar1;
  wchar_t* *ppwVar2;
  int4* *ppiVar3;
  int4* piVar4;

  if ((((param_1->lconv != 0) && (param_1->lconv != (lconv*)0x140019720)) &&
      (param_1->lconv_intl_refcount != 0)) && (*param_1->lconv_intl_refcount == 0)) {
    piVar4 = param_1->lconv_mon_refcount;
    if ((piVar4 != 0) && (*piVar4 == 0)) {
      _free_base(piVar4);
      acrt::locale::free_monetary(param_1->lconv);
    }
    piVar4 = param_1->lconv_num_refcount;
    if ((piVar4 != 0) && (*piVar4 == 0)) {
      _free_base(piVar4);
      acrt::locale::free_numeric(param_1->lconv);
    }
    _free_base(param_1->lconv_intl_refcount);
    _free_base(param_1->lconv);
  }
  if ((param_1->ctype1_refcount != 0) && (*param_1->ctype1_refcount == 0)) {
    _free_base(param_1->ctype1 + -0x7f);
    _free_base(param_1->pclmap + -0x80);
    _free_base(param_1->pcumap + -0x80);
    _free_base(param_1->ctype1_refcount);
  }
  acrt::locale::free_lc_time_if_unreferenced(param_1->lc_time_curr);
  ppwVar2 = param_1->locale_name;
  iVar1 = 6;
  ppiVar3 = &param_1->lc_category[0].wrefcount;
  do {
    if ((((wchar_t*)ppiVar3[-2] != (wchar_t*)0x1400191d8) && (piVar4 = *ppiVar3, piVar4 != 0)) &&
       (*piVar4 == 0)) {
      _free_base(piVar4);
      _free_base(*ppwVar2);
    }
    if (((((crt::locale::refcount *)(ppiVar3 + -3))->locale != 0) &&
        (piVar4 = ppiVar3[-1], piVar4 != 0)) && (*piVar4 == 0)) {
      _free_base(piVar4);
    }
    ppwVar2 = ppwVar2 + 1;
    ppiVar3 = ppiVar3 + 4;
    iVar1 = iVar1 + -1;
  } while (iVar1 != 0);
  _free_base(param_1);
  return;
}
} // namespace acrt
```
