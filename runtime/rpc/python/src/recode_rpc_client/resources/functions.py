"""Function metadata snapshots with staged prototype updates."""

from __future__ import annotations

from typing import TYPE_CHECKING

from recode_rpc_client.errors import UnsavedChangesError
from recode_rpc_client.models._generated import (
    FunctionGetParams,
    FunctionGetResult,
    FunctionGetResultPrototype,
    FunctionPrototypeSetParams,
    FunctionPrototypeSetResult,
)
from recode_rpc_client.resources.types import PushResult

if TYPE_CHECKING:
    from recode_rpc_client.client import ReCodeClient


class Function:
    """Locally cached function metadata with an optional staged prototype replacement."""

    def __init__(self, client: ReCodeClient, state: FunctionGetResult) -> None:
        """Create one client-bound function snapshot.

        Args:
            client: Owning client whose typed RPC facade performs refresh and mutation.
            state: Validated descriptor from `function/get`.
        """
        self._client = client
        self._state = state
        self._baseline = self._prototype_copy()

    @property
    def id(self) -> str:
        """Return the stable function identity from the local descriptor."""
        return self._state.id

    @property
    def name(self) -> str:
        """Return the locally cached function display name."""
        return self._state.name

    @property
    def entry(self) -> str:
        """Return the decimal-string function entry address without integer conversion."""
        return self._state.entry

    @property
    def prototype(self) -> FunctionGetResultPrototype | None:
        """Return the immutable locally staged prototype DTO, if one is available."""
        return self._state.prototype

    @prototype.setter
    def prototype(self, value: FunctionGetResultPrototype) -> None:
        """Stage a complete prototype replacement locally; no request is sent until push().

        Args:
            value: Immutable typed prototype containing the complete desired ABI declaration.
        """
        self._state = self._state.model_copy(update={"prototype": value})

    @property
    def is_dirty(self) -> bool:
        """Return whether the staged prototype differs from the last loaded or pushed snapshot."""
        return self._prototype_copy() != self._baseline

    async def pull(self, *, discard: bool = False) -> Function:
        """Refresh this function, optionally discarding a staged local prototype.

        Args:
            discard: Set true to explicitly replace staged local edits with backend state.
        Returns:
            This handle with the latest backend metadata.
        Raises:
            UnsavedChangesError: Local edits exist and discard was not explicitly allowed.
        """
        if self.is_dirty and not discard:
            raise UnsavedChangesError(
                "This function has a staged prototype; pass discard=True to replace it"
            )
        self._adopt(await self._client.rpc.function.get(FunctionGetParams(functionId=self.id)))
        return self

    async def push(self) -> PushResult:
        """Send the staged prototype in one `function/prototype/set` request.

        Returns:
            PushResult indicating whether the mutation request was sent.
        """
        if not self.is_dirty:
            return PushResult(changed=False, revision=None)
        prototype = self._state.prototype
        if prototype is None:
            raise ValueError("The backend returned no editable prototype for this function")
        result: FunctionPrototypeSetResult = await self._client.rpc.function.prototype_set(
            FunctionPrototypeSetParams(functionId=self.id, prototype=prototype)
        )
        self._baseline = self._prototype_copy()
        return PushResult(changed=True, revision=result.source_version)

    def _prototype_copy(self) -> dict[str, object] | None:
        """Return a wire-keyed prototype snapshot used only for dirty tracking."""
        prototype = self._state.prototype
        return (
            None if prototype is None else prototype.model_dump(by_alias=True, exclude_unset=True)
        )

    def _adopt(self, state: FunctionGetResult) -> None:
        """Replace current data and baseline with one canonical server read."""
        self._state = state
        self._baseline = self._prototype_copy()


class FunctionCollection:
    """Loads bounded function details and returns client-bound local handles."""

    def __init__(self, client: ReCodeClient) -> None:
        """Retain the owning typed RPC client.

        Args:
            client: Client that owns the runtime connection.
        """
        self._client = client

    async def get(self, function_id: str) -> Function:
        """Load one function by stable ID and return its local editable handle.

        Args:
            function_id: Stable function identifier accepted by `function/get`.
        Returns:
            Function snapshot with local prototype staging.
        """
        state = await self._client.rpc.function.get(FunctionGetParams(functionId=function_id))
        return Function(self._client, state)
