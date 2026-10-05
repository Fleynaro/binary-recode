# Runtime SameType pinned support query

## Before withdrawal

- Completeness: complete
- Reachable type occurrences and proof routes:
  - type:B: A=B
  - type:C: A=B AND B=C

## Current snapshot after withdrawing B=C

- Completeness: complete
- Reachable type occurrences and proof routes:
  - type:B: A=B

## Previously pinned snapshot after withdrawal

- Completeness: complete
- Reachable type occurrences and proof routes:
  - type:B: A=B
  - type:C: A=B AND B=C

## Replayed current snapshot

- Completeness: complete
- Reachable type occurrences and proof routes:
  - type:B: A=B

The initial query excludes D by relation scope, E by condition context, F by support-recipe scope, G because no active support exists, and I because an AND-premise is supported only in another scope.
