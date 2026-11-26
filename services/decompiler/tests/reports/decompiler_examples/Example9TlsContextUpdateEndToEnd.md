# Example9TlsContextUpdateEndToEnd

## Overview

> Example 9: the complete TLS-backed event context update helper.

| Fact | Value |
| --- | --- |
| Entry | `0x0000000141500e30` |
| Function interval (end exclusive) | `[0x0000000141500e30, 0x0000000141500e57)` |
| Input size | 39 bytes |
| Decoded instructions / Low P-Code operations | 9 / 26 |
| Native SSA operations / varnodes | 20 / 33 |
| Decoder | addrsize=2, opsize=1, rexprefix=0, longMode=1 |

## Exact function bytes

<details>
<summary>Show exact input bytes</summary>

```text
48 8b 51 10 65 48 8b 0c 25 58 00 00 00 8b 05 29
73 7e 01 48 8b 04 c1 41 b8 30 08 00 00 4a 8b 0c
00 8b 02 89 41 68 c3
```

</details>

## Decompiler input

<details>
<summary>Show symbols, signature, variables, types, and decoder context</summary>

- **Input mode:** bounded x86-64 function bytes decoded with `x86-64.sla`
- **Entry:** `0x0000000141500e30`
- **Function end (exclusive):** `0x0000000141500e57`
- **Context:** addrsize=2, opsize=1, rexprefix=0, longMode=1

### Input symbols

| Address | Name | Namespace | Kind | Type / size | Attributes |
| --- | --- | --- | --- | --- | --- |
| `0x0000000141500e30` | UndefinedFunction_141500e30 | _global_ | function | _unspecified_ | _none_ |

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | void |
| Calling convention | default |
| Full prototype | void default (longlong param_1 @ register:0x0000000000000008:8) |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| param_1 | longlong | `register:0x0000000000000008:8` |

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| _none_ |  |  |  |  |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| longlong | 8 bytes | signed integer | true | _no additional definition_ |
| void | _description unavailable_ | _unclassified_ |  | _Type provider returned no matching record._ |

</details>

## Low P-Code + ASM

Each instruction expands to its decoded ASM and corresponding readable Low P-Code.

<details>
<summary>Show 9 instructions and 26 Low P-Code operations</summary>

<details>
<summary><code>0x0000000141500e30</code> &nbsp; <code>MOV RDX,qword ptr [RCX + 0x10]</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_1:8 = INT_ADD(RCX, 0x10:8)
unique_2:8 = LOAD<ram>(unique_1:8)
RDX = COPY(unique_2:8)
```

</details>

<details>
<summary><code>0x0000000141500e34</code> &nbsp; <code>MOV RCX,qword ptr GS:[0x58]</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_3:8 = INT_ADD(GS_OFFSET, 0x58:8)
unique_2:8 = LOAD<ram>(unique_3:8)
RCX = COPY(unique_2:8)
```

</details>

<details>
<summary><code>0x0000000141500e3d</code> &nbsp; <code>MOV EAX,dword ptr [0x142ce816c]</code> &nbsp; &middot; &nbsp; 2 Low P-Code ops</summary>

```text
EAX = COPY(ram_0x142ce816c:4)
RAX = INT_ZEXT(EAX)
```

</details>

<details>
<summary><code>0x0000000141500e43</code> &nbsp; <code>MOV RAX,qword ptr [RCX + RAX*0x8]</code> &nbsp; &middot; &nbsp; 4 Low P-Code ops</summary>

```text
unique_4:8 = INT_MULT(RAX, 0x8:8)
unique_5:8 = INT_ADD(RCX, unique_4:8)
unique_2:8 = LOAD<ram>(unique_5:8)
RAX = COPY(unique_2:8)
```

</details>

<details>
<summary><code>0x0000000141500e47</code> &nbsp; <code>MOV R8D,0x830</code> &nbsp; &middot; &nbsp; 1 Low P-Code ops</summary>

```text
R8 = COPY(0x830:8)
```

</details>

<details>
<summary><code>0x0000000141500e4d</code> &nbsp; <code>MOV RCX,qword ptr [RAX + R8*0x1]</code> &nbsp; &middot; &nbsp; 4 Low P-Code ops</summary>

```text
unique_4:8 = INT_MULT(R8, 0x1:8)
unique_5:8 = INT_ADD(RAX, unique_4:8)
unique_2:8 = LOAD<ram>(unique_5:8)
RCX = COPY(unique_2:8)
```

</details>

<details>
<summary><code>0x0000000141500e51</code> &nbsp; <code>MOV EAX,dword ptr [RDX]</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_6:4 = LOAD<ram>(RDX)
EAX = COPY(unique_6:4)
RAX = INT_ZEXT(EAX)
```

</details>

<details>
<summary><code>0x0000000141500e53</code> &nbsp; <code>MOV dword ptr [RCX + 0x68],EAX</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
unique_1:8 = INT_ADD(RCX, 0x68:8)
unique_7:4 = COPY(EAX)
STORE<ram>(unique_1:8, unique_7:4)
```

</details>

<details>
<summary><code>0x0000000141500e56</code> &nbsp; <code>RET</code> &nbsp; &middot; &nbsp; 3 Low P-Code ops</summary>

```text
register_0x288:8 = LOAD<ram>(RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(register_0x288:8)
```

</details>

</details>

## Decompiled C

```c

void __cdecl UndefinedFunction_141500e30(longlong param_1)

{
  int8 in_register_00000118;

  *(undefined4 *)
   (*(int8 *)(*(int8 *)(*(int8 *)(in_register_00000118 + 0x58) + (uint8)DAT_142ce816c * 8) + 0x830)
   + 0x68) = **(undefined4 **)(param_1 + 0x10);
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
  vn_2["v2 · 0x10 · 8 bytes"]
  vn_3["v3 · unique_2 · 8 bytes"]
  vn_4["v4 · const:native_object_1 · 8 bytes"]
  vn_8["v8 · unique_3 · 8 bytes"]
  vn_10["v10 · 0x58 · 8 bytes"]
  vn_11["v11 · unique_2 · 8 bytes"]
  vn_12["v12 · const:native_object_1 · 8 bytes"]
  vn_20["v20 · unique_4 · 8 bytes"]
  vn_22["v22 · 0x8 · 8 bytes"]
  vn_23["v23 · unique_5 · 8 bytes"]
  vn_26["v26 · unique_2 · 8 bytes"]
  vn_27["v27 · const:native_object_1 · 8 bytes"]
  vn_36["v36 · unique_5 · 8 bytes"]
  vn_39["v39 · unique_2 · 8 bytes"]
  vn_40["v40 · const:native_object_1 · 8 bytes"]
  vn_44["v44 · unique_6 · 4 bytes"]
  vn_45["v45 · const:native_object_1 · 8 bytes"]
  vn_51["v51 · unique_1 · 8 bytes"]
  vn_53["v53 · 0x68 · 8 bytes"]
  vn_56["v56 · const:native_object_1 · 8 bytes"]
  vn_66["v66 · 0x0 · 8 bytes"]
  vn_67["v67 · RCX · 8 bytes · param_1"]
  vn_68["v68 · 0x142ce816c · 4 bytes · DAT_142ce816c"]
  vn_79["v79 · RAX · 8 bytes"]
  vn_85["v85 · GS_OFFSET · 8 bytes · in_register_00000118"]
  vn_87["v87 · 0x142ce816c · 4 bytes · DAT_142ce816c"]
  vn_93["v93 · 0x830 · 8 bytes"]
  vn_97["v97 · unique_7 · 8 bytes"]
  vn_98["v98 · unique_8 · 8 bytes"]
  vn_99["v99 · unique_9 · 8 bytes"]
  vn_100["v100 · unique_10 · 8 bytes"]
  vn_101["v101 · unique_11 · 8 bytes"]
  op_0{"op 0 · + · 0x0000000141500e30 · block 0"}
  vn_67 -->|"in 0"| op_0
  vn_2 -->|"in 1"| op_0
  op_0 -->|out| vn_97
  op_1{"op 1 · load · 0x0000000141500e30 · block 0"}
  vn_4 -->|"in 0"| op_1
  vn_0 -->|"in 1"| op_1
  op_1 -->|out| vn_3
  op_3{"op 3 · + · 0x0000000141500e34 · block 0"}
  vn_85 -->|"in 0"| op_3
  vn_10 -->|"in 1"| op_3
  op_3 -->|out| vn_98
  op_4{"op 4 · load · 0x0000000141500e34 · block 0"}
  vn_12 -->|"in 0"| op_4
  vn_8 -->|"in 1"| op_4
  op_4 -->|out| vn_11
  op_8{"op 8 · * · 0x0000000141500e43 · block 0"}
  vn_79 -->|"in 0"| op_8
  vn_22 -->|"in 1"| op_8
  op_8 -->|out| vn_20
  op_9{"op 9 · + · 0x0000000141500e43 · block 0"}
  vn_11 -->|"in 0"| op_9
  vn_20 -->|"in 1"| op_9
  op_9 -->|out| vn_99
  op_10{"op 10 · load · 0x0000000141500e43 · block 0"}
  vn_27 -->|"in 0"| op_10
  vn_23 -->|"in 1"| op_10
  op_10 -->|out| vn_26
  op_14{"op 14 · + · 0x0000000141500e4d · block 0"}
  vn_26 -->|"in 0"| op_14
  vn_93 -->|"in 1"| op_14
  op_14 -->|out| vn_100
  op_15{"op 15 · load · 0x0000000141500e4d · block 0"}
  vn_40 -->|"in 0"| op_15
  vn_36 -->|"in 1"| op_15
  op_15 -->|out| vn_39
  op_17{"op 17 · load · 0x0000000141500e51 · block 0"}
  vn_45 -->|"in 0"| op_17
  vn_3 -->|"in 1"| op_17
  op_17 -->|out| vn_44
  op_20{"op 20 · + · 0x0000000141500e53 · block 0"}
  vn_39 -->|"in 0"| op_20
  vn_53 -->|"in 1"| op_20
  op_20 -->|out| vn_101
  op_22{"op 22 · store · 0x0000000141500e53 · block 0"}
  vn_56 -->|"in 0"| op_22
  vn_51 -->|"in 1"| op_22
  vn_44 -->|"in 2"| op_22
  op_25{"op 25 · return · 0x0000000141500e56 · block 0"}
  vn_66 -->|"in 0"| op_25
  op_26{"op 26 · copy · 0x0000000141500e56 · block 0"}
  vn_87 -->|"in 0"| op_26
  op_26 -->|out| vn_68
  op_31{"op 31 · ZEXT · 0x0000000141500e3d · block 0"}
  vn_87 -->|"in 0"| op_31
  op_31 -->|out| vn_79
  op_36{"op 36 · (cast) · 0x0000000141500e30 · block 0"}
  vn_97 -->|"in 0"| op_36
  op_36 -->|out| vn_0
  op_37{"op 37 · (cast) · 0x0000000141500e34 · block 0"}
  vn_98 -->|"in 0"| op_37
  op_37 -->|out| vn_8
  op_38{"op 38 · (cast) · 0x0000000141500e43 · block 0"}
  vn_99 -->|"in 0"| op_38
  op_38 -->|out| vn_23
  op_39{"op 39 · (cast) · 0x0000000141500e4d · block 0"}
  vn_100 -->|"in 0"| op_39
  op_39 -->|out| vn_36
  op_40{"op 40 · (cast) · 0x0000000141500e53 · block 0"}
  vn_101 -->|"in 0"| op_40
  op_40 -->|out| vn_51
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_0 varnode
  class vn_2 varnode
  class vn_3 varnode
  class vn_4 varnode
  class vn_8 varnode
  class vn_10 varnode
  class vn_11 varnode
  class vn_12 varnode
  class vn_20 varnode
  class vn_22 varnode
  class vn_23 varnode
  class vn_26 varnode
  class vn_27 varnode
  class vn_36 varnode
  class vn_39 varnode
  class vn_40 varnode
  class vn_44 varnode
  class vn_45 varnode
  class vn_51 varnode
  class vn_53 varnode
  class vn_56 varnode
  class vn_66 varnode
  class vn_67 varnode
  class vn_68 varnode
  class vn_79 varnode
  class vn_85 varnode
  class vn_87 varnode
  class vn_93 varnode
  class vn_97 varnode
  class vn_98 varnode
  class vn_99 varnode
  class vn_100 varnode
  class vn_101 varnode
  class op_0 operation
  class op_1 operation
  class op_3 operation
  class op_4 operation
  class op_8 operation
  class op_9 operation
  class op_10 operation
  class op_14 operation
  class op_15 operation
  class op_17 operation
  class op_20 operation
  class op_22 operation
  class op_25 operation
  class op_26 operation
  class op_31 operation
  class op_36 operation
  class op_37 operation
  class op_38 operation
  class op_39 operation
  class op_40 operation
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
    <funcname color="0x3">UndefinedFunction_141500e30</funcname>
    <syntax></syntax>
    <syntax open="56">(</syntax>
    <syntax></syntax>
    <vardecl symref="0x4000000000000000">
      <type color="0x2" id="0xec6f6e9936c5e749">longlong</type>
      <syntax> </syntax>
      <variable color="0x6">param_1</variable>
    </vardecl>
    <syntax></syntax>
    <syntax close="56">)</syntax>
  </funcproto>
  <break indent="0"/>
  <syntax></syntax>
  <break indent="0"/>
  <syntax>{</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000001">
    <type color="0x2" id="0xc000fe2ec2902193">int8</type>
    <syntax> </syntax>
    <variable color="0x4">in_register_00000118</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <block blockref="0">
    <syntax></syntax>
    <break indent="2"/>
    <statement opref="0x16">
      <op opref="0x16">*</op>
      <syntax></syntax>
      <syntax open="67">(</syntax>
      <syntax></syntax>
      <type color="0x2" id="0xf56e6b6d6e221707">undefined4</type>
      <syntax> </syntax>
      <op>*</op>
      <syntax></syntax>
      <syntax></syntax>
      <syntax></syntax>
      <syntax close="67">)</syntax>
      <break indent="3"/>
      <syntax open="70">(</syntax>
      <syntax></syntax>
      <op opref="0xf">*</op>
      <syntax></syntax>
      <syntax open="73">(</syntax>
      <syntax></syntax>
      <type color="0x2" id="0xc000fe2ec2902193">int8</type>
      <syntax> </syntax>
      <op>*</op>
      <syntax></syntax>
      <syntax></syntax>
      <syntax></syntax>
      <syntax close="73">)</syntax>
      <syntax></syntax>
      <syntax open="76">(</syntax>
      <syntax></syntax>
      <op opref="0xa">*</op>
      <syntax></syntax>
      <syntax open="79">(</syntax>
      <syntax></syntax>
      <type color="0x2" id="0xc000fe2ec2902193">int8</type>
      <syntax> </syntax>
      <op>*</op>
      <syntax></syntax>
      <syntax></syntax>
      <syntax></syntax>
      <syntax close="79">)</syntax>
      <syntax></syntax>
      <syntax open="82">(</syntax>
      <syntax></syntax>
      <op opref="0x4">*</op>
      <syntax></syntax>
      <syntax open="85">(</syntax>
      <syntax></syntax>
      <type color="0x2" id="0xc000fe2ec2902193">int8</type>
      <syntax> </syntax>
      <op>*</op>
      <syntax></syntax>
      <syntax></syntax>
      <syntax></syntax>
      <syntax close="85">)</syntax>
      <syntax></syntax>
      <syntax open="88">(</syntax>
      <syntax></syntax>
      <variable color="0x4" varref="0x55" opref="0x3">in_register_00000118</variable>
      <syntax> </syntax>
      <op opref="0x3">+</op>
      <syntax> </syntax>
      <variable color="0x5" varref="0xa" opref="0x3">0x58</variable>
      <syntax></syntax>
      <syntax close="88">)</syntax>
      <syntax> </syntax>
      <op opref="0x9">+</op>
      <syntax> </syntax>
      <syntax open="91">(</syntax>
      <syntax></syntax>
      <type color="0x2" id="0xc0008520c2902193">uint8</type>
      <syntax></syntax>
      <syntax></syntax>
      <syntax></syntax>
      <syntax close="91">)</syntax>
      <syntax></syntax>
      <variable color="0x7" varref="0x57" opref="0x1f">DAT_142ce816c</variable>
      <syntax> </syntax>
      <op opref="0x8">*</op>
      <syntax> </syntax>
      <variable color="0x5" varref="0x16" opref="0x8">8</variable>
      <syntax></syntax>
      <syntax close="82">)</syntax>
      <syntax> </syntax>
      <op opref="0xe">+</op>
      <syntax> </syntax>
      <variable color="0x5" varref="0x5d" opref="0xe">0x830</variable>
      <syntax></syntax>
      <syntax close="76">)</syntax>
      <break indent="3"/>
      <op opref="0x14">+</op>
      <syntax> </syntax>
      <variable color="0x5" varref="0x35" opref="0x14">0x68</variable>
      <syntax></syntax>
      <syntax close="70">)</syntax>
      <syntax> </syntax>
      <op opref="0x16">=</op>
      <syntax> </syntax>
      <op opref="0x11">*</op>
      <syntax></syntax>
      <op opref="0x1">*</op>
      <syntax></syntax>
      <syntax open="96">(</syntax>
      <syntax></syntax>
      <type color="0x2" id="0xf56e6b6d6e221707">undefined4</type>
      <syntax> </syntax>
      <op>*</op>
      <syntax></syntax>
      <op>*</op>
      <syntax></syntax>
      <syntax></syntax>
      <syntax></syntax>
      <syntax close="96">)</syntax>
      <syntax></syntax>
      <syntax open="100">(</syntax>
      <syntax></syntax>
      <variable color="0x6" varref="0x43" opref="0x0">param_1</variable>
      <syntax> </syntax>
      <op opref="0x0">+</op>
      <syntax> </syntax>
      <variable color="0x5" varref="0x2" opref="0x0">0x10</variable>
      <syntax></syntax>
      <syntax close="100">)</syntax>
    </statement>
    <syntax></syntax>
    <syntax>;</syntax>
    <break indent="2"/>
    <statement opref="0x19">
      <op color="0x0" opref="0x19">return</op>
    </statement>
    <syntax></syntax>
    <syntax>;</syntax>
  </block>
  <break indent="0"/>
  <syntax>}</syntax>
  <break indent="0"/>
  <syntax></syntax>
</function>
```

</details>

---
