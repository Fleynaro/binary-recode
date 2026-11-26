# Example8FloatingPointRoundEndToEnd

## Overview

> Example 8: the floating-point rounding helper and global constant access.

| Fact | Value |
| --- | --- |
| Entry | `0x0000000141500d88` |
| Function interval (end exclusive) | `[0x0000000141500d88, 0x0000000141500dcf)` |
| Input size | 71 bytes |
| Decoded instructions / Low P-Code operations | 21 / 77 |
| Native SSA operations / varnodes | 28 / 40 |
| Decoder | addrsize=2, opsize=1, rexprefix=0, longMode=1 |

## Exact function bytes

<details>
<summary>Show exact input bytes</summary>

```text
48 8b 41 10 4c 8b c1 f3 0f 10 08 f3 0f 58 0d 41
c8 33 00 f3 0f 2c d1 81 fa 00 00 00 80 74 1e 66
0f 6e c2 0f 5b c0 0f 2e c1 74 12 0f 14 c9 0f 50
c1 83 e0 01 2b d0 66 0f 6e ca 0f 5b c9 49 8b 00
f3 0f 2c c9 89 08 c3
```

</details>

## Decompiler input

<details>
<summary>Show symbols, signature, variables, types, and decoder context</summary>

- **Input mode:** bounded x86-64 function bytes decoded with `x86-64.sla`
- **Entry:** `0x0000000141500d88`
- **Function end (exclusive):** `0x0000000141500dcf`
- **Context:** addrsize=2, opsize=1, rexprefix=0, longMode=1

### Input symbols

| Address | Name | Namespace | Kind | Type / size | Attributes |
| --- | --- | --- | --- | --- | --- |
| `0x0000000141500d88` | UndefinedFunction_141500d88 | _global_ | function | _unspecified_ | _none_ |

### Function prototype

_No prototype provider was attached._

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| _none_ |  |  |  |  |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| _none_ |  |  |  |  |

</details>

## Low P-Code + ASM

Each instruction expands to its decoded ASM and corresponding readable Low P-Code.

<details>
<summary>Show 21 instructions and 77 Low P-Code operations</summary>

<details>
<summary><code>0x0000000141500d88</code> &nbsp; <code>MOV RAX,qword ptr [RCX + 0x10]</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_1:8 = INT_ADD(RCX, 0x10:8)
unique_2:8 = LOAD<ram>(unique_1:8)
RAX = COPY(unique_2:8)
```

</details>

<details>
<summary><code>0x0000000141500d8c</code> &nbsp; <code>MOV R8,RCX</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
R8 = COPY(RCX)
```

</details>

<details>
<summary><code>0x0000000141500d8f</code> &nbsp; <code>MOVSS XMM1, dword ptr [RAX]</code> &nbsp; &middot; &nbsp; 5 Low P-Code ops</summary>

```text
unique_3:4 = LOAD<ram>(RAX)
XMM1_low32 = COPY(unique_3:4)
register_0x1244:4 = COPY(0x0:4)
register_0x1248:4 = COPY(0x0:4)
register_0x124c:4 = COPY(0x0:4)
```

</details>

<details>
<summary><code>0x0000000141500d93</code> &nbsp; <code>ADDSS XMM1, dword ptr [0x14183d5dc]</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
XMM1_low32 = FLOAT_ADD(XMM1_low32, ram_0x14183d5dc:4)
```

</details>

<details>
<summary><code>0x0000000141500d9b</code> &nbsp; <code>CVTTSS2SI EDX, XMM1</code> &nbsp; &middot; &nbsp; 2 Low P-Code ops</summary>

```text
EDX = FLOAT_TRUNC(XMM1_low32)
RDX = INT_ZEXT(EDX)
```

</details>

<details>
<summary><code>0x0000000141500d9f</code> &nbsp; <code>CMP EDX,0x80000000</code> &nbsp; &middot; &nbsp; 10 Low P-Code ops</summary>

```text
unique_4:4 = COPY(EDX)
CF = INT_LESS(unique_4:4, 0x80000000:4)
OF = INT_SBORROW(unique_4:4, 0x80000000:4)
unique_5:4 = INT_SUB(unique_4:4, 0x80000000:4)
SF = INT_SLESS(unique_5:4, 0x0:4)
ZF = INT_EQUAL(unique_5:4, 0x0:4)
unique_6:4 = INT_AND(unique_5:4, 0xff:4)
unique_7:1 = POPCOUNT(unique_6:4)
unique_8:1 = INT_AND(unique_7:1, 0x1:1)
PF = INT_EQUAL(unique_8:1, 0x0:1)
```

</details>

<details>
<summary><code>0x0000000141500da5</code> &nbsp; <code>JZ 0x141500dc5</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
CBRANCH(loc_0x141500dc5, ZF)
```

</details>

<details>
<summary><code>0x0000000141500da7</code> &nbsp; <code>MOVD XMM0, EDX</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
XMM0 = INT_ZEXT(EDX)
```

</details>

<details>
<summary><code>0x0000000141500dab</code> &nbsp; <code>CVTDQ2PS XMM0, XMM0</code> &nbsp; &middot; &nbsp; 4 Low P-Code ops</summary>

```text
XMM0_low32 = INT2FLOAT(XMM0_low32)
register_0x1204:4 = INT2FLOAT(register_0x1204:4)
register_0x1208:4 = INT2FLOAT(register_0x1208:4)
register_0x120c:4 = INT2FLOAT(register_0x120c:4)
```

</details>

<details>
<summary><code>0x0000000141500dae</code> &nbsp; <code>UCOMISS XMM0, XMM1</code> &nbsp; &middot; &nbsp; 10 Low P-Code ops</summary>

```text
unique_9:1 = FLOAT_NAN(XMM0_low32)
unique_10:1 = FLOAT_NAN(XMM1_low32)
PF = BOOL_OR(unique_9:1, unique_10:1)
unique_11:1 = FLOAT_EQUAL(XMM0_low32, XMM1_low32)
ZF = INT_OR(PF, unique_11:1)
unique_12:1 = FLOAT_LESS(XMM0_low32, XMM1_low32)
CF = INT_OR(PF, unique_12:1)
OF = COPY(0x0:1)
AF = COPY(0x0:1)
SF = COPY(0x0:1)
```

</details>

<details>
<summary><code>0x0000000141500db1</code> &nbsp; <code>JZ 0x141500dc5</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
CBRANCH(loc_0x141500dc5, ZF)
```

</details>

<details>
<summary><code>0x0000000141500db3</code> &nbsp; <code>UNPCKLPS XMM1, XMM1</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
register_0x1248:4 = COPY(register_0x1244:4)
register_0x124c:4 = COPY(register_0x1244:4)
register_0x1244:4 = COPY(XMM1_low32)
```

</details>

<details>
<summary><code>0x0000000141500db6</code> &nbsp; <code>MOVMSKPS EAX, XMM1</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
EAX = CALLOTHER(0xa2:4, EAX, XMM1)
```

</details>

<details>
<summary><code>0x0000000141500db9</code> &nbsp; <code>AND EAX,0x1</code> &nbsp; &middot; &nbsp; 10 Low P-Code ops</summary>

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EAX = INT_AND(EAX, 0x1:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_6:4 = INT_AND(EAX, 0xff:4)
unique_7:1 = POPCOUNT(unique_6:4)
unique_8:1 = INT_AND(unique_7:1, 0x1:1)
PF = INT_EQUAL(unique_8:1, 0x0:1)
```

</details>

<details>
<summary><code>0x0000000141500dbc</code> &nbsp; <code>SUB EDX,EAX</code> &nbsp; &middot; &nbsp; 10 Low P-Code ops</summary>

```text
CF = INT_LESS(EDX, EAX)
OF = INT_SBORROW(EDX, EAX)
EDX = INT_SUB(EDX, EAX)
RDX = INT_ZEXT(EDX)
SF = INT_SLESS(EDX, 0x0:4)
ZF = INT_EQUAL(EDX, 0x0:4)
unique_6:4 = INT_AND(EDX, 0xff:4)
unique_7:1 = POPCOUNT(unique_6:4)
unique_8:1 = INT_AND(unique_7:1, 0x1:1)
PF = INT_EQUAL(unique_8:1, 0x0:1)
```

</details>

<details>
<summary><code>0x0000000141500dbe</code> &nbsp; <code>MOVD XMM1, EDX</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
XMM1 = INT_ZEXT(EDX)
```

</details>

<details>
<summary><code>0x0000000141500dc2</code> &nbsp; <code>CVTDQ2PS XMM1, XMM1</code> &nbsp; &middot; &nbsp; 4 Low P-Code ops</summary>

```text
XMM1_low32 = INT2FLOAT(XMM1_low32)
register_0x1244:4 = INT2FLOAT(register_0x1244:4)
register_0x1248:4 = INT2FLOAT(register_0x1248:4)
register_0x124c:4 = INT2FLOAT(register_0x124c:4)
```

</details>

<details>
<summary><code>0x0000000141500dc5</code> &nbsp; <code>MOV RAX,qword ptr [R8]</code> &nbsp; &middot; &nbsp; 2 Low P-Code ops</summary>

```text
unique_2:8 = LOAD<ram>(R8)
RAX = COPY(unique_2:8)
```

</details>

<details>
<summary><code>0x0000000141500dc8</code> &nbsp; <code>CVTTSS2SI ECX, XMM1</code> &nbsp; &middot; &nbsp; 2 Low P-Code ops</summary>

```text
ECX = FLOAT_TRUNC(XMM1_low32)
RCX = INT_ZEXT(ECX)
```

</details>

<details>
<summary><code>0x0000000141500dcc</code> &nbsp; <code>MOV dword ptr [RAX],ECX</code> &nbsp; &middot; &nbsp; 2 Low P-Code ops</summary>

```text
unique_3:4 = COPY(ECX)
STORE<ram>(RAX, unique_3:4)
```

</details>

<details>
<summary><code>0x0000000141500dce</code> &nbsp; <code>RET</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
register_0x288:8 = LOAD<ram>(RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(register_0x288:8)
```

</details>

</details>

## Decompiled C

```c

void __cdecl UndefinedFunction_141500d88(undefined8 *param_1)

{
  uint4 uVar1;
  int4 iVar2;
  undefined1 axVar3 [16];

  axVar3._0_4_ = *(float4 *)param_1[2] + DAT_14183d5dc;
  iVar2 = (int4)axVar3._0_4_;
  if ((iVar2 != -0x80000000) && ((float4)iVar2 != axVar3._0_4_)) {
    axVar3._4_4_ = axVar3._0_4_;
    axVar3._8_8_ = 0;
    uVar1 = movmskps((int4)(float4 *)param_1[2],axVar3);
    axVar3._0_4_ = (float4)(int4)(iVar2 - (uVar1 & 1));
  }
  *(int4 *)*param_1 = (int4)axVar3._0_4_;
  return;
}
```

## High P-Code SSA graph

Operation nodes include sequence, opcode, source address, and block; varnode nodes include storage, width, and high-variable name. Edges show input slots and phi predecessor routing.

<details>
<summary>Show Mermaid SSA graph</summary>

```mermaid
flowchart LR
  vn_0["v0 · unique_1 · 8 bytes"]
  vn_3["v3 · unique_2 · 8 bytes"]
  vn_4["v4 · const:native_object_1 · 8 bytes"]
  vn_10["v10 · unique_3 · 4 bytes"]
  vn_11["v11 · const:native_object_1 · 8 bytes"]
  vn_21["v21 · XMM1_low32 · 4 bytes · axVar3"]
  vn_24["v24 · EDX · 4 bytes · iVar2"]
  vn_42["v42 · ZF · 1 bytes"]
  vn_56["v56 · 0x141500dc5 · 1 bytes"]
  vn_60["v60 · XMM0_low32 · 4 bytes"]
  vn_75["v75 · unique_4 · 1 bytes"]
  vn_93["v93 · 0x141500dc5 · 1 bytes"]
  vn_101["v101 · EAX · 4 bytes · uVar1"]
  vn_102["v102 · 0xa2 · 4 bytes"]
  vn_103["v103 · EAX · 4 bytes"]
  vn_109["v109 · EAX · 4 bytes"]
  vn_111["v111 · 0x1 · 4 bytes"]
  vn_137["v137 · EDX · 4 bytes"]
  vn_161["v161 · XMM1_low32 · 4 bytes · axVar3"]
  vn_169["v169 · unique_2 · 8 bytes"]
  vn_170["v170 · const:native_object_1 · 8 bytes"]
  vn_174["v174 · ECX · 4 bytes"]
  vn_180["v180 · const:native_object_1 · 8 bytes"]
  vn_190["v190 · 0x0 · 8 bytes"]
  vn_191["v191 · 0x14183d5dc · 4 bytes · DAT_14183d5dc"]
  vn_194["v194 · 0x0 · 8 bytes"]
  vn_384["v384 · XMM1_Qa · 8 bytes · axVar3"]
  vn_385["v385 · XMM1 · 16 bytes · axVar3"]
  vn_462["v462 · RCX · 8 bytes · param_1"]
  vn_464["v464 · 0x14183d5dc · 4 bytes · DAT_14183d5dc"]
  vn_499["v499 · 0x80000000 · 4 bytes"]
  vn_586["v586 · XMM1_low32 · 4 bytes · axVar3"]
  vn_587["v587 · 0x2 · 8 bytes"]
  vn_588["v588 · 0x8 · 8 bytes"]
  vn_591["v591 · register:0x1248 · 8 bytes · axVar3"]
  vn_592["v592 · 0x0 · 8 bytes"]
  vn_593["v593 · register:0x1244 · 4 bytes · axVar3"]
  vn_594["v594 · unique_5 · 8 bytes"]
  vn_595["v595 · unique_6 · 4 bytes"]
  vn_596["v596 · unique_7 · 8 bytes"]
  op_1{"op 1 · load · 0x0000000141500d88 · block 0"}
  vn_4 -->|"in 0"| op_1
  vn_0 -->|"in 1"| op_1
  op_1 -->|out| vn_594
  op_4{"op 4 · load · 0x0000000141500d8f · block 0"}
  vn_11 -->|"in 0"| op_4
  vn_3 -->|"in 1"| op_4
  op_4 -->|out| vn_10
  op_9{"op 9 · + · 0x0000000141500d93 · block 0"}
  vn_10 -->|"in 0"| op_9
  vn_464 -->|"in 1"| op_9
  op_9 -->|out| vn_21
  op_10{"op 10 · TRUNC · 0x0000000141500d9b · block 0"}
  vn_21 -->|"in 0"| op_10
  op_10 -->|out| vn_24
  op_17{"op 17 · != · 0x0000000141500d9f · block 0"}
  vn_24 -->|"in 0"| op_17
  vn_499 -->|"in 1"| op_17
  op_17 -->|out| vn_42
  op_22{"op 22 · goto · 0x0000000141500da5 · block 0"}
  vn_56 -->|"in 0"| op_22
  vn_42 -->|"in 1"| op_22
  op_24{"op 24 · INT2FLOAT · 0x0000000141500dab · block 1"}
  vn_24 -->|"in 0"| op_24
  op_24 -->|out| vn_60
  op_31{"op 31 · != · 0x0000000141500dae · block 1"}
  vn_60 -->|"in 0"| op_31
  vn_21 -->|"in 1"| op_31
  op_31 -->|out| vn_75
  op_38{"op 38 · goto · 0x0000000141500db1 · block 1"}
  vn_93 -->|"in 0"| op_38
  vn_75 -->|"in 1"| op_38
  op_42{"op 42 · syscall · 0x0000000141500db6 · block 2"}
  vn_102 -->|"in 0"| op_42
  vn_103 -->|"in 1"| op_42
  vn_385 -->|"in 2"| op_42
  op_42 -->|out| vn_101
  op_45{"op 45 · &amp; · 0x0000000141500db9 · block 2"}
  vn_101 -->|"in 0"| op_45
  vn_111 -->|"in 1"| op_45
  op_45 -->|out| vn_109
  op_55{"op 55 · - · 0x0000000141500dbc · block 2"}
  vn_24 -->|"in 0"| op_55
  vn_109 -->|"in 1"| op_55
  op_55 -->|out| vn_137
  op_64{"op 64 · INT2FLOAT · 0x0000000141500dc2 · block 2"}
  vn_595 -->|"in 0"| op_64
  op_64 -->|out| vn_161
  op_68{"op 68 · load · 0x0000000141500dc5 · block 3"}
  vn_170 -->|"in 0"| op_68
  vn_462 -->|"in 1"| op_68
  op_68 -->|out| vn_596
  op_70{"op 70 · TRUNC · 0x0000000141500dc8 · block 3"}
  vn_586 -->|"in 0"| op_70
  op_70 -->|out| vn_174
  op_73{"op 73 · store · 0x0000000141500dcc · block 3"}
  vn_180 -->|"in 0"| op_73
  vn_169 -->|"in 1"| op_73
  vn_174 -->|"in 2"| op_73
  op_76{"op 76 · return · 0x0000000141500dce · block 3"}
  vn_190 -->|"in 0"| op_76
  op_77{"op 77 · copy · 0x0000000141500dce · block 3"}
  vn_464 -->|"in 0"| op_77
  op_77 -->|out| vn_191
  op_78{"op 78 · SUB · 0x0000000141500db6 · block 2"}
  vn_3 -->|"in 0"| op_78
  vn_194 -->|"in 1"| op_78
  op_78 -->|out| vn_103
  op_163{"op 163 · CONCAT · 0x0000000141500db3 · block 2"}
  vn_593 -->|"in 0"| op_163
  vn_21 -->|"in 1"| op_163
  op_163 -->|out| vn_384
  op_164{"op 164 · CONCAT · 0x0000000141500db3 · block 2"}
  vn_591 -->|"in 0"| op_164
  vn_384 -->|"in 1"| op_164
  op_164 -->|out| vn_385
  op_212{"op 212 · MULTIEQUAL · 0x0000000141500dc5 · block 3"}
  vn_21 -->|"in 0 from block 0 / out 0 / in 0"| op_212
  vn_21 -->|"in 1 from block 1 / out 0 / in 1"| op_212
  vn_161 -->|"in 2 from block 2 / out 0 / in 2"| op_212
  op_212 -->|out| vn_586
  op_213{"op 213 · + · 0x0000000141500d88 · block 0"}
  vn_462 -->|"in 0"| op_213
  vn_587 -->|"in 1"| op_213
  vn_588 -->|"in 2"| op_213
  op_213 -->|out| vn_0
  op_214{"op 214 · copy · 0x0000000141500db3 · block 2"}
  vn_592 -->|"in 0"| op_214
  op_214 -->|out| vn_591
  op_215{"op 215 · copy · 0x0000000141500db3 · block 2"}
  vn_21 -->|"in 0"| op_215
  op_215 -->|out| vn_593
  op_216{"op 216 · (cast) · 0x0000000141500d88 · block 0"}
  vn_594 -->|"in 0"| op_216
  op_216 -->|out| vn_3
  op_217{"op 217 · (cast) · 0x0000000141500dc2 · block 2"}
  vn_137 -->|"in 0"| op_217
  op_217 -->|out| vn_595
  op_218{"op 218 · (cast) · 0x0000000141500dc5 · block 3"}
  vn_596 -->|"in 0"| op_218
  op_218 -->|out| vn_169
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_0 varnode
  class vn_3 varnode
  class vn_4 varnode
  class vn_10 varnode
  class vn_11 varnode
  class vn_21 varnode
  class vn_24 varnode
  class vn_42 varnode
  class vn_56 varnode
  class vn_60 varnode
  class vn_75 varnode
  class vn_93 varnode
  class vn_101 varnode
  class vn_102 varnode
  class vn_103 varnode
  class vn_109 varnode
  class vn_111 varnode
  class vn_137 varnode
  class vn_161 varnode
  class vn_169 varnode
  class vn_170 varnode
  class vn_174 varnode
  class vn_180 varnode
  class vn_190 varnode
  class vn_191 varnode
  class vn_194 varnode
  class vn_384 varnode
  class vn_385 varnode
  class vn_462 varnode
  class vn_464 varnode
  class vn_499 varnode
  class vn_586 varnode
  class vn_587 varnode
  class vn_588 varnode
  class vn_591 varnode
  class vn_592 varnode
  class vn_593 varnode
  class vn_594 varnode
  class vn_595 varnode
  class vn_596 varnode
  class op_1 operation
  class op_4 operation
  class op_9 operation
  class op_10 operation
  class op_17 operation
  class op_22 operation
  class op_24 operation
  class op_31 operation
  class op_38 operation
  class op_42 operation
  class op_45 operation
  class op_55 operation
  class op_64 operation
  class op_68 operation
  class op_70 operation
  class op_73 operation
  class op_76 operation
  class op_77 operation
  class op_78 operation
  class op_163 operation
  class op_164 operation
  class op_212 operation
  class op_213 operation
  class op_214 operation
  class op_215 operation
  class op_216 operation
  class op_217 operation
  class op_218 operation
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
    <syntax> </syntax>
    <funcname color="0x3">UndefinedFunction_141500d88</funcname>
    <syntax></syntax>
    <syntax open="102">(</syntax>
    <syntax></syntax>
    <vardecl symref="0x4000000000000000">
      <type color="0x2" id="0xf56e6b6d6e22171b">undefined8</type>
      <syntax> </syntax>
      <op>*</op>
      <syntax></syntax>
      <variable color="0x6">param_1</variable>
    </vardecl>
    <syntax></syntax>
    <syntax close="102">)</syntax>
  </funcproto>
  <break indent="0"/>
  <syntax></syntax>
  <break indent="0"/>
  <syntax>{</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000001">
    <type color="0x2" id="0xc0008520c290219f">uint4</type>
    <syntax> </syntax>
    <variable color="0x4">uVar1</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000002">
    <type color="0x2" id="0xc000fe2ec290219f">int4</type>
    <syntax> </syntax>
    <variable color="0x4">iVar2</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000003">
    <type color="0x2" id="0xf56e6b6d9089e9a9">undefined1</type>
    <syntax> </syntax>
    <variable color="0x4">axVar3</variable>
    <syntax> </syntax>
    <syntax open="114">[</syntax>
    <syntax></syntax>
    <syntax color="0x5">16</syntax>
    <syntax></syntax>
    <syntax close="114">]</syntax>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <block blockref="0">
    <block blockref="0">
      <block blockref="0">
        <syntax></syntax>
        <break indent="2"/>
        <statement opref="0x9">
          <variable color="0x4" varref="0x15" opref="0x9">axVar3</variable>
          <syntax></syntax>
          <op opref="0x9">.</op>
          <syntax></syntax>
          <syntax>_0_4_</syntax>
          <syntax> </syntax>
          <op opref="0x9">=</op>
          <syntax> </syntax>
          <op opref="0x4">*</op>
          <syntax></syntax>
          <syntax open="124">(</syntax>
          <syntax></syntax>
          <type color="0x2" id="0xd52e33393a341e99">float4</type>
          <syntax> </syntax>
          <op>*</op>
          <syntax></syntax>
          <syntax></syntax>
          <syntax></syntax>
          <syntax close="124">)</syntax>
          <syntax></syntax>
          <variable color="0x6" varref="0x1ce" opref="0xd5">param_1</variable>
          <syntax></syntax>
          <syntax open="128">[</syntax>
          <syntax></syntax>
          <variable color="0x5" varref="0x24b" opref="0xd5">2</variable>
          <syntax></syntax>
          <syntax close="128">]</syntax>
          <syntax> </syntax>
          <op opref="0x9">+</op>
          <syntax> </syntax>
          <variable color="0x7" varref="0x1d0" opref="0x9">DAT_14183d5dc</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="2"/>
        <statement opref="0xa">
          <variable color="0x4" varref="0x18" opref="0xa">iVar2</variable>
          <syntax> </syntax>
          <op opref="0xa">=</op>
          <syntax> </syntax>
          <syntax open="132">(</syntax>
          <syntax></syntax>
          <type color="0x2" id="0xc000fe2ec290219f">int4</type>
          <syntax></syntax>
          <syntax></syntax>
          <syntax></syntax>
          <syntax close="132">)</syntax>
          <syntax></syntax>
          <variable color="0x4" varref="0x15" opref="0xa">axVar3</variable>
          <syntax></syntax>
          <op opref="0xa">.</op>
          <syntax></syntax>
          <syntax>_0_4_</syntax>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
      </block>
      <break indent="2"/>
      <op color="0x0" opref="0x26">if</op>
      <syntax> </syntax>
      <syntax open="135">(</syntax>
      <syntax></syntax>
      <syntax open="136">(</syntax>
      <syntax></syntax>
      <variable color="0x4" varref="0x18" opref="0x11">iVar2</variable>
      <syntax> </syntax>
      <op opref="0x11">!=</op>
      <syntax> </syntax>
      <variable color="0x5" varref="0x1f3" opref="0x11">-0x80000000</variable>
      <syntax></syntax>
      <syntax close="136">)</syntax>
      <syntax> </syntax>
      <op>&amp;&amp;</op>
      <syntax> </syntax>
      <syntax open="138">(</syntax>
      <syntax></syntax>
      <statement opref="0x26">
        <syntax open="143">(</syntax>
        <syntax></syntax>
        <type color="0x2" id="0xd52e33393a341e99">float4</type>
        <syntax></syntax>
        <syntax></syntax>
        <syntax></syntax>
        <syntax close="143">)</syntax>
        <syntax></syntax>
        <variable color="0x4" varref="0x18" opref="0x18">iVar2</variable>
        <syntax> </syntax>
        <op opref="0x1f">!=</op>
        <syntax> </syntax>
        <variable color="0x4" varref="0x15" opref="0x1f">axVar3</variable>
        <syntax></syntax>
        <op opref="0x1f">.</op>
        <syntax></syntax>
        <syntax>_0_4_</syntax>
      </statement>
      <syntax></syntax>
      <syntax close="138">)</syntax>
      <syntax></syntax>
      <syntax close="135">)</syntax>
      <syntax> </syntax>
      <syntax>{</syntax>
      <block blockref="2">
        <break indent="4"/>
        <statement opref="0xd7">
          <variable color="0x4" varref="0x251" opref="0xd7">axVar3</variable>
          <syntax></syntax>
          <op opref="0xd7">.</op>
          <syntax></syntax>
          <syntax>_4_4_</syntax>
          <syntax> </syntax>
          <op opref="0xd7">=</op>
          <syntax> </syntax>
          <variable color="0x4" varref="0x15" opref="0xd7">axVar3</variable>
          <syntax></syntax>
          <op opref="0xd7">.</op>
          <syntax></syntax>
          <syntax>_0_4_</syntax>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0xd6">
          <variable color="0x4" varref="0x24f" opref="0xd6">axVar3</variable>
          <syntax></syntax>
          <op opref="0xd6">.</op>
          <syntax></syntax>
          <syntax>_8_8_</syntax>
          <syntax> </syntax>
          <op opref="0xd6">=</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x250" opref="0xd6">0</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0x2a">
          <variable color="0x4" varref="0x65" opref="0x2a">uVar1</variable>
          <syntax> </syntax>
          <op opref="0x2a">=</op>
          <syntax> </syntax>
          <op color="0x3" opref="0x2a">movmskps</op>
          <syntax></syntax>
          <syntax open="158">(</syntax>
          <syntax></syntax>
          <syntax open="161">(</syntax>
          <syntax></syntax>
          <type color="0x2" id="0xc000fe2ec290219f">int4</type>
          <syntax></syntax>
          <syntax></syntax>
          <syntax></syntax>
          <syntax close="161">)</syntax>
          <syntax></syntax>
          <syntax open="164">(</syntax>
          <syntax></syntax>
          <type color="0x2" id="0xd52e33393a341e99">float4</type>
          <syntax> </syntax>
          <op>*</op>
          <syntax></syntax>
          <syntax></syntax>
          <syntax></syntax>
          <syntax close="164">)</syntax>
          <syntax></syntax>
          <variable color="0x6" varref="0x1ce" opref="0xd5">param_1</variable>
          <syntax></syntax>
          <syntax open="168">[</syntax>
          <syntax></syntax>
          <variable color="0x5" varref="0x24b" opref="0xd5">2</variable>
          <syntax></syntax>
          <syntax close="168">]</syntax>
          <syntax></syntax>
          <op opref="0x2a">,</op>
          <syntax></syntax>
          <variable color="0x4" varref="0x181" opref="0x2a">axVar3</variable>
          <syntax></syntax>
          <syntax close="158">)</syntax>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0x40">
          <variable color="0x4" varref="0xa1" opref="0x40">axVar3</variable>
          <syntax></syntax>
          <op opref="0x40">.</op>
          <syntax></syntax>
          <syntax>_0_4_</syntax>
          <syntax> </syntax>
          <op opref="0x40">=</op>
          <syntax> </syntax>
          <syntax open="173">(</syntax>
          <syntax></syntax>
          <type color="0x2" id="0xd52e33393a341e99">float4</type>
          <syntax></syntax>
          <syntax></syntax>
          <syntax></syntax>
          <syntax close="173">)</syntax>
          <syntax></syntax>
          <syntax open="176">(</syntax>
          <syntax></syntax>
          <type color="0x2" id="0xc000fe2ec290219f">int4</type>
          <syntax></syntax>
          <syntax></syntax>
          <syntax></syntax>
          <syntax close="176">)</syntax>
          <syntax></syntax>
          <syntax open="178">(</syntax>
          <syntax></syntax>
          <variable color="0x4" varref="0x18" opref="0x37">iVar2</variable>
          <syntax> </syntax>
          <op opref="0x37">-</op>
          <syntax> </syntax>
          <syntax open="179">(</syntax>
          <syntax></syntax>
          <variable color="0x4" varref="0x65" opref="0x2d">uVar1</variable>
          <syntax> </syntax>
          <op opref="0x2d">&amp;</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x6f" opref="0x2d">1</variable>
          <syntax></syntax>
          <syntax close="179">)</syntax>
          <syntax></syntax>
          <syntax close="178">)</syntax>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
      </block>
      <break indent="2"/>
      <syntax>}</syntax>
    </block>
    <block blockref="3">
      <break indent="2"/>
      <statement opref="0x49">
        <op opref="0x49">*</op>
        <syntax></syntax>
        <syntax open="185">(</syntax>
        <syntax></syntax>
        <type color="0x2" id="0xc000fe2ec290219f">int4</type>
        <syntax> </syntax>
        <op>*</op>
        <syntax></syntax>
        <syntax></syntax>
        <syntax></syntax>
        <syntax close="185">)</syntax>
        <syntax></syntax>
        <op opref="0x44">*</op>
        <syntax></syntax>
        <variable color="0x6" varref="0x1ce" opref="0x44">param_1</variable>
        <syntax> </syntax>
        <op opref="0x49">=</op>
        <syntax> </syntax>
        <syntax open="190">(</syntax>
        <syntax></syntax>
        <type color="0x2" id="0xc000fe2ec290219f">int4</type>
        <syntax></syntax>
        <syntax></syntax>
        <syntax></syntax>
        <syntax close="190">)</syntax>
        <syntax></syntax>
        <variable color="0x4" varref="0x24a" opref="0x46">axVar3</variable>
        <syntax></syntax>
        <op opref="0x46">.</op>
        <syntax></syntax>
        <syntax>_0_4_</syntax>
      </statement>
      <syntax></syntax>
      <syntax>;</syntax>
      <break indent="2"/>
      <statement opref="0x4c">
        <op color="0x0" opref="0x4c">return</op>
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
