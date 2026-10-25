# PE Loader Tests

The [`pe_loader_tests.cpp`](pe_loader_tests.cpp) parser target and
[`pe_loader_service_tests.cppm`](pe_loader_service_tests.cppm) service-contract target use GoogleTest through
[`CMakeLists.txt`](CMakeLists.txt). The primary integration fixture is
[`data/test.exe`](data/test.exe), with expected values documented in

The suite asserts concrete headers, Rich records, Ghidra-compatible section block sizes, and aligned
virtual-range validation, directory addresses,
imports/exports, relocation and exception counts, CodeView identity, TLS callbacks, CFG load-config
fields, resource leaves and payload bytes, memory bytes, address translation, and malformed-input errors.
The service-contract test verifies that the AMD64 COFF machine enum produces the canonical x86-64 Windows Sleigh
language ID even though the exposed machine display label is `AMD64 / x86-64`, and that executable section
permissions distinguish named code exports from data exports using the analyzer integration fixture.
`PeLoaderServiceIdentity.DerivesMissingSourceIdentityFromExactPeBytes` verifies the returned artifact metadata is
filled from the immutable parser-owned bytes. `PeLoaderServiceIdentity.RejectsMismatchedCallerSuppliedSourceIdentity`
rejects either a false digest or a stale byte count before generic load facts can escape the service.
`PeLoaderServiceMemoryIdentity.FingerprintsSourceBytesAndMappingDeterministically` checks that identical input and
mapping options produce the same artifact token while changed source bytes or mapping metadata produce a different
token. The target is registered in [`CMakeLists.txt`](CMakeLists.txt).
Synthetic PE byte builders cover PE32/PE32+, SectionAlignment and FileAlignment, 64-bit thunk overflow,
CLR `cb` bounds, strict versus partial parsing, forwarded exports, RVA/VA delay imports, certificates,
ARM-family exception records, AMD64 chained unwind parent tuples (including alignment and truncated-chain cases),
architecture/global-pointer directories, and resource payload extraction.
`PeLoaderFile.MapsLargeSourceWithoutBuildingASecondFullFileBuffer` extends the parser fixture beyond the mapping
threshold and verifies that the returned byte view remains usable from a read-only source mapping.
