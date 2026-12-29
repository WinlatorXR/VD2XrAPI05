# Automated smoke test for VD2XrAPI05 -analysisMode tooling.
# Uses -no-xr so it needs no headset/runtime and never touches Windows Graphics
# Capture. Checks:
#   - default off creates no %TEMP%\VD2XrAPI05_<pid> folder
#   - -analysisMode creates status.json, manifest.json, events.jsonl
#   - manifest parses from its initial empty state
#   - 7278 mode change and 7728 InputAPI messages appear in status/events
#   - stale dead-PID analysis folders are removed on start
#
# Run from the repository root:
#   powershell -ExecutionPolicy Bypass -File .\test\test_analysis_mode.ps1

param(
    [string]$Exe = (Join-Path $PSScriptRoot "..\bin\x64\Release\VD2XrAPI05.exe")
)

$ErrorActionPreference = "Stop"
$failures = New-Object System.Collections.Generic.List[string]
function Check([bool]$condition, [string]$name) {
    if ($condition) {
        Write-Host "  [PASS] $name"
    } else {
        Write-Host "  [FAIL] $name"
        $failures.Add($name)
    }
}
function Read-JsonFile([string]$path) {
    for ($i = 0; $i -lt 20; ++$i) {
        if (Test-Path -LiteralPath $path) {
            try {
                return (Get-Content -LiteralPath $path -Raw -Encoding UTF8 | ConvertFrom-Json)
            } catch {
                # Atomic rename means a parse failure should be transient; retry.
            }
        }
        Start-Sleep -Milliseconds 150
    }
    return $null
}
function Wait-File([string]$path, [int]$timeoutMs = 5000) {
    $sw = [System.Diagnostics.Stopwatch]::StartNew()
    while ($sw.ElapsedMilliseconds -lt $timeoutMs) {
        if (Test-Path -LiteralPath $path) { return $true }
        Start-Sleep -Milliseconds 100
    }
    return $false
}
function Send-Udp([int]$port, [string]$text) {
    $client = New-Object System.Net.Sockets.UdpClient
    $endpoint = New-Object System.Net.IPEndPoint([System.Net.IPAddress]::Loopback, $port)
    $bytes = [System.Text.Encoding]::ASCII.GetBytes($text)
    [void]$client.Send($bytes, $bytes.Length, $endpoint)
    $client.Close()
}

if (-not (Test-Path -LiteralPath $Exe)) {
    throw "relay exe not found: $Exe"
}
$Exe = (Resolve-Path -LiteralPath $Exe).Path
$temp = [System.IO.Path]::GetTempPath()

Write-Host "Default off:"
$offLog = Join-Path $temp "vdxr_off_test.log"
Remove-Item -LiteralPath $offLog -Force -ErrorAction SilentlyContinue
$off = Start-Process -FilePath $Exe -ArgumentList "-no-xr", "-log", $offLog -PassThru -WindowStyle Hidden
try {
    Start-Sleep -Seconds 1
    $offDir = Join-Path $temp ("VD2XrAPI05_" + $off.Id)
    Check (-not (Test-Path -LiteralPath $offDir)) "no analysis folder without -analysisMode"
    $offText = Get-Content -LiteralPath $offLog -Raw -ErrorAction SilentlyContinue
    Check ($offText -match "frames: request capture disabled") "log says request capture disabled"
    Check ($offText -match "analysis mode: off") "log says analysis mode off"
} finally {
    Stop-Process -Id $off.Id -Force -ErrorAction SilentlyContinue
}

Write-Host "Analysis mode on:"
$stalePid = 999999
$staleDir = Join-Path $temp ("VD2XrAPI05_" + $stalePid)
New-Item -ItemType Directory -Path $staleDir -Force | Out-Null
Set-Content -LiteralPath (Join-Path $staleDir "junk.txt") -Value "stale"

$onLog = Join-Path $temp "vdxr_on_test.log"
Remove-Item -LiteralPath $onLog -Force -ErrorAction SilentlyContinue
$on = Start-Process -FilePath $Exe -ArgumentList "-no-xr", "-analysisMode", "-log", $onLog -PassThru -WindowStyle Hidden
$onDir = Join-Path $temp ("VD2XrAPI05_" + $on.Id)
try {
    Check (Wait-File (Join-Path $onDir "manifest.json")) "manifest.json created"
    Check (Wait-File (Join-Path $onDir "events.jsonl")) "events.jsonl created"
    Check (Wait-File (Join-Path $onDir "status.json")) "status.json created"
    Check (-not (Test-Path -LiteralPath $staleDir)) "stale dead-PID folder removed"

    $manifest = Read-JsonFile (Join-Path $onDir "manifest.json")
    Check ($null -ne $manifest -and $manifest.pid -eq $on.Id) "manifest parses with pid"
    Check ($null -ne $manifest -and $manifest.requests.Count -eq 0) "manifest starts with empty queue"

    Start-Sleep -Milliseconds 400  # let OpenReceivers bind 7278/7728
    Send-Udp 7278 "0 0 1 2 95 88"
    Send-Udp 7728 "K,50,38"
    Send-Udp 7728 "M,1,0,0,0,0"
    Start-Sleep -Milliseconds 1200

    $status = Read-JsonFile (Join-Path $onDir "status.json")
    Check ($null -ne $status -and $status.schema -eq 1) "status schema 1"
    Check ($null -ne $status -and $status.no_xr -eq $true) "status no_xr"
    Check ($null -ne $status -and $status.modes.mode_3d -eq 2) "status mode_3d reflects 7278"
    Check ($null -ne $status -and $status.modes.fov_x -eq 95 -and $status.modes.fov_y -eq 88) "status fov reflects 7278"
    Check ($null -ne $status -and $status.input.last_raw -eq "M,1,0,0,0,0") "status last InputAPI message"
    Check ($null -ne $status -and $status.capture.main.active -eq $false) "status capture main inactive in no-xr"
    Check ($null -ne $status -and $status.frames.total -eq 0) "status frame queue empty"

    $events = @(Get-Content -LiteralPath (Join-Path $onDir "events.jsonl") -Encoding UTF8)
    $eventNames = @()
    $eventsOk = $true
    foreach ($line in $events) {
        try {
            $eventNames += ($line | ConvertFrom-Json).event
        } catch {
            $eventsOk = $false
        }
    }
    Check $eventsOk "every events.jsonl line parses"
    Check ($eventNames -contains "analysis_started") "event analysis_started"
    Check ($eventNames -contains "mode_change") "event mode_change"
    Check ($eventNames -contains "input_api") "event input_api"

    $onText = Get-Content -LiteralPath $onLog -Raw -ErrorAction SilentlyContinue
    Check ($onText -match "analysis mode: ON") "log says analysis mode ON"
    Check ($onText -match "removed stale folder") "log reports stale folder cleanup"
} finally {
    Stop-Process -Id $on.Id -Force -ErrorAction SilentlyContinue
    Start-Sleep -Milliseconds 300
    Remove-Item -LiteralPath $onDir -Recurse -Force -ErrorAction SilentlyContinue
    Remove-Item -LiteralPath $staleDir -Recurse -Force -ErrorAction SilentlyContinue
}

if ($failures.Count -gt 0) {
    Write-Host ""
    Write-Host ("FAILED: " + $failures.Count + " check(s): " + ($failures -join "; "))
    exit 1
}
Write-Host ""
Write-Host "All analysis-mode checks passed."
exit 0
