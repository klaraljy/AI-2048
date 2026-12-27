param(
  [switch]$Check
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$source = Join-Path $root 'web'
$assets = Join-Path $root 'android\app\src\main\assets\web'
$manifestPath = Join-Path $root 'android\app\src\main\assets\web-manifest.json'
$utf8 = [System.Text.UTF8Encoding]::new($false)
$files = Get-ChildItem -LiteralPath $source -Recurse -File | Sort-Object FullName
$entries = @()
$wanted = @{}
$failed = $false

if (-not $Check) {
  New-Item -ItemType Directory -Path $assets -Force | Out-Null
}

foreach ($file in $files) {
  $relative = [System.IO.Path]::GetRelativePath($source, $file.FullName).Replace('\', '/')
  $hash = (Get-FileHash -LiteralPath $file.FullName -Algorithm SHA256).Hash.ToLowerInvariant()
  $target = Join-Path $assets $relative
  $wanted[$relative] = $true
  if ($Check) {
    if (-not (Test-Path -LiteralPath $target -PathType Leaf)) {
      Write-Host "MISSING $relative"
      $failed = $true
      continue
    }
    $targetHash = (Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash.ToLowerInvariant()
    if ($targetHash -ne $hash) {
      Write-Host "MISMATCH $relative"
      $failed = $true
      continue
    }
  } else {
    $parent = Split-Path -Parent $target
    if (-not (Test-Path -LiteralPath $parent)) {
      New-Item -ItemType Directory -Path $parent -Force | Out-Null
    }
    [System.IO.File]::Copy($file.FullName, $target, $true)
  }
  $entries += [ordered]@{ path = $relative; sha256 = $hash; bytes = $file.Length }
}

if (-not $Check) {
  # The Android asset folder is generated; mirror exactly so removed UI files do not linger.
  if (Test-Path -LiteralPath $assets) {
    foreach ($existing in (Get-ChildItem -LiteralPath $assets -Recurse -File)) {
      $relative = [System.IO.Path]::GetRelativePath($assets, $existing.FullName).Replace('\', '/')
      if (-not $wanted.ContainsKey($relative)) {
        Remove-Item -LiteralPath $existing.FullName -Force
        Write-Host "removed stale $relative"
      }
    }
  }
}

if ($Check) {
  if (-not (Test-Path -LiteralPath $manifestPath -PathType Leaf)) {
    Write-Host 'MISSING web-manifest.json'
    $failed = $true
  } else {
    $manifest = Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json
    $recorded = @($manifest.files | ForEach-Object { "$($_.path):$($_.sha256):$($_.bytes)" }) -join '|'
    $actual = @($entries | ForEach-Object { "$($_.path):$($_.sha256):$($_.bytes)" }) -join '|'
    if ($recorded -ne $actual) {
      Write-Host 'MISMATCH web-manifest.json'
      $failed = $true
    }
  }
  if (Test-Path -LiteralPath $assets) {
    $extras = @(Get-ChildItem -LiteralPath $assets -Recurse -File | Where-Object {
      -not $wanted.ContainsKey([System.IO.Path]::GetRelativePath($assets, $_.FullName).Replace('\', '/'))
    })
    if ($extras.Count -gt 0) {
      Write-Host "EXTRA files: $($extras.Count)"
      $failed = $true
    }
  }
  if ($failed) {
    Write-Host 'web assets are NOT in sync. Run scripts/sync-web-assets.ps1.'
    exit 1
  }
  Write-Host "PASS web assets match source ($($entries.Count) files)"
  exit 0
}

$manifest = [ordered]@{
  source = 'web/'
  generatedBy = 'scripts/sync-web-assets.ps1'
  files = @($entries)
}
$json = ($manifest | ConvertTo-Json -Depth 6) + "`n"
[System.IO.File]::WriteAllText($manifestPath, $json, $utf8)
Write-Host "synced $($entries.Count) web assets and wrote web-manifest.json"
