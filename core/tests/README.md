# Core Tests

[`domain_tests.cppm`](domain_tests.cppm) verifies checked address arithmetic, inclusive range normalization, and conditional-branch block leaders with directed successors. [`event_codec_tests.cppm`](event_codec_tests.cppm) covers deterministic event envelopes plus persistence of function no-return facts, computed-jump targets, and complete function CFG snapshots with topology-sensitive idempotency.

## Function Snapshot Model Tests

[function_test_snapshot_tests.cppm](function_test_snapshot_tests.cppm) verifies portable snapshot version, ABI identity, object graph, pointer edges, deterministic mock order, stable roots, memory ranges, and exception metadata. The source is registered in [CMakeLists.txt](CMakeLists.txt) and runs as part of core_domain_tests through the repository build.bat core --test wrapper.