[CmdletBinding()]
param([string]$GameRoot='D:\SteamLibrary\steamapps\common\Operation Lovecraft Fallen Doll Playtest', [switch]$DryRun)
$ErrorActionPreference='Stop'
$modName='fd_exit_fix'
$root=[IO.Path]::GetFullPath($GameRoot).TrimEnd('\')
$mods=Join-Path $root 'Paralogue\Binaries\Win64\ue4ss\Mods'
$target=[IO.Path]::GetFullPath((Join-Path $mods $modName))
function Assert-PlainPath([string]$Path) {
    $walk=[IO.Path]::GetFullPath($Path)
    while ($walk) {
        if ((Test-Path -LiteralPath $walk) -and ((Get-Item -LiteralPath $walk -Force).Attributes -band [IO.FileAttributes]::ReparsePoint)) { throw ('Redirected path: '+$walk) }
        $walk=[IO.Path]::GetDirectoryName($walk)
    }
}
Assert-PlainPath $target
if (!(Test-Path -LiteralPath $mods -PathType Container) -or [IO.Path]::GetDirectoryName($target) -ne [IO.Path]::GetFullPath($mods)) { throw 'Compatible UE4SS installation required.' }
$manifest=Get-Content -LiteralPath (Join-Path $PSScriptRoot 'package-manifest.json') -Raw | ConvertFrom-Json
if ($manifest.mod_name -ne $modName -or $manifest.version -ne '1.0') { throw 'Package identity differs.' }
$required=@{
    'Paralogue\Binaries\Win64\Paralogue-Win64-Shipping.exe'='290760a7b8c57d4a841fb3484f3159aec8f3164cb9a797e185c60f851b51f57d'
    'Paralogue\Binaries\Win64\ue4ss\UE4SS.dll'='fe439e413adeb048b38243a0e3ea878459b7f879237e20b56845ea121f5316e5'
}
foreach ($relative in $required.Keys) {
    $file=Join-Path $root $relative
    if (!(Test-Path -LiteralPath $file -PathType Leaf) -or (Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash.ToLowerInvariant() -ne $required[$relative]) { throw ('Unsupported game/runtime file: '+$relative) }
}
$source=Join-Path $PSScriptRoot 'fd_exit_fix\Scripts\main.lua'
Assert-PlainPath $source
if ((Get-FileHash -LiteralPath $source -Algorithm SHA256).Hash.ToLowerInvariant() -ne $manifest.main_sha256) { throw 'Mod payload integrity check failed.' }
$dllSource=Join-Path $PSScriptRoot 'fd_exit_fix\Scripts\fd_exit_fix.dll'
Assert-PlainPath $dllSource
if ((Get-FileHash -LiteralPath $dllSource -Algorithm SHA256).Hash.ToLowerInvariant() -ne $manifest.dll_sha256) { throw 'Native payload integrity check failed.' }
$modsFile=Join-Path $mods 'mods.txt'
if ((Test-Path -LiteralPath $modsFile) -and @(Get-Content -LiteralPath $modsFile | Where-Object { $_ -match '^\s*fd_exit_fix\s*:\s*0(?:\s|;|$)' }).Count -gt 0) { throw 'mods.txt explicitly disables fd_exit_fix.' }
$exe=Join-Path $root 'Paralogue\Binaries\Win64\Paralogue-Win64-Shipping.exe'
$running=@(Get-CimInstance Win32_Process -Filter "Name='Paralogue-Win64-Shipping.exe'" | Where-Object { $_.ExecutablePath -eq $exe })
if (!$DryRun -and $running.Count -gt 0) { throw 'Close Playtest manually before installation.' }
if ($DryRun) { Write-Output ('Verified payload and runtime for '+$target+'; an existing owned version must be uninstalled before installation.'); return }
if (Test-Path -LiteralPath $target) { throw 'Mod folder already exists; uninstall the owned version before replacing.' }
New-Item -ItemType Directory -Path (Join-Path $target 'Scripts') | Out-Null
Copy-Item -LiteralPath $source -Destination (Join-Path $target 'Scripts\main.lua')
Copy-Item -LiteralPath $dllSource -Destination (Join-Path $target 'Scripts\fd_exit_fix.dll')
[IO.File]::WriteAllText((Join-Path $target 'enabled.txt'),'')
$state=@{mod_name=$modName;version=$manifest.version;game_root=$root;installed_utc=[DateTime]::UtcNow.ToString('o');main_sha256=$manifest.main_sha256;dll_sha256=$manifest.dll_sha256}
$state | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $target 'install-state.json') -Encoding utf8
if ((Get-FileHash -LiteralPath (Join-Path $target 'Scripts\main.lua') -Algorithm SHA256).Hash.ToLowerInvariant() -ne $manifest.main_sha256) { throw 'Installed payload verification failed.' }
if ((Get-FileHash -LiteralPath (Join-Path $target 'Scripts\fd_exit_fix.dll') -Algorithm SHA256).Hash.ToLowerInvariant() -ne $manifest.dll_sha256) { throw 'Installed native payload verification failed.' }
Write-Output 'FDExitFix 1.0 installed; enabled on next manual launch.'
