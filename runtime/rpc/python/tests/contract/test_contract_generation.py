"""Keep checked-in method source and docs synchronized with the TypeScript contract export."""

from __future__ import annotations

import inspect
import json
import subprocess
import sys
import unittest
from pathlib import Path

from recode_rpc_client._rpc import RpcFacade

PACKAGE_ROOT = Path(__file__).resolve().parents[2]


class ContractGenerationTests(unittest.TestCase):
    """Check generated facade method coverage and per-method English documentation."""

    def test_every_exported_rpc_method_has_an_explicit_documented_async_method(self) -> None:
        """Every schema method resolves to one method with its wire name in the docstring."""
        schema = json.loads(
            (PACKAGE_ROOT / "schema" / "rpc_contract.json").read_text(encoding="utf-8")
        )
        declared: set[str] = set()
        for _, facade_type in inspect.getmembers(
            __import__(RpcFacade.__module__, fromlist=["*"]), inspect.isclass
        ):
            if not facade_type.__name__.endswith("Rpc"):
                continue
            for method_name, method in inspect.getmembers(facade_type, inspect.isfunction):
                if method_name.startswith("_"):
                    continue
                self.assertTrue(inspect.iscoroutinefunction(method), method_name)
                documentation = method.__doc__
                if documentation is None:
                    raise AssertionError(f"{method_name} has no documentation")
                self.assertIn("Wire parameters:", documentation, method_name)
                declared.add(documentation.split("Call '", 1)[1].split("'", 1)[0])
        expected = {item["method"] for item in schema["methods"]}
        self.assertEqual(declared, expected)
        self.assertFalse(hasattr(RpcFacade, "send_rpc"))

    def test_generated_sources_and_reference_are_current(self) -> None:
        """A stale source or documentation artifact fails the package contract check."""
        result = subprocess.run(
            [sys.executable, str(PACKAGE_ROOT / "tools" / "generate_contract.py"), "--check"],
            check=False,
            capture_output=True,
            text=True,
        )
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)


if __name__ == "__main__":
    unittest.main()
