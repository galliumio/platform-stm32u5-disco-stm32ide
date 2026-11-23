# Regenerate Gallium scxmlcc outputs for every *.scxml under Src/app (conditional on timestamps).
# Usage: scxmlcc_all.ps1 -ProjRoot <platform-stm32u5-disco-stm32ide>
# Env: SCXMLCC = full path to scxmlcc.exe (required if not passed -Scxmlcc)

param(
    [Parameter(Mandatory = $true)]
    [string] $ProjRoot,
    [string] $Scxmlcc = $env:SCXMLCC,
    [string] $AppRoot = "",
    [switch] $Force
)

$ErrorActionPreference = "Stop"
$ProjRoot = (Resolve-Path -LiteralPath $ProjRoot).Path
if ([string]::IsNullOrWhiteSpace($AppRoot)) {
    $AppRoot = Join-Path $ProjRoot "Src\app"
}

if ([string]::IsNullOrWhiteSpace($Scxmlcc)) {
    Write-Error "Set SCXMLCC to the full path of scxmlcc.exe (Gallium build)."
}
if (-not (Test-Path -LiteralPath $Scxmlcc)) {
    Write-Error "scxmlcc.exe not found at SCXMLCC=$Scxmlcc"
}

if (-not (Test-Path -LiteralPath $AppRoot)) {
    Write-Host "scxmlcc: no app root ($AppRoot), skipping."
    exit 0
}

$scxmlccItem = Get-Item -LiteralPath $Scxmlcc
$any = $false

Get-ChildItem -LiteralPath $AppRoot -Filter *.scxml -Recurse -File | ForEach-Object {
    $scxml = $_
    $outHdr = Join-Path $scxml.DirectoryName ($scxml.BaseName + ".h")
    $outMap = Join-Path $scxml.DirectoryName ($scxml.BaseName + "_event_map.h")
    $need = $Force.IsPresent

    if (-not $need) {
        if (-not (Test-Path -LiteralPath $outHdr)) { $need = $true }
        elseif ($scxml.LastWriteTime -gt (Get-Item -LiteralPath $outHdr).LastWriteTime) { $need = $true }
        elseif ($scxmlccItem.LastWriteTime -gt (Get-Item -LiteralPath $outHdr).LastWriteTime) { $need = $true }
        elseif (-not (Test-Path -LiteralPath $outMap)) { $need = $true }
    }

    if (-not $need) {
        return
    }

    $any = $true
    Write-Host "scxmlcc --gallium: $($scxml.FullName)"
    & $Scxmlcc --gallium -i $scxml.FullName -o $outHdr
    if ($LASTEXITCODE -ne 0) {
        exit $LASTEXITCODE
    }
}

if (-not $any) {
    Write-Host "scxmlcc: all charts up to date under $AppRoot"
}

exit 0
