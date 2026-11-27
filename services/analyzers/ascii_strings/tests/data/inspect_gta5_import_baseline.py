"""Inspect the GTA5 import-time Listing before any analysis analyzer runs."""

from __future__ import annotations

import json
import shutil
import sys
import tempfile
import time
from pathlib import Path


TARGETS = (
    ("native_only", "0x14129C2C3", 8),
    ("native_only", "0x14129C44D", 8),
    ("native_only", "0x1414EC3BC", 8),
    ("native_only", "0x141536882", 8),
    ("native_only", "0x142E05941", 18),
    ("native_only", "0x142E06EAE", 26),
    ("ghidra_only", "0x1418E7E10", 17),
    ("extent", "0x14190C1C0", 12),
    ("extent", "0x14190C750", 20),
    ("extent", "0x14190CC20", 12),
    ("extent", "0x14190D4C0", 12),
    ("extent", "0x14190F020", 16),
    ("extent", "0x14191AA08", 28),
    ("extent", "0x14190EB04", 8),
    ("extent", "0x14190C740", 16),
    ("extent", "0x1419C7920", 12),
)


def main() -> int:
    """Import the target PE without `project.analyze()` and capture existing code-unit ownership.

    Returns:
        Zero after the import baseline and effective Reference options are written.

    Raises:
        RuntimeError: If the executable cannot be imported or reopened by Ghidra.
    """
    if len(sys.argv) != 3:
        raise RuntimeError("Usage: inspect_gta5_import_baseline.py <input.exe> <output.json>")
    executable = Path(sys.argv[1]).resolve()
    output_path = Path(sys.argv[2]).resolve()
    import pyghidra

    pyghidra.start()
    from ghidra.base.project import GhidraProject
    from ghidra.framework.options import OptionType
    from ghidra.program.model.listing import Data
    from java.io import File

    project_parent = Path(tempfile.mkdtemp(prefix="ghidra_gta5_import_baseline_"))
    project = None
    started = time.perf_counter()
    try:
        project = GhidraProject.createProject(str(project_parent), "gta5_import_baseline", False)
        imported = project.importProgram(File(str(executable)))
        if imported is None:
            raise RuntimeError(f"Ghidra could not import {executable}")
        project.saveAs(imported, "/", executable.name, True)
        project.close(imported)
        program = project.openProgram("/", executable.name, False)
        if program is None:
            raise RuntimeError("Ghidra could not reopen the imported executable")

        listing = program.getListing()
        memory = program.getMemory()
        address_space = program.getAddressFactory().getDefaultAddressSpace()
        targets = []
        for kind, address_text, expected_length in TARGETS:
            address = address_space.getAddress(int(address_text, 16))
            block = memory.getBlock(address)
            unit = listing.getCodeUnitContaining(address)
            byte_values = [int(memory.getByte(address.add(offset))) & 0xFF for offset in range(expected_length)]
            value = bytes(byte_values).split(b"\0", 1)[0].decode("ascii", errors="replace")
            row = {
                "kind": kind,
                "address": address_text,
                "expected_length": expected_length,
                "observed_value": value,
                "block": {
                    "name": str(block.getName()) if block is not None else None,
                    "initialized": bool(block.isInitialized()) if block is not None else None,
                    "read": bool(block.isRead()) if block is not None else None,
                    "write": bool(block.isWrite()) if block is not None else None,
                    "execute": bool(block.isExecute()) if block is not None else None,
                },
                "unit": None,
            }
            if unit is not None:
                row["unit"] = {
                    "kind": "Data" if isinstance(unit, Data) else type(unit).__name__,
                    "start": f"0x{int(unit.getAddress().getOffset()):X}",
                    "end": f"0x{int(unit.getMaxAddress().getOffset()):X}",
                }
                if isinstance(unit, Data):
                    row["unit"].update(
                        {
                            "defined": bool(unit.isDefined()),
                            "datatype": str(unit.getDataType().getName()),
                            "length": int(unit.getLength()),
                        }
                    )
            targets.append(row)

        options = project.getAnalysisOptions(program)
        reference_options = options.getOptions("Reference")
        ascii_options = options.getOptions("ASCII Strings")
        bool_options = {
            str(name): bool(options.getBoolean(name, False))
            for name in options.getOptionNames()
            if "." not in str(name) and options.getType(name) == OptionType.BOOLEAN_TYPE
        }
        result = {
            "input": str(executable),
            "analysis_was_run": False,
            "import_seconds": round(time.perf_counter() - started, 3),
            "reference_align_end_of_strings": bool(reference_options.getBoolean("Align End of Strings", False)),
            "ascii_end_alignment": int(ascii_options.getInt("String end alignment", 4)),
            "root_analyzer_enablement_before_analysis": bool_options,
            "target_count": len(targets),
            "targets": targets,
        }
        output_path.parent.mkdir(parents=True, exist_ok=True)
        output_path.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
        print(json.dumps({key: value for key, value in result.items() if key != "targets"}, indent=2))
    finally:
        if project is not None:
            project.close()
        shutil.rmtree(project_parent, ignore_errors=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
