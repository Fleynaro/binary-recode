# Quickstart

`recode-rpc-client` talks to a running ReCode runtime over authenticated loopback HTTP JSON-RPC. It does not load a native library or embed the runtime.

## Connect to a running ReCode instance

```python
import asyncio

from recode_rpc_client import ReCodeClient


async def main() -> None:
    # Omit both selectors only when exactly one local ReCode instance is running.
    async with await ReCodeClient.discover(worktree=r"C:\work\re") as client:
        status = await client.rpc.project.status()
        print(status.state)


asyncio.run(main())
```

When more than one instance matches, discovery raises `AmbiguousInstanceError`; pass `instance_id` to select one exactly. The Extension Host runner supplies that ID automatically.

## Use the higher-level type model

```python
async with await ReCodeClient.discover() as client:
    uint32 = await client.types.find_primitive(size=4, signed=False)
    header = client.types.new_struct(
        name="PacketHeader",
        size=12,
        alignment=4,
        relative_path="types/packet_header.h",
    )
    header.add_field(name="magic", data_type=uint32, offset=0)
    header.add_field(name="payload_size", data_type=uint32, offset=4)
    header.add_field(name="version", data_type=uint32, offset=8)

    # All field edits stayed local; one push issues one type/create request.
    result = await header.push()
    print(header.name, len(header.fields), result.revision)
```

Loaded handles expose local properties. Assignments stage locally; `await handle.push()` sends one mutation request. `await handle.pull()` replaces the local snapshot, and raises `UnsavedChangesError` when it would discard staged edits unless called with `discard=True`.

The project and function APIs also have local handles where useful. `await client.project.status()` returns a snapshot whose fields are local until `pull()` is called. `await client.functions.get(function_id)` returns a function snapshot; stage a complete typed prototype on `function.prototype`, then call `await function.push()` once to apply it. Project lifecycle operations and transient debugger actions remain explicit commands because they are actions, not dirty snapshots.

Use `await client.debug.list()` to get local session handles. A `DebugSession` exposes a cached state and explicit `pull()`, `continue_()`, `pause()`, `step()`, `breakpoints()`, `watchpoints()`, and `close()` actions. `client.bookmarks.new(...)` creates an unsaved bookmark draft; stage its comment/color and call `push()` once. `await client.sources.get(file_id=...)` returns a read-only source-file snapshot that can be refreshed with `pull()`.

Long-running and transient domains keep explicit action APIs: `await client.trace.start(request)` returns a `TraceRecordingSession` with local `state`, `pull()`, and `stop()`; `client.trace_analysis` runs/reads typed analysis tasks; and `client.tasks` reports or enqueues background work. These results remain immutable wire DTO snapshots, while mutation/recording actions stay visible in the script.

## Use the typed RPC layer

```python
from recode_rpc_client.models import TypeGetParams

descriptor = await client.rpc.type.get(TypeGetParams(typeId="type-id"))
print(descriptor.name, descriptor.kind, descriptor.size, descriptor.alignment)
```

The RPC facade is grouped by contract domain (`client.rpc.project`, `client.rpc.debug`, `client.rpc.types`, and others). It has a dedicated method and typed parameter/result DTO for each method in [`API.md`](../../API.md); there is no public generic `send_rpc` escape hatch.

## Run a ReCode project script

The Explorer command **ReCode: Run Python Script** starts the configured `debugpy` launch with the exact active runtime and prints script output to the integrated terminal. A script defines `async def main(client: ReCodeClient)`. The runner resolves the current project through `project/status` and rejects files outside its `recode/scripts` directory.

See [events](events.md) for HTTP notification subscriptions and [API reference](api-reference.md) for method groups and contract links.
