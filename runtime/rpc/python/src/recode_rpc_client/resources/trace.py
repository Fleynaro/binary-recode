"""High-level trace recording and trace-analysis operation facades."""

from __future__ import annotations

from typing import TYPE_CHECKING

from recode_rpc_client.models._generated import (
    TraceAnalysisCollectParams,
    TraceAnalysisCollectResult,
    TraceAnalysisExecutePlanParams,
    TraceAnalysisTaskParams,
    TraceRecorderProcessesResult,
    TraceRecorderProvidersParams,
    TraceRecorderProvidersResult,
    TraceRecorderStartParams,
    TraceRecorderStartResult,
    TraceRecorderStatusParams,
    TraceRecorderStopParams,
    TraceRecorderTargetsResult,
    TraceRecorderValidateParams,
    TraceRecorderValidateResult,
)

if TYPE_CHECKING:
    from recode_rpc_client.client import ReCodeClient


class TraceRecordingSession:
    """Local snapshot of one trace recording, with explicit refresh and stop actions."""

    def __init__(self, client: ReCodeClient, state: TraceRecorderStartResult) -> None:
        """Bind the snapshot to the client that owns the recorder session.

        Args:
            client: Active ReCode client.
            state: Validated recording status returned by `traceRecorder/start` or `status`.
        """
        self._client = client
        self._state = state

    @property
    def id(self) -> str:
        """Return the stable trace recording session ID."""
        return self._state.session_id

    @property
    def state(self) -> str:
        """Return the last observed local recording state."""
        return self._state.state

    @property
    def output_trace(self) -> str:
        """Return the output trace path from the local status snapshot."""
        return self._state.output_trace

    @property
    def elapsed_ms(self) -> int:
        """Return the elapsed milliseconds from the local status snapshot."""
        return self._state.elapsed_ms

    async def pull(self) -> TraceRecordingSession:
        """Refresh this recording session with one status request."""
        self._state = await self._client.rpc.trace_recorder.status(
            TraceRecorderStatusParams(sessionId=self.id)
        )
        return self

    async def stop(self) -> TraceRecordingSession:
        """Stop this recording and adopt its final status in one explicit command."""
        self._state = await self._client.rpc.trace_recorder.stop(
            TraceRecorderStopParams(sessionId=self.id)
        )
        return self


class TraceRecorderClient:
    """Starts, observes, and stops recordings through typed one-request commands."""

    def __init__(self, client: ReCodeClient) -> None:
        """Retain the owning client's trace-recorder RPC facade."""
        self._client = client

    async def providers(self, params: TraceRecorderProvidersParams) -> TraceRecorderProvidersResult:
        """List installed trace providers using the supplied bounded filter."""
        return await self._client.rpc.trace_recorder.providers(params)

    async def targets(self) -> TraceRecorderTargetsResult:
        """List available trace-recording targets."""
        return await self._client.rpc.trace_recorder.targets()

    async def processes(self) -> TraceRecorderProcessesResult:
        """List processes that the recorder can attach to."""
        return await self._client.rpc.trace_recorder.processes()

    async def validate(self, params: TraceRecorderValidateParams) -> TraceRecorderValidateResult:
        """Validate a recording request without starting the recorder."""
        return await self._client.rpc.trace_recorder.validate(params)

    async def start(self, params: TraceRecorderStartParams) -> TraceRecordingSession:
        """Start one trace recording and return its local session handle."""
        state = await self._client.rpc.trace_recorder.start(params)
        return TraceRecordingSession(self._client, state)

    async def status(self, *, session_id: str | None = None) -> TraceRecordingSession:
        """Read the active or selected recording into a local session handle.

        Args:
            session_id: Optional explicit recording identity; omit to read the active session.
        """
        state = await self._client.rpc.trace_recorder.status(
            TraceRecorderStatusParams(sessionId=session_id)
        )
        return TraceRecordingSession(self._client, state)


class TraceAnalysisClient:
    """Provides typed trace analysis and task commands without hiding their RPC boundaries."""

    def __init__(self, client: ReCodeClient) -> None:
        """Retain the client whose trace-analysis methods perform each command."""
        self._client = client

    async def collect(self, params: TraceAnalysisCollectParams) -> TraceAnalysisCollectResult:
        """Collect a bounded set of trace-derived analysis results."""
        return await self._client.rpc.trace_analysis.collect(params)

    async def execute_plan(
        self, params: TraceAnalysisExecutePlanParams
    ) -> TraceAnalysisCollectResult:
        """Execute one explicit trace-analysis plan."""
        return await self._client.rpc.trace_analysis.execute_plan(params)

    async def task(self, params: TraceAnalysisTaskParams) -> TraceAnalysisCollectResult:
        """Read one typed trace-analysis task by its contract parameters."""
        return await self._client.rpc.trace_analysis.task(params)
