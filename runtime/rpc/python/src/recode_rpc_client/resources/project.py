"""Project and workspace snapshots bound to the typed RPC client."""

from __future__ import annotations

from pathlib import Path, PurePosixPath, PureWindowsPath
from typing import TYPE_CHECKING

from recode_rpc_client.models._generated import (
    ProjectCreateParams,
    WorkspaceInitializeParamsProject,
    WorkspaceLoadParams,
    WorkspaceLoadResult,
    WorkspaceLoadResultFunctionsItem,
    WorkspaceLoadResultImage,
    WorkspaceLoadResultProject,
)

if TYPE_CHECKING:
    from recode_rpc_client.client import ReCodeClient


class ProjectSnapshot:
    """Read-only local snapshot of the currently open project and its state."""

    def __init__(self, client: ReCodeClient, state: WorkspaceLoadResultProject) -> None:
        """Bind the local snapshot to its owning client.

        Args:
            client: Client used by explicit refresh and lifecycle commands.
            state: Validated backend project-status DTO.
        """
        self._client = client
        self._state = state

    @property
    def state(self) -> str:
        """Return `open` or `closed` from the locally cached status."""
        return self._state.state

    @property
    def analysis_status(self) -> str | None:
        """Return the analysis state from the local status snapshot."""
        return self._state.analysis_status

    @property
    def descriptor(self) -> WorkspaceInitializeParamsProject | None:
        """Return the immutable project descriptor from the cached snapshot."""
        return self._state.project

    def path(self, relative_path: str) -> Path:
        """Resolve a project-relative path safely under the open project root.

        This performs no RPC. It accepts forward-slash paths such as
        `recode/functions/fixture_entry.cpp` and rejects absolute paths, parent traversal, and
        existing symlinks that escape the project directory.

        Args:
            relative_path: Non-empty path relative to the project's root directory.
        Returns:
            Native platform `Path`, whether or not the target file currently exists.
        Raises:
            ValueError: The path is absolute, empty, traverses above the project, or the project
                is closed.
        """
        descriptor = self.descriptor
        if self.state != "open" or descriptor is None:
            raise ValueError("Project paths require an open project")
        if not relative_path or "\\" in relative_path:
            raise ValueError("Pass a non-empty project-relative path using forward slashes")
        posix_path = PurePosixPath(relative_path)
        windows_path = PureWindowsPath(relative_path)
        if posix_path.is_absolute() or windows_path.is_absolute() or windows_path.drive:
            raise ValueError("Project paths must be relative")
        if ".." in posix_path.parts:
            raise ValueError("Project paths cannot traverse outside the project root")

        root = Path(descriptor.root_path).resolve(strict=True)
        candidate = (root / Path(*posix_path.parts)).resolve(strict=False)
        try:
            candidate.relative_to(root)
        except ValueError as error:
            raise ValueError("Project path resolves outside the project root") from error
        return candidate

    async def pull(self) -> ProjectSnapshot:
        """Refresh the project status with one explicit `project/status` call.

        Returns:
            This handle, updated with the newly validated snapshot.
        """
        self._state = await self._client.rpc.project.status()
        return self


class ProjectClient:
    """Client-bound project lifecycle and workspace metadata operations."""

    def __init__(self, client: ReCodeClient) -> None:
        """Retain the client that owns the RPC transport.

        Args:
            client: Active ReCode client.
        """
        self._client = client

    async def status(self) -> ProjectSnapshot:
        """Read the active project state and return an immutable local snapshot."""
        return ProjectSnapshot(self._client, await self._client.rpc.project.status())

    async def open(self, descriptor: WorkspaceInitializeParamsProject) -> ProjectSnapshot:
        """Open one project descriptor through a single typed `project/create` request.

        Args:
            descriptor: Project identity and source paths accepted by the backend contract.
        Returns:
            Snapshot of the opened project.
        """
        result = await self._client.rpc.project.create(ProjectCreateParams(project=descriptor))
        return ProjectSnapshot(self._client, result)

    async def close(self) -> ProjectSnapshot:
        """Close the active project and return the resulting local snapshot."""
        return ProjectSnapshot(self._client, await self._client.rpc.project.close())

    async def load_workspace(
        self, *, function_offset: int = 0, function_limit: int = 0
    ) -> Workspace:
        """Load one bounded workspace snapshot with an explicit function page.

        Args:
            function_offset: Zero-based function page offset.
        function_limit: Requested function count from 0 through 4,096; zero requests metadata only.
        Returns:
            A local workspace snapshot whose function list does not auto-page.
        """
        state = await self._client.rpc.workspace.load(
            WorkspaceLoadParams(functionOffset=function_offset, functionLimit=function_limit)
        )
        return Workspace(self._client, state)


class Workspace:
    """One bounded workspace snapshot; properties do not issue implicit RPC calls."""

    def __init__(self, client: ReCodeClient, state: WorkspaceLoadResult) -> None:
        """Bind the workspace snapshot to explicit reload operations.

        Args:
            client: Owning client.
            state: One validated bounded `workspace/load` result.
        """
        self._client = client
        self._state = state

    @property
    def image(self) -> WorkspaceLoadResultImage:
        """Return the local immutable image descriptor."""
        return self._state.image

    @property
    def functions(self) -> tuple[WorkspaceLoadResultFunctionsItem, ...]:
        """Return only the function rows from this response's bounded page."""
        return tuple(self._state.functions)

    @property
    def function_count(self) -> int | None:
        """Return the backend's optional total count without fetching another page."""
        return self._state.function_count
