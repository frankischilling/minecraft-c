"""One ordinary empty-hand Button pulse through Planks to an Iron Door.

Actual SDK input and Timer-driven World ticks own the release. Source Save and
Quit/reselection is checked against independently decoded region and Player NBT.
The separate eight-call original replay qualifies exact callback/RNG ordering.
"""

import argparse
import copy
import gzip
import hashlib
import json
import os
from pathlib import Path
import re
import struct
import sys
import tempfile
import time

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
import test_bed_placement as bed
import display_scene
import test_zombie_damage as zombie

require = bed.require
FRAME_TOOLS = bed.ROOT / 'scripts/benchmarks/client_frames_run.py'
CELLS = (
    (8, 63, 8, 1, 0),
    (8, 64, 8, 71, 1),
    (8, 65, 8, 71, 9),
    (9, 64, 8, 5, 0),
    (10, 64, 8, 77, 1),
)
PHASES = (
    'before',
    'after-press',
    'released',
    'paused',
    'title',
    'reloaded',
    'reload-paused',
    'reload-title',
)
PLAYER_KEYS = (
    'Pos',
    'Motion',
    'Rotation',
    'Health',
    'Inventory',
    'Dimension',
    'Score',
    'Sleeping',
    'SleepTimer',
    'HurtTime',
    'DeathTime',
    'AttackTime',
)
# Source random-tick radius9 plus the one-Chunk neighbor-query halo, as in
# the established Torch and Dispenser scenes. Radius8 would generate terrain
# on the first live World tick and introduce unrelated fluid schedules.
CHUNK_RADIUS = 10
CHUNK_COUNT = (2 * CHUNK_RADIUS + 1) ** 2


def metadata(world, display, played):
    raw = bed.metadata(world, display, played)
    stack = (
        world.tag(1, 'Slot', b'\0')
        + world.tag(2, 'id', struct.pack('>h', 355))
        + world.tag(1, 'Count', b'\2')
        + world.tag(2, 'Damage', bytes(2))
        + b'\0'
    )
    occupied = world.tag(9, 'Inventory', b'\x0a' + struct.pack('>i', 1) + stack)
    y = 64.0 + struct.unpack('>f', struct.pack('>f', 1.62))[0]
    pos = world.tag(9, 'Pos', b'\6' + struct.pack('>i3d', 3, 0.5, y, 0.5))
    rotation = world.tag(9, 'Rotation', b'\5' + struct.pack('>i2f', 2, 0.0, 41.0))
    require(
        all(raw.count(value) == 1 for value in (occupied, pos, rotation)),
        'One actual source Inventory, position and camera',
    )
    return (
        raw.replace(occupied, world.tag(9, 'Inventory', b'\x0a' + bytes(4)))
        .replace(pos, world.tag(9, 'Pos', b'\6' + struct.pack('>i3d', 3, 12.5, y, 8.5)))
        .replace(rotation, world.tag(9, 'Rotation', b'\5' + struct.pack('>i2f', 2, 90.0, 26.0)))
    )


def inventory(player, *, authored=False):
    require(
        player.get('Health') == [2, 20]
        and player.get('Dimension') == [3, 0]
        and player.get('Sleeping') == [1, 0]
        and player.get('SleepTimer') == [2, 0]
        and player.get('Inventory') == [9, [10 if authored else 1, []]],
        'Healthy awake empty-hand Player, exact source empty-list type',
    )


def arrays_for(x, z):
    arrays = bed.grass_arrays()
    blocks, data = bytearray(arrays['Blocks']), bytearray(arrays['Data'])
    sky, heights = bytearray(arrays['SkyLight']), bytearray(arrays['HeightMap'])
    # Stone surface excludes passive Grass spawning while real time advances.
    for cx in range(16):
        for cz in range(16):
            blocks[(cx << 11) | (cz << 7) | 63] = 1
    if x == z == 0:
        for cx, cy, cz, block, meta in CELLS:
            index = (cx << 11) | (cz << 7) | cy
            blocks[index] = block
            data[index >> 1] |= meta << ((index & 1) * 4)
        heights[(8 << 4) | 9] = 65
        index = (9 << 11) | (8 << 7) | 64
        sky[index >> 1] &= ~(15 << ((index & 1) * 4))
    arrays.update(
        Blocks=bytes(blocks), Data=bytes(data), SkyLight=bytes(sky), HeightMap=bytes(heights)
    )
    return arrays


def input_check(nbt, helper, level_path, regions):
    data = nbt.inflate(nbt.read(level_path), 31)['Data'][1]
    player = data['Player'][1]
    inventory(player, authored=True)
    y = 64.0 + struct.unpack('>f', struct.pack('>f', 1.62))[0]
    require(
        data['Time'] == [4, 0]
        and player['OnGround'] == [1, 1]
        and player['Pos'] == [9, [6, zombie.bits((12.5, y, 8.5), 'd')]]
        and player['Motion'] == [9, [6, [0, 0, 0]]]
        and player['Rotation'] == [9, [5, zombie.bits((90.0, 26.0), 'f')]],
        'Exact authored feet64, east Button face camera and day',
    )
    records = helper.region_records(regions)
    require(
        set(records)
        == {
            (x, z)
            for x in range(-CHUNK_RADIUS, CHUNK_RADIUS + 1)
            for z in range(-CHUNK_RADIUS, CHUNK_RADIUS + 1)
        },
        'Complete authored random-tick and neighbor-query footprint',
    )
    for (x, z), record in records.items():
        level = nbt.Nbt(helper.record_raw(record)).root()['Level'][1]
        require(
            level['xPos'] == [3, x]
            and level['zPos'] == [3, z]
            and level['TerrainPopulated'] == [1, 1]
            and level['Entities'] == [9, [10, []]]
            and level['TileEntities'] == [9, [10, []]]
            and all(level[name] == [7, value] for name, value in arrays_for(x, z).items()),
            'Exact saved Stone floor and intact Button/Planks/Iron Door circuit',
        )
    return dict(
        chunks=CHUNK_COUNT,
        chunk_radius=CHUNK_RADIUS,
        cells=[list(c) for c in CELLS],
        inventory=[],
        yaw=90,
        pitch=26,
    )


def receipts(stdout, monitor):
    lines = stdout.splitlines()
    bounds = ','.join(map(str, monitor['selected']['work']))
    for window in ('frame', 'canvas'):
        rows = [s for s in lines if s.startswith('IRON_PULSE_MONITOR window=' + window + ' ')]
        require(
            len(rows) == 1 and rows[0].endswith(' target=' + bounds),
            'Actual windows on selected monitor',
        )
    activations = [s for s in lines if s.startswith('IRON_PULSE_ACTIVATION ')]
    require(len(activations) == 1, 'One completed block activation')
    activation = re.fullmatch(
        r'IRON_PULSE_ACTIVATION returned=1 direct-child=([01]) click-frame-ticks=([1-9][0-9]*)',
        activations[0],
    )
    require(activation is not None, 'Activation receipt fields')
    direct_child, frame_ticks = map(int, activation.groups())
    require(direct_child == 1 or frame_ticks > 1, 'Only a later tick can replace the input receipt')
    press = [s for s in lines if s.startswith('IRON_PULSE_PRESS ')]
    release = [s for s in lines if s.startswith('IRON_PULSE_RELEASE ')]
    require(len(press) == len(release) == 1, 'One press and one observed release')
    p = re.fullmatch(
        r'IRON_PULSE_PRESS SDK-right-tap=1 picked=10,64,8:5 activated=77 empty-hand=1 '
        r'drained=1 count-stores=0 used=0 before=([0-9]+) pressed=([0-9]+) due=([0-9]+)',
        press[0],
    )
    r = re.fullmatch(
        r'IRON_PULSE_RELEASE Timer=1 World-ticks=1 force=0 direct-release=0 due=([0-9]+) '
        r'observed=([0-9]+) waiting-frames=([1-9][0-9]*) button=1 lower=1 upper=9 E=0 F=0',
        release[0],
    )
    require(p is not None and r is not None, 'Actual input and ordinary release receipts')
    random_rows = [line for line in lines if line.startswith('IRON_PULSE_RANDOM ')]
    require(len(random_rows) == 1, 'One random block tick observation')
    random = re.fullmatch(
        r'IRON_PULSE_RANDOM early=([01]) time=(-1|[0-9]+) powered-frame=([01])', random_rows[0]
    )
    require(random is not None, 'Closed random release observation')
    early, random_time, powered_frame = map(int, random.groups())
    before, pressed, due = map(int, p.groups())
    require(
        (early and due - 20 <= random_time < due)
        or (not early and random_time == -1 and powered_frame == 1),
        'Random release before scheduled drain',
    )
    release_due, observed, waiting = map(int, r.groups())
    require(
        before <= pressed < due
        and before + 20 <= due <= pressed + 20
        and release_due == due
        and observed >= due,
        'Real clock interval brackets exact twenty-tick schedule',
    )
    expected = [
        'IRON_PULSE_LOAD pre-bootstrap-only=1 empty-hand=1 planks=5 Button=77:1 IronDoor=71:1,9 feet=64 yaw=90 pitch=26'
    ]

    def frame(phase, button, lower, upper):
        return (
            f'IRON_PULSE_FRAME phase={phase} source-pc=1013 terrain=1 HUD=1 health=20 '
            f'selected=0 empty-slots=9 button={button} lower={lower} upper={upper}'
        )

    expected.extend(
        (
            frame('before', 1, 1, 9),
            press[0],
            frame('after-press', 9, 5, 13) if powered_frame else frame('after-press', 1, 1, 9),
            random_rows[0],
            release[0],
            frame('released', 1, 1, 9),
        )
    )

    def save(phase):
        return [
            f'IRON_PULSE_PAUSE phase={phase} SDK-Escape=1 source-pause=1 keyboard-drained=1 paused=1 health=20 inventory=empty',
            f'IRON_PULSE_SAVE phase={phase} SDK-button=1 source-leave=366 Player=1 circuit=1 new-title=1',
        ]

    expected.extend(save('first'))
    for phase in ('iron-pulse-saved', 'iron-pulse-resaved'):
        rows = [s for s in lines if s.startswith('WORLD_RELOAD_SNAPSHOT phase=' + phase + ' ')]
        require(
            len(rows) == 1
            and re.fullmatch(
                r'WORLD_RELOAD_SNAPSHOT phase='
                + phase
                + r' files=[1-9][0-9]* bytes=[1-9][0-9]* actual-file-copy=1',
                rows[0],
            ),
            'Completed actual save snapshot',
        )
        if phase == 'iron-pulse-saved':
            expected.extend(
                (
                    rows[0],
                    frame('reloaded', 1, 1, 9),
                    'IRON_PULSE_RELOAD SDK-reselect=1 distinct-load=1 distinct-world=1 distinct-player=1 distinct-handler=1 distinct-input=1 distinct-controller=1 Player-read=1 renderer-rebuilt=1 button=1 lower=1 upper=9 inventory=empty E=0 F=0',
                )
            )
            expected.extend(save('reload'))
        else:
            expected.append(rows[0])
    require(
        all(lines.count(row) == 1 for row in expected)
        and [lines.index(row) for row in expected] == sorted(lines.index(row) for row in expected),
        'Complete ordered SDK/Timer/save/reselection route',
    )
    footer = [s for s in lines if s.startswith('IRON_PULSE_FINISH ')]
    require(
        len(footer) == 1
        and re.fullmatch(
            r'IRON_PULSE_FINISH cleanup=1 windows-absent=1 checks=[1-9][0-9]*', footer[0]
        )
        and lines.index(footer[0]) > lines.index(expected[-1])
        and not any('FAILURE' in s for s in lines),
        'Checked cleanup; failed opportunities do not qualify',
    )
    require(
        len([s for s in lines if s.startswith('IRON_PULSE_FRAME ')]) == 4,
        'Exactly four circuit frames',
    )
    return dict(
        before=before,
        pressed=pressed,
        due=due,
        released=observed,
        waiting_frames=waiting,
        direct_child=bool(direct_child),
        click_frame_ticks=frame_ticks,
        actual_Timer=True,
        actual_scheduled_release=not early,
        actual_random_release=bool(early),
        random_time=random_time if early else None,
        scheduled_record_removed=True,
        ordinary_reselect=True,
    )


def saved_cells(level):
    require(
        level['Blocks'][0] == level['Data'][0] == 7
        and len(level['Blocks'][1]) == 32768
        and len(level['Data'][1]) == 16384,
        'Complete independently decoded Block and metadata planes',
    )
    result = []
    for x, y, z, block, meta in CELLS:
        index = (x << 11) | (z << 7) | y
        actual = (
            level['Blocks'][1][index],
            (level['Data'][1][index >> 1] >> ((index & 1) * 4)) & 15,
        )
        require(actual == (block, meta), 'Saved released Button and closed two-half Iron Door')
        result.append([x, y, z, *actual])
    return result


def saved_readback(nbt, helper, saves, paused_path):
    paused = nbt.Nbt(nbt.read(paused_path)).root()
    data = nbt.inflate(nbt.read(saves / 'alpha/level.dat'), 31)['Data'][1]
    player = data['Player'][1]
    inventory(paused)
    inventory(player)
    require(
        all(paused[key] == player[key] for key in PLAYER_KEYS),
        'Paused Player matches source saved Player',
    )
    records = helper.region_records(saves / 'alpha/region')
    require((0, 0) in records, 'Saved circuit Chunk')
    level = nbt.Nbt(helper.record_raw(records[(0, 0)])).root()['Level'][1]
    cells = saved_cells(level)
    entities = []
    for record in records.values():
        entities.extend(nbt.Nbt(helper.record_raw(record)).root()['Level'][1]['Entities'][1][1])
    require(entities == [], 'Ordinary empty scene remains free of Entities')
    return dict(cells=cells, time=data['Time'][1], player_matches=True, entities=[])


def readback(nbt, helper, saves, evidence):
    first_saves = evidence / 'native-snapshots/iron-pulse-saved'
    first = saved_readback(nbt, helper, first_saves, evidence / 'iron-pulse-player-paused.nbt')
    loaded = nbt.Nbt(nbt.read(evidence / 'iron-pulse-player-reloaded.nbt')).root()
    saved_player = nbt.inflate(nbt.read(first_saves / 'alpha/level.dat'), 31)['Data'][1]['Player'][
        1
    ]
    inventory(loaded)
    require(
        all(loaded[key] == saved_player[key] for key in PLAYER_KEYS),
        'Reloaded Player matches first source save',
    )
    second = saved_readback(nbt, helper, saves, evidence / 'iron-pulse-player-reload-paused.nbt')
    retained = saved_readback(
        nbt,
        helper,
        evidence / 'native-snapshots/iron-pulse-resaved',
        evidence / 'iron-pulse-player-reload-paused.nbt',
    )
    require(
        second == retained and second['time'] >= first['time'],
        'Final save matches retained completed snapshot',
    )
    return dict(first_save=first, second_save=second, reloaded_Player_matches=True)


def frame_measurements(stdout):
    tools = bed.module('client_frames_run', FRAME_TOOLS)
    rows = [line for line in stdout.splitlines() if line.startswith('PULSE_')]
    require(len(rows) == 3, 'Two selections and one timed sample')
    selections = {}
    for stage, row in zip(('first', 'reload'), rows):
        match = re.fullmatch(r'PULSE_SELECT ' + stage + r'=([1-9][0-9]*)', row)
        require(match is not None, 'Complete menu selection duration')
        selections[stage] = int(match[1]) / 1e6
    match = re.fullmatch(
        r'PULSE_SAMPLE ticks=(\d+) world=(\d+) time=(-?\d+) misses=(\d+) '
        r'chunks=(\d+),(\d+) intervals=([0-9,]+)', rows[2]
    )
    require(match is not None, 'Frame sample work counters')
    ticks, world, delta, misses, first, last = map(int, match.groups()[:6])
    ns = [int(value) for value in match[7].split(',')]
    require(len(ns) == 180 and min(ns) > 0, 'Every measured frame must have a positive duration')
    work = dict(main_ticks=ticks, world_coordinator_returns=world, world_time_delta=delta,
                simulation_advanced=ticks > 0 and world == delta and 0 < world <= ticks)
    rate = tools.real_time_simulation(sum(ns), 1_000_000_000, work)
    return dict(selection_ms=selections, warmup_frames=120, interval_ns=ns,
                fps=len(ns) * 1e9 / sum(ns), intervals=tools.distribution([v / 1e6 for v in ns]),
                over_50_ms=sum(v > 50_000_000 for v in ns), real_time_simulation=rate,
                cache_misses=misses, resident_chunks=[first, last],
                comparison_qualified=rate['qualified'] and misses == 0 and first == last > 0)


def self_test():
    world, nbt, helper = bed.modules()
    rejected = 0

    def refuses(call):
        nonlocal rejected
        try:
            call()
        except ValueError:
            rejected += 1
        else:
            raise ValueError('Corrupt pulse fixture admitted')

    with tempfile.TemporaryDirectory(prefix='iron-pulse-controls-') as folder:
        root = Path(folder)
        regions = root / 'region'
        regions.mkdir()
        raw = metadata(world, 'Iron pulse', 1304000000000)
        level = root / 'level.dat'
        level.write_bytes(gzip.compress(raw, mtime=0))
        bed.author_regions(world, regions, arrays_for, chunk_radius=CHUNK_RADIUS)
        input_check(nbt, helper, level, regions)
        for old, new in (
            (
                world.tag(2, 'Health', struct.pack('>h', 20)),
                world.tag(2, 'Health', struct.pack('>h', 19)),
            ),
            (
                world.tag(9, 'Rotation', b'\5' + struct.pack('>i2f', 2, 90.0, 26.0)),
                world.tag(9, 'Rotation', b'\5' + struct.pack('>i2f', 2, 0.0, 26.0)),
            ),
            (
                world.tag(9, 'Inventory', b'\x0a' + bytes(4)),
                world.tag(9, 'Inventory', b'\1' + bytes(4)),
            ),
        ):
            require(raw.count(old) == 1, 'Unique negative operand')
            level.write_bytes(gzip.compress(raw.replace(old, new), mtime=0))
            refuses(lambda: input_check(nbt, helper, level, regions))
        level.write_bytes(gzip.compress(raw, mtime=0))
        # A radius8 predecessor must fail admission before any native process.
        incomplete = root / 'incomplete'
        incomplete.mkdir()
        bed.author_regions(world, incomplete, arrays_for)
        refuses(lambda: input_check(nbt, helper, level, incomplete))
    arrays = arrays_for(0, 0)
    level = {'Blocks': [7, arrays['Blocks']], 'Data': [7, arrays['Data']]}
    saved_cells(level)
    for x, y, z, _, _ in CELLS:
        for plane in ('Blocks', 'Data'):
            bad = copy.deepcopy(level)
            values = bytearray(bad[plane][1])
            index = (x << 11) | (z << 7) | y
            values[index if plane == 'Blocks' else index >> 1] ^= (
                1 if plane == 'Blocks' else 1 << ((index & 1) * 4)
            )
            bad[plane][1] = bytes(values)
            refuses(lambda: saved_cells(bad))
    monitor = dict(selected=dict(work=[100, 200, 1920, 1080]))
    rows = [
        'IRON_PULSE_MONITOR window='
        + w
        + ' x=110 y=210 width=854 height=480 target=100,200,1920,1080'
        for w in ('frame', 'canvas')
    ]
    rows += [
        'IRON_PULSE_LOAD pre-bootstrap-only=1 empty-hand=1 planks=5 Button=77:1 IronDoor=71:1,9 feet=64 yaw=90 pitch=26',
        'IRON_PULSE_FRAME phase=before source-pc=1013 terrain=1 HUD=1 health=20 selected=0 empty-slots=9 button=1 lower=1 upper=9',
        'IRON_PULSE_ACTIVATION returned=1 direct-child=1 click-frame-ticks=1',
        'IRON_PULSE_PRESS SDK-right-tap=1 picked=10,64,8:5 activated=77 empty-hand=1 drained=1 count-stores=0 used=0 before=10 pressed=11 due=30',
        'IRON_PULSE_FRAME phase=after-press source-pc=1013 terrain=1 HUD=1 health=20 selected=0 empty-slots=9 button=9 lower=5 upper=13',
        'IRON_PULSE_RANDOM early=0 time=-1 powered-frame=1',
        'IRON_PULSE_RELEASE Timer=1 World-ticks=1 force=0 direct-release=0 due=30 observed=30 waiting-frames=10 button=1 lower=1 upper=9 E=0 F=0',
        'IRON_PULSE_FRAME phase=released source-pc=1013 terrain=1 HUD=1 health=20 selected=0 empty-slots=9 button=1 lower=1 upper=9',
    ]
    for phase in ('first', 'reload'):
        rows.extend(
            [
                f'IRON_PULSE_PAUSE phase={phase} SDK-Escape=1 source-pause=1 keyboard-drained=1 paused=1 health=20 inventory=empty',
                f'IRON_PULSE_SAVE phase={phase} SDK-button=1 source-leave=366 Player=1 circuit=1 new-title=1',
                'WORLD_RELOAD_SNAPSHOT phase=iron-pulse-'
                + ('saved' if phase == 'first' else 'resaved')
                + ' files=10 bytes=10000 actual-file-copy=1',
            ]
        )
        if phase == 'first':
            rows.extend(
                [
                    'IRON_PULSE_FRAME phase=reloaded source-pc=1013 terrain=1 HUD=1 health=20 selected=0 empty-slots=9 button=1 lower=1 upper=9',
                    'IRON_PULSE_RELOAD SDK-reselect=1 distinct-load=1 distinct-world=1 distinct-player=1 distinct-handler=1 distinct-input=1 distinct-controller=1 Player-read=1 renderer-rebuilt=1 button=1 lower=1 upper=9 inventory=empty E=0 F=0',
                ]
            )
    rows.append('IRON_PULSE_FINISH cleanup=1 windows-absent=1 checks=100')
    good = '\n'.join(rows) + '\n'
    receipts(good, monitor)
    batched = good.replace(
        'direct-child=1 click-frame-ticks=1', 'direct-child=0 click-frame-ticks=2'
    )
    receipts(batched, monitor)
    early = good.replace('early=0 time=-1', 'early=1 time=24')
    require(
        receipts(early, monitor)['actual_random_release'], 'Random release after the pressed frame'
    )
    immediate = early.replace('time=24 powered-frame=1', 'time=11 powered-frame=0').replace(
        'empty-slots=9 button=9 lower=5 upper=13', 'empty-slots=9 button=1 lower=1 upper=9'
    )
    require(receipts(immediate, monitor)['random_time'] == 11, 'Random release in the press frame')
    for invalid_time in (9, 30):
        refuses(lambda: receipts(early.replace('time=24', f'time={invalid_time}'), monitor))
    for old, new in (
        ('early=0 time=-1', 'early=0 time=20'),
        ('time=-1 powered-frame=1', 'time=-1 powered-frame=0'),
        ('returned=1 direct-child=1', 'returned=0 direct-child=1'),
        ('direct-child=1 click-frame-ticks=1', 'direct-child=0 click-frame-ticks=1'),
        ('click-frame-ticks=1', 'click-frame-ticks=0'),
        ('SDK-right-tap=1', 'SDK-right-tap=2'),
        ('picked=10,64,8:5', 'picked=9,64,8:5'),
        ('empty-hand=1', 'empty-hand=0'),
        ('count-stores=0', 'count-stores=1'),
        ('Timer=1', 'Timer=0'),
        ('force=0', 'force=1'),
        ('direct-release=0', 'direct-release=1'),
        ('before=10', 'before=20'),
        ('pressed=11', 'pressed=30'),
        ('due=30 observed=30', 'due=31 observed=30'),
        ('waiting-frames=10', 'waiting-frames=0'),
        ('button=9 lower=5 upper=13', 'button=1 lower=1 upper=9'),
        ('E=0 F=0', 'E=1 F=1'),
        ('HUD=1', 'HUD=0'),
        ('SDK-reselect=1', 'SDK-reselect=0'),
        ('distinct-world=1', 'distinct-world=0'),
        ('Player-read=1', 'Player-read=0'),
        ('actual-file-copy=1', 'actual-file-copy=0'),
        ('source-leave=366', 'source-leave=0'),
        ('windows-absent=1', 'windows-absent=0'),
    ):
        refuses(lambda old=old, new=new: receipts(good.replace(old, new), monitor))
    for row in rows:
        refuses(lambda row=row: receipts(good.replace(row + '\n', '', 1), monitor))
    refuses(lambda: receipts(good + rows[4] + '\n', monitor))
    refuses(lambda: receipts(good + 'IRON_PULSE_FAILURE retained=1\n', monitor))
    measured = ('PULSE_SELECT first=12\nPULSE_SELECT reload=10\n'
                'PULSE_SAMPLE ticks=36 world=36 time=36 misses=0 chunks=289,289 intervals='
                + ','.join(['10000000'] * 180))
    sample = frame_measurements(measured)
    require(sample['fps'] == 100 and sample['comparison_qualified'], 'Full real-time sample')
    for invalid in ('misses=1', 'chunks=289,290', 'time=1', 'ticks=1'):
        old = next(field for field in measured.split() if field.split('=')[0] == invalid.split('=')[0])
        require(not frame_measurements(measured.replace(old, invalid))['comparison_qualified'],
                'Reduced work or changing residency cannot qualify')
    refuses(lambda: frame_measurements(measured.rsplit(',', 1)[0]))
    refuses(lambda: frame_measurements(measured.replace('10000000', '0', 1)))
    print(
        f'Iron Door pulse inputs: {CHUNK_COUNT} Chunks; {rejected} corrupt input/outcome/save controls rejected; no native process'
    )


def run_scene(args):
    world, nbt, helper = bed.modules()
    monitor = display_scene.monitor()
    executable, assets = args.executable.resolve(strict=True), args.assets.resolve(strict=True)
    args.work_dir.mkdir(parents=True, exist_ok=True)
    evidence = Path(tempfile.mkdtemp(prefix='iron-door-pulse-', dir=args.work_dir.resolve()))
    appdata = evidence / 'appdata'
    game = appdata / '.minecraft'
    world.repeat_statistics(game, assets)
    (game / 'options.txt').write_bytes(b'viewDistance:3\ndifficulty:0\n')
    saves = game / 'saves'
    saves.mkdir()
    for folder, display, played in (
        ('older', 'Old world', 1303000000000),
        ('bravo', '', 1304000000000),
        ('alpha', 'Iron Door pulse', 1304000000000),
    ):
        directory = saves / folder
        directory.mkdir()
        raw = (
            metadata(world, display, played)
            if folder == 'alpha'
            else world.metadata(display, played, 19132)
        )
        (directory / 'level.dat').write_bytes(gzip.compress(raw, mtime=0))
        (directory / 'preserve-chunk.dat').write_bytes(b'unrelated pulse fixture bytes\0\xff')
    expected_errors = []
    if args.check_save_recovery:
        # The two menu visits must reach the playable save, preserve the
        # unrelated files and report each rejected candidate exactly once.
        (saves / 'bravo/level.dat').rename(saves / 'bravo/level.dat_old')
        for name in ('bravo/level.dat', 'older/level.dat', 'older/level.dat_old'):
            (saves / name).write_bytes(b'invalid gzip header')
            expected_errors.extend([f'Could not read saves/{name} (GZIP magic)'] * 2)
    regions = saves / 'alpha/region'
    regions.mkdir()
    bed.author_regions(world, regions, arrays_for, chunk_radius=CHUNK_RADIUS)
    inputs = input_check(nbt, helper, saves / 'alpha/level.dat', regions)
    before_files = world.save_title_files(saves, evidence / 'before')
    def products():
        paths = display_scene.products(executable)
        if args.measure_frames:
            paths.add(FRAME_TOOLS)
        return bed.fingerprints(paths)

    source, resources = products(), world.snapshot(assets)
    snapshots = evidence / 'native-snapshots'
    snapshots.mkdir()
    environment = os.environ.copy()
    environment.pop('MC_PULSE_MEASURE_FRAMES', None)
    if args.measure_frames:
        environment['MC_PULSE_MEASURE_FRAMES'] = '1'
    environment.update(
        APPDATA=str(appdata),
        LOCALAPPDATA=str(appdata),
        USERPROFILE=str(appdata),
        HOME=str(appdata),
        ALSOFT_DRIVERS='null',
        SDL_DISPLAY_USABLE_BOUNDS=','.join(map(str, monitor['selected']['work'])),
        MC_WORLD_RELOAD_SAVES=str(saves),
        MC_WORLD_SAVE_TITLE_SNAPSHOTS=str(snapshots),
    )
    report = dict(
        status='FAIL',
        scope=__doc__,
        inputs=inputs,
        monitor=monitor,
        source_product_before=source,
        assets_before=resources,
    )
    try:
        result = world.retained_native_run(
            display_scene.command(executable, assets, evidence, appdata, snapshots=True),
            environment,
            evidence,
            saves,
            before_files,
            'iron-door-pulse',
            time.time_ns() // 1000000,
            bed.NATIVE_SECONDS,
            native_executable=executable,
        )
        print(result.stdout, end='')
        print(result.stderr, end='', file=sys.stderr)
        require(
            result.returncode == 0 and sorted(result.stderr.splitlines()) == sorted(expected_errors),
            'Actual native pulse failed; retain this opportunity',
        )
        report['native'] = receipts(result.stdout, monitor)
        if args.check_save_recovery:
            report['metadata_diagnostics'] = result.stderr.splitlines()
        if args.measure_frames:
            report['frames'] = frame_measurements(result.stdout)
        report['readback'] = readback(nbt, helper, saves, evidence)
        after = world.save_title_files(saves, evidence / 'after-verified')
        require(
            {k: v for k, v in after.items() if not k.startswith('alpha/')} ==
            {k: v for k, v in before_files.items() if not k.startswith('alpha/')}
            and after.get('alpha/preserve-chunk.dat') == before_files['alpha/preserve-chunk.dat'],
            'Unrelated Worlds and files preserved',
        )
        report['screenshots'] = {}
        for phase in PHASES:
            path = evidence / ('iron-pulse-' + phase + '.png')
            data = path.read_bytes()
            require(
                data.startswith(b'\x89PNG\r\n\x1a\n')
                and struct.unpack('>II', data[16:24]) == (854, 480),
                'Actual 854x480 source frame: ' + phase,
            )
            report['screenshots'][path.name] = hashlib.sha256(data).hexdigest()
        report['status'] = 'PASS'
    except BaseException as error:
        report['error'] = dict(type=type(error).__name__, message=str(error))
        raise
    finally:
        report['source_product_after'] = products()
        report['assets_after'] = world.snapshot(assets)
        unchanged = source == report['source_product_after'] and resources == report['assets_after']
        if not unchanged:
            report['status'] = 'FAIL'
        (evidence / 'report.json').write_text(
            json.dumps(report, indent=2) + '\n', encoding='utf-8', newline='\n'
        )
        require(unchanged, 'Source/product/resources changed during native opportunity')
    print('Iron Door pulse: PASS; ' + str(evidence / 'report.json'))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--executable', type=Path)
    parser.add_argument('--assets', type=Path)
    parser.add_argument('--work-dir', type=Path)
    parser.add_argument('--self-test', action='store_true')
    parser.add_argument('--measure-frames', action='store_true',
                        help='Time menu selections and 180 ordinary frames after reload')
    parser.add_argument('--check-save-recovery', action='store_true',
                        help='Include corrupt metadata in two unrelated save folders')
    args = parser.parse_args()
    if args.self_test:
        self_test()
        return
    require(
        args.executable and args.assets and args.work_dir,
        'Iron Door pulse requires an executable, imported assets and a work directory',
    )
    run_scene(args)


if __name__ == '__main__':
    main()
