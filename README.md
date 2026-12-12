# RaidVisuals Live Controls

Live friendly/enemy AoE-ring controls for RaidVisuals on the Octo WoW 1.12.1
client. Use `/raidvisuals` or `/rv` to open the SlashCat-style menu.

The addon provides separate friendly and enemy visibility controls and a
model-opacity control. Friendly includes the local player's own casts. Settings
are applied to rings already visible and to newly created rings without
restarting or reloading the interface.

## Installation

1. Install the addon at `Interface\AddOns\RaidVisualsLive`.
2. Build `Native\RaidVisualsLive.dll` with Visual Studio 2019 x86 build tools,
   or use `Native\build.cmd`.
3. With WoW closed, copy the DLL to the client root.
4. Add `RaidVisualsLive.dll` to `dlls.txt`, after `ClassicAPI.dll`, when using
   VanillaFixes.
5. Launch normally and use `/rv`.

Do not remove or replace existing `dlls.txt` entries. The DLL is
signature-gated and declines to install when its checked Octo client functions
differ.

## Build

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
