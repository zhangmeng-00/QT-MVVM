param(
    [string]$Destination = "",
    [switch]$CoreOnly,
    [switch]$NoGovernance,
    [switch]$NoCompanions
)

$ErrorActionPreference = "Stop"

$packageRoot = Resolve-Path -LiteralPath (Join-Path $PSScriptRoot "..\..")
if ([string]::IsNullOrWhiteSpace($Destination)) {
    if (-not [string]::IsNullOrWhiteSpace($env:XDG_CONFIG_HOME)) {
        $Destination = Join-Path $env:XDG_CONFIG_HOME "opencode\skills"
    } else {
        $Destination = Join-Path $HOME ".config\opencode\skills"
    }
}

New-Item -ItemType Directory -Force -Path $Destination | Out-Null

function Remove-LeadingUtf8Bom {
    param(
        [Parameter(Mandatory = $true)][string]$FilePath
    )

    $bytes = [System.IO.File]::ReadAllBytes($FilePath)
    $offset = 0
    while ($bytes.Length -ge ($offset + 3) -and
        $bytes[$offset] -eq 0xEF -and
        $bytes[$offset + 1] -eq 0xBB -and
        $bytes[$offset + 2] -eq 0xBF) {
        $offset += 3
    }
    if ($offset -gt 0) {
        [System.IO.File]::WriteAllBytes($FilePath, $bytes[$offset..($bytes.Length - 1)])
    }
}

function Normalize-InstalledSkill {
    param(
        [Parameter(Mandatory = $true)][string]$SkillPath
    )

    $skillFile = Join-Path $SkillPath "SKILL.md"
    if (Test-Path -LiteralPath $skillFile) {
        Remove-LeadingUtf8Bom -FilePath $skillFile
    }
    $agentFile = Join-Path $SkillPath "agents\openai.yaml"
    if (Test-Path -LiteralPath $agentFile) {
        Remove-LeadingUtf8Bom -FilePath $agentFile
    }
}

function Copy-SkillGroup {
    param(
        [Parameter(Mandatory = $true)][string]$GroupPath
    )

    if (-not (Test-Path -LiteralPath $GroupPath)) {
        throw "Missing skill group: $GroupPath"
    }

    Get-ChildItem -LiteralPath $GroupPath -Directory | ForEach-Object {
        Copy-Item -LiteralPath $_.FullName -Destination $Destination -Recurse -Force
        Normalize-InstalledSkill -SkillPath (Join-Path $Destination $_.Name)
        Write-Host "Installed $($_.Name) -> $Destination"
    }
}

Copy-SkillGroup -GroupPath (Join-Path $packageRoot "skills\core")
if (-not $CoreOnly) {
    if (-not $NoGovernance) {
        Copy-SkillGroup -GroupPath (Join-Path $packageRoot "skills\governance")
    }
    if (-not $NoCompanions) {
        Copy-SkillGroup -GroupPath (Join-Path $packageRoot "skills\companions")
    }
}

Write-Host "OpenCode skills installed to $Destination"
