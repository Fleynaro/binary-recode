# Runtime RPC Tests

These GoogleTest cases validate the real process adapter independently from
the VS Code extension. They cover standards-compliant JSON values,
`Content-Length` framing, response correlation, malformed input errors,
stdout/stderr separation, and an executable-level request exchange that
exercises PE loading and analyzer state through `recode-backend`. The process
input is redirected from a finite file so the server receives EOF and exits
deterministically.

The tests are built by the `rpc` mode of [`../../../build.bat`](../../../build.bat).
The checked-in analyzer PE is a link dependency of the RPC test executable, so
rebuilding the PE reruns the post-build copy and keeps the runtime fixture fresh.
