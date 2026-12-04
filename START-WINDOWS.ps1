$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
if (-not (Get-Command cmake -ErrorAction SilentlyContinue)) { throw 'Install CMake and Visual Studio 2022 Build Tools (Desktop development with C++).' }
if (-not (Get-Command git -ErrorAction SilentlyContinue)) { throw 'Install Git for Windows (JUCE dependency).' }
cmake -S . -B build -G 'Visual Studio 17 2022' -A x64
if ($LASTEXITCODE) { throw 'CMake configure failed' }
cmake --build build --config Release --parallel 2
if ($LASTEXITCODE) { throw 'Build failed' }
ctest --test-dir build -C Release --output-on-failure
if ($LASTEXITCODE) { throw 'Tests failed' }
$plugin = Get-ChildItem build -Directory -Recurse -Filter 'Echo Groove DNA.vst3' | Select-Object -First 1
if (-not $plugin) { throw 'VST3 output not found' }
Write-Host "VST3 built at: $($plugin.FullName)"
Write-Host 'Close Reason. Copy the entire .vst3 bundle to C:\Program Files\Common Files\VST3 (administrator permission may be needed).'
