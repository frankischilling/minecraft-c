"""Check source-binding lookups against temporary files."""

import hashlib
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[3] / "scripts" / "development"))

from check_source_bindings import InputPins, check_current_table


class SourceBindingCacheTests(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.root = Path(directory.name).resolve() / "source"
        self.root.mkdir()
        data = b"bound file\n"
        (self.root / "fixture.txt").write_bytes(data)
        self.pin = {"bytes": len(data), "sha256": hashlib.sha256(data).hexdigest()}
        self.pins = InputPins(self.root)

    def test_repeated_names_resolve_once_and_check_each_digest(self):
        with patch.object(Path, "resolve", autospec=True, side_effect=Path.resolve) as resolve:
            self.assertEqual(check_current_table("first", {"fixture.txt": self.pin}, self.pins), 1)
            self.assertEqual(check_current_table("second", {"fixture.txt": self.pin}, self.pins), 1)
            with self.assertRaisesRegex(ValueError, "third: stale source binding: fixture.txt"):
                check_current_table("third", {"fixture.txt": dict(self.pin, bytes=0)}, self.pins)
        self.assertEqual(resolve.call_count, 1)

    def test_aliases_share_digest_after_resolution(self):
        with patch.object(Path, "read_bytes", autospec=True, side_effect=Path.read_bytes) as read:
            self.assertEqual(self.pins.read("fixture.txt", "canonical"), self.pin)
            self.assertEqual(self.pins.read("./fixture.txt", "alias"), self.pin)
        self.assertEqual(read.call_count, 1)

    def test_outside_path_and_missing_file_still_fail(self):
        (self.root.parent / "outside.txt").touch()
        with self.assertRaisesRegex(ValueError, "path outside source root"):
            self.pins.read("../outside.txt", "outside")
        with self.assertRaises(FileNotFoundError):
            self.pins.read("not-present.txt", "missing")


if __name__ == "__main__":
    unittest.main()
