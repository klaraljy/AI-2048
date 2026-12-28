param(
  [switch]$Online,
  [ValidateSet('debug', 'release')]
  [string]$Variant = 'debug',
  [string]$TdlWeights = ''
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$env:JAVA_HOME = 'D:\Codex Tools\jdk-21'
$env:GRADLE_USER_HOME = 'D:\Codex Tools\gradle-home'

& (Join-Path $PSScriptRoot 'sync-web-assets.ps1') -Check
if ($LASTEXITCODE -ne 0) {
  throw 'Android web assets are out of sync with web/'
}

$weightsAsset = Join-Path $root 'android\app\src\main\assets\weights\4x6patt-q8-b16.bin'
if ($TdlWeights -ne '') {
  if (-not (Test-Path -LiteralPath $TdlWeights)) {
    throw "TDL weights file not found: $TdlWeights"
  }
  New-Item -ItemType Directory -Path (Split-Path -Parent $weightsAsset) -Force | Out-Null
  Copy-Item -LiteralPath $TdlWeights -Destination $weightsAsset -Force
  Write-Host "TDL weights asset: $TdlWeights -> $weightsAsset"
}
if (Test-Path -LiteralPath $weightsAsset) {
  Write-Host ("TDL weights SHA256: {0}" -f (Get-FileHash -LiteralPath $weightsAsset -Algorithm SHA256).Hash.ToLowerInvariant())
} else {
  Write-Warning 'TDL weights asset is absent; Android will use the first-party Policy fallback for standard/easy/hard.'
}

$task = if ($Variant -eq 'debug') { ':app:assembleDebug' } else { ':app:assembleRelease' }
$arguments = @('--no-daemon', '--console=plain', $task)
if (-not $Online) {
  $arguments = @('--offline') + $arguments
}

Push-Location (Join-Path $root 'android')
try {
  & '.\gradlew.bat' @arguments
  if ($LASTEXITCODE -ne 0) {
    throw "Gradle failed with exit code $LASTEXITCODE"
  }
} finally {
  Pop-Location
}
