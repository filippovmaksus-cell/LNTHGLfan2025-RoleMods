# LNTHGLfan2025 Roleplay Mod Manager Build Script
# This script automates configuring and compiling the project using CMake and Qt6.

$BuildDir = "build"
$Config = "Release"

# 1. Check if CMake is installed
if (-not (Get-Command "cmake" -ErrorAction SilentlyContinue)) {
    Write-Error "CMake is not installed or not in your system PATH. Please install CMake and add it to your PATH."
    exit 1
}

# 2. Check if Qt6 is installed
# If QT_MSVC_PATH or QT_DIR environment variables are not set, we can hint at setting them.
if (-not $env:QT_DIR -and -not $env:CMAKE_PREFIX_PATH) {
    Write-Warning "QT_DIR or CMAKE_PREFIX_PATH environment variable is not set."
    Write-Warning "If the build fails to find Qt6, run this script specifying your Qt installation path, for example:"
    Write-Warning "`$env:CMAKE_PREFIX_PATH='C:\Qt\6.5.0\msvc2019_64'; .\build.ps1`"
}

# 3. Create build directory
if (Test-Path $BuildDir) {
    Write-Host "Cleaning existing build directory..." -ForegroundColor Cyan
    Remove-Item -Recurse -Force $BuildDir
}
New-Item -ItemType Directory -Path $BuildDir | Out-Null

# 4. Configure the CMake project
Write-Host "Configuring project with CMake..." -ForegroundColor Green
cmake -B $BuildDir -S . -DCMAKE_BUILD_TYPE=$Config

if ($LASTEXITCODE -ne 0) {
    Write-Error "CMake configuration failed."
    exit 1
}

# 5. Build the executable
Write-Host "Compiling source files..." -ForegroundColor Green
cmake --build $BuildDir --config $Config

if ($LASTEXITCODE -ne 0) {
    Write-Error "Compilation failed."
    exit 1
}

# 6. Copy the output executable to the /bin folder
Write-Host "Verifying executable output..." -ForegroundColor Green
$ExeName = "LNTHGLfan2025_RoleMods.exe"
$OutputSourcePath = ""

# Locate built binary (depends on build generator, MSVC places it in Release/Debug folder)
$PossiblePaths = @(
    "$BuildDir\$ExeName",
    "$BuildDir\$Config\$ExeName",
    "$BuildDir\bin\$ExeName"
)

foreach ($path in $PossiblePaths) {
    if (Test-Path $path) {
        $OutputSourcePath = $path
        break
    }
}

if ($OutputSourcePath -ne "") {
    Write-Host "Copying executable to bin/ directory..." -ForegroundColor Green
    Copy-Item -Path $OutputSourcePath -Destination "bin\$ExeName" -Force
    Write-Host "SUCCESS! Executable is located at: bin\$ExeName" -ForegroundColor Green
} else {
    Write-Error "Could not find compile output executable."
}
