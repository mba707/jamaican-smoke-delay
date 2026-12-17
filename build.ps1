$ErrorActionPreference="Stop"
$env:ZIG_GLOBAL_CACHE_DIR="$PSScriptRoot\builds\cache"
$env:ZIG_LOCAL_CACHE_DIR="$PSScriptRoot\builds\local"
New-Item -ItemType Directory -Force "$PSScriptRoot\builds" | Out-Null
& "$PSScriptRoot\.venv\Scripts\python.exe" -m ziglang cc -std=c++17 -O2 -shared -fno-exceptions -fno-rtti -nostdlib++ "$PSScriptRoot\plugin\Source\DSP\Dub.cpp" -o "$PSScriptRoot\builds\Dub.dll"
exit $LASTEXITCODE
