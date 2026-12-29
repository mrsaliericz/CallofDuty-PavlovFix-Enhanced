# PavlovFix – HDR & Controller Edition

An unofficial fork of [Call of Duty Pavlov Fix by TGP482](https://github.com/TGP482/CallofDuty-PavlovFix). TGP482 created the mod and its foundation, including controller support, widescreen fixes and the in-game settings menu. For the original releases and support, visit [the upstream project](https://github.com/TGP482/CallofDuty-PavlovFix/releases).

This edition focuses on the **Call of Duty and United Offensive single-player campaigns** on Windows. The changes here were developed by mrsaliericz with AI assistance. Please report issues specific to this edition here.

### New in 1.1.0

- **Optional 4K HUD.** Sharper compass markings, objective stars and pulses, stance indicators, health and ammo displays, interaction prompts, stopwatch, crosshair, mission checkboxes, cursor, scrollbars and sliders. Weapon and equipment silhouettes use a consistent outline. Large Latin lettering is rendered from Georgia outlines at installation time.
- **United Offensive.** The Bomber instrument has a redrawn dial, eight independently highlighted aircraft sections and a sharper kill counter.
- **Widescreen.** Weapon icons and slot numbers now move together to the right edge on the PC HUD. The original 4:3 layout stays in place.
- **Aim Assist.** Choose Off, On or ADS only under Controller. ADS only leaves hip fire unassisted until the sights are raised. Mounted guns keep their separate L2 / LT correction. Existing settings are preserved.
- **DualSense.** Click the touchpad to change fire mode on supported weapons. The control diagram shows sprint only in United Offensive.
- **HDR.** SMAA is disabled when HDR is enabled or set to Follow Windows. For smoother edges, try Display → Render Resolution → 150% if your GPU has headroom.

## Download and install

**[Download the latest Windows build](https://github.com/mrsaliericz/CallofDuty-PavlovFix-HDR-Controller/releases/latest)**

1. Close the game. Back up any existing mod files, especially `winmm.dll` and the `plugins` folder. If another mod uses that DLL, check compatibility before replacing it.
2. Extract the release ZIP beside `CoDSP.exe`. Use the same folder for United Offensive. Existing settings are preserved.
3. For controller icons, run `InstallIcons.exe` once after extraction. It reads your own `main/pak5.pk3` and creates `zzz_DualSense.pk3` in `main` and, if installed, `uo`. Both icon sets are included. Run it again if you install the expansion later.
4. For briefing subtitles in the original Call of Duty, run `InstallBriefings.exe` and enable subtitles in the game. It reads your installed voice and language files and creates `main/zzz_PavlovBriefings.pk3`. It requires a single game localization with matching subtitle keys. The Stalingrad sequence uses four timed captions only when the recording and script match the tested version. Other recordings retain their original timing. United Offensive already includes briefing subtitles.
5. For the optional **4K HUD**, close both games and run `InstallHUD.exe` in the game folder. Allow a few minutes and keep the window open until it finishes. It builds three local archives per installed campaign using your game files and Windows fonts. Run it again after installing UO. Use **Graphics → 4K HUD** to switch between the new and original HUD, then fully restart the game. The game needs write access to its folders. Keep the generated archives local.
6. Launch a campaign and press **F10**. For HDR, use an HDR display, turn off SMAA and set internal resolution to 150%. Enabling HDR can also switch Windows HDR. The graphics driver must support WGL_NV_DX_interop.

**Updating from 1.0.1?** Extract the ZIP over the previous version with both games closed. Run `InstallHUD.exe` if you want the new HUD. Existing controller icons and briefing subtitles can stay in place.

**Updating from 1.0.0?** Extract the new ZIP over the previous version and rerun `InstallIcons.exe` for the Share icon. Run `InstallBriefings.exe` for the new subtitles. After changing game languages, remove `main/zzz_PavlovBriefings.pk3` and regenerate it.

To uninstall, delete only the generated `zzz_PavlovHUD4K.pk3`, `zzz_PavlovMeters4K.pk3` and `zzz_PavlovDetails4K.pk3` files (including any `.off` variants) from `main` and `uo`. Then remove the files listed in the ZIP, the generated icon archives and `main/zzz_PavlovBriefings.pk3`, then restore your backup. Keep the original game archives.

## What's new compared with the original PavlovFix

These changes build on [TGP482's PavlovFix at f156af1](https://github.com/TGP482/CallofDuty-PavlovFix/tree/f156af1bc27e80e1149c724f690d90b5a5172a8a). The original already includes controller support, widescreen fixes, internal resolution scaling and the F10 settings panel.

### HDR and picture quality

- **Brighter explosions, fire and lights.** The brightest parts of an explosion, a flame or a light can shine above ordinary white while nearby walls and shadows keep their usual brightness. On our OLED monitor, this extra contrast made bright effects stand out more clearly than in SDR, especially at night.
- **How HDR improves on SDR.** The game renders into a high-precision buffer that preserves brightness values above SDR white. The HDR output uses that extra range and gradually rolls off highlights toward the display's peak. Simply putting a finished SDR image in an HDR signal would lose those brighter values. The effect varies by scene and works independently of RTX HDR.
- **Measured highlights.** With Paper White at 300 nits and Peak Brightness at 550 nits, three United Offensive test scenes reached **538, 384 and 534 nits** respectively. These are peak values calculated by the game's HDR output shader, before the monitor processes the image.
- **Shadow detail.** The HDR conversion uses gamma 2.2 for ordinary tones. We tested it extensively on an OLED monitor and found that dark scenes retained clear shadow detail.
- **Calibration.** Set Paper White from 80 to 350 nits and let the game detect peak brightness or set it manually up to 4,000 nits. The in-game and F10 menus show a preview with bright patterns, reference white and dark steps.
- **Windows integration.** Choose Off, On or Follow Windows. The helper targets the game's monitor and tries to restore its previous HDR state on exit. The game checks HDR availability again after display changes and can fall back to SDR.
- **Xbox 360 gamma.** The optional correction now works in HDR and adjusts midtones while preserving reference white and bright highlights.

### Resolution, fullscreen and performance

- **Lanczos 2 downsampling.** A new two-pass filter joins Point and Bilinear. At 150% on a 2560 × 1440 monitor, the game renders at 3840 × 2160 and scales the full frame back to the screen.
- **Borderless fullscreen.** The window matches the monitor exactly, independently of internal resolution and SMAA. This fixes cropped supersampled frames, the visible taskbar and the thin bottom strip.
- **Variable refresh.** We verified G-SYNC with HDR in United Offensive at a 120 FPS cap. A 117 FPS option leaves headroom on 120 Hz displays. Enable variable refresh in your driver.
- **Frame pacing.** The limiter accounts for time already spent on the frame and skips extra waiting when a frame runs long.
- **Rendering efficiency.** SDR uses a lighter 8-bit scene buffer. The renderer avoids extra MSAA copies where possible, reuses shadow checks and skips unnecessary work when there are no eligible shadow casters.
- **HDR presentation.** OpenGL shares the frame with Direct3D 11 on the GPU. A single presentation path keeps the game from switching back to SDR during startup or a graphics restart.

### Campaign fixes

- **Briefing subtitles.** Connects up to 62 existing subtitle entries to the narration across six original Call of Duty briefings, including Stalingrad.
- **Sun and moon.** Both campaigns keep the sun and moon visible with fog enabled while preserving fog in the rest of the scene.
- **Mission briefings.** Each slide keeps its original 4∶3 proportions on widescreen displays, including slides after the first.
- **Shell shock.** Corrected the widescreen blur area to address white flashes, doubled outlines and crashes while keeping the game's original effect and timing.
- **Activision intro.** A short delay after graphics initialization gives the first movie time to start without overlapping the renderer restart.

### DualSense and Xbox controls

These are the default bindings. The first button name is for DualSense and the second is for Xbox.

- **Hold L3 / LS** to sprint in United Offensive. Pressing the stick no longer changes the firing mode.
- **D-pad up / down** saves or loads a quicksave. Loading cancels any pending grenade throw.
- **Square / X** prioritizes Use over Reload near an interactive object or while operating a mounted weapon. Planting explosives no longer triggers a simultaneous reload.
- **L1 or R1 / LB or RB** selects and throws the equipped grenade type. Tap to throw or hold and release to control the timing. Switching weapons, firing or opening the menu cancels a pending throw. Triangle / Y still switches weapons.
- **L2 / LT on a mounted machine gun** makes one smooth aim correction toward a visible target. Hold the trigger to stay in control without snapping between enemies. Release and press again to reacquire.
- **Tank missions** use separate thresholds for throttle and steering so slight sideways stick movement is less likely to cause weaving. Turret control stays independent. Aim assist and quick grenades are disabled on the three supported tank maps.
- **Button Icons** switches between DualSense and Xbox prompts independently of the physical layout. The mission objectives prompt now shows the DualSense Share icon. Icons align with the surrounding text at six font sizes. The included installer builds both sets from local game fonts.
- **Controller → View Controls** opens an interactive diagram in the game menu or F10 panel. It highlights pressed buttons and reflects the selected layout, Southpaw mode and campaign.

### Keyboard shortcuts

- **F10** opens settings and **F9** remains available for quick load. The mod no longer handles F6, F7, Shift + F8 or F11 for debugging. Standard HDR remains available with the experimental material boost removed.

## Building from source

1. Clone with submodules or run `git submodule update --init --recursive`. Follow the [upstream build notes](README.upstream.md). Use the x86 build and set `CODDIR` to a test installation with a trailing slash before running `build.bat`. The build can copy files into that installation.
2. Build the Windows HDR helper from the repository root in an x86 Visual Studio developer prompt.

```bat
cl /nologo /std:c++20 /EHsc /O2 /MT tools\WindowsHDR.cpp opengl32.lib user32.lib gdi32.lib /Fe:WindowsHDR.exe
```

3. Put `WindowsHDR.exe` next to `CODPavlovFix.asi` in the game's `plugins` directory. Create an empty `plugins/UO-HDR.enabled` file for either campaign. Start with SMAA off and internal resolution at 150%. The HDR path requires a compatible display and WGL_NV_DX_interop. Changing HDR can also switch the Windows display mode.
4. To rebuild the installers, compile `tools/InstallIcons.cs` and `tools/InstallBriefings.cs` separately with the .NET Framework C# compiler and reference `System.IO.Compression.dll` and `System.IO.Compression.FileSystem.dll`. The icon installer reads `PavlovIcons/dsense.tga` and `PavlovIcons/xbpad.tga` from the ZIP. These textures can also be extracted from the archive generated below.
5. To generate the optional prompts, run the following in PowerShell from the repository root with Python 3 installed. Replace the example path with your local archive. Use an empty output folder for each run.

```powershell
New-Item -ItemType Directory local-icons
Set-Location local-icons
& ../tools/icons.ps1
& ../tools/xbpad.ps1
python ../tools/packpads.py "C:\Games\Call of Duty\Main\pak5.pk3"
```

Copy the generated `zzz_DualSense.pk3` into `Main` for CoD or `uo` for United Offensive. It contains both icon sets. Keep this archive local because it incorporates game font data.

Build the optional HUD installer from the repository root in PowerShell with .NET Framework 4.8:

```powershell
& "$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /out:InstallHUD.exe /optimize+ /r:System.Drawing.dll /r:System.IO.Compression.dll /r:System.IO.Compression.FileSystem.dll (Get-ChildItem tools/Hud/*.cs).FullName
```

## Known limitations

Performance and variable refresh behavior depend on the driver and display. Multiplayer is outside the scope of this edition. Upstream update links and packaging scripts still refer to the original project.

## Credits and provenance

- [TGP482 and upstream contributors](https://github.com/TGP482/CallofDuty-PavlovFix/tree/f156af1bc27e80e1149c724f690d90b5a5172a8a) — original mod, preserved history and [MIT license](LICENSE). See also [third-party notices](THIRD_PARTY.md).
- [Clippy95's CoDUO-YAP](https://github.com/Clippy95/CoDUO-YAP) — technical reference for the fog and widescreen blur fixes. That project has its own GPL-3.0 license.
