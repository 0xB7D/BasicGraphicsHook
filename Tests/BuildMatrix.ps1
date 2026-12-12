# Run from Developer PowerShell. All builds use a temporary source copy.
[CmdletBinding()]
param([switch]$Full, [switch]$Smoke, [string]$ProjectRoot)
$ErrorActionPreference = 'Stop'
if (!$ProjectRoot) {
    $ProjectRoot = Split-Path -Parent $PSScriptRoot
    if (!(Test-Path (Join-Path $ProjectRoot 'Src\Config.hpp'))) {
        $ProjectRoot = Split-Path -Parent (Get-Location).Path
    }
}
$root = (Resolve-Path -LiteralPath $ProjectRoot).Path
foreach ($part in 'Src\Config.hpp','Src\Main.cpp','Ext','CMakeLists.txt') {
    if (!(Test-Path -LiteralPath (Join-Path $root $part))) { throw "Missing $part in $root. Specify -ProjectRoot." }
}
$cmake = (Get-Command cmake.exe -CommandType Application | Select-Object -First 1).Source
$work = Join-Path ([IO.Path]::GetTempPath()) ("BGH-" + [guid]::NewGuid().ToString('N').Substring(0,12))
$source = Join-Path $work 'source'
New-Item -ItemType Directory -Path $source | Out-Null
foreach ($part in 'Src','Ext','CMakeLists.txt') {
    Copy-Item -LiteralPath (Join-Path $root $part) -Destination $source -Recurse
}
$configPath = Join-Path $source 'Src\Config.hpp'
$mainPath = Join-Path $source 'Src\Main.cpp'
$template = [IO.File]::ReadAllText($configPath)
$original = [IO.File]::ReadAllText($mainPath)
function Read-Setting([string]$content,[string]$key) {
    $hits = [regex]::Matches($content, "(?m)^[ \t]*#[ \t]*define[ \t]+$key[ \t]+([0-9]+)\b")
    if ($hits.Count -ne 1) { throw "Expected one numeric #define $key, got $($hits.Count)" }
    return $hits[0].Groups[1]
}
function Set-Setting([string]$content,[string]$key,[int]$value) {
    $hit = Read-Setting $content $key
    return $content.Remove($hit.Index,$hit.Length).Insert($hit.Index,[string]$value)
}
function Invoke-BuildTool([string[]]$arguments,[string]$logPath) {
    $ErrorActionPreference = 'Continue'
    & $cmake @arguments >> $logPath 2>&1
    return $LASTEXITCODE
}
$apis = @(11,9,10,12,1,0)
$architectures = @('x64','Win32')
$modes = @('Configured')
if ($Full -or $Smoke) { $modes = @('Nova','Standard','NoUI') }
if ($Smoke) { $apis = @(11,9); $architectures = @('x64') }
$results = @()
$hashes = @{}
$csv = Join-Path $work 'results.csv'
Write-Host "Source $root"
Write-Host "Results $work"
foreach ($arch in $architectures) {
    foreach ($api in $apis) {
        foreach ($mode in $modes) {
            $name = "$arch-$api-$mode"
            $out = Join-Path $work "build-$name"
            $log = Join-Path $work "$name.log"
            $text = Set-Setting $template 'Version' $api
            if ($mode -ne 'Configured') {
                $text = Set-Setting $text 'ENABLE_IMGUI' ([int]($mode -ne 'NoUI'))
                $text = Set-Setting $text 'USE_NOVA_UI' ([int]($mode -eq 'Nova'))
            }
            $ui = [int](Read-Setting $text 'ENABLE_IMGUI').Value
            $nova = [int](Read-Setting $text 'USE_NOVA_UI').Value
            if ($mode -ne 'Configured' -and ($ui -ne [int]($mode -ne 'NoUI') -or $nova -ne [int]($mode -eq 'Nova'))) { throw "UI mismatch $name" }
            $width = if ($arch -eq 'x64') { 8 } else { 4 }
            $machine = if ($arch -eq 'x64') { 0x8664 } else { 0x14c }
            $proof = @"
#include "Config.hpp"
static_assert(GRAPHICS_API == $api, "Incorrect graphics backend");
static_assert(ENABLE_IMGUI == $ui, "Incorrect ImGui setting");
static_assert(USE_NOVA_UI == $nova, "Incorrect Nova setting");
static_assert(sizeof(void*) == $width, "Incorrect architecture");
"@
            [IO.File]::WriteAllText($configPath,$text)
            [IO.File]::WriteAllText($mainPath,$proof + [Environment]::NewLine + $original)
            Copy-Item -LiteralPath $configPath -Destination (Join-Path $work "$name.hpp")
            $status = 'ConfigureFailed'
            $sha = ''
            $size = 0
            $code = Invoke-BuildTool -arguments @('-S',$source,'-B',$out,'-A',$arch) -logPath $log
            if ($code -eq 0) {
                $status = 'BuildFailed'
                $code = Invoke-BuildTool -arguments @('--build',$out,'--config','Release','--parallel') -logPath $log
            }
            if ($code -eq 0) {
                $dll = Join-Path $out 'Release\GraphicsHook.dll'
                $status = 'MissingDLL'
                if (Test-Path -LiteralPath $dll) {
                    $data = [IO.File]::ReadAllBytes($dll)
                    $size = $data.Length
                    $status = 'InvalidPE'
                    if ($size -ge 64 -and [BitConverter]::ToUInt16($data,0) -eq 0x5a4d) {
                        $offset = [BitConverter]::ToInt32($data,60)
                        if ($offset -ge 64 -and $offset -le ($size-24) -and
                            [BitConverter]::ToUInt32($data,$offset) -eq 0x4550 -and
                            [BitConverter]::ToUInt16($data,($offset+4)) -eq $machine -and
                            ([BitConverter]::ToUInt16($data,($offset+22)) -band 0x2000)) {
                            $sha = (Get-FileHash -LiteralPath $dll -Algorithm SHA256).Hash
                            Copy-Item -LiteralPath $dll -Destination (Join-Path $work "$name.dll")
                            if ($hashes.ContainsKey($sha)) {
                                $status = "DuplicateOf-$($hashes[$sha])"
                            } else {
                                $hashes[$sha] = $name
                                $status = 'PASS'
                            }
                        }
                    }
                }
            }
            $results += [pscustomobject]@{Architecture=$arch;Renderer=$api;UI=$mode;ImGui=$ui;Nova=$nova;ExitCode=$code;Status=$status;Bytes=$size;SHA256=$sha;Log=$log}
            $results | Export-Csv -NoTypeInformation -Path $csv
            Write-Host "$name $status exit=$code bytes=$size"
            # Retain logs, settings and DLLs. Only remove this run's generated build tree.
            if ($status -eq 'PASS') { Remove-Item -LiteralPath $out -Recurse -Force }
        }
    }
}
$bad = @($results | Where-Object { $_.Status -ne 'PASS' })
Write-Host "$($results.Count - $bad.Count)/$($results.Count) passed. $($hashes.Count) distinct DLLs. $csv"
if ($bad.Count) { throw "Review failed or duplicate builds in $csv" }
