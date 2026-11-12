# Live notifications

The runtime sends asynchronous JSON-RPC notifications for source changes, completed writes, debugger events, analysis progress, and project migration progress. The Python client receives them through authenticated `POST /rpc` calls to `notifications/next`; it never opens a stdio stream.

```python
async with await ReCodeClient.discover() as client:
    async with client.notifications.subscribe() as events:
        async for event in events:
            if event.method == "project/migrationProgress":
                print(event.params.percent, event.params.message)
```

Entering the context asks for a tail checkpoint, so prior notifications are not replayed. The client runs one poll loop per connection, waits at most 500 ms per request, and distributes validated events to subscriber queues capped at 128 items. Multiple subscriptions share that poller.

The runtime retains up to 2,048 events and 8 MiB per instance. One event is capped at 512 KiB, and one poll response at 1 MiB. `notifications/next` reports `gap=true` if the server evicted requested sequences or discarded an oversized event. The high-level iterator raises `EventGapError` instead of hiding loss; re-read the affected state before continuing. Source files and type descriptors can be re-read through `source/file/get` and `type/get`; project history is a separate durable API and does not replace the live feed. Debugger clients can also use `debug/session/events` for session-scoped recovery.

Transient HTTP failures reconnect from the last received sequence with a bounded delay. Mutations are never retried automatically. Closing a subscription stops the polling loop when no local subscribers remain; closing the client cancels the poller and closes the HTTP pool.
