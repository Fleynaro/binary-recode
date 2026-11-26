# Example4VectorConstructorIteratorEndToEnd

## Overview

> Example 4: a vector constructor iterator function with loop control flow.

| Fact | Value |
| --- | --- |
| Entry | `0x0000000140001500` |
| Function interval (end exclusive) | `[0x0000000140001500, 0x0000000140001543)` |
| Input size | 67 bytes |
| Decoded instructions / Low P-Code operations | 21 / 77 |
| Native SSA operations / varnodes | 22 / 32 |
| Decoder | addrsize=2, opsize=1, rexprefix=0, longMode=1 |

## Exact function bytes

<details>
<summary>Show exact input bytes</summary>

```text
48 89 5c 24 08 48 89 6c 24 10 48 89 74 24 18 57
48 83 ec 20 49 8b f1 41 8b d8 48 8b ea 48 8b f9
eb 08 48 8b cf ff d6 48 03 fd ff cb 79 f4 48 8b
5c 24 30 48 8b 6c 24 38 48 8b 74 24 40 48 83 c4
20 5f c3
```

</details>

## Decompiler input

<details>
<summary>Show symbols, signature, variables, types, and decoder context</summary>

- **Input mode:** bounded x86-64 function bytes decoded with `x86-64.sla`
- **Entry:** `0x0000000140001500`
- **Function end (exclusive):** `0x0000000140001543`
- **Context:** addrsize=2, opsize=1, rexprefix=0, longMode=1

### Input symbols

| Address | Name | Namespace | Kind | Type / size | Attributes |
| --- | --- | --- | --- | --- | --- |
| `0x0000000140001500` | vector_constructor_iterator | _global_ | function | _unspecified_ | _none_ |

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | void |
| Calling convention | __cdecl |
| Full prototype | void __cdecl (void * param_1 @ register:0x0000000000000008:8, __uint64 param_2 @ register:0x0000000000000010:8, int param_3 @ register:0x0000000000000080:4, _func_void_ptr_void_ptr * param_4 @ register:0x0000000000000088:8) |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| param_1 | void * | `register:0x0000000000000008:8` |
| param_2 | __uint64 | `register:0x0000000000000010:8` |
| param_3 | int | `register:0x0000000000000080:4` |
| param_4 | _func_void_ptr_void_ptr * | `register:0x0000000000000088:8` |

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| local_res8 | undefined8 | `stack:0x0000000000000008:8` | 0 | no |
| local_res10 | undefined8 | `stack:0x0000000000000010:8` | 0 | no |
| local_res18 | undefined8 | `stack:0x0000000000000018:8` | 0 | no |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| __uint64 | 8 bytes | unsigned integer | true | _no additional definition_ |
| _func_void_ptr_void_ptr * | 8 bytes | pointer | true | Element type: void |
| int | 4 bytes | signed integer | true | _no additional definition_ |
| void | 1 bytes | void | true | _no additional definition_ |
| void * | 8 bytes | pointer | true | Element type: void |
| undefined8 | _description unavailable_ | _unclassified_ |  | _Type provider returned no matching record._ |

</details>

## Low P-Code + ASM

Each instruction expands to its decoded ASM and corresponding readable Low P-Code.

<details>
<summary>Show 21 instructions and 77 Low P-Code operations</summary>

<details>
<summary><code>0x0000000140001500</code> &nbsp; <code>MOV qword ptr [RSP + 0x8],RBX</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_1:8 = INT_ADD(0x8:8, RSP)
unique_2:8 = COPY(RBX)
STORE<ram>(unique_1:8, unique_2:8)
```

</details>

<details>
<summary><code>0x0000000140001505</code> &nbsp; <code>MOV qword ptr [RSP + 0x10],RBP</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_1:8 = INT_ADD(0x10:8, RSP)
unique_2:8 = COPY(RBP)
STORE<ram>(unique_1:8, unique_2:8)
```

</details>

<details>
<summary><code>0x000000014000150a</code> &nbsp; <code>MOV qword ptr [RSP + 0x18],RSI</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_1:8 = INT_ADD(0x18:8, RSP)
unique_2:8 = COPY(RSI)
STORE<ram>(unique_1:8, unique_2:8)
```

</details>

<details>
<summary><code>0x000000014000150f</code> &nbsp; <code>PUSH RDI</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_3:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE<ram>(RSP, unique_3:8)
```

</details>

<details>
<summary><code>0x0000000140001510</code> &nbsp; <code>SUB RSP,0x20</code> &nbsp; &middot; &nbsp; 9 Low P-Code ops</summary>

```text
CF = INT_LESS(RSP, 0x20:8)
OF = INT_SBORROW(RSP, 0x20:8)
RSP = INT_SUB(RSP, 0x20:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_4:8 = INT_AND(RSP, 0xff:8)
unique_5:1 = POPCOUNT(unique_4:8)
unique_6:1 = INT_AND(unique_5:1, 0x1:1)
PF = INT_EQUAL(unique_6:1, 0x0:1)
```

</details>

<details>
<summary><code>0x0000000140001514</code> &nbsp; <code>MOV RSI,R9</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
RSI = COPY(R9)
```

</details>

<details>
<summary><code>0x0000000140001517</code> &nbsp; <code>MOV EBX,R8D</code> &nbsp; &middot; &nbsp; 2 Low P-Code ops</summary>

```text
EBX = COPY(R8D)
RBX = INT_ZEXT(EBX)
```

</details>

<details>
<summary><code>0x000000014000151a</code> &nbsp; <code>MOV RBP,RDX</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
RBP = COPY(RDX)
```

</details>

<details>
<summary><code>0x000000014000151d</code> &nbsp; <code>MOV RDI,RCX</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
RDI = COPY(RCX)
```

</details>

<details>
<summary><code>0x0000000140001520</code> &nbsp; <code>JMP 0x14000152a</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
BRANCH(loc_0x14000152a)
```

</details>

<details>
<summary><code>0x0000000140001522</code> &nbsp; <code>MOV RCX,RDI</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
RCX = COPY(RDI)
```

</details>

<details>
<summary><code>0x0000000140001525</code> &nbsp; <code>CALL RSI</code> &nbsp; &middot; &nbsp; 4 Low P-Code ops</summary>

```text
unique_7:8 = COPY(RSI)
RSP = INT_SUB(RSP, 0x8:8)
STORE<ram>(RSP, 0x140001527:8)
CALLIND(unique_7:8)
```

</details>

<details>
<summary><code>0x0000000140001527</code> &nbsp; <code>ADD RDI,RBP</code> &nbsp; &middot; &nbsp; 9 Low P-Code ops</summary>

```text
CF = INT_CARRY(RDI, RBP)
OF = INT_SCARRY(RDI, RBP)
RDI = INT_ADD(RDI, RBP)
SF = INT_SLESS(RDI, 0x0:8)
ZF = INT_EQUAL(RDI, 0x0:8)
unique_4:8 = INT_AND(RDI, 0xff:8)
unique_5:1 = POPCOUNT(unique_4:8)
unique_6:1 = INT_AND(unique_5:1, 0x1:1)
PF = INT_EQUAL(unique_6:1, 0x0:1)
```

</details>

<details>
<summary><code>0x000000014000152a</code> &nbsp; <code>DEC EBX</code> &nbsp; &middot; &nbsp; 9 Low P-Code ops</summary>

```text
OF = INT_SBORROW(EBX, 0x1:4)
EBX = INT_SUB(EBX, 0x1:4)
RBX = INT_ZEXT(EBX)
SF = INT_SLESS(EBX, 0x0:4)
ZF = INT_EQUAL(EBX, 0x0:4)
unique_4:4 = INT_AND(EBX, 0xff:4)
unique_5:1 = POPCOUNT(unique_4:4)
unique_6:1 = INT_AND(unique_5:1, 0x1:1)
PF = INT_EQUAL(unique_6:1, 0x0:1)
```

</details>

<details>
<summary><code>0x000000014000152c</code> &nbsp; <code>JNS 0x140001522</code> &nbsp; &middot; &nbsp; 2 Low P-Code ops</summary>

```text
unique_8:1 = BOOL_NEGATE(SF)
CBRANCH(loc_0x140001522, unique_8:1)
```

</details>

<details>
<summary><code>0x000000014000152e</code> &nbsp; <code>MOV RBX,qword ptr [RSP + 0x30]</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_1:8 = INT_ADD(0x30:8, RSP)
unique_9:8 = LOAD<ram>(unique_1:8)
RBX = COPY(unique_9:8)
```

</details>

<details>
<summary><code>0x0000000140001533</code> &nbsp; <code>MOV RBP,qword ptr [RSP + 0x38]</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_1:8 = INT_ADD(0x38:8, RSP)
unique_9:8 = LOAD<ram>(unique_1:8)
RBP = COPY(unique_9:8)
```

</details>

<details>
<summary><code>0x0000000140001538</code> &nbsp; <code>MOV RSI,qword ptr [RSP + 0x40]</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_1:8 = INT_ADD(0x40:8, RSP)
unique_9:8 = LOAD<ram>(unique_1:8)
RSI = COPY(unique_9:8)
```

</details>

<details>
<summary><code>0x000000014000153d</code> &nbsp; <code>ADD RSP,0x20</code> &nbsp; &middot; &nbsp; 9 Low P-Code ops</summary>

```text
CF = INT_CARRY(RSP, 0x20:8)
OF = INT_SCARRY(RSP, 0x20:8)
RSP = INT_ADD(RSP, 0x20:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_4:8 = INT_AND(RSP, 0xff:8)
unique_5:1 = POPCOUNT(unique_4:8)
unique_6:1 = INT_AND(unique_5:1, 0x1:1)
PF = INT_EQUAL(unique_6:1, 0x0:1)
```

</details>

<details>
<summary><code>0x0000000140001541</code> &nbsp; <code>POP RDI</code> &nbsp; &middot; &nbsp; 4 Low P-Code ops</summary>

```text
unique_10:8 = COPY(0x0:8)
unique_10:8 = LOAD<ram>(RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_10:8)
```

</details>

<details>
<summary><code>0x0000000140001542</code> &nbsp; <code>RET</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
register_0x288:8 = LOAD<ram>(RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(register_0x288:8)
```

</details>

</details>

## Decompiled C

```c

void __cdecl
vector_constructor_iterator
          (void * param_1,__uint64 param_2,int param_3,_func_void_ptr_void_ptr * param_4)

{
  uint4 uVar1;
  uint8 uVar2;

  uVar2 = (uint8)(uint4)param_3;
  while (uVar1 = (int4)uVar2 - 1, uVar2 = (uint8)uVar1, -1 < (int4)uVar1) {
    (*param_4)(param_1);
    param_1 = (void *)((int8)param_1 + param_2);
  }
  return;
}
```

## High P-Code SSA graph

Operation nodes include sequence, opcode, source address, and block; varnode nodes include storage, width, and high-variable name. Edges show input slots and phi predecessor routing.

<details>
<summary>Show Mermaid SSA graph</summary>

```mermaid
flowchart LR
  vn_68["v68 · 0x14000152a · 1 bytes"]
  vn_72["v72 · EBX · 4 bytes · uVar1"]
  vn_73["v73 · EBX · 4 bytes"]
  vn_77["v77 · SF · 1 bytes"]
  vn_96["v96 · 0x140001522 · 1 bytes"]
  vn_179["v179 · RDI · 8 bytes · param_1"]
  vn_202["v202 · 0x0 · 8 bytes"]
  vn_203["v203 · RCX · 8 bytes · param_1"]
  vn_204["v204 · RDX · 8 bytes · param_2"]
  vn_205["v205 · R8D · 4 bytes · param_3"]
  vn_206["v206 · R9 · 8 bytes · param_4"]
  vn_226["v226 · 0x0 · 8 bytes"]
  vn_238["v238 · RBX · 8 bytes · uVar2"]
  vn_242["v242 · RBX · 8 bytes · uVar2"]
  vn_244["v244 · RBX · 8 bytes · uVar2"]
  vn_245["v245 · iop:native_object_1 · 8 bytes"]
  vn_246["v246 · RBX · 8 bytes · uVar2"]
  vn_256["v256 · RBP · 8 bytes · param_2"]
  vn_257["v257 · iop:native_object_1 · 8 bytes"]
  vn_258["v258 · RBP · 8 bytes · param_2"]
  vn_262["v262 · RSI · 8 bytes · param_4"]
  vn_263["v263 · iop:native_object_1 · 8 bytes"]
  vn_264["v264 · RSI · 8 bytes · param_4"]
  vn_268["v268 · RDI · 8 bytes · param_1"]
  vn_269["v269 · iop:native_object_1 · 8 bytes"]
  vn_270["v270 · RDI · 8 bytes · param_1"]
  vn_371["v371 · 0xffffffff · 4 bytes"]
  vn_400["v400 · 0x1 · 4 bytes"]
  vn_401["v401 · unique_1 · 4 bytes"]
  vn_402["v402 · unique_2 · 4 bytes"]
  vn_403["v403 · unique_3 · 8 bytes"]
  vn_404["v404 · unique_4 · 8 bytes"]
  op_26{"op 26 · goto · 0x0000000140001520 · block 0"}
  vn_68 -->|"in 0"| op_26
  op_28{"op 28 · - · 0x000000014000152a · block 1"}
  vn_73 -->|"in 0"| op_28
  vn_400 -->|"in 1"| op_28
  op_28 -->|out| vn_72
  op_30{"op 30 · &lt; · 0x000000014000152a · block 1"}
  vn_371 -->|"in 0"| op_30
  vn_402 -->|"in 1"| op_30
  op_30 -->|out| vn_77
  op_37{"op 37 · goto · 0x000000014000152c · block 1"}
  vn_96 -->|"in 0"| op_37
  vn_77 -->|"in 1"| op_37
  op_62{"op 62 · return · 0x0000000140001542 · block 3"}
  vn_202 -->|"in 0"| op_62
  op_66{"op 66 · callind · 0x0000000140001525 · block 2"}
  vn_264 -->|"in 0"| op_66
  vn_270 -->|"in 1"| op_66
  op_69{"op 69 · + · 0x0000000140001527 · block 2"}
  vn_403 -->|"in 0"| op_69
  vn_256 -->|"in 1"| op_69
  op_69 -->|out| vn_404
  op_83{"op 83 · SUB · 0x000000014000152a · block 1"}
  vn_246 -->|"in 0"| op_83
  vn_226 -->|"in 1"| op_83
  op_83 -->|out| vn_73
  op_89{"op 89 · ZEXT · 0x0000000140001517 · block 0"}
  vn_401 -->|"in 0"| op_89
  op_89 -->|out| vn_238
  op_91{"op 91 · ZEXT · 0x000000014000152a · block 1"}
  vn_72 -->|"in 0"| op_91
  op_91 -->|out| vn_242
  op_92{"op 92 · [] · 0x0000000140001525 · block 2"}
  vn_242 -->|"in 0"| op_92
  vn_245 -->|"in 1"| op_92
  op_92 -->|out| vn_244
  op_93{"op 93 · MULTIEQUAL · 0x000000014000152a · block 1"}
  vn_238 -->|"in 0 from block 0 / out 0 / in 0"| op_93
  vn_244 -->|"in 1 from block 2 / out 0 / in 1"| op_93
  op_93 -->|out| vn_246
  op_96{"op 96 · [] · 0x0000000140001525 · block 2"}
  vn_258 -->|"in 0"| op_96
  vn_257 -->|"in 1"| op_96
  op_96 -->|out| vn_256
  op_97{"op 97 · MULTIEQUAL · 0x000000014000152a · block 1"}
  vn_204 -->|"in 0 from block 0 / out 0 / in 0"| op_97
  vn_256 -->|"in 1 from block 2 / out 0 / in 1"| op_97
  op_97 -->|out| vn_258
  op_98{"op 98 · [] · 0x0000000140001525 · block 2"}
  vn_264 -->|"in 0"| op_98
  vn_263 -->|"in 1"| op_98
  op_98 -->|out| vn_262
  op_99{"op 99 · MULTIEQUAL · 0x000000014000152a · block 1"}
  vn_206 -->|"in 0 from block 0 / out 0 / in 0"| op_99
  vn_262 -->|"in 1 from block 2 / out 0 / in 1"| op_99
  op_99 -->|out| vn_264
  op_100{"op 100 · [] · 0x0000000140001525 · block 2"}
  vn_270 -->|"in 0"| op_100
  vn_269 -->|"in 1"| op_100
  op_100 -->|out| vn_268
  op_101{"op 101 · MULTIEQUAL · 0x000000014000152a · block 1"}
  vn_203 -->|"in 0 from block 0 / out 0 / in 0"| op_101
  vn_179 -->|"in 1 from block 2 / out 0 / in 1"| op_101
  op_101 -->|out| vn_270
  op_136{"op 136 · (cast) · 0x0000000140001517 · block 0"}
  vn_205 -->|"in 0"| op_136
  op_136 -->|out| vn_401
  op_137{"op 137 · (cast) · 0x000000014000152a · block 1"}
  vn_72 -->|"in 0"| op_137
  op_137 -->|out| vn_402
  op_138{"op 138 · (cast) · 0x0000000140001527 · block 2"}
  vn_268 -->|"in 0"| op_138
  op_138 -->|out| vn_403
  op_139{"op 139 · (cast) · 0x0000000140001527 · block 2"}
  vn_404 -->|"in 0"| op_139
  op_139 -->|out| vn_179
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_68 varnode
  class vn_72 varnode
  class vn_73 varnode
  class vn_77 varnode
  class vn_96 varnode
  class vn_179 varnode
  class vn_202 varnode
  class vn_203 varnode
  class vn_204 varnode
  class vn_205 varnode
  class vn_206 varnode
  class vn_226 varnode
  class vn_238 varnode
  class vn_242 varnode
  class vn_244 varnode
  class vn_245 varnode
  class vn_246 varnode
  class vn_256 varnode
  class vn_257 varnode
  class vn_258 varnode
  class vn_262 varnode
  class vn_263 varnode
  class vn_264 varnode
  class vn_268 varnode
  class vn_269 varnode
  class vn_270 varnode
  class vn_371 varnode
  class vn_400 varnode
  class vn_401 varnode
  class vn_402 varnode
  class vn_403 varnode
  class vn_404 varnode
  class op_26 operation
  class op_28 operation
  class op_30 operation
  class op_37 operation
  class op_62 operation
  class op_66 operation
  class op_69 operation
  class op_83 operation
  class op_89 operation
  class op_91 operation
  class op_92 operation
  class op_93 operation
  class op_96 operation
  class op_97 operation
  class op_98 operation
  class op_99 operation
  class op_100 operation
  class op_101 operation
  class op_136 operation
  class op_137 operation
  class op_138 operation
  class op_139 operation
```

</details>

## Raw clang markup

<details>
<summary>Show original XML markup</summary>

```xml

<function>
  <syntax></syntax>
  <break indent="0"/>
  <funcproto>
    <return_type>
      <type color="0x2" id="0xc0feab8523c497cf">void</type>
      <syntax></syntax>
      <syntax></syntax>
    </return_type>
    <syntax> </syntax>
    <syntax color="0x0">__cdecl</syntax>
    <break indent="0"/>
    <funcname color="0x3">vector_constructor_iterator</funcname>
    <break indent="10"/>
    <syntax open="70">(</syntax>
    <syntax></syntax>
    <vardecl symref="0x4000000000000000">
      <type color="0x2" id="0xeb85233ac29a7283">void *</type>
      <syntax> </syntax>
      <variable color="0x6">param_1</variable>
    </vardecl>
    <syntax></syntax>
    <syntax>,</syntax>
    <syntax></syntax>
    <vardecl symref="0x4000000000000001">
      <type color="0x2" id="0xdfa120c290219daf">__uint64</type>
      <syntax> </syntax>
      <variable color="0x6">param_2</variable>
    </vardecl>
    <syntax></syntax>
    <syntax>,</syntax>
    <syntax></syntax>
    <vardecl symref="0x4000000000000002">
      <type color="0x2" id="0xc00000fe2e3c3bdf">int</type>
      <syntax> </syntax>
      <variable color="0x6">param_3</variable>
    </vardecl>
    <syntax></syntax>
    <syntax>,</syntax>
    <syntax></syntax>
    <vardecl symref="0x4000000000000003">
      <type color="0x2" id="0xca86cd520fcf4193">_func_void_ptr_void_ptr *</type>
      <syntax> </syntax>
      <variable color="0x6">param_4</variable>
    </vardecl>
    <syntax></syntax>
    <syntax close="70">)</syntax>
  </funcproto>
  <break indent="0"/>
  <syntax></syntax>
  <break indent="0"/>
  <syntax>{</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000005">
    <type color="0x2" id="0xc0008520c290219f">uint4</type>
    <syntax> </syntax>
    <variable color="0x4">uVar1</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000006">
    <type color="0x2" id="0xc0008520c2902193">uint8</type>
    <syntax> </syntax>
    <variable color="0x4">uVar2</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <block blockref="0">
    <block blockref="0">
      <syntax></syntax>
      <break indent="2"/>
      <statement opref="0x59">
        <variable color="0x4" varref="0xee" opref="0x59">uVar2</variable>
        <syntax> </syntax>
        <op opref="0x59">=</op>
        <syntax> </syntax>
        <syntax open="89">(</syntax>
        <syntax></syntax>
        <type color="0x2" id="0xc0008520c2902193">uint8</type>
        <syntax></syntax>
        <syntax></syntax>
        <syntax></syntax>
        <syntax close="89">)</syntax>
        <syntax></syntax>
        <syntax open="92">(</syntax>
        <syntax></syntax>
        <type color="0x2" id="0xc0008520c290219f">uint4</type>
        <syntax></syntax>
        <syntax></syntax>
        <syntax></syntax>
        <syntax close="92">)</syntax>
        <syntax></syntax>
        <variable color="0x6" varref="0xcd" opref="0x88">param_3</variable>
      </statement>
      <syntax></syntax>
      <syntax>;</syntax>
    </block>
    <block blockref="1">
      <break indent="2"/>
      <op color="0x0" opref="0x25">while</op>
      <syntax> </syntax>
      <syntax open="95">(</syntax>
      <syntax></syntax>
      <statement opref="0x1c">
        <variable color="0x4" varref="0x48" opref="0x1c">uVar1</variable>
        <syntax> </syntax>
        <op opref="0x1c">=</op>
        <syntax> </syntax>
        <syntax open="100">(</syntax>
        <syntax></syntax>
        <type color="0x2" id="0xc000fe2ec290219f">int4</type>
        <syntax></syntax>
        <syntax></syntax>
        <syntax></syntax>
        <syntax close="100">)</syntax>
        <syntax></syntax>
        <variable color="0x4" varref="0xf6" opref="0x53">uVar2</variable>
        <syntax> </syntax>
        <op opref="0x1c">-</op>
        <syntax> </syntax>
        <variable color="0x5" varref="0x190" opref="0x1c">1</variable>
      </statement>
      <syntax></syntax>
      <syntax>,</syntax>
      <syntax> </syntax>
      <statement opref="0x5b">
        <variable color="0x4" varref="0xf2" opref="0x5b">uVar2</variable>
        <syntax> </syntax>
        <op opref="0x5b">=</op>
        <syntax> </syntax>
        <syntax open="105">(</syntax>
        <syntax></syntax>
        <type color="0x2" id="0xc0008520c2902193">uint8</type>
        <syntax></syntax>
        <syntax></syntax>
        <syntax></syntax>
        <syntax close="105">)</syntax>
        <syntax></syntax>
        <variable color="0x4" varref="0x48" opref="0x5b">uVar1</variable>
      </statement>
      <syntax></syntax>
      <syntax>,</syntax>
      <syntax> </syntax>
      <statement opref="0x25">
        <variable color="0x5" varref="0x173" opref="0x1e">-1</variable>
        <syntax> </syntax>
        <op opref="0x1e">&lt;</op>
        <syntax> </syntax>
        <syntax open="111">(</syntax>
        <syntax></syntax>
        <type color="0x2" id="0xc000fe2ec290219f">int4</type>
        <syntax></syntax>
        <syntax></syntax>
        <syntax></syntax>
        <syntax close="111">)</syntax>
        <syntax></syntax>
        <variable color="0x4" varref="0x48" opref="0x89">uVar1</variable>
      </statement>
      <syntax></syntax>
      <syntax close="95">)</syntax>
      <syntax> </syntax>
      <syntax>{</syntax>
      <block blockref="2">
        <break indent="4"/>
        <statement opref="0x42">
          <syntax open="117">(</syntax>
          <syntax></syntax>
          <op opref="0x42">*</op>
          <syntax></syntax>
          <variable color="0x6" varref="0x108" opref="0x42">param_4</variable>
          <syntax></syntax>
          <syntax close="117">)</syntax>
          <syntax></syntax>
          <syntax open="118">(</syntax>
          <syntax></syntax>
          <variable color="0x6" varref="0x10e" opref="0x42">param_1</variable>
          <syntax></syntax>
          <syntax close="118">)</syntax>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0x8b">
          <variable color="0x6" varref="0xb3" opref="0x8b">param_1</variable>
          <syntax> </syntax>
          <op opref="0x8b">=</op>
          <syntax> </syntax>
          <syntax open="122">(</syntax>
          <syntax></syntax>
          <type color="0x2" id="0xeb85233ac29a7283">void *</type>
          <syntax></syntax>
          <syntax></syntax>
          <syntax></syntax>
          <syntax close="122">)</syntax>
          <syntax></syntax>
          <syntax open="124">(</syntax>
          <syntax></syntax>
          <syntax open="126">(</syntax>
          <syntax></syntax>
          <type color="0x2" id="0xc000fe2ec2902193">int8</type>
          <syntax></syntax>
          <syntax></syntax>
          <syntax></syntax>
          <syntax close="126">)</syntax>
          <syntax></syntax>
          <variable color="0x6" varref="0x10c" opref="0x8a">param_1</variable>
          <syntax> </syntax>
          <op opref="0x45">+</op>
          <syntax> </syntax>
          <variable color="0x6" varref="0x100" opref="0x45">param_2</variable>
          <syntax></syntax>
          <syntax close="124">)</syntax>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
      </block>
      <break indent="2"/>
      <syntax>}</syntax>
    </block>
    <block blockref="3">
      <break indent="2"/>
      <statement opref="0x3e">
        <op color="0x0" opref="0x3e">return</op>
      </statement>
      <syntax></syntax>
      <syntax>;</syntax>
    </block>
  </block>
  <break indent="0"/>
  <syntax>}</syntax>
  <break indent="0"/>
  <syntax></syntax>
</function>
```

</details>

---
