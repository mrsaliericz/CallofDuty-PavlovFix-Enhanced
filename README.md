# Call of Duty · Pavlov Fix Enhanced

**Call of Duty (2003) + United Offensive**  ·  Windows  ·  Single-player campaigns

[**Download the Windows ZIP**](https://github.com/mrsaliericz/CallofDuty-PavlovFix-Enhanced/releases/latest)   ·   [Installation](#installation)   ·   [Feature comparison](#feature-comparison)   ·   [Controls](#dualsense-and-xbox-controls)   ·   [Report an issue](https://github.com/mrsaliericz/CallofDuty-PavlovFix-Enhanced/issues)

Play both campaigns on a modern display with adjustable HDR, a sharper HUD and DualSense or Xbox controls. One download covers both games. Press **F10** in game to customize your setup.

Enhanced is an independent fork by **mrsaliericz**, developed with AI assistance. **TGP482** created [the original Pavlov Fix](https://github.com/TGP482/CallofDuty-PavlovFix), including its widescreen support, controller integration and settings panel.

## Installation

1. Close both games. Back up any existing `winmm.dll` and `plugins` folder, especially if you use other mods.
2. **Extract the contents of the [release ZIP](https://github.com/mrsaliericz/CallofDuty-PavlovFix-Enhanced/releases/latest) beside `CoDSP.exe`.** The extracted `winmm.dll` and `PavlovSetup.exe` should sit next to the game executable.
3. Launch either single-player campaign normally. The first launch prepares controller icons, briefing subtitles and the 4K HUD from your installed game and Windows fonts. Leave the progress window open for a few minutes. The game continues automatically.

> [!TIP]
> Use **Graphics → 4K HUD** to switch back to the original interface, then restart the game. For unassisted hip fire, choose **Controller → Aim Assist → ADS only**. Enable subtitles in the sound settings for briefing narration.

## Feature comparison

The middle column lists features from [TGP482’s original release](README.upstream.md). The **Enhanced** column highlights additions and changes in this fork.

| Area | Original Pavlov Fix · TGP482 | **Enhanced · this fork** |
| --- | --- | --- |
| Display | Modern resolutions, widescreen HUD and menus, high-DPI fixes, internal resolution and scaling filters | **Lanczos 2** downsampling, borderless screen fitting and corrected widescreen briefing slides |
| Lighting | Brightness fixes, Xbox 360 gamma, item and objective glow | **HDR output** with paper white and peak brightness controls, calibration preview and Windows HDR switching |
| Image quality | MSAA, SMAA, anisotropic filtering, gameplay and weapon FOV controls | HDR-aware SMAA settings, optimized frame buffers and a 150% render resolution option for supersampling |
| HUD | PC and console layouts, crosshair scaling and hit indicators | **Optional 4K HUD**, sharper type, redrawn instruments and icons, right-aligned weapon selection |
| Input | Raw mouse input, side buttons, SDL3 controllers, remapping, vibration and aim assist | **DualSense and Xbox prompts**, live control diagram, ADS-only assistance, touchpad fire mode, quick grenades and revised vehicle controls |
| Campaigns | Mission select, achievements, focus-loss pause and intro skipping | **Briefing subtitles** for six CoD sequences, fog and shell shock fixes, UO sprint and Bomber HUD refinements |
| Performance | FPS limit, FPS counter and fullscreen fixes | Frame pacing changes, 117 FPS cap and HDR presentation improvements |
| Compatibility | EAX options, intro playback fixes, high-resolution screenshots and Alt+Tab fixes | Clean video margins and **experimental AMD water** for the stock campaigns |

## New in 1.3.0

- **Vehicle aim assist.** Hold L2 / LT to follow an enemy tank in Tank Drive Country, Tank Drive Town or Kursk, a fighter in Bomber, or a patrol boat during the Sicily 2 escape. Bomber adds a small lead for moving aircraft. Release and press again to select a new target.
- **Ladder controls.** The left stick lets you move back toward the middle and slows lateral movement near the edges.
- **Aiming down sights.** Full ADS uses a 15% wider field of view, capped at your normal FOV. The transition follows optical zoom to avoid a bounce when lowering the weapon. L2 / LT keeps the tank view steady.
- **United Offensive.** The binocular mask keeps its original proportions while panning. Both interior elevator controls in Sicily 1 accept a wider approach angle.

## New in 1.2.1

- **Compass and vehicles.** A faceted gold star marks objectives, including those above and below you. Redrawn tank silhouettes, rotating turret and health frame retain the original layout.
- **Sights and ammunition.** Sharper MG42, grenade and Panzerfaust reticles, clearer CoD sniper lines and redrawn ammo pickup icons.
- **Controller prompts.** DualSense and Xbox button icons appear without square brackets. Keyboard labels keep their brackets.
- **CoD ending.** The final letter after Berlin uses the installed translation and follows playback in eight timed captions for English and Czech. Enable subtitles in the sound settings.


## New in 1.2.0

- **One ZIP.** The game prepares local assets on first launch. Existing preferences are preserved.
- **HUD detail.** Redrawn Flak and tank shell, friendly soldier and arrows, refined stopwatch and sharper mission-end buttons.
- **Briefings and movies.** Lower captions in original CoD briefings and clean side margins during widescreen video playback.
- **Experimental AMD water.** A dedicated shader uses the original wave, tint and reflection textures on AMD drivers missing `GL_ATI_fragment_shader`. It targets the stock single-player materials. Tested in a standalone OpenGL scene on NVIDIA. **AMD hardware and in-game water remain unverified.** To opt out, create an empty `plugins/AMDWater.off` file and restart.

<details>
<summary>Updating, troubleshooting and uninstalling</summary>

- **Update** by extracting the new ZIP over the old edition with the games closed. The first launch rebuilds local assets. The previous separate installers are no longer required.
- **Setup** needs write access to the game folder and .NET Framework 4.8. If it fails, close both games, run `PavlovSetup.exe` manually and check `plugins/Enhanced-setup.log`. Repeat setup after changing languages. Keep generated PK3 files local.
- **Captions** require a single supported game localization with matching subtitle keys. The Stalingrad sequence uses four timed captions only for a matching script and recording. UO already includes its own briefing captions.
- **HDR** requires an HDR display and WGL_NV_DX_interop. The AMD water feature works independently of HDR. Enabling HDR can change Windows display settings.
- **Uninstall** by removing the files from the release ZIP, `plugins/Enhanced-*.done` and `plugins/Enhanced-setup.log`. Remove only the generated `zzz_DualSense.pk3`, `zzz_PavlovHUD4K.pk3`, `zzz_PavlovMeters4K.pk3` and `zzz_PavlovDetails4K.pk3` (including disabled `.off` variants) from `main` and `uo`, and `main/zzz_PavlovBriefings.pk3`. Restore your backup.

</details>

## Enhanced features

### HUD and controls

- **Optional 4K HUD.** Sharper compass markings, objective stars and pulses, stance indicators, health and ammo displays, interaction prompts, stopwatch, crosshair, mission checkboxes, cursor, scrollbars and sliders. Weapon and equipment silhouettes use a consistent outline. Large Latin lettering is rendered from Georgia outlines during local setup.
- **United Offensive.** The Bomber instrument has a redrawn dial, eight independently highlighted aircraft sections and a sharper kill counter.
- **Widescreen.** Weapon icons and slot numbers now move together to the right edge on the PC HUD. The original 4:3 layout stays in place.
- **Aim Assist.** Choose Off, On or ADS only under Controller. ADS only leaves hip fire unassisted until the sights are raised. Mounted guns keep their separate L2 / LT correction. Existing settings are preserved.
- **DualSense.** Click the touchpad to change fire mode on supported weapons. The control diagram shows sprint only in United Offensive.
- **HDR.** SMAA is disabled when HDR is enabled or set to Follow Windows. For smoother edges, try Display → Render Resolution → 150% if your GPU has headroom.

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
- **Tank missions** use separate thresholds for throttle and steering so slight sideways stick movement is less likely to cause weaving. Turret control stays independent. Hold L2 / LT to track a tank without zooming. Quick grenades stay disabled.
- **Vehicle tracking** requires controller aim assist. Point near a visible enemy and hold L2 / LT to track it. Fire manually with R2 / RT. If the target disappears, release and press again. Tracking also works in Bomber and during the Sicily 2 boat escape.
- **Button Icons** switches between DualSense and Xbox prompts independently of the physical layout. The mission objectives prompt now shows the DualSense Share icon. Icons align with the surrounding text at six font sizes. The first-launch helper builds both sets from local game fonts.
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
4. Build the first-launch helper in PowerShell from the repository root. Place it beside the game executable with the release's `PavlovIcons` directory and the bundled Ultimate ASI Loader.

```powershell
& "$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /out:PavlovSetup.exe /main:PavlovSetup /optimize+ /r:System.Drawing.dll /r:System.IO.Compression.dll /r:System.IO.Compression.FileSystem.dll (Get-ChildItem tools/Hud/*.cs).FullName tools/InstallIcons.cs tools/InstallBriefings.cs tools/PavlovSetup.cs
```

## Known limitations

Performance and variable refresh behavior depend on the driver and display. Multiplayer is outside the scope of this edition. Upstream update links and packaging scripts still refer to the original project.

## Credits and provenance

- [TGP482 and upstream contributors](https://github.com/TGP482/CallofDuty-PavlovFix/tree/f156af1bc27e80e1149c724f690d90b5a5172a8a) — original mod, preserved history and [MIT license](LICENSE). See also [third-party notices](THIRD_PARTY.md).
- [Clippy95's CoDUO-YAP](https://github.com/Clippy95/CoDUO-YAP) — technical reference for fog, widescreen blur and AMD water compatibility. That project has its own GPL-3.0 license.
