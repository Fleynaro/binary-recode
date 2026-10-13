# Hypothesis System: Archived Implementation Deep Dive

> **Archive notice (2026-10-13):** This is a historical source map, not a description of the current implementation. Several hypothesis kinds and their dependent workflows described below were removed; use the current source and tests for supported behavior. The dated details are retained as project history.

**Purpose:** This document explains the current hypothesis system and serves as a source map for navigating its implementation. It covers what is represented, which code produces it, when production runs, how support and persistence work, and which parts remain incomplete.

**Status basis:** Source links point to the current checkout. The progress report's dated implementation journal runs through checkpoint 81 (2026-10-09). Some opening summary and priority statements are older than later checkpoints; where they differ, this document distinguishes the dated checkpoint, current module documentation, and source code instead of treating the original integration plan as a statement of completed behavior.

## Contents

1. [Mental model](#1-mental-model)
2. [What a hypothesis is](#2-what-a-hypothesis-is)
3. [Current hypothesis catalogue](#3-current-hypothesis-catalogue)
4. [When CFG and DFG hypotheses are created](#4-when-cfg-and-dfg-hypotheses-are-created)
5. [What the graph publication pass does next](#5-what-the-graph-publication-pass-does-next)
6. [ABI evidence before endpoint hypotheses](#6-abi-evidence-before-endpoint-hypotheses)
7. [ABI CALL ENDPOINT: argument binding](#7-abi-call-endpoint-argument-binding)
8. [ABI CALL RETURN: return-value binding](#8-abi-call-return-return-value-binding)
9. [Struct-field analysis](#9-struct-field-analysis)
10. [Array-field candidates](#10-array-field-candidates)
11. [SameType in detail](#11-sametype-in-detail)
12. [Conditions and guards](#12-conditions-and-guards)
13. [Type aggregates and materialization](#13-type-aggregates-and-materialization)
14. [Support, storage, replay, and invalidation](#14-support-storage-replay-and-invalidation)
15. [Queries, RPC, and the Hypothesis List](#15-queries-rpc-and-the-hypothesis-list)
16. [What is not established yet](#16-what-is-not-established-yet)
17. [Source map](#17-source-map)
18. [How to read the plan and progress report](#18-how-to-read-the-plan-and-progress-report)

## 1. Mental model

The word **hypothesis** means an immutable proposition with a stable identity. It does not mean that the proposition is currently trusted, selected, or even supported. A second object, a derivation recipe, says which other propositions are required to justify it. A third object, a support activation, says that one producer or user action currently asserts that recipe.

The runtime computes current eligibility from the active support graph. It does not delete a proposition merely because its current support goes away. Independent recipes can support the same proposition, so one support can be withdrawn while another keeps it eligible.

The normal native graph path is:

1. Resolve an exact function-body candidate.
2. Decompile that candidate and obtain a complete native result.
3. Create CFG and DFG propositions from that result.
4. In the same publication pass, derive entry fields, arrays, conditions, guards, and call targets.
5. Derive cross-function ABI endpoints when the exact caller and callee graph evidence are available.
6. Derive endpoint-scoped SameType, fields, and arrays where their stricter evidence requirements hold.
7. Validate and append one event batch.
8. Replay the append-only history into a copy-on-write hypothesis projection.
9. Serve pinned query pages to RPC, resolver, and the Hypothesis List.

Some work is immediate in the same decompilation completion callback. Some needs a second function's stored DFG and therefore runs later when that counterpart becomes available. A delayed link does not normally trigger another decompilation by itself.

This design is a migration foundation alongside the older project model, not yet a wholesale replacement of the selected-program model. Existing analysis state, compatibility APIs, and some generated-source paths remain. The integration plan describes a broader destination than the currently completed implementation.

Core references: [hypothesis identity and derivation types](../../core/domain/hypothesis.cppm), [event schemas](../../core/events/hypothesis_events.cppm), [runtime registry](../../runtime/hypotheses/hypothesis_store.cppm), and the [registry overview](../../runtime/hypotheses/README.md).

## 2. What a hypothesis is

### 2.1 Identity and payload

The shared identity contains:

- **kind**: a versioned string such as **StructFieldHypothesis.v1**;
- **subject**: the stable semantic anchor the proposition is about;
- **payload key**: the canonical, encoded proposition content;
- **scope**: the project/resource or other semantic scope in which it applies;
- **required references**: mandatory owner identities that must remain valid for this proposition to be considered.

The record ID is derived from canonical identity content using SHA-256. The registry retains the full canonical key as well as the public stable ID so it can detect an ID collision rather than silently merging different content. Repeating the same content gives the same proposition ID; different support does not by itself change that ID.

Kinds are strings rather than members of one exhaustive central enum. This makes the registry extensible, but it also means the source catalogue in this document is based on current production record-construction sites, not on a single master type list.

### 2.2 Owners, premises, recipes, and activations are different things

- A **required reference** on the proposition is an ownership/lifetime constraint. For example, a DFG requires its exact body and CFG owners.
- A **derivation premise** is evidence consumed by one recipe. If a recipe lists premises A, B, and C, all three are required together.
- A **derivation recipe** is identified by its conclusion, rule key, scope, and premise set. It records how one proposition can be supported.
- A **support activation** is a producer/action-specific assertion that the recipe is live. A recipe can have more than one activation, and a proposition can have multiple independent recipes.

The ordinary support logic is **AND within a recipe, OR between recipes**. A recipe becomes sufficient only when all of its mandatory owners and premises are grounded and at least one activation is active. One alternative recipe can keep the same conclusion eligible after another recipe is withdrawn.

This distinction prevents “record exists” from being confused with “current evidence exists.” A **HypothesisRecorded** event records identity and payload. It does not alone make a hypothesis eligible.

### 2.3 Resolution is another layer

Supported propositions can coexist. A resolver or explicit preference can produce a chosen interpretation for a consumer, but selecting a candidate is not proof that every competing candidate was false. The current implementation has some selection and materialization operations, but the larger plan's single selected-program view is not fully migrated to hypothesis-derived state.

References: [identity and derivation definitions](../../core/domain/hypothesis.cppm#L17), [resolver](../../runtime/hypotheses/hypothesis_resolver.cppm), and [selection preference creation](../../runtime/project/project_session.cppm#L7105).

## 3. Current hypothesis catalogue

The following list separates durable propositions from a resolver result that is synthesized during resolution. “Generated by” describes current producer paths, not every future source imagined in the integration plan.

| Kind | What the proposition means | Current creation path |
|---|---|---|
| **FunctionBodyHypothesis.v1** | One exact candidate function body, with stable resource/space/entry identity and exact body range/instruction evidence. Multiple candidates at an entry can coexist. | Legacy/compatibility analysis is shadow-imported into the hypothesis layer; candidate APIs and user selection then refer to exact body candidate IDs. See [legacy adapter](../../runtime/project/analysis/legacy_analysis_adapter.cppm#L2091) and [project candidate flow](../../runtime/project/project_session.cppm#L6627). |
| **FunctionNameHypothesis.v1** | A name interpretation for one function-body subject. It depends on the exact body candidate; it is not the function body itself. | Legacy import and supported user rename flows. See [legacy adapter](../../runtime/project/analysis/legacy_analysis_adapter.cppm#L2108) and project-session rename/selection code. |
| **FunctionPrototypeHypothesis.v1** | A candidate return/parameter prototype tied to one exact function body and the imported type references it uses. This is the prototype proposition; there is no general ParameterHypothesis producer in the current path. | Imported from legacy function signatures by the adapter. See [legacy adapter](../../runtime/project/analysis/legacy_analysis_adapter.cppm#L2128). |
| **DataTypeHypothesis.v1** | A recovered/imported data-type descriptor, including referenced type identities. | Shadow-import of legacy data types. Removed or unreachable legacy descriptors have their migration-owned support withdrawn. See [legacy adapter](../../runtime/project/analysis/legacy_analysis_adapter.cppm#L1963). |
| **FunctionSelectionPreference.v1** | A user choice/preference for a body candidate. It records selection intent, not an additional proof that the body is correct. | Created by the explicit function-candidate selection path. See [project session](../../runtime/project/project_session.cppm#L7105). |
| **HighControlFlowGraphHypothesis.v1** | The candidate's exported High-level CFG: blocks, control-flow edges, branch metadata, and exact body ownership. | Created from a complete candidate-aware native decompilation result. See [graph record creation](../../core/domain/high_pcode_graph.cppm#L3142). |
| **FunctionDataFlowGraphHypothesis.v1** | The candidate's exported High P-code data-flow graph: values, operations, definitions/uses, phi routing, instruction provenance, raw Low P-code and captured ABI/prototype evidence. | Created beside the CFG from the same result; it requires the exact body and CFG. See [graph record creation](../../core/domain/high_pcode_graph.cppm#L3148). |
| **CallTargetHypothesis.v1** | One exact callsite-to-body-candidate target interpretation. Different target candidates remain alternatives. | Derived from exact direct constant calls and from a bounded constant-valued CALLIND rule when it can be rederived safely. Dynamic or ambiguous targets stay unresolved. See [call-target model](../../core/domain/call_target.cppm#L24). |
| **ConditionExpressionHypothesis.v1** | A graph-scoped interpretation of a High P-code condition value used at a branch. | Created from branch-condition values during graph publication. Unsupported expression pieces stay opaque/unknown rather than being guessed. See [condition model](../../core/domain/condition_expression.cppm#L20). |
| **ConditionEdgeGuardHypothesis.v1** | The applicability condition for one exact CFG edge, with a precision label and context. | Created for candidate CFG edges during graph publication. It may be exact, a necessary over-approximation, or unknown. See [condition model](../../core/domain/condition_expression.cppm#L22). |
| **AbiCallEndpointBindingHypothesis.v1** | A static may-binding between one caller call-argument value and one callee entry ABI value. It is not a dynamic invocation record or a source parameter declaration. | Derived from an exact call target and compatible caller/callee graph and ABI evidence. See [argument endpoint model and rule](../../core/domain/abi_call_endpoints.cppm#L203) and [rule body](../../core/domain/abi_call_endpoints.cppm#L1026). |
| **AbiCallReturnEndpointBindingHypothesis.v1** | A static may-binding between one caller CALL result and one callee RETURN value through a shared ABI return slot. It does not prove invocation-sensitive pairing. | Derived from exact call/return sites, both graphs, raw return observations, and a complete compatible profile. See [return endpoint model](../../core/domain/abi_call_endpoints.cppm#L304) and [rule body](../../core/domain/abi_call_endpoints.cppm#L2858). |
| **SameTypeHypothesis.v1** | A scoped, level-specific equality relation between two type-interpretation subjects, optionally guarded and call-context-bound. | Created by narrow ABI call-boundary rules, explicit user type nomination, and aggregate route certificates. See [type relation model](../../core/domain/type_relations.cppm#L19). |
| **StructFieldHypothesis.v1** | A candidate member at a fixed byte offset and width on a stable type subject; field type and name can be unknown. It is not a complete structure layout. | Created from exact ABI pointer-slot accesses or exact endpoint pointee accesses; each access can independently support the same field proposition. See [field model and constructor](../../core/domain/struct_field.cppm#L20). |
| **ArrayFieldHypothesis.v1** | A candidate indexed/strided member interpretation with exact byte widths and unknown extents unless separate evidence supplies them. It is kept separate from scalar struct fields. | Created from complete endpoint-rooted or function-entry affine access scans, with strict pointer-root and path requirements. See [array model](../../core/domain/array_hypothesis.cppm#L25). |
| **TypeAggregateHypothesis.v1** | A partial or complete-known-field candidate assembled from an exact set of supported field propositions and any required SameType routes. | Explicitly built from a pinned field query, with separate partial and complete/currentness paths. It is not automatically inferred just because fields were observed. See [aggregate model](../../core/domain/type_aggregate.cppm#L17) and [project aggregate operations](../../runtime/project/project_session.cppm#L2766). |
| **ResolutionHypothesis:v1** | A synthesized resolution identity/result describing a resolver choice from currently supported candidates. | Constructed inside the resolver. Treat it as a derived read/resolution result, not as a normal producer-published semantic candidate. See [resolver](../../runtime/hypotheses/hypothesis_resolver.cppm#L754). |

No current production ParameterHypothesis or general semantic-tag hypothesis constructor was found. Prototypes can carry parameter slots, and ABI endpoint payloads have logical ordinals, but neither is the same thing as a source-level parameter proposition. The integration plan's wider catalogue includes future or aspirational kinds; it must not be read as proof that all of them are currently produced.

The legacy-imported kinds also mark a migration boundary: some project knowledge is still shadow-copied from the compatibility model. Native CFG/DFG and field production is much narrower than a complete replacement of legacy analysis.

## 4. When CFG and DFG hypotheses are created

### 4.1 Candidate-aware decompilation is the publication boundary

The exact path is in [ProjectSession::decompile](../../runtime/project/project_session.cppm#L5810), [decompile_candidate](../../runtime/project/project_session.cppm#L5908), and the completion callback at [the graph-publication call](../../runtime/project/project_session.cppm#L6018).

The ordinary function-key API first resolves a body candidate. If there is one eligible exact candidate matching the compatibility function's range, or a candidate has been explicitly selected, it routes through candidate-aware decompilation. If the candidate choice is ambiguous or unavailable, the compatibility path can still return a decompilation, but it does not necessarily have the exact candidate publication hook and therefore should not be treated as guaranteed CFG/DFG hypothesis production.

When the candidate-specific native decompilation completes, the callback passes that result directly to publish_candidate_graph_hypotheses. It does not run a second decompilation solely to build CFG/DFG. The hook requires a complete enough result: exact body, complete control-flow blocks/edges, P-code operations and values, and the provenance required by graph export. Incomplete or malformed exports do not produce a partial graph pair.

### 4.2 Therefore, can this happen on the function's first decompilation?

**Yes, if that first decompilation is candidate-aware and its result passes the completeness checks.** In that case, CFG and DFG records are formed in the same completion path as that first decompilation. They are not necessarily produced during the earlier initial binary scan or function discovery; the graph hypotheses arise when the candidate is actually decompiled.

The qualification matters: an ordinary compatibility decompile without an unambiguous exact candidate can succeed without publishing candidate graph hypotheses. The code's candidate-aware lifecycle is the reliable statement.

### 4.3 Graph contents and exact ownership

create_function_graph_hypothesis_records in [high_pcode_graph.cppm](../../core/domain/high_pcode_graph.cppm#L2980) converts the decompilation export into a CFG and DFG, validates both, derives canonical fingerprints, and creates the records. The CFG owns block/edge topology. The DFG captures values, operations, definition/use relations, phi predecessor routing, instruction provenance, and the raw/provider evidence needed by later analyses.

The DFG is not free-standing: its required owners include the exact function-body candidate and that candidate's CFG. The registry validates owner references, graph identities, SSA definitions and phi routes. Thus graph-local IDs can safely be interpreted only with the exact graph hypothesis that assigned them.

The native exporter captures the needed observations around [decompiler_impl.cppm](../../services/decompiler/src/decompiler_impl.cppm) and materializes the service result in [decompiler_service.cppm](../../services/decompiler/decompiler_service.cppm). The detailed graph export contract and limits are in [HIGH_PCODE_DFG_CFG.md](../../services/decompiler/HIGH_PCODE_DFG_CFG.md).

### 4.4 Repeated decompilation

Graph identity is content-derived. Re-exporting semantically identical graphs should reuse the same graph IDs instead of making another row solely because the function was decompiled again. Producer recipes and activations are likewise checked before publication. A changed graph payload gets a distinct proposition identity; lifecycle logic then determines whether old supports are explicitly withdrawn. The existence of a new graph ID alone is not a general promise that every older graph or descendant has been withdrawn.

## 5. What the graph publication pass does next

The hook begins at [publish_candidate_graph_hypotheses](../../runtime/project/project_session.cppm#L4046). It builds one ordered set of event drafts, validates the complete proposed closure, and publishes it at [the commit point](../../runtime/project/project_session.cppm#L5454). It does not append each record as an unrelated partial transaction.

The principal order and timing are:

1. **Create CFG and DFG.** The exact candidate body is already known. The DFG depends on the CFG.
2. **Immediately scan function-entry ABI slots for fields and arrays.** The hook calls [derive_function_entry_struct_fields](../../runtime/project/project_session.cppm#L4199) and [derive_function_entry_array_fields](../../runtime/project/project_session.cppm#L4206) from the just-created graph payloads.
3. **Create condition and edge-guard records.** Branch values and CFG edges use the same candidate CFG/DFG closure.
4. **Create exact call-target records.** These describe callsites in this candidate's DFG.
5. **Link calls when the other side's exact graph is available.** Return endpoints, argument endpoints, call-context SameType relations, and endpoint-rooted fields/arrays are derived from compatible caller/callee graph pairs.
6. **Commit the staged records, recipes, activations, and applicable withdrawals in a single project publication.**

So the answer to “generate CFG/DFG and immediately run struct-field analysis?” is **yes for function-entry struct-field inference**: it is invoked directly from that same candidate graph publication pass, not by a separate second decompilation. Endpoint-rooted struct fields are a different pass because an ABI endpoint and its callee DFG must exist first. The latter can be created later when another function's graph arrives.

The direct entry scan can work without a caller, imported prototype, or ABI call endpoint. It uses complete raw ABI slot observations and the DFG evidence for the entry value. The call-linked scan preserves the callsite context and has additional owner/evidence requirements.

## 6. ABI evidence before endpoint hypotheses

The ABI subsystem has several layers; the distinctions explain why a missing “parameter” row does not always mean the program has no argument.

### 6.1 Raw register-origin observations

[abi_register_evidence.cppm](../../core/domain/abi_register_evidence.cppm) analyzes raw Low P-code and ABI profile storage. It tracks which input-register byte ranges may still originate at function entry and snapshots eligible register ranges at call boundaries before call clobbering. It records profile, logical slot information when available, storage bytes, origin/site, and whether control-flow widening made the observation an over-approximation.

These are **storage-provenance observations**, not source parameter declarations. They do not alone say that a particular source variable is parameter 2 or that a caller value is linked to a callee value.

### 6.2 High DFG overlay

The graph export overlays those raw observations with High P-code values when the exact machine instruction, register/storage bytes, and value identity agree. Entry input values must be undefined by the DFG. For calls, High CALL/CALLIND operand zero is the target operand; argument operands begin after it. The overlay preserves operation ID, operand ordinal, value ID, intersecting bytes, and path precision.

If the overlay is incomplete, over budget, or has no matching High value, it does not manufacture a High candidate. A missing match is unknown, not proof that the ABI slot is unused.

References: [ABI raw observation model](../../core/domain/abi_register_evidence.cppm), [graph-side ABI High candidates](../../core/domain/high_pcode_graph.cppm), and [graph export details](../../services/decompiler/HIGH_PCODE_DFG_CFG.md).

## 7. ABI CALL ENDPOINT: argument binding

### 7.1 What the hypothesis says

AbiCallEndpointBindingHypothesis.v1 means: at this exact static callsite, under this exact resolved target candidate and supported ABI profile, this caller-side call argument may correspond to this callee-side entry ABI value.

It does **not** mean:

- this is a unique source-language parameter;
- the caller and callee share an object identity;
- a runtime invocation was observed;
- the linked bytes prove a C/C++ type;
- every callsite to this callee has the same context.

Several may-bindings can remain supported if the graph evidence permits alternatives.

### 7.2 Evidence and matching rule

The implementation is in [derive_abi_call_endpoint_bindings](../../core/domain/abi_call_endpoints.cppm#L1026). In outline it:

1. revalidates the exact call-target proposition, caller and callee body candidates, call instruction, raw Low P-code CALL, and High CALL/CALLIND operation;
2. checks that caller and callee graphs have complete ABI observations and compatible supported calling-convention profiles;
3. obtains caller High call-argument candidates and callee High entry-input candidates;
4. matches profile, logical ordinal, value class, exact register-slot storage, and the intersecting address-space-qualified byte pieces;
5. emits every justified candidate within resource bounds and retains the exact graph/value/op evidence and precision in its immutable payload.

In the native production path, the supported profile is currently narrow, notably the exact Windows x64 profile resolved for the active compiler/SLA configuration. A missing profile map, incompatible conventions, incomplete evidence, ambiguity beyond the supported rule, or budget exhaustion fails closed. A budget-exceeded pass discards partial outputs rather than publishing a subset that could look complete.

Direct calls and supported constant-resolved indirect calls can supply the target proposition. A dynamic or ambiguous indirect target cannot be linked this way. Stack arguments and general calling-convention inference are not covered.

### 7.3 The missing-DFG-argument fallback

There is a specific fallback, but it is easy to overread what it does:

- The normal source is the **caller's High DFG argument-use candidates** at the exact CALL/CALLIND instruction.
- The fallback is considered only when the caller has **no High call-argument candidates at all for that call instruction**.
- In that case, the rule can use the raw pre-clobber call-boundary register snapshot, but only for complete entry-backed byte pieces that can be matched against an exact callee entry value with the same ABI profile, slot ordinal/class, and storage.
- The resulting rule/evidence is marked as a raw call-boundary binding. It does not pretend a raw Low-Pcode register snapshot is a High SSA call-argument operand.

The fallback does **not** fill one unmatched slot when other High call-argument candidates exist. It also cannot conjure a callee entry value that the DFG did not export. If by “the DFG has no parameters” one means “there are no source-level parameter objects or prototype rows,” the endpoint logic does not need those objects: it binds ABI ordinals and graph values. If it means “the callee DFG has no exact input value for the slot,” then there is no candidate to link. If only the caller's High argument overlay is missing but the raw call-boundary snapshot and callee input are complete, the narrow fallback may recover it.

If the callee DFG has not been produced yet, that is also not evidence of an absent parameter. The endpoint remains unavailable/incomplete and can be reconsidered when the callee graph becomes available.

### 7.4 When it runs

The graph publisher has a return-link helper at [append_call_return_endpoint_supports](../../runtime/project/project_session.cppm#L4614), and performs endpoint generation when it can pair exact caller and callee graph evidence (for example, around [the available-target path](../../runtime/project/project_session.cppm#L4914) and [the late-linked target path](../../runtime/project/project_session.cppm#L5097)). If only the caller graph is present, it can still publish its call-target candidate but cannot yet conclude a callee endpoint. When the missing callee DFG arrives, the project scans supported call-target dependents and can link the pair without asking the decompiler to rerun.

## 8. ABI CALL RETURN: return-value binding

AbiCallReturnEndpointBindingHypothesis.v1 is separate from the argument endpoint. Its derivation begins at [derive_abi_call_return_endpoint_bindings](../../core/domain/abi_call_endpoints.cppm#L2858); project publication invokes it through the call/return helper linked above.

The rule requires an exact resolved target, caller/callee body and graph pair, and matching raw/High call-site evidence. The caller CALL/CALLIND must have a High output value. The callee side must have High RETURN input values that map back to raw Low-Pcode RETURN observations at their exact instruction sites.

For the currently supported ABI return profile, the rule compares the caller's call-result storage with the callee's return slot (logical ABI slot zero), then intersects the address-space-qualified byte pieces. Candidate identity retains the exact call output, raw RETURN index, High RETURN operation/input/value identities, return slot, profile, and graph owners. Where one instruction site has multiple raw RETURN operations and the stronger operation mapping cannot disambiguate them, the rule skips that ambiguous association.

This is a static may-link through ABI storage. It does not match a specific runtime invocation, establish that a returned value came from a particular call in the presence of recursion/nested calls, or infer a source-level return type. No emitted link is not a “void function” conclusion: missing graph evidence, incomplete ABI maps, unsupported storage, ambiguity, or budget exhaustion all leave the result unknown.

Argument and return endpoints are separately versioned, separately stored propositions with their own recipes and support lifecycle. Neither one directly asserts SameType; the pointer-specific SameType rules described next have additional memory-address evidence requirements.

## 9. Struct-field analysis

### 9.1 What a StructField proposition represents

The [StructField model](../../core/domain/struct_field.cppm#L20) stores a stable type subject, a nonnegative byte offset, an access width, optional field-type occurrence, optional guard, precision, and context. Current native reads/writes generally create a field with **unknown field type** and no recovered source name.

It is a candidate that one byte range is used as a member of a type occurrence. It is not:

- a complete structure declaration;
- proof of C/C++ layout, object extent, or alignment;
- proof that two equal offsets from unrelated subjects are the same type;
- a recovered member name or field type.

One exact access can support a candidate. If multiple LOAD/STORE operations imply the same immutable field identity, they add independent derivation recipes instead of duplicating the proposition.

### 9.2 Function-entry fields: immediate, uncalled-function path

derive_function_entry_struct_fields is called immediately after the new CFG/DFG are assembled. It handles a function even when no caller or prototype exists. The producer first requires complete exact ABI input-slot evidence and a complete graph. For the simple direct case, the ABI slot must be a full pointer-width value and the fixed-width memory access must have that value as its sole unscaled address root in the exact entry block.

The implementation also has deliberately bounded cases:

- a pointer copied to a register preserved by the exact ABI profile may be followed across a supported call only when the raw entry copy, call boundary, unchanged destination, and memory site all match;
- one F04-style two-input MULTIEQUAL/diamond case can produce separate fields with inverse exact branch guards when each operand is traced through bounded copies to its exact predecessor/ABI slot.

Those special cases do not imply general phi, arbitrary control-flow, loop, nested-pointer, or bitfield support. The function-entry implementation and its bounded rederivation are in [abi_call_endpoints.cppm](../../core/domain/abi_call_endpoints.cppm#L1535).

### 9.3 Endpoint-rooted fields: call-context path

derive_abi_call_endpoint_struct_fields is in [abi_call_endpoints.cppm](../../core/domain/abi_call_endpoints.cppm#L1441). It starts from one exact supported ABI argument endpoint and the endpoint's exact callee DFG. It requires a complete access inventory, an exact endpoint pointee SameType proof, a fixed nonnegative displacement, and known nonzero access width. Each eligible LOAD/STORE can add an independent recipe for a type-unknown field under that exact endpoint context.

Additional indexed/address terms are not flattened into scalar fields. They remain visible in endpoint access observations and may instead qualify for an ArrayField rule. Budget exhaustion or incomplete evidence does not publish a convincing-looking partial field set.

### 9.4 Field analysis versus field query

Production and query are different operations:

- graph publication **derives and persists** supported StructField propositions;
- IHypothesisQuery::struct_fields is a pinned read/query over already recorded, currently grounded field propositions and SameType routes;
- hypothesis/endpoint/field-accesses exposes graph-local raw LOAD/STORE address observations. It is not a durable StructField proposition and does not by itself assert a field;
- hypothesis/endpoint/array-fields reads/revalidates the exact endpoint-rooted array interpretation separately from the raw access inventory.

The shared query accepts a stable type occurrence, an ABI endpoint ID, or an exact DFG NodeRef. It retains exact owner/context/guard and can return route IDs through supported SameType relations. See [the query contract](../../core/contracts/project_query.cppm), [runtime query implementation](../../runtime/hypotheses/hypothesis_store.cppm), and [RPC method](../../runtime/rpc/service/functions.cppm#L1155).

## 10. Array-field candidates

ArrayFieldHypothesis.v1 is intentionally distinct from StructFieldHypothesis.v1. It retains base byte displacement, pointer width, exact access width, signed index strides, unknown extents, and exact caller/body context. Current candidates normally do **not** know element type or array length.

Two bounded producers exist:

- endpoint-rooted array derivation from a complete exact endpoint access inventory, pointer-width unscaled base, supported memory space, and endpoint pointee SameType evidence;
- uncalled function-entry array derivation from a complete ABI pointer slot and exact affine accesses. Entry-block accesses need no branch guard. A non-entry access requires bounded complete acyclic entry-to-access routes composed of exact CBRANCH edges; guards are ANDed along each route and ORed across routes.

Scaled/indexed expressions are preserved as affine evidence rather than promoted into an invented source declaration. If route polarity is unknown, an unsupported edge is involved, the graph is cyclic, or a path/guard limit is exceeded, no partial path candidate is published. The encoding and producers are in [array_hypothesis.cppm](../../core/domain/array_hypothesis.cppm#L25); current path behavior is documented in the [runtime hypothesis README](../../runtime/hypotheses/README.md).

## 11. SameType in detail

### 11.1 What it means

SameType is an immutable relation proposition between two **type interpretation occurrences**. Each endpoint is a stable subject paired with a level:

- **value**
- **pointer**
- **pointee**
- **qualified_storage**

The level is part of the endpoint identity. A relation at pointee level does not automatically become a relation at value or pointer level. The pair is canonical and symmetric. The payload may carry a guard and a condition/call context. Context-only payloads use a versioned schema while older payloads remain decodable.

SameType means “these two occurrences have equal type interpretation at this level, under this scope and applicability evidence.” It does **not** mean:

- these are the same runtime object or equal values;
- these pointers alias;
- the objects have identical layouts;
- one is a subtype of the other;
- the system has proved a source-language typedef or declaration;
- any equal offsets or equal ABI registers imply equal types.

This is the key to the “SameType mystery”: it is a proof-carrying, scoped relation layer used to let a field query follow a justified route. It is not a global union-find that mutates subjects into one object.

### 11.2 How native ABI SameType is made

There are two narrow rules around a supported ABI endpoint:

1. **Call boundary to callee entry pointee.** [derive_abi_call_endpoint_pointee_same_type](../../core/domain/abi_call_endpoints.cppm#L2503) requires complete pointer-width callee slot coverage, no relevant control-flow widening, the exact callee entry value in the retained DFG, and an exact pointer-width memory access where that value is the unscaled address base. It relates the call-boundary pointee subject to the stable callee-body/profile/ordinal/value-class pointee subject in the exact call context.
2. **Caller entry pointee to call boundary.** [derive_abi_call_endpoint_caller_pointee_same_type](../../core/domain/abi_call_endpoints.cppm#L2604) requires a complete exact caller slot and the same unchanged caller entry SSA value to be passed at the call boundary and used as an unscaled address base. It relates the caller entry-slot pointee occurrence to the call-boundary occurrence under that endpoint context.

Together, these may form a two-edge route from caller-entry type occurrence through one callsite endpoint to the callee-entry type occurrence. They are not generated merely because a register or ordinal matches. They require complete byte coverage and memory-address use evidence, and remain scoped to the exact endpoint.

The system does have automatic SameType along these well-proven ABI routes. What remains open is broad/native normalization across unrelated DFG subjects, arbitrary calls, or equal-looking values without the exact call-context evidence.

### 11.3 Querying routes does not assert a new equality

query_same_type_relations in [type_relations.cppm](../../core/domain/type_relations.cppm#L408) traverses supported relation rows from a pinned snapshot. It:

- stays within the requested semantic scope;
- uses same-level endpoints;
- defaults to exact context compatibility;
- retains relation IDs, route order, each edge's context, guards, and accumulated precision;
- treats alternate proof paths as alternatives and path edges as conjunctions;
- applies state, relation, route, and page bounds.

The query does not rewrite subject IDs, merge payloads, create an automatic global type class, or erase context. An explicit allowContextComposition option can follow successive call contexts through a stable shared subject. The returned route still records every call context; composition does not turn it into a context-free relation.

### 11.4 User nomination and aggregate certificates

The explicit nomination operation in [ProjectSession::nominate_struct_fields](../../runtime/project/project_session.cppm#L3672) records a named user type subject and an explicit pointee SameType assertion from a field's source subject. It can then transfer eligible unconditional fields as part of the same action. This is user evidence, not an inference from matching offsets.

Aggregate publication may also create a root/member SameType certificate when a field's subject differs from the selected aggregate root. These certificates preserve separate route recipes and avoid multiplying every field's independent route combinations into a Cartesian product. See [type aggregate validation](../../core/domain/type_aggregate_validation.cpp) and [checkpoint 80](HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md#80-factor-sametype-route-proofs-before-aggregate-publication-2026-10-09).

## 12. Conditions and guards

### 12.1 Guard records

There are two separate hypothesis kinds:

- ConditionExpressionHypothesis.v1: a graph-local Boolean/condition expression recovered from one DFG value;
- ConditionEdgeGuardHypothesis.v1: the applicability of one exact CFG edge, with its condition, context, and precision.

The condition extractor supports selected comparison, Boolean, copy, and memory-version cases. Unsupported producers can remain opaque atoms or unknown; the extractor does not invent a high-level source expression. A LOAD-derived condition needs the correct memory version to avoid confusing distinct values.

Guard precision has three meanings:

- **exact**: represented condition and branch polarity match the captured CFG evidence;
- **necessary over-approximation**: the condition admits every actual path but may admit extra paths;
- **unknown**: the implementation cannot safely characterize applicability.

### 12.2 Edge polarity and conservative widening

An exact CBRANCH guard requires the condition, native true-edge identity, boolean-flip information, and fallthrough polarity to agree with the DFG/CFG export. The rule can negate a condition only when that polarity is established. If a branch or edge has no usable condition, it can use true only as a necessary over-approximation meaning “this query cannot narrow the path”; it is not proof the edge is unconditionally taken. Unsupported or ambiguous polarity becomes unknown. Resource limits likewise widen or withhold candidates rather than asserting a false precise guard.

The definitions, extraction, and edge-guard rules live in [condition_expression.cppm](../../core/domain/condition_expression.cppm). ProjectSession::publish_candidate_graph_hypotheses creates branch-value and edge records in the same staged publication as their owners.

### 12.3 Guards also live inside other hypotheses

The two guard kinds are not the whole guard system. SameType payloads, StructField payloads, and ArrayField payloads can also carry a guard, precision, and context. A struct-field candidate recovered from one side of the bounded F04 entry diamond has its own branch applicability. A guarded entry-array candidate stores a canonical Boolean formula; conjunction applies along one route and disjunction across complete routes.

A guard is therefore part of the proposition's applicability. It is not just presentation metadata. Query code must preserve it when showing the field or route.

## 13. Type aggregates and materialization

### 13.1 Aggregate hypothesis

TypeAggregateHypothesis.v1 describes an explicit set of field hypotheses collected into a candidate aggregate. A partial aggregate means exactly the selected subset. A complete-known-field aggregate additionally claims membership against a complete pinned field query; that claim is tied to the query's membership/enumeration fingerprint. Proof-only changes need not change membership, but adding or removing a field does.

Current validation requires the exact member set, supported fields, compatible scope, unconditional members for the current aggregate mode, and a SameType route for every cross-subject field. Overlapping members require caller-declared union groups; the implementation never infers a union because two observed fields overlap.

The project-side API exposes explicit partial and complete operations at [project_session.cppm](../../runtime/project/project_session.cppm#L2766). Aggregate route proofs and canonical payload validation are in [type_aggregate_validation.cpp](../../core/domain/type_aggregate_validation.cpp) and [type_aggregate.cppm](../../core/domain/type_aggregate.cppm).

### 13.2 Currentness and invalidation

The project checks aggregate support and currentness against a fresh pinned query. A complete aggregate becomes stale if newly supported field membership changes the set it claims complete. Support loss is traversed through bounded owner/premise dependencies. If an alternate recipe keeps a field eligible and the membership remains identical, the aggregate can remain current. Rebuilding after a true membership change creates a new immutable aggregate identity.

Checkpoint 80 factors multiple SameType routes into separate relation recipes so the aggregate consumes one relation proposition per member rather than a Cartesian product of all route alternatives. Checkpoint 81 closes persisted field-query page continuity; it does not close the larger producer, UI, or scale gates.

### 13.3 Explicit materialization exists; automatic layout inference remains limited

An explicit aggregate can be materialized through the aggregate RPC path. The user supplies object extent and alignment, chooses supported member meanings or opts into raw-byte storage where type meaning is unknown, and declares groups for every overlapping union slot. The backend validates current support and complete membership before committing canonical data-type changes; generated headers reflect the selected explicit layout.

This means “layout materialization is wholly unimplemented” would be outdated. The current implementation supports an explicitly supplied selected layout built from validated hypotheses. It does **not** mean the backend automatically infers a complete C structure, padding, alignment, member types, class layouts, variants, or unions from observed accesses. The materializer and explicit union grouping are documented in [checkpoint 63](HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md#63-explicit-aggregate-to-canonical-type-materialization-2026-10-09), [project session](../../runtime/project/project_session.cppm#L2965), and [RPC service](../../runtime/rpc/service/functions.cppm#L2891).

## 14. Support, storage, replay, and invalidation

### 14.1 Durable event model

Hypothesis lifecycle changes are typed events:

- HypothesisRecorded
- DerivationRecorded
- HypothesisSupportActivated
- HypothesisSupportWithdrawn
- HypothesisProducerPublicationSet
- SemanticAuthorityChanged

The first four record propositions and their support lifecycle. A producer publication set is a replacement/delta contract for one completed producer/scope output set. Semantic authority declares which source governs a semantic resource; it is not another hypothesis kind.

Events are validated before append. Project publication stages the batch on a preview projection and only commits the batch after identity, payload, owner, recipe, support, and specialized rederivation checks pass. This prevents invalid native evidence from entering durable history and then failing only on reopen.

### 14.2 Where hypotheses are stored

The durable source of hypothesis history is the project's append-only event stream. Logical batches are framed and checksummed; the event store can externalize large immutable payloads while retaining their references in history. The project's SoftwareModelProjection replays those events into the in-memory HypothesisStore. The hypothesis store is a projection/index, not an independent database of mutable rows.

The runtime store uses copy-on-write epochs, stable IDs, and indexes for subject, kind, owner/dependency, premise/dependent, SameType endpoints, and exact DFG NodeRefs. A pinned read view keeps all its reads on one captured epoch/revision while a later commit builds a new projection. Handles are snapshot-local; proposition IDs are durable.

The SQLite projection/event-history layer supports project state and event browsing. It should not be described as the authoritative normalized hypothesis table: hypothesis identity and support are restored by replaying the append-only event history into the runtime registry.

References: [event schemas](../../core/events/hypothesis_events.cppm), [append-only log](../../runtime/event_store/append_only_log.cppm), [project publication path](../../runtime/project/project_session.cppm#L404), [software-model projection](../../runtime/projections/software_model_projection.cppm), [registry](../../runtime/hypotheses/hypothesis_store.cppm), and [storage overview](../../runtime/storage/README.md).

### 14.3 Eligibility is recomputed from grounded support

The registry computes a grounded closure. An active root recipe can ground a proposition when it has no unmet owner/premise dependencies. Other recipes become grounded only after all required owners and all premises are grounded. A conclusion is eligible if at least one sufficient active recipe is grounded.

This has three practical consequences:

1. Recording a hypothesis or a recipe alone does not grant eligibility.
2. Withdrawing one support does not remove a conclusion if another independent sufficient recipe remains.
3. A dependent recipe can stop grounding when one premise/owner loses its final support, even if its own activation tag remains in history.

The closure calculation is in [eligible_hypotheses_locked](../../runtime/hypotheses/hypothesis_store.cppm#L2498); recipe admission and dependency indexing begin at [add_derivation](../../runtime/hypotheses/hypothesis_store.cppm#L1112).

### 14.4 Withdrawal, “deletion,” and producer replacement

There is no ordinary destructive delete of an immutable hypothesis. To make a proposition unsupported, the system withdraws a support activation. The event remains in history. The registry marks an activation as withdrawn; repeating the same withdrawal is idempotent, while replaying a withdrawn activation ID as if it were fresh support is rejected. A later valid producer result uses a fresh activation identity.

For producers that publish a complete output set, HypothesisProducerPublicationSet reconciles the set for one producer namespace/version and scope: unchanged activation tags are retained; tags omitted from the new complete set are withdrawn. An empty completed set can withdraw all prior output for that producer/scope. This mechanism is implemented at [replace_producer_publication_set](../../runtime/hypotheses/hypothesis_store.cppm#L1824).

This is not yet universal. The progress report says production native semantic analyzers do not all publish completed replacement sets; the complete-set machinery is a migration foundation and is used on particular adapter/coordinator paths. Do not assume every new decompilation globally retracts every old native graph/field output. Some subsystems have their own explicit revalidation/currentness rules; otherwise historical records may remain, with eligibility governed by their existing active support and dependencies.

### 14.5 Invalidation is support loss plus explicit currentness policy

The system invalidates by withdrawing the support that claimed a proposition, then recomputing grounded eligibility through its dependency graph. Some claims add stronger whole-query currentness:

- complete aggregates compare the exact field enumeration they claim complete;
- endpoint and graph-derived proposals are rederived against their exact immutable owners before publication/replay;
- stale legacy migration imports reconcile prior importer-owned activations;
- producer output sets withdraw omitted prior outputs for the exact producer/scope.

These policies are not one universal “change any source, recursively delete all descendants” mechanism. A new graph content ID gives a new immutable graph candidate; whether old graph-derived support is withdrawn depends on the producer/currentness path. This is an active integration gap called out by the plan and progress report.

The key project and store reducers are in [project_session.cppm](../../runtime/project/project_session.cppm), [hypothesis_store.cppm](../../runtime/hypotheses/hypothesis_store.cppm), and [software_model_projection.cppm](../../runtime/projections/software_model_projection.cppm).

## 15. Queries, RPC, and the Hypothesis List

### 15.1 Backend query surfaces

| Method | What it exposes |
|---|---|
| hypothesis/list | A bounded, snapshot-pinned list in exact function-body or subject scope, with identity/kind/payload preview, grounded eligibility, support counts, owner/evidence relationships, and compact graph dimensions. Global scope is not currently supported. See [RPC implementation](../../runtime/rpc/service/functions.cppm#L2367) and [API reference](../../runtime/rpc/API.md). |
| hypothesis/struct-fields | The common pinned query by type occurrence, ABI endpoint, or exact DFG NodeRef. Includes active recipes/provenance, guards, contexts, and supported SameType routes. See [implementation](../../runtime/rpc/service/functions.cppm#L1155). |
| hypothesis/endpoint/field-accesses | Bounded raw LOAD/STORE address observations for one supported argument endpoint, including fixed offsets, affine residuals, unresolved counts, and completeness/budget status. It is an evidence inspector, not a field proposition. See [implementation](../../runtime/rpc/service/functions.cppm#L910). |
| hypothesis/endpoint/array-fields | Revalidated endpoint-rooted array interpretations from the exact retained endpoint/DFG context, separately from raw access observations. See [implementation](../../runtime/rpc/service/functions.cppm#L1007). |
| hypothesis/aggregate/* | Explicit partial/complete aggregate build, currentness check, and materialization. See [aggregate operations](../../runtime/rpc/service/functions.cppm#L2724), [currentness](../../runtime/rpc/service/functions.cppm#L2836), and [materialization](../../runtime/rpc/service/functions.cppm#L2891). |
| hypothesis/graph/* | Bounded pages of graph sections and direct provenance/support neighborhoods. The [RPC API reference](../../runtime/rpc/API.md) defines section and cursor contracts. |

The query contracts are read-only and revision-pinned unless the operation explicitly builds, nominates, selects, or materializes evidence. Pagination cursors and snapshot IDs prevent pages from silently mixing revisions. Field queries have page and response byte limits and return fingerprint/completeness state instead of implying a truncated result is complete.

### 15.2 Frontend

The current viewer is a useful hypothesis list/graph and evidence-navigation surface, not a complete hypothesis workbench or structure editor:

- [HypothesisListViewer.tsx](../../../re-vscode/webview/src/components/HypothesisListViewer.tsx) renders candidate rows and explicit field/aggregate actions.
- [hypothesisListNavigation.ts](../../../re-vscode/webview/src/lib/hypothesisListNavigation.ts) maps evidence references to graph and inspector navigation.
- [hypothesisGraphPresentation.ts](../../../re-vscode/webview/src/lib/hypothesisGraphPresentation.ts) prepares payload summaries and provenance graph display.
- [backendClient.ts](../../../re-vscode/extension/src/backendClient.ts) defines/validates the frontend RPC boundary.

The UI shows provenance and can perform explicit user nomination or aggregate actions. It does not claim that every candidate is resolved or that every displayed field is a complete type declaration.

## 16. What is not established yet

The following are important limits of the current implementation:

- ABI endpoints are static ABI storage may-bindings, not invocation-sensitive interprocedural data flow. Recursion, nested calls, and matching a particular return occurrence remain open.
- Native argument/return profiles and storage classes are bounded. Stack arguments, dynamic indirect calls, hidden-return conventions and broad architecture/compiler coverage are incomplete.
- The raw call-boundary fallback handles one narrow case: no High argument candidates for the call, plus complete raw entry-backed bytes and an exact callee DFG input. It is not general parameter recovery.
- Most native StructField candidates retain unknown type and name. Nested embedded-versus-pointer members, bitfields, partial slices, general memory effects, and general phi/loop path reasoning are incomplete.
- Arrays preserve strides but generally lack independently justified extent and element type. Path guards are bounded to exact supported CFG cases.
- SameType has useful call-context edges, explicit user assertions, and queryable proof routes. It is not general automatic type equivalence across arbitrary DFGs.
- Type aggregates can be explicitly built and materialized with user-supplied layout decisions. Automatic complete-layout inference, alternatives/variants, declaration inference, and all migration/read-set/scheduler cases remain incomplete.
- The full F00-F28 acceptance grid, large-project scale gates, complete native producer-set migration, and final all-suite validation remain open in the progress report.

The original plan is an intended architecture and acceptance contract, not an inventory of finished behavior: [integration plan](HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md). The dated status record is [progress report](HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md).

## 17. Source map

| Subsystem | Start here | Then follow |
|---|---|---|
| Shared identity and derivations | [core/domain/hypothesis.cppm](../../core/domain/hypothesis.cppm) | [event encoding](../../core/events/hypothesis_events.cppm) |
| Candidate graph payloads and validators | [core/domain/high_pcode_graph.cppm](../../core/domain/high_pcode_graph.cppm) | [graph export guide](../../services/decompiler/HIGH_PCODE_DFG_CFG.md), [graph tests](../../core/tests/high_pcode_graph_tests.cppm) |
| ABI register bytes and boundary capture | [core/domain/abi_register_evidence.cppm](../../core/domain/abi_register_evidence.cppm) | [High-Pcode ABI overlay](../../core/domain/high_pcode_graph.cppm) |
| Call target propositions | [core/domain/call_target.cppm](../../core/domain/call_target.cppm) | [publisher](../../runtime/project/project_session.cppm) |
| Argument and return endpoints | [core/domain/abi_call_endpoints.cppm](../../core/domain/abi_call_endpoints.cppm) | [project-session publication](../../runtime/project/project_session.cppm), [store validation](../../runtime/hypotheses/hypothesis_store.cppm) |
| SameType | [core/domain/type_relations.cppm](../../core/domain/type_relations.cppm) | [ABI-derived rules](../../core/domain/abi_call_endpoints.cppm), [query/index](../../runtime/hypotheses/hypothesis_store.cppm) |
| StructField | [core/domain/struct_field.cppm](../../core/domain/struct_field.cppm) | [ABI/entry producers](../../core/domain/abi_call_endpoints.cppm), [F10 project report](../../runtime/project/tests/reports/f10-struct-field-hypothesis.md) |
| ArrayField | [core/domain/array_hypothesis.cppm](../../core/domain/array_hypothesis.cppm) | [array validation](../../core/domain/array_hypothesis_validation.cpp), [runtime query](../../runtime/hypotheses/README.md) |
| Guards | [core/domain/condition_expression.cppm](../../core/domain/condition_expression.cppm) | [entry-array paths](../../core/domain/array_hypothesis.cppm), [entry-field paths](../../core/domain/abi_call_endpoints.cppm) |
| Aggregates and canonical type materialization | [core/domain/type_aggregate.cppm](../../core/domain/type_aggregate.cppm), [materializer](../../core/domain/type_aggregate_materializer.cppm) | [project operations](../../runtime/project/project_session.cppm), [RPC service](../../runtime/rpc/service/functions.cppm) |
| Hypothesis registry | [runtime/hypotheses/hypothesis_store.cppm](../../runtime/hypotheses/hypothesis_store.cppm) | [registry README](../../runtime/hypotheses/README.md), [portable query contract](../../core/contracts/project_query.cppm) |
| Event publication, replay, persistence | [project session](../../runtime/project/project_session.cppm) | [projection](../../runtime/projections/software_model_projection.cppm), [event log](../../runtime/event_store/append_only_log.cppm), [storage README](../../runtime/storage/README.md) |
| RPC and method schema | [runtime/rpc/service/functions.cppm](../../runtime/rpc/service/functions.cppm) | [runtime/rpc/API.md](../../runtime/rpc/API.md), [central method registry](../../runtime/rpc/protocol/methods.cppm) |
| User-facing viewer | [HypothesisListViewer.tsx](../../../re-vscode/webview/src/components/HypothesisListViewer.tsx) | [navigation](../../../re-vscode/webview/src/lib/hypothesisListNavigation.ts), [backend client](../../../re-vscode/extension/src/backendClient.ts) |
| Behavioral regression evidence | [hypothesis test ledger](../../runtime/tests/HYPOTHESIS_TEST_LEDGER.md) | [core graph tests](../../core/tests/high_pcode_graph_tests.cppm), [project tests](../../runtime/project/tests/project_tests.cppm), [RPC tests](../../runtime/rpc/tests/backend_service_integration_tests.cppm) |

## 18. How to read the plan and progress report

The [integration plan](HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md) is the design target: it explains the motivation, identity/support contracts, intended producers, and acceptance cases. A design section is not evidence that its behavior exists.

The [progress report](HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md) is a dated implementation journal. Its sections 2.1–2.6 provide a high-level summary, while later numbered checkpoints are more precise for their date. For example, older priority prose still describes selected-layout materialization as open, whereas checkpoint 63 and current source document an explicit validated materialization path. The accurate distinction is: **explicit selected-layout materialization exists; general automatic layout inference and the broad end-to-end acceptance work remain incomplete.**

The latest recorded checkpoints relevant to this guide are:

- [63: explicit aggregate-to-canonical-type materialization](HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md#63-explicit-aggregate-to-canonical-type-materialization-2026-10-09);
- [80: SameType route proof factorization](HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md#80-factor-sametype-route-proofs-before-aggregate-publication-2026-10-09);
- [81: persisted struct-field RPC page continuity](HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md#81-verify-persisted-struct-field-rpc-page-continuity-2026-10-09).

