"""Unit tests for local data type drafts and generic source-file assignment."""

from __future__ import annotations

import unittest
from types import SimpleNamespace
from typing import Literal, cast

from recode_rpc_client.client import ReCodeClient
from recode_rpc_client.errors import UnsavedChangesError
from recode_rpc_client.models._generated import (
    SourceCollectStructureMethodsParams,
    SourceEntityLocationSetParams,
    TypeCreateParams,
    TypeCreateResult,
    TypeGetResult,
)
from recode_rpc_client.resources.types import DataType


def make_type(
    *,
    type_id: str,
    name: str,
    kind: Literal["primitive", "struct"],
    size: int,
    alignment: int,
) -> TypeGetResult:
    """Create one valid descriptor fixture for local resource behavior tests.

    Args:
        type_id: Stable test identity.
        name: Current type name.
        kind: Contract type kind.
        size: Declared byte size.
        alignment: Declared byte alignment.
    Returns:
        Fully validated immutable type DTO.
    """
    return TypeGetResult(
        id=type_id,
        name=name,
        kind=kind,
        path="types/test.h",
        category="test",
        size=size,
        alignment=alignment,
        fields=[],
        enumValues=[],
        dependents=[],
        sourceFile=None,
        revision=1,
    )


class FakeTypeRpc:
    """Captures type mutation calls without creating an HTTP socket."""

    def __init__(self) -> None:
        self.create_calls: list[TypeCreateParams] = []
        self.update_calls: list[object] = []
        self.descriptor = make_type(
            type_id="packet", name="PacketHeader", kind="struct", size=12, alignment=4
        )

    async def create(self, params: TypeCreateParams) -> TypeCreateResult:
        """Capture one type/create invocation and return its canonical snapshot."""
        self.create_calls.append(params)
        return TypeCreateResult(
            changedFiles=[],
            entityId="packet",
            invalidatedFiles=[],
            removedFiles=[],
            revision=1,
            sourceVersion=1,
            type=self.descriptor,
        )

    async def update(self, params: object) -> TypeCreateResult:
        """Capture one type/update invocation for later loaded-resource tests."""
        self.update_calls.append(params)
        return TypeCreateResult(
            changedFiles=[],
            entityId="packet",
            invalidatedFiles=[],
            removedFiles=[],
            revision=2,
            sourceVersion=2,
            type=self.descriptor,
        )


class FakeSourceRpc:
    """Captures generic entity-to-file membership updates without an HTTP socket."""

    def __init__(self) -> None:
        self.location_calls: list[SourceEntityLocationSetParams] = []
        self.group_calls: list[SourceCollectStructureMethodsParams] = []

    async def entity_location_set(self, params: SourceEntityLocationSetParams) -> dict[str, str]:
        """Capture one generic declaration-location assignment."""
        self.location_calls.append(params)
        return {"fileId": "generated-source:types/test.h"}

    async def collect_structure_methods(
        self, params: SourceCollectStructureMethodsParams
    ) -> dict[str, object]:
        """Capture one structure-method grouping call and return its documented result shape."""
        self.group_calls.append(params)
        return {
            "entityId": params.type_id,
            "sourceVersion": 2,
            "changedFiles": ["classes/engine/Entity_/Entity_.h"],
            "removedFiles": [],
            "invalidatedFiles": [],
            "functionCount": 3,
            "candidateFunctionCount": 4,
            "skippedFunctionCount": 1,
            "indexCoverage": "complete",
        }


class DataTypePushTests(unittest.IsolatedAsyncioTestCase):
    """Prove local draft editing and push batching without a backend process."""

    async def test_structure_fields_and_location_use_generic_mutations_on_push(self) -> None:
        """Three staged members use one create and one generic file-membership request."""
        rpc = FakeTypeRpc()
        source_rpc = FakeSourceRpc()
        client = SimpleNamespace(rpc=SimpleNamespace(type=rpc, source=source_rpc))
        draft = DataType(
            cast(ReCodeClient, client),
            TypeCreateParams(
                name="PacketHeader",
                kind="struct",
                size=12,
                alignment=4,
                fields=[],
            ),
            is_new=True,
            relative_path="types/test.h",
        )
        uint32 = DataType(
            cast(ReCodeClient, client),
            make_type(type_id="u32", name="uint32", kind="primitive", size=4, alignment=4),
            is_new=False,
        )
        for name, offset in (("magic", 0), ("payload_size", 4), ("version", 8)):
            draft.add_field(name=name, data_type=uint32, offset=offset)
        self.assertTrue(draft.is_dirty)
        self.assertEqual(rpc.create_calls, [])

        result = await draft.push()

        self.assertTrue(result.changed)
        self.assertEqual(len(rpc.create_calls), 1)
        self.assertEqual(
            [field.name for field in rpc.create_calls[0].fields or []],
            ["magic", "payload_size", "version"],
        )
        self.assertEqual(len(source_rpc.location_calls), 1)
        self.assertEqual(source_rpc.location_calls[0].entity_kind, "type")
        self.assertEqual(source_rpc.location_calls[0].entity_id, "packet")
        self.assertEqual(source_rpc.location_calls[0].relative_path, "types/test.h")
        self.assertFalse(draft.is_dirty)
        self.assertFalse((await draft.push()).changed)
        self.assertEqual(len(rpc.create_calls), 1)
        self.assertEqual(len(source_rpc.location_calls), 1)

    async def test_pull_requires_explicit_discard_for_local_edits(self) -> None:
        """A pull never erases a staged rename unless the caller opts in."""
        rpc = FakeTypeRpc()
        client = SimpleNamespace(rpc=SimpleNamespace(type=rpc, source=FakeSourceRpc()))
        loaded = DataType(cast(ReCodeClient, client), rpc.descriptor, is_new=False)
        loaded.name = "StagedName"
        with self.assertRaises(UnsavedChangesError):
            await loaded.pull()

    async def test_structure_groups_methods_with_one_typed_source_mutation(self) -> None:
        """Grouping a saved struct delegates once and validates its result DTO."""
        source_rpc = FakeSourceRpc()
        client = SimpleNamespace(rpc=SimpleNamespace(source=source_rpc))
        structure = DataType(
            cast(ReCodeClient, client),
            make_type(type_id="engine-entity", name="Entity_", kind="struct", size=8, alignment=8),
            is_new=False,
        )

        result = await structure.group_methods(relative_path="classes/engine/Entity_/Entity_.h")

        self.assertEqual(len(source_rpc.group_calls), 1)
        self.assertEqual(source_rpc.group_calls[0].type_id, "engine-entity")
        self.assertEqual(
            source_rpc.group_calls[0].relative_path,
            "classes/engine/Entity_/Entity_.h",
        )
        self.assertEqual(result.function_count, 3)
        self.assertEqual(result.skipped_function_count, 1)
        self.assertEqual(result.index_coverage, "complete")


if __name__ == "__main__":
    unittest.main()
