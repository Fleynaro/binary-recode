import { spawn } from 'node:child_process';
import { once } from 'node:events';
import { fileURLToPath } from 'node:url';

const bridgePath = fileURLToPath(new URL('./grafana_mcp.mjs', import.meta.url));
const requestedOperationId = process.argv[2];
const requestedTraceId = process.argv[3];
const verifyPipelineSpans = process.argv.includes('--verify-pipeline-spans');

/** Builds a bounded Loki query using the required arguments advertised by the MCP tool schema. */
function queryArguments(tool) {
  const operationPattern = /^op_[A-Za-z0-9_-]{1,125}$/;
  if (requestedOperationId !== undefined && !operationPattern.test(requestedOperationId))
    throw new Error('The optional operation ID must use the generated op_ identifier format');
  const schema = tool.inputSchema ?? {};
  const properties = schema.properties ?? {};
  const start = new Date(Date.now() - 15 * 60 * 1000);
  const end = new Date();
  const operationFilter = requestedOperationId === undefined ? '' : ` | recode_operation_id = "${requestedOperationId}"`;
  const query = `{service_name=~"recode-.*"}${operationFilter}`;
  const values = {};
  for (const name of schema.required ?? []) {
    const property = properties[name] ?? {};
    if (name === 'query' || name === 'expression' || name === 'logql') values[name] = query;
    else if (name.toLowerCase().includes('datasource') || name === 'uid') values[name] = 'loki';
    else if (name === 'limit') values[name] = 10;
    else if (/^(start|from|starttime|start_time|start_rfc3339)$/i.test(name))
      values[name] = property.type === 'number' ? Math.floor(start.getTime() / 1000) : start.toISOString();
    else if (/^(end|to|endtime|end_time|end_rfc3339)$/i.test(name))
      values[name] = property.type === 'number' ? Math.floor(end.getTime() / 1000) : end.toISOString();
    else if (property.enum?.length > 0) values[name] = property.enum[0];
    else throw new Error(`Unsupported required Loki query argument: ${name}`);
  }
  return values;
}

/** Builds the minimum required input for the official Tempo trace-by-ID read tool. */
function traceArguments(tool, traceId) {
  if (!/^[0-9a-f]{32}$/.test(traceId)) throw new Error('The optional trace ID must be a 32-digit W3C ID');
  const schema = tool.inputSchema ?? {};
  const properties = schema.properties ?? {};
  const values = {};
  for (const name of schema.required ?? []) {
    if (/trace.?id/i.test(name)) values[name] = traceId;
    else if (/datasource/i.test(name) || name === 'uid') values[name] = 'tempo';
    else if (properties[name]?.enum?.length > 0) values[name] = properties[name].enum[0];
    else throw new Error(`Unsupported required Tempo trace argument: ${name}`);
  }
  return values;
}

/** Supplies a datasource UID/name for the read-only discovery tool selected by the MCP server. */
function datasourceArguments(tool, uid) {
  const schema = tool.inputSchema ?? {};
  const properties = schema.properties ?? {};
  const values = {};
  if (Object.hasOwn(properties, 'uid')) values.uid = uid;
  else if (Object.hasOwn(properties, 'name'))
    values.name = uid === 'loki' ? 'ReCode Loki' : 'ReCode Tempo';
  for (const name of schema.required ?? []) {
    if (values[name] !== undefined) continue;
    if (/uid/i.test(name) || /datasource/i.test(name)) values[name] = uid;
    else if (/name/i.test(name)) values[name] = uid === 'loki' ? 'ReCode Loki' : 'ReCode Tempo';
    else if (properties[name]?.enum?.length > 0) values[name] = properties[name].enum[0];
    else throw new Error(`Unsupported required datasource discovery argument: ${name}`);
  }
  return values;
}

/** Supplies the provisioned dashboard UID to the official read-only dashboard lookup. */
function dashboardArguments(tool) {
  const schema = tool.inputSchema ?? {};
  const properties = schema.properties ?? {};
  const values = {};
  if (Object.hasOwn(properties, 'uid')) values.uid = 'recode-observability';
  for (const name of schema.required ?? []) {
    if (values[name] !== undefined) continue;
    if (/uid|dashboard.?id/i.test(name)) values[name] = 'recode-observability';
    else if (/name/i.test(name)) values[name] = 'ReCode Observability';
    else if (/query|search/i.test(name)) values[name] = 'ReCode Observability';
    else if (properties[name]?.enum?.length > 0) values[name] = properties[name].enum[0];
    else throw new Error(`Unsupported required dashboard lookup argument: ${name}`);
  }
  return values;
}

/** Extracts plain text from the standard MCP tool result envelope for correlation assertions. */
function toolResultText(result) {
  return (result.content ?? [])
    .filter((item) => item.type === 'text' && typeof item.text === 'string')
    .map((item) => item.text)
    .join('\n');
}

/** Connects to the configured Grafana MCP server and returns JSON-RPC responses by request ID. */
function connect() {
  const server = spawn(process.execPath, [bridgePath], { stdio: ['pipe', 'pipe', 'inherit'] });
  let nextId = 0;
  let buffered = '';
  const pending = new Map();
  server.stdout.on('data', (chunk) => {
    buffered += chunk.toString('utf8');
    while (true) {
      const newline = buffered.indexOf('\n');
      if (newline < 0) break;
      const line = buffered.slice(0, newline).trim();
      buffered = buffered.slice(newline + 1);
      if (line.length === 0) continue;
      const response = JSON.parse(line);
      const waiter = pending.get(response.id);
      if (waiter === undefined) continue;
      pending.delete(response.id);
      clearTimeout(waiter.timeout);
      if (response.error !== undefined) waiter.reject(new Error(response.error.message));
      else waiter.resolve(response.result);
    }
  });
  server.once('exit', (code) => {
    for (const waiter of pending.values()) {
      clearTimeout(waiter.timeout);
      waiter.reject(new Error(`Grafana MCP exited before replying (code ${code ?? 'unknown'})`));
    }
    pending.clear();
  });

  /** Sends one MCP JSON-RPC request and rejects when its response does not arrive promptly. */
  function request(method, params) {
    const id = ++nextId;
    return new Promise((resolve, reject) => {
      const timeout = setTimeout(() => {
        pending.delete(id);
        reject(new Error(`Grafana MCP request timed out: ${method}`));
      }, 30_000);
      pending.set(id, { resolve, reject, timeout });
      server.stdin.write(`${JSON.stringify({ jsonrpc: '2.0', id, method, params })}\n`);
    });
  }

  /** Sends one MCP notification without an RPC response ID. */
  function notify(method, params) {
    server.stdin.write(`${JSON.stringify({ jsonrpc: '2.0', method, params })}\n`);
  }

  return { server, request, notify };
}

/** Verifies read-only Loki and Tempo MCP tools and executes one bounded Loki query. */
async function verify() {
  const client = connect();
  try {
    await client.request('initialize', {
      protocolVersion: '2025-03-26',
      capabilities: {},
      clientInfo: { name: 'recode-observability-verifier', version: '0.1.0' },
    });
    client.notify('notifications/initialized', {});
    const listed = await client.request('tools/list', {});
    const tools = listed.tools ?? [];
    const loki = tools.find((tool) => tool.name === 'query_loki_logs');
    const tempo = tools.filter((tool) => /tempo|trace/i.test(tool.name));
    const traceReader = tools.find((tool) => tool.name === 'get_tempo_trace');
    const datasourceReader = tools.find((tool) =>
      /datasource/i.test(tool.name) && /list|get|search/i.test(tool.name) &&
      !/create|delete|update|save/i.test(tool.name),
    );
    const dashboardReader = tools.find((tool) => tool.name === 'get_dashboard_by_uid') ??
      tools.find((tool) =>
        /dashboard/i.test(tool.name) && /get|search|list/i.test(tool.name) &&
        !/create|delete|update|save/i.test(tool.name),
      );
    if (loki === undefined) throw new Error('The read-only Grafana MCP server did not expose query_loki_logs');
    if (tempo.length === 0) throw new Error('The Grafana MCP server did not expose a Tempo/trace query tool');
    if (datasourceReader === undefined) throw new Error('The read-only Grafana MCP server did not expose datasource discovery');
    if (dashboardReader === undefined) throw new Error('The read-only Grafana MCP server did not expose dashboard lookup');
    const writeTools = tools.filter((tool) => /^(create|update|delete|save|remove|write)_/i.test(tool.name));
    if (writeTools.length > 0) throw new Error(`Read-only Grafana MCP exposed mutation tools: ${writeTools.map((tool) => tool.name).join(', ')}`);
    const datasourceResults = [];
    for (const uid of ['loki', 'tempo']) {
      const datasourceResult = await client.request('tools/call', {
        name: datasourceReader.name,
        arguments: datasourceArguments(datasourceReader, uid),
      });
      const datasourceText = toolResultText(datasourceResult);
      if (datasourceResult.isError === true || !datasourceText.toLowerCase().includes(uid))
        throw new Error(
          `Grafana MCP tool ${datasourceReader.name} did not discover ${uid}; schema=${JSON.stringify(datasourceReader.inputSchema)} result=${datasourceText.slice(0, 300)}`,
        );
      datasourceResults.push(uid);
    }
    const dashboard = await client.request('tools/call', {
      name: dashboardReader.name,
      arguments: dashboardArguments(dashboardReader),
    });
    if (dashboard.isError === true || !toolResultText(dashboard).toLowerCase().includes('recode observability'))
      throw new Error('Grafana MCP did not find the provisioned ReCode dashboard');
    const result = await client.request('tools/call', {
      name: loki.name,
      arguments: queryArguments(loki),
    });
    if (result.isError === true) throw new Error('The Grafana MCP Loki query returned an error result');
    const logText = toolResultText(result);
    if (requestedOperationId !== undefined && !logText.includes(requestedOperationId))
      throw new Error('The Loki result did not contain the requested operation ID');

    let traceRead = false;
    if (requestedTraceId !== undefined) {
      if (traceReader === undefined) throw new Error('The read-only Grafana MCP server did not expose get_tempo_trace');
      const trace = await client.request('tools/call', {
        name: traceReader.name,
        arguments: traceArguments(traceReader, requestedTraceId),
      });
      const traceText = toolResultText(trace);
      if (trace.isError === true || !traceText.includes(requestedTraceId))
        throw new Error('The Tempo MCP trace lookup did not return the requested W3C trace ID');
      const expectedSpans = ['rpc.server', 'project.load', 'analysis.scheduler', 'worker.execute', 'decompiler.native'];
      const observedSpans = expectedSpans.filter((spanName) => traceText.includes(spanName));
      const missingSpans = expectedSpans.filter((spanName) => !observedSpans.includes(spanName));
      if (verifyPipelineSpans && missingSpans.length > 0)
        throw new Error(`The Tempo trace is missing expected native operation spans: ${missingSpans.join(', ')}`);
      traceRead = true;
    }
    console.info(JSON.stringify({
      toolCount: tools.length,
      datasources: datasourceResults,
      dashboard: 'recode-observability',
      lokiTool: loki.name,
      tempoTools: tempo.map((tool) => tool.name),
      traceSpans: verifyPipelineSpans
        ? ['rpc.server', 'project.load', 'analysis.scheduler', 'worker.execute', 'decompiler.native']
        : [],
      operationIdFound: requestedOperationId === undefined || logText.includes(requestedOperationId),
      traceIdFound: traceRead,
      querySucceeded: true,
    }));
  } finally {
    client.server.stdin.end();
    await Promise.race([once(client.server, 'exit'), new Promise((resolve) => setTimeout(resolve, 5000))]);
    if (client.server.exitCode === null) client.server.kill();
  }
}

await verify();
