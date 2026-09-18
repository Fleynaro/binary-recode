# Runtime RPC Tests

These GoogleTest cases validate the real process adapter independently from
the VS Code extension. They cover standards-compliant JSON values,
`Content-Length` framing, response correlation, malformed input errors, and
stdout/stderr separation. They do not replace the executable-level fixture
test, which exercises PE loading and analyzer state through `ghidra-backend`.

The tests are built by the `rpc` mode of [`../../../build.bat`](../../../build.bat).
