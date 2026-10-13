# IR-03 / F21 — P-Code Semantic Families and Conservative Effects

## 1. Scenario and contract

Classify stable opcode families while retaining the original instruction spelling and exact operand graph. Unknown operations and native effect boundaries must remain conservative.

Normalization schema: `pcode-semantics.v1`.

## 2. Inputs

| Numeric value | Original opcode |
|---:|---|
| `1` | `COPY` |
| `2` | `LOAD` |
| `3` | `STORE` |
| `4` | `BRANCH` |
| `5` | `CBRANCH` |
| `6` | `BRANCHIND` |
| `7` | `CALL` |
| `8` | `CALLIND` |
| `9` | `CALLOTHER` |
| `10` | `RETURN` |
| `11` | `INT_EQUAL` |
| `12` | `INT_NOTEQUAL` |
| `13` | `INT_SLESS` |
| `14` | `INT_SLESSEQUAL` |
| `15` | `INT_LESS` |
| `16` | `INT_LESSEQUAL` |
| `17` | `INT_ZEXT` |
| `18` | `INT_SEXT` |
| `19` | `INT_ADD` |
| `20` | `INT_SUB` |
| `21` | `INT_CARRY` |
| `22` | `INT_SCARRY` |
| `23` | `INT_SBORROW` |
| `24` | `INT_2COMP` |
| `25` | `INT_NEGATE` |
| `26` | `INT_XOR` |
| `27` | `INT_AND` |
| `28` | `INT_OR` |
| `29` | `INT_LEFT` |
| `30` | `INT_RIGHT` |
| `31` | `INT_SRIGHT` |
| `32` | `INT_MULT` |
| `33` | `INT_DIV` |
| `34` | `INT_SDIV` |
| `35` | `INT_REM` |
| `36` | `INT_SREM` |
| `37` | `BOOL_NEGATE` |
| `38` | `BOOL_XOR` |
| `39` | `BOOL_AND` |
| `40` | `BOOL_OR` |
| `41` | `FLOAT_EQUAL` |
| `42` | `FLOAT_NOTEQUAL` |
| `43` | `FLOAT_LESS` |
| `44` | `FLOAT_LESSEQUAL` |
| `46` | `FLOAT_NAN` |
| `47` | `FLOAT_ADD` |
| `48` | `FLOAT_DIV` |
| `49` | `FLOAT_MULT` |
| `50` | `FLOAT_SUB` |
| `51` | `FLOAT_NEG` |
| `52` | `FLOAT_ABS` |
| `53` | `FLOAT_SQRT` |
| `54` | `INT2FLOAT` |
| `55` | `FLOAT2FLOAT` |
| `56` | `FLOAT_TRUNC` |
| `57` | `FLOAT_CEIL` |
| `58` | `FLOAT_FLOOR` |
| `59` | `FLOAT_ROUND` |
| `60` | `MULTIEQUAL` |
| `61` | `INDIRECT` |
| `62` | `PIECE` |
| `63` | `SUBPIECE` |
| `64` | `CAST` |
| `65` | `PTRADD` |
| `66` | `PTRSUB` |
| `67` | `SEGMENTOP` |
| `68` | `CPOOLREF` |
| `69` | `NEW` |
| `70` | `INSERT` |
| `71` | `EXTRACT` |
| `72` | `POPCOUNT` |
| `73` | `LZCOUNT` |
| `74` | `SPULL` |
| `0` | `UNKNOWN` |
| `outside declared range` | `VENDOR_FENCE` |

Pure core vocabulary test; no binary, ABI model, prototype, or seeded semantic hypothesis is supplied.

## 3. Snapshot ledger

Not applicable: classification is a pure deterministic mapping with no project history.

## 4. Decoded CFG and matching High CFG

Not applicable: the test classifies operations and does not construct a function graph.

## 5. DFG semantic inventory

| Opcode | Family | Comparison domain | Read | Write | Call | Control | Trap | Unknown effect |
|---|---|---|---:|---:|---:|---:|---:|---:|
| `COPY` | `copy` | `none` | no | no | no | no | no | no |
| `LOAD` | `memory_read` | `none` | yes | no | no | no | yes | no |
| `STORE` | `memory_write` | `none` | no | yes | no | no | yes | no |
| `BRANCH` | `control_flow` | `none` | no | no | no | yes | no | no |
| `CBRANCH` | `control_flow` | `none` | no | no | no | yes | no | no |
| `BRANCHIND` | `control_flow` | `none` | no | no | no | yes | no | no |
| `CALL` | `direct_call` | `none` | no | no | yes | yes | yes | yes |
| `CALLIND` | `indirect_call` | `none` | no | no | yes | yes | yes | yes |
| `CALLOTHER` | `effect_barrier` | `none` | no | no | no | no | no | yes |
| `RETURN` | `return` | `none` | no | no | no | yes | no | no |
| `INT_EQUAL` | `comparison` | `integer_bits` | no | no | no | no | no | no |
| `INT_NOTEQUAL` | `comparison` | `integer_bits` | no | no | no | no | no | no |
| `INT_SLESS` | `comparison` | `signed_integer` | no | no | no | no | no | no |
| `INT_SLESSEQUAL` | `comparison` | `signed_integer` | no | no | no | no | no | no |
| `INT_LESS` | `comparison` | `unsigned_integer` | no | no | no | no | no | no |
| `INT_LESSEQUAL` | `comparison` | `unsigned_integer` | no | no | no | no | no | no |
| `INT_ZEXT` | `conversion` | `none` | no | no | no | no | no | no |
| `INT_SEXT` | `conversion` | `none` | no | no | no | no | no | no |
| `INT_ADD` | `integer_arithmetic` | `none` | no | no | no | no | no | no |
| `INT_SUB` | `integer_arithmetic` | `none` | no | no | no | no | no | no |
| `INT_CARRY` | `integer_arithmetic` | `none` | no | no | no | no | no | no |
| `INT_SCARRY` | `integer_arithmetic` | `none` | no | no | no | no | no | no |
| `INT_SBORROW` | `integer_arithmetic` | `none` | no | no | no | no | no | no |
| `INT_2COMP` | `integer_arithmetic` | `none` | no | no | no | no | no | no |
| `INT_NEGATE` | `integer_arithmetic` | `none` | no | no | no | no | no | no |
| `INT_XOR` | `integer_arithmetic` | `none` | no | no | no | no | no | no |
| `INT_AND` | `integer_arithmetic` | `none` | no | no | no | no | no | no |
| `INT_OR` | `integer_arithmetic` | `none` | no | no | no | no | no | no |
| `INT_LEFT` | `integer_arithmetic` | `none` | no | no | no | no | no | no |
| `INT_RIGHT` | `integer_arithmetic` | `none` | no | no | no | no | no | no |
| `INT_SRIGHT` | `integer_arithmetic` | `none` | no | no | no | no | no | no |
| `INT_MULT` | `integer_arithmetic` | `none` | no | no | no | no | no | no |
| `INT_DIV` | `integer_arithmetic` | `none` | no | no | no | no | yes | no |
| `INT_SDIV` | `integer_arithmetic` | `none` | no | no | no | no | yes | no |
| `INT_REM` | `integer_arithmetic` | `none` | no | no | no | no | yes | no |
| `INT_SREM` | `integer_arithmetic` | `none` | no | no | no | no | yes | no |
| `BOOL_NEGATE` | `boolean_logic` | `none` | no | no | no | no | no | no |
| `BOOL_XOR` | `boolean_logic` | `none` | no | no | no | no | no | no |
| `BOOL_AND` | `boolean_logic` | `none` | no | no | no | no | no | no |
| `BOOL_OR` | `boolean_logic` | `none` | no | no | no | no | no | no |
| `FLOAT_EQUAL` | `comparison` | `floating_point` | no | no | no | no | no | no |
| `FLOAT_NOTEQUAL` | `comparison` | `floating_point` | no | no | no | no | no | no |
| `FLOAT_LESS` | `comparison` | `floating_point` | no | no | no | no | no | no |
| `FLOAT_LESSEQUAL` | `comparison` | `floating_point` | no | no | no | no | no | no |
| `FLOAT_NAN` | `comparison` | `floating_point` | no | no | no | no | no | no |
| `FLOAT_ADD` | `floating_arithmetic` | `none` | no | no | no | no | no | no |
| `FLOAT_DIV` | `floating_arithmetic` | `none` | no | no | no | no | yes | no |
| `FLOAT_MULT` | `floating_arithmetic` | `none` | no | no | no | no | no | no |
| `FLOAT_SUB` | `floating_arithmetic` | `none` | no | no | no | no | no | no |
| `FLOAT_NEG` | `floating_arithmetic` | `none` | no | no | no | no | no | no |
| `FLOAT_ABS` | `floating_arithmetic` | `none` | no | no | no | no | no | no |
| `FLOAT_SQRT` | `floating_arithmetic` | `none` | no | no | no | no | no | no |
| `INT2FLOAT` | `conversion` | `none` | no | no | no | no | no | no |
| `FLOAT2FLOAT` | `conversion` | `none` | no | no | no | no | no | no |
| `FLOAT_TRUNC` | `conversion` | `none` | no | no | no | no | no | no |
| `FLOAT_CEIL` | `conversion` | `none` | no | no | no | no | no | no |
| `FLOAT_FLOOR` | `conversion` | `none` | no | no | no | no | no | no |
| `FLOAT_ROUND` | `conversion` | `none` | no | no | no | no | no | no |
| `MULTIEQUAL` | `merge` | `none` | no | no | no | no | no | no |
| `INDIRECT` | `effect_barrier` | `none` | no | no | no | no | no | yes |
| `PIECE` | `bit_slice` | `none` | no | no | no | no | no | no |
| `SUBPIECE` | `bit_slice` | `none` | no | no | no | no | no | no |
| `CAST` | `conversion` | `none` | no | no | no | no | no | no |
| `PTRADD` | `pointer_arithmetic` | `none` | no | no | no | no | no | no |
| `PTRSUB` | `pointer_arithmetic` | `none` | no | no | no | no | no | no |
| `SEGMENTOP` | `effect_barrier` | `none` | no | no | no | no | no | yes |
| `CPOOLREF` | `effect_barrier` | `none` | no | no | no | no | no | yes |
| `NEW` | `effect_barrier` | `none` | no | no | no | no | no | yes |
| `INSERT` | `bit_slice` | `none` | no | no | no | no | no | no |
| `EXTRACT` | `bit_slice` | `none` | no | no | no | no | no | no |
| `POPCOUNT` | `integer_arithmetic` | `none` | no | no | no | no | no | no |
| `LZCOUNT` | `integer_arithmetic` | `none` | no | no | no | no | no | no |
| `SPULL` | `effect_barrier` | `none` | no | no | no | no | no | yes |
| `UNKNOWN` | `opaque` | `none` | no | no | no | no | no | yes |
| `VENDOR_FENCE` | `opaque` | `none` | no | no | no | no | no | yes |

The family never replaces the exact opcode or implies equal operand widths, types, addresses, or values.

## 6. Memory observations

`LOAD` and `STORE` expose direct read/write effects only; address expressions, alias proofs, access ranges, and reaching definitions are not inferred here. Effect barriers may invalidate memory facts.

## 7. Conditions and occurrences

Signed, unsigned, floating-point, and bit-pattern comparisons stay distinguishable. No condition expression, guard precision, or route feasibility is inferred.

## 8. Hypotheses and support graph

Not applicable: this portable opcode table publishes no hypotheses or support recipes.

## 9. Type relationships

Not applicable: opcode families provide no type relationship evidence.

## 10. Recovered fields, layouts, prototypes, and tags

Not applicable: normalized categories do not recover declarations or semantic tags.

## 11. Resolution and selected outputs

Not applicable: the test selects no hypothesis or compatibility projection.

## 12. Query transcript

Not applicable: no runtime query API is invoked.

## 13. BEFORE / AFTER / DELTA

Not applicable: classification is read-only and has no publication lifecycle.

## 14. Invariant and oracle results

- The original opcode spelling is retained in every report row.
- Signed and unsigned integer ordering use distinct comparison domains.
- Direct loads/stores are separated from unknown call and processor effects.
- Unknown operations are opaque and carry a conservative effect barrier.
