[CmdletBinding()]
param(
    [string]$ArduinoCli = '',
    [string]$OutputRoot = '',
    [switch]$IncludePrev3,
    [switch]$DryRun
)

$ErrorActionPreference = 'Stop'
$sourceScript = Join-Path $PSScriptRoot 'Compile-P4-C5-C6.ps1'
if (!(Test-Path -LiteralPath $sourceScript -PathType Leaf)) {
    throw "Missing build script: $sourceScript"
}

# The upstream script supports C5 and C6. This board has the integrated C6
# module, so invoke the same build pipeline only for the C6 variants.
$args = @('-Hosted', 'C6')
if ($ArduinoCli) { $args += @('-ArduinoCli', $ArduinoCli) }
if ($OutputRoot) { $args += @('-OutputRoot', $OutputRoot) }
if ($IncludePrev3) { $args += '-IncludePrev3' }
if ($DryRun) { $args += '-DryRun' }
& powershell.exe -NoProfile -ExecutionPolicy Bypass -File $sourceScript @args
exit $LASTEXITCODE
