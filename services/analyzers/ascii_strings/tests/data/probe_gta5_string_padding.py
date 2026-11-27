"""Invoke Ghidra's exact string-padding helpers for one GTA5 address after import."""

from __future__ import annotations

import json
import shutil
import sys
import tempfile
from pathlib import Path


def main() -> int:
    """Report Ghidra's proposed and accepted end padding for a known string.

    Returns:
        Zero after Ghidra's internal helper results are printed.
    """
    if len(sys.argv) != 2:
        raise RuntimeError("Usage: probe_gta5_string_padding.py <input.exe>")
    executable = Path(sys.argv[1]).resolve()
    import jpype
    import pyghidra

    pyghidra.start()
    from ghidra.app.plugin.core.string import StringsAnalyzer
    from ghidra.base.project import GhidraProject
    from ghidra.program.model.data import StringDataType
    from java.io import File

    parent = Path(tempfile.mkdtemp(prefix="ghidra_string_padding_probe_"))
    project = None
    try:
        project = GhidraProject.createProject(str(parent), "string_padding_probe", False)
        imported = project.importProgram(File(str(executable)))
        if imported is None:
            raise RuntimeError(f"Ghidra failed to import {executable}")
        project.saveAs(imported, "/", executable.name, True)
        project.close(imported)
        program = project.openProgram("/", executable.name, False)
        options = project.getAnalysisOptions(program).getOptions("ASCII Strings")

        analyzer = StringsAnalyzer()
        analyzer.optionsChanged(options, program)
        end = program.getAddressFactory().getDefaultAddressSpace().getAddress(0x14183B00E)
        analyzer_class = StringsAnalyzer.class_

        def declared_method(name: str, parameter_count: int):
            """Find one private helper by its stable name and arity."""
            matches = [
                method
                for method in analyzer_class.getDeclaredMethods()
                if str(method.getName()) == name
                and len(method.getParameterTypes()) == parameter_count
            ]
            if len(matches) != 1:
                raise RuntimeError(f"Expected one {name} method with {parameter_count} parameters, got {len(matches)}")
            return matches[0]

        proposed_method = declared_method("getStringPadLength", 2)
        valid_method = declared_method("getValidPadLength", 3)
        for method in (proposed_method, valid_method):
            method.setAccessible(True)

        proposed = int(proposed_method.invoke(analyzer, program, end))
        valid = int(valid_method.invoke(analyzer, program, end, jpype.JInt(proposed)))
        padding = []
        for index in range(1, proposed + 1):
            address = end.add(index)
            unit = program.getListing().getCodeUnitContaining(address)
            padding.append(
                {
                    "address": f"0x{int(address.getOffset()):X}",
                    "byte": f"0x{program.getMemory().getByte(address) & 0xFF:02X}",
                    "unit": str(unit.getClass().getSimpleName()) if unit is not None else None,
                    "defined": bool(unit.isDefined()) if unit is not None and hasattr(unit, "isDefined") else None,
                }
            )

        print(
            json.dumps(
                {
                    "effective_end_alignment": int(options.getInt("String end alignment", 4)),
                    "require_null_termination": bool(
                        options.getBoolean("Require Null Termination for String", True)
                    ),
                    "proposed_padding": proposed,
                    "valid_padding": valid,
                    "padding_bytes": padding,
                },
                indent=2,
            )
        )
    finally:
        if project is not None:
            project.close()
        shutil.rmtree(parent, ignore_errors=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
