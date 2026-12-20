@echo on
set ARCH=%~1
set VCRUNTIME=%~2
set OPENSSL_SOURCE_DIR=%~3

if "%ARCH%"=="" (
    echo Please specify the architecture: x86, x64, arm, or arm64
    exit /b 1
)


if "%ARCH%"=="i686" (
    set CONFIG=VC-WIN32
    set VAR_TYPE=x64_x86
) else if "%ARCH%"=="x86_64" (
    set CONFIG=VC-WIN64A
    set VAR_TYPE=x64
) else if "%ARCH%"=="armv7" (
    set CONFIG=VC-WIN32-ARM
    set VAR_TYPE=x64_arm
) else if "%ARCH%"=="aarch64" (
    set CONFIG=VC-WIN64-ARM
    set VAR_TYPE=x64_arm64
) else (
    echo Invalid architecture specified. %ARCH%
    exit /b 1
)

if "%VCRUNTIME%"=="MT" (
    set "RTFLAG=no-shared --release"
) else if "%VCRUNTIME%"=="MTd" (
    set "RTFLAG=no-shared --debug"
) else if "%VCRUNTIME%"=="MD" (
    set "RTFLAG=--release"
) else if "%VCRUNTIME%"=="MDd" (
    set "RTFLAG=--debug"
) else (
    echo Invalid runtime specified. %VCRUNTIME%
    exit /b 1
)

@REM Visual Studio 2022 17.13 (MSVC 19.43) miscompiles OpenSSL for ARM64: with
@REM /Gs0 some functions call __chkstk before they save the return address.
set VS_PATH=
for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -version 17.14 -property installationPath`) do set "VS_PATH=%%i"
if "%VS_PATH%"=="" (
    echo Visual Studio 2022 17.14 or newer is required
    exit /b 1
)

@REM The SDK that buildForSingleArch.bat builds libpinggy with. Newer SDKs have
@REM no ARM32 libraries.
if "%WINDOWS_SDK_VERSION%"=="" (
    set WINDOWS_SDK_VERSION=10.0.19041.0
)

call "%VS_PATH%\VC\Auxiliary\Build\vcvarsall.bat" %VAR_TYPE% %WINDOWS_SDK_VERSION%


if errorlevel 1 (
    echo environment failed
    exit /b 1
)
@echo on
cd /d "%OPENSSL_SOURCE_DIR%"

set RELEASE_DIR=%HOMEDRIVE%\OpenSSL\%ARCH%\%VCRUNTIME%

perl Configure %CONFIG% ^
        %RTFLAG% no-unit-test no-tests ^
        --prefix="%RELEASE_DIR%" ^
        --openssldir="%RELEASE_DIR%"

if errorlevel 1 (
    echo configuration failed
    exit /b 1
)

nmake
if errorlevel 1 (
    echo faile nmake
    exit /b 1
)

nmake install_sw

if errorlevel 1 (
    echo faile nmake install_sw
    exit /b 1
)

@REM nmake clean
