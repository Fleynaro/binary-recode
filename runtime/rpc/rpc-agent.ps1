param(
    [Parameter(Position = 0, Mandatory = $true)]
    [string]$Mode,
    [Parameter(ValueFromRemainingArguments = $true)]
    [string[]]$Remaining
)

$ErrorActionPreference = 'Stop'
$apiPath = Join-Path $PSScriptRoot 'API.md'

## Returns the configured per-user directory containing backend instance manifests.
function Get-DiscoveryDirectory {
    if (-not [string]::IsNullOrWhiteSpace($env:RECODE_RPC_DISCOVERY_DIR)) {
        return $env:RECODE_RPC_DISCOVERY_DIR
    }
    if ([string]::IsNullOrWhiteSpace($env:LOCALAPPDATA)) {
        throw 'LOCALAPPDATA is unavailable; set RECODE_RPC_DISCOVERY_DIR to the backend discovery directory.'
    }
    return Join-Path $env:LOCALAPPDATA 'ReCode\runtime-rpc'
}

## Creates an IPv4/IPv6-safe URL for one discovered backend endpoint.
function Get-EndpointUrl {
    param([Parameter(Mandatory = $true)]$Manifest, [Parameter(Mandatory = $true)][string]$Path)
    $hostName = [string]$Manifest.host
    if ($hostName.Contains(':') -and -not $hostName.StartsWith('[')) {
        $hostName = "[$hostName]"
    }
    return "http://${hostName}:$($Manifest.port)$Path"
}

## Loads all instance manifests in a stable order and probes their local health endpoints.
function Get-Instances {
    $directory = Get-DiscoveryDirectory
    if (-not (Test-Path -LiteralPath $directory -PathType Container)) {
        return @()
    }
    $instances = @()
    foreach ($file in (Get-ChildItem -LiteralPath $directory -Filter '*.json' -File | Sort-Object Name)) {
        try {
            $manifest = Get-Content -LiteralPath $file.FullName -Raw -Encoding UTF8 | ConvertFrom-Json
            if ($manifest.protocolVersion -ne 1 -or [string]::IsNullOrWhiteSpace([string]$manifest.instanceId)) {
                continue
            }
            $manifest | Add-Member -NotePropertyName manifestPath -NotePropertyValue $file.FullName -Force
            $manifest | Add-Member -NotePropertyName status -NotePropertyValue 'stale' -Force
            try {
                $health = Invoke-RestMethod -Uri (Get-EndpointUrl $manifest '/health') -Method Get -TimeoutSec 2
                if ($health.status -eq 'ready' -and $health.instanceId -eq $manifest.instanceId) {
                    $manifest.status = 'live'
                }
            } catch {
                try {
                    $owner = Get-Process -Id ([int]$manifest.pid) -ErrorAction Stop
                    $expectedProcessName = if ([string]::IsNullOrWhiteSpace([string]$manifest.processName)) {
                        'recode-backend'
                    } else {
                        [string]$manifest.processName
                    }
                    if ($owner.ProcessName -eq $expectedProcessName) {
                        $manifest.status = 'unresponsive'
                    } else {
                        Remove-Item -LiteralPath $file.FullName -Force
                        continue
                    }
                } catch {
                    Remove-Item -LiteralPath $file.FullName -Force -ErrorAction SilentlyContinue
                    continue
                }
            }
            $instances += $manifest
        } catch {
            [Console]::Error.WriteLine("Ignored unreadable discovery record: $($file.Name)")
        }
    }
    return $instances
}

## Prints discovered instances without exposing their bearer credentials.
function Show-Instances {
    $instances = @(Get-Instances)
    if ($instances.Count -eq 0) {
        Write-Output 'No ReCode runtime RPC instances were discovered.'
        return
    }
    Write-Output 'INDEX  STATUS        INSTANCE ID                         PID     ENDPOINT                         WORKTREE'
    for ($index = 0; $index -lt $instances.Count; $index++) {
        $instance = $instances[$index]
        $endpoint = Get-EndpointUrl $instance '/rpc'
        Write-Output ('{0,-6} {1,-13} {2,-36} {3,-7} {4,-32} {5}' -f ($index + 1), $instance.status,
            $instance.instanceId, $instance.pid, $endpoint, $instance.worktree)
    }
    Write-Output "API reference: $apiPath"
}

## Reads one UTF-8 JSON params object from a path that is safe to pass through cmd.exe.
function Read-ParamsFile {
    param([Parameter(Mandatory = $true)][string]$Path)
    if (-not (Test-Path -LiteralPath $Path -PathType Leaf)) {
        throw "JSON params file was not found: $Path"
    }
    return Get-Content -LiteralPath $Path -Raw -Encoding UTF8
}

## Decodes UTF-8 JSON params from base64 to avoid Windows command-line quote stripping.
function Decode-ParamsBase64 {
    param([Parameter(Mandatory = $true)][string]$Encoded)
    try {
        $bytes = [Convert]::FromBase64String($Encoded)
        return [System.Text.Encoding]::UTF8.GetString($bytes)
    } catch {
        throw 'The params argument is not valid base64-encoded UTF-8 JSON.'
    }
}

## Sends one telemetry-correlated JSON-RPC request to the explicitly selected live instance.
function Send-RpcRequest {
    param([Parameter(Mandatory = $true)][string[]]$RequestArguments)
    if ($RequestArguments.Count -lt 2 -or $RequestArguments.Count -gt 3) {
        throw 'Usage: rpc-agent.bat call <instance-id> <method> [params-json]'
    }
    $instanceId = $RequestArguments[0]
    $method = $RequestArguments[1]
    $paramsJson = if ($RequestArguments.Count -eq 3) { $RequestArguments[2] } else { '{}' }
    $instance = @(Get-Instances | Where-Object { $_.instanceId -eq $instanceId }) | Select-Object -First 1
    if ($null -eq $instance) {
        throw "Backend instance '$instanceId' was not found. Run 'rpc-agent.bat discover' and use a listed instance ID."
    }
    if ($instance.status -ne 'live') {
        throw "Backend instance '$instanceId' is stale or unreachable; select a live instance from discovery."
    }
    if ([string]::IsNullOrWhiteSpace($instance.authToken)) {
        throw "Backend instance '$instanceId' has no local RPC credential; restart the backend to republish discovery."
    }

    $params = $paramsJson | ConvertFrom-Json
    if ($null -eq $params -or $params -is [System.Array] -or $params -isnot [pscustomobject]) {
        throw 'RPC params must be a JSON object. Use {} when a method has no parameters.'
    }
    $operationId = 'op_' + [guid]::NewGuid().ToString('N')
    # This direct client does not export a client span, so let the backend create a visible root span.
    $metadata = [pscustomobject]@{
        operation_id = $operationId
    }
    $params | Add-Member -NotePropertyName __recode -NotePropertyValue $metadata -Force
    $request = [pscustomobject]@{
        jsonrpc = '2.0'
        id = [guid]::NewGuid().ToString('N')
        method = $method
        params = $params
    }
    $body = $request | ConvertTo-Json -Depth 100 -Compress
    $uri = Get-EndpointUrl $instance '/rpc'

    Add-Type -AssemblyName System.Net.Http
    $client = [System.Net.Http.HttpClient]::new()
    if ($method -eq 'project/migrate') {
        # Large source archives are imported synchronously; leave enough time for extraction and projection on large projects.
        $client.Timeout = [TimeSpan]::FromMinutes(90)
    }
    try {
        $message = [System.Net.Http.HttpRequestMessage]::new([System.Net.Http.HttpMethod]::Post, $uri)
        $message.Headers.Authorization = [System.Net.Http.Headers.AuthenticationHeaderValue]::new(
            'Bearer', [string]$instance.authToken)
        $message.Content = [System.Net.Http.StringContent]::new($body, [System.Text.Encoding]::UTF8, 'application/json')
        $response = $client.SendAsync($message).GetAwaiter().GetResult()
        $responseBody = $response.Content.ReadAsStringAsync().GetAwaiter().GetResult()
        if (-not $response.IsSuccessStatusCode) {
            throw "HTTP $([int]$response.StatusCode) $($response.ReasonPhrase): $responseBody"
        }
        $rpcResponse = $responseBody | ConvertFrom-Json
        if ($null -ne $rpcResponse.recode) {
            $operationId = [string]$rpcResponse.recode.operation_id
            $traceId = [string]$rpcResponse.recode.trace_id
        }
        Write-Output "operation_id: $operationId"
        Write-Output "trace_id: $traceId"
        Write-Output ($rpcResponse | ConvertTo-Json -Depth 100)
        if ($null -ne $rpcResponse.error) {
            throw "JSON-RPC $($rpcResponse.error.code): $($rpcResponse.error.message)"
        }
    } catch {
        throw "RPC request failed with operation_id=$operationId trace_id=${traceId}: $($_.Exception.Message)"
    } finally {
        $client.Dispose()
    }
}

try {
    switch ($Mode.ToLowerInvariant()) {
        'discover' { Show-Instances; exit 0 }
        'call' { Send-RpcRequest -RequestArguments $Remaining; exit 0 }
        'call-file' {
            if ($Remaining.Count -ne 3) {
                throw 'Usage: rpc-agent.bat call-file <instance-id> <method> <params-json-file>'
            }
            $params = Read-ParamsFile -Path $Remaining[2]
            Send-RpcRequest -RequestArguments @($Remaining[0], $Remaining[1], $params)
            exit 0
        }
        'call-base64' {
            if ($Remaining.Count -ne 3) {
                throw 'Usage: rpc-agent.bat call-base64 <instance-id> <method> <params-json-base64>'
            }
            $params = Decode-ParamsBase64 -Encoded $Remaining[2]
            Send-RpcRequest -RequestArguments @($Remaining[0], $Remaining[1], $params)
            exit 0
        }
        'encode-file' {
            if ($Remaining.Count -ne 1) {
                throw 'Usage: rpc-agent.bat encode-file <params-json-file>'
            }
            $params = Read-ParamsFile -Path $Remaining[0]
            Write-Output ([Convert]::ToBase64String([System.Text.Encoding]::UTF8.GetBytes($params)))
            exit 0
        }
        'api' {
            Write-Output "Runtime JSON-RPC API reference: $apiPath"
            Get-Content -LiteralPath $apiPath -Raw -Encoding UTF8
            exit 0
        }
        'methods' {
            Write-Output "Runtime JSON-RPC methods are documented in: $apiPath"
            Get-Content -LiteralPath $apiPath -Raw -Encoding UTF8
            exit 0
        }
        default {
            throw "Unknown command '$Mode'. Use: discover | call <instance-id> <method> [params-json] | call-file <instance-id> <method> <file> | call-base64 <instance-id> <method> <base64> | encode-file <file> | api"
        }
    }
} catch {
    [Console]::Error.WriteLine($_.Exception.Message)
    exit 1
}
