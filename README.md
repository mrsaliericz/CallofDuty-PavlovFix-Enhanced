# PavlovFix – HDR & Controller Edition

An unofficial development fork of [Call of Duty Pavlov Fix by TGP482](https://github.com/TGP482/CallofDuty-PavlovFix). TGP482 created the mod and its foundation, including controller support, widescreen fixes and the in-game settings menu. For the original releases and support, visit [the upstream project](https://github.com/TGP482/CallofDuty-PavlovFix/releases).

This edition focuses on the **Call of Duty and United Offensive single-player campaigns** on Windows. The changes here were developed by mrsaliericz with AI assistance. Please report issues specific to this edition here.

## Download and install

**[Download the latest Windows build](https://github.com/mrsaliericz/CallofDuty-PavlovFix-HDR-Controller/releases/latest)**

1. Close the game. Back up any existing mod files, especially `winmm.dll` and the `plugins` folder. If another mod uses that DLL, check compatibility before replacing it.
2. Extract the release ZIP beside `CoDSP.exe`. Use the same folder for United Offensive. Existing settings are preserved.
3. For controller icons, run `InstallIcons.exe` once after extraction. It reads your own `main/pak5.pk3` and creates `zzz_DualSense.pk3` in `main` and, if installed, `uo`. Both icon sets are included. Run it again if you install the expansion later.
4. Launch a campaign and press **F10**. For HDR, use an HDR display, turn off SMAA and set internal resolution to 150%. Enabling HDR can also switch Windows HDR. The graphics driver must support WGL_NV_DX_interop.

To uninstall, remove the files listed in the ZIP and the generated icon archives, then restore your backup. Keep the original game archives.

## What changes in the campaigns

- **HDR** — HDR uses **gamma 2.2** to preserve the intended brightness and shadow detail in dark areas. We tested HDR extensively on an OLED monitor, and the results looked excellent, especially in dark scenes. Adjust paper white from 80 to 350 nits. This path works independently of RTX HDR.
- **Supersampling** — Render above the desktop resolution and downsample with a two-pass Lanczos filter. At 150%, a 2560 × 1440 desktop uses a 3840 × 2160 internal frame. The borderless window stays at desktop size for variable refresh displays.
- **Campaign visuals** — Preserve 4∶3 briefing slides, correct widescreen shell shock and restore the sun and moon when fog is enabled.
- **Controller prompts** — Choose DualSense or Xbox icons and open View Controls in the mod settings. The font tool centers each icon between the surrounding brackets.

| Input | Campaign action |
| --- | --- |
| Hold L3 / LS | Sprint in United Offensive or run in Call of Duty |
| D-pad up / down | Quick save / quick load |
| Square / X | Use takes priority over reload |
| L1 / R1 or LB / RB | Select and throw a grenade. Hold to delay the throw |
| L2 / LT on a mounted gun | Acquire a target once per press |

Tank missions use adjusted steering and disable aim assist.

## Building from source

1. Clone with submodules or run `git submodule update --init --recursive`. Follow the [upstream build notes](README.upstream.md). Use the x86 build and set `CODDIR` to a test installation with a trailing slash before running `build.bat`. The build can copy files into that installation.
2. Build the Windows HDR helper from the repository root in an x86 Visual Studio developer prompt.

```bat
cl /nologo /std:c++20 /EHsc /O2 /MT tools\WindowsHDR.cpp opengl32.lib user32.lib gdi32.lib /Fe:WindowsHDR.exe
```

3. Put `WindowsHDR.exe` next to `CODPavlovFix.asi` in the game's `plugins` directory. Create an empty `plugins/UO-HDR.enabled` file for either campaign. Start with SMAA off and internal resolution at 150%. The HDR path requires a compatible display and WGL_NV_DX_interop. Changing HDR can also switch the Windows display mode.
4. To rebuild the optional icon installer, compile `tools/InstallIcons.cs` with the .NET Framework C# compiler and reference `System.IO.Compression.dll` and `System.IO.Compression.FileSystem.dll`. The installer reads `PavlovIcons/dsense.tga` and `PavlovIcons/xbpad.tga` from the ZIP. These textures can also be extracted from the archive generated below.
5. To generate the optional prompts, run the following in PowerShell from the repository root with Python 3 installed. Replace the example path with your local archive. Use an empty output folder for each run.

```powershell
New-Item -ItemType Directory local-icons
Set-Location local-icons
& ../tools/icons.ps1
& ../tools/xbpad.ps1
python ../tools/packpads.py "C:\Games\Call of Duty\Main\pak5.pk3"
```

Copy the generated `zzz_DualSense.pk3` into `Main` for CoD or `uo` for United Offensive. It contains both icon sets. Keep this archive local because it incorporates game font data.

## Known limitations

Selective material highlights are experimental and can darken some lamps. Leave them disabled for normal play. Performance and variable refresh behavior depend on the driver and display. Multiplayer is outside the scope of this edition. Upstream update links and packaging scripts still refer to the original project.

## Credits and provenance

- [TGP482 and upstream contributors](https://github.com/TGP482/CallofDuty-PavlovFix/tree/f156af1bc27e80e1149c724f690d90b5a5172a8a) — original mod, preserved history and [MIT license](LICENSE). See also [third-party notices](THIRD_PARTY.md).
- [Clippy95's CoDUO-YAP](https://github.com/Clippy95/CoDUO-YAP) — technical reference for the fog and widescreen blur fixes. That project has its own GPL-3.0 license.
