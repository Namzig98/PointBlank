# Blender to Unreal

Start with PB-04. Export a single reusable crate before producing a modular building set. Blender 5.2.2 LTS and Unreal 5.9 are the kickoff reference versions.

1. Agree size, pivot, grid and path with Level Design. Use metric dimensions and apply rotation and scale. Build a 1 m cube-shaped crate with a bottom-center origin. Preserve legible edges and outward normals.
2. Save editable source at ArtSource/Environment/Dock04/SM_PB_Crate_01.blend and export selected mesh only to the same stem with .fbx. Keep backup files and caches out of Git. Record unit settings, axes, export options and provenance. Confirm license before adding third-party material.
3. Provide surface UVs, a stable material slot order and simple box collision in Unreal. If using baked lighting, verify a non-overlapping lightmap UV channel. Prefer reusable materials and tiling surfaces. Avoid automatic duplicate materials.
4. Technical Art owns import into /Game/PointBlank/Environment/Dock04/SM_PB_Crate_01 with uniform scale 1. Check 100 cm bounds on each axis, floor contact, snapping, shading, player collision and traces. Correct scale in the source/export pipeline. Reimport and compare bounds, pivot, collision and material assignments.
5. Submit source, export, imported asset, settings and review captures together. Identify the exact .uasset path before editing. Keep tests out of production maps. Scale up to a container and one warehouse bay after approval.

Use SM_PB_ for static meshes, SK_PB_ for skeletal meshes, M_PB_ for masters, MI_PB_ for instances and T_PB_ for textures. Preserve existing asset names and references. Skeletal exports require Animation approval of bind pose, skeleton and sockets before replacement.
