FoxGlass

FoxGlass adds a first-person camera to MGSV: The Phantom Pain. There's some clipping.. but it's not so bad I don't think I'll fix it unless there's a lot of requests.

Mostly AI-generated, fully rebuilt on the backs of giants credited below without which this would have taken much longer or more tokens/money and I would have given up. Nothing is redistributed, though the previous work was critical to finding correct meshes, camera placement/offsets, dither behavior etc.

Install with Diamond Mod Manager or Snakebite

Install Infinite Heaven r267 and IHHook r25 on MGSV 1.0.15.4.
Set 
enable_dll_loader=true
 in 
MGS_TPP\ihhook_config.lua
(should be set by default, but just in case)
Exit MGSV. For an upgrade, uninstall the previous FoxGlass package in your mod manager.
Install 
FoxGlass-v0.27.mgsv
 in Snakebite or Diamond Mod Manager. It installs both the Infinite Heaven module and 
plugins\FoxGlass.dll
Start MGSV and open FoxGlass in the Infinite Heaven menu (F3). For DLL diagnostics, check 
MGS_TPP\plugins\FoxGlass.log
The Lua log is 
MGS_TPP\plugins\FoxGlass-Lua.log

To uninstall, exit MGSV and remove FoxGlass through the mod manager that installed it.

Defaults

Setting	Default
Horizontal field of view	110° in FoxGlass views. Infinite Heaven controls its own lens settings in stock camera modes.
Camera distance adjustment	0.22 standing and crouched. Prone subtracts 0.22 from the menu value.
Camera X, Y and Z offsets	0
Depth of field focus distance and aperture	0.55 and 32
Lean bindings	Left and Right game actions. Use the dropdowns or press-or-scroll capture to rebind.
Hide chest mesh	On for outfits with a separate chest mesh.
Hide slung primary weapon	On while roaming. The slung weapon stays visible in shoulder aim and native first-person aim.
Disable gameplay camera cut-ins	On
Keep weapon raised	Off
Same controls as guibillyboy's original FPS mod:
To enter FPS : D PAD Down & ZOOM CHANGE (Right stick pressed on gamepad) or KB Up & Middle Mouse
To exit FPS : D PAD Up & ZOOM CHANGE or KB Down & Middle Mouse. You may have to press AIM again to go back to TPS.
Lean must be bound in the F3 Infinite Heaven menu under FoxGlass.

Credits

MXMSTR for the original Custom Camera Script.
guibillyboy for the FPS mod following MXMSTR's custom cam.
Real_Mindmaster for First Person Mod (Snakebite).
LilTOJustice for Immersive First Person (Snakebite).
arhivach for tppfirstperson and the trainer work used as references for camera behavior and visibility.
