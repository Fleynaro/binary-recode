# Core Test Reports

This directory stores reviewed Markdown goldens produced by portable core contract tests. The files document exact serialized and graph-level invariants without importing runtime or native decompiler services into the core test target.

- [`high-pcode-invariants.md`](high-pcode-invariants.md) is owned by [`../high_pcode_graph_tests.cppm`](../high_pcode_graph_tests.cppm). Its independent scan and production-validator matrix cover CFG endpoints/slots, SSA identities/definitions, phi routing, instruction provenance, and digest binding.
- [`condition-dag.md`](condition-dag.md) is owned by [`../condition_expression_tests.cppm`](../condition_expression_tests.cppm). It records CFG-02's typed expression identities and proves that canonicalization keeps two conjunction routes separate below an OR.
- [`memory-expression-inventory.md`](memory-expression-inventory.md) and [`memory-flow.md`](memory-flow.md) are owned by [`../memory_expression_tests.cppm`](../memory_expression_tests.cppm). They record the exact bounded address/site inventory and same-block must/may/unknown reaching-write decisions, including barriers and explicit limits.
- [`same-type-query.md`](same-type-query.md) is owned by [`../type_relation_tests.cppm`](../type_relation_tests.cppm). It records deterministic transitive SameType proof routes while keeping alternate direct and indirect evidence separate.
- The test target, generated-report build path, and CTest timeout are configured in [`../CMakeLists.txt`](../CMakeLists.txt); the parent test directory is described in [`../README.md`](../README.md).

Generated reports are written below the build tree and compared byte-for-byte with these fixed files. Update a baseline only after reviewing the generated semantic diff.
