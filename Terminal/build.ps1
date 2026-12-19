param([Parameter(Mandatory = $true)][string]$OutputFolder)

$ErrorActionPreference = 'Stop'
$outputDirectory = New-Item -ItemType Directory -Force -Path $OutputFolder
$executable = Join-Path $outputDirectory.FullName 'cafe_terminal_app.exe'

Push-Location -LiteralPath (Join-Path $PSScriptRoot 'Backend')
try {
    g++ -std=c++11 -Wall -Wextra -pedantic -static -o $executable Console/main.cpp Authentication/accounts.cpp cafe_menu.cpp
    if ($LASTEXITCODE -ne 0) { throw 'Terminal build failed.' }
    Copy-Item -LiteralPath '../Executables/menus.txt' -Destination $outputDirectory.FullName
} finally {
    Pop-Location
}
