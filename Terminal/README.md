# Café terminal app

This standalone copy contains the original C++ command-line app. Build it from PowerShell with MinGW `g++` on your path. Run these commands from the project root.

```powershell
$terminalBuild = Join-Path $env:TEMP 'CafeTerminal'
& .\Terminal\build.ps1 -OutputFolder $terminalBuild
Set-Location -LiteralPath $terminalBuild
.\cafe_terminal_app.exe
```

Run the app from its build folder so it reads the copied menu and writes its accounts, orders, and wallet activity there. The first run can start with a new student or visitor account.
