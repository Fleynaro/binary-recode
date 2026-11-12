"""Unit tests for request framing, authentication, IDs, and JSON-RPC errors."""

from __future__ import annotations

import json
import unittest

import httpx
from pydantic import TypeAdapter

from recode_rpc_client.client import ReCodeClient
from recode_rpc_client.errors import RpcError, RpcProtocolError
from recode_rpc_client.models._generated import NotificationsNextParams
from recode_rpc_client.transport import HttpJsonRpcTransport


class HttpTransportTests(unittest.IsolatedAsyncioTestCase):
    """Exercise the HTTP transport through HTTPX's in-memory request handler."""

    async def test_sends_authenticated_rpc_and_validates_correlated_result(self) -> None:
        """A successful request uses POST /rpc and validates the matching response ID."""
        observed: list[httpx.Request] = []

        def respond(request: httpx.Request) -> httpx.Response:
            observed.append(request)
            payload = json.loads(request.content)
            return httpx.Response(200, json={"jsonrpc": "2.0", "id": payload["id"], "result": 42})

        transport = HttpJsonRpcTransport(
            "http://127.0.0.1:43120", "hidden-token", http_transport=httpx.MockTransport(respond)
        )
        try:
            result = await transport.call("probe/value", {"count": 3}, TypeAdapter(int))
        finally:
            await transport.close()

        self.assertEqual(result, 42)
        self.assertEqual(observed[0].method, "POST")
        self.assertEqual(str(observed[0].url), "http://127.0.0.1:43120/rpc")
        self.assertEqual(observed[0].headers["Authorization"], "Bearer hidden-token")
        self.assertEqual(json.loads(observed[0].content)["params"], {"count": 3})

    async def test_preserves_backend_error_code_and_trace_metadata(self) -> None:
        """A valid JSON-RPC error remains distinct from transport/protocol failures."""

        async def respond(request: httpx.Request) -> httpx.Response:
            payload = json.loads(request.content)
            return httpx.Response(
                200,
                json={
                    "jsonrpc": "2.0",
                    "id": payload["id"],
                    "error": {"code": -32015, "message": "conflict", "data": {"revision": 8}},
                    "recode": {"trace_id": "trace", "operation_id": "op_test"},
                },
            )

        transport = HttpJsonRpcTransport(
            "http://127.0.0.1:43120", "token", http_transport=httpx.MockTransport(respond)
        )
        try:
            with self.assertRaises(RpcError) as raised:
                await transport.call("type/update", None, TypeAdapter(int))
        finally:
            await transport.close()
        self.assertEqual(raised.exception.code, -32015)
        self.assertEqual(raised.exception.data, {"revision": 8})
        self.assertEqual(raised.exception.trace_id, "trace")

    async def test_rejects_response_id_mismatch(self) -> None:
        """A response belonging to another concurrent request never gets decoded as this call."""
        transport = HttpJsonRpcTransport(
            "http://127.0.0.1:43120",
            "token",
            http_transport=httpx.MockTransport(
                lambda _request: httpx.Response(
                    200, json={"jsonrpc": "2.0", "id": "wrong", "result": 1}
                )
            ),
        )
        try:
            with self.assertRaises(RpcProtocolError):
                await transport.call("probe/value", None, TypeAdapter(int))
        finally:
            await transport.close()

    async def test_client_exposes_typed_categories_without_generic_send_method(self) -> None:
        """The public client binds generated service facades over the shared transport."""

        def respond(request: httpx.Request) -> httpx.Response:
            payload = json.loads(request.content)
            return httpx.Response(
                200,
                json={
                    "jsonrpc": "2.0",
                    "id": payload["id"],
                    "result": {
                        "events": [],
                        "nextSequence": "0",
                        "timedOut": False,
                        "gap": False,
                        "oldestAvailableSequence": "1",
                    },
                },
            )

        client = ReCodeClient(
            "http://127.0.0.1:43120",
            "token",
            http_transport=httpx.MockTransport(respond),
        )
        try:
            page = await client.rpc.notifications.next(NotificationsNextParams())
            self.assertEqual(page.next_sequence, "0")
            self.assertTrue(hasattr(client.rpc, "project"))
            self.assertFalse(hasattr(client.rpc, "send_rpc"))
        finally:
            await client.close()


if __name__ == "__main__":
    unittest.main()
