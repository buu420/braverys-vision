# Bravery's Vision

Bravery's Vision adds screen-reader speech and combat audio cues to **DISSIDIA FINAL FANTASY NT**. The beta supports **64-bit Windows, English game text, and Steam Free Edition build 4740933** (Steam app 921590).

## Install

- **Amethyst Accessibility Mod Manager.** Refresh the Buu420 source, select **DISSIDIA FINAL FANTASY NT Free Edition**, and install **Bravery's Vision 0.1.2** from the Beta channel. The install check verifies the game build and the existing DirectInput loader. [Buu420 catalog](https://github.com/buu420/buu-s-mods)
- **Manual download.** Download **BraverysVision-0.1.2-Windows.zip**, extract it outside the game folder, and follow **Start Here.txt**. Both packages contain Prism, OpenAL Soft and the wall-run sound. [Downloads](https://github.com/buu420/braverys-vision/releases/tag/v0.1.2)

Start your screen reader before launching the game with Steam. Navigate with the game's own keyboard or controller bindings.

## Reader commands

| Key | Action |
| --- | --- |
| F11 | Repeat the selected item or read the screen |
| Ctrl+Shift+F11 | Read the current screen and displayed controls |
| Ctrl+F11 | Read help or information for the current target |
| Ctrl+Alt+F11 | Read the last complete Briefing captured in this session |
| Alt+F11 | Stop speech |
| Alt+Shift+F11 | Toggle the target beacon |

The reader announces supported menu selections, dialogs, tutorials, battle setups, and visible combat status. Use the target beacon to hear the selected target's horizontal radar direction. The separate one-shot wall-run cue sounds when there is a wall-run opportunity. [Target beacon](docs/beacon.md) · [Wall-run cue](docs/climb.md)

To adjust the cues, open **Options → Accessibility**. Use Previous Tab from Display or Next Tab from Language. Use Up and Down to select **Target Beacon Volume** or **Wall-Run Cue Volume**, then Left and Right to change it. Changes apply immediately and save independently. Zero mutes that cue.

## Testing Options in 0.1.2

The Accessibility hint and sliders now appear inside the game window. To test the focus fix, open Options from the title menu, switch away with Alt+Tab and switch back. Try it again on the Wall-Run Cue Volume row. Check whether the game stays open and the reader announces the selected row when you press F11.

If the game minimizes unexpectedly, close it and copy the log before launching again. In Steam, choose **Manage → Browse local files** and open **Accessibility → Logs → runtime.log**. Each launch replaces this file. Include your display mode, screen reader and the last thing you heard. Review the log before sharing because it may contain on-screen text.

## Beta coverage

First launch reads the text and voice language choices, the settings confirmation, and the save notices. The first Start sequence reads the highlighted summonstone, its revealed summon and effects, and the three Player Name pages.

The menus exercised in the background audit included startup, Options, the Missions overlay, Sparring rules, stage and summon selection, the final Briefing, and Sparring Pause. The reader also announced the Gauntlet Basic trial. Vaan's two HP attacks are read as their names appear on the Briefing card. Tutorials and combat status have additional targeted coverage from earlier builds.

The Sparring Customize overlay can read placeholder symbols. Deeper Gauntlet routes, online play and unlock-dependent screens need more testing. Recent background tests verified native game data and speech requests. Audible NVDA output on this public beta awaits a listening test. [Coverage details](docs/coverage.md)

For feedback, include the screen, selected item or action, input device, and what you expected to hear. [Report an issue](https://github.com/buu420/braverys-vision/issues)

## Build

Use CMake 3.21 or newer, Visual Studio 2022 Build Tools with the Desktop development with C++ workload, and 64-bit Windows. Run `tools/Build.ps1 -Configuration Release` to build the loader and run the test suite. For the separate native forwarding check, install Python and pefile and run `python tests/native_checks.py .build/Release/dinput8.dll`.

Developer deployment uses `tools/Deploy.ps1 -GameDirectory "<Steam game folder>"` after placing the packaged x64 Prism DLL and its notices in the game's Accessibility folder. Close the game before deploying.

The mod source is GPL-3.0. Third-party libraries and the supplied wall-run audio retain their own terms. [Third-party notices](THIRD_PARTY_NOTICES.md)
