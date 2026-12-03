"""Check timing-based CTest sharding and fixture affinity."""

from pathlib import Path
import tempfile
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[3] / "scripts" / "development"))

from run_test_shard import partition_tests
from ninja_shard_targets import declared_commands, default_inputs, partition_build_targets, target_registry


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
        for suffix in ("", ".exe"):
            with self.subTest(suffix=suffix):
                app, extra, first, probe, second = (
                    name + suffix for name in ("app", "extra", "first", "probe", "nested/second")
                )
                extra_path = (build / extra).as_posix()
                common = ["core.a", "deps/all", "libaudio.so.1", "libaudio.so.1.2"]
                defaults = [*common, app, first, probe, second]
                outputs, executables = target_registry("\n".join([
                    "core.a: C_STATIC_LIBRARY_LINKER__core_Debug",
                    "deps/all: phony",
                    "libaudio.so.1: CMAKE_SYMLINK_LIBRARY",
                    "libaudio.so.1.2: CXX_SHARED_LIBRARY_LINKER__audio_Debug",
                    f"{app}: CXX_EXECUTABLE_LINKER__app_Debug",
                    f"{extra_path}: C_EXECUTABLE_LINKER__extra_Debug",
                    f"{first}: C_EXECUTABLE_LINKER__first_Debug",
                    f"{probe}: CXX_EXECUTABLE_LINKER__probe_Debug",
                    f"{second}: CXX_EXECUTABLE_LINKER__second_Debug",
                ]), build)
                commands = {
                    "setup": [str(build / first)],
                    "consumer": [
                        "cmake", "-E", "env", "python", "--drivers",
                        f"candidate={build / second};{build / 'work'}", f"-DEXE={build / extra}",
                    ],
                    "independent": ["python", "check.py"],
                }
                plans = partition_build_targets(
                    [["setup", "consumer"], ["independent"]], commands, build, outputs, defaults, executables,
                )
                self.assertEqual(plans, [sorted([*common, app, extra_path, first, second]),
                                         sorted([*common, probe])])
                self.assertTrue(set(defaults) <= set().union(*plans))

    def test_refuses_unmapped_generated_executables(self):
        build = Path.cwd() / "build"
        for command in ([str(build / "missing")], ["python", "check.py", f"driver={build / 'missing.exe'}"]):
            with self.subTest(command=command), self.assertRaisesRegex(ValueError, "missing from Ninja"):
                partition_build_targets([["test"]], {"test": command}, build, {}, [], set())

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
