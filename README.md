# FoxGlass

FoxGlass adds a first-person camera to *Metal Gear Solid V: The Phantom Pain*. Some clipping remains, but I don't plan to change it unless there's demand.

## Install

1. Install **Infinite Heaven r267** and **IHHook r25** on MGSV **1.0.15.4**.
2. Check that `MGS_TPP\ihhook_config.lua` contains `enable_dll_loader=true`. This should be the default.
3. Exit MGSV. If you're upgrading, uninstall the previous FoxGlass package in your mod manager.
4. Install `FoxGlass-v0.27.mgsv` with Diamond Mod Manager or SnakeBite. If you built it yourself, select `builds\FoxGlass-v0.27.mgsv`. The package includes both the Infinite Heaven module and `plugins\FoxGlass.dll`.
5. Start MGSV, press **F3**, and open **FoxGlass** in the Infinite Heaven menu.

For diagnostics, check `MGS_TPP\plugins\FoxGlass.log` (DLL) and `MGS_TPP\plugins\FoxGlass-Lua.log` (Lua).

To uninstall, exit MGSV and remove FoxGlass with the mod manager you used to install it.

## Build from source

For the Infinite Heaven edition, you'll need Windows, the MSVC x64 C++ build tools, MGSV 1.0.15.4, and SnakeBite with `makebite.exe`. Run these commands in PowerShell from the repository root:

```powershell
.\Build-WeaponVisibility.ps1
.\Build-StandaloneCamera.ps1 -InfiniteHeaven
```

Both scripts create `builds\` automatically. Git ignores this directory. The first script compiles `builds\FoxGlass.dll`. The second packages that DLL and `FoxGlass.lua` into `builds\FoxGlass-v0.27.mgsv`. Rerun the first script after changing `WeaponVisibility.cpp`.

The packaging script defaults to `E:\SteamLibrary\steamapps\common\MGS_TPP` and `E:\Games\SnakeBite`. Use `-GamePath` and `-SnakeBitePath` to override them, or `-PackageVersion` to change the version.

Omitting `-InfiniteHeaven` builds the standalone preview instead. It requires `Camera-Source.zip` in the parent directory of the repository and the original game archive (`master\0\00.dat.original` under the game directory, or specify `-StockArchive`).

## Controls

FoxGlass uses the same controls as guibillyboy's original FPS mod.

| Action | Gamepad | Keyboard and mouse |
| --- | --- | --- |
| Enter first person | D-pad down + press right stick (Zoom Change) | Up arrow + middle mouse |
| Exit first person | D-pad up + press right stick (Zoom Change) | Down arrow + middle mouse |

If the camera stays in first person, press Aim again. Configure lean bindings under **F3 → FoxGlass** using the dropdowns or press-or-scroll capture.

## Defaults

| Setting | Default |
| --- | --- |
| Horizontal field of view | 110° in FoxGlass views. Infinite Heaven controls the lens in stock camera modes. |
| Camera distance adjustment | 0.22 standing and crouched. Prone subtracts 0.22 from the menu value. |
| Camera X, Y and Z offsets | 0 |
| Depth of field focus distance and aperture | 0.55 and 32 |
| Lean bindings | Left and Right game actions |
| Hide chest mesh | On for outfits with a separate chest mesh |
| Hide slung primary weapon | On while roaming. The weapon stays visible in shoulder aim and native first-person aim. |
| Disable gameplay camera cut-ins | On |
| Keep weapon raised | Off |

## Credits

FoxGlass was mostly AI-generated. I rebuilt it using the work below as a reference for meshes, camera placement, offsets, and dithering. None of those mods are redistributed with FoxGlass.

- MXMSTR — original Custom Camera Script
- guibillyboy — FPS mod based on MXMSTR's custom camera
- Real_Mindmaster — First Person Mod (SnakeBite)
- LilTOJustice — Immersive First Person (SnakeBite)
- arhivach — tppfirstperson and the trainer work used as references for camera behavior and visibility
