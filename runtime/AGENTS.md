# Runtime Agent Rules

These rules apply to `runtime/` and its descendants. They supplement the repository-root `AGENTS.md`; more specific instructions such as [`rpc/AGENTS.md`](rpc/AGENTS.md) also apply within their scope.

## Architectural Ownership

Keep responsibilities in their owning layers and direct dependencies inward toward stable contracts:

- **`core` defines the language of the application.** Put domain values, invariants that belong to those values, and provider/service-facing contracts in `core/domain` and `core/contracts`. Contracts describe capabilities and data needed by application logic; they must not depend on runtime implementations, transports, databases, or concrete infrastructure.
- **`services` owns application and business behavior.** A service coordinates domain rules and use cases, decides what an operation means, and expresses required external capabilities through core contracts. Centralize decisions and reusable behavior here so every caller gets the same semantics.
- **`runtime` owns infrastructure and application composition.** Implement core provider contracts here, manage lifecycle and resources, connect concrete storage, workers, event delivery, and other infrastructure, and inject implementations into services. Runtime code may translate between infrastructure representations and core types at these boundaries; it must not become a second home for business rules.
- **`runtime/rpc` and other API adapters own the API boundary.** They translate wire requests into typed application inputs, perform API-specific validation and authorization, call the appropriate service or application component, then translate outcomes into protocol responses and errors. Keep handlers thin and unsurprising.

The intended dependency direction is:

`API/RPC adapter → service/application behavior → core contracts`

`runtime composition → service/application behavior + runtime provider implementations`

Core contracts must not point back to `runtime`, `services`, RPC, or infrastructure. Services must not reach through provider abstractions to concrete runtime implementations. Runtime implementations satisfy contracts; they do not redefine the use case.

## Thin RPC and API Handlers

RPC/API code is a transport adapter, not an application layer. A handler should generally do only the following:

1. Identify and parse the request, including protocol-level shape and required fields.
2. Validate transport/API constraints (for example, field presence, encoding, supported enum values, size limits, and authorization at the API boundary).
3. Convert the request into the service's typed input, preserving relevant request/operation context.
4. Invoke the service or explicitly designated application component once, forwarding the needed dependencies through established interfaces.
5. Map the result or typed failure to the documented response, protocol error, and notifications.

Do **not** put business decisions, domain invariants, use-case workflows, persistence policy, provider selection, broad data fetching, retries, or derived-artifact invalidation in RPC handlers. Do not query storage directly from a handler to assemble a use case, duplicate a service rule for one endpoint, or make handlers call a chain of low-level infrastructure components to reproduce service behavior. Put that logic in the owning service and express infrastructure needs as core provider contracts.

Validation belongs at the correct boundary: API handlers reject malformed or protocol-invalid input; services enforce use-case and domain rules regardless of which caller invokes them; providers enforce infrastructure-specific constraints. Avoid duplicating the same semantic rule at multiple layers. Keep response formatting, protocol error codes, transport-specific notifications, and wire compatibility in the API layer.

A handler may perform small, explicit orchestration that is inherently transport-specific, such as mapping one request to one service call or formatting a protocol-level error. If a handler needs branching that determines business outcomes, multiple unrelated storage calls, or nontrivial workflow coordination, move that behavior into a service/application operation. If the required service operation does not exist, add it at the service boundary rather than embedding it in the handler.

## Provider Contracts and Implementations

- Define a provider contract in `core/contracts` (and domain types in `core/domain` as needed) when a service needs a capability supplied by infrastructure or an external system.
- Keep contracts focused on the capability and the data the service actually needs. Use typed inputs, results, and errors; avoid leaking SQLite, file paths, transport DTOs, or implementation-specific classes into service-facing contracts.
- Implement the contract under `runtime` alongside the infrastructure it owns. Keep SQL, filesystem access, serialization, concrete client calls, and resource management in that implementation.
- Wire implementations to services through the runtime's composition/lifecycle boundary. Do not instantiate concrete providers inside business logic or RPC handlers.
- Keep provider implementations behaviorally mechanical: fulfill the contract, map infrastructure failures to its declared outcomes, and avoid deciding application policy. A provider can enforce technical limits and maintain storage consistency required by its contract.
- Do not create an abstraction for its own sake. A provider is appropriate when it separates a service capability from an infrastructure implementation or enables a meaningful boundary; keep the interface cohesive and avoid generic catch-all providers.

## Placement Checklist

Before adding logic under `runtime`, ask:

- Does this determine business meaning, policy, or a use-case outcome? Put it in `services` (and model its rule with `core` types/contracts where appropriate).
- Is this a stable domain value, invariant, or capability contract? Put it in `core`.
- Does this implement storage, process/resource lifecycle, scheduling, transport, or another concrete technical mechanism? Put it in the appropriate `runtime` infrastructure module.
- Does this only parse/validate API input, invoke a service, and map a protocol result? It belongs at the API boundary.

If logic is needed by more than one transport or entry point, it belongs below the API adapter, normally in a service. Do not use RPC as the convenient place to hide missing service functionality.

## Errors, Context, and Observability

- Preserve typed service/provider outcomes across boundaries. Convert them to protocol errors only in the API adapter; do not erase distinctions by turning every failure into an untyped string or success-shaped response.
- Propagate operation identity, cancellation/deadline, and tracing context through service calls and provider operations using existing shared mechanisms.
- Instrument meaningful service, provider, RPC, and worker boundaries according to root observability guidance. Log outcomes and sanitized errors with bounded attributes; never log secrets or full request/response payloads.
- Keep transport status and protocol details at the adapter. Keep domain error meaning and operation decisions outside it.

## Testing and Documentation

- Test business behavior and use-case rules at the service boundary, with provider fakes or focused provider contract coverage as appropriate. Test concrete infrastructure behavior in its owning runtime module. Test API parsing, mapping, protocol errors, and wiring at the RPC/API boundary.
- Avoid tests that only confirm a handler's internal implementation shape. Include coverage that the API maps representative service outcomes correctly and does not bypass the service for business behavior.
- When moving behavior out of RPC, update the service/provider contracts and affected API documentation together. Follow the specific API reference and contract synchronization requirements in [`rpc/AGENTS.md`](rpc/AGENTS.md).
- Keep module READMEs and architecture references synchronized when a change alters module responsibilities or dependency direction.
