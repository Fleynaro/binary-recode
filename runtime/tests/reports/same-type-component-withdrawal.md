# Runtime SameType bridge withdrawal

## A component before bridge withdrawal

- Completeness: complete
- Reachable type occurrences and proof routes:
  - component:B: A=C AND B=C
  - component:B: A=B
  - component:C: A=C
  - component:C: A=B AND B=C

## A component after B=C withdrawal

- Completeness: complete
- Reachable type occurrences and proof routes:
  - component:B: A=B
  - component:C: A=C

## P component before Q=R withdrawal

- Completeness: complete
- Reachable type occurrences and proof routes:
  - bridge:Q: P=Q
  - bridge:R: P=Q AND Q=R

## P component after Q=R withdrawal

- Completeness: complete
- Reachable type occurrences and proof routes:
  - bridge:Q: P=Q

## Unrelated component before withdrawal

- Completeness: complete
- Reachable type occurrences and proof routes:
  - independent:V: U=V

## Unrelated component after withdrawal

- Completeness: complete
- Reachable type occurrences and proof routes:
  - independent:V: U=V

