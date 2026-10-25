# Observability

This directory groups backend observability code and local telemetry infrastructure.
The C++ module exposes shared OpenTelemetry providers, spans, context
propagation, structured logs, and metrics to runtime, services, RPC, storage,
and debugger components. The local stack provisions an OpenTelemetry Collector,
Grafana, Loki, and Tempo.

## Components

- [`cpp/`](cpp/README.md) owns the shared C++ backend telemetry API, provider
  state, structured logging, and focused contract tests.
- The separate Node.js extension-host SDK remains in
  [`re-vscode/extension/src/telemetry.ts`](../../re-vscode/extension/src/telemetry.ts)
  because it instruments another process using a different runtime.
- [`compose.yaml`](compose.yaml) provisions the local Collector and
  storage/viewer stack used for development.
- [`clear_telemetry.bat`](clear_telemetry.bat) stops the local stack and removes
  Loki and Tempo data volumes after explicit confirmation, while preserving the
  Grafana database and Viewer service-account token.
- [`grafana/`](grafana/) contains provisioned dashboards and data-source
  assets.
- [`../observability.bat`](../observability.bat) starts the local stack.
- [`../docs/OBSERVABILITY.md`](../docs/OBSERVABILITY.md) describes telemetry
  contracts, setup, and correlated log/span investigation.

The backend C++ facade depends on the vcpkg `opentelemetry-cpp[otlp-http]`
package. Collector availability is optional at process startup:
provider/export failures are reported while analysis and service work continue.

## Reset Local Telemetry

Run [`clear_telemetry.bat`](clear_telemetry.bat) from any working directory and
type `DELETE` at its prompt to remove the Loki logs and Tempo traces stored by
this Compose project. The Grafana database, users, dashboards, and Viewer token
remain in the Grafana volume. Start the stack with the repository-root
[`observability.bat`](../observability.bat).
