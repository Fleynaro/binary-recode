"""Client-bound data type handles and the collection facade used by ReCode scripts.

A handle keeps its last server snapshot and local draft separate; reads and edits are local, while
`pull()` and `push()` delegate to the generated typed RPC layer and preserve optimistic revisions.
"""

from __future__ import annotations

from dataclasses import dataclass
from typing import TYPE_CHECKING, Literal
from uuid import uuid4

from pydantic import BaseModel, ConfigDict, Field

from recode_rpc_client.errors import (
    EntityNotFoundError,
    RevisionConflictError,
    RpcError,
    UnsavedChangesError,
)

if TYPE_CHECKING:
    from recode_rpc_client.client import ReCodeClient

from recode_rpc_client.models._generated import (
    SourceCollectStructureMethodsParams,
    SourceEntityLocationSetParams,
    TypeCreateParams,
    TypeCreateResult,
    TypeGetParams,
    TypeGetResult,
    TypeGetResultFieldsItem,
    TypesGetParams,
    TypesGetResultItemSourceFile,
    TypeUpdateParams,
)
from recode_rpc_client.resources._search import find_exact_search_results


@dataclass(frozen=True, slots=True)
class PushResult:
    """Summarizes whether one resource push sent a mutation request.

    Attributes:
        changed: True when one create/update RPC was sent; False for a clean no-op push.
        revision: Current server revision after a successful push, when available.
    """

    changed: bool
    revision: int | None


class StructureMethodsResult(BaseModel):
    """Validated summary returned after grouping methods for one structure."""

    model_config = ConfigDict(frozen=True, populate_by_name=True, extra="ignore")

    entity_id: str = Field(alias="entityId")
    source_version: int = Field(alias="sourceVersion")
    changed_files: list[str] = Field(alias="changedFiles")
    removed_files: list[str] = Field(alias="removedFiles")
    invalidated_files: list[str] = Field(alias="invalidatedFiles")
    function_count: int = Field(alias="functionCount")
    candidate_function_count: int = Field(alias="candidateFunctionCount")
    skipped_function_count: int = Field(alias="skippedFunctionCount")
    index_coverage: Literal["complete", "partial", "unknown"] = Field(alias="indexCoverage")


class DataType:
    """Editable local view of one data type, synchronized through `type/create` or `type/update`.

    Args:
        client: Owning client whose typed RPC facade performs synchronization.
        state: Server descriptor or unsaved creation draft held as the local working state.
        is_new: True until the first `push()` creates the descriptor on the backend.
    """

    def __init__(
        self,
        client: ReCodeClient,
        state: TypeGetResult | TypeCreateParams,
        *,
        is_new: bool,
        relative_path: str | None = None,
    ) -> None:
        self._client = client
        self._state = state
        self._is_new = is_new
        self._relative_path = relative_path
        self._baseline = state.model_dump(by_alias=True, exclude_unset=True)

    @property
    def id(self) -> str | None:
        """Return the stable type ID, or None before an unsaved type is created."""
        return self._state.id if isinstance(self._state, TypeGetResult) else self._state.type_id

    @property
    def name(self) -> str:
        """Return the locally staged display name without issuing an RPC."""
        return self._state.name

    @name.setter
    def name(self, value: str) -> None:
        """Stage a type rename locally; the new value reaches the backend only after `push()`."""
        self._state = self._state.model_copy(update={"name": value})

    @property
    def kind(self) -> str:
        """Return the type kind from the local snapshot or unsaved draft."""
        return self._state.kind

    @property
    def size(self) -> int | None:
        """Return the declared type size when the local state has one."""
        return self._state.size

    @property
    def alignment(self) -> int | None:
        """Return the declared type alignment when the local state has one."""
        return self._state.alignment

    @property
    def fields(self) -> tuple[TypeGetResultFieldsItem, ...]:
        """Return an immutable view of fields currently staged on this handle."""
        return tuple(self._state.fields or ())

    @property
    def revision(self) -> int | None:
        """Return the last server revision, or None for a type not pushed yet."""
        return self._state.revision if isinstance(self._state, TypeGetResult) else None

    @property
    def is_dirty(self) -> bool:
        """Return whether the local descriptor differs from its last server baseline."""
        return (
            self._is_new
            or self._state.model_dump(by_alias=True, exclude_unset=True) != self._baseline
        )

    def add_field(self, *, name: str, data_type: DataType, offset: int) -> None:
        """Append one locally staged member using a loaded type as its canonical field type.

        Args:
            name: Unique member name in this structure.
            data_type: Existing positive-size type used by value for the member.
            offset: Byte offset of the member in the structure.
        Raises:
            ValueError: If the referenced type has no positive known size or is unsaved.
        """
        if data_type.id is None or data_type.size is None or data_type.size <= 0:
            raise ValueError("Structure fields require a saved type with a known positive size")
        current = list(self._state.fields or ())
        current.append(
            TypeGetResultFieldsItem(
                id=str(uuid4()),
                name=name,
                typeId=data_type.id,
                typeName=data_type.name,
                offset=offset,
                length=data_type.size,
            )
        )
        self._state = self._state.model_copy(update={"fields": current})

    async def pull(self, *, discard: bool = False) -> None:
        """Replace local state with the latest descriptor from the backend.

        Args:
            discard: Explicitly permit replacing staged local edits when True.
        Raises:
            UnsavedChangesError: If local edits exist and discard is False.
            ValueError: If this handle has not been created on the backend yet.
        """
        if self.is_dirty and not discard:
            raise UnsavedChangesError(
                "This data type has local edits; pass discard=True to replace them"
            )
        if self.id is None:
            raise ValueError("An unsaved data type cannot be pulled")
        state = await self._client.rpc.type.get(TypeGetParams(typeId=self.id))
        self._replace(state)

    async def push(self) -> PushResult:
        """Send all staged edits in exactly one type mutation request.

        Returns:
            PushResult indicating whether a mutation was sent and its resulting revision.
        Raises:
            RevisionConflictError: If the server revision changed since this snapshot was loaded.
        """
        if not self.is_dirty and self._relative_path is None:
            return PushResult(changed=False, revision=self.revision)
        try:
            if self._is_new:
                draft = self._as_create_params()
                result: TypeCreateResult = await self._client.rpc.type.create(draft)
            else:
                assert isinstance(self._state, TypeGetResult)
                result = await self._client.rpc.type.update(
                    TypeUpdateParams(
                        typeId=self._state.id,
                        expectedRevision=self._state.revision,
                        name=self._state.name,
                        fields=list(self._state.fields),
                    )
                )
        except RpcError as error:
            if "revision" in error.message.lower() and "stale" in error.message.lower():
                raise RevisionConflictError(
                    error.code, error.message, error.data, error.trace_id, error.operation_id
                ) from error
            raise
        # A mutation response may omit the expanded descriptor. Do not turn one push into
        # a hidden follow-up GET; preserve the local draft and record the new identity/revision.
        if result.type is not None:
            self._replace(result.type)
        elif self._is_new:
            self._state = TypeGetResult.model_validate(
                {
                    **self._as_create_params().model_dump(by_alias=True, exclude_unset=True),
                    "id": result.entity_id,
                    "category": self._as_create_params().category or "",
                    "fields": self._as_create_params().fields or [],
                    "enumValues": self._as_create_params().enum_values or [],
                    "dependents": [],
                    "sourceFile": result.source_file,
                    "revision": result.revision,
                }
            )
            self._is_new = False
            self._baseline = self._state.model_dump(by_alias=True, exclude_unset=True)
        else:
            assert isinstance(self._state, TypeGetResult)
            self._state = self._state.model_copy(update={"revision": result.revision})
            self._baseline = self._state.model_dump(by_alias=True, exclude_unset=True)
        if self._relative_path is not None:
            await self._assign_initial_location()
        return PushResult(changed=True, revision=self.revision)

    async def group_methods(self, *, relative_path: str | None = None) -> StructureMethodsResult:
        """Collect methods that use this structure as their first parameter.

        The operation moves eligible declarations and the structure declaration into one generated
        header, with an adjacent implementation file when definitions are available.

        Args:
            relative_path: Optional header path relative to generated `recode/`, such as
                `classes/engine/Entity_/Entity_.h`. The backend selects its default when omitted.
        Returns:
            Typed counts, source changes, and coverage status from the grouping operation.
        Raises:
            ValueError: This handle is unsaved or does not describe a structure.
            RpcError: The backend rejects an unsafe destination or invalid grouping request.
        """
        if self.id is None or self.kind != "struct":
            raise ValueError("Only a saved structure can group its methods")
        response = await self._client.rpc.source.collect_structure_methods(
            SourceCollectStructureMethodsParams(typeId=self.id, relativePath=relative_path)
        )
        return StructureMethodsResult.model_validate(response)

    async def _assign_initial_location(self) -> None:
        """Assign a new type's declaration through the shared source-file membership API."""
        if not isinstance(self._state, TypeGetResult) or self._relative_path is None:
            raise ValueError("A generated source location requires a created data type")
        if (
            self._state.source_file is not None
            and self._state.source_file.relative_path == self._relative_path
        ):
            self._relative_path = None
            return
        result = await self._client.rpc.source.entity_location_set(
            SourceEntityLocationSetParams(
                entityKind="type",
                entityId=self._state.id,
                role="declaration",
                relativePath=self._relative_path,
            )
        )
        file_id = result.get("fileId")
        if not isinstance(file_id, str) or not file_id:
            raise ValueError(
                "The source location mutation did not return its generated file identity"
            )
        source_file = TypesGetResultItemSourceFile.model_validate(
            {"fileId": file_id, "relativePath": self._relative_path}
        )
        self._state = self._state.model_copy(update={"source_file": source_file})
        self._relative_path = None
        self._baseline = self._state.model_dump(by_alias=True, exclude_unset=True)

    def _as_create_params(self) -> TypeCreateParams:
        """Build the typed initial request without sending or mutating the local draft.

        Returns:
            Creation DTO containing the current staged name, layout, path, and members.
        """
        if not isinstance(self._state, TypeCreateParams):
            raise TypeError("Expected an unsaved type draft")
        return self._state

    def _replace(self, state: TypeGetResult) -> None:
        """Adopt a canonical server response as the new baseline and clear dirty state.

        Args:
            state: Authoritative backend descriptor returned by `type/get` or a mutation.
        """
        self._state = state
        self._is_new = False
        self._baseline = state.model_dump(by_alias=True, exclude_unset=True)


class TypeCollection:
    """Creates or loads data type resource handles through the client's typed RPC layer.

    Args:
        client: Client that owns this resource collection.
    """

    def __init__(self, client: ReCodeClient) -> None:
        self._client = client

    async def find_primitive(self, *, size: int, signed: bool | None = None) -> DataType:
        """Find and load one primitive type using bounded, indexed summary pages.

        Args:
            size: Exact primitive width in bytes.
            signed: Optional signedness filter; when omitted the first matching primitive is used.
        Returns:
            Editable local handle for the selected primitive type.
        Raises:
            LookupError: No primitive with the requested size and signedness exists.
        """
        offset = 0
        while True:
            page = await self._client.rpc.types.get(TypesGetParams(offset=offset, limit=64))
            for summary in page:
                if summary.kind != "primitive" or summary.size != size:
                    continue
                descriptor = await self._client.rpc.type.get(TypeGetParams(typeId=summary.id))
                if signed is None or descriptor.signed == signed:
                    return DataType(self._client, descriptor, is_new=False)
            if len(page) < 64:
                break
            offset += len(page)
        sign = "signed or unsigned" if signed is None else ("signed" if signed else "unsigned")
        raise LookupError(f"No {sign} primitive type with size {size} was found")

    async def get(self, type_id: str) -> DataType:
        """Load one complete descriptor and return an editable local handle.

        Args:
            type_id: Stable type identity accepted by the `type/get` RPC.
        Returns:
            DataType whose properties are local until explicitly synchronized.
        """
        state = await self._client.rpc.type.get(TypeGetParams(typeId=type_id))
        return DataType(self._client, state, is_new=False)

    async def find_one(
        self,
        name: str,
        *,
        namespace: str | None = None,
        kind: Literal["struct"] = "struct",
    ) -> DataType:
        """Find one exact structure name and load its editable descriptor.

        Args:
            name: Exact type name, such as `Entity_` or `engine::Entity_`.
            namespace: Optional namespace path used to qualify an unqualified name.
            kind: Data type category to search; currently intended for `struct` resources.
        Returns:
            Local type handle; properties are cached until `pull()` and edits are staged until
            `push()`.
        Raises:
            LookupError: No exact match exists, search coverage is incomplete, or the name is
                ambiguous without a namespace.
        """
        if namespace is not None and "::" in name:
            raise ValueError("Pass either a qualified type name or a namespace, not both")
        query = f"{namespace}::{name}" if namespace else name
        results = await find_exact_search_results(
            self._client,
            query=query,
            entity_kind="types",
            category_filter=kind,
        )
        if not results:
            raise EntityNotFoundError(f"No {kind} type exactly named {query!r} was found")
        if len(results) > 1:
            choices = ", ".join(sorted(result.name for result in results[:5]))
            raise LookupError(f"Type name {query!r} is ambiguous: {choices}")
        return await self.get(results[0].id)

    def new_struct(
        self,
        *,
        name: str,
        size: int,
        alignment: int,
        relative_path: str,
    ) -> DataType:
        """Create an unsaved structure draft; no RPC is sent until `push()`.

        Args:
            name: C++ type name to create.
            size: Declared structure size in bytes.
            alignment: Declared byte alignment.
            relative_path: Project-relative generated header destination.
        Returns:
            New local DataType handle that can collect member drafts before one push.
        """
        state = TypeCreateParams(
            name=name,
            kind="struct",
            size=size,
            alignment=alignment,
            fields=[],
        )
        return DataType(self._client, state, is_new=True, relative_path=relative_path)
