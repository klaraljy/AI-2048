param(
  [Parameter(Mandatory = $true)]
  [string]$Output,
  [Parameter(Mandatory = $true)]
  [string]$Weights,
  [switch]$Zip
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$hostExe = Join-Path $root 'build\windows-release\ai2048-host.exe'
$launcher = Join-Path $root 'build\windows-release\AI-2048-2.exe'
$web = Join-Path $root 'web'

foreach ($file in @($hostExe, $launcher, $Weights)) {
  if (-not (Test-Path -LiteralPath $file -PathType Leaf)) {
    throw "Missing desktop package input: $file"
  }
}
if (-not (Test-Path -LiteralPath $web -PathType Container)) {
  throw "Missing web assets: $web"
}

if (Test-Path -LiteralPath $Output) {
  Remove-Item -LiteralPath $Output -Recurse -Force
}
New-Item -ItemType Directory -Path $Output -Force | Out-Null
Copy-Item -LiteralPath $launcher -Destination $Output
Copy-Item -LiteralPath $hostExe -Destination $Output
Copy-Item -LiteralPath $web -Destination (Join-Path $Output 'web') -Recurse
$weightsDir = Join-Path $Output 'weights'
New-Item -ItemType Directory -Path $weightsDir -Force | Out-Null
$weightsName = Split-Path -Leaf $Weights
Copy-Item -LiteralPath $Weights -Destination (Join-Path $weightsDir $weightsName)

@"
AI-2048-2 desktop (standard 4x4 + Creative Workshop)

Double-click AI-2048-2.exe. It starts the C++ engine hidden and opens the game in the
default browser; a tray icon lets you reopen the game or exit cleanly. There is no console
window. The launcher uses web/ and weights/ next to itself.
The top mode bar switches between "4x4" (standard C++ rules and the existing AI) and
"Creative Workshop" (standalone pure-JS modes with no move AI).
Bundled weights: weights/$weightsName.
Set AI2048_WEIGHTS to override the weight file. The launcher prefers a full 4x6patt.w over
the compact 4x6patt-q8-b16.bin when both are present.
"@ | Set-Content -LiteralPath (Join-Path $Output 'README.txt') -Encoding utf8

$size = (Get-ChildItem -LiteralPath $Output -Recurse -File | Measure-Object Length -Sum).Sum
Write-Host "Desktop package written to $Output ($size bytes)"

if ($Zip) {
  $zipPath = "$Output.zip"
  if (Test-Path -LiteralPath $zipPath) {
    Remove-Item -LiteralPath $zipPath -Force
  }
  Compress-Archive -Path (Join-Path $Output '*') -DestinationPath $zipPath -CompressionLevel Optimal
  Write-Host "Desktop zip written to $zipPath ($((Get-Item -LiteralPath $zipPath).Length) bytes)"
}
