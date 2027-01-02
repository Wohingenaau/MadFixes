# MadFixes 1.0 for Madagascar PC

Unofficial patch for the 32-bit Windows version of *Madagascar* (2005).

- **Penguin Mutiny** — corrects how the game processes collisions between the player and the five bowling balls.
- **Marty to the Rescue** — addresses freezes after skipping either water slide cutscene.

**Testing** — I completed one full playthrough with MadFixes enabled and noticed no issues. More full runs and feedback are welcome, especially if you spot anything unexpected.

**AI assistance** — I tested the fixes in-game and shared gameplay logs with OpenAI Codex. This AI coding assistant helped me analyze the logs and game code, implement both fixes, and write automated tests.

[Download MadFixes 1.0](https://github.com/Wohingenaau/MadFixes/releases/download/v1.0/MadFixes-1.0.zip) · [Installation](#use) · [Report a problem](https://github.com/Wohingenaau/MadFixes/issues)

## Use

1. Close the game and disable other practice/diagnostic plugins for a compatibility test. Remove earlier standalone `GassyBallFix.asi` and `WaterSlideFix.asi` before installing the combined patch.
2. Place `MadFixes.asi` next to `Game.exe`. A compatible 32-bit ASI loader that calls `InitializeASI` at startup is required; it is not included.
3. Launch the game normally. Remove the patch if unexpected behavior occurs.

Close the game before removing `MadFixes.asi` to uninstall. Check leaderboard rules before submitting runs.

## Build and test

Run `build.cmd` from the Visual Studio 2022 x86 Native Tools Command Prompt with C++, MASM and the Windows SDK installed. For independent simulated regression tests, run `build.cmd --selftest` (no game installation needed). To also verify the supported original files and slide hook signatures, run `build.cmd "C:\Games\Madagascar\Game\Game.exe"` with your own path. These simulations do not replace in-game testing.

Supported `Game.exe` SHA-256 is `a8dcfe45da2a9145528845a863101611074896f2453a4cc16a360397f7ecda28`. The slide fix also checks `Levels\rescue.stream` to be the original.


## Compatibility and support

Optional read-only installation check (Python 3, from the repository):

```bat
py -3 tools\check_install.py "C:\Games\Madagascar\Game"
```

This reports whether the original executable and slide level match the supported hashes and flags old standalone plugins. No files are modified or uploaded. It does not verify the ASI loader or prove in-game patch behavior.

The game executable and relevant original level file are checked before the fixes install. Other versions or conflicting patches are not supported unless independently verified. The v1.0 download checksum and release notes are on the [release page](https://github.com/Wohingenaau/MadFixes/releases/tag/v1.0).

This patch is unofficial and requires your own copy of the game; it does not distribute game files. Please use [issues](https://github.com/Wohingenaau/MadFixes/issues) for reproducible reports and [CONTRIBUTING.md](CONTRIBUTING.md) for the developer/test workflow. For bowling-ball problems, a sanitized `GassyBallFix.log` can help. Do not upload proprietary game files or personal paths.

## License and roadmap

Original MadFixes project code and documentation are available under the [MIT License](LICENSE), to the extent the contributors have rights to license them. No license to Madagascar itself, third-party game code, assets, trademarks, or an external ASI loader is granted. The short build-identification signatures are compatibility checks, not a distribution of the game.

The next priorities are repeatable Windows builds, regression tests that anyone can run without game files, gathering genuine compatibility reports, and narrowly scoped additional fixes supported by reproducible evidence. Wider modding tools and engine research remain under development separately; they are not part of this release.
