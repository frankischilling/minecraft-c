"""Measure one fresh native Windows client in the authored sky-view scenario.

Used by client_frames.py. Imported assets remain local. Full source-frame work,
ticks, autosaves, rendering and SDK swaps run normally inside the interval.
No FPS threshold determines success; focus, scene and cleanup checks do.
"""
import argparse
import gzip
import importlib.util
import json
import math
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import time

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[2]
VIEW_DISTANCES = {'tiny': (3, 8), 'far': (0, 18)}  # Settings value and saved Chunk radius.
DEFAULT_WARMUP_SECONDS = 2
MAX_WARMUP_SECONDS = 90
MAX_FORWARD_SECONDS = 90
SIMULATION_TICKS_PER_SECOND = 20
SIMULATION_TICK_TOLERANCE = 2


def observer_executable(value):
    try:
        path = Path(value).resolve(strict=True)
        if path.is_file():
            return path
    except (OSError, RuntimeError):
        pass
    raise argparse.ArgumentTypeError(f'Observer executable must be an existing file, got {value!r}')


def warmup_seconds(value):
    seconds = int(value)
    if not DEFAULT_WARMUP_SECONDS <= seconds <= MAX_WARMUP_SECONDS:
        raise argparse.ArgumentTypeError(
            f'Warmup must be between {DEFAULT_WARMUP_SECONDS} and {MAX_WARMUP_SECONDS} seconds')
    return seconds


def forward_seconds(value):
    seconds = int(value)
    if not 10 <= seconds <= MAX_FORWARD_SECONDS:
        raise argparse.ArgumentTypeError(f'Traversal must be between 10 and {MAX_FORWARD_SECONDS} seconds')
    return seconds


def add_traversal_options(parser):
    parser.add_argument('--forward-seconds', type=forward_seconds, default=0,
                        help='Hold the native forward key during this many seconds of generated Far frames')
    parser.add_argument('--require-water-crossing', action='store_true',
                        help='Require entering the pool and returning to dry ground during traversal')


def check_traversal_options(parser, args):
    if args.forward_seconds and (not args.generate_terrain or args.expect_settled_terrain):
        parser.error('--forward-seconds requires --generate-terrain without --expect-settled-terrain')
    if args.require_water_crossing and not args.forward_seconds:
        parser.error('--require-water-crossing requires --forward-seconds')


def module(name, relative):
    path = ROOT / relative
    spec = importlib.util.spec_from_file_location(name, path)
    result = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(result)
    return result


def fields(line):
    pairs = [word.split('=', 1) for word in line.split()[1:]]
    if any(len(pair) != 2 for pair in pairs) or len({k for k, _ in pairs}) != len(pairs):
        raise ValueError('Malformed or duplicate probe fields')
    return dict(pairs)


def percentile(values, q):
    return _ordered_percentile(sorted(values), q)


def _ordered_percentile(ordered, q):
    return ordered[max(0, math.ceil(q * len(ordered)) - 1)]


def distribution(values):
    if not values:
        return None
    ordered = sorted(values)
    return {'count': len(values), 'mean_ms': sum(values) / len(values),
            'p50_ms': _ordered_percentile(ordered, .50),
            'p95_ms': _ordered_percentile(ordered, .95),
            'p99_ms': _ordered_percentile(ordered, .99), 'max_ms': max(values)}


def source_clock_span(end, start):
    if not all(-(1 << 63) <= value < (1 << 63) for value in (start, end)):
        raise ValueError('Source clock must be a signed Java long')
    # Source nanoTime subtraction has Java long wrapping, including a sample
    # pair that crosses the signed boundary during an otherwise short frame.
    span = (end - start + (1 << 63)) % (1 << 64) - (1 << 63)
    if span < 0:
        raise ValueError('Source clock interval regressed')
    return span / 1e6


def unsigned(value, label):
    value = int(value)
    if not 0 <= value < 1 << 64:
        raise ValueError(label + ' must be an unsigned 64-bit counter')
    return value


def real_time_simulation(elapsed, hz, ledger):
    """Allow two ticks of boundary jitter, independent of the sample duration."""
    if elapsed <= 0 or hz <= 0:
        raise ValueError('Expected a positive frame interval and clock frequency')
    expected = elapsed * SIMULATION_TICKS_PER_SECOND
    minimum = max(0, (expected + hz - 1) // hz - SIMULATION_TICK_TOLERANCE)
    maximum = expected // hz + SIMULATION_TICK_TOLERANCE
    counts = {name: ledger.get(name) for name in
              ('main_ticks', 'world_coordinator_returns', 'world_time_delta')}
    return {'ticks_per_second': SIMULATION_TICKS_PER_SECOND,
            'tick_tolerance': SIMULATION_TICK_TOLERANCE,
            'minimum_ticks': minimum, 'maximum_ticks': maximum,
            'observed_ticks': counts,
            'qualified': (ledger['simulation_advanced'] and
                          all(value is not None and minimum <= value <= maximum
                              for value in counts.values()))}


def work_ledger(raw, result, version, checkpoints):
    """Audit completed frames; failed prefixes remain observable but unqualified."""
    complete = result['healthy'] == '1' and all(row[12] == 1 for row in raw)
    if not complete:
        return {'completed': False, 'simulation_advanced': False, 'checkpoints': checkpoints}
    for row in raw:
        for index in (0, 13, 14, 15):
            unsigned(row[index], 'Frame work')
        if not -(1 << 31) <= row[6] <= 10 or row[7] != max(row[6], 0):
            raise ValueError('Timer/returned-tick work mismatch')
        if row[14] > row[13] or row[15] > row[0]:
            raise ValueError('Cumulative World work exceeds its parent')
    main_entry = raw[0][13] - raw[0][7]
    world_delta = unsigned(result['world-ticks'], 'Returned World delta')
    world_entry = raw[-1][14] - world_delta
    if not 0 <= world_entry <= main_entry:
        raise ValueError('Invalid initial main/World work baseline')
    previous_main, previous_world = main_entry, world_entry
    for row in raw:
        if row[13] - previous_main != row[7] or not 0 <= row[14] - previous_world <= row[7]:
            raise ValueError('Inconsistent main/World work delta')
        previous_main, previous_world = row[13], row[14]
    # Version 1 did not record the World-render branch flags. A full version 2
    # World return proves one draw; otherwise only later bounded deltas are known.
    full_draws = version == 2 and all(row[17] == row[18] == 1 for row in raw)
    if full_draws and raw[0][15] < 1:
        raise ValueError('Invalid initial World draw baseline')
    for previous, row in zip(raw, raw[1:]):
        delta = row[15] - previous[15]
        if (full_draws and delta != 1) or not 0 <= delta <= 1:
            raise ValueError('Inconsistent World draw work delta')
    ledger = {'completed': True, 'main_entry': main_entry, 'main_ticks': sum(r[7] for r in raw),
              'world_entry': world_entry, 'world_coordinator_returns': world_delta,
              'world_draws_proved': len(raw) if full_draws else None,
              'simulation_advanced': False, 'checkpoints': checkpoints}
    if not checkpoints:
        return ledger  # Legacy frame data has no independent World-time evidence.
    names = {'stage', 'present', 'main-ticks', 'world-ticks', 'world-draws', 'world-time',
             'paused', 'random-calls', 'random-samples', 'display-calls', 'display-samples',
             'display-random'}
    if [row.get('stage') for row in checkpoints] != ['timed-entry', 'timed-returned'] or any(
            set(row) != names or row['present'] not in ('0', '1') or row['paused'] not in ('0', '1')
            for row in checkpoints):
        raise ValueError('Invalid World work checkpoint schema/order')
    first, last = checkpoints
    counters = names - {'stage', 'present', 'world-time', 'paused'}
    for row in checkpoints:
        for key in counters:
            unsigned(row[key], 'Checkpoint ' + key)
        if not -(1 << 63) <= int(row['world-time']) < 1 << 63:
            raise ValueError('World time must be a signed Java long')
    if (int(first['main-ticks']) != main_entry or int(last['main-ticks']) != raw[-1][13] or
            int(first['world-ticks']) != world_entry or int(last['world-ticks']) != raw[-1][14] or
            int(last['world-draws']) != raw[-1][15] or
            (full_draws and int(first['world-draws']) != raw[0][15] - 1)):
        raise ValueError('Checkpoint/raw work baseline mismatch')
    deltas = {key: int(last[key]) - int(first[key]) for key in counters}
    if any(value < 0 for value in deltas.values()):
        raise ValueError('World work checkpoint counter regressed')
    time_delta = (int(last['world-time']) - int(first['world-time']) + (1 << 63)) % (1 << 64) - (1 << 63)
    ledger.update(checkpoint_deltas=deltas, world_time_delta=time_delta)
    ledger['simulation_advanced'] = (
        first['present'] == last['present'] == '1' and first['paused'] == last['paused'] == '0' and
        world_delta > 0 and ledger['main_ticks'] > 0 and time_delta > 0 and
        all(deltas[key] > 0 for key in ('random-calls', 'random-samples', 'display-calls',
                                      'display-samples', 'display-random')))
    return ledger


def qualify_cohort(profiles):
    """Require complete actual-work intervals and the same declared scene."""
    complete = bool(profiles) and all(
        p['driver_exit'] == 0 and p['observation']['status'] == 'PASS' and
        p['observation']['summary'].get('comparison_qualified', False) and
        ('real_time_simulation' not in p['observation']['summary'] or
         p['observation']['summary']['real_time_simulation']['qualified']) and
        (not p['observation'].get('expect_settled_terrain', False) or
         (p['observation'].get('settled_terrain', {}).get('stable', False) and
          p['observation']['settled_terrain'].get('resident_keys'))) for p in profiles)
    matched = False
    if complete:
        first = profiles[0]['observation']
        def pose(row):
            return {key: value for key, value in row.items() if key != 'stage'}
        matched = all(
            p['observation']['save_before'] == first['save_before'] and
            p['observation']['assets_before'] == first['assets_before'] and
            p['observation'].get('expect_settled_terrain', False) ==
            first.get('expect_settled_terrain', False) and
            p['observation'].get('settled_terrain', {}).get('resident_keys') ==
            first.get('settled_terrain', {}).get('resident_keys') and
            p['observation']['summary']['context'] == first['summary']['context'] and
            p['observation']['summary']['gpu'] == first['summary']['gpu'] and
            p['observation']['summary'].get('requested_warmup_seconds', DEFAULT_WARMUP_SECONDS) ==
            first['summary'].get('requested_warmup_seconds', DEFAULT_WARMUP_SECONDS) and
            p['observation'].get('forward_seconds', 0) == first.get('forward_seconds', 0) and
            p['observation'].get('require_water_crossing', False) == first.get('require_water_crossing', False) and
            ('real_time_simulation' in p['observation']['summary']) ==
            ('real_time_simulation' in first['summary']) and
            pose(p['observation']['summary']['camera_receipts'][1]) ==
            pose(first['summary']['camera_receipts'][1]) for p in profiles)
    return {'status': 'PASS' if complete and matched else 'FAIL',
            'all_intervals_qualified': complete, 'authored_scene_and_camera_matched': matched}


def summarize(stdout, expected_view_distance=3, expected_warmup_seconds=DEFAULT_WARMUP_SECONDS,
              *, include_frame_cadence=False, expected_forward_seconds=0, require_water_crossing=False,
              require_real_time_simulation=False):
    """Summarize an observation. Retained reports replay the original summary schema."""
    lines = stdout.splitlines()
    result = [fields(s) for s in lines if s.startswith('PERF_RESULT ')]
    context = [fields(s) for s in lines if s.startswith('PERF_CONTEXT ')]
    finish = [fields(s) for s in lines if s.startswith('PERF_FINISH ')]
    if len(result) != 1 or len(context) != 1 or len(finish) != 1:
        raise ValueError('Missing unique measurement/context/cleanup receipt')
    result, context, finish = result[0], context[0], finish[0]
    raw = [[int(v) for v in s.split(' ', 1)[1].split(',')]
           for s in lines if s.startswith('PERF_ROW ')]
    row_version = int(result.get('row-version', '1'))
    if row_version not in (1, 2):
        raise ValueError('Unknown frame observation version')
    columns = 16 if row_version == 1 else 19
    if not raw or any(len(row) != columns for row in raw) or len(raw) != int(result['frames']):
        raise ValueError('Incomplete typed raw frame rows')
    hz = int(result['qpc-hz'])
    start, end = int(result['start']), int(result['end'])
    if (hz <= 0 or end <= start or any(not start <= row[1] <= row[2] <= end for row in raw) or
            raw[-1][2] != end or any(row[1] < prior[2] for prior, row in zip(raw, raw[1:]))):
        raise ValueError('Invalid raw QPC interval')
    if any(row[0] != raw[0][0] + i for i, row in enumerate(raw)):
        raise ValueError('Nonconsecutive returned source frame indices')
    total = [(r[2] - r[1]) * 1000 / hz for r in raw]
    tick = [source_clock_span(r[4], r[3]) for r in raw if r[8] & 3 == 3]
    render_prefix = [source_clock_span(r[5], r[4]) for r in raw if r[8] & 6 == 6]
    split_rows = []
    if row_version == 2:
        if any(r[17] not in (0, 1) or r[18] not in (0, 1) for r in raw):
            raise ValueError('Invalid render clock/return observations')
        split_rows = [r for r in raw if r[8] & 6 == 6 and r[17] == 1 and r[18] == 1]
    pre_hud = [source_clock_span(r[16], r[4]) for r in split_rows]
    hud_and_active = [source_clock_span(r[5], r[16]) for r in split_rows]
    source_fps = []
    for line in lines:
        if line.startswith('PERF_SOURCE_FPS '):
            row = fields(line)
            words = row.pop('words')
            if len(words) % 4:
                raise ValueError('Invalid UTF16 Source FPS words')
            row['source_text'] = ''.join(chr(int(words[i:i+4], 16)) for i in range(0, len(words), 4))
            source_fps.append(row)
    cache = [fields(s) for s in lines if s.startswith('PERF_CACHE ')]
    stages = ['before-selection', 'first-loaded', 'setup-returned', 'warmup-returned', 'timed-returned']
    if [r.get('stage') for r in cache] != stages or cache[0].get('present') != '0':
        raise ValueError('Missing ordered fresh-process cache receipts')
    if any(r.get('present') != '1' or r.get('owned') != '1' or r.get('raw-exports') != '0' or
           r.get('mutation-depth') != '0' for r in cache[1:]):
        raise ValueError('Setup or interval exported/disabled the ordinary owned cache')
    poses = [fields(s) for s in lines if s.startswith('PERF_POSE ')]
    if [row.get('stage') for row in poses] != ['pre-warmup', 'timed-entry', 'timed-returned']:
        raise ValueError('Missing passive scalar camera receipts')
    foreground = [fields(s) for s in lines if s.startswith('PERF_FOREGROUND ')]
    native_foreground_valid = bool(foreground) and all(
        int(row['hwnd']) != 0 and int(row['pid']) == int(row['own-pid']) > 0
        for row in foreground)
    actual_rotation_valid = all(row['yaw'] == '43340000' and row['pitch'] == 'c1f00000'
                                for row in poses[1:])
    pose_keys = {'x', 'y', 'z', 'yaw', 'pitch'}
    def finite_position(row):
        try:
            return all(len(row[key]) == 16 and math.isfinite(struct.unpack(
                '>d', bytes.fromhex(row[key]))[0]) for key in ('x', 'y', 'z'))
        except (KeyError, ValueError, struct.error):
            return False
    full_pose_retained = (all(pose_keys <= set(row) and finite_position(row) for row in poses[1:]) and
                          all(poses[1][key] == poses[2][key] for key in pose_keys))
    ledger = work_ledger(raw, result, row_version,
                         [fields(s) for s in lines if s.startswith('PERF_WORK ')])
    input_policy = context.get('input-policy')
    moving = expected_forward_seconds > 0
    requested_seconds = expected_forward_seconds if moving else 10
    duration_complete = end - start >= requested_seconds * hz
    warmup_request, warmup_qpc = result.get('warmup-seconds'), result.get('warmup-qpc')
    if warmup_request is None and warmup_qpc is None:
        warmup_complete = expected_warmup_seconds == DEFAULT_WARMUP_SECONDS
    else:
        warmup_complete = (warmup_request is not None and warmup_qpc is not None and
                           unsigned(warmup_request, 'Requested warmup') == expected_warmup_seconds and
                           unsigned(warmup_qpc, 'Warmup duration') >= expected_warmup_seconds * hz)
    pose_valid = (input_policy not in ('fixed-input', 'authored-forward') or
                  unsigned(result['pose-invalid'], 'Pose failures') == 0)
    traversal = [fields(s) for s in lines if s.startswith('PERF_TRAVERSAL ')]
    route = None
    if moving:
        if input_policy != 'authored-forward' or len(traversal) != 1:
            raise ValueError('Missing authored-forward traversal receipt')
        row, = traversal
        seconds = unsigned(row['seconds'], 'Traversal duration')
        water_frames = unsigned(row['water-frames'], 'Wet frames')
        entries = unsigned(row['water-entries'], 'Water entries')
        first_tick = unsigned(row['first-water-tick'], 'First water tick')
        exits = unsigned(row['water-exits'], 'Water exits')
        first_exit_tick = unsigned(row['first-exit-tick'], 'First dry tick')
        ticks = int(result['world-ticks'])
        if (seconds != expected_forward_seconds or not entries <= water_frames <= len(raw) or
                row['initially-wet'] not in ('0', '1') or row['key-released'] not in ('0', '1') or
                (row['initially-wet'] == '0' and
                 (bool(entries) != bool(water_frames) or exits not in (entries, entries - 1))) or
                (entries == 0 and first_tick != 0) or
                (entries and not 1 <= first_tick <= ticks) or
                (exits == 0 and first_exit_tick != 0) or
                (exits and not 1 <= first_exit_tick <= ticks) or
                (row['initially-wet'] == '0' and exits and first_exit_tick <= first_tick)):
            raise ValueError('Invalid traversal duration or water counters')
        if all(finite_position(p) for p in poses[1:]):
            entry_z, end_z = (struct.unpack('>d', bytes.fromhex(p['z']))[0] for p in poses[1:])
            displacement = entry_z - end_z
            if math.isfinite(displacement):
                route = {'seconds': seconds, 'negative_z_distance': displacement,
                         'started_dry': row['initially-wet'] == '0',
                         'forward_key_released': row['key-released'] == '1',
                         'water_frames': water_frames, 'water_entries': entries,
                         'first_water_world_tick': first_tick if entries else None,
                         'water_exits': exits, 'first_dry_world_tick': first_exit_tick if exits else None}
        qualified_pose = (route is not None and route['negative_z_distance'] >= 1.0 and
                          route['started_dry'] and route['forward_key_released'] and
                          (not require_water_crossing or exits > 0))
    else:
        qualified_pose = (input_policy in (None, 'fixed-input') and not traversal and full_pose_retained)
    view_distance = int(context['view-distance'])
    valid = (result['healthy'] == '1' and result['capacity'] == '0' and
             result['focus-invalid'] == '0' and finish['cleanup'] == '1' and
             view_distance == expected_view_distance and all(r[12] == 1 for r in raw) and
             all(r[11] == -1 and r[10] == 1 for r in raw) and native_foreground_valid and
             actual_rotation_valid and pose_valid and (row_version == 1 or len(split_rows) == len(raw)))
    gpu = {key: next((s.split(' ', 1)[1] for s in lines
                      if s.startswith('PERF_GPU_' + key.upper() + ' ')), None)
           for key in ('vendor', 'renderer', 'version')}
    context_complete = ({'major', 'minor', 'profile', 'swap-zero', 'width', 'height',
                         'view-distance', 'performance-mode'} <= set(context) and
                        all(gpu.values()))
    summary = {'cache_receipts': cache, 'no_raw_cache_exports': True,
            'camera_receipts': poses, 'native_foreground_receipts': foreground,
            'native_foreground_valid': native_foreground_valid,
            'authored_rotation_retained': actual_rotation_valid,
            'full_endpoint_pose_retained': full_pose_retained,
            'measurement_at_least_ten_seconds': end - start >= 10 * hz,
            'work_ledger': ledger,
            'comparison_qualified': (valid and duration_complete and warmup_complete and
                                     qualified_pose and context_complete and
                                     ledger['simulation_advanced']),
            'valid_focused_Tiny_interval': valid and view_distance == 3 and not moving,
            'context': context, 'measurement': result,
            'observation_row_version': row_version,
            'measured_fps': len(raw) * hz / (end - start),
            'gpu': gpu,
            'graphics_context_complete': context_complete,
            'host_frame': distribution(total),
            'tick_bearing_host_frame': distribution([x for x, r in zip(total, raw) if r[6] > 0]),
            'zero_tick_host_frame': distribution([x for x, r in zip(total, raw) if r[6] == 0]),
            'source_tick_batch': distribution(tick),
            'source_render_and_update_prefix_not_GPU_time': distribution(render_prefix),
            'source_pre_HUD_prefix_not_GPU_time': distribution(pre_hud),
            'source_HUD_and_active_check_not_GPU_time': distribution(hud_and_active),
            'source_render_split_rows': len(split_rows),
            'source_render_split_scope': (
                'Existing PX.b450/I453 clock only; no additional source clock reads. '
                'Pre-HUD prefix includes sound/light work, SDK swap, World draw and source pacing. '
                'The remaining prefix includes HUD and display-active handling. Neither is GPU time.'
                if row_version == 2 else 'Legacy rows contain no pre-HUD clock observation.'),
            'frames_over_16_667_ms': sum(x > 1000 / 60 for x in total),
            'frames_over_33_333_ms': sum(x > 1000 / 30 for x in total),
            'observed_source_FPS_strings': source_fps,
            'scope': (
                f'Fresh no-export setup; {expected_warmup_seconds}s natural warmup + 10s actual direct '
                'normal frames; includes normal Source pacing, SDK swap, tick/services/World/render work. '
                'No unrestricted/Far/GPU-only FPS claim.'
                if expected_view_distance == 3 else
                f'Fresh no-export setup, {expected_warmup_seconds}s natural warmup and 10s of normal frames with '
                'Source pacing, SDK swaps, World ticks and rendering for the stationary Far scene.')}
    if moving:
        summary['traversal'] = route
        summary['measurement_met_requested_duration'] = duration_complete
        summary['scope'] = (f'Authored forward input for {requested_seconds}s of normal Far frames. '
                            'Water observations sample the stored Player state after returned frames.')
    if (warmup_request is not None or warmup_qpc is not None or
            expected_warmup_seconds != DEFAULT_WARMUP_SECONDS):
        summary['requested_warmup_seconds'] = expected_warmup_seconds
        summary['warmup_qualified'] = warmup_complete
    if require_real_time_simulation:
        rate = real_time_simulation(end - start, hz, ledger)
        summary['real_time_simulation'] = rate
        summary['comparison_qualified'] = summary['comparison_qualified'] and rate['qualified']
    if include_frame_cadence:
        # Account for every clock tick in the FPS denominator.
        intervals, gaps = [], []
        previous = start
        for row in raw:
            intervals.append((row[2] - previous) * 1000 / hz)
            gaps.append((row[1] - previous) * 1000 / hz)
            previous = row[2]

        def slowest_frame(indices):
            index = max(indices, key=intervals.__getitem__, default=None)
            if index is None:
                return None
            row = raw[index]
            peak = {'frame': row[0], 'interval_ms': intervals[index], 'host_ms': total[index],
                    'between_frames_ms': gaps[index], 'returned_ticks': row[7]}
            if row[8] & 3 == 3:
                peak['source_tick_batch_ms'] = source_clock_span(row[4], row[3])
            if row_version == 2 and row[8] & 6 == 6 and row[17] == row[18] == 1:
                peak['source_pre_HUD_prefix_ms'] = source_clock_span(row[16], row[4])
                peak['source_HUD_and_active_check_ms'] = source_clock_span(row[5], row[16])
            return peak

        summary['frame_interval'] = distribution(intervals)
        summary['between_frames'] = distribution(gaps)
        summary['slowest_frame_interval'] = slowest_frame(range(len(raw)))
        summary['slowest_zero_tick_frame_interval'] = slowest_frame(
            i for i, row in enumerate(raw) if row[6] == row[7] == 0)
        summary['frame_intervals_over_16_667_ms'] = sum(x > 1000 / 60 for x in intervals)
        summary['frame_intervals_over_33_333_ms'] = sum(x > 1000 / 30 for x in intervals)
    return summary


def generated_chunk_counts(stdout, cache_receipts, *, expect_settled=False):
    generated = [fields(line) for line in stdout.splitlines()
                 if line.startswith('PERF_GENERATED ')]
    stages = ['first-loaded', 'setup-returned', 'warmup-returned', 'timed-returned']
    if [row.get('stage') for row in generated] != stages:
        raise ValueError('Missing generated Chunk counts at client checkpoints')
    caches = {row['stage']: row for row in cache_receipts}
    counts = {}
    for stage, row in zip(stages, generated):
        outside = unsigned(row['outside-save'], 'Generated Chunk count')
        total = unsigned(caches[stage]['map-count'], 'Cached Chunk count')
        if outside > total:
            raise ValueError('Generated Chunk count exceeds the live cache')
        counts[stage] = outside
    warmup = counts['warmup-returned']
    timed = counts['timed-returned']
    if expect_settled:
        if warmup <= counts['first-loaded']:
            raise ValueError('No net generated Chunk growth before measurement')
        if timed != warmup:
            raise ValueError('Generated Chunk count changed during the settled interval')
    elif timed <= warmup:
        raise ValueError('Measured frames did not add any generated Chunks outside the authored save')
    return counts


def author_traversal_terrain(world, directory, chunk_radius):
    region = module('perf_pool_regions', 'tests/tools/client/test_bed_placement.py')
    grass = region.grass_arrays()
    # The saved camera starts at x=.5, z=.5 and faces toward negative Z.
    min_x, max_x, min_z, max_z, water_y = -2, 2, -44, -37, 63
    exit_z = min_z - 1

    def arrays_for_chunk(chunk_x, chunk_z):
        xs = range(max(min_x, chunk_x * 16), min(max_x + 1, (chunk_x + 1) * 16))
        zs = range(max(exit_z, chunk_z * 16), min(max_z + 1, (chunk_z + 1) * 16))
        if not xs or not zs:
            return grass
        blocks, sky = bytearray(grass['Blocks']), bytearray(grass['SkyLight'])
        for x in xs:
            for z in zs:
                index = ((x & 15) << 11) | ((z & 15) << 7) | water_y
                if z == exit_z:
                    blocks[index] = 44
                else:
                    blocks[index] = 9
                    sky[index // 2] = (sky[index // 2] & 15) | (12 << 4)
        return {**grass, 'Blocks': bytes(blocks), 'SkyLight': bytes(sky)}

    region.author_regions(world, directory, arrays_for_chunk, chunk_radius=chunk_radius)
    return {'min_x': min_x, 'max_x': max_x, 'min_z': min_z, 'max_z': max_z,
            'water_y': water_y, 'water_block': 9, 'exit_slab_z': exit_z}


def settled_terrain_work(stdout, cache_receipts):
    rows = [fields(line) for line in stdout.splitlines() if line.startswith('PERF_TERRAIN ')]
    stages = ['warmup-returned', 'timed-returned']
    if [row.get('stage') for row in rows] != stages:
        raise ValueError('Missing settled-terrain checkpoints. Build a current frame observer.')
    cache_fields = {'map-count', 'insertion-count', 'misses'}
    caches = {row['stage']: row for row in cache_receipts}
    snapshots = []
    keys = []
    for row in rows:
        cache = caches.get(row['stage'], {})
        if set(row) != {'stage', 'loads', 'generations', 'keys'} or not cache_fields <= set(cache):
            raise ValueError('Incomplete settled-terrain checkpoint')
        snapshot = {name: unsigned(cache[name], name)
                    for name in ('map-count', 'insertion-count', 'misses')}
        snapshot.update(loads=unsigned(row['loads'], 'Chunk load attempts'),
                        generations=unsigned(row['generations'], 'Chunk generation attempts'))
        keys_wire = row['keys'].split(',')
        if len(keys_wire) != snapshot['map-count']:
            raise ValueError('Settled-terrain key list does not match cache count')
        resident = [int(key) for key in keys_wire]
        if (not resident or len(set(resident)) != len(resident) or
                any(not -(1 << 31) <= key < 1 << 31 or str(key) != wire
                    for key, wire in zip(resident, keys_wire, strict=True))):
            raise ValueError('Invalid settled-terrain Chunk keys')
        snapshots.append(snapshot)
        keys.append(sorted(resident))
    before, after = snapshots
    deltas = {name: after[name] - before[name] for name in before}
    if any(deltas[name] < 0 for name in ('loads', 'generations', 'misses')):
        raise ValueError('Settled-terrain work counter regressed')
    same_keys = keys[0] == keys[1]
    return {'stable': same_keys and not any(deltas.values()), 'resident_keys': keys[0],
            'final_resident_keys': keys[1], 'cache_keys_unchanged': same_keys,
            'timed_deltas': deltas}


def host_cpu_load(stdout):
    rows = [fields(line) for line in stdout.splitlines() if line.startswith('PERF_HOST_LOAD ')]
    if not rows:
        return None  # Earlier observers did not record host load.
    if len(rows) != 1:
        raise ValueError('Expected one timed host-load receipt')
    row = rows[0]
    idle = unsigned(row['idle-100ns'], 'Host idle time')
    kernel = unsigned(row['kernel-100ns'], 'Host kernel time')
    user = unsigned(row['user-100ns'], 'Host user time')
    processors = unsigned(row['processors'], 'Host logical processor count')
    if processors == 0 or kernel + user == 0 or idle > kernel:
        raise ValueError('Invalid timed host-load extent')
    return {'idle_100ns': idle, 'kernel_100ns': kernel, 'user_100ns': user,
            'logical_processors': processors,
            'aggregate_busy_percent': 100 * (1 - idle / (kernel + user))}


def check_observer_exit(returncode, stderr):
    if returncode == 0:
        return
    frontier = [line for line in stderr.decode('utf-8', errors='replace').splitlines()
                if line.startswith(('PERF_FRONTIER ', 'PERF_FRONTIER_DETAIL ', 'PERF_TRAVERSAL_STOP ',
                                    'WORLD_NATIVE_FOCUS '))]
    detail = '\n'.join(frontier) or 'See stderr.txt for native observer output.'
    raise RuntimeError(f'Native observer exited with status {returncode}.\n{detail}')


def retain_observer_failure(report, stdout, stderr):
    """Keep passive native receipts separate from qualified timing summaries."""
    receipts = {}
    for stream, markers, destination in (
            (stdout, ((b'PERF_RESULT ', 'measurement'), (b'PERF_TRAVERSAL ', 'traversal'),
                      (b'PERF_FINISH ', 'cleanup')), receipts),
            (stderr, ((b'PERF_TRAVERSAL_STOP ', 'traversal_stop'),), report)):
        # A timeout can cut the final row in the middle of an otherwise valid field.
        lines = stream.split(b'\n')[:-1]
        for marker, key in markers:
            rows = [line for line in lines if line.startswith(marker)]
            if len(rows) == 1:
                try:
                    row = fields(rows[0].decode('utf-8'))
                except ValueError:
                    # A damaged receipt must not replace the native failure.
                    continue
                if row:
                    destination[key] = row
    if receipts:
        report['interrupted_interval'] = receipts


def observer_stdout(report, result):
    report['returncode'] = result.returncode
    if result.returncode:
        retain_observer_failure(report, result.stdout, result.stderr)
        check_observer_exit(result.returncode, result.stderr)
    stops = [fields(line) for line in result.stderr.decode('utf-8', errors='replace').splitlines()
             if line.startswith('PERF_TRAVERSAL_STOP ')]
    if stops:
        stop, = stops
        report['traversal_stop'] = stop
    return result.stdout.decode('utf8', errors='strict')


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--executable', type=observer_executable, required=True)
    p.add_argument('--assets', type=Path, required=True)
    p.add_argument('--artifacts', type=Path, required=True)
    p.add_argument('--view-distance', choices=VIEW_DISTANCES, default='tiny')
    p.add_argument('--generate-terrain', action='store_true')
    p.add_argument('--expect-settled-terrain', action='store_true')
    p.add_argument('--warmup-seconds', type=warmup_seconds, default=DEFAULT_WARMUP_SECONDS)
    add_traversal_options(p)
    args = p.parse_args()
    check_traversal_options(p, args)
    view_distance, chunk_radius = VIEW_DISTANCES[args.view_distance]
    if args.generate_terrain:
        if args.view_distance != 'far':
            p.error('--generate-terrain requires --view-distance far')
        chunk_radius = 8
    if os.name != 'nt':
        raise RuntimeError('This raw-QPC/native-SDK observer declares Windows only')
    A = module('perf_auto_inputs', 'tests/tools/client/test_workbench_auto_close_loop.py')
    mining = module('perf_mining_inputs', 'tests/tools/client/test_mining_loop.py')
    selected = module('perf_selected_inputs', 'tests/tools/client/test_block_selection.py')
    world = module('perf_world_inputs', 'tests/tools/client/test_world_selection_loop.py')
    monitor = module('perf_monitor', 'tests/tools/client/test_bed_sleep.py').second_monitor()
    bounds = ','.join(map(str, monitor['selected']['work']))
    exe, assets = args.executable, args.assets.resolve(strict=True)
    args.artifacts.mkdir(parents=True, exist_ok=True)
    evidence = Path(tempfile.mkdtemp(prefix='release-sky-play-', dir=args.artifacts.resolve()))
    (evidence / 'snapshots').mkdir()
    (evidence / 'entries').mkdir()
    inputs = {exe, Path(__file__).resolve(), ROOT / 'tests/benchmarks/client_frames.c',
              ROOT / 'scripts/benchmarks/client_frames.py',
              ROOT / 'scripts/benchmarks/client_frames_build.py'}
    for folder in ('src', 'include', 'cmake', 'tests/client', 'tests/tools/client'):
        inputs.update(path for path in (ROOT / folder).rglob('*')
                      if path.is_file() and path.suffix in ('.c', '.h', '.inc', '.cmake', '.py'))
    inputs.update(exe.parent.glob('*.dll'))
    before = {str(path): mining.digest(path) for path in sorted(inputs)}
    asset_before = world.snapshot(assets)
    report = {'status': 'FAIL', 'scope': __doc__, 'inputs_before': before,
              'monitor': monitor,
              'view_distance': args.view_distance, 'authored_chunk_radius': chunk_radius,
              'warmup_seconds': args.warmup_seconds,
              'forward_seconds': args.forward_seconds,
              'require_water_crossing': args.require_water_crossing,
              'expect_settled_terrain': args.expect_settled_terrain,
              'assets_before': asset_before, 'read_only_source_clock_observations': True,
              'audio_backend': 'existing SDK fixture OpenAL null driver; Source sound work unchanged',
              'per_frame_test_screenshots_disk_checks_assertion_helpers': False,
              'authored_rotation_only_change': {'before': [0.0, 30.0], 'after': [180.0, -30.0],
                                                'live_pose_repair': False}}
    try:
        # Keep the authored home/save as private evidence. Runtime autosaves are
        # allowed; pre/post file snapshots are deliberately outside subprocess.
        home = evidence / 'home'
        game = home / '.minecraft'
        game.mkdir(parents=True)
        report['statistics_input'] = A.B.statistics_input(game, assets)
        (game / 'options.txt').write_bytes(f'viewDistance:{view_distance}\n'.encode('ascii'))
        saves = game / 'saves'
        saves.mkdir()
        for folder, name, played in [('older', 'Old world', 1303000000000),
                                     ('bravo', '', 1304000000000),
                                     ('alpha', 'Release steady play', 1304000000000)]:
            directory = saves / folder
            directory.mkdir()
            wire = A.metadata(mining, selected, world, name) if folder == 'alpha' else world.metadata(name, played, 19132)
            if folder == 'alpha':
                original = world.tag(9, 'Rotation', b'\x05' + struct.pack('>i2f', 2, 0.0, 30.0))
                changed = world.tag(9, 'Rotation', b'\x05' + struct.pack('>i2f', 2, 180.0, -30.0))
                if wire.count(original) != 1 or wire.count(changed) != 0:
                    raise ValueError('Exactly one declared pre-load saved Rotation')
                before_rotation_change = wire
                wire = wire.replace(original, changed, 1)
                if wire.replace(changed, original, 1) != before_rotation_change:
                    raise ValueError('Only authored Rotation payload may change')
                report['authored_rotation_only_change'].update(
                    original_wire_sha256=mining.hashlib.sha256(before_rotation_change).hexdigest(),
                    sky_wire_sha256=mining.hashlib.sha256(wire).hexdigest(),
                    changed_bytes=sum(a != b for a, b in zip(before_rotation_change, wire)),
                    equal_wire_length=len(before_rotation_change) == len(wire))
            (directory / ('level.dat_old' if folder == 'bravo' else 'level.dat')).write_bytes(gzip.compress(wire, mtime=0))
            (directory / 'preserve-chunk.dat').write_bytes(b'authored unrelated bytes')
        region = saves / 'alpha/region'
        region.mkdir()
        if args.forward_seconds:
            report['authored_traversal_pool'] = author_traversal_terrain(world, region, chunk_radius)
        else:
            A.saved_regions(selected, world, region, radius=chunk_radius)
        (region / 'r.9.9.mcr').write_bytes(bytes(8192))
        report['save_before'] = world.snapshot(saves)
        environment = os.environ.copy()
        environment.pop('MC_BENCHMARK_GENERATE_TERRAIN', None)
        environment.pop('MC_BENCHMARK_EXPECT_SETTLED_TERRAIN', None)
        environment.pop('MC_BENCHMARK_FORWARD_SECONDS', None)
        if args.forward_seconds:
            environment['MC_BENCHMARK_FORWARD_SECONDS'] = str(args.forward_seconds)
        if args.expect_settled_terrain:
            environment['MC_BENCHMARK_EXPECT_SETTLED_TERRAIN'] = '1'
        if args.generate_terrain:
            environment['MC_BENCHMARK_GENERATE_TERRAIN'] = '1'
        environment.update(APPDATA=str(home), LOCALAPPDATA=str(home), USERPROFILE=str(home),
            SDL_DISPLAY_USABLE_BOUNDS=bounds, MC_WORLD_SELECTION_MONITOR_BOUNDS=bounds,
            MC_BENCHMARK_WARMUP_SECONDS=str(args.warmup_seconds),
            ALSOFT_DRIVERS='null', MC_WORLD_RELOAD_SAVES=str(saves),
            MC_WORLD_SAVE_TITLE_SAVES=str(saves),
            MC_WORLD_SAVE_TITLE_SNAPSHOTS=str(evidence / 'snapshots'),
            MC_WORLD_SAVE_TITLE_ENTRIES=str(evidence / 'entries'))
        command = [str(exe), str(assets), str(evidence)]
        report['command'] = command
        report['started_ns'] = time.time_ns()
        # No polling, screenshots, disk hashing or assertions during the child.
        try:
            timeout = 240 + args.warmup_seconds - DEFAULT_WARMUP_SECONDS + args.forward_seconds
            result = subprocess.run(command, cwd=evidence, env=environment,
                                    capture_output=True, text=False, timeout=timeout, check=False)
        except subprocess.TimeoutExpired as error:
            (evidence / 'stdout.txt').write_bytes(error.stdout or b'')
            (evidence / 'stderr.txt').write_bytes(error.stderr or b'')
            report['ended_ns'] = time.time_ns()
            retain_observer_failure(report, error.stdout or b'', error.stderr or b'')
            raise
        (evidence / 'stdout.txt').write_bytes(result.stdout)
        (evidence / 'stderr.txt').write_bytes(result.stderr)
        report['ended_ns'] = time.time_ns()
        stdout = observer_stdout(report, result)
        report['summary'] = summarize(stdout, expected_view_distance=view_distance,
                                      expected_warmup_seconds=args.warmup_seconds,
                                      include_frame_cadence=True,
                                      require_real_time_simulation=True,
                                      expected_forward_seconds=args.forward_seconds,
                                      require_water_crossing=args.require_water_crossing)
        report['host_cpu_load'] = host_cpu_load(stdout)
        if args.expect_settled_terrain:
            terrain = settled_terrain_work(stdout, report['summary']['cache_receipts'])
            report['settled_terrain'] = terrain
            if not terrain['stable']:
                raise ValueError('The timed terrain did not stay settled. Check the resident keys '
                                 f'and work deltas in the run report: {terrain["timed_deltas"]}')
        if args.generate_terrain:
            counts = generated_chunk_counts(stdout, report['summary']['cache_receipts'],
                                            expect_settled=args.expect_settled_terrain)
            report['generated_chunks_outside_save'] = counts
            report['timed_added_generated_chunks'] = counts['timed-returned'] - counts['warmup-returned']
        policy = 'authored-forward' if args.forward_seconds else 'fixed-input'
        if report['summary']['context'].get('input-policy') != policy:
            raise ValueError(f'Use an observer built for the {policy} workload')
        if not report['summary'].get('warmup_qualified', True):
            raise ValueError('Observer did not report completing the requested warmup')
        monitor_rows = [fields(line) for line in stdout.splitlines()
                        if line.startswith('WORLD_SELECTION_MONITOR stage=perf-')]
        if ([(row['stage'], row['window']) for row in monitor_rows] !=
                [(stage, window) for stage in ('perf-open', 'perf-timed-returned')
                 for window in ('frame', 'canvas')] or
                any(row['target'] != bounds for row in monitor_rows)):
            raise ValueError('Missing monitor 2 window receipts')
        report['monitor_windows'] = monitor_rows
        report['save_after'] = world.snapshot(saves)
        report['save_changed_by_normal_source_execution'] = report['save_before'] != report['save_after']
        if not report['summary']['comparison_qualified']:
            raise RuntimeError(f'Probe did not qualify the focused {policy} interval with World work')
        report['status'] = 'PASS'
    except BaseException as error:
        report['error'] = {'type': type(error).__name__, 'message': str(error)}
        raise
    finally:
        report['inputs_after'] = {str(path): mining.digest(path) for path in sorted(inputs)}
        report['assets_after'] = world.snapshot(assets)
        report['inputs_unchanged'] = report['inputs_after'] == before
        report['assets_unchanged'] = report['assets_after'] == asset_before
        if not report['inputs_unchanged'] or not report['assets_unchanged']:
            report['status'] = 'FAIL'
        (evidence / 'run.json').write_text(json.dumps(report, indent=2) + '\n', encoding='utf8')
        print(evidence)
    if report['status'] != 'PASS':
        raise RuntimeError('Selected inputs changed')
    print(json.dumps(report['summary'], indent=2))


if __name__ == '__main__':
    main()
