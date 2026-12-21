# Compound weapon audio

The three cuts in Source come from the curated directory of [hamsunqiu's Modern Military Weapons v0.4](https://hamsunqiu.itch.io/modern-military-weapons-sound-pack-38-wav-cc0). The pack manifest and original listings mark these recordings [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/). Times are seconds into the pack files. Each cut isolates one report, with a 45 ms fade at the end (18 ms for the carbine).

| Game layer | Pack file | Interval | Original |
| --- | --- | --- | --- |
| pistol.wav | pistols/pi_rev/pi_rev_single_near_03.wav | 0–0.550 | [Nox_Sound, revolver shots](https://freesound.org/people/Nox_Sound/sounds/541818/) |
| carbine.wav | assault_rifles/ar/ar_burst_near_02.wav | 0.167–0.260 | [Franki-01234, M16 street burst with blanks](https://freesound.org/people/Franki-01234/sounds/201668/) |
| heavy.wav | battle_rifles/br/br_single_near_01.wav | 0.335–0.870 | [Gunshot Sounds, sks.wav](https://opengameart.org/content/gunshot-sounds) |

These are design ingredients. Each slot has one recorded source. The six variations use original synthesized pressure, action noise and room reflections. No burst is baked into a gameplay wave.

## Reproduce

From the project root with NumPy and SciPy, run

    python ArtSource/Audio/mix.py ArtSource/Audio/Source Saved/Dock04/Audio/Waves

The 15-second Preview.wav beside Waves plays yard, warehouse and office in five-second groups. Each group plays pistol, carbine and heavy rifle in order.

Run UnrealEditor.exe with PointBlank.uproject and the following options, using an absolute path for the script.

    -ExecutePythonScript="ArtSource/Audio/import_audio.py" -EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities -unattended -RenderOffscreen -NoLiveCoding

The importer creates missing assets only. Reimport existing waves explicitly when updating the mix. W names encode weapon, room and variation starting at zero. MS_PB_Shot plays the Report wave parameter once per discharge. The game chooses the room at the source and applies distance and obstruction per listener.

For a mixer capture run Dock04Mode in standalone with -Dock04Check -Dock04Audio -UseSound. Keep real-time audio enabled. When running in the background add -ini:Engine:[Audio]:UnfocusedVolumeMultiplier=1.0 for the test process. Check Saved/BouncedWavFiles/CompoundAudio.wav and the PB Audio log entries for nine combinations.
