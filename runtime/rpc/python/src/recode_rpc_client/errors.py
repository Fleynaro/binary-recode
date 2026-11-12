"""Typed error boundaries for discovery, HTTP transport, JSON-RPC, and resource synchronization.

Failures remain distinguishable so callers can decide whether to reconnect, correct input, or
resolve a local-versus-server revision conflict without guessing from an HTTP exception string.
"""

from __future__ import annotations

type JsonValue = str | int | float | bool | None | list[JsonValue] | dict[str, JsonValue]


class ReCodeClientError(Exception):
    """Base class for failures raised by the public ReCode RPC client."""


class DiscoveryError(ReCodeClientError):
    """Raised when no valid ReCode HTTP instance can be discovered or selected."""


class AmbiguousInstanceError(DiscoveryError):
    """Raised when discovery finds multiple candidates and selection is not explicit."""


class AuthenticationError(ReCodeClientError):
    """Raised when the selected backend rejects its bearer credential."""


class TransportError(ReCodeClientError):
    """Raised when an HTTP request cannot be completed or has an invalid HTTP response."""


class RpcProtocolError(ReCodeClientError):
    """Raised when a response violates the JSON-RPC envelope or request-ID contract."""


class RequestTimeoutError(TransportError):
    """Raised when a bounded HTTP request times out; mutation outcome may be uncertain."""


class RpcError(ReCodeClientError):
    """Preserves one JSON-RPC server error and its optional correlation metadata.

    Args:
        code: Numeric JSON-RPC or domain error code returned by the backend.
        message: Human-readable backend error message.
        data: Optional structured error details returned in `error.data`.
        trace_id: Optional backend trace identifier for diagnostics.
        operation_id: Optional logical operation identifier for diagnostics.
    """

    def __init__(
        self,
        code: int,
        message: str,
        data: JsonValue = None,
        trace_id: str | None = None,
        operation_id: str | None = None,
    ) -> None:
        super().__init__(message)
        self.code = code
        self.message = message
        self.data = data
        self.trace_id = trace_id
        self.operation_id = operation_id


class RevisionConflictError(RpcError):
    """Raised when a resource push uses a server revision that is no longer current."""


class UnsavedChangesError(ReCodeClientError):
    """Raised when a pull would discard local edits without explicit consent."""


class EntityNotFoundError(ReCodeClientError, LookupError):
    """Raised when an exact function or data-type lookup has no matching entity."""


class EventGapError(ReCodeClientError):
    """Raised when bounded event retention no longer contains the subscriber cursor."""
