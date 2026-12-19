# Café Project

Keep one customer executable (`cafe_order_app.exe`) and one staff executable (`cafe_staff_app.exe`) in the Executables folder. Both use the same local data files and `cafe_core.dll`. Build and test temporary executables outside the project folder. Wait for running apps to close before replacing locked files.

Build both Windows GUIs with `Backend/build.ps1 -OutputFolder <temporary directory>` outside the project. Publish the tested pair and shared library together. Launch the affected apps after each requested change. The user has given standing permission to launch them.

