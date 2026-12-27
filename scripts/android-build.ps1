param(
  [switch]$Online,
  [ValidateSet('debug', 'release')]
  [string]$Variant = 'debug'
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$env:JAVA_HOME = 'D:\Codex Tools\jdk-21'
$env:GRADLE_USER_HOME = 'D:\Codex Tools\gradle-home'

& (Join-Path $PSScriptRoot 'sync-web-assets.ps1') -Check
if ($LASTEXITCODE -ne 0) {
  throw 'Android web assets are out of sync with web/'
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
