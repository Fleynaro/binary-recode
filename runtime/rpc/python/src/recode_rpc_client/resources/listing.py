"""Client-bound listing bookmarks with local edits and one-request synchronization."""

from __future__ import annotations

from typing import TYPE_CHECKING, Literal

from recode_rpc_client.errors import UnsavedChangesError
from recode_rpc_client.models._generated import (
    ListingBookmarkCreateParams,
    ListingBookmarkDeleteParams,
    ListingBookmarkDeleteResult,
    ListingBookmarkGetParams,
    ListingBookmarkUpdateParams,
    ListingRangeResultEntriesItemVariant1Bookmark,
)

if TYPE_CHECKING:
    from recode_rpc_client.client import ReCodeClient


class Bookmark:
    """Local bookmark snapshot whose color/comment edits stay staged until `push()`.

    Args:
        client: Client that owns the listing RPC facade.
        state: Current server bookmark or the one-request creation draft.
    """

    def __init__(
        self,
        client: ReCodeClient,
        state: ListingRangeResultEntriesItemVariant1Bookmark | ListingBookmarkCreateParams,
    ) -> None:
        self._client = client
        self._state = state
        self._new = isinstance(state, ListingBookmarkCreateParams)
        self._baseline = state.model_dump(by_alias=True, exclude_unset=True)

    @property
    def id(self) -> str | None:
        """Return the server bookmark ID, or None until a new draft is pushed."""
        return None if isinstance(self._state, ListingBookmarkCreateParams) else self._state.id

    @property
    def address(self) -> str:
        """Return the stable hexadecimal address from the local snapshot."""
        return self._state.address

    @property
    def comment(self) -> str:
        """Return the locally staged comment."""
        return self._state.comment

    @comment.setter
    def comment(self, value: str) -> None:
        """Stage a comment edit without making a network request."""
        self._state = self._state.model_copy(update={"comment": value})

    @property
    def color(self) -> Literal["blue", "green", "yellow", "red", "purple"]:
        """Return the locally staged display color."""
        return self._state.color

    @color.setter
    def color(self, value: Literal["blue", "green", "yellow", "red", "purple"]) -> None:
        """Stage a color edit without making a network request."""
        self._state = self._state.model_copy(update={"color": value})

    @property
    def is_dirty(self) -> bool:
        """Return whether this draft differs from the last server snapshot."""
        return (
            self._new or self._state.model_dump(by_alias=True, exclude_unset=True) != self._baseline
        )

    async def pull(self, *, discard: bool = False) -> Bookmark:
        """Refresh a saved bookmark, refusing to discard staged edits by default.

        Args:
            discard: Explicitly permit replacing local edits with backend state.
        Raises:
            UnsavedChangesError: Local edits exist and discard was not explicitly requested.
            ValueError: This new bookmark draft has not been pushed yet.
        """
        if self.is_dirty and not discard:
            raise UnsavedChangesError(
                "This bookmark has staged edits; pass discard=True to replace them"
            )
        if self.id is None:
            raise ValueError("A new bookmark draft cannot be pulled before it is created")
        self._adopt(
            await self._client.rpc.listing.bookmark_get(
                ListingBookmarkGetParams(bookmarkId=self.id)
            )
        )
        return self

    async def push(self) -> Bookmark:
        """Create or update this bookmark in exactly one RPC request."""
        if not self.is_dirty:
            return self
        if self._new:
            assert isinstance(self._state, ListingBookmarkCreateParams)
            canonical = await self._client.rpc.listing.bookmark_create(self._state)
        else:
            assert isinstance(self._state, ListingRangeResultEntriesItemVariant1Bookmark)
            canonical = await self._client.rpc.listing.bookmark_update(
                ListingBookmarkUpdateParams(
                    bookmarkId=self._state.id,
                    color=self._state.color,
                    comment=self._state.comment,
                )
            )
        self._adopt(canonical)
        return self

    async def delete(self) -> ListingBookmarkDeleteResult:
        """Delete this saved bookmark with one explicit request.

        Raises:
            ValueError: This new bookmark draft has not been pushed yet.
        """
        if self.id is None:
            raise ValueError("A new bookmark draft cannot be deleted before it is created")
        return await self._client.rpc.listing.bookmark_delete(
            ListingBookmarkDeleteParams(bookmarkId=self.id)
        )

    def _adopt(self, state: ListingRangeResultEntriesItemVariant1Bookmark) -> None:
        """Replace local state and baseline with a canonical backend bookmark."""
        self._state = state
        self._new = False
        self._baseline = state.model_dump(by_alias=True, exclude_unset=True)


class BookmarkCollection:
    """Creates bookmark drafts and loads saved bookmark resources."""

    def __init__(self, client: ReCodeClient) -> None:
        """Bind the collection to the caller's active RPC client."""
        self._client = client

    def new(
        self,
        *,
        address: str,
        entry_id: str,
        comment: str = "",
        color: Literal["blue", "green", "yellow", "red", "purple"] = "yellow",
    ) -> Bookmark:
        """Create a local user-bookmark draft without sending a request.

        Args:
            address: Hexadecimal address accepted by the listing bookmark API.
            entry_id: Stable listing entry identity associated with the bookmark.
            comment: Initial user comment.
            color: Initial display color.
        """
        return Bookmark(
            self._client,
            ListingBookmarkCreateParams(
                address=address, entryId=entry_id, comment=comment, color=color
            ),
        )

    async def get(self, bookmark_id: str) -> Bookmark:
        """Load one bookmark descriptor by stable ID.

        Args:
            bookmark_id: Stable bookmark identity from a listing or bookmark page.
        """
        state = await self._client.rpc.listing.bookmark_get(
            ListingBookmarkGetParams(bookmarkId=bookmark_id)
        )
        return Bookmark(self._client, state)
