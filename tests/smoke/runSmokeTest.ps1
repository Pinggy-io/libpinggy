# Builds the connect smoke test (connect_smoke.c) against a libpinggy release
# archive and runs it. Windows; Linux and macOS use runSmokeTest.sh.
#
# Usage: runSmokeTest.ps1 -Archive <libpinggy-<version>-windows-<arch>-MT.zip> [-SmokeArgs @('-t', '90')]
#
# Needs CMake and Visual Studio with the C++ tools for this machine's CPU.
# A failure that may come from the network (exit code 10 or 11) runs once
# more. Exit code 12, 13 or 64 is a test failure. Any other code is a crash:
# the test runs again under cdb, if installed, to print a backtrace.

param(
    [Parameter(Mandatory = $true)] [string] $Archive,
    [string[]] $SmokeArgs = @()
)

$ErrorActionPreference = 'Stop'

$retryCodes = @(10, 11)
$failureCodes = @(12, 13, 64)

$workPath = Join-Path ([IO.Path]::GetTempPath()) ("pinggy-smoke-" + [guid]::NewGuid().ToString('N'))
$libPath = Join-Path $workPath 'lib'
$buildPath = Join-Path $workPath 'build'
$program = Join-Path $buildPath 'bin\connect_smoke.exe'
$logFile = Join-Path $workPath 'pinggy.log'

# The OS architecture, which is right even when PowerShell itself runs emulated.
if ([Runtime.InteropServices.RuntimeInformation]::OSArchitecture -eq 'Arm64') {
    $cmakeArch = 'ARM64'
    $debuggerArch = 'arm64'
} else {
    $cmakeArch = 'x64'
    $debuggerArch = 'x64'
}

function Write-Log {
    if (Test-Path $logFile) {
        Write-Output '--- last 100 lines of the libpinggy log ---'
        Get-Content $logFile -Tail 100
    }
}

function Write-Backtrace {
    $cdb = Join-Path ${env:ProgramFiles(x86)} "Windows Kits\10\Debuggers\$debuggerArch\cdb.exe"
    if (-not (Test-Path $cdb)) {
        Write-Output "No $cdb to print a backtrace"
        return
    }
    Write-Output '--- backtrace (cdb, a new run) ---'
    # Break only on second-chance (unhandled) exceptions, print the stacks and quit.
    $onCrash = '.echo CRASH; .exr -1; .ecxr; kb 40; ~*kb 20; lm; q'
    $commands = "sxd -c2 `"$onCrash`" av; sxd -c2 `"$onCrash`" ii; sxd -c2 `"$onCrash`" c0000409; g"
    & $cdb -G -c $commands $program @SmokeArgs
}

New-Item -ItemType Directory -Force $libPath | Out-Null
Expand-Archive -Path $Archive -DestinationPath $libPath
Write-Output "Testing $Archive"
Get-ChildItem $libPath | Format-Table Name, Length

cmake -S $PSScriptRoot -B $buildPath -A $cmakeArch "-DPINGGY_LIB_DIR=$libPath"
if ($LASTEXITCODE -ne 0) {
    throw 'CMake could not configure the smoke test'
}
cmake --build $buildPath --config RelWithDebInfo
if ($LASTEXITCODE -ne 0) {
    throw 'CMake could not build the smoke test'
}

for ($attempt = 1; $attempt -le 2; $attempt++) {
    Remove-Item $logFile -ErrorAction SilentlyContinue
    Write-Output "=== attempt $attempt"
    & $program -l $logFile @SmokeArgs
    $code = $LASTEXITCODE
    Write-Output ("=== connect_smoke exit code: {0} (0x{0:X8})" -f $code)
    if ($code -eq 0) {
        exit 0
    }
    Write-Log
    if ($retryCodes -contains $code) {
        continue
    }
    if ($failureCodes -notcontains $code) {
        Write-Output 'connect_smoke crashed'
        Write-Backtrace
    }
    exit $code
}
exit $code
