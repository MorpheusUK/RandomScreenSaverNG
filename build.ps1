# SPDX-License-Identifier: GPL-3.0-only
# © 2026 MorpheusUK. All Rights Reserved.
param([switch]$SkipInstaller)
$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$vs = 'C:\Program Files\Microsoft Visual Studio\2022\Community'
$msbuild = Join-Path $vs 'MSBuild\Current\Bin\MSBuild.exe'
& $msbuild (Join-Path $root 'RandomScreenSaverNG.vcxproj') /m /p:Configuration=Release /p:Platform=x64 /v:minimal /nologo
if ($LASTEXITCODE) { throw "Build failed: $LASTEXITCODE" }
Copy-Item (Join-Path $root 'README.md') (Join-Path $root 'dist')
Copy-Item (Join-Path $root 'docs') (Join-Path $root 'dist') -Recurse -Force
Copy-Item (Join-Path $root 'LICENSE') (Join-Path $root 'dist\LICENSE.txt')
Copy-Item (Join-Path $root 'third_party\darkmodelib\LICENSE.md') (Join-Path $root 'dist\darkmodelib-LICENSE.txt')
Copy-Item (Join-Path $root 'third_party\darkmodelib\LICENSE-MIT.md') (Join-Path $root 'dist\darkmodelib-LICENSE-MIT.txt')
Compress-Archive -Path (Join-Path $root 'third_party\darkmodelib') -DestinationPath (Join-Path $root 'dist\darkmodelib-source.zip') -Force
$sourcePaths = @('src', 'tests', 'docs', 'tools', 'installer', 'third_party', 'RandomScreenSaverNG.vcxproj', 'RandomScreenSaverNG.Tests.vcxproj', 'build.ps1', 'test.ps1', 'README.md', 'LICENSE') | ForEach-Object { Join-Path $root $_ }
Compress-Archive -Path $sourcePaths -DestinationPath (Join-Path $root 'dist\RandomScreenSaverNG-1.0.4-source.zip') -Force
if (!$SkipInstaller) {
    & 'C:\Program Files\Inno Setup 7\ISCC.exe' (Join-Path $root 'installer\setup.iss')
    if ($LASTEXITCODE) { throw "Installer build failed: $LASTEXITCODE" }
}



