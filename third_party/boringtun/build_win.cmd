@echo off
setlocal enabledelayedexpansion

set LIB_NAME=boringtun.dll
set X64_TARGET=x86_64-pc-windows-msvc
set X86_TARGET=i686-pc-windows-msvc

:: Ensure targets are installed
rustup target add %X64_TARGET%
rustup target add %X86_TARGET%

:: Build x86
echo Building for %X86_TARGET%...
cargo build --release --target %X86_TARGET%
if errorlevel 1 (
    echo ERROR: x86 build failed
    exit /b 1
)

:: Build x64
echo Building for %X64_TARGET%...
cargo build --release --target %X64_TARGET%
if errorlevel 1 (
    echo ERROR: x64 build failed
    exit /b 1
)

:: Find output dylibs
for /f "delims=" %%f in ('dir /s /b "target\%X64_TARGET%\release\%LIB_NAME%" 2^>nul') do set X64_LIB=%%f
for /f "delims=" %%f in ('dir /s /b "target\%X86_TARGET%\release\%LIB_NAME%" 2^>nul') do set X86_LIB=%%f

echo x64: %X64_LIB%
echo x86: %X86_LIB%

if "%X64_LIB%"=="" (
    echo ERROR: x64 DLL not found
    exit /b 1
)
if "%X86_LIB%"=="" (
    echo ERROR: x86 DLL not found
    exit /b 1
)

:: Copy to bin directories
if not exist bin\x64 mkdir bin\x64
if not exist bin\x86 mkdir bin\x86

copy /y "%X64_LIB%" bin\x64\%LIB_NAME%
copy /y "%X86_LIB%" bin\x86\%LIB_NAME%

echo.
echo Done:
echo   bin\x64\%LIB_NAME%
echo   bin\x86\%LIB_NAME%