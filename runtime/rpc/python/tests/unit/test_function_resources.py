"""Unit tests for exact function lookup and decompilation queue behavior."""

from __future__ import annotations

import unittest
from types import SimpleNamespace
from typing import cast

from recode_rpc_client.client import ReCodeClient
from recode_rpc_client.models._generated import (
    CfgGetParams,
    CfgGetResult,
    DecompilerGetParams,
    DecompilerGetResult,
    FunctionGetParams,
    FunctionGetResult,
    FunctionGetResultSourceFiles,
    HighPcodeGetParams,
    HighPcodeGetResult,
    InstructionsGetParams,
    SearchGlobalParams,
)
from recode_rpc_client.resources._search import find_exact_search_results
from recode_rpc_client.resources.functions import Function, FunctionCollection


def make_function(source_files: FunctionGetResultSourceFiles | None = None) -> FunctionGetResult:
    """Build the smallest complete function metadata DTO needed by resource tests."""
    return FunctionGetResult(
        blockCount=0,
        callingConvention="default",
        end="0x1001",
        entry="0x1000",
        id="function-fixture-entry",
        imageId="fixture-image",
        locals=[],
        name="fixture_entry",
        namespace="",
        parameterCount=0,
        parameters=[],
        returnType="void",
        signature="void fixture_entry()",
        sourceFiles=source_files,
    )


class FunctionRpcFake:
    """Captures metadata, search, and decompilation calls without opening HTTP."""

    def __init__(self) -> None:
        self.metadata = make_function()
        self.get_calls: list[str] = []
        self.documents = [
            DecompilerGetResult(
                functionId=self.metadata.id, language="c", source="", status="queued", version=0
            ),
            DecompilerGetResult(
                functionId=self.metadata.id,
                language="c",
                source="void fixture_entry() {}",
                version=1,
            ),
        ]
        self.search_params: list[SearchGlobalParams] = []

    async def get(self, params: FunctionGetParams) -> FunctionGetResult:
        self.get_calls.append(params.function_id)
        return self.metadata

    async def global_(self, params: SearchGlobalParams) -> SimpleNamespace:
        self.search_params.append(params)
        result = SimpleNamespace(id=self.metadata.id, name="fixture_entry", last_modified=1)
        return SimpleNamespace(is_complete=True, results=[result])


class FunctionResourceTests(unittest.IsolatedAsyncioTestCase):
    """Exercise convenience functions over fake typed RPC categories."""

    async def test_find_one_uses_exact_indexed_search_then_loads_one_function(self) -> None:
        """Name lookup issues one bounded search and one metadata request."""
        fake = FunctionRpcFake()
        client = cast(
            ReCodeClient,
            SimpleNamespace(
                rpc=SimpleNamespace(
                    search=SimpleNamespace(global_=fake.global_),
                    function=SimpleNamespace(get=fake.get),
                )
            ),
        )

        function = await FunctionCollection(client).find_one("fixture_entry")

        self.assertEqual(function.id, fake.metadata.id)
        self.assertEqual(fake.get_calls, [fake.metadata.id])
        params = fake.search_params[0]
        self.assertEqual(params.query, "fixture_entry")
        self.assertEqual(params.filter, "functions")
        self.assertEqual(params.category_filter, "internal")
        self.assertEqual(params.limit, 30)
        self.assertNotIn("pageCategory", params.model_dump(by_alias=True, exclude_unset=True))

    async def test_decompile_waits_for_the_selected_function_only(self) -> None:
        """Queued response is polled by this function's identity until source is ready."""
        fake = FunctionRpcFake()
        calls: list[str] = []

        async def decompiler_get(params: DecompilerGetParams) -> DecompilerGetResult:
            calls.append(params.function_id)
            return fake.documents.pop(0)

        client = cast(
            ReCodeClient,
            SimpleNamespace(rpc=SimpleNamespace(decompiler=SimpleNamespace(get=decompiler_get))),
        )
        function = Function(client, fake.metadata)

        document = await function.decompile(timeout_seconds=1, poll_interval_seconds=0.001)

        self.assertIsNone(document.status)
        self.assertEqual(document.source, "void fixture_entry() {}")
        self.assertEqual(calls, [fake.metadata.id, fake.metadata.id])

    async def test_exact_search_uses_subtype_cursor_for_following_pages(self) -> None:
        """Continuation requests carry the API's function subtype, not the visual group name."""
        first_page = [
            SimpleNamespace(id=f"other-{index}", name=f"other_{index}", last_modified=index)
            for index in range(30)
        ]
        final_page = [SimpleNamespace(id="wanted", name="engine::fixture_entry", last_modified=1)]
        pages = [
            SimpleNamespace(is_complete=True, results=first_page),
            SimpleNamespace(is_complete=True, results=final_page),
        ]
        search_params: list[SearchGlobalParams] = []

        async def global_(params: SearchGlobalParams) -> SimpleNamespace:
            search_params.append(params)
            return pages.pop(0)

        client = cast(
            ReCodeClient,
            SimpleNamespace(rpc=SimpleNamespace(search=SimpleNamespace(global_=global_))),
        )

        results = await find_exact_search_results(
            client,
            query="fixture_entry",
            entity_kind="functions",
            category_filter="internal",
        )

        self.assertEqual([result.id for result in results], ["wanted"])
        self.assertEqual(search_params[1].page_category, "internal")
        cursor = search_params[1].cursor
        assert cursor is not None
        self.assertEqual(cursor.id, "other-29")

    async def test_wait_for_source_refreshes_function_metadata(self) -> None:
        """Generated source path is read from refreshed function metadata, not guessed."""
        fake = FunctionRpcFake()
        responses = [
            make_function(),
            make_function(
                FunctionGetResultSourceFiles(
                    declarationPath="functions/fixture_entry/fixture_entry.h",
                    definitionPath="functions/fixture_entry/fixture_entry.cpp",
                )
            ),
        ]

        async def get(_: FunctionGetParams) -> FunctionGetResult:
            return responses.pop(0)

        client = cast(
            ReCodeClient,
            SimpleNamespace(rpc=SimpleNamespace(function=SimpleNamespace(get=get))),
        )
        function = Function(client, fake.metadata)

        path = await function.wait_for_source(timeout_seconds=1, poll_interval_seconds=0.001)

        self.assertEqual(path, "functions/fixture_entry/fixture_entry.cpp")

    async def test_graph_helpers_send_the_selected_function_identity(self) -> None:
        """CFG and High P-Code convenience methods use typed, function-scoped RPCs."""
        metadata = make_function()
        cfg_calls: list[CfgGetParams] = []
        pcode_calls: list[HighPcodeGetParams] = []

        async def cfg_get(params: CfgGetParams) -> CfgGetResult:
            cfg_calls.append(params)
            return CfgGetResult(
                blocks=[],
                edges=[],
                entryBlockId="entry",
                functionId=params.function_id,
                version=1,
            )

        async def pcode_get(params: HighPcodeGetParams) -> HighPcodeGetResult:
            pcode_calls.append(params)
            return HighPcodeGetResult(
                functionId=params.function_id,
                instructions=[],
                operations=[],
                text="",
                values=[],
                version=1,
            )

        client = cast(
            ReCodeClient,
            SimpleNamespace(
                rpc=SimpleNamespace(
                    cfg=SimpleNamespace(get=cfg_get),
                    high_pcode=SimpleNamespace(get=pcode_get),
                )
            ),
        )
        function = Function(client, metadata)

        cfg = await function.cfg()
        graph = await function.high_pcode(mode="simplified")

        self.assertEqual(cfg.function_id, metadata.id)
        self.assertEqual(graph.function_id, metadata.id)
        self.assertEqual(cfg_calls, [CfgGetParams(functionId=metadata.id)])
        self.assertEqual(
            pcode_calls,
            [HighPcodeGetParams(functionId=metadata.id, mode="simplified")],
        )

    async def test_instruction_iterator_pages_and_requests_pcode(self) -> None:
        """Instruction iteration advances by decoded byte length and requests bounded pages."""
        metadata = make_function()
        metadata = metadata.model_copy(update={"end": "4100"})
        calls: list[InstructionsGetParams] = []

        def instruction(address: str, byte_text: str) -> SimpleNamespace:
            return SimpleNamespace(address=address, bytes=byte_text, pcode=[])

        pages = [
            SimpleNamespace(
                instructions=[instruction("0x1000", "90"), instruction("0x1001", "48 89")],
                has_more_after=True,
            ),
            SimpleNamespace(instructions=[instruction("0x1003", "C3")], has_more_after=False),
        ]

        async def instructions_get(params: InstructionsGetParams) -> SimpleNamespace:
            calls.append(params)
            return pages.pop(0)

        client = cast(
            ReCodeClient,
            SimpleNamespace(
                rpc=SimpleNamespace(instructions=SimpleNamespace(get=instructions_get))
            ),
        )
        function = Function(client, metadata)

        values = [item async for item in function.iter_instructions(page_size=2)]

        self.assertEqual([item.address for item in values], ["0x1000", "0x1001", "0x1003"])
        self.assertEqual([call.start_address for call in calls], ["4096", "4099"])
        self.assertEqual([call.end_address for call in calls], ["4100", "4100"])
        self.assertEqual([call.max_instructions for call in calls], [2, 2])


if __name__ == "__main__":
    unittest.main()
