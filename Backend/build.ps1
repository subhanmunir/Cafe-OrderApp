# Builds the shared C++ library and both WPF executables in the supplied output folder.

param([string]$OutputFolder, [switch]$IncludeHost)
$ErrorActionPreference = 'Stop'
if (!$OutputFolder) { throw 'Specify a build directory outside the project.' }
$framework = Join-Path $env:WINDIR 'Microsoft.NET\Framework\v4.0.30319'
$compiler = Join-Path $framework 'csc.exe'
$wpf = Join-Path $framework 'WPF'
New-Item -ItemType Directory -Force -Path $OutputFolder | Out-Null
Push-Location -LiteralPath $PSScriptRoot
try {
    $dll = Join-Path $OutputFolder 'cafe_core.dll'
    g++ -std=c++11 -Wall -Wextra -pedantic -shared -static -o $dll bridge.cpp
    if ($LASTEXITCODE -ne 0) { throw 'C++ build failed' }
    $sources = @(Get-ChildItem -LiteralPath '../Frontend/Customer','../Frontend/Staff','../Frontend/Shared' -Filter '*.cs' -File | Sort-Object FullName | ForEach-Object { $_.FullName })
    # Compile the shared window source once for each role. Only the customer app embeds the menu photo sheets.
    $targets = @{ CUSTOMER = 'cafe_order_app.exe'; STAFF = 'cafe_staff_app.exe' }
    foreach ($role in $targets.Keys) {
        $exe = Join-Path $OutputFolder $targets[$role]
        $photos = @()
        if ($role -eq 'CUSTOMER') {
            $photos = @('/resource:../Frontend/assets/menu-photos.png,menu-photos.png',
                        '/resource:../Frontend/assets/menu-photos-extra.png,menu-photos-extra.png')
        }
        & $compiler /nologo /target:winexe /platform:x86 /codepage:65001 "/define:$role" "/out:$exe" "/r:$wpf\PresentationFramework.dll" "/r:$wpf\PresentationCore.dll" "/r:$wpf\WindowsBase.dll" /r:System.Xaml.dll /r:System.Windows.Forms.dll /r:System.Drawing.dll /resource:../Frontend/assets/concordia.png,cover.png @photos @sources
        if ($LASTEXITCODE -ne 0) { throw "Desktop build failed for $role" }
    }
    # Build the optional remote host when requested.
    if ($IncludeHost) {
        $hostExe = Join-Path $OutputFolder 'cafe_host.exe'
        & $compiler /nologo /target:exe /platform:x86 "/out:$hostExe" Server\CafeHost.cs ..\Frontend\Shared\RemoteCafe.cs
        if ($LASTEXITCODE -ne 0) { throw 'Café host build failed' }
    }
    Copy-Item -LiteralPath '../Executables/menus.txt' -Destination $OutputFolder
} finally {
    Pop-Location
}
