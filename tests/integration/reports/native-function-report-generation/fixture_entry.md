# Function `fixture_entry` at `0x140001C30`

## Function information

- **Entry address:** `0x140001C30`
- **Name:** `fixture_entry`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl fixture_entry(void)`
- **Body ranges:** `0x140001C30-0x140001EA5`
- **Body address count:** `630`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `26`
- **Calling functions:** `0`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [filler_engine_a.md](filler_engine_a.md) — `filler_engine_a` at `0x140001000`
- [filler_engine_b.md](filler_engine_b.md) — `filler_engine_b` at `0x140001020`
- [filler_engine_c.md](filler_engine_c.md) — `filler_engine_c` at `0x140001040`
- [filler_engine_d.md](filler_engine_d.md) — `filler_engine_d` at `0x140001060`
- [invoke_callback.md](invoke_callback.md) — `invoke_callback` at `0x140001290`
- [snapshot__damage.md](snapshot__damage.md) — `damage` at `0x140001320`
- [abort_path_one.md](abort_path_one.md) — `abort_path_one` at `0x140001360`
- [abort_path_two.md](abort_path_two.md) — `abort_path_two` at `0x140001390`
- [abort_path_three.md](abort_path_three.md) — `abort_path_three` at `0x1400013C0`
- [resource_lookup.md](resource_lookup.md) — `resource_lookup` at `0x1400013F0`
- [system_calls.md](system_calls.md) — `system_calls` at `0x140001470`
- [snapshot__kernel_api.md](snapshot__kernel_api.md) — `kernel_api` at `0x1400014B0`
- [snapshot__kernel_filetime.md](snapshot__kernel_filetime.md) — `kernel_filetime` at `0x1400014D0`
- [snapshot__kernel_heap_publish.md](snapshot__kernel_heap_publish.md) — `kernel_heap_publish` at `0x140001500`
- [snapshot__kernel_heap_graph_publish.md](snapshot__kernel_heap_graph_publish.md) — `kernel_heap_graph_publish` at `0x140001550`
- [snapshot__kernel_api_tail.md](snapshot__kernel_api_tail.md) — `snapshot::kernel_api_tail` at `0x1400015C0`
- [snapshot__global_write_caller.md](snapshot__global_write_caller.md) — `snapshot::global_write_caller` at `0x1400015F0`
- [snapshot__static_qsort.md](snapshot__static_qsort.md) — `snapshot::static_qsort` at `0x140001630`
- [snapshot__nested_leaf.md](snapshot__nested_leaf.md) — `snapshot::nested_leaf` at `0x1400016D0`
- [snapshot__nested_control_flow.md](snapshot__nested_control_flow.md) — `snapshot::nested_control_flow` at `0x140001720`
- [snapshot__pointer_retarget.md](snapshot__pointer_retarget.md) — `snapshot::pointer_retarget` at `0x140001840`
- [engine__tick.md](engine__tick.md) — `engine::tick` at `0x1400018B0`
- [snapshot__eight_argument_caller.md](snapshot__eight_argument_caller.md) — `snapshot::eight_argument_caller` at `0x140001BF0`
- [engine__Ped__Ped.md](engine__Ped__Ped.md) — `Ped` at `0x140001EF0`
- [engine__Ped___Ped.md](engine__Ped___Ped.md) — `_Ped` at `0x140002010`
- [exception_handling_fixture.md](exception_handling_fixture.md) — `exception_handling_fixture` at `0x140002250`

### Calling functions

- None

</details>

## Low p-code

- **Original instructions:** `125`
- **P-code instructions (operations):** `431`

<details>
<summary>Expand low p-code</summary>

### `0x140001C30` `MOV qword ptr [RSP + 0x10],RBX`

```text
unique_9D00:8 = INT_ADD(0x10:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140001C35` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140001C36` `SUB RSP,0x80`

```text
CF = INT_LESS(RSP, 0x80:8)
OF = INT_SBORROW(RSP, 0x80:8)
RSP = INT_SUB(RSP, 0x80:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001C3D` `CALL 0x140001000`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001C42:8)
CALL(ram[0x140001000]:8)
```

### `0x140001C42` `CALL 0x140001020`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001C47:8)
CALL(ram[0x140001020]:8)
```

### `0x140001C47` `CALL 0x140001040`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001C4C:8)
CALL(ram[0x140001040]:8)
```

### `0x140001C4C` `CALL 0x140001060`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001C51:8)
CALL(ram[0x140001060]:8)
```

### `0x140001C51` `CALL 0x1400013f0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001C56:8)
CALL(ram[0x1400013F0]:8)
```

### `0x140001C56` `CALL 0x140001470`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001C5B:8)
CALL(ram[0x140001470]:8)
```

### `0x140001C5B` `CALL 0x140001360`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001C60:8)
CALL(ram[0x140001360]:8)
```

### `0x140001C60` `CALL 0x140001390`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001C65:8)
CALL(ram[0x140001390]:8)
```

### `0x140001C65` `CALL 0x1400013c0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001C6A:8)
CALL(ram[0x1400013C0]:8)
```

### `0x140001C6A` `MOV ECX,dword ptr [0x140019000]`

```text
ECX = COPY(ram[0x140019000]:4)
RCX = INT_ZEXT(ECX)
```

### `0x140001C70` `LEA RDI,[0x14000e290]`

```text
RDI = COPY(0x14000E290:8)
```

### `0x140001C77` `MOV RDX,RDI`

```text
RDX = COPY(RDI)
```

### `0x140001C7A` `CALL 0x1400018b0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001C7F:8)
CALL(ram[0x1400018B0]:8)
```

### `0x140001C7F` `MOV dword ptr [0x140019ac4],EAX`

```text
ram[0x140019AC4]:4 = COPY(EAX)
```

### `0x140001C85` `XOR EBX,EBX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EBX = INT_XOR(EBX, EBX)
RBX = INT_ZEXT(EBX)
SF = INT_SLESS(EBX, 0x0:4)
ZF = INT_EQUAL(EBX, 0x0:4)
unique_58300:4 = INT_AND(EBX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001C87` `NOP word ptr [RAX + RAX*0x1]`

```text
unique_AB00:8 = INT_MULT(RAX, 0x1:8)
unique_AD00:8 = INT_ADD(RAX, unique_AB00:8)
```

### `0x140001C90` `MOV EDX,dword ptr [0x140019ac4]`

```text
EDX = COPY(ram[0x140019AC4]:4)
RDX = INT_ZEXT(EDX)
```

### `0x140001C96` `MOV ECX,EBX`

```text
ECX = COPY(EBX)
RCX = INT_ZEXT(ECX)
```

### `0x140001C98` `CALL 0x140001290`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001C9D:8)
CALL(ram[0x140001290]:8)
```

### `0x140001C9D` `MOV ECX,dword ptr [0x140019ac4]`

```text
ECX = COPY(ram[0x140019AC4]:4)
RCX = INT_ZEXT(ECX)
```

### `0x140001CA3` `INC EBX`

```text
OF = INT_SCARRY(EBX, 0x1:4)
EBX = INT_ADD(EBX, 0x1:4)
RBX = INT_ZEXT(EBX)
SF = INT_SLESS(EBX, 0x0:4)
ZF = INT_EQUAL(EBX, 0x0:4)
unique_58300:4 = INT_AND(EBX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001CA5` `XOR EAX,ECX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EAX = INT_XOR(EAX, ECX)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001CA7` `MOV dword ptr [0x140019ac4],EAX`

```text
ram[0x140019AC4]:4 = COPY(EAX)
```

### `0x140001CAD` `CMP EBX,0x4`

```text
unique_78B00:4 = COPY(EBX)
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

### `0x140001CB0` `JC 0x140001c90`

```text
CBRANCH(ram[0x140001C90]:8, CF)
```

### `0x140001CB2` `MOV ECX,dword ptr [0x140019ac4]`

```text
ECX = COPY(ram[0x140019AC4]:4)
RCX = INT_ZEXT(ECX)
```

### `0x140001CB8` `CALL 0x140002250`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001CBD:8)
CALL(ram[0x140002250]:8)
```

### `0x140001CBD` `MOV ECX,dword ptr [0x140019ac4]`

```text
ECX = COPY(ram[0x140019AC4]:4)
RCX = INT_ZEXT(ECX)
```

### `0x140001CC3` `MOV EDX,0x2`

```text
RDX = COPY(0x2:8)
```

### `0x140001CC8` `MOV dword ptr [RSP + 0x38],0x8`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_D400:4 = COPY(0x8:4)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140001CD0` `XOR EAX,ECX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EAX = INT_XOR(EAX, ECX)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001CD2` `MOV dword ptr [RSP + 0x30],0x7`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D400:4 = COPY(0x7:4)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140001CDA` `MOV dword ptr [RSP + 0x28],0x6`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D400:4 = COPY(0x6:4)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140001CE2` `LEA R9D,[RDX + 0x2]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x2:8)
R9D = SUBPIECE(unique_8F00:8, 0x0:4)
R9 = INT_ZEXT(R9D)
```

### `0x140001CE6` `MOV dword ptr [0x140019ac4],EAX`

```text
ram[0x140019AC4]:4 = COPY(EAX)
```

### `0x140001CEC` `LEA R8D,[RDX + 0x1]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x1:8)
R8D = SUBPIECE(unique_8F00:8, 0x0:4)
R8 = INT_ZEXT(R8D)
```

### `0x140001CF0` `MOV dword ptr [RSP + 0x20],0x5`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D400:4 = COPY(0x5:4)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140001CF8` `LEA ECX,[RDX + -0x1]`

```text
unique_8F00:8 = INT_ADD(RDX, 0xFFFFFFFFFFFFFFFF:8)
ECX = SUBPIECE(unique_8F00:8, 0x0:4)
RCX = INT_ZEXT(ECX)
```

### `0x140001CFB` `CALL 0x140001bf0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001D00:8)
CALL(ram[0x140001BF0]:8)
```

### `0x140001D00` `MOV ECX,dword ptr [0x140019ac4]`

```text
ECX = COPY(ram[0x140019AC4]:4)
RCX = INT_ZEXT(ECX)
```

### `0x140001D06` `MOV R9D,0x32`

```text
R9 = COPY(0x32:8)
```

### `0x140001D0C` `XOR EAX,ECX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EAX = INT_XOR(EAX, ECX)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001D0E` `MOV R8,RDI`

```text
R8 = COPY(RDI)
```

### `0x140001D11` `LEA RCX,[RSP + 0x58]`

```text
unique_9D00:8 = INT_ADD(0x58:8, RSP)
RCX = COPY(unique_9D00:8)
```

### `0x140001D16` `MOV dword ptr [0x140019ac4],EAX`

```text
ram[0x140019AC4]:4 = COPY(EAX)
```

### `0x140001D1C` `LEA EDX,[R9 + -0x11]`

```text
unique_8F00:8 = INT_ADD(R9, 0xFFFFFFFFFFFFFFEF:8)
EDX = SUBPIECE(unique_8F00:8, 0x0:4)
RDX = INT_ZEXT(EDX)
```

### `0x140001D20` `CALL 0x140001ef0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001D25:8)
CALL(ram[0x140001EF0]:8)
```

### `0x140001D25` `MOV EDX,0x7`

```text
RDX = COPY(0x7:8)
```

### `0x140001D2A` `LEA RCX,[RSP + 0x58]`

```text
unique_9D00:8 = INT_ADD(0x58:8, RSP)
RCX = COPY(unique_9D00:8)
```

### `0x140001D2F` `CALL 0x140001320`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001D34:8)
CALL(ram[0x140001320]:8)
```

### `0x140001D34` `MOV ECX,dword ptr [0x140019ac4]`

```text
ECX = COPY(ram[0x140019AC4]:4)
RCX = INT_ZEXT(ECX)
```

### `0x140001D3A` `MOV EDX,0x7`

```text
RDX = COPY(0x7:8)
```

### `0x140001D3F` `XOR EAX,ECX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EAX = INT_XOR(EAX, ECX)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001D41` `XOR ECX,ECX`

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

### `0x140001D43` `MOV dword ptr [0x140019ac4],EAX`

```text
ram[0x140019AC4]:4 = COPY(EAX)
```

### `0x140001D49` `CALL 0x140001320`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001D4E:8)
CALL(ram[0x140001320]:8)
```

### `0x140001D4E` `MOV ECX,dword ptr [0x140019ac4]`

```text
ECX = COPY(ram[0x140019AC4]:4)
RCX = INT_ZEXT(ECX)
```

### `0x140001D54` `XOR EAX,ECX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EAX = INT_XOR(EAX, ECX)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001D56` `MOV dword ptr [0x140019ac4],EAX`

```text
ram[0x140019AC4]:4 = COPY(EAX)
```

### `0x140001D5C` `MOV RCX,0x102030405060708`

```text
RCX = COPY(0x102030405060708:8)
```

### `0x140001D66` `MOV RAX,qword ptr [0x140019ad0]`

```text
RAX = COPY(ram[0x140019AD0]:8)
```

### `0x140001D6D` `XOR RAX,RCX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
RAX = INT_XOR(RAX, RCX)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001D70` `MOV ECX,0x12345678`

```text
RCX = COPY(0x12345678:8)
```

### `0x140001D75` `MOV qword ptr [0x140019ad0],RAX`

```text
ram[0x140019AD0]:8 = COPY(RAX)
```

### `0x140001D7C` `MOV RAX,qword ptr [0x140019ad0]`

```text
RAX = COPY(ram[0x140019AD0]:8)
```

### `0x140001D83` `XOR RAX,RDI`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
RAX = INT_XOR(RAX, RDI)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001D86` `MOV qword ptr [0x140019ad0],RAX`

```text
ram[0x140019AD0]:8 = COPY(RAX)
```

### `0x140001D8D` `CALL 0x1400014b0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001D92:8)
CALL(ram[0x1400014B0]:8)
```

### `0x140001D92` `MOV ECX,dword ptr [0x140019ac4]`

```text
ECX = COPY(ram[0x140019AC4]:4)
RCX = INT_ZEXT(ECX)
```

### `0x140001D98` `MOV EDX,0x5`

```text
RDX = COPY(0x5:8)
```

### `0x140001D9D` `MOVDQA XMM0, xmmword ptr [0x14000e3a0]`

```text
XMM0 = COPY(ram[0x14000E3A0]:16)
```

### `0x140001DA5` `XOR EAX,ECX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EAX = INT_XOR(EAX, ECX)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001DA7` `LEA RCX,[RSP + 0x40]`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
RCX = COPY(unique_9D00:8)
```

### `0x140001DAC` `MOV dword ptr [0x140019ac4],EAX`

```text
ram[0x140019AC4]:4 = COPY(EAX)
```

### `0x140001DB2` `MOVDQU xmmword ptr [RSP + 0x40], XMM0`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_9D00:8, unique_D700:16)
```

### `0x140001DB8` `LEA R8D,[RDX + -0x3]`

```text
unique_8F00:8 = INT_ADD(RDX, 0xFFFFFFFFFFFFFFFD:8)
R8D = SUBPIECE(unique_8F00:8, 0x0:4)
R8 = INT_ZEXT(R8D)
```

### `0x140001DBC` `MOV dword ptr [RSP + 0x50],0x12`

```text
unique_9D00:8 = INT_ADD(0x50:8, RSP)
unique_D400:4 = COPY(0x12:4)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140001DC4` `CALL 0x140001630`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001DC9:8)
CALL(ram[0x140001630]:8)
```

### `0x140001DC9` `MOV R8D,dword ptr [0x140019ac4]`

```text
R8D = COPY(ram[0x140019AC4]:4)
R8 = INT_ZEXT(R8D)
```

### `0x140001DD0` `MOV EDX,0x3`

```text
RDX = COPY(0x3:8)
```

### `0x140001DD5` `XOR EAX,R8D`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EAX = INT_XOR(EAX, R8D)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001DD8` `MOV ECX,0x1234`

```text
RCX = COPY(0x1234:8)
```

### `0x140001DDD` `MOV dword ptr [0x140019ac4],EAX`

```text
ram[0x140019AC4]:4 = COPY(EAX)
```

### `0x140001DE3` `CALL 0x1400016d0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001DE8:8)
CALL(ram[0x1400016D0]:8)
```

### `0x140001DE8` `MOV EDX,dword ptr [0x140019ac4]`

```text
EDX = COPY(ram[0x140019AC4]:4)
RDX = INT_ZEXT(EDX)
```

### `0x140001DEE` `MOV ECX,0x5`

```text
RCX = COPY(0x5:8)
```

### `0x140001DF3` `XOR EAX,EDX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EAX = INT_XOR(EAX, EDX)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001DF5` `MOV dword ptr [0x140019ac4],EAX`

```text
ram[0x140019AC4]:4 = COPY(EAX)
```

### `0x140001DFB` `CALL 0x140001720`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001E00:8)
CALL(ram[0x140001720]:8)
```

### `0x140001E00` `MOV ECX,dword ptr [0x140019ac4]`

```text
ECX = COPY(ram[0x140019AC4]:4)
RCX = INT_ZEXT(ECX)
```

### `0x140001E06` `XOR EAX,ECX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EAX = INT_XOR(EAX, ECX)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001E08` `MOV dword ptr [0x140019ac4],EAX`

```text
ram[0x140019AC4]:4 = COPY(EAX)
```

### `0x140001E0E` `CALL 0x140001840`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001E13:8)
CALL(ram[0x140001840]:8)
```

### `0x140001E13` `MOV ECX,dword ptr [0x140019ac4]`

```text
ECX = COPY(ram[0x140019AC4]:4)
RCX = INT_ZEXT(ECX)
```

### `0x140001E19` `XOR EAX,ECX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EAX = INT_XOR(EAX, ECX)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001E1B` `LEA RCX,[RSP + 0x90]`

```text
unique_A600:8 = INT_ADD(0x90:8, RSP)
RCX = COPY(unique_A600:8)
```

### `0x140001E23` `MOV dword ptr [0x140019ac4],EAX`

```text
ram[0x140019AC4]:4 = COPY(EAX)
```

### `0x140001E29` `MOV qword ptr [RSP + 0x90],0x0`

```text
unique_A600:8 = INT_ADD(0x90:8, RSP)
unique_D500:8 = COPY(0x0:8)
STORE(ram, unique_A600:8, unique_D500:8)
```

### `0x140001E35` `CALL 0x1400014d0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001E3A:8)
CALL(ram[0x1400014D0]:8)
```

### `0x140001E3A` `MOV ECX,dword ptr [0x140019ac4]`

```text
ECX = COPY(ram[0x140019AC4]:4)
RCX = INT_ZEXT(ECX)
```

### `0x140001E40` `XOR EAX,ECX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EAX = INT_XOR(EAX, ECX)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001E42` `MOV dword ptr [0x140019ac4],EAX`

```text
ram[0x140019AC4]:4 = COPY(EAX)
```

### `0x140001E48` `CALL 0x140001500`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001E4D:8)
CALL(ram[0x140001500]:8)
```

### `0x140001E4D` `MOV ECX,dword ptr [0x140019ac4]`

```text
ECX = COPY(ram[0x140019AC4]:4)
RCX = INT_ZEXT(ECX)
```

### `0x140001E53` `XOR EAX,ECX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EAX = INT_XOR(EAX, ECX)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001E55` `MOV dword ptr [0x140019ac4],EAX`

```text
ram[0x140019AC4]:4 = COPY(EAX)
```

### `0x140001E5B` `CALL 0x140001550`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001E60:8)
CALL(ram[0x140001550]:8)
```

### `0x140001E60` `MOV ECX,dword ptr [0x140019ac4]`

```text
ECX = COPY(ram[0x140019AC4]:4)
RCX = INT_ZEXT(ECX)
```

### `0x140001E66` `XOR EAX,ECX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EAX = INT_XOR(EAX, ECX)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001E68` `MOV dword ptr [0x140019ac4],EAX`

```text
ram[0x140019AC4]:4 = COPY(EAX)
```

### `0x140001E6E` `CALL 0x1400015c0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001E73:8)
CALL(ram[0x1400015C0]:8)
```

### `0x140001E73` `MOV ECX,dword ptr [0x140019ac4]`

```text
ECX = COPY(ram[0x140019AC4]:4)
RCX = INT_ZEXT(ECX)
```

### `0x140001E79` `XOR EAX,ECX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EAX = INT_XOR(EAX, ECX)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001E7B` `MOV ECX,0x24`

```text
RCX = COPY(0x24:8)
```

### `0x140001E80` `MOV dword ptr [0x140019ac4],EAX`

```text
ram[0x140019AC4]:4 = COPY(EAX)
```

### `0x140001E86` `CALL 0x1400015f0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001E8B:8)
CALL(ram[0x1400015F0]:8)
```

### `0x140001E8B` `LEA RCX,[RSP + 0x58]`

```text
unique_9D00:8 = INT_ADD(0x58:8, RSP)
RCX = COPY(unique_9D00:8)
```

### `0x140001E90` `CALL 0x140002010`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001E95:8)
CALL(ram[0x140002010]:8)
```

### `0x140001E95` `MOV RBX,qword ptr [RSP + 0x98]`

```text
unique_A600:8 = INT_ADD(0x98:8, RSP)
unique_23E00:8 = LOAD(ram, unique_A600:8)
RBX = COPY(unique_23E00:8)
```

### `0x140001E9D` `ADD RSP,0x80`

```text
CF = INT_CARRY(RSP, 0x80:8)
OF = INT_SCARRY(RSP, 0x80:8)
RSP = INT_ADD(RSP, 0x80:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001EA4` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x140001EA5` `RET`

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
#include "functions/FUN_140001C30/FUN_140001C30.h"
#include "types/builtins.h"
#include "types/pdb/engine/engine.h"
#include "functions/FUN_140001000/FUN_140001000.h"
#include "functions/FUN_140001020/FUN_140001020.h"
#include "functions/FUN_140001040/FUN_140001040.h"
#include "functions/FUN_140001060/FUN_140001060.h"
#include "functions/FUN_140001290/FUN_140001290.h"
#include "functions/FUN_140001320/FUN_140001320.h"
#include "functions/FUN_140001360/FUN_140001360.h"
#include "functions/FUN_140001390/FUN_140001390.h"
#include "functions/FUN_1400013C0/FUN_1400013C0.h"
#include "functions/FUN_1400013F0/FUN_1400013F0.h"
#include "functions/FUN_140001470/FUN_140001470.h"
#include "functions/FUN_1400014B0/FUN_1400014B0.h"
#include "functions/FUN_1400014D0/FUN_1400014D0.h"
#include "functions/FUN_140001500/FUN_140001500.h"
#include "functions/FUN_140001550/FUN_140001550.h"
#include "functions/FUN_1400015C0/FUN_1400015C0.h"
#include "functions/FUN_1400015F0/FUN_1400015F0.h"
#include "functions/FUN_140001630/FUN_140001630.h"
#include "functions/FUN_1400016D0/FUN_1400016D0.h"
#include "functions/FUN_140001720/FUN_140001720.h"
#include "functions/FUN_140001840/FUN_140001840.h"
#include "functions/FUN_1400018B0/FUN_1400018B0.h"
#include "functions/FUN_140001BF0/FUN_140001BF0.h"
#include "functions/FUN_140001EF0/FUN_140001EF0.h"
#include "functions/FUN_140002010/FUN_140002010.h"
#include "functions/FUN_140002250/FUN_140002250.h"
#include "globals/data/engine/default.h"
#include "globals/rdata/engine/default.h"


void_t __cdecl fixture_entry(void)

{
  uint4 uVar1;
  uint4 uVar2;
  SnapshotFileTime local_res8;
  int4 aiStack_48 [6];
  engine::Ped_ local_30;

  filler_engine_a();
  filler_engine_b();
  filler_engine_c();
  filler_engine_d();
  resource_lookup();
  system_calls();
  abort_path_one();
  abort_path_two();
  abort_path_three();
  engine::state = engine::tick(_data,reinterpret_cast<int1*>(const_cast<char*>("GTA-like native analysis integration fixture")));
  uVar2 = 0;
  do {
    uVar1 = invoke_callback(uVar2,engine::state);
    uVar2 = uVar2 + 1;
    engine::state = uVar1 ^ engine::state;
  } while (uVar2 < 4);
  uVar2 = exception_handling_fixture(engine::state);
  engine::state = uVar2 ^ engine::state;
  uVar2 = snapshot::eight_argument_caller(1,2,3,4,5,6,7,8);
  engine::state = uVar2 ^ engine::state;
  engine::Ped::Ped(&local_30,0x21,reinterpret_cast<int1*>(const_cast<char*>("GTA-like native analysis integration fixture")),0x32);
  uVar2 = snapshot::damage(&local_30,7);
  engine::state = uVar2 ^ engine::state;
  uVar2 = snapshot::damage(static_cast<engine::Ped_*>(nullptr),7);
  engine::state = uVar2 ^ engine::state;
  engine::global_ticks = engine::global_ticks ^ 0x10203054506e598;
  uVar2 = snapshot::kernel_api(0x12345678);
  engine::state = uVar2 ^ engine::state;
  aiStack_48[0] = 0x29;
  aiStack_48[1] = 7;
  aiStack_48[2] = 0x17;
  aiStack_48[3] = 9;
  aiStack_48[4] = 0x12;
  uVar2 = snapshot::static_qsort(aiStack_48,5,2);
  engine::state = uVar2 ^ engine::state;
  uVar2 = snapshot::nested_leaf(0x1234,3);
  engine::state = uVar2 ^ engine::state;
  uVar2 = snapshot::nested_control_flow(5);
  engine::state = uVar2 ^ engine::state;
  uVar2 = snapshot::pointer_retarget();
  engine::state = uVar2 ^ engine::state;
  local_res8.low_date_time = 0;
  local_res8.high_date_time = 0;
  uVar2 = snapshot::kernel_filetime(&local_res8);
  engine::state = uVar2 ^ engine::state;
  uVar2 = snapshot::kernel_heap_publish();
  engine::state = uVar2 ^ engine::state;
  uVar2 = snapshot::kernel_heap_graph_publish();
  engine::state = uVar2 ^ engine::state;
  uVar2 = snapshot::kernel_api_tail();
  engine::state = uVar2 ^ engine::state;
  snapshot::global_write_caller(0x24);
  engine::Ped::_Ped(&local_30);
  return;
}
```
