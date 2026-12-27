# Create the Desktop shortcut "AI-2048-2.lnk" with the same icon file as AI-2048.
# ASCII-only for Windows PowerShell 5.1 compatibility.

param(
  [string]$Desktop = [Environment]::GetFolderPath('Desktop')
)

$ErrorActionPreference = 'Stop'
$repoRoot = Split-Path -Parent $PSScriptRoot
$target = Join-Path $repoRoot 'start-ai2048-2.bat'
$icon = Join-Path $repoRoot 'assets\icon\ai2048.ico'
$linkPath = Join-Path $Desktop 'AI-2048-2.lnk'

if (-not (Test-Path -LiteralPath $target)) { throw "Not found: $target" }
if (-not (Test-Path -LiteralPath $icon)) { throw "Icon not found: $icon" }

$shell = New-Object -ComObject WScript.Shell
$shortcut = $shell.CreateShortcut($linkPath)
$shortcut.TargetPath = "$env:SystemRoot\System32\cmd.exe"
$shortcut.Arguments = '/c "' + $target + '"'
$shortcut.WorkingDirectory = $repoRoot
$shortcut.IconLocation = "$icon,0"
$shortcut.Description = 'AI-2048-2 -- play against the C++ engine'
$shortcut.WindowStyle = 1
$shortcut.Save()

$check = $shell.CreateShortcut($linkPath)
Write-Host "Shortcut created: $linkPath"
Write-Host "  target : $($check.TargetPath) $($check.Arguments)"
Write-Host "  workdir: $($check.WorkingDirectory)"
Write-Host "  icon   : $($check.IconLocation)"
