# ReCode — Adversarial Interprocedural Class-Recovery Fixture

**Status:** test-fixture specification; **not an implementation**  
**Language:** English; source-oracle examples use C-like/C++23 pseudocode with `struct` throughout  
**Execution:** GoogleTest against the real type-independent **Low P-code → Global DFG/CFG** service, plus supplementary machine-code/compiler tests  
**Purpose:** turn the existing `InterproceduralClassRecovery` fixture into a broad, hostile regression corpus for automatic structure/class recovery, type relations, discriminator contexts, virtual dispatch, constructor behavior, memory aliasing, updates, and bounded global graph propagation.

> **Scope and honesty.** No finite fixture proves a class-recovery algorithm correct for *every binary*, including GTA V. Instead, this fixture must probe independent mechanisms, intentionally ambiguous situations, compiler/ABI diversity, and known failure modes. The test must assert only conclusions justified by its machine evidence; do not require recovery of unavailable source-language semantics. Every proposed test below is a **new test requirement**, not a claim that ReCode currently supports it.

---

## 1. What the two existing reports actually establish

The **current source-model report** (`InterproceduralClassRecovery.md`) reports **11 recovered type-like layouts, 47 retained memory-access observations, 82 visited query states, 20/20 oracle fields matched, and zero extra recovered ranges**. Its source declarations are expressly **explanatory oracles**, not analyzer inputs. Existing cases include two manually grouped discriminator families (`Entity → Vehicle/Ped`, `Actor → Player/NPC`), an identity-returning `XXX` constructor, a shared nested pointee, a Vehicle self-pointer, a single indexed `Camera.samples[i]` field, `Configuration`, a Win64 fifth stack-pointer argument, parameter/return relays, and a three-function recursive cycle. All those cases must remain intact.

The companion **Global DFG report** (`InterproceduralClassRecoveryGlobalDfg.md`) documents **28 function-local graphs**, assembled from **hand-authored canonical Low P-code with explicit decoded CFG edges**. It shows that cross-function edges are resolved at query time, not physically merged. It includes explicit register and stack locations, original P-code operation addresses/ordinals, local SSA/guards, a return relay without synthetic self-COPY, and partial outcomes such as `no_caller_for_implicit_entry` and recursion budgets.

**The key gaps relative to the requested stress fixture:**

| Area | Current fixture evidence | Required extension |
|---|---|---|
| Polymorphism | Discriminator variants only | Real vfptr/vtables, CALLIND slots, exact target candidates, vtable overrides |
| Inheritance | Source oracle declares simple inheritance | Multiple inheritance, secondary this-adjustment, virtual bases, covariant returns |
| Constructors | Return-this, tag writes, simple nested pointers | Vtable installation phases, vptr replacement, construction/destruction dispatch, inlined/tail-chained initialization |
| Control flow | Two-tag switches, call guards, recursion | PHI alternatives, duplicate CFG edges, loops, guard invalidation, exceptions/nonreturn |
| Addressing | Constant offsets, one affine array | Embedded by-value structs, pointer chains, arrays of structs, 2D arrays, SOA, negative offsets, pointer-to-member |
| Ambiguity | Two similarly shaped families | Same layout but different types; distinct layouts behind one polymorphic callee; false vtables; unions/overlaps |
| Calls | Direct and fifth stack argument | Repeated callsites, indirect calls and dynamic targets, callbacks, multiple returns, virtual dispatch, unknown/partial callees |
| Machine variation | Canonical P-code with minimal ABI effects | Partial registers, SIMD/wide loads, x64 stack/return ABIs, optimized code-generation differences |
| Incrementality | Static integration report | Add/replace/remove functions/targets; retraction; split/rejoin; fresh-rebuild equivalence |
| Performance | Small complete fixture | Long chains, fan-in/fan-out, cyclic SCCs, context explosion, memory and work counters |

### Baseline preservation contract

1. Keep the present 28-function fixture as **golden baseline V0**. Do not mutate its input program in place and then call the new numbers “the baseline.”
2. Add extensions as independent fixture families, with a **composed mega-fixture** that installs selected families together. Keep isolation fixtures for failure localization.
3. Preserve original report snapshots and assert machine preconditions before class-recovery expectations.
4. Existing `Entity`/`Actor` tag-variant layouts are **not proof of C++ inheritance**, even if the source oracle uses inheritance syntax.
5. Report oracle expectations in three tiers: **MUST** (machine-proven), **MAY** (supported hypothesis), **MUST NOT** (false inference). Never fail solely because a source-level class distinction is intrinsically unobservable.

---

## 2. Fixture representation and rules

### 2.1 Source sketch is an independent oracle, never the fixture input

For each case provide:

1. **Source-oracle `struct` declarations and concrete pseudocode**. Include comments describing physical offsets and semantic intent.
2. **Machine lowering contract**: architecture, byte widths, exact register/stack transfer, call target records, explicit CFG edge occurrences, original `LOAD`/`STORE`/`CALLIND` operations, and relevant implicit clobbers. This is what feeds the real DFG.
3. **Expected machine observations**: `(function, op-id, memory-space, owner/path, offset/stride, width, read/write, guard, provenance)`.
4. **Expected candidate relations**: owner/pointee/subobject, type family, alternative/discriminator, possible virtual-call target, and limits of proof.
5. **Negative assertions** (no false `SameObject`, wrong field owner, invalid current-state tag, unproven inheritance, or cross-callsite return).
6. **Incremental mutation sequence** and expected field/target/context support deltas.

C pseudocode may show ordinary source-level inheritance and `virtual` declarations. The actual hand-authored Low P-code remains **type-agnostic**. Do not give the analyzer the source `struct`s, class names, vtable labels, field names, function prototypes, debugger/PDB data, or oracle target sets unless the target set is explicitly installed in the Global DFG call overlay for that test stage.

### 2.2 Pseudocode conventions

```cpp
// PSEUDOCODE TYPES: portable in meaning, not a promised single compiler ABI.
using u8  = unsigned char;
using u16 = unsigned short;
using u32 = unsigned int;
using u64 = unsigned long long;
using i32 = int;
using f32 = float;
using f64 = double;
using addr = u64;
using codeptr = addr;

// These become explicit machine-width LOAD/STORE in canonical Low P-code.
// read_N and write_N denote an actual memory operation of exactly N bits.
// They are deliberately NOT helpers the analyzer is allowed to recognize by name.
u64 read64(addr p); u32 read32(addr p); u16 read16(addr p); u8 read8(addr p);
void write64(addr p, u64 value); void write32(addr p, u32 value);
void write16(addr p, u16 value); void write8(addr p, u8 value);

// Prevent the test compiler from eliminating accesses in compiler-generated variants.
void observe64(u64); void observe32(u32); void observe_f32(f32);
void unknown_external(addr); // Explicit unknown call-effect profile, not a type oracle.
```

**Default canonical target:** little-endian x86-64, 8-byte pointers, Windows x64 call convention where explicitly specified. `RCX` is only a **machine storage location**; the semantic layer may not assume it is a source `this` parameter. Extra tests specify SysV x64, x86-32 or ARM64 separately. Never assume `sizeof`/offsets from a host C++ compiler; state/verify each layout's canonical byte offsets in fixture metadata.

**Canonical Low P-code examples** (synthetic IDs shown for clarity; actual operation IDs must be deterministic):

```text
// p->field_0x20: the result is not another copy of p.
O1: a:8 = INT_ADD p:8, 0x20:8
O2: v:4 = LOAD [ram], a:8

// Virtual dispatch: two memory loads, then a genuine indirect call.
O3: vt:8 = LOAD [ram], p:8                // vfptr at p+0
O4: slot_addr:8 = INT_ADD vt:8, 0x10:8  // slot 2, for this explicit table
O5: target:8 = LOAD [ram], slot_addr:8
O6: RCX:8 = COPY p:8
O7: CALLIND target:8                      // overlay candidates change over time
O8: result:8 = <modeled post-call RAX effect>

// Actual RETURN Low P-code may encode the control-return address, NOT RAX.
// The observable return *value* is modeled through reaching RAX definitions.
```

**Crucial dispatch rule:** resolving a vtable slot into `{fn_A, fn_B}` is target evidence, not automatic proof that every `p` passed to a call shares one source type. An unresolved or residual unknown branch stays represented.

---

## 3. The reference family: preserve and extend, do not overwrite

Keep the existing `XXX`, `Entity`, `Vehicle`, `Ped`, `Actor`, `Player`, `NPC`, `Camera`, `Configuration`, `Payload`, and `Node` fixtures as baseline V0. New family names use a prefix such as `fx_` and unique non-overlapping source addresses.

Build three overarching stress groups:

- **S1 — Static interprocedural object flow**: returns, copies, PHIs, nested pointers, indirect targets, discriminator guards, memory effects, array offsets.
- **S2 — ABI-realistic polymorphism**: vtables, vfptr writes, CALLIND, multiple inheritance, virtual inheritance, virtual destructors, pointer-adjusting thunks and covariant returns.
- **S3 — Adversarial changes and negative oracles**: type lookalikes, alias ambiguity, calls that do not preserve object identity, layout conflicts, revisions, recursion, and bounded analysis.

Keep these groups independently runnable. The mega-fixture composes them without using source names to connect candidate types.

---

## 4. S1 — Exact interprocedural pass-through, matching CALL/RETURN, and PHI

### S1.1 Return-the-same-object through multiple nested calls

```cpp
struct fx_RelayThing {
    u64 id;           // +0x00
    u32 flags;        // +0x08
    u32 padding;      // +0x0c
    u64 energy;       // +0x10
    u64 last_tick;    // +0x18
};

fx_RelayThing* fx_relay_leaf(fx_RelayThing* p) {
    observe64(read64((addr)p + 0x10));
    return p; // RAX receives the exact incoming pointer bits.
}
fx_RelayThing* fx_relay_middle(fx_RelayThing* p) {
    return fx_relay_leaf(p); // No synthetic self-COPY required at the call boundary.
}
fx_RelayThing* fx_relay_top(fx_RelayThing* p) {
    fx_RelayThing* r = fx_relay_middle(p);
    write64((addr)r + 0x18, 0x777);
    return r;
}
void fx_relay_user(fx_RelayThing* p) {
    fx_RelayThing* q = fx_relay_top(p);
    observe32(read32((addr)q + 0x08));
}
```

**MUST:** trace Entry→leaf field `+0x10`→matched returns→caller `+0x18` and `+0x08`; one candidate owner interpretation, distinct access provenance. **MUST NOT:** depend on declared parameter names/prototypes or turn return-address Low P-code into return-value evidence. Also test an unrelated callee clobbering volatile registers and an opaque return (must weaken, not fabricate identity).

### S1.2 Two calls to the same callee in one caller (critical matching test)

```cpp
struct fx_ReturnPair {
    u64 left;  // +0x00
    u64 right; // +0x08
};
fx_ReturnPair* fx_identity_helper(fx_ReturnPair* p) { return p; }
void fx_repeated_callsite_caller(fx_ReturnPair* a, fx_ReturnPair* b) {
    fx_ReturnPair* first  = fx_identity_helper(a); // callsite C1
    fx_ReturnPair* second = fx_identity_helper(b); // callsite C2
    observe64(read64((addr)first + 0x00));
    observe64(read64((addr)second + 0x08));
}
```

**MUST:** both calls visit one static callee graph but return along their respective callsite continuations. **MUST NOT:** infer `a == b`, let the first result become the second, or merge invocation-specific discriminator state. Add a scalar-only variant exactly like `helper(0x111)`, `helper(0x222)`, returning `x+1`, and verify distinct value results/contexts. This tests resolver correctness independently of class recovery.

### S1.3 PHI / SELECT of different objects and loop-carried pointers

```cpp
struct fx_A { u64 id; u32 a_only; };
struct fx_B { u64 id; u32 b_only; };
void fx_phi_owner(fx_A* a, fx_B* b, u32 kind) {
    addr p;
    if (kind == 1) p = (addr)a; // CFG predecessor edge e1
    else           p = (addr)b; // CFG predecessor edge e2
    observe64(read64(p + 0x00)); // Common observed prefix, NOT a==b.
    if (kind == 1) observe32(read32(p + 0x08));
}
void fx_loop_phi(addr* objects, u32 count) {
    addr current = 0;
    for (u32 i = 0; i < count; ++i) { // Loop back-edge into PHI.
        current = objects[i];
        observe32(read32(current + 0x20));
    }
}
```

**MUST:** preserve PHI incoming **edge occurrence** and guard; distinguish same-offset evidence from same-object proof; converge on loop PHI with bounded abstract states. Include two parallel CFG edges with the same source and destination but different incoming slots. Include conditional `SELECT` lowering if supported and multiple entry/back edges.

### S1.4 Call results that are NOT the same object

```cpp
struct fx_Node {
    fx_Node* next; // +0x00
    u64 value;     // +0x08
};
fx_Node* fx_get_next(fx_Node* p) { return p->next; }
fx_Node* fx_get_embedded_or_next(fx_Node* p, bool choose_next) {
    if (choose_next) return p->next;
    return p; // Conditional return identity, not unconditional.
}
void fx_chain_user(fx_Node* root) {
    fx_Node* child = fx_get_next(root);
    observe64(read64((addr)child + 0x08));
    fx_Node* maybe = fx_get_embedded_or_next(root, read8((addr)root + 0x10) != 0);
    observe64(read64((addr)maybe + 0x08));
}
```

**MUST:** root field `+0x00` is a pointer slot; child `+0x08` belongs to possible pointee; conditional return retains separate alternatives. **MUST NOT:** flatten `*(root+0)+8` into `root+8`, or union root/child merely because the dataflow is connected.

---

## 5. S1 — Caller guards, discriminator stores, and temporal validity

### S1.5 Shared callee under contradictory caller conditions (extend existing X/Y/Z)

```cpp
struct fx_TaggedEntity {
    u64 id;       // +0x00
    u32 kind;     // +0x08
    u32 unused;   // +0x0c
    u64 common;   // +0x10
};
struct fx_TaggedVehicle { fx_TaggedEntity base; u64 speed; }; // +0x18
struct fx_TaggedPed     { fx_TaggedEntity base; u32 stamina; }; // +0x18

void fx_inspect_common(fx_TaggedEntity* e) {
    observe64(read64((addr)e + 0x10)); // One static memory access in X.
}
void fx_caller_vehicle(fx_TaggedEntity* e) {
    if (read32((addr)e + 0x08) == 1) fx_inspect_common(e);
}
void fx_caller_ped(fx_TaggedEntity* e) {
    if (read32((addr)e + 0x08) == 2) fx_inspect_common(e);
}
void fx_unknown_caller(fx_TaggedEntity* e) {
    fx_inspect_common(e); // No known kind: preserve unrefined alternative.
}
```

**MUST:** one callee `+0x10` static observation with caller contexts `kind==1`, `kind==2`, and, once installed, an unconstrained alternative. Interprocedural guards bind to the **same semantic subject/path**, not just two unrelated SSA varnodes holding numerically equal constants. **MUST NOT:** AND 1 and 2, claim kind has only two values, or force a base/derived C++ relationship.

### S1.6 Constructor writes a discriminator; intervening calls may kill it

```cpp
struct fx_KindHolder { u32 kind; u32 pad; u64 value; };
void fx_init_kind(fx_KindHolder* p) {
    write32((addr)p + 0x00, 1);
    observe64(read64((addr)p + 0x08)); // Current kind == 1, if no intervening kill.
}
void fx_conditional_reset(fx_KindHolder* p, bool overwrite) {
    write32((addr)p + 0x00, 1);
    if (overwrite) write32((addr)p + 0x00, 2);
    observe64(read64((addr)p + 0x08)); // Kind may be 1 or 2, not must 1.
}
void fx_mutating_call(fx_KindHolder* p) {
    write32((addr)p + 0x00, 1);
    unknown_external((addr)p); // May change +0x00.
    observe64(read64((addr)p + 0x08)); // Historical assignment != current proof.
}
void fx_non_alias_call(fx_KindHolder* p, addr unrelated) {
    write32((addr)p + 0x00, 1);
    // Only a special fixture call-effect contract may prove no modification of p.
    fx_proven_no_clobber(unrelated);
    observe64(read64((addr)p + 0x08));
}
```

**MUST:** distinguish local control guard, historical comparison, post-STORE state, and current state at the access. Across blocks do not drop a valid value just because a BB boundary is crossed; do not preserve it after a may-alias write/unknown call. `fx_proven_no_clobber` is a machine effect profile installed in fixture metadata, NOT recognized by name.

### S1.7 Inequality, ranges, masks, negated branches, and mutually exclusive alternatives

```cpp
struct fx_State { u32 bits; u32 type; u64 a; u64 b; u64 c; u64 impossible; };
void fx_guard_matrix(fx_State* p) {
    u32 type = read32((addr)p + 0x04);
    if (type != 1) observe64(read64((addr)p + 0x08));
    if (type >= 3 && type <= 7) observe64(read64((addr)p + 0x10));
    if ((read32((addr)p + 0x00) & 0x08) != 0) observe64(read64((addr)p + 0x18));
    if (type == 1 && type == 2) observe64(read64((addr)p + 0x20)); // Infeasible.
}
void fx_guard_from_other_object(fx_State* p, fx_State* q) {
    if (read32((addr)q + 4) == 7)
        observe64(read64((addr)p + 8)); // Guard is about q, NOT p.
}
```

**MUST:** preserve `NE`, unsigned/signed comparator semantics, mask predicates, and subject identity. **MUST NOT:** interpret `!=1` as variant 1, infer `p.type==7` from a guard on q, or emit feasible evidence from provably contradictory conditions at the same unmodified epoch. Add signed comparison and bitwidth-truncation variants.

### S1.8 Discriminator is not necessarily a subclass marker

```cpp
struct fx_PacketHeader { u16 length; u16 opcode; };
struct fx_PacketA { fx_PacketHeader h; u32 payload_a; };
struct fx_PacketB { fx_PacketHeader h; u64 payload_b; };
void fx_parse_packet(addr bytes) {
    u16 opcode = read16(bytes + 0x02);
    if (opcode == 5) observe32(read32(bytes + 0x04));
    if (opcode == 6) observe64(read64(bytes + 0x04));
}
```

**MUST:** conditional overlapping layout candidates. **MUST NOT:** report C++ inheritance, vptr, polymorphism, or proof that the packet was allocated as a class. Include tagged `union` and network-buffer alternatives with indistinguishable Low P-code.

---
## 6. S1 — Structs, pointers, arrays, aliasing and scalar field types

### S1.9 Embedded-by-value object versus pointer-referenced object

```cpp
struct fx_Vec3 { f32 x; f32 y; f32 z; f32 pad; }; // 16 bytes
struct fx_Transform { fx_Vec3 position; fx_Vec3 rotation; }; // 32 bytes
struct fx_TransformOwner {
    u64 id;                   // +0x00
    fx_Transform inline_tx;   // +0x08: EMBEDDED BY VALUE
    fx_Transform* heap_tx;    // +0x28: POINTER TO ANOTHER OBJECT
};

void fx_by_value_vs_pointer(fx_TransformOwner* p) {
    // Actual machine arithmetic is (p+0x08)+0x10+0x04 = p+0x1c.
    observe_f32(*((f32*)((addr)p + 0x08 + 0x10 + 0x04)));
    // This extra LOAD is a pointer dereference. It is NOT p+0x28+0x14.
    fx_Transform* t = (fx_Transform*)read64((addr)p + 0x28);
    observe_f32(*((f32*)((addr)t + 0x10 + 0x04)));
}
void fx_call_on_embedded(fx_TransformOwner* p) {
    fx_use_transform((fx_Transform*)((addr)p + 0x08));
}
void fx_use_transform(fx_Transform* t) {
    observe_f32(*((f32*)((addr)t + 0x10)));
}
```

**MUST:** `inline_tx` has a nested-by-value subobject candidate at `+0x08`, with aggregate offsets reversible to the parent; `heap_tx` is a pointer-valued field at `+0x28`, whose pointee uses a distinct address path. Callsite actual `p+8` binds callee's base `t` using an **address-subobject transform**, not identical pointer bits. **MUST NOT:** conflate the two `fx_Transform` instances, flatten pointer dereferences, or assume nested-by-value source-language nesting from one addition alone (hypothesis only).

### S1.10 Two or three-level pointer chase, cycles and null branches

```cpp
struct fx_Link {
    fx_Link* next;        // +0x00
    fx_Link* previous;    // +0x08
    u64 value;            // +0x10
};
struct fx_World {
    fx_Link* head;        // +0x00
    fx_Link* last;        // +0x08
};
void fx_link_walk(fx_World* w) {
    fx_Link* n = w->head;
    for (u32 k = 0; n != nullptr && k < 64; ++k) {
        observe64(n->value);
        n = n->next; // Identity/type may recur; dataflow may have PHI cycle.
    }
    if (w->last) observe64(w->last->value);
}
void fx_link_splice(fx_Link* a, fx_Link* b) {
    a->next = b;
    b->previous = a;
}
```

**MUST:** separate slot, pointee, and object identity. Terminate even if `n->next == n` or `a == b`; retain path/provenance with bounded pointer depth. **MUST NOT:** declare all nodes of a linked list one runtime object or duplicate a class per traversal iteration.

### S1.11 Arrays of structs, multidimensional arrays and struct-of-arrays

```cpp
struct fx_Particle {
    f32 x;           // +0
    f32 y;           // +4
    f32 z;           // +8
    u32 flags;       // +12; sizeof = 16
};
struct fx_ParticleBatch {
    u32 count;        // +0x00
    u8 pad[12];       // +0x04..+0x0f
    fx_Particle elements[32]; // +0x10; stride 16
};
struct fx_ParticleSOA {
    u32 count;
    f32* xs;         // canonical fixture offset +0x08
    f32* ys;         // +0x10
    f32* zs;         // +0x18
};
struct fx_Grid { fx_Particle cells[4][8]; }; // row stride 8*16 = 128

void fx_batch_access(fx_ParticleBatch* b, u32 i) {
    if (i < b->count && i < 32) {
        addr element = (addr)b + 0x10 + (u64)i * 16;
        observe_f32(*(f32*)(element + 8));
        write32(element + 12, read32(element + 12) | 1);
    }
}
void fx_grid_access(fx_Grid* g, u32 row, u32 column) {
    if (row < 4 && column < 8)
        observe_f32(*(f32*)((addr)g + (u64)row*128 + (u64)column*16 + 4));
}
void fx_soa_access(fx_ParticleSOA* b, u32 i) {
    if (i < b->count) {
        observe_f32(b->xs[i]);
        observe_f32(b->ys[i]);
        observe_f32(b->zs[i]);
    }
}
```

**MUST:** affine equations with base displacement, independent index terms and correct strides. **MUST NOT:** classify SOA `xs/ys/zs` as one contiguous array of 16-byte `fx_Particle`, invent bounds without the comparisons, or attach `elements[i].flags` to `ParticleBatch+12` globally. Introduce `i*16` generated via `INT_LEFT i,4`, and compiler-strength-reduced `((i<<2)+i)*?` in variants; normalize only provably equivalent bit-vector expressions.

### S1.12 Packed struct, overlapping accesses, bitfields and tagged union

```cpp
// Physical layout supplied by fixture metadata; no reliance on host #pragma pack.
struct fx_PackedWire {
    u8 opcode;             // +0
    u16 size_le;           // +1; deliberately unaligned
    u8 flags;              // +3
    u32 payload_bits;      // +4
};
struct fx_OverlappedValue {
    u64 raw;               // +0, width 8
    // Hypothetical alternatives at the same bytes:
    // low u32: +0 width 4; high u32: +4 width 4; f64 view: +0 width 8
};
void fx_packed_read(addr p) {
    u8 kind = read8(p);
    u16 len = read16(p+1);
    u8 state = (read8(p+3) >> 2) & 7; // bitfield-like: bits 2..4
    observe32((u32)kind + (u32)len + (u32)state);
    observe64(read64(p+0)); // Overlaps multiple smaller fields intentionally.
}
void fx_union_views(addr p, bool as_float) {
    if (as_float) observe64(read64(p));
    else {
        observe32(read32(p));
        observe32(read32(p+4));
    }
}
```

**MUST:** preserve byte-span overlap, endianness, unaligned access, masked bit ranges, conditional interpretations. **MUST NOT:** silently choose a single size-8 field and erase other observations, infer a union without evidence, or classify `read64(p)` as necessarily a standalone 64-bit source field.

### S1.13 Scalar type constraints: float, pointer, integer, signedness, vector

```cpp
struct fx_NumericRecord {
    u32 raw_flags;    // +0
    f32 mass;         // +4
    f64 velocity;     // +8
    addr payload;     // +0x10
};
void fx_numeric_uses(fx_NumericRecord* p) {
    u32 flags = read32((addr)p + 0);
    f32 mass = *(f32*)((addr)p + 4);
    f64 vel  = *(f64*)((addr)p + 8);
    observe_f32(mass * 9.81f); // Floating-point P-code evidence.
    observe64((u64)(vel + 1.5));
    if ((i32)flags < 0) observe32(flags); // Signed compare is use evidence.
    if (flags > 7) observe32(flags);      // Unsigned compare at other use.
    if (read64((addr)p + 0x10) != 0)
        observe32(read32(read64((addr)p + 0x10) + 4));
}
void fx_numeric_simd(addr p) {
    // A 128-bit SIMD LOAD covers a contiguous 16-byte span, potentially
    // multiple source fields; SIMD op shape is machine evidence only.
    vec128 lanes = load128(p + 0x20);
    observe_vector(lanes);
}
```

**MUST:** exact access spans and operation-derived scalar candidates; a pointer candidate for `payload` from downstream dereference. **MUST NOT:** infer source declaration signedness from one signed comparison, label every 64-bit load a pointer, or turn a 128-bit load into an invented homogeneous `vec4` without stronger evidence. Include SIMD lane extraction and `SUBPIECE` in raw P-code variants.

### S1.14 Partial registers, truncated pointer arithmetic and ABI stack ports

```cpp
struct fx_Wide { u64 marker; u8 state; u8 padding[7]; u64 payload; };
void fx_partial_register_path(fx_Wide* p) {
    // The actual Low P-code deliberately writes AL/EAX or partial register
    // slices between copies; machine byte ranges decide whether p survives.
    observe64(read64((addr)p + 0x10));
}
void fx_stack_param_method(u64 a, u64 b, u64 c, u64 d, fx_Wide* fifth) {
    observe64(read64((addr)fifth + 0x10));
}
void fx_stack_param_caller(fx_Wide* p) {
    fx_stack_param_method(1,2,3,4,p);
}
```

**MUST:** demonstrate Win64 caller `[RSP+0x20]` → callee `[RSP+0x28]` under the declared entry-SP coordinate convention; distinguish scalar byte writes and whole-register zero-extension rules if specified. **MUST NOT:** treat an `EAX` write as preserving unrelated high 32 bits of `RAX`, or assume a register location is a formal argument without demanded-input evidence. Add XMM argument and hidden sret-pointer variants with explicit machine profiles.

### S1.15 Global, TLS and stack objects; addresses do not mean heap classes

```cpp
struct fx_GlobalConfig { u32 revision; u32 flags; u64 timestamp; };
static fx_GlobalConfig fx_global_cfg;
thread_local fx_GlobalConfig fx_tls_cfg;
void fx_global_reader() { observe64(fx_global_cfg.timestamp); }
void fx_tls_writer() { fx_tls_cfg.flags = 3; }
void fx_stack_local() {
    fx_GlobalConfig local{};
    local.flags = 1;
    observe32(local.flags);
}
void fx_borrow_stack(addr stack_ptr) { observe64(read64(stack_ptr + 8)); }
```

**MUST:** track address-space/region/origin and lifetimes where available. **MUST NOT:** merge three owners because their layouts match, or classify stack slots/register spills as fields of a heap object's `this` pointer. Test SP realignment, frame-pointer omission, stack-slot reuse and escaped stack address.

### S1.16 Same offset, same shape, different semantic types

```cpp
struct fx_DecoyAccount { u64 id; u32 state; u32 pad; u64 balance; };
struct fx_DecoyCar     { u64 id; u32 state; u32 pad; u64 mileage; };
void fx_account_use(fx_DecoyAccount* a) { observe64(a->balance); }
void fx_car_use(fx_DecoyCar* c)         { observe64(c->mileage); }
void fx_generic_print(void* p)        { observe64(read64((addr)p)); }
void fx_decoy_dispatch(fx_DecoyAccount* a, fx_DecoyCar* c) {
    fx_generic_print(a);
    fx_generic_print(c);
}
```

**MUST:** preserve distinct provenance/source candidate origins; grouping by layout shape alone is only similarity evidence. **MUST NOT:** merge Account and Car into a single proven `SameType` simply because both have `id@0`, `state@8`, another `u64@0x10`, or share a `void*` utility function. The same negative expectation applies when either type is passed through `PHI`.

---

## 7. S2 — Real virtual methods, manual vfptr layout and CALLIND

This is a **mandatory new centerpiece**. Unlike the original two-tag fixture, it must exercise actual indirect virtual method dispatch. The suite must distinguish **a source-level virtual class**, **the concrete ABI-level vtable memory**, and **what the analyzer can infer**. A virtual call target set alone does not prove the original C++ class name.

### S2.1 Source-oracle virtual class family (all are structs)

```cpp
// Source-intent oracle ONLY. Actual machine layouts are defined below.
struct fx_VirtualEntity {
    virtual ~fx_VirtualEntity();
    virtual u64 update(u32 delta) = 0;      // virtual function
    virtual fx_VirtualEntity* get_self();   // virtual covariant-return candidate
    u64 id;
    u32 kind;
    u32 flags;
    addr child;
};
struct fx_VirtualVehicle : fx_VirtualEntity {
    u64 speed;
    u64 update(u32 delta) override;         // overrides virtual slot
    fx_VirtualVehicle* get_self() override; // covariant return
};
struct fx_VirtualPed : fx_VirtualEntity {
    u32 stamina;
    u32 pose;
    u64 update(u32 delta) override;
    fx_VirtualPed* get_self() override;
};
```

For deterministic Low P-code, use this **declared canonical memory image** rather than whatever layout the host compiler happens to choose:

```cpp
struct fx_VirtualEntityImage {
    addr vfptr;         // +0x00: pointer to the active vtable
    u64 id;             // +0x08
    u32 kind;           // +0x10
    u32 flags;          // +0x14
    addr child;         // +0x18
};                         // 0x20 bytes
struct fx_VehicleImage {
    fx_VirtualEntityImage base; // +0x00
    u64 speed;                  // +0x20
};
struct fx_PedImage {
    fx_VirtualEntityImage base; // +0x00
    u32 stamina;                // +0x20
    u32 pose;                   // +0x24
};
struct fx_VirtualSlotTable {
    codeptr deleting_destructor; // vtable+0x00
    codeptr update;              // vtable+0x08
    codeptr get_self;            // vtable+0x10
};

// Fixture metadata: table storage is read-only image memory.
// These are realistic *fixture-defined* ABI records, not universal MSVC rules.
fx_VirtualSlotTable VT_ENTITY = {
    fx_entity_dtor, fx_entity_update_or_purecall, fx_entity_self
};
fx_VirtualSlotTable VT_VEHICLE = {
    fx_vehicle_dtor, fx_vehicle_update, fx_vehicle_self
};
fx_VirtualSlotTable VT_PED = {
    fx_ped_dtor, fx_ped_update, fx_ped_self
};
```

### S2.2 Concrete constructor + two virtual calls

```cpp
fx_VehicleImage* fx_vehicle_vctor(fx_VehicleImage* self) {
    // Base construction phase: writes base-class vptr temporarily.
    write64((addr)self + 0x00, (addr)&VT_ENTITY);
    write64((addr)self + 0x08, 0xABC);
    write32((addr)self + 0x10, 1);
    // Derived construction phase installs concrete vtable.
    write64((addr)self + 0x00, (addr)&VT_VEHICLE);
    write64((addr)self + 0x20, 0x100);
    return self;
}
fx_PedImage* fx_ped_vctor(fx_PedImage* self) {
    write64((addr)self + 0x00, (addr)&VT_ENTITY);
    write32((addr)self + 0x10, 2);
    write64((addr)self + 0x00, (addr)&VT_PED);
    write32((addr)self + 0x20, 70);
    return self;
}
u64 fx_vehicle_update(fx_VehicleImage* self, u32 delta) {
    u64 speed = read64((addr)self + 0x20);
    write64((addr)self + 0x20, speed + delta);
    return read64((addr)self + 0x08);
}
u64 fx_ped_update(fx_PedImage* self, u32 delta) {
    u32 stamina = read32((addr)self + 0x20);
    write32((addr)self + 0x20, stamina > delta ? stamina - delta : 0);
    return read64((addr)self + 0x08);
}
u64 fx_call_virtual_update(fx_VirtualEntityImage* self, u32 delta) {
    addr vt = read64((addr)self + 0x00);
    codeptr fn = (codeptr)read64(vt + 0x08);
    // No direct call target is embedded in this CALLIND instruction.
    // The target-overlay initially has unknown remainder, then receives
    // vehicle_update and ped_update as separate candidate targets.
    return call_indirect_u64(fn, self, delta);
}
void fx_virtual_dispatch_driver(fx_VehicleImage* v, fx_PedImage* p) {
    fx_vehicle_vctor(v);
    fx_ped_vctor(p);
    u64 a = fx_call_virtual_update(&v->base, 3); // exact callsite A
    u64 b = fx_call_virtual_update(&p->base, 5); // exact callsite B
    observe64(a + b);
}
```

**Expected machine graph:** `LOAD(self+0) → LOAD(vfptr+0x08) → CALLIND`, with an actual Win64 `this` argument binding, return through `RAX`, and matching callers. On candidate installation, `CALLIND` may lead to distinct method bodies whose receiver fields differ.

**MUST:** identify vfptr field candidate at `+0`, vtable slot stride 8 at the read-only table, candidate slots/functions, constructor vfptr-store order, caller-specific target/method field evidence where justified. **MUST NOT:** infer an exact vtable target before the overlay/evidence resolves it; treat a vtable entry as an ordinary instance field; assume all callers are the same runtime object; classify temporary base vptr as proof that the final constructed object has only the base type.

### S2.3 Virtual call through returned pointer, with two different call sites

```cpp
fx_VirtualEntityImage* fx_identity_virtual(fx_VirtualEntityImage* p) { return p; }
void fx_vtable_return_relay(fx_VehicleImage* v, fx_PedImage* p) {
    fx_VirtualEntityImage* a = fx_identity_virtual(&v->base); // callsite #1
    fx_VirtualEntityImage* b = fx_identity_virtual(&p->base); // callsite #2
    observe64(fx_call_virtual_update(a, 10));
    observe64(fx_call_virtual_update(b, 20));
}
```

**MUST:** traverse `actual argument → callee entry → returned RAX → exact caller result → vfptr LOAD → target CALLIND`; retain a single callee DFG, separate contexts and returns. This combines the previous `0x111/0x222` repeated-callsite boundary test with true virtual dispatch.

### S2.4 Read-only vtable evidence versus a convincing false positive

```cpp
struct fx_FakeVptr {
    addr callback_table; // +0x00; looks like vfptr, but this is a regular data table.
    u64 checksum;        // +0x08
};
struct fx_CallbackTable { codeptr callback0; codeptr callback1; };
void fx_use_callback_table(fx_FakeVptr* p) {
    addr table = read64((addr)p + 0);
    codeptr callback = read64(table + 8);
    call_indirect_void(callback, p);
}
```

**MUST:** recover possible indirect function-pointer table, call targets and dataflow. **MUST NOT:** declare *proven compiler-generated C++ vtable*, polymorphic inheritance, or virtual destructor from the shape alone. A callback table is byte-for-byte consistent with some virtual-dispatch patterns until additional evidence appears.

### S2.5 Multiple vtables can share one implementation

```cpp
u64 fx_shared_noop_update(addr self, u32 dt) { return read64(self + 8) + dt; }
fx_VirtualSlotTable VT_SIBLING_A = { fx_a_dtor, fx_shared_noop_update, fx_a_self };
fx_VirtualSlotTable VT_SIBLING_B = { fx_b_dtor, fx_shared_noop_update, fx_b_self };
void fx_two_tables_one_code(addr a, addr b) {
    write64(a, (addr)&VT_SIBLING_A);
    write64(b, (addr)&VT_SIBLING_B);
}
```

**MUST NOT:** merge the vtables/types merely because slot 1 targets the same code, or infer distinct virtual functions when two slots legitimately share a body. Distinguish *table identity*, *slot identity*, *function implementation identity* and *candidate source type*.

---

## 8. S2 — Multiple inheritance, secondary vfptr and adjusting thunks

### S2.6 Canonical two-base layout

```cpp
// Source-intent source model; both bases have virtual methods.
struct fx_IActor {
    virtual u64 get_id() = 0;
    virtual ~fx_IActor();
    u64 id;
};
struct fx_ICombatant {
    virtual u64 get_health() = 0;
    virtual ~fx_ICombatant();
    u32 faction;
};
struct fx_MIEnemy : fx_IActor, fx_ICombatant {
    u64 health;
    u64 get_id() override;
    u64 get_health() override;
};

// Explicit fixture memory image (independent of compiler layout decisions).
struct fx_PrimaryImage { addr vfptr; u64 id; };              // size 0x10
struct fx_SecondaryImage { addr vfptr; u32 faction; u32 pad; }; // size 0x10
struct fx_MIEnemyImage {
    fx_PrimaryImage primary;     // +0x00
    fx_SecondaryImage secondary; // +0x10 : SECOND VFptr
    u64 health;                  // +0x20
};
struct fx_PrimaryTable { codeptr get_id; codeptr destroy; };
struct fx_SecondaryTable { codeptr get_health_thunk; codeptr destroy_thunk; };
fx_PrimaryTable VT_MI_PRIMARY = { fx_enemy_get_id, fx_enemy_primary_dtor };
fx_SecondaryTable VT_MI_SECONDARY = {
    fx_enemy_secondary_get_health_thunk, fx_enemy_secondary_dtor_thunk
};

fx_MIEnemyImage* fx_mi_constructor(fx_MIEnemyImage* p) {
    write64((addr)p + 0x00, (addr)&VT_MI_PRIMARY);
    write64((addr)p + 0x10, (addr)&VT_MI_SECONDARY);
    write64((addr)p + 0x20, 200);
    return p;
}
u64 fx_enemy_get_health(fx_MIEnemyImage* complete_this) {
    return read64((addr)complete_this + 0x20);
}
u64 fx_enemy_secondary_get_health_thunk(fx_SecondaryImage* secondary_this) {
    // This adjustment is essential: secondary_this = complete_this + 0x10.
    fx_MIEnemyImage* complete_this =
        (fx_MIEnemyImage*)((addr)secondary_this - 0x10);
    return fx_enemy_get_health(complete_this);
}
u64 fx_call_secondary_virtual(fx_SecondaryImage* base) {
    addr vt = read64((addr)base + 0x00);
    codeptr fn = read64(vt + 0x00);
    return call_indirect_u64(fn, base);
}
void fx_mi_driver(fx_MIEnemyImage* e) {
    fx_mi_constructor(e);
    fx_SecondaryImage* combat_view = (fx_SecondaryImage*)((addr)e + 0x10);
    observe64(fx_call_secondary_virtual(combat_view));
}
```

**MUST:** recover separate vfptr candidates at complete-object offsets `+0x00` and `+0x10`, secondary-subobject receiver rebase `this-0x10`, and final `health@+0x20` of the *complete* object. **MUST NOT:** infer that `secondary_this` points to a different allocation, put `health@+0x10` on an unrelated secondary type unconditionally, or union secondary and complete-object pointer **bits**. Record `SubobjectAt(+0x10)` rather than `ExactBits`.

**Extra variants:** reversed base order; empty second base; negative `this` adjustment; virtual slot override in both primary/secondary tables; a thunk that tail-jumps instead of CALL; a thunk with two sequential adjustments; an optimizer that inlines the thunk into target callsite.

### S2.7 Covariant return pointer adjustment

```cpp
// Source contract: virtual method returns a base pointer. Override returns
// a more derived pointer, which may require an ABI return-adjustment thunk.
fx_MIEnemyImage* fx_enemy_self_complete(fx_MIEnemyImage* p) { return p; }
fx_SecondaryImage* fx_enemy_self_as_secondary_thunk(fx_SecondaryImage* second) {
    fx_MIEnemyImage* complete = (fx_MIEnemyImage*)((addr)second - 0x10);
    fx_MIEnemyImage* returned = fx_enemy_self_complete(complete);
    return (fx_SecondaryImage*)((addr)returned + 0x10);
}
void fx_covariant_caller(fx_SecondaryImage* s) {
    fx_SecondaryImage* returned = fx_call_virtual_self_secondary(s);
    observe32(read32((addr)returned + 0x08)); // Secondary faction at +0x08
}
```

**MUST:** outgoing return represents the adjusted secondary pointer and flows to the **correct** caller continuation. **MUST NOT:** treat the pre-adjustment complete-object pointer as equal bits to the returned secondary pointer or offset its fields relative to the wrong origin. Add a `nullptr` return: do not perform pointer adjustment on a null return if actual machine thunk guards against it.

---

## 9. S2 — Virtual inheritance and shared virtual base (mandatory)

### S2.8 Diamond inheritance: source declaration and explicit vbptr model

```cpp
// Real C++ language concept; retain all source declarations as `struct`.
struct fx_VBase {
    virtual u64 base_value() = 0;
    virtual ~fx_VBase();
    u64 base_state;
};
struct fx_VLeft : virtual fx_VBase {
    virtual u64 left_action();
    u64 left_value;
};
struct fx_VRight : virtual fx_VBase {
    virtual u64 right_action();
    u64 right_value;
};
struct fx_VDiamond : fx_VLeft, fx_VRight {
    u64 own_value;
    u64 base_value() override;
    u64 left_action() override;
    u64 right_action() override;
};

// Canonical MSVC-like fixture *image*, not a universal ABI declaration.
// Offsets deliberately fixed for testing; vbtable entries are signed i32.
struct fx_VLeftImage  { addr vfptr; addr vbptr; u64 left_value; };  // 0x18
struct fx_VRightImage { addr vfptr; addr vbptr; u64 right_value; }; // 0x18
struct fx_VBaseImage  { addr vfptr; u64 base_state; };             // 0x10
struct fx_VDiamondImage {
    fx_VLeftImage left;     // +0x00
    fx_VRightImage right;   // +0x18
    u64 own_value;          // +0x30
    u64 reserved;           // +0x38
    fx_VBaseImage shared;   // +0x40; ONE shared virtual base
};
// Two distinct signed displacement tables resolve the SAME virtual-base address.
// By convention in this fixture, vbptr offset is the origin for each displacement.
// Left vbptr is at complete +0x08: 0x40 - 0x08 == +0x38.
// Right vbptr is at complete +0x20: 0x40 - 0x20 == +0x20.
const i32 VB_LEFT[]  = { 0, +0x38 };
const i32 VB_RIGHT[] = { 0, +0x20 };

addr fx_vbase_from_left(fx_VLeftImage* left) {
    addr vbptr_location = (addr)left + 0x08;
    addr vbtable = read64(vbptr_location);
    i32 signed_delta = (i32)read32(vbtable + 4);
    return vbptr_location + (i64)signed_delta;
}
addr fx_vbase_from_right(fx_VRightImage* right) {
    addr vbptr_location = (addr)right + 0x08;
    addr vbtable = read64(vbptr_location);
    i32 signed_delta = (i32)read32(vbtable + 4);
    return vbptr_location + (i64)signed_delta;
}
void fx_virtual_base_driver(fx_VDiamondImage* d) {
    addr left_vbase  = fx_vbase_from_left(&d->left);
    addr right_vbase = fx_vbase_from_right(&d->right);
    observe64(read64(left_vbase + 0x08));
    write64(right_vbase + 0x08, 0xBEEF);
    // Both paths address complete-object +0x48 under this fixture table.
}
```

**MUST:** model dynamic/symbolic virtual-base displacement via vbptr→vbtable→signed offset; the **two pointers may resolve to one shared subobject** under table-content evidence. `left` and `right` are different subobjects, and neither is the shared base. **MUST NOT:** hard-code source-level virtual-base layout for unrelated binaries; assume a vbptr/vbtable exists on all ABIs; flatten arbitrary `LOAD` chains to constant offsets without actual table evidence; infer two duplicated `fx_VBase` objects.

**Required variants:** swap/order bases and nonzero subobject offsets; change table data while preserving code; negative signed delta; vbptr points to unknown external table (keep symbolic/Unknown); diamond's virtual-base field loaded through a virtual function call; constructor writes vbptrs at different phases; call through `VLeft*`, `VRight*`, and `VBase*` producing distinct receiver addresses but shared complete object.

### S2.9 Virtual destructor, construction/destruction vptr transitions

```cpp
void fx_construct_derived_image(fx_VehicleImage* p) {
    write64((addr)p+0, (addr)&VT_ENTITY);  // Base construction.
    fx_base_constructor_body(&p->base);
    write64((addr)p+0, (addr)&VT_VEHICLE); // Derived now active.
    write64((addr)p+0x20, 90);
}
void fx_destroy_derived_image(fx_VehicleImage* p) {
    write64((addr)p+0, (addr)&VT_VEHICLE); // Derived destructor phase.
    fx_vehicle_cleanup(p);
    write64((addr)p+0, (addr)&VT_ENTITY);  // Base destructor phase.
    fx_base_cleanup(&p->base);
    fx_deallocate(p);
}
void fx_virtual_delete(fx_VirtualEntityImage* p) {
    if (p) {
        addr vt = read64((addr)p);
        codeptr deleting_dtor = read64(vt + 0x00);
        call_indirect_void(deleting_dtor, p, /*deleting flag*/1);
    }
}
```

**MUST:** distinguish vptr STORE chronology, evidence for table writes, possible virtual destructor slot, and calls/nonreturn/deallocation effects. **MUST NOT:** declare that an object is simultaneously two distinct dynamic classes solely because constructors/destructors install multiple vptrs; misinterpret the final destructor's base vptr as the object's live runtime type after deallocation; keep stale object-state facts across deallocation and address reuse.

### S2.10 RTTI/vtable metadata and differing ABI models

```cpp
struct fx_RttiDescriptor { addr signature; addr type_name; addr hierarchy; };
struct fx_VTableWithRtti {
    addr rtti_pointer_at_minus_one; // image memory immediately before slot zero
    codeptr slots[3];
};
void fx_rtti_probe(addr object) {
    addr vt = read64(object);
    addr possible_rtti = read64(vt - 8);
    observe64(possible_rtti);
}
```

**MUST:** preserve `vt-8` table metadata access, its read-only address-space provenance, and treat RTTI recognition as ABI-specific optional extra evidence. MSVC `CompleteObjectLocator` and Itanium ABI `offset-to-top`/typeinfo layouts **must have separately declared schemas**; they are not interchangeable. **MUST NOT:** demand RTTI for every virtual class, identify arbitrary `vt[-1]` as a definite RTTI structure, or use source labels to resolve the table.

### S2.11 Virtual calls after compiler devirtualization/inlining

```cpp
void fx_known_concrete_call(fx_VehicleImage* v) {
    // Source-level: v->update(7). Compiler may emit direct call or inline body.
    observe64(fx_vehicle_update(v, 7));
}
void fx_known_concrete_inlined(fx_VehicleImage* v) {
    u64 before = read64((addr)v + 0x20);
    write64((addr)v + 0x20, before + 7);
}
```

**MUST:** recover identical field evidence for direct/indirect/inlined implementations when machine observations warrant it. **MUST NOT:** infer that an inlined body contained a virtual dispatch unless there is independent vtable/call evidence. Add a thunk-only direct call and dead-code-eliminated variant to challenge source-level assumptions.

---
## 10. S3 — Hard interprocedural and hostile class-recovery cases

### S3.1 Indirect call with target set added, removed, and unknown remainder

```cpp
struct fx_ActionCtx { u64 id; u32 kind; u32 pad; u64 a; u64 b; };
void fx_action_A(fx_ActionCtx* p) {
    observe64(read64((addr)p + 0x10));
}
void fx_action_B(fx_ActionCtx* p) {
    observe64(read64((addr)p + 0x18));
}
void fx_action_C(fx_ActionCtx* p) {
    write32((addr)p + 0x08, 3);
    observe64(read64((addr)p + 0x10));
}
void fx_dynamic_action_dispatch(fx_ActionCtx* p, codeptr fn) {
    call_indirect_void(fn, p); // One static CALLIND.
    observe64(read64((addr)p + 0x00));
}
```

Perform target-overlay revisions, **without rebuilding the caller's local SSA**:

```text
T0: targets={},             residual_unknown=true
T1: targets={action_A},     residual_unknown=true
T2: targets={action_A,B},   residual_unknown=true
T3: targets={action_B,C},   residual_unknown=true
T4: targets={action_B,C},   residual_unknown=false
T5: targets={action_B},     residual_unknown=false
T6: targets={},             residual_unknown=true
```

**MUST:** add/retract contextual evidence from selected target bodies, preserve stable independent supports, invalidate proofs of non-mutation when action_C becomes possible, and downgrade completeness when residual unknown exists. **MUST NOT:** invent `p+0x18` before B is installed; leave A's unique evidence after removal; conclude `kind==3` must hold merely because C is one candidate; rebuild any unchanged local machine graph because only candidate targets changed.

### S3.2 Virtual CALLIND shares an implementation with an ordinary function pointer

```cpp
struct fx_Task { addr callback; u64 value; };
void fx_universal_handler(void* p) { observe64(read64((addr)p + 8)); }
void fx_call_as_callback(fx_Task* p) {
    codeptr cb = read64((addr)p);
    call_indirect_void(cb, p);
}
void fx_call_as_virtual(fx_VirtualEntityImage* p) {
    addr vt = read64((addr)p);
    codeptr fn = read64(vt + 8);
    call_indirect_void(fn, p);
}
```

**MUST:** handle function implementation reuse while preserving the two distinct receiver/slot paths. **MUST NOT:** merge `fx_Task` and `fx_VirtualEntity` because the same code address is a potential target for both, nor identify the `Task.callback` scalar as a vfptr unconditionally.

### S3.3 Callback passes an object through an opaque library

```cpp
struct fx_CallbackUser { u64 id; u64 payload; };
void fx_registered_callback(fx_CallbackUser* context, u32 event) {
    if (event == 1) observe64(read64((addr)context + 0x08));
}
void fx_register_callback(fx_CallbackUser* p) {
    // Writes callback pointer and context into opaque external registry.
    external_register(fx_registered_callback, p);
}
void fx_dispatch_external_event(u32 event) {
    external_dispatch(event); // May invoke callback later, not necessarily now.
}
```

**MUST:** without a modeled callback/registry relation, maintain the unknown external boundary; with a separately installed callback-edge hypothesis, propagate only supported context/pointer binding and event guard. **MUST NOT:** infer that all external callbacks execute immediately or bind every callback context to every registered object.

### S3.4 Nested allocation, object pooling, and reuse of the same address

```cpp
struct fx_PoolEntry { addr vptr; u32 generation; u32 state; u64 value; };
addr fx_allocate_slot(u32 index) { return POOL_BASE + (u64)index * 0x20; }
void fx_pool_reuse(u32 index, u32 new_generation) {
    addr p = fx_allocate_slot(index);
    write64(p + 0, (addr)&VT_VEHICLE);
    write32(p + 8, new_generation);
    fx_destroy_slot(p);
    // Reuse the exact address after the previous object lifetime ends.
    write64(p + 0, (addr)&VT_PED);
    write32(p + 8, new_generation + 1);
}
```

**MUST:** recognize lifetime/reinitialization evidence and competing interpretations across memory epochs. **MUST NOT:** conclude Vehicle and Ped are one source type simply because the allocation address and offset overlap, or keep the destroyed object's type as a current invariant. Pool index scale is an array-like slot address, not necessarily a field offset of one allocation.

### S3.5 Pointer tag bits, masked pointers, relative pointers, and compressed handles

```cpp
struct fx_CompressedNode { u32 relative_next; u32 flags; u64 payload; };
struct fx_TaggedPtrOwner { u64 tagged_child; u64 seed; };
void fx_relative_ptr(addr module_base, fx_CompressedNode* node) {
    u32 relative = read32((addr)node + 0);
    addr actual = module_base + (u64)relative;
    observe64(read64(actual + 0x08));
}
void fx_tagged_ptr(fx_TaggedPtrOwner* owner) {
    u64 bits = read64((addr)owner + 0);
    addr real_ptr = bits & ~0x7ULL; // Bottom 3 bits are metadata.
    u64 tags = bits & 0x7ULL;
    if (tags == 3) observe64(read64(real_ptr + 0x10));
}
```

**MUST:** keep pointer-transform evidence and different subject roles. **MUST NOT:** treat tagged raw bits as an exact pointer to the pointee, interpret `module_base + relative` automatically as one struct's huge field offset, or infer type equivalence from a handle-to-pointer arithmetic transformation without evidence.

### S3.6 Vtable slot/function-pointer values are not ordinary object pointers

```cpp
void fx_exercise_code_vs_data(addr object) {
    addr vt = read64(object + 0);
    addr fn = read64(vt + 0x10);
    addr copied_fn = fn;
    call_indirect_void(copied_fn, object);
    observe64(read64(object + 0x18));
}
```

**MUST:** distinguish pointer-to-code (entry in table), pointer-to-data (vfptr), and object base. **MUST NOT:** recover a fictitious instance field `+0x10` from the offset of a function pointer within the vtable.

### S3.7 Indirect branch/jump tables, tail calls, and call-effect barriers

```cpp
void fx_switch_jump_table(fx_ActionCtx* p, u32 selector) {
    // Lower to indirect BRANCH, not CALLIND. Targets are CFG blocks.
    switch (selector) {
        case 0: observe64(read64((addr)p + 0x10)); break;
        case 1: observe64(read64((addr)p + 0x18)); break;
        default: break;
    }
}
u64 fx_tail_forward(fx_ActionCtx* p) {
    return fx_tail_callee(p); // Machine variant is a jump/tailcall, not nested return.
}
u64 fx_tail_callee(fx_ActionCtx* p) {
    return read64((addr)p + 0x10);
}
```

**MUST:** keep `BRANCHIND` jump-table CFG successors distinct from `CALLIND` target functions; retain matching return continuations for tail calls as modeled. **MUST NOT:** create arbitrary vtables from ordinary switch tables or invent a return to a nonexistent tailcall frame.

### S3.8 Exceptions, noreturn, and longjmp-like control flow

```cpp
struct fx_ExceptionState { u64 marker; u64 error; u64 success; };
u64 fx_may_throw(fx_ExceptionState* p, bool error) {
    if (error) throw_exception(read64((addr)p + 8));
    return read64((addr)p + 0x10);
}
void fx_exception_caller(fx_ExceptionState* p, bool error) {
    try {
        observe64(fx_may_throw(p, error));
        write64((addr)p + 0x10, 9);
    } catch (...) {
        write64((addr)p + 0x08, 7);
    }
}
void fx_noreturn_path(fx_ExceptionState* p) {
    if (read64((addr)p) == 0) terminate_process(); // Nonreturning call.
    observe64(read64((addr)p + 0x10));
}
```

**MUST:** distinguish normal and exceptional continuations when CFG explicitly models both; record incomplete coverage when exception transfers are unknown. **MUST NOT:** assume an instruction after a proven non-returning call is reachable, or claim a guard holds across an opaque exception/longjmp boundary.

### S3.9 Indirect writes and alias kills with competing pointer origins

```cpp
struct fx_AliasTarget { u32 kind; u32 pad; u64 value; };
void fx_alias_conflict(fx_AliasTarget* p, fx_AliasTarget* q, bool alias) {
    write32((addr)p + 0, 1);
    if (alias) q = p;
    write32((addr)q + 0, 2); // May overwrite p.kind.
    observe64(read64((addr)p + 8));
}
void fx_unknown_aliasing_store(addr p, addr q) {
    write32(p + 4, 5);
    write32(q + 4, 7); // Without points-to information, p+4 may be clobbered.
    observe64(read64(p + 0x20));
}
```

**MUST:** preserve conditional same-object possibility and memory kill conditions. **MUST NOT:** infer the last observed `p.kind` is definitely 1 unless proven disjoint, or definitely 2 unless aliases are proven. Repeat with 1/2/4-byte overlapping writes and volatile/atomic accesses.

### S3.10 Method takes `this` as a non-first machine input / hidden sret

```cpp
struct fx_LargeReturn { u64 a; u64 b; u64 c; };
struct fx_ReturnOwner { u64 id; u64 x; u64 y; };
fx_LargeReturn fx_method_returns_large(fx_ReturnOwner* self, u32 selector) {
    fx_LargeReturn r;
    r.a = self->id;
    r.b = selector ? self->x : self->y;
    r.c = 0x1234;
    return r; // ABI may use hidden return-buffer pointer, shifting GP arguments.
}
void fx_large_return_user(fx_ReturnOwner* p) {
    fx_LargeReturn out = fx_method_returns_large(p, 1);
    observe64(out.b);
}
```

**MUST:** explicit fixture ABI profile decides physical GP/XMM/stack/sret mapping. The candidate `self` is discovered from use evidence, **not** because a prototype calls it `this`. **MUST NOT:** attach the result-buffer's fields to `self` or treat `RCX` as self if that slot holds a hidden return buffer.

### S3.11 Virtual function pointer overwritten with corrupt or external value

```cpp
void fx_vptr_corruption(fx_VehicleImage* v, addr external_vtable) {
    write64((addr)v + 0, (addr)&VT_VEHICLE);
    if (read32((addr)v + 0x14) & 1)
        write64((addr)v + 0, external_vtable); // Target may be unknown.
    observe64(fx_call_virtual_update(&v->base, 5));
}
```

**MUST:** retain a known VT_VEHICLE alternative plus unknown table/targets. **MUST NOT:** present Vehicle slot targets as exhaustive once an unresolved store can reach the CALLIND.

### S3.12 Guards referring to different memory epochs

```cpp
struct fx_MutableTag { u32 kind; u32 pad; u64 a; u64 b; };
void fx_epoch_guard(fx_MutableTag* p) {
    u32 observed = read32((addr)p + 0);
    if (observed == 1) {
        write32((addr)p + 0, 2);
        observe64(read64((addr)p + 8)); // Branch history observed 1; current kind=2.
        if (read32((addr)p + 0) == 2)
            observe64(read64((addr)p + 0x10));
    }
}
```

**MUST:** distinguish `GuardAtBranch(kind@epoch0==1)` from `FieldStateAtAccess(kind@epoch1==2)`. **MUST NOT:** report an impossible conjunction `kind==1 AND kind==2` on the same memory version or incorrectly reject a reachable access based on predicates from different epochs.

### S3.13 Same vptr pattern, vtable data never written by the analyzed function

```cpp
struct fx_ExternallyConstructed { addr vfptr; u64 state; };
void fx_external_virtual_call(fx_ExternallyConstructed* p) {
    addr vt = read64((addr)p + 0);
    codeptr target = read64(vt + 8);
    call_indirect_void(target, p);
}
```

**MUST:** recognize possible dispatch shape, maintain unknown table and possible target families. **MUST NOT:** invent a constructor/vptr constant just because the called function is virtual-looking, or mark absence of constructor evidence as proof of no virtual type.

### S3.14 Function clones, inlined portions, wrappers and opaque library loops

```cpp
struct fx_CommonThing { u64 id; u32 type; u32 pad; u64 state; };
void fx_cloned_A(fx_CommonThing* p) { observe64(read64((addr)p + 0x10)); }
void fx_cloned_B(fx_CommonThing* p) { observe64(read64((addr)p + 0x10)); }
void fx_wrapper(fx_CommonThing* p) { fx_cloned_A(p); }
void fx_inlined_equivalent(fx_CommonThing* p) {
    observe64(read64((addr)p + 0x10)); // No CALL, same logical field evidence.
}
```

**MUST:** keep separate machine instruction provenance while deduplicating field shape per subject/context when connected. **MUST NOT:** infer identical source methods or same runtime object from code-shape identity alone. Add a huge helper with many `COPY/ADD` operations to detect pathological repeated traversal.

---

## 11. Explicit canonical Low P-code mini-fixtures for the critical mechanisms

The code above defines the **source oracle**. The test plan must go further: include actual **hand-authored canonical Low P-code** for all cases used as release gates. The following are *minimum examples*, not sufficient substitutions for the complete per-case Low P-code. Build these with the project's existing fixture builder, its actual varnode addressing rules, explicit CFG edges, op ordinals, machine profiles, and versioned target overlay.

### 11.1 Virtual method dispatcher, target initially unresolved

```text
Function fx_call_virtual_update; input storage RCX=object base, RDX=delta
B0:
  V1 = COPY RCX:8
  V2 = LOAD ram, V1:8           // Object vfptr at offset 0
  V3 = INT_ADD V2:8, 0x08:8    // Function-table slot 1
  V4 = LOAD ram, V3:8           // Function address, not object field
  RCX:8 = COPY V1:8            // Exact receiver actual
  CALLIND V4:8                 // Target overlay: {}, then {A}, {A,B}
  V5 = <post-call RAX:8>        // Use Global DFG call-effect contract
  RAX:8 = COPY V5:8
  RETURN return_address:8

Machine preconditions:
  one LOAD at (object+0), one LOAD at (vfptr+8), one CALLIND
  caller receiver binds callee exact demanded RCX storage
  return reaches matching caller's post-call RAX, if the effect profile permits
  unknown target residual tracked independently of known candidates
```

### 11.2 Multiple inheritance secondary receiver thunk

```text
Function fx_enemy_secondary_get_health_thunk; input RCX=secondary_this
B0:
  V1 = INT_SUB RCX:8, 0x10:8   // complete_this: not ExactBits(RCX)
  RCX:8 = COPY V1:8
  CALL fx_enemy_get_health
  RAX:8 = <callee RAX effect>
  RETURN return_address:8

Function fx_enemy_get_health; input RCX=complete_this
B0:
  V2 = INT_ADD RCX:8, 0x20:8
  RAX:8 = LOAD ram, V2:8
  RETURN return_address:8

Oracle:
  secondary vfptr at complete+0x10
  complete+0x20 (not secondary+0x20) is health field
  correct source owner from adjusted pointer relation
```

### 11.3 Virtual base via signed vbtable displacement

```text
Function fx_vbase_from_left; input RCX=left_subobject
B0:
  V1:8 = INT_ADD RCX:8, 0x08:8  // Address of vbptr member
  V2:8 = LOAD ram, V1:8         // vbtable pointer
  V3:8 = INT_ADD V2:8, 0x04:8   // vbtable entry
  V4:4 = LOAD ram, V3:8         // signed displacement (signedness in use)
  V5:8 = INT_SEXT V4:4          // sign extend to pointer width
  RAX:8 = INT_ADD V1:8, V5:8    // shared virtual-base address
  RETURN return_address:8

Oracle:
  observed member vbptr at left+0x08
  VB table entry is NOT left field +0x04
  shared base pointer derived by table content, not constant field offset guess
```

### 11.4 PHI, same static callee, disjoint guards

```text
Function fx_merge_and_inspect; input pA, pB, selector
B0:
  cond:1 = INT_EQUAL selector:4, 1:4
  CBRANCH B1, cond:1
B1: // taken
  p1:8 = COPY pA:8
  BRANCH B3
B2: // fallthrough
  p2:8 = COPY pB:8
  BRANCH B3
B3:
  merged:8 = MULTIEQUAL (p1, edge B1->B3), (p2, edge B2->B3)
  a:8 = INT_ADD merged:8, 0x20:8
  value:4 = LOAD ram, a:8
  RETURN return_address:8

Oracle:
  edge-specific owner alternatives (pA under cond, pB under !cond)
  one static LOAD, not owner-object equality
```

### 11.5 Conditional tagged constructor STORE and clobber

```text
Function fx_guard_then_mutate; input RCX=p
B0:
  a:8 = INT_ADD RCX:8, 4:8
  STORE ram, a:8, 1:4
  CBRANCH B1, external_condition:1
B1:
  STORE ram, a:8, 2:4
  BRANCH B2
B2:
  CALLIND opaque_target:8    // may write through p
  b:8 = INT_ADD RCX:8, 0x20:8
  v:8 = LOAD ram, b:8
  RETURN return_address:8

Oracle:
  STORE(1) historical evidence always retained
  post-B1 joins, known current kind may vary by path
  unknown CALL must remove proof of current kind if it may alias p
```

### 11.6 Requirements for hand-authored fixture validity

- **Each CALL/CALLIND**: explicitly specify target-candidate overlay, residual unknown, direct address/target if any, call-effect profile, matching continuation, argument-storage demand, return storage, and ABI variant.
- **Each `MULTIEQUAL`**: use CFG incoming edge **occurrences**, not merely block IDs. Generate deterministic edge identities, including duplicate parallel edges.
- **Each operation**: specify address, P-code ordinal, output width, all operand widths and storage spaces; ensure local SSA is created by the service, not inserted as oracle facts.
- **Each memory observation**: assert actual address computation, memory space, read/write width and conservatively modeled alias effects. Distinguish `LOAD` of vptr, `LOAD` of vtable slot, and memory fields of the receiver.
- **Each virtual call**: provide table bytes/relocations as *machine data*, not as a recovered source type. If target discovery is not part of the test, install candidate targets explicitly and assert the stage boundary.
- **Each constructor/destructor**: ensure separate instruction addresses for vptr writes and their order relative to calls/branches. A C declaration cannot replace this.
- **Every type/field inference**: validate against an independent oracle created from source intent and concrete machine-layout metadata; a hand-authored P-code stream must not silently contradict its source sketch.

---
## 12. Mutation program: prove incremental class recovery is correct

The mega-fixture must be a **sequence of canonical Global DFG snapshots**, not a single static graph. Class recovery is allowed to maintain candidate layouts, relation supports and observations; all of them must be revocable when machine evidence disappears.

### 12.1 Required mutation sequence

| Stage | Mutation | Required change | Forbidden work/result |
|---|---|---|---|
| M0 | Install baseline 28 functions | Preserve 20/20 oracle comparison | Baseline goldens silently overwritten |
| M1 | Install virtual family bodies and read-only vtable image | vfptr/slot/method observations appear | Types inferred from source declarations |
| M2 | Install `fx_call_virtual_update` with `CALLIND` unresolved | Virtual-shaped indirect dispatch and Unknown | Invented resolved target |
| M3 | Add only Vehicle target to `CALLIND`; unknown residual remains | Conditional Vehicle method field evidence | Claim exhaustive class target set |
| M4 | Add Ped target, no machine-body changes | Ped evidence and target alternatives | Rebuild unmodified local DFGs |
| M5 | Remove Vehicle target | Retract unique Vehicle route evidence | Stale Vehicle-only support |
| M6 | Restore Vehicle target using a different callsite | Context matched to new site | Old callsite continuation reused |
| M7 | Add different second receiver object to repeated callsite | Preserve two independent sources | Accidental SameObject union |
| M8 | Add additional `caller kind==3` for common callee | New context and maybe type family candidate | Old Y/Z summary/DFG rebuild |
| M9 | Replace a caller branch from `==1` to `!=1` | Correct guard predicates and support delta | Interpret `!=1` as `==1` |
| M10 | Replace caller with unknown call before guarded access | Existing branch-history evidence; current-state downgrade | Stale tag-is-current proof |
| M11 | Replace callee body: remove `LOAD(+0x20)`, add `LOAD(+0x38)` | Retract `+0x20` support where unique; add `+0x38` | Delete independent sources of `+0x20` |
| M12 | Remove one of two independent supporting LOADs | Retain field if other support survives | Reference-count underflow/stale provenance |
| M13 | Remove final external support feeding recursive SCC | Retract facts whose only proof is cyclic | Self-support phantom fact |
| M14 | Replace multiple-inheritance thunk from `this-0x10` to `this-0x18` | Update adjusted owner mapping and dependencies | Keep incorrect stale `+0x20` mapping |
| M15 | Swap two vbtable displacement values (data-only revision) | Recompute dynamic virtual-base relation | Rebuild unrelated function SSA |
| M16 | Remove destructor target from vtable candidate set | Weaken destructor/proof hypotheses | Assume vtable slots unchanged |
| M17 | Install/remove a function body referenced by known target address | Wake pending edge; unresolved when removed | Duplicate stale function versions |
| M18 | N/A: client-authored type/field proposals are outside the machine-evidence PSM contract | Machine-derived SameType field-slot transport remains covered by `TransportsFieldSlotTypesAcrossMachineSameTypeOwnerViews` | Add proposal-specific rows or mutate the source DFG to emulate a proposal |
| M19 | Cancel a semantic update halfway | Readers continue seeing old complete generation | Expose half-retracted class layout |
| M20 | Reload project and semantic caches | Same canonical results on same inputs | Stale handles bound to recycled node IDs |
| M21 | Replay M1..M20 in different valid orders | Same final canonical semantic content | Insertion-order-dependent type merges |

**Special case: revoking a dynamic target may make evidence less precise but must not delete independently supported raw local observations.** Separate *raw observation existence* from *contextual reachability through a particular callsite* and from *higher-level type grouping*.

### 12.2 Full-rebuild oracle after every change

For each mutation `M_i`, obtain two results:

```text
incremental_result_i = update(previous_semantic_state, change_i)
fresh_result_i       = new_semantic_service(snapshot_of_global_dfg_after_i)
ASSERT Canonicalize(incremental_result_i) == Canonicalize(fresh_result_i)
```

Normalization removes transient storage IDs, iteration order and pool addresses; it **does not erase** candidate certainty, missing/unknown alternatives, callsite provenance, guards, byte spans, or distinct supporting instructions.

Track counters per edit: local DFGs rebuilt, semantic observations scanned, boundary resolvings, visited worklist states, relevant SCCs invalidated, evidence additions/removals, groups that truly split/merge, allocations and RSS. For a pure target-overlay edit, **changed local graph rebuild count must equal 0**; target-specific recomputation is expected.

### 12.3 Acyclic and cyclic fact retraction

```text
Independent supports:
  Local LOAD A -- support1 --┐
                             ├── FieldCandidate(offset=0x20)
  Local LOAD B -- support2 --┘

  Remove A: field remains with support2 only.
  Remove B: field loses support (unless a third independent proof exists).

Recursive self-support:
  External source S → A → B → C → A

  Remove S: rederive affected SCC from surviving external inputs.
  B/C may NOT keep the fact true by cyclicly justifying each other.
```

Reversible connectedness is required for provisional type relations, but a single unconditional Union-Find across all CALL and PHI edges is forbidden. On a proven local identity-edge deletion, rebuild only the affected component, not the unrelated corpus.

---

## 13. Independent oracle schema and explicit positive/negative expectations

A useful fixture **must not** simply count fields. It must test the following machine-grounded semantic distinctions:

```cpp
// Test-only expected-data DTOs; NOT source types fed to recovery.
struct ExpectedAccess {
    SourceOpAnchor op;
    MemorySpace space;
    OwnerPathExpr owner;          // root/subobject/pointer dereference chain
    AddressExpr relative_address; // offset + zero or more index*stride terms
    u16 access_bits;
    AccessRole role;              // READ / WRITE / read-modify-write
    ExpectedPredicate local_guard;
    ExpectedPredicate imported_call_context;
    ExpectedMemoryEpoch epoch;
};
struct ExpectedRelation {
    SubjectAnchor from;
    SubjectAnchor to;
    RelationKind kind;            // ExactBits/SubobjectAt/Contains/PointerTo/
                                  // CallBinding/MayAlias/PossibleSameType/etc.
    ExpectedPredicate applicability;
    Certainty must_or_may_or_heuristic_or_unknown;
};
struct ExpectedRecoveredCandidate {
    SubjectAnchor anchor;
    ExpectedFieldKey field;
    ExpectedPredicate applicability;
    Certainty classification;
    EvidenceSet expected_supports;
};
```

**Always compare: Machine truth vs candidate inference.** For example:

| Scenario | MUST be reported | MAY be inferred | MUST NOT be asserted as proven |
|---|---|---|---|
| `LOAD(p+0x20)` | Access at displacement +0x20, width, source | Candidate struct field | Original C++ field/type/name |
| `CALLIND` through `LOAD(LOAD(p)+8)` | Two LOADs, indirect target use, receiver origin | Virtual call/vtable hypothesis | Definite C++ virtual method without further evidence |
| Constructor writes `VT_A`, then `VT_B` | Ordered writes, reachable table addresses | Derived constructor phase / candidate dynamic type | Two simultaneous live dynamic objects |
| Two callers to same callee | Both callsite contexts | Shared interface/base layout | Same instance or SameType equality |
| Different source types with same layout | Same measured field offsets | Compatible shared prefix | One proven source type |
| `this + 0x10` secondary base | Adjusted subobject-address relation | Multiple-inheritance candidate | Exact pointer-bit identity with complete object |
| Two vbtable routes into one address | Table-driven equal address under evidence | Shared virtual-base hypothesis | One universal ABI layout or direct constant field |
| Pointer LOAD then field access | Root pointer slot plus pointee access | Nested pointee type | Parent field at summed constant offset |
| Field tagged by `kind==1` caller | Caller-controlled conditional applicability | Discriminator variant | Source inheritance or closed-world tag set |
| Mutation/unknown clobber | Historical guard plus unknown current state | Possible stable field value | Current kind unchanged |
| Packed overlapping reads | Every read byte span | Union/bitfield source candidate | Unique mutually exclusive field partition |
| ADD/PHI/shared helper | Actual transfer/alternative evidence | Possible compatible types | One runtime allocation |

### 13.1 Negative-oracle target: the recovered result may be deliberately incomplete

When caller coverage, alias precision, virtual target discovery, memory effects, ABI or exception CFG are incomplete, verify **explicit unknown** rather than expecting guessed full class recovery. A correct analyzer returning fewer high-confidence classes is better than a false positive pretending to recover a GTA-like program perfectly.

### 13.2 Source-code labels must never leak

Run metamorphic renamings:

- Rename `fx_VirtualVehicle` to `fx_Potato` in oracle text; machine results must not change.
- Shuffle function installation order; normalized class evidence must not change.
- Move function image addresses while updating all relocs and source anchors; semantics must be isomorphic.
- Duplicate a source function under a different address; do not deduplicate original operation evidence merely because P-code is identical.
- Disable source PDB/debug symbol injection; expected machine-derived result is unchanged.

### 13.3 Direct and negative field evidence both matter

For each complex method, assert at least one **positive byte range**, one **wrong-owner forbidden range**, one **guard/state requirement**, and one **source operation provenance**. Do not accept a golden fixture that checks only total `recovered_layout_count`.

---

## 14. GoogleTest organization and report generation

### 14.1 Suites and proposed test names

```cpp
// Existing V0 fixture remains a dedicated suite.
TEST(ClassRecoveryBaseline, PreservesOriginalInterproceduralOracle);

// Raw boundary and dataflow foundation.
TEST(ClassRecoveryMega, ReturnRelayBindsExactCallsite);
TEST(ClassRecoveryMega, RepeatedCallsitesKeepSeparateObjects);
TEST(ClassRecoveryMega, PhiEdgeAlternativesDoNotUnion);
TEST(ClassRecoveryMega, NestedPointerOwnerIsNotParentOffset);
TEST(ClassRecoveryMega, InlineSubobjectAndPointerFieldRemainDistinct);
TEST(ClassRecoveryMega, MultiDimensionalStrideAndAoSDistinguishSoA);
TEST(ClassRecoveryMega, PackedUnalignedOverlapRetainsByteSpans);
TEST(ClassRecoveryMega, CallbackOpaqueBoundaryRemainsUnknown);
TEST(ClassRecoveryMega, GuardComparisonAndCurrentMemoryEpoch);
TEST(ClassRecoveryMega, UnrelatedGuardSubjectNotRewrittenToOwner);

// Mandatory polymorphism tests.
TEST(ClassRecoveryVirtual, ConstructorWritesBaseThenDerivedVptr);
TEST(ClassRecoveryVirtual, CallindSlotResolvesCandidateTargetsIncrementally);
TEST(ClassRecoveryVirtual, TwoVirtualCallsMatchTheirOwnReturnContinuations);
TEST(ClassRecoveryVirtual, SecondaryVptrAndThisAdjustingThunk);
TEST(ClassRecoveryVirtual, CovariantReturnAdjustsPointerBack);
TEST(ClassRecoveryVirtual, DiamondVirtualBaseResolvesThroughVbtable);
TEST(ClassRecoveryVirtual, VirtualDestructorDoesNotLeakLiveType);
TEST(ClassRecoveryVirtual, VtableSlotIsNotObjectField);
TEST(ClassRecoveryVirtual, TwoVtablesCanShareImplementation);
TEST(ClassRecoveryVirtual, CallbackTableNotProvenCppVtable);
TEST(ClassRecoveryVirtual, DevirtualizedCallRetainsFieldEvidence);
TEST(ClassRecoveryVirtual, UnknownTableTargetRemainsOpen);

// False positives, uncertainty, recursion, memory.
TEST(ClassRecoveryNegative, SameLayoutDifferentTypesNotProvenSameType);
TEST(ClassRecoveryNegative, PhiOfTwoObjectsNotSameAllocation);
TEST(ClassRecoveryNegative, UnknownCallKillsCurrentTagProof);
TEST(ClassRecoveryNegative, VptrMutationKillsExhaustiveTargetSet);
TEST(ClassRecoveryNegative, ReusedAddressIsNotOneLifetime);
TEST(ClassRecoveryNegative, TaggedPointerTransformIsNotIdentity);
TEST(ClassRecoveryNegative, SwitchJumpTableNotVirtualCall);
TEST(ClassRecoveryNegative, UnsupportedExceptionPathIsIncomplete);
TEST(ClassRecoveryNegative, LoopAndRecursiveSccTerminate);

// Versioned change-feed and differential correctness.
TEST(ClassRecoveryIncremental, TargetSetAddRemoveMatchesColdRebuild);
TEST(ClassRecoveryIncremental, CallerGuardReplaceRetractsOldVariant);
TEST(ClassRecoveryIncremental, FunctionReplacementChangesOnlyDependents);
TEST(ClassRecoveryIncremental, IndependentEvidenceSurvivesSingleRemoval);
TEST(ClassRecoveryIncremental, RemoveLastSourceOfRecursiveScc);
TEST(ClassRecoveryIncremental, DynamicVbtableDataRevision);
TEST(ClassRecoveryIncremental, GroupSplitAfterTypeEdgeRemoval);
TEST(ClassRecoveryIncremental, CancelLeavesPreviousPublishedGeneration);
TEST(ClassRecoveryIncremental, EditOrderMetamorphicEquivalence);
TEST(ClassRecoveryIncremental, SnapshotReloadRejectsStaleNodeHandles);
```

These are **proposed** test names. The implementing agent should reuse existing module registration and test/report utilities, not fork a second report framework.

### 14.2 Mandatory `FixtureHarness` behavior

```cpp
// Intent-only outline; adapt names to existing service contracts.
struct FixtureHarness {
    // Build real Global DFG graphs from canonical Low P-code + explicit CFG.
    void install(FunctionLowPcodeDefinition f);
    void replace(FunctionKey f, FunctionLowPcodeDefinition replacement);
    void remove(FunctionKey f);
    void set_targets(CallsiteAnchor site, TargetSet targets, bool residual_unknown);
    void write_image_bytes(Address where, ByteSpan bytes);
    void set_call_effects(FunctionKey key, CallEffectProfile profile);

    GlobalDfgSnapshot snapshot() const;
    ClassRecoveryResult run_recovery_with_current_engine();
    ClassRecoveryResult run_recovery_with_new_engine();
    ClassRecoveryResult run_cold_recovery_from_current_snapshot();
    void verify_machine_preconditions(const ExpectedFixtureManifest&);
    void compare_canonical(const ClassRecoveryResult&, const ClassRecoveryResult&);
    void render_markdown_report(const ExpectedFixtureManifest&);
};
```

`run_recovery_with_current_engine` is a **baseline comparator**, not a promise it passes all new advanced scenarios. New advanced tests are initially allowed to fail (explicit red tests) until an actual feature lands. **Never rewrite expected evidence merely to match a buggy current implementation.** The cold-rebuild oracle must use a fresh semantic engine instance from the same machine snapshot.

### 14.3 Report sections required for EACH scenario

Every scenario report should present:

1. Fixture case ID, title, target ABI, pointer width, baseline/new and enabled features.
2. **Full source-oracle structs and function bodies** as a readable embedded sketch, explicitly excluded from analysis inputs.
3. Exact Low P-code input for every involved function (not a manually edited decompiler output), plus image bytes/relocs when relevant.
4. Machine CFG nodes/edges, PHI edge occurrences, source op ordinals, input storage slices, current revision and target candidate sets.
5. Local DFG connection diagram, CALL/RETURN binding path, and virtual dispatch/vbtable chain where appropriate.
6. Actual machine memory-observation table: address expression, owner path, width, opcode, local guard, caller context, current memory epoch.
7. Independent **MUST / MAY / MUST NOT** oracle tables, including exact wrong-owner forbidden assertions.
8. Recovered layouts and candidate types, overlapping byte spans, pointer/array relationships, vtable evidence and conditional variants.
9. Supporting source operations, matched callsite provenance, uncertain and residual unknown alternatives, and completeness reasons.
10. Expected-vs-observed: machine prerequisite status, class-recovery status, negative assertion status and explanations for differences.
11. On mutations: before/after support delta, class candidates added/retracted/split/merged, and **fresh-rebuild comparison**.
12. Algorithm work counters and memory measurements; highlight cases with disproportionate revisits or fan-out.
13. One readable Mermaid graph per major interprocedural mechanism, not a 100k-node diagram.

Use the project's existing report generator and a deliberate checked-in report update flag (e.g. `--update-reports`); ordinary test runs must never silently overwrite the snapshots.

---

## 15. Scale, budgets, robustness and reference corpus

### 15.1 Stress topologies

Build deterministic synthetic graphs that generate canonical Low P-code without writing hand-maintained thousands of function bodies:

| Stress family | Topology | Detects |
|---|---|---|
| L1 | 10k-function direct call/return relay chain | Deep traversal, accidental recursive stack overflow |
| L2 | 100k caller callsites feeding one polymorphic X | Callee context dedup and fan-in cost |
| L3 | 10k distinct virtual target candidates in a bounded group | CALLIND target explosion and explicit incomplete budgets |
| L4 | 5k functions, each with 3 alternative call targets and residual unknown | Multiplicative propagation and precision loss |
| L5 | 2k mutually recursive functions with one external source | SCC convergence and delete/rederive |
| L6 | 100k independent classes with identical field shapes | No global false merge; linear-ish aggregation |
| L7 | 1M repeated raw LOADs on identical path/width across multiple functions | Evidence dedup, compact provenance, memory cost |
| L8 | Nested pointer depth 1..100 plus cycles | Pointer-depth bounding and incomplete reasons |
| L9 | 1k guards combining 2..64 distinct discriminator values | Interning and bounded disjunction/widening |
| L10 | Repeated mutations at one hot callsite while 99% graphs unchanged | Incremental work locality and fragmentation |

**No absolute `O(N)` promise for exact context-sensitive analysis.** With many incoming invocations, alias alternatives and guard combinations, the number of distinct semantic states may far exceed the number of machine nodes. The tests must assert bounded, conservative degradation rather than quadratic/eponential explosion masked by silently dropping facts.

### 15.2 Performance invariants and telemetry

- Initial local machine graph build: baseline established independently of semantic recovery.
- Number of original machine DFG nodes/edges **does not increase** just because semantic groups exist.
- No second full DFG clone per function/callsite.
- Pure target-overlay edit triggers **zero local DFG graph rebuilds**.
- Unrelated component editing does not cause unrelated recovered group re-extraction.
- Reprocessing identical source snapshot yields zero net materialized observation or hypothesis delta.
- Hot DFG endpoint traversal and analyses must not allocate a heap object per visited edge unless profiling justifies it.
- Bounded budgets produce `incomplete_reason` and a conservative residual `Unknown` branch.
- Runtime memory, peak RSS, relation/evidence counts, contexts retained, spill/cache hits and worklist revisit counts appear in benchmark reports.
- Repeated queries against unchanged snapshot (if offered) are deterministic and do not modify durable hypothesis/event history.

### 15.3 Compiler-generated supplementary track

Run a separate **binary-lowering validation suite** on genuine compiled C++23 programs when build infrastructure allows:

- MSVC x64 `/Od`, `/O2`, `/GL` + link-time code generation variants; enable/disable RTTI and exceptions in compatible separate targets.
- clang-cl x64 `-O0/-O2/-O3` targeting MSVC ABI.
- Clang/GCC x86-64 ELF/Itanium ABI for vtable and virtual-base layout differences, where cross-platform tests are available.
- Optional x86-32 for calling conventions and 32-bit pointer arithmetic; optional ARM64 for architecture portability.
- Variants: inlined virtuals, devirtualization, thunk elimination, tailcall, partial inlining, vectorization, bitfield lowering, exception edge presence, dead fields, stack realignment and register spills.

Do **not** demand exactly matching P-code instruction sequences for compiler variants. Assert canonical machine semantics where present: accessed byte spans, proven pointer owner/adjustment, evidence and guard context, virtual targets when independently resolved. If a compiler removes an unobservable field access, that field must not be expected from the binary. Compiler suite builds/links the actual program but the analyzer still reads **machine bytes + Low P-code**, never compiler AST or DWARF/PDB type oracles.

### 15.4 Large real-program smoke tier

After synthetic cases pass, run on 1–3 representative complex open-source C++ binaries with their symbols kept only in a **separate scoring oracle**. Sample GUI/game-engine-like polymorphic objects, containers, allocator patterns and event loops. Score field access precision, conservative class-family separation, false-positive type merges, indirect-call target coverage, virtual base receiver adjustments, memory footprint and incremental work. A GTA-like executable may be an eventual stress target if legally available, but the test suite must not depend on private/proprietary binaries or assume source truth can be recovered from stripped code alone.

---

## 16. Suggested delivery phases for the fixture authoring agent

**P0 — freeze existing fixtures and oracle.** Save baseline V0 and verify the recorded 28 functions, 20/20 fields, 47 evidence rows and 11 recovered layouts against current checkout. Investigate any drift rather than replacing expected values automatically.

**P1 — create a fixture specification data model.** One deterministic function builder producing Low P-code, CFG edges/PHIs, ABI profiles, source anchors, image data/relocs, call target overlays and independent oracle records. Add shared helpers so every case does not reinvent register/memory glue.

**P2 — build critical virtual-dispatch examples first.** Implement S2.1–S2.6 (constructor vfptr phases, vtable slots and `CALLIND`, repeated callsites, secondary vfptr and adjusting thunk). Require the raw Global DFG machine-graph preconditions to pass **before** class-recovery assertions are enabled.

**P3 — build virtual inheritance + hard negatives.** Implement S2.7–S2.11, false vtable/callback tables, lookalike classes, runtime-vs-type identity, nested pointer and by-value discrimination. Negative MUST NOT tests are as important as positive recovery scores.

**P4 — implement full CFG, memory and pointer matrix.** Add S1.1–S1.16 and S3.1–S3.14, including edge-exact PHIs, multiple callsites, explicit Unknown/may-clobber and hidden sret ABI.

**P5 — mutation test executor and differential oracle.** Replay M0–M21, assert fresh-rebuild equivalence, stable unaffected content, source-support correctness, and appropriate retraction.

**P6 — combined mega-fixture and reports.** Compose all test families, include a deterministic megagraph, make reports navigable and reuse existing Markdown generator. Add stress topologies and compiler lowering as separate non-default lanes.

### Hard release gates

- [ ] Original baseline tests continue to pass with unchanged source-oracle expectations.
- [ ] All new hand-authored Low P-code fixtures construct valid SSA/CFG and exact PHI edge slots through the **real Global DFG** service.
- [ ] Virtual vfptr, table-slot LOAD and CALLIND are separately observable, with no table-slot→object-field confusion.
- [ ] Two independent receivers and callsites through the same virtual callee have correctly matched input/output and non-contaminating guards.
- [ ] Multiple inheritance secondary receiver correction and shared virtual-base vbtable offset tests pass at machine and semantic layers.
- [ ] Discriminator variants are supported by guards/STORE chronology without invented source inheritance.
- [ ] Nested pointer vs embedded object, arrays/strides, overlapping field widths, partial registers, stack arguments, type ambiguity and memory kills have specific positive and negative assertions.
- [ ] Candidate target add/remove, function replace/remove, target residual changes and semantic hypothesis edits do not leave stale evidence or groups.
- [ ] Incremental and fresh rebuild results agree after **every** update, including cyclic source deletion and split components.
- [ ] Explicit partial/Unknown results appear for truly unresolved calls, aliases, paths or budget limits.
- [ ] Test reports contain human-readable source pseudocode **and actual Low P-code and CFG**, not only summary counts.
- [ ] Synthetic fan-in/fan-out/recursion stress has measured time, work count and RAM without unchecked per-context graph cloning.

---

## 17. Non-goals, prohibited shortcuts, and final guidance

- This document is a **test-plan and fixture specification**, not an instruction to rewrite production Class Recovery immediately.
- Do not create fake recovered types from oracle `struct`s, filenames, test function names, compiler debug data, PDB signatures, or magic source annotations.
- Do not implement special-case recognition of fixture addresses, fixed offsets, symbol names (`Vehicle`, `Ped`, `VT_*`) or literal discriminator values in the production analyzer.
- Do not change expected source semantics until a discrepancy is proven in the fixture's own machine lowering. Keep a known-limits table for currently unsupported valid cases.
- Do not declare a class-inheritance success just because discriminator or layout group IDs resemble a source hierarchy.
- Do not conflate a **virtual method** (source language), **vtable slot** (ABI-specific binary mechanism), **function-pointer table** (generic code pattern), and **virtual base class** (different inheritance mechanism).
- Do not assume pointer-bits equality, runtime-object identity, compatible pointee type, and class-hierarchy relationship are interchangeable.
- Do not require FunctionSummary or an independently materialized semantic DFG as a prerequisite. Run semantic recovery against existing Global DFG first; if summary shortcuts are later introduced, build a differential test that requires **raw DFG traversal and accelerated traversal to produce identical canonical evidence**.
- The original DFG must continue resolving CALL/CALLIND and RETURN boundaries as the authoritative mechanism. Adding a virtual target should be a target-overlay delta, not rewriting a callee's local SSA graph.
- Avoid high-confidence claims where source information is erased by optimizations, ambiguity, indirect calls, alias uncertainty, identical compiled bodies or missing vtables.

**Final acceptance principle:** the objective is not to make the fixture produce the greatest possible number of named recovered classes. It is to make ReCode **recover every supported byte-level observation and justified relationship, preserve competing interpretations, avoid false object/type merges, and update those conclusions correctly and efficiently as the Global DFG evolves**. That is a much more meaningful standard for eventual use on enormous optimized C++ executables.
