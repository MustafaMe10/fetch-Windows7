# Windows 7 port status

This branch is the native Windows port of Aerofyl Fetch.

## Target

- Windows 7 SP1 x64 (primary target)
- ConEmu recommended for ANSI color and cursor-control rendering
- No WSL, Cygwin, MSYS runtime, or Linux subsystem in the finished executable

## Porting approach

The renderer and logo-processing code should remain as close to upstream as possible.
Operating-system discovery, terminal input/output, timing, and system-stat collection
are being moved behind a Windows platform layer.

The first platform layer currently exposes Win32 implementations for:

- Console dimensions
- Physical memory totals and availability
- System uptime
- Computer name
- CPU model name from the Windows registry
- Non-blocking key input
- Millisecond sleeps

## Compatibility notes

Windows 7 does not implement the Windows 10 virtual-terminal console mode.
ConEmu is therefore the recommended host for ANSI escape sequences and interactive
cursor control. The executable itself remains a native Win32 program; ConEmu is
not linked into it and is not a runtime dependency.

## Current status

This is an in-progress port, not a release. The upstream POSIX entry points and
Linux-specific system-information providers have not all been replaced yet.
Do not treat this branch as a working Windows build until the Windows CI build
and an interactive test in Windows 7/ConEmu both pass.
