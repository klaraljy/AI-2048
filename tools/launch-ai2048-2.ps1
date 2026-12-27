# Start the new C++ host with the preserved user-designed web UI and open the default browser.
# ASCII-only so Windows PowerShell 5.1 reads it safely regardless of code page.

param(
  [switch]$NoBrowser
)

$ErrorActionPreference = 'Stop'

$root = Split-Path -Parent $PSScriptRoot
$hostExe = Join-Path $root 'build\windows-release\ai2048-host.exe'
$webRoot = Join-Path $root 'web'
$weights = if ($env:AI2048_WEIGHTS) { $env:AI2048_WEIGHTS } else { 'E:\DeepSeekProjects\_tmp\AI-2048-2\downloads\4x6patt.w' }

if (-not (Test-Path -LiteralPath $hostExe -PathType Leaf)) {
  throw "Host not found: $hostExe. Build windows-release first."
}
if (-not (Test-Path -LiteralPath $webRoot -PathType Container)) {
  throw "Web root not found: $webRoot"
}

function Test-PortFree([int]$port) {
  $listener = [System.Net.Sockets.TcpListener]::new([System.Net.IPAddress]::Loopback, $port)
  try {
    $listener.Start()
    return $true
  } catch {
    return $false
  } finally {
    $listener.Stop()
  }
}

$startPort = if ($env:AI2048_PORT) { [int]$env:AI2048_PORT } else { 47800 }
$port = $startPort
while (-not (Test-PortFree $port) -and $port -lt ($startPort + 30)) {
  $port++
}
if (-not (Test-PortFree $port)) {
  throw "No free loopback port near $startPort"
}

$arguments = @(
  '--port', "$port",
  '--web-root', "`"$webRoot`""
)
if (Test-Path -LiteralPath $weights -PathType Leaf) {
  $arguments += @('--weights', "`"$weights`"")
} else {
  Write-Host "Weights not found: $weights (standard AI will show an explicit unavailable error)."
}

$url = "http://127.0.0.1:$port/"
$hostProcess = Start-Process -FilePath $hostExe -ArgumentList $arguments -WorkingDirectory $root -PassThru -NoNewWindow
try {
  $ready = $false
  for ($attempt = 0; $attempt -lt 80 -and -not $hostProcess.HasExited; $attempt++) {
    try {
      $client = [System.Net.Sockets.TcpClient]::new()
      try {
        $client.Connect('127.0.0.1', $port)
        $ready = $true
        break
      } finally {
        $client.Dispose()
      }
    } catch {
      Start-Sleep -Milliseconds 125
    }
  }
  if (-not $ready) {
    throw 'ai2048-host did not start listening.'
  }
  Write-Host ''
  Write-Host "AI-2048-2 is running at $url"
  Write-Host 'Keep this window open. Close it or press Ctrl+C to stop.'
  if (-not $NoBrowser) {
    Start-Process -FilePath $url
  }
  $hostProcess.WaitForExit()
} finally {
  if ($hostProcess -and -not $hostProcess.HasExited) {
    Stop-Process -Id $hostProcess.Id -Force -ErrorAction SilentlyContinue
  }
}
