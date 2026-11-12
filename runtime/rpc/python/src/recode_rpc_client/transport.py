"""Private authenticated HTTP/JSON-RPC transport used by every typed service facade.

This module owns request IDs, authorization headers, response-envelope validation, bounded timeouts,
and Pydantic DTO decoding so neither RPC methods nor domain objects duplicate wire handling.
"""

from __future__ import annotations

import ipaddress
from collections.abc import Mapping
from itertools import count
from typing import TypeVar, cast
from urllib.parse import urlsplit

import httpx
from pydantic import BaseModel, TypeAdapter, ValidationError

from recode_rpc_client.errors import (
    AuthenticationError,
    JsonValue,
    RequestTimeoutError,
    RpcError,
    RpcProtocolError,
    TransportError,
)

_ResultT = TypeVar("_ResultT")


class HttpJsonRpcTransport:
    """Owns one bounded authenticated HTTP connection pool for a ReCode client.

    Args:
        endpoint: Loopback HTTP base URL ending at the backend listener.
        token: Bearer credential read from the selected discovery manifest.
        timeout_seconds: Upper bound for connection and ordinary request I/O.
        max_connections: Maximum number of reusable HTTP connections.
    """

    def __init__(
        self,
        endpoint: str,
        token: str,
        *,
        timeout_seconds: float = 3.0,
        max_connections: int = 16,
        http_transport: httpx.AsyncBaseTransport | None = None,
    ) -> None:
        parsed_endpoint = urlsplit(endpoint)
        if parsed_endpoint.scheme != "http" or parsed_endpoint.hostname is None:
            raise TransportError("The ReCode HTTP endpoint must be an absolute HTTP URL")
        try:
            loopback = (
                parsed_endpoint.hostname == "localhost"
                or ipaddress.ip_address(parsed_endpoint.hostname.split("%", 1)[0]).is_loopback
            )
        except ValueError:
            loopback = False
        if not loopback:
            raise TransportError(
                "ReCode bearer credentials may only be sent to a loopback HTTP endpoint"
            )
        self._endpoint = endpoint.rstrip("/") + "/rpc"
        self._token = token
        self._request_ids = count(1)
        self._client = httpx.AsyncClient(
            timeout=httpx.Timeout(timeout_seconds),
            limits=httpx.Limits(
                max_connections=max_connections, max_keepalive_connections=max_connections
            ),
            transport=http_transport,
        )
        self._closed = False

    async def close(self) -> None:
        """Close the owned HTTP pool and prevent later RPC calls.

        Returns:
            Nothing; completes after active HTTP resources are released.
        """
        if self._closed:
            return
        self._closed = True
        await self._client.aclose()

    async def call(
        self,
        method: str,
        params: BaseModel | Mapping[str, object] | None,
        result_type: type[_ResultT] | TypeAdapter[_ResultT],
    ) -> _ResultT:
        """Send one typed JSON-RPC call and validate the matching response.

        Args:
            method: Exact wire method registered by the generated contract.
            params: Typed request model or wire-keyed mapping; `None` becomes an empty object.
            result_type: Pydantic model class or adapter describing the result DTO.
        Returns:
            Validated result DTO of `result_type`.
        Raises:
            AuthenticationError: If the backend rejects the selected manifest token.
            RpcError: If the backend returns a JSON-RPC error, preserving its details.
            RpcProtocolError: If the response envelope or ID does not match the request.
            RequestTimeoutError: If HTTP I/O times out; a mutation may have committed.
            TransportError: If HTTP fails for another transport reason.
        """
        if self._closed:
            raise TransportError("The ReCode client is closed")
        request_id = str(next(self._request_ids))
        if isinstance(params, BaseModel):
            encoded_params = params.model_dump(by_alias=True, exclude_unset=True)
        else:
            encoded_params = dict(params or {})
        payload = {"jsonrpc": "2.0", "id": request_id, "method": method, "params": encoded_params}
        try:
            response = await self._client.post(
                self._endpoint,
                json=payload,
                headers={"Authorization": "Bearer " + self._token},
            )
        except httpx.TimeoutException as error:
            raise RequestTimeoutError(
                f"JSON-RPC request {method!r} timed out; mutation outcome may be uncertain"
            ) from error
        except httpx.HTTPError as error:
            raise TransportError(f"HTTP request for {method!r} failed: {error}") from error
        if response.status_code == 401:
            raise AuthenticationError("The selected ReCode instance rejected its bearer credential")
        if response.status_code != 200:
            raise TransportError(f"The ReCode HTTP endpoint returned status {response.status_code}")
        try:
            raw_envelope: object = response.json()
        except ValueError as error:
            raise RpcProtocolError("The ReCode HTTP endpoint returned invalid JSON") from error
        if not isinstance(raw_envelope, dict):
            raise RpcProtocolError("The JSON-RPC response envelope is not an object")
        envelope = cast(dict[str, JsonValue], raw_envelope)
        if envelope.get("jsonrpc") != "2.0" or envelope.get("id") != request_id:
            raise RpcProtocolError("The JSON-RPC response envelope or request ID is invalid")
        raw_recode = envelope.get("recode")
        recode = raw_recode if isinstance(raw_recode, dict) else {}
        if "error" in envelope:
            error = envelope["error"]
            if (
                not isinstance(error, dict)
                or not isinstance(error.get("code"), int)
                or not isinstance(error.get("message"), str)
            ):
                raise RpcProtocolError("The JSON-RPC error object is malformed")
            code = cast(int, error["code"])
            message = cast(str, error["message"])
            trace_id = recode.get("trace_id")
            operation_id = recode.get("operation_id")
            raise RpcError(
                code,
                message,
                error.get("data"),
                trace_id if isinstance(trace_id, str) else None,
                operation_id if isinstance(operation_id, str) else None,
            )
        if "result" not in envelope:
            raise RpcProtocolError("The JSON-RPC response contains neither result nor error")
        try:
            adapter = (
                result_type if isinstance(result_type, TypeAdapter) else TypeAdapter(result_type)
            )
            return adapter.validate_python(envelope["result"], strict=True)
        except ValidationError as error:
            raise RpcProtocolError(f"The {method!r} result did not match its DTO") from error
