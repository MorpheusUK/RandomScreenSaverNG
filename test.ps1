# SPDX-License-Identifier: GPL-3.0-only
# © 2026 MorpheusUK. All Rights Reserved.
$ErrorActionPreference = 'Stop'
$msbuild = 'C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe'
$vstest = 'C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\TestWindow\vstest.console.exe'
Push-Location $PSScriptRoot
try {
 & $msbuild RandomScreenSaverNG.vcxproj /m /p:Configuration=Release /p:Platform=x64 /v:minimal /nologo
 if ($LASTEXITCODE) { throw 'Application build failed' }
 & $msbuild RandomScreenSaverNG.Tests.vcxproj /m /p:Configuration=Release /p:Platform=x64 /v:minimal /nologo
 if ($LASTEXITCODE) { throw 'Unit test build failed' }
 & $vstest (Join-Path $PSScriptRoot 'build\unit\RandomScreenSaverNG.Tests.dll') /Platform:x64 '/Logger:trx;LogFileName=unit-tests.trx' "/ResultsDirectory:$PSScriptRoot\build\test-results" "/Settings:$PSScriptRoot\tests\tests.runsettings"
 if ($LASTEXITCODE) { throw 'Unit tests failed' }
 & $msbuild RandomScreenSaverNG.vcxproj /m /p:Configuration=Release /p:Platform=x64 /p:TestBuild=true /v:minimal /nologo
 if ($LASTEXITCODE) { throw 'Test build failed' }
 & .\build\tests\integration.exe
 if ($LASTEXITCODE) { throw 'Integration checks failed' }
} finally { Pop-Location }
