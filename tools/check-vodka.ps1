param(
    [string] $Mods = 'D:\GTA VI\VODKA\mods',
    [string] $Asi = (Join-Path $PSScriptRoot '..\build\ChallengeCoach.asi')
)
# Inspect the imports and installed exports as PE metadata. Never load a plugin
# into the game or run the installed ViceHook DLL.
$ErrorActionPreference = 'Stop'
$tool = Get-Command dumpbin.exe -ErrorAction SilentlyContinue
if ($tool) { $dump = $tool.Source }
else {
    $finder = Join-Path ([Environment]::GetFolderPath('ProgramFilesX86')) 'Microsoft Visual Studio\Installer\vswhere.exe'
    $vs = & $finder -all -prerelease -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath | Select-Object -First 1
    $dump = Get-ChildItem -Path (Join-Path $vs 'VC\Tools\MSVC\*\bin\Hostx64\x64\dumpbin.exe') | Sort-Object FullName -Descending | Select-Object -First 1 -ExpandProperty FullName
}
$imports = & $dump /nologo /imports:ViceHook.dll $Asi
if ($LASTEXITCODE) { throw 'Cannot inspect ChallengeCoach.asi' }
$exports = & $dump /nologo /exports (Join-Path $Mods 'ViceHook.dll')
if ($LASTEXITCODE) { throw 'Cannot inspect ViceHook.dll' }
$required = @($imports | ForEach-Object { if ($_ -cmatch '^\s+[0-9A-F]+\s+([A-Za-z_]\w*)\s*$') { $Matches[1] } })
$available = @($exports | ForEach-Object { if ($_ -cmatch '^\s+\d+\s+[0-9A-F]+\s+[0-9A-F]+\s+([A-Za-z_]\w*)\s*$') { $Matches[1] } })
if (!$required.Count -or !$available.Count) { throw 'Missing PE metadata' }
foreach ($name in $required) {
    if ($available -cnotcontains $name) { throw "Missing ViceHook export $name" }
}
Write-Output "ViceHook provides all $($required.Count) required functions in $Mods."
