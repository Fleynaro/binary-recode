# Semantic Analyzer Dependencies

This module supplies native command and compiler-classification dependencies used by [Shared Return Calls](../../shared_return_calls/README.md), [Call-Fixup Installer](../../call_fixup_installer/README.md), [ASCII Strings](../../ascii_strings/README.md), and [Constant Propagation](../../constant_propagation/README.md). The parent [shared module](../README.md) owns the public library; this [CMake configuration](CMakeLists.txt) contributes modules to it.

[SetFlowOverrideCmd](SetFlowOverrideCmd.cppm) preserves the single-address and set command paths; the [Program model](../model/README.md) owns override effects on instruction flow, references, and events. [GoRttiMapper](GoRttiMapper.cppm) transfers only the exact compiler-spec-name predicate called by shared-return default enablement. The remainder of Go RTTI mapping is outside this dependency selection.

See [port evidence](GHIDRA_PORT.md), the [parent plan](../../PLAN.md), and the [integration CLI](../../tests/cli/README.md). The algorithms are awaiting model integration and compilation; no execution-equivalence claim is made. Individual analyzer tests are intentionally deferred.

The compile-ready [CMake](CMakeLists.txt) now also includes [BigInteger](BigInteger.cppm), distinct assertion/I/O categories, character-set/width helpers, and the [concurrency umbrella](Concurrent.cppm). Read [the concurrency port evidence](GHIDRA_PORT.md) before interpreting compile success: native interruption, arbitrary bounded queues, identity-hash cancellation iteration, and runtime differential validation remain pending. [Register](../model/Register.cppm) and [RegisterValue](../model/RegisterValue.cppm) belong to the independent Program model partitions.
