"""Unit tests for local debugger session snapshots and explicit action calls."""

from __future__ import annotations

import unittest
from types import SimpleNamespace
from typing import cast

from recode_rpc_client.client import ReCodeClient
from recode_rpc_client.models._generated import (
    DebugSessionCloseParams,
    DebugSessionCloseResult,
    DebugSessionContinueParams,
    DebugSessionsResultItem,
    DebugSessionStateParams,
    DebugSessionStateResult,
)
from recode_rpc_client.resources.debug import DebugSession


class FakeDebugRpc:
    """Captures debugger calls without creating a process or network connection."""

    def __init__(self) -> None:
        self.state_calls: list[DebugSessionStateParams] = []
        self.continue_calls: list[DebugSessionContinueParams] = []
        self.close_calls: list[DebugSessionCloseParams] = []
        self.session = DebugSessionsResultItem(sessionId="session-1", kind="trace", state="stopped")

    async def session_state(self, params: DebugSessionStateParams) -> DebugSessionStateResult:
        self.state_calls.append(params)
        return DebugSessionStateResult(session=self.session)

    async def session_continue(self, params: DebugSessionContinueParams) -> DebugSessionCloseResult:
        self.continue_calls.append(params)
        return DebugSessionCloseResult(sessionId=params.session_id, running=True)

    async def session_close(self, params: DebugSessionCloseParams) -> DebugSessionCloseResult:
        self.close_calls.append(params)
        return DebugSessionCloseResult(sessionId=params.session_id, closed=True)


class DebugSessionTests(unittest.IsolatedAsyncioTestCase):
    """Verify getters are local and commands map to one typed request each."""

    async def test_pull_and_actions_use_explicit_session_requests(self) -> None:
        """Refresh, continue, and close each issue exactly their corresponding call."""
        rpc = FakeDebugRpc()
        client = cast(ReCodeClient, SimpleNamespace(rpc=SimpleNamespace(debug=rpc)))
        session = DebugSession(client, rpc.session)

        self.assertEqual(session.state, "stopped")
        self.assertEqual(rpc.state_calls, [])
        await session.pull()
        result = await session.continue_()
        await session.close(action="close")

        self.assertEqual(rpc.state_calls, [DebugSessionStateParams(sessionId="session-1")])
        self.assertEqual(len(rpc.continue_calls), 1)
        self.assertEqual(rpc.close_calls[0].action, "close")
        self.assertTrue(result.running)
        self.assertEqual(session.state, "exited")


if __name__ == "__main__":
    unittest.main()
