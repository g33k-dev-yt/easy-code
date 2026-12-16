@echo off
rem Builds Easy-Code in Release mode, deploys the Qt runtime next to the exe,
rem zips a portable folder into releases\ and, when NSIS is installed, builds
rem the Windows installer releases\EasyCode_Setup_<version>.exe as well.
rem
rem Needs: MSVC (vcvars64.bat), CMake, Ninja, Qt 6 (QT_DIR) and Python 3 (for
rem the zip step). NSIS at "%ProgramFiles(x86)%\NSIS\makensis.exe" is optional.
rem Run from the folder that contains the Source folder, or pass the output
rem version as the first argument (default: 0.1.1).
setlocal

set "ROOT=%~dp0.."
set "TAG=%~1"
if not defined TAG set "TAG=0.1.1"

set "VCVARS="
for %%V in ("C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat"
            "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
            "C:\Program Files\Microsoft Visual Studio\2022\Professional\VC\Auxiliary\Build\vcvars64.bat"
            "C:\Program Files\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat") do (
    if not defined VCVARS if exist %%~V set "VCVARS=%%~V"
)
if not defined VCVARS (
    echo vcvars64.bat not found - open an "x64 Native Tools Command Prompt" and run cmake directly.
    exit /b 1
)
call "%VCVARS%" >nul

if not defined QT_DIR set "QT_DIR=C:\Qt\6.8.3\msvc2022_64"
if exist "%QT_DIR%\bin" set "PATH=%QT_DIR%\bin;%PATH%"

cmake -S "%ROOT%" -B "%ROOT%\build-release" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="%QT_DIR%" -DEASYCODE_BUILD_TESTS=OFF -DEASYCODE_BUILD_TOOLS=OFF
if errorlevel 1 exit /b 1
cmake --build "%ROOT%\build-release"
if errorlevel 1 exit /b 1

if exist "%ROOT%\dist\EasyCode" rmdir /s /q "%ROOT%\dist\EasyCode"
mkdir "%ROOT%\dist\EasyCode"
copy /y "%ROOT%\build-release\src\easycode\EasyCode.exe" "%ROOT%\dist\EasyCode\EasyCode.exe" >nul
if errorlevel 1 exit /b 1
xcopy /e /i /q /y "%ROOT%\assets" "%ROOT%\dist\EasyCode\assets" >nul
if errorlevel 1 exit /b 1
if exist "%ROOT%\README.md" copy /y "%ROOT%\README.md" "%ROOT%\dist\EasyCode\README.md" >nul

"%QT_DIR%\bin\windeployqt.exe" --release --no-translations --no-system-d3d-compiler --no-opengl-sw "%ROOT%\dist\EasyCode\EasyCode.exe"
if errorlevel 1 exit /b 1

rem Easy-Code is a Qt Widgets app: it never compiles DirectX shaders, so the
rem ~13 MB dxcompiler/dxil pair can go. vc_redist.x64.exe stays in the folder
rem for machines that do not have the MSVC runtime yet.
if exist "%ROOT%\dist\EasyCode\dxcompiler.dll" del /q "%ROOT%\dist\EasyCode\dxcompiler.dll"
if exist "%ROOT%\dist\EasyCode\dxil.dll" del /q "%ROOT%\dist\EasyCode\dxil.dll"

if not exist "%ROOT%\releases" mkdir "%ROOT%\releases"
python -c "import shutil, sys; shutil.make_archive(sys.argv[1], 'zip', sys.argv[2])" "%ROOT%\releases\EasyCode_Windows_%TAG%" "%ROOT%\dist"
if errorlevel 1 exit /b 1
echo.
echo Portable build: %ROOT%\dist\EasyCode\EasyCode.exe
echo Zip: %ROOT%\releases\EasyCode_Windows_%TAG%.zip

set "MAKENSIS=%ProgramFiles(x86)%\NSIS\makensis.exe"
if not exist "%MAKENSIS%" set "MAKENSIS=%ProgramFiles%\NSIS\makensis.exe"
if exist "%MAKENSIS%" (
    pushd "%ROOT%\tools"
    "%MAKENSIS%" /DEASYCODE_VERSION=%TAG% easycode.nsi >nul
    if errorlevel 1 (
        popd
        echo Installer build failed - see easycode.nsi
        exit /b 1
    )
    popd
    echo Installer: %ROOT%\releases\EasyCode_Setup_%TAG%.exe
) else (
    echo Installer skipped: NSIS not found at "%ProgramFiles(x86)%\NSIS\makensis.exe"
)
endlocal
