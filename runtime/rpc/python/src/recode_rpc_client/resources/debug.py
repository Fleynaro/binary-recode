"""Client-bound debugger session handles with local snapshots and explicit actions."""

from __future__ import annotations

from typing import TYPE_CHECKING, Literal

from recode_rpc_client.models._generated import (
    DebugSessionBreakpointsParams,
    DebugSessionBreakpointsResultItem,
    DebugSessionCloseParams,
    DebugSessionCloseResult,
    DebugSessionContinueParams,
    DebugSessionPauseParams,
    DebugSessionsResultItem,
    DebugSessionStateParams,
    DebugSessionStateResult,
    DebugSessionStepParams,
    DebugSessionStepResultVariant2,
    DebugSessionThreadsParams,
    DebugSessionThreadsResultItem,
    DebugSessionWatchpointsParams,
    DebugSessionWatchpointsResultItem,
    NotificationsNextResultEventsItemVariant3ParamsVariant1StopReason,
)

if TYPE_CHECKING:
    from recode_rpc_client.client import ReCodeClient


class DebugSession:
    """One backend-owned live or trace session with an explicit local state snapshot.

    Args:
        client: Client that owns the session's RPC transport.
        state: Session identity and last observed state.
    """

    def __init__(self, client: ReCodeClient, state: DebugSessionsResultItem) -> None:
        self._client = client
        self._state = state
        self._details: DebugSessionStateResult | None = None

    @property
    def id(self) -> str:
        """Return the stable backend session identity."""
        return self._state.session_id

    @property
    def kind(self) -> str:
        """Return `live` or `trace` from the local summary."""
        return self._state.kind

    @property
    def state(self) -> str:
        """Return the most recently observed local lifecycle state."""
        return self._state.state

    @property
    def details(self) -> DebugSessionStateResult | None:
        """Return the last full state snapshot, if `pull()` has loaded one."""
        return self._details

    async def pull(self) -> DebugSession:
        """Refresh this session's state with one `debug/session/state` request."""
        self._details = await self._client.rpc.debug.session_state(
            DebugSessionStateParams(sessionId=self.id)
        )
        self._state = self._details.session
        return self

    async def threads(self) -> tuple[DebugSessionThreadsResultItem, ...]:
        """Load the session's bounded thread snapshot without changing other local state."""
        return tuple(
            await self._client.rpc.debug.session_threads(
                DebugSessionThreadsParams(sessionId=self.id)
            )
        )

    async def continue_(self) -> DebugSessionCloseResult:
        """Resume execution and return the backend's immediate acknowledgement."""
        return await self._client.rpc.debug.session_continue(
            DebugSessionContinueParams(sessionId=self.id)
        )

    async def pause(self) -> NotificationsNextResultEventsItemVariant3ParamsVariant1StopReason:
        """Pause a live target and return its typed stop-reason value."""
        return await self._client.rpc.debug.session_pause(
            DebugSessionPauseParams(sessionId=self.id)
        )

    async def step(
        self,
        *,
        action: Literal["into", "over", "out", "forward", "back"] = "into",
        count: int = 1,
    ) -> (
        NotificationsNextResultEventsItemVariant3ParamsVariant1StopReason
        | DebugSessionStepResultVariant2
    ):
        """Advance or reverse a session by the requested bounded step command.

        Args:
            action: Backend-supported direction: `into`, `over`, `out`, `forward`, or `back`.
            count: Positive number of operations requested by the backend step method.
        """
        return await self._client.rpc.debug.session_step(
            DebugSessionStepParams(sessionId=self.id, action=action, count=count)
        )

    async def breakpoints(self) -> tuple[DebugSessionBreakpointsResultItem, ...]:
        """Load this session's current breakpoint snapshot."""
        return tuple(
            await self._client.rpc.debug.session_breakpoints(
                DebugSessionBreakpointsParams(sessionId=self.id)
            )
        )

    async def watchpoints(self) -> tuple[DebugSessionWatchpointsResultItem, ...]:
        """Load this session's current watchpoint snapshot."""
        return tuple(
            await self._client.rpc.debug.session_watchpoints(
                DebugSessionWatchpointsParams(sessionId=self.id)
            )
        )

    async def close(
        self,
        *,
        action: Literal["detach", "terminate", "close"] | None = None,
    ) -> DebugSessionCloseResult:
        """Close or detach this session using one explicit debugger command.

        Args:
            action: Optional `detach`, `terminate`, or trace-session `close` action.
        """
        result = await self._client.rpc.debug.session_close(
            DebugSessionCloseParams(sessionId=self.id, action=action)
        )
        if result.closed:
            self._state = self._state.model_copy(update={"state": "exited"})
        return result


class DebugCollection:
    """Lists backend debugger sessions and creates client-bound handles for them."""

    def __init__(self, client: ReCodeClient) -> None:
        """Bind the collection to the active ReCode client.

        Args:
            client: Owner of the typed RPC facade and session lifetime.
        """
        self._client = client

    async def list(self) -> tuple[DebugSession, ...]:
        """Return one immutable page containing every currently registered session."""
        states = await self._client.rpc.debug.sessions()
        return tuple(DebugSession(self._client, state) for state in states)

    async def get(self, session_id: str) -> DebugSession:
        """Load one exact session state and return its locally cached handle.

        Args:
            session_id: Stable identity returned by a launch, attach, trace-open, or list call.
        """
        session = DebugSession(
            self._client,
            DebugSessionsResultItem(sessionId=session_id, kind="live", state="created"),
        )
        return await session.pull()
