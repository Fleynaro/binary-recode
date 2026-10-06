# Cross-Function Scoped Field Recovery

## Shared type before support withdrawal

- Completeness: complete
- Supported field hypotheses:
  - same-type-field | subject=type:related-layout | offset=32 | width=8 | context=unconditional | guard=none | supports=[function-C] | type-routes=[context=unconditional:shared=related]
  - shared-field | subject=type:shared-layout | offset=16 | width=4 | context=unconditional | guard=none | supports=[function-A, function-B] | type-routes=[context=unconditional:direct]

## Shared type after function-A withdrawal

- Completeness: complete
- Supported field hypotheses:
  - same-type-field | subject=type:related-layout | offset=32 | width=8 | context=unconditional | guard=none | supports=[function-C] | type-routes=[context=unconditional:shared=related]
  - shared-field | subject=type:shared-layout | offset=16 | width=4 | context=unconditional | guard=none | supports=[function-B] | type-routes=[context=unconditional:direct]

## Caller A context

- Completeness: complete
- Supported field hypotheses:
  - same-type-field | subject=type:related-layout | offset=32 | width=8 | context=unconditional | guard=none | supports=[function-C] | type-routes=[context=call-context:A:shared=related]
  - caller-A-field | subject=type:shared-layout | offset=48 | width=4 | context=call-context:A | guard=guard:field-enabled | supports=[caller-A] | type-routes=[context=call-context:A:direct]
  - shared-field | subject=type:shared-layout | offset=16 | width=4 | context=unconditional | guard=none | supports=[function-A, function-B] | type-routes=[context=call-context:A:direct]

## Caller B context

- Completeness: complete
- Supported field hypotheses:
  - same-type-field | subject=type:related-layout | offset=32 | width=8 | context=unconditional | guard=none | supports=[function-C] | type-routes=[context=call-context:B:shared=related]
  - caller-B-field | subject=type:shared-layout | offset=48 | width=4 | context=call-context:B | guard=guard:field-enabled | supports=[caller-B] | type-routes=[context=call-context:B:direct]
  - shared-field | subject=type:shared-layout | offset=16 | width=4 | context=unconditional | guard=none | supports=[function-A, function-B] | type-routes=[context=call-context:B:direct]

## Distinct guards in one path context

- Completeness: complete
- Supported field hypotheses:
  - same-type-field | subject=type:related-layout | offset=32 | width=8 | context=unconditional | guard=none | supports=[function-C] | type-routes=[context=path-context:tag:shared=related]
  - guarded-field-A | subject=type:shared-layout | offset=64 | width=4 | context=path-context:tag | guard=guard:tag-is-A | supports=[branch-A] | type-routes=[context=path-context:tag:direct]
  - guarded-field-B | subject=type:shared-layout | offset=64 | width=4 | context=path-context:tag | guard=guard:tag-is-B | supports=[branch-B] | type-routes=[context=path-context:tag:direct]
  - shared-field | subject=type:shared-layout | offset=16 | width=4 | context=unconditional | guard=none | supports=[function-A, function-B] | type-routes=[context=path-context:tag:direct]

## Exact DFG NodeRef

- Completeness: complete
- Supported field hypotheses:
  - node-ref-field | subject=dfg-node-type.v1:46:hyp-sha256-v1-5694c37c33592217027498ccd870bbe2:7 | offset=8 | width=4 | context=unconditional | guard=none | supports=[exact-DFG-node] | type-routes=[context=unconditional:direct]

The caller/path contexts are independent query roots; only `shared-field` is supported by both function A and function B, so withdrawing A removes one proof and leaves the proposition live.
