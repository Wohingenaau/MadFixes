# MadFixes 1.0 for Madagascar PC

Unofficial community patch for the 32-bit Windows game. This repository contains only the patch source, build script and tests. No game files or ASI loader are included.

* Penguin Mutiny — balls.c includes fix.c. The x86 hooks in stubs.asm temporarily swap the processing order for verified player and basketball contacts, then restore it. GassyBallFix.log reports startup and the first applied swap.
* Marty to the Rescue — slides.c includes WaterSlideFix.c. The first recovery handles stalled camera progress after skipping. The second handles a stalled distance check after a near miss. Neither sets the player position.
* entry.c initializes both fixes independently. There are no practice or save state features.

[Download MadFixes 1.0](https://github.com/Wohingenaau/MadFixes/releases/download/v1.0/MadFixes-1.0.zip) · [Installation](#use) · [Report a problem](https://github.com/Wohingenaau/MadFixes/issues)

## Build and test

Use the x86 Native Tools Command Prompt for Visual Studio 2022 with Desktop development with C++, MASM and a Windows SDK. Run `build.cmd` to build MadFixes.asi and check its exported entry point. The script also looks for VS 2022 Professional at its default location if cl.exe is unavailable.

To build and run the local checks, supply the absolute path to your supported game executable, for example `build.cmd "C:\Games\Madagascar\Game\Game.exe"`. Keep Levels\rescue.stream in its original location. Tests use simulated contacts and scene states. They do not verify a full playthrough.

Supported Game.exe SHA-256 is `a8dcfe45da2a9145528845a863101611074896f2453a4cc16a360397f7ecda28`. The slide fix additionally checks Levels\rescue.stream.

## Use

With the game closed, remove the standalone GassyBallFix.asi and WaterSlideFix.asi and disable practice and diagnostic plugins. Place MadFixes.asi next to Game.exe. A 32-bit ASI loader that calls InitializeASI at startup is required. Remove MadFixes.asi to uninstall. Check with leaderboard moderators before submitting runs.

