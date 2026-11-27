param([switch]$DryRun)
$ErrorActionPreference='Stop'
$root=$PSScriptRoot
$provider=Join-Path $root 'OptiScaler\custom\SmoothMotion-XMX\ffx_fg\amd_fidelityfx_framegeneration_dx12.dll'
$loader=Join-Path $root 'OptiScaler\amd_fidelityfx_loader_dx12.dll'
$model=Join-Path (Split-Path -Parent $provider) 'runtime\model-seed\graph1047-av-broadcast.bin'
foreach ($p in @($provider,$loader,$model)) { if (!(Test-Path -LiteralPath $p -PathType Leaf)) { throw "Required file missing: $p" } }
$ini = Join-Path $root 'OptiScaler.ini'
$config = @"
[FrameGen]
Enabled=true
FGInput=fsrfg
FGOutput=fsrfg
AllowedFrameAhead=1
DisableHudless=true
DisableUI=true
DrawUIOverFG=false
SkipReset=false
FTInput=0
[FSRFG]
AllowAsync=false
UseMutexForSwapchain=true
Provider=SmoothMotion-XMX
[OptiFG]
DisableHUDFix=true
HUDFix=false
[Inputs]
EnableFfxInputs=true
[Libraries]
FfxDx12Path=$loader
FfxDx12FGPath=$provider
[Spoofing]
Dxgi=false
Vulkan=false
[Log]
LogToFile=true
LogLevel=2
LogAsync=true
"@
if ($DryRun) { Write-Output $config; return }
$stream=[IO.File]::Open($ini,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write)
try { $bytes=[Text.UTF8Encoding]::new($false).GetBytes($config);$stream.Write($bytes,0,$bytes.Length) } finally { $stream.Dispose() }
Write-Output "Created $ini"
