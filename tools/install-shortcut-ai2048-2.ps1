# Create the Desktop shortcut "AI-2048-2.lnk" for the GUI launcher; its icon is embedded.
# ASCII-only for Windows PowerShell 5.1 compatibility.

param(
  [string]$Desktop = [Environment]::GetFolderPath('Desktop'),
  [string]$Launcher = ''
)

$ErrorActionPreference = 'Stop'
$repoRoot = Split-Path -Parent $PSScriptRoot
$target = if ($Launcher -ne '') { $Launcher } else { Join-Path $repoRoot 'build\windows-release\AI-2048-2.exe' }
$linkPath = Join-Path $Desktop 'AI-2048-2.lnk'

if (-not (Test-Path -LiteralPath $target)) { throw "Not found: $target" }

$shell = New-Object -ComObject WScript.Shell
$shortcut = $shell.CreateShortcut($linkPath)
$shortcut.TargetPath = $target
$shortcut.Arguments = ''
$shortcut.WorkingDirectory = Split-Path -Parent $target
$shortcut.IconLocation = "$target,0"
$shortcut.Description = 'AI-2048-2 -- desktop launcher for the C++ engine'
$shortcut.WindowStyle = 1
$shortcut.Save()

$check = $shell.CreateShortcut($linkPath)
Write-Host "Shortcut created: $linkPath"
Write-Host "  target : $($check.TargetPath) $($check.Arguments)"
Write-Host "  workdir: $($check.WorkingDirectory)"
Write-Host "  icon   : $($check.IconLocation)"
