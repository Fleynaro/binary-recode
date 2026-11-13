# Global DFG Markdown Reports

Checked-in integration reports are grouped by the behavior they explain. The report generator uses the same categories
for build-tree outputs, so a failed snapshot comparison maps directly to its reviewed baseline.

- [`abi/`](abi/) contains calling-convention, register, and stack-argument cases.
- [`bitfields/`](bitfields/) contains packed-mask, subpiece extraction, piece composition, and unaligned bit-range cases.
- [`control_flow/`](control_flow/) contains CFG-focused fixtures such as PHI diamonds and irreducible flow.
- [`interprocedural/`](interprocedural/) contains call, return, recursion, and cross-function transit cases.
- [`memory/`](memory/) contains pointer, memory-fragment, alias, and out-parameter cases.
- [`performance/`](performance/) contains the non-golden million-node timing artifact when produced by the test run.
- [`simd/`](simd/) contains vector-lane and wide-to-narrow memory projection cases.

The [guarded recursive-memory branch report](memory/BranchingRecursiveMemoryCycleKeepsGuardedOverwriteAlternatives.md)
shows the bounded A -> B -> A summary when the root's post-call conditional has two exact terminal stores. It keeps
the two branch guards and store provenance distinct, excludes the child's overwritten intermediate value, and
retains the unbounded-cycle frontier. The raw resolver marks each exact guarded leaf MUST; the recursive component
summary keeps the finite values MAY because it separately reports an unbounded activation frontier.
The [memory-preserving sibling](memory/BranchingRecursiveMemoryCyclePreservesMemoryOnOneLeaf.md) shows the paired
fallback: one root branch does not write, so the resolver retains the child's 0xB2 value and does not publish an
exact-overwrite SCC equation.

The [full-width temporary-copy return relay](interprocedural/ReturnRelaySummaryAcceptsFullWidthCopyAliases.md)
shows a transit function reading RAX into unique space while preserving the call result. Its query section compares the
iterative summary with the recursive reference and documents the accepted-copy count emitted by summary telemetry.
The paired [fallback report](interprocedural/UnsafeReturnRelayAliasesStayOnGeneralResolver.md) shows why partial-width
copies, computed temporary values, and writes to RAX stay on the general resolver; each result is compared with the
recursive reference and visualized from the caller's observed return effect.
The [body-replacement report](interprocedural/ReplacedRelayBodyInvalidatesSummaryAndUsesNewReturnDefinition.md)
captures a same-identity callee replacement: a previously eligible full-width unique COPY relay is replaced by a
body that writes RAX, and the unchanged caller resolves the new graph revision without reusing the stale summary.

The [stack-address translation report](interprocedural/CallsiteStackAddressTranslationKeepsCallsiteOffsetsSeparate.md)
shows two calls passing distinct `RSP`-relative objects to one callee. Exact query-time rebasing maps caller offsets
`+0x104` and `+0x204` onto callee `RCX+0x4`, with separate callsite routes and traversal diagrams. These static
coordinates do not establish runtime frame activation identity.

The [nested stack-address report](interprocedural/CallsiteNestedStackAddressTranslationComposesRelayAdjustments.md)
shows `RSP+0x104 -> relay RCX+4 -> writer RDX-0xc` across two call boundaries. The relay deliberately keeps the
original pointer in RCX and passes its adjusted pointer in RDX. The report and test distinguish the actual STORE base
from other ABI pointer slots that happen to hold the same root at a different displacement.

The [nested partial-fragment report](interprocedural/CallsiteNestedStackAddressTranslationComposesPartialByteFragments.md)
uses the same exact two-hop rebasing with a 2-byte STORE inside a caller-seeded 4-byte range. It shows the observed
address-order map (caller byte 0, writer bytes 1-2, caller byte 3), both original STORE identities, the translated
call route, and an additional 5-byte query whose uncovered byte remains Unknown.

Generated copies live under `build/test-reports/global_dfg/<category>/`. Semantic reports are compared as complete
Markdown snapshots; timing output remains build-only and is not a golden. The applied class-recovery example owns a
separate report set under [`../simple_class_recovery/reports/class_recovery/`](../simple_class_recovery/reports/class_recovery/).
