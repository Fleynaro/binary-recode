"""Explicit task-queue status and action facade."""

from __future__ import annotations

from typing import TYPE_CHECKING

from recode_rpc_client.models._generated import (
    TaskQueueEnqueueFunctionsParams,
    TaskQueueEnqueueFunctionsResult,
    TaskQueueStartDecompileAllResult,
    TaskQueueStatusResult,
)

if TYPE_CHECKING:
    from recode_rpc_client.client import ReCodeClient


class TaskQueueClient:
    """Reads task-queue status and exposes explicit background-work commands."""

    def __init__(self, client: ReCodeClient) -> None:
        """Retain the owner of the task-queue RPC methods."""
        self._client = client

    async def status(self) -> TaskQueueStatusResult:
        """Read the bounded current task-queue status snapshot."""
        return await self._client.rpc.task_queue.status()

    async def enqueue_functions(
        self, params: TaskQueueEnqueueFunctionsParams
    ) -> TaskQueueEnqueueFunctionsResult:
        """Enqueue the exact requested function IDs as an explicit async task."""
        return await self._client.rpc.task_queue.enqueue_functions(params)

    async def start_decompile_all(self) -> TaskQueueStartDecompileAllResult:
        """Start or observe the backend's bounded decompile-all job."""
        return await self._client.rpc.task_queue.start_decompile_all()
