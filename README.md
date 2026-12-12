# RaidVisuals Live Controls

Live friendly/enemy AoE-ring controls for RaidVisuals on the Octo WoW 1.12.1
client. Use `/raidvisuals` or `/rv` to open the SlashCat-style menu.

The addon provides separate friendly and enemy visibility controls and a
model-opacity control. Friendly includes the local player's own casts. Settings
are applied to rings already visible and to newly created rings without
restarting or reloading the interface.

![RaidVisuals Live controls](screenshots/raidvisuals-menu.png)

![Friendly Hurricane ring hidden while another AoE remains visible](screenshots/hurricane-ring.png)

## Installation

1. Install the addon at `Interface\AddOns\RaidVisualsLive`.
2. Close WoW.
3. Double-click `install_dependencies.bat`.
4. Launch normally and use `/rv`.

The installer detects a standard OctoWoW AddOns layout, or asks for the folder
containing `WoW.exe`. It downloads the DLL from the latest GitHub release,
verifies that it is a 32-bit Windows DLL, copies it to the WoW root, and adds it
to `dlls.txt` after `ClassicAPI.dll`. Existing `dlls.txt` entries are preserved
and the original file is backed up before its first change.

No Visual Studio, command-line knowledge, or manual `dlls.txt` edit is required
for normal installation. The installer does not launch the game or change
antivirus settings. If the DLL disappears after copying, check Windows Security
Protection History/quarantine and rerun it only if you trust the release.

## Building from source

From a Visual Studio 2019 x86 developer environment:

```bat
cd Native
build.cmd
```

The output is a 32-bit Windows DLL with a `Load` export for VanillaFixes.

## Notes

- Friendly/enemy visibility and opacity are saved in `RaidVisualsLiveDB`.
- Opacity affects the whole dynamic-object M2, not only ring pixels.
- Unknown caster reactions fail open and remain visible.
- Native client modification may carry server or anti-cheat risk. No safety
  guarantee is made.
- The implemented client internals were informed by the GPLv3 ClassicAPI
  reverse-engineering research.

## License

GPL-3.0-or-later. See [LICENSE](LICENSE).
