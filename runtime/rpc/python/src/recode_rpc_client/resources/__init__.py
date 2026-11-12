"""High-level local resources and client-bound domain handles."""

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
    "Bookmark",
    "BookmarkCollection",
    "DataType",
    "DebugCollection",
    "DebugSession",
    "Function",
    "FunctionCollection",
    "ProjectClient",
    "ProjectSnapshot",
    "PushResult",
    "SourceCollection",
    "SourceFile",
    "TaskQueueClient",
    "StructureMethodsResult",
    "TraceAnalysisClient",
    "TraceRecorderClient",
    "TraceRecordingSession",
    "TypeCollection",
    "Workspace",
]
