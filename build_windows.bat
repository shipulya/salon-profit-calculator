@echo off
chcp 65001 >nul
rem Сборка программы в Windows: компилятор MSVC (cl) либо MinGW-w64 (g++)
cd /d "%~dp0"
where cl >nul 2>nul
if %errorlevel%==0 (
    cl /nologo /std:c++17 /utf-8 /EHsc /O2 /MT /D_CRT_SECURE_NO_WARNINGS /Fe:salon.exe src\*.cpp
    del *.obj >nul 2>nul
    goto done
)
where g++ >nul 2>nul
if %errorlevel%==0 (
    g++ -std=c++17 -O2 -static -o salon.exe src/*.cpp
    goto done
)
echo Не найден компилятор C++. Откройте "x64 Native Tools Command Prompt for VS" или установите MinGW-w64.
exit /b 1
:done
if exist salon.exe echo Готово. Запуск: salon.exe
