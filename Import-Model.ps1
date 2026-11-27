param([Parameter(Mandatory=$true)][string]$ModelArchive)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.IO.Compression.FileSystem
$archivePath = (Resolve-Path -LiteralPath $ModelArchive).Path
$expected = '4bfced4617d6eb917443190d8555ed2c6774dd4e61158c6d88edea527dbc19d8'
if ((Get-FileHash -LiteralPath $archivePath).Hash -ne $expected) { throw 'Expected the original R996 Windows x86_64 Full ZIP. See README.' }
$runtime = Join-Path $PSScriptRoot 'OptiScaler\custom\SmoothMotion-XMX\ffx_fg\runtime'
$manifest = Get-Content -Raw -LiteralPath (Join-Path $PSScriptRoot 'model-files.json') | ConvertFrom-Json
$dest = Join-Path $runtime 'model-seed'
$stage = Join-Path $runtime ('model-seed.staging-' + [Guid]::NewGuid().ToString('N'))
function Below([string]$root,[string]$name) {
    $p = [IO.Path]::GetFullPath([IO.Path]::Combine($root,$name))
    if (!$p.StartsWith($root + '\',[StringComparison]::OrdinalIgnoreCase)) { throw "Invalid asset path $name" }
    $p
}
if ([IO.Directory]::Exists($dest)) {
    foreach ($entry in $manifest) {
        if ((Get-FileHash -LiteralPath (Below $dest $entry.path)).Hash -ne $entry.sha256) { throw "Existing model differs at $($entry.path). Back it up before importing again." }
    }
    Write-Output "Existing model verified ($($manifest.Count) files)."
    return
}
$null = [IO.Directory]::CreateDirectory($stage)
$zip = $null
try {
    $zip = [IO.Compression.ZipFile]::OpenRead($archivePath)
    foreach ($entry in $manifest) {
        $p = Below $stage $entry.path
        $null = [IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($p))
        if ($entry.archive) {
            $member = $zip.GetEntry($entry.archive)
            if (!$member) { throw "Missing ZIP entry $($entry.archive)" }
            [IO.Compression.ZipFileExtensions]::ExtractToFile($member,$p)
        } elseif ($entry.update) {
            [IO.File]::Copy((Below (Join-Path $PSScriptRoot 'model-updates') $entry.update),$p)
        } else {
            $baseBytes = [IO.File]::ReadAllBytes((Below $stage $entry.base))
            $out = [IO.File]::Create($p)
            try {
                foreach ($op in $entry.patch) {
                    if ($null -ne $op.at) { $out.Write($baseBytes,$op.at,$op.size) }
                    else { $literal = [Convert]::FromBase64String($op.literal); $out.Write($literal,0,$literal.Length) }
                }
            } finally { $out.Dispose() }
        }
        if ((Get-FileHash -LiteralPath $p).Hash -ne $entry.sha256) { throw "Hash mismatch for $($entry.path)" }
    }
    [IO.Directory]::Move($stage,$dest)
    Write-Output "Model ready ($($manifest.Count) files verified)."
} finally {
    if ($zip) { $zip.Dispose() }
    if ([IO.Directory]::Exists($stage)) { [IO.Directory]::Delete($stage,$true) }
}
