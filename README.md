# WindowInputTester

A program for trying CommonLibraries' WindowLib, and its keyboard and mouse input, by hand and for measuring them.  It
needs CommonLibraries beside it, and opens CommonLibraries' Goober scene when it starts.

- Visual Studio: `WindowInputTester.sln`, Release x64.
- Linux: the commands are at the top of `CMakeLists.txt`.

It runs from the `WindowInputTester` folder inside this one.  Its window is drawn with Vulkan if there is a device that
can, and otherwise, or with the argument `-gdi`, by GDI on Windows and X11Lib on Linux.

## Environment variables

| Variable | Does |
|---|---|
| `WINDOW_INPUT_TESTER_OPEN=<file>` | Opens the file at the start, as File, Open does, in Goober's place; `none` opens nothing. |
| `WINDOW_INPUT_TESTER_SLOW_PAINT_MS=<n>` | Paints all the time, each paint taking at least n milliseconds. |
| `WINDOW_INPUT_TESTER_LONG_WORK=<after>,<for>` | Works once without answering the window, that many milliseconds after the start and for that many. |
| `WINDOW_INPUT_TESTER_VERIFY_REDRAW` | Checks each partial paint against drawing the whole window, and logs where they differ. |

The first three are for the measuring scripts below, which set them.

## Measures

`Measures` has the scripts that time input, for the scenes in CommonLibraries' `Libraries/WindowLib/WindowThreads.txt`.
How each is run is at its top.

- `RunScenes.ps1` runs scenes S1 to S7 on Windows, in this program, HCP65-IDE, the HCP65 emulator and LogiCim.  Don't use
  the keyboard or mouse while it runs.
- `RunScenesLinux.py` runs scene S7 on Linux, on an X server of its own.
- `InputLatency.ps1` drives one scene, and `InputLatency.py` sums up what it measured.
