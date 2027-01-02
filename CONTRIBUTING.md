# Contributing to MadFixes

MadFixes is a small, unofficial PC bug-fix project. Reproducible, narrow fixes are preferred over broad gameplay changes. The game itself and a compatible ASI loader are separate requirements.

## Report bugs
Use the issue tracker. Include your MadFixes version, whether the game and level files are unmodified, the level and steps to reproduce, expected/observed behavior, and whether removing MadFixes changes the result. For Penguin Mutiny, include which ball or contact triggers the issue; for Marty to the Rescue, specify which slide and whether its cutscene was skipped. Sanitized logs are welcome. Never upload full game executables, game streams, saves, copyrighted assets, or personal paths.

## Development
1. Fork and work in a focused branch.
2. Build from the Visual Studio x86 Native Tools command prompt; run `build.cmd --selftest` for simulated regressions without the game.
3. For local original-file checks, run `build.cmd "C:\Games\Madagascar\Game\Game.exe"` with your own legitimate installation. Do not commit the inputs or build outputs.
4. For runtime changes, test supported and unsupported input, normal gameplay, the reported edge case, and adjacent levels. Clearly separate actual gameplay observations, synthetic tests, and untested behavior.
5. Open a PR with scope, evidence, and regression results. Keep game file checks and fail-closed guards intact. Do not share any private information or proprietary binaries.

The maintainer reviews changes before merging; a passing simulation alone does not establish in-game compatibility.
