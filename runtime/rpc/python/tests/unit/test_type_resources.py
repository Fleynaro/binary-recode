"""Unit tests for local data type drafts and their one-request push contract."""

from __future__ import annotations

import unittest
from types import SimpleNamespace
from typing import Literal, cast

from recode_rpc_client.client import ReCodeClient
from recode_rpc_client.errors import UnsavedChangesError
from recode_rpc_client.models._generated import TypeCreateParams, TypeCreateResult, TypeGetResult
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
        fileBinding=None,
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


class DataTypePushTests(unittest.IsolatedAsyncioTestCase):
    """Prove local draft editing and push batching without a backend process."""

    async def test_structure_fields_are_local_until_one_create_request(self) -> None:
        """Three staged members use one create request and a clean push is a no-op."""
        rpc = FakeTypeRpc()
        client = SimpleNamespace(rpc=SimpleNamespace(type=rpc))
        draft = DataType(
            cast(ReCodeClient, client),
            TypeCreateParams(
                name="PacketHeader",
                kind="struct",
                size=12,
                alignment=4,
                relativePath="types/test.h",
                fields=[],
            ),
            is_new=True,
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
        self.assertFalse(draft.is_dirty)
        self.assertFalse((await draft.push()).changed)
        self.assertEqual(len(rpc.create_calls), 1)

    async def test_pull_requires_explicit_discard_for_local_edits(self) -> None:
        """A pull never erases a staged rename unless the caller opts in."""
        rpc = FakeTypeRpc()
        client = SimpleNamespace(rpc=SimpleNamespace(type=rpc))
        loaded = DataType(cast(ReCodeClient, client), rpc.descriptor, is_new=False)
        loaded.name = "StagedName"
        with self.assertRaises(UnsavedChangesError):
            await loaded.pull()


if __name__ == "__main__":
    unittest.main()
