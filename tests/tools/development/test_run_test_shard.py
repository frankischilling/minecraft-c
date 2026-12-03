"""Check timing-based CTest sharding and fixture affinity."""

import os
from pathlib import Path
import tempfile
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[3] / "scripts" / "development"))

from run_test_shard import partition_tests
from windows_shard_targets import declared_commands, default_inputs, partition_build_targets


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


class PartitionBuildTargetsTests(unittest.TestCase):
    def test_preserves_default_build_and_all_embedded_test_executables(self):
        build = Path.cwd() / "build with spaces"
        defaults = ["core.lib", "deps/all", "first.exe", "second.exe", "app.exe", "probe.exe"]
        outputs = {os.path.normcase(target): target for target in defaults + ["extra.exe"]}
        commands = {
            "setup": [str(build / "first.exe")],
            "consumer": [
                "cmake", "-E", "env", "python", "--drivers",
                f"candidate={build / 'second.exe'}", f"-DEXE={build / 'extra.exe'}",
            ],
            "independent": ["python", "check.py"],
        }
        plans = partition_build_targets(
            [["setup", "consumer"], ["independent"]], commands, build, outputs, defaults,
        )
        self.assertEqual(plans, [
            ["app.exe", "core.lib", "deps/all", "extra.exe", "first.exe", "second.exe"],
            ["core.lib", "deps/all", "probe.exe"],
        ])
        self.assertTrue(set(defaults) <= set().union(*plans))

    def test_refuses_an_unmapped_generated_executable(self):
        build = Path.cwd() / "build"
        commands = {"test": ["python", "check.py", f"driver={build / 'missing.exe'}"]}
        with self.assertRaisesRegex(ValueError, "missing from Ninja"):
            partition_build_targets([["test"]], commands, build, {}, [])

    def test_recovers_unbuilt_commands_and_nested_test_files(self):
        with tempfile.TemporaryDirectory() as temp:
            build = Path(temp)
            (build / "CTestTestfile.cmake").write_text(
                'add_test([=[top case]=] [=[app with spaces.exe]=] "" "a;b")\n'
                'set_tests_properties([=[top case]=] PROPERTIES TIMEOUT "10")\n'
                'subdirs("nested")\n',
                encoding="utf-8",
            )
            nested = build / "nested"
            nested.mkdir()
            (nested / "CTestTestfile.cmake").write_text(
                'if(CTEST_CONFIGURATION_TYPE STREQUAL "Debug")\n'
                '    add_test([=[nested case]=] "helper.exe" "label=some path")\n'
                'endif()\n',
                encoding="utf-8",
            )
            commands = declared_commands(build, "Debug", build / "commands.txt")
        self.assertEqual(commands, {
            "top case": ["app with spaces.exe", "", "a;b"],
            "nested case": ["helper.exe", "label=some path"],
        })

    def test_default_inputs_uses_ninja_nodes(self):
        self.assertEqual(default_inputs(
            "all:\n  input: phony\n    dep/all\n    || root dir/test.exe\n  outputs:\n",
        ), ["dep/all", "root dir/test.exe"])
        with self.assertRaisesRegex(ValueError, "incomplete default build"):
            default_inputs("all:\n  input: phony\n    dep/all\n")


if __name__ == "__main__":
    unittest.main()
