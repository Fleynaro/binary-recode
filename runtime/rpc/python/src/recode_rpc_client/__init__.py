"""Public entry points for the asynchronous ReCode HTTP JSON-RPC client.

The package keeps transport details private while exporting the client, typed error hierarchy,
and domain-resource types that scripts use directly.
"""

from recode_rpc_client.client import ReCodeClient
from recode_rpc_client.discovery import InstanceManifest, discover_instance
from recode_rpc_client.errors import (
    AmbiguousInstanceError,
    AuthenticationError,
    DiscoveryError,
    EntityNotFoundError,
    EventGapError,
    ReCodeClientError,
    RequestTimeoutError,
    RevisionConflictError,
    RpcError,
    RpcProtocolError,
    TransportError,
    UnsavedChangesError,
)
from recode_rpc_client.events import NotificationEvent, NotificationSubscription
from recode_rpc_client.resources.debug import DebugCollection, DebugSession
from recode_rpc_client.resources.functions import Function, FunctionCollection
from recode_rpc_client.resources.listing import Bookmark, BookmarkCollection
from recode_rpc_client.resources.project import ProjectClient, ProjectSnapshot, Workspace
from recode_rpc_client.resources.source import SourceCollection, SourceFile
from recode_rpc_client.resources.tasks import TaskQueueClient
from recode_rpc_client.resources.trace import (
    TraceAnalysisClient,
    TraceRecorderClient,
    TraceRecordingSession,
)
from recode_rpc_client.resources.types import (
    DataType,
    PushResult,
    StructureMethodsResult,
    TypeCollection,
)

__all__ = [
    "AmbiguousInstanceError",
    "Bookmark",
    "BookmarkCollection",
    "AuthenticationError",
    "DataType",
    "DiscoveryError",
    "EntityNotFoundError",
    "DebugCollection",
    "DebugSession",
    "EventGapError",
    "Function",
    "FunctionCollection",
    "InstanceManifest",
    "NotificationEvent",
    "NotificationSubscription",
    "ReCodeClient",
    "SourceCollection",
    "SourceFile",
    "TaskQueueClient",
    "StructureMethodsResult",
    "TraceAnalysisClient",
    "TraceRecorderClient",
    "TraceRecordingSession",
    "ProjectClient",
    "ProjectSnapshot",
    "PushResult",
    "ReCodeClientError",
    "RequestTimeoutError",
    "RevisionConflictError",
    "RpcError",
    "RpcProtocolError",
    "TransportError",
    "TypeCollection",
    "Workspace",
    "UnsavedChangesError",
    "discover_instance",
]
