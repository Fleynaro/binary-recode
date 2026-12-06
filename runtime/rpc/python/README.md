# recode-rpc-client

`recode-rpc-client` is the asynchronous, typed Python HTTP JSON-RPC client for the ReCode runtime. It is a remote client, not a native binding: it communicates with ReCode through authenticated loopback HTTP and can be used both by standalone programs and ReCode project scripts.

The supported API has two layers:

- `client.rpc` exposes explicit typed methods that correspond to the wire contract.
- Domain facades such as `client.types` expose client-bound resources with local state and explicit async `pull()`/`push()` operations where supported.

The project runner injects a client into `async def main(client)`. See the [quickstart](docs/quickstart.md), [API reference](docs/api-reference.md), and [events guide](docs/events.md).

The higher-level API includes exact bounded name lookup (`client.functions.find_one()` and `client.types.find_one()`), per-function decompilation and source readiness (`function.decompile()` / `function.wait_for_source()`), typed structure method grouping (`structure.group_methods()`), project-wide queued decompilation (`client.tasks.start_decompile_all()`), full source regeneration (`client.tasks.regenerate_all_sources()`), and function-only MASM generation (`client.tasks.regenerate_all_function_assembly()`). Full regeneration accepts `TaskQueueRegenerateAllSourcesParams` for all-MASM mode or up to 128 exact generated `.asm`/`.inc` paths; function-only generation writes `.asm` companions under the normal `recode/functions/...` folders without decompiling or publishing `.h`/`.cpp`. Safe project-relative filesystem access is available through `project.path("recode/functions/...")`. Function assembly is built from analyzed function and Listing snapshots, using the analyzed function name and namespace, with an address disambiguator when needed, regardless of whether a C++ file has been materialized. These are thin helpers over the existing HTTP RPC methods; the generated `client.rpc` layer remains available for every wire operation.

## Install

```sh
python -m pip install recode-rpc-client
```

Requires CPython 3.12 or newer. Standalone programs can use `ReCodeClient.discover()` to resolve a running instance; scripts launched from the ReCode extension receive the exact active client and need no connection setup.

## Contract and event model

The typed RPC facade and DTOs cover every method exported from the shared contract. [`schema/rpc_contract.json`](schema/rpc_contract.json) and [`docs/api-reference.md`](docs/api-reference.md) are generated; run `python tools/generate_contract.py --check` and the paired `pnpm --filter @recode/contracts python:check` before publishing a release. Live notifications are consumed through bounded HTTP polling and an async iterator; see the [events guide](docs/events.md).

## License

MIT. See [LICENSE](LICENSE).
