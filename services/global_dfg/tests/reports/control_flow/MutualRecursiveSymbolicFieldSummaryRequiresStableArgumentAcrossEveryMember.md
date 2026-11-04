# Global DFG Integration Report: MutualRecursiveSymbolicFieldSummaryRequiresStableArgumentAcrossEveryMember

Two disjoint two-function recursive cycles update a four-byte field at object+8 and write an eight-byte region at object+0x10 as two adjacent four-byte STOREs. The solver must prove unrelated ranges disjoint without confusing their shared pointer base, and must compose the two exact source fragments for an eight-byte query without inventing a scalar copy. The low fragment is constant and the high fragment is a pre-call computed SSA value, which is grounded only if its pure dependency chain is proven. Each caller seeds that exact field with 0x77. An additional eight-byte query at object+4 overlaps only half of the field write and must remain partial. In the positive cycle, both members use the exact same ABI profile: RDI is an integer/pointer argument and is preserved across the recursive CALL. Each function computes the high fragment as low32(RDX)+1 before branching, has an RDX == 0 base exit, and writes a distinct constant after its recursive call. The negative cycle rewrites RDI from RDX in one member. The analyzer may summarize the positive symbolic field route, but must reject object-identity propagation through the changed member and retain an explicit Unknown frontier for unbounded recursion.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["mutual_symbolic_memory_A<br/>ram:0x13ba0"])
CALL_F1(["mutual_symbolic_memory_B<br/>ram:0x13c20"])
CALL_F2(["mutual_symbolic_memory_changed_A<br/>ram:0x13ca0"])
CALL_F3(["mutual_symbolic_memory_changed_B<br/>ram:0x13d20"])
CALL_F4(["mutual_symbolic_memory_caller<br/>ram:0x13da0"])
CALL_F5(["mutual_symbolic_memory_changed_caller<br/>ram:0x13e20"])
CALL_F0 -->|O5 at ram:0x13ba4 / direct| CALL_F1
CALL_F1 -->|O5 at ram:0x13c24 / direct| CALL_F0
CALL_F2 -->|O5 at ram:0x13ca4 / direct| CALL_F3
CALL_F3 -->|O6 at ram:0x13d25 / direct| CALL_F2
CALL_F4 -->|O3 at ram:0x13da2 / direct| CALL_F1
CALL_F5 -->|O3 at ram:0x13e22 / direct| CALL_F3
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
class CALL_F3 reportFunction;
class CALL_F4 reportFunction;
class CALL_F5 reportFunction;
```

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| mutual_symbolic_memory_A | none | no | none |
| mutual_symbolic_memory_B | none | no | none |
| mutual_symbolic_memory_changed_A | none | no | none |
| mutual_symbolic_memory_changed_B | none | no | none |
| mutual_symbolic_memory_caller | none | no | none |
| mutual_symbolic_memory_changed_caller | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| mutual_symbolic_memory_A | function override | `test-x64-rdi-preserved-recursive-object.v1` | #0 integer/pointer: stable object pointer (register offset 0x38, 8 bytes)<br/>#0 scalar float: unnamed register slice (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: base-case selector (register offset 0x10, 8 bytes)<br/>#1 scalar float: unnamed register slice (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: unnamed register slice (register offset 0x40, 8 bytes)<br/>#2 scalar float: unnamed register slice (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: unnamed register slice (register offset 0x48, 8 bytes)<br/>#3 scalar float: unnamed register slice (register offset 0x118, 8 bytes) | integer/pointer: unnamed register slice (register offset 0x0, 8 bytes)<br/>scalar float: unnamed register slice (register offset 0x100, 8 bytes)<br/>vector: unnamed register slice (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | unnamed register slice (register offset 0x18, 8 bytes), unnamed register slice (register offset 0x20, 8 bytes), unnamed register slice (register offset 0x28, 8 bytes), unnamed register slice (register offset 0x30, 8 bytes), stable object pointer (register offset 0x38, 8 bytes), unnamed register slice (register offset 0x60, 8 bytes), unnamed register slice (register offset 0x68, 8 bytes), unnamed register slice (register offset 0x70, 8 bytes), unnamed register slice (register offset 0x78, 8 bytes), unnamed register slice (register offset 0x130, 16 bytes), unnamed register slice (register offset 0x138, 16 bytes), unnamed register slice (register offset 0x140, 16 bytes), unnamed register slice (register offset 0x148, 16 bytes), unnamed register slice (register offset 0x150, 16 bytes), unnamed register slice (register offset 0x158, 16 bytes), unnamed register slice (register offset 0x160, 16 bytes), unnamed register slice (register offset 0x168, 16 bytes), unnamed register slice (register offset 0x170, 16 bytes), unnamed register slice (register offset 0x178, 16 bytes) |
| mutual_symbolic_memory_B | function override | `test-x64-rdi-preserved-recursive-object.v1` | #0 integer/pointer: stable object pointer (register offset 0x38, 8 bytes)<br/>#0 scalar float: unnamed register slice (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: base-case selector (register offset 0x10, 8 bytes)<br/>#1 scalar float: unnamed register slice (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: unnamed register slice (register offset 0x40, 8 bytes)<br/>#2 scalar float: unnamed register slice (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: unnamed register slice (register offset 0x48, 8 bytes)<br/>#3 scalar float: unnamed register slice (register offset 0x118, 8 bytes) | integer/pointer: unnamed register slice (register offset 0x0, 8 bytes)<br/>scalar float: unnamed register slice (register offset 0x100, 8 bytes)<br/>vector: unnamed register slice (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | unnamed register slice (register offset 0x18, 8 bytes), unnamed register slice (register offset 0x20, 8 bytes), unnamed register slice (register offset 0x28, 8 bytes), unnamed register slice (register offset 0x30, 8 bytes), stable object pointer (register offset 0x38, 8 bytes), unnamed register slice (register offset 0x60, 8 bytes), unnamed register slice (register offset 0x68, 8 bytes), unnamed register slice (register offset 0x70, 8 bytes), unnamed register slice (register offset 0x78, 8 bytes), unnamed register slice (register offset 0x130, 16 bytes), unnamed register slice (register offset 0x138, 16 bytes), unnamed register slice (register offset 0x140, 16 bytes), unnamed register slice (register offset 0x148, 16 bytes), unnamed register slice (register offset 0x150, 16 bytes), unnamed register slice (register offset 0x158, 16 bytes), unnamed register slice (register offset 0x160, 16 bytes), unnamed register slice (register offset 0x168, 16 bytes), unnamed register slice (register offset 0x170, 16 bytes), unnamed register slice (register offset 0x178, 16 bytes) |
| mutual_symbolic_memory_changed_A | function override | `test-x64-rdi-preserved-recursive-object.v1` | #0 integer/pointer: object pointer (register offset 0x38, 8 bytes)<br/>#0 scalar float: unnamed register slice (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: alternate pointer (register offset 0x10, 8 bytes)<br/>#1 scalar float: unnamed register slice (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: unnamed register slice (register offset 0x40, 8 bytes)<br/>#2 scalar float: unnamed register slice (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: unnamed register slice (register offset 0x48, 8 bytes)<br/>#3 scalar float: unnamed register slice (register offset 0x118, 8 bytes) | integer/pointer: unnamed register slice (register offset 0x0, 8 bytes)<br/>scalar float: unnamed register slice (register offset 0x100, 8 bytes)<br/>vector: unnamed register slice (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | unnamed register slice (register offset 0x18, 8 bytes), unnamed register slice (register offset 0x20, 8 bytes), unnamed register slice (register offset 0x28, 8 bytes), unnamed register slice (register offset 0x30, 8 bytes), object pointer (register offset 0x38, 8 bytes), unnamed register slice (register offset 0x60, 8 bytes), unnamed register slice (register offset 0x68, 8 bytes), unnamed register slice (register offset 0x70, 8 bytes), unnamed register slice (register offset 0x78, 8 bytes), unnamed register slice (register offset 0x130, 16 bytes), unnamed register slice (register offset 0x138, 16 bytes), unnamed register slice (register offset 0x140, 16 bytes), unnamed register slice (register offset 0x148, 16 bytes), unnamed register slice (register offset 0x150, 16 bytes), unnamed register slice (register offset 0x158, 16 bytes), unnamed register slice (register offset 0x160, 16 bytes), unnamed register slice (register offset 0x168, 16 bytes), unnamed register slice (register offset 0x170, 16 bytes), unnamed register slice (register offset 0x178, 16 bytes) |
| mutual_symbolic_memory_changed_B | function override | `test-x64-rdi-preserved-recursive-object.v1` | #0 integer/pointer: reassigned object pointer (register offset 0x38, 8 bytes)<br/>#0 scalar float: unnamed register slice (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: alternate pointer (register offset 0x10, 8 bytes)<br/>#1 scalar float: unnamed register slice (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: unnamed register slice (register offset 0x40, 8 bytes)<br/>#2 scalar float: unnamed register slice (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: unnamed register slice (register offset 0x48, 8 bytes)<br/>#3 scalar float: unnamed register slice (register offset 0x118, 8 bytes) | integer/pointer: unnamed register slice (register offset 0x0, 8 bytes)<br/>scalar float: unnamed register slice (register offset 0x100, 8 bytes)<br/>vector: unnamed register slice (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | unnamed register slice (register offset 0x18, 8 bytes), unnamed register slice (register offset 0x20, 8 bytes), unnamed register slice (register offset 0x28, 8 bytes), unnamed register slice (register offset 0x30, 8 bytes), reassigned object pointer (register offset 0x38, 8 bytes), unnamed register slice (register offset 0x60, 8 bytes), unnamed register slice (register offset 0x68, 8 bytes), unnamed register slice (register offset 0x70, 8 bytes), unnamed register slice (register offset 0x78, 8 bytes), unnamed register slice (register offset 0x130, 16 bytes), unnamed register slice (register offset 0x138, 16 bytes), unnamed register slice (register offset 0x140, 16 bytes), unnamed register slice (register offset 0x148, 16 bytes), unnamed register slice (register offset 0x150, 16 bytes), unnamed register slice (register offset 0x158, 16 bytes), unnamed register slice (register offset 0x160, 16 bytes), unnamed register slice (register offset 0x168, 16 bytes), unnamed register slice (register offset 0x170, 16 bytes), unnamed register slice (register offset 0x178, 16 bytes) |
| mutual_symbolic_memory_caller | function override | `test-x64-rdi-preserved-recursive-object.v1` | #0 integer/pointer: caller object pointer (register offset 0x38, 8 bytes)<br/>#0 scalar float: unnamed register slice (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: forwarded selector (register offset 0x10, 8 bytes)<br/>#1 scalar float: unnamed register slice (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: unnamed register slice (register offset 0x40, 8 bytes)<br/>#2 scalar float: unnamed register slice (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: unnamed register slice (register offset 0x48, 8 bytes)<br/>#3 scalar float: unnamed register slice (register offset 0x118, 8 bytes) | integer/pointer: unnamed register slice (register offset 0x0, 8 bytes)<br/>scalar float: unnamed register slice (register offset 0x100, 8 bytes)<br/>vector: unnamed register slice (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | unnamed register slice (register offset 0x18, 8 bytes), unnamed register slice (register offset 0x20, 8 bytes), unnamed register slice (register offset 0x28, 8 bytes), unnamed register slice (register offset 0x30, 8 bytes), caller object pointer (register offset 0x38, 8 bytes), unnamed register slice (register offset 0x60, 8 bytes), unnamed register slice (register offset 0x68, 8 bytes), unnamed register slice (register offset 0x70, 8 bytes), unnamed register slice (register offset 0x78, 8 bytes), unnamed register slice (register offset 0x130, 16 bytes), unnamed register slice (register offset 0x138, 16 bytes), unnamed register slice (register offset 0x140, 16 bytes), unnamed register slice (register offset 0x148, 16 bytes), unnamed register slice (register offset 0x150, 16 bytes), unnamed register slice (register offset 0x158, 16 bytes), unnamed register slice (register offset 0x160, 16 bytes), unnamed register slice (register offset 0x168, 16 bytes), unnamed register slice (register offset 0x170, 16 bytes), unnamed register slice (register offset 0x178, 16 bytes) |
| mutual_symbolic_memory_changed_caller | function override | `test-x64-rdi-preserved-recursive-object.v1` | #0 integer/pointer: caller object pointer (register offset 0x38, 8 bytes)<br/>#0 scalar float: unnamed register slice (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: alternate pointer (register offset 0x10, 8 bytes)<br/>#1 scalar float: unnamed register slice (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: unnamed register slice (register offset 0x40, 8 bytes)<br/>#2 scalar float: unnamed register slice (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: unnamed register slice (register offset 0x48, 8 bytes)<br/>#3 scalar float: unnamed register slice (register offset 0x118, 8 bytes) | integer/pointer: unnamed register slice (register offset 0x0, 8 bytes)<br/>scalar float: unnamed register slice (register offset 0x100, 8 bytes)<br/>vector: unnamed register slice (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | unnamed register slice (register offset 0x18, 8 bytes), unnamed register slice (register offset 0x20, 8 bytes), unnamed register slice (register offset 0x28, 8 bytes), unnamed register slice (register offset 0x30, 8 bytes), caller object pointer (register offset 0x38, 8 bytes), unnamed register slice (register offset 0x60, 8 bytes), unnamed register slice (register offset 0x68, 8 bytes), unnamed register slice (register offset 0x70, 8 bytes), unnamed register slice (register offset 0x78, 8 bytes), unnamed register slice (register offset 0x130, 16 bytes), unnamed register slice (register offset 0x138, 16 bytes), unnamed register slice (register offset 0x140, 16 bytes), unnamed register slice (register offset 0x148, 16 bytes), unnamed register slice (register offset 0x150, 16 bytes), unnamed register slice (register offset 0x158, 16 bytes), unnamed register slice (register offset 0x160, 16 bytes), unnamed register slice (register offset 0x168, 16 bytes), unnamed register slice (register offset 0x170, 16 bytes), unnamed register slice (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| mutual_symbolic_memory_A | ram:0x13ba0 | 4 | 15 | 21 | 1 | 4 | yes |
| mutual_symbolic_memory_B | ram:0x13c20 | 4 | 15 | 21 | 1 | 4 | yes |
| mutual_symbolic_memory_changed_A | ram:0x13ca0 | 4 | 15 | 21 | 1 | 4 | yes |
| mutual_symbolic_memory_changed_B | ram:0x13d20 | 4 | 16 | 22 | 1 | 4 | yes |
| mutual_symbolic_memory_caller | ram:0x13da0 | 2 | 4 | 7 | 1 | 1 | yes |
| mutual_symbolic_memory_changed_caller | ram:0x13e20 | 2 | 4 | 7 | 1 | 1 | yes |

## Query observations

- The positive cycle proves one identical argument profile and unchanged entry pointer in both members. Two object+0 stores are proven disjoint from the queried object+8 range.
- An eight-byte query at object+0x10 returns one MAY memory_result with two ordered source fragments: [0,4) from 0x11223344 and [4,8) from the pre-call INT_ADD(SUBPIECE(RDX, 0), 1), each linked to its exact STORE.
- A wider query that overlaps only half of the object+8 write remains Unknown and incomplete instead of being presented as a full-width exact value.
- The result rooted at B retains the caller seed 0x77 and B's final 0xB2 STORE, while excluding A's overwritten 0xA1 value.
- The call-cycle frontier remains Unknown because the fixture provides no ranking proof that recursion returns.
- The negative cycle changes RDI from another formal; a symbolic register spelling and matching +8 address do not prove that it is the same object.
- Traversal 4 starts at B's computed object+0x14 source. Backward traversal follows INT_ADD then SUBPIECE to the RDX entry value; forward traversal reaches the exact four-byte STORE.
- The changed-pointer caller query remains incomplete (unknown_call_or_memory_history; 2 Unknown alternative(s)); its 0xe1 STORE is not independently enumerated as exact value evidence, never a must-write to the original object.
- At the local post-store point, a current-RDI query proves 0xE1, while the entry-RDI query remains Unknown; the two queries use distinct cache identities.
- Backward traversal reaches the caller's RDI entry through call-input and call-effect edges, then marks the recursive preserved-input frontier. Forward traversal reaches B's exact STORE and keeps an unknown-store-alias frontier.

## Function mutual_symbolic_memory_A

Entry: ram:0x13ba0; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void mutual_symbolic_A(Node *object, unsigned depth) {
    uint32_t computed_fragment = (uint32_t)depth + 1U;
    if (depth == 0) return;
    mutual_symbolic_B(object, depth);
    object->field_0x0 = 0x5c;
    object->field_0x8 = 0xA1;
    *(uint32_t *)((char *)object + 0x10) = 0x11223344;
    *(uint32_t *)((char *)object + 0x14) = computed_fragment;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x13ba0 | 0 | SUBPIECE | u_13bb8:4 | base-case selector, 0x0:4 |
| ram:0x13ba1 | 0 | INT_ADD | u_13bbc:4 | u_13bb8:4, 0x1:4 |
| ram:0x13ba2 | 0 | INT_EQUAL | u_13bc0:1 | base-case selector, 0x0:8 |
| ram:0x13ba3 | 0 | CBRANCH | — | 0x13bae:8, u_13bc0:1 |
| ram:0x13ba4 | 0 | CALL | — | 0x13c20:8 |
| ram:0x13ba5 | 0 | INT_ADD | u_13bc4:8 | stable object pointer, 0x0:8 |
| ram:0x13ba6 | 0 | STORE | — | 0x1:8, u_13bc4:8, 0x5c:4 |
| ram:0x13ba7 | 0 | INT_ADD | u_13bc8:8 | stable object pointer, 0x8:8 |
| ram:0x13ba8 | 0 | STORE | — | 0x1:8, u_13bc8:8, 0xa1:4 |
| ram:0x13ba9 | 0 | INT_ADD | u_13bd0:8 | stable object pointer, 0x10:8 |
| ram:0x13baa | 0 | STORE | — | 0x1:8, u_13bd0:8, 0x11223344:4 |
| ram:0x13bab | 0 | INT_ADD | u_13bd8:8 | stable object pointer, 0x14:8 |
| ram:0x13bac | 0 | STORE | — | 0x1:8, u_13bd8:8, u_13bbc:4 |
| ram:0x13bad | 0 | RETURN | — | 0x0:8 |
| ram:0x13bae | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x13ba0 … ram:0x13ba3\nops=4"]
F0_B2["B2\nram:0x13ba4 … ram:0x13ba4\nops=1"]
F0_B3["B3\nram:0x13ba5 … ram:0x13bad\nops=9"]
F0_B4["B4\nram:0x13bae … ram:0x13bae\nops=1"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 taken / in-slot 0| F0_B4
F0_B1 -->|e3 fallthrough / in-slot 0| F0_B2
F0_B2 -->|e4 unconditional / in-slot 0| F0_B3
class F0_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B4 | 0 | taken | base-case selector == 0x0:8 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | base-case selector != 0x0:8 | no |
| e4 | B2 | 0 | B3 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V1["V1 call effect\nstable object pointer"]
F0_V9["V9 local entry\nbase-case selector"]
class F0_V9 entryPoint;
F0_V10["V10 constant\n0x0:4\n0x0"]
class F0_V10 constantValue;
F0_V11["V11 constant\n0x1:4\n0x1"]
class F0_V11 constantValue;
F0_V12["V12 constant\n0x0:8\n0x0"]
class F0_V12 constantValue;
F0_V13["V13 constant\n0x13bae:8\n0x13bae"]
class F0_V13 constantValue;
F0_V14["V14 constant\n0x13c20:8\n0x13c20"]
class F0_V14 constantValue;
F0_V15["V15 constant\n0x1:8\n0x1"]
class F0_V15 constantValue;
F0_V16["V16 constant\n0x5c:4\n0x5c"]
class F0_V16 constantValue;
F0_V17["V17 constant\n0x8:8\n0x8"]
class F0_V17 constantValue;
F0_V18["V18 constant\n0xa1:4\n0xa1"]
class F0_V18 constantValue;
F0_V19["V19 constant\n0x10:8\n0x10"]
class F0_V19 constantValue;
F0_V20["V20 constant\n0x11223344:4\n0x11223344"]
class F0_V20 constantValue;
F0_V21["V21 constant\n0x14:8\n0x14"]
class F0_V21 constantValue;
F0_O1["O1 SUBPIECE\nB1"]
F0_O2["O2 INT_ADD\nB1"]
F0_O3["O3 INT_EQUAL\nB1"]
F0_O4["O4 CBRANCH\nB1"]
F0_O5["O5 CALL\nB2"]
F0_O6["O6 INT_ADD\nB3"]
F0_O7["O7 STORE\nB3"]
class F0_O7 loadStoreOperation;
F0_O8["O8 INT_ADD\nB3"]
F0_O9["O9 STORE\nB3"]
class F0_O9 loadStoreOperation;
F0_O10["O10 INT_ADD\nB3"]
F0_O11["O11 STORE\nB3"]
class F0_O11 loadStoreOperation;
F0_O12["O12 INT_ADD\nB3"]
F0_O13["O13 STORE\nB3"]
class F0_O13 loadStoreOperation;
F0_O14["O14 RETURN\nB3"]
F0_O15["O15 RETURN\nB4"]
F0_V9 -->|input 0| F0_O1
F0_V10 -->|input 1| F0_O1
F0_O1 -->|writes u_13bb8:4 / input 0| F0_O2
F0_V11 -->|input 1| F0_O2
F0_V9 -->|input 0| F0_O3
F0_V12 -->|input 1| F0_O3
F0_V13 -->|input 0| F0_O4
F0_O3 -->|writes u_13bc0:1 / input 1| F0_O4
F0_V14 -->|input 0| F0_O5
F0_V1 -->|input 0| F0_O6
F0_V12 -->|input 1| F0_O6
F0_V15 -->|input 0| F0_O7
F0_O6 -->|writes u_13bc4:8 / input 1| F0_O7
F0_V16 -->|input 2| F0_O7
F0_V1 -->|input 0| F0_O8
F0_V17 -->|input 1| F0_O8
F0_V15 -->|input 0| F0_O9
F0_O8 -->|writes u_13bc8:8 / input 1| F0_O9
F0_V18 -->|input 2| F0_O9
F0_V1 -->|input 0| F0_O10
F0_V19 -->|input 1| F0_O10
F0_V15 -->|input 0| F0_O11
F0_O10 -->|writes u_13bd0:8 / input 1| F0_O11
F0_V20 -->|input 2| F0_O11
F0_V1 -->|input 0| F0_O12
F0_V21 -->|input 1| F0_O12
F0_V15 -->|input 0| F0_O13
F0_O12 -->|writes u_13bd8:8 / input 1| F0_O13
F0_O2 -->|writes u_13bbc:4 / input 2| F0_O13
F0_V12 -->|input 0| F0_O14
F0_V12 -->|input 0| F0_O15
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x13ba0 + 0 | SUBPIECE | V9, V10 | V2 | true | exact under CFG |
| O2 | B1 | ram:0x13ba1 + 0 | INT_ADD | V2, V11 | V3 | true | exact under CFG |
| O3 | B1 | ram:0x13ba2 + 0 | INT_EQUAL | V9, V12 | V4 | true | exact under CFG |
| O4 | B1 | ram:0x13ba3 + 0 | CBRANCH | V13, V4 | — | true | exact under CFG |
| O5 | B2 | ram:0x13ba4 + 0 | CALL | V14 | — | (true && base-case selector != 0x0:8) | exact under CFG |
| O6 | B3 | ram:0x13ba5 + 0 | INT_ADD | V1, V12 | V5 | (true && base-case selector != 0x0:8) | exact under CFG |
| O7 | B3 | ram:0x13ba6 + 0 | STORE | V15, V5, V16 | — | (true && base-case selector != 0x0:8) | exact under CFG |
| O8 | B3 | ram:0x13ba7 + 0 | INT_ADD | V1, V17 | V6 | (true && base-case selector != 0x0:8) | exact under CFG |
| O9 | B3 | ram:0x13ba8 + 0 | STORE | V15, V6, V18 | — | (true && base-case selector != 0x0:8) | exact under CFG |
| O10 | B3 | ram:0x13ba9 + 0 | INT_ADD | V1, V19 | V7 | (true && base-case selector != 0x0:8) | exact under CFG |
| O11 | B3 | ram:0x13baa + 0 | STORE | V15, V7, V20 | — | (true && base-case selector != 0x0:8) | exact under CFG |
| O12 | B3 | ram:0x13bab + 0 | INT_ADD | V1, V21 | V8 | (true && base-case selector != 0x0:8) | exact under CFG |
| O13 | B3 | ram:0x13bac + 0 | STORE | V15, V8, V3 | — | (true && base-case selector != 0x0:8) | exact under CFG |
| O14 | B3 | ram:0x13bad + 0 | RETURN | V12 | — | (true && base-case selector != 0x0:8) | exact under CFG |
| O15 | B4 | ram:0x13bae + 0 | RETURN | V12 | — | (true && base-case selector == 0x0:8) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | stable object pointer | O5 | — |  | yes |
| V2 | SSA output | u_13bb8:4 | O1 | — |  | yes |
| V3 | SSA output | u_13bbc:4 | O2 | — |  | yes |
| V4 | SSA output | u_13bc0:1 | O3 | — |  | yes |
| V5 | SSA output | u_13bc4:8 | O6 | — |  | yes |
| V6 | SSA output | u_13bc8:8 | O8 | — |  | yes |
| V7 | SSA output | u_13bd0:8 | O10 | — |  | yes |
| V8 | SSA output | u_13bd8:8 | O12 | — |  | yes |
| V9 | local entry | base-case selector | — | — |  | yes |
| V10 | constant | 0x0:4 | — | 0x0 |  | yes |
| V11 | constant | 0x1:4 | — | 0x1 |  | yes |
| V12 | constant | 0x0:8 | — | 0x0 |  | yes |
| V13 | constant | 0x13bae:8 | — | 0x13bae |  | yes |
| V14 | constant | 0x13c20:8 | — | 0x13c20 |  | yes |
| V15 | constant | 0x1:8 | — | 0x1 |  | yes |
| V16 | constant | 0x5c:4 | — | 0x5c |  | yes |
| V17 | constant | 0x8:8 | — | 0x8 |  | yes |
| V18 | constant | 0xa1:4 | — | 0xa1 |  | yes |
| V19 | constant | 0x10:8 | — | 0x10 |  | yes |
| V20 | constant | 0x11223344:4 | — | 0x11223344 |  | yes |
| V21 | constant | 0x14:8 | — | 0x14 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| base-case selector (register offset 0x10, 8 bytes) | O1 SUBPIECE input[0] | V9 | base-case selector (register offset 0x10, 8 bytes) |
| base-case selector (register offset 0x10, 8 bytes) | O2 INT_ADD input[0] | V2 | u_13bb8:4 |
| base-case selector (register offset 0x10, 8 bytes) | O3 INT_EQUAL input[0] | V9 | base-case selector (register offset 0x10, 8 bytes) |
| base-case selector (register offset 0x10, 8 bytes) | O4 CBRANCH input[1] | V4 | u_13bc0:1 |
| base-case selector (register offset 0x10, 8 bytes) | O13 STORE input[2] | V3 | u_13bbc:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| base-case selector (register offset 0x10, 8 bytes) | must read | Exact range and 8 byte facts agree |
| stable object pointer (register offset 0x38, 8 bytes) | unknown | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| mutual_symbolic_memory_A@ram:80800/g:1/call:80804:0 | 0 | O5 | V14 | 0x13c20 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O7 | STORE | V5 | V16 | 4 | none observed | yes |
| M2 | O9 | STORE | V6 | V18 | 4 | M1 | yes |
| M3 | O11 | STORE | V7 | V20 | 4 | M2 | yes |
| M4 | O13 | STORE | V8 | V3 | 4 | M3 | yes |

## Function mutual_symbolic_memory_B

Entry: ram:0x13c20; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void mutual_symbolic_B(Node *object, unsigned depth) {
    uint32_t computed_fragment = (uint32_t)depth + 1U;
    if (depth == 0) return;
    mutual_symbolic_A(object, depth);
    object->field_0x0 = 0x5c;
    object->field_0x8 = 0xB2;
    *(uint32_t *)((char *)object + 0x10) = 0x11223344;
    *(uint32_t *)((char *)object + 0x14) = computed_fragment;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x13c20 | 0 | SUBPIECE | u_13c38:4 | base-case selector, 0x0:4 |
| ram:0x13c21 | 0 | INT_ADD | u_13c3c:4 | u_13c38:4, 0x1:4 |
| ram:0x13c22 | 0 | INT_EQUAL | u_13c40:1 | base-case selector, 0x0:8 |
| ram:0x13c23 | 0 | CBRANCH | — | 0x13c2e:8, u_13c40:1 |
| ram:0x13c24 | 0 | CALL | — | 0x13ba0:8 |
| ram:0x13c25 | 0 | INT_ADD | u_13c44:8 | stable object pointer, 0x0:8 |
| ram:0x13c26 | 0 | STORE | — | 0x1:8, u_13c44:8, 0x5c:4 |
| ram:0x13c27 | 0 | INT_ADD | u_13c48:8 | stable object pointer, 0x8:8 |
| ram:0x13c28 | 0 | STORE | — | 0x1:8, u_13c48:8, 0xb2:4 |
| ram:0x13c29 | 0 | INT_ADD | u_13c50:8 | stable object pointer, 0x10:8 |
| ram:0x13c2a | 0 | STORE | — | 0x1:8, u_13c50:8, 0x11223344:4 |
| ram:0x13c2b | 0 | INT_ADD | u_13c58:8 | stable object pointer, 0x14:8 |
| ram:0x13c2c | 0 | STORE | — | 0x1:8, u_13c58:8, u_13c3c:4 |
| ram:0x13c2d | 0 | RETURN | — | 0x0:8 |
| ram:0x13c2e | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x13c20 … ram:0x13c23\nops=4"]
F1_B2["B2\nram:0x13c24 … ram:0x13c24\nops=1"]
F1_B3["B3\nram:0x13c25 … ram:0x13c2d\nops=9"]
F1_B4["B4\nram:0x13c2e … ram:0x13c2e\nops=1"]
F1_ENTRY -->|entry e1| F1_B1
F1_B1 -->|e2 taken / in-slot 0| F1_B4
F1_B1 -->|e3 fallthrough / in-slot 0| F1_B2
F1_B2 -->|e4 unconditional / in-slot 0| F1_B3
class F1_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B4 | 0 | taken | base-case selector == 0x0:8 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | base-case selector != 0x0:8 | no |
| e4 | B2 | 0 | B3 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F1_V1["V1 call effect\nstable object pointer"]
F1_V9["V9 local entry\nbase-case selector"]
class F1_V9 entryPoint;
F1_V10["V10 constant\n0x0:4\n0x0"]
class F1_V10 constantValue;
F1_V11["V11 constant\n0x1:4\n0x1"]
class F1_V11 constantValue;
F1_V12["V12 constant\n0x0:8\n0x0"]
class F1_V12 constantValue;
F1_V13["V13 constant\n0x13c2e:8\n0x13c2e"]
class F1_V13 constantValue;
F1_V14["V14 constant\n0x13ba0:8\n0x13ba0"]
class F1_V14 constantValue;
F1_V15["V15 constant\n0x1:8\n0x1"]
class F1_V15 constantValue;
F1_V16["V16 constant\n0x5c:4\n0x5c"]
class F1_V16 constantValue;
F1_V17["V17 constant\n0x8:8\n0x8"]
class F1_V17 constantValue;
F1_V18["V18 constant\n0xb2:4\n0xb2"]
class F1_V18 constantValue;
F1_V19["V19 constant\n0x10:8\n0x10"]
class F1_V19 constantValue;
F1_V20["V20 constant\n0x11223344:4\n0x11223344"]
class F1_V20 constantValue;
F1_V21["V21 constant\n0x14:8\n0x14"]
class F1_V21 constantValue;
F1_O1["O1 SUBPIECE\nB1"]
F1_O2["O2 INT_ADD\nB1"]
F1_O3["O3 INT_EQUAL\nB1"]
F1_O4["O4 CBRANCH\nB1"]
F1_O5["O5 CALL\nB2"]
F1_O6["O6 INT_ADD\nB3"]
F1_O7["O7 STORE\nB3"]
class F1_O7 loadStoreOperation;
F1_O8["O8 INT_ADD\nB3"]
F1_O9["O9 STORE\nB3"]
class F1_O9 loadStoreOperation;
F1_O10["O10 INT_ADD\nB3"]
F1_O11["O11 STORE\nB3"]
class F1_O11 loadStoreOperation;
F1_O12["O12 INT_ADD\nB3"]
F1_O13["O13 STORE\nB3"]
class F1_O13 loadStoreOperation;
F1_O14["O14 RETURN\nB3"]
F1_O15["O15 RETURN\nB4"]
F1_V9 -->|input 0| F1_O1
F1_V10 -->|input 1| F1_O1
F1_O1 -->|writes u_13c38:4 / input 0| F1_O2
F1_V11 -->|input 1| F1_O2
F1_V9 -->|input 0| F1_O3
F1_V12 -->|input 1| F1_O3
F1_V13 -->|input 0| F1_O4
F1_O3 -->|writes u_13c40:1 / input 1| F1_O4
F1_V14 -->|input 0| F1_O5
F1_V1 -->|input 0| F1_O6
F1_V12 -->|input 1| F1_O6
F1_V15 -->|input 0| F1_O7
F1_O6 -->|writes u_13c44:8 / input 1| F1_O7
F1_V16 -->|input 2| F1_O7
F1_V1 -->|input 0| F1_O8
F1_V17 -->|input 1| F1_O8
F1_V15 -->|input 0| F1_O9
F1_O8 -->|writes u_13c48:8 / input 1| F1_O9
F1_V18 -->|input 2| F1_O9
F1_V1 -->|input 0| F1_O10
F1_V19 -->|input 1| F1_O10
F1_V15 -->|input 0| F1_O11
F1_O10 -->|writes u_13c50:8 / input 1| F1_O11
F1_V20 -->|input 2| F1_O11
F1_V1 -->|input 0| F1_O12
F1_V21 -->|input 1| F1_O12
F1_V15 -->|input 0| F1_O13
F1_O12 -->|writes u_13c58:8 / input 1| F1_O13
F1_O2 -->|writes u_13c3c:4 / input 2| F1_O13
F1_V12 -->|input 0| F1_O14
F1_V12 -->|input 0| F1_O15
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x13c20 + 0 | SUBPIECE | V9, V10 | V2 | true | exact under CFG |
| O2 | B1 | ram:0x13c21 + 0 | INT_ADD | V2, V11 | V3 | true | exact under CFG |
| O3 | B1 | ram:0x13c22 + 0 | INT_EQUAL | V9, V12 | V4 | true | exact under CFG |
| O4 | B1 | ram:0x13c23 + 0 | CBRANCH | V13, V4 | — | true | exact under CFG |
| O5 | B2 | ram:0x13c24 + 0 | CALL | V14 | — | (true && base-case selector != 0x0:8) | exact under CFG |
| O6 | B3 | ram:0x13c25 + 0 | INT_ADD | V1, V12 | V5 | (true && base-case selector != 0x0:8) | exact under CFG |
| O7 | B3 | ram:0x13c26 + 0 | STORE | V15, V5, V16 | — | (true && base-case selector != 0x0:8) | exact under CFG |
| O8 | B3 | ram:0x13c27 + 0 | INT_ADD | V1, V17 | V6 | (true && base-case selector != 0x0:8) | exact under CFG |
| O9 | B3 | ram:0x13c28 + 0 | STORE | V15, V6, V18 | — | (true && base-case selector != 0x0:8) | exact under CFG |
| O10 | B3 | ram:0x13c29 + 0 | INT_ADD | V1, V19 | V7 | (true && base-case selector != 0x0:8) | exact under CFG |
| O11 | B3 | ram:0x13c2a + 0 | STORE | V15, V7, V20 | — | (true && base-case selector != 0x0:8) | exact under CFG |
| O12 | B3 | ram:0x13c2b + 0 | INT_ADD | V1, V21 | V8 | (true && base-case selector != 0x0:8) | exact under CFG |
| O13 | B3 | ram:0x13c2c + 0 | STORE | V15, V8, V3 | — | (true && base-case selector != 0x0:8) | exact under CFG |
| O14 | B3 | ram:0x13c2d + 0 | RETURN | V12 | — | (true && base-case selector != 0x0:8) | exact under CFG |
| O15 | B4 | ram:0x13c2e + 0 | RETURN | V12 | — | (true && base-case selector == 0x0:8) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | stable object pointer | O5 | — |  | yes |
| V2 | SSA output | u_13c38:4 | O1 | — |  | yes |
| V3 | SSA output | u_13c3c:4 | O2 | — |  | yes |
| V4 | SSA output | u_13c40:1 | O3 | — |  | yes |
| V5 | SSA output | u_13c44:8 | O6 | — |  | yes |
| V6 | SSA output | u_13c48:8 | O8 | — |  | yes |
| V7 | SSA output | u_13c50:8 | O10 | — |  | yes |
| V8 | SSA output | u_13c58:8 | O12 | — |  | yes |
| V9 | local entry | base-case selector | — | — |  | yes |
| V10 | constant | 0x0:4 | — | 0x0 |  | yes |
| V11 | constant | 0x1:4 | — | 0x1 |  | yes |
| V12 | constant | 0x0:8 | — | 0x0 |  | yes |
| V13 | constant | 0x13c2e:8 | — | 0x13c2e |  | yes |
| V14 | constant | 0x13ba0:8 | — | 0x13ba0 |  | yes |
| V15 | constant | 0x1:8 | — | 0x1 |  | yes |
| V16 | constant | 0x5c:4 | — | 0x5c |  | yes |
| V17 | constant | 0x8:8 | — | 0x8 |  | yes |
| V18 | constant | 0xb2:4 | — | 0xb2 |  | yes |
| V19 | constant | 0x10:8 | — | 0x10 |  | yes |
| V20 | constant | 0x11223344:4 | — | 0x11223344 |  | yes |
| V21 | constant | 0x14:8 | — | 0x14 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| base-case selector (register offset 0x10, 8 bytes) | O1 SUBPIECE input[0] | V9 | base-case selector (register offset 0x10, 8 bytes) |
| base-case selector (register offset 0x10, 8 bytes) | O2 INT_ADD input[0] | V2 | u_13c38:4 |
| base-case selector (register offset 0x10, 8 bytes) | O3 INT_EQUAL input[0] | V9 | base-case selector (register offset 0x10, 8 bytes) |
| base-case selector (register offset 0x10, 8 bytes) | O4 CBRANCH input[1] | V4 | u_13c40:1 |
| base-case selector (register offset 0x10, 8 bytes) | O13 STORE input[2] | V3 | u_13c3c:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| base-case selector (register offset 0x10, 8 bytes) | must read | Exact range and 8 byte facts agree |
| stable object pointer (register offset 0x38, 8 bytes) | unknown | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| mutual_symbolic_memory_B@ram:80928/g:2/call:80932:0 | 0 | O5 | V14 | 0x13ba0 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O7 | STORE | V5 | V16 | 4 | none observed | yes |
| M2 | O9 | STORE | V6 | V18 | 4 | M1 | yes |
| M3 | O11 | STORE | V7 | V20 | 4 | M2 | yes |
| M4 | O13 | STORE | V8 | V3 | 4 | M3 | yes |

## Function mutual_symbolic_memory_changed_A

Entry: ram:0x13ca0; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void mutual_symbolic_changed_A(Node *object, Node *other) {
    uint32_t computed_fragment = (uint32_t)(uintptr_t)other + 1U;
    if (other == 0) return;
    mutual_symbolic_changed_B(object, other);
    object->field_0x0 = 0x5c;
    object->field_0x8 = 0xA1;
    *(uint32_t *)((char *)object + 0x10) = 0x11223344;
    *(uint32_t *)((char *)object + 0x14) = computed_fragment;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x13ca0 | 0 | SUBPIECE | u_13cb8:4 | alternate pointer, 0x0:4 |
| ram:0x13ca1 | 0 | INT_ADD | u_13cbc:4 | u_13cb8:4, 0x1:4 |
| ram:0x13ca2 | 0 | INT_EQUAL | u_13cc0:1 | alternate pointer, 0x0:8 |
| ram:0x13ca3 | 0 | CBRANCH | — | 0x13cae:8, u_13cc0:1 |
| ram:0x13ca4 | 0 | CALL | — | 0x13d20:8 |
| ram:0x13ca5 | 0 | INT_ADD | u_13cc4:8 | object pointer, 0x0:8 |
| ram:0x13ca6 | 0 | STORE | — | 0x1:8, u_13cc4:8, 0x5c:4 |
| ram:0x13ca7 | 0 | INT_ADD | u_13cc8:8 | object pointer, 0x8:8 |
| ram:0x13ca8 | 0 | STORE | — | 0x1:8, u_13cc8:8, 0xa1:4 |
| ram:0x13ca9 | 0 | INT_ADD | u_13cd0:8 | object pointer, 0x10:8 |
| ram:0x13caa | 0 | STORE | — | 0x1:8, u_13cd0:8, 0x11223344:4 |
| ram:0x13cab | 0 | INT_ADD | u_13cd8:8 | object pointer, 0x14:8 |
| ram:0x13cac | 0 | STORE | — | 0x1:8, u_13cd8:8, u_13cbc:4 |
| ram:0x13cad | 0 | RETURN | — | 0x0:8 |
| ram:0x13cae | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x13ca0 … ram:0x13ca3\nops=4"]
F2_B2["B2\nram:0x13ca4 … ram:0x13ca4\nops=1"]
F2_B3["B3\nram:0x13ca5 … ram:0x13cad\nops=9"]
F2_B4["B4\nram:0x13cae … ram:0x13cae\nops=1"]
F2_ENTRY -->|entry e1| F2_B1
F2_B1 -->|e2 taken / in-slot 0| F2_B4
F2_B1 -->|e3 fallthrough / in-slot 0| F2_B2
F2_B2 -->|e4 unconditional / in-slot 0| F2_B3
class F2_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B4 | 0 | taken | alternate pointer == 0x0:8 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | alternate pointer != 0x0:8 | no |
| e4 | B2 | 0 | B3 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F2_V1["V1 call effect\nobject pointer"]
F2_V9["V9 local entry\nalternate pointer"]
class F2_V9 entryPoint;
F2_V10["V10 constant\n0x0:4\n0x0"]
class F2_V10 constantValue;
F2_V11["V11 constant\n0x1:4\n0x1"]
class F2_V11 constantValue;
F2_V12["V12 constant\n0x0:8\n0x0"]
class F2_V12 constantValue;
F2_V13["V13 constant\n0x13cae:8\n0x13cae"]
class F2_V13 constantValue;
F2_V14["V14 constant\n0x13d20:8\n0x13d20"]
class F2_V14 constantValue;
F2_V15["V15 constant\n0x1:8\n0x1"]
class F2_V15 constantValue;
F2_V16["V16 constant\n0x5c:4\n0x5c"]
class F2_V16 constantValue;
F2_V17["V17 constant\n0x8:8\n0x8"]
class F2_V17 constantValue;
F2_V18["V18 constant\n0xa1:4\n0xa1"]
class F2_V18 constantValue;
F2_V19["V19 constant\n0x10:8\n0x10"]
class F2_V19 constantValue;
F2_V20["V20 constant\n0x11223344:4\n0x11223344"]
class F2_V20 constantValue;
F2_V21["V21 constant\n0x14:8\n0x14"]
class F2_V21 constantValue;
F2_O1["O1 SUBPIECE\nB1"]
F2_O2["O2 INT_ADD\nB1"]
F2_O3["O3 INT_EQUAL\nB1"]
F2_O4["O4 CBRANCH\nB1"]
F2_O5["O5 CALL\nB2"]
F2_O6["O6 INT_ADD\nB3"]
F2_O7["O7 STORE\nB3"]
class F2_O7 loadStoreOperation;
F2_O8["O8 INT_ADD\nB3"]
F2_O9["O9 STORE\nB3"]
class F2_O9 loadStoreOperation;
F2_O10["O10 INT_ADD\nB3"]
F2_O11["O11 STORE\nB3"]
class F2_O11 loadStoreOperation;
F2_O12["O12 INT_ADD\nB3"]
F2_O13["O13 STORE\nB3"]
class F2_O13 loadStoreOperation;
F2_O14["O14 RETURN\nB3"]
F2_O15["O15 RETURN\nB4"]
F2_V9 -->|input 0| F2_O1
F2_V10 -->|input 1| F2_O1
F2_O1 -->|writes u_13cb8:4 / input 0| F2_O2
F2_V11 -->|input 1| F2_O2
F2_V9 -->|input 0| F2_O3
F2_V12 -->|input 1| F2_O3
F2_V13 -->|input 0| F2_O4
F2_O3 -->|writes u_13cc0:1 / input 1| F2_O4
F2_V14 -->|input 0| F2_O5
F2_V1 -->|input 0| F2_O6
F2_V12 -->|input 1| F2_O6
F2_V15 -->|input 0| F2_O7
F2_O6 -->|writes u_13cc4:8 / input 1| F2_O7
F2_V16 -->|input 2| F2_O7
F2_V1 -->|input 0| F2_O8
F2_V17 -->|input 1| F2_O8
F2_V15 -->|input 0| F2_O9
F2_O8 -->|writes u_13cc8:8 / input 1| F2_O9
F2_V18 -->|input 2| F2_O9
F2_V1 -->|input 0| F2_O10
F2_V19 -->|input 1| F2_O10
F2_V15 -->|input 0| F2_O11
F2_O10 -->|writes u_13cd0:8 / input 1| F2_O11
F2_V20 -->|input 2| F2_O11
F2_V1 -->|input 0| F2_O12
F2_V21 -->|input 1| F2_O12
F2_V15 -->|input 0| F2_O13
F2_O12 -->|writes u_13cd8:8 / input 1| F2_O13
F2_O2 -->|writes u_13cbc:4 / input 2| F2_O13
F2_V12 -->|input 0| F2_O14
F2_V12 -->|input 0| F2_O15
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x13ca0 + 0 | SUBPIECE | V9, V10 | V2 | true | exact under CFG |
| O2 | B1 | ram:0x13ca1 + 0 | INT_ADD | V2, V11 | V3 | true | exact under CFG |
| O3 | B1 | ram:0x13ca2 + 0 | INT_EQUAL | V9, V12 | V4 | true | exact under CFG |
| O4 | B1 | ram:0x13ca3 + 0 | CBRANCH | V13, V4 | — | true | exact under CFG |
| O5 | B2 | ram:0x13ca4 + 0 | CALL | V14 | — | (true && alternate pointer != 0x0:8) | exact under CFG |
| O6 | B3 | ram:0x13ca5 + 0 | INT_ADD | V1, V12 | V5 | (true && alternate pointer != 0x0:8) | exact under CFG |
| O7 | B3 | ram:0x13ca6 + 0 | STORE | V15, V5, V16 | — | (true && alternate pointer != 0x0:8) | exact under CFG |
| O8 | B3 | ram:0x13ca7 + 0 | INT_ADD | V1, V17 | V6 | (true && alternate pointer != 0x0:8) | exact under CFG |
| O9 | B3 | ram:0x13ca8 + 0 | STORE | V15, V6, V18 | — | (true && alternate pointer != 0x0:8) | exact under CFG |
| O10 | B3 | ram:0x13ca9 + 0 | INT_ADD | V1, V19 | V7 | (true && alternate pointer != 0x0:8) | exact under CFG |
| O11 | B3 | ram:0x13caa + 0 | STORE | V15, V7, V20 | — | (true && alternate pointer != 0x0:8) | exact under CFG |
| O12 | B3 | ram:0x13cab + 0 | INT_ADD | V1, V21 | V8 | (true && alternate pointer != 0x0:8) | exact under CFG |
| O13 | B3 | ram:0x13cac + 0 | STORE | V15, V8, V3 | — | (true && alternate pointer != 0x0:8) | exact under CFG |
| O14 | B3 | ram:0x13cad + 0 | RETURN | V12 | — | (true && alternate pointer != 0x0:8) | exact under CFG |
| O15 | B4 | ram:0x13cae + 0 | RETURN | V12 | — | (true && alternate pointer == 0x0:8) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | object pointer | O5 | — |  | yes |
| V2 | SSA output | u_13cb8:4 | O1 | — |  | yes |
| V3 | SSA output | u_13cbc:4 | O2 | — |  | yes |
| V4 | SSA output | u_13cc0:1 | O3 | — |  | yes |
| V5 | SSA output | u_13cc4:8 | O6 | — |  | yes |
| V6 | SSA output | u_13cc8:8 | O8 | — |  | yes |
| V7 | SSA output | u_13cd0:8 | O10 | — |  | yes |
| V8 | SSA output | u_13cd8:8 | O12 | — |  | yes |
| V9 | local entry | alternate pointer | — | — |  | yes |
| V10 | constant | 0x0:4 | — | 0x0 |  | yes |
| V11 | constant | 0x1:4 | — | 0x1 |  | yes |
| V12 | constant | 0x0:8 | — | 0x0 |  | yes |
| V13 | constant | 0x13cae:8 | — | 0x13cae |  | yes |
| V14 | constant | 0x13d20:8 | — | 0x13d20 |  | yes |
| V15 | constant | 0x1:8 | — | 0x1 |  | yes |
| V16 | constant | 0x5c:4 | — | 0x5c |  | yes |
| V17 | constant | 0x8:8 | — | 0x8 |  | yes |
| V18 | constant | 0xa1:4 | — | 0xa1 |  | yes |
| V19 | constant | 0x10:8 | — | 0x10 |  | yes |
| V20 | constant | 0x11223344:4 | — | 0x11223344 |  | yes |
| V21 | constant | 0x14:8 | — | 0x14 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| alternate pointer (register offset 0x10, 8 bytes) | O1 SUBPIECE input[0] | V9 | alternate pointer (register offset 0x10, 8 bytes) |
| alternate pointer (register offset 0x10, 8 bytes) | O2 INT_ADD input[0] | V2 | u_13cb8:4 |
| alternate pointer (register offset 0x10, 8 bytes) | O3 INT_EQUAL input[0] | V9 | alternate pointer (register offset 0x10, 8 bytes) |
| alternate pointer (register offset 0x10, 8 bytes) | O4 CBRANCH input[1] | V4 | u_13cc0:1 |
| alternate pointer (register offset 0x10, 8 bytes) | O13 STORE input[2] | V3 | u_13cbc:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| alternate pointer (register offset 0x10, 8 bytes) | must read | Exact range and 8 byte facts agree |
| object pointer (register offset 0x38, 8 bytes) | unknown | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| mutual_symbolic_memory_changed_A@ram:81056/g:3/call:81060:0 | 0 | O5 | V14 | 0x13d20 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O7 | STORE | V5 | V16 | 4 | none observed | yes |
| M2 | O9 | STORE | V6 | V18 | 4 | M1 | yes |
| M3 | O11 | STORE | V7 | V20 | 4 | M2 | yes |
| M4 | O13 | STORE | V8 | V3 | 4 | M3 | yes |

## Function mutual_symbolic_memory_changed_B

Entry: ram:0x13d20; local graph revision: 4; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void mutual_symbolic_changed_B(Node *object, Node *other) {
    uint32_t computed_fragment = (uint32_t)(uintptr_t)other + 1U;
    if (other == 0) return;
    object = other;
    mutual_symbolic_changed_A(object, other);
    object->field_0x0 = 0x5c;
    object->field_0x8 = 0xE1;
    *(uint32_t *)((char *)object + 0x10) = 0x11223344;
    *(uint32_t *)((char *)object + 0x14) = computed_fragment;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x13d20 | 0 | SUBPIECE | u_13d38:4 | alternate pointer, 0x0:4 |
| ram:0x13d21 | 0 | INT_ADD | u_13d3c:4 | u_13d38:4, 0x1:4 |
| ram:0x13d22 | 0 | INT_EQUAL | u_13d40:1 | alternate pointer, 0x0:8 |
| ram:0x13d23 | 0 | CBRANCH | — | 0x13d2f:8, u_13d40:1 |
| ram:0x13d24 | 0 | COPY | reassigned object pointer | alternate pointer |
| ram:0x13d25 | 0 | CALL | — | 0x13ca0:8 |
| ram:0x13d26 | 0 | INT_ADD | u_13d44:8 | reassigned object pointer, 0x0:8 |
| ram:0x13d27 | 0 | STORE | — | 0x1:8, u_13d44:8, 0x5c:4 |
| ram:0x13d28 | 0 | INT_ADD | u_13d48:8 | reassigned object pointer, 0x8:8 |
| ram:0x13d29 | 0 | STORE | — | 0x1:8, u_13d48:8, 0xe1:4 |
| ram:0x13d2a | 0 | INT_ADD | u_13d50:8 | reassigned object pointer, 0x10:8 |
| ram:0x13d2b | 0 | STORE | — | 0x1:8, u_13d50:8, 0x11223344:4 |
| ram:0x13d2c | 0 | INT_ADD | u_13d58:8 | reassigned object pointer, 0x14:8 |
| ram:0x13d2d | 0 | STORE | — | 0x1:8, u_13d58:8, u_13d3c:4 |
| ram:0x13d2e | 0 | RETURN | — | 0x0:8 |
| ram:0x13d2f | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F3_ENTRY([function entry])
F3_B1["B1\nram:0x13d20 … ram:0x13d23\nops=4"]
F3_B2["B2\nram:0x13d24 … ram:0x13d25\nops=2"]
F3_B3["B3\nram:0x13d26 … ram:0x13d2e\nops=9"]
F3_B4["B4\nram:0x13d2f … ram:0x13d2f\nops=1"]
F3_ENTRY -->|entry e1| F3_B1
F3_B1 -->|e2 taken / in-slot 0| F3_B4
F3_B1 -->|e3 fallthrough / in-slot 0| F3_B2
F3_B2 -->|e4 unconditional / in-slot 0| F3_B3
class F3_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B4 | 0 | taken | alternate pointer == 0x0:8 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | alternate pointer != 0x0:8 | no |
| e4 | B2 | 0 | B3 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F3_V1["V1 call effect\nreassigned object pointer"]
F3_V5["V5 SSA output\nreassigned object pointer"]
F3_V10["V10 local entry\nalternate pointer"]
class F3_V10 entryPoint;
F3_V11["V11 constant\n0x0:4\n0x0"]
class F3_V11 constantValue;
F3_V12["V12 constant\n0x1:4\n0x1"]
class F3_V12 constantValue;
F3_V13["V13 constant\n0x0:8\n0x0"]
class F3_V13 constantValue;
F3_V14["V14 constant\n0x13d2f:8\n0x13d2f"]
class F3_V14 constantValue;
F3_V15["V15 constant\n0x13ca0:8\n0x13ca0"]
class F3_V15 constantValue;
F3_V16["V16 constant\n0x1:8\n0x1"]
class F3_V16 constantValue;
F3_V17["V17 constant\n0x5c:4\n0x5c"]
class F3_V17 constantValue;
F3_V18["V18 constant\n0x8:8\n0x8"]
class F3_V18 constantValue;
F3_V19["V19 constant\n0xe1:4\n0xe1"]
class F3_V19 constantValue;
F3_V20["V20 constant\n0x10:8\n0x10"]
class F3_V20 constantValue;
F3_V21["V21 constant\n0x11223344:4\n0x11223344"]
class F3_V21 constantValue;
F3_V22["V22 constant\n0x14:8\n0x14"]
class F3_V22 constantValue;
F3_O1["O1 SUBPIECE\nB1"]
F3_O2["O2 INT_ADD\nB1"]
F3_O3["O3 INT_EQUAL\nB1"]
F3_O4["O4 CBRANCH\nB1"]
F3_O5["O5 COPY\nB2"]
F3_O6["O6 CALL\nB2"]
F3_O7["O7 INT_ADD\nB3"]
F3_O8["O8 STORE\nB3"]
class F3_O8 loadStoreOperation;
F3_O9["O9 INT_ADD\nB3"]
F3_O10["O10 STORE\nB3"]
class F3_O10 loadStoreOperation;
F3_O11["O11 INT_ADD\nB3"]
F3_O12["O12 STORE\nB3"]
class F3_O12 loadStoreOperation;
F3_O13["O13 INT_ADD\nB3"]
F3_O14["O14 STORE\nB3"]
class F3_O14 loadStoreOperation;
F3_O15["O15 RETURN\nB3"]
F3_O16["O16 RETURN\nB4"]
F3_V10 -->|input 0| F3_O1
F3_V11 -->|input 1| F3_O1
F3_O1 -->|writes u_13d38:4 / input 0| F3_O2
F3_V12 -->|input 1| F3_O2
F3_V10 -->|input 0| F3_O3
F3_V13 -->|input 1| F3_O3
F3_V14 -->|input 0| F3_O4
F3_O3 -->|writes u_13d40:1 / input 1| F3_O4
F3_V10 -->|input 0| F3_O5
F3_O5 -->|writes reassigned object pointer| F3_V5
F3_V15 -->|input 0| F3_O6
F3_V1 -->|input 0| F3_O7
F3_V13 -->|input 1| F3_O7
F3_V16 -->|input 0| F3_O8
F3_O7 -->|writes u_13d44:8 / input 1| F3_O8
F3_V17 -->|input 2| F3_O8
F3_V1 -->|input 0| F3_O9
F3_V18 -->|input 1| F3_O9
F3_V16 -->|input 0| F3_O10
F3_O9 -->|writes u_13d48:8 / input 1| F3_O10
F3_V19 -->|input 2| F3_O10
F3_V1 -->|input 0| F3_O11
F3_V20 -->|input 1| F3_O11
F3_V16 -->|input 0| F3_O12
F3_O11 -->|writes u_13d50:8 / input 1| F3_O12
F3_V21 -->|input 2| F3_O12
F3_V1 -->|input 0| F3_O13
F3_V22 -->|input 1| F3_O13
F3_V16 -->|input 0| F3_O14
F3_O13 -->|writes u_13d58:8 / input 1| F3_O14
F3_O2 -->|writes u_13d3c:4 / input 2| F3_O14
F3_V13 -->|input 0| F3_O15
F3_V13 -->|input 0| F3_O16
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x13d20 + 0 | SUBPIECE | V10, V11 | V2 | true | exact under CFG |
| O2 | B1 | ram:0x13d21 + 0 | INT_ADD | V2, V12 | V3 | true | exact under CFG |
| O3 | B1 | ram:0x13d22 + 0 | INT_EQUAL | V10, V13 | V4 | true | exact under CFG |
| O4 | B1 | ram:0x13d23 + 0 | CBRANCH | V14, V4 | — | true | exact under CFG |
| O5 | B2 | ram:0x13d24 + 0 | COPY | V10 | V5 | (true && alternate pointer != 0x0:8) | exact under CFG |
| O6 | B2 | ram:0x13d25 + 0 | CALL | V15 | — | (true && alternate pointer != 0x0:8) | exact under CFG |
| O7 | B3 | ram:0x13d26 + 0 | INT_ADD | V1, V13 | V6 | (true && alternate pointer != 0x0:8) | exact under CFG |
| O8 | B3 | ram:0x13d27 + 0 | STORE | V16, V6, V17 | — | (true && alternate pointer != 0x0:8) | exact under CFG |
| O9 | B3 | ram:0x13d28 + 0 | INT_ADD | V1, V18 | V7 | (true && alternate pointer != 0x0:8) | exact under CFG |
| O10 | B3 | ram:0x13d29 + 0 | STORE | V16, V7, V19 | — | (true && alternate pointer != 0x0:8) | exact under CFG |
| O11 | B3 | ram:0x13d2a + 0 | INT_ADD | V1, V20 | V8 | (true && alternate pointer != 0x0:8) | exact under CFG |
| O12 | B3 | ram:0x13d2b + 0 | STORE | V16, V8, V21 | — | (true && alternate pointer != 0x0:8) | exact under CFG |
| O13 | B3 | ram:0x13d2c + 0 | INT_ADD | V1, V22 | V9 | (true && alternate pointer != 0x0:8) | exact under CFG |
| O14 | B3 | ram:0x13d2d + 0 | STORE | V16, V9, V3 | — | (true && alternate pointer != 0x0:8) | exact under CFG |
| O15 | B3 | ram:0x13d2e + 0 | RETURN | V13 | — | (true && alternate pointer != 0x0:8) | exact under CFG |
| O16 | B4 | ram:0x13d2f + 0 | RETURN | V13 | — | (true && alternate pointer == 0x0:8) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | reassigned object pointer | O6 | — |  | yes |
| V2 | SSA output | u_13d38:4 | O1 | — |  | yes |
| V3 | SSA output | u_13d3c:4 | O2 | — |  | yes |
| V4 | SSA output | u_13d40:1 | O3 | — |  | yes |
| V5 | SSA output | reassigned object pointer | O5 | — |  | yes |
| V6 | SSA output | u_13d44:8 | O7 | — |  | yes |
| V7 | SSA output | u_13d48:8 | O9 | — |  | yes |
| V8 | SSA output | u_13d50:8 | O11 | — |  | yes |
| V9 | SSA output | u_13d58:8 | O13 | — |  | yes |
| V10 | local entry | alternate pointer | — | — |  | yes |
| V11 | constant | 0x0:4 | — | 0x0 |  | yes |
| V12 | constant | 0x1:4 | — | 0x1 |  | yes |
| V13 | constant | 0x0:8 | — | 0x0 |  | yes |
| V14 | constant | 0x13d2f:8 | — | 0x13d2f |  | yes |
| V15 | constant | 0x13ca0:8 | — | 0x13ca0 |  | yes |
| V16 | constant | 0x1:8 | — | 0x1 |  | yes |
| V17 | constant | 0x5c:4 | — | 0x5c |  | yes |
| V18 | constant | 0x8:8 | — | 0x8 |  | yes |
| V19 | constant | 0xe1:4 | — | 0xe1 |  | yes |
| V20 | constant | 0x10:8 | — | 0x10 |  | yes |
| V21 | constant | 0x11223344:4 | — | 0x11223344 |  | yes |
| V22 | constant | 0x14:8 | — | 0x14 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| alternate pointer (register offset 0x10, 8 bytes) | O1 SUBPIECE input[0] | V10 | alternate pointer (register offset 0x10, 8 bytes) |
| alternate pointer (register offset 0x10, 8 bytes) | O2 INT_ADD input[0] | V2 | u_13d38:4 |
| alternate pointer (register offset 0x10, 8 bytes) | O3 INT_EQUAL input[0] | V10 | alternate pointer (register offset 0x10, 8 bytes) |
| alternate pointer (register offset 0x10, 8 bytes) | O4 CBRANCH input[1] | V4 | u_13d40:1 |
| alternate pointer (register offset 0x10, 8 bytes) | O5 COPY input[0] | V10 | alternate pointer (register offset 0x10, 8 bytes) |
| alternate pointer (register offset 0x10, 8 bytes) | O14 STORE input[2] | V3 | u_13d3c:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| alternate pointer (register offset 0x10, 8 bytes) | must read | Exact range and 8 byte facts agree |
| reassigned object pointer (register offset 0x38, 8 bytes) | proven no | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| mutual_symbolic_memory_changed_B@ram:81184/g:4/call:81189:0 | 0 | O6 | V15 | 0x13ca0 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O8 | STORE | V6 | V17 | 4 | none observed | yes |
| M2 | O10 | STORE | V7 | V19 | 4 | M1 | yes |
| M3 | O12 | STORE | V8 | V21 | 4 | M2 | yes |
| M4 | O14 | STORE | V9 | V3 | 4 | M3 | yes |

## Function mutual_symbolic_memory_caller

Entry: ram:0x13da0; local graph revision: 5; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void mutual_symbolic_memory_caller(Node *object, unsigned selector) {
    object->field_0x8 = 0x77;
    mutual_symbolic_B(object, selector);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x13da0 | 0 | INT_ADD | u_13dc0:8 | caller object pointer, 0x8:8 |
| ram:0x13da1 | 0 | STORE | — | 0x1:8, u_13dc0:8, 0x77:4 |
| ram:0x13da2 | 0 | CALL | — | 0x13c20:8 |
| ram:0x13da3 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F4_ENTRY([function entry])
F4_B1["B1\nram:0x13da0 … ram:0x13da2\nops=3"]
F4_B2["B2\nram:0x13da3 … ram:0x13da3\nops=1"]
F4_ENTRY -->|entry e1| F4_B1
F4_B1 -->|e2 unconditional / in-slot 0| F4_B2
class F4_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B2 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F4_V2["V2 local entry\ncaller object pointer"]
class F4_V2 entryPoint;
F4_V3["V3 constant\n0x8:8\n0x8"]
class F4_V3 constantValue;
F4_V4["V4 constant\n0x1:8\n0x1"]
class F4_V4 constantValue;
F4_V5["V5 constant\n0x77:4\n0x77"]
class F4_V5 constantValue;
F4_V6["V6 constant\n0x13c20:8\n0x13c20"]
class F4_V6 constantValue;
F4_V7["V7 constant\n0x0:8\n0x0"]
class F4_V7 constantValue;
F4_O1["O1 INT_ADD\nB1"]
F4_O2["O2 STORE\nB1"]
class F4_O2 loadStoreOperation;
F4_O3["O3 CALL\nB1"]
F4_O4["O4 RETURN\nB2"]
F4_V2 -->|input 0| F4_O1
F4_V3 -->|input 1| F4_O1
F4_V4 -->|input 0| F4_O2
F4_O1 -->|writes u_13dc0:8 / input 1| F4_O2
F4_V5 -->|input 2| F4_O2
F4_V6 -->|input 0| F4_O3
F4_V7 -->|input 0| F4_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x13da0 + 0 | INT_ADD | V2, V3 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x13da1 + 0 | STORE | V4, V1, V5 | — | true | exact under CFG |
| O3 | B1 | ram:0x13da2 + 0 | CALL | V6 | — | true | exact under CFG |
| O4 | B2 | ram:0x13da3 + 0 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_13dc0:8 | O1 | — |  | yes |
| V2 | local entry | caller object pointer | — | — |  | yes |
| V3 | constant | 0x8:8 | — | 0x8 |  | yes |
| V4 | constant | 0x1:8 | — | 0x1 |  | yes |
| V5 | constant | 0x77:4 | — | 0x77 |  | yes |
| V6 | constant | 0x13c20:8 | — | 0x13c20 |  | yes |
| V7 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| caller object pointer (register offset 0x38, 8 bytes) | O1 INT_ADD input[0] | V2 | caller object pointer (register offset 0x38, 8 bytes) |
| caller object pointer (register offset 0x38, 8 bytes) | O2 STORE input[1] | V1 | u_13dc0:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| caller object pointer (register offset 0x38, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| mutual_symbolic_memory_caller@ram:81312/g:5/call:81314:0 | 0 | O3 | V6 | 0x13c20 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | STORE | V1 | V5 | 4 | none observed | no |

## Function mutual_symbolic_memory_changed_caller

Entry: ram:0x13e20; local graph revision: 6; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void mutual_symbolic_memory_changed_caller(Node *object, Node *other) {
    object->field_0x8 = 0x77;
    mutual_symbolic_changed_B(object, other);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x13e20 | 0 | INT_ADD | u_13e40:8 | caller object pointer, 0x8:8 |
| ram:0x13e21 | 0 | STORE | — | 0x1:8, u_13e40:8, 0x77:4 |
| ram:0x13e22 | 0 | CALL | — | 0x13d20:8 |
| ram:0x13e23 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F5_ENTRY([function entry])
F5_B1["B1\nram:0x13e20 … ram:0x13e22\nops=3"]
F5_B2["B2\nram:0x13e23 … ram:0x13e23\nops=1"]
F5_ENTRY -->|entry e1| F5_B1
F5_B1 -->|e2 unconditional / in-slot 0| F5_B2
class F5_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B2 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F5_V2["V2 local entry\ncaller object pointer"]
class F5_V2 entryPoint;
F5_V3["V3 constant\n0x8:8\n0x8"]
class F5_V3 constantValue;
F5_V4["V4 constant\n0x1:8\n0x1"]
class F5_V4 constantValue;
F5_V5["V5 constant\n0x77:4\n0x77"]
class F5_V5 constantValue;
F5_V6["V6 constant\n0x13d20:8\n0x13d20"]
class F5_V6 constantValue;
F5_V7["V7 constant\n0x0:8\n0x0"]
class F5_V7 constantValue;
F5_O1["O1 INT_ADD\nB1"]
F5_O2["O2 STORE\nB1"]
class F5_O2 loadStoreOperation;
F5_O3["O3 CALL\nB1"]
F5_O4["O4 RETURN\nB2"]
F5_V2 -->|input 0| F5_O1
F5_V3 -->|input 1| F5_O1
F5_V4 -->|input 0| F5_O2
F5_O1 -->|writes u_13e40:8 / input 1| F5_O2
F5_V5 -->|input 2| F5_O2
F5_V6 -->|input 0| F5_O3
F5_V7 -->|input 0| F5_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x13e20 + 0 | INT_ADD | V2, V3 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x13e21 + 0 | STORE | V4, V1, V5 | — | true | exact under CFG |
| O3 | B1 | ram:0x13e22 + 0 | CALL | V6 | — | true | exact under CFG |
| O4 | B2 | ram:0x13e23 + 0 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_13e40:8 | O1 | — |  | yes |
| V2 | local entry | caller object pointer | — | — |  | yes |
| V3 | constant | 0x8:8 | — | 0x8 |  | yes |
| V4 | constant | 0x1:8 | — | 0x1 |  | yes |
| V5 | constant | 0x77:4 | — | 0x77 |  | yes |
| V6 | constant | 0x13d20:8 | — | 0x13d20 |  | yes |
| V7 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| caller object pointer (register offset 0x38, 8 bytes) | O1 INT_ADD input[0] | V2 | caller object pointer (register offset 0x38, 8 bytes) |
| caller object pointer (register offset 0x38, 8 bytes) | O2 STORE input[1] | V1 | u_13e40:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| caller object pointer (register offset 0x38, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| mutual_symbolic_memory_changed_caller@ram:81440/g:6/call:81442:0 | 0 | O3 | V6 | 0x13d20 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | STORE | V1 | V5 | 4 | none observed | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: mutual_symbolic_memory_B / V6 SSA output / u_13c48:8

#### Backward traversal

Completeness: **partial**; reason: `call_depth_budget`; traversed states: **19**; nodes: **7**; edges: **7**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_O5["mutual_symbolic_memory_A / O5 CALL<br/>ram:0x13ba4<br/>inputs 0x13c20:8"]
F1_V1(["mutual_symbolic_memory_B / V1 call effect<br/>stable object pointer<br/>def O5"])
F1_V6(("mutual_symbolic_memory_B / V6 SSA output<br/>u_13c48:8<br/>def O8<br/>[TRAVERSAL ORIGIN]"))
class F1_V6 traversalOrigin;
F1_V17(["mutual_symbolic_memory_B / V17 constant<br/>0x8:8<br/>0x8"])
class F1_V17 constantValue;
F1_O5["mutual_symbolic_memory_B / O5 CALL<br/>ram:0x13c24<br/>inputs 0x13ba0:8"]
F1_O8["mutual_symbolic_memory_B / O8 INT_ADD<br/>ram:0x13c27<br/>writes u_13c48:8<br/>inputs stable object pointer, 0x8:8"]
F4_V2(["mutual_symbolic_memory_caller / V2 local entry<br/>caller object pointer"])
class F4_V2 entryPoint;
F1_O5 -.->|call input / may / register:16:8 != 0x0:8| F0_O5
F1_O8 -->|value / def-use / must| F1_V1
F1_O8 -->|value / def-use / must| F1_V17
F0_O5 -.->|call input / may / register:16:8 != 0x0:8| F1_O5
F1_V1 -.->|call effect / return state / may / register:16:8 != 0x0:8| F1_O5
F1_V6 -->|value / def-use / must| F1_O8
F1_O5 -.->|call input / may / register:16:8 != 0x0:8| F4_V2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F1_V6_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: preserved_input_entry_not_materialized<br/>node: mutual_symbolic_memory_B / O5 CALL<br/>ram:0x13c24<br/>inputs 0x13ba0:8<br/>guard: register:16:8 != 0x0:8<br/>certainty: unknown"}}
F1_O5 -.->|incomplete frontier| F1_V6_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V6_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unknown_store_aliases`; traversed states: **2**; nodes: **2**; edges: **1**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V6(("mutual_symbolic_memory_B / V6 SSA output<br/>u_13c48:8<br/>def O8<br/>[TRAVERSAL ORIGIN]"))
class F1_V6 traversalOrigin;
F1_O9["mutual_symbolic_memory_B / O9 STORE<br/>ram:0x13c28<br/>inputs 0x1:8, u_13c48:8, 0xb2:4"]
class F1_O9 loadStoreOperation;
F1_V6 -->|address / must| F1_O9
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F1_V6_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unknown_store_aliases<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V6_FORWARD_FRONTIER_0 traversalFrontier;
```

### Traversal 2: mutual_symbolic_memory_changed_B / V7 SSA output / u_13d48:8

#### Backward traversal

Completeness: **partial**; reason: `call_depth_budget`; traversed states: **21**; nodes: **9**; edges: **9**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V9(["mutual_symbolic_memory_changed_A / V9 local entry<br/>alternate pointer"])
class F2_V9 entryPoint;
F3_V1(["mutual_symbolic_memory_changed_B / V1 call effect<br/>reassigned object pointer<br/>def O6"])
F3_V5(["mutual_symbolic_memory_changed_B / V5 SSA output<br/>reassigned object pointer<br/>def O5"])
F3_V7(("mutual_symbolic_memory_changed_B / V7 SSA output<br/>u_13d48:8<br/>def O9<br/>[TRAVERSAL ORIGIN]"))
class F3_V7 traversalOrigin;
F3_V10(["mutual_symbolic_memory_changed_B / V10 local entry<br/>alternate pointer"])
class F3_V10 entryPoint;
F3_V18(["mutual_symbolic_memory_changed_B / V18 constant<br/>0x8:8<br/>0x8"])
class F3_V18 constantValue;
F3_O5["mutual_symbolic_memory_changed_B / O5 COPY<br/>ram:0x13d24<br/>writes reassigned object pointer<br/>inputs alternate pointer"]
F3_O9["mutual_symbolic_memory_changed_B / O9 INT_ADD<br/>ram:0x13d28<br/>writes u_13d48:8<br/>inputs reassigned object pointer, 0x8:8"]
F5_O3["mutual_symbolic_memory_changed_caller / O3 CALL<br/>ram:0x13e22<br/>inputs 0x13d20:8"]
F3_V10 -.->|call input / may / &#40;target&#40;mutual_symbolic_memory_changed_A@ram:81056&#41; &amp;&amp; register:16:8 != 0x0:8&#41;| F2_V9
F3_O9 -->|value / def-use / must| F3_V1
F3_V1 -.->|call effect / return state / may / &#40;target&#40;mutual_symbolic_memory_changed_A@ram:81056&#41; &amp;&amp; register:16:8 != 0x0:8&#41;| F3_V5
F2_V9 -.->|call input / may / &#40;target&#40;mutual_symbolic_memory_changed_A@ram:81056&#41; &amp;&amp; register:16:8 != 0x0:8&#41;| F3_V10
F3_O5 -->|value / def-use / must / &#40;target&#40;mutual_symbolic_memory_changed_A@ram:81056&#41; &amp;&amp; register:16:8 != 0x0:8&#41;| F3_V10
F3_O9 -->|value / def-use / must| F3_V18
F3_V5 -->|value / def-use / must / &#40;target&#40;mutual_symbolic_memory_changed_A@ram:81056&#41; &amp;&amp; register:16:8 != 0x0:8&#41;| F3_O5
F3_V7 -->|value / def-use / must| F3_O9
F3_V10 -.->|call input / may / &#40;target&#40;mutual_symbolic_memory_changed_A@ram:81056&#41; &amp;&amp; register:16:8 != 0x0:8&#41;| F5_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F3_V7_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: call_depth_budget<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F3_V7_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unknown_store_aliases`; traversed states: **2**; nodes: **2**; edges: **1**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F3_V7(("mutual_symbolic_memory_changed_B / V7 SSA output<br/>u_13d48:8<br/>def O9<br/>[TRAVERSAL ORIGIN]"))
class F3_V7 traversalOrigin;
F3_O10["mutual_symbolic_memory_changed_B / O10 STORE<br/>ram:0x13d29<br/>inputs 0x1:8, u_13d48:8, 0xe1:4"]
class F3_O10 loadStoreOperation;
F3_V7 -->|address / must| F3_O10
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F3_V7_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unknown_store_aliases<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F3_V7_FORWARD_FRONTIER_0 traversalFrontier;
```

### Traversal 3: mutual_symbolic_memory_B / V20 constant / 0x11223344:4

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **1**; nodes: **1**; edges: **0**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V20(("mutual_symbolic_memory_B / V20 constant<br/>0x11223344:4<br/>0x11223344<br/>[TRAVERSAL ORIGIN]"))
class F1_V20 constantValueOrigin;
classDef constantValueOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward traversal

Completeness: **partial**; reason: `unknown_store_aliases`; traversed states: **2**; nodes: **2**; edges: **1**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V20(("mutual_symbolic_memory_B / V20 constant<br/>0x11223344:4<br/>0x11223344<br/>[TRAVERSAL ORIGIN]"))
class F1_V20 constantValueOrigin;
F1_O11["mutual_symbolic_memory_B / O11 STORE<br/>ram:0x13c2a<br/>inputs 0x1:8, u_13c50:8, 0x11223344:4"]
class F1_O11 loadStoreOperation;
F1_V20 -->|value / def-use / must| F1_O11
classDef constantValueOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
F1_V20_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unknown_store_aliases<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V20_FORWARD_FRONTIER_0 traversalFrontier;
```

### Traversal 4: mutual_symbolic_memory_B / V3 SSA output / u_13c3c:4

#### Backward traversal

Completeness: **partial**; reason: `call_depth_budget`; traversed states: **20**; nodes: **9**; edges: **10**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V9(["mutual_symbolic_memory_A / V9 local entry<br/>base-case selector"])
class F0_V9 entryPoint;
F1_V2(["mutual_symbolic_memory_B / V2 SSA output<br/>u_13c38:4<br/>def O1"])
F1_V3(("mutual_symbolic_memory_B / V3 SSA output<br/>u_13c3c:4<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F1_V3 traversalOrigin;
F1_V9(["mutual_symbolic_memory_B / V9 local entry<br/>base-case selector"])
class F1_V9 entryPoint;
F1_V10(["mutual_symbolic_memory_B / V10 constant<br/>0x0:4<br/>0x0"])
class F1_V10 constantValue;
F1_V11(["mutual_symbolic_memory_B / V11 constant<br/>0x1:4<br/>0x1"])
class F1_V11 constantValue;
F1_O1["mutual_symbolic_memory_B / O1 SUBPIECE<br/>ram:0x13c20<br/>writes u_13c38:4<br/>inputs base-case selector, 0x0:4"]
F1_O2["mutual_symbolic_memory_B / O2 INT_ADD<br/>ram:0x13c21<br/>writes u_13c3c:4<br/>inputs u_13c38:4, 0x1:4"]
F4_O3["mutual_symbolic_memory_caller / O3 CALL<br/>ram:0x13da2<br/>inputs 0x13c20:8"]
F1_V9 -.->|call input / may / register:16:8 != 0x0:8| F0_V9
F1_O2 -->|value / def-use / must| F1_V2
F0_V9 -.->|call input / may / register:16:8 != 0x0:8| F1_V9
F1_O1 -->|value / def-use / must| F1_V9
F1_O1 -->|value / def-use / must| F1_V10
F1_O2 -->|value / def-use / must| F1_V11
F1_V2 -->|value / def-use / must| F1_O1
F1_V3 -->|value / def-use / must| F1_O2
F1_V9 -.->|call input / may / register:16:8 != 0x0:8| F4_O3
F1_V9 -.->|call input / may| F4_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F1_V3_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: call_depth_budget<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V3_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unknown_store_aliases`; traversed states: **2**; nodes: **2**; edges: **1**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V3(("mutual_symbolic_memory_B / V3 SSA output<br/>u_13c3c:4<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F1_V3 traversalOrigin;
F1_O13["mutual_symbolic_memory_B / O13 STORE<br/>ram:0x13c2c<br/>inputs 0x1:8, u_13c58:8, u_13c3c:4"]
class F1_O13 loadStoreOperation;
F1_V3 -->|value / def-use / must| F1_O13
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F1_V3_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unknown_store_aliases<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V3_FORWARD_FRONTIER_0 traversalFrontier;
```

