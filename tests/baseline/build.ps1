# Build baseline tests on Windows (no Make). Run from repo root or tests\baseline.
# Requires: gcc in PATH (e.g. MinGW, or "gcc" from Visual Studio optional tools).

$ErrorActionPreference = "Stop"
# Script lives in tests\baseline; repo root is two levels up
$Tests = Split-Path -Parent $MyInvocation.MyCommand.Path
$Top = (Resolve-Path (Join-Path $Tests "..\..")).Path
$Stubs = Join-Path $Tests "stubs"
$Modules = Join-Path $Top "modules"
$Config = Join-Path $Modules "config"
$Command = Join-Path $Modules "command"
$Inc = "-I`"$Stubs`" -I`"$Config`" -I`"$Command`" -I`"$Top`" -I`"$Modules`""
$CFLAGS = "-Wall -Wextra -g -DTESTS $Inc"

$Objs = @(
    "main.o", "test_message_sensor.o", "test_config.o", "test_command.o",
    "config_io_stub.o", "messenger_stub.o", "config.o", "command.o"
)
$Sources = @(
    "$Tests\main.c", "$Tests\test_message_sensor.c", "$Tests\test_config.c", "$Tests\test_command.c",
    "$Tests\config_io_stub.c", "$Tests\messenger_stub.c", "$Config\config.c", "$Command\command.c"
)

$cc = "gcc"
if (-not (Get-Command $cc -ErrorAction SilentlyContinue)) { $cc = "clang" }
Write-Host "Using $cc"

Push-Location $Tests
try {
    for ($i = 0; $i -lt $Sources.Length; $i++) {
        Write-Host "Compiling $($Objs[$i])..."
        & $cc $CFLAGS.Split() -c $Sources[$i] -o $Objs[$i]
    }
    Write-Host "Linking run_baseline_tests..."
    & $cc $CFLAGS.Split() -o run_baseline_tests.exe $Objs
    Write-Host "Done. Run: .\run_baseline_tests.exe"
} finally {
    Pop-Location
}
