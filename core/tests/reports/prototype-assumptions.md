# IR-10/F22: prototype assumptions captured before optimized DFG interpretation

## 1. Scenario and contract

The DFG records the exact address-keyed prototype query results returned by its provider. A stored query is an input assumption; it does not establish that the signature is correct or that raw machine input evidence is absent. An explicit provider miss is retained as unknown.

## 2. Ordered assumption table

| Queried function | Provider result | Calling convention | Return | Ordered parameters | Other inputs |
|---|---|---|---|---|---|
| `program:0x2000` | Prototype returned | `windows-x64` | `uint64_t` at `register+0x0:8` | 0: `first uint64_t` indirectStorage=true at `register+0x8:8`; 1: `split uint64_t` indirectStorage=false piece `register+0x10:4` piece `stack+0x28:4` | noReturn=false; inline=true; variadic=true; fixup=`test-fixup`; hidden return at `register+0x20:8` |
| `program:0x3000` | No prototype returned | Unknown | Unknown | Unknown | None |

## 3. Snapshot and validation results

- Encode/decode retained the prototype result, parameter ordering, split pieces, indirect-storage and inline/variadic flags, fixup, hidden return storage, and explicit miss: PASS.
- `prototypeAssumptions(offset=0, limit=8)` returned both provider outcomes in address order: PASS.
- Duplicate/out-of-order addresses, conflicting return storage, and zero-width ABI pieces were rejected: PASS.
- These provider inputs remain conditional assumptions, not independent prototype evidence.
