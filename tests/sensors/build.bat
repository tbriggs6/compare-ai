@echo off
REM Build script for sensor unit tests on Windows
REM Requires: Visual Studio C++ compiler or MinGW

echo Building Sensor Unit Tests...

REM Try MSVC first (cl.exe)
where cl.exe >nul 2>&1
if %errorlevel% equ 0 (
    echo Using MSVC compiler...
    cl.exe /Fo /Fe:test_ms5637.exe test_ms5637.c /link
    cl.exe /Fo /Fe:test_si7210.exe test_si7210.c /link
    cl.exe /Fo /Fe:test_si7020.exe test_si7020.c /link
    cl.exe /Fo /Fe:test_analog.exe test_analog.c /link
    goto :done
)

REM Try gcc
where gcc >nul 2>&1
if %errorlevel% equ 0 (
    echo Using GCC compiler...
    gcc -Wall -Wextra -std=c99 -g -O2 -o test_ms5637.exe test_ms5637.c -lm
    gcc -Wall -Wextra -std=c99 -g -O2 -o test_si7210.exe test_si7210.c -lm
    gcc -Wall -Wextra -std=c99 -g -O2 -o test_si7020.exe test_si7020.c -lm
    gcc -Wall -Wextra -std=c99 -g -O2 -o test_analog.exe test_analog.c -lm
    goto :done
)

echo ERROR: No C compiler found (MSVC or GCC required)
echo Please install MinGW or Visual Studio
exit /b 1

:done
echo Build complete. Running tests...
echo.

if exist test_ms5637.exe (
    echo Running MS5637 tests...
    test_ms5637.exe
)

if exist test_si7210.exe (
    echo Running SI7210 tests...
    test_si7210.exe
)

if exist test_si7020.exe (
    echo Running SI7020 tests...
    test_si7020.exe
)

if exist test_analog.exe (
    echo Running Analog ADC tests...
    test_analog.exe
)

echo.
echo All tests completed.
