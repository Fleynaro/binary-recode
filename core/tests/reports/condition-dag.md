# CFG-02: bounded Boolean DAG and alternative route preservation

## 1. Scenario and contract

Canonicalize equivalent Boolean structure while preserving typed leaves and alternative paths. Only Boolean associativity, commutativity, idempotence, constants, and direct negation are simplified.

## 2. Inputs

The expression is (A AND B) OR (C AND D). Each leaf is a one-bit nonzero test over a distinct graph-owned SSA value. The same routes are also built in reverse insertion order.

## 3. Snapshot ledger

Not applicable: this pure core test does not open a project snapshot.

## 4. Decoded CFG and matching High CFG

The fixture models two independent path alternatives; native block identities and edge guards are not inferred by this expression-builder test.

## 5. DFG semantic inventory

| Stable node identity | Kind | Child count |
|---|---|---:|
| condition-sha256-v1-14c738eda7d31bf842d3f47b10970b7f3c3518e644fde2ad42f45a81994066c3 | and | 2 |
| condition-sha256-v1-3aeb3491ff56192222401ffbec374d82c2c4be63823cf671531c99394e1f1fca | typed atom | 0 |
| condition-sha256-v1-632ae4ae33e416372a1d086bc49a388f10405cdccf835b28f4fa08fe7a6dff5f | and | 2 |
| condition-sha256-v1-9e3f5397eb169228940f78f4bac7ea8907de20a1cc8b7da0d7a134f6226dcc82 | typed atom | 0 |
| condition-sha256-v1-a13196aeb5af255cc8876edf881fae802ff5ea67618630305f1043a2dcbcd730 | or | 2 |
| condition-sha256-v1-d0acbcba48588f3536946c222dfcb1240e11db3c479be7b660ef52791138e69c | typed atom | 0 |
| condition-sha256-v1-ed18781c0db7c580ed419eabe05fd0893f74c0ec8e76bf13db83c64b59a98202 | typed atom | 0 |

No opaque P-Code operation is rewritten into a predicate by this fixture.

## 6. Memory observations

No memory-version observation is used in this route fixture; distinct load versions are checked separately by the typed-identity test.

## 7. Conditions and occurrences

| Invariant | Result |
|---|---|
| Root remains OR with two AND route children | PASS |
| Reordered insertion produces the same stable root | PASS |
| Frozen DAG contains only nodes reachable from the root | PASS |

Unknown is represented by GuardPrecision::unknown with no expression; it is not a Boolean node and cannot be folded into true or false.

## 8. Hypotheses and support graph

Not applicable: the pure expression DAG creates no semantic hypotheses or proof recipes.

## 9. SameType

Not applicable: a predicate does not establish type equality.

## 10. Recovered fields, layouts, prototypes, and tags

Not applicable: no declaration or semantic tag inference runs.

## 11. Resolution and selected outputs

Not applicable: this test does not change a selected compatibility view.

## 12. Query transcript

Builder operations: intern four typed leaves, two conjunctions, one disjunction, freeze, and encode.

## 13. BEFORE / AFTER / DELTA

Not applicable: expression construction is read-only with respect to project history.

## 14. Invariant and oracle results

- Boolean operands are sorted and duplicate children are removed.
- Same-kind nested Boolean nodes flatten without merging AND alternatives through OR.
- Stable IDs include exact graph/value identity, widths, opcode, domain, and memory version when used.
- Condition DAG node and payload budgets fail explicitly instead of returning an exact partial graph.
- Dominator guards, CFG fixed points, and route feasibility remain pending.
