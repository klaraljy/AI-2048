param(
  [string]$Node = 'F:\Program Files\nodejs\node.exe'
)

$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path

if (-not (Test-Path -LiteralPath $Node -PathType Leaf)) {
  throw "Missing Node.js executable: $Node"
}

Push-Location $root
try {
  Write-Host '=== web gate: node version ==='
  & $Node @('--version')
  if ($LASTEXITCODE -ne 0) {
    throw 'node --version failed'
  }

  $scripts = @(Get-ChildItem -LiteralPath (Join-Path $root 'web\js') -File -Filter '*.js' | Sort-Object Name)
  if ($scripts.Count -eq 0) {
    throw 'No browser JavaScript files found under web\js'
  }
  foreach ($script in $scripts) {
    & $Node @('--check', $script.FullName)
    if ($LASTEXITCODE -ne 0) {
      throw "JavaScript syntax check failed: $($script.Name)"
    }
  }
  Write-Host "PASS [web-syntax] $($scripts.Count) browser scripts"

  $negative = Join-Path $root 'tests\kit\negative\bad_syntax.js'
  & $Node @('--check', $negative) *> $null
  $negativeCode = $LASTEXITCODE
  if ($negativeCode -eq 0) {
    throw 'Negative self-test did not fail: bad_syntax.js'
  }
  Write-Host "PASS [web-negative] bad_syntax.js was rejected (exit $negativeCode)"

  $tests = @(Get-ChildItem -LiteralPath (Join-Path $root 'tests') -File -Filter '*.test.mjs' | Sort-Object Name)
  if ($tests.Count -eq 0) {
    throw 'No frontend Node tests found under tests\*.test.mjs'
  }
  foreach ($test in $tests) {
    Write-Host "=== web test: $($test.Name) ==="
    & $Node @($test.FullName)
    if ($LASTEXITCODE -ne 0) {
      throw "Frontend test failed: $($test.Name)"
    }
  }
  Write-Host "PASS [web-tests] $($tests.Count) test files"
} finally {
  Pop-Location
}

# The negative syntax fixture intentionally leaves a non-zero native exit code.
$global:LASTEXITCODE = 0
