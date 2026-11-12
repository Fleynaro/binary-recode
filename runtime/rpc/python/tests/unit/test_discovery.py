"""Unit coverage for safe discovery manifest handling."""

from __future__ import annotations

import unittest
from unittest.mock import patch

from recode_rpc_client.discovery import InstanceManifest, _require_loopback  # pyright: ignore[reportPrivateUsage]
from recode_rpc_client.errors import DiscoveryError


class DiscoveryManifestTests(unittest.TestCase):
    """Verify discovery credentials stay private and endpoints stay local."""

    def test_manifest_repr_redacts_token(self) -> None:
        """A routine manifest repr must never disclose its bearer credential."""
        manifest = InstanceManifest.model_validate(
            {
                "protocolVersion": 1,
                "instanceId": "instance-1",
                "pid": 123,
                "processName": "recode-backend",
                "host": "127.0.0.1",
                "port": 43210,
                "worktree": "C:/work/re",
                "startedAtEpochMs": 100,
                "authToken": "secret-test-token",
            }
        )
        self.assertIn("<redacted>", repr(manifest))
        self.assertNotIn("secret-test-token", repr(manifest))

    def test_remote_hosts_are_rejected(self) -> None:
        """Bearer credentials may only be used with addresses resolving to loopback."""
        with patch(
            "recode_rpc_client.discovery.socket.getaddrinfo",
            return_value=[
                (2, 1, 6, "", ("8.8.8.8", 0)),
            ],
        ):
            with self.assertRaises(DiscoveryError):
                _require_loopback("remote.invalid")


if __name__ == "__main__":
    unittest.main()
