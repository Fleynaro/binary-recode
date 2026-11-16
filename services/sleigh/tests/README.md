# Runtime Tests

[`sleigh_runtime_tests.cppm`](sleigh_runtime_tests.cppm) loads the module-level [`../specifications/x86-64.sla`](../specifications/x86-64.sla) by bare filename, decodes real x86-64 bytes, and checks lengths, mnemonics, operands, p-code opcode order, address spaces, offsets, and sizes. It also verifies indexed user-op names for x86-64 and [`../specifications/ARM8_le.sla`](../specifications/ARM8_le.sla), and resolves named GP/SIMD aliases back to canonical byte storage so ABI profiles use the loaded language's real register map. ARM cases use the same resolver.

The test target is declared in [`CMakeLists.txt`](CMakeLists.txt). The parent module is documented in [`../README.md`](../README.md).

[`decoder_configuration_tests.cppm`](decoder_configuration_tests.cppm) verifies that repeated loads of the same
compiled x86-64 SLA produce the same decoder-configuration fingerprint while the ARM SLA receives a distinct token.
It also rewrites one copied SLA byte-for-byte at the same path and restores the original timestamp; the runtime must
reject the malformed new file instead of reusing the previously loaded translator. The
`SleighServiceConfiguration.FingerprintTracksCompiledLanguageBytesWithoutUsingPath` and
`SleighServiceConfiguration.RuntimeCacheRejectsChangedBytesWithRestoredTimestamp` cases are registered by the local
[`CMakeLists.txt`](CMakeLists.txt).
