# PLANK OS 1.0

A tiny Win32 desktop-style application for Windows 10/11. It is not a bootable operating system; it is a lightweight desktop shell/demo running as a normal Windows program.

## Features
- PLANK OS desktop and taskbar
- Start menu
- Launches Windows Notepad, File Explorer and Calculator
- Clock

## Build
GitHub Actions builds the Windows executable automatically on every push to `main` and can also be started manually from the Actions tab.

The workflow checks that `PLANK-OS.exe` is no larger than 1 MiB and uploads it as a build artifact.
