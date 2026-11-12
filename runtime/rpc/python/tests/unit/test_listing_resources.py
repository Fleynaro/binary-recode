"""Unit tests for locally staged bookmark edits and one-request push semantics."""

from __future__ import annotations

import unittest
from types import SimpleNamespace
from typing import cast

from recode_rpc_client.client import ReCodeClient
from recode_rpc_client.models._generated import (
    ListingBookmarkCreateParams,
    ListingBookmarkDeleteParams,
    ListingBookmarkDeleteResult,
    ListingBookmarkGetParams,
    ListingBookmarkUpdateParams,
    ListingRangeResultEntriesItemVariant1Bookmark,
)
from recode_rpc_client.resources.listing import Bookmark


def saved_bookmark(*, comment: str = "Original") -> ListingRangeResultEntriesItemVariant1Bookmark:
    """Build a canonical immutable bookmark snapshot for local resource tests."""
    return ListingRangeResultEntriesItemVariant1Bookmark(
        address="0x401000",
        category="user",
        color="yellow",
        comment=comment,
        entryId="entry-1",
        id="bookmark-1",
    )


class FakeListingRpc:
    """Captures bookmark RPCs without a project or real HTTP connection."""

    def __init__(self) -> None:
        self.create_calls: list[ListingBookmarkCreateParams] = []
        self.update_calls: list[ListingBookmarkUpdateParams] = []
        self.delete_calls: list[ListingBookmarkDeleteParams] = []

    async def bookmark_create(
        self, params: ListingBookmarkCreateParams
    ) -> ListingRangeResultEntriesItemVariant1Bookmark:
        self.create_calls.append(params)
        return saved_bookmark(comment=params.comment)

    async def bookmark_get(
        self, params: ListingBookmarkGetParams
    ) -> ListingRangeResultEntriesItemVariant1Bookmark:
        return saved_bookmark()

    async def bookmark_update(
        self, params: ListingBookmarkUpdateParams
    ) -> ListingRangeResultEntriesItemVariant1Bookmark:
        self.update_calls.append(params)
        return saved_bookmark(comment=params.comment)

    async def bookmark_delete(
        self, params: ListingBookmarkDeleteParams
    ) -> ListingBookmarkDeleteResult:
        self.delete_calls.append(params)
        return ListingBookmarkDeleteResult(bookmarkId=params.bookmark_id)


class BookmarkResourceTests(unittest.IsolatedAsyncioTestCase):
    """Prove bookmark assignment is local and synchronization stays explicit."""

    async def test_local_comment_and_color_use_one_update_request(self) -> None:
        """Staging two edits triggers one update when pushed."""
        rpc = FakeListingRpc()
        client = cast(ReCodeClient, SimpleNamespace(rpc=SimpleNamespace(listing=rpc)))
        bookmark = Bookmark(client, saved_bookmark())
        bookmark.comment = "Packet header"
        bookmark.color = "green"

        self.assertTrue(bookmark.is_dirty)
        self.assertEqual(rpc.update_calls, [])
        await bookmark.push()

        self.assertEqual(len(rpc.update_calls), 1)
        self.assertEqual(rpc.update_calls[0].comment, "Packet header")
        self.assertEqual(bookmark.comment, "Packet header")
        self.assertFalse(bookmark.is_dirty)


if __name__ == "__main__":
    unittest.main()
