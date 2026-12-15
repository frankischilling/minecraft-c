"""Check frame-observation parsing without a display or imported resources."""
import argparse
import copy
import hashlib
import importlib.util
import json
import os
from pathlib import Path
import statistics
import subprocess
import sys
import tempfile
import unittest


ROOT = Path(__file__).resolve().parents[3]
SPEC = importlib.util.spec_from_file_location(
    'client_frames_run', ROOT / 'scripts/benchmarks/client_frames_run.py')
FRAMES = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(FRAMES)

# Include the retained native cohort in the configured frame-observation suite.
WORK_SPEC = importlib.util.spec_from_file_location(
    'client_frame_work_qualification', Path(__file__).with_name('test_client_frame_work_qualification.py'))
WORK = importlib.util.module_from_spec(WORK_SPEC)
WORK_SPEC.loader.exec_module(WORK)
ClientFrameWorkQualificationTests = WORK.ClientFrameWorkQualificationTests

METADATA_FRAME_SPEC = importlib.util.spec_from_file_location(
    'chunk_cache_metadata_frames', Path(__file__).with_name('test_chunk_cache_metadata_frames.py'))
METADATA_FRAMES = importlib.util.module_from_spec(METADATA_FRAME_SPEC)
METADATA_FRAME_SPEC.loader.exec_module(METADATA_FRAMES)
ChunkCacheMetadataFramesTests = METADATA_FRAMES.ChunkCacheMetadataFramesTests


def receipt(version=2):
    rows = [
        [7, 1000, 1100, 10, 1000010, 4000010, 1, 1, 7, 0, 1, -1, 1, 2, 2, 2,
         3000010, 1, 1],
        [8, 1101, 1200, 4000010, 5000010, 8000010, 0, 0, 7, 0, 1, -1, 1, 2, 2, 3,
         7000010, 1, 1],
    ]
    wire = [
        f'PERF_RESULT row-version={version} qpc-hz=1000 start=999 end=1200 frames=2 '
        'world-ticks=1 healthy=1 capacity=0 focus-invalid=0',
        'PERF_CONTEXT major=3 minor=3 profile=1 swap-zero=1 width=854 height=480 '
        'view-distance=3 performance-mode=1',
        'PERF_GPU_VENDOR test vendor',
        'PERF_GPU_RENDERER test renderer',
        'PERF_GPU_VERSION test version',
        'PERF_FINISH cleanup=1',
        'PERF_CACHE stage=before-selection present=0',
    ]
    for stage in ('first-loaded', 'setup-returned', 'warmup-returned', 'timed-returned'):
        wire.append(f'PERF_CACHE stage={stage} present=1 owned=1 raw-exports=0 mutation-depth=0')
    for stage in ('pre-warmup', 'timed-entry', 'timed-returned'):
        wire.append(f'PERF_POSE stage={stage} x=3fe0000000000000 y=405067ae147ae148 '
                    'z=3fe0000000000000 yaw=43340000 pitch=c1f00000')
    wire.append('PERF_FOREGROUND frame=7 hwnd=42 pid=100 own-pid=100')
    for row in rows:
        wire.append('PERF_ROW ' + ','.join(map(str, row[:16] if version == 1 else row)))
    return '\n'.join(wire)


def edit_rows(wire, change):
    lines = wire.splitlines()
    indices = [i for i, line in enumerate(lines) if line.startswith('PERF_ROW ')]
    rows = [[int(v) for v in lines[i].split(' ', 1)[1].split(',')] for i in indices]
    change(rows)
    for index, row in zip(indices, rows):
        lines[index] = 'PERF_ROW ' + ','.join(map(str, row))
    return '\n'.join(lines)


def work_receipt(wire=None):
    wire = receipt() if wire is None else wire
    wire = wire.replace('end=1200', 'end=11000')
    def longer(rows):
        rows[0][2] = 6000
        rows[1][1:3] = [6001, 11000]
    wire = edit_rows(wire, longer)
    rows = [[int(v) for v in line.split(' ', 1)[1].split(',')]
            for line in wire.splitlines() if line.startswith('PERF_ROW ')]
    result = FRAMES.fields(wire.splitlines()[0])
    world = int(result['world-ticks'])
    for stage, main, returned, draws, time, calls in (
            ('timed-entry', rows[0][13] - rows[0][7], rows[-1][14] - world,
             rows[0][15] - 1, 6000, 1),
            ('timed-returned', rows[-1][13], rows[-1][14], rows[-1][15], 6000 + world, 1 + world)):
        wire += (f'\nPERF_WORK stage={stage} present=1 main-ticks={main} world-ticks={returned} '
                 f'world-draws={draws} world-time={time} paused=0 random-calls={calls} '
                 f'random-samples={calls * 28880} display-calls={calls} '
                 f'display-samples={calls * 1000} display-random={calls * 6000}')
    return wire


def real_time_receipt(main_ticks=200, world_ticks=None, world_time_ticks=None, duration_ms=10000):
    world_ticks = main_ticks if world_ticks is None else world_ticks
    world_time_ticks = world_ticks if world_time_ticks is None else world_time_ticks
    start, end = 999, 999 + duration_ms
    lines = [line for line in work_receipt().splitlines()
             if not line.startswith(('PERF_ROW ', 'PERF_WORK '))]
    count = max(2, (main_ticks + 9) // 10)
    lines[0] = lines[0].replace('end=11000 frames=2 world-ticks=1',
                              f'end={end} frames={count} world-ticks={world_ticks}')
    main, world = 17, 5
    remaining_main, remaining_world = main_ticks, world_ticks
    for index in range(count):
        ticks = min(10, remaining_main)
        returned = min(ticks, remaining_world)
        main, world = main + ticks, world + returned
        remaining_main, remaining_world = remaining_main - ticks, remaining_world - returned
        begin = start + index * duration_ms // count
        finish = start + (index + 1) * duration_ms // count
        clock = begin * 1000000
        row = [7 + index, begin, finish, clock, clock + 1000, clock + 3000,
               ticks, ticks, 7, 0, 1, -1, 1, main, world, 2 + index, clock + 2000, 1, 1]
        lines.append('PERF_ROW ' + ','.join(map(str, row)))
    for stage, main, world, draws, time, calls in (
            ('timed-entry', 17, 5, 1, 6000, 1),
            ('timed-returned', main, world, 1 + count, 6000 + world_time_ticks,
             1 + world_time_ticks)):
        lines.append(f'PERF_WORK stage={stage} present=1 main-ticks={main} world-ticks={world} '
                     f'world-draws={draws} world-time={time} paused=0 random-calls={calls} '
                     f'random-samples={calls * 28880} display-calls={calls} '
                     f'display-samples={calls * 1000} display-random={calls * 6000}')
    return '\n'.join(lines)


class ExecutableArguments(unittest.TestCase):
    def test_observer_executable_requires_file(self):
        with tempfile.TemporaryDirectory() as directory:
            folder = Path(directory)
            observer = folder / 'frame observer.exe'
            observer.touch()
            self.assertEqual(FRAMES.observer_executable(str(observer)), observer.resolve())
            for value in ('', str(folder), str(folder / 'missing.exe')):
                with self.subTest(value=value), self.assertRaisesRegex(
                        argparse.ArgumentTypeError, 'Observer executable must be an existing file'):
                    FRAMES.observer_executable(value)

    @unittest.skipUnless(os.name == 'nt', 'The paired observer runs only on Windows')
    def test_cohort_rejects_empty_candidate_before_creating_artifacts(self):
        with tempfile.TemporaryDirectory() as directory:
            artifacts = Path(directory) / 'artifacts'
            command = [sys.executable, '-B', str(ROOT / 'scripts/benchmarks/client_frames.py'),
                       '--executable', f'baseline={sys.executable}', '--executable', 'candidate=',
                       '--authored-assets', '--artifacts', str(artifacts)]
            result = subprocess.run(command, capture_output=True, text=True, timeout=10)
            self.assertEqual(result.returncode, 2, result.stderr)
            self.assertIn('--executable candidate: Observer executable must be an existing file',
                          result.stderr)
            self.assertFalse(artifacts.exists())


class FrameWorkObservations(unittest.TestCase):
    def test_current_admission_rejects_positive_but_slow_simulation(self):
        for wire in (work_receipt(), real_time_receipt(main_ticks=100),
                     real_time_receipt(world_ticks=100),
                     real_time_receipt(world_time_ticks=100)):
            with self.subTest(wire=wire.splitlines()[0]):
                historical = FRAMES.summarize(wire)
                current = FRAMES.summarize(wire, require_real_time_simulation=True)
                self.assertTrue(historical['comparison_qualified'])
                self.assertTrue(current['work_ledger']['simulation_advanced'])
                self.assertFalse(current['real_time_simulation']['qualified'])
                self.assertFalse(current['comparison_qualified'])
                self.assertEqual(current['work_ledger'], historical['work_ledger'])

    def test_current_admission_bounds_all_tick_counts_against_elapsed_time(self):
        for ticks, qualified in ((197, False), (198, True), (200, True), (202, True),
                                 (203, False), (400, False)):
            with self.subTest(ticks=ticks):
                summary = FRAMES.summarize(real_time_receipt(main_ticks=ticks),
                                           require_real_time_simulation=True)
                self.assertEqual(summary['comparison_qualified'], qualified)
                rate = summary['real_time_simulation']
                self.assertEqual((rate['minimum_ticks'], rate['maximum_ticks']), (198, 202))
                self.assertEqual(rate['observed_ticks'], {
                    'main_ticks': ticks, 'world_coordinator_returns': ticks,
                    'world_time_delta': ticks})
        summary = FRAMES.summarize(real_time_receipt(main_ticks=1200, duration_ms=60000),
                                   require_real_time_simulation=True)
        self.assertTrue(summary['comparison_qualified'])
        self.assertEqual(summary['real_time_simulation']['minimum_ticks'], 1198)
        slow = FRAMES.summarize(real_time_receipt(duration_ms=60000),
                                require_real_time_simulation=True)
        self.assertFalse(slow['comparison_qualified'])

    def test_current_admission_allows_tick_boundary_and_variable_chunk_work(self):
        wire = real_time_receipt(main_ticks=201, world_ticks=200, world_time_ticks=199)
        wire = wire.replace('random-samples=5776000', 'random-samples=12345678')
        summary = FRAMES.summarize(wire, require_real_time_simulation=True)
        self.assertTrue(summary['comparison_qualified'])
        self.assertEqual(summary['real_time_simulation']['observed_ticks'], {
            'main_ticks': 201, 'world_coordinator_returns': 200, 'world_time_delta': 199})

    def test_current_admission_keeps_world_time_wrapping_and_traversal(self):
        wrapped = real_time_receipt().replace('world-time=6000',
                                              f'world-time={(1 << 63) - 101}')
        wrapped = wrapped.replace('world-time=6200', f'world-time={-(1 << 63) + 99}')
        summary = FRAMES.summarize(wrapped, require_real_time_simulation=True)
        self.assertTrue(summary['comparison_qualified'])
        self.assertEqual(summary['work_ledger']['world_time_delta'], 200)
        route = (real_time_receipt()
                 .replace('view-distance=3', 'view-distance=0')
                 .replace('performance-mode=1', 'performance-mode=1 input-policy=authored-forward')
                 .replace('focus-invalid=0', 'focus-invalid=0 pose-invalid=0')
                 .replace('PERF_POSE stage=timed-returned x=3fe0000000000000 '
                          'y=405067ae147ae148 z=3fe0000000000000',
                          'PERF_POSE stage=timed-returned x=3fe0000000000000 '
                          'y=405067ae147ae148 z=c045400000000000'))
        route += ('\nPERF_TRAVERSAL seconds=10 initially-wet=0 key-released=1 '
                  'water-frames=1 water-entries=1 first-water-tick=1 '
                  'water-exits=1 first-exit-tick=2')
        summary = FRAMES.summarize(route, expected_view_distance=0, expected_forward_seconds=10,
                                   require_water_crossing=True, require_real_time_simulation=True)
        self.assertTrue(summary['comparison_qualified'])

    def test_retained_cohort_preserves_historical_admission_only(self):
        document = json.loads(WORK.RECEIPT.read_text(encoding='utf8'))
        historical = [FRAMES.summarize(attempt['stdout_text']) for attempt in document['attempts']]
        current = [FRAMES.summarize(attempt['stdout_text'], require_real_time_simulation=True)
                   for attempt in document['attempts']]
        self.assertEqual(sum(summary['comparison_qualified'] for summary in historical), 7)
        self.assertFalse(any(summary['comparison_qualified'] for summary in current))
        for attempt, before, after in zip(document['attempts'], historical, current):
            self.assertEqual(before, attempt['observation']['summary'])
            self.assertEqual(before['work_ledger'], after['work_ledger'])
            self.assertEqual(before['measured_fps'], after['measured_fps'])

    def test_current_cohort_requires_rate_admission_for_every_member(self):
        summary = FRAMES.summarize(real_time_receipt(), require_real_time_simulation=True)
        observation = {'status': 'PASS', 'summary': summary,
                       'save_before': {'world': 'same'}, 'assets_before': {'assets': 'same'}}
        profiles = [{'driver_exit': 0, 'observation': copy.deepcopy(observation)} for _ in range(2)]
        self.assertEqual(FRAMES.qualify_cohort(profiles)['status'], 'PASS')
        profiles[1]['observation']['summary']['real_time_simulation']['qualified'] = False
        self.assertFalse(FRAMES.qualify_cohort(profiles)['all_intervals_qualified'])
        profiles[1]['observation']['summary'] = FRAMES.summarize(real_time_receipt())
        self.assertFalse(FRAMES.qualify_cohort(profiles)['authored_scene_and_camera_matched'])

    def test_stationary_camera_rejects_excursion_between_matching_endpoints(self):
        wire = work_receipt().replace('performance-mode=1',
                                      'performance-mode=1 input-policy=fixed-input')
        wire = wire.replace('focus-invalid=0', 'focus-invalid=0 pose-invalid=0')
        self.assertTrue(FRAMES.summarize(wire)['comparison_qualified'])
        self.assertFalse(FRAMES.summarize(wire.replace('pose-invalid=0', 'pose-invalid=1'))[
            'comparison_qualified'])

    def test_traversal_requires_displacement_focus_and_requested_water_crossing(self):
        def second_tick(rows):
            rows[1][6:8] = [1, 1]
            rows[1][13:15] = [3, 3]
        wire = edit_rows(receipt().replace('world-ticks=1', 'world-ticks=2'), second_tick)
        dry = (work_receipt(wire)
               .replace('view-distance=3', 'view-distance=0')
               .replace('performance-mode=1', 'performance-mode=1 input-policy=authored-forward')
               .replace('focus-invalid=0', 'focus-invalid=0 pose-invalid=0')
               .replace('PERF_POSE stage=timed-returned x=3fe0000000000000 '
                        'y=405067ae147ae148 z=3fe0000000000000',
                        'PERF_POSE stage=timed-returned x=3fe0000000000000 '
                        'y=405067ae147ae148 z=c045400000000000'))
        dry += ('\nPERF_TRAVERSAL seconds=10 initially-wet=0 key-released=1 '
                'water-frames=0 water-entries=0 first-water-tick=0 water-exits=0 first-exit-tick=0')
        wet = dry.replace('water-frames=0 water-entries=0 first-water-tick=0',
                          'water-frames=1 water-entries=1 first-water-tick=1')
        crossed = wet.replace('water-exits=0 first-exit-tick=0', 'water-exits=1 first-exit-tick=2')
        options = {'expected_view_distance': 0, 'expected_forward_seconds': 10}
        self.assertTrue(FRAMES.summarize(dry, **options)['comparison_qualified'])
        for incomplete in (dry, wet):
            self.assertFalse(FRAMES.summarize(
                incomplete, require_water_crossing=True, **options)['comparison_qualified'])
        result = FRAMES.summarize(crossed, require_water_crossing=True, **options)
        self.assertTrue(result['comparison_qualified'])
        self.assertEqual(result['traversal']['negative_z_distance'], 43.0)
        self.assertEqual(result['traversal']['first_water_world_tick'], 1)
        self.assertEqual(result['traversal']['first_dry_world_tick'], 2)
        self.assertFalse(result['full_endpoint_pose_retained'])
        for bad in (wet.replace('z=c045400000000000', 'z=3fe0000000000000'),
                    wet.replace('initially-wet=0', 'initially-wet=1'),
                    wet.replace('key-released=1', 'key-released=0'),
                    wet.replace('pose-invalid=0', 'pose-invalid=1'),
                    wet.replace('focus-invalid=0', 'focus-invalid=1')):
            self.assertFalse(FRAMES.summarize(bad, **options)['comparison_qualified'])
        with self.assertRaisesRegex(ValueError, 'Invalid traversal duration or water counters'):
            FRAMES.summarize(crossed.replace('first-water-tick=1', 'first-water-tick=2'), **options)
        with self.assertRaisesRegex(ValueError, 'Invalid traversal duration or water counters'):
            FRAMES.summarize(wet.replace('seconds=10', 'seconds=11'), **options)
        self.assertFalse(FRAMES.summarize(wet, expected_view_distance=0)['comparison_qualified'])

    def test_authored_pool_crosses_the_forward_path(self):
        world = FRAMES.module('frame_pool_world', 'tests/tools/client/test_world_selection_loop.py')
        regions = FRAMES.module('frame_pool_region_reader', 'tests/tools/client/test_bed_respawn.py')
        nbt = FRAMES.module('frame_pool_nbt', 'tests/tools/world/test_source_saving.py')
        with tempfile.TemporaryDirectory() as temporary:
            directory = Path(temporary)
            pool = FRAMES.author_traversal_terrain(world, directory, 3)
            records = regions.region_records(directory)
            self.assertEqual(len(records), 49)
            for x, z, expected in ((0, 0, 2), (0, -46, 2), (0, -45, 44), (0, -44, 9), (-2, -41, 9),
                                   (2, -37, 9), (3, -37, 2), (0, -36, 2)):
                with self.subTest(x=x, z=z):
                    record = records[x >> 4, z >> 4]
                    level = nbt.Nbt(regions.record_raw(record)).root()['Level'][1]
                    index = ((x & 15) << 11) | ((z & 15) << 7) | pool['water_y']
                    self.assertEqual(level['Blocks'][1][index], expected)
                    self.assertEqual(level['Blocks'][1][index + 1], 0)
                    self.assertEqual(level['Data'][1][index // 2] >> 4, 0)

    def test_independent_work_checkpoints_qualify(self):
        summary = FRAMES.summarize(work_receipt())
        self.assertTrue(summary['comparison_qualified'])
        self.assertTrue(summary['work_ledger']['simulation_advanced'])
        self.assertEqual(summary['work_ledger']['world_time_delta'], 1)
        self.assertEqual(summary['work_ledger']['world_draws_proved'], 2)
        self.assertEqual(summary['work_ledger']['main_ticks'], 1)

    def test_far_observation_requires_matching_requested_distance(self):
        tiny = work_receipt()
        far = tiny.replace('view-distance=3', 'view-distance=0')
        summary = FRAMES.summarize(far, expected_view_distance=0)
        self.assertTrue(summary['comparison_qualified'])
        self.assertFalse(summary['valid_focused_Tiny_interval'])
        self.assertFalse(FRAMES.summarize(far)['comparison_qualified'])
        self.assertFalse(FRAMES.summarize(tiny, expected_view_distance=0)['comparison_qualified'])

    def test_main_and_world_counts_need_not_be_equal(self):
        def unequal(rows):
            rows[0][6:8], rows[1][6:8] = [2, 2], [3, 3]
            rows[0][13:16], rows[1][13:16] = [12, 4, 6], [15, 5, 7]
        wire = edit_rows(receipt().replace('world-ticks=1', 'world-ticks=2'), unequal)
        summary = FRAMES.summarize(work_receipt(wire))
        self.assertTrue(summary['comparison_qualified'])
        self.assertEqual(summary['work_ledger']['main_ticks'], 5)
        self.assertEqual(summary['work_ledger']['world_coordinator_returns'], 2)

    def test_zero_tick_data_retained_without_comparison_credit(self):
        def zero(rows):
            for row in rows:
                row[6:8], row[13:15] = [0, 0], [25, 20]
        wire = edit_rows(receipt().replace('world-ticks=1', 'world-ticks=0'), zero)
        result = FRAMES.summarize(work_receipt(wire))
        self.assertTrue(result['valid_focused_Tiny_interval'])
        self.assertFalse(result['comparison_qualified'])
        self.assertEqual(result['work_ledger']['main_ticks'], 0)
        self.assertEqual(result['work_ledger']['world_entry'], 20)

    def test_world_returns_are_not_world_time_or_random_work(self):
        wire = work_receipt()
        for before, after in (('world-time=6001', 'world-time=6000'),
                              ('paused=0', 'paused=1'),
                              ('random-samples=57760', 'random-samples=28880'),
                              ('display-samples=2000', 'display-samples=1000'),
                              ('PERF_WORK stage=timed-returned present=1',
                               'PERF_WORK stage=timed-returned present=0')):
            with self.subTest(after=after):
                result = FRAMES.summarize(wire.replace(before, after))
                self.assertTrue(result['valid_focused_Tiny_interval'])
                self.assertFalse(result['comparison_qualified'])

    def test_positive_main_ticks_without_world_return(self):
        wire = edit_rows(receipt().replace('world-ticks=1', 'world-ticks=0'),
                         lambda rows: [r.__setitem__(14, 1) for r in rows])
        result = FRAMES.summarize(work_receipt(wire))
        self.assertEqual(result['work_ledger']['main_ticks'], 1)
        self.assertFalse(result['comparison_qualified'])

    def test_completed_counter_corruptions_are_rejected(self):
        wire = work_receipt()
        mutations = [(0, 6, 11), (0, 7, 0), (0, 13, -1), (1, 13, 3),
                     (1, 14, 1), (1, 14, 4), (1, 15, 2), (1, 15, 4),
                     (0, 13, 1 << 64)]
        for row, column, value in mutations:
            with self.subTest(row=row, column=column, value=value), self.assertRaises(ValueError):
                FRAMES.summarize(edit_rows(wire, lambda rows: rows[row].__setitem__(column, value)))
        for value in (0, 4, 5, 1 << 64):
            with self.subTest(world_delta=value), self.assertRaises(ValueError):
                FRAMES.summarize(wire.replace('world-ticks=1 healthy=', f'world-ticks={value} healthy='))

    def test_checkpoint_baseline_and_schema_corruptions(self):
        wire = work_receipt()
        for before, after in (('main-ticks=1', 'main-ticks=0'),
                              ('world-draws=1', 'world-draws=0'),
                              ('world-time=6001', 'world-time=9223372036854775808'),
                              ('display-random=12000', 'display-random=1'),
                              ('PERF_WORK stage=timed-entry present=1',
                               'PERF_WORK stage=timed-entry present=2'),
                              ('stage=timed-entry present=', 'stage=other present=')):
            with self.subTest(after=after), self.assertRaises(ValueError):
                FRAMES.summarize(wire.replace(before, after))
        lines = [line for line in wire.splitlines() if not line.startswith('PERF_WORK stage=timed-entry')]
        with self.assertRaises(ValueError):
            FRAMES.summarize('\n'.join(lines))

    def test_negative_timer_value_with_zero_returns_is_source_valid(self):
        wire = edit_rows(receipt(), lambda rows: rows[1].__setitem__(6, -1))
        result = FRAMES.summarize(work_receipt(wire))
        self.assertTrue(result['comparison_qualified'])

    def test_failed_partial_prefix_keeps_its_distinct_scope(self):
        wire = edit_rows(work_receipt().replace('healthy=1', 'healthy=0'),
                         lambda rows: rows[1].__setitem__(14, 4))
        result = FRAMES.summarize(wire)
        self.assertFalse(result['comparison_qualified'])
        self.assertFalse(result['work_ledger']['completed'])

    def test_legacy_frames_lack_independent_simulation_evidence(self):
        result = FRAMES.summarize(receipt(1))
        self.assertTrue(result['valid_focused_Tiny_interval'])
        self.assertFalse(result['comparison_qualified'])

    def test_duration_and_full_endpoint_pose_are_required(self):
        result = FRAMES.summarize(receipt())
        self.assertFalse(result['measurement_at_least_ten_seconds'])
        wire = work_receipt()
        def shorter(rows):
            rows[0][2], rows[1][1:3] = 1100, [1101, 1200]
        short = edit_rows(wire.replace('end=11000', 'end=1200'), shorter)
        result = FRAMES.summarize(short)
        self.assertTrue(result['work_ledger']['simulation_advanced'])
        self.assertTrue(result['full_endpoint_pose_retained'])
        self.assertFalse(result['comparison_qualified'])
        for axis in ('x', 'y', 'z'):
            lines = wire.splitlines()
            index = next(i for i, line in enumerate(lines) if line.startswith('PERF_POSE stage=timed-returned'))
            values = FRAMES.fields(lines[index])
            lines[index] = lines[index].replace(f"{axis}={values[axis]}", f'{axis}=0000000000000000')
            with self.subTest(axis=axis):
                result = FRAMES.summarize('\n'.join(lines))
                self.assertTrue(result['valid_focused_Tiny_interval'])
                self.assertFalse(result['comparison_qualified'])

    def test_longer_warmup_requires_matching_duration_receipt(self):
        legacy = work_receipt()
        self.assertTrue(FRAMES.summarize(legacy)['comparison_qualified'])
        for fields, qualified in (
            ('', False),
            ('warmup-seconds=25', False),
            ('warmup-qpc=25000', False),
            ('warmup-seconds=2 warmup-qpc=25000', False),
            ('warmup-seconds=25 warmup-qpc=24999', False),
            ('warmup-seconds=25 warmup-qpc=25000', True),
        ):
            with self.subTest(fields=fields):
                wire = legacy.replace('healthy=1', f'healthy=1 {fields}')
                summary = FRAMES.summarize(wire, expected_warmup_seconds=25)
                self.assertEqual(summary['requested_warmup_seconds'], 25)
                self.assertEqual(summary['warmup_qualified'], qualified)
                self.assertEqual(summary['comparison_qualified'], qualified)

    def test_either_unqualified_member_rejects_whole_cohort(self):
        observation = {'status': 'PASS', 'summary': FRAMES.summarize(work_receipt()),
                       'save_before': {'world': 'same'}, 'assets_before': {'assets': 'same'}}
        profiles = [{'driver_exit': 0, 'observation': copy.deepcopy(observation)} for _ in range(2)]
        self.assertEqual(FRAMES.qualify_cohort(profiles)['status'], 'PASS')
        for index in range(2):
            changed = copy.deepcopy(profiles)
            changed[index]['observation']['summary']['comparison_qualified'] = False
            self.assertEqual(FRAMES.qualify_cohort(changed)['status'], 'FAIL')
            self.assertEqual(len(changed), 2)
        for key in ('save_before', 'assets_before'):
            changed = copy.deepcopy(profiles)
            changed[1]['observation'][key]['extra'] = 'changed'
            self.assertEqual(FRAMES.qualify_cohort(changed)['status'], 'FAIL')
        for key in ('context', 'gpu'):
            changed = copy.deepcopy(profiles)
            changed[1]['observation']['summary'][key]['changed'] = True
            self.assertEqual(FRAMES.qualify_cohort(changed)['status'], 'FAIL')
        changed = copy.deepcopy(profiles)
        changed[1]['observation']['summary']['requested_warmup_seconds'] = 25
        self.assertEqual(FRAMES.qualify_cohort(changed)['status'], 'FAIL')

    def test_world_time_uses_java_long_wrapping(self):
        wire = work_receipt().replace('world-time=6000', f'world-time={(1 << 63) - 1}')
        wire = wire.replace('world-time=6001', f'world-time={-(1 << 63)}')
        result = FRAMES.summarize(wire)
        self.assertEqual(result['work_ledger']['world_time_delta'], 1)
        self.assertTrue(result['comparison_qualified'])

    def test_missing_or_duplicate_checkpoint_keeps_no_comparison_credit(self):
        wire = work_receipt()
        legacy = '\n'.join(line for line in wire.splitlines() if not line.startswith('PERF_WORK '))
        result = FRAMES.summarize(legacy)
        self.assertTrue(result['valid_focused_Tiny_interval'])
        self.assertFalse(result['comparison_qualified'])
        duplicate = wire + '\n' + next(line for line in wire.splitlines() if line.startswith('PERF_WORK '))
        with self.assertRaisesRegex(ValueError, 'schema/order'):
            FRAMES.summarize(duplicate)

    def test_fixed_pose_requires_finite_complete_positions(self):
        wire = work_receipt()
        for value in ('7ff8000000000000', '7ff0000000000000', '00000000', 'invalid'):
            with self.subTest(value=value):
                result = FRAMES.summarize(wire.replace('x=3fe0000000000000', f'x={value}'))
                self.assertTrue(result['valid_focused_Tiny_interval'])
                self.assertFalse(result['comparison_qualified'])

    def test_complete_graphics_identity_is_required(self):
        wire = work_receipt()
        for prefix in ('PERF_CONTEXT ', 'PERF_GPU_VENDOR ', 'PERF_GPU_RENDERER ', 'PERF_GPU_VERSION '):
            if prefix == 'PERF_CONTEXT ':
                changed = wire.replace('width=854 ', '')
            else:
                changed = '\n'.join(line for line in wire.splitlines() if not line.startswith(prefix))
            with self.subTest(prefix=prefix):
                result = FRAMES.summarize(changed)
                self.assertTrue(result['valid_focused_Tiny_interval'])
                self.assertFalse(result['comparison_qualified'])
        self.assertEqual(FRAMES.qualify_cohort([])['status'], 'FAIL')


class FrameObservations(unittest.TestCase):
    def test_native_failure_reports_frontier_and_detail(self):
        stderr = (b'Missing optional texture\n'
                  b'PERF_FRONTIER Minecraft.k:1216 World Entity tick (stage=timed)\n'
                  b'PERF_FRONTIER_DETAIL Entity Spider.w_ status=3 Creature Path request\n'
                  b'Unrelated byte: \xff\n')
        with self.assertRaises(RuntimeError) as failure:
            FRAMES.check_observer_exit(1, stderr)
        self.assertEqual(str(failure.exception),
                         'Native observer exited with status 1.\n'
                         'PERF_FRONTIER Minecraft.k:1216 World Entity tick (stage=timed)\n'
                         'PERF_FRONTIER_DETAIL Entity Spider.w_ status=3 Creature Path request')
        self.assertIsNone(FRAMES.check_observer_exit(0, stderr))

    def test_traversal_death_is_retained_as_an_interruption(self):
        stop = b'PERF_TRAVERSAL_STOP reason=death-screen world-tick=710 screen=7 source-focus=0'
        with self.assertRaisesRegex(RuntimeError, stop.decode()):
            FRAMES.check_observer_exit(1, b'Optional texture\n' + stop + b'\n')

    def test_native_failure_preserves_chunk_and_block_sites(self):
        lines = (
            'PERF_FRONTIER n.a:442 actual specialized RenderBlocks geometry child (stage=setup)',
            'PERF_FRONTIER_DETAIL Render update n.a(Lls;Z)Z:442 status=10',
            'PERF_FRONTIER_DETAIL Chunk compile dk.a()V:464 pass=0 block=51 x=-1 y=65 z=2',
            'PERF_FRONTIER_DETAIL Block renderer cv.b(Luu;III)Z:127 '
            'actual specialized RenderBlocks geometry child',
            'PERF_FRONTIER_DETAIL Render child cv.f(Luu;III)Z:0',
        )
        stderr = ('Missing optional texture\n' + '\n'.join(lines) + '\n').encode()
        with self.assertRaises(RuntimeError) as failure:
            FRAMES.check_observer_exit(1, stderr)
        self.assertEqual(str(failure.exception).splitlines()[1:], list(lines))

    def test_native_failure_without_frontier_points_to_raw_stderr(self):
        with self.assertRaisesRegex(RuntimeError, r'exited with status 7\.\nSee stderr\.txt'):
            FRAMES.check_observer_exit(7, b'Failed before entering warmup')

    def test_native_focus_failure_explains_missing_measurement(self):
        focus = ('WORLD_NATIVE_FOCUS stage=native-focus-timeout foreground-stable=1 '
                 'foreground-process="OpenWith.exe" sdl-keyboard=0')
        stdout = b''
        stderr = ('An optional texture is missing.\r\n' + focus + '\r\n').encode()
        report = {'status': 'FAIL'}
        with self.assertRaises(RuntimeError) as failure:
            FRAMES.observer_stdout(report, subprocess.CompletedProcess([], 1, stdout, stderr))
        self.assertEqual(str(failure.exception).splitlines()[1:], [focus])
        self.assertEqual(report, {'status': 'FAIL', 'returncode': 1})

    def test_nonzero_exit_retains_partial_traversal_separately(self):
        stdout = (b'PERF_RESULT qpc-hz=1000 start=100 end=28150 frames=1477 '
                  b'world-ticks=561 healthy=0\n'
                  b'PERF_TRAVERSAL seconds=60 water-entries=1 first-water-tick=172 '
                  b'water-exits=1 first-exit-tick=244 key-released=1\n'
                  b'PERF_FINISH cleanup=1\n')
        stderr = b'PERF_FRONTIER Entity tick child (stage=timed)\n'
        report = {'status': 'FAIL'}
        with self.assertRaisesRegex(RuntimeError, 'Entity tick child'):
            FRAMES.observer_stdout(report, subprocess.CompletedProcess([], 1, stdout, stderr))
        self.assertEqual(report['returncode'], 1)
        receipts = report['interrupted_interval']
        self.assertEqual(receipts['measurement']['world-ticks'], '561')
        self.assertEqual(receipts['traversal']['first-exit-tick'], '244')
        self.assertEqual(receipts['traversal']['key-released'], '1')
        self.assertEqual(receipts['cleanup'], {'cleanup': '1'})
        self.assertEqual(report['status'], 'FAIL')
        self.assertNotIn('summary', report)

    def test_damaged_failure_receipts_preserve_native_error(self):
        stdout = (b'PERF_RESULT world-ticks=100 malformed\n'
                  b'PERF_TRAVERSAL seconds=60\nPERF_TRAVERSAL seconds=60\n'
                  b'PERF_FINISH cleanup=\xff\n')
        stderr = b'PERF_TRAVERSAL_STOP reason=death-screen world-tick=100\n'
        report = {'status': 'FAIL'}
        with self.assertRaisesRegex(RuntimeError, 'reason=death-screen world-tick=100'):
            FRAMES.observer_stdout(report, subprocess.CompletedProcess([], 1, stdout, stderr))
        self.assertNotIn('interrupted_interval', report)
        self.assertEqual(report['traversal_stop']['world-tick'], '100')

    def test_success_does_not_publish_interrupted_interval(self):
        stdout = b'PERF_RESULT world-ticks=500 healthy=1\n'
        report = {}
        self.assertEqual(FRAMES.observer_stdout(report, subprocess.CompletedProcess([], 0, stdout, b'')),
                         stdout.decode('utf-8'))
        self.assertEqual(report, {'returncode': 0})

    def test_timeout_keeps_complete_receipts_without_a_claimed_exit(self):
        report = {'status': 'FAIL'}
        stdout = b'PERF_TRAVERSAL seconds=60 water-exits=1\r\nPERF_RESULT world-ticks=58'
        FRAMES.retain_observer_failure(report, stdout, b'PERF_TRAVERSAL_STOP \n')
        self.assertEqual(report, {'status': 'FAIL', 'interrupted_interval': {
            'traversal': {'seconds': '60', 'water-exits': '1'}}})

    def test_frame_cadence_includes_delays_between_callbacks(self):
        wire = receipt().replace('8,1101,1200,', '8,1185,1200,')
        result = FRAMES.summarize(wire, include_frame_cadence=True)
        self.assertEqual(result['host_frame']['p50_ms'], 15.0)
        self.assertEqual(result['frame_interval']['p50_ms'], 100.0)
        self.assertEqual(result['frame_interval']['p99_ms'], 101.0)
        self.assertEqual(result['between_frames']['max_ms'], 85.0)
        self.assertEqual(result['frame_intervals_over_16_667_ms'], 2)
        self.assertEqual(result['frame_intervals_over_33_333_ms'], 2)
        self.assertAlmostEqual(result['frame_interval']['mean_ms'],
                               1000 / result['measured_fps'])

    def test_peak_intervals_use_their_own_frame_clock_samples(self):
        wire = receipt().replace('8,1101,1200,4000010,5000010,8000010,',
                                 '8,1185,1200,4000010,5000010,9000010,')
        result = FRAMES.summarize(wire, include_frame_cadence=True)
        overall = result['slowest_frame_interval']
        self.assertEqual((overall['frame'], overall['interval_ms'], overall['host_ms'],
                          overall['returned_ticks']), (7, 101, 100, 1))
        zero_tick = result['slowest_zero_tick_frame_interval']
        self.assertEqual(zero_tick, {
            'frame': 8, 'interval_ms': 100, 'host_ms': 15, 'between_frames_ms': 85,
            'returned_ticks': 0, 'source_tick_batch_ms': 1, 'source_pre_HUD_prefix_ms': 2,
            'source_HUD_and_active_check_ms': 2,
        })
        legacy = FRAMES.summarize(receipt(1), include_frame_cadence=True)
        self.assertNotIn('source_pre_HUD_prefix_ms', legacy['slowest_zero_tick_frame_interval'])
        self.assertNotIn('slowest_frame_interval', FRAMES.summarize(wire))

    def test_existing_clock_split_and_legacy_rows(self):
        result = FRAMES.summarize(receipt())
        self.assertTrue(result['valid_focused_Tiny_interval'])
        self.assertEqual(result['source_render_split_rows'], 2)
        self.assertEqual(result['source_tick_batch']['mean_ms'], 1)
        self.assertEqual(result['source_render_and_update_prefix_not_GPU_time']['mean_ms'], 3)
        self.assertEqual(result['source_pre_HUD_prefix_not_GPU_time']['mean_ms'], 2)
        self.assertEqual(result['source_HUD_and_active_check_not_GPU_time']['mean_ms'], 1)
        self.assertAlmostEqual(result['measured_fps'], 2000 / 201)
        legacy = FRAMES.summarize(receipt(1))
        self.assertTrue(legacy['valid_focused_Tiny_interval'])
        self.assertIsNone(legacy['source_pre_HUD_prefix_not_GPU_time'])

    def test_java_long_wrap_and_negative_interval(self):
        self.assertEqual(FRAMES.source_clock_span(-(1 << 63) + 4, (1 << 63) - 6), .000010)
        with self.assertRaisesRegex(ValueError, 'regressed'):
            FRAMES.source_clock_span(0, 1)
        for value in (-(1 << 63) - 1, 1 << 63):
            with self.subTest(value=value), self.assertRaisesRegex(ValueError, 'signed Java long'):
                FRAMES.source_clock_span(value, 0)

    def test_missing_or_invalid_split_does_not_qualify(self):
        for suffix in (',3000010,0,1', ',3000010,1,0'):
            with self.subTest(suffix=suffix):
                result = FRAMES.summarize(receipt().replace(',3000010,1,1', suffix))
                self.assertFalse(result['valid_focused_Tiny_interval'])
                self.assertEqual(result['source_render_split_rows'], 1)
        with self.assertRaisesRegex(ValueError, 'clock/return'):
            FRAMES.summarize(receipt().replace(',3000010,1,1', ',3000010,2,1'))
        with self.assertRaisesRegex(ValueError, 'regressed'):
            FRAMES.summarize(receipt().replace(',3000010,1,1', ',5000010,1,1'))

    def test_inconsistent_or_overlapping_qpc_rows_are_rejected(self):
        original = receipt()
        for before, after in (
                ('start=999', 'start=1200'),
                ('end=1200', 'end=1199'),
                ('qpc-hz=1000', 'qpc-hz=0'),
                ('7,1000,1100,', '7,998,1100,'),
                ('8,1101,1200,', '8,1099,1200,'),
                ('8,1101,1200,', '8,1201,1200,'),
                ('8,1101,1200,', '8,1101,1199,')):
            with self.subTest(after=after), self.assertRaisesRegex(ValueError, 'QPC'):
                FRAMES.summarize(original.replace(before, after))

    def test_bad_rows_focus_and_cleanup(self):
        with self.assertRaisesRegex(ValueError, 'version'):
            FRAMES.summarize(receipt().replace('row-version=2', 'row-version=3'))
        with self.assertRaisesRegex(ValueError, 'frame rows'):
            FRAMES.summarize(receipt().replace(',3000010,1,1', ',3000010,1'))
        with self.assertRaisesRegex(ValueError, 'Nonconsecutive'):
            FRAMES.summarize(receipt().replace('PERF_ROW 8,', 'PERF_ROW 9,'))
        for before, after in (('cleanup=1', 'cleanup=0'),
                              ('pid=100 own-pid=100', 'pid=101 own-pid=100'),
                              ('focus-invalid=0', 'focus-invalid=1'),
                              ('yaw=43340000', 'yaw=00000000')):
            with self.subTest(after=after):
                self.assertFalse(FRAMES.summarize(receipt().replace(before, after))[
                    'valid_focused_Tiny_interval'])

    def test_published_phase_rows_and_instrumentation(self):
        self.check_phase_receipt('client_frame_phases_windows.json', nested=False)

    def test_nested_phase_parents_calls_and_instrumentation(self):
        self.check_phase_receipt('client_frame_nested_phases_windows.json', nested=True)

    def test_current_runtime_compilation_and_scheduler_work(self):
        report = json.loads((ROOT / 'tests/benchmarks/client_frame_work_windows.json').read_text())
        self.assertEqual(report['status'], 'PASS')
        self.assertEqual(len(report['captures']), 2)
        for capture in report['captures']:
            rows = capture['rows']
            hz = int(capture['measurement']['qpc-hz'])
            begin, end = int(capture['measurement']['start']), int(capture['measurement']['end'])
            self.assertGreater(hz, 0)
            self.assertGreater(end, begin)
            self.assertEqual(len(rows), int(capture['measurement']['frames']))
            self.assertEqual(rows[-1][0][2], end)
            self.assertEqual(capture['phase_schema'], [entry['name'] for entry in capture['phases']])
            for index, row in enumerate(rows):
                host, clocks, source, ticks, calls, valid, flags, work = row
                self.assertTrue(begin <= host[1] <= host[2] <= end)
                if index:
                    self.assertGreaterEqual(host[1], rows[index - 1][0][2])
                    self.assertEqual(host[0], rows[index - 1][0][0] + 1)
                self.assertEqual(len(ticks), len(capture['phase_schema']))
                self.assertEqual(len(work), len(capture['work_schema']))
                self.assertEqual(calls, valid)
                self.assertEqual(flags, 0)
                self.assertEqual(calls[:5], [1] * 5)
                self.assertTrue(all(value >= 0 for value in ticks + calls + work))
                self.assertLessEqual(sum(ticks[:5]) + ticks[16], host[2] - host[1])
                self.assertLessEqual(sum(ticks[5:11]), ticks[3])
                self.assertLessEqual(sum(ticks[11:16]), ticks[16])
                self.assertLessEqual(ticks[17], ticks[8])
                self.assertLessEqual(sum(ticks[18:21]), ticks[11])
                self.assertEqual(calls[16], source[1])
                self.assertEqual(calls[18:21], [calls[11]] * 3)
                self.assertEqual(source[2], 7)
                self.assertEqual(source[4:7], [1, -1, 1])
                self.assertEqual(source[-2:], [1, 1])
                self.assertEqual(work[2:4], [calls[17]] * 2)
                self.assertEqual(work[5:7], [calls[17]] * 2)
                self.assertEqual(work[8], work[7] * 80)
                self.assertEqual(work[9], calls[20] * 1000)
                for start, finish in ((0, 1), (1, 2), (1, 3), (3, 2)):
                    FRAMES.source_clock_span(clocks[finish], clocks[start])
                if len(ticks) == 26:
                    self.assertLessEqual(sum(ticks[21:26]), ticks[19])
                    self.assertTrue(all(calls[i] == calls[19] for i in (21, 22, 24, 25)))
                    self.assertLessEqual(calls[23], calls[19])
            for index, entry in enumerate(capture['phases']):
                values = [row[3][index] * 1000 / hz for row in rows]
                expected = {'count': len(rows), 'mean_ms': statistics.mean(values),
                            'p50_ms': statistics.median(values),
                            'p95_ms': FRAMES.percentile(values, .95), 'max_ms': max(values)}
                self.assertEqual(entry['summary'], expected)
            for index, name in enumerate(capture['work_schema']):
                self.assertEqual(capture['work_totals'][name], sum(row[7][index] for row in rows))
            self.assertEqual(int(capture['measurement']['world-ticks']), sum(row[4][11] for row in rows))
            for instrument in capture['instrumentation'].values():
                self.assertEqual(hashlib.sha256(instrument['text'].encode()).hexdigest(),
                                 instrument['sha256'])

    def test_rejected_helper_frame_attempts_and_input_control(self):
        report = json.loads((ROOT / 'tests/benchmarks/client_frame_helper_windows.json').read_text())
        self.assertFalse(report['strict_identical_work_speedup_established'])
        self.assertEqual(len(report['profiles']), 6)
        self.assertEqual(len(report['rejected_predecessor']['profiles']), 6)
        self.assertEqual(len(report['original_shared_control']['profiles']), 2)
        groups = (report['profiles'], report['rejected_predecessor']['profiles'],
                  report['original_shared_control']['profiles'])
        for group in groups:
            for profile in group:
                lines = list(profile['native_records'])
                for foreground in profile['native_foreground_projection']:
                    lines.append('PERF_FOREGROUND frame={frame} hwnd={window} pid={pid} own-pid=1'.format(
                        frame=foreground['frame'], window=int(foreground['window_present']),
                        pid=1 if foreground['owned_by_native_process'] else 2))
                try:
                    summary = FRAMES.summarize('\n'.join(lines))
                except ValueError:
                    self.assertEqual(profile['status'], 'FAIL')
                    self.assertIsNotNone(profile['failure_stage'])
                else:
                    if profile['summary'] is not None:
                        self.assertEqual(summary['valid_focused_Tiny_interval'],
                                         profile['summary']['valid_focused_Tiny_interval'])
                    if profile['status'] == 'PASS':
                        self.assertEqual(profile['native_returncode'], 0)
                        self.assertTrue(summary['valid_focused_Tiny_interval'])
                    else:
                        self.assertFalse(summary['valid_focused_Tiny_interval'])
        prelaunch = sum(not row['host_input_idle_before_launch']['unchanged_last_input']
                        for row in report['profiles'])
        changed = sum(row['host_input_before_child']['last_input_tick'] !=
                      row['host_input_after_child']['last_input_tick'] for row in report['profiles'])
        self.assertEqual(report['latest_cohort_input_evidence']['prelaunch_observation_changed_count'], prelaunch)
        self.assertEqual(report['latest_cohort_input_evidence']['whole_child_last_input_changed_count'], changed)
        for profile in report['original_shared_control']['profiles']:
            trace = profile['host_trace']
            changes = sum(a['last_input_tick'] != b['last_input_tick'] for a, b in zip(trace, trace[1:]))
            self.assertEqual(profile['host_last_input_changes'], changes)
            self.assertEqual(profile['F2_or_F3_observed_held'],
                             any(row['F2_down'] or row['F3_down'] for row in trace))

    def check_phase_receipt(self, filename, *, nested):
        report = json.loads((ROOT / 'tests/benchmarks' / filename).read_text())
        raw = report['raw_rows']
        hz = int(report['source_measurement']['qpc-hz'])
        phases = 17 if nested else 5
        self.assertEqual(len(raw), int(report['source_measurement']['frames']))
        self.assertEqual(report['raw_schema']['phase_ticks_calls_valid'],
                         [phase['name'] for phase in report['phases']])
        for row in raw:
            self.assertEqual(row['phase_flags'], 0)
            self.assertEqual(row['phase_calls'][:5], [1] * 5)
            self.assertEqual(row['phase_calls'], row['phase_valid'])
            self.assertEqual(len(row['phase_ticks']), phases)
            self.assertTrue(all(value >= 0 for value in row['phase_ticks']))
            parent_time = sum(row['phase_ticks'][:5])
            if nested:
                self.assertEqual(row['phase_calls'][5:8], [1, 1, 1])
                self.assertGreaterEqual(row['phase_calls'][8], 1)
                self.assertEqual(row['phase_calls'][9:11], [2, 1])
                self.assertEqual(row['phase_calls'][11:], [row['source_work'][1]] * 6)
                self.assertLessEqual(sum(row['phase_ticks'][5:11]), row['phase_ticks'][3])
                self.assertLessEqual(sum(row['phase_ticks'][11:16]), row['phase_ticks'][16])
                parent_time += row['phase_ticks'][16]
            self.assertLessEqual(parent_time, row['host_frame'][2] - row['host_frame'][1])
            self.assertEqual(row['source_work'][2], 7)
            self.assertEqual(row['source_work'][4:7], [1, -1, 1])
            self.assertEqual(row['source_work'][-2:], [1, 1])
            for start, end in zip(row['source_clock'][:2], row['source_clock'][1:3]):
                FRAMES.source_clock_span(end, start)
            FRAMES.source_clock_span(row['source_clock'][3], row['source_clock'][1])
            FRAMES.source_clock_span(row['source_clock'][2], row['source_clock'][3])
        for index, phase in enumerate(report['phases']):
            values = [row['phase_ticks'][index] * 1000 / hz for row in raw]
            self.assertEqual(phase['summary']['count'], len(raw))
            self.assertAlmostEqual(phase['summary']['mean_ms'], statistics.mean(values))
            self.assertEqual(phase['summary']['p50_ms'], statistics.median(values))
            self.assertEqual(phase['summary']['p95_ms'], FRAMES.percentile(values, .95))
            self.assertEqual(phase['summary']['max_ms'], max(values))
        for instrument in report['instrumentation'].values():
            self.assertEqual(hashlib.sha256(instrument['text'].encode()).hexdigest(),
                             instrument['sha256'])
        if nested:
            for field, index in (('World_chunk_update_calls', 8),
                                 ('World_opaque_and_translucent_submit_calls', 9),
                                 ('actual_completed_tick_calls', 16)):
                self.assertEqual(report['qualification'][field],
                                 sum(row['phase_calls'][index] for row in raw))


class GeneratedTerrainQualification(unittest.TestCase):
    stages = ['first-loaded', 'setup-returned', 'warmup-returned', 'timed-returned']

    def inputs(self, counts=(152, 180, 190, 240)):
        wire = '\n'.join(f'PERF_GENERATED stage={stage} outside-save={count}'
                         for stage, count in zip(self.stages, counts))
        cache = [{'stage': stage, 'map-count': '600'} for stage in self.stages]
        return wire, cache

    def test_positive_timed_net_generation_is_admitted(self):
        wire, cache = self.inputs()
        counts = FRAMES.generated_chunk_counts(wire, cache)
        self.assertEqual(counts['timed-returned'] - counts['warmup-returned'], 50)

    def test_missing_duplicate_invalid_and_nonincreasing_counts_are_rejected(self):
        wire, cache = self.inputs()
        invalid = [wire.split('\n', 1)[1], wire + '\n' + wire.splitlines()[-1],
                   self.inputs((152, 180, 190, 190))[0],
                   self.inputs((152, 180, 190, 189))[0],
                   self.inputs((-1, 180, 190, 240))[0],
                   self.inputs((152, 180, 190, 601))[0]]
        for value in invalid:
            with self.subTest(value=value), self.assertRaises(ValueError):
                FRAMES.generated_chunk_counts(value, cache)

    def test_settled_terrain_requires_pre_measurement_growth_and_equal_timed_counts(self):
        wire, cache = self.inputs((0, 180, 190, 190))
        counts = FRAMES.generated_chunk_counts(wire, cache, expect_settled=True)
        self.assertEqual(counts['warmup-returned'], 190)
        self.assertEqual(counts['timed-returned'], 190)
        for counts in ((0, 180, 190, 191), (0, 180, 190, 189), (0, 0, 0, 0)):
            wire, cache = self.inputs(counts)
            with self.subTest(counts=counts), self.assertRaises(ValueError):
                FRAMES.generated_chunk_counts(wire, cache, expect_settled=True)

    def test_timed_host_load_and_legacy_observer(self):
        self.assertIsNone(FRAMES.host_cpu_load(''))
        row = 'PERF_HOST_LOAD idle-100ns=20 kernel-100ns=60 user-100ns=40 processors=20'
        observed = FRAMES.host_cpu_load(row)
        self.assertEqual(observed['aggregate_busy_percent'], 80)
        self.assertEqual(observed['logical_processors'], 20)
        for invalid in [row + '\n' + row, row.replace('processors=20', 'processors=0'),
                        row.replace('idle-100ns=20', 'idle-100ns=61'),
                        row.replace('idle-100ns=20', 'idle-100ns=-1')]:
            with self.subTest(value=invalid), self.assertRaises(ValueError):
                FRAMES.host_cpu_load(invalid)


class SettledTerrainQualification(unittest.TestCase):
    def checkpoints(self, first='-2147483648,0,65536', last='65536,-2147483648,0'):
        stages = ('warmup-returned', 'timed-returned')
        wire = '\n'.join(f'PERF_TERRAIN stage={stage} loads=347 generations=10 keys={keys}'
                         for stage, keys in zip(stages, (first, last), strict=True))
        cache = [dict(stage=stage, **{'map-count': '3', 'insertion-count': '3',
                                     'misses': '23', 'rebuilds': str(19 + index)})
                 for index, stage in enumerate(stages)]
        return wire, cache

    def test_same_keys_qualify_across_different_map_order_and_rebuilds(self):
        wire, cache = self.checkpoints()
        terrain = FRAMES.settled_terrain_work(wire, cache)
        self.assertTrue(terrain['stable'])
        self.assertEqual(terrain['resident_keys'], [-2147483648, 0, 65536])
        self.assertEqual(terrain['timed_deltas'],
                         {'map-count': 0, 'insertion-count': 0, 'misses': 0,
                          'loads': 0, 'generations': 0})

    def test_equal_cache_counts_cannot_hide_key_replacement_or_cold_work(self):
        wire, cache = self.checkpoints(last='65537,-2147483648,0')
        terrain = FRAMES.settled_terrain_work(wire, cache)
        self.assertFalse(terrain['stable'])
        self.assertFalse(terrain['cache_keys_unchanged'])
        wire, cache = self.checkpoints()
        for old, new in (('loads=347', 'loads=348'), ('generations=10', 'generations=11')):
            with self.subTest(counter=old):
                before, after = wire.splitlines()
                terrain = FRAMES.settled_terrain_work(
                    '\n'.join((before, after.replace(old, new))), cache)
                self.assertTrue(terrain['cache_keys_unchanged'])
                self.assertFalse(terrain['stable'])
        for field in ('insertion-count', 'misses'):
            changed = copy.deepcopy(cache)
            changed[1][field] = str(int(changed[1][field]) + 1)
            with self.subTest(counter=field):
                self.assertFalse(FRAMES.settled_terrain_work(wire, changed)['stable'])

    def test_missing_duplicate_or_malformed_evidence_is_rejected(self):
        wire, cache = self.checkpoints()
        before, after = wire.splitlines()
        invalid = [before, wire + '\n' + after, wire.replace(' loads=347', ''),
                   before + '\n' + after.replace('loads=347', 'loads=346'),
                   wire.replace('generations=10', 'generations=-1'),
                   wire.replace('65536,-2147483648,0', '65536,-2147483648,65536'),
                   wire.replace('-2147483648,0', '-2147483649,0'),
                   wire.replace('65536,-2147483648,0', '65536,0')]
        for example in invalid:
            with self.subTest(example=example), self.assertRaises(ValueError):
                FRAMES.settled_terrain_work(example, cache)
        with self.assertRaises(ValueError):
            FRAMES.settled_terrain_work(wire, cache[:1])

    def test_cohort_requires_settled_evidence_and_the_same_resident_set(self):
        wire, cache = self.checkpoints()
        observation = {'status': 'PASS', 'summary': FRAMES.summarize(work_receipt()),
                       'save_before': {'world': 'same'}, 'assets_before': {'assets': 'same'},
                       'expect_settled_terrain': True,
                       'settled_terrain': FRAMES.settled_terrain_work(wire, cache)}
        profiles = [{'driver_exit': 0, 'observation': copy.deepcopy(observation)} for _ in range(2)]
        self.assertEqual(FRAMES.qualify_cohort(profiles)['status'], 'PASS')
        different = copy.deepcopy(profiles)
        wire, cache = self.checkpoints(first='-2147483648,1,65536', last='1,65536,-2147483648')
        different[1]['observation']['settled_terrain'] = FRAMES.settled_terrain_work(wire, cache)
        self.assertFalse(FRAMES.qualify_cohort(different)['authored_scene_and_camera_matched'])
        del profiles[1]['observation']['settled_terrain']
        self.assertFalse(FRAMES.qualify_cohort(profiles)['all_intervals_qualified'])


if __name__ == '__main__':
    unittest.main()
