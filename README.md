# MadFixes 1.0 for Madagascar PC

Unofficial patch for the 32-bit Windows version of *Madagascar* (2005).

- **Penguin Mutiny** — corrects how the game processes collisions between the player and five bowling balls (Gassy Ball Fix).
- **Marty to the Rescue** — addresses freezes after skipping either water slide cutscene.

**Testing** — I completed one full playthrough with MadFixes enabled and noticed no issues. More full runs and feedback are welcome, especially if you spot anything unexpected.

**AI assistance** — I tested the fixes in-game and shared gameplay logs with OpenAI Codex. This AI coding assistant helped me analyze the logs and game code, implement both fixes, and write automated tests.

[Download MadFixes 1.0](https://github.com/Wohingenaau/MadFixes/releases/download/v1.0/MadFixes-1.0.zip) · [Installation](#use) · [Report a problem](https://github.com/Wohingenaau/MadFixes/issues)

## Use

1. Close the game. Remove `GassyBallFix.asi` and `WaterSlideFix.asi` and disable practice and diagnostic plugins.
2. Place `MadFixes.asi` next to `Game.exe`. You need a separate 32-bit ASI loader that calls `InitializeASI` at startup.

Remove `MadFixes.asi` to uninstall. Check leaderboard rules before submitting runs.

## Build and test

Run `build.cmd` from the Visual Studio 2022 x86 Native Tools Command Prompt with C++, MASM and the Windows SDK installed. To run simulated tests too, use `build.cmd "C:\Games\Madagascar\Game\Game.exe"` with your own path.

Supported `Game.exe` SHA-256 is `a8dcfe45da2a9145528845a863101611074896f2453a4cc16a360397f7ecda28`. The slide fix also checks `Levels\rescue.stream`.
