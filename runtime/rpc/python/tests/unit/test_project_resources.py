"""Unit tests for safe, RPC-free project-relative file paths."""

from __future__ import annotations

import tempfile
import unittest
from pathlib import Path
from types import SimpleNamespace
from typing import cast

from recode_rpc_client.client import ReCodeClient
from recode_rpc_client.models._generated import (
    WorkspaceInitializeParamsProject,
    WorkspaceLoadResultProject,
)
from recode_rpc_client.resources.project import ProjectSnapshot


class ProjectPathTests(unittest.TestCase):
    """Verify project paths remain anchored to the active project root."""

    def test_resolves_relative_generated_source_path(self) -> None:
        """Forward-slash paths produce native Paths rooted in the project descriptor."""
        with tempfile.TemporaryDirectory() as temporary_directory:
            root = Path(temporary_directory).resolve()
            project = ProjectSnapshot(
                cast(ReCodeClient, SimpleNamespace()),
                WorkspaceLoadResultProject(
                    state="open",
                    analysisStatus="ready",
                    project=WorkspaceInitializeParamsProject(
                        id="project",
                        name="Fixture",
                        rootPath=str(root),
                        binaryPath=str(root / "fixture.exe"),
                        architecture="x86-64",
                        compiler="windows",
                    ),
                ),
            )

            self.assertEqual(
                project.path("recode/functions/fixture_entry.cpp"),
                root / "recode" / "functions" / "fixture_entry.cpp",
            )

    def test_rejects_absolute_and_parent_paths(self) -> None:
        """The helper does not allow callers to escape the current project root."""
        with tempfile.TemporaryDirectory() as temporary_directory:
            root = Path(temporary_directory).resolve()
            descriptor = WorkspaceInitializeParamsProject(
                id="project",
                name="Fixture",
                rootPath=str(root),
                binaryPath=str(root / "fixture.exe"),
                architecture="x86-64",
                compiler="windows",
            )
            open_project = ProjectSnapshot(
                cast(ReCodeClient, SimpleNamespace()),
                WorkspaceLoadResultProject(
                    state="open", analysisStatus="ready", project=descriptor
                ),
            )
            closed_project = ProjectSnapshot(
                cast(ReCodeClient, SimpleNamespace()),
                WorkspaceLoadResultProject(state="closed", analysisStatus="ready", project=None),
            )

            with self.assertRaisesRegex(ValueError, "relative"):
                open_project.path("C:/outside/source.cpp")
            with self.assertRaisesRegex(ValueError, "traverse"):
                open_project.path("../outside/source.cpp")
            with self.assertRaisesRegex(ValueError, "open project"):
                closed_project.path("recode/functions/example.cpp")


if __name__ == "__main__":
    unittest.main()
