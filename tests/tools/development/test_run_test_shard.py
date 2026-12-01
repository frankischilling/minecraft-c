"""Check timing-based CTest sharding and fixture affinity."""

from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[3] / "scripts" / "development"))

from run_test_shard import partition_tests


def test_entry(name, **properties):
    return {
        "name": name,
        "properties": [{"name": key, "value": value} for key, value in properties.items()],
    }


class PartitionTests(unittest.TestCase):
    def test_separates_expensive_tests_on_the_same_stripe(self):
        tests = [test_entry(name) for name in ("slow-a", "fast-a", "slow-b", "fast-b")]
        self.assertEqual(partition_tests(tests, 2), [["slow-a", "slow-b"], ["fast-a", "fast-b"]])
        self.assertEqual(
            partition_tests(tests, 2, {"slow-a": 10, "slow-b": 10, "removed": 100}),
            [["slow-a", "fast-a"], ["slow-b", "fast-b"]],
        )

    def test_keeps_transitive_dependencies_and_fixtures_together(self):
        tests = [
            test_entry("setup", FIXTURES_SETUP=["session"]),
            test_entry("independent"),
            test_entry("behavior", FIXTURES_REQUIRED=["session"]),
            test_entry("cleanup", FIXTURES_CLEANUP=["session"]),
            test_entry("dependent", DEPENDS=["behavior"]),
            test_entry("last", DEPENDS=["dependent"]),
        ]
        self.assertEqual(
            partition_tests(tests, 2, {"cleanup": 10, "independent": 12}),
            [["setup", "behavior", "cleanup", "dependent", "last"], ["independent"]],
        )

    def test_rejects_duplicate_names(self):
        with self.assertRaisesRegex(ValueError, "duplicate test names"):
            partition_tests([test_entry("duplicate"), test_entry("duplicate")], 2, {})


if __name__ == "__main__":
    unittest.main()
