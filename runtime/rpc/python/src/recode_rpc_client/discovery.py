"""Secure local discovery for authenticated ReCode HTTP RPC instances."""

from __future__ import annotations

import os
import socket
from collections.abc import Mapping
from pathlib import Path
from typing import Literal, cast
from urllib.parse import urlsplit

import httpx
from pydantic import BaseModel, ConfigDict, Field, ValidationError

from recode_rpc_client.errors import AmbiguousInstanceError, DiscoveryError


class InstanceManifest(BaseModel):
    """Validated local manifest describing one running HTTP RPC instance.

    Args:
        protocol_version: Discovery-file format version; currently only version 1 is supported.
        instance_id: Stable identity used to select this exact runtime instance.
        pid: Process identifier published by the backend.
        process_name: Diagnostic process name from the discovery file.
        host: HTTP listener host, which must resolve exclusively to loopback addresses.
        port: Bound listener TCP port.
        worktree: Backend checkout path associated with this runtime.
        started_at_epoch_ms: Backend launch time in Unix milliseconds.
        auth_token: Local bearer credential. Its representation is always redacted.
    """

    model_config = ConfigDict(extra="ignore", frozen=True)

    protocol_version: Literal[1] = Field(alias="protocolVersion")
    instance_id: str = Field(alias="instanceId", min_length=1)
    pid: int = Field(ge=0)
    process_name: str = Field(alias="processName")
    host: str
    port: int = Field(ge=1, le=65535)
    worktree: str
    started_at_epoch_ms: int = Field(alias="startedAtEpochMs", ge=0)
    auth_token: str = Field(alias="authToken", min_length=1)

    def __repr__(self) -> str:
        """Show safe endpoint metadata without revealing the bearer token."""
        return (
            f"InstanceManifest(instance_id={self.instance_id!r}, host={self.host!r}, "
            f"port={self.port}, worktree={self.worktree!r}, auth_token=<redacted>)"
        )

    @property
    def endpoint(self) -> str:
        """Return the HTTP base URL for the validated loopback listener."""
        return f"http://{self.host}:{self.port}"


def discovery_directory() -> Path:
    """Resolve the directory shared by the backend and `rpc-agent.bat`.

    Returns:
        The configured directory, or the platform's standard per-user state directory.
    """
    configured = os.environ.get("RECODE_RPC_DISCOVERY_DIR")
    if configured:
        return Path(configured).expanduser().resolve()
    if os.name == "nt":
        local_app_data = os.environ.get("LOCALAPPDATA")
        if local_app_data:
            return Path(local_app_data) / "ReCode" / "runtime-rpc"
        return Path(os.environ.get("TEMP", Path.home())) / "recode-runtime-rpc"
    state_home = os.environ.get("XDG_STATE_HOME")
    if state_home:
        return Path(state_home) / "recode" / "runtime-rpc"
    return Path.home() / ".local" / "state" / "recode" / "runtime-rpc"


def _require_loopback(host: str) -> None:
    """Reject endpoints that could send a discovery bearer token over an untrusted network."""
    try:
        addresses = {
            item[4][0]
            for item in socket.getaddrinfo(host, None, type=socket.SOCK_STREAM)
            if isinstance(item[4][0], str)
        }
    except OSError as error:
        raise DiscoveryError("The selected RPC host could not be resolved") from error
    if not addresses or any(not _is_loopback(address) for address in addresses):
        raise DiscoveryError("ReCode RPC discovery supports loopback HTTP endpoints only")


def _is_loopback(address: str) -> bool:
    """Return whether one resolved address belongs to the IPv4 or IPv6 loopback range."""
    import ipaddress

    return ipaddress.ip_address(address.split("%", 1)[0]).is_loopback


async def discover_instance(
    *,
    instance_id: str | None = None,
    worktree: str | Path | None = None,
    directory: Path | None = None,
    timeout_seconds: float = 1.0,
) -> InstanceManifest:
    """Find and health-check one exact local ReCode runtime.

    Args:
        instance_id: Exact manifest identity. Supplying it avoids ambiguity across VS Code windows.
        worktree: Optional checkout filter; multiple matching instances remain ambiguous.
        directory: Optional discovery directory override for tests and embedded tooling.
        timeout_seconds: Maximum duration for each local health request.
    Returns:
        One validated manifest whose health endpoint reports the same instance ID.
    Raises:
        DiscoveryError: No healthy matching instance exists or a manifest is invalid.
        AmbiguousInstanceError: More than one healthy candidate remains after filtering.
    """
    root = (directory or discovery_directory()).expanduser()
    try:
        paths = sorted(root.glob("*.json"))
    except OSError as error:
        raise DiscoveryError("The ReCode RPC discovery directory could not be read") from error
    manifests: list[InstanceManifest] = []
    for path in paths:
        try:
            parsed = InstanceManifest.model_validate_json(path.read_text(encoding="utf-8"))
            _require_loopback(parsed.host)
        except (OSError, ValidationError, ValueError, DiscoveryError):
            continue
        if instance_id is not None and parsed.instance_id != instance_id:
            continue
        if (
            worktree is not None
            and Path(parsed.worktree).resolve() != Path(worktree).expanduser().resolve()
        ):
            continue
        manifests.append(parsed)
    if not manifests:
        selector = f"instance {instance_id!r}" if instance_id is not None else "requested project"
        raise DiscoveryError(f"No valid ReCode RPC instance was found for {selector}")
    if len(manifests) != 1:
        choices = ", ".join(f"{item.instance_id} ({item.worktree})" for item in manifests)
        raise AmbiguousInstanceError(
            f"Multiple ReCode RPC instances match; select an instance_id: {choices}"
        )

    selected = manifests[0]
    endpoint = selected.endpoint
    if urlsplit(endpoint).scheme != "http":
        raise DiscoveryError("The selected discovery endpoint must use HTTP")
    try:
        async with httpx.AsyncClient(timeout=timeout_seconds) as client:
            response = await client.get(endpoint + "/health")
            response.raise_for_status()
            raw_health: object = response.json()
    except (httpx.HTTPError, ValueError) as error:
        raise DiscoveryError(
            "The selected ReCode RPC instance did not pass its health check"
        ) from error
    if not isinstance(raw_health, dict):
        raise DiscoveryError("The health endpoint returned a non-object response")
    health = cast(Mapping[str, object], raw_health)
    if health.get("instanceId") != selected.instance_id:
        raise DiscoveryError("The health endpoint identity does not match its discovery manifest")
    return selected
