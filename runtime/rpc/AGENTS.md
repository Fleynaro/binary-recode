# Runtime RPC Agent Rules

## API Contract Maintenance

- [`API.md`](API.md) is the complete agent-facing reference for runtime RPC methods. Read it before adding or changing a method, parameter, result, notification, error behavior, or transport contract.
- When adding or changing a method in [`backend_service.cppm`](backend_service.cppm), update `API.md` in the same change. Keep the method name, required/optional parameter fields, result DTO, validation constraints, mutation effects, and error behavior accurate.
- Keep the method table synchronized with [`../../../re-vscode/contracts/src/index.ts`](../../../re-vscode/contracts/src/index.ts), especially `RpcMethods`, request/result interfaces, and notifications. Keep the documented native validation synchronized with the `BackendService` dispatcher and handlers.
- Keep the public Python HTTP client at [`python/`](python/), its generated contract schema, category RPC methods, resource objects, docs, and unit tests synchronized with every API change. Any change to a wire method, parameter/result DTO, notification, or transport contract must update `API.md`, `contracts/src/index.ts`, the Python client generator and generated files, public docs, and focused tests in the same change; do not ship these contracts out of sync.
- If the transport, discovery, telemetry, or security behavior changes in [`server.cppm`](server.cppm), [`http_server.cppm`](http_server.cppm), [`transport.cppm`](transport.cppm), or the mock adapter [`rpcAgentServer.ts`](../../../re-vscode/extension/src/rpcAgentServer.ts), update the corresponding transport sections of `API.md` and the module [`README.md`](README.md).
- Add or update focused RPC tests in [`tests/rpc_tests.cppm`](tests/unit/rpc_tests.cppm) or [`tests/backend_service_integration_tests.cppm`](tests/integration/backend_service_integration_tests.cppm) when behavior or contracts change. Keep the test module README synchronized when its workflow changes.
- Keep the `Server::is_write_method` and `Server::is_source_change_method` registries synchronized with `contracts/src/index.ts`; every successful write must publish `rpc/writeCompleted` on frontend stdio, while every generated-source mutation must also publish `source/changed`.
- Before completion, compare all method names in `BackendService::handle` with the method reference; verify typed request/result links still resolve; run `..\..\build.bat rpc`; and review the final diff for undocumented changes.

## Agent Runtime Access

- Agents controlling a running real or mock backend must use [`rpc-agent.bat`](rpc-agent.bat), not a manually guessed URL or port.
- Run `rpc-agent.bat discover`, select a `live` instance by `instanceId` and its `worktree`, then call `rpc-agent.bat call <instanceId> <method> [params-json]`. Use `call-file` or `call-base64` for object parameters that contain quotes because `cmd.exe` can strip nested JSON quotes.
- Run `rpc-agent.bat api` to print the complete method reference. The API reference is [`API.md`](API.md).
- Preserve the returned `recode.trace_id` and `recode.operation_id` when reporting a failed request; they correlate the backend span and logs.
- Do not print or share manifest bearer tokens. The HTTP listener is loopback-only by default; custom non-loopback binds require explicit trusted-network consideration.
