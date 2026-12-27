# CatPet

A tiny desktop cat for Windows. One portable EXE, five coats, and a weakness for your cursor. Built with C++ and Win32.

<p align="center">
  <a href="https://github.com/VYAREY/CatPet/raw/refs/heads/main/media/catpet.mp4"><img src="media/catpet.gif" width="344" height="344" alt="A black CatPet chases the pointer, pounces, washes its face and falls asleep."></a>
</p>

<p align="center">
  <a href="https://github.com/VYAREY/CatPet/raw/refs/heads/main/media/catpet.mp4"><strong>16-second demo · MP4 · 1080×1080 at 60 fps</strong></a> ·
  <a href="https://vyarey.github.io/CatPet/">Download for Windows</a> ·
  <a href="#build-from-source">Build from source</a> ·
  <a href="LICENSE">Apache 2.0</a>
</p>

## Meet your cat

Run `CatPet.exe` on Windows 10 or 11 (x64). Pick a coat and a size, then click **Save**.
The cat walks over your windows and lets clicks pass through to the app underneath.

- **Play.** Wiggle the pointer left and right a few times. Your cat crouches, chases it and takes a swipe.
- **Take a break.** After 20 seconds without input, the cat heads for a corner to nap. Move the mouse or press a key to wake it.
- **Change its look.** Click the cat in the system tray or run the EXE again. Choose from five coats and four sizes, or customize the fur, markings, eyes and pupils.
- **Pause or quit.** Right-click the tray icon for **Pause**, **Resume** or **Exit**. Closing the settings window leaves the cat running.

<details>
<summary>See the settings window</summary>

![CatPet settings with a live preview and fur, eye, pattern and size controls](media/settings.png)

</details>

## What runs on your PC

CatPet runs locally in one process. It makes no network requests and contains no telemetry, updater or mining code.
The application draws the cat on the CPU, so you can expect some CPU activity while it moves.

| What to check | Where to look |
| --- | --- |
| Cursor and idle time | [app.h](app.h) calls `GetCursorPos` for the pointer position and `GetLastInputInfo` for the last input time. [motion.h](motion.h) uses these values to decide when to play or sleep. The app does not record keystrokes or save pointer history. |
| Files on disk | [app.h](app.h) saves appearance and size in `%APPDATA%\CatPet\native.ini` using a temporary file in the same folder. If those settings are missing, it checks for older DeskCat preferences under `%APPDATA%\DeskCat`. |
| Animation | [model.h](model.h) builds and draws the 3D model with flat colors. [motion.h](motion.h) handles poses and turns. [menu.h](menu.h) draws the controls and live preview. |
| Build and startup | [build.cmd](build.cmd) calls the local Windows resource compiler, C++ compiler and linker. [main.cpp](main.cpp) starts the app. The separate [test code](test.h) is excluded from a normal build. |

To run a copy you compiled yourself, follow the steps below. The build script downloads nothing.

## Build from source

1. On **64-bit Windows**, install **Visual Studio 2022** or **Build Tools for Visual Studio 2022**.
   In Visual Studio Installer, select **Desktop development with C++**, including **MSVC v143 x64/x86 build tools** and a **Windows 10 or 11 SDK**.
2. Select **Code → Download ZIP** on this repository and extract the archive. Open PowerShell in the folder containing `build.cmd`.
3. Build the application and start it.

   ```powershell
   .\build.cmd
   .\bin\CatPet.exe
   ```

The only file you need to keep is **`bin\CatPet.exe`**. The build embeds [cat.ico](cat.ico) and links the C++ runtime statically. Python and Pillow are only needed if you want to regenerate the icon with [icon.py](icon.py).

<details>
<summary>Optional test build</summary>

From the same folder, build and run the test executable.

```powershell
.\build.cmd test
Start-Process -FilePath .\bin\check.exe -Wait
Get-Content .\headings.txt, .\simulation.txt
```

Look for `errors: 0` in the direction checks and `invalid 0` in the simulated hour of activity. The test also writes preview images, including `poses.png` and `headings.png`, to the current folder.

</details>
