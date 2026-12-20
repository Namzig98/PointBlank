# First-person weapons

Pistol.blend, P90.blend and Rifle.blend are from the [Quaternius Animated Guns Pack](https://quaternius.com/packs/animatedguns.html), June 2018, released under [CC0](https://creativecommons.org/publicdomain/zero/1.0/). Files came from this [archive](https://github.com/beep2bleep/FreeAssetsByKenneyNLandQuaternius/tree/dea756baf3b3a4889d8c245e456a4791f961578a/FreeModels%20by%20Quaternius%5BPatreon%5D/FPS/Animated%20FPS%20Guns%20-%20Jun%202018/Blends).

Range 07 uses the pistol and 7.62 rifle from this pack. The P90 remains in the source archive. The 5.56 carbine is an original low-poly game prop generated separately by `carbine.py`.

To regenerate the carbine from the project root, run `blender --background --factory-startup --offline-mode --python ArtSource/RangeWeapons/carbine.py -- Saved/Carbine`. Then run `UnrealEditor-Cmd PointBlank.uproject -run=pythonscript -script=ArtSource/RangeWeapons/import_carbine.py -unattended -nullrhi` with absolute project and script paths. This replaces only `SM_CarbineBody` and `SM_CarbineMag` in `/Game/RangeWeapons`. Both meshes share a pivot for the box magazine reload.

The meshes stand in for existing game slots. Their appearance does not change the assigned caliber or damage model. PointBlank uses original procedural reload and sight transitions in WeaponView.cpp. The source Blender animations are not required at runtime.

For the Quaternius assets, run Blender 5.2 from this directory with --background --disable-autoexec --python export.py to regenerate the FBX parts. The script uses the source vertex groups, separates the magazine and slide, adds sight details and creates a detachable box magazine for the rifle. Import as static meshes into /Game/RangeWeapons with scene conversion, materials, textures and collision generation disabled. Preserve the PB material slot names for the runtime finishes. The seven ready-to-use Unreal assets are already included.
