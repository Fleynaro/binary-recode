# DirectLowPcodeAdvancedHiddenStructureReturnJoinWithNoReturnExit

## Overview

> Conditional hidden structure returns share a join while fatal exits remain terminal.

| Fact | Value |
| --- | --- |
| Entry | `0x0000000000009c00` |
| Function interval (end exclusive) | `[0x0000000000009c00, 0x0000000000009c40)` |
| Input size | 64 P-Code operations |
| Input operations / provider records | 64 / 64 |
| Native SSA operations / varnodes | 68 / 113 |
| Input mode | Direct generic 64-bit P-Code provider; Sleigh was bypassed |

## Exact function bytes

<details>
<summary>Show exact input bytes</summary>

_Not applicable: this fixture supplies Low P-Code directly and has no machine-code byte image._

</details>

## Decompiler input

<details>
<summary>Show symbols, signature, variables, types, and decoder context</summary>

- **Input mode:** hand-authored Low P-Code provider; Sleigh bypassed
- **Entry:** `0x0000000000009c00`
- **Function end (exclusive):** `0x0000000000009c40`
- **Context:** Direct generic 64-bit P-Code provider; Sleigh was bypassed

### Input symbols

| Address | Name | Namespace | Kind | Type / size | Attributes |
| --- | --- | --- | --- | --- | --- |
| `0x0000000000003300` | forbidden_sink | _global_ | data | uint8_t (1 bytes) | _none_ |
| `0x000000000000a500` | make_zero | _global_ | function | _unspecified_ | _none_ |
| `0x000000000000a600` | make_one | _global_ | function | _unspecified_ | _none_ |
| `0x000000000000a700` | fatal | _global_ | function | _unspecified_ | _none_ |

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | uint64_t |
| Calling convention | generic_lowpcode_cc |
| Full prototype | uint64_t generic_lowpcode_cc (FactoryRecord * input @ registers:0x0000000000000010:8, int8_t tag @ registers:0x0000000000000018:1, uint8_t choose @ registers:0x0000000000000020:1) → registers:0x0000000000000000:8 |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| input | FactoryRecord * | `registers:0x0000000000000010:8` |
| tag | int8_t | `registers:0x0000000000000018:1` |
| choose | uint8_t | `registers:0x0000000000000020:1` |

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| _none_ |  |  |  |  |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| FactoryRecord | 24 bytes | structure | false | struct FactoryRecord { uint64_t lo; uint64_t hi; uint32_t status; int8_t tag; };<br/>lo @ +0x0; uint64_t<br/>hi @ +0x8; uint64_t<br/>status @ +0x10; uint32<br/>tag @ +0x14; int8_t |
| FactoryRecord * | 8 bytes | pointer | false | Element type: FactoryRecord |
| int8_t | 1 bytes | signed integer | true | _no additional definition_ |
| uint32 | 4 bytes | unsigned integer | false | _no additional definition_ |
| uint64_t | 8 bytes | unsigned integer | false | _no additional definition_ |
| uint8_t | 1 bytes | unsigned integer | false | _no additional definition_ |

</details>

## Low P-Code + ASM

Each instruction expands to its decoded ASM and corresponding readable Low P-Code.

<details>
<summary>Show 64 instructions and 64 Low P-Code operations</summary>

No machine bytes or decoded ASM were supplied; the direct provider operations are shown as input.

### Direct Low P-Code listing

Each record below is submitted as canonical domain P-Code; no processor decoder translates it.

#### Source address `0x0000000000009c00`

```text
registers_0x8:8 = INT_SUB(registers_0x8:8, 0x30:8)
```

#### Source address `0x0000000000009c01`

```text
registers_0x80:8 = COPY(registers_0x8:8)
```

#### Source address `0x0000000000009c02`

```text
registers_0x88:8 = INT_ADD(registers_0x80:8, 0x20:8)
```

#### Source address `0x0000000000009c03`

```text
STORE<data>(registers_0x88:8, registers_0x10:8)
```

#### Source address `0x0000000000009c04`

```text
registers_0x88:8 = INT_ADD(registers_0x80:8, 0x18:8)
```

#### Source address `0x0000000000009c05`

```text
STORE<data>(registers_0x88:8, registers_0x18:1)
```

#### Source address `0x0000000000009c06`

```text
registers_0x98:8 = LOAD<data>(registers_0x10:8)
```

#### Source address `0x0000000000009c07`

```text
registers_0x88:8 = INT_ADD(registers_0x80:8, 0x28:8)
```

#### Source address `0x0000000000009c08`

```text
STORE<data>(registers_0x88:8, registers_0x98:8)
```

#### Source address `0x0000000000009c09`

```text
registers_0xa0:1 = INT_NOTEQUAL(registers_0x20:1, 0x0:1)
```

#### Source address `0x0000000000009c0a`

```text
CBRANCH(loc_0x9c19, registers_0xa0:1)
```

#### Source address `0x0000000000009c0b`

```text
registers_0x80:8 = COPY(registers_0x8:8)
```

#### Source address `0x0000000000009c0c`

```text
registers_0x10:8 = COPY(registers_0x80:8)
```

#### Source address `0x0000000000009c0d`

```text
registers_0x88:8 = INT_ADD(registers_0x80:8, 0x20:8)
```

#### Source address `0x0000000000009c0e`

```text
registers_0x90:8 = LOAD<data>(registers_0x88:8)
```

#### Source address `0x0000000000009c0f`

```text
registers_0x18:8 = COPY(registers_0x90:8)
```

#### Source address `0x0000000000009c10`

```text
registers_0x88:8 = INT_ADD(registers_0x80:8, 0x28:8)
```

#### Source address `0x0000000000009c11`

```text
registers_0x98:8 = LOAD<data>(registers_0x88:8)
```

#### Source address `0x0000000000009c12`

```text
registers_0x20:8 = COPY(registers_0x98:8)
```

#### Source address `0x0000000000009c13`

```text
registers_0x88:8 = INT_ADD(registers_0x80:8, 0x18:8)
```

#### Source address `0x0000000000009c14`

```text
registers_0xe8:1 = LOAD<data>(registers_0x88:8)
```

#### Source address `0x0000000000009c15`

```text
registers_0xe0:8 = INT_SEXT(registers_0xe8:1)
```

#### Source address `0x0000000000009c16`

```text
registers_0x28:4 = COPY(registers_0xe0:8)
```

#### Source address `0x0000000000009c17`

```text
CALL(program_0xa500:8)
```

#### Source address `0x0000000000009c18`

```text
BRANCH(loc_0x9c26)
```

#### Source address `0x0000000000009c19`

```text
registers_0x80:8 = COPY(registers_0x8:8)
```

#### Source address `0x0000000000009c1a`

```text
registers_0x10:8 = COPY(registers_0x80:8)
```

#### Source address `0x0000000000009c1b`

```text
registers_0x88:8 = INT_ADD(registers_0x80:8, 0x20:8)
```

#### Source address `0x0000000000009c1c`

```text
registers_0x90:8 = LOAD<data>(registers_0x88:8)
```

#### Source address `0x0000000000009c1d`

```text
registers_0x18:8 = COPY(registers_0x90:8)
```

#### Source address `0x0000000000009c1e`

```text
registers_0x88:8 = INT_ADD(registers_0x80:8, 0x28:8)
```

#### Source address `0x0000000000009c1f`

```text
registers_0x98:8 = LOAD<data>(registers_0x88:8)
```

#### Source address `0x0000000000009c20`

```text
registers_0x20:8 = COPY(registers_0x98:8)
```

#### Source address `0x0000000000009c21`

```text
registers_0x88:8 = INT_ADD(registers_0x80:8, 0x18:8)
```

#### Source address `0x0000000000009c22`

```text
registers_0xe8:1 = LOAD<data>(registers_0x88:8)
```

#### Source address `0x0000000000009c23`

```text
registers_0xe0:8 = INT_SEXT(registers_0xe8:1)
```

#### Source address `0x0000000000009c24`

```text
registers_0x28:4 = COPY(registers_0xe0:8)
```

#### Source address `0x0000000000009c25`

```text
CALL(program_0xa600:8)
```

#### Source address `0x0000000000009c26`

```text
registers_0x80:8 = COPY(registers_0x8:8)
```

#### Source address `0x0000000000009c27`

```text
registers_0x88:8 = INT_ADD(registers_0x80:8, 0x20:8)
```

#### Source address `0x0000000000009c28`

```text
registers_0x90:8 = LOAD<data>(registers_0x88:8)
```

#### Source address `0x0000000000009c29`

```text
registers_0x88:8 = INT_ADD(registers_0x80:8, 0x28:8)
```

#### Source address `0x0000000000009c2a`

```text
registers_0x98:8 = LOAD<data>(registers_0x88:8)
```

#### Source address `0x0000000000009c2b`

```text
registers_0x88:8 = INT_ADD(registers_0x80:8, 0x10:8)
```

#### Source address `0x0000000000009c2c`

```text
registers_0xa8:4 = LOAD<data>(registers_0x88:8)
```

#### Source address `0x0000000000009c2d`

```text
registers_0xa0:1 = INT_EQUAL(registers_0xa8:4, 0xff:4)
```

#### Source address `0x0000000000009c2e`

```text
CBRANCH(loc_0x9c3d, registers_0xa0:1)
```

#### Source address `0x0000000000009c2f`

```text
registers_0xb0:8 = LOAD<data>(registers_0x80:8)
```

#### Source address `0x0000000000009c30`

```text
registers_0x88:8 = INT_ADD(registers_0x80:8, 0x8:8)
```

#### Source address `0x0000000000009c31`

```text
registers_0xb8:8 = LOAD<data>(registers_0x88:8)
```

#### Source address `0x0000000000009c32`

```text
registers_0x88:8 = INT_ADD(registers_0x80:8, 0x14:8)
```

#### Source address `0x0000000000009c33`

```text
registers_0xc0:1 = LOAD<data>(registers_0x88:8)
```

#### Source address `0x0000000000009c34`

```text
registers_0xc8:8 = INT_SEXT(registers_0xc0:1)
```

#### Source address `0x0000000000009c35`

```text
registers_0xd0:8 = LOAD<data>(registers_0x90:8)
```

#### Source address `0x0000000000009c36`

```text
registers_0xd8:8 = INT_XOR(registers_0x98:8, registers_0xd0:8)
```

#### Source address `0x0000000000009c37`

```text
registers_0xd8:8 = INT_XOR(registers_0xd8:8, registers_0xb0:8)
```

#### Source address `0x0000000000009c38`

```text
registers_0xd8:8 = INT_XOR(registers_0xd8:8, registers_0xb8:8)
```

#### Source address `0x0000000000009c39`

```text
registers_0xd8:8 = INT_XOR(registers_0xd8:8, registers_0xc8:8)
```

#### Source address `0x0000000000009c3a`

```text
registers_0x8:8 = INT_ADD(registers_0x8:8, 0x30:8)
```

#### Source address `0x0000000000009c3b`

```text
registers_0x0:8 = COPY(registers_0xd8:8)
```

#### Source address `0x0000000000009c3c`

```text
RETURN(0x0:8)
```

#### Source address `0x0000000000009c3d`

```text
CALL(program_0xa700:8)
```

#### Source address `0x0000000000009c3e`

```text
STORE<data>(forbidden_sink:8, 0x1:1)
```

#### Source address `0x0000000000009c3f`

```text
RETURN(0x0:8)
```

</details>

## Decompiled C

```c
struct FactoryRecord { uint64_t lo; uint64_t hi; uint32_t status; int8_t tag; };

uint64_t generic_lowpcode_cc joined_return(FactoryRecord * input,int8_t tag,uint8_t choose)

{
  BADSPACEBASE *in_SP;
  FactoryRecord *pFVar1;
  FactoryRecord *pFVar2;
  FactoryRecord FStack_30;
  int8_t iStack_18;
  FactoryRecord * pFStack_10;
  uint64_t uStack_8;

  pFVar2 = &FStack_30;
  pFVar1 = &FStack_30;
  uStack_8 = input->lo;
  iStack_18 = tag;
  pFStack_10 = input;
  if (choose == 0) {
    make_zero(&FStack_30,input,uStack_8,(int32)(int8)tag);
    pFVar2 = pFVar1;
  }
  else {
    make_one(&FStack_30,input,uStack_8,(int32)(int8)tag);
  }
  if ((int4)*(uint8 *)((int8)pFVar2 + 0x10) == 0xff) {
                    /* WARNING: Subroutine does not return */
    fatal();
  }
  return *(uint8 *)((int8)pFVar2 + 0x28) ^ **(uint8 **)((int8)pFVar2 + 0x20) ^ pFVar2->lo ^
         *(uint8 *)((int8)pFVar2 + 8) ^ (int8)*(char *)((int8)pFVar2 + 0x14);
}
```

## High P-Code SSA graph

Operation nodes include sequence, opcode, source address, and block; varnode nodes include storage, width, and high-variable name. Edges show input slots and phi predecessor routing.

<details>
<summary>Show Mermaid SSA graph</summary>

```mermaid
flowchart LR
  vn_17["v17 · registers:0x98 · 8 bytes · uStack_8"]
  vn_18["v18 · const:native_object_1 · 8 bytes"]
  vn_26["v26 · registers:0xa0 · 1 bytes"]
  vn_28["v28 · 0x0 · 1 bytes"]
  vn_29["v29 · program:0x9c19 · 1 bytes"]
  vn_57["v57 · registers:0xe0 · 8 bytes"]
  vn_62["v62 · fspec:native_object_2 · 8 bytes"]
  vn_63["v63 · program:0x9c26 · 1 bytes"]
  vn_66["v66 · registers:0x88 · 8 bytes"]
  vn_69["v69 · registers:0x90 · 8 bytes"]
  vn_70["v70 · const:native_object_1 · 8 bytes"]
  vn_72["v72 · registers:0x88 · 8 bytes"]
  vn_75["v75 · registers:0x98 · 8 bytes"]
  vn_76["v76 · const:native_object_1 · 8 bytes"]
  vn_78["v78 · registers:0x88 · 8 bytes"]
  vn_81["v81 · registers:0xa8 · 4 bytes"]
  vn_82["v82 · const:native_object_1 · 8 bytes"]
  vn_84["v84 · registers:0xa0 · 1 bytes"]
  vn_86["v86 · 0xff · 4 bytes"]
  vn_87["v87 · program:0x9c3d · 1 bytes"]
  vn_89["v89 · registers:0xb0 · 8 bytes"]
  vn_90["v90 · const:native_object_1 · 8 bytes"]
  vn_92["v92 · registers:0x88 · 8 bytes"]
  vn_95["v95 · registers:0xb8 · 8 bytes"]
  vn_96["v96 · const:native_object_1 · 8 bytes"]
  vn_98["v98 · registers:0x88 · 8 bytes"]
  vn_100["v100 · 0x14 · 8 bytes"]
  vn_101["v101 · registers:0xc0 · 1 bytes"]
  vn_102["v102 · const:native_object_1 · 8 bytes"]
  vn_104["v104 · registers:0xc8 · 8 bytes"]
  vn_106["v106 · registers:0xd0 · 8 bytes"]
  vn_107["v107 · const:native_object_1 · 8 bytes"]
  vn_109["v109 · registers:0xd8 · 8 bytes"]
  vn_112["v112 · registers:0xd8 · 8 bytes"]
  vn_115["v115 · registers:0xd8 · 8 bytes"]
  vn_118["v118 · registers:0xd8 · 8 bytes"]
  vn_124["v124 · registers:0x0 · 8 bytes"]
  vn_126["v126 · 0x0 · 8 bytes"]
  vn_128["v128 · fspec:native_object_3 · 8 bytes"]
  vn_129["v129 · 0x1 · 4 bytes"]
  vn_156["v156 · registers:0xe0 · 8 bytes"]
  vn_161["v161 · fspec:native_object_4 · 8 bytes"]
  vn_163["v163 · registers:0x10 · 8 bytes · input"]
  vn_164["v164 · registers:0x18 · 1 bytes · tag"]
  vn_165["v165 · registers:0x20 · 1 bytes · choose"]
  vn_187["v187 · registers:0x8 · 8 bytes · pFVar2"]
  vn_188["v188 · iop:native_object_5 · 8 bytes"]
  vn_190["v190 · registers:0x8 · 8 bytes · pFVar1"]
  vn_191["v191 · iop:native_object_6 · 8 bytes"]
  vn_195["v195 · registers:0x8 · 8 bytes · pFVar2"]
  vn_422["v422 · registers:0x8 · 8 bytes · in_SP"]
  vn_455["v455 · stack:0xffffffffffffffe8 · 1 bytes · iStack_18"]
  vn_456["v456 · iop:native_object_5 · 8 bytes"]
  vn_458["v458 · stack:0xffffffffffffffe8 · 1 bytes · iStack_18"]
  vn_459["v459 · iop:native_object_6 · 8 bytes"]
  vn_461["v461 · stack:0xffffffffffffffe8 · 1 bytes · iStack_18"]
  vn_462["v462 · iop:native_object_7 · 8 bytes"]
  vn_475["v475 · stack:0xffffffffffffffe8 · 1 bytes · iStack_18"]
  vn_479["v479 · stack:0xfffffffffffffff0 · 8 bytes · pFStack_10"]
  vn_480["v480 · iop:native_object_5 · 8 bytes"]
  vn_482["v482 · stack:0xfffffffffffffff0 · 8 bytes · pFStack_10"]
  vn_483["v483 · iop:native_object_6 · 8 bytes"]
  vn_485["v485 · stack:0xfffffffffffffff0 · 8 bytes · pFStack_10"]
  vn_486["v486 · iop:native_object_7 · 8 bytes"]
  vn_499["v499 · stack:0xfffffffffffffff0 · 8 bytes · pFStack_10"]
  vn_503["v503 · stack:0xfffffffffffffff8 · 8 bytes · uStack_8"]
  vn_504["v504 · iop:native_object_5 · 8 bytes"]
  vn_506["v506 · stack:0xfffffffffffffff8 · 8 bytes · uStack_8"]
  vn_507["v507 · iop:native_object_6 · 8 bytes"]
  vn_509["v509 · stack:0xfffffffffffffff8 · 8 bytes · uStack_8"]
  vn_510["v510 · iop:native_object_7 · 8 bytes"]
  vn_523["v523 · stack:0xfffffffffffffff8 · 8 bytes · uStack_8"]
  vn_526["v526 · registers:0x8 · 8 bytes · pFVar2"]
  vn_528["v528 · registers:0x8 · 8 bytes · pFVar1"]
  vn_530["v530 · registers:0x8 · 8 bytes"]
  vn_532["v532 · registers:0x8 · 8 bytes"]
  vn_534["v534 · 0xffffffffffffffd0 · 8 bytes"]
  vn_536["v536 · 0xffffffffffffffd0 · 8 bytes"]
  vn_538["v538 · 0xffffffffffffffd0 · 8 bytes"]
  vn_540["v540 · 0xffffffffffffffd0 · 8 bytes"]
  vn_542["v542 · 0x0 · 8 bytes"]
  vn_543["v543 · unique_1 · 8 bytes"]
  vn_544["v544 · 0x4 · 8 bytes"]
  vn_545["v545 · 0x8 · 8 bytes"]
  vn_547["v547 · 0x5 · 8 bytes"]
  vn_548["v548 · 0x8 · 8 bytes"]
  vn_550["v550 · 0x2 · 8 bytes"]
  vn_551["v551 · 0x8 · 8 bytes"]
  vn_553["v553 · 0x1 · 8 bytes"]
  vn_554["v554 · 0x8 · 8 bytes"]
  vn_556["v556 · unique_2 · 8 bytes"]
  vn_557["v557 · 0x0 · 4 bytes"]
  vn_558["v558 · unique_3 · 8 bytes · pFVar2"]
  vn_563["v563 · unique_4 · 1 bytes · iStack_18"]
  vn_564["v564 · unique_5 · 8 bytes · pFStack_10"]
  vn_565["v565 · unique_6 · 8 bytes"]
  vn_566["v566 · unique_7 · 8 bytes"]
  vn_567["v567 · 0x20 · 8 bytes"]
  vn_568["v568 · unique_8 · 8 bytes"]
  vn_569["v569 · unique_9 · 8 bytes"]
  vn_570["v570 · 0x28 · 8 bytes"]
  vn_571["v571 · unique_10 · 8 bytes"]
  vn_572["v572 · unique_11 · 8 bytes"]
  vn_573["v573 · 0x10 · 8 bytes"]
  vn_574["v574 · unique_12 · 8 bytes"]
  vn_575["v575 · unique_13 · 8 bytes"]
  vn_576["v576 · unique_14 · 8 bytes"]
  vn_577["v577 · 0x0 · 4 bytes"]
  vn_578["v578 · 0x8 · 8 bytes"]
  vn_579["v579 · unique_15 · 8 bytes"]
  vn_580["v580 · unique_16 · 8 bytes"]
  vn_581["v581 · unique_17 · 8 bytes"]
  vn_582["v582 · unique_18 · 8 bytes"]
  op_6{"op 6 · load · 0x0000000000009c06 · block 0"}
  vn_18 -->|"in 0"| op_6
  vn_543 -->|"in 1"| op_6
  op_6 -->|out| vn_17
  op_9{"op 9 · == · 0x0000000000009c09 · block 0"}
  vn_165 -->|"in 0"| op_9
  vn_28 -->|"in 1"| op_9
  op_9 -->|out| vn_26
  op_10{"op 10 · goto · 0x0000000000009c0a · block 0"}
  vn_29 -->|"in 0"| op_10
  vn_26 -->|"in 1"| op_10
  op_21{"op 21 · SEXT · 0x0000000000009c15 · block 2"}
  vn_164 -->|"in 0"| op_21
  op_21 -->|out| vn_57
  op_23{"op 23 · call · 0x0000000000009c17 · calls make_zero · block 2"}
  vn_62 -->|"in 0"| op_23
  vn_530 -->|"in 1"| op_23
  vn_163 -->|"in 2"| op_23
  vn_17 -->|"in 3"| op_23
  vn_566 -->|"in 4"| op_23
  op_24{"op 24 · goto · 0x0000000000009c18 · block 2"}
  vn_63 -->|"in 0"| op_24
  op_27{"op 27 · load · 0x0000000000009c28 · block 3"}
  vn_70 -->|"in 0"| op_27
  vn_66 -->|"in 1"| op_27
  op_27 -->|out| vn_69
  op_29{"op 29 · load · 0x0000000000009c2a · block 3"}
  vn_76 -->|"in 0"| op_29
  vn_72 -->|"in 1"| op_29
  op_29 -->|out| vn_75
  op_31{"op 31 · load · 0x0000000000009c2c · block 3"}
  vn_82 -->|"in 0"| op_31
  vn_78 -->|"in 1"| op_31
  op_31 -->|out| vn_556
  op_32{"op 32 · == · 0x0000000000009c2d · block 3"}
  vn_81 -->|"in 0"| op_32
  vn_86 -->|"in 1"| op_32
  op_32 -->|out| vn_84
  op_33{"op 33 · goto · 0x0000000000009c2e · block 3"}
  vn_87 -->|"in 0"| op_33
  vn_84 -->|"in 1"| op_33
  op_34{"op 34 · load · 0x0000000000009c2f · block 5"}
  vn_90 -->|"in 0"| op_34
  vn_576 -->|"in 1"| op_34
  op_34 -->|out| vn_89
  op_36{"op 36 · load · 0x0000000000009c31 · block 5"}
  vn_96 -->|"in 0"| op_36
  vn_92 -->|"in 1"| op_36
  op_36 -->|out| vn_95
  op_37{"op 37 · + · 0x0000000000009c32 · block 5"}
  vn_581 -->|"in 0"| op_37
  vn_100 -->|"in 1"| op_37
  op_37 -->|out| vn_582
  op_38{"op 38 · load · 0x0000000000009c33 · block 5"}
  vn_102 -->|"in 0"| op_38
  vn_98 -->|"in 1"| op_38
  op_38 -->|out| vn_101
  op_39{"op 39 · SEXT · 0x0000000000009c34 · block 5"}
  vn_101 -->|"in 0"| op_39
  op_39 -->|out| vn_104
  op_40{"op 40 · load · 0x0000000000009c35 · block 5"}
  vn_107 -->|"in 0"| op_40
  vn_69 -->|"in 1"| op_40
  op_40 -->|out| vn_106
  op_41{"op 41 · ^ · 0x0000000000009c36 · block 5"}
  vn_75 -->|"in 0"| op_41
  vn_106 -->|"in 1"| op_41
  op_41 -->|out| vn_109
  op_42{"op 42 · ^ · 0x0000000000009c37 · block 5"}
  vn_109 -->|"in 0"| op_42
  vn_89 -->|"in 1"| op_42
  op_42 -->|out| vn_112
  op_43{"op 43 · ^ · 0x0000000000009c38 · block 5"}
  vn_112 -->|"in 0"| op_43
  vn_95 -->|"in 1"| op_43
  op_43 -->|out| vn_115
  op_44{"op 44 · ^ · 0x0000000000009c39 · block 5"}
  vn_115 -->|"in 0"| op_44
  vn_104 -->|"in 1"| op_44
  op_44 -->|out| vn_118
  op_46{"op 46 · copy · 0x0000000000009c3b · block 5"}
  vn_118 -->|"in 0"| op_46
  op_46 -->|out| vn_124
  op_47{"op 47 · return · 0x0000000000009c3c · block 5"}
  vn_126 -->|"in 0"| op_47
  vn_124 -->|"in 1"| op_47
  op_48{"op 48 · call · 0x0000000000009c3d · calls fatal · block 4"}
  vn_128 -->|"in 0"| op_48
  op_49{"op 49 · return · 0x0000000000009c3d · block 4"}
  vn_129 -->|"in 0"| op_49
  op_60{"op 60 · SEXT · 0x0000000000009c23 · block 1"}
  vn_164 -->|"in 0"| op_60
  op_60 -->|out| vn_156
  op_62{"op 62 · call · 0x0000000000009c25 · calls make_one · block 1"}
  vn_161 -->|"in 0"| op_62
  vn_532 -->|"in 1"| op_62
  vn_163 -->|"in 2"| op_62
  vn_17 -->|"in 3"| op_62
  vn_565 -->|"in 4"| op_62
  op_67{"op 67 · [] · 0x0000000000009c25 · block 1"}
  vn_526 -->|"in 0"| op_67
  vn_188 -->|"in 1"| op_67
  op_67 -->|out| vn_187
  op_68{"op 68 · [] · 0x0000000000009c17 · block 2"}
  vn_528 -->|"in 0"| op_68
  vn_191 -->|"in 1"| op_68
  op_68 -->|out| vn_190
  op_70{"op 70 · MULTIEQUAL · 0x0000000000009c26 · block 3"}
  vn_558 -->|"in 0 from block 2 / out 0 / in 0"| op_70
  vn_187 -->|"in 1 from block 1 / out 0 / in 1"| op_70
  op_70 -->|out| vn_195
  op_148{"op 148 · [] · 0x0000000000009c25 · block 1"}
  vn_563 -->|"in 0"| op_148
  vn_456 -->|"in 1"| op_148
  op_148 -->|out| vn_455
  op_149{"op 149 · [] · 0x0000000000009c17 · block 2"}
  vn_563 -->|"in 0"| op_149
  vn_459 -->|"in 1"| op_149
  op_149 -->|out| vn_458
  op_150{"op 150 · [] · 0x0000000000009c3d · block 4"}
  vn_475 -->|"in 0"| op_150
  vn_462 -->|"in 1"| op_150
  op_150 -->|out| vn_461
  op_157{"op 157 · MULTIEQUAL · 0x0000000000009c26 · block 3"}
  vn_458 -->|"in 0 from block 2 / out 0 / in 0"| op_157
  vn_455 -->|"in 1 from block 1 / out 0 / in 1"| op_157
  op_157 -->|out| vn_475
  op_158{"op 158 · [] · 0x0000000000009c25 · block 1"}
  vn_564 -->|"in 0"| op_158
  vn_480 -->|"in 1"| op_158
  op_158 -->|out| vn_479
  op_159{"op 159 · [] · 0x0000000000009c17 · block 2"}
  vn_564 -->|"in 0"| op_159
  vn_483 -->|"in 1"| op_159
  op_159 -->|out| vn_482
  op_160{"op 160 · [] · 0x0000000000009c3d · block 4"}
  vn_499 -->|"in 0"| op_160
  vn_486 -->|"in 1"| op_160
  op_160 -->|out| vn_485
  op_167{"op 167 · MULTIEQUAL · 0x0000000000009c26 · block 3"}
  vn_482 -->|"in 0 from block 2 / out 0 / in 0"| op_167
  vn_479 -->|"in 1 from block 1 / out 0 / in 1"| op_167
  op_167 -->|out| vn_499
  op_168{"op 168 · [] · 0x0000000000009c25 · block 1"}
  vn_17 -->|"in 0"| op_168
  vn_504 -->|"in 1"| op_168
  op_168 -->|out| vn_503
  op_169{"op 169 · [] · 0x0000000000009c17 · block 2"}
  vn_17 -->|"in 0"| op_169
  vn_507 -->|"in 1"| op_169
  op_169 -->|out| vn_506
  op_170{"op 170 · [] · 0x0000000000009c3d · block 4"}
  vn_523 -->|"in 0"| op_170
  vn_510 -->|"in 1"| op_170
  op_170 -->|out| vn_509
  op_177{"op 177 · MULTIEQUAL · 0x0000000000009c26 · block 3"}
  vn_506 -->|"in 0 from block 2 / out 0 / in 0"| op_177
  vn_503 -->|"in 1 from block 1 / out 0 / in 1"| op_177
  op_177 -->|out| vn_523
  op_182{"op 182 · -&gt; · 0x0000000000009c00 · block 0"}
  vn_422 -->|"in 0"| op_182
  vn_534 -->|"in 1"| op_182
  op_182 -->|out| vn_526
  op_183{"op 183 · -&gt; · 0x0000000000009c00 · block 0"}
  vn_422 -->|"in 0"| op_183
  vn_536 -->|"in 1"| op_183
  op_183 -->|out| vn_528
  op_184{"op 184 · -&gt; · 0x0000000000009c00 · block 0"}
  vn_422 -->|"in 0"| op_184
  vn_538 -->|"in 1"| op_184
  op_184 -->|out| vn_530
  op_185{"op 185 · -&gt; · 0x0000000000009c00 · block 0"}
  vn_422 -->|"in 0"| op_185
  vn_540 -->|"in 1"| op_185
  op_185 -->|out| vn_532
  op_186{"op 186 · -&gt; · 0x0000000000009c06 · block 0"}
  vn_163 -->|"in 0"| op_186
  vn_542 -->|"in 1"| op_186
  op_186 -->|out| vn_543
  op_187{"op 187 · + · 0x0000000000009c27 · block 3"}
  vn_568 -->|"in 0"| op_187
  vn_567 -->|"in 1"| op_187
  op_187 -->|out| vn_569
  op_188{"op 188 · + · 0x0000000000009c29 · block 3"}
  vn_571 -->|"in 0"| op_188
  vn_570 -->|"in 1"| op_188
  op_188 -->|out| vn_572
  op_189{"op 189 · + · 0x0000000000009c2b · block 3"}
  vn_574 -->|"in 0"| op_189
  vn_573 -->|"in 1"| op_189
  op_189 -->|out| vn_575
  op_190{"op 190 · + · 0x0000000000009c30 · block 5"}
  vn_579 -->|"in 0"| op_190
  vn_578 -->|"in 1"| op_190
  op_190 -->|out| vn_580
  op_191{"op 191 · SUB · 0x0000000000009c2c · block 3"}
  vn_556 -->|"in 0"| op_191
  vn_557 -->|"in 1"| op_191
  op_191 -->|out| vn_81
  op_192{"op 192 · copy · 0x0000000000009c18 · block 2"}
  vn_190 -->|"in 0"| op_192
  op_192 -->|out| vn_558
  op_197{"op 197 · copy · 0x0000000000009c0a · block 0"}
  vn_164 -->|"in 0"| op_197
  op_197 -->|out| vn_563
  op_198{"op 198 · copy · 0x0000000000009c0a · block 0"}
  vn_163 -->|"in 0"| op_198
  op_198 -->|out| vn_564
  op_199{"op 199 · (cast) · 0x0000000000009c25 · block 1"}
  vn_156 -->|"in 0"| op_199
  op_199 -->|out| vn_565
  op_200{"op 200 · (cast) · 0x0000000000009c17 · block 2"}
  vn_57 -->|"in 0"| op_200
  op_200 -->|out| vn_566
  op_201{"op 201 · (cast) · 0x0000000000009c27 · block 3"}
  vn_195 -->|"in 0"| op_201
  op_201 -->|out| vn_568
  op_202{"op 202 · (cast) · 0x0000000000009c27 · block 3"}
  vn_569 -->|"in 0"| op_202
  op_202 -->|out| vn_66
  op_203{"op 203 · (cast) · 0x0000000000009c29 · block 3"}
  vn_195 -->|"in 0"| op_203
  op_203 -->|out| vn_571
  op_204{"op 204 · (cast) · 0x0000000000009c29 · block 3"}
  vn_572 -->|"in 0"| op_204
  op_204 -->|out| vn_72
  op_205{"op 205 · (cast) · 0x0000000000009c2b · block 3"}
  vn_195 -->|"in 0"| op_205
  op_205 -->|out| vn_574
  op_206{"op 206 · (cast) · 0x0000000000009c2b · block 3"}
  vn_575 -->|"in 0"| op_206
  op_206 -->|out| vn_78
  op_207{"op 207 · -&gt; · 0x0000000000009c2f · block 5"}
  vn_195 -->|"in 0"| op_207
  vn_577 -->|"in 1"| op_207
  op_207 -->|out| vn_576
  op_208{"op 208 · (cast) · 0x0000000000009c30 · block 5"}
  vn_195 -->|"in 0"| op_208
  op_208 -->|out| vn_579
  op_209{"op 209 · (cast) · 0x0000000000009c30 · block 5"}
  vn_580 -->|"in 0"| op_209
  op_209 -->|out| vn_92
  op_210{"op 210 · (cast) · 0x0000000000009c32 · block 5"}
  vn_195 -->|"in 0"| op_210
  op_210 -->|out| vn_581
  op_211{"op 211 · (cast) · 0x0000000000009c32 · block 5"}
  vn_582 -->|"in 0"| op_211
  op_211 -->|out| vn_98
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_17 varnode
  class vn_18 varnode
  class vn_26 varnode
  class vn_28 varnode
  class vn_29 varnode
  class vn_57 varnode
  class vn_62 varnode
  class vn_63 varnode
  class vn_66 varnode
  class vn_69 varnode
  class vn_70 varnode
  class vn_72 varnode
  class vn_75 varnode
  class vn_76 varnode
  class vn_78 varnode
  class vn_81 varnode
  class vn_82 varnode
  class vn_84 varnode
  class vn_86 varnode
  class vn_87 varnode
  class vn_89 varnode
  class vn_90 varnode
  class vn_92 varnode
  class vn_95 varnode
  class vn_96 varnode
  class vn_98 varnode
  class vn_100 varnode
  class vn_101 varnode
  class vn_102 varnode
  class vn_104 varnode
  class vn_106 varnode
  class vn_107 varnode
  class vn_109 varnode
  class vn_112 varnode
  class vn_115 varnode
  class vn_118 varnode
  class vn_124 varnode
  class vn_126 varnode
  class vn_128 varnode
  class vn_129 varnode
  class vn_156 varnode
  class vn_161 varnode
  class vn_163 varnode
  class vn_164 varnode
  class vn_165 varnode
  class vn_187 varnode
  class vn_188 varnode
  class vn_190 varnode
  class vn_191 varnode
  class vn_195 varnode
  class vn_422 varnode
  class vn_455 varnode
  class vn_456 varnode
  class vn_458 varnode
  class vn_459 varnode
  class vn_461 varnode
  class vn_462 varnode
  class vn_475 varnode
  class vn_479 varnode
  class vn_480 varnode
  class vn_482 varnode
  class vn_483 varnode
  class vn_485 varnode
  class vn_486 varnode
  class vn_499 varnode
  class vn_503 varnode
  class vn_504 varnode
  class vn_506 varnode
  class vn_507 varnode
  class vn_509 varnode
  class vn_510 varnode
  class vn_523 varnode
  class vn_526 varnode
  class vn_528 varnode
  class vn_530 varnode
  class vn_532 varnode
  class vn_534 varnode
  class vn_536 varnode
  class vn_538 varnode
  class vn_540 varnode
  class vn_542 varnode
  class vn_543 varnode
  class vn_544 varnode
  class vn_545 varnode
  class vn_547 varnode
  class vn_548 varnode
  class vn_550 varnode
  class vn_551 varnode
  class vn_553 varnode
  class vn_554 varnode
  class vn_556 varnode
  class vn_557 varnode
  class vn_558 varnode
  class vn_563 varnode
  class vn_564 varnode
  class vn_565 varnode
  class vn_566 varnode
  class vn_567 varnode
  class vn_568 varnode
  class vn_569 varnode
  class vn_570 varnode
  class vn_571 varnode
  class vn_572 varnode
  class vn_573 varnode
  class vn_574 varnode
  class vn_575 varnode
  class vn_576 varnode
  class vn_577 varnode
  class vn_578 varnode
  class vn_579 varnode
  class vn_580 varnode
  class vn_581 varnode
  class vn_582 varnode
  class op_6 operation
  class op_9 operation
  class op_10 operation
  class op_21 operation
  class op_23 operation
  class op_24 operation
  class op_27 operation
  class op_29 operation
  class op_31 operation
  class op_32 operation
  class op_33 operation
  class op_34 operation
  class op_36 operation
  class op_37 operation
  class op_38 operation
  class op_39 operation
  class op_40 operation
  class op_41 operation
  class op_42 operation
  class op_43 operation
  class op_44 operation
  class op_46 operation
  class op_47 operation
  class op_48 operation
  class op_49 operation
  class op_60 operation
  class op_62 operation
  class op_67 operation
  class op_68 operation
  class op_70 operation
  class op_148 operation
  class op_149 operation
  class op_150 operation
  class op_157 operation
  class op_158 operation
  class op_159 operation
  class op_160 operation
  class op_167 operation
  class op_168 operation
  class op_169 operation
  class op_170 operation
  class op_177 operation
  class op_182 operation
  class op_183 operation
  class op_184 operation
  class op_185 operation
  class op_186 operation
  class op_187 operation
  class op_188 operation
  class op_189 operation
  class op_190 operation
  class op_191 operation
  class op_192 operation
  class op_197 operation
  class op_198 operation
  class op_199 operation
  class op_200 operation
  class op_201 operation
  class op_202 operation
  class op_203 operation
  class op_204 operation
  class op_205 operation
  class op_206 operation
  class op_207 operation
  class op_208 operation
  class op_209 operation
  class op_210 operation
  class op_211 operation
```

</details>

## Raw clang markup

<details>
<summary>Show original XML markup</summary>

_No raw Clang markup was returned._

</details>

---
