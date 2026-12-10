"""Generate deterministic Pydantic DTOs and RPC category facades from the checked-in JSON Schema.

The TypeScript checker exporter owns wire shapes; this build step renders those shapes into Python
classes and one explicit async method per RPC so the public package cannot drift silently.
"""

from __future__ import annotations

import argparse
import json
import keyword
import re
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[1]
SCHEMA = ROOT / "schema" / "rpc_contract.json"
PACKAGE = ROOT / "src" / "recode_rpc_client"


def pascal(name: str) -> str:
    """Convert a generated snake-case schema key into a stable Python class name.

    Args:
        name: JSON Schema definition key.
    Returns:
        PascalCase identifier used for generated DTO classes.
    """
    return "".join(part.capitalize() for part in name.split("_")) or "AnonymousDto"


def snake(name: str) -> str:
    """Convert a TypeScript wire key to a Python attribute name.

    Args:
        name: Original JSON property spelling.
    Returns:
        Python snake-case attribute name.
    """
    result = re.sub(r"(?<!^)(?=[A-Z])", "_", name).lower()
    return result + "_" if keyword.iskeyword(result) else result


def type_expression(
    schema: dict[str, Any], defs: dict[str, Any], trail: frozenset[str] = frozenset()
) -> str:
    """Render a JSON Schema node as a strict Python annotation.

    Args:
        schema: Schema node to convert.
        defs: All generated definitions available for local references.
        trail: Definitions already expanded to prevent recursive aliases.
    Returns:
        A Python type expression using only standard typing forms and generated DTOs.
    """
    if "$ref" in schema:
        key = schema["$ref"].rsplit("/", 1)[-1]
        definition = defs[key]
        if definition.get("type") == "object" and "properties" in definition:
            return pascal(key)
        if key in trail:
            return "JsonValue"
        return type_expression(definition, defs, trail | {key})
    if "enum" in schema:
        values = list(dict.fromkeys(schema["enum"]))
        if len(values) == 1 and values[0] is None:
            return "None"
        literals = ["None" if value is None else repr(value) for value in values]
        return "Literal[" + ", ".join(literals) + "]"
    if "anyOf" in schema or "oneOf" in schema:
        variants = schema.get("anyOf", schema.get("oneOf", []))
        expressions = list(dict.fromkeys(type_expression(item, defs, trail) for item in variants))
        return " | ".join(expressions) if expressions else "JsonValue"
    kind = schema.get("type")
    if kind == "string":
        return "str"
    if kind == "integer":
        return "int"
    if kind == "number":
        return "float"
    if kind == "boolean":
        return "bool"
    if kind == "null":
        return "None"
    if kind == "array":
        return f"list[{type_expression(schema.get('items', {}), defs, trail)}]"
    if kind == "object":
        value_schema = schema.get("additionalProperties")
        if isinstance(value_schema, dict):
            return f"dict[str, {type_expression(value_schema, defs, trail)}]"
        return "dict[str, JsonValue]"
    return "JsonValue"


def is_empty_object(schema: dict[str, Any], defs: dict[str, Any]) -> bool:
    """Return whether a request schema resolves to an object with no wire properties.

    Args:
        schema: Request schema node to inspect.
        defs: Generated JSON Schema definitions used to resolve references.
    Returns:
        True for an empty request object, including a reference to an empty definition.
    """
    while "$ref" in schema:
        key = schema["$ref"].rsplit("/", 1)[-1]
        schema = defs[key]
    return schema.get("type") == "object" and not schema.get("properties")


def generate_models(contract: dict[str, Any]) -> str:
    """Render immutable Pydantic DTO models for every object definition.

    Args:
        contract: Normalized JSON Schema contract emitted from TypeScript.
    Returns:
        Complete source text for `models/_generated.py`.
    """
    defs: dict[str, Any] = contract["$defs"]
    output = [
        '"""Generated immutable wire DTOs; regenerate from contracts/src/index.ts, do not edit."""',
        "# ruff: noqa",
        "from __future__ import annotations",
        "from typing import Literal",
        "from pydantic import BaseModel, ConfigDict, Field",
        "",
        "",
        "class WireModel(BaseModel):",
        '    """Base contract model preserving JSON aliases and omission semantics."""',
        "    model_config = ConfigDict(frozen=True, populate_by_name=True, extra='ignore')",
        "",
    ]
    object_keys = [
        key
        for key, value in defs.items()
        if value.get("type") == "object" and "properties" in value
    ]
    for key in object_keys:
        schema = defs[key]
        class_name = pascal(key)
        output += [
            f"class {class_name}(WireModel):",
            f'    """Typed DTO for the `{key}` wire shape."""',
        ]
        required = set(schema.get("required", []))
        props = schema.get("properties", {})
        if not props:
            output.append("    pass")
        for wire_name, field_schema in props.items():
            attribute = snake(wire_name)
            annotation = type_expression(field_schema, defs)
            description = field_schema.get("description", f"Wire value `{wire_name}`.").replace(
                '"""', "'''"
            )
            if wire_name not in required:
                annotation = f"{annotation} | None"
                default = "default=None, "
            else:
                default = ""
            output.append(
                f"    {attribute}: {annotation} = Field({default}alias={wire_name!r}, description={description!r})"
            )
        output.append("")
    output.append("__all__ = [")
    output.extend(f"    {pascal(key)!r}," for key in object_keys)
    output.append("]")
    output.append("")
    return "\n".join(output)


def generate_rpc(contract: dict[str, Any]) -> str:
    """Render one documented async RPC method per contract entry, grouped by the first path segment.

    Args:
        contract: Normalized JSON Schema contract emitted from TypeScript and API.md.
    Returns:
        Complete source text for the generated category facades.
    """
    defs: dict[str, Any] = contract["$defs"]
    groups: dict[str, list[dict[str, Any]]] = {}
    for method in contract["methods"]:
        segments = method["path"]
        group = segments[0]
        method_name = "_".join(segments[1:])
        if keyword.iskeyword(method_name):
            method_name += "_"
        groups.setdefault(group, []).append({**method, "python_name": method_name})
    output = [
        '"""Generated explicit RPC facades; regenerate from the TypeScript contract and API.md."""',
        "# ruff: noqa",
        "from __future__ import annotations",
        "from collections.abc import Mapping",
        "from typing import TypeVar",
        "from pydantic import BaseModel, TypeAdapter",
        "from recode_rpc_client.models._generated import *",
        "from recode_rpc_client.errors import JsonValue",
        "from recode_rpc_client.transport import HttpJsonRpcTransport",
        "",
        "_ResultT = TypeVar('_ResultT')",
        "",
        "class _RpcCall:",
        '    """Private adapter shared by generated methods without exposing generic RPC publicly."""',
        "    def __init__(self, transport: HttpJsonRpcTransport) -> None:",
        '        """Retain the client\'s private transport. Args: transport: Owned HTTP transport."""',
        "        self._transport = transport",
        "    async def __call__(self, method: str, params: BaseModel | Mapping[str, object] | None, result_type: TypeAdapter[_ResultT]) -> _ResultT:",
        '        """Invoke a generated method implementation. Args: method: Wire name; params: DTO; result_type: Result adapter."""',
        "        return await self._transport.call(method, params, result_type)",
        "",
    ]
    root_props = []
    for group, methods in sorted(groups.items()):
        class_name = pascal(group) + "Rpc"
        root_props.append((group, class_name))
        output += [
            f"class {class_name}:",
            f'    """Typed methods for the `{group}` RPC category."""',
            "    def __init__(self, call: _RpcCall) -> None:",
            '        """Bind this category facade. Args: call: Private transport adapter."""',
            "        self._call = call",
            "",
        ]
        for method in methods:
            params_schema = method["params"]
            empty = is_empty_object(params_schema, defs)
            params_type = type_expression(params_schema, defs)
            result_type = type_expression(method["result"], defs)
            signature = "self" if empty else f"self, params: {params_type}"
            output += [f"    async def {method['python_name']}({signature}) -> {result_type}:"]
            params_doc = (
                method["documentation"].get("parameters", "").replace(chr(34) * 3, chr(39) * 3)
            )
            behavior_doc = (
                method["documentation"].get("behavior", "").replace(chr(34) * 3, chr(39) * 3)
            ).rstrip()
            doc = "\n".join(
                [
                    f"Call {method['method']!r}.",
                    f"Wire parameters: {params_doc}",
                    f"Result and behavior: {behavior_doc}",
                    "Args:",
                    *(
                        ["    params: Typed request DTO matching the documented wire parameters."]
                        if not empty
                        else []
                    ),
                    "Returns:",
                    "    The validated result DTO for this RPC method.",
                    "Raises:",
                    "    RpcError for backend rejection; transport/protocol errors for failed HTTP calls.",
                ]
            )
            output.append(f"        {doc!r}")
            encoded = "None" if empty else "params"
            output.append(
                f"        return await self._call({method['method']!r}, {encoded}, TypeAdapter({result_type}))"
            )
            output.append("")
    output += [
        "class RpcFacade:",
        '    """Root namespace containing every generated RPC category."""',
        "    def __init__(self, transport: HttpJsonRpcTransport) -> None:",
        '        """Create all facades over the client\'s transport. Args: transport: Owned HTTP transport."""',
        "        self._call = _RpcCall(transport)",
    ]
    for group, class_name in root_props:
        attribute = snake(group)
        output.append(f"        self.{attribute}: {class_name} = {class_name}(self._call)")
    output.append("")
    return "\n".join(output)


def generate_api_reference(contract: dict[str, Any]) -> str:
    """Render the checked-in method inventory and contract documentation for package users.

    Args:
        contract: Normalized API schema exported from the TypeScript contract.
    Returns:
        Markdown reference with all wire methods grouped by Python service facade.
    """
    lines = [
        "# Python RPC API Reference",
        "",
        "This file is generated from the synchronized TypeScript RPC contract. The complete backend behavior, validation limits, side effects, and cost notes are also in [`runtime/rpc/API.md`](../../API.md).",
        "",
        "Use `client.rpc.<category>.<method>(params)` for one explicit request. Empty request objects do not require a params argument. Request and result DTOs are exported by `recode_rpc_client.models`.",
        "",
    ]
    for method in contract["methods"]:
        segments = method["path"]
        python_method = "_".join(segments[1:])
        if keyword.iskeyword(python_method):
            python_method += "_"
        lines += [
            f"## `{method['method']}`",
            "",
            f"Python call: `client.rpc.{snake(segments[0])}.{python_method}(...)`.",
            "",
            "**Parameters.** " + method["documentation"].get("parameters", "No parameters."),
            "",
            (
                "**Result and behavior.** "
                + method["documentation"].get("behavior", "See the linked backend API reference.")
            ).rstrip(),
            "",
            "See [`API.md` method details](../../API.md) for the authoritative runtime contract.",
            "",
        ]
    return "\n".join(lines)


def main() -> int:
    """Generate Python DTO and RPC source files or verify they are up to date.

    Returns:
        Zero when generated files are written or already current; one for a stale check.
    """
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--check", action="store_true", help="Fail when generated Python files are stale."
    )
    args = parser.parse_args()
    contract = json.loads(SCHEMA.read_text(encoding="utf-8"))
    outputs = {
        PACKAGE / "models" / "_generated.py": generate_models(contract),
        PACKAGE / "_rpc.py": generate_rpc(contract),
        ROOT / "docs" / "api-reference.md": generate_api_reference(contract),
    }
    stale = []
    for path, content in outputs.items():
        if args.check:
            if not path.exists() or path.read_text(encoding="utf-8") != content:
                stale.append(str(path))
        else:
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(content, encoding="utf-8", newline="\n")
    if stale:
        print("Stale generated files: " + ", ".join(stale))
        return 1
    print(
        f"Generated/check passed for {len(contract['methods'])} RPC methods and {len(contract['$defs'])} DTO definitions."
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
