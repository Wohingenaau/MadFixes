"""Read-only local MadFixes preflight. No game files or paths are transmitted."""
import argparse
import hashlib
import json
from pathlib import Path

GAME = (2342912, "a8dcfe45da2a9145528845a863101611074896f2453a4cc16a360397f7ecda28")
RESCUE = (18471388, "ea3606894cba9c55b2d201dd9a4b782ce91e22420639b5644542eb899550dcdc")
LEGACY = ("gassyballfix.asi", "waterslidefix.asi")


def check_file(path, expected):
    size, digest = expected
    try:
        # A non-regular file or symlink is not a supported stock input.
        if path.is_symlink() or not path.is_file():
            return {"status": "missing_or_not_regular"}
        h = hashlib.sha256()
        with path.open("rb") as stream:
            chunk = stream.read(size + 1)
        if len(chunk) != size:
            return {"status": "wrong_size"}
        h.update(chunk)
        return {"status": "match" if h.hexdigest() == digest else "wrong_sha256"}
    except OSError:
        return {"status": "unreadable"}


def find_child(root, name):
    """Match Windows case-insensitivity, but never silently pick duplicates."""
    entries = [p for p in root.iterdir() if p.name.casefold() == name.casefold()]
    if len(entries) > 1:
        raise ValueError("ambiguous case-insensitive filename")
    return entries[0] if entries else root / name


def inspect(root, game_expected=GAME, rescue_expected=RESCUE):
    root = Path(root)
    if not root.is_dir():
        raise ValueError("choose a game installation directory")
    game = check_file(find_child(root, "Game.exe"), game_expected)
    levels = find_child(root, "Levels")
    rescue = (
        check_file(find_child(levels, "rescue.stream"), rescue_expected)
        if levels.is_dir() and not levels.is_symlink()
        else {"status": "missing_or_not_regular"}
    )
    names = {p.name.casefold() for p in root.iterdir() if p.is_file()}
    conflicts = [name for name in LEGACY if name in names]
    return {
        "game": game["status"],
        "rescue": rescue["status"],
        "ball_file_gate": game["status"] == "match",
        "slide_file_gate": game["status"] == rescue["status"] == "match",
        "legacy_plugins": conflicts,
        "madfixes_present": "madfixes.asi" in names,
        "ready_for_compatibility_test": game["status"] == rescue["status"] == "match" and not conflicts and "madfixes.asi" in names,
        "runtime_checked": False,
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("game_directory", type=Path)
    args = parser.parse_args()
    try:
        result = inspect(args.game_directory)
    except (OSError, ValueError):
        print(json.dumps({"error": "invalid, ambiguous or unreadable installation directory"}))
        return 1
    print(json.dumps(result, indent=2))
    return 0 if result["ready_for_compatibility_test"] else 2


if __name__ == "__main__":
    raise SystemExit(main())
