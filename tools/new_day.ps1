# Creates days/dayNN.cpp from templates/day.cpp.in.
#
#   powershell -ExecutionPolicy Bypass -File tools/new_day.ps1 -Day 6
#
# (In VS Code: Ctrl+Shift+P -> "Tasks: Run Task" -> "AoC: new day")

param(
    [Parameter(Mandatory = $true)]
    [ValidateRange(1, 25)]
    [int]$Day
)

$ErrorActionPreference = 'Stop'

$root = Split-Path -Parent $PSScriptRoot
$padded = '{0:D2}' -f $Day
$target = Join-Path $root "days/day$padded.cpp"

if (Test-Path $target) {
    Write-Host "days/day$padded.cpp already exists - nothing to do."
    exit 0
}

$template = [System.IO.File]::ReadAllText((Join-Path $root 'templates/day.cpp.in'))
$content = $template.Replace('@DAY_PADDED@', $padded).Replace('@DAY@', "$Day")

# UTF-8 without BOM, LF line endings
$content = $content.Replace("`r`n", "`n")
[System.IO.File]::WriteAllText($target, $content, (New-Object System.Text.UTF8Encoding($false)))

Write-Host "Created days/day$padded.cpp - build once and day $Day shows up in the GUI."

# Open the new file in VS Code if the 'code' command is available.
if (Get-Command code -ErrorAction SilentlyContinue) {
    code -r $target
}
