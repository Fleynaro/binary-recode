"""Function metadata snapshots with staged prototype updates."""

from __future__ import annotations

import asyncio
from collections.abc import AsyncIterator
from typing import TYPE_CHECKING, Literal

from recode_rpc_client.errors import EntityNotFoundError, UnsavedChangesError
from recode_rpc_client.models._generated import (
    CfgGetParams,
    CfgGetResult,
    DecompilerGetParams,
    DecompilerGetResult,
    FunctionGetParams,
    FunctionGetResult,
    FunctionGetResultPrototype,
    FunctionGetResultSourceFiles,
    FunctionPrototypeSetParams,
    FunctionPrototypeSetResult,
    HighPcodeGetParams,
    HighPcodeGetResult,
    InstructionsGetParams,
    InstructionsGetResultInstructionsItem,
)
from recode_rpc_client.resources._search import find_exact_search_results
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

    @property
    def source_files(self) -> FunctionGetResultSourceFiles | None:
        """Return the locally cached generated declaration and definition paths."""
        return self._state.source_files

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

    async def decompile(
        self,
        *,
        wait: bool = True,
        timeout_seconds: float = 120.0,
        poll_interval_seconds: float = 0.25,
    ) -> DecompilerGetResult:
        """Request this function's C source, optionally waiting for its queued work to finish.

        Args:
            wait: When true, poll the exact function until its durable decompilation task publishes
                an artifact; when false, return the initial ready-or-queued response immediately.
            timeout_seconds: Maximum time to wait for the artifact when `wait` is true.
            poll_interval_seconds: Delay between bounded status reads while waiting.
        Returns:
            The generated C source document. With `wait=False`, `status == "queued"` means that
            source is not ready yet.
        Raises:
            ValueError: A timeout or polling interval is not positive.
            TimeoutError: The queue did not publish the artifact before the deadline.
        """
        if timeout_seconds <= 0 or poll_interval_seconds <= 0:
            raise ValueError("timeout_seconds and poll_interval_seconds must be positive")

        deadline = asyncio.get_running_loop().time() + timeout_seconds
        document = await self._client.rpc.decompiler.get(DecompilerGetParams(functionId=self.id))
        while wait and document.status == "queued":
            remaining = deadline - asyncio.get_running_loop().time()
            if remaining <= 0:
                raise TimeoutError(f"Timed out waiting for function {self.name!r} to decompile")
            await asyncio.sleep(min(poll_interval_seconds, remaining))
            document = await self._client.rpc.decompiler.get(
                DecompilerGetParams(functionId=self.id)
            )
        return document

    async def cfg(self) -> CfgGetResult:
        """Load this function's control-flow graph.

        Returns:
            Typed CFG containing basic blocks and decoded control-flow edges.
        """
        return await self._client.rpc.cfg.get(CfgGetParams(functionId=self.id))

    async def high_pcode(
        self, *, mode: Literal["full", "simplified"] = "full"
    ) -> HighPcodeGetResult:
        """Load this function's High P-Code graph.

        Args:
            mode: `full` preserves the graph as projected by the decompiler; `simplified`
                requests the backend's conservative copy-chain simplification.
        Returns:
            Typed High P-Code operations, SSA values, instruction mappings, and rendered text.
        """
        return await self._client.rpc.high_pcode.get(
            HighPcodeGetParams(functionId=self.id, mode=mode)
        )

    async def iter_instructions(
        self, *, page_size: int = 512
    ) -> AsyncIterator[InstructionsGetResultInstructionsItem]:
        """Yield this function's original instructions and their Low P-Code, page by page.

        The iterator keeps each RPC response bounded and does not accumulate a whole function
        in memory. Instructions without a stored P-Code expansion return `pcode=None`.

        Args:
            page_size: Maximum instructions per RPC page; the runtime accepts 1 through 512.
        Yields:
            Typed original instruction records, including decoded bytes, mnemonic, operands,
            CFG block ownership, and optional P-Code operations.
        Raises:
            ValueError: `page_size` is outside the runtime's supported range.
            RuntimeError: The backend reports another page but returns no instruction to advance.
        """
        if not 1 <= page_size <= 512:
            raise ValueError("page_size must be between 1 and 512")

        start = int(self.entry, 0)
        end = int(self._state.end, 0)
        while start < end:
            page = await self._client.rpc.instructions.get(
                InstructionsGetParams(
                    imageId=self._state.image_id,
                    startAddress=str(start),
                    endAddress=str(end),
                    maxInstructions=page_size,
                )
            )
            for instruction in page.instructions:
                yield instruction
            if not page.has_more_after:
                return
            if not page.instructions:
                raise RuntimeError("The runtime returned an empty instruction page with more data")
            last = page.instructions[-1]
            encoded_bytes = "".join(last.bytes.removeprefix("0x").split())
            next_start = int(last.address, 0) + len(encoded_bytes) // 2
            if next_start <= start:
                raise RuntimeError("The runtime returned an instruction page that did not advance")
            start = next_start

    async def wait_for_source(
        self, *, timeout_seconds: float = 120.0, poll_interval_seconds: float = 0.25
    ) -> str:
        """Wait for the generated C++ definition path to appear in function metadata.

        Args:
            timeout_seconds: Maximum time to wait for background source publication.
            poll_interval_seconds: Delay between indexed `function/get` refreshes.
        Returns:
            The generated-source-relative definition path, for example
            `functions/fixture_entry/fixture_entry.cpp`.
        Raises:
            ValueError: A timeout or polling interval is not positive.
            TimeoutError: The source file was not published before the deadline.
        """
        if timeout_seconds <= 0 or poll_interval_seconds <= 0:
            raise ValueError("timeout_seconds and poll_interval_seconds must be positive")
        deadline = asyncio.get_running_loop().time() + timeout_seconds
        while True:
            await self.pull()
            if self._state.source_files is not None:
                return self._state.source_files.definition_path
            remaining = deadline - asyncio.get_running_loop().time()
            if remaining <= 0:
                raise TimeoutError(f"Timed out waiting for generated source for {self.name!r}")
            await asyncio.sleep(min(poll_interval_seconds, remaining))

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

    async def find_one(self, name: str, *, namespace: str | None = None) -> Function:
        """Find one local function by its exact name, then load its full metadata.

        Args:
            name: Exact function name, such as `fixture_entry` or `engine::Entity_::update`.
            namespace: Optional namespace path used to qualify an unqualified `name`.
        Returns:
            Client-bound function object whose edits remain local until explicitly pushed.
        Raises:
            LookupError: No exact match exists, search coverage is incomplete, or the name is
                ambiguous without a namespace.
        """
        if namespace is not None and "::" in name:
            raise ValueError("Pass either a qualified function name or a namespace, not both")
        query = f"{namespace}::{name}" if namespace else name
        results = await find_exact_search_results(
            self._client,
            query=query,
            entity_kind="functions",
            category_filter="internal",
        )
        if not results:
            raise EntityNotFoundError(f"No internal function exactly named {query!r} was found")
        if len(results) > 1:
            choices = ", ".join(sorted(result.name for result in results[:5]))
            raise LookupError(f"Function name {query!r} is ambiguous: {choices}")
        return await self.get(results[0].id)
