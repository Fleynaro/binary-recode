"""Bounded helpers for exact, indexed search through the public search RPC."""

from __future__ import annotations

from typing import TYPE_CHECKING, Literal
from uuid import uuid4

from recode_rpc_client.models._generated import (
    SearchGlobalParams,
    SearchGlobalParamsCursor,
    SearchGlobalResultResultsItem,
)

if TYPE_CHECKING:
    from recode_rpc_client.client import ReCodeClient


async def find_exact_search_results(
    client: ReCodeClient,
    *,
    query: str,
    entity_kind: Literal["functions", "types"],
    category_filter: Literal["internal", "struct"],
) -> list[SearchGlobalResultResultsItem]:
    """Read bounded indexed search pages and keep only exact qualified-name matches.

    Args:
        client: Connected RPC client whose search facade performs the requests.
        query: Exact unqualified or namespace-qualified spelling to find.
        entity_kind: Function or type search group to request.
        category_filter: `internal` for functions or `struct` for data types.
    Returns:
        All exact results from the bounded substring-search pages.
    Raises:
        LookupError: The backend reports incomplete search coverage or cannot advance its cursor.
    """
    cursor: SearchGlobalParamsCursor | None = None
    matches: list[SearchGlobalResultResultsItem] = []
    seen_cursors: set[tuple[str, int]] = set()
    page_size = 30

    while True:
        request_id = f"python-{uuid4().hex}"
        if cursor is None:
            params = SearchGlobalParams(
                query=query,
                filter=entity_kind,
                categoryFilter=category_filter,
                requestId=request_id,
                limit=page_size,
            )
        else:
            params = SearchGlobalParams(
                query=query,
                filter=entity_kind,
                categoryFilter=category_filter,
                requestId=request_id,
                limit=page_size,
                cursor=cursor,
                pageCategory=category_filter,
            )
        response = await client.rpc.search.global_(params)
        if not response.is_complete:
            raise LookupError(f"Backend search for {query!r} returned incomplete coverage")
        matches.extend(result for result in response.results if _name_matches(result.name, query))
        if len(response.results) < page_size:
            return matches

        last = response.results[-1]
        next_cursor = SearchGlobalParamsCursor(
            id=last.id,
            lastModified=last.last_modified or 0,
        )
        cursor_key = (next_cursor.id, next_cursor.last_modified)
        if cursor_key in seen_cursors:
            raise LookupError(f"Backend search for {query!r} repeated a page cursor")
        seen_cursors.add(cursor_key)
        cursor = next_cursor


def _name_matches(candidate: str, query: str) -> bool:
    """Compare exact spellings while allowing an unqualified leaf-name query."""
    if "::" in query:
        return candidate == query
    return candidate == query or candidate.rsplit("::", 1)[-1] == query
