# Runtime RPC API

This page documents the ordinary-function prototype operations added to the
JSON-RPC service. The complete method and DTO contracts are defined in
[`contracts/src/index.ts`](../../../re-vscode/contracts/src/index.ts).

## Function Prototypes

### `function/get`

Request:

```json
{ "functionId": "<stable-function-id>" }
```

Returns the function metadata and, when an analyzed signature can be recovered,
an editable `prototype` object:

```json
{
  "returnTypeId": "type.int",
  "returnTypeName": "int",
  "parameters": [
    {
      "id": "parameter.0",
      "name": "context",
      "typeId": "type.int",
      "displayType": "int",
      "ordinal": 0,
      "comment": ""
    }
  ],
  "callingConvention": "cdecl",
  "compilerSpecId": "",
  "varargs": false,
  "noReturn": false,
  "inline": false,
  "thisCall": false
}
```

If native signature recovery fails, `prototype` is omitted; the function editor
can still create a prototype from a valid return type and zero or more parameters.

### `function/prototype/set`

Request:

```json
{
  "functionId": "<stable-function-id>",
  "prototype": {
    "returnTypeId": "type.int",
    "returnTypeName": "int",
    "parameters": [
      {
        "id": "parameter.0",
        "name": "context",
        "typeId": "type.int",
        "displayType": "int",
        "ordinal": 0
      }
    ],
    "callingConvention": "cdecl",
    "compilerSpecId": "",
    "varargs": false,
    "noReturn": false,
    "inline": false,
    "thisCall": false
  }
}
```

The service validates referenced type IDs and parameter identifiers, then
executes the core `AssignFunctionSignature` command. The response is a
`MutationResponse` containing the changed generated function files and source
revision. Compatible existing ABI storage assignments are retained for
unchanged parameters; changed calling conventions or parameter types do not
reuse stale assignments. This operation changes the function's implicit
prototype and does not create a visible function-signature datatype.

### `function/prototype/search`

Request:

```json
{ "query": "rpc callback", "limit": 25 }
```

Searches function names/IDs/entries and explicit function-signature type names,
IDs, and paths on the backend. An empty query browses the first result page;
non-empty queries shorter than two characters return an empty result. `limit`
defaults to 25 and is capped at 50. Results are ranked by exact name, name
prefix, name substring, then other matched fields. The bounded response contains
`{ "results": PrototypeSearchResult[], "hasMore": boolean }`; it never sends
the complete function or type catalog to the client.
