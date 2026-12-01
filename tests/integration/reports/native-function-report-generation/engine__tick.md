# Function `engine::tick` at `0x1400018B0`

## Function information

- **Entry address:** `0x1400018B0`
- **Name:** `engine::tick`
- **Namespace:** `engine`
- **Signature:** `uint4 __cdecl tick(int4 param_1, int1* param_2)`
- **Body ranges:** `0x1400018B0-0x140001B2D`
- **Body address count:** `638`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `25`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [demangle_fixture__Calculator__add.md](demangle_fixture__Calculator__add.md) — `add` at `0x140001070`
- [demangle_fixture__Calculator__scale.md](demangle_fixture__Calculator__scale.md) — `scale` at `0x140001090`
- [overload_fixture__combine__1400010B0.md](overload_fixture__combine__1400010B0.md) — `combine` at `0x1400010B0`
- [overloaded_sum.md](overloaded_sum.md) — `overloaded_sum` at `0x140001120`
- [overloaded_sum_float.md](overloaded_sum_float.md) — `overloaded_sum_float` at `0x140001130`
- [recursive_score.md](recursive_score.md) — `recursive_score` at `0x140001150`
- [mutual_alpha.md](mutual_alpha.md) — `mutual_alpha` at `0x140001180`
- [switch_mode.md](switch_mode.md) — `switch_mode` at `0x1400011E0`
- [sparse_mode.md](sparse_mode.md) — `sparse_mode` at `0x140001260`
- [invoke_callback.md](invoke_callback.md) — `invoke_callback` at `0x140001290`
- [update_entity_pointer.md](update_entity_pointer.md) — `update_entity_pointer` at `0x140001300`
- [engine__Player__Player.md](engine__Player__Player.md) — `Player` at `0x140001F20`
- [engine__ScriptAsset__ScriptAsset.md](engine__ScriptAsset__ScriptAsset.md) — `ScriptAsset` at `0x140001F50`
- [engine__TextureAsset__TextureAsset.md](engine__TextureAsset__TextureAsset.md) — `TextureAsset` at `0x140001F80`
- [engine__Vehicle__Vehicle.md](engine__Vehicle__Vehicle.md) — `Vehicle` at `0x140001FC0`
- [engine__Player___Player.md](engine__Player___Player.md) — `_Player` at `0x140002030`
- [engine__ScriptAsset___ScriptAsset.md](engine__ScriptAsset___ScriptAsset.md) — `_ScriptAsset` at `0x140002050`
- [engine__TextureAsset___TextureAsset.md](engine__TextureAsset___TextureAsset.md) — `_TextureAsset` at `0x140002060`
- [engine__Vehicle___Vehicle.md](engine__Vehicle___Vehicle.md) — `_Vehicle` at `0x140002070`
- [engine__ScriptAsset__checksum.md](engine__ScriptAsset__checksum.md) — `checksum` at `0x140002090`
- [engine__Ped__damage.md](engine__Ped__damage.md) — `damage` at `0x1400020A0`
- [engine__Vehicle__refuel.md](engine__Vehicle__refuel.md) — `refuel` at `0x1400020F0`
- [engine__Player__select_weapon.md](engine__Player__select_weapon.md) — `select_weapon` at `0x140002100`
- [engine__ScriptAsset__size.md](engine__ScriptAsset__size.md) — `size` at `0x140002120`
- [engine__TextureAsset__size.md](engine__TextureAsset__size.md) — `size` at `0x140002140`

### Calling functions

- [fixture_entry.md](fixture_entry.md) — `fixture_entry` at `0x140001C30`

</details>

## Low p-code

- **Original instructions:** `148`
- **P-code instructions (operations):** `528`

<details>
<summary>Expand low p-code</summary>

### `0x1400018B0` `MOV qword ptr [RSP + 0x10],RBX`

```text
unique_9D00:8 = INT_ADD(0x10:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x1400018B5` `MOV dword ptr [RSP + 0x8],ECX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D400:4 = COPY(ECX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x1400018B9` `PUSH RBP`

```text
unique_4F900:8 = COPY(RBP)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400018BA` `PUSH RSI`

```text
unique_4F900:8 = COPY(RSI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400018BB` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400018BC` `PUSH R12`

```text
unique_4F900:8 = COPY(R12)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400018BE` `PUSH R13`

```text
unique_4F900:8 = COPY(R13)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400018C0` `PUSH R14`

```text
unique_4F900:8 = COPY(R14)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400018C2` `PUSH R15`

```text
unique_4F900:8 = COPY(R15)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400018C4` `SUB RSP,0xd0`

```text
CF = INT_LESS(RSP, 0xD0:8)
OF = INT_SBORROW(RSP, 0xD0:8)
RSP = INT_SUB(RSP, 0xD0:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400018CB` `MOV EAX,ECX`

```text
EAX = COPY(ECX)
RAX = INT_ZEXT(EAX)
```

### `0x1400018CD` `MOVAPS xmmword ptr [RSP + 0xc0], XMM6`

```text
unique_A600:8 = INT_ADD(0xC0:8, RSP)
unique_D700:16 = COPY(XMM6)
STORE(ram, unique_A600:8, unique_D700:16)
```

### `0x1400018D5` `XOR EAX,0x55aa`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EAX = INT_XOR(EAX, 0x55AA:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400018DA` `MOV R9D,0x5a`

```text
R9 = COPY(0x5A:8)
```

### `0x1400018E0` `MOV dword ptr [RSP + 0x128],EAX`

```text
unique_A600:8 = INT_ADD(0x128:8, RSP)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_A600:8, unique_D400:4)
```

### `0x1400018E7` `MOV RBX,RDX`

```text
RBX = COPY(RDX)
```

### `0x1400018EA` `MOV EAX,dword ptr [RSP + 0x128]`

```text
unique_A600:8 = INT_ADD(0x128:8, RSP)
unique_23D00:4 = LOAD(ram, unique_A600:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x1400018F1` `MOV EDI,ECX`

```text
EDI = COPY(ECX)
RDI = INT_ZEXT(EDI)
```

### `0x1400018F3` `MOV R8,qword ptr [0x140019ad0]`

```text
R8 = COPY(ram[0x140019AD0]:8)
```

### `0x1400018FA` `LEA RCX,[RSP + 0x78]`

```text
unique_9D00:8 = INT_ADD(0x78:8, RSP)
RCX = COPY(unique_9D00:8)
```

### `0x1400018FF` `ADD R8,RAX`

```text
CF = INT_CARRY(R8, RAX)
OF = INT_SCARRY(R8, RAX)
R8 = INT_ADD(R8, RAX)
SF = INT_SLESS(R8, 0x0:8)
ZF = INT_EQUAL(R8, 0x0:8)
unique_58300:8 = INT_AND(R8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001902` `MOV qword ptr [RSP + 0x30],R8`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D500:8 = COPY(R8)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140001907` `MOV R8,RDX`

```text
R8 = COPY(RDX)
```

### `0x14000190A` `MOV EAX,dword ptr [RSP + 0x128]`

```text
unique_A600:8 = INT_ADD(0x128:8, RSP)
unique_23D00:4 = LOAD(ram, unique_A600:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140001911` `LEA EDX,[R9 + -0x4f]`

```text
unique_8F00:8 = INT_ADD(R9, 0xFFFFFFFFFFFFFFB1:8)
EDX = SUBPIECE(unique_8F00:8, 0x0:4)
RDX = INT_ZEXT(EDX)
```

### `0x140001915` `MOV byte ptr [RSP + 0x120],AL`

```text
unique_A600:8 = INT_ADD(0x120:8, RSP)
unique_D200:1 = COPY(AL)
STORE(ram, unique_A600:8, unique_D200:1)
```

### `0x14000191C` `CALL 0x140001fc0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001921:8)
CALL(ram[0x140001FC0]:8)
```

### `0x140001921` `MOV R9D,0x64`

```text
R9 = COPY(0x64:8)
```

### `0x140001927` `MOV dword ptr [RSP + 0x20],0x1234`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D400:4 = COPY(0x1234:4)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x14000192F` `MOV R8,RBX`

```text
R8 = COPY(RBX)
```

### `0x140001932` `LEA RCX,[RSP + 0x98]`

```text
unique_A600:8 = INT_ADD(0x98:8, RSP)
RCX = COPY(unique_A600:8)
```

### `0x14000193A` `LEA EDX,[R9 + -0x4e]`

```text
unique_8F00:8 = INT_ADD(R9, 0xFFFFFFFFFFFFFFB2:8)
EDX = SUBPIECE(unique_8F00:8, 0x0:4)
RDX = INT_ZEXT(EDX)
```

### `0x14000193E` `CALL 0x140001f20`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001943:8)
CALL(ram[0x140001F20]:8)
```

### `0x140001943` `MOV R9D,0x20`

```text
R9 = COPY(0x20:8)
```

### `0x140001949` `LEA RCX,[RSP + 0x60]`

```text
unique_9D00:8 = INT_ADD(0x60:8, RSP)
RCX = COPY(unique_9D00:8)
```

### `0x14000194E` `MOV EDX,0x7001`

```text
RDX = COPY(0x7001:8)
```

### `0x140001953` `LEA R8D,[R9 + 0x20]`

```text
unique_8F00:8 = INT_ADD(R9, 0x20:8)
R8D = SUBPIECE(unique_8F00:8, 0x0:4)
R8 = INT_ZEXT(R8D)
```

### `0x140001957` `CALL 0x140001f80`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000195C:8)
CALL(ram[0x140001F80]:8)
```

### `0x14000195C` `MOV EDX,0x7002`

```text
RDX = COPY(0x7002:8)
```

### `0x140001961` `LEA RCX,[RSP + 0x48]`

```text
unique_9D00:8 = INT_ADD(0x48:8, RSP)
RCX = COPY(unique_9D00:8)
```

### `0x140001966` `MOV R8D,0x1000`

```text
R8 = COPY(0x1000:8)
```

### `0x14000196C` `CALL 0x140001f50`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001971:8)
CALL(ram[0x140001F50]:8)
```

### `0x140001971` `MOV ECX,EDI`

```text
ECX = COPY(EDI)
RCX = INT_ZEXT(ECX)
```

### `0x140001973` `LEA RAX,[RSP + 0x78]`

```text
unique_9D00:8 = INT_ADD(0x78:8, RSP)
RAX = COPY(unique_9D00:8)
```

### `0x140001978` `MOV qword ptr [RSP + 0x38],RAX`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000197D` `AND ECX,0x1`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
ECX = INT_AND(ECX, 0x1:4)
RCX = INT_ZEXT(ECX)
SF = INT_SLESS(ECX, 0x0:4)
ZF = INT_EQUAL(ECX, 0x0:4)
unique_58300:4 = INT_AND(ECX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001980` `LEA RAX,[RSP + 0x98]`

```text
unique_A600:8 = INT_ADD(0x98:8, RSP)
RAX = COPY(unique_A600:8)
```

### `0x140001988` `MOV EDX,EDI`

```text
EDX = COPY(EDI)
RDX = INT_ZEXT(EDX)
```

### `0x14000198A` `MOV qword ptr [RSP + 0x40],RAX`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000198F` `MOV RCX,qword ptr [RSP + RCX*0x8 + 0x38]`

```text
unique_9E00:8 = INT_ADD(0x38:8, RSP)
unique_9F00:8 = INT_MULT(RCX, 0x8:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_23E00:8 = LOAD(ram, unique_A100:8)
RCX = COPY(unique_23E00:8)
```

### `0x140001994` `CALL 0x140001300`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001999:8)
CALL(ram[0x140001300]:8)
```

### `0x140001999` `MOV EDX,0x5`

```text
RDX = COPY(0x5:8)
```

### `0x14000199E` `LEA RCX,[RSP + 0x78]`

```text
unique_9D00:8 = INT_ADD(0x78:8, RSP)
RCX = COPY(unique_9D00:8)
```

### `0x1400019A3` `MOV R12D,EAX`

```text
R12D = COPY(EAX)
R12 = INT_ZEXT(R12D)
```

### `0x1400019A6` `CALL 0x1400020f0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400019AB:8)
CALL(ram[0x1400020F0]:8)
```

### `0x1400019AB` `MOV EDX,0x5678`

```text
RDX = COPY(0x5678:8)
```

### `0x1400019B0` `LEA RCX,[RSP + 0x98]`

```text
unique_A600:8 = INT_ADD(0x98:8, RSP)
RCX = COPY(unique_A600:8)
```

### `0x1400019B8` `CALL 0x140002100`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400019BD:8)
CALL(ram[0x140002100]:8)
```

### `0x1400019BD` `MOV EBP,EDI`

```text
EBP = COPY(EDI)
RBP = INT_ZEXT(EBP)
```

### `0x1400019BF` `LEA RCX,[RSP + 0x98]`

```text
unique_A600:8 = INT_ADD(0x98:8, RSP)
RCX = COPY(unique_A600:8)
```

### `0x1400019C7` `AND EBP,0x3`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EBP = INT_AND(EBP, 0x3:4)
RBP = INT_ZEXT(EBP)
SF = INT_SLESS(EBP, 0x0:4)
ZF = INT_EQUAL(EBP, 0x0:4)
unique_58300:4 = INT_AND(EBP, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400019CA` `MOV EDX,EBP`

```text
EDX = COPY(EBP)
RDX = INT_ZEXT(EDX)
```

### `0x1400019CC` `CALL 0x1400020a0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400019D1:8)
CALL(ram[0x1400020A0]:8)
```

### `0x1400019D1` `MOV EDX,dword ptr [RSP + 0x128]`

```text
unique_A600:8 = INT_ADD(0x128:8, RSP)
unique_23D00:4 = LOAD(ram, unique_A600:8)
EDX = COPY(unique_23D00:4)
RDX = INT_ZEXT(EDX)
```

### `0x1400019D8` `LEA RCX,[RSP + 0x48]`

```text
unique_9D00:8 = INT_ADD(0x48:8, RSP)
RCX = COPY(unique_9D00:8)
```

### `0x1400019DD` `CALL 0x140002090`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400019E2:8)
CALL(ram[0x140002090]:8)
```

### `0x1400019E2` `LEA RCX,[RSP + 0x60]`

```text
unique_9D00:8 = INT_ADD(0x60:8, RSP)
RCX = COPY(unique_9D00:8)
```

### `0x1400019E7` `MOV R13D,EAX`

```text
R13D = COPY(EAX)
R13 = INT_ZEXT(R13D)
```

### `0x1400019EA` `CALL 0x140002140`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400019EF:8)
CALL(ram[0x140002140]:8)
```

### `0x1400019EF` `LEA RCX,[RSP + 0x48]`

```text
unique_9D00:8 = INT_ADD(0x48:8, RSP)
RCX = COPY(unique_9D00:8)
```

### `0x1400019F4` `ADD R13D,EAX`

```text
CF = INT_CARRY(R13D, EAX)
OF = INT_SCARRY(R13D, EAX)
R13D = INT_ADD(R13D, EAX)
R13 = INT_ZEXT(R13D)
SF = INT_SLESS(R13D, 0x0:4)
ZF = INT_EQUAL(R13D, 0x0:4)
unique_58300:4 = INT_AND(R13D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400019F7` `CALL 0x140002120`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400019FC:8)
CALL(ram[0x140002120]:8)
```

### `0x1400019FC` `MOV EDX,dword ptr [RSP + 0x128]`

```text
unique_A600:8 = INT_ADD(0x128:8, RSP)
unique_23D00:4 = LOAD(ram, unique_A600:8)
EDX = COPY(unique_23D00:4)
RDX = INT_ZEXT(EDX)
```

### `0x140001A03` `MOV ECX,EDI`

```text
ECX = COPY(EDI)
RCX = INT_ZEXT(ECX)
```

### `0x140001A05` `ADD R13D,EAX`

```text
CF = INT_CARRY(R13D, EAX)
OF = INT_SCARRY(R13D, EAX)
R13D = INT_ADD(R13D, EAX)
R13 = INT_ZEXT(R13D)
SF = INT_SLESS(R13D, 0x0:4)
ZF = INT_EQUAL(R13D, 0x0:4)
unique_58300:4 = INT_AND(R13D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001A08` `CALL 0x140001290`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001A0D:8)
CALL(ram[0x140001290]:8)
```

### `0x140001A0D` `MOV R8D,0x5`

```text
R8 = COPY(0x5:8)
```

### `0x140001A13` `LEA RCX,[RSP + 0x128]`

```text
unique_A600:8 = INT_ADD(0x128:8, RSP)
RCX = COPY(unique_A600:8)
```

### `0x140001A1B` `MOV EDX,EDI`

```text
EDX = COPY(EDI)
RDX = INT_ZEXT(EDX)
```

### `0x140001A1D` `MOV R15D,EAX`

```text
R15D = COPY(EAX)
R15 = INT_ZEXT(R15D)
```

### `0x140001A20` `CALL 0x140001070`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001A25:8)
CALL(ram[0x140001070]:8)
```

### `0x140001A25` `MOV ECX,0x2`

```text
RCX = COPY(0x2:8)
```

### `0x140001A2A` `MOV R14D,EAX`

```text
R14D = COPY(EAX)
R14 = INT_ZEXT(R14D)
```

### `0x140001A2D` `CALL 0x140001090`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001A32:8)
CALL(ram[0x140001090]:8)
```

### `0x140001A32` `MOV ECX,dword ptr [0x140019000]`

```text
ECX = COPY(ram[0x140019000]:4)
RCX = INT_ZEXT(ECX)
```

### `0x140001A38` `ADD R14D,EAX`

```text
CF = INT_CARRY(R14D, EAX)
OF = INT_SCARRY(R14D, EAX)
R14D = INT_ADD(R14D, EAX)
R14 = INT_ZEXT(R14D)
SF = INT_SLESS(R14D, 0x0:4)
ZF = INT_EQUAL(R14D, 0x0:4)
unique_58300:4 = INT_AND(R14D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001A3B` `CALL 0x1400011e0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001A40:8)
CALL(ram[0x1400011E0]:8)
```

### `0x140001A40` `MOV ECX,dword ptr [0x140019000]`

```text
ECX = COPY(ram[0x140019000]:4)
RCX = INT_ZEXT(ECX)
```

### `0x140001A46` `MOV EDI,EAX`

```text
EDI = COPY(EAX)
RDI = INT_ZEXT(EDI)
```

### `0x140001A48` `CALL 0x140001260`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001A4D:8)
CALL(ram[0x140001260]:8)
```

### `0x140001A4D` `ADD EDI,EAX`

```text
CF = INT_CARRY(EDI, EAX)
OF = INT_SCARRY(EDI, EAX)
EDI = INT_ADD(EDI, EAX)
RDI = INT_ZEXT(EDI)
SF = INT_SLESS(EDI, 0x0:4)
ZF = INT_EQUAL(EDI, 0x0:4)
unique_58300:4 = INT_AND(EDI, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001A4F` `LEA ECX,[RBP + 0x2]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x2:8)
ECX = SUBPIECE(unique_8F00:8, 0x0:4)
RCX = INT_ZEXT(ECX)
```

### `0x140001A52` `CALL 0x140001150`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001A57:8)
CALL(ram[0x140001150]:8)
```

### `0x140001A57` `MOV ECX,EBP`

```text
ECX = COPY(EBP)
RCX = INT_ZEXT(ECX)
```

### `0x140001A59` `MOV ESI,EAX`

```text
ESI = COPY(EAX)
RSI = INT_ZEXT(ESI)
```

### `0x140001A5B` `CALL 0x140001180`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001A60:8)
CALL(ram[0x140001180]:8)
```

### `0x140001A60` `MOV EBP,dword ptr [RSP + 0x110]`

```text
unique_A600:8 = INT_ADD(0x110:8, RSP)
unique_23D00:4 = LOAD(ram, unique_A600:8)
EBP = COPY(unique_23D00:4)
RBP = INT_ZEXT(EBP)
```

### `0x140001A67` `ADD ESI,EAX`

```text
CF = INT_CARRY(ESI, EAX)
OF = INT_SCARRY(ESI, EAX)
ESI = INT_ADD(ESI, EAX)
RSI = INT_ZEXT(ESI)
SF = INT_SLESS(ESI, 0x0:4)
ZF = INT_EQUAL(ESI, 0x0:4)
unique_58300:4 = INT_AND(ESI, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001A69` `MOVSS XMM1, dword ptr [0x14000e39c]`

```text
XMM1_Da = COPY(ram[0x14000E39C]:4)
XMM1_Db = COPY(0x0:4)
XMM1_Dc = COPY(0x0:4)
XMM1_Dd = COPY(0x0:4)
```

### `0x140001A71` `MOVD XMM0, EBP`

```text
XMM0 = INT_ZEXT(EBP)
```

### `0x140001A75` `CVTDQ2PS XMM0, XMM0`

```text
XMM0_Da = INT2FLOAT(XMM0_Da)
XMM0_Db = INT2FLOAT(XMM0_Db)
XMM0_Dc = INT2FLOAT(XMM0_Dc)
XMM0_Dd = INT2FLOAT(XMM0_Dd)
```

### `0x140001A78` `CALL 0x140001130`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001A7D:8)
CALL(ram[0x140001130]:8)
```

### `0x140001A7D` `MOV EDX,EDI`

```text
EDX = COPY(EDI)
RDX = INT_ZEXT(EDX)
```

### `0x140001A7F` `MOV ECX,R12D`

```text
ECX = COPY(R12D)
RCX = INT_ZEXT(ECX)
```

### `0x140001A82` `MOVAPS XMM6, XMM0`

```text
XMM6_Da = COPY(XMM0_Da)
XMM6_Db = COPY(XMM0_Db)
XMM6_Dc = COPY(XMM0_Dc)
XMM6_Dd = COPY(XMM0_Dd)
```

### `0x140001A85` `CALL 0x140001120`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001A8A:8)
CALL(ram[0x140001120]:8)
```

### `0x140001A8A` `MOV EDX,0x3`

```text
RDX = COPY(0x3:8)
```

### `0x140001A8F` `MOV ECX,EBP`

```text
ECX = COPY(EBP)
RCX = INT_ZEXT(ECX)
```

### `0x140001A91` `MOV EBX,EAX`

```text
EBX = COPY(EAX)
RBX = INT_ZEXT(EBX)
```

### `0x140001A93` `CALL 0x1400010b0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001A98:8)
CALL(ram[0x1400010B0]:8)
```

### `0x140001A98` `MOVZX ECX,byte ptr [RSP + 0x120]`

```text
unique_A600:8 = INT_ADD(0x120:8, RSP)
unique_23B00:1 = LOAD(ram, unique_A600:8)
ECX = INT_ZEXT(unique_23B00:1)
RCX = INT_ZEXT(ECX)
```

### `0x140001AA0` `ADD EBX,EAX`

```text
CF = INT_CARRY(EBX, EAX)
OF = INT_SCARRY(EBX, EAX)
EBX = INT_ADD(EBX, EAX)
RBX = INT_ZEXT(EBX)
SF = INT_SLESS(EBX, 0x0:4)
ZF = INT_EQUAL(EBX, 0x0:4)
unique_58300:4 = INT_AND(EBX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001AA2` `MOV RDI,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RDI = COPY(unique_23E00:8)
```

### `0x140001AA7` `ADD EBX,ECX`

```text
CF = INT_CARRY(EBX, ECX)
OF = INT_SCARRY(EBX, ECX)
EBX = INT_ADD(EBX, ECX)
RBX = INT_ZEXT(EBX)
SF = INT_SLESS(EBX, 0x0:4)
ZF = INT_EQUAL(EBX, 0x0:4)
unique_58300:4 = INT_AND(EBX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001AA9` `CVTTSS2SI RCX, XMM6`

```text
RCX = FLOAT_TRUNC(XMM6_Da)
```

### `0x140001AAE` `ADD EBX,ECX`

```text
CF = INT_CARRY(EBX, ECX)
OF = INT_SCARRY(EBX, ECX)
EBX = INT_ADD(EBX, ECX)
RBX = INT_ZEXT(EBX)
SF = INT_SLESS(EBX, 0x0:4)
ZF = INT_EQUAL(EBX, 0x0:4)
unique_58300:4 = INT_AND(EBX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001AB0` `MOV ECX,dword ptr [0x140019ad8]`

```text
ECX = COPY(ram[0x140019AD8]:4)
RCX = INT_ZEXT(ECX)
```

### `0x140001AB6` `ADD EDI,EBX`

```text
CF = INT_CARRY(EDI, EBX)
OF = INT_SCARRY(EDI, EBX)
EDI = INT_ADD(EDI, EBX)
RDI = INT_ZEXT(EDI)
SF = INT_SLESS(EDI, 0x0:4)
ZF = INT_EQUAL(EDI, 0x0:4)
unique_58300:4 = INT_AND(EDI, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001AB8` `ADD EDI,ESI`

```text
CF = INT_CARRY(EDI, ESI)
OF = INT_SCARRY(EDI, ESI)
EDI = INT_ADD(EDI, ESI)
RDI = INT_ZEXT(EDI)
SF = INT_SLESS(EDI, 0x0:4)
ZF = INT_EQUAL(EDI, 0x0:4)
unique_58300:4 = INT_AND(EDI, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001ABA` `ADD EDI,R14D`

```text
CF = INT_CARRY(EDI, R14D)
OF = INT_SCARRY(EDI, R14D)
EDI = INT_ADD(EDI, R14D)
RDI = INT_ZEXT(EDI)
SF = INT_SLESS(EDI, 0x0:4)
ZF = INT_EQUAL(EDI, 0x0:4)
unique_58300:4 = INT_AND(EDI, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001ABD` `ADD EDI,R15D`

```text
CF = INT_CARRY(EDI, R15D)
OF = INT_SCARRY(EDI, R15D)
EDI = INT_ADD(EDI, R15D)
RDI = INT_ZEXT(EDI)
SF = INT_SLESS(EDI, 0x0:4)
ZF = INT_EQUAL(EDI, 0x0:4)
unique_58300:4 = INT_AND(EDI, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001AC0` `ADD EDI,R13D`

```text
CF = INT_CARRY(EDI, R13D)
OF = INT_SCARRY(EDI, R13D)
EDI = INT_ADD(EDI, R13D)
RDI = INT_ZEXT(EDI)
SF = INT_SLESS(EDI, 0x0:4)
ZF = INT_EQUAL(EDI, 0x0:4)
unique_58300:4 = INT_AND(EDI, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001AC3` `XOR ECX,EDI`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
ECX = INT_XOR(ECX, EDI)
RCX = INT_ZEXT(ECX)
SF = INT_SLESS(ECX, 0x0:4)
ZF = INT_EQUAL(ECX, 0x0:4)
unique_58300:4 = INT_AND(ECX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001AC5` `MOV dword ptr [0x140019ad8],ECX`

```text
ram[0x140019AD8]:4 = COPY(ECX)
```

### `0x140001ACB` `MOV RDX,qword ptr [0x140019ad0]`

```text
RDX = COPY(ram[0x140019AD0]:8)
```

### `0x140001AD2` `MOV ECX,EDI`

```text
ECX = COPY(EDI)
RCX = INT_ZEXT(ECX)
```

### `0x140001AD4` `ADD RDX,RCX`

```text
CF = INT_CARRY(RDX, RCX)
OF = INT_SCARRY(RDX, RCX)
RDX = INT_ADD(RDX, RCX)
SF = INT_SLESS(RDX, 0x0:8)
ZF = INT_EQUAL(RDX, 0x0:8)
unique_58300:8 = INT_AND(RDX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001AD7` `LEA RCX,[RSP + 0x48]`

```text
unique_9D00:8 = INT_ADD(0x48:8, RSP)
RCX = COPY(unique_9D00:8)
```

### `0x140001ADC` `MOV qword ptr [0x140019ad0],RDX`

```text
ram[0x140019AD0]:8 = COPY(RDX)
```

### `0x140001AE3` `CALL 0x140002050`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001AE8:8)
CALL(ram[0x140002050]:8)
```

### `0x140001AE8` `LEA RCX,[RSP + 0x60]`

```text
unique_9D00:8 = INT_ADD(0x60:8, RSP)
RCX = COPY(unique_9D00:8)
```

### `0x140001AED` `CALL 0x140002060`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001AF2:8)
CALL(ram[0x140002060]:8)
```

### `0x140001AF2` `LEA RCX,[RSP + 0x98]`

```text
unique_A600:8 = INT_ADD(0x98:8, RSP)
RCX = COPY(unique_A600:8)
```

### `0x140001AFA` `CALL 0x140002030`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001AFF:8)
CALL(ram[0x140002030]:8)
```

### `0x140001AFF` `LEA RCX,[RSP + 0x78]`

```text
unique_9D00:8 = INT_ADD(0x78:8, RSP)
RCX = COPY(unique_9D00:8)
```

### `0x140001B04` `CALL 0x140002070`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001B09:8)
CALL(ram[0x140002070]:8)
```

### `0x140001B09` `MOV RBX,qword ptr [RSP + 0x118]`

```text
unique_A600:8 = INT_ADD(0x118:8, RSP)
unique_23E00:8 = LOAD(ram, unique_A600:8)
RBX = COPY(unique_23E00:8)
```

### `0x140001B11` `MOV EAX,EDI`

```text
EAX = COPY(EDI)
RAX = INT_ZEXT(EAX)
```

### `0x140001B13` `MOVAPS XMM6, xmmword ptr [RSP + 0xc0]`

```text
unique_A600:8 = INT_ADD(0xC0:8, RSP)
unique_D700:16 = LOAD(ram, unique_A600:8)
unique_10E300:16 = COPY(unique_D700:16)
XMM6_Da = COPY(unique_10E300:4)
XMM6_Db = COPY(unique_10E304:4)
XMM6_Dc = COPY(unique_10E308:4)
XMM6_Dd = COPY(unique_10E30C:4)
```

### `0x140001B1B` `ADD RSP,0xd0`

```text
CF = INT_CARRY(RSP, 0xD0:8)
OF = INT_SCARRY(RSP, 0xD0:8)
RSP = INT_ADD(RSP, 0xD0:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001B22` `POP R15`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R15 = COPY(unique_A7200:8)
```

### `0x140001B24` `POP R14`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R14 = COPY(unique_A7200:8)
```

### `0x140001B26` `POP R13`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R13 = COPY(unique_A7200:8)
```

### `0x140001B28` `POP R12`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R12 = COPY(unique_A7200:8)
```

### `0x140001B2A` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x140001B2B` `POP RSI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RSI = COPY(unique_A7200:8)
```

### `0x140001B2C` `POP RBP`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBP = COPY(unique_A7200:8)
```

### `0x140001B2D` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1` | [`int4`](types/int4.md) |
| Parameter `param_2` | `PdbFunctionType_4178` |
| Return type | [`uint4`](types/uint4.md) |

## Decompiled C

```c
#include "functions/FUN_1400018B0/FUN_1400018B0.h"
#include "types/builtins.h"
#include "types/pdb/demangle_fixture/demangle_fixture.h"
#include "types/pdb/engine/engine.h"
#include "functions/FUN_140001070/FUN_140001070.h"
#include "functions/FUN_140001090/FUN_140001090.h"
#include "functions/FUN_1400010B0/FUN_1400010B0.h"
#include "functions/FUN_140001120/FUN_140001120.h"
#include "functions/FUN_140001130/FUN_140001130.h"
#include "functions/FUN_140001150/FUN_140001150.h"
#include "functions/FUN_140001180/FUN_140001180.h"
#include "functions/FUN_1400011E0/FUN_1400011E0.h"
#include "functions/FUN_140001260/FUN_140001260.h"
#include "functions/FUN_140001290/FUN_140001290.h"
#include "functions/FUN_140001300/FUN_140001300.h"
#include "functions/FUN_140001F20/FUN_140001F20.h"
#include "functions/FUN_140001F50/FUN_140001F50.h"
#include "functions/FUN_140001F80/FUN_140001F80.h"
#include "functions/FUN_140001FC0/FUN_140001FC0.h"
#include "functions/FUN_140002030/FUN_140002030.h"
#include "functions/FUN_140002050/FUN_140002050.h"
#include "functions/FUN_140002060/FUN_140002060.h"
#include "functions/FUN_140002070/FUN_140002070.h"
#include "functions/FUN_140002090/FUN_140002090.h"
#include "functions/FUN_1400020A0/FUN_1400020A0.h"
#include "functions/FUN_1400020F0/FUN_1400020F0.h"
#include "functions/FUN_140002100/FUN_140002100.h"
#include "functions/FUN_140002120/FUN_140002120.h"
#include "functions/FUN_140002140/FUN_140002140.h"
#include "globals/data/engine/default.h"

namespace engine {

uint4 __cdecl tick(int4 param_1, int1* param_2)

{
  uint4 uVar1;
  int4 iVar2;
  uint4 uVar3;
  uint4 uVar4;
  uint4 uVar5;
  uint4 uVar6;
  int4 iVar7;
  int4 iVar8;
  int4 iVar9;
  int4 iVar10;
  int4 iVar11;
  int4 iVar12;
  uint4 uVar13;
  float4 fVar14;
  int4 iVar15;
  uint4 local_res20 [2];
  engine::Vehicle_ *local_d0;
  engine::Player_ *local_c8;
  engine::ScriptAsset_ local_c0;
  engine::TextureAsset_ local_a8;
  engine::Vehicle_ local_90;
  engine::Player_ local_70;

  uVar1 = param_1 ^ 0x55aa;
  iVar15 = (int4)global_ticks;
  local_res20[0] = uVar1;
  engine::Vehicle::Vehicle(&local_90,0xb,param_2,0x5a);
  engine::Player::Player(&local_70,0x16,param_2,100,0x1234);
  engine::TextureAsset::TextureAsset(&local_a8,0x7001,0x40,0x20);
  engine::ScriptAsset::ScriptAsset(&local_c0,0x7002,0x1000);
  local_d0 = &local_90;
  local_c8 = &local_70;
  iVar2 = update_entity_pointer((engine::Entity_*)(&local_d0)[param_1 & 1],param_1);
  engine::Vehicle::refuel(&local_90,5);
  engine::Player::select_weapon(&local_70,0x5678);
  uVar13 = param_1 & 3;
  engine::Ped::damage((engine::Ped_*)&local_70,uVar13);
  uVar3 = engine::ScriptAsset::checksum(&local_c0,local_res20[0]);
  uVar4 = engine::TextureAsset::size(&local_a8);
  uVar5 = engine::ScriptAsset::size(&local_c0);
  uVar6 = invoke_callback(param_1,local_res20[0]);
  iVar7 = demangle_fixture::Calculator::add((demangle_fixture::Calculator_*)local_res20,param_1,5);
  iVar8 = demangle_fixture::Calculator::scale(2);
  iVar9 = switch_mode(_data);
  iVar10 = sparse_mode(_data);
  iVar11 = recursive_score(uVar13 + 2);
  iVar12 = mutual_alpha(uVar13);
  fVar14 = overloaded_sum_float((float4)param_1,__real_40000000);
  iVar2 = overloaded_sum(iVar2,iVar9 + iVar10);
  iVar9 = overload_fixture::combine(param_1,3);
  uVar1 = iVar15 + uVar1 + iVar2 + iVar9 + (uVar1 & 0xff) + (int4)(int8)fVar14 + iVar11 + iVar12 +
          iVar7 + iVar8 + uVar6 + uVar3 + uVar4 + uVar5;
  static_cache = static_cache ^ uVar1;
  global_ticks = global_ticks + uVar1;
  engine::ScriptAsset::_ScriptAsset(&local_c0);
  engine::TextureAsset::_TextureAsset(&local_a8);
  engine::Player::_Player(&local_70);
  engine::Vehicle::_Vehicle(&local_90);
  return uVar1;
}
} // namespace engine
```
