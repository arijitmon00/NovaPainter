[CmdletBinding()]
param(
    [string]$QtRoot = $env:QT_ROOT,
    [string]$BuildDir = "build-windows",
    [switch]$SkipTests
)
$ErrorActionPreference = "Stop"
function Fail([string]$Message) {
    Write-Host "ERROR: $Message" -ForegroundColor Red
    exit 1
}
function Find-QtPrefix([string]$Root) {
    $candidates = @()
    if ($Root) { $candidates += $Root }
    $candidates += @("C:\Qt\6.12.0\msvc2022_64", "C:\Qt\6.11.0\msvc2022_64", "C:\Qt\6.10.0\msvc2022_64")
    if (Test-Path "C:\Qt") {
        $candidates += Get-ChildItem "C:\Qt" -Directory -ErrorAction SilentlyContinue | ForEach-Object { Join-Path $_.FullName "msvc2022_64" }
    }
    foreach ($candidate in ($candidates | Select-Object -Unique)) {
        if (Test-Path (Join-Path $candidate "lib\cmake\Qt6\Qt6Config.cmake")) { return (Resolve-Path $candidate).Path }
    }
    return $null
}
Write-Host "Nova Painter - Windows build and test" -ForegroundColor Cyan
Write-Host "This script checks prerequisites and builds source; it does not install software."
if (-not (Get-Command cmake -ErrorAction SilentlyContinue)) { Fail "CMake not found. Install Visual Studio 2022 with C++ CMake tools." }
$vswhere = "$env:ProgramFiles(x86)\Microsoft Visual Studio\Installer\vswhere.exe"
if (-not (Test-Path $vswhere)) { Fail "Visual Studio Installer / vswhere was not found. Install Visual Studio 2022 with Desktop development with C++." }
$vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vs) { Fail "MSVC C++ build tools were not detected. Add Desktop development with C++ in Visual Studio Installer." }
$qtPrefix = Find-QtPrefix $QtRoot
if (-not $qtPrefix) { Fail "Qt 6 MSVC 2022 64-bit was not found. Install Qt 6 with Qt Gui and Widgets, then rerun. Set QT_ROOT if installed elsewhere." }
if (-not $env:VULKAN_SDK) { Fail "VULKAN_SDK is missing. Install LunarG Vulkan SDK, then reopen PowerShell." }
$glslc = Join-Path $env:VULKAN_SDK "Bin\glslc.exe"
if (-not (Test-Path $glslc)) { Fail "glslc.exe not found under VULKAN_SDK\Bin. Repair/reinstall the Vulkan SDK." }
Write-Host "Detected prerequisites:" -ForegroundColor Green
Write-Host "Visual Studio: $vs"
Write-Host "Qt:            $qtPrefix"
Write-Host "Vulkan SDK:    $env:VULKAN_SDK"
Write-Host "CMake:         $(& cmake --version | Select-Object -First 1)"
if (-not (Test-Path "CMakeLists.txt")) { Fail "Run this script from the NovaPainter repository root." }
$testFlag = if ($SkipTests) { "OFF" } else { "ON" }
& cmake -S . -B $BuildDir -G "Visual Studio 17 2022" -A x64 "-DCMAKE_PREFIX_PATH=$qtPrefix" "-DNOVA_BUILD_APP=ON" "-DNOVA_BUILD_TESTS=$testFlag" "-DNOVA_WITH_MODEL_IMPORT=OFF"
if ($LASTEXITCODE -ne 0) { Fail "CMake configure failed. Send the first CMake error for diagnosis." }
& cmake --build $BuildDir --config Release --parallel
if ($LASTEXITCODE -ne 0) { Fail "Build failed. Send the first compiler error for diagnosis." }
if (-not $SkipTests) {
    & ctest --test-dir $BuildDir -C Release --output-on-failure
    if ($LASTEXITCODE -ne 0) { Fail "One or more tests failed." }
}
$exe = Join-Path (Get-Location).Path "$BuildDir\Release\nova_painter.exe"
if (Test-Path $exe) {
    Write-Host "Build completed. App: $exe" -ForegroundColor Green
} else {
    Write-Host "Build commands completed, but expected EXE was not found: $exe" -ForegroundColor Yellow
}
