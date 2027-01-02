import hashlib
import tempfile
import unittest
from pathlib import Path
from check_install import check_file, inspect


def fingerprint(data):
    return len(data), hashlib.sha256(data).hexdigest()


class InstallChecks(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        (self.root / "Game.exe").write_bytes(b"stock")
        (self.root / "Levels").mkdir()
        (self.root / "Levels" / "rescue.stream").write_bytes(b"level")
        (self.root / "MadFixes.asi").touch()

    def inspect(self):
        return inspect(self.root, fingerprint(b"stock"), fingerprint(b"level"))

    def test_supported_files(self):
        self.assertTrue(self.inspect()["ready_for_compatibility_test"])
        self.assertFalse(self.inspect()["runtime_checked"])

    def test_slide_failure_only(self):
        (self.root / "Levels" / "rescue.stream").write_bytes(b"other")
        status = self.inspect()
        self.assertTrue(status["ball_file_gate"])
        self.assertFalse(status["slide_file_gate"])
        self.assertEqual(status["rescue"], "wrong_sha256")

    def test_modified_game(self):
        (self.root / "Game.exe").write_bytes(b"bad")
        status = self.inspect()
        self.assertEqual(status["game"], "wrong_size")
        self.assertFalse(status["ball_file_gate"])
        self.assertFalse(status["slide_file_gate"])

    def test_old_plugin_case(self):
        (self.root / "GassyBallFix.ASI").touch()
        status = self.inspect()
        self.assertEqual(status["legacy_plugins"], ["gassyballfix.asi"])
        self.assertFalse(status["ready_for_compatibility_test"])

    def test_missing_mod(self):
        (self.root / "MadFixes.asi").unlink()
        self.assertFalse(self.inspect()["ready_for_compatibility_test"])

    def test_missing_level_directory(self):
        (self.root / "Levels" / "rescue.stream").unlink()
        (self.root / "Levels").rmdir()
        self.assertEqual(self.inspect()["rescue"], "missing_or_not_regular")

    def test_directory_not_a_file(self):
        path = self.root / "candidate"
        path.mkdir()
        self.assertEqual(check_file(path, fingerprint(b"stock"))["status"], "missing_or_not_regular")

    def test_bad_root(self):
        with self.assertRaises(ValueError):
            inspect(self.root / "not-here")


if __name__ == "__main__":
    unittest.main()
