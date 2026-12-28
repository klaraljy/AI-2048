[CmdletBinding()]
param(
  [ValidateSet('both', 'windows-release', 'windows-debug')]
  [string]$Config = 'both'
)

$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path

$tools = [ordered]@{
  cmake       = 'D:\Codex Tools\CMake\cmake-3.31.6-windows-x86_64\bin\cmake.exe'
  ctest       = 'D:\Codex Tools\CMake\cmake-3.31.6-windows-x86_64\bin\ctest.exe'
  clangFormat = 'D:\Codex Tools\LLVM\bin\clang-format.exe'
  clangTidy   = 'D:\Codex Tools\LLVM\bin\clang-tidy.exe'
  gxx         = 'D:\Codex Tools\Tools\mingw1310_64\bin\g++.exe'
  node        = 'F:\Program Files\nodejs\node.exe'
}

foreach ($entry in $tools.GetEnumerator()) {
  if (-not (Test-Path -LiteralPath $entry.Value -PathType Leaf)) {
    throw "Missing required tool: $($entry.Key) -> $($entry.Value)"
  }
}

function Invoke-Checked {
  param(
    [Parameter(Mandatory = $true)][string]$FilePath,
    [Parameter(Mandatory = $true)][string[]]$Arguments,
    [Parameter(Mandatory = $true)][string]$Label
  )

  & $FilePath @Arguments
  $code = $LASTEXITCODE
  if ($code -ne 0) {
    throw "$Label failed with exit code $code"
  }
}

function Get-FirstPartySources {
  $files = foreach ($dir in @((Join-Path $root 'src'), (Join-Path $root 'tests'))) {
    if (Test-Path -LiteralPath $dir) {
      Get-ChildItem -LiteralPath $dir -Recurse -File |
        Where-Object {
          ($_.Extension -eq '.cpp' -or $_.Extension -eq '.h') -and
          ($_.FullName -notmatch '\\negative\\')
        }
    }
  }
  return @($files | Sort-Object FullName)
}

function Test-ExpectedFailure {
  param(
    [Parameter(Mandatory = $true)][string]$Name,
    [Parameter(Mandatory = $true)][scriptblock]$Action
  )

  & $Action
  $code = $LASTEXITCODE
  if ($code -eq 0) {
    throw "Negative self-test did not fail: $Name"
  }
  Write-Host "PASS [negative] $Name was rejected (exit $code)"
}

Push-Location $root
try {
  Write-Host '=== KIT gate: tool versions ==='
  Invoke-Checked $tools.cmake @('--version') 'cmake --version'
  Invoke-Checked $tools.gxx @('--version') 'g++ --version'
  Invoke-Checked $tools.clangFormat @('--version') 'clang-format --version'
  Invoke-Checked $tools.clangTidy @('--version') 'clang-tidy --version'
  Invoke-Checked $tools.node @('--version') 'node --version'

  $sources = Get-FirstPartySources
  if ($sources.Count -eq 0) {
    throw 'No first-party source files found under src/ or tests/'
  }

  Write-Host '=== KIT gate: clang-format check ==='
  foreach ($file in $sources) {
    $relative = [System.IO.Path]::GetRelativePath($root, $file.FullName)
    Invoke-Checked $tools.clangFormat @('--dry-run', '--Werror', '--style=file', $file.FullName) "format check $relative"
  }
  Write-Host "PASS [format] $($sources.Count) first-party files"

  Write-Host '=== KIT gate: Android web asset sync ==='
  & (Join-Path $PSScriptRoot 'sync-web-assets.ps1') -Check
  if ($LASTEXITCODE -ne 0) {
    throw 'Android web assets are out of sync with web/'
  }

  Write-Host '=== KIT gate: frontend syntax / Node tests ==='
  & (Join-Path $PSScriptRoot 'web-check.ps1') -Node $tools.node
  if ($LASTEXITCODE -ne 0) {
    throw 'Frontend web checks failed'
  }

  $presets = if ($Config -eq 'both') { @('windows-debug', 'windows-release') } else { @($Config) }

  foreach ($preset in $presets) {
    Write-Host "=== KIT gate: configure/build/test $preset ==="
    Invoke-Checked $tools.cmake @('--preset', $preset) "configure $preset"
    Invoke-Checked $tools.cmake @('--build', '--preset', $preset) "build $preset"
    Invoke-Checked $tools.ctest @('--preset', $preset, '--no-tests=error') "ctest $preset"
  }

  $tidyPreset = if ($Config -eq 'both') { 'windows-release' } else { $Config }
  $compileDbDir = Join-Path $root (Join-Path 'build' $tidyPreset)
  Write-Host "=== KIT gate: clang-tidy ($tidyPreset compile_commands) ==="
  # The upstream monolith is included by this bridge and built with -w; don't run our tidy
  # checks over third-party code. The bridge's small first-party wrapper is format-checked.
  # The desktop launcher is Win32 glue: the MSVC-built clang-tidy cannot parse MinGW's
  # windows.h/shellapi.h; it is still clang-format checked and built/tested as a GUI target.
  foreach ($file in $sources | Where-Object {
      $_.Extension -eq '.cpp' -and $_.Name -ne 'tdl2048_upstream_bridge.cpp' -and
      $_.FullName -notlike '*\src\desktop\launcher.cpp'
    }) {
    $relative = [System.IO.Path]::GetRelativePath($root, $file.FullName)
    $tidyConfig = if ($relative.StartsWith('tests\')) { 'tests\.clang-tidy' } else { '.clang-tidy' }
    # clang-tidy 19.1.0 is MSVC-built and needs to parse the MinGW GCC compile DB.
    Invoke-Checked $tools.clangTidy @(
      '--config-file', $tidyConfig,
      '-p', $compileDbDir,
      '--quiet',
      '--extra-arg-before=--driver-mode=g++',
      '--extra-arg-before=--target=x86_64-w64-mingw32',
      $file.FullName
    ) "clang-tidy $relative"
    Write-Host "PASS [tidy] $relative"
  }

  Write-Host '=== KIT negative self-tests (each must fail) ==='
  $badFormat = Join-Path $root 'tests\kit\negative\bad_format.cpp'
  $badWarning = Join-Path $root 'tests\kit\negative\bad_warning.cpp'
  $badTidy = Join-Path $root 'tests\kit\negative\bad_tidy.cpp'

  Test-ExpectedFailure 'bad_format.cpp (clang-format --Werror)' {
    & $tools.clangFormat --dry-run --Werror --style=file $badFormat
  }

  Test-ExpectedFailure 'bad_warning.cpp (GCC -Werror)' {
    & $tools.gxx -std=c++20 -fsyntax-only -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion -Werror $badWarning
  }

  Test-ExpectedFailure 'bad_tidy.cpp (clang-tidy warnings-as-errors)' {
    & $tools.clangTidy '--config-file=.clang-tidy' '--quiet' $badTidy -- -std=c++20 -x c++
  }

  Test-ExpectedFailure 'zero matching tests (ctest --no-tests=error)' {
    & $tools.ctest --preset $tidyPreset -R '^AI2048_KIT_NO_SUCH_TEST$' --no-tests=error
  }

  Write-Host 'KIT gate: PASS'
}
finally {
  Pop-Location
}

# Expected-failure self-tests leave a non-zero native exit code behind.
# The gate itself has completed successfully at this point.
$global:LASTEXITCODE = 0
