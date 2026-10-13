> **Archive notice (2026-10-13):** This is a historical viewer proposal. The generic viewer is implemented; kind-specific details below must be checked against the current source, and removed hypothesis kinds are not current viewer requirements.

Implement a **universal interactive Hypothesis Graph Viewer** in the VS Code frontend, backed by the current hypothesis system.

Use the existing viewers as the main UI/interaction references:

- `re-vscode/webview/src/components/CfgViewer.tsx`
- `re-vscode/webview/src/components/HighPcodeViewer.tsx`

Study their graph rendering, layout, toolbar, selection modes, search, zoom/pan behavior, webview integration, and related tests before implementing the new viewer.

## Goal

I want a visual way to inspect and test the hypothesis system interactively.

Add a new function context-menu action alongside the existing actions such as:

- Show High P-Code Graph/Subgraph
- Show Listing
- etc.

The new action should be:

**Show Hypothesis Graph**

For now, opening this action from a function should use the corresponding `FunctionHypothesis` as the graph root.

However, the viewer itself MUST NOT be function-specific.

Design it as a generic component capable of opening **any `HypothesisId` as the central/root node**:

```text
HypothesisGraphViewer(rootHypothesisId)
```

Functions are only the first integration point.

## Important conceptual rule

This viewer displays the **hypothesis/provenance graph only**.

DO NOT render:

- DFG nodes
- CFG basic blocks
- P-Code operations
- machine instructions as graph nodes

Those may appear only as references/provenance information inside hypothesis/support node details where appropriate.

The graph itself is about hypotheses, supports/derivations, and their relationships.

## Initial graph expansion

Do NOT load the complete transitive hypothesis graph.

That would quickly become enormous and useless.

When the viewer opens for root hypothesis `H`, initially display only a shallow neighborhood:

```text
          supports for H
                |
                v
                H
              / | \
             /  |  \
            v   v   v
          H1   H2   H3
```

Where:

- `H` is the central hypothesis.
- Show the direct `Derivation/Support` records that support `H`, if any.
- Show hypotheses directly derived from / dependent on `H`.
- Do NOT automatically expand the descendants of `H1/H2/H3`.
- Do NOT recursively fetch the whole graph.

Remember that in the current architecture a support/derivation is **not itself a hypothesis**. Render support/derivation records as a visually distinct graph-node type.

Prefer the real proof structure where useful:

```text
Premise Hypothesis
        |
        v
Derivation / Support
        |
        v
Output Hypothesis
```

Do not invent relationships that do not exist in the backend model.

## Interactive expansion

The graph must be expandable on demand.

**Double-clicking a hypothesis node** should expand that node by fetching and inserting its next one-hop neighborhood.

Example:

Initial:

```text
        F
      / | \
     A  B  C
```

Double-click `B`:

```text
        F
      / | \
     A  B  C
       / \
      D   E
```

Then double-click `E`:

```text
        F
      / | \
     A  B  C
       / \
      D   E
           \
            G
```

Expansion must be incremental.

Requirements:

- already loaded nodes must not be duplicated;
- repeated expansion must be idempotent;
- preserve viewport/selection as much as possible;
- visibly indicate loading while a node is expanding;
- handle nodes with no further neighbors cleanly;
- prevent uncontrolled recursive loading;
- backend requests must be bounded/paged where appropriate.

If a support/derivation node is expandable, it should allow inspection of its premises/evidence relationships without loading an unrelated part of the project.

## Node contents

Hypothesis nodes must contain detailed useful information.

At minimum render what is available for that hypothesis, such as:

- hypothesis kind;
- `HypothesisId`;
- subject;
- owner, where applicable;
- scope;
- eligibility/applicability state;
- selected/unselected state if available;
- assessment/confidence/ranking information where available;
- required references;
- typed payload summary;
- relevant condition/context information;
- other useful metadata already exposed by the hypothesis APIs.

For example a `StructFieldHypothesis` should make information such as subject, offset/range, width, candidate type, scope, and state immediately visible.

A `FunctionHypothesis` should expose its resource/entry/body information and state.

Support/Derivation nodes should show useful information such as:

- `DerivationId`;
- output hypothesis;
- producer/rule;
- scope;
- active/withdrawn state;
- premise hypotheses;
- evidence references;
- relevant input/provenance information.

### Do not truncate node contents

Do NOT use `...` to hide important node information.

Text must wrap and node sizing should adapt to its contents.

Long identifiers and values must remain inspectable/copyable.

For genuinely large collections, use a sensible internal expandable/scrollable section rather than silently truncating data, but the user must be able to inspect the complete information returned for that node.

The graph should remain readable and visually polished despite detailed nodes.

## Visual distinction

Different node categories must be immediately recognizable.

At minimum distinguish:

- Hypothesis nodes
- Derivation/Support nodes

Hypothesis nodes should also clearly display their hypothesis kind.

Edges should communicate relationship semantics, for example:

```text
premise -> derivation
derivation -> output
required-owner/reference
```

Do not reduce every relation to an anonymous line if the backend knows its meaning.

Keep the visual language consistent with the existing ReCode CFG and High P-Code viewers.

## Search

Implement search similar to the High P-Code viewer.

The user should be able to search the currently loaded graph by useful text fields, including where applicable:

- hypothesis kind;
- ID;
- subject;
- function/address;
- field offset;
- tag/name;
- support/rule name;
- payload text.

Matching nodes should be visually highlighted.

Search must remain responsive and MUST NOT trigger loading the entire hypothesis graph.

## Selection modes

Implement two selection modes analogous to the existing graph viewers:

### 1. Single Node

Selecting a node highlights only that node and its directly relevant UI state.

### 2. Flow

Selecting a node highlights the connected dependency flow through the **currently loaded graph**:

- all loaded ancestors;
- the selected node;
- all loaded descendants;
- edges belonging to that subgraph.

For example:

```text
A -> S1 -> B -> S2 -> C
              \
               S3 -> D
```

Selecting `B` in Flow mode should highlight the loaded upstream and downstream derivation subgraph.

Do not silently fetch the entire transitive project graph just to calculate Flow highlighting. Flow operates on the currently materialized viewer graph.

Make edge direction semantics explicit and correct.

## Backend / RPC

First inspect the hypothesis store/read-view/RPC APIs that already exist.

Reuse current bounded hypothesis/dependency/explanation queries wherever possible.

If the frontend cannot efficiently request the required one-hop neighborhood, add a clean generic backend/RPC API rather than writing function-specific hacks.

The contract should conceptually support something like:

```text
getHypothesisGraphNeighborhood(
    rootHypothesisId,
    snapshot,
    relationKinds,
    cursor/budget
)
```

but do not blindly add that exact API if existing candidate/dependency/explanation APIs already compose cleanly.

The important requirements are:

- works for any hypothesis kind;
- snapshot-consistent;
- bounded;
- no full-project graph serialization;
- stable external IDs only;
- no leaking dense internal store handles;
- supports incremental expansion;
- preserves relationship types;
- returns enough information to render detailed nodes without N+1 RPC spam.

Respect the existing hypothesis model: Hypothesis, Derivation/Support, ownership/required references, scopes, and snapshot semantics.

## Function integration

Add `Show Hypothesis Graph` to the appropriate function context menu.

Resolve the exact `FunctionHypothesisId` corresponding to the function/candidate being inspected.

Do not silently substitute another candidate merely because it has the same entry address.

Open the generic viewer using that hypothesis as its root.

Architect this integration so later we can trivially open the same viewer from:

- StructField hypotheses;
- SameType hypotheses;
- Parameters;
- Prototypes;
- SemanticTags;
- TypeAggregates;
- candidate functions;
- any other hypothesis exposed by the UI.

There should be one reusable viewer, not separate viewers per hypothesis kind.

## Layout and UX

Reuse proven behavior from CFG/High P-Code viewers where sensible:

- pan;
- zoom;
- fit-to-view;
- reset/re-layout if applicable;
- selection;
- search;
- keyboard/mouse interaction conventions;
- loading/error/empty states.

The layout should work well for incremental expansion.

When new nodes are added, avoid completely scrambling the existing graph if possible.

The root/currently focused hypothesis should be visually obvious.

It should be possible to distinguish already expanded nodes from nodes that still have expandable relationships.

Consider a small legend for node/edge types if it materially improves readability.

## Tests

Add serious tests for both backend contracts and frontend behavior.

At minimum cover:

- opening a function hypothesis as root;
- root details render correctly;
- direct derived hypotheses appear;
- direct supports/derivations appear;
- no automatic recursive expansion;
- double-click expands exactly one additional neighborhood;
- double-clicking an already expanded node does not duplicate anything;
- cycles in the hypothesis/dependency graph do not cause recursion or duplicate nodes;
- search highlights matching loaded nodes;
- search does not fetch the entire project graph;
- Single Node selection mode;
- Flow mode highlights loaded ancestors and descendants;
- support/derivation direction is correct;
- different hypothesis kinds render through the same generic component;
- large/wrapped node contents are not ellipsized;
- snapshot-expired / stale request handling;
- paging/budget/incomplete results;
- loading and backend error states;
- duplicate IDs returned through multiple paths are merged into one visual node;
- reopening the viewer from a different root does not leak previous graph state.

Reuse the repository's existing frontend test infrastructure and backend RPC integration tests instead of creating a parallel test harness.

Add focused end-to-end coverage if the current VS Code integration test infrastructure makes that practical.

## Scope discipline

This task is about **visualizing and interactively traversing the hypothesis system**.

Do not try to finish unrelated hypothesis-system features such as complete struct reconstruction, semantic tag propagation, or missing DFG analysis just to make the viewer look populated.

If some relation/data is not implemented yet, render what actually exists and expose an explicit empty/unknown state.

Never fabricate graph edges or semantic information for visualization purposes.

## Deliverables

Implement the feature, tests, and any necessary backend/RPC changes.

Also add a concise Markdown report describing:

- architecture of the generic Hypothesis Graph Viewer;
- backend/RPC additions or reused APIs;
- node and edge types;
- expansion semantics;
- search and selection behavior;
- function context-menu integration;
- tests added;
- known limitations and currently unavailable hypothesis relationships.

The result should give me a practical interactive debugging tool for understanding what the hypothesis engine currently believes, why it believes it, and how one hypothesis leads to another, without ever attempting to render the entire hypothesis graph at once.
