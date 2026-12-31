<#
Builds the Windows installer on Windows: dist\Binark-Project-Manager-Setup-<version>.exe

    scripts\build-windows.ps1

Needs Qt with its MinGW kit, and Inno Setup 6. The version comes from CMakeLists.txt.
The app folder the installer copies is left in dist\windows; it also runs as it is.
#>
param(
    [string]$Qt = 'C:\Qt\6.11.3\mingw_64',
    [string]$QtTools = 'C:\Qt\Tools',
    [string]$MinGW = 'C:\Qt\Tools\mingw1310_64',
    [string]$Build = '',                       # default: build-windows
    [int]$Jobs = [Environment]::ProcessorCount
)
$root = Split-Path $PSScriptRoot -Parent
if (-not $Build) { $Build = "$root\build-windows" }
$stage = "$root\dist\windows"
$env:PATH = "$MinGW\bin;$QtTools\Ninja;$QtTools\CMake_64\bin;$Qt\bin;$env:PATH"
$version = [regex]::Match((Get-Content "$root\CMakeLists.txt" -Raw), 'project\(Binark VERSION ([\d.]+)').Groups[1].Value

function Assert-Ok([string]$What) {
    if ($LASTEXITCODE -ne 0) { throw "$What failed with exit code $LASTEXITCODE" }
}

$iscc = @("$env:LOCALAPPDATA\Programs\Inno Setup 6\ISCC.exe", "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe",
          "$env:ProgramFiles\Inno Setup 6\ISCC.exe") | Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $iscc) { throw 'Inno Setup 6 was not found: install it from https://jrsoftware.org/isinfo.php' }
if (-not (Test-Path "$Qt\bin\windeployqt.exe")) { throw "Qt was not found in ${Qt}: pass -Qt <folder of the MinGW kit>" }

Write-Host "Building $version in $Build"
$slash = { param($p) $p.Replace('\', '/') } # as CMake writes them, so an existing build folder is kept
cmake -S $root -B $Build -G Ninja -DCMAKE_BUILD_TYPE=Release `
    "-DCMAKE_PREFIX_PATH=$(& $slash $Qt)" "-DCMAKE_CXX_COMPILER=$(& $slash $MinGW)/bin/g++.exe" | Out-Null
Assert-Ok 'CMake'
cmake --build $Build --target binark --parallel $Jobs
Assert-Ok 'The build'

Write-Host "Collecting the app with its Qt files in $stage"
if (Test-Path $stage) { Remove-Item $stage -Recurse -Force }
New-Item -ItemType Directory $stage | Out-Null
Copy-Item "$Build\app\binark-project-manager.exe" $stage
strip "$stage\binark-project-manager.exe"
Assert-Ok 'strip'
windeployqt --release --no-translations --compiler-runtime --qmldir "$root\app\ui" `
    --plugindir "$stage\plugins" --qml-deploy-dir "$stage\qml" --skip-plugin-types qmltooling,generic `
    --exclude-plugins qsqlibase,qsqlmimer,qsqloci,qsqlodbc,qsqlpsql,qpdf,qcertonlybackend,qschannelbackend,qopensslbackend "$stage\binark-project-manager.exe" | Out-Null
Assert-Ok 'windeployqt'
# Binark uses the Basic style only; the same styles are left out of the Linux packages.
foreach ($style in 'Fusion', 'Imagine', 'Material', 'Universal', 'FluentWinUI3', 'Windows', 'macOS', 'iOS') {
    Remove-Item "$stage\qml\QtQuick\Controls\$style" -Recurse -Force -ErrorAction SilentlyContinue
}
# Keep only the libraries that something left in the folder still loads.
$needed = @{ 'opengl32sw.dll' = $true; 'd3dcompiler_47.dll' = $true } # loaded by name, when the graphics driver needs them
$todo = [Collections.Generic.Queue[string]]::new()
Get-ChildItem $stage -Recurse -Include *.exe, *.dll | Where-Object { $_.DirectoryName -ne $stage -or $_.Extension -eq '.exe' } |
    ForEach-Object { $todo.Enqueue($_.FullName) }
while ($todo.Count) {
    foreach ($line in (& objdump -p $todo.Dequeue() | Select-String 'DLL Name: (\S+)')) {
        $dll = $line.Matches[0].Groups[1].Value.ToLower()
        if (-not $needed[$dll] -and (Test-Path "$stage\$dll")) { $needed[$dll] = $true; $todo.Enqueue("$stage\$dll") }
    }
}
Get-ChildItem $stage -Filter *.dll | Where-Object { -not $needed[$_.Name.ToLower()] } | Remove-Item
Set-Content "$stage\qt.conf" "[Paths]`r`nPrefix=.`r`nPlugins=plugins`r`nQmlImports=qml" -Encoding Ascii
Copy-Item "$root\app\theme\fonts\OFL.txt" "$stage\Noto-fonts-license.txt"
$size = (Get-ChildItem $stage -Recurse -File | Measure-Object Length -Sum).Sum / 1MB
Write-Host ("App folder: {0:N0} MB" -f $size)

& $iscc /Qp "/DAppVersion=$version" "/DSourceDir=$stage" "/DOutputDir=$root\dist" `
    "$root\installer\binark.iss"
Assert-Ok 'Inno Setup'
Get-ChildItem "$root\dist\*Setup-$version.exe" | ForEach-Object { Write-Host ("{0}  {1:N0} MB" -f $_.FullName, ($_.Length / 1MB)) }
