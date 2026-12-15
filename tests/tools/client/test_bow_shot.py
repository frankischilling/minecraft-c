"""Saved Bow/ammo, one real SDK sky shot and source Player Arrow save.

Two independent scenes: two ammo become one Player-owned constructed/published
Arrow; empty ammo produces no Arrow. Real camera/right tap, Timer/World flight,
returned World/HUD/held item, SDK Save and Quit and independent saved NBT.
No direct item use, constructor, publication, tick or shipping telemetry.
"""
import argparse
import gzip
import hashlib
import json
import math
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
import test_bed_sleep as night
import test_zombie_damage as zombie

require = bed.require
PROFILES = {'shot': (2, 1, 1), 'empty': (0, 0, 0)}


def metadata(world, display, played, profile):
    raw = zombie.metadata(world, display, played)
    empty = world.tag(9, 'Inventory', b'\x0a' + bytes(4))
    count = PROFILES[profile][0]
    stacks = []
    for slot, item, amount in ((0, 261, 1), (1, 262, count)):
        if amount:
            stacks.append(world.tag(1, 'Slot', bytes([slot])) +
                          world.tag(2, 'id', struct.pack('>h', item)) +
                          world.tag(1, 'Count', bytes([amount])) +
                          world.tag(2, 'Damage', bytes(2)) + b'\0')
    rotation = world.tag(9, 'Rotation', b'\5' + struct.pack('>i2f', 2, 0., 0.))
    require(raw.count(empty) == raw.count(rotation) == 1, 'One saved Inventory and camera input')
    raw = raw.replace(empty, world.tag(9, 'Inventory', b'\x0a' + struct.pack('>i', len(stacks)) + b''.join(stacks)))
    return raw.replace(rotation, world.tag(9, 'Rotation', b'\5' + struct.pack('>i2f', 2, 0., -25.)))


def inventory(player, ammo):
    require(player.get('Health') == [2, 20] and player.get('Dimension') == [3, 0] and
            player.get('Score') == [3, 0] and player.get('Sleeping') == [1, 0] and
            player.get('SleepTimer') == [2, 0], 'Actual healthy awake Player')
    expected = [{'Slot': [1, 0], 'id': [2, 261], 'Count': [1, 1], 'Damage': [2, 0]}]
    if ammo:
        expected.append({'Slot': [1, 1], 'id': [2, 262], 'Count': [1, ammo], 'Damage': [2, 0]})
    require(player.get('Inventory') == [9, [10, expected]], 'Exact Bow and Arrow ammo Stack records')


def author_regions(world, directory):
    bed.author_regions(world, directory, lambda x, z: night.glowstone_arrays())


def input_check(nbt, helper, level_path, directory, profile):
    data = nbt.inflate(nbt.read(level_path), 31)['Data'][1]
    player = data['Player'][1]
    inventory(player, PROFILES[profile][0])
    y = 64. + struct.unpack('>f', struct.pack('>f', 1.62))[0]
    require(data['Time'] == [4, 13000] and player['OnGround'] == [1, 1] and
            player['Pos'] == [9, [6, zombie.bits((.5, y, .5), 'd')]] and
            player['Motion'] == [9, [6, [0, 0, 0]]] and
            player['Rotation'] == [9, [5, zombie.bits((0., -25.), 'f')]],
            'Exact saved grounded Player/camera aimed above flat ground')
    expected = night.glowstone_arrays()
    records = helper.region_records(directory)
    require(set(records) == {(x, z) for x in range(-8, 9) for z in range(-8, 9)},
            '289 complete stored normal Chunks')
    for (x, z), record in records.items():
        level = nbt.Nbt(helper.record_raw(record)).root()['Level'][1]
        require(level['xPos'] == [3, x] and level['zPos'] == [3, z] and
                level['TerrainPopulated'] == [1, 1] and
                level['TileEntities'] == [9, [10, []]] and level['Entities'] == [9, [10, []]] and
                all(level[name] == [7, value] for name, value in expected.items()),
                'Stored lit planes; no pre-authored Arrow or other NPC')
    return dict(profile=profile, chunks=289, stored_entities=0, bow=261, bow_count=1,
                ammo=PROFILES[profile][0], health=20, player_position=[.5, y, .5],
                rotation=[0., -25.], armor=0, normalized_random=False,
                plane_sha256={name: hashlib.sha256(value).hexdigest() for name, value in expected.items()})


def receipts(stdout, monitor, profile):
    initial, remaining, arrows = PROFILES[profile]
    lines = stdout.splitlines()
    bounds = ','.join(map(str, monitor['selected']['work']))
    for window in ('frame', 'canvas'):
        rows = [line for line in lines if line.startswith('BOW_SHOT_MONITOR window=' + window + ' ')]
        require(len(rows) == 1 and rows[0].endswith(' target=' + bounds), 'Actual windows on selected monitor2')
    loads = [line for line in lines if line.startswith('BOW_SHOT_LOAD ')]
    load = re.fullmatch(rf'BOW_SHOT_LOAD profile={profile} saved-Player=1 bow=261 selected=0 ammo={initial} '
                        r'saved-Arrows=0 sky-look=(\S+) same-world-and-classes=1', loads[0]) if len(loads) == 1 else None
    require(load is not None, 'Loaded genuine saved Bow/ammo and source camera')
    look = [float.fromhex(value) for value in load[1].split(',')]
    require(len(look) == 3 and all(math.isfinite(v) for v in look) and look[1] > .2 and look[2] > .7,
            'Actual look points above terrain into the sky')
    exact = (
        f'BOW_SHOT_INPUT profile={profile} taps=1 right-clicks=1 air-uses=1 bow-count-stores=0 used=0 cleared=0 equip-reset=0 sound-returns={arrows} child-retired=1 drained=1',
        f'BOW_SHOT_RETURN profile={profile} bow-count=1 bow-damage=0 same-Bow=1 ammo={remaining} arrows={arrows} constructed={arrows} published={arrows} owner-is-Player={arrows} source-px=1013 source-uq=2101 HUD=1 held=1',
        f'BOW_SHOT_PAUSE profile={profile} escape-sdk=1 source-pause=1 keyboard-drained=1 simulation-paused=1 health=20 ammo={remaining}',
        f'BOW_SHOT_SAVE profile={profile} button-id=1 source-leave=366 saved-Player=1 saved-Arrow={arrows} new-title=1')
    require(all(lines.count(row) == 1 for row in exact) and
            [lines.index(row) for row in exact] == sorted(lines.index(row) for row in exact) and
            lines.index(loads[0]) < lines.index(exact[0]),
            'Exact ordered real SDK shot/publication/HUD/pause/save outcomes')
    census_rows = [line for line in lines if line.startswith('BOW_SHOT_CENSUS ')]
    census = re.fullmatch(rf'BOW_SHOT_CENSUS profile={profile} players=1 arrows={arrows} '
                          r'others=([0-9]+) membership-unique=1', census_rows[0]) if len(census_rows) == 1 else None
    require(census is not None and lines.index(exact[0]) < lines.index(census_rows[0]) < lines.index(exact[1]),
            'Actual unique World membership preserves Player and exact Arrow count')
    other_rows = [line for line in lines if line.startswith('BOW_SHOT_OTHER ')]
    require(len(other_rows) == int(census[1]), 'Every separately active source Entity is retained')
    for row in other_rows:
        require(re.fullmatch(rf'BOW_SHOT_OTHER profile={profile} kind=[0-9]+ class=\S+ '
                             r'actor=[0-9a-f]+ position=\S+', row) is not None,
                'Complete separately active source Entity receipt')
    footer = [line for line in lines if line.startswith('BOW_SHOT_FINISH ')]
    require(len(footer) == 1 and re.fullmatch(r'BOW_SHOT_FINISH cleanup=1 windows-absent=1 checks=[1-9][0-9]*', footer[0]),
            'Checked native terminal cleanup')
    require(not any('FAILURE' in line for line in lines), 'Failed source/focus opportunities never qualify')
    return dict(profile=profile, ammo=[initial, remaining], arrows=arrows,
                other_live_entities=other_rows,
                one_SDK_right_tap=True, live_Player_shooter=bool(arrows), ordinary_save=True, cleanup=True)


def saved_arrow(entities, paused):
    require(type(paused) is dict and paused.get('id') == [8, 'Arrow'] and paused.get('player') == [1, 1],
            'Actual paused canonical Player Arrow pickup flag')
    matches = [entity for entity in entities if zombie.same_tagged_value(entity, paused)]
    require(len(matches) == 1, 'Exactly one complete paused Player Arrow matches saved records')
    return matches[0]


def readback(nbt, helper, saves, evidence, profile):
    initial, remaining, arrows = PROFILES[profile]
    player = nbt.Nbt(nbt.read(evidence / 'bow-player-paused.nbt')).root()
    inventory(player, remaining)
    data = nbt.inflate(nbt.read(saves / 'alpha/level.dat'), 31)['Data'][1]
    saved_player = data['Player'][1]
    inventory(saved_player, remaining)
    for key in ('Pos', 'Motion', 'Rotation', 'Health', 'Inventory', 'Dimension', 'Score',
                'Sleeping', 'SleepTimer', 'HurtTime', 'DeathTime', 'AttackTime'):
        require(player[key] == saved_player[key], 'Paused Player matches ordinary saved data: ' + key)
    entities, chunks = [], []
    for coordinate, record in helper.region_records(saves / 'alpha/region').items():
        raw = helper.record_raw(record)
        level = nbt.Nbt(raw).root()['Level'][1]
        entities.extend(level['Entities'][1][1])
        chunks.append(dict(coordinate=list(coordinate), sha256=hashlib.sha256(raw).hexdigest()))
    arrow_records = [entity for entity in entities if entity.get('id') == [8, 'Arrow']]
    require(len(arrow_records) == arrows, 'Exact source saved Arrow count; no authored projectile')
    if arrows:
        paused = nbt.Nbt(nbt.read(evidence / 'bow-arrow-paused.nbt')).root()
        saved_arrow(entities, paused)
    return dict(ammo=remaining, bow_count=1, bow_damage=0, saved_Player_matches_paused=True,
                saved_Arrows=arrows, complete_saved_entities=entities, chunks=chunks,
                shooter_limit='Live Player owner checked natively; original Arrow NBT stores pickup flag, not shooter identity')


def self_test():
    world, nbt, helper = bed.modules()
    refused = 0
    with tempfile.TemporaryDirectory(prefix='bow-shot-inputs-') as name:
        root = Path(name)
        for profile in PROFILES:
            scene = root / profile
            scene.mkdir()
            regions = scene / 'region'
            regions.mkdir()
            level = scene / 'level.dat'
            raw = metadata(world, 'Bow shot', 1304000000000, profile)
            level.write_bytes(gzip.compress(raw, mtime=0))
            author_regions(world, regions)
            require(input_check(nbt, helper, level, regions, profile)['stored_entities'] == 0,
                    'Independently decoded complete saved Bow/ammo/no-Arrow scene')
            for old, new in ((world.tag(2, 'id', struct.pack('>h', 261)), world.tag(2, 'id', struct.pack('>h', 280))),
                             (world.tag(2, 'Health', struct.pack('>h', 20)), world.tag(2, 'Health', struct.pack('>h', 19))),
                             (world.tag(9, 'Rotation', b'\5' + struct.pack('>i2f', 2, 0., -25.)),
                              world.tag(9, 'Rotation', b'\5' + struct.pack('>i2f', 2, 0., 0.)))):
                level.write_bytes(gzip.compress(raw.replace(old, new), mtime=0))
                try:
                    input_check(nbt, helper, level, regions, profile)
                except ValueError:
                    refused += 1
                else:
                    raise ValueError('Corrupt saved Bow/health/camera accepted')
            level.write_bytes(gzip.compress(raw, mtime=0))
            try:
                input_check(nbt, helper, level, regions, 'empty' if profile == 'shot' else 'shot')
            except ValueError:
                refused += 1
            else:
                raise ValueError('Wrong ammo source profile accepted')
    paused = {'id': [8, 'Arrow'], 'player': [1, 1], 'inGround': [1, 0], 'xTile': [2, -1]}
    unrelated = {'id': [8, 'Chicken'], 'Health': [2, 4]}
    require(saved_arrow([unrelated, dict(paused)], paused) == paused,
            'Complete Player Arrow saved among separately generated fringe NPCs')
    for entities in ([], [unrelated], [dict(paused), dict(paused)],
                     [dict(paused, player=[1, 0])], [dict(paused, inGround=[1, False])]):
        try:
            saved_arrow(entities, paused)
        except ValueError:
            refused += 1
        else:
            raise ValueError('Missing, duplicate or changed saved Player Arrow accepted')
    monitor = dict(selected=dict(work=[100, 200, 1920, 1080]))
    for profile, (initial, remaining, arrows) in PROFILES.items():
        good = '\n'.join((
            'BOW_SHOT_MONITOR window=frame x=110 y=210 width=854 height=480 target=100,200,1920,1080',
            'BOW_SHOT_MONITOR window=canvas x=110 y=210 width=854 height=480 target=100,200,1920,1080',
            f'BOW_SHOT_LOAD profile={profile} saved-Player=1 bow=261 selected=0 ammo={initial} saved-Arrows=0 sky-look=0x0p+0,0x1.ap-2,0x1.dp-1 same-world-and-classes=1',
            f'BOW_SHOT_INPUT profile={profile} taps=1 right-clicks=1 air-uses=1 bow-count-stores=0 used=0 cleared=0 equip-reset=0 sound-returns={arrows} child-retired=1 drained=1',
            f'BOW_SHOT_CENSUS profile={profile} players=1 arrows={arrows} others=0 membership-unique=1',
            f'BOW_SHOT_RETURN profile={profile} bow-count=1 bow-damage=0 same-Bow=1 ammo={remaining} arrows={arrows} constructed={arrows} published={arrows} owner-is-Player={arrows} source-px=1013 source-uq=2101 HUD=1 held=1',
            f'BOW_SHOT_PAUSE profile={profile} escape-sdk=1 source-pause=1 keyboard-drained=1 simulation-paused=1 health=20 ammo={remaining}',
            f'BOW_SHOT_SAVE profile={profile} button-id=1 source-leave=366 saved-Player=1 saved-Arrow={arrows} new-title=1',
            'BOW_SHOT_FINISH cleanup=1 windows-absent=1 checks=100')) + '\n'
        require(receipts(good, monitor, profile)['arrows'] == arrows, 'Complete finite SDK/Bow/Arrow receipt control')
        with_other = good.replace('others=0', 'others=1').replace(
            f'BOW_SHOT_CENSUS profile={profile}',
            f'BOW_SHOT_OTHER profile={profile} kind=1 class=fixture actor=30 position=0x1p+6,0x1p+6,0x1p+6\nBOW_SHOT_CENSUS profile={profile}')
        require(len(receipts(with_other, monitor, profile)['other_live_entities']) == 1,
                'One source-generated non-target Entity preserves all shot assertions')
        for bad in (good.replace('taps=1', 'taps=2'), good.replace('same-Bow=1', 'same-Bow=0'),
                    good.replace('bow-damage=0', 'bow-damage=1'), good.replace('HUD=1', 'HUD=0'),
                    good.replace(f'sound-returns={arrows}', f'sound-returns={1-arrows}'),
                    good.replace('held=1', 'held=0'), good.replace('BOW_SHOT_FINISH', 'INCOMPLETE'),
                    good.replace('players=1', 'players=0'), good.replace('others=0', 'others=1'),
                    good + next(line for line in good.splitlines() if line.startswith('BOW_SHOT_RETURN ')) + '\n',
                    good + 'BOW_SHOT_FAILURE retained=1\n'):
            try:
                receipts(bad, monitor, profile)
            except ValueError:
                refused += 1
            else:
                raise ValueError('Corrupt native Bow outcome accepted')
        if arrows:
            for bad in (good.replace('ammo=1', 'ammo=2'), good.replace('constructed=1', 'constructed=0'),
                        good.replace('published=1', 'published=0'), good.replace('owner-is-Player=1', 'owner-is-Player=0')):
                try:
                    receipts(bad, monitor, profile)
                except ValueError:
                    refused += 1
                else:
                    raise ValueError('Missing actual Player-shot effect accepted')
    print(f'Bow shot inputs:2 saved Bow/ammo scenes,289 empty-Entity lit Chunks each; {refused} corrupt input/receipt controls rejected; no native process')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--executable', type=Path)
    parser.add_argument('--assets', type=Path)
    parser.add_argument('--work-dir', type=Path)
    parser.add_argument('--self-test', action='store_true')
    parser.add_argument('--profile', action='append', choices=tuple(PROFILES))
    args = parser.parse_args()
    if args.self_test:
        self_test(); return
    require(os.name == 'nt' and args.executable and args.assets and args.work_dir,
            'Windows scene requires executable/assets/work-dir')
    monitor = night.second_monitor()
    for profile in args.profile or PROFILES:
        run_scene(args, monitor, profile)


def run_scene(args, monitor, profile):
    world, nbt, helper = bed.modules()
    executable, assets = args.executable.resolve(strict=True), args.assets.resolve(strict=True)
    args.work_dir.mkdir(parents=True, exist_ok=True)
    evidence = Path(tempfile.mkdtemp(prefix='bow-shot-' + profile + '-', dir=args.work_dir.resolve()))
    appdata = evidence / 'appdata'; game = appdata / '.minecraft'
    world.repeat_statistics(game, assets)
    (game / 'options.txt').write_bytes(b'viewDistance:3\ndifficulty:2\n')
    saves = game / 'saves'; saves.mkdir()
    for folder, display, played in (('older', 'Old world', 1303000000000), ('bravo', '', 1304000000000),
                                    ('alpha', 'Bow shot', 1304000000000)):
        directory = saves / folder; directory.mkdir()
        raw = metadata(world, display, played, profile) if folder == 'alpha' else world.metadata(display, played, 19132)
        (directory / 'level.dat').write_bytes(gzip.compress(raw, mtime=0))
        (directory / 'preserve-chunk.dat').write_bytes(b'authored unrelated Bow scene bytes\0\xff')
    region = saves / 'alpha/region'; region.mkdir()
    author_regions(world, region)
    inputs = input_check(nbt, helper, saves / 'alpha/level.dat', region, profile)
    before_files = world.save_title_files(saves, evidence / 'before')
    source, resources = bed.fingerprints(bed.input_paths(executable)), world.snapshot(assets)
    environment = os.environ.copy()
    environment.update(APPDATA=str(appdata), LOCALAPPDATA=str(appdata), USERPROFILE=str(appdata),
                       HOME=str(appdata), ALSOFT_DRIVERS='null',
                       SDL_DISPLAY_USABLE_BOUNDS=','.join(map(str, monitor['selected']['work'])))
    report = dict(status='FAIL', scope=__doc__, inputs=inputs, monitor=monitor,
                  source_product_before=source, assets_before=resources)
    try:
        result = world.retained_native_run([str(executable), str(assets), profile, str(evidence)],
            environment, evidence, saves, before_files, 'bow-shot-' + profile, time.time_ns() // 1000000,
            bed.NATIVE_SECONDS)
        print(result.stdout, end=''); print(result.stderr, end='', file=sys.stderr)
        require(result.returncode == 0 and result.stderr == '', 'Actual native Bow shot scene failed; retain this opportunity')
        report['native'] = receipts(result.stdout, monitor, profile)
        report['readback'] = readback(nbt, helper, saves, evidence, profile)
        after = world.save_title_files(saves, evidence / 'after-verified')
        require(all(after.get(name) == value for name, value in before_files.items()
                    if not name.startswith('alpha/') or name.endswith('/preserve-chunk.dat')),
                'Unrelated Worlds and files preserved')
        report['screenshots'] = {}
        for phase in ('fired', 'paused', 'title'):
            path = evidence / ('bow-' + phase + '.png'); data = path.read_bytes()
            require(data.startswith(b'\x89PNG\r\n\x1a\n') and struct.unpack('>II', data[16:24]) == (854, 480),
                    'Actual854x480 source scene frame: ' + phase)
            report['screenshots'][path.name] = hashlib.sha256(data).hexdigest()
        report['status'] = 'PASS'
    except BaseException as error:
        report['error'] = dict(type=type(error).__name__, message=str(error)); raise
    finally:
        report['source_product_after'] = bed.fingerprints(bed.input_paths(executable))
        report['assets_after'] = world.snapshot(assets)
        unchanged = source == report['source_product_after'] and resources == report['assets_after']
        if not unchanged:
            report['status'] = 'FAIL'
        (evidence / 'report.json').write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8')
        require(unchanged, 'Source/product/imported resources changed during native opportunity')
    print('Loaded Bow shot ' + profile + ':PASS; ' + str(evidence / 'report.json'))


if __name__ == '__main__':
    main()
