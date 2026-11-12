"""Lifecycle owner and public entry point for one asynchronous ReCode RPC connection.

`ReCodeClient` owns the authenticated HTTP pool and will compose generated wire facades, discovery,
notifications, and domain resources without embedding a Python runtime in the C++ backend.
"""

from __future__ import annotations

import httpx

from recode_rpc_client._rpc import RpcFacade
from recode_rpc_client.discovery import discover_instance
from recode_rpc_client.events import NotificationClient
from recode_rpc_client.resources.debug import DebugCollection
from recode_rpc_client.resources.functions import FunctionCollection
from recode_rpc_client.resources.listing import BookmarkCollection
from recode_rpc_client.resources.project import ProjectClient
from recode_rpc_client.resources.source import SourceCollection
from recode_rpc_client.resources.tasks import TaskQueueClient
from recode_rpc_client.resources.trace import TraceAnalysisClient, TraceRecorderClient
from recode_rpc_client.resources.types import TypeCollection
from recode_rpc_client.transport import HttpJsonRpcTransport


class ReCodeClient:
    """Owns one asynchronous HTTP session and its higher-level ReCode API.

    Args:
        endpoint: Loopback HTTP listener base URL selected from discovery or supplied directly.
        token: Bearer token for the selected runtime instance.
        timeout_seconds: Bounded request timeout in seconds; mutations are never retried.
        http_transport: Optional HTTPX transport for isolated tests; production uses the default
            pool.
    """

    def __init__(
        self,
        endpoint: str,
        token: str,
        *,
        timeout_seconds: float = 3.0,
        http_transport: httpx.AsyncBaseTransport | None = None,
    ) -> None:
        self._transport = HttpJsonRpcTransport(
            endpoint,
            token,
            timeout_seconds=timeout_seconds,
            http_transport=http_transport,
        )
        self.rpc = RpcFacade(self._transport)
        self.notifications = NotificationClient(self.rpc.notifications)
        self.types = TypeCollection(self)
        self.project = ProjectClient(self)
        self.functions = FunctionCollection(self)
        self.debug = DebugCollection(self)
        self.bookmarks = BookmarkCollection(self)
        self.sources = SourceCollection(self)
        self.trace = TraceRecorderClient(self)
        self.trace_analysis = TraceAnalysisClient(self)
        self.tasks = TaskQueueClient(self)

    @classmethod
    async def discover(
        cls,
        *,
        instance_id: str | None = None,
        worktree: str | None = None,
        timeout_seconds: float = 3.0,
    ) -> ReCodeClient:
        """Discover one local instance, validate its health, and open an authenticated client.

        Args:
            instance_id: Exact discovery identity when multiple ReCode instances may be running.
            worktree: Optional checkout-path filter; ambiguous results raise
                `AmbiguousInstanceError`.
            timeout_seconds: Per-request HTTP timeout used by the resulting client.
        Returns:
            An open client connected to the selected runtime over HTTP JSON-RPC.
        """
        manifest = await discover_instance(instance_id=instance_id, worktree=worktree)
        return cls(manifest.endpoint, manifest.auth_token, timeout_seconds=timeout_seconds)

    async def close(self) -> None:
        """Close the client's HTTP connection pool.

        Returns:
            Nothing; completes when the owned transport releases its resources.
        """
        await self.notifications.close()
        await self._transport.close()

    async def __aenter__(self) -> ReCodeClient:
        """Return this client when entering its asynchronous context manager.

        Returns:
            The live client instance.
        """
        return self

    async def __aexit__(self, exc_type: object, exc: object, traceback: object) -> None:
        """Release the HTTP session when leaving the asynchronous context manager.

        Args:
            exc_type: Exception type raised inside the context, if any.
            exc: Exception raised inside the context, if any.
            traceback: Traceback for the exception raised inside the context, if any.
        """
        await self.close()
