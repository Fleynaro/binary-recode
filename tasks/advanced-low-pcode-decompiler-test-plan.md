# Advanced Low P-Code Decompiler Boundary Test Plan

## Scope and requested outcome

Plan **15 difficult boundary scenarios** for future additions to
[decompiler_integration_tests.cppm](../services/decompiler/tests/decompiler_integration_tests.cppm).
Keep the earlier three additions. This document is a proposal only: no new tests or decompiler
implementation changes are made by this planning task.

Each scenario pairs **hand-authored Low P-Code input and approximate expected C in adjacent
columns**, then states metadata, boundary vectors and semantic checks. The C describes the
required behavior; exact local names, casts, layout of branches and printer spelling can differ.

The focus is behavior-preserving lifting. Successful analysis, a return statement, or a plausible
looking C function is insufficient when the original computation has lost bits, branch routes,
memory effects or valid evaluation order.

## Coverage audit and selection

Inspected the direct P-Code cases in
[the integration module](../services/decompiler/tests/decompiler_integration_tests.cppm),
the scenario inventory and relevant bodies in
[the ported datatests](../services/decompiler/tests/decompiler_datatests.cppm),
[the test infrastructure](../services/decompiler/tests/decompiler_test_support.cppm),
[the Low P-Code builder](../core/domain/low_pcode.cppm),
[opcode definitions](../core/domain/pcode_opcode.cppm), and
[provider metadata contracts](../services/decompiler/src/decompiler.cppm).

Existing coverage includes ordinary loops and switches, divisions, partial aggregate identities,
mixed-width accesses, unsigned byte arithmetic, a crossing SUBPIECE, an unused volatile read,
and call/return metadata. The proposed gaps concern the **specific combinations below**.
This is not a claim that every primitive opcode or algorithm is absent from all native unit tests.

P0 identifies the scenarios to implement first because a regression can silently corrupt control
flow, storage or effects. P1 remains required in this 15-scenario proposal; the priority controls
implementation order, not whether the scenario is difficult.

| ID | Proposed DecompilerLowPcode test suffix | Main stress | Priority |
|---|---|---|---|
| [LP01](#lp01) | AdvancedIrreducibleThreeEntryStateMachine | CFG / SSA | P0 |
| [LP02](#lp02) | AdvancedCyclicPhiPermutationWithTwoLatches | SSA / loops | P0 |
| [LP03](#lp03) | AdvancedOverlappingSubregisterWritesThroughLoopJoins | storage / SSA | P0 |
| [LP04](#lp04) | AdvancedFourLimbCarryBorrowChain | integer flags / wide arithmetic | P0 |
| [LP05](#lp05) | AdvancedRestoringDivision128By64With65BitTrial | wide arithmetic / loops | P0 |
| [LP06](#lp06) | AdvancedSignedFlagSaturationBeforeNarrowing | signed overflow / widths | P1 |
| [LP07](#lp07) | AdvancedRotate128WithWordBoundaryCounts | shifts / wide joins | P1 |
| [LP08](#lp08) | AdvancedGuardedSignedDivisionRemainderAndShift | control dependence / unsafe operations | P0 |
| [LP09](#lp09) | AdvancedOverlapSensitiveMoveWithOrderedChecksum | memory aliasing / loops | P0 |
| [LP10](#lp10) | AdvancedEndianAwareUnalignedSignedFieldRmw | endianness / bitfields / memory | P1 |
| [LP11](#lp11) | AdvancedEscapedStackObjectPartialWriteAcrossOpaqueCall | aliasing / calls / stack | P0 |
| [LP12](#lp12) | AdvancedVolatilePollingReadReadAckReadOrdering | volatile / effects / loops | P0 |
| [LP13](#lp13) | AdvancedIeeeNaNSignedZeroAndNarrowedDifference | floating point / bit identity | P1 |
| [LP14](#lp14) | AdvancedSignedSparseSwitchFallthroughInsideLoop | switch recovery / CFG / signedness | P0 |
| [LP15](#lp15) | AdvancedHiddenStructureReturnJoinWithNoReturnExit | ABI / calls / joins / effects | P1 |

## Input notation and common fixture contracts

- A suffix such as :1, :4 or :8 is a **width in bytes**. One-byte conditions are normalized 0/1.
  Constants have the indicated bit pattern; negative immediates are encoded at the stated width.
  Floating literals denote their IEEE representation bits at the operand width: for example,
  binary64 1.0 is constant 0x3ff0000000000000, rather than integer constant 1.
  Widths may be omitted on later uses of an already declared location.
- Named mutable state represents physical register-space storage. Allocate nonoverlapping storage
  except for explicitly declared aliases. A value live between instruction records cannot be
  silently moved to an instruction-local unique temporary. Within-record expression temporaries
  can use unique space.
- Labels normally identify distinct provider instruction starts. BRANCH/CBRANCH label operands
  lower to **code-space address varnodes**, not constant-space machine addresses. A constant-space
  branch target means an operation-sequence displacement inside one instruction record. LP02
  additionally exercises that encoding with negative back edges.
- CBRANCH target, condition takes the branch when condition is nonzero; the other route falls
  through. Arrange the provider records accordingly or add an explicit BRANCH. Every instruction
  address and length must remain within the recorded function body.
- RET(v) is a listing macro for COPY declared_return_storage, v followed by RETURN const(0,
  pointer_size). RETURN's first operand is the return target, not the returned data.
  RET_VOID emits only that RETURN. A hidden structure result uses the declared output buffer.
- LOAD(data, address) and STORE(data, address, value) identify the operation's memory-space
  attribute. In the domain builder, data is not an extra run-time operand: LOAD has an address
  input; STORE has address/value inputs. The destination/value width selects the access size.
- code(function) is a code-space target varnode. Raw CALL has a target operand; the displayed
  ARG/SRET COPY operations prepare actual ABI storage. Do not insert high-level argument
  expressions into the raw CALL and assume the native engine inferred them.
- .emit for and .if are **fixture-generation directives**. They expand before submission; they
  are not invented P-Code opcodes. Actual loops below use explicit branches and mutable storage.
- Opcode spellings are canonical. Where the builder has no named convenience wrapper (for example,
  INT_CARRY or FLOAT_NAN), construct the existing opcode through low_pcode::operation.
- Do not submit MULTIEQUAL, INDIRECT, PTRADD, PTRSUB or CAST as shortcuts for analysis-generated
  High P-Code. Loop and join SSA must be constructed by the native decompiler from the low input.
- PIECE(high, low) concatenates by significance; SUBPIECE offsets count bytes from the least
  significant end. LOAD/STORE endian rules belong to the addressed space. These contracts must
  not be conflated.
- Use a provider-defined architecture with generic SP/ARG/RET/state register names, eight-byte
  pointers, explicit integer and floating widths, and separate program/data spaces. Adapt the
  [generic architecture factory](../services/decompiler/tests/decompiler_test_support.cppm),
  which is currently 32-bit. Supply a matching compiler profile where stack and call effects
  matter. No x86 bytes, Sleigh translation, processor instruction mnemonics or x86 calling
  conventions form the input.
- Metadata must state all assumptions about types, field offsets, argument/result storage,
  volatility, readonly jump tables and no-return calls. Do not guess processor-specific
  subregister effects or attach overrides that solve the behavior the test is meant to exercise.
- Approximate C assumes fixed-width integer types, bool, standard integer limits, memcpy and IEEE
  math helpers. Unsigned calculations wrap at their width. Reference C must avoid signed overflow,
  invalid shifts, invalid division, out-of-bounds access, unaligned typed access and illegal aliasing.

## Shared reference helpers

LP10 uses byte-wise load/store helpers; LP13 uses a bit-preserving double helper. These functions
belong to the reference contract, not to the submitted P-Code. The endian argument is constant
for each LP10 fixture. Integer promotions are explicit where a byte is shifted.

```c
/* Reconstruct an unaligned word without changing its byte-order contract. */
static uint32_t load_le32(const uint8_t *p) {
  return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
      ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}
static uint32_t load_be32(const uint8_t *p) {
  return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
      ((uint32_t)p[2] << 8) | (uint32_t)p[3];
}
static void store_le32(uint8_t *p, uint32_t x) {
  for (unsigned i = 0; i != 4; ++i)
    p[i] = (uint8_t)(x >> (8 * i));
}
static void store_be32(uint8_t *p, uint32_t x) {
  for (unsigned i = 0; i != 4; ++i)
    p[i] = (uint8_t)(x >> (8 * (3 - i)));
}
/* Preserve representation bits rather than convert the floating value. */
static uint64_t bits64(double x) {
  uint64_t bits;
  memcpy(&bits, &x, sizeof bits);
  return bits;
}
```

<a id="lp01"></a>

## LP01: IrreducibleThreeEntryStateMachine

**Why this is difficult:** A strongly connected component has three independently reachable entries, correlated branches, wrapping arithmetic, and a shared budget exit. No single loop header dominates the component. Ordinary while-loop coverage does not exercise this graph.

**Required metadata and setup:** Unsigned 32-bit state and budget; entry selector is unsigned. All A/B/C labels are distinct instruction records. No force-goto or flow override may repair the graph.

<table>
<thead><tr><th>Low P-Code input (pseudo)</th><th>Expected C (approximate)</th></tr></thead>
<tbody><tr>
<td valign="top"><pre><code>entry:
  state:4 = COPY seed:4
  left:4 = COPY budget:4
  start:4 = INT_AND selector:4, 3:4
  c:1 = INT_EQUAL start, 0:4
  CBRANCH A, c
  c = INT_EQUAL start, 1:4
  CBRANCH B, c
  BRANCH C
A:
  c = INT_EQUAL left, 0:4
  CBRANCH done, c
  left = INT_SUB left, 1:4
  state = INT_XOR state, 1:4
  bit:4 = INT_AND state, 1:4
  c = INT_NOTEQUAL bit, 0:4
  CBRANCH B, c
  BRANCH C
B:
  c = INT_EQUAL left, 0:4
  CBRANCH done, c
  left = INT_SUB left, 1:4
  state = INT_ADD state, 3:4
  bits:4 = INT_AND state, 3:4
  c = INT_EQUAL bits, 0:4
  CBRANCH C, c
  BRANCH A
C:
  c = INT_EQUAL left, 0:4
  CBRANCH done, c
  left = INT_SUB left, 1:4
  state = INT_MULT state, 5:4
  state = INT_ADD state, 7:4
  bit = INT_AND state, 0x80000000:4
  c = INT_NOTEQUAL bit, 0:4
  CBRANCH A, c
  BRANCH B
done:
  RET(state)</code></pre></td>
<td valign="top"><pre><code>/* Labels intentionally preserve the multiple entries. */
uint32_t state_machine(uint32_t seed,
    uint32_t budget, uint32_t selector) {
  uint32_t state = seed;
  switch (selector &amp; 3U) {
    case 0: goto A;
    case 1: goto B;
    default: goto C;
  }
A:
  if (budget == 0) return state;
  --budget;
  state ^= 1U;
  if (state &amp; 1U) goto B;
  goto C;
B:
  if (budget == 0) return state;
  --budget;
  state += 3U;
  if ((state &amp; 3U) == 0) goto C;
  goto A;
C:
  if (budget == 0) return state;
  --budget;
  state = state * 5U + 7U;
  if (state &amp; 0x80000000U) goto A;
  goto B;
}</code></pre></td>
</tr></tbody>
</table>

**Boundary vectors:** Selectors 0, 1, 2, 3; budgets 0, 1, 2, 3, 31, 32; seeds 0, 1, 0xfffffffe, 0xffffffff. Include seeds that visit every pair of component entries.

**Required checks:** Every execution performs exactly budget state updates. No branch duplicates or omits an update. If native phi nodes survive optimization, verify their operand-to-predecessor routes. A correct goto representation is acceptable; a forced while rewrite that changes entry behavior is a failure.

<a id="lp02"></a>

## LP02: CyclicPhiPermutationWithTwoLatches

**Why this is difficult:** Three live values rotate across a back edge; an additional conditional update produces two different latches. Destroying SSA requires preserving a cyclic parallel-copy dependency and the distinction between continue and normal completion.

**Required metadata and setup:** Three unsigned 32-bit inputs and an output structure with fields at offsets 0, 4, 8. The saved old value is an ordinary temporary; the input contains no MULTIEQUAL. Plan two encodings of the same scenario: multiple instruction records, and one instruction record with negative operation-relative back edges.

<table>
<thead><tr><th>Low P-Code input (pseudo)</th><th>Expected C (approximate)</th></tr></thead>
<tbody><tr>
<td valign="top"><pre><code>entry:
  a:4 = COPY input_a:4
  b:4 = COPY input_b:4
  d:4 = COPY input_d:4
  left:4 = COPY count:4
  BRANCH head
head:
  c:1 = INT_EQUAL left, 0:4
  CBRANCH done, c
  old:4 = COPY a
  a = COPY b
  b = COPY d
  d = COPY old
  left = INT_SUB left, 1:4
  bit:4 = INT_AND a, 1:4
  c = INT_NOTEQUAL bit, 0:4
  CBRANCH odd_latch, c
even_latch:
  d = INT_ADD d, b
  BRANCH head
odd_latch:
  b = INT_XOR b, a
  BRANCH head
done:
  STORE(data, out:8, a)
  p:8 = INT_ADD out, 4:8
  STORE(data, p, b)
  p = INT_ADD out, 8:8
  STORE(data, p, d)
  RET_VOID</code></pre></td>
<td valign="top"><pre><code>struct Triple {
  uint32_t a, b, d;
};

/* All three old values must survive each rotation. */
void permute(struct Triple *out, uint32_t a,
    uint32_t b, uint32_t d, uint32_t count) {
  while (count != 0) {
    uint32_t old = a;
    a = b;
    b = d;
    d = old;
    --count;
    if (a &amp; 1U) {
      b ^= a;
      continue;
    }
    d += b;
  }
  out-&gt;a = a;
  out-&gt;b = b;
  out-&gt;d = d;
}</code></pre></td>
</tr></tbody>
</table>

**Boundary vectors:** Counts 0, 1, 2, 3, 257; distinct triples such as (1,2,4), (0xffffffff,0,0x80000000), and equal-value triples as controls. Exercise both latch directions on successive iterations.

**Required checks:** Compare all three output fields, not only a checksum. The continue route must skip the even-latch addition. Check phi predecessor routes if present and ensure that sequential output assignments do not overwrite a still-needed old value. For the single-record variant, branch destinations and provenance must distinguish operation sequence numbers at the same instruction address; encode negative relative offsets at pointer width.

<a id="lp03"></a>

## LP03: OverlappingSubregisterWritesThroughLoopJoins

**Why this is difficult:** Different branches write overlapping slices of one 64-bit physical register, then a full-width read feeds the next iteration. This combines partial-register heritage, a diamond, and loop-carried reconstruction; existing straight-line mixed-width cases do not cover this dependency.

**Required metadata and setup:** Little-endian register space. W is eight bytes; W+1:2 and W+2:4 are physical aliases of W, not independent variables. Only COPY writes these slices, so no processor-specific implicit zero extension is assumed.

<table>
<thead><tr><th>Low P-Code input (pseudo)</th><th>Expected C (approximate)</th></tr></thead>
<tbody><tr>
<td valign="top"><pre><code>entry:
  W:8 = COPY initial:8
  left:4 = COPY count:4
  BRANCH head
head:
  c:1 = INT_EQUAL left, 0:4
  CBRANCH done, c
  before:8 = COPY W
  bit:4 = INT_AND left, 1:4
  c = INT_NOTEQUAL bit, 0:4
  CBRANCH narrow, c
wide:
  W+2:4 = COPY patch32:4
  BRANCH join
narrow:
  W+1:2 = COPY patch16:2
join:
  shifted:8 = INT_RIGHT W, 1:4
  W = INT_XOR shifted, before
  left = INT_SUB left, 1:4
  BRANCH head
done:
  slice:5 = SUBPIECE W, 1:4
  result:8 = INT_ZEXT slice
  RET(result)</code></pre></td>
<td valign="top"><pre><code>uint64_t partial_updates(uint64_t x,
    uint16_t patch16, uint32_t patch32,
    uint32_t count) {
  while (count != 0) {
    uint64_t before = x;
    if (count &amp; 1U) {
      x = (x &amp; ~UINT64_C(0xffff00)) |
          ((uint64_t)patch16 &lt;&lt; 8);
    } else {
      x = (x &amp; ~UINT64_C(0xffffffff0000)) |
          ((uint64_t)patch32 &lt;&lt; 16);
    }
    x = (x &gt;&gt; 1) ^ before;
    --count;
  }
  return (x &gt;&gt; 8) &amp; UINT64_C(0xffffffffff);
}</code></pre></td>
</tr></tbody>
</table>

**Boundary vectors:** Counts 0, 1, 2, 3, 64; whole-word patterns 0, all ones, alternating bytes; patches 0, all ones, sign-bit-only and different byte patterns. Include paths where untouched outer bytes are nonzero.

**Required checks:** Untouched bytes survive each slice write; overwritten bytes do not survive accidentally. The five-byte extraction is zero-extended, not sign-extended. Do not bind a misleading independent symbol to each alias merely to obtain nicer C.

<a id="lp04"></a>

## LP04: FourLimbCarryBorrowChain

**Why this is difficult:** A 256-bit operation propagates two possible carry or borrow sources at each of four limbs. Losing a flag, using signed overflow flags for unsigned borrow, or truncating the flag extension corrupts only rare boundary combinations.

**Required metadata and setup:** Four unsigned 64-bit limbs, least significant first, in disjoint input and output arrays. The incoming flag is normalized with AND 1. The final flag is returned separately from all 256 result bits.

<table>
<thead><tr><th>Low P-Code input (pseudo)</th><th>Expected C (approximate)</th></tr></thead>
<tbody><tr>
<td valign="top"><pre><code>entry:
  flag:1 = INT_AND incoming:1, 1:1
  c:1 = INT_NOTEQUAL subtract:1, 0:1
  CBRANCH sub_chain, c
add_chain:
  .emit for i = 0..3:
    ap:8 = INT_ADD a_ptr:8, (8*i):8
    bp:8 = INT_ADD b_ptr:8, (8*i):8
    op:8 = INT_ADD out_ptr:8, (8*i):8
    a_i:8 = LOAD(data, ap)
    b_i:8 = LOAD(data, bp)
    ci:8 = INT_ZEXT flag
    t:8 = INT_ADD a_i, b_i
    f1:1 = INT_CARRY a_i, b_i
    r:8 = INT_ADD t, ci
    f2:1 = INT_CARRY t, ci
    flag = BOOL_OR f1, f2
    STORE(data, op, r)
  RET(flag)
sub_chain:
  .emit for i = 0..3:
    ap = INT_ADD a_ptr, (8*i):8
    bp = INT_ADD b_ptr, (8*i):8
    op = INT_ADD out_ptr, (8*i):8
    a_i = LOAD(data, ap)
    b_i = LOAD(data, bp)
    ci = INT_ZEXT flag
    t = INT_SUB a_i, b_i
    f1 = INT_LESS a_i, b_i
    r = INT_SUB t, ci
    f2 = INT_LESS t, ci
    flag = BOOL_OR f1, f2
    STORE(data, op, r)
  RET(flag)</code></pre></td>
<td valign="top"><pre><code>/* .emit expands to operations, not a P-Code loop. */
uint8_t arithmetic256(uint64_t out[4],
    const uint64_t a[4], const uint64_t b[4],
    uint8_t incoming, uint8_t subtract) {
  uint64_t flag = incoming &amp; 1U;
  for (unsigned i = 0; i != 4; ++i) {
    uint64_t t, r, f1, f2;
    if (subtract != 0) {
      t = a[i] - b[i];
      f1 = a[i] &lt; b[i];
      r = t - flag;
      f2 = t &lt; flag;
    } else {
      t = a[i] + b[i];
      f1 = t &lt; a[i];
      r = t + flag;
      f2 = r &lt; t;
    }
    flag = f1 | f2;
    out[i] = r;
  }
  return (uint8_t)flag;
}</code></pre></td>
</tr></tbody>
</table>

**Boundary vectors:** Carry through all four all-ones limbs; borrow through four zero limbs; propagation stopping at every individual limb; incoming 0 and 1; non-normalized input bytes 2 and 255. Check both 2^256-1 + 1 and 0 - 1.

**Required checks:** Compare every limb and the final flag with an independent arbitrary-precision oracle. Check modulo-2^256 behavior and distinguish unsigned INT_CARRY/INT_LESS from INT_SCARRY/INT_SBORROW. No native 256-bit C type is required.

<a id="lp05"></a>

## LP05: RestoringDivision128By64With65BitTrial

**Why this is difficult:** A 128-iteration restoring division maintains a 64-bit remainder while its next trial has 65 significant bits. The carry bit controls subtraction even when the wrapped low limb appears smaller than the divisor. Quotient and dividend shifts create several interacting loop-carried values.

**Required metadata and setup:** Unsigned 64-bit hi/lo/divisor; a result buffer contains quotient_hi, quotient_lo and remainder at offsets 0, 8, 16. Return 0 on divisor zero and clear the output; otherwise return 1.

<table>
<thead><tr><th>Low P-Code input (pseudo)</th><th>Expected C (approximate)</th></tr></thead>
<tbody><tr>
<td valign="top"><pre><code>entry:
  c:1 = INT_EQUAL divisor:8, 0:8
  CBRANCH invalid, c
  nh:8 = COPY input_hi:8
  nl:8 = COPY input_lo:8
  qh:8 = COPY 0:8
  ql:8 = COPY 0:8
  rem:8 = COPY 0:8
  left:4 = COPY 128:4
head:
  bit:8 = INT_RIGHT nh, 63:4
  bridge:8 = INT_RIGHT nl, 63:4
  nh = INT_LEFT nh, 1:4
  nh = INT_OR nh, bridge
  nl = INT_LEFT nl, 1:4
  carry:8 = INT_RIGHT rem, 63:4
  trial:8 = INT_LEFT rem, 1:4
  trial = INT_OR trial, bit
  high:1 = INT_NOTEQUAL carry, 0:8
  ge:1 = INT_LESSEQUAL divisor, trial
  take:1 = BOOL_OR high, ge
  rem = COPY trial
  CBRANCH subtract_trial, take
  BRANCH append
subtract_trial:
  rem = INT_SUB trial, divisor
append:
  bridge = INT_RIGHT ql, 63:4
  qh = INT_LEFT qh, 1:4
  qh = INT_OR qh, bridge
  ql = INT_LEFT ql, 1:4
  digit:8 = INT_ZEXT take
  ql = INT_OR ql, digit
  left = INT_SUB left, 1:4
  c = INT_NOTEQUAL left, 0:4
  CBRANCH head, c
  STORE(data, out:8, qh)
  p:8 = INT_ADD out, 8:8
  STORE(data, p, ql)
  p = INT_ADD out, 16:8
  STORE(data, p, rem)
  RET(1:1)
invalid:
  STORE(data, out, 0:8)
  p = INT_ADD out, 8:8
  STORE(data, p, 0:8)
  p = INT_ADD out, 16:8
  STORE(data, p, 0:8)
  RET(0:1)</code></pre></td>
<td valign="top"><pre><code>struct Div128 {
  uint64_t quotient_hi, quotient_lo, remainder;
};

/* carry preserves the trial's otherwise lost bit 64. */
uint8_t div128(struct Div128 *out,
    uint64_t nh, uint64_t nl, uint64_t d) {
  uint64_t qh = 0, ql = 0, rem = 0;
  if (d == 0) {
    *out = (struct Div128){0, 0, 0};
    return 0;
  }
  for (unsigned i = 0; i != 128; ++i) {
    uint64_t bit = nh &gt;&gt; 63;
    nh = (nh &lt;&lt; 1) | (nl &gt;&gt; 63);
    nl &lt;&lt;= 1;
    uint64_t carry = rem &gt;&gt; 63;
    uint64_t trial = (rem &lt;&lt; 1) | bit;
    unsigned take = carry || trial &gt;= d;
    rem = take ? trial - d : trial;
    qh = (qh &lt;&lt; 1) | (ql &gt;&gt; 63);
    ql = (ql &lt;&lt; 1) | take;
  }
  *out = (struct Div128){qh, ql, rem};
  return 1;
}</code></pre></td>
</tr></tbody>
</table>

**Boundary vectors:** Divisors 0, 1, 2, 2^63, 2^63+1, UINT64_MAX. Numerators 0, divisor-1, divisor, 2^64, 2^127, 2^128-1, and values whose high limb is already at least the divisor.

**Required checks:** Use arbitrary precision to verify N = Q*d + R and R < d on successful cases. Include executions where carry is 1 but trial < d. Verify the 128th quotient bit and the zero-divisor path; a decompiler must not replace this algorithm with a truncated 64-bit division.

<a id="lp06"></a>

## LP06: SignedFlagSaturationBeforeNarrowing

**Why this is difficult:** Two individually saturating signed 32-bit operations are followed by signed-byte narrowing. Their order matters: combining the arithmetic before saturation is wrong even if the final byte happens to match some inputs.

**Required metadata and setup:** Signed 32-bit a/b/c, signed-byte return storage, and a separate signed 32-bit output for the value before byte clamping. Overflow flags refer to the original operands of each operation.

<table>
<thead><tr><th>Low P-Code input (pseudo)</th><th>Expected C (approximate)</th></tr></thead>
<tbody><tr>
<td valign="top"><pre><code>entry:
  sum:4 = INT_ADD a:4, b:4
  overflow:1 = INT_SCARRY a, b
  CBRANCH add_overflow, overflow
  BRANCH subtract
add_overflow:
  negative:1 = INT_SLESS a, 0:4
  CBRANCH add_min, negative
  sum = COPY 0x7fffffff:4
  BRANCH subtract
add_min:
  sum = COPY 0x80000000:4
subtract:
  value:4 = INT_SUB sum, c:4
  overflow = INT_SBORROW sum, c
  CBRANCH sub_overflow, overflow
  BRANCH clamp_byte
sub_overflow:
  negative = INT_SLESS sum, 0:4
  CBRANCH sub_min, negative
  value = COPY 0x7fffffff:4
  BRANCH clamp_byte
sub_min:
  value = COPY 0x80000000:4
clamp_byte:
  STORE(data, wide_out:8, value)
  low:1 = INT_SLESS value, -128:4
  CBRANCH byte_min, low
  high:1 = INT_SLESS 127:4, value
  CBRANCH byte_max, high
  byte:1 = SUBPIECE value, 0:4
  RET(byte)
byte_min:
  RET(0x80:1)
byte_max:
  RET(0x7f:1)</code></pre></td>
<td valign="top"><pre><code>/* Widened arithmetic avoids signed C overflow. */
static int32_t clamp32(int64_t x) {
  if (x &lt; INT32_MIN) return INT32_MIN;
  if (x &gt; INT32_MAX) return INT32_MAX;
  return (int32_t)x;
}

int8_t saturating_chain(int32_t a, int32_t b,
    int32_t c, int32_t *wide_out) {
  int32_t sum = clamp32((int64_t)a + b);
  int32_t value = clamp32((int64_t)sum - c);
  *wide_out = value;
  if (value &lt; -128) return -128;
  if (value &gt; 127) return 127;
  return (int8_t)value;
}</code></pre></td>
</tr></tbody>
</table>

**Boundary vectors:** INT32_MIN/MAX combined with -1, 0, 1 and each other; results around -129/-128/-127 and 126/127/128. Include (MAX,MAX,MAX): the wide output must be 0, whereas postponing saturation produces MAX.

**Required checks:** Compare both the wide output and returned signed byte. No reference or lifted C expression may overflow signed 32-bit arithmetic. Unsigned carry is not a substitute for signed overflow, and the direction of a subtraction overflow must use the minuend's sign.

<a id="lp07"></a>

## LP07: Rotate128WithWordBoundaryCounts

**Why this is difficult:** A variable rotate crosses two 64-bit limbs and has distinct identity, swap, and cross-limb routes. Counts are reduced modulo 128, and zero or whole-word shifts must not become undefined shifts by 64 in C.

**Required metadata and setup:** Unsigned hi/lo/count and an output pair at offsets 0 and 8. Compute both new limbs before overwriting either source limb.

<table>
<thead><tr><th>Low P-Code input (pseudo)</th><th>Expected C (approximate)</th></tr></thead>
<tbody><tr>
<td valign="top"><pre><code>entry:
  h:8 = COPY input_hi:8
  l:8 = COPY input_lo:8
  k:8 = INT_AND count:8, 127:8
  c:1 = INT_EQUAL k, 0:8
  CBRANCH done, c
  c = INT_LESSEQUAL 64:8, k
  CBRANCH swap, c
  BRANCH cross
swap:
  old:8 = COPY h
  h = COPY l
  l = COPY old
  k = INT_SUB k, 64:8
  c = INT_EQUAL k, 0:8
  CBRANCH done, c
cross:
  other:8 = INT_SUB 64:8, k
  h_left:8 = INT_LEFT h, k
  l_right:8 = INT_RIGHT l, other
  new_h:8 = INT_OR h_left, l_right
  l_left:8 = INT_LEFT l, k
  h_right:8 = INT_RIGHT h, other
  new_l:8 = INT_OR l_left, h_right
  h = COPY new_h
  l = COPY new_l
done:
  STORE(data, out:8, h)
  p:8 = INT_ADD out, 8:8
  STORE(data, p, l)
  RET_VOID</code></pre></td>
<td valign="top"><pre><code>struct U128 { uint64_t hi, lo; };

void rotate128(struct U128 *out, uint64_t h,
    uint64_t l, uint64_t count) {
  unsigned k = (unsigned)(count &amp; 127U);
  if (k &gt;= 64) {
    uint64_t old = h;
    h = l;
    l = old;
    k -= 64;
  }
  if (k != 0) {
    uint64_t new_h = (h &lt;&lt; k) | (l &gt;&gt; (64-k));
    uint64_t new_l = (l &lt;&lt; k) | (h &gt;&gt; (64-k));
    h = new_h;
    l = new_l;
  }
  *out = (struct U128){h, l};
}</code></pre></td>
</tr></tbody>
</table>

**Boundary vectors:** Counts 0, 1, 63, 64, 65, 127, 128, 129, 255 and UINT64_MAX; single bits at positions 0, 63, 64, 127; unequal alternating limb patterns.

**Required checks:** Compare with a 128-bit bit-vector oracle. Neither generated branch may perform a shift by 64. Preserve the masked count and source-limb snapshot; a sequential assignment that uses an already rotated high limb is incorrect.

<a id="lp08"></a>

## LP08: GuardedSignedDivisionRemainderAndShift

**Why this is difficult:** A nullable load, zero divisor, signed MIN/-1 overflow, and out-of-range shift each have a distinct early exit. Division and remainder share the guarded operands. Expression folding or branch restructuring must preserve which operations are evaluated.

**Required metadata and setup:** p is either null or points to one valid signed 32-bit object. status is a valid, disjoint byte output. The shift is unsigned 32-bit. Error precedence is part of the contract.

<table>
<thead><tr><th>Low P-Code input (pseudo)</th><th>Expected C (approximate)</th></tr></thead>
<tbody><tr>
<td valign="top"><pre><code>entry:
  STORE(data, status:8, 0:1)
  c:1 = INT_EQUAL p:8, 0:8
  CBRANCH null_error, c
  x:4 = LOAD(data, p)
  c = INT_EQUAL divisor:4, 0:4
  CBRANCH divide_error, c
  min:1 = INT_EQUAL x, 0x80000000:4
  minus_one:1 = INT_EQUAL divisor, 0xffffffff:4
  overflow:1 = BOOL_AND min, minus_one
  CBRANCH overflow_error, overflow
  c = INT_LESSEQUAL 32:4, shift:4
  CBRANCH shift_error, c
  q:4 = INT_SDIV x, divisor
  rem:4 = INT_SREM x, divisor
  shifted:4 = INT_LEFT q, shift
  value:4 = INT_XOR shifted, rem
  RET(value)
null_error:
  STORE(data, status, 1:1)
  RET(0:4)
divide_error:
  STORE(data, status, 2:1)
  RET(0:4)
overflow_error:
  STORE(data, status, 3:1)
  RET(0:4)
shift_error:
  STORE(data, status, 4:1)
  RET(0:4)</code></pre></td>
<td valign="top"><pre><code>uint32_t guarded(const int32_t *p,
    int32_t divisor, uint32_t shift,
    uint8_t *status) {
  *status = 0;
  if (p == NULL) {
    *status = 1; return 0;
  }
  int32_t x = *p;
  if (divisor == 0) {
    *status = 2; return 0;
  }
  if (x == INT32_MIN &amp;&amp; divisor == -1) {
    *status = 3; return 0;
  }
  if (shift &gt;= 32) {
    *status = 4; return 0;
  }
  int32_t q = x / divisor;
  int32_t rem = x % divisor;
  return ((uint32_t)q &lt;&lt; shift) ^ (uint32_t)rem;
}</code></pre></td>
</tr></tbody>
</table>

**Boundary vectors:** Combine invalid conditions to verify precedence: null/zero/shift32, MIN/-1/shift32, and valid p/zero divisor. Successful cases include MIN/1, -7/3, 7/-3 and shifts 0, 1, 31. Rejected shifts include 32, 33 and UINT32_MAX.

**Required checks:** Use a trap-recording execution oracle: rejected paths must not execute an invalid LOAD, SDIV, SREM or shift. Check signed quotient truncation and remainder sign on successful paths. Returning the right number after speculative invalid evaluation is still a failure.

<a id="lp09"></a>

## LP09: OverlapSensitiveMoveWithOrderedChecksum

**Why this is difficult:** Source and destination can overlap in either direction. A checksum depends on the traversal order, so neither memcpy substitution nor a memmove substitution that loses the checksum's order is correct.

**Required metadata and setup:** One byte arena and unsigned 64-bit src/dst/count indices. Every accessed span is inside the same valid arena; address addition cannot overflow. This keeps pointer ordering and lifetime defined in the C reference.

<table>
<thead><tr><th>Low P-Code input (pseudo)</th><th>Expected C (approximate)</th></tr></thead>
<tbody><tr>
<td valign="top"><pre><code>entry:
  hash:4 = COPY 0:4
  higher:1 = INT_LESS src:8, dst:8
  CBRANCH check_overlap, higher
  BRANCH forward
check_overlap:
  distance:8 = INT_SUB dst, src
  overlap:1 = INT_LESS distance, count:8
  CBRANCH backward, overlap
forward:
  i:8 = COPY 0:8
f_head:
  c:1 = INT_LESS i, count
  CBRANCH f_body, c
  BRANCH done
f_body:
  index:8 = INT_ADD src, i
  p:8 = INT_ADD arena:8, index
  byte:1 = LOAD(data, p)
  index = INT_ADD dst, i
  p = INT_ADD arena, index
  STORE(data, p, byte)
  v:4 = INT_ZEXT byte
  hash = INT_MULT hash, 33:4
  hash = INT_ADD hash, v
  i = INT_ADD i, 1:8
  BRANCH f_head
backward:
  i = COPY count
b_head:
  c = INT_EQUAL i, 0:8
  CBRANCH done, c
  i = INT_SUB i, 1:8
  index = INT_ADD src, i
  p = INT_ADD arena, index
  byte = LOAD(data, p)
  index = INT_ADD dst, i
  p = INT_ADD arena, index
  STORE(data, p, byte)
  v = INT_ZEXT byte
  hash = INT_MULT hash, 33:4
  hash = INT_ADD hash, v
  BRANCH b_head
done:
  RET(hash)</code></pre></td>
<td valign="top"><pre><code>uint32_t move_hash(uint8_t *arena, uint64_t dst,
    uint64_t src, uint64_t count) {
  uint32_t hash = 0;
  if (dst &gt; src &amp;&amp; dst - src &lt; count) {
    for (uint64_t i = count; i != 0;) {
      --i;
      uint8_t v = arena[src + i];
      arena[dst + i] = v;
      hash = hash * 33U + v;
    }
  } else {
    for (uint64_t i = 0; i != count; ++i) {
      uint8_t v = arena[src + i];
      arena[dst + i] = v;
      hash = hash * 33U + v;
    }
  }
  return hash;
}</code></pre></td>
</tr></tbody>
</table>

**Boundary vectors:** Count 0 and 1; src==dst; destination offsets src+1, src+count-1, src+count; reverse overlap and disjoint spans. Use nonuniform byte sequences so direction mistakes are observable.

**Required checks:** Compare the complete arena before/after and the checksum. Bytes outside the destination span must remain unchanged. Preserve the zero-length path without an initial byte load or decrement underflow.

<a id="lp10"></a>

## LP10: EndianAwareUnalignedSignedFieldRmw

**Why this is difficult:** A signed 13-bit field crosses a two-byte LOAD boundary inside an unaligned four-byte word. The operation returns the old signed field and replaces it while retaining all neighboring bits. Run the same logical contract in little- and big-endian memory.

**Required metadata and setup:** Byte arena, data-space endian flag, base+1 and base+3 two-byte accesses, and signed 32-bit replacement. The field occupies word bits 7..19. PIECE/SUBPIECE significance order stays independent of memory byte order.

<table>
<thead><tr><th>Low P-Code input (pseudo)</th><th>Expected C (approximate)</th></tr></thead>
<tbody><tr>
<td valign="top"><pre><code>entry:
  p1:8 = INT_ADD base:8, 1:8
  p3:8 = INT_ADD base, 3:8
  first:2 = LOAD(data, p1)
  second:2 = LOAD(data, p3)
  .if little_endian:
    word:4 = PIECE second, first
  .else:
    word:4 = PIECE first, second
  raw:4 = INT_RIGHT word, 7:4
  raw = INT_AND raw, 0x1fff:4
  signed:4 = INT_LEFT raw, 19:4
  signed = INT_SRIGHT signed, 19:4
  bits:4 = INT_AND replacement:4, 0x1fff:4
  bits = INT_LEFT bits, 7:4
  kept:4 = INT_AND word, 0xfff0007f:4
  updated:4 = INT_OR kept, bits
  low:2 = SUBPIECE updated, 0:4
  high:2 = SUBPIECE updated, 2:4
  .if little_endian:
    STORE(data, p1, low)
    STORE(data, p3, high)
  .else:
    STORE(data, p1, high)
    STORE(data, p3, low)
  RET(signed)</code></pre></td>
<td valign="top"><pre><code>/* Byte helpers avoid unaligned typed dereferences. */
int32_t replace_field(uint8_t *base,
    int32_t replacement, bool big_endian) {
  uint32_t word = big_endian
      ? load_be32(base + 1)
      : load_le32(base + 1);
  uint32_t raw = (word &gt;&gt; 7) &amp; 0x1fffU;
  int32_t old = (raw &amp; 0x1000U)
      ? (int32_t)raw - 8192
      : (int32_t)raw;
  uint32_t updated = (word &amp; 0xfff0007fU) |
      (((uint32_t)replacement &amp; 0x1fffU) &lt;&lt; 7);
  if (big_endian)
    store_be32(base + 1, updated);
  else
    store_le32(base + 1, updated);
  return old;
}</code></pre></td>
</tr></tbody>
</table>

**Boundary vectors:** Old fields 0, 4095, -4096, -1; replacements 0, 4095, -4096, -1, 8192 and -8193. Surround the field with nonzero marker bits and bytes. Include an odd base address in both architecture variants.

**Required checks:** Compare every changed byte and the sign-extended return. The mask must preserve 0xfff0007f. Both endian variants must produce the same logical old/new field values from correspondingly encoded bytes. A helper or explicit shifts are acceptable; unsafe aligned integer pointer casts are not.

<a id="lp11"></a>

## LP11: EscapedStackObjectPartialWriteAcrossOpaqueCall

**Why this is difficult:** An opaque callee receives an interior pointer that straddles two local fields. A whole-object value saved before the call is combined with the object reloaded afterward. This stresses stack variable identity, call memory effects, partial writes, and value lifetime simultaneously.

**Required metadata and setup:** Little-endian stack object Pair at a known eight-byte-aligned stack slot; fields at offsets 0 and 4. mutate has an ordinary, returning prototype and unknown memory effects. saved is held in a compiler-profile-preserved register with explicitly declared unaffected storage. The caller explicitly reserves and restores a 32-byte frame; the selected generic CALL model preserves SP and has no unmodeled implicit stack push.

<table>
<thead><tr><th>Low P-Code input (pseudo)</th><th>Expected C (approximate)</th></tr></thead>
<tbody><tr>
<td valign="top"><pre><code>entry:
  SP:8 = INT_SUB SP, 32:8
  local:8 = COPY SP
  initial:8 = PIECE input_hi:4, input_lo:4
  STORE(data, local, initial)
  saved:8 = COPY initial
  interior:8 = INT_ADD local, 3:8
  ARG0:8 = COPY interior
  ARG1:4 = COPY mode:4
  CALL code(mutate)
after_call:
  local = COPY SP
  lo:4 = LOAD(data, local)
  p:8 = INT_ADD local, 4:8
  hi:4 = LOAD(data, p)
  current:8 = PIECE hi, lo
  result:8 = INT_XOR saved, current
  SP = INT_ADD SP, 32:8
  RET(result)</code></pre></td>
<td valign="top"><pre><code>struct Pair { uint32_t lo, hi; };

/* mutate accesses the object representation as bytes. */
uint64_t escaped(uint32_t lo, uint32_t hi,
    uint32_t mode) {
  struct Pair local = {lo, hi};
  uint64_t saved = ((uint64_t)hi &lt;&lt; 32) | lo;
  mutate((uint8_t *)&amp;local + 3, mode);
  uint64_t current =
      ((uint64_t)local.hi &lt;&lt; 32) | local.lo;
  return saved ^ current;
}</code></pre></td>
</tr></tbody>
</table>

**Boundary vectors:** Callee stubs: no write; write one byte; write four bytes at interior offsets 0..3; write bytes 0 and 3 only; write the same values already present. Modes select distinct mutations and may clobber all declared scratch registers.

**Required checks:** The old saved value survives, while affected object bytes are read after the call. Do not fold current to initial or manufacture a second unrelated local object. Test full call-effect invalidation even if a stub's particular write happens to leave one field unchanged.

<a id="lp12"></a>

## LP12: VolatilePollingReadReadAckReadOrdering

**Why this is difficult:** Each unsuccessful iteration must perform two reads of the same volatile status register. Success performs a data read, an acknowledgment write, and another status read. Read-to-clear behavior makes repeated values and event order observable.

**Required metadata and setup:** Fixed provider volatile ranges for status, data_register and ack, with named uint32 symbols. The model is scripted device behavior, not concurrent-thread synchronization. MemoryProvider is analysis metadata; runtime event verification requires a separate execution oracle.

<table>
<thead><tr><th>Low P-Code input (pseudo)</th><th>Expected C (approximate)</th></tr></thead>
<tbody><tr>
<td valign="top"><pre><code>entry:
  left:4 = COPY budget:4
head:
  c:1 = INT_EQUAL left, 0:4
  CBRANCH timeout, c
  left = INT_SUB left, 1:4
  a:4 = LOAD(data, status_address:8)
  b:4 = LOAD(data, status_address:8)
  first:4 = INT_AND a, 1:4
  second:4 = INT_AND b, 2:4
  ok_a:1 = INT_NOTEQUAL first, 0:4
  ok_b:1 = INT_NOTEQUAL second, 0:4
  ready:1 = BOOL_AND ok_a, ok_b
  CBRANCH success, ready
  BRANCH head
success:
  value:4 = LOAD(data, data_address:8)
  token:4 = INT_XOR a, b
  STORE(data, ack_address:8, token)
  final:4 = LOAD(data, status_address:8)
  result:4 = INT_XOR value, final
  RET(result)
timeout:
  RET(0:4)</code></pre></td>
<td valign="top"><pre><code>/* All four symbols refer to volatile device storage. */
uint32_t poll(uint32_t budget) {
  while (budget != 0) {
    --budget;
    uint32_t a = *status;
    uint32_t b = *status;
    if ((a &amp; 1U) == 0 || (b &amp; 2U) == 0)
      continue;
    uint32_t value = *data_register;
    *ack = a ^ b;
    uint32_t final = *status;
    return value ^ final;
  }
  return 0;
}</code></pre></td>
</tr></tbody>
</table>

**Boundary vectors:** Budgets 0, 1, 2 and 64. Script alternating ready bits, identical successive values, read-to-clear transitions, and an acknowledgment that changes the final status. Include a=0 so b must still be read.

**Required checks:** Compare the ordered trace, not just the result: two status reads per attempted iteration, and on success data-read/ack-write/status-read in that order. No CSE, hoisting, short-circuit suppression of the second read, or removal of acknowledgment is permitted.

<a id="lp13"></a>

## LP13: IeeeNaNSignedZeroAndNarrowedDifference

**Why this is difficult:** Quiet NaNs, signed zero, float64-to-float32 rounding, and a protected reciprocal interact. A numeric conversion mistaken for a bit reinterpretation destroys zero sign tags; eliminating the intermediate narrowing changes which reciprocal paths are reachable.

**Required metadata and setup:** IEEE binary64 and binary32 storage, round-to-nearest ties-to-even, gradual underflow, and no fast-math. Floating exception flags, signaling NaNs and NaN payload preservation are outside this case's contract. Zero sign bits are read by same-width COPY, not INT2FLOAT or FLOAT_TRUNC.

<table>
<thead><tr><th>Low P-Code input (pseudo)</th><th>Expected C (approximate)</th></tr></thead>
<tbody><tr>
<td valign="top"><pre><code>entry:
  nx:1 = FLOAT_NAN x:8
  ny:1 = FLOAT_NAN y:8
  nan:1 = BOOL_OR nx, ny
  CBRANCH input_nan, nan
  zx:1 = FLOAT_EQUAL x, +0.0:8
  zy:1 = FLOAT_EQUAL y, +0.0:8
  both_zero:1 = BOOL_AND zx, zy
  CBRANCH zeros, both_zero
normal:
  diff:8 = FLOAT_SUB x, y
  narrow:4 = FLOAT2FLOAT diff
  wide:8 = FLOAT2FLOAT narrow
  nan = FLOAT_NAN wide
  CBRANCH derived_nan, nan
  zero:1 = FLOAT_EQUAL wide, +0.0:8
  CBRANCH rounded_zero, zero
  reciprocal:8 = FLOAT_DIV 1.0:8, wide
  negative:1 = FLOAT_LESS reciprocal, +0.0:8
  CBRANCH negative_result, negative
  RET(4:4)
negative_result:
  RET(5:4)
zeros:
  xb:8 = COPY x
  yb:8 = COPY y
  sx:8 = INT_RIGHT xb, 63:4
  sy:8 = INT_RIGHT yb, 63:4
  tag:8 = INT_LEFT sx, 1:4
  tag = INT_ADD tag, sy
  tag = INT_ADD tag, 10:8
  result:4 = SUBPIECE tag, 0:4
  RET(result)
input_nan:
  RET(3:4)
rounded_zero:
  RET(6:4)
derived_nan:
  RET(7:4)</code></pre></td>
<td valign="top"><pre><code>/* bits64 uses memcpy, never a numeric cast. */
uint32_t classify_difference(double x, double y) {
  if (isnan(x) || isnan(y)) return 3;
  if (x == 0.0 &amp;&amp; y == 0.0) {
    uint32_t sx = (uint32_t)(bits64(x) &gt;&gt; 63);
    uint32_t sy = (uint32_t)(bits64(y) &gt;&gt; 63);
    return 10U + 2U * sx + sy;
  }
  float narrow = (float)(x - y);
  double wide = (double)narrow;
  if (isnan(wide)) return 7;
  if (wide == 0.0) return 6;
  double reciprocal = 1.0 / wide;
  return reciprocal &lt; 0.0 ? 5U : 4U;
}</code></pre></td>
</tr></tbody>
</table>

**Boundary vectors:** Both input positions containing quiet NaN; all four +/-0 pairs; equal positive and negative infinities; opposite infinities; positive/negative differences 2^-150 and 2^-149, plus neighbors of float32 rounding midpoints.

**Required checks:** Check classification tags bit-for-bit and prove no reciprocal is evaluated on a narrowed-zero or NaN route. Keep the float32 round trip visible in semantics even if the printer changes its spelling. Do not assume floating comparisons obey integer total-order rewrites.

<a id="lp14"></a>

## LP14: SignedSparseSwitchFallthroughInsideLoop

**Why this is difficult:** An eight-entry computed jump has shared destinations, signed byte normalization, real fallthrough, outer-loop continue, and early function return. The unsigned range guard must reject keys below -3 as well as keys above 4.

**Required metadata and setup:** Signed-byte code array; immutable eight-entry table of code-space addresses. Table entries for keys -3..4 are A,A,B,C,C,D,E,F. First exercise native table recovery without jump-table overrides; explicit metadata may be used only as a separately labeled diagnostic variant.

<table>
<thead><tr><th>Low P-Code input (pseudo)</th><th>Expected C (approximate)</th></tr></thead>
<tbody><tr>
<td valign="top"><pre><code>entry:
  i:8 = COPY 0:8
  acc:4 = COPY seed:4
head:
  c:1 = INT_LESS i, count:8
  CBRANCH body, c
  BRANCH done
body:
  p:8 = INT_ADD codes:8, i
  byte:1 = LOAD(data, p)
  key:4 = INT_SEXT byte
  index:4 = INT_ADD key, 3:4
  outside:1 = INT_LESS 7:4, index
  CBRANCH default_case, outside
  index64:8 = INT_ZEXT index
  offset:8 = INT_LEFT index64, 3:4
  p = INT_ADD table_address:8, offset
  target:8 = LOAD(data, p)
  BRANCHIND target
A:
  acc = INT_ADD acc, 10:4
  BRANCH B
B:
  acc = INT_XOR acc, 5:4
  BRANCH post_switch
C:
  BRANCH increment
D:
  BRANCH done
E:
  acc = INT_SUB acc, 7:4
  BRANCH F
F:
  i32:4 = SUBPIECE i, 0:4
  acc = INT_ADD acc, i32
  BRANCH post_switch
default_case:
  acc = INT_XOR acc, 255:4
post_switch:
  acc = INT_MULT acc, 3:4
  acc = INT_ADD acc, 1:4
increment:
  i = INT_ADD i, 1:8
  BRANCH head
done:
  RET(acc)</code></pre></td>
<td valign="top"><pre><code>uint32_t dispatch_codes(const int8_t *codes,
    uint64_t count, uint32_t seed) {
  uint32_t acc = seed;
  for (uint64_t i = 0; i != count; ++i) {
    switch (codes[i]) {
      case -3: case -2:
        acc += 10U;
        /* Fall through to the -1 action. */
      case -1:
        acc ^= 5U; break;
      case 0: case 1:
        continue;
      case 2:
        return acc;
      case 3:
        acc -= 7U;
        /* Fall through to the 4 action. */
      case 4:
        acc += (uint32_t)i; break;
      default:
        acc ^= 255U; break;
    }
    acc = acc * 3U + 1U;
  }
  return acc;
}</code></pre></td>
</tr></tbody>
</table>

**Boundary vectors:** All 256 byte patterns as single-element inputs; empty input; sequences mixing fallthrough, continue, default and early-return keys. Include -128, -4, -3, -1, 0, 1, 2, 3, 4, 5, 127.

**Required checks:** Reject every out-of-range table read, including wraparound from negative normalized keys. Compare all case semantics and successor routes; shared targets must retain all labels. The continue route skips post_switch, and key 2 prevents any later array read.

<a id="lp15"></a>

## LP15: HiddenStructureReturnJoinWithNoReturnExit

**Why this is difficult:** Two conditional calls write a common 24-byte hidden-return buffer and can mutate an aliased input. A pre-call scalar must survive call clobbers; a post-call scalar must be reloaded. A status branch invokes a no-return callee, making the following poison record unreachable.

**Required metadata and setup:** Record fields: lo at 0 (u64), hi at 8 (u64), status at 16 (u32), tag at 20 (signed byte), size 24. Both factory prototypes share hidden_return_storage and explicit input/seed/signed-tag argument storage. fatal has no_return=true. Use a matching generic compiler profile with stack and scratch/preserved-register effects. Reserve a 48-byte frame, restore it on ordinary return, and preserve both saved and input_saved across calls. CALL preserves SP; no implicit stack push is assumed.

<table>
<thead><tr><th>Low P-Code input (pseudo)</th><th>Expected C (approximate)</th></tr></thead>
<tbody><tr>
<td valign="top"><pre><code>entry:
  SP:8 = INT_SUB SP, 48:8
  local:8 = COPY SP
  input_saved:8 = COPY input:8
  before:8 = LOAD(data, input_saved)
  saved:8 = COPY before
  SRET:8 = COPY local
  ARG1:8 = COPY input_saved
  ARG2:8 = COPY before
  ARG3:4 = INT_SEXT tag:1
  c:1 = INT_NOTEQUAL choose:1, 0:1
  CBRANCH factory_one, c
factory_zero:
  CALL code(make_zero)
  BRANCH joined
factory_one:
  CALL code(make_one)
  BRANCH joined
joined:
  local = COPY SP
  p:8 = INT_ADD local, 16:8
  status:4 = LOAD(data, p)
  bad:1 = INT_EQUAL status, 255:4
  CBRANCH failure, bad
  lo:8 = LOAD(data, local)
  p = INT_ADD local, 8:8
  hi:8 = LOAD(data, p)
  p = INT_ADD local, 20:8
  returned_tag:1 = LOAD(data, p)
  signed_tag:8 = INT_SEXT returned_tag
  after:8 = LOAD(data, input_saved)
  result:8 = INT_XOR saved, after
  result = INT_XOR result, lo
  result = INT_XOR result, hi
  result = INT_XOR result, signed_tag
  SP = INT_ADD SP, 48:8
  RET(result)
failure:
  CALL code(fatal)
poison_next_instruction:
  STORE(data, forbidden_address:8, 1:1)
  RET(0:8)</code></pre></td>
<td valign="top"><pre><code>struct Record {
  uint64_t lo, hi;
  uint32_t status;
  int8_t tag;
};

uint64_t joined_return(struct Record *input,
    int8_t tag, uint8_t choose) {
  uint64_t before = input-&gt;lo;
  struct Record r;
  if (choose != 0)
    r = make_one(input, before, (int32_t)tag);
  else
    r = make_zero(input, before, (int32_t)tag);
  if (r.status == 255U)
    fatal(); /* Declared _Noreturn. */
  return before ^ input-&gt;lo ^ r.lo ^ r.hi ^
      (uint64_t)(int64_t)r.tag;
}</code></pre></td>
</tr></tbody>
</table>

**Boundary vectors:** Both factory choices; factories returning different lo/hi/tag values while mutating input->lo; tags -128, -1, 0, 127; status 0, 254 and 255. Stubs deliberately clobber every profile-declared scratch register.

**Required checks:** Validate hidden output storage and signed input/output extension, and compare all contributing fields. Do not expose SRET as an accidental extra public parameter. On status 255, there is no ordinary return and no forbidden STORE; the poison operations occupy a separate next instruction record.

## Critical review before implementation

### Decisions retained

1. **Preserve the difficult graph and data dependencies.** LP01 keeps three entries to one
   component; LP02 keeps a cyclic permutation and two latches; LP03 uses a genuinely overlapping
   two-byte/four-byte pair. During review, the initial LP03 offsets +1 and +3 were corrected to
   +1 and +2: the first pair was adjacent, so it would not have exercised overlapping writes.
2. **Observe enough output to catch boundary errors.** LP02 checks three separate fields; LP04
   checks four limbs and the final flag; LP05 checks both quotient limbs and remainder; LP06 checks
   the wide value before byte clamping. A lone checksum can hide a failed intermediate invariant.
3. **Treat effects as observable results.** LP08 checks whether dangerous operations execute;
   LP09 checks the full arena; LP12 checks an ordered device trace; LP15 checks non-return and
   absence of the poison write. Numeric equality alone is insufficient.
4. **Allow faithful fallback C.** Gotos for irreducible graphs and explicit limb operations or
   representation helpers for wide values are legitimate. Readability is a separate goal.
   Plain signed arithmetic with undefined overflow, unsafe casts or a changed event order is not.
5. **Bound stress deterministically.** Loop counts and inputs are explicit; LP05 always has
   128 iterations on success. Add no unbounded random graph generation or exponentially large
   example. Complexity comes from interacting invariants, not merely a large fixture.

6. **Model stack ownership and live call storage explicitly.** LP11 and LP15 reserve frames
   before passing their addresses to callees. They restore SP on ordinary return, derive local
   addresses again after calls, and retain pre-call scalars/pointers in declared unaffected storage.
   A physically clobbered argument register cannot stand in for a saved C variable.

### Candidates rejected or narrowed

- A basic for-loop, ordinary switch, one unused volatile load or another constant PIECE/SUBPIECE
  example would largely duplicate existing coverage. Their harder combinations are retained.
- Explicit input phi nodes would bypass Low P-Code-to-SSA construction, so they are excluded.
- Invalid division or shifts on an actually executed route cannot use ordinary C as a reliable
  behavior oracle. LP08 guards those operations and verifies the guards instead.
- Assertions demanding one exact optimized phi count or block layout would couple the tests to
  legitimate optimization choices. Check route consistency and behavior, then capture a reviewed
  full golden report.
- A polymorphic indirect factory call returning a hidden structure was considered. The current
  public TypeKind has no function type carrying a function-pointer prototype. The plan therefore
  selects conditional **direct** factory calls for LP15, using supported per-address prototypes.
  A future indirect version must first establish a real callsite-prototype contract; silently
  resolving it to a direct call would not test the intended boundary.
- Tests for CPU-specific flags, privileged instructions, atomic memory order or language-specific
  exception unwinding would need contracts beyond these portable Low P-Code operations. No
  invented CALLOTHER effect is used to hide that missing setup.
- Signaling NaNs, floating exception flags and NaN payload identity are excluded from LP13.
  Its explicit contract still covers quiet NaNs, signed zero, narrowing and evaluation guards.

### Fixture and oracle prerequisites

The existing provider, metadata builder, High P-Code graph and full Markdown golden pipeline are
usable foundations. The current generic architecture has only 32-bit pointers and two registers:
these examples need a test-only expanded register map and a matching compiler profile, especially
LP11 and LP15. Check the profile's stack semantics, return model and scratch/unaffected registers
before interpreting an ABI failure as a decompiler regression.

The inspected harness exposes analysis artifacts; it does **not** establish an existing executor
for arbitrary Low P-Code or arbitrary printed C. Design the future validation in explicit layers:

| Layer | Required evidence | Limitation |
|---|---|---|
| Provider input | Exact opcodes, widths, instruction records, memory attributes and decode requests | Confirms submitted semantics, not transformed output |
| Native analysis | Completed artifacts, valid High CFG/phi routes, typed storage and effect/control dependencies | Optimized graphs need semantic interpretation |
| Reviewed C and golden | Paired reference above; complete per-scenario report under the owning reports directory | A golden can preserve a bug if accepted without review |
| Differential execution | Independent bit-vector/arbitrary-precision reference versus the actual transformed result, including memory and event traces | Requires test infrastructure work; do not claim it exists |

For executable checking, evaluate a small test-only Low P-Code interpreter and a runner for
**the decompiler's actual emitted result**. Whole-C execution can require a documented compatibility
layer for printer helpers; alternatively, execute the transformed High P-Code and separately audit
C emission. Running only the handwritten C shown here would not validate the decompiler. Never
reconstruct the tested result from the expected C or normalize away signedness, guards or effects.

If execution infrastructure is not added in the implementation phase, the tests must explicitly
state that they provide graph/C/golden regression coverage, rather than demonstrated full semantic
equivalence. LP12 in particular cannot obtain runtime volatile-event traces from MemoryProvider:
that provider supplies analysis bytes and metadata.

## Proposed implementation order

1. Prepare one reusable generic Low P-Code fixture with documented register allocation, pointer
   widths and compiler-profile storage. Reuse ScriptedPcodeProvider and existing report generation.
   Decide the execution-oracle scope and its additional infrastructure before counting semantic
   execution as a delivered assertion.
2. Add LP01, LP02, LP03 and LP08 first: these expose CFG, heritage and control-dependence errors
   with small, understandable inputs. Include LP02's negative relative-branch encoding.
3. Add LP04, LP05 and LP07: verify wide arithmetic using independent bit-vector calculations.
4. Add LP09, LP11, LP12, LP14 and LP15: validate memory/call effects, switch recovery and profile
   requirements. Use real readonly table bytes for LP14; do not replace native recovery by overrides.
5. Add LP06, LP10 and LP13: validate signed boundaries, both data-endian variants and precise IEEE
   input bit patterns. Each LPxx remains one logical scenario even when parameterized by a variant.
6. Review generated-versus-fixed golden diffs case by case and document any unsupported behavior.
   A crash, missing feature or wrong output is a finding to resolve, not a reason to weaken the
   reference contract silently.

## Future implementation validation

Use the focused repository wrapper after implementation:

```powershell
.\build.bat decompiler --test --gtest_filter=DecompilerLowPcode.Advanced*
```

Then run the complete decompiler test mode at the appropriate milestone:

```powershell
.\build.bat decompiler --test
```

Measure command durations and record failures in the implementation execution report.
Any full-project check must have a stated integration reason. Do not run formatting or static
analysis tools without a separate user request.

For every case, review required comments, raw-to-High provenance, reachable paths, storage widths,
metadata and the complete generated Markdown report. Add boundary vectors before broadening
deterministic randomized coverage; use a recorded seed if randomized vectors are later adopted.

## Planning status

- [x] Audit the relevant existing integration and datatest coverage.
- [x] Select 15 distinct difficult combinations and write paired Low P-Code/C listings.
- [x] Review the plan for false novelty, invalid low input, unsafe reference C and unsupported metadata.
- [x] Specify semantic observables, boundary vectors and implementation prerequisites.
- [x] Implement the scenarios after the user requests that phase.
- [ ] Establish and run differential execution oracles. The current integration harness has no executor for
  arbitrary Low P-Code or emitted C; delivered checks are provider input, native analysis, C contracts and goldens.
- [x] Build, run and review all new golden reports.

## Implementation review (2026-10-09)

- Added all 15 planned scenarios to `services/decompiler/tests/decompiler_integration_tests.cppm`; the endian case
  has separate little- and big-endian runs, so the suite owns 16 complete Markdown reports.
- The signed sparse-switch scenario exposed a C-printer bug: labels recovered from a one-byte signed switch were
  formatted from wider sign-extended values, producing `-0xffffff03` instead of `-3`. The test remains an expected-C
  contract; the printer now masks to the typed width before signed formatting, and the reviewed golden shows cases
  `-3`, `-2`, and `-1`.
- `build.bat decompiler --test --gtest_filter=DecompilerLowPcode.Advanced*` passed after the printer fix.
- `build.bat decompiler --test` passed all registered decompiler checks, including 204 cases in the main test binary.
- Boundary vectors remain design references rather than executed inputs: no independent Low P-Code / transformed-C
  runner was added. Do not interpret graph, C, or golden assertions as differential semantic execution.

Execution details for the original planning phase:
[planning execution report](2026-10-09_09-44-26_advanced-low-pcode-test-plan.md).
