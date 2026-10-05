# TYPE-03: symmetric scoped SameType routes

The active module:one snapshot contains exact value-level relations A=B and B=C, plus an independent direct A=C route.

| Target | Ordered proof route | Precision | Guards |
|---|---|---|---|
| type:B | rel:AB | exact | — |
| type:B | rel:AC -> rel:BC | exact | — |
| type:C | rel:AB -> rel:BC | exact | — |
| type:C | rel:AC | exact | — |

Alternate routes remain separate; transitivity is a query result over these immutable IDs, not a new relation record. Type equality does not establish address, object, value, or alias identity.
