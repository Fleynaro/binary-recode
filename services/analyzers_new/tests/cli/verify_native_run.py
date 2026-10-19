"""Run the real PE/Sleigh CLI and verify all selected analyzer callbacks drain.

This is a CLI integration contract, not a Java-equivalence assertion or an
individual analyzer unit test. Output records remain available under the build
tree, including the explicit fields/categories that the native model omits.
"""

import argparse
import json
import os
from pathlib import Path
import subprocess
import uuid


def main():
    """Parse executable/fixture/output arguments, run the CLI, and validate its manifest.

    Returns zero only for a real error-free run with all ten selected callback
    names and an empty, uncapped queue. A missing SLA, subprocess error, timeout,
    or malformed/incomplete manifest raises rather than passing unsupported work.
    """
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--native", type=Path, required=True)
    parser.add_argument("--input", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    install = os.environ.get("GHIDRA_INSTALL_DIR")
    if not install:
        raise RuntimeError("GHIDRA_INSTALL_DIR is required for the real CLI integration test")
    sla = Path(install) / "Ghidra/Processors/x86/data/languages/x86-64.sla"
    if not sla.is_file():
        raise RuntimeError("The configured Ghidra installation has no compiled x86-64 SLA")
    args.output.mkdir(parents=True, exist_ok=True)
    output = args.output / ("run-" + uuid.uuid4().hex)
    command = [str(args.native), "--input", str(args.input), "--sla", str(sla),
               "--output", str(output), "--constant-threads", "1"]
    subprocess.run(command, check=True, timeout=120)
    manifest = json.loads((output / "manifest.json").read_text(encoding="utf-8"))
    required = {"Disassemble Entry Points", "Subroutine References", "Function Start Search",
                "Create Address Tables", "Reference", "Data Reference",
                "x86 Constant Reference Analyzer", "ASCII Strings",
                "Call-Fixup Installer", "Shared Return Calls"}
    invocations = manifest.get("task_invocations", {})
    if any(invocations.get(name, 0) < 1 for name in required):
        raise RuntimeError("The real pipeline did not dispatch every selected analyzer")
    if manifest.get("errors") or manifest.get("pending_tasks") != 0 or manifest.get("maximum_tasks") != 0:
        raise RuntimeError("Analysis failed, retained queued work, or used an artificial task cap")
    if manifest.get("phase") != "completed" or manifest.get("omitted_analyzers"):
        raise RuntimeError("Selected analyzer execution was incomplete")
    for category in ("functions", "instructions", "references", "data", "symbols"):
        if manifest["final"][category]["count"] <= 0:
            raise RuntimeError("Real PE analysis produced no " + category)
    print(json.dumps({"status": "passed", "manifest": str(output / "manifest.json"),
                      "task_invocations": invocations, "counts": manifest["final"],
                      "operation_id": manifest["operation_id"], "trace_id": manifest["trace_id"]}))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
