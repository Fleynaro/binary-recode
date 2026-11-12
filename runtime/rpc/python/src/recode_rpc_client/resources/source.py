"""Typed local snapshots of generated source files."""

from __future__ import annotations

from typing import TYPE_CHECKING

from recode_rpc_client.models._generated import (
    SourceFileGetParams,
    SourceFileGetResult,
    WorkspaceInitializeResultFilesItemMembersItem,
)

if TYPE_CHECKING:
    from recode_rpc_client.client import ReCodeClient


class SourceFile:
    """Read-only local view of one generated source file and its indexed members."""

    def __init__(self, client: ReCodeClient, state: SourceFileGetResult) -> None:
        """Bind the source-file snapshot to its explicit refresh operation.

        Args:
            client: Active client that owns the source RPC facade.
            state: Validated generated-file descriptor.
        """
        self._client = client
        self._state = state

    @property
    def id(self) -> str:
        """Return the stable generated-file identity."""
        return self._state.file_id

    @property
    def path(self) -> str:
        """Return the project-relative source path."""
        return self._state.relative_path

    @property
    def absolute_path(self) -> str:
        """Return the generated file's current absolute path."""
        return self._state.absolute_path

    @property
    def revision(self) -> int:
        """Return the last observed source-file layout revision."""
        return self._state.revision

    @property
    def members(self) -> tuple[WorkspaceInitializeResultFilesItemMembersItem, ...]:
        """Return the immutable, locally cached member list for this source file."""
        return tuple(self._state.members)

    async def pull(self) -> SourceFile:
        """Refresh this file using one indexed `source/file/get` lookup."""
        self._state = await self._client.rpc.source.file_get(SourceFileGetParams(fileId=self.id))
        return self


class SourceCollection:
    """Loads bounded generated-source descriptors into local snapshots."""

    def __init__(self, client: ReCodeClient) -> None:
        """Bind the collection to the client's source facade.

        Args:
            client: Active ReCode HTTP RPC client.
        """
        self._client = client

    async def get(
        self, *, file_id: str | None = None, relative_path: str | None = None
    ) -> SourceFile:
        """Read one source file by stable ID or project-relative path.

        Args:
            file_id: Stable source-file identity, when known.
            relative_path: Project-relative path, when the ID is not known.
        Raises:
            ValueError: Neither selector was supplied.
        """
        if file_id is None and relative_path is None:
            raise ValueError("Pass file_id or relative_path to select a source file")
        state = await self._client.rpc.source.file_get(
            SourceFileGetParams(fileId=file_id, relativePath=relative_path)
        )
        return SourceFile(self._client, state)
