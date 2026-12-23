@echo off
echo Building Kuroshio.scr for Windows 11...

where cl >nul 2>nul
if %errorlevel%==0 (
    cl /O2 /EHsc kuroshio.cpp user32.lib gdi32.lib opengl32.lib /Fe:Kuroshio.scr
    if %errorlevel%==0 (
        echo.
        echo Success! Created Kuroshio.scr
        echo Right-click Kuroshio.scr and select "Install" to set it as your Windows 11 screen saver.
        exit /b 0
    )
)

where g++ >nul 2>nul
if %errorlevel%==0 (
    g++ -O2 -mwindows kuroshio.cpp -lopengl32 -lgdi32 -luser32 -o Kuroshio.scr
    if %errorlevel%==0 (
        echo.
        echo Success! Created Kuroshio.scr
        echo Right-click Kuroshio.scr and select "Install" to set it as your Windows 11 screen saver.
        exit /b 0
    )
)

echo.
echo Error: Neither MSVC (cl.exe) nor MinGW (g++) was found in PATH.
echo Please run this from a "Developer Command Prompt for VS" or install MinGW-w64.
exit /b 1
