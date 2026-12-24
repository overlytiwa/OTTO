$ErrorActionPreference = "Stop"
$root = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$exe = Join-Path $root "build/windows-msvc/Release/OTTO.exe"
if (-not (Test-Path $exe)) { throw "Build the windows-msvc preset first" }
$version = [regex]::Match((Get-Content (Join-Path $root "CMakeLists.txt") -Raw), 'project\(OTTO VERSION ([\d.]+)').Groups[1].Value
$folder = Join-Path $root "artifacts"
New-Item -ItemType Directory -Force -Path $folder | Out-Null
$archive = Join-Path $folder "OTTO-Windows-x64-$version.zip"
$files = @($exe, (Join-Path $root "README.md"), (Join-Path $root "BUILD.md"), (Join-Path $root "HANDOFF.md"), (Join-Path $root "Notices"))
Compress-Archive -Path $files -DestinationPath $archive -Force
Get-FileHash $archive -Algorithm SHA256
