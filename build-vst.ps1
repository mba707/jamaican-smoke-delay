$ErrorActionPreference="Stop"
Set-Location $PSScriptRoot
New-Item -Force -ItemType Directory builds/release | Out-Null
$env:ZIG_GLOBAL_CACHE_DIR="$PSScriptRoot\builds\cache"
$env:ZIG_LOCAL_CACHE_DIR="$PSScriptRoot\builds\local"
.\.venv\Scripts\python.exe -m ziglang c++ -std=c++17 -O2 -s -shared -fno-exceptions -fno-rtti -DNDEBUG -Ibuilds/sdk plugin/Source/Vst.cpp -lgdi32 -luser32 -o builds/release/JamaicanSmokeDelay.dll
if ($LASTEXITCODE) {exit $LASTEXITCODE}
Copy-Item builds/release/JamaicanSmokeDelay.dll builds/release/JamaicanSmokeDelay.vst3 -Force


