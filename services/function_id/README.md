# Function ID Service

The Function ID service owns the packed database and relation-aware scorer under [`src`](src) and adapts them to core contracts.

- [`function_id_service.cppm`](function_id_service.cppm) owns immutable database handles, translates canonical instructions, and returns structured candidate/evidence values.
- The hashing algorithm reuses canonical [`core::OperandObject`](../../core/domain/operand.cppm) facts; FID-specific instruction masks and skip/relocation state remain local algorithm inputs. Database lookup flows through `IFunctionIdDatabase::query` rather than exposing the native database object.
- `Hasher::hash_sleigh_indexed` accepts an immutable [`RelocationIndex`](src/types.cppm), which the analyzer builds once per pass and reuses for every function. Exact half-open overlap checks preserve the relocation mask semantics while replacing a full relocation-table scan per operand with indexed lookup.
- Database parsing stays read-only and resource-identity-based; runtime scheduling uses the shared worker pool instead of direct `std::async`.
- Matching carries an explicit operation/trace snapshot into queued work and records bounded hash/database-lookup spans and candidate counts; hashes and source bytes remain excluded from log attributes.
