"""Unit tests for trace-recording snapshot refresh and stop actions."""

from __future__ import annotations

import unittest
from types import SimpleNamespace
from typing import cast

from recode_rpc_client.client import ReCodeClient
from recode_rpc_client.models._generated import (
    TraceRecorderStartResult,
    TraceRecorderStatusParams,
    TraceRecorderStopParams,
)
from recode_rpc_client.resources.trace import TraceRecordingSession


def recording(*, state: str, elapsed_ms: int) -> TraceRecorderStartResult:
    """Construct one local recording fixture without coupling to provider details."""
    return TraceRecorderStartResult.model_construct(
        session_id="recording-1",
        state=state,
        output_trace="traces/1.run",
        elapsed_ms=elapsed_ms,
    )


class FakeTraceRecorderRpc:
    """Captures status and stop calls without starting a real trace provider."""

    def __init__(self) -> None:
        self.status_calls: list[TraceRecorderStatusParams] = []
        self.stop_calls: list[TraceRecorderStopParams] = []

    async def status(self, params: TraceRecorderStatusParams) -> TraceRecorderStartResult:
        self.status_calls.append(params)
        return recording(state="recording", elapsed_ms=200)

    async def stop(self, params: TraceRecorderStopParams) -> TraceRecorderStartResult:
        self.stop_calls.append(params)
        return recording(state="completed", elapsed_ms=250)


class TraceRecordingSessionTests(unittest.IsolatedAsyncioTestCase):
    """Ensure recording snapshots update only after explicit status/stop requests."""

    async def test_session_refresh_and_stop_are_single_explicit_calls(self) -> None:
        """Local reads make no requests and stop adopts its final status response."""
        rpc = FakeTraceRecorderRpc()
        client = cast(ReCodeClient, SimpleNamespace(rpc=SimpleNamespace(trace_recorder=rpc)))
        session = TraceRecordingSession(client, recording(state="recording", elapsed_ms=100))

        self.assertEqual(session.elapsed_ms, 100)
        self.assertEqual(rpc.status_calls, [])
        await session.pull()
        await session.stop()

        self.assertEqual(session.state, "completed")
        self.assertEqual(session.elapsed_ms, 250)
        self.assertEqual(len(rpc.status_calls), 1)
        self.assertEqual(rpc.stop_calls[0].session_id, session.id)


if __name__ == "__main__":
    unittest.main()
